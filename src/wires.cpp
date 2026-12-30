// Starting a car you haven't got the key for. All of it's done with your hands and none of it's done against a clock: wind the cover off, plug three
// loose ends into their own colors, turn it over. Take as long as you like. What wakes the car up is getting it wrong three times.
// The stick carries whichever end you've got hold of. On the glass, a finger picks one up and drags it.
#include "game.h"
#include "hud.h"
#include "audio.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

namespace wires {
enum { COVER, PLUG, CRANK }; static uint32_t car_ = 0; static int phase = COVER, strikes = 0, held = 0, post_[3] = {0, 1, 2}; static bool in_[3] = {false, false, false}, finger = false, bar = false, touchWas = false, shouted = false;
static float T = 0, spin = 0, ang = -100, face_ = 0, hx = 0, hy = 0, zap = 0, zapX = 0, zapY = 0, flash[3] = {0, 0, 0}, open_ = 0, gapY = 0, go_ = 0, tick = 0, calm_ = 0; static struct { float x, y, vx, vy; } end_[3]; static const char *says = 0; static float saysT = 0;
static const float W = 470, H = 226, PX = 462, PY = 168, REACH = 26, COVERED = 2 * PI * 1.25f, TURNED = 2 * PI * 1.6f, LX = 34, RX = W - 58, TURNER = 281;   // the panel, and where the loom and the posts are in it
static const RGB COL[3] = {{232, 64, 54}, {72, 156, 240}, {252, 210, 74}};
static float rnd() { return (rand() & 4095) / 4095.f; }
static float rowY(int i) { return 64 + i * 52.f; }
static void rest(int i, float &x, float &y) { x = 128 + 16 * ((i * 7) % 3); y = rowY(i) + 14; }
bool on() { return car_ != 0; } float busyFor() { return T; } uint32_t car() { return car_; } int wrong() { return strikes; } void quit() { car_ = 0; }
void start(uint32_t car, bool fancy) {
    car_ = car; phase = COVER; strikes = 0; T = spin = zap = open_ = go_ = saysT = 0; says = 0; ang = -100; held = 0; finger = shouted = false; touchWas = true; bar = fancy; gapY = 78 + 74 * rnd(); for (int i = 0; i < 3; i++) { in_[i] = false; flash[i] = 0; rest(i, end_[i].x, end_[i].y); end_[i].vx = end_[i].vy = 0; post_[i] = i; }
    do for (int i = 2; i > 0; i--) { const int j = rand() % (i + 1); std::swap(post_[i], post_[j]); } while (post_[0] == 0 && post_[1] == 1);   // never the easy one
}
static void grab(int i) { held = i; hx = end_[i].x; hy = end_[i].y; }
static bool shock(const char *why) { zap = 0.42f; zapX = hx; zapY = hy; strikes++; says = why; saysT = 1.3f; audio::lock(2); shakeCamera(0.10f); sneak::bang(5); end_[held].x = hx; end_[held].y = hy; end_[held].vx = -260; end_[held].vy = -120; finger = false; return strikes == 3; }
int update(float dt, const Input &in) {   // 0 still at it, 1 it's running, 2 leave it, 3 it's just started shouting (and you're still at it)
    if (!car_) return 2; T += dt; if (in.pressed & (B_CIRCLE | B_START)) { audio::ui(2); car_ = 0; return 2; } int res = 0; if (zap > 0) zap -= dt; if (saysT > 0) saysT -= dt; for (float &f : flash) f = std::max(0.f, f - dt * 2.2f); open_ = approach(open_, phase == COVER ? 0.f : 1.f, 3.4f * dt);
    float sx = in.lx, sy = in.ly; if (fabsf(in.rx) + fabsf(in.ry) > fabsf(sx) + fabsf(sy)) { sx = in.rx; sy = in.ry; } if (in.held & B_LEFT) sx = -1; if (in.held & B_RIGHT) sx = 1; if (in.held & B_UP) sy = -1; if (in.held & B_DOWN) sy = 1; const float m = sqrtf(sx * sx + sy * sy); const bool t = in.touches > 0;
    // the ends that nobody's holding hang about
    for (int i = 0; i < 3; i++) if (!in_[i] && (i != held || phase != PLUG || zap > 0)) { float rx, ry; rest(i, rx, ry); ry += 3 * sinf(T * 2.1f + i * 2); auto &e = end_[i]; e.vx += ((rx - e.x) * 130 - e.vx * 11) * dt; e.vy += ((ry - e.y) * 130 - e.vy * 11) * dt; e.x += e.vx * dt; e.y += e.vy * dt; }
    if (phase != PLUG) {   // round and round, with either stick, or a finger on the screw
        float a = ang; bool turning = false; if (m > 0.6f) { a = atan2f(sy, sx); turning = true; } else if (t) { const float cx = PX + (phase == COVER ? W / 2 : TURNER), cy = PY + 118; if (hypotf(in.tx - cx, in.ty - cy) > 14) { a = atan2f(in.ty - cy, in.tx - cx); turning = true; } }
        if (turning) { if (ang > -99) { const float d = std::min(fabsf(wrapAngle(a - ang)), 1.2f); spin += d; face_ += d; tick += d; if (tick > (phase == COVER ? 0.9f : 1.5f)) { tick = 0; audio::lock(phase == COVER ? 7 : 0); } } ang = a; } else ang = -100;
        if (phase == COVER && spin >= COVERED) { phase = PLUG; spin = 0; audio::lock(3); grab(0); touchWas = true; calm_ = 0.6f; } else if (phase == CRANK && spin >= TURNED) { car_ = 0; return 1; }
    } else if (zap <= 0) {
        if (in_[held]) { for (int i = 0; i < 3; i++) if (!in_[i]) { grab(i); break; } }
        if (t && !touchWas) { const float x = in.tx - PX, y = in.ty - PY; float bd = 70; int b = -1; for (int i = 0; i < 3; i++) if (!in_[i]) { const float ex = i == held ? hx : end_[i].x, ey = i == held ? hy : end_[i].y, d = hypotf(ex - x, ey - y); if (d < bd) { bd = d; b = i; } } if (b >= 0) { if (b != held) { end_[held].x = hx; end_[held].y = hy; grab(b); } finger = true; } }
        if (calm_ > 0) { calm_ -= dt; if (m < 0.3f) calm_ = 0; }   // the stick's still going round from the screw
        if (!t) finger = false;
        if (in.pressed & (B_R | B_L | B_SQUARE)) { const int d = in.pressed & B_L ? 2 : 1; int i = held; do i = (i + d) % 3; while (in_[i]); if (i != held) { end_[held].x = hx; end_[held].y = hy; grab(i); audio::ui(0); } }   // a different one first
        float nx = hx, ny = hy; if (finger) { nx = lerpf(hx, in.tx - PX, clampf(26 * dt, 0, 1)); ny = lerpf(hy, in.ty - PY, clampf(26 * dt, 0, 1)); } else if (m > 0.18f && calm_ <= 0) { const float v = 330 * std::min(1.f, m) * dt / m; nx += sx * v; ny += sy * v; }
        nx = clampf(nx, LX + 40, W - 30); ny = clampf(ny, 40, H - 26);
        if (bar && fabsf((hx + nx) / 2 - W * 0.56f) < 7 + fabsf(nx - hx) / 2 && fabsf(ny - gapY) > 25) { hx = nx; hy = ny; if (shock("THAT BIT'S LIVE")) res = 3; }   // the expensive one has something bare down the middle of it, with a way through
        else {
            hx = nx; hy = ny; for (int k = 0; k < 3; k++) { const int c = post_[k]; if (in_[c] || hypotf(hx - RX, hy - rowY(k)) > REACH) continue;
                if (c == held) { in_[held] = true; end_[held].x = RX; end_[held].y = rowY(k); flash[held] = 1; audio::lock(1); finger = false; int left = -1; for (int i = 2; i >= 0; i--) if (!in_[i]) left = i; if (left >= 0) grab(left); else { phase = CRANK; spin = 0; ang = -100; audio::lock(3); } }
                else if (shock("WRONG COLOR")) res = 3;
                break; }
        }
        if (phase == PLUG && zap <= 0) { end_[held].x = hx; end_[held].y = hy; end_[held].vx = end_[held].vy = 0; } else if (zap > 0) { float x, y; rest(held, x, y); hx = x; hy = y; }
    }
    touchWas = t; if (res == 3) { says = "NOW YOU'VE WOKEN IT UP"; saysT = 2; } return res;
}
// ---------------------------------------------------------------- what it looks like
static void cable(VtxVec &v, float x0, float y0, float x1, float y1, float sag, RGB c) {   // a fat, soft wire with an ink edge and a shine along it
    const int N = 14; float X[N + 1], Y[N + 1]; const float dx = (x1 - x0) * 0.5f; for (int i = 0; i <= N; i++) { const float u = i / (float)N, w = 1 - u, a = w * w * w, b = 3 * w * w * u, d = 3 * w * u * u, e = u * u * u; X[i] = a * x0 + b * (x0 + dx) + d * (x1 - dx * 0.8f) + e * x1; Y[i] = a * y0 + b * (y0 + sag) + d * (y1 + sag * 0.6f) + e * y1; }
    for (int pass = 0; pass < 3; pass++) { const float r = pass == 0 ? 7.5f : pass == 1 ? 5.f : 1.3f, o = pass == 2 ? -1.9f : 0; const RGB q = pass == 0 ? hud::INK : pass == 1 ? c : mix(c, rgb(255, 255, 255), 0.55f);
        for (int i = 0; i < N; i++) { const float ex = X[i + 1] - X[i], ey = Y[i + 1] - Y[i], l = sqrtf(ex * ex + ey * ey) + 1e-3f, px = -ey / l * r, py = ex / l * r, k = 0.9f / l, bx = ex * k, by = ey * k; hud::bQuad(v, X[i] + px - bx, Y[i] + py + o - by, X[i + 1] + px + bx, Y[i + 1] + py + o + by, X[i + 1] - px + bx, Y[i + 1] - py + o + by, X[i] - px - bx, Y[i] - py + o - by, q, 255); } }
}
static void shape(int k, float x, float y, float r, RGB c) { if (k == 0) circle2D(x, y, r, c, 255, 18); else if (k == 1) { const Vtx t[3] = {{x, y - r * 1.15f, 0, 0, 0, c.r, c.g, c.b, 255}, {x + r * 1.1f, y + r * 0.85f, 0, 0, 0, c.r, c.g, c.b, 255}, {x - r * 1.1f, y + r * 0.85f, 0, 0, 0, c.r, c.g, c.b, 255}}; drawArrays(t, 3); } else rect2D(x - r * 0.9f, y - r * 0.9f, r * 1.8f, r * 1.8f, c); }   // for anybody who can't tell the colors apart
static void bolt(float x, float y, float r, float seed) { VtxVec v; for (int q = 0; q < 7; q++) { const float g = q * 0.9f + seed * 23, l = r * (0.5f + 0.6f * fabsf(sinf(g * 3.1f))), ex = x + cosf(g) * l, ey = y + sinf(g) * l, px = -sinf(g) * 3, py = cosf(g) * 3; hud::bQuad(v, x + px, y + py, x - px, y - py, ex, ey, ex, ey, q & 1 ? rgb(255, 255, 255) : rgb(150, 220, 255), 255); } drawArrays(v.data(), (int)v.size()); }
static void screw(float x, float y, float r, float a) { circle2D(x, y, r + 4, hud::INK, 255, 26); circle2D(x, y, r, rgb(196, 200, 210), 255, 26); circle2D(x - r * 0.12f, y - r * 0.14f, r * 0.78f, rgb(226, 230, 238), 255, 24); for (int k = 0; k < 2; k++) { const float c = cosf(a + k * PI / 2), s = sinf(a + k * PI / 2), l = r * 0.72f, w = r * 0.17f; hud::quad2D(x - c * l - s * w, y - s * l + c * w, x + c * l - s * w, y + s * l + c * w, x + c * l + s * w, y + s * l - c * w, x - c * l + s * w, y - s * l - c * w, hud::INK); } }
void draw() {
    if (!car_) return; const float jx = zap > 0 ? sinf(T * 91) * 5 * zap / 0.42f : 0, x = PX + jx, y = PY; Car *c = carById(car_); const RGB body = c ? carColor(*c) : rgb(230, 200, 90); const RGB dash = rgb(58, 47, 44), deep = rgb(26, 20, 24);
    hud::panel2D(x - 10, y - 8, W + 20, H + 16, 9, rgb(43, 35, 31), 242); hud::plate2D(x - 14, y - 30, "HOTWIRE", 255, 2.1f);
    for (int i = 0; i < 3; i++) { const float cx = x + W - 66 + i * 22; circle2D(cx, y + 6, 8, hud::INK, 255, 14); circle2D(cx, y + 6, 6, i < strikes ? rgb(255, 80, 60) : rgb(110, 98, 88), 255, 14); }   // three goes
    // under the dash: a hole, a loom, three posts
    hud::round2D(x + 8, y + 20, W - 16, H - 28, 12, hud::INK, 255); hud::round2D(x + 11, y + 23, W - 22, H - 34, 10, deep, 255); rect2D(x + 11, y + 40, W - 22, 2, rgb(48, 38, 42)); rect2D(x + 11, y + H - 40, W - 22, 2, rgb(48, 38, 42));
    hud::round2D(x + 12, y + 44, LX - 4, H - 78, 5, hud::INK, 255); hud::round2D(x + 15, y + 47, LX - 10, H - 84, 4, rgb(88, 78, 80), 255); for (int i = 0; i < 4; i++) rect2D(x + 15, y + 58 + i * 34, LX - 10, 5, rgb(62, 54, 58));
    if (bar) { const float bx = x + W * 0.56f; for (int s = 0; s < 2; s++) { const float a = s ? gapY + 30 : 26, b = s ? H - 12 : gapY - 30; rect2D(bx - 7, y + a, 14, b - a, hud::INK); rect2D(bx - 4.5f, y + a + 2, 9, b - a - 4, rgb(214, 126, 62)); rect2D(bx - 4.5f, y + a + 2, 3, b - a - 4, rgb(255, 190, 120)); } }
    for (int k = 0; k < 3; k++) { const int q = post_[k]; const float px = x + RX, py = y + rowY(k); const bool want = phase == PLUG && q == held && zap <= 0; if (want) circle2D(px, py, 25 + 2.5f * sinf(T * 7), COL[q], 90, 26); hud::round2D(px - 17, py - 17, 56, 34, 7, hud::INK, 255); hud::round2D(px - 14, py - 14, 50, 28, 5, shade(COL[q], 0.62f), 255); circle2D(px, py, 12, hud::INK, 255, 20); circle2D(px, py, 9, rgb(206, 212, 222), 255, 20); circle2D(px, py, 4.5f, hud::INK, 255, 14); shape(q, px + 24, py, 7, COL[q]); }
    { static VtxVec v; v.clear(); for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 3; i++) { const bool mine = i == held && phase == PLUG; if (mine != (pass == 1)) continue; const float ex = x + (mine && zap <= 0 ? hx : end_[i].x), ey = y + (mine && zap <= 0 ? hy : end_[i].y); cable(v, x + LX + 4, y + rowY(i), ex - 9, ey, 20 + 8 * sinf(T * 1.7f + i), COL[i]); hud::bQuad(v, ex - 13, ey - 6.5f, ex + 9, ey - 6.5f, ex + 9, ey + 6.5f, ex - 13, ey + 6.5f, hud::INK, 255); hud::bQuad(v, ex - 11, ey - 4, ex + 7, ey - 4, ex + 7, ey + 4, ex - 11, ey + 4, rgb(240, 166, 98), 255); hud::bQuad(v, ex - 11, ey - 4, ex + 7, ey - 4, ex + 7, ey - 1.6f, ex - 11, ey - 1.6f, rgb(255, 222, 170), 255); } drawArrays(v.data(), (int)v.size()); }
    for (int i = 0; i < 3; i++) { const float mx = x + LX + 26, my = y + rowY(i) + 3; circle2D(mx, my, 10, hud::INK, 255, 16); circle2D(mx, my, 8, rgb(240, 232, 214), 255, 16); shape(i, mx, my, 4.6f, COL[i]); if (flash[i] > 0) circle2D(x + end_[i].x, y + end_[i].y, 16 + 26 * (1 - flash[i]), COL[i], (uint8_t)(170 * flash[i]), 22); }
    if (phase == PLUG && zap <= 0) {   // the pliers: jaws on the copper, handles off to the lower left
        const float ex = x + hx + 4, ey = y + hy; for (int s = -1; s <= 1; s += 2) { const float ax = ex - 12 + s * 2, ay = ey + s * 6; hud::quad2D(ax - 4, ay - s * 4, ex + 9, ey + s * 3, ex + 9, ey + s * 8, ax - 6, ay + s * 8, hud::INK); hud::quad2D(ax - 1, ay - s * 2, ex + 7, ey + s * 4, ex + 7, ey + s * 6.5f, ax - 3, ay + s * 5, rgb(196, 200, 210)); }
        circle2D(ex - 18, ey + 4, 9, hud::INK, 255, 16); circle2D(ex - 18, ey + 4, 6, rgb(170, 176, 188), 255, 16); for (int s = 0; s < 2; s++) { const float x1 = ex - 42 - s * 12, y1 = ey + 62 - s * 18; hud::quad2D(ex - 24, ey + 4 + s * -3, ex - 14, ey + 10 - s * 3, x1 + 9, y1 + 6, x1 - 7, y1 - 2, hud::INK); hud::quad2D(ex - 22, ey + 6 - s * 3, ex - 17, ey + 9 - s * 3, x1 + 6, y1 + 2, x1 - 3, y1 - 2, body); }
    }
    if (zap > 0) bolt(x + zapX, y + zapY, 44, T);
    if (phase == CRANK) {   // everything's in. The bit that turns
        const float cx = x + TURNER, cy = y + 118, k = clampf(spin / TURNED, 0, 1); circle2D(cx, cy, 62, hud::INK, 235, 34); circle2D(cx, cy, 57, rgb(70, 57, 49), 255, 34); static VtxVec v; v.clear(); const int N = 34, on = (int)(N * k); for (int i = 0; i < on; i++) { const float a0 = -PI / 2 + i * 2 * PI / N, a1 = a0 + 2 * PI / N; hud::bQuad(v, cx + cosf(a0) * 57, cy + sinf(a0) * 57, cx + cosf(a1) * 57, cy + sinf(a1) * 57, cx + cosf(a1) * 45, cy + sinf(a1) * 45, cx + cosf(a0) * 45, cy + sinf(a0) * 45, hud::ORANGE, 255); } if (!v.empty()) drawArrays(v.data(), (int)v.size());
        circle2D(cx, cy, 43, hud::INK, 255, 28); circle2D(cx, cy, 40, rgb(196, 200, 210), 255, 28); { const float c1 = cosf(face_), s1 = sinf(face_); hud::quad2D(cx - c1 * 30 - s1 * 6, cy - s1 * 30 + c1 * 6, cx + c1 * 30 - s1 * 6, cy + s1 * 30 + c1 * 6, cx + c1 * 30 + s1 * 6, cy + s1 * 30 - c1 * 6, cx - c1 * 30 + s1 * 6, cy - s1 * 30 - c1 * 6, hud::INK); }
        if (((int)(T * 8) & 1) && spin > 0.5f) bolt(x + RX, y + rowY((int)(T * 2.6f) % 3), 20, T);
    }
    if (open_ < 1) {   // the cover, on one big screw, and then not on it
        const float u = open_ * open_, dy = u * (H + 90), tilt = u * 26; const float k = phase == COVER ? clampf(spin / COVERED, 0, 1) : 1; const uint8_t a = (uint8_t)(255 * clampf((1 - open_) * 3, 0, 1)); hud::quad2D(x + 5, y + 17 + dy, x + W - 5, y + 17 + dy + tilt, x + W - 9, y + H - 5 + dy + tilt, x + 9, y + H - 5 + dy, hud::INK, a); hud::quad2D(x + 9, y + 21 + dy, x + W - 9, y + 21 + dy + tilt, x + W - 13, y + H - 9 + dy + tilt, x + 13, y + H - 9 + dy, dash, a); hud::quad2D(x + 9, y + 21 + dy, x + W - 9, y + 21 + dy + tilt, x + W - 9, y + 31 + dy + tilt, x + 9, y + 31 + dy, rgb(88, 72, 66), a);
        if (phase == COVER) { hud::slant2D(x + 26, y + 40, 150, 24, 4, rgb(255, 206, 64), 255); text2D(x + 36, y + 46, "DO NOT OPEN", 1.9f, rgb(29, 23, 21), 255, 0.1f, false); text2D(x + 30, y + 72, "NO USER SERVICEABLE PARTS.", 1.3f, rgb(176, 156, 146), 255, 0, false); text2D(x + 30, y + 86, "THIS MEANS YOU.", 1.3f, rgb(176, 156, 146), 255, 0, false); const float r = 30 + 12 * k; circle2D(x + W / 2 + 4 + 8 * k, y + 124 + 10 * k, r + 3, rgb(0, 0, 0), 110, 26); screw(x + W / 2, y + 118, r, face_); }
    }
    const char *t = saysT > 0 && says ? says : phase == COVER ? "SPIN THE STICK: COVER OFF" : phase == PLUG ? "STICK: EACH WIRE TO ITS OWN COLOR" : "SPIN IT AGAIN: START HER UP"; text2D(x + 118, y - 20, t, 1.75f, saysT > 0 && says ? rgb(255, 120, 96) : rgb(255, 255, 255), 255, 0, true); hud::drawPrompt(x + W + 2, y + H + 14, "O: LEAVE IT", 1.6f, 255, 2, rgb(214, 196, 166), false);
}
#ifndef __vita__
bool debug(const char *s) {
    if (!strcmp(s, "wirestat")) { printf("WIRES on %d phase %d in %d%d%d held %d strikes %d spin %.1f posts %d%d%d at %.0f %.0f\n", on(), phase, in_[0], in_[1], in_[2], held, strikes, spin, post_[0], post_[1], post_[2], hx, hy); return true; }
    { int w; if (sscanf(s, "wireplug %d", &w) == 1) { for (int k = 0; k < 3; k++) if ((post_[k] == held) == (w == 0) && !in_[post_[k]]) { hx = RX - 10; hy = rowY(k); break; } return true; } }   // 0 the right one, 1 a wrong one
    int b, n = 300; if (sscanf(s, "wirebot %d", &b) == 1) {   // who gets it started: somebody careful, somebody quick and clumsy, somebody who goes for the nearest post whatever color it is
        static const char *N[3] = {"careful", "quick and clumsy", "doesn't look"}; const uint32_t keep = car_; for (int who = 0; who < 3; who++) for (int fancy = 0; fancy < 2; fancy++) { float sum = 0, worst = 0, sw = 0; int woke = 0; const float dt = 1 / 60.f;
            for (int k = 0; k < n; k++) { start(1, fancy != 0); float t = 0, a = 0; for (; t < 60; t += dt) { Input in; memset(&in, 0, sizeof in); if (phase != PLUG) { a += (who ? 12 : 8) * dt; in.lx = cosf(a); in.ly = sinf(a); } else { int k2 = 0; for (int j = 0; j < 3; j++) if (post_[j] == held) k2 = j; if (who == 2) k2 = rand() % 40 ? held : k2; float gx = RX, gy = rowY(k2); if (bar && hx < W * 0.56f + 12) { gx = W * 0.56f + 20; gy = gapY; if (fabsf(hy - gapY) > (who ? 16 : 7) && hx > W * 0.56f - 46) gx = hx; } const float dx = gx - hx, dy = gy - hy, l = hypotf(dx, dy) + 1e-3f, sp = (who ? 1.f : 0.65f); in.lx = dx / l * sp + (rnd() - 0.5f) * (who ? 0.5f : 0.15f); in.ly = dy / l * sp + (rnd() - 0.5f) * (who ? 0.5f : 0.15f); } const int r = update(dt, in); if (r == 3) woke++; if (r == 1) break; } sum += t; worst = std::max(worst, t); sw += strikes; car_ = 0; }
            printf("WIREBOT %-17s %-5s avg %.1fs worst %.1fs wrong %.2f woke it %d%%\n", N[who], fancy ? "fancy" : "plain", sum / n, worst, sw / n, woke * 100 / n); } car_ = keep; return true; }
    return false;
}
#endif
}
