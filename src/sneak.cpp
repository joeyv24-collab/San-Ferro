// Creeping about. CIRCLE goes low: slower, a fraction of the noise, and people have to be a lot closer to notice. This file also
// owns the two lock games, played with both hands while the city carries on around you:
//   snap gun  - R kicks every loose pin into the air; for a moment they're all above the line at once and it goes green: L turns it then, and two
//               of them stay up. Turn too early or too late, or snap again before they've settled, and it binds: a noise, a jammed hand and a
//               pin back down. Hammering the buttons gets you nowhere, which is the point.
//   slim jim  - feel along the inside of a car door for the rod, then pull. Three wrong pulls and the car starts shouting.
// Either one can be skipped with SQUARE, which is quicker and which everybody hears.
#include "game.h"
#include "hud.h"
#include "audio.h"
#include "world.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

namespace sneak {
enum { OFF, LOCK, JIM_ }; static int mode = OFF, res = 0; static float T = 0, bangR = 0, bangT = 0, doneT = 0, whT = 0; static bool whNow = false; static float whX, whZ;
static float rnd01() { return (rand() & 4095) / 4095.f; }
// ---- the lock
struct Pin { float h = 0, v = 0, key = 0, wait = 0; bool set = false; float flash = 0; }; static Pin pin[7]; static int npin = 5, snaps = 0; static float stX = 0, stZ = 0; static bool stand_ = false;
static float trig = 0, turn = 0, shakeT = 0, jamT = 0, airT = 9, greenT = 0; static int round_ = 0; static const char *oops = ""; static bool turnedOk = false;
static const float LINE = 0.42f, GRAV = 7.2f;
// ---- the car door
static uint32_t jimCar = 0; static float jx = 0.5f, rodAt = 0.5f, jv = 0, pull = 0, slip = 0; static int strikes = 0; static float side_ = 1;

float noise() {
    float r = 0; if (P.car >= 0) r = 0; else if (P.rollT > 0) r = 7; else if (P.speed > 8.4f) r = 15; else if (P.speed > 4.f) r = P.crouch ? 3 : 8.5f; else if (P.speed > 0.4f) r = P.crouch ? 1.3f : 4.2f;
    return bangT > 0 ? std::max(r, bangR) : r;
}
void bang(float r) { if (bangT <= 0 || r > bangR) bangR = r; bangT = 0.25f; }
bool busy() { return mode != OFF; } bool jimming() { return mode == JIM_; }
int result() { int r = res; res = 0; return r; }
void quit() { mode = OFF; res = 0; }
static void end(int r) { res = r; mode = OFF; doneT = 0; }
void startLock(int pins, float x, float z) {
    mode = LOCK; stand_ = false; T = 0; res = 0; doneT = 0; npin = std::max(3, std::min(7, pins)); snaps = 0; trig = turn = shakeT = jamT = greenT = 0; airT = 9; round_ = 0; oops = ""; turnedOk = false; P.speed = 0; P.h = atan2f(x - P.x, z - P.z); P.crouch = true;
    for (int i = 0; i < npin; i++) { pin[i] = Pin(); pin[i].key = 0; }
}
void standAt(float x, float z) { stX = x; stZ = z; stand_ = true; }
void startJim(uint32_t car, float side) { mode = JIM_; T = 0; res = 0; doneT = 0; jimCar = car; side_ = side; jx = 0.5f; jv = pull = slip = 0; strikes = 0; do rodAt = 0.12f + 0.76f * rnd01(); while (fabsf(rodAt - 0.5f) < 0.14f); P.speed = 0; }
bool canWhistle() { return whT <= 0; }
float whistleAge() { return whT > 0 ? 2.2f - whT : 9.f; }
bool whistled(float &x, float &z) { x = whX; z = whZ; return whNow; }

void update(float dt, const Input &in) {
    if (bangT > 0) bangT -= dt; whNow = false; if (whT > 0) whT -= dt;
    if (mode == OFF) {
        if (P.crouch && P.car < 0 && (in.pressed & B_L) && canWhistle() && P.aimT <= 0 && P.downT <= 0 && !rob::shoutJob()) { whT = 2.2f; whNow = true; whX = P.x; whZ = P.z; audio::lock(6); bodyClip(P, "Whistle"); peds::hear(P.x, P.z, 11); }   // psst
        return;
    }
    T += dt;
    if (doneT > 0) { if ((doneT -= dt) <= 0) end(1); return; }
    if (P.downT > 0 || (in.pressed & (B_CIRCLE | B_START))) { audio::ui(2); end(3); return; }
    if (in.pressed & B_SQUARE) { end(2); return; }
    if (mode == LOCK) {
        if (stand_) { const float k = clampf(9 * dt, 0, 1); P.x += (stX - P.x) * k; P.z += (stZ - P.z) * k; }
        trig = std::max(0.f, trig - dt * 5); turn = std::max(0.f, turn - dt * (turnedOk ? 2.2f : 5)); shakeT = std::max(0.f, shakeT - dt); int left = 0;
        for (int i = 0; i < npin; i++) { Pin &p = pin[i]; p.flash = std::max(0.f, p.flash - dt * 2.5f); if (p.set) continue; left++; if (p.wait > 0) continue; p.h += p.v * dt; p.v -= GRAV * (1 + 0.10f * round_) * dt; if (p.h <= 0 && p.v <= 0) { p.h = 0; p.v = p.v < -1.6f ? -p.v * 0.20f : 0; } }
        airT += dt; jamT = std::max(0.f, jamT - dt); bool rest = true, up = left > 0; for (int i = 0; i < npin; i++) { Pin &p = pin[i]; if (p.set) continue; if (p.wait > 0) { p.wait -= dt; if (p.wait <= 0) { p.h = 0.02f; p.v = p.key; } rest = false; } else if (p.h > 0.015f || fabsf(p.v) > 0.1f) rest = false; if (p.h <= LINE) up = false; }
        if (up && greenT <= 0) audio::lock(7); greenT = up ? greenT + dt : 0;                                     // a tick as the last one clears
        auto slip = [&](const char *why) { oops = why; jamT = 0.75f; shakeT = 0.3f; turn = 1; turnedOk = false; audio::lock(2); bang(6); for (int i = 0; i < npin; i++) if (!pin[i].set) { pin[i].wait = 0; pin[i].v = std::min(pin[i].v, 0.f); } for (int i = npin - 1; i >= 0; i--) if (pin[i].set) { pin[i].set = false; pin[i].h = LINE; pin[i].v = 0; if (round_ > 0 && (npin - left) % 2 == 0) round_--; left++; break; } };
        const bool snap_ = (in.pressed & (B_R | B_CROSS)) != 0, turn_ = (in.pressed & (B_L | B_TRIANGLE)) != 0 && T > 0.25f;
        if (jamT > 0) {}                                                                                                  // hand's still ringing
        else if (snap_ && turn_) slip("ONE AT A TIME");
        else if (snap_) {
            if (!rest) slip("LET THEM SETTLE");
            else { trig = 1; snaps++; airT = 0; audio::lock(0); bang(2.6f); const float quick = 1 + 0.10f * round_; int k = 0; for (int i = 0; i < npin; i++) if (!pin[i].set) { const float top = (0.60f + 0.17f * rnd01()) / (1 + 0.05f * round_); pin[i].key = sqrtf(2 * GRAV * quick * top); pin[i].wait = 0.004f + 0.11f * rnd01(); k++; } (void)k; }
        } else if (turn_) {
            if (!up) slip(airT > 2 ? "SNAP IT FIRST" : airT < 0.36f ? "TOO SOON" : "TOO LATE");
            else { turn = 1; turnedOk = true; round_++; audio::lock(1); int n = 0; for (int i = 0; i < npin && n < 2; i++) if (!pin[i].set) { pin[i].set = true; pin[i].flash = 1; pin[i].h = LINE; pin[i].v = 0; n++; left--; } if (left == 1 && npin > 2) { for (int i = 0; i < npin; i++) if (!pin[i].set) { pin[i].set = true; pin[i].flash = 1; pin[i].h = LINE; left--; } } for (int i = 0; i < npin; i++) if (!pin[i].set) pin[i].v = std::min(pin[i].v, -3.f); }
        }
        if (left == 0) { audio::lock(3); doneT = 0.55f; }
        return;
    }
    // ---- slim jim
    float s = fabsf(in.lx) > fabsf(in.rx) ? in.lx : in.rx; if (in.held & B_LEFT) s = -1; if (in.held & B_RIGHT) s = 1;
    if (slip > 0) { slip -= dt; pull = std::max(0.f, pull - dt * 4); return; }
    jv = approach(jv, fabsf(s) > 0.25f ? s * 0.62f : 0, 6 * dt); float o = jx; jx = clampf(jx + jv * dt, 0.04f, 0.96f);
    static float tick = 0; float near_ = fabsf(jx - rodAt); tick += fabsf(jx - o); if (tick > 0.035f + near_ * 0.12f) { tick = 0; audio::lock(7); }   // the closer you are the faster it ticks
    bool up = (in.pressed & (B_CROSS | B_TRIANGLE | B_UP | B_R)) || in.ly < -0.75f || in.ry < -0.75f; static bool was = false; bool go = up && !was; was = up;
    if (go && T > 0.2f) {
        if (near_ < 0.05f) { audio::lock(3); pull = 1; doneT = 0.32f; }
        else { strikes++; slip = 0.35f; pull = 0.35f; audio::lock(2); bang(5); if (strikes >= 3) end(4); }
    }
}
const char *clip(float &t) { t = T; if (mode == LOCK && jamT > 0) { t = 0.75f - jamT; return "Jam"; } return mode == LOCK ? "Pick" : mode == JIM_ ? "Jim" : 0; }

// ---------------------------------------------------------------- what it looks like
static void ring2D(float cx, float cy, float r, RGB c, uint8_t a, RGB in) { circle2D(cx, cy, r + 3, hud::INK, a, 28); circle2D(cx, cy, r, c, a, 28); circle2D(cx, cy, r - 5, in, a, 26); }
static void drawLock() {
    const float sh = shakeT > 0 ? sinf(T * 90) * 5 * shakeT / 0.3f : 0, w = 96 + npin * 52.f, h = 214, CX = SCREEN_W * 0.70f, x = CX - w / 2 + 22 + sh, y = 150; const RGB brass = rgb(214, 170, 82), brassD = rgb(150, 108, 48), steel = rgb(196, 202, 214), gold = rgb(255, 206, 84), green = rgb(96, 230, 128), hole = rgb(38, 30, 34);
    hud::panel2D(x - 118, y - 40, w + 190, h + 92, 10, rgb(43, 35, 31), 238); hud::slant2D(x - 110, y - 40, 250, 26, 4, rgb(255, 206, 64), 255); text2D(x - 96, y - 34, "SNAP GUN", 2.2f, rgb(29, 23, 21), 255, 0.1f, false);
    rect2D(x - 5, y - 1, w + 10, h + 6, hud::INK); rect2D(x, y + 4, w, h - 4, brass); rect2D(x, y + 4, w, 10, rgb(240, 202, 118));                       // the lock, sawn in half
    float ly = y + 112, cylTop = ly, cylBot = y + h - 8; rect2D(x, ly - 2, w, cylBot - cylTop + 2, brassD); rect2D(x - 6, y + h - 66, w + 6, 30, hole);              // the bit that turns, the keyway
    bool all = true; for (int i = 0; i < npin; i++) all &= pin[i].set;
    for (int i = 0; i < npin; i++) {
        Pin &p = pin[i]; float px = x + 34 + i * 52, pw = 30; rect2D(px - 2, y + 18, pw + 4, h - 84, hole);
        float lift = std::min(p.h * 118, 92.f), kb = y + h - 66, kh = 0, base = ly - 2;                                      // key pin below the line, driver pin sitting on it
        float dy = base - lift, dh = 34; bool up = p.set || p.h > LINE;
        for (int k = 0; k < 5; k++) { float t0 = y + 20, t1 = dy - dh; float a = t0 + (t1 - t0) * k / 5, b = (t1 - t0) / 5; hud::quad2D(px + 3, a, px + pw - 3, a + b * 0.5f, px + pw - 3, a + b * 0.5f + 3, px + 3, a + 3, rgb(150, 150, 160), 255); }   // spring
        rect2D(px - 1, dy - dh - 1, pw + 2, dh + 2, hud::INK); rect2D(px, dy - dh, pw, dh, up ? green : steel); rect2D(px + 4, dy - dh + 3, 6, dh - 6, up ? rgb(214, 255, 222) : rgb(236, 240, 246));
        rect2D(px - 1, base + 1, pw + 2, kb - base - 1, hud::INK); rect2D(px, base + 2, pw, kb - base - 4, gold); hud::quad2D(px, kb - 2, px + pw, kb - 2, px + pw / 2 + 4, kb + 7, px + pw / 2 - 4, kb + 7, gold, 255); (void)kh;
        if (p.flash > 0) circle2D(px + pw / 2, base - 20, 18 + 22 * (1 - p.flash), green, (uint8_t)(120 * p.flash), 18);
    }
    const bool go = greenT > 0; float glow = 0.5f + 0.5f * sinf(T * 6); if (go) rect2D(x - 12, ly - 9, w + 24, 17, green, 90); rect2D(x - 8, ly - (go ? 5 : 3), w + 16, go ? 9 : 5, all || go ? green : rgb(255, (uint8_t)(90 + 60 * glow), 70));                                // the line everything has to clear
    // the gun: a needle in the keyway, a body, a trigger that jumps
    float gx = x - 8, gy = y + h - 51 - trig * 5; rect2D(gx - 24, gy - 4, w + 10, 7, rgb(224, 228, 236)); rect2D(gx - 24, gy + 1, w + 10, 2, rgb(150, 156, 170)); hud::quad2D(gx - 92, gy - 26, gx - 22, gy - 16, gx - 22, gy + 14, gx - 92, gy + 14, rgb(206, 62, 54), 255); rect2D(gx - 92, gy - 6, 70, 5, rgb(150, 36, 36));
    hud::quad2D(gx - 88, gy + 14, gx - 56, gy + 14, gx - 66, gy + 78, gx - 100, gy + 74, rgb(60, 54, 62), 255); hud::quad2D(gx - 50 + trig * 9, gy + 14, gx - 40 + trig * 9, gy + 14, gx - 46 + trig * 12, gy + 42, gx - 54 + trig * 12, gy + 42, rgb(30, 28, 34), 255);
    // the wrench and how far it's got
    { float a = -0.5f + (all ? 1.f : turn * (turnedOk ? 0.5f : 0.16f)) * 1.4f, cx = x + w + 34, cy = y + h - 60; ring2D(cx, cy, 24, rgb(228, 190, 104), 255, rgb(120, 84, 38)); float c = cosf(a), s = sinf(a); hud::quad2D(cx - s * 4, cy + c * 4, cx + c * 20 - s * 4, cy + s * 20 + c * 4, cx + c * 20 + s * 4, cy + s * 20 - c * 4, cx + s * 4, cy - c * 4, all ? green : hud::INK, 255); }
    hud::drawPrompt(CX - 14, y + h + 16, jamT > 0 ? oops : go ? "L: TURN IT NOW" : airT < 1.1f && !turnedOk ? "WAIT FOR GREEN" : "R: SNAP, THEN L ON GREEN", jamT > 0 || go ? 2.5f : 2.f, 255); hud::drawPrompt(CX - 14, y + h + 40, "SQUARE: KICK IT IN   O: LEAVE IT", 1.6f, 255);
}
static void drawJim() {
    Car *c = carById(jimCar); RGB col = c ? carColor(*c) : rgb(200, 60, 60); const float w = 400, h = 168, CX = SCREEN_W * 0.72f, x = CX - w / 2, y = 176; float near_ = 1 - clampf(fabsf(jx - rodAt) / 0.30f, 0, 1); near_ *= near_; const bool on = fabsf(jx - rodAt) < 0.05f; const RGB green = rgb(96, 230, 128);
    hud::panel2D(x - 34, y - 66, w + 68, h + 138, 10, rgb(43, 35, 31), 238); hud::slant2D(x - 26, y - 66, 230, 26, 4, rgb(255, 206, 64), 255); text2D(x - 12, y - 60, "SLIM JIM", 2.2f, rgb(29, 23, 21), 255, 0.1f, false);
    hud::quad2D(x + 34, y - 26, x + w - 20, y - 26, x + w, y + 14, x, y + 14, rgb(86, 128, 156), 255); hud::quad2D(x + 60, y - 26, x + 110, y - 26, x + 70, y + 14, x + 20, y + 14, rgb(150, 190, 210), 200);   // window
    rect2D(x - 5, y + 9, w + 10, h - 4, hud::INK); rect2D(x, y + 14, w, h - 14, col); rect2D(x, y + 14, w, 9, shade(col, 1.25f)); rect2D(x, y + h - 30, w, 5, shade(col, 0.6f));
    rect2D(x + 12, y + 40, w - 24, 84, rgb(34, 28, 32)); for (int i = 0; i < 6; i++) rect2D(x + 28 + i * 66, y + 46, 3, 72, rgb(62, 54, 60)); rect2D(x + w - 74, y + 74, 58, 14, hud::INK); rect2D(x + w - 71, y + 77, 52, 8, shade(col, 0.75f));   // inside the door, and the handle
    float jp = x + 24 + jx * (w - 48), tip = y + 100 - pull * 34 + (on ? sinf(T * 40) * 1.2f : 0);
    // you can't see the rod, only how the strip feels: the glow at its tip
    circle2D(jp, tip, 12 + near_ * 22, on ? green : rgb(255, 176, 70), (uint8_t)(40 + near_ * 130), 22);
    rect2D(jp - 7, y - 56, 14, tip - y + 58, hud::INK); rect2D(jp - 5, y - 56, 10, tip - y + 56, rgb(206, 212, 222)); rect2D(jp - 5, y - 56, 3, tip - y + 56, rgb(244, 246, 250)); hud::quad2D(jp - 5, tip - 4, jp + 14, tip - 4, jp + 14, tip + 3, jp - 5, tip + 3, on ? green : rgb(206, 212, 222), 255); rect2D(jp - 12, y - 62, 24, 12, rgb(206, 62, 54));
    if (doneT > 0) { float rx = x + 24 + rodAt * (w - 48); rect2D(rx - 2, y + 44, 5, tip - y - 44, green); hud::comicText(CX - textWidth("CLUNK!", 4) / 2, y + 60, "CLUNK!", 4, green, 255, 0.15f, false); }
    for (int i = 0; i < 3; i++) { float cx = x + w - 60 + i * 22; circle2D(cx, y - 46, 8, hud::INK, 255, 14); circle2D(cx, y - 46, 6, i < strikes ? rgb(255, 80, 60) : rgb(110, 98, 88), 255, 14); }   // goes off at three
    hud::drawPrompt(CX, y + h + 18, "STICK: FEEL ALONG THE DOOR   X: PULL", 1.7f, 255); hud::drawPrompt(CX, y + h + 44, "SQUARE: BREAK THE GLASS   O: LEAVE IT", 1.6f, 255);
}
void drawHUD() { if (mode == LOCK) drawLock(); else if (mode == JIM_) drawJim(); }
#ifndef __vita__
static bool green() { if (mode != LOCK) return false; for (int i = 0; i < npin; i++) if (!pin[i].set && pin[i].h <= LINE) return false; return true; }
static void lockBots(int pins) {   // who gets in: people who hammer the buttons, or people who watch the pins?
    static const char *N[8] = {"mash both at random", "R L R L fast", "R L R L slower", "R once, hammer L", "hold both, hammer both", "watches: quick hands", "watches: ordinary", "watches: slow, sloppy"}; const float RE[3] = {0.05f, 0.12f, 0.17f}, SL[3] = {0.05f, 0.09f, 0.14f}; const float dt = 1 / 60.f, keep = P.h; const bool kc = P.crouch;
    for (int b = 0; b < 8; b++) { int ok = 0, n = 300; float sum = 0, worst = 0; int bad = 0;
        for (int k = 0; k < n; k++) { startLock(pins, P.x, P.z + 1); float t = 0, next = 0.3f, since = 9, wait = 0; int step = 0; bool was = false; res = 0;
            for (; t < 12 && mode == LOCK; t += dt) { Input in; memset(&in, 0, sizeof in); since += dt; bool r = false, l = false; const bool g = green();
                if (b == 0) { r = rnd01() < 8 * dt; l = rnd01() < 8 * dt; } else if (b == 1 || b == 2) { if (t > next) { next = t + (b == 1 ? 0.10f : 0.17f) * (0.85f + 0.3f * rnd01()); if (step++ & 1) l = true; else r = true; } }
                else if (b == 3) { if (t > next) { next = t + 0.09f; if (step++ % 9 == 0) r = true; else l = true; } } else if (b == 4) { if (t > next) { next = t + 0.08f; r = l = true; } }
                else { float hi = 0; for (int i = 0; i < npin; i++) if (!pin[i].set) hi = std::max(hi, pin[i].h + fabsf(pin[i].v)); if (hi < 0.02f && since > 0.25f && jamT <= 0) { if ((wait += dt) > 0.12f + 0.1f * rnd01()) { r = true; wait = 0; since = 0; } } else wait = 0; if (g && !was) next = t + std::max(0.f, RE[b - 5] + SL[b - 5] * (rnd01() + rnd01() - 1)); if (g && t >= next && since < 2) { l = true; next = 99; since = 0.1f; } if (!g) next = 99; was = g; }
                if (r) in.pressed |= B_R; if (l) in.pressed |= B_L; const float bt = bangR; bangR = 0; bangT = 0; update(dt, in); if (bangR > 5) bad++; bangR = bt; if (doneT > 0) { ok++; sum += t; worst = std::max(worst, t); break; } }
            mode = OFF; }
        printf("LOCKBOT %d pins, %-24s in %3d%%  avg %.1fs  slips %.1f each\n", pins, N[b], ok * 100 / n, ok ? sum / ok : 0, bad / (float)n); }
    quit(); P.h = keep; P.crouch = kc; bangT = 0;
}
#endif
bool debug(const char *s) {   // test harness: locktest N, jimtest, lockwin (solve whatever is open)
    int n;
#ifndef __vita__
    if (sscanf(s, "lockbots %d", &n) == 1) { lockBots(n); return true; }
#endif
    if (sscanf(s, "locktest %d", &n) == 1) { startLock(n, P.x, P.z + 1); return true; }
    if (!strcmp(s, "lockwin")) { if (mode == LOCK) for (int i = 0; i < npin; i++) pin[i].set = true; if (mode != OFF) doneT = 0.05f; return true; }
    if (!strcmp(s, "jimfind")) { jx = rodAt; return true; }
    return false;
}
}
