// The cinematic camera. When somebody else is driving (one of the girls, a cable car) and nothing's trying to kill you, the view comes
// down off the rooftops and cuts between half a dozen shots. The city has no sky, so every shot keeps the horizon above the frame.
// Any trouble, or a nudge of the right stick, and you're straight back to the normal view. D-pad up switches it off for good.
#include "act.h"
#include "taxi.h"
#include "hud.h"
namespace cine {
static bool enabled = true, on_ = false; static float ride = 0, T = 0, dur = 6, blocked = 0, bars = 0, hintT = 0; static int kind = 0, last = -1; static float side = 1; static V3 post, eyeS, atS; static bool fresh = true; static float hs = 0;
bool on() { return on_; } float letterbox() { return bars; }
static void subject(V3 &p, float &h, float &sp) {
    if (P.car >= 0) { Car &c = cars[P.car]; p = {c.x, c.y, c.z}; h = c.h; sp = sqrtf(c.vx * c.vx + c.vz * c.vz); } else { static V3 lp = {0, 0, 0}; p = {P.x, P.y, P.z}; float dx = P.x - lp.x, dz = P.z - lp.z; if (dx * dx + dz * dz > 0.0004f && dx * dx + dz * dz < 25) h = atan2f(dx, dz); else h = hs; sp = 6; lp = p; }
}
static bool open_(V3 e, V3 a) { if (e.y < world::height(e.x, e.z) + 1.0f) return false; for (int i = 0; i < 9; i++) { float t = i / 10.f; if (world::blocksShot(e.x + (a.x - e.x) * t, e.z + (a.z - e.z) * t, e.y + (a.y - e.y) * t)) return false; } return true; }
enum { CHASE, FRONT, SIDE, CRANE, CORNER, WHEEL, NK };
static void shot(int k, float t, V3 p, float h, V3 &e, V3 &a) {
    V3 f = {sinf(h), 0, cosf(h)}, r = {cosf(h), 0, -sinf(h)}, u = {0, 1, 0};
    if (act::riding()) {   // a cable car: it's long and it's tall, so from further off, and on whoever's hanging on. Her side of it, never through the roof
        side = cable::boardSide(); p.y += 1.5f; switch (k) {
        case CHASE: e = p - f * (19.f - t * 0.3f) + r * (side * 7.5f) + u * 8.6f; a = p + r * (side * 0.8f) - f * 0.5f; break;
        case FRONT: e = p + f * (17.f - t * 0.35f) + r * (side * 8.f) + u * 8.0f; a = p + r * (side * 0.6f) + f * 0.6f; break;
        case SIDE: e = p + r * (side * 17.f) + f * (3.5f - t * 1.1f) + u * 7.2f; a = p + u * 0.3f; break;
        case CRANE: { const float q = h + side * (0.9f + t * 0.10f); e = p + V3{-sinf(q) * 21.f, 26.f - t * 0.8f, -cosf(q) * 21.f}; a = p + f * 2.f; } break;
        case CORNER: e = post; a = p + r * (side * 0.8f); break;
        default: e = p - f * (5.0f + t * 0.1f) + r * (side * 9.4f) + u * 4.4f; a = p - f * 3.2f + r * (side * 1.4f) + u * 0.5f; break;   // close on her
        }
        const float dx = a.x - e.x, dz = a.z - e.z; e.y = std::max(e.y, a.y + sqrtf(dx * dx + dz * dz) * 0.37f); return;
    }
    switch (k) {
    case CHASE: { const float far_ = P.car >= 0 && cars[P.car].hoon ? 1.25f : 1.f; e = p - f * ((15.f - t * 0.25f) * far_) + r * (side * 1.6f) + u * (8.4f * far_); a = p + f * (5.f * far_ * far_) + u * 0.4f; } break;
    case FRONT: e = p + f * (13.5f - t * 0.3f) + r * (side * 5.f) + u * 7.0f; a = p + u * 0.5f; break;
    case SIDE: e = p + r * (side * 13.f) + f * (3.f - t * 0.9f) + u * 7.4f; a = p + f * 1.0f + u * 0.4f; break;
    case CRANE: { float q = h + side * (0.6f + t * 0.10f); e = p + V3{-sinf(q) * 17.f, 27.f - t * 0.7f, -cosf(q) * 17.f}; a = p + f * 4.f; } break;
    case CORNER: e = post; a = p + f * 1.5f + u * 0.4f; break;
    default: e = p - f * 1.5f + r * (side * 6.6f) + u * 4.0f; a = p + f * 2.4f + u * 0.45f; break;
    }
    float dx = a.x - e.x, dz = a.z - e.z; e.y = std::max(e.y, a.y + sqrtf(dx * dx + dz * dz) * 0.37f);   // steep enough that the horizon stays behind the top bar
}
static void cut(V3 p, float h) {
    for (int tries = 0; tries < 14; tries++) {
        int k = rand() % NK; if (k == last && tries < 9) continue; if (P.car >= 0 && cars[P.car].hoon && (k == SIDE || k == WHEEL)) k = rand() % 3 ? CHASE : CRANE;   // you want to see what she's about to go round
        side = rand() & 1 ? 1.f : -1.f; V3 e, a;
        if (k == CORNER) { float x = p.x + sinf(h) * 40 + cosf(h) * side * 9, z = p.z + cosf(h) * 40 - sinf(h) * side * 9; post = {x, world::height(x, z) + 8.f, z}; }
        shot(k, 0, p, h, e, a); V3 e2, a2; shot(k, 3, p + V3{sinf(h) * 20, 0, cosf(h) * 20}, h, e2, a2); if (!open_(e, a) || (tries < 9 && !open_(e2, a2))) continue; kind = k; T = 0; dur = k == CORNER ? 7.f : 5.5f + act::rnd() * 2.5f; fresh = true; blocked = 0; last = k; return;
    }
    kind = CRANE; last = CRANE; T = 0; dur = 4; fresh = true; blocked = 0;
}
void update(float dt, const Input &in, bool busy) {
    bool riding = (P.car >= 0 && P.passenger) || act::riding(); if (!riding) { ride = 0; hintT = 0; } else ride += dt;
    if (riding && (in.pressed & B_UP)) { enabled = !enabled; showPopup(enabled ? "CINEMATIC CAMERA ON" : "CINEMATIC CAMERA OFF"); ride = 9; }
    if (fabsf(in.rx) + fabsf(in.ry) > 0.5f || (in.held & (B_R | B_L))) ride = std::min(ride, 1.f);   // looking round or shooting: give the view back for a moment
    V3 p; float h, sp; subject(p, h, sp); hs = hs + wrapAngle(h - hs) * clampf(3.5f * dt, 0, 1); bool want = riding && enabled && !busy && police::stars() == 0 && playing() && ride > 2.6f && (sp > 2 || on_);
    if (want && !on_) { hs = h; cut(p, hs); static int told = 0; if (told < 2 || taxi::riding()) { told++; hintT = 5; } } on_ = want; bars = clampf(bars + (on_ ? 4 : -7) * dt, 0, 1); if (hintT > 0) hintT -= dt; if (!on_) return;
    T += dt; V3 e, a; shot(kind, T, p, hs, e, a); bool ok = open_(e, a) && !(kind == CORNER && (p.x - post.x) * (p.x - post.x) + (p.z - post.z) * (p.z - post.z) > 52 * 52); blocked = ok ? 0 : blocked + dt; if (T > dur || blocked > 0.25f) { cut(p, hs); shot(kind, T, p, hs, e, a); }
    if (fresh) { eyeS = e; atS = a; fresh = false; } else { float k = clampf(7 * dt, 0, 1); eyeS = eyeS + (e - eyeS) * k; atS = atS + (a - atS) * clampf(10 * dt, 0, 1); }
}
void view(V3 &e, V3 &a) { e = eyeS; a = atS; }
void hud() {
    if (bars <= 0.01f) return; float h = 46 * hud::easeOut(bars); rect2D(0, 0, SCREEN_W, h, rgb(0, 0, 0)); rect2D(0, SCREEN_H - h, SCREEN_W, h, rgb(0, 0, 0)); if (!on_) return;
    int d = world::districtAt(P.x, P.z); if (d >= 0) { char b[48]; snprintf(b, sizeof b, "%s", world::districtName(d)); text2D(30, SCREEN_H - 32, b, 2.2f, rgb(255, 255, 255), (uint8_t)(230 * bars), 0.1f, false); }
    if (hintT > 0) hud::drawPrompt(SCREEN_W - 26, SCREEN_H - 32, taxi::riding() ? "X: SKIP THE RIDE   TRIANGLE: GET OUT   DPAD UP: NORMAL CAMERA" : "DPAD UP: NORMAL CAMERA   TRIANGLE: GET OUT", 1.8f, (uint8_t)(255 * clampf(hintT, 0, 1)), 2, rgb(255, 255, 255), false);
}
}
