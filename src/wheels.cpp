// Time-stopping wheels. SQUARE: weapons, mask, hats. D-PAD RIGHT: the crew.
// Two ways to use them, both work everywhere: tap to open, point with a stick, CROSS to pick, CIRCLE to close;
// or hold the button, point, and let go.
#include "game.h"
#include "hud.h"
#include "audio.h"
namespace biz { void openQuickLook(); }
#include <stdio.h>
#include <string.h>

namespace wheels {
using namespace crew;
enum { OFF, WEAPONS, CREWW };
static int mode = OFF, sel = -1, tab = 0, opener = 0;
static float openT = 0, animT = 0, denyT = 0, hot[8]; static bool pointed = false, held = false, stale = false; static float staleA = 0;
static WheelSlot S[8]; static int nS = 0;
static const float PIE = 3.14159265f;

bool active() { return mode != OFF; }
int used = 0;
static void fillWeapons() {
    static char ammo[weapons::NW][32]; static const int IC[] = {IC_FIST, IC_PISTOL, IC_SMG, IC_SHOTGUN}; static const char *NAMES[] = {"FISTS", "PISTOL", "SMG", "SHOTGUN"};
    nS = 6;
    for (int i = 0; i < weapons::NW; i++) {
        bool ok = i == weapons::W_FISTS || weapons::inv.ammo[i] > 0;
        if (i) snprintf(ammo[i], 32, ok ? "%d ROUNDS" : "NO AMMO", weapons::inv.ammo[i]); else snprintf(ammo[i], 32, "NEVER RUNS OUT");
        S[i] = {NAMES[i], ammo[i], i, IC[i], ok};
    }
    bool foot = P.car < 0;
    S[4] = {rob::maskOn ? "MASK OFF" : "MASK ON", !rob::maskOwned ? "BUY ONE AT A 24/7 FIRST" : !foot ? "GET OUT OF THE CAR FIRST" : rob::maskOn ? "SHOW YOUR FACE AGAIN" : "HIDE YOUR FACE BEFORE A JOB", 0, IC_MASK, rob::maskOwned && foot};
    S[5] = {"OUTFIT", "SWAP HATS AND GLASSES", 0, IC_HAT, true};
}
static int who() { int k = 0; if (tab >= 2) return econ::CREW; for (int i = 0; i < econ::CREW; i++) if (i != econ::who) { if (k == tab) return i; k++; } return econ::CREW; }
static void fill() { if (mode == WEAPONS) fillWeapons(); else { nS = 8; wheelSlots(who(), S); } }
static void open(int m, int btn) { mode = m; opener = btn; openT = animT = denyT = 0; pointed = false; held = stale = true; staleA = 99; sel = -1; for (float &h : hot) h = 0; fill(); audio::ui(0); }
void openWeapons() { open(WEAPONS, controls::phys(B_SQUARE)); sel = weapons::inv.cur; }
void openCrew() {
    int f = defaultFocus(), k = 0; tab = 0;
    for (int i = 0; i < econ::CREW; i++) if (i != econ::who) { if (i == f) tab = k; k++; }
    open(CREWW, B_RIGHT); sel = 1;
}
static void close(int snd) { mode = OFF; audio::ui(snd); }
static void pick() {
    if (sel < 0 || sel >= nS || !S[sel].ok) { denyT = 0.35f; audio::ui(2); return; }
    int m = mode, i = sel, f = who(); close(1); used |= m == WEAPONS ? 1 : 2;
    if (m == CREWW) { wheelPick(f, i); return; }
    if (i < weapons::NW) { weapons::inv.cur = i; showPopup(S[i].name); }
    else if (i == 4) rob::toggleMask(); else biz::openQuickLook();
}
void update(const Input &in, float dt) {
    openT += dt; if (denyT > 0) denyT -= dt;
    fill();
    float x = in.lx, y = in.ly; if (in.rx * in.rx + in.ry * in.ry > x * x + y * y) { x = in.rx; y = in.ry; }
    int was = sel; bool push = x * x + y * y > 0.45f * 0.45f;
    if (stale) {   // already running when you opened it: that direction isn't a choice until the stick moves
        if (!push) stale = false; else { float a = atan2f(x, -y); if (staleA > 9) staleA = a; if (fabsf(wrapAngle(a - staleA)) > 0.6f) stale = false; else push = false; }
    }
    if (push) {
        float a = atan2f(x, -y); if (a < 0) a += 2 * PIE;   // clockwise from the top; a little stickiness round the current slice
        float st = 2 * PIE / nS; int n = (int)floorf(a / st + 0.5f) % nS;
        float off = sel >= 0 ? fabsf(wrapAngle(a - sel * st)) : 9; if (off > st * 0.6f) sel = n;
        pointed = true;
    } else if (mode == WEAPONS || !(in.pressed & B_RIGHT)) {
        if (in.pressed & (B_DOWN | (mode == WEAPONS ? B_RIGHT : 0))) sel = (sel + 1) % nS; else if (in.pressed & (B_UP | B_LEFT)) sel = (sel + nS - 1) % nS;
    }
    if (sel != was) audio::ui(0);
    if (mode == CREWW && (in.pressed & (B_L | B_R))) { tab = (tab + ((in.pressed & B_R) ? 1 : 2)) % 3; fill(); audio::ui(0); }
    if (in.pressed & B_CROSS) { pick(); return; }
    if ((in.pressed & (B_CIRCLE | B_START)) || (openT > 0.05f && (in.pressed & opener))) { close(2); return; }
    if (held && !(in.held & opener)) { held = false; if (openT > 0.25f && pointed && sel >= 0 && S[sel].ok) pick(); }   // held, pointed, let go
}

// ---------------------------------------------------------------- drawing
static void wedge(float cx, float cy, float r0, float r1, float a0, float a1, RGB in, RGB out, uint8_t al) {
    int n = std::max(2, (int)((a1 - a0) / 0.10f)); static std::vector<Vtx> v; v.clear();
    for (int i = 0; i < n; i++) {
        float p = a0 + (a1 - a0) * i / n, q = a0 + (a1 - a0) * (i + 1) / n;
        Vtx A = {cx + sinf(p) * r0, cy - cosf(p) * r0, 0, 0, 0, in.r, in.g, in.b, al}, B = {cx + sinf(p) * r1, cy - cosf(p) * r1, 0, 0, 0, out.r, out.g, out.b, al};
        Vtx C = {cx + sinf(q) * r1, cy - cosf(q) * r1, 0, 0, 0, out.r, out.g, out.b, al}, D = {cx + sinf(q) * r0, cy - cosf(q) * r0, 0, 0, 0, in.r, in.g, in.b, al};
        Vtx t[6] = {A, B, C, A, C, D}; v.insert(v.end(), t, t + 6);
    }
    drawArrays(v.data(), (int)v.size());
}
static void line(float x0, float y0, float x1, float y1, float w, RGB c, uint8_t a) {
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy) + 1e-3f, nx = -dy / l * w / 2, ny = dx / l * w / 2;
    hud::quad2D(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c, a);
}
static void tri(float x0, float y0, float x1, float y1, float x2, float y2, RGB c, uint8_t a) { hud::quad2D(x0, y0, x1, y1, x2, y2, x2, y2, c, a); }
static void person(float x, float y, float s, RGB c, uint8_t a) { circle2D(x, y - 9 * s, 5 * s, c, a, 12); hud::quad2D(x - 7 * s, y - 2 * s, x + 7 * s, y - 2 * s, x + 5 * s, y + 13 * s, x - 5 * s, y + 13 * s, c, a); }
static void icon(int k, float x, float y, float s, RGB c, RGB bg, uint8_t a) {
    auto B = [&](float x0, float y0, float w, float h, RGB q) { rect2D(x + x0 * s, y + y0 * s, w * s, h * s, q, a); };
    auto L = [&](float x0, float y0, float x1, float y1, float w, RGB q) { line(x + x0 * s, y + y0 * s, x + x1 * s, y + y1 * s, w * s, q, a); };
    auto T = [&](float x0, float y0, float x1, float y1, float x2, float y2, RGB q) { tri(x + x0 * s, y + y0 * s, x + x1 * s, y + y1 * s, x + x2 * s, y + y2 * s, q, a); };
    auto O = [&](float x0, float y0, float r, RGB q) { circle2D(x + x0 * s, y + y0 * s, r * s, q, a, 18); };
    switch (k) {
    case IC_SWITCH: B(-15, -10, 22, 5, c); T(5, -16, 17, -7.5f, 5, 1, c); B(-7, 5, 22, 5, c); T(-5, -1, -17, 7.5f, -5, 16, c); break;
    case IC_FOLLOW: person(x - 7 * s, y + 2 * s, s * 0.85f, c, a); person(x + 9 * s, y, s, c, a); break;
    case IC_WAIT: person(x - 8 * s, y, s, c, a); B(4, -9, 4.5f, 19, c); B(12, -9, 4.5f, 19, c); break;
    case IC_CALL: B(-8, -16, 16, 32, c); B(-5, -12, 10, 19, bg); O(0, 11, 2.4f, bg); break;
    case IC_WHEEL: O(0, 0, 16, c); O(0, 0, 11, bg); B(-12, -2.5f, 24, 5, c); B(-2.5f, 0, 5, 12, c); O(0, 0, 4.5f, c); break;
    case IC_CAR: B(-17, -2, 34, 10, c); hud::quad2D(x - 8 * s, y - 11 * s, x + 7 * s, y - 11 * s, x + 12 * s, y - 2 * s, x - 12 * s, y - 2 * s, c, a); O(-9, 8, 5, c); O(9, 8, 5, c); O(-9, 8, 2.2f, bg); O(9, 8, 2.2f, bg); break;
    case IC_FAST: T(-15, -11, 0, 0, -15, 11, c); T(1, -11, 16, 0, 1, 11, c); break;
    case IC_LOOT: O(0, 5, 12, c); T(-7, -14, 7, -14, 0, -2, c); B(-1.5f, -1, 3, 13, bg); B(-5, 0, 10, 3, bg); B(-5, 8, 10, 3, bg); break;
    case IC_HOLD: hud::quad2D(x - 13 * s, y - 14 * s, x + 13 * s, y - 14 * s, x + 13 * s, y + 2 * s, x - 13 * s, y + 2 * s, c, a); T(-13, 2, 13, 2, 0, 17, c); L(-8, -8, 7, 7, 4, bg); break;
    case IC_SPLIT: L(0, 15, 0, 1, 5, c); L(0, 2, -11, -9, 5, c); L(0, 2, 11, -9, 5, c); T(-17, -5, -15, -16, -5, -13, c); T(17, -5, 15, -16, 5, -13, c); break;
    case IC_ATTACK: O(0, 0, 14, c); O(0, 0, 10, bg); B(-2, -18, 4, 11, c); B(-2, 7, 4, 11, c); B(-18, -2, 11, 4, c); B(7, -2, 11, 4, c); O(0, 0, 2.6f, c); break;
    case IC_BAG: B(-16, -4, 32, 16, c); L(-9, -4, -5, -12, 3.5f, c); L(9, -4, 5, -12, 3.5f, c); B(-6, -14, 12, 3.5f, c); B(-16, 2, 32, 2.5f, bg); break;
    case IC_FIST: B(-13, -9, 26, 18, c); B(-8, 9, 17, 7, c); for (int i = 0; i < 3; i++) B(-7 + i * 6.5f, -9, 1.8f, 9, bg); B(-13, 1, 15, 2, bg); break;
    case IC_PISTOL: B(-17, -9, 32, 8, c); hud::quad2D(x + 3 * s, y - 2 * s, x + 14 * s, y - 2 * s, x + 17 * s, y + 13 * s, x + 7 * s, y + 13 * s, c, a); B(-3, -1, 7, 6, c); B(-1, 0, 3.5f, 3, bg); B(8, -7, 5, 2, bg); break;
    case IC_SMG: B(-13, -9, 27, 9, c); B(-22, -6.5f, 10, 3.5f, c); B(-6, 0, 6, 15, c); B(5, 0, 6, 9, c); B(14, -7, 9, 3.5f, c); B(20, -7, 3.5f, 9, c); break;
    case IC_SHOTGUN: B(-27, -7, 40, 4.5f, c); B(-20, -2, 15, 5, c); hud::quad2D(x + 7 * s, y - 7 * s, x + 14 * s, y - 7 * s, x + 27 * s, y + 5 * s, x + 20 * s, y + 9 * s, c, a); B(3, -5, 8, 6, c); break;
    case IC_MASK: O(0, -3, 13, c); hud::quad2D(x - 13 * s, y - 3 * s, x + 13 * s, y - 3 * s, x + 9 * s, y + 15 * s, x - 9 * s, y + 15 * s, c, a); B(-9, -5, 18, 6, bg); O(-4.5f, -2, 2, c); O(4.5f, -2, 2, c); break;
    case IC_HAT: O(0, -1, 11, c); B(-13, -1, 26, 12, bg); B(-13, -2, 31, 4.5f, c); B(-12, 9, 10, 6, c); B(2, 9, 10, 6, c); B(-2, 10, 4, 2, c); break;
    }
}
static void centred(float cx, float y, const char *t, float size, RGB c, uint8_t a, bool outline = true) { text2D(cx - textWidth(t, size) / 2 + size * 0.5f, y, t, size, c, a, 0, outline); }
static void bar(float x, float y, const char *t, float v, RGB c, uint8_t a) {
    text2D(x, y, t, 1.3f, rgb(190, 184, 215), a, 0, false); rect2D(x + 58, y, 72, 8, rgb(14, 8, 24), a); rect2D(x + 60, y + 2, 68 * clampf(v, 0, 1), 4, c, a);
}
static void key(float x, float y, const char *k, const char *t, uint8_t a) {   // a button chip and what it does
    float w = textWidth(k, 1.7f) + 12; rect2D(x, y - 5, w, 23, rgb(240, 236, 250), a); text2D(x + 7, y, k, 1.7f, rgb(20, 14, 36), a, 0, false);
    text2D(x + w + 8, y, t, 1.7f, rgb(255, 255, 255), a);
}
static float keyW(const char *k, const char *t) { return textWidth(k, 1.7f) + 20 + textWidth(t, 1.7f); }

void draw(float dt) {
    if (mode == OFF) return;
    animT += dt; float k = clampf(animT / 0.14f, 0, 1); k = 1 - (1 - k) * (1 - k);
    uint8_t A = (uint8_t)(255 * k); const float cx = 480, cy = 268; float grow = 0.86f + 0.14f * k;
    int f = mode == CREWW ? who() : econ::who; RGB col = mode == WEAPONS ? rgb(255, 200, 60) : f < econ::CREW ? color(f) : rgb(255, 214, 90);
    begin2D();
    rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(10, 6, 26), (uint8_t)(178 * k)); rect2D(0, 480, SCREEN_W, SCREEN_H - 480, rgb(10, 6, 26), (uint8_t)(205 * k));
    float st = 2 * PIE / nS, gap = 0.022f, R0 = 84 * grow, R1 = 200 * grow;
    wedge(cx + 5, cy + 7, R0 - 6, R1 + 7, 0, 2 * PIE, rgb(0, 0, 0), rgb(0, 0, 0), (uint8_t)(110 * k));
    wedge(cx, cy, R0 - 5, R1 + 5, 0, 2 * PIE, hud::INK, hud::INK, A);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < nS; i++) {   // the chosen slice goes on top
        if ((i == sel) != (pass == 1)) continue;
        hot[i] = approach(hot[i], i == sel ? 1.f : 0.f, 9 * dt);
        float a0 = i * st - st / 2 + gap, a1 = i * st + st / 2 - gap, h = hot[i], out = R1 + 16 * h; bool ok = S[i].ok, s = i == sel;
        float shake = s && denyT > 0 ? sinf(denyT * 60) * 5 * denyT / 0.35f : 0, x = cx + shake;
        if (h > 0) wedge(x, cy, R0 - 5, out + 6, a0 - 0.03f, a1 + 0.03f, hud::INK, hud::INK, A);
        RGB in = s ? (ok ? col : rgb(120, 112, 140)) : ok ? rgb(52, 42, 92) : rgb(33, 28, 52), ou = s ? (ok ? mix(col, rgb(255, 255, 255), 0.35f) : rgb(140, 132, 160)) : ok ? rgb(70, 56, 122) : rgb(38, 33, 60);
        wedge(x, cy, R0, out, a0, a1, in, ou, A);
        bool current = mode == WEAPONS && i < weapons::NW && weapons::inv.cur == i;
        if (current && !s) wedge(x, cy, out - 6, out, a0, a1, col, col, A);
        RGB fg = s ? rgb(20, 14, 36) : ok ? rgb(255, 255, 255) : rgb(104, 97, 130); RGB bg = mix(in, ou, 0.5f);
        float mid = i * st, r = (R0 + out) / 2 + 2, ix = x + sinf(mid) * r, iy = cy - cosf(mid) * r;
        icon(S[i].icon, ix, iy - 9, (mode == WEAPONS ? 1.25f : 1.02f) * grow, fg, bg, A);
        const char *sp = strchr(S[i].name, ' '); float ts = 1.45f;   // two words, two lines
        if (sp && textWidth(S[i].name, ts) > 76) { char w[24]; int n = std::min((int)(sp - S[i].name), 23); memcpy(w, S[i].name, n); w[n] = 0; centred(ix, iy + 13, w, ts, fg, A, !s && ok); centred(ix, iy + 26, sp + 1, ts, fg, A, !s && ok); }
        else centred(ix, iy + 15, S[i].name, ts, fg, A, !s && ok);
    }
    // the middle: who or what this is about
    circle2D(cx, cy, 76 * grow, hud::INK, A, 40); circle2D(cx, cy, 71 * grow, rgb(28, 22, 54), A, 40);
    char b[48];
    if (mode == WEAPONS) {
        if (sel >= 0 && sel < weapons::NW) {
            const weapons::Def &d = weapons::DEFS[sel]; centred(cx, cy - 46, S[sel].name, 2.2f, col, A);
            if (sel) { snprintf(b, sizeof b, "%d", weapons::inv.ammo[sel]); centred(cx, cy - 22, b, 3.f, S[sel].ok ? rgb(255, 255, 255) : rgb(255, 90, 80), A); } else centred(cx, cy - 16, "--", 2.4f, rgb(255, 255, 255), A);
            float x = cx - 64, y = cy + 10; bar(x, y, "POWER", sel ? d.dmg * d.pellets / 120.f : 0.12f, col, A); bar(x, y + 13, "SPEED", d.rate / 11.f, col, A); bar(x + 0, y + 26, "RANGE", sel ? d.range / 60.f : 0.05f, col, A);
        } else if (sel >= 0) centred(cx, cy - 6, S[sel].name, 2.0f, col, A);
    } else if (f < econ::CREW) {
        circle2D(cx, cy - 28, 24, hud::INK, A, 24); circle2D(cx, cy - 28, 21, healthOf(f) > 0 ? col : rgb(110, 100, 120), A, 24);
        char ini[2] = {"NYX"[f % 3], 0}; centred(cx, cy - 40, ini, 3.4f, rgb(255, 255, 255), A);
        centred(cx, cy + 4, name(f), 2.2f, rgb(255, 255, 255), A);
        const char *t = status(f); centred(cx, cy + 25, t, textWidth(t, 1.5f) > 124 ? 1.25f : 1.5f, healthOf(f) <= 0 ? rgb(255, 90, 80) : col, A);
        rect2D(cx - 44, cy + 42, 88, 8, hud::INK, A); float hp = healthOf(f); rect2D(cx - 42, cy + 44, 84 * clampf(hp, 0, 1), 4, hp < 0.35f ? rgb(255, 170, 60) : rgb(120, 220, 120), A);
    } else {
        int n = 0; for (int i = 0; i < econ::CREW; i++) if (i != econ::who) { circle2D(cx - 18 + n * 36, cy - 26, 20, hud::INK, A, 24); circle2D(cx - 18 + n * 36, cy - 26, 17, color(i), A, 24); char ini[2] = {"NYX"[i % 3], 0}; centred(cx - 18 + n * 36, cy - 36, ini, 2.8f, rgb(255, 255, 255), A); n++; }
        centred(cx, cy + 6, "BOTH", 2.4f, rgb(255, 255, 255), A); centred(cx, cy + 30, "SAME ORDER", 1.4f, col, A);
    }
    // tabs along the top
    if (mode == CREWW) {
        float w = 118, x = cx - (w * 3 + 16) / 2, y = 14; const char *N[3]; RGB C[3]; int n = 0;
        for (int i = 0; i < econ::CREW; i++) if (i != econ::who) { N[n] = name(i); C[n++] = color(i); } N[2] = "BOTH"; C[2] = rgb(255, 214, 90);
        rect2D(x - 38, y + 1, 28, 24, rgb(240, 236, 250), A); text2D(x - 29, y + 6, "L", 1.9f, rgb(20, 14, 36), A, 0, false);
        rect2D(x + w * 3 + 26, y + 1, 28, 24, rgb(240, 236, 250), A); text2D(x + w * 3 + 35, y + 6, "R", 1.9f, rgb(20, 14, 36), A, 0, false);
        for (int i = 0; i < 3; i++) { bool on = i == tab; hud::panel2D(x + i * (w + 8), y, w, 26, 6, on ? C[i] : rgb(38, 31, 68), A); centred(x + i * (w + 8) + w / 2 + 3, y + 7, N[i], 1.9f, on ? rgb(20, 14, 36) : rgb(200, 194, 225), A, false); }
    } else hud::comicText(cx - textWidth("WEAPONS", 2.6f) / 2, 16, "WEAPONS", 2.6f, col, A, 0.12f, false);
    // what the chosen slice will do, in plain words
    if (sel >= 0 && sel < nS) {
        const char *t = S[sel].text; float w = std::max(260.f, textWidth(t, 1.8f) + 44), y = 487; RGB c = S[sel].ok ? col : rgb(255, 120, 100);
        hud::panel2D(cx - w / 2, y, w, 25, 7, rgb(28, 22, 54), A); hud::slant2D(cx - w / 2, y, 7, 25, 7, c, A); centred(cx + 3, y + 7, t, 1.8f, S[sel].ok ? rgb(255, 255, 255) : rgb(255, 170, 150), A, false);
    }
    float w = keyW("X", "CHOOSE") + keyW("O", "CLOSE") + keyW("STICK", "POINT") + 60, x = cx - w / 2, y = 523;
    key(x, y, "STICK", "POINT", A); x += keyW("STICK", "POINT") + 30; key(x, y, "X", "CHOOSE", A); x += keyW("X", "CHOOSE") + 30; key(x, y, "O", "CLOSE", A);
    end2D();
}
}
