// Cutscenes, told the Chinatown Wars way: a black page, tilted white-edged frames that slam in one at a time, everybody frozen
// mid-gesture, and the talking typed out underneath. No voices. Each scene is two tables, the frames and the lines, so writing a new
// one never touches the code. X: next, O or START: skip.
#include "act.h"
#include "hud.h"
#include "audio.h"
#include "sets.h"
void drawActress(int who, float x, float y, float z, float yaw, const char *clip, float ct, const int *face, RGB tint, int slot, bool fresh);   // main.cpp

namespace comic {
enum { NEATO, NYX, NEXA, RICHIE = 10, STRANGER, CREWMAN, CAP = -1, END = -9 };   // CAP: a caption box in the corner of the frame
enum { FULL, LEFT, RIGHT, TOP, LOW, S1, S2, S3 };
enum { FX_BURST = 1, FX_DOOR = 2, FX_ALARM = 4, FX_TITLE = 8, FX_DIM = 16 };
struct Act { int who; float x, y, z, yaw; const char *clip; float ct; int face[3]; };   // for Richie face[0] is the pose
struct Panel { int page, lay, set; V3 eye, at; float fov, roll; RGB light; int fx; Act a[4]; };
struct Line { int panel, who; const char *text; };
struct Scene { const Panel *p; const Line *l; };
#define NOBODY {-1, 0, 0, 0, 0, 0, 0, {-1, -1, -1}}
static const RGB WARM = {255, 222, 196}, DAY = {255, 240, 216}, NIGHT = {255, 236, 246}, COLD = {226, 240, 228}, RED = {255, 214, 200};

// ---------------------------------------------------------------- LAST CALL: how they lost their jobs
static const Panel P0[] = {
    {0, FULL, sets::STREET, {-2.4f, 0.75f, 5.6f}, {0.25f, 2.75f, -2.4f}, 48, -0.03f, NIGHT, 0, {NOBODY}},
    {1, LEFT, sets::CLUB, {-0.55f, 1.62f, 0.75f}, {0.95f, 1.18f, -2.0f}, 33, 0.02f, WARM, 0, {{RICHIE, 0.98f, 0, -1.75f, -0.62f, 0, 0, {0, 0, 0}}, NOBODY}},
    {1, RIGHT, sets::CLUB, {-0.75f, 1.52f, 0.1f}, {-1.55f, 1.28f, -2.3f}, 30, -0.02f, WARM, 0, {{NEATO, -1.6f, 0, -2.3f, 0.45f, "Cross", 0.9f, {6, 10, 1}}, NOBODY}},
    {2, FULL, sets::CLUB, {-1.3f, 1.62f, 1.1f}, {-0.2f, 1.22f, -2.1f}, 37, 0.02f, WARM, 0, {{RICHIE, 0.98f, 0, -1.75f, -0.5f, 0, 0, {3, 0, 0}}, {NEATO, -1.35f, 0, -2.3f, 0.75f, "Shrug", 0.75f, {6, 6, 1}}, NOBODY}},
    {3, LEFT, sets::CLUB, {2.75f, 1.6f, 3.1f}, {3.75f, 1.32f, 0.3f}, 31, 0.03f, {236, 214, 255}, 0, {{NYX, 3.75f, 0, 0.28f, -0.5f, "Wave", 0.7f, {3, 5, -1}}, NOBODY}},
    {3, RIGHT, sets::CLUB, {-1.2f, 1.35f, 1.1f}, {-4.5f, 1.25f, 0.15f}, 34, -0.03f, WARM, FX_DOOR | FX_DIM, {{STRANGER, -3.95f, 0, 0.0f, 0.30f, 0, 0, {0, 0, 0}}, NOBODY}},
    {4, FULL, sets::CLUB, {0.5f, 1.8f, 4.1f}, {0.45f, 1.32f, -1.0f}, 40, -0.05f, RED, FX_BURST | FX_ALARM, {{RICHIE, 0.95f, 0, 0.1f, 0.15f, 0, 0, {2, 0, 0}}, {NEATO, -1.35f, 0, -0.1f, 0.35f, "Surprised", 0.6f, {4, 3, 5}}, {NYX, 2.55f, 0, 0.6f, -0.5f, "Surprised", 0.75f, {4, 9, 5}}, NOBODY}},
    {5, LEFT, sets::STREET, {-1.0f, 1.55f, 3.5f}, {-0.35f, 1.35f, -0.4f}, 33, 0.02f, NIGHT, 0, {{NEATO, -0.75f, 0.14f, -0.35f, 0.3f, "Shrug", 0.8f, {6, 6, 1}}, {NYX, 0.25f, 0.14f, -0.6f, -0.35f, "Think", 0.9f, {-1, 7, 1}}, NOBODY}},
    {5, RIGHT, sets::STREET, {2.6f, 1.45f, 3.6f}, {3.2f, 1.4f, -0.4f}, 28, -0.02f, NIGHT, 0, {{NEXA, 3.2f, 0.14f, -0.3f, -0.25f, "Cross", 0.9f, {6, 10, 2}}, NOBODY}},
    {6, FULL, sets::STREET, {0.1f, 0.5f, 3.5f}, {0.15f, 1.62f, -0.8f}, 46, 0, NIGHT, FX_TITLE, {{NEATO, 0.1f, 0.14f, 0.1f, -0.05f, "Cross", 0.9f, {5, 7, 2}}, {NYX, -1.15f, 0.14f, -0.15f, 0.2f, "Power", 0.8f, {3, 5, -1}}, {NEXA, 1.4f, 0.14f, -0.2f, -0.2f, "Cross", 0.7f, {6, 10, 2}}, NOBODY}}};
static const Line L0[] = {
    {0, CAP, "The Pink Pelican. Pier Row. 2:40 a.m."},
    {1, RICHIE, "Neato. Neato. What did we say about smiling?"},
    {2, NEATO, "That it's extra."},
    {3, RICHIE, "That's forty bucks off your pay. And that's not me doing that. That's the universe."},
    {4, NYX, "Hey, new girl! Is that a drill?"},
    {5, STRANGER, "Yes."},
    {4, NYX, "Cool. Cool cool cool. Is it for a shelf?"},
    {5, STRANGER, "...Sure."},
    {6, CAP, "Eleven seconds later."},
    {6, NEATO, "Is that the safe?!"},
    {6, NYX, "She said SHELF!"},
    {6, RICHIE, "You're fired! Both of you! And her! Whoever she is!"},
    {7, NEATO, "We just lost our jobs."},
    {7, NYX, "We worked for tips in a building with one toilet. I'm fine."},
    {8, NEXA, "I leave you two alone for one shift."},
    {7, NEATO, "Rent's due, Nexa. All of it. What do we do now?"},
    {9, NEXA, "Something that pays better."}, {0, END, 0}};
// ---------------------------------------------------------------- the first grow house
static const Panel P1[] = {
    {0, FULL, sets::GROW, {-0.35f, 1.66f, 3.3f}, {-0.1f, 1.30f, -1.6f}, 40, 0.02f, DAY, 0, {{NYX, 0.55f, 0, -0.2f, -0.25f, "Surprised", 0.7f, {4, 5, 5}}, {NEATO, -0.75f, 0, -0.35f, 0.35f, "Think", 0.9f, {6, 10, 1}}, NOBODY}},
    {1, LEFT, sets::GROW, {1.4f, 1.6f, 1.6f}, {2.3f, 1.4f, -1.1f}, 32, 0.02f, DAY, 0, {{NEXA, 2.25f, 0, -1.0f, -0.35f, "Talk", 0.5f, {6, 2, 2}}, NOBODY}},
    {1, RIGHT, sets::GROW, {-0.35f, 1.5f, 2.6f}, {0.45f, 1.28f, -0.2f}, 29, -0.03f, DAY, 0, {{NYX, 0.5f, 0, -0.1f, -0.2f, "Shrug", 0.75f, {6, 6, 1}}, NOBODY}}};
static const Line L1[] = {
    {0, NYX, "It smells like a skunk's birthday in here."},
    {0, NEATO, "That's the smell of rent."},
    {1, NEXA, "We trim it, we bag it, we sell it. We do not sample it. Nyx."},
    {2, NYX, "I did ONE thing ONE time."}, {0, END, 0}};
// ---------------------------------------------------------------- the first lab
static const Panel P2[] = {
    {0, FULL, sets::LAB, {0.7f, 1.75f, 3.7f}, {0.2f, 1.22f, -1.6f}, 42, -0.02f, COLD, 0, {{NEXA, 0.2f, 0, -0.7f, 0.05f, "Talk", 0.5f, {5, 2, 2}}, {NYX, 1.75f, 0, -0.3f, -0.45f, "Think", 0.8f, {3, 7, -1}}, {NEATO, -1.55f, 0, -0.5f, 0.4f, "Cross", 0.9f, {6, 10, 1}}, NOBODY}},
    {1, LEFT, sets::LAB, {1.5f, 1.55f, 2.5f}, {1.8f, 1.28f, -0.3f}, 30, 0.03f, COLD, 0, {{NYX, 1.8f, 0, -0.25f, -0.1f, "Surprised", 0.6f, {4, 3, 5}}, NOBODY}},
    {1, RIGHT, sets::LAB, {1.35f, 1.75f, 4.9f}, {3.0f, 0.86f, 1.5f}, 36, -0.02f, COLD, 0, {{NEATO, 2.45f, 0, 1.15f, 0.55f, "Shrug", 0.75f, {6, 6, 1}}, NOBODY}},
    {2, FULL, sets::LAB, {-0.6f, 1.55f, 1.9f}, {0.2f, 1.42f, -0.8f}, 30, 0.02f, COLD, 0, {{NEXA, 0.2f, 0, -0.7f, -0.2f, "Cross", 0.9f, {6, 10, 2}}, NOBODY}}};
static const Line L2[] = {
    {0, NEXA, "Nobody touches anything. Nobody licks anything."},
    {1, NYX, "Why did you look at ME?"},
    {2, NEATO, "Why is there a flamingo?"},
    {3, NEXA, "...Ventilation."}, {0, END, 0}};
static const Scene SC[] = {{P0, L0}, {P1, L1}, {P2, L2}}; static const int NSC = 3;

static uint32_t seen_ = 0; static int cur = -1, li = 0, page = -1; static float lt = 0, T = 0, pt[12] = {0}, wipe = 0, closing = 0; static bool shown[12] = {false}, fresh[12] = {false}; static void (*after)() = 0; static bool autoOn = true; static char cap[96] = "";
bool active() { return cur >= 0; } bool seen(int s) { return seen_ >> s & 1; } void autoStart(bool on) { autoOn = on; }
static const Line &ln() { return SC[cur].l[li]; } static const Panel &pn(int i) { return SC[cur].p[i]; }
static void step() {   // put the current line's frame on the page
    const Line &l = ln(); lt = 0; int p = l.panel; if (pn(p).page != page) { page = pn(p).page; for (int i = 0; i < 12; i++) shown[i] = false; cap[0] = 0; wipe = 1; }
    if (!shown[p]) { shown[p] = fresh[p] = true; pt[p] = 0; audio::ui(1); if (pn(p).fx & FX_BURST) audio::ui(2); } if (l.who == CAP) snprintf(cap, sizeof cap, "%s", l.text);
}
void play(int s, void (*fn)()) { cur = s; li = 0; page = -1; T = closing = 0; after = fn; seen_ |= 1u << s; step(); plat_log("cutscene %d", s); }
bool once(int s, void (*fn)()) { if (!autoOn || seen(s) || active()) return false; play(s, fn); return true; }
static void finish() { cur = -1; void (*f)() = after; after = 0; if (f) f(); }
void update(const Input &in, float dt) {
    T += dt; lt += dt; for (float &q : pt) q += dt; wipe = std::max(0.f, wipe - dt * 5); if (closing > 0) { if ((closing -= dt) <= 0) finish(); return; }
    const Line &l = ln(); bool all = l.who == CAP ? lt > 0.5f : lt * 46 >= (int)strlen(l.text); if (in.pressed & (B_START | B_CIRCLE)) { audio::ui(2); closing = 0.25f; return; }
    if (in.pressed & (B_CROSS | B_TRIANGLE | B_SQUARE | B_R)) { if (!all) { lt = 99; return; } li++; audio::ui(0); if (ln().who == END) { li--; closing = 0.35f; return; } step(); }
}
// ---------------------------------------------------------------- drawing
static float Q[4][2]; static float bx0, by0, bw, bh;
static void quadFor(int lay, float grow) {
    static const float LQ[8][4][2] = {{{24, 20}, {936, 28}, {932, 414}, {28, 420}}, {{24, 20}, {524, 26}, {438, 416}, {28, 420}}, {{542, 26}, {936, 22}, {932, 420}, {456, 416}}, {{24, 20}, {936, 24}, {936, 196}, {24, 220}}, {{24, 236}, {936, 212}, {932, 420}, {28, 420}},
        {{24, 20}, {350, 24}, {300, 418}, {28, 420}}, {{366, 24}, {662, 22}, {612, 420}, {316, 418}}, {{678, 22}, {936, 20}, {932, 420}, {628, 420}}};
    float cx = 0, cy = 0; for (int i = 0; i < 4; i++) { cx += LQ[lay][i][0] / 4; cy += LQ[lay][i][1] / 4; } bx0 = by0 = 1e9f; float x1 = 0, y1 = 0;
    for (int i = 0; i < 4; i++) { Q[i][0] = cx + (LQ[lay][i][0] - cx) * grow; Q[i][1] = cy + (LQ[lay][i][1] - cy) * grow; bx0 = std::min(bx0, Q[i][0]); by0 = std::min(by0, Q[i][1]); x1 = std::max(x1, Q[i][0]); y1 = std::max(y1, Q[i][1]); }
    bx0 = floorf(bx0); by0 = floorf(by0); bw = ceilf(x1) - bx0; bh = ceilf(y1) - by0;
}
static void flat() { glMatrixMode(GL_PROJECTION); M4 o = m4ortho(0, SCREEN_W, SCREEN_H, 0, -1, 1); glLoadMatrixf(o.m); glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
static V3 on(float u, float v) { float ax = Q[0][0] + (Q[1][0] - Q[0][0]) * u, ay = Q[0][1] + (Q[1][1] - Q[0][1]) * u, cx = Q[3][0] + (Q[2][0] - Q[3][0]) * u, cy = Q[3][1] + (Q[2][1] - Q[3][1]) * u; return {ax + (cx - ax) * v, ay + (cy - ay) * v, 0}; }
static GLuint dots() {   // print dots that swell from nothing to solid down the sheet
    static GLuint t = 0; if (t) return t; const int N = 128, C = 8; std::vector<uint8_t> px(N * N * 4);
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { int row = y / C; float ox = row & 1 ? C / 2.f : 0, fx = fmodf(x + ox, C) - C / 2.f + 0.5f, fy = y % C - C / 2.f + 0.5f, r = (row + 0.6f) / (N / C) * C * 0.72f, a = clampf(r - sqrtf(fx * fx + fy * fy) + 0.5f, 0, 1); uint8_t *p = &px[(y * N + x) * 4]; p[0] = p[1] = p[2] = 255; p[3] = (uint8_t)(a * 255); }
    return t = makeTexture(N, N, px.data(), false, true);
}
static void actor(const Act &a, const Panel &p, int slot, bool fr, bool talking) {
    float amb[3] = {p.light.r / 255.f, p.light.g / 255.f, p.light.b / 255.f}; if (a.who <= NEXA) { int f[3] = {a.face[0], a.face[1], a.face[2]}; if (talking && fmodf(lt, 0.24f) < 0.12f) f[1] = f[1] == 2 ? 1 : 2; drawActress(a.who, a.x, a.y, a.z, a.yaw, a.clip, a.ct, f, p.light, slot, fr); return; }
    peds::Actor A; for (int i = 0; i < 3; i++) A.lit[i] = amb[i]; bool open_ = talking && fmodf(lt, 0.24f) < 0.12f;
    if (a.who == RICHIE) {
        A.skin = {226, 168, 130}; A.hair = {40, 28, 26}; A.top = {198, 62, 40}; A.pants = {222, 208, 176}; A.style = 2; A.cut = 0; A.wide = 1.36f; A.tall = 0.97f; A.tache = A.loud = true; A.talk = open_;
        switch (a.face[0]) { case 0: A.arL = 0.12f; A.sprL = -0.22f; A.elL = 0.35f; A.arR = -1.30f; A.sprR = 0.05f; A.elR = 0.25f; A.headTilt = 0.04f; A.headTurn = -0.15f; A.lean = 0.05f; break;
            case 2: A.arL = 2.6f + PI * 0; A.arL = -2.5f; A.sprL = -0.45f; A.elL = 0.5f; A.arR = -2.3f; A.sprR = 0.55f; A.elR = 0.7f; A.lean = -0.08f; A.headTilt = -0.12f; break;
            case 3: A.arL = -0.55f; A.sprL = -0.55f; A.elL = 1.15f; A.arR = -0.55f; A.sprR = 0.55f; A.elR = 1.15f; A.headTilt = -0.1f; A.headTurn = -0.3f; break; default: break; }
    } else { A.shadow = true; A.top = {12, 8, 14}; A.style = 4; A.wide = 0.88f; A.tall = 1.02f; A.prop = 1; A.talk = 2; A.arR = -0.95f; A.elR = 0.55f; A.sprR = 0; A.arL = -0.62f; A.sprL = 0.1f; A.elL = 1.0f; A.headTilt = 0.05f; }
    peds::drawActor(A, a.x, a.y, a.z, a.yaw, 1.0f);
}
static void panel(int i, bool now) {
    const Panel &p = pn(i); float k = clampf(pt[i] / 0.16f, 0, 1), g = 0.90f + 0.10f * hud::easeOut(k); if (p.fx & FX_BURST && pt[i] < 0.5f) g -= 0.006f * fabsf(sinf(pt[i] * 60)) * (1 - pt[i] * 2); quadFor(p.lay, g);
    sfSync(); cull::off(); glViewport((int)bx0, (int)(SCREEN_H - by0 - bh), (int)bw, (int)bh); glClear(GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_TEXTURE_2D); glMatrixMode(GL_PROJECTION); M4 o = m4ortho(-1, 1, -1, 1, -1, 1); glLoadMatrixf(o.m); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    static std::vector<Vtx> v; v.clear(); float n[4][2]; for (int q = 0; q < 4; q++) { n[q][0] = (Q[q][0] - bx0) / bw * 2 - 1; n[q][1] = 1 - (Q[q][1] - by0) / bh * 2; } auto V = [&](float x, float y, RGB c, uint8_t a, float z) { v.push_back({x, y, z, 0, 0, c.r, c.g, c.b, a}); };
    for (int q = 0; q < 4; q++) { int j = (q + 1) & 3; float ax = n[q][0], ay = n[q][1], cx = n[j][0], cy = n[j][1]; V(ax, ay, {0, 0, 0}, 0, 0.99f); V(ax * 4, ay * 4, {0, 0, 0}, 0, 0.99f); V(cx * 4, cy * 4, {0, 0, 0}, 0, 0.99f); V(ax, ay, {0, 0, 0}, 0, 0.99f); V(cx * 4, cy * 4, {0, 0, 0}, 0, 0.99f); V(cx, cy, {0, 0, 0}, 0, 0.99f); }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); drawArrays(v.data(), (int)v.size()); v.clear(); RGB bg = p.set == sets::STREET ? rgb(26, 24, 46) : rgb(24, 16, 20); for (int q : {0, 1, 2, 0, 2, 3}) V(n[q][0], n[q][1], q < 2 ? shade(bg, 0.6f) : mix(bg, rgb(120, 70, 60), p.set == sets::STREET ? 0.4f : 0), 255, -0.99f); drawArrays(v.data(), (int)v.size()); glDisable(GL_BLEND);
    float push = 0.05f * std::min(1.f, pt[i] / 9.f); V3 e = p.eye + (p.at - p.eye) * push, d = norm(p.at - e), r = norm(cross(d, V3{0, 1, 0})), up = V3{0, 1, 0} * cosf(p.roll) + r * sinf(p.roll);
    glMatrixMode(GL_PROJECTION); M4 pr = m4persp(p.fov * PI / 180.f, bw / bh, 0.2f, 40.f); glLoadMatrixf(pr.m); glMatrixMode(GL_MODELVIEW); M4 vw = m4lookat(e, p.at, up); glLoadMatrixf(vw.m);
    sets::draw(p.set); if (p.set == sets::GROW) for (int q = 0; q < 5; q++) sets::plant(-3.65f + q * 1.02f, 1.07f, -2.35f, q * 1.9f, 0.82f + 0.07f * ((q * 37) % 3), 0.95f, 0);
    if (p.fx & FX_DOOR) {   // the office, with the light on
        static sets::Built door; static bool have = false; if (!have) { have = true; sets::Kit q; float x = -4.59f; q.box(sets::MT_PLAIN, x, 0.02f, -0.55f, x + 0.02f, 2.2f, 0.75f, rgb(255, 214, 128), 0); q.box(sets::MT_WOOD, x, 0, -0.7f, x + 0.12f, 2.36f, -0.55f, rgb(70, 40, 34)); q.box(sets::MT_WOOD, x, 0, 0.75f, x + 0.12f, 2.36f, 0.9f, rgb(70, 40, 34)); q.box(sets::MT_WOOD, x, 2.2f, -0.55f, x + 0.12f, 2.36f, 0.75f, rgb(70, 40, 34)); door.make(q); }
        door.draw(); glEnable(GL_BLEND); glDepthMask(GL_FALSE); glDisable(GL_TEXTURE_2D); Vtx f[6] = {{-4.5f, 0.02f, -0.5f, 0, 0, 255, 206, 120, 190}, {-4.5f, 0.02f, 0.7f, 0, 0, 255, 206, 120, 190}, {-1.6f, 0.02f, 1.5f, 0, 0, 255, 206, 120, 0}, {-4.5f, 0.02f, -0.5f, 0, 0, 255, 206, 120, 190}, {-1.6f, 0.02f, 1.5f, 0, 0, 255, 206, 120, 0}, {-1.6f, 0.02f, -1.1f, 0, 0, 255, 206, 120, 0}}; glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); drawArrays(f, 6); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    }
    const Line &l = ln(); bool typing = now && lt * 46 < (int)strlen(l.text); for (int q = 0; q < 4 && p.a[q].who >= 0; q++) actor(p.a[q], p, q + (p.lay == RIGHT ? 3 : 0), fresh[i], typing && l.who == p.a[q].who);
    fresh[i] = false; if (!(p.fx & FX_ALARM)) sets::glow(p.set, 1.7f, 1); sfSync(); sets::ortho(); glViewport(0, 0, SCREEN_W, SCREEN_H);
    // ink and print over the top
    flat(); v.clear(); auto add = [&](V3 a, V3 b, V3 c, V3 d2, RGB c0, uint8_t a0, RGB c1, uint8_t a1, float uw, float vh) { auto U = [&](V3 q, float u, float w, RGB c2, uint8_t al) { v.push_back({q.x, q.y, 0, u, w, c2.r, c2.g, c2.b, al}); }; U(a, 0, 0, c0, a0); U(b, uw, 0, c0, a0); U(c, uw, vh, c1, a1); U(a, 0, 0, c0, a0); U(c, uw, vh, c1, a1); U(d2, 0, vh, c1, a1); };
    if (p.fx & FX_ALARM) { float f = 0.5f + 0.5f * sinf(T * 9); add(on(0, 0), on(1, 0), on(1, 1), on(0, 1), rgb(255, 30, 16), (uint8_t)(26 + 58 * f), rgb(190, 10, 20), (uint8_t)(50 + 50 * f), 1, 1); } if (!now) add(on(0, 0), on(1, 0), on(1, 1), on(0, 1), rgb(16, 8, 20), 84, rgb(16, 8, 20), 104, 1, 1);
    if (!v.empty()) drawArrays(v.data(), (int)v.size()); v.clear(); RGB ink = rgb(18, 8, 20); float w = bw / 128.f, hd = 128 / bh; add(on(0, 1 - hd), on(1, 1 - hd), on(1, 1), on(0, 1), ink, 150, ink, 200, w, 1); add(on(1, hd * 0.8f), on(0, hd * 0.8f), on(0, 0), on(1, 0), ink, 90, ink, 130, w, 1);
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, dots()); drawArrays(v.data(), (int)v.size()); glDisable(GL_TEXTURE_2D);
    if (p.fx & FX_BURST) { v.clear(); for (int q = 0; q < 46; q++) { float a = q * 2 * PI / 46 + 0.05f * sinf(q * 5.f), u0 = 0.5f + cosf(a) * 0.9f, v0 = 0.5f + sinf(a) * 0.9f, sc = std::max(fabsf(u0 - 0.5f), fabsf(v0 - 0.5f)) * 2; u0 = 0.5f + (u0 - 0.5f) / sc; v0 = 0.5f + (v0 - 0.5f) / sc; float len_ = 0.10f + 0.13f * ((act::hashi(q, (int)(T * 8), 3) & 255) / 255.f), hw = 0.012f; V3 b0 = on(u0 - sinf(a) * hw, clampf(v0 + cosf(a) * hw, 0, 1)), b1 = on(clampf(u0 + sinf(a) * hw, 0, 1), clampf(v0 - cosf(a) * hw, 0, 1)), tip = on(u0 + (0.5f - u0) * len_ * 2, v0 + (0.5f - v0) * len_ * 2); for (V3 t : {b0, b1, tip}) v.push_back({t.x, t.y, 0, 0, 0, 255, 250, 240, 235}); } drawArrays(v.data(), (int)v.size()); }
    glDisable(GL_BLEND);
    begin2D(); auto E = [&](float o2, RGB c) { for (int q = 0; q < 4; q++) { int j = (q + 1) & 3; float dx = Q[j][0] - Q[q][0], dy = Q[j][1] - Q[q][1], l2 = sqrtf(dx * dx + dy * dy), ux = dx / l2 * o2, uy = dy / l2 * o2; hud::quad2D(Q[q][0] + uy - ux, Q[q][1] - ux - uy, Q[j][0] + uy + ux, Q[j][1] - ux + uy, Q[j][0] - uy + ux, Q[j][1] + ux + uy, Q[q][0] - uy - ux, Q[q][1] + ux - uy, c, 255); } };
    E(5.5f, rgb(0, 0, 0)); E(4.f, k < 1 ? rgb(255, 255, 255) : now ? rgb(250, 246, 236) : rgb(150, 142, 138)); end2D();
}
static RGB color(int w) { return w <= NEXA ? crew::color(w) : w == RICHIE ? rgb(96, 206, 180) : rgb(214, 206, 214); }
static const char *who(int w) { return w == RICHIE ? "RICHIE" : w == STRANGER ? "THE NEW GIRL" : crew::name(w); }
void draw() {
    if (cur < 0) return; begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(17, 12, 14)); end2D(); const Line &l = ln();
    { flat(); Vtx q[6] = {{0, 0, 0, 0, 0, 120, 44, 24, 90}, {SCREEN_W, 0, 0, 7.5f, 0, 120, 44, 24, 90}, {SCREEN_W, 424, 0, 7.5f, 0.8f, 120, 44, 24, 90}, {0, 0, 0, 0, 0, 120, 44, 24, 90}, {SCREEN_W, 424, 0, 7.5f, 0.8f, 120, 44, 24, 90}, {0, 424, 0, 0, 0.8f, 120, 44, 24, 90}}; glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, dots()); drawArrays(q, 6); glDisable(GL_TEXTURE_2D); glDisable(GL_BLEND); begin2D(); rect2D(0, 424, SCREEN_W, SCREEN_H - 424, rgb(8, 6, 8)); end2D(); } int n = 0; for (int i = 0; i < 12 && n < 3; i++) if (shown[i] && i != l.panel) { panel(i, false); n++; } panel(l.panel, true);
    begin2D(); if (pn(l.panel).fx & FX_TITLE) { float t = clampf((pt[l.panel] - 1.1f) / 0.25f, 0, 1); if (t > 0) { float s = 15.f * (1.5f - 0.5f * hud::easeOut(t)), w = textWidth("SAN FERRO", s); hud::comicText(SCREEN_W / 2 - w / 2, 276, "SAN FERRO", s, hud::ORANGE, (uint8_t)(255 * t), 0.18f, false); } }
    if (cap[0]) { quadFor(FULL, 1); float w = chatWidth(cap, 2.7f) + 34, a = clampf(lt * 5, 0, 1); if (l.who != CAP) a = 1; hud::quad2D(44, 40, 44 + w + 4, 36, 42 + w, 78, 48, 82, hud::INK, (uint8_t)(255 * a)); hud::quad2D(48, 43, 44 + w, 40, 39 + w, 75, 52, 78, hud::CREAM, (uint8_t)(255 * a)); chat2D(64, 50, cap, 2.7f, rgb(30, 20, 18), (uint8_t)(255 * a)); }
    if (l.who != CAP) {
        RGB c = color(l.who); const char *nm = who(l.who); float nw = textWidth(nm, 2.7f) + 30; hud::slant2D(36, 428, nw + 8, 30, 8, rgb(0, 0, 0), 255); hud::slant2D(40, 430, nw, 26, 8, c, 255); text2D(57, 434, nm, 2.7f, hud::INK, 255, 0.1f, false);
        char row[3][72]; int nr = chatWrap(l.text, 3.3f, 860, row, 3), left = (int)(lt * 46); for (int i = 0; i < nr; i++) { int k = (int)strlen(row[i]); if (left < k) row[i][std::max(0, left)] = 0; left -= k; if (row[i][0]) chat2D(48, 466 + i * 34, row[i], 3.3f, rgb(255, 255, 255)); if (left <= 0) break; }
    }
    if (l.who == CAP ? lt > 0.5f : lt * 46 >= (int)strlen(l.text)) { float b = 3 * fabsf(sinf(T * 5)); hud::quad2D(912, 506 + b, 932, 506 + b, 922, 520 + b, 922, 520 + b, hud::ORANGE, 255); } hud::drawPrompt(900, 516, "O: SKIP", 1.5f, 150, 2, rgb(150, 140, 136), false);
    float cl = closing > 0 ? 1 - closing / 0.35f : std::max(0.f, 1 - T * 4); if (cl > 0) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(0, 0, 0), (uint8_t)(255 * clampf(cl, 0, 1))); end2D();
}
void save(ByteW &w) { w.put(seen_); } void load(ByteR &r) { uint32_t s = r.get<uint32_t>(); if (r.ok) seen_ = s; }
void reset() { seen_ = 0; cur = -1; }
bool debug(const char *s) { int a, b = 0; if (sscanf(s, "comic %d %d", &a, &b) >= 1 && a >= 0 && a < NSC) { play(a, 0); for (int i = 0; i < b && SC[a].l[li + 1].who != END; i++) { li++; step(); } lt = 99; T = 1.2f; for (float &q : pt) q = 2; return true; } if (!strcmp(s, "comic stat")) { printf("COMIC on %d seen %u\n", active(), seen_); return true; } if (!strcmp(s, "comics on")) { autoOn = true; return true; } return false; }
}
