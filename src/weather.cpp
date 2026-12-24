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
static int forced = -1; static bool mixed = false;
static float t_ = 0, coast = 0, coastT = 0, wet = 0;
static float fogK = 0, rainK = 0;         // derived each update
static RGB fogCol = {232, 236, 252};
static bool fogOn = false;
static const int WT = 256; static uint8_t wetH[WT * WT], wetG[WT * WT]; static float wetWas = -1;   // how high each spot of road stands, and how it glints; the wetness the picture was last made for
static GLuint sheenTex = 0, ringTex = 0, bankTex = 0;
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
// The sun comes up over the bay (east, +x), stands in the south (+z) at midday and goes down over the ocean. After dark it's the moon's turn.
void shadowDir(float &kx, float &kz) {
    const float h = minutes / 60.f; float a, k;
    if (h > 5.6f && h < 19.6f) { const float t = clampf((h - 6) / 13.f, 0, 1); a = lerpf(8, 122, t); k = std::min(2.f, 0.60f / (0.24f + 0.76f * sinf(PI * t))); }
    else { const float t = (h > 12 ? h - 19.6f : h + 4.4f) / 10; a = lerpf(26, 98, t); k = 0.78f; }
    a *= PI / 180; kx = -cosf(a) * k; kz = -sinf(a) * k;
}
float sun() {
    const float h = minutes / 60.f, up = clampf(std::min((h - 5.9f) / 0.9f, (19.4f - h) / 0.9f), 0, 1), moon = 0.40f * clampf(h > 12 ? h - 20.1f : 5.3f - h, 0, 1);
    return smooth(up) * (1 - clampf(w[RAIN] * 0.80f + w[OVERCAST] * 0.68f + w[FOG] * 0.74f, 0, 0.8f)) + moon * (1 - clampf(w[RAIN] * 0.6f + w[OVERCAST] * 0.6f + w[FOG] * 0.5f, 0, 0.6f));
}
void strike() { flashT = 1; }
void mixForTest(const float *v, float wt) { mixed = true; for (int i = 0; i < NSTATES; i++) w[i] = v[i]; wet = wt; }
float flash() { return flashT <= 0 ? 0 : flashT > 0.72f ? 1.f : flashT > 0.55f ? 0.2f : flashT / 0.55f * 0.7f; }
float fog() { return fogK; }
bool nearWater() { return coast > 0.002f; }
void seaTint(RGB &c, float &k) {   // it's a mirror: rose at sunset, ink at night, slate under cloud. (The time-of-day multiply still goes on top)
    static const struct { float h, k; RGB c; } K[] = {{0, 0.62f, {38, 62, 116}}, {4.8f, 0.62f, {38, 62, 116}}, {5.8f, 0.66f, {120, 112, 190}}, {6.7f, 0.62f, {178, 152, 250}}, {8, 0.25f, {150, 196, 236}}, {9.5f, 0, {120, 180, 220}}, {16, 0, {120, 180, 220}}, {17.3f, 0.40f, {146, 164, 246}}, {18.4f, 0.74f, {168, 116, 255}}, {19.3f, 0.74f, {150, 104, 226}}, {20.2f, 0.66f, {84, 82, 156}}, {21, 0.62f, {38, 62, 116}}, {24, 0.62f, {38, 62, 116}}};
    const float h = clampf(minutes / 60.f, 0, 23.99f); int i = 0; while (h >= K[i + 1].h) i++; const float t = smooth((h - K[i].h) / (K[i + 1].h - K[i].h)); c = mix(K[i].c, K[i + 1].c, t); k = lerpf(K[i].k, K[i + 1].k, t);
    const float g = clampf(w[RAIN] * 0.7f + w[OVERCAST] * 0.45f + w[FOG] * 0.4f, 0, 0.7f), day_ = clampf(std::min(h - 5.5f, 20 - h), 0.35f, 1); c = mix(c, shade(rgb(120, 146, 166), day_), k + g > 0 ? g / (k + g) : 0); k = clampf(k + g * (1 - k), 0, 0.85f);
}
float evening() {   // home from work, telly, bed. A few never sleep, and a few get up far too early
    static const float K[][2] = {{0, 0.52f}, {1, 0.34f}, {2.5f, 0.20f}, {4.5f, 0.16f}, {5.6f, 0.30f}, {6.6f, 0.34f}, {7.4f, 0}, {17.8f, 0}, {18.6f, 0.22f}, {19.5f, 0.58f}, {20.6f, 0.90f}, {21.8f, 0.94f}, {23, 0.72f}, {24, 0.52f}};
    const float h = clampf(minutes / 60.f, 0, 24); float v = 0; for (int i = 0; i < 13; i++) if (h >= K[i][0] && h <= K[i + 1][0]) v = lerpf(K[i][1], K[i + 1][1], (h - K[i][0]) / (K[i + 1][0] - K[i][0]));
    return clampf(v + gloom() * 0.28f, 0, 1);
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
    if (!mixed) for (int i = 0; i < NSTATES; i++) w[i] = approach(w[i], i == target ? 1.f : 0.f, step);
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
    if (!mixed) wet = rainK > 0.15f ? approach(wet, 1, dt / 22.f) : approach(wet, 0, dt / 360.f);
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
    // puddles: the alpha is how low the ground lies, so an alpha test at any level gives a clean-edged pool, and raising the water makes them grow
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        float n = vn(x, y, 4, 11) * 0.62f + vn(x, y, 8, 12) * 0.28f + vn(x, y, 16, 13) * 0.1f; const int d = (x * 2 + y) & 63; const float k = d > 40 && d < 47 ? 1.f : d > 51 && d < 54 ? 0.94f : 0.80f;   // a couple of slanting glints
        uint8_t *p = px + (y * 64 + x) * 4; p[0] = p[1] = p[2] = (uint8_t)(255 * k); p[3] = (uint8_t)(clampf(n, 0, 1) * 255);
    }
    // four times finer, smoothed, and kept: the street's low places and its glints. bakeWet() colours it in
    for (int y = 0; y < WT; y++) for (int x = 0; x < WT; x++) {
        const float fx = (x + 0.5f) / 4 - 0.5f + 64, fy = (y + 0.5f) / 4 - 0.5f + 64; const int ix = (int)fx, iy = (int)fy; const float tx = fx - ix, ty = fy - iy; auto P = [&](int a, int b, int c) { return (float)px[(((iy + b) & 63) * 64 + ((ix + a) & 63)) * 4 + c]; };
        const float h = lerpf(lerpf(P(0, 0, 3), P(1, 0, 3), tx), lerpf(P(0, 1, 3), P(1, 1, 3), tx), ty), k = lerpf(lerpf(P(0, 0, 0), P(1, 0, 0), tx), lerpf(P(0, 1, 0), P(1, 1, 0), tx), ty) / 255; wetH[y * WT + x] = (uint8_t)(h + 0.5f); wetG[y * WT + x] = (uint8_t)clampf((k - 0.80f) * 15 + 0.5f, 0, 3);
    }
    // a fog bank: thick in the middle, torn at the edges, gaps between
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        float n = vn(x, y, 2, 21) * 0.50f + vn(x, y, 4, 22) * 0.28f + vn(x, y, 8, 23) * 0.14f + vn(x, y, 16, 24) * 0.08f; uint8_t *p = px + (y * 64 + x) * 4; p[0] = p[1] = p[2] = 255; p[3] = (uint8_t)(255 * smooth(clampf((n - 0.36f) * 3.6f, 0, 1)));
    }
    bankTex = makeTexture(64, 64, px, true, true);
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
static void quad(VtxVec &v, const Vtx &a, const Vtx &b, const Vtx &c, const Vtx &d) { const Vtx q[6] = {a, b, c, a, c, d}; v.insert(v.end(), q, q + 6); }
static float gust() { return 0.5f + 0.5f * sinf(t_ * 0.41f) * sinf(t_ * 0.27f + 1.3f); }
// what the camera's pointed at on the ground
static void lookAt(const M4 &view, V3 &eye, float &ax, float &az) {
    V3 f = {-view.m[2], -view.m[6], -view.m[10]};
    eye = {-(view.m[0] * view.m[12] + view.m[1] * view.m[13] + view.m[2] * view.m[14]), -(view.m[4] * view.m[12] + view.m[5] * view.m[13] + view.m[6] * view.m[14]), -(view.m[8] * view.m[12] + view.m[9] * view.m[13] + view.m[10] * view.m[14])};
    float tt = f.y < -0.1f ? (eye.y - P.y) / -f.y : 30; ax = eye.x + f.x * tt; az = eye.z + f.z * tt;
}
// wet ground: tarmac and slabs go dark, then water stands in the low spots and holds a bit of sky
static void bakeWet() {   // the dark film, the bright lip of each puddle and the water in it, in one picture: laid down in one go instead of three
    static std::vector<uint32_t> px(WT * WT); wetWas = wet; const float level = lerpf(0.84f, 0.578f, smooth(wet)), dk = 92 * clampf(wet * 1.2f, 0, 1); uint32_t lut[4][256];
    for (int g = 0; g < 4; g++) for (int i = 0; i < 256; i++) {   // each layer over the last, worked out as if they'd been laid down one at a time
        const float k = 0.80f + g * 0.0667f, h = i / 255.f; float c[3] = {0, 0, 0}, T = 1; auto lay = [&](float r, float gr, float bl, float al) { const float q[3] = {r, gr, bl}; for (int j = 0; j < 3; j++) c[j] = c[j] * (1 - al) + q[j] * al; T *= 1 - al; };
        lay(12, 18, 44, dk / 255); if (h > level) lay(226 * k, 240 * k, 252 * k, h); if (h > level + 0.022f) lay(112 * k, 148 * k, 188 * k, h); const float A = std::max(0.004f, 1 - T); lut[g][i] = (uint32_t)std::min(255.f, c[0] / A) | (uint32_t)std::min(255.f, c[1] / A) << 8 | (uint32_t)std::min(255.f, c[2] / A) << 16 | (uint32_t)(A * 255 + 0.5f) << 24;
    }
    for (int i = 0; i < WT * WT; i++) px[i] = lut[wetG[i]][wetH[i]];
    if (!sheenTex) sheenTex = makeTexture(WT, WT, px.data(), true, true); else { glBindTexture(GL_TEXTURE_2D, sheenTex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, WT, WT, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); }
}
static void drawWet(VtxVec &v) {
    if (!sheenTex || fabsf(wet - wetWas) > 0.035f || (wet >= 0.999f && wetWas < 0.999f)) bakeWet();
    static VtxVec pool; v.clear(); pool.clear(); float a0 = P.x - 48, b0 = P.z - 48, a1 = P.x + 48, b1 = P.z + 48, x, z, X, Z; if (cull::groundRect(P.y - 2, P.y + 2, x, z, X, Z)) { a0 = std::max(P.x - 88, x); b0 = std::max(P.z - 88, z); a1 = std::min(P.x + 88, X); b1 = std::min(P.z + 88, Z); }
    const float S = 1 / 18.f; const uint8_t dk = (uint8_t)(92 * clampf(wet * 1.2f, 0, 1));
    for (int cz = (int)floorf(b0 / 8); cz <= (int)floorf(b1 / 8); cz++) for (int cx = (int)floorf(a0 / 8); cx <= (int)floorf(a1 / 8); cx++) {
        const float x0 = cx * 8.f, z0 = cz * 8.f, x1 = x0 + 8, z1 = z0 + 8; const uint8_t t = world::cellAt(x0 + 4, z0 + 4); if (t != world::C_ROAD && t != world::C_DRIVE && t != world::C_WALK && t != world::C_PLAZA && t != world::C_BRIDGE && t != world::C_PIER) continue;
        if (cull::on && !cull::box(x0, P.y - 40, z0, x1, P.y + 40, z1)) continue;
        const float xs[4] = {x0, x1, x1, x0}, zs[4] = {z1, z1, z0, z0}; Vtx q[4]; float lo = 1e9f, hi = -1e9f; for (int k = 0; k < 4; k++) { float y = world::height(xs[k] + (k == 0 || k == 3 ? .01f : -.01f), zs[k] + (k < 2 ? -.01f : .01f)); lo = std::min(lo, y); hi = std::max(hi, y); q[k] = {xs[k], y + 0.12f, zs[k], xs[k] * S, zs[k] * S, 255, 255, 255, 255}; }
        if (hi - lo <= 0.7f) { quad(pool, q[0], q[1], q[2], q[3]); continue; }   // it runs off the hills: only the film there
        for (auto &p : q) { p.r = 12; p.g = 18; p.b = 44; p.a = dk; } quad(v, q[0], q[1], q[2], q[3]);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_TEXTURE_2D); drawArrays(v.data(), (int)v.size()); glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, sheenTex); drawArrays(pool.data(), (int)pool.size()); v.clear();
}
// tyres throw it back up
static void drawSpray(VtxVec &v) {
    for (auto &c : cars) {
        const float dx = c.x - P.x, dz = c.z - P.z, sp = carSpeed(c); if (fabsf(sp) < 7 || dx * dx + dz * dz > 70 * 70 || c.y > world::height(c.x, c.z) + 0.6f) continue;
        const CarType &t = CAR_TYPES[c.type]; const float s = sp > 0 ? 1.f : -1.f, fx = sinf(c.h) * s, fz = cosf(c.h) * s, rx = cosf(c.h), rz = -sinf(c.h), L = t.len * 0.36f, W = t.wid * 0.42f, len_ = std::min(5.5f, fabsf(sp) * 0.17f); const uint8_t a = (uint8_t)(clampf(wet * 1.3f, 0, 1) * clampf((fabsf(sp) - 7) / 9, 0, 1) * 150);
        for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 2; k++) {
            const float j = h01(hash2((int)(t_ * 24) + k * 7, c.id + e)), bx = c.x - fx * L + rx * W * e, bz = c.z - fz * L + rz * W * e, l = len_ * (0.7f + 0.5f * j) * (k ? 0.6f : 1), w0 = 0.16f, w1 = 0.5f + 0.5f * j, o = e * (0.3f + 0.4f * j); const float y = c.y + 0.12f, y1 = c.y + 0.35f + 0.6f * j; const float ex = bx - fx * l + rx * o, ez = bz - fz * l + rz * o;
            quad(v, {bx - rx * w0, y, bz - rz * w0, 0, 0, 216, 230, 242, a}, {bx + rx * w0, y, bz + rz * w0, 0, 0, 216, 230, 242, a}, {ex + rx * w1, y1, ez + rz * w1, 0, 0, 216, 230, 242, 0}, {ex - rx * w1, y1, ez - rz * w1, 0, 0, 216, 230, 242, 0});
        }
    }
}
// leaves, receipts, a page of somebody's screenplay
static void drawScraps(VtxVec &v, float ax, float az) {
    const float blow = clampf(w[OVERCAST] * 0.9f + w[RAIN] * 0.5f + w[CLEAR] * 0.4f + w[FOG] * 0.1f, 0, 1), g = gust(); const int n = (int)(16 * blow * clampf(g * 1.6f - 0.35f, 0, 1) + 0.5f); if (!n) return;
    static float run = 0, last = 0; run += clampf(t_ - last, 0, 0.1f) * (1.5f + 5.5f * g); last = t_; const float B = 64; static const RGB C[6] = {rgb(232, 132, 48), rgb(214, 176, 60), rgb(110, 160, 70), rgb(240, 236, 222), rgb(240, 236, 222), rgb(196, 92, 60)};
    for (int i = 0; i < n; i++) {
        const uint32_t h = hash2(i, 611); const float sp = 0.7f + 0.6f * h01(h >> 8), x = ax - B / 2 + pmod(h01(h) * B + run * sp - ax + B / 2, B), z = az - B / 2 + pmod(h01(h >> 16) * B + run * sp * 0.42f + 2.5f * sinf(run * 0.23f + i) - az + B / 2, B); if (world::isWater(x, z)) continue;
        const float hop = fabsf(sinf(run * 0.55f * sp + i * 1.7f)), y = world::height(x, z) + 0.16f + hop * hop * 1.1f, a = run * 0.8f * sp + i * 2.1f, r = (i % 6 == 3 || i % 6 == 4) ? 0.34f : 0.19f, c = cosf(a) * r, s = sinf(a) * r, tip = sinf(a * 1.7f) * r * 0.8f; RGB k = C[i % 6]; if (sinf(a * 1.7f) < 0) k = shade(k, 0.82f);
        quad(v, {x - c, y - tip, z - s, 0, 0, k.r, k.g, k.b, 255}, {x + s * 0.7f, y, z - c * 0.7f, 0, 0, k.r, k.g, k.b, 255}, {x + c, y + tip, z + s, 0, 0, k.r, k.g, k.b, 255}, {x - s * 0.7f, y, z + c * 0.7f, 0, 0, k.r, k.g, k.b, 255});
    }
}
// the fog off the bay: two banks of it at different heights, sliding between the buildings. It thins out round you so you can always see
static void drawBanks(VtxVec &v, float ax, float az) {
    const float k = clampf(w[FOG] * (0.85f + 0.3f * coast) + coast * 0.25f * w[OVERCAST] + w[RAIN] * 0.16f, 0, 1); if (k < 0.03f) return;
    const int N = 14; const float C = 13; static Vtx g[N + 1][N + 1]; glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, bankTex); const float ox = floorf(ax / C) * C, oz = floorf(az / C) * C;
    const bool thin = w[FOG] < 0.08f && coast * w[OVERCAST] < 0.3f;   // rain alone: a breath of it, and one layer does
    for (int layer = thin ? 1 : 0; layer < 2; layer++) {
        const float y = P.y + (layer ? 13.5f : 6.0f), sc = layer ? 1 / 74.f : 1 / 52.f, du = -t_ * (layer ? 0.030f : 0.021f), dv = t_ * (layer ? 0.006f : -0.009f), A = thin ? 330 : layer ? 205 : 235;
        for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) {
            const float x = ox + (i - N / 2) * C, z = oz + (j - N / 2) * C, dx = x - P.x, dz = z - P.z, d = sqrtf(dx * dx + dz * dz), e = std::max(fabsf(x - ax), fabsf(z - az)) / (C * N / 2); const float a = A * k * (0.30f + 0.70f * smooth(clampf((d - 7) / 20, 0, 1))) * (1 - smooth(clampf((e - 0.7f) / 0.28f, 0, 1)));
            g[j][i] = {x, y, z, x * sc + du, z * sc + dv, 236, 241, 250, (uint8_t)a};
        }
        for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) if (std::max(std::max(g[j][i].a, g[j][i + 1].a), std::max(g[j + 1][i + 1].a, g[j + 1][i].a)) > (thin ? 5 : 0)) quad(v, g[j + 1][i], g[j + 1][i + 1], g[j][i + 1], g[j][i]);
        drawArrays(v.data(), (int)v.size()); v.clear();
    }
    glDisable(GL_TEXTURE_2D);
}

void drawWorld(const M4 &view) {
    if (!ringTex) makeTextures();
    static VtxVec v; v.clear(); V3 eye; float ax, az; lookAt(view, eye, ax, az);
    glEnable(GL_BLEND); glDepthMask(GL_FALSE);
    if (wet > 0.02f) { drawWet(v); glDisable(GL_TEXTURE_2D); drawSpray(v); }
    drawScraps(v, ax, az); glDisable(GL_TEXTURE_2D); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); drawArrays(v.data(), (int)v.size()); v.clear();
    if (rainK >= 0.01f) {
        // ---- splashes near the player
        glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, ringTex);
        int ns = (int)(110 * rainK);
        for (int k = 0; k < ns; k++) {
            float life = 0.36f + h01(hash2(k, 3)) * 0.2f, s = t_ / life + h01(hash2(k, 4));
            int cyc = (int)floorf(s); float f = s - cyc;
            uint32_t h = hash2(k, cyc, 9);
            float x = ax + (h01(h) - 0.5f) * 40, z = az + (h01(h >> 16) - 0.5f) * 34;
            if (world::isWater(x, z)) continue;
            float y = world::height(x, z) + 0.12f, r = 0.10f + 0.46f * f;
            uint8_t a = (uint8_t)(210 * (1 - f) * clampf(rainK * 1.5f, 0, 1));
            quad(v, {x - r, y, z + r, 0, 1, 235, 245, 255, a}, {x + r, y, z + r, 1, 1, 235, 245, 255, a}, {x + r, y, z - r, 1, 0, 235, 245, 255, a}, {x - r, y, z - r, 0, 0, 235, 245, 255, a});
        }
        drawArrays(v.data(), (int)v.size());
        v.clear();
        glDisable(GL_TEXTURE_2D);
        // ---- streaks in a box around where the camera looks. It leans with the wind
        V3 r = {view.m[0], view.m[4], view.m[8]};
        const float gy = P.y, B = 52, g = gust(), WX = 0.12f + 0.34f * g, WZ = 0.05f + 0.12f * g;
        float H = clampf(eye.y - gy - 14, 6, 30);           // keep streaks well below the lens (no giant beams)
        const int MAX = 680, n = (int)(MAX * clampf(rainK, 0, 1)); struct Drop { float spd, off, x, z; int cyc; uint8_t a; }; static Drop D[MAX]; static LeanVtx o[MAX * 4]; static uint16_t ix[MAX * 6]; static bool made = false;
        if (!made) { made = true; for (int i = 0; i < MAX; i++) { D[i].spd = h01(hash2(i, 1)) * 8; D[i].off = h01(hash2(i, 2)); D[i].cyc = -1; const int q[6] = {0, 1, 2, 0, 2, 3}; for (int k = 0; k < 6; k++) ix[i * 6 + k] = (uint16_t)(i * 4 + q[k]); } }
        const float bx0 = ax - B / 2, bz0 = az - B / 2, top = gy + H; for (int i = 0; i < n; i++) {
            const bool big = i % 4 == 0; Drop &d = D[i]; const float L = big ? 3.9f : 2.5f, s = t_ * ((big ? 27 : 21) + d.spd) / H + d.off; const int cyc = (int)s; const float fr = s - cyc;
            if (cyc != d.cyc) { d.cyc = cyc; const uint32_t h = hash2(i, cyc, 77); d.x = h01(h) * B; d.z = h01(h >> 16) * B; d.a = (uint8_t)((big ? 150 : 105) + (h >> 24) % 60); }
            float x = d.x - bx0, z = d.z - bz0; x -= floorf(x * (1 / B)) * B; z -= floorf(z * (1 / B)) * B; const float y = top - H * fr, k = big ? 0.075f : 0.045f, wx = r.x * k, wy = r.y * k, wz = r.z * k;
            const float px = bx0 + x + WX * (top - y), pz = bz0 + z + WZ * (top - y), qx = px + WX * L, qy = y + L, qz = pz + WZ * L; LeanVtx *q = o + i * 4;
            q[0] = {px - wx, y - wy, pz - wz, 225, 240, 255, d.a}; q[1] = {px + wx, y + wy, pz + wz, 225, 240, 255, d.a}; q[2] = {qx + wx, qy + wy, qz + wz, 225, 240, 255, 0}; q[3] = {qx - wx, qy - wy, qz - wz, 225, 240, 255, 0};
        }
        drawIndexed(o, n * 4, ix, n * 6);
    }
    drawBanks(v, ax, az);
    glDisable(GL_TEXTURE_2D);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

static RGB wmul(RGB amb) {   // the weather's share of the multiply
    const float dayK = clampf((amb.g - 128) / 127.f, 0, 1), h = minutes / 60.f, low = clampf(1 - std::min(fabsf(h - 6.8f), fabsf(h - 18.4f)) / 1.8f, 0, 1);       // weather darkens days more than nights
    RGB m = rgb(255, 255, 255);
    m = mix(m, rgb(208, 216, 234), w[OVERCAST]);
    m = mix(m, mix(rgb(226, 234, 244), rgb(252, 226, 196), low), w[FOG]);   // white fog, except when the sun's low enough to get into it
    m = mix(m, rgb(166, 184, 226), w[RAIN] * (0.14f + 0.86f * dayK));   // cool, saturated blue, not grey
    return m;
}
static RGB dull(RGB c, float k) { const float L = c.r * 0.3f + c.g * 0.59f + c.b * 0.11f; return mix(c, rgb((int)std::min(255.f, L * 0.97f), (int)L, (int)std::min(255.f, L * 1.06f)), k); }   // no sunset behind a wall of cloud
static inline RGB mul(RGB a, RGB b) { return rgb(a.r * b.r / 255, a.g * b.g / 255, a.b * b.b / 255); }
RGB grade(RGB amb) { return mul(amb, wmul(amb)); }

// ---------------------------------------------------------------- time-of-day grade
// One multiply pass over the frame, drawn as a coarse screen grid with per-vertex colour:
//   lo = the street around the player / bottom of the screen, hi = far away / top of the screen,
// plus a vignette. Golden hour, a hot-pink sunset, a purple dusk and an indigo night whose
// centre stays readable (the neon and lamps are added on top afterwards).
struct TodKey { float h; RGB lo, hi, sh; float vig; };   // sh: the light in the shade, which comes off the sky and is always bluer than the sun's
static const TodKey TOD[] = {
    {0.0f,  {114, 119, 196}, { 64,  68, 148}, { 95, 100, 178}, 0.40f},   // moonlight: dark enough for the lamps to matter
    {4.6f,  {114, 119, 196}, { 64,  68, 148}, { 95, 100, 178}, 0.40f},
    {5.6f,  {176, 152, 208}, {128, 108, 188}, {150, 134, 200}, 0.30f},   // pre-dawn violet
    {6.6f,  {255, 214, 190}, {255, 186, 150}, {170, 166, 220}, 0.20f},   // peach dawn, blue shade
    {8.0f,  {255, 250, 236}, {250, 244, 246}, {176, 184, 226}, 0.08f},
    {10.5f, {255, 255, 255}, {255, 255, 255}, {184, 190, 224}, 0.0f},    // midday: the sunny side is left alone (bright, flat CTW daylight, zero fill cost)
    {16.0f, {255, 255, 255}, {255, 255, 255}, {184, 188, 224}, 0.0f},
    {17.3f, {255, 236, 190}, {255, 216, 160}, {180, 168, 216}, 0.12f},   // golden hour: honey in the sun, violet out of it
    {18.4f, {255, 208, 146}, {255, 152,  92}, {166, 142, 206}, 0.18f},   // sunset, the colour of the bridge
    {19.3f, {236, 162, 150}, {204, 106, 118}, {174, 134, 186}, 0.26f},   // embers going out
    {20.1f, {160, 134, 198}, {110,  86, 162}, {142, 124, 192}, 0.33f},   // blue hour
    {21.0f, {114, 119, 196}, { 64,  68, 148}, { 95, 100, 178}, 0.40f},
    {24.0f, {114, 119, 196}, { 64,  68, 148}, { 95, 100, 178}, 0.40f},
};
static void todAt(float h, RGB &lo, RGB &hi, float &vig, RGB *sh = nullptr) {
    h = pmod(h, 24);
    int n = sizeof(TOD) / sizeof(TOD[0]), i = 0;
    while (i < n - 2 && h >= TOD[i + 1].h) i++;
    float k = smooth((h - TOD[i].h) / (TOD[i + 1].h - TOD[i].h));
    lo = mix(TOD[i].lo, TOD[i + 1].lo, k); hi = mix(TOD[i].hi, TOD[i + 1].hi, k);
    vig = lerpf(TOD[i].vig, TOD[i + 1].vig, k); if (sh) *sh = mix(TOD[i].sh, TOD[i + 1].sh, k);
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
    RGB lo, hi, sh; float vig;
    todAt(hour, lo, hi, vig, &sh); { const float d = clampf(w[OVERCAST] * 0.6f + w[RAIN] * 0.75f + w[FOG] * 0.35f, 0, 0.8f) * (hour > 5 && hour < 20.4f ? 1.f : 0.3f); lo = dull(lo, d); hi = dull(hi, d); }
    RGB m = wmul(lo);
    lo = mul(lo, m); hi = mul(hi, mix(m, rgb(160, 174, 222), w[RAIN] * 0.5f));   // storms brood darker up top
    const float bolt = flash(), hard = clampf(sun(), 0, 1); if (bolt > 0) { lo = mix(lo, rgb(236, 240, 255), bolt * 0.92f); hi = mix(hi, rgb(214, 222, 255), bolt * 0.92f); }   // lightning: for an instant it's day, and every shadow is black
    const float lum0 = 1.f / std::max(1.f, lo.r * 0.3f + lo.g * 0.59f + lo.b * 0.11f); sh = mul(sh, m); if (bolt > 0) sh = mix(sh, rgb(84, 86, 140), bolt); const float hk = std::max(hard, bolt); const bool two = hard > 0.04f;
    vig = clampf(vig + w[RAIN] * 0.1f + w[OVERCAST] * 0.04f - w[FOG] * 0.06f, 0, 0.6f) * (1 - bolt * 0.7f);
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
        static int wx = 1 << 30, wz = 0; static float c4[4]; if (ix != wx || iz != wz) { wx = ix; wz = iz; for (int k = 0; k < 4; k++) c4[k] = (hash2(ix + (k & 1), iz + (k >> 1), 515) & 1023) / 1023.f; }   // the next point along is nearly always in the same patch of sky
        float n = lerpf(lerpf(c4[0], c4[1], fx), lerpf(c4[2], c4[3], fx), fz);
        return smooth(clampf((n - 0.5f) * 5.f, 0, 1)); };
    const int GX = 20, GY = 12;
    static Vtx g[(GX + 1) * (GY + 1)], gs[(GX + 1) * (GY + 1)]; static int tick = 0; static float lastX = -1e9f, lastZ = 0; bool jump = fabsf(eye.x - lastX) + fabsf(eye.z - lastZ) > 6; lastX = eye.x; lastZ = eye.z;
    if ((tick++ & 1) == 0 || jump) for (int j = 0; j <= GY; j++) for (int i = 0; i <= GX; i++) {
        float x = i * (float)SCREEN_W / GX, y = j * (float)SCREEN_H / GY;
        float vy = 1 - y / SCREEN_H;
        float dx = (x - psx) / SCREEN_W, dy = (y - psy) / SCREEN_H * 0.8f, rp = sqrtf(dx * dx + dy * dy);
        float k = smooth(clampf(0.5f * vy + 1.1f * rp - 0.12f, 0, 1));
        float cr = lerpf(lo.r, hi.r, k), cg = lerpf(lo.g, hi.g, k), cb = lerpf(lo.b, hi.b, k);
        float ex = x / SCREEN_W * 2 - 1, ey = y / SCREEN_H * 2 - 1, e2 = (ex * ex + ey * ey) * 0.5f;   // 0 centre .. 1 corner
        float vf = 1 - vig * smooth((e2 - 0.18f) / 0.82f);
        if (cl > 0.02f) { const float q = cl * 1.6f * cloudAt(x, y); cr *= 1 - q * (135 / 255.f); cg *= 1 - q * (129 / 255.f); cb *= 1 - q * (65 / 255.f); }
        g[j * (GX + 1) + i] = {x, y, 0, 0, 0, (uint8_t)(cr * vf), (uint8_t)(cg * vf), (uint8_t)(cb * vf), 255};
        if (two) { Vtx &q = gs[j * (GX + 1) + i]; q = g[j * (GX + 1) + i]; const float k = (q.r * 0.3f + q.g * 0.59f + q.b * 0.11f) * lum0; q.r = (uint8_t)std::min(255.f, lerpf(q.r, sh.r * k, hk)); q.g = (uint8_t)std::min(255.f, lerpf(q.g, sh.g * k, hk)); q.b = (uint8_t)std::min(255.f, lerpf(q.b, sh.b * k, hk)); }
    }
    static VtxVec v, vs; v.clear(); vs.clear(); v.reserve(GX * GY * 6); vs.reserve(GX * GY * 6);
    for (int j = 0; j < GY; j++) for (int i = 0; i < GX; i++) {
        const Vtx &a = g[j * (GX + 1) + i], &b = g[j * (GX + 1) + i + 1], &c = g[(j + 1) * (GX + 1) + i + 1], &d = g[(j + 1) * (GX + 1) + i];
        if (two) { const Vtx *G = gs; const int k = j * (GX + 1) + i; quad(vs, G[k], G[k + 1], G[k + GX + 2], G[k + GX + 1]); }
        auto white = [](const Vtx &q) { return q.r >= 254 && q.g >= 254 && q.b >= 254; };
        if (white(a) && white(b) && white(c) && white(d)) continue;      // identity: save the fill
        v.push_back(a); v.push_back(b); v.push_back(c); v.push_back(a); v.push_back(c); v.push_back(d);
    }
    if (v.empty() && vs.empty()) return false;
    begin2D(); glBlendFunc(GL_DST_COLOR, GL_ZERO);
    if (two) {   // the sun and the shade each get their own colour: whatever stands where the city's shadows fell is in the shade too
        glEnable(GL_STENCIL_TEST); glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP); glStencilFunc(GL_NOTEQUAL, 0, 0xFF); drawArrays(vs.data(), (int)vs.size()); sfSync(); glStencilFunc(GL_EQUAL, 0, 0xFF);
    }
    drawArrays(v.data(), (int)v.size()); sfSync(); if (two) glDisable(GL_STENCIL_TEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    end2D();
    return true;
}

void drawHaze(const M4 &view, RGB amb) {
    glDisable(GL_FOG); fogOn = false;
    if (fogK < 0.02f) return;
    M4 pv = m4persp(38.f * PI / 180.f, (float)SCREEN_W / SCREEN_H, 2.f, 900.f) * view;
    float cw; V3 c = m4xform(pv, v3(P.x, P.y + 1, P.z), &cw);
    float sx = SCREEN_W / 2.f, sy = SCREEN_H / 2.f;
    if (cw > 0.1f) { sx = (c.x / cw * 0.5f + 0.5f) * SCREEN_W; sy = (0.5f - c.y / cw * 0.5f) * SCREEN_H; }
    sx = clampf(sx, 0, SCREEN_W); sy = clampf(sy, 0, SCREEN_H);
    RGB col = rgb(fogCol.r * amb.r / 255, fogCol.g * amb.g / 255, fogCol.b * amb.b / 255);
    const int SEG = 20, NR = 6;
    const float R[NR] = {0, 130, 230, 340, 480, 1150}, A[NR] = {0.03f, 0.03f, 0.28f, 0.58f, 0.85f, 1.f};
    float maxA = 0.34f * fogK;
    static VtxVec v; v.clear();
    auto vert = [&](int ring, int s) {
        float ang = s * 2 * PI / SEG;
        float wob = ring >= 2 ? 0.82f + 0.18f * sinf(ang * 3 + t_ * 0.11f + ring * 1.7f) * sinf(ang * 2 - t_ * 0.07f) : 1.f;
        float a = clampf(A[ring] * maxA * wob, 0, 1);
        return Vtx{sx + cosf(ang) * R[ring], sy + sinf(ang) * R[ring] * 0.78f, 0, 0, 0, col.r, col.g, col.b, (uint8_t)(a * 255)};
    };
    Vtx G[NR][SEG + 1]; for (int r = 0; r < NR; r++) { for (int s = 0; s < SEG; s++) G[r][s] = vert(r, s); G[r][SEG] = G[r][0]; }
    for (int ring = 0; ring < NR - 1; ring++) for (int s = 0; s < SEG; s++) {
        const Vtx &a = G[ring][s], &b = G[ring][s + 1], &cc = G[ring + 1][s + 1], &d = G[ring + 1][s];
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
