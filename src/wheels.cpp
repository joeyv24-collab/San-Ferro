// Time-stopping pickers: a page of weapons, a page of radio stations and a wheel of crew orders. SQUARE held: weapons, mask, hats. D-PAD RIGHT: the
// crew. D-PAD DOWN in a car: the radio, and you hear each one as you go over it.
// Two ways to use them, both work everywhere: tap to open, point with a stick, CROSS to pick, CIRCLE to close;
// or hold the button, point, and let go.
#include "game.h"
#include "hud.h"
#include "audio.h"
#include "radio.h"
namespace biz { void openQuickLook(); }
#include <stdio.h>
#include <string.h>

namespace wheels {
using namespace crew;
enum { OFF, WEAPONS, CREWW, RADIOP };
static int mode = OFF, sel = -1, tab = 0, opener = 0;
static float openT = 0, animT = 0, denyT = 0, hot[24]; static bool pointed = false, held = false, stale = false; static float staleA = 0;
static WheelSlot S[24]; static int nS = 0;
static const float PIE = 3.14159265f;

static int cols() { return mode == RADIOP ? 4 : 7; }   // weapons: 7 x 3, what you swing, what you shoot, what you throw. Radio: 4 x 2
static int radioWas = -1;
bool active() { return mode != OFF; }
int page() { return mode; }
int used = 0;
static Smart quick;   // what a second press of D-PAD RIGHT would do
static int at_ = 0;   // which slot the weapon in your hand is
static void fillWeapons() {   // in the order you flick through them; then the mask and the hats
    static char ammo[weapons::NW][40]; static const char *NAMES[weapons::NW] = {"FISTS", "PISTOL", "SMG", "SHOTGUN", "MAGNUM", "RIFLE", "MINIGUN", "LAUNCHER", "FLAMETHROWER", "GRENADES", "MOLOTOVS", "KATANA", "BAT", "MACHETE", "CHAINSAW", "9-IRON", "SOURDOUGH"};
    static const char *WORDS[weapons::NW] = {"NEVER RUNS OUT", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, "RUN AND KEEP TAPPING R. SENDS BULLETS BACK", "SENDS THEM ACROSS THE STREET", "SHORT, QUICK AND RUDE", "HOLD R AND WALK INTO THE PROBLEM", "ONE SWING. MIND THE FOLLOW-THROUGH", "THREE DAYS OLD. HARDER THAN IT LOOKS"};
    nS = weapons::NW + 2; const bool full = econ::mine().size() >= 2;
    for (int i = 0; i < weapons::NW; i++) {
        const int w = weapons::ORDER[i]; const bool have = w == weapons::W_FISTS || weapons::inv.ammo[w] > 0, ok = have && !(full && weapons::heavy(w)); if (w == weapons::inv.cur) at_ = i;
        if (WORDS[w]) snprintf(ammo[i], 40, "%s", have ? WORDS[w] : "PEW & SONS SELLS THEM"); else snprintf(ammo[i], 40, !have ? "NONE. PEW & SONS SELLS THEM" : weapons::kind(w) == weapons::K_THROW ? "%d LEFT. HOLD R TO AIM, LET GO TO THROW" : w == weapons::W_FLAME ? "%d SQUIRTS LEFT" : w == weapons::W_ROCKET ? "%d ROCKETS" : "%d ROUNDS", weapons::inv.ammo[w]); if (have && !ok) snprintf(ammo[i], 40, "NEEDS BOTH HANDS. DROP A BAG");
        S[i] = {NAMES[w], ammo[i], w, IC_W0 + w, ok};
    }
    bool foot = P.car < 0; const int n = weapons::NW;
    S[n] = {rob::maskOn ? "MASK OFF" : "MASK ON", !rob::maskOwned ? "BUY ONE AT A 25/8 FIRST" : !foot ? "GET OUT OF THE CAR FIRST" : rob::maskOn ? "SHOW YOUR FACE AGAIN" : "HIDE YOUR FACE BEFORE A JOB", 0, IC_MASK, rob::maskOwned && foot};
    S[n + 1] = {"OUTFIT", "SWAP HATS AND GLASSES", 0, IC_HAT, true};
}
static int who() { int k = 0; if (tab >= 2) return econ::CREW; for (int i = 0; i < econ::CREW; i++) if (i != econ::who) { if (k == tab) return i; k++; } return econ::CREW; }
static void fillRadio() {
    static char vol[24]; const int n = std::min(audio::stationCount(), 6); nS = n + 2; for (int i = 0; i < n; i++) { const char *tag, *ti, *by; audio::radioAbout(i, tag, ti, by); S[i] = {audio::stationName(i), tag, i, 0, true}; }
    snprintf(vol, sizeof vol, "RADIO VOLUME: %d OF 10", audio::volume(1)); S[n] = {"OFF", "JUST YOU AND THE ENGINE", 0, 0, true}; S[n + 1] = {"VOLUME", vol, 0, 0, true};
}
static void fill() { if (mode == RADIOP) fillRadio(); else if (mode == WEAPONS) fillWeapons(); else { nS = 8; wheelSlots(who(), S); } }
static void open(int m, int btn) { mode = m; opener = btn; openT = animT = denyT = 0; pointed = false; held = stale = true; staleA = 99; sel = -1; for (float &h : hot) h = 0; fill(); audio::ui(0); }
void openRadio() { if (!audio::stationCount()) return; open(RADIOP, B_DOWN); radioWas = audio::stationNow(); sel = radioWas < 0 ? nS - 2 : radioWas; audio::radioDial(true); }
void openWeapons() { open(WEAPONS, controls::phys(B_SQUARE)); sel = at_; }
void openCrew() {
    int f = defaultFocus(), k = 0; tab = 0;
    for (int i = 0; i < econ::CREW; i++) if (i != econ::who) { if (i == f) tab = k; k++; }
    open(CREWW, B_RIGHT); sel = 1; quick = smart(); if (quick.who == econ::CREW) sel = quick.slot; else if (quick.who >= 0) { sel = quick.slot; int k = 0; for (int i = 0; i < econ::CREW; i++) if (i != econ::who) { if (i == quick.who) tab = k; k++; } }
}
static void close(int snd) { if (mode == RADIOP) { audio::radioDial(false); if (snd == 2) audio::radioSet(radioWas); audio::radioShow(); } mode = OFF; audio::ui(snd); }
static void listen() { if (sel <= nS - 2) audio::radioSet(sel == nS - 2 ? -1 : sel); }   // you hear it as you go over it
static int lastGun = weapons::W_PISTOL, lastEdge = weapons::W_KATANA;
int other() {   // sword out: the gun you had. Gun out: the sword you had
    const int c = weapons::inv.cur, k = weapons::kind(c); auto got = [&](int w) { return weapons::inv.ammo[w] > 0 && !(weapons::heavy(w) && econ::mine().size() >= 2); };
    if (k == weapons::K_GUN || k == weapons::K_THROW) lastGun = c; else if (k == weapons::K_BLADE && c) lastEdge = c;
    if (k == weapons::K_GUN) { if (got(lastEdge)) return lastEdge; for (int i = 0; i < weapons::NW; i++) if (weapons::kind(i) == weapons::K_BLADE && i && got(i)) return i; return weapons::W_FISTS; }
    if (got(lastGun)) return lastGun; for (int i = 1; i < weapons::NW; i++) if (weapons::isGun(i) && got(i)) return i; return -1;
}
void takeOut(int w) {
    const bool swap = weapons::inv.cur != w; other(); weapons::inv.cur = w; other(); if (!swap || !w || P.car >= 0 || P.downT > 0) return;
    if (weapons::isGun(w)) { if (P.speed < 9) bodyClip(P, "GunOut"), audio::reload(2); } else if (w == weapons::W_KATANA || w == weapons::W_MACHETE) bodyClip(P, "KatDraw"), audio::swordOut(); else audio::blade(6, P.x, P.z);
}
static bool both(int i) { return i > 0 && canAll(S[i].op); }
static void pick() {
    if (sel < 0 || sel >= nS || !S[sel].ok) { denyT = 0.35f; audio::ui(2); return; }
    if (mode == RADIOP && sel == nS - 1) { audio::setVolume(1, audio::volume(1) + 1); audio::ui(0); return; }
    int m = mode, i = sel, f = who(); if (m == RADIOP) listen(); close(1); used |= m == WEAPONS ? 1 : m == RADIOP ? 4 : 2; if (m == RADIOP) { P.dialT = 0.5f; return; }
    if (m == CREWW) { wheelPick(f, i); return; }
    if (i < weapons::NW) { takeOut(weapons::ORDER[i]); showPopup(S[i].name); }
    else if (i == weapons::NW) rob::toggleMask(); else biz::openQuickLook();
}
void update(const Input &in, float dt) {
    openT += dt; if (denyT > 0) denyT -= dt;
    fill();
    float x = in.lx, y = in.ly; if (in.rx * in.rx + in.ry * in.ry > x * x + y * y) { x = in.rx; y = in.ry; }
    int was = sel; bool push = x * x + y * y > 0.45f * 0.45f;
    if (stale) {   // already running when you opened it: that direction isn't a choice until the stick moves
        if (!push) stale = false; else { float a = atan2f(x, -y); if (staleA > 9) staleA = a; if (fabsf(wrapAngle(a - staleA)) > 0.6f) stale = false; else push = false; }
    }
    if (mode == WEAPONS || mode == RADIOP) {   // Chinatown Wars on PSP: a page of what you're carrying, stick or d-pad to move, CROSS to pick
        static float rep = 0; int dx = 0, dy = 0; if (sel < 0) sel = 0; rep -= dt;
        if (in.pressed & B_LEFT) dx = -1; else if (in.pressed & B_RIGHT) dx = 1; else if (in.pressed & B_UP) dy = -1; else if (in.pressed & B_DOWN) dy = 1;
        else if (!push) rep = 0; else if (rep <= 0) { if (fabsf(x) > fabsf(y)) dx = x > 0 ? 1 : -1; else dy = y > 0 ? 1 : -1; rep = 0.24f; }
        if (dx || dy) { const int C = cols(), rowsN = (nS + C - 1) / C; int c = sel % C, r = sel / C; c = (c + dx + C) % C; r = (r + dy + rowsN) % rowsN; sel = std::min(r * C + c, nS - 1); pointed = true; }
    } else if (push) {
        float a = atan2f(x, -y); if (a < 0) a += 2 * PIE;   // clockwise from the top; a little stickiness round the current slice
        float st = 2 * PIE / nS; int n = (int)floorf(a / st + 0.5f) % nS;
        float off = sel >= 0 ? fabsf(wrapAngle(a - sel * st)) : 9; if (off > st * 0.6f) sel = n;
        pointed = true;
    } else if (!(in.pressed & B_RIGHT)) {
        if (in.pressed & B_DOWN) sel = (sel + 1) % nS; else if (in.pressed & (B_UP | B_LEFT)) sel = (sel + nS - 1) % nS;
    }
    if (sel != was) { audio::ui(5); if (mode == RADIOP) listen(); }
    if (mode == CREWW && (in.pressed & (B_L | B_R))) { tab = (tab + ((in.pressed & B_R) ? 1 : 2)) % 3; fill(); audio::ui(0); }
    if (mode == CREWW && openT > 0.03f) {
        if (in.pressed & B_RIGHT) { if (pointed) pick(); else if (quick.slot >= 0) { close(1); used |= 2; smartGo(); } else close(2); return; }   // the same button again: the obvious thing
        if (in.pressed & B_SQUARE) { if (sel < 0 || !both(sel)) { denyT = 0.35f; audio::ui(2); } else { const int i = sel, op = S[sel].op; close(1); used |= 2; orderAll(i, op); } return; }   // all of them
        if ((in.pressed & B_TRIANGLE) && who() < econ::CREW) { if (!S[0].ok) { sel = 0; denyT = 0.35f; audio::ui(2); } else { const int f = who(); close(1); used |= 2; wheelPick(f, 0); } return; }
    }
    if (in.pressed & B_CROSS) { pick(); return; }
    if ((in.pressed & (B_CIRCLE | B_START)) || (openT > 0.05f && mode == WEAPONS && (in.pressed & opener))) { close(2); return; }
    if (held && !(in.held & opener)) { held = false; if (openT > 0.25f && pointed && sel >= 0 && S[sel].ok) pick(); }   // held, pointed, let go
}

// ---------------------------------------------------------------- drawing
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
    case IC_SLOW: T(-9, -13, 11, 0, -9, 13, c); break;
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
    case IC_W0 + weapons::W_FISTS: icon(IC_FIST, x, y, s, c, bg, a); break; case IC_W0 + weapons::W_PISTOL: icon(IC_PISTOL, x, y, s, c, bg, a); break; case IC_W0 + weapons::W_SMG: icon(IC_SMG, x, y, s, c, bg, a); break; case IC_W0 + weapons::W_SHOTGUN: icon(IC_SHOTGUN, x, y, s, c, bg, a); break;
    case IC_W0 + weapons::W_MAGNUM: B(-23, -8, 24, 5, c); B(-15, -3, 14, 2.5f, c); O(4, -4, 6.5f, c); O(4, -4, 2, bg); B(6, -9, 8, 9, c); hud::quad2D(x + 8 * s, y - 2 * s, x + 16 * s, y - 3 * s, x + 22 * s, y + 11 * s, x + 13 * s, y + 13 * s, c, a); B(1, 3, 7, 2, c); break;
    case IC_W0 + weapons::W_RIFLE: B(-28, -5, 14, 3, c); B(-16, -8, 13, 8, c); B(-4, -8, 18, 9, c); B(-1, -12, 9, 3, c); hud::quad2D(x - 1 * s, y + 1 * s, x + 5 * s, y + 1 * s, x + 2 * s, y + 13 * s, x - 5 * s, y + 11 * s, c, a); B(8, 1, 4.5f, 9, c); hud::quad2D(x + 14 * s, y - 7 * s, x + 27 * s, y - 7 * s, x + 27 * s, y + 6 * s, x + 14 * s, y - 1 * s, c, a); break;
    case IC_W0 + weapons::W_MINIGUN: for (int i = 0; i < 3; i++) B(-28, -9 + i * 5.5f, 30, 3.6f, c); B(-18, -11, 3, 19, c); B(2, -12, 17, 21, c); B(6, -18, 9, 4, c); B(18, -7, 9, 4, c); B(18, 2, 9, 4, c); B(4, 9, 11, 7, c); break;
    case IC_W0 + weapons::W_ROCKET: B(-20, -7, 42, 9, c); T(-20, -9, -20, 4, -30, -2.5f, c); T(27, -11, 27, 6, 18, -2.5f, c); B(-4, 2, 5, 10, c); B(8, 2, 5, 8, c); B(-10, -12, 6, 5, c); break;
    case IC_W0 + weapons::W_FLAME: B(-14, -7, 26, 6, c); B(12, -3, 6, 4, c); hud::quad2D(x - 2 * s, y - 1 * s, x + 14 * s, y - 1 * s, x + 14 * s, y + 13 * s, x - 2 * s, y + 13 * s, c, a); T(-14, -10, -14, 2, -29, -9, c); T(-14, -8, -14, 4, -25, 3, c); B(1, 3, 10, 2, bg); break;
    case IC_W0 + weapons::W_GRENADE: O(-1, 4, 11, c); B(-5, -12, 8, 7, c); hud::quad2D(x + 2 * s, y - 12 * s, x + 11 * s, y - 10 * s, x + 14 * s, y + 3 * s, x + 11 * s, y + 4 * s, c, a); L(-11, 3, 9, 3, 1.6f, bg); L(-1, -5, -1, 14, 1.6f, bg); break;
    case IC_W0 + weapons::W_MOLOTOV: B(-8, -3, 16, 19, c); hud::quad2D(x - 3.5f * s, y - 11 * s, x + 3.5f * s, y - 11 * s, x + 8 * s, y - 2 * s, x - 8 * s, y - 2 * s, c, a); T(-5, -11, 6, -11, -1, -22, c); T(0, -11, 8, -11, 8, -19, c); B(-8, 3, 16, 6, bg); break;
    case IC_W0 + weapons::W_KATANA: L(-26, 7, 6, -1.5f, 3.4f, c); L(6, -1.5f, 12, -3.4f, 3.4f, c); T(-26, 5, -26, 9, -31, 10, c); L(10, -9, 14, 3, 3, c); L(14, -4, 28, -8.5f, 4.6f, c); break;
    case IC_W0 + weapons::W_BAT: L(20, -14, 6, -4, 4, c); hud::quad2D(x + 8 * s, y - 8 * s, x + 11 * s, y - 3 * s, x - 18 * s, y + 18 * s, x - 25 * s, y + 9 * s, c, a); O(-20, 13, 5, c); O(21, -15, 3.6f, c); break;
    case IC_W0 + weapons::W_MACHETE: hud::quad2D(x - 27 * s, y - 2 * s, x + 6 * s, y - 6 * s, x + 6 * s, y + 3 * s, x - 22 * s, y + 9 * s, c, a); B(6, -7, 3, 12, c); hud::quad2D(x + 9 * s, y - 5 * s, x + 25 * s, y - 4 * s, x + 26 * s, y + 6 * s, x + 9 * s, y + 3 * s, c, a); O(14, -0.5f, 1.4f, bg); O(20, 0.5f, 1.4f, bg); break;
    case IC_W0 + weapons::W_SAW: B(-29, -4, 30, 9, c); O(-28, 0.5f, 4.5f, c); for (int i = 0; i < 5; i++) { T(-26 + i * 6.f, -4, -22 + i * 6.f, -4, -25 + i * 6.f, -7.5f, c); T(-26 + i * 6.f, 5, -22 + i * 6.f, 5, -23 + i * 6.f, 8.5f, c); } B(0, -9, 19, 19, c); L(3, -9, 6, -15, 3, c); L(6, -15, 14, -15, 3, c); B(19, -5, 8, 3.5f, c); B(19, 6, 8, 3.5f, c); B(24, -5, 3.5f, 14, c); break;
    case IC_W0 + weapons::W_GOLF: L(17, -19, -9, 12, 2.6f, c); L(20, -22.5f, 11, -12, 5, c); hud::quad2D(x - 12 * s, y + 8 * s, x - 6 * s, y + 14 * s, x - 15 * s, y + 18 * s, x - 25 * s, y + 12 * s, c, a); O(-24, 2, 3, c); break;
    case IC_W0 + weapons::W_BREAD: L(-20, 9, 18, -8, 12, c); O(-20, 9, 6, c); O(18, -8, 6, c); for (int i = 0; i < 4; i++) L(-15 + i * 9.f, 10.5f - i * 4, -13 + i * 9.f, 1.5f - i * 4, 2, bg); break;
    case IC_MASK: for (int k = -1; k <= 1; k += 2) hud::quad2D(x + k * 5 * s, y - 9 * s, x + k * 13 * s, y - 5 * s, x + k * 13 * s, y - 17 * s, x + k * 13 * s, y - 17 * s, c, a); O(0, 0, 13.5f, c); B(-11, -4, 22, 7, bg); O(-5, -0.5f, 2.4f, c); O(5, -0.5f, 2.4f, c); O(0, 7, 2.6f, bg); break;   // a raccoon
    case IC_HAT: O(0, -1, 11, c); B(-13, -1, 26, 12, bg); B(-13, -2, 31, 4.5f, c); B(-12, 9, 10, 6, c); B(2, 9, 10, 6, c); B(-2, 10, 4, 2, c); break;
    }
}
static void centred(float cx, float y, const char *t, float size, RGB c, uint8_t a, bool outline = true) { text2D(cx - textWidth(t, size) / 2 + size * 0.5f, y, t, size, c, a, 0, outline); }
static void key(float x, float y, const char *k, const char *t, uint8_t a) {   // a button chip and what it does
    float w = textWidth(k, 1.7f) + 12; rect2D(x, y - 5, w, 23, rgb(240, 220, 188), a); text2D(x + 7, y, k, 1.7f, rgb(29, 23, 21), a, 0, false);
    text2D(x + w + 8, y, t, 1.7f, rgb(255, 255, 255), a);
}
static float keyW(const char *k, const char *t) { return textWidth(k, 1.7f) + 20 + textWidth(t, 1.7f); }

void orderIcon(int ic, float x, float y, float s, RGB c, RGB bg, uint8_t a) { icon(ic, x, y, s, c, bg, a); }
void weaponIcon(int w, float x, float y, float s, uint8_t a, bool plain) {   // the HUD's silhouette: white with an ink edge
    static const float OX[] = {-2, 2, 0, 0, -1.5f, 1.5f, -1.5f, 1.5f}, OY[] = {0, 0, -2, 2, -1.5f, -1.5f, 1.5f, 1.5f}; const int ic = IC_W0 + (w < 0 || w >= weapons::NW ? 0 : w);
    if (!plain) for (int i = 0; i < 8; i++) icon(ic, x + OX[i], y + OY[i], s, hud::INK, hud::INK, a);
    icon(ic, x, y, s, plain ? hud::INK : rgb(255, 255, 255), plain ? rgb(255, 98, 36) : hud::INK, a);
}
static void fitted(float x, float y, const char *t, float size, float w, RGB c, uint8_t a) { const float s = std::min(size, w / std::max(1.f, textWidth(t, 1))); text2D(x, y + (size - s) * 3.5f, t, s, c, a, 0, false); }
static void drawWeaponPage(float dt) {
    animT += dt; float k = hud::easeOut(animT / 0.16f); uint8_t A = (uint8_t)(255 * k); RGB col = hud::ORANGE; begin2D();
    rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(21, 17, 15), (uint8_t)(120 * k));
    const float TW = 119, TH = 90, G = 9, W = TW * 7 + G * 6 + 32, X = 480 - W / 2, Y = 58 + (1 - k) * 40, H = 424;
    hud::frame2D(X, Y, W, H, A); hud::plate2D(X - 6, Y - 24, "WEAPONS", A, 3.2f);
    for (int i = 0; i < nS; i++) {
        hot[i] = approach(hot[i], i == sel ? 1.f : 0.f, 14 * dt); const bool ok = S[i].ok, s = i == sel, gun = i < weapons::NW; const int wp = gun ? weapons::ORDER[i] : 0; const bool cur = gun && weapons::inv.cur == wp;
        const float x = X + 16 + (i % 7) * (TW + G) + (s && denyT > 0 ? sinf(denyT * 60) * 5 * denyT / 0.35f : 0), y = Y + 30 + (i / 7) * (TH + G), e = 2.5f + 2.5f * hot[i];
        const RGB bg = s ? (ok ? col : rgb(134, 123, 105)) : ok ? rgb(80, 65, 57) : rgb(44, 36, 31), fg = s ? rgb(29, 23, 21) : ok ? rgb(255, 255, 255) : rgb(98, 88, 76);
        rect2D(x - e, y - e, TW + 2 * e, TH + 2 * e, s ? rgb(255, 255, 255) : hud::INK, A); if (s) rect2D(x - 2.5f, y - 2.5f, TW + 5, TH + 5, hud::INK, A);
        rect2D(x, y, TW, TH, bg, A); hud::quad2D(x, y, x + TW * 0.45f, y, x + TW * 0.2f, y + TH, x, y + TH, mix(bg, rgb(255, 255, 255), ok || s ? 0.1f : 0.03f), A);   // a comic slash of light
        icon(S[i].icon, x + TW / 2, y + 38, gun ? 1.45f : 1.25f, fg, bg, A); fitted(x + 8, y + TH - 19, S[i].name, 1.6f, TW - 14, fg, A);
        if (weapons::armed(wp) && gun && ok) { char n[12]; snprintf(n, sizeof n, "%d", weapons::inv.ammo[wp]); text2D(x + TW - 7 - textWidth(n, 1.6f), y + 7, n, 1.6f, fg, A, 0, false); }
        if (cur) { hud::slant2D(x + 4, y + 5, 46, 15, 3, hud::INK, A); text2D(x + 11, y + 8.5f, "IN HAND", 0.95f, col, A, 0, false); }
    }
    float y = Y + 332; rect2D(X, y, W, H - 332, rgb(26, 21, 18), A); rect2D(X, y, W, 4, col, A);   // what you're looking at
    if (sel >= 0 && sel < nS) {
        text2D(X + 20, y + 17, S[sel].name, 3.0f, S[sel].ok ? col : rgb(255, 120, 100), A, 0, false); fitted(X + 20, y + 54, S[sel].text, 1.8f, W - 300, rgb(226, 207, 176), A);
        if (sel < weapons::NW) { const int w = weapons::ORDER[sel]; const weapons::Def &d = weapons::DEFS[w]; const char *N[] = {"POWER", "SPEED", "RANGE"}; float V[] = {w ? sqrtf(d.dmg * d.pellets / 170.f) : 0.2f, sqrtf(d.rate / 20.f), w ? sqrtf(d.range / 90.f) : 0.12f}; if (w == weapons::W_SAW || w == weapons::W_FLAME) V[0] = 0.95f;
            for (int i = 0; i < 3; i++) { float bx = X + W - 252, by = y + 18 + i * 21; text2D(bx, by, N[i], 1.7f, rgb(206, 189, 161), A, 0, false); rect2D(bx + 74, by, 160, 12, hud::INK, A); rect2D(bx + 76, by + 2, 156 * clampf(V[i], 0, 1), 8, col, A); } }
    }
    hud::drawPrompt(480, 508, "X: CHOOSE   O: CLOSE", 2.1f, A, 1); end2D();
}
static void drawRadioPage(float dt) {   // a dashboard's worth of buttons, each in its station's colours, and what's on along the bottom
    animT += dt; const float k = hud::easeOut(animT / 0.16f); const uint8_t A = (uint8_t)(255 * k); begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(21, 17, 15), (uint8_t)(120 * k));
    const float TW = 190, TH = 116, G = 12, W = TW * 4 + G * 3 + 36, X = 480 - W / 2, Y = 74 + (1 - k) * 40, H = 398; hud::frame2D(X, Y, W, H, A); hud::plate2D(X - 12, Y - 24, "RADIO", A, 3.2f); const int on = audio::stationNow(), n = nS - 2;
    for (int i = 0; i < nS; i++) {
        hot[i] = approach(hot[i], i == sel ? 1.f : 0.f, 14 * dt); const bool s = i == sel, st = i < n; const RGB c = st ? radio::tint(i) : rgb(206, 189, 161); const float x = X + 18 + (i % 4) * (TW + G), y = Y + 36 + (i / 4) * (TH + G), e = 3 + 3 * hot[i];
        const RGB bg = s ? c : mix(rgb(62, 51, 45), c, 0.10f), fg = s ? rgb(29, 23, 21) : rgb(255, 255, 255), ic = s ? rgb(29, 23, 21) : c;
        rect2D(x - e, y - e, TW + 2 * e, TH + 2 * e, s ? rgb(255, 255, 255) : hud::INK, A); if (s) rect2D(x - 3, y - 3, TW + 6, TH + 6, hud::INK, A); rect2D(x, y, TW, TH, bg, A); hud::quad2D(x, y, x + TW * 0.45f, y, x + TW * 0.2f, y + TH, x, y + TH, mix(bg, rgb(255, 255, 255), 0.1f), A);
        if (!s) rect2D(x, y, 6, TH, c, A);
        if (st) for (int b = 0; b < 9; b++) { const bool live = i == on; const float h = live ? 8 + 40 * radio::beat(b + i * 3) : 6 + 4 * ((b * 7 + i * 5) % 5); rect2D(x + TW / 2 - 60 + b * 13.5f, y + 68 - h, 9, h, ic, live || s ? A : (uint8_t)(A * 0.55f)); }
        else if (i == n) { circle2D(x + TW / 2, y + 42, 23, ic, A, 28); circle2D(x + TW / 2, y + 42, 16, bg, A, 28); rect2D(x + TW / 2 - 9, y + 14, 18, 18, bg, A); rect2D(x + TW / 2 - 3.5f, y + 14, 7, 26, ic, A); }
        else for (int b = 0; b < 10; b++) { const float h = 8 + b * 4.2f; rect2D(x + TW / 2 - 66 + b * 13.5f, y + 66 - h, 9, h, ic, b < audio::volume(1) ? A : (uint8_t)(A * 0.28f)); }
        fitted(x + 12, y + TH - 32, S[i].name, 2.0f, TW - 22, fg, A);
        if (i == (on < 0 ? n : on)) { hud::slant2D(x + TW - 46, y + 7, 40, 17, 4, hud::INK, A); text2D(x + TW - 36, y + 11, "ON", 1.2f, c, A, 0, false); }
    }
    const float y = Y + 296; const bool st = sel >= 0 && sel < n; const RGB c = st ? radio::tint(sel) : rgb(206, 189, 161); rect2D(X, y, W, H - 296, rgb(26, 21, 18), A); rect2D(X, y, W, 4, c, A);
    if (sel >= 0) { fitted(X + 20, y + 16, S[sel].name, 3.2f, W / 2 - 30, c, A); fitted(X + 20, y + 52, S[sel].text, 1.8f, W / 2 - 30, rgb(226, 207, 176), A); }
    if (st) { const char *tag, *ti, *by; audio::radioAbout(sel, tag, ti, by); text2D(X + W / 2 + 18, y + 18, "PLAYING NOW", 1.4f, rgb(166, 150, 126), A, 0, false); fitted(X + W / 2 + 18, y + 36, ti, 2.2f, W / 2 - 40, rgb(255, 255, 255), A); fitted(X + W / 2 + 18, y + 62, by, 1.7f, W / 2 - 40, c, A); }
    hud::drawPrompt(480, 500, sel == nS - 1 ? "X: TURN IT UP   O: CLOSE" : "X: KEEP THIS ONE   O: NEVER MIND", 2.1f, A, 1); end2D();
}
void draw(float dt) {
    if (mode == OFF) return;
    if (mode == RADIOP) { drawRadioPage(dt); return; }
    if (mode == WEAPONS) { drawWeaponPage(dt); return; }
    animT += dt; float k = clampf(animT / 0.14f, 0, 1); k = 1 - (1 - k) * (1 - k);
    uint8_t A = (uint8_t)(255 * k); const float cx = 480, cy = 256; float grow = 0.86f + 0.14f * k;
    int f = mode == CREWW ? who() : econ::who; RGB col = mode == WEAPONS ? rgb(255, 200, 60) : f < econ::CREW ? color(f) : rgb(255, 214, 90);
    begin2D();
    rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(21, 17, 15), (uint8_t)(178 * k)); rect2D(0, 480, SCREEN_W, SCREEN_H - 480, rgb(21, 17, 15), (uint8_t)(205 * k));
    float st = 2 * PIE / nS;   // GTA 6: hard-edged plates in a ring instead of pie slices, with this game's ink round them
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < nS; i++) {   // the chosen plate goes on top
        if ((i == sel) != (pass == 1)) continue;
        hot[i] = approach(hot[i], i == sel ? 1.f : 0.f, 12 * dt);
        float mid = i * st, h = hot[i]; bool ok = S[i].ok, s = i == sel, current = mode == WEAPONS && i < weapons::NW && weapons::inv.cur == i;
        float w = (172 + 14 * h) * grow, hh = (82 + 10 * h) * grow, shake = s && denyT > 0 ? sinf(denyT * 60) * 5 * denyT / 0.35f : 0;
        float ix = cx + sinf(mid) * 292 * grow + shake, iy = cy - cosf(mid) * 162 * grow, x = ix - w / 2, y = iy - hh / 2;
        rect2D(x + 5, y + 6, w, hh, rgb(0, 0, 0), (uint8_t)(110 * k)); rect2D(x - 4, y - 4, w + 8, hh + 8, hud::INK, A);
        RGB bgc = s ? (ok ? col : rgb(134, 123, 105)) : ok ? rgb(62, 51, 44) : rgb(37, 30, 26), fg = s ? rgb(29, 23, 21) : ok ? rgb(255, 255, 255) : rgb(125, 114, 98);
        rect2D(x, y, w, hh, bgc, A); if (!s && ok) rect2D(x, y, w, 3, mix(bgc, rgb(255, 255, 255), 0.22f), A);
        if (current && !s) rect2D(x, y + hh - 5, w, 5, col, A);
        if (quick.slot == i && (quick.who == f || quick.who == econ::CREW) && !pointed) { const float p = 0.5f + 0.5f * sinf(animT * 7); hud::slant2D(ix - 54, y - 17, 108, 22, 5, hud::INK, A); hud::slant2D(ix - 51, y - 14, 102, 16, 4, mix(rgb(255, 255, 255), rgb(255, 226, 120), p), A); hud::buttonGlyph(ix - 44, y - 6, hud::BG_DPAD, 1.5f, A); text2D(ix - 24, y - 11, "PRESS AGAIN", 1.25f, rgb(29, 23, 21), A, 0, false); }
        icon(S[i].icon, ix, iy - 12, (mode == WEAPONS ? 1.35f : 1.1f) * grow, fg, bgc, A);
        float ts = std::min(1.9f, (w - 14) / textWidth(S[i].name, 1)); centred(ix, y + hh - 21, S[i].name, ts, fg, A, false);
        if (mode == WEAPONS && i && i < weapons::NW) { char n[12]; snprintf(n, sizeof n, "%d", weapons::inv.ammo[i]); text2D(x + w - textWidth(n, 1.7f) - 7, y + 7, n, 1.7f, fg, A, 0, false); }
    }
    // the middle: who or what this is about
    circle2D(cx, cy, 76 * grow, hud::INK, A, 40); circle2D(cx, cy, 71 * grow, rgb(43, 35, 31), A, 40);
    if (f < econ::CREW) {
        circle2D(cx, cy - 28, 24, hud::INK, A, 24); circle2D(cx, cy - 28, 21, healthOf(f) > 0 ? col : rgb(96, 78, 68), A, 24);
        char ini[2] = {"NYV"[f % 3], 0}; centred(cx, cy - 40, ini, 3.4f, rgb(255, 255, 255), A);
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
        rect2D(x - 38, y + 1, 28, 24, rgb(240, 220, 188), A); text2D(x - 29, y + 6, "L", 1.9f, rgb(29, 23, 21), A, 0, false);
        rect2D(x + w * 3 + 26, y + 1, 28, 24, rgb(240, 220, 188), A); text2D(x + w * 3 + 35, y + 6, "R", 1.9f, rgb(29, 23, 21), A, 0, false);
        for (int i = 0; i < 3; i++) { bool on = i == tab; hud::panel2D(x + i * (w + 8), y, w, 26, 6, on ? C[i] : rgb(54, 44, 39), A); centred(x + i * (w + 8) + w / 2 + 3, y + 7, N[i], 1.9f, on ? rgb(29, 23, 21) : rgb(216, 198, 169), A, false); }
    }
    // what the chosen slice will do, in plain words
    if (sel >= 0 && sel < nS) {
        const char *t = S[sel].text; float w = std::max(260.f, textWidth(t, 1.8f) + 44), y = 487; RGB c = S[sel].ok ? col : rgb(255, 120, 100);
        hud::panel2D(cx - w / 2, y, w, 25, 7, rgb(43, 35, 31), A); hud::slant2D(cx - w / 2, y, 7, 25, 7, c, A); centred(cx + 3, y + 7, t, 1.8f, S[sel].ok ? rgb(255, 255, 255) : rgb(255, 170, 150), A, false);
    }
    {   // the buttons along the bottom: what each would do with the slice you're on
        struct { int g; const char *t; bool on; } K[4]; int n = 0; static char sw[24]; const bool one = f < econ::CREW;
        char tell[24]; snprintf(tell, sizeof tell, one ? sel == 0 ? "SWITCH" : "TELL %s" : "TELL BOTH", one ? name(f) : ""); K[n++] = {hud::BG_CROSS, tell, sel >= 0 && S[sel].ok}; if (one && partners() > 1) K[n++] = {hud::BG_SQ, "TELL BOTH", sel >= 0 && both(sel)}; if (one) { snprintf(sw, sizeof sw, "PLAY AS %s", name(f)); K[n++] = {hud::BG_TRI, sw, S[0].ok}; } K[n++] = {hud::BG_CIRC, "CLOSE", true};
        float w = -30; for (int i = 0; i < n; i++) w += 30 + textWidth(K[i].t, 1.7f) + 32; float x = cx - w / 2, y = 531;
        for (int i = 0; i < n; i++) { const uint8_t a = K[i].on ? A : (uint8_t)(A * 0.4f); hud::buttonGlyph(x, y, K[i].g, 2.4f, a); text2D(x + 28, y - 6, K[i].t, 1.7f, rgb(255, 255, 255), a); x += 30 + textWidth(K[i].t, 1.7f) + 32; }
    }
    end2D();
}
}
