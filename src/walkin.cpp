// The three of them, in a line, half speed, with the music up. It stops on each of them long enough to tell you who you're dealing with.
// Story only: walkin::start() finds a clear bit of sidewalk by wherever you say, puts them on it and gives the city back when it's done.
#include "act.h"
#include "hud.h"
#include "audio.h"
#include "cast.h"
#include "walkin.h"
void centreCamera(); void cut();
namespace walkin {
static bool on_ = false, live = true, forced = false; static float T = 0, gone = 0, sx = 0, sz = 0, sh = 0; static Show show; static void (*after)() = 0; static int shot = -1; static float flash = 0, shotT = 0; static int nStand = 0; static struct { float x, z; uint32_t look; float said; } stand[6];
bool on() { return on_; }
void autoStart(bool a) { live = a; }
static float at(int w) { return w == 0 ? 0.f : w == 1 ? 1.25f : -1.25f; }   // Neato in the middle, half a step ahead
static V3 spot(int w) { const float f = gone + (w ? -0.55f : 0), s = at(w); const float x = sx + sinf(sh) * f + cosf(sh) * s, z = sz + cosf(sh) * f - sinf(sh) * s; return {x, world::height(x, z), z}; }
static bool clear_(float x, float z, float h, float l) {   // room for three, and for a camera out in front
    const float y0 = world::height(x, z); for (float d = -1; d < l; d += 0.8f) for (int s = -1; s <= 1; s++) { const float X = x + sinf(h) * d + cosf(h) * s * 1.3f, Z = z + cosf(h) * d - sinf(h) * s * 1.3f; float px, pz; const int c = world::cellAt(X, Z); if (c == world::C_ROAD && s == 0) return false; if (world::isWater(X, Z) || fabsf(world::height(X, Z) - y0) > 1.6f || world::collide(X, Z, 0.35f, 0.7f, world::height(X, Z), px, pz)) return false; for (auto &q : cars) if (fabsf(q.x - X) < 2.2f && fabsf(q.z - Z) < 2.2f) return false; }
    return true;
}
static bool sees(V3 e, V3 a) { if (e.y < world::height(e.x, e.z) + 0.8f) return false; for (int i = 0; i < 9; i++) { const float t = i / 10.f; if (world::blocksShot(e.x + (a.x - e.x) * t, e.z + (a.z - e.z) * t, e.y + (a.y - e.y) * t)) return false; } return true; }
static void frame(int k, float t, V3 &e, V3 &a);
bool start(const Show &q, float x, float z, void (*then)()) {
    if (!(live || forced)) { if (then) then(); return false; } float best = 1e9f, bx = 0, bz = 0, bh = 0; bool ok = false; const float L = 9.5f;
    for (int ring = 0; ring < 7; ring++) for (int k = 0; k < (ring ? 12 : 1); k++) for (int d = 0; d < 8; d++) {   // the nearest bit of sidewalk that takes them
        const float r = ring * 2.5f, a = k * PI / 6, h = d * PI / 4, X = x + sinf(a) * r - sinf(h) * 5, Z = z + cosf(a) * r - cosf(h) * 5, cost = r + (d & 1 ? 3 : 0) + 2.f * fabsf(wrapAngle(h - 1.57f)) * 0.3f; if (cost >= best || !clear_(X, Z, h, L)) continue;
        sx = X; sz = Z; sh = h; gone = 2; V3 e, f; frame(0, 0.5f, e, f); if (!sees(e, f)) continue; frame(1, 0.2f, e, f); if (!sees(e, f)) continue; best = cost; ok = true; bx = X; bz = Z; bh = h; }
    if (!ok) { if (then) then(); return false; }
    show = q; sx = bx; sz = bz; sh = bh; T = 0; gone = 0; shot = -1; after = then; on_ = true; flash = 0; P.crouch = false; weapons::inv.cur = weapons::W_FISTS; audio::club(1);
    for (size_t i = 0; i < peds::list.size();) { const Ped &p = peds::list[i]; const float dx = p.x - sx, dz = p.z - sz, f = dx * sinf(sh) + dz * cosf(sh), s = dx * cosf(sh) - dz * sinf(sh); if (p.ev != 2 && !p.cop && f > -9 && f < 22 && fabsf(s) < 5.5f) peds::list.erase(peds::list.begin() + i); else i++; }   // clear the sidewalk
    nStand = 0; if (q.greet) for (int i = 0; i < 6; i++) { const float f = 3.2f + i * 1.7f, s = (i & 1 ? 3.9f : -3.9f), X = sx + sinf(sh) * f + cosf(sh) * s, Z = sz + cosf(sh) * f - sinf(sh) * s; float px, pz; if (world::collide(X, Z, 0.35f, 0.7f, world::height(X, Z), px, pz)) continue; stand[nStand++] = {X, Z, 0x51A3u + i * 7919u, -1}; }
    plat_log("walk-in: %s", show.title); return true;
}
// how long each shot runs: all three; one each; round the side between them; and off they go
enum { S_ALL, S_V, S_N, S_M, S_OFF, NS }; static const float LEN[NS] = {2.3f, 1.45f, 1.45f, 1.7f, 3.0f}; static const int WHOSE[NS] = {-1, 2, 1, 0, -1};
static void frame(int k, float t, V3 &e, V3 &a) {
    const V3 f = {sinf(sh), 0, cosf(sh)}, r = {cosf(sh), 0, -sinf(sh)}, u = {0, 1, 0}; float d = 5;
    if (k == S_ALL) { const V3 c = spot(0); d = 9.6f - t * 0.6f; e = c + f * d + r * (1.0f - t * 0.5f); a = c + u * 1.85f; }
    else if (k == S_OFF) { const V3 c = spot(0); d = 7.6f + t * 0.9f; e = c - f * d + r * 1.6f; a = c + f * 1.5f + u * 1.15f; d += 1.5f; }
    else { const int w = WHOSE[k]; const V3 c = spot(w); const float s = w == 1 ? 1.f : w == 2 ? -1.f : 0.35f; d = (w == 2 ? 3.3f : 4.3f) - t * 0.2f; e = c + f * d + r * (s * 1.1f); a = c + u * (w == 2 ? 0.62f : w ? 2.34f : 2.95f) + r * (w == 1 ? -0.5f : 0.55f); }   // Val's all in the shoes
    e.y = a.y + d * 0.37f;   // no lower: there's no sky to look at
}
static int shotAt(float t, float &in) { for (int i = 0; i < NS; i++) { if (t < LEN[i]) { in = t; return i; } t -= LEN[i]; } return NS; }
static void finish() { on_ = false; audio::club(0); centreCamera(); void (*f)() = after; after = 0; if (f) f(); else cut(); }
float step(const Input &in, float realDt) {   // how fast the city's going this frame
    T += realDt; if (flash > 0) flash -= realDt; if ((in.pressed & (B_CIRCLE | B_START)) && T > 0.4f) { finish(); return 1; }
    float t; const int k = shotAt(T, t); if (k >= NS) { finish(); return 1; } if (k != shot) { shot = k; if (WHOSE[k] >= 0) { flash = 0.16f; audio::pin(); audio::strike(1, 1, P.x, P.z); } }
    shotT = t; return WHOSE[k] >= 0 ? (t < 0.18f ? 0.3f : 0.02f) : 0.62f;
}
void place(float dt) {   // after everybody else has had a go at moving them
    if (!on_) return; const float SP = 2.5f; gone = std::min(gone + SP * dt, 8.f); for (int w = 0; w < econ::CREW; w++) { const V3 p = spot(w); if (w == econ::who) { P.x = p.x; P.y = p.y; P.z = p.z; P.h = sh; P.speed = SP; P.walkW = 1; P.emo = -1; P.aimT = 0; } else crew::march(w, p.x, p.z, sh, SP); }
}
void view(V3 &e, V3 &a) { frame(std::max(0, std::min(shot, NS - 1)), shotT, e, a); }
void drawWorld(float) {
    if (!on_) return; for (int i = 0; i < nStand; i++) { auto &q = stand[i]; const V3 c = spot(0); const float d = act::dist(q.x, q.z, c.x, c.z); peds::drawFixture(q.x, q.z, atan2f(c.x - q.x, c.z - q.z), q.look, 0, false, cast::CIV, d < 4 ? cast::C_WAVE : cast::C_TEXT); if (d < 5.2f && q.said < 0) { q.said = 0; static const char *S[6] = {"EVENING, BOSS", "BOSS", "LOVE THE HAT", "MA'AM", "EVENING, BOSS", "THAT'S HER"}; word({q.x, world::height(q.x, q.z) + 2.1f, q.z}, S[i % 6], rgb(255, 255, 255), 2.4f); } }
}
void hud() {
    if (!on_) return; const float b = 46 * hud::easeOut(clampf(T * 4, 0, 1)); rect2D(0, 0, SCREEN_W, b, rgb(0, 0, 0)); rect2D(0, SCREEN_H - b, SCREEN_W, b, rgb(0, 0, 0)); const int k = shot; if (k < 0 || k >= NS) return;
    if (WHOSE[k] >= 0) {
        const int w = WHOSE[k]; const RGB c = crew::color(w); const float in = hud::easeOut(clampf((shotT - 0.05f) / 0.16f, 0, 1)), dir = w == 1 ? 1.f : -1.f, off = (1 - in) * 700 * dir; const char *nm = crew::name(w), *ln = show.tag[w]; const float s = 9.5f, nw = textWidth(nm, s), lw = textWidth(ln, 2.6f), W = std::max(nw + 70, lw + 60), x = (w == 1 ? 60.f : SCREEN_W - W - 70) + off + shotT * 10 * dir, y = 318;
        hud::slant2D(x - 8, y - 8, W + 16, 86, 20, hud::INK, 255); hud::slant2D(x, y, W, 70, 17, c, 255); hud::comicText(x + 34, y + 6, nm, s * 0.86f, rgb(255, 255, 255), 255, 0.2f); hud::slant2D(x - 24, y + 74, lw + 48, 34, 8, hud::INK, 255); text2D(x - 2, y + 82, ln, 2.6f, rgb(255, 236, 200), 255, 0.1f, false);
    } else if (k == S_OFF) {
        const float q = shotT - 0.55f; if (q > 0) { const float in = hud::easeBack(clampf(q / 0.25f, 0, 1)); float s = 10; const float tw = textWidth(show.title, s); if (tw > 820) s *= 820 / tw; const float w = textWidth(show.title, s), y = 352; hud::quad2D(0, y - 30, SCREEN_W, y - 58, SCREEN_W, y + 92, 0, y + 120, hud::INK, (uint8_t)(235 * clampf(q * 6, 0, 1))); hud::quad2D(0, y - 20, SCREEN_W, y - 48, SCREEN_W, y - 42, 0, y - 14, rgb(255, 98, 36), 255); hud::comicText(SCREEN_W / 2 - w / 2, y + (1 - in) * 30, show.title, s, rgb(255, 214, 90), 255, 0.2f); }
    }
    if (flash > 0) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(255, 255, 255), (uint8_t)(110 * flash / 0.16f));
    if (T > 1) hud::drawPrompt(SCREEN_W - 26, SCREEN_H - 32, "O: GET ON WITH IT", 1.7f, 190, 2, rgb(255, 255, 255), false);
    const float end = T - (LEN[0] + LEN[1] + LEN[2] + LEN[3] + LEN[4] - 0.3f); if (end > 0) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(0, 0, 0), (uint8_t)(255 * clampf(end / 0.28f, 0, 1)));
}
bool debug(const char *s) { int a; if (sscanf(s, "walkins %d", &a) == 1) { live = a; return true; } if (!strcmp(s, "walktest")) { forced = true; start({"UNDER NEW MANAGEMENT", {"THE BOSS", "DRIVES. TALKS. DOES NOT DO ONE WITHOUT THE OTHER", "WALKS"}, true}, P.x, P.z, [] { printf("WALKED\n"); }); forced = false; return true; } return false; }
}
