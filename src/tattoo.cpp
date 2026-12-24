// Tattoo parlors (CTW touch minigame): work a shift as the artist. Each customer picks a flash design;
// trace the stencil with your finger on the front touchscreen (desktop/test: right stick moves the needle,
// hold R to ink). Coverage and neatness decide the pay - and whether they storm out.
#include "act.h"
#include "mapicons.h"
#include "citymap.h"
#include "hud.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>

namespace tattoo {
struct Parlor { const char *name; float sx, sz, x, z, h; bool ok; };
static Parlor parlors[] = {
    {"LUCKY DRAGON INK", 3150, 1260, 0, 0, 0, false},   // Lantern
    {"NEEDLE & NERVE", 2700, 2050, 0, 0, 0, false},
    {"SALT WATER TATTOO", 1700, 2900, 0, 0, 0, false},
};
static const int NP = sizeof parlors / sizeof parlors[0];
static int inked = 0, bestShift = 0;
int done() { return inked; }

// ---------------------------------------------------------------- flash designs: strokes of points in a unit box
struct Design { const char *name; int pay; std::vector<std::vector<V3>> strokes; };   // V3 x,y used; z unused
static std::vector<Design> designs;
static void addCurve(std::vector<std::vector<V3>> &s, int n, float (*fx)(float), float (*fy)(float)) {
    std::vector<V3> st; for (int i = 0; i <= n; i++) { float t = i / (float)n; st.push_back({fx(t), fy(t), 0}); } s.push_back(st);
}
static void buildDesigns() {
    auto poly = [](std::initializer_list<float> xy) { std::vector<V3> v; const float *p = xy.begin(); for (size_t i = 0; i + 1 < xy.size(); i += 2) v.push_back({p[i], p[i + 1], 0}); return v; };
    { Design d{"HEART", 70, {}}; addCurve(d.strokes, 40, [](float t) { float a = t * 2 * PI; return 0.5f + 0.27f * powf(sinf(a), 3); },
          [](float t) { float a = t * 2 * PI; return 0.48f - (13 * cosf(a) - 5 * cosf(2 * a) - 2 * cosf(3 * a) - cosf(4 * a)) / 16 * 0.3f; }); designs.push_back(d); }
    { Design d{"STAR", 80, {}}; std::vector<V3> s; for (int i = 0; i <= 5; i++) { float a = -PI / 2 + i * 4 * PI / 5; s.push_back({0.5f + cosf(a) * 0.36f, 0.52f + sinf(a) * 0.36f, 0}); } d.strokes.push_back(s); designs.push_back(d); }
    { Design d{"ANCHOR", 110, {}};
      d.strokes.push_back(poly({0.5f, 0.18f, 0.5f, 0.82f}));
      d.strokes.push_back(poly({0.36f, 0.3f, 0.64f, 0.3f}));
      addCurve(d.strokes, 24, [](float t) { return 0.5f + cosf(PI * t) * 0.3f; }, [](float t) { return 0.62f + sinf(PI * t) * 0.2f; });
      addCurve(d.strokes, 16, [](float t) { return 0.5f + cosf(t * 2 * PI) * 0.06f; }, [](float t) { return 0.13f + sinf(t * 2 * PI) * 0.05f; });
      designs.push_back(d); }
    { Design d{"LIGHTNING", 75, {}}; d.strokes.push_back(poly({0.6f, 0.1f, 0.35f, 0.5f, 0.55f, 0.5f, 0.38f, 0.9f})); designs.push_back(d); }
    { Design d{"ROSE", 140, {}};
      addCurve(d.strokes, 50, [](float t) { float a = t * 5 * PI, r = 0.02f + t * 0.2f; return 0.5f + cosf(a) * r; }, [](float t) { float a = t * 5 * PI, r = 0.02f + t * 0.2f; return 0.34f + sinf(a) * r * 0.9f; });
      d.strokes.push_back(poly({0.5f, 0.55f, 0.48f, 0.7f, 0.52f, 0.92f}));
      d.strokes.push_back(poly({0.49f, 0.72f, 0.34f, 0.66f, 0.48f, 0.78f}));
      designs.push_back(d); }
    { Design d{"DAGGER", 100, {}};
      d.strokes.push_back(poly({0.5f, 0.08f, 0.44f, 0.55f, 0.56f, 0.55f, 0.5f, 0.08f}));
      d.strokes.push_back(poly({0.32f, 0.58f, 0.68f, 0.58f}));
      d.strokes.push_back(poly({0.5f, 0.6f, 0.5f, 0.85f}));
      addCurve(d.strokes, 12, [](float t) { return 0.5f + cosf(t * 2 * PI) * 0.05f; }, [](float t) { return 0.9f + sinf(t * 2 * PI) * 0.04f; });
      designs.push_back(d); }
    { Design d{"KOI", 160, {}};
      addCurve(d.strokes, 50, [](float t) { return 0.2f + t * 0.6f; }, [](float t) { return 0.5f + sinf(t * PI * 2) * 0.12f - sinf(t * PI) * 0.12f; });
      addCurve(d.strokes, 50, [](float t) { return 0.2f + t * 0.6f; }, [](float t) { return 0.5f + sinf(t * PI * 2) * 0.12f + sinf(t * PI) * 0.12f; });
      d.strokes.push_back(poly({0.8f, 0.5f, 0.92f, 0.36f, 0.9f, 0.5f, 0.92f, 0.64f, 0.8f, 0.5f}));
      designs.push_back(d); }
    { Design d{"SWALLOW", 130, {}};
      d.strokes.push_back(poly({0.15f, 0.35f, 0.45f, 0.5f, 0.55f, 0.42f, 0.85f, 0.3f, 0.6f, 0.55f, 0.7f, 0.85f, 0.5f, 0.62f, 0.3f, 0.75f, 0.42f, 0.55f, 0.15f, 0.35f}));
      designs.push_back(d); }
    { Design d{"FERRO BRIDGE", 180, {}};
      d.strokes.push_back(poly({0.05f, 0.7f, 0.95f, 0.7f}));
      d.strokes.push_back(poly({0.3f, 0.85f, 0.3f, 0.2f})); d.strokes.push_back(poly({0.7f, 0.85f, 0.7f, 0.2f}));
      addCurve(d.strokes, 30, [](float t) { return 0.05f + t * 0.25f; }, [](float t) { return 0.62f - t * t * 0.42f; });
      addCurve(d.strokes, 40, [](float t) { return 0.3f + t * 0.4f; }, [](float t) { float u = t * 2 - 1; return 0.2f + (1 - u * u) * 0.42f; });
      addCurve(d.strokes, 30, [](float t) { return 0.7f + t * 0.25f; }, [](float t) { return 0.2f + t * t * 0.42f; });
      designs.push_back(d); }
    { Design d{"MOM BANNER", 120, {}};
      d.strokes.push_back(poly({0.1f, 0.4f, 0.9f, 0.4f, 0.82f, 0.5f, 0.9f, 0.6f, 0.1f, 0.6f, 0.18f, 0.5f, 0.1f, 0.4f}));
      d.strokes.push_back(poly({0.3f, 0.56f, 0.3f, 0.44f, 0.36f, 0.5f, 0.42f, 0.44f, 0.42f, 0.56f}));
      addCurve(d.strokes, 16, [](float t) { return 0.5f + cosf(t * 2 * PI) * 0.05f; }, [](float t) { return 0.5f + sinf(t * 2 * PI) * 0.06f; });
      d.strokes.push_back(poly({0.58f, 0.56f, 0.58f, 0.44f, 0.64f, 0.5f, 0.7f, 0.44f, 0.7f, 0.56f}));
      designs.push_back(d); }
}

// ---------------------------------------------------------------- the chair
static const char *CUSTOMERS[] = {"BIKER", "BARISTA", "DOCK WORKER", "TECH BRO", "GRANDMA", "LINE COOK", "SKATER", "LAWYER", "SAILOR", "DJ"};
static const char *ASKS[] = {"MAKE IT CLEAN.", "MY EX HATED THESE.", "FIRST ONE. DON'T SCREW IT UP.", "I'VE GOT A MEETING IN AN HOUR.",
                             "SURPRISE ME. NO WAIT, DON'T.", "MATCHING ONE WITH MY CAT.", "IT'S FOR GOOD LUCK.", "DOES THIS HURT? DON'T ANSWER."};
static bool on = false; static int parlor = -1, cust = 0, design = 0, botches = 0, shiftPay = 0, custLook = 0;
static float timeLeft = 0, resultT = 0, startT = 0; static int lastScore = -1, lastPay = 0;
static std::vector<V3> ink;              // screen-space ink dots (x, y)
static std::vector<V3> path;             // stencil samples, screen space
static float needleX, needleY; static bool lastDown = false; static float lastX, lastY;
static const float CX = 480, CY = 286, CS = 330;   // canvas centre + size
static RGB skin;
static const RGB SKINS[] = {rgb(246, 214, 188), rgb(222, 178, 140), rgb(176, 124, 88), rgb(120, 80, 56), rgb(250, 228, 210)};
bool active() { return on; }

static void sampleDesign() {
    path.clear();
    for (auto &s : designs[design].strokes)
        for (size_t i = 0; i + 1 < s.size(); i++) {
            float x0 = CX + (s[i].x - 0.5f) * CS, y0 = CY + (s[i].y - 0.5f) * CS, x1 = CX + (s[i + 1].x - 0.5f) * CS, y1 = CY + (s[i + 1].y - 0.5f) * CS;
            int n = std::max(1, (int)(sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)) / 4));
            for (int k = 0; k < n; k++) path.push_back({x0 + (x1 - x0) * k / n, y0 + (y1 - y0) * k / n, 0});
        }
}
static void nextCustomer() {
    if (botches >= 2 || cust >= 5) {
        on = false;
        char b[72];
        if (botches >= 2) snprintf(b, sizeof b, "SHIFT OVER - TOO MANY BOTCHES. +$%d", shiftPay);
        else { snprintf(b, sizeof b, "SHIFT DONE! +$%d", shiftPay); if (shiftPay > bestShift) bestShift = shiftPay; }
        showPopup(b);
        return;
    }
    cust++;
    design = rand() % (int)designs.size();
    if (cust == 1) design = rand() % 3;                       // ease you in with something simple
    custLook = rand(); skin = SKINS[rand() % 5];
    ink.clear(); sampleDesign();
    timeLeft = 14 + path.size() * 0.035f;
    startT = timeLeft; resultT = 0; lastScore = -1;
    { const V3 &s0 = path.empty() ? V3{CX, CY, 0} : path[0]; needleX = s0.x; needleY = s0.y; }   // start on the line
}
static void startShift(int p) {
    on = true; parlor = p; cust = 0; botches = 0; shiftPay = 0;
    nextCustomer();
}
static void finish() {
    // coverage: stencil points near ink; neatness: ink near the stencil
    int hit = 0;
    for (auto &q : path) { for (auto &d : ink) if ((d.x - q.x) * (d.x - q.x) + (d.y - q.y) * (d.y - q.y) < 11 * 11) { hit++; break; } }
    int clean = 0;
    for (auto &d : ink) { for (auto &q : path) if ((d.x - q.x) * (d.x - q.x) + (d.y - q.y) * (d.y - q.y) < 14 * 14) { clean++; break; } }
    float cov = path.empty() ? 0 : hit / (float)path.size(), neat = ink.empty() ? 0 : clean / (float)ink.size();
    int score = (int)(100 * cov * (0.35f + 0.65f * neat));
    lastScore = score; resultT = 2.6f;
    if (score < 45) { botches++; lastPay = 0; audio::ui(2); }
    else {
        float speed = clampf(timeLeft / startT, 0, 1);
        lastPay = (int)(designs[design].pay * (score / 100.f));
        if (score >= 88) lastPay += (int)(designs[design].pay * (0.3f + speed * 0.5f));   // tip
        ledger::tag(ledger::JOBS); wallet::earn(lastPay); shiftPay += lastPay; inked++;
        audio::ui(1);
    }
}
void update(const Input &in, float dt) {
    if (!on) return;
    if (resultT > 0) { if ((resultT -= dt) <= 0) nextCustomer(); return; }
    if (in.pressed & B_START) { on = false; showPopup(shiftPay ? "LEFT EARLY" : "MAYBE ANOTHER TIME"); return; }
    timeLeft -= dt;
    // Chinatown Wars PSP style: steer the needle with either stick - it inks while you push. It's magnetic: near the
    // stencil it gets pulled onto the line, so you're really just steering along the design. (Touch still works.)
    bool down;
    if (in.touches > 0) { needleX = in.tx; needleY = in.ty; down = true; }
    else {
        float sx = fabsf(in.lx) + fabsf(in.ly) > fabsf(in.rx) + fabsf(in.ry) ? in.lx : in.rx, sy = fabsf(in.lx) + fabsf(in.ly) > fabsf(in.rx) + fabsf(in.ry) ? in.ly : in.ry;
        float m = sqrtf(sx * sx + sy * sy);
        down = m > 0.3f || (in.held & (B_R | B_CROSS)) != 0;
        if (m > 0.2f) {
            needleX += sx * 190 * dt; needleY += sy * 190 * dt;
            float bd = 1e9f, bx = 0, by = 0;
            for (auto &q : path) { float d = (q.x - needleX) * (q.x - needleX) + (q.y - needleY) * (q.y - needleY); if (d < bd) { bd = d; bx = q.x; by = q.y; } }
            if (bd < 20 * 20) { float k = clampf(9 * dt, 0, 1); needleX += (bx - needleX) * k; needleY += (by - needleY) * k; }
        }
        needleX = clampf(needleX, 0, SCREEN_W); needleY = clampf(needleY, 0, SCREEN_H);
    }
    if (down) {
        float x = needleX, y = needleY;
        if (!lastDown || (x - lastX) * (x - lastX) + (y - lastY) * (y - lastY) > 9) {
            if (lastDown) {   // fill the gap so fast strokes stay solid
                float dx = x - lastX, dy = y - lastY, l = sqrtf(dx * dx + dy * dy); int n = (int)(l / 3);
                for (int k = 1; k < n && ink.size() < 4000; k++) ink.push_back({lastX + dx * k / n, lastY + dy * k / n, 0});
            }
            if (ink.size() < 4000) ink.push_back({x, y, 0});
            lastX = x; lastY = y;
        }
    }
    lastDown = down;
    if ((in.pressed & B_SQUARE) || timeLeft <= 0) finish();
}
static void dots(VtxVec &v, float x, float y, float r, RGB c, uint8_t a) {
    Vtx q[6] = {{x-r,y-r,0,0,0,c.r,c.g,c.b,a},{x+r,y-r,0,0,0,c.r,c.g,c.b,a},{x+r,y+r,0,0,0,c.r,c.g,c.b,a},
                {x-r,y-r,0,0,0,c.r,c.g,c.b,a},{x+r,y+r,0,0,0,c.r,c.g,c.b,a},{x-r,y+r,0,0,0,c.r,c.g,c.b,a}};
    v.insert(v.end(), q, q + 6);
}
void draw() {
    if (!on) return;
    begin2D();
    // the studio: dark booth, neon edge, the customer's skin as the canvas
    rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(18, 10, 26), 250);
    for (int i = 0; i < 9; i++) hud::slant2D(-200 + i * 150, 0, 60, SCREEN_H, 180, rgb(40, 18, 52), 90);
    hud::slant2D(0, SCREEN_H - 6, SCREEN_W, 6, 0, rgb(255, 60, 170), 255);
    float half = CS / 2 + 26;
    hud::panel2D(CX - half - 6, CY - half - 6, half * 2 + 12, half * 2 + 12, 0, hud::INK, 255);
    hud::panel2D(CX - half, CY - half, half * 2, half * 2, 0, skin, 255);
    for (int i = 0; i < 5; i++) rect2D(CX - half + 20, CY - half + 30 + i * 70, half * 2 - 40, 2, shade(skin, 0.94f), 255);   // skin creases
    static VtxVec v; v.clear();
    // stencil: purple transfer dashes
    for (size_t i = 0; i < path.size(); i++) if ((i / 3) % 2 == 0) dots(v, path[i].x, path[i].y, 2.2f, rgb(90, 70, 200), 200);
    // fresh ink, with a red halo (it's sore)
    for (auto &d : ink) dots(v, d.x, d.y, 6.5f, rgb(230, 120, 120), 70);
    for (auto &d : ink) dots(v, d.x, d.y, 3.6f, rgb(20, 18, 30), 255);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    drawArrays(v.data(), (int)v.size());
    // needle (desktop / no touch)
    rect2D(needleX - 1, needleY - 16, 2, 12, rgb(255, 255, 255)); rect2D(needleX - 1, needleY + 4, 2, 12, rgb(255, 255, 255));
    rect2D(needleX - 16, needleY - 1, 12, 2, rgb(255, 255, 255)); rect2D(needleX + 4, needleY - 1, 12, 2, rgb(255, 255, 255));
    // customer card
    char b[96];
    float lx = 26, ly = 70;
    hud::slant2D(lx - 10, ly - 52, 300, 44, 12, rgb(255, 60, 170), 255);
    hud::comicText(lx, ly - 46, parlors[parlor].name, 2.4f, rgb(255, 255, 255), 255, 0.2f, false);
    snprintf(b, sizeof b, "CUSTOMER %d/5", cust); text2D(lx, ly, b, 2, rgb(214, 198, 172), 255, 0, false);
    text2D(lx, ly + 28, CUSTOMERS[custLook % 10], 2.6f, rgb(255, 255, 255));
    snprintf(b, sizeof b, "WANTS: %s", designs[design].name); text2D(lx, ly + 60, b, 2, rgb(255, 220, 90), 255, 0, false);
    text2D(lx, ly + 86, ASKS[(custLook / 10) % 8], 1.7f, rgb(214, 198, 172), 255, 0, false);
    snprintf(b, sizeof b, "SHIFT: $%d", shiftPay); text2D(lx, ly + 130, b, 2.2f, rgb(120, 255, 140));
    for (int i = 0; i < 2; i++) { RGB c = i < botches ? rgb(255, 70, 70) : rgb(70, 60, 90); circle2D(lx + 10 + i * 26, ly + 176, 9, c, 255, 12); }
    text2D(lx + 60, ly + 168, "BOTCHES", 1.7f, rgb(168, 150, 128), 255, 0, false);
    // timer
    int s = (int)ceilf(std::max(0.f, timeLeft));
    snprintf(b, sizeof b, "%d", s);
    RGB tc = timeLeft < 5 && fmodf(timeLeft, 0.5f) < 0.25f ? rgb(255, 80, 80) : rgb(255, 255, 255);
    hud::comicText(SCREEN_W - 120, 40, b, 6, tc, 255, 0.15f);
    text2D(SCREEN_W - 270, SCREEN_H - 66, "STICK: STEER THE NEEDLE", 1.8f, rgb(214, 198, 172), 255, 0, false);
    text2D(SCREEN_W - 270, SCREEN_H - 44, "SQUARE DONE   START QUIT", 1.8f, rgb(214, 198, 172), 255, 0, false);
    if (resultT > 0 && lastScore >= 0) {
        const char *verdict = lastScore >= 88 ? "FLAWLESS!" : lastScore >= 70 ? "NICE WORK" : lastScore >= 45 ? "...IT'LL HEAL" : "WHAT IS THIS?!";
        float k = hud::easeBack((2.6f - resultT) * 4);
        hud::comicText(CX - textWidth(verdict, 6) / 2, CY - 40 - (1 - k) * 40, verdict, 6, lastScore >= 45 ? rgb(255, 230, 90) : rgb(255, 80, 80), 255, 0.15f);
        snprintf(b, sizeof b, "%d%%  %s", lastScore, lastPay ? "" : "NO PAY");
        if (lastPay) snprintf(b, sizeof b, "%d%%   +$%d", lastScore, lastPay);
        text2D(CX - textWidth(b, 3) / 2, CY + 30, b, 3, rgb(255, 255, 255));
    }
    end2D();
}

// ---------------------------------------------------------------- the world side
void init() {
    buildDesigns();
    for (auto &p : parlors) city::remap(p.sx, p.sz);
    for (auto &p : parlors) p.ok = act::shopSpot(p.sx, p.sz, p.x, p.z, p.h);
}
static int at() { for (int i = 0; i < NP; i++) if (parlors[i].ok && act::near(parlors[i].x, parlors[i].z, 2.6f)) return i; return -1; }
static void menuPick(int c) {
    int p = at(); if (p < 0) return;
    if (c == 0) startShift(p);
}
bool tri() {
    int p = at(); if (p < 0) return false;
    if (police::stars() > 0) { showPopup("NOT WITH COPS ON YOU"); return true; }
    std::vector<act::Item> it(2);
    snprintf(it[0].label, 44, "WORK A SHIFT (5 CUSTOMERS)"); snprintf(it[0].right, 24, "INKED %d", inked); it[0].enabled = true;
    snprintf(it[1].label, 44, "LEAVE"); it[1].enabled = true;
    act::openMenu(parlors[p].name, it, menuPick, "X SELECT   O BACK   (STEER THE NEEDLE WITH THE STICK)");
    return true;
}
const char *prompt() { return at() >= 0 ? "TRIANGLE: TATTOO PARLOR" : 0; }
void drawWorld(float t) {
    for (auto &p : parlors) {
        if (!p.ok || !act::visible(p.x, p.z)) continue;
        float pulse = 0.85f + 0.15f * sinf(t * 5);
        act::ring(p.x, p.z, 2.2f * pulse, rgb(255, 60, 170));
        act::column(p.x, p.z, 0.8f, 5, rgb(255, 60, 170), 140);
        // neon needle sign, spinning
        float y = world::height(p.x, p.z) + 3.4f + sinf(t * 2) * 0.25f;
        act::mesh().obox({p.x, y, p.z}, 0.12f, 0.12f, 0.9f, t * 1.5f, rgb(255, 90, 190));
        act::mesh().obox({p.x, y, p.z}, 0.35f, 0.35f, 0.18f, t * 1.5f, rgb(40, 20, 50));
    }
}
void blips(BlipFn f) { for (auto &p : parlors) if (p.ok) act::blipName = p.name, f(p.x, p.z, rgb(255, 60, 170), mi(MI_NEEDLE)); }
void hud() {}
void save(ByteW &w) { w.put(inked); w.put(bestShift); }
void load(ByteR &r) { int a = r.get<int>(), b = r.get<int>(); if (r.ok) { inked = a; bestShift = b; } }
bool debug(const char *s) {
    if (!strcmp(s, "goto tattoo")) { if (parlors[0].ok) { P.x = parlors[0].x; P.z = parlors[0].z; P.y = world::height(P.x, P.z); } return true; }
    if (!strcmp(s, "tatshift")) { startShift(0); return true; }
    if (!strcmp(s, "tatauto")) {   // trace the stencil perfectly (test harness)
        if (on && resultT <= 0) { ink = path; finish(); } return true;
    }
    return false;
}
}
