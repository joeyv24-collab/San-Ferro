// Weather and atmosphere: clear / overcast / fog / rain, blended over game time.
// Fog = GL fixed-function linear fog (distance from the eye, tuned so the street
// around the player stays readable) plus a soft screen haze that thickens away
// from the player. Rain = cheap streaks around the camera, splashes near the
// player and a wet sheen on paved ground that dries slowly after the shower.
#include "game.h"
#include "world.h"
#include "audio.h"
#include <string.h>
#include <stdio.h>

#ifndef GL_FOG   // the Linux harness (and the Vita stub) don't declare fog; vitaGL does
#define GL_FOG 0x0B60
#define GL_FOG_DENSITY 0x0B62
#define GL_FOG_START 0x0B63
#define GL_FOG_END 0x0B64
#define GL_FOG_MODE 0x0B65
#define GL_FOG_COLOR 0x0B66
extern "C" { void glFogf(GLenum, GLfloat); void glFogi(GLenum, GLint); void glFogfv(GLenum, const GLfloat *); }
#endif

namespace weather {

static float w[NSTATES] = {1, 0, 0, 0};   // blended weights, sum ~1
static int forced = -1;
static float t_ = 0, coast = 0, coastT = 0, wet = 0;
static float fogK = 0, rainK = 0;         // derived each update
static RGB fogCol = {232, 236, 252};
static bool fogOn = false;
static GLuint sheenTex = 0, ringTex = 0;
static float flashT = 0, nextBolt = 6;     // lightning
static inline float h01(uint32_t h);

// ---------------------------------------------------------------- schedule
static bool rainSlot(int d, float h, float pad) {
    if (d == 0) return h >= 21.4f - pad && h < 23.6f + pad * 0.75f;   // opening night: sunset first, then rain on the neon
    for (int k = 0; k < 2; k++) {                          // a morning and an evening slot: about two days in three see some rain
        if (hash2(d, 31 + k * 400) % 100 >= 42) continue;
        uint32_t r = hash2(d, 7771 + k);
        float s = (k ? 14.5f : 6.5f) + (r % 700) / 100.f, l = 1.6f + ((r >> 11) % 180) / 100.f;
        if (h >= s - pad && h < s + l + pad * 0.75f) return true;
    }
    return false;
}
static bool eveningFog(int d) { return d != 0 && hash2(d, 59) % 100 < 35; }
static int scheduled(int d, float m) {
    float h = m / 60.f;
    if (rainSlot(d, h, 0)) return RAIN;
    if (rainSlot(d, h, 1)) return OVERCAST;                // clouds gather before and linger after
    if (h < 4.5f && eveningFog(d - 1)) return FOG;          // last night's fog bank hangs on
    if (hash2(d, 53) % 100 < 60) {                          // the fog rolls in most mornings
        float end = 9.5f + (hash2(d, 54) % 150) / 100.f;
        if (h >= 4.5f && h < end) return FOG;
    }
    if (h >= 20 && eveningFog(d)) return FOG;
    if (hash2(d, 61) % 100 < 25 && h >= 11 && h < 17) return OVERCAST;
    return CLEAR;
}

float gloom() { return clampf(rainK * 0.75f + w[FOG] * 0.55f + w[OVERCAST] * 0.12f, 0, 0.75f); }
float sun() {
    float h = minutes / 60.f, up = clampf(std::min((h - 5.5f) / 1.5f, (20.f - h) / 1.8f), 0, 1);
    return (0.42f + 0.58f * up) * (1 - clampf(w[RAIN] * 0.6f + w[OVERCAST] * 0.5f + w[FOG] * 0.55f, 0, 0.6f) * up);   // lamps and moon keep a soft one at night
}
// the sky gets a line of its own: what's rolling in, and a forecast at sunrise
static void announce() {
    static int said = -1, sday = -1; static float hold = 0;
    int now = scheduled(day, minutes); if (forced >= 0) return;
    if (sday != day || said < 0) { if (said < 0) said = now; }
    if (now != said) { if (++hold > 60) {   // settled for a couple of seconds (a slept-through change says only where it ended up)
        static const char *IN[] = {"SKIES CLEARING", "CLOUDS ROLLING IN", "FOG COMING IN OFF THE BAY", "HERE COMES THE RAIN"};
        showPopup(said == RAIN && now == OVERCAST ? "RAIN EASING OFF" : IN[now]); said = now; hold = 0; } }
    else hold = 0;
    if (sday != day && minutes >= 6 * 60 && minutes < 9 * 60) {
        static const char *DN[] = {"MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY", "SUNDAY"};
        const char *f = "CLEAR ALL DAY"; bool am = false, pm = false, fog = false;
        for (float m = minutes; m < 1440; m += 20) { int k = scheduled(day, m); if (k == RAIN) (m < 780 ? am : pm) = true; if (k == FOG) fog = true; }
        if (am && pm) f = "RAIN ON AND OFF"; else if (am) f = "WET MORNING"; else if (pm) f = "RAIN LATER"; else if (fog) f = "FOG, THEN SUN";
        char b[64]; snprintf(b, sizeof b, "%s: %s", DN[day % 7], f); showPopup(b); sday = day;
    } else if (sday != day && minutes >= 9 * 60) sday = day;
}
float wetness() { return wet; }
float rain() { return rainK; }
int state() { int b = 0; for (int i = 1; i < NSTATES; i++) if (w[i] > w[b]) b = i; return b; }
float intensity() { return w[state()]; }
float amount(int s) { return s >= 0 && s < NSTATES ? w[s] : 0; }
void force(int s) {
    forced = s >= 0 && s < NSTATES ? s : -1;
    if (forced >= 0) { for (int i = 0; i < NSTATES; i++) w[i] = i == forced ? 1.f : 0.f; if (forced == RAIN) wet = 1; else wet = 0; }
}

void update(float dt, float px, float pz) {
    t_ += dt; if (dt > 0) announce();
    int target = forced >= 0 ? forced : scheduled(day, minutes);
    float step = dt / 45.f;                                // ~45 game minutes to blend fully
    for (int i = 0; i < NSTATES; i++) w[i] = approach(w[i], i == target ? 1.f : 0.f, step);
    // how much sea/bay is around: fog is thicker by the water
    coastT -= dt;
    if (coastT <= 0) {
        coastT = 0.5f; int n = 0;
        for (int a = -3; a <= 3; a++) for (int b = -3; b <= 3; b++) n += world::isWater(px + a * 40.f, pz + b * 40.f);
        float c = clampf(n / 49.f * 2.5f, 0, 1);
        coast = lerpf(coast, c, 0.25f);
    }
    float sw = 0.75f + 0.25f * sinf(t_ * 0.05f) * sinf(t_ * 0.13f + 1.f);   // showers come in waves
    rainK = smooth(w[RAIN]) * sw;
    wet = rainK > 0.15f ? approach(wet, 1, dt / 22.f) : approach(wet, 0, dt / 360.f);
    fogK = clampf(w[FOG] * (0.7f + 0.3f * coast) + coast * 0.2f * (w[FOG] + w[OVERCAST]) + w[RAIN] * 0.3f + w[OVERCAST] * 0.08f, 0, 1);
    fogK = smooth(fogK) * 0.4f + fogK * 0.6f;
    fogCol = mix(rgb(232, 236, 252), rgb(196, 214, 246), clampf(w[RAIN] + w[OVERCAST] * 0.5f, 0, 1));
    // lightning in a proper downpour: a double flicker every so often (game minutes)
    if (flashT > 0) flashT -= dt * 4;        // ~0.25 s per flash
    else if (rainK > 0.6f && (nextBolt -= dt) <= 0) { float q = h01(hash2((int)(t_ * 10), 4441)); flashT = 1; nextBolt = 9 + q * 20; audio::thunder(0.25f + q * 1.4f, 0.75f - q * 0.35f); }
}

void clearColor() {
    RGB base = rgb(26, 31, 51), c = mix(base, shade(fogCol, 0.85f), fogK);
    glClearColor(c.r / 255.f, c.g / 255.f, c.b / 255.f, 1);
}

void fogBegin(V3 eye, float px, float py, float pz) {
    fogOn = fogK > 0.02f;
    if (!fogOn) { glDisable(GL_FOG); return; }
    float d = len(eye - v3(px, py + 1, pz));
    // on screen the ground spans ~0.92d (bottom) .. ~1.25d (top); towers near the camera are closer than d
    float start = d * 1.06f, end = d * (2.3f + 2.5f * (1 - fogK));   // never fully opaque: a soft wash, colours stay punchy
    float col[4] = {fogCol.r / 255.f, fogCol.g / 255.f, fogCol.b / 255.f, 1};
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, start); glFogf(GL_FOG_END, end);
    glFogfv(GL_FOG_COLOR, col);
    glEnable(GL_FOG);
}
void afterGrade() {
    if (!fogOn) return;
    float black[4] = {0, 0, 0, 1};     // additive glows fade out in the fog instead of adding grey
    glFogfv(GL_FOG_COLOR, black);
}

// ---------------------------------------------------------------- textures
static void makeTextures() {
    static uint8_t px[64 * 64 * 4];
    // wet sheen: tileable value noise -> scattered puddles over a faint overall gloss (alpha only)
    auto vn = [](int x, int y, int g, int seed) {        // wrap-around value noise, g cells across 64 px
        float fx = x * g / 64.f, fy = y * g / 64.f; int ix = (int)fx, iy = (int)fy;
        float tx = smooth(fx - ix), ty = smooth(fy - iy);
        auto r = [&](int a, int b) { return (hash2(((a % g) + g) % g, ((b % g) + g) % g, seed) & 1023) / 1023.f; };
        return lerpf(lerpf(r(ix, iy), r(ix + 1, iy), tx), lerpf(r(ix, iy + 1), r(ix + 1, iy + 1), tx), ty);
    };
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        float n = vn(x, y, 4, 11) * 0.65f + vn(x, y, 8, 12) * 0.25f + vn(x, y, 16, 13) * 0.1f;
        float puddle = smooth((n - 0.7f) * 22);              // crisp-edged, comic-style puddles
        float a = clampf(0.08f + puddle * 0.4f, 0, 1);
        uint8_t *p = px + (y * 64 + x) * 4; p[0] = p[1] = p[2] = 255; p[3] = (uint8_t)(a * 255);
    }
    sheenTex = makeTexture(64, 64, px, true, true);
    // splash ring
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        float dx = x - 15.5f, dy = y - 15.5f, r = sqrtf(dx * dx + dy * dy) / 15.5f;
        float a = clampf(1 - fabsf(r - 0.78f) * 7, 0, 1) + clampf(0.35f - r, 0, 1) * 1.5f;
        uint8_t *p = px + (y * 32 + x) * 4; p[0] = p[1] = p[2] = 255; p[3] = (uint8_t)(clampf(a, 0, 1) * 255);
    }
    ringTex = makeTexture(32, 32, px, true, false);
}

static inline float pmod(float a, float m) { float r = fmodf(a, m); return r < 0 ? r + m : r; }
static inline float h01(uint32_t h) { return (h & 0xFFFF) / 65536.f; }
static void drawFlash() {   // white-violet sheet over the frame, flickering twice as it fades
    if (flashT <= 0) return;
    float f = flashT, k = (f > 0.72f ? 1.f : f > 0.55f ? 0.25f : f / 0.55f * 0.8f);
    begin2D(); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(200, 205, 255), (uint8_t)(150 * k));
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); end2D();
}

void drawWorld(const M4 &view) {
    if (rainK < 0.01f && wet < 0.02f) return;
    if (!sheenTex) makeTextures();
    static VtxVec v; v.clear();
    glEnable(GL_BLEND); glDepthMask(GL_FALSE);
    // ---- wet sheen on paved cells around the player (additive, before the grade so night dims it)
    if (wet > 0.02f) {
        int pcx = (int)floorf(P.x / 8), pcz = (int)floorf(P.z / 8);
        const float S = 1 / 26.f;
        for (int cz = pcz - 4; cz <= pcz + 4; cz++) for (int cx = pcx - 4; cx <= pcx + 4; cx++) {
            float x0 = cx * 8.f, z0 = cz * 8.f, x1 = x0 + 8, z1 = z0 + 8;
            uint8_t t = world::cellAt(x0 + 4, z0 + 4);
            if (t != world::C_ROAD && t != world::C_WALK && t != world::C_PLAZA && t != world::C_BRIDGE && t != world::C_PIER) continue;
            float xs[4] = {x0, x1, x1, x0}, zs[4] = {z1, z1, z0, z0};
            Vtx q[4];
            for (int k = 0; k < 4; k++) {
                float dx = xs[k] - P.x, dz = zs[k] - P.z, dd = sqrtf(dx * dx + dz * dz);
                float a = wet * (1 - smooth((dd - 12) / 20.f)) * 0.42f;
                float hx = xs[k] + (k == 0 || k == 3 ? .01f : -.01f), hz = zs[k] + (k < 2 ? -.01f : .01f);
                q[k] = {xs[k], world::height(hx, hz) + 0.05f, zs[k], xs[k] * S, zs[k] * S, 110, 165, 255, (uint8_t)(clampf(a, 0, 1) * 255)};
            }
            v.push_back(q[0]); v.push_back(q[1]); v.push_back(q[2]); v.push_back(q[0]); v.push_back(q[2]); v.push_back(q[3]);
        }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, sheenTex);
        drawArrays(v.data(), (int)v.size());
        v.clear();
    }
    if (rainK >= 0.01f) {
        // ---- splashes near the player
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBindTexture(GL_TEXTURE_2D, ringTex);
        int ns = (int)(90 * rainK);
        for (int k = 0; k < ns; k++) {
            float life = 0.4f + h01(hash2(k, 3)) * 0.2f, s = t_ / life + h01(hash2(k, 4));
            int cyc = (int)floorf(s); float f = s - cyc;
            uint32_t h = hash2(k, cyc, 9);
            float x = P.x + (h01(h) - 0.5f) * 30, z = P.z + (h01(h >> 16) - 0.5f) * 26;
            if (world::isWater(x, z)) continue;
            float y = world::height(x, z) + 0.09f, r = 0.15f + 0.55f * f;
            uint8_t a = (uint8_t)(235 * (1 - f) * clampf(rainK * 1.5f, 0, 1));
            Vtx q[4] = {{x - r, y, z + r, 0, 1, 235, 245, 255, a}, {x + r, y, z + r, 1, 1, 235, 245, 255, a},
                        {x + r, y, z - r, 1, 0, 235, 245, 255, a}, {x - r, y, z - r, 0, 0, 235, 245, 255, a}};
            v.push_back(q[0]); v.push_back(q[1]); v.push_back(q[2]); v.push_back(q[0]); v.push_back(q[2]); v.push_back(q[3]);
        }
        drawArrays(v.data(), (int)v.size());
        v.clear();
        glDisable(GL_TEXTURE_2D);
        // ---- streaks in a box around where the camera looks
        V3 r = {view.m[0], view.m[4], view.m[8]};
        V3 f = {-view.m[2], -view.m[6], -view.m[10]};
        V3 eye = {-(view.m[0] * view.m[12] + view.m[1] * view.m[13] + view.m[2] * view.m[14]),
                  -(view.m[4] * view.m[12] + view.m[5] * view.m[13] + view.m[6] * view.m[14]),
                  -(view.m[8] * view.m[12] + view.m[9] * view.m[13] + view.m[10] * view.m[14])};
        float gy = P.y, tt = f.y < -0.1f ? (eye.y - gy) / -f.y : 30;
        float ax = eye.x + f.x * tt, az = eye.z + f.z * tt;
        const float B = 52, L = 3.8f, WX = 0.28f, WZ = 0.1f;
        float H = clampf(eye.y - gy - 14, 6, 30);           // keep streaks well below the lens (no giant beams)
        V3 wv = r * 0.1f;                                   // bold, readable streaks
        int n = (int)(520 * clampf(rainK, 0, 1));
        for (int i = 0; i < n; i++) {
            float spd = 24 + h01(hash2(i, 1)) * 8, s = t_ * spd / H + h01(hash2(i, 2));
            int cyc = (int)floorf(s); float fr = s - cyc;
            uint32_t h = hash2(i, cyc, 77);
            float x = ax - B / 2 + pmod(h01(h) * B - ax + B / 2, B), z = az - B / 2 + pmod(h01(h >> 16) * B - az + B / 2, B);
            float y = gy + H * (1 - fr);
            V3 b = {x, y, z}, tp = {x + WX * L, y + L, z + WZ * L};
            uint8_t a = (uint8_t)(180 + (h >> 24) % 60);
            Vtx q[4] = {{b.x - wv.x, b.y - wv.y, b.z - wv.z, 0, 0, 225, 240, 255, a}, {b.x + wv.x, b.y + wv.y, b.z + wv.z, 0, 0, 225, 240, 255, a},
                        {tp.x + wv.x, tp.y + wv.y, tp.z + wv.z, 0, 0, 225, 240, 255, 0}, {tp.x - wv.x, tp.y - wv.y, tp.z - wv.z, 0, 0, 225, 240, 255, 0}};
            v.push_back(q[0]); v.push_back(q[1]); v.push_back(q[2]); v.push_back(q[0]); v.push_back(q[2]); v.push_back(q[3]);
        }
        drawArrays(v.data(), (int)v.size());
    }
    glDisable(GL_TEXTURE_2D);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static RGB wmul(RGB amb) {   // the weather's share of the multiply
    float dayK = clampf((amb.g - 128) / 127.f, 0, 1);       // weather darkens days more than nights
    RGB m = rgb(255, 255, 255);
    m = mix(m, rgb(204, 212, 236), w[OVERCAST]);
    m = mix(m, rgb(245, 224, 191), w[FOG]);
    m = mix(m, rgb(150, 172, 232), w[RAIN] * (0.12f + 0.88f * dayK));   // cool, saturated blue, not grey
    return m;
}
static inline RGB mul(RGB a, RGB b) { return rgb(a.r * b.r / 255, a.g * b.g / 255, a.b * b.b / 255); }
RGB grade(RGB amb) { return mul(amb, wmul(amb)); }

// ---------------------------------------------------------------- time-of-day grade
// One multiply pass over the frame, drawn as a coarse screen grid with per-vertex colour:
//   lo = the street around the player / bottom of the screen, hi = far away / top of the screen,
// plus a vignette. Golden hour, a hot-pink sunset, a purple dusk and an indigo night whose
// centre stays readable (the neon and lamps are added on top afterwards).
struct TodKey { float h; RGB lo, hi; float vig; };
static const TodKey TOD[] = {
    {0.0f,  {132, 134, 212}, { 66,  66, 150}, 0.42f},
    {4.6f,  {132, 134, 212}, { 66,  66, 150}, 0.42f},
    {5.6f,  {196, 166, 214}, {140, 112, 190}, 0.32f},   // pre-dawn violet
    {6.6f,  {255, 214, 192}, {255, 178, 140}, 0.22f},   // peach dawn
    {8.0f,  {255, 250, 238}, {240, 240, 255}, 0.12f},
    {10.5f, {255, 255, 255}, {255, 255, 255}, 0.0f},    // midday: no pass at all (bright, flat CTW daylight, zero fill cost)
    {16.2f, {255, 255, 255}, {255, 255, 255}, 0.0f},
    {17.4f, {255, 238, 196}, {255, 212, 162}, 0.16f},   // golden hour
    {18.6f, {255, 204, 150}, {255, 134, 78}, 0.22f},   // sunset, the colour of the bridge
    {19.6f, {212, 164, 184}, {168, 98, 116}, 0.30f},   // embers going out
    {21.0f, {132, 134, 212}, { 66,  66, 150}, 0.42f},
    {24.0f, {132, 134, 212}, { 66,  66, 150}, 0.42f},
};
static void todAt(float h, RGB &lo, RGB &hi, float &vig) {
    h = pmod(h, 24);
    int n = sizeof(TOD) / sizeof(TOD[0]), i = 0;
    while (i < n - 2 && h >= TOD[i + 1].h) i++;
    float k = smooth((h - TOD[i].h) / (TOD[i + 1].h - TOD[i].h));
    lo = mix(TOD[i].lo, TOD[i + 1].lo, k); hi = mix(TOD[i].hi, TOD[i + 1].hi, k);
    vig = lerpf(TOD[i].vig, TOD[i + 1].vig, k);
}
RGB todAmbient(float hour) { RGB lo, hi; float v; todAt(hour, lo, hi, v); return mix(lo, hi, 0.3f); }

static bool playerScreen(const M4 &view, float &sx, float &sy) {
    M4 pv = m4persp(38.f * PI / 180.f, (float)SCREEN_W / SCREEN_H, 2.f, 900.f) * view;
    float cw; V3 c = m4xform(pv, v3(P.x, P.y + 1, P.z), &cw);
    sx = SCREEN_W / 2.f; sy = SCREEN_H / 2.f;
    if (cw <= 0.1f) return false;
    sx = clampf((c.x / cw * 0.5f + 0.5f) * SCREEN_W, 0, SCREEN_W); sy = clampf((0.5f - c.y / cw * 0.5f) * SCREEN_H, 0, SCREEN_H);
    return true;
}

bool drawGrade(const M4 &view, float hour) {
    RGB lo, hi; float vig;
    todAt(hour, lo, hi, vig);
    RGB m = wmul(lo);
    lo = mul(lo, m); hi = mul(hi, mix(m, rgb(150, 166, 220), w[RAIN] * 0.5f));   // storms brood darker up top
    vig = clampf(vig + w[RAIN] * 0.1f + w[OVERCAST] * 0.04f - w[FOG] * 0.06f, 0, 0.6f);
    float psx, psy; playerScreen(view, psx, psy);
    // big soft cloud shadows sliding over the city by day, more of them when it's grey
    float dayK = clampf(std::min((hour - 7.f) / 1.5f, (18.5f - hour) / 1.5f), 0, 1), cover = clampf(0.5f + 0.5f * sinf(t_ * 0.012f + day * 2.1f), 0, 1);
    float cl = dayK * (w[CLEAR] * cover * 0.24f + w[OVERCAST] * 0.26f + w[RAIN] * 0.12f);
    V3 rt = {view.m[0], view.m[4], view.m[8]}, up = {view.m[1], view.m[5], view.m[9]}, fw = {-view.m[2], -view.m[6], -view.m[10]};
    V3 eye = {-(rt.x * view.m[12] + up.x * view.m[13] - fw.x * view.m[14]), -(rt.y * view.m[12] + up.y * view.m[13] - fw.y * view.m[14]), -(rt.z * view.m[12] + up.z * view.m[13] - fw.z * view.m[14])};
    float th = tanf(19.f * PI / 180.f), as = (float)SCREEN_W / SCREEN_H;
    auto cloudAt = [&](float x, float y) {
        V3 d = fw + rt * ((x / SCREEN_W * 2 - 1) * th * as) + up * ((1 - y / SCREEN_H * 2) * th);
        float t = d.y < -0.05f ? (eye.y - P.y) / -d.y : 400; if (t > 400) t = 400;
        float X = (eye.x + d.x * t - t_ * 3.2f) / 46.f, Z = (eye.z + d.z * t - t_ * 1.7f) / 46.f;
        int ix = (int)floorf(X), iz = (int)floorf(Z); float fx = smooth(X - ix), fz = smooth(Z - iz);
        auto r = [&](int a, int b) { return (hash2(a, b, 515) & 1023) / 1023.f; };
        float n = lerpf(lerpf(r(ix, iz), r(ix + 1, iz), fx), lerpf(r(ix, iz + 1), r(ix + 1, iz + 1), fx), fz);
        return smooth(clampf((n - 0.5f) * 5.f, 0, 1)); };
    const int GX = 20, GY = 12;
    static Vtx g[(GX + 1) * (GY + 1)]; static int tick = 0; static float lastX = -1e9f, lastZ = 0; bool jump = fabsf(eye.x - lastX) + fabsf(eye.z - lastZ) > 6; lastX = eye.x; lastZ = eye.z;
    if ((tick++ & 1) == 0 || jump) for (int j = 0; j <= GY; j++) for (int i = 0; i <= GX; i++) {
        float x = i * (float)SCREEN_W / GX, y = j * (float)SCREEN_H / GY;
        float vy = 1 - y / SCREEN_H;
        float dx = (x - psx) / SCREEN_W, dy = (y - psy) / SCREEN_H * 0.8f, rp = sqrtf(dx * dx + dy * dy);
        float k = smooth(clampf(0.5f * vy + 1.1f * rp - 0.12f, 0, 1));
        RGB c = mix(lo, hi, k);
        float ex = x / SCREEN_W * 2 - 1, ey = y / SCREEN_H * 2 - 1, e2 = (ex * ex + ey * ey) * 0.5f;   // 0 centre .. 1 corner
        float vf = 1 - vig * smooth((e2 - 0.18f) / 0.82f);
        if (cl > 0.02f) c = mul(c, mix(rgb(255, 255, 255), rgb(120, 126, 190), cl * 1.6f * cloudAt(x, y)));
        g[j * (GX + 1) + i] = {x, y, 0, 0, 0, (uint8_t)(c.r * vf), (uint8_t)(c.g * vf), (uint8_t)(c.b * vf), 255};
    }
    static VtxVec v; v.clear();
    for (int j = 0; j < GY; j++) for (int i = 0; i < GX; i++) {
        const Vtx &a = g[j * (GX + 1) + i], &b = g[j * (GX + 1) + i + 1], &c = g[(j + 1) * (GX + 1) + i + 1], &d = g[(j + 1) * (GX + 1) + i];
        auto white = [](const Vtx &q) { return q.r >= 254 && q.g >= 254 && q.b >= 254; };
        if (white(a) && white(b) && white(c) && white(d)) continue;      // identity: save the fill
        v.push_back(a); v.push_back(b); v.push_back(c); v.push_back(a); v.push_back(c); v.push_back(d);
    }
    if (v.empty()) return false;
    begin2D(); glBlendFunc(GL_DST_COLOR, GL_ZERO);
    drawArrays(v.data(), (int)v.size());
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    end2D();
    return true;
}

void drawHaze(const M4 &view, RGB amb) {
    glDisable(GL_FOG); fogOn = false;
    drawFlash();
    if (fogK < 0.02f) return;
    M4 pv = m4persp(38.f * PI / 180.f, (float)SCREEN_W / SCREEN_H, 2.f, 900.f) * view;
    float cw; V3 c = m4xform(pv, v3(P.x, P.y + 1, P.z), &cw);
    float sx = SCREEN_W / 2.f, sy = SCREEN_H / 2.f;
    if (cw > 0.1f) { sx = (c.x / cw * 0.5f + 0.5f) * SCREEN_W; sy = (0.5f - c.y / cw * 0.5f) * SCREEN_H; }
    sx = clampf(sx, 0, SCREEN_W); sy = clampf(sy, 0, SCREEN_H);
    RGB col = rgb(fogCol.r * amb.r / 255, fogCol.g * amb.g / 255, fogCol.b * amb.b / 255);
    const int SEG = 20, NR = 6;
    const float R[NR] = {0, 130, 230, 340, 480, 1150}, A[NR] = {0.03f, 0.03f, 0.28f, 0.58f, 0.85f, 1.f};
    float maxA = 0.5f * fogK;
    static VtxVec v; v.clear();
    auto vert = [&](int ring, int s) {
        float ang = s * 2 * PI / SEG;
        float wob = ring >= 2 ? 0.82f + 0.18f * sinf(ang * 3 + t_ * 0.11f + ring * 1.7f) * sinf(ang * 2 - t_ * 0.07f) : 1.f;
        float a = clampf(A[ring] * maxA * wob, 0, 1);
        return Vtx{sx + cosf(ang) * R[ring], sy + sinf(ang) * R[ring] * 0.78f, 0, 0, 0, col.r, col.g, col.b, (uint8_t)(a * 255)};
    };
    for (int ring = 0; ring < NR - 1; ring++) for (int s = 0; s < SEG; s++) {
        Vtx a = vert(ring, s), b = vert(ring, s + 1), cc = vert(ring + 1, s + 1), d = vert(ring + 1, s);
        if (ring == 0) { v.push_back(a); v.push_back(d); v.push_back(cc); continue; }
        v.push_back(a); v.push_back(d); v.push_back(cc); v.push_back(a); v.push_back(cc); v.push_back(b);
    }
    begin2D();
    drawArrays(v.data(), (int)v.size());
    end2D();
}

// ---------------------------------------------------------------- HUD icon
static void cloud(float cx, float cy, RGB c) {
    RGB o = rgb(20, 16, 14);
    circle2D(cx - 6, cy + 2, 7.5f, o, 255, 14); circle2D(cx + 1, cy - 2, 8.5f, o, 255, 14); circle2D(cx + 7, cy + 2, 6.5f, o, 255, 14);
    rect2D(cx - 7.5f, cy + 2, 16, 7.5f, o);
    circle2D(cx - 6, cy + 2, 6, c, 255, 14); circle2D(cx + 1, cy - 2, 7, c, 255, 14); circle2D(cx + 7, cy + 2, 5, c, 255, 14);
    rect2D(cx - 6, cy + 2, 13, 6, c);
}
void drawIcon(float rightX, float y) {
    float cx = rightX - 14, cy = y + 10;
    RGB o = rgb(20, 16, 14);
    bool night = minutes < 6 * 60 || minutes >= 19.5f * 60;
    int s = state();
    if (s == CLEAR) {
        if (night) {
            circle2D(cx, cy, 9.5f, o, 255, 18); circle2D(cx, cy, 8, rgb(240, 236, 200), 255, 18);
            circle2D(cx + 4, cy - 3, 6.5f, rgb(40, 44, 70), 255, 18);
        } else {
            for (int i = 0; i < 8; i++) { float a = i * PI / 4; circle2D(cx + cosf(a) * 11, cy + sinf(a) * 11, 3, o, 255, 8); }
            circle2D(cx, cy, 8.5f, o, 255, 18);
            for (int i = 0; i < 8; i++) { float a = i * PI / 4; circle2D(cx + cosf(a) * 11, cy + sinf(a) * 11, 1.8f, rgb(255, 205, 60), 255, 8); }
            circle2D(cx, cy, 7, rgb(255, 205, 60), 255, 18);
        }
    } else if (s == OVERCAST) {
        if (!night) { circle2D(cx + 6, cy - 5, 7, o, 255, 14); circle2D(cx + 6, cy - 5, 5.5f, rgb(255, 205, 60), 255, 14); }
        cloud(cx - 1, cy + 1, rgb(205, 210, 222));
    } else if (s == FOG) {
        for (int i = 0; i < 3; i++) {
            float w0 = i == 1 ? 18 : 22, x0 = cx - w0 / 2 + (i == 1 ? 2 : 0), yy = cy - 7 + i * 6;
            rect2D(x0 - 1.5f, yy - 1.5f, w0 + 3, 6, o);
            rect2D(x0, yy, w0, 3, rgb(215, 220, 230));
        }
    } else {
        cloud(cx, cy - 3, rgb(170, 178, 196));
        for (int i = 0; i < 3; i++) {
            float x = cx - 7 + i * 6, yy = cy + 8 + (i == 1 ? 2 : 0);
            rect2D(x - 1, yy - 1, 4, 8, o);
            rect2D(x, yy, 2, 6, rgb(110, 170, 255));
        }
    }
}

} // namespace weather
