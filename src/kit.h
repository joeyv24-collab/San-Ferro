#pragma once
// What every menu's made of: a sheet of paper with an orange title, rows that slide, bars, chips, and the button pictures along the bottom.
// The phone's dark; everything out in the world is paper.
#include "game.h"
#include "hud.h"
#include <stdio.h>
#include <string.h>
#include <algorithm>
void drawCarCard(int type, int color, float x, float y, float w, float h, float yaw);   // main.cpp
namespace kit {
static const RGB PAPER = {244, 238, 222}, SHADE = {228, 218, 196}, SUB = {128, 110, 90}, GOOD = {34, 126, 62}, BAD = {198, 58, 42}, PICK = {64, 52, 46}, GOLD = {255, 214, 90}, OFF = {164, 150, 128};
inline float fitS(const char *t, float s, float w) { return std::min(s, w / std::max(1.f, textWidth(t, 1))); }
inline void put(float x, float y, const char *t, float s, float w, RGB c, float skew = 0, uint8_t a = 255) { const float q = fitS(t, s, w); text2D(x, y + (s - q) * 3.5f, t, q, c, a, skew, false); }
inline void putR(float x, float y, const char *t, float s, float w, RGB c, float skew = 0, uint8_t a = 255) { const float q = fitS(t, s, w); text2D(x - textWidth(t, q), y + (s - q) * 3.5f, t, q, c, a, skew, false); }
inline void putC(float x, float y, const char *t, float s, float w, RGB c, float skew = 0, uint8_t a = 255) { const float q = fitS(t, s, w); text2D(x - textWidth(t, q) / 2, y + (s - q) * 3.5f, t, q, c, a, skew, false); }
inline const char *cash(int v) { static char b[6][20]; static int k = 0; char *o = b[k = (k + 1) % 6], r[16]; snprintf(r, sizeof r, "%d", v < 0 ? -v : v); const int n = (int)strlen(r); int j = 0; if (v < 0) o[j++] = '-'; o[j++] = '$'; for (int i = 0; i < n; i++) { if (i && (n - i) % 3 == 0) o[j++] = ','; o[j++] = r[i]; } o[j] = 0; return o; }
inline const char *commas(const char *s) {   // $25000 -> $25,000, wherever it is in the line
    static char b[4][64]; static int k = 0; char *o = b[k = (k + 1) & 3]; int j = 0; for (const char *p = s; *p && j < 58;) { o[j++] = *p; if (*p++ != '$') continue; int n = 0; while (p[n] >= '0' && p[n] <= '9') n++; for (int i = 0; i < n && j < 60; i++) { if (i && (n - i) % 3 == 0) o[j++] = ','; o[j++] = p[i]; } p += n; } o[j] = 0; return o;
}
// a sheet. t: seconds since it opened. Returns how far it's still got to slide up
inline float sheet(float x, float y, float w, float h, const char *title, float t, float tw = 0, bool veil = true) {
    const float k = clampf(t / 0.16f, 0, 1), dy = (1 - hud::easeBack(k)) * 46; const uint8_t a = (uint8_t)(255 * std::min(1.f, k * 1.6f)); y += dy;
    if (veil) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(18, 14, 13), (uint8_t)(150 * k)); rect2D(x + 9, y + 11, w, h, rgb(0, 0, 0), (uint8_t)(a * 0.40f)); rect2D(x - 4, y - 4, w + 8, h + 8, hud::INK, a); rect2D(x, y, w, h, PAPER, a);
    for (int i = 0; i < 5; i++) hud::quad2D(x + w - 26 - i * 16, y, x + w - 18 - i * 16, y, x + w - 28 - i * 16, y + 24, x + w - 36 - i * 16, y + 24, SHADE, a);   // speed lines, on the paper this time
    if (tw <= 0) tw = std::max(230.f, textWidth(title, 3) + 60); hud::slant2D(x - 12, y - 18, tw + 4, 50, 12, hud::INK, a); hud::slant2D(x - 8, y - 14, tw - 4, 42, 12, hud::ORANGE, a); hud::slant2D(x - 8, y + 24, tw - 4, 4, 1, GOLD, a); hud::comicText(x + 14, y - 5, title, 3, rgb(255, 255, 255), a, 0.2f, false); return dy;
}
struct Slide { float y = -1; int seen = -9; void step(float to, int frame) { if (y < 0 || seen < frame - 1) y = to; else y = lerpf(y, to, 0.62f); seen = frame; } };   // the dark bar that runs between rows
inline void bar(const Slide &s, float x, float w, float h, float t) { hud::slant2D(x + 3, s.y + 4, w, h, 7, rgb(0, 0, 0), 60); hud::slant2D(x, s.y, w, h, 7, PICK, 255); hud::slant2D(x, s.y, 8, h, 7, mix(hud::ORANGE, GOLD, 0.5f + 0.5f * sinf(t * 6)), 255); }
inline void rule(float x, float y, float w) { for (float i = 0; i < w; i += 9) rect2D(x + i, y, std::min(5.f, w - i), 1.6f, rgb(190, 176, 150), 255); }
inline void foot(float x, float y, float w, const char *s, int align = 0) { hud::drawPrompt(align == 2 ? x + w : align == 1 ? x + w / 2 : x, y, s, 1.8f, 255, align, rgb(72, 58, 51), false); }
inline void gauge(float x, float y, float w, float h, float k, RGB c, RGB back = {208, 196, 170}) { rect2D(x - 2, y - 2, w + 4, h + 4, hud::INK, 255); rect2D(x, y, w, h, back, 255); rect2D(x, y, w * clampf(k, 0, 1), h, c, 255); rect2D(x, y, w * clampf(k, 0, 1), h * 0.35f, rgb(255, 255, 255), 50); }
inline void chip(float x, float y, const char *t, RGB c, RGB ink = {255, 255, 255}, float s = 1.5f) { const float w = textWidth(t, s) + 18; hud::slant2D(x, y, w, s * 7 + 9, 5, hud::INK, 255); hud::slant2D(x + 2, y + 2, w - 4, s * 7 + 5, 4, c, 255); text2D(x + 11, y + 5, t, s, ink, 255, 0, false); }
inline void arrow(float x, float y, float r, int dir, RGB c, uint8_t a = 255) { if (dir < 2) { const float s = dir ? 1.f : -1.f; hud::quad2D(x - s * r * 0.6f, y - r, x + s * r * 0.8f, y, x + s * r * 0.8f, y, x - s * r * 0.6f, y + r, c, a); } else { const float s = dir == 2 ? -1.f : 1.f; hud::quad2D(x - r, y - s * r * 0.6f, x + r, y - s * r * 0.6f, x, y + s * r * 0.8f, x, y + s * r * 0.8f, c, a); } }   // 0 left 1 right 2 up 3 down
inline void tick(float x, float y, float s, RGB c) { hud::quad2D(x - 6 * s, y, x - 3.6f * s, y - 2.4f * s, x + 0.6f * s, y + 2.0f * s, x - 1.6f * s, y + 5 * s, c, 255); hud::quad2D(x - 2.4f * s, y + 4.4f * s, x + 5 * s, y - 6 * s, x + 7.4f * s, y - 4 * s, x - 0.6f * s, y + 6 * s, c, 255); }
// what's in the bag: a picture each
inline void good(int g, float x, float y, float s, uint8_t a = 255) {
    const RGB I = hud::INK, W = {255, 250, 240}; auto B = [&](float x0, float y0, float w, float h, RGB c) { rect2D(x + x0 * s, y + y0 * s, w * s, h * s, c, a); }; auto Q = [&](float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, RGB c) { hud::quad2D(x + x0 * s, y + y0 * s, x + x1 * s, y + y1 * s, x + x2 * s, y + y2 * s, x + x3 * s, y + y3 * s, c, a); }; auto O = [&](float x0, float y0, float r, RGB c) { circle2D(x + x0 * s, y + y0 * s, r * s, c, a, 16); };
    switch (g) {
    case 0: B(-9, -7, 18, 18, I); B(-7, -2, 14, 11, rgb(206, 60, 50)); B(-7, 2, 14, 3, W); for (int i = 0; i < 3; i++) { B(-7.5f + i * 5, -12, 5, 11, I); B(-6 + i * 5, -10.5f, 2.6f, 9, W); B(-6 + i * 5, -10.5f, 2.6f, 2.6f, rgb(236, 160, 80)); } break;   // smokes
    case 1: O(0, 0, 12, I); O(0, 0, 10, rgb(120, 176, 226)); Q(0, 0, 9, -4.5f, 9.6f, -1, 0, 0, W); Q(0, 0, -9, 4.5f, -9.6f, 1, 0, 0, W); O(0, 0, 4.4f, I); O(0, 0, 2.6f, W); break;   // a bootleg disc
    case 2: Q(-7, 13, -4, 13, -1, 2, -4, 2, rgb(176, 124, 70)); Q(-6, 3, 4, 7, 11, -8, 1, -12, I); Q(-3.6f, 2, 3, 4.6f, 8.4f, -7, 1.8f, -9.6f, rgb(236, 82, 60)); Q(1, -11, 11, -7, 8, -16, 8, -16, I); Q(3, -10.4f, 9, -8, 7.4f, -13.6f, 7.4f, -13.6f, rgb(255, 206, 74)); B(-13, -9, 4, 1.6f, rgb(255, 206, 74)); B(-11.8f, -11, 1.6f, 6, rgb(255, 206, 74)); break;   // a rocket
    case 3: Q(-11, 3, -3, 11, 11, -3, 3, -11, I); O(-7, 7, 5.8f, I); O(7, -7, 5.8f, I); O(-6.6f, 6.6f, 4.0f, rgb(236, 96, 190)); O(6.6f, -6.6f, 4.0f, W); Q(-9.4f, 3.8f, -3.8f, 9.4f, 2.8f, 2.8f, -2.8f, -2.8f, rgb(236, 96, 190)); Q(-2.8f, -2.8f, 2.8f, 2.8f, 9.4f, -3.8f, 3.8f, -9.4f, W); break;   // one of those
    case 4: B(-12, -9, 24, 17, I); B(-10, -7, 20, 13, rgb(74, 206, 206)); Q(-8, -5, -2, -5, -8, 2, -8, 2, W); B(-3, 8, 6, 3, I); B(-7, 10, 14, 3, I); break;   // a telly
    case 5: Q(-13, -3, 0, 13, 0, 13, 13, -3, I); Q(-13, -3, -7, -11, 7, -11, 13, -3, I); Q(-10, -3.6f, -5.8f, -9, 5.8f, -9, 10, -3.6f, rgb(170, 236, 255)); Q(-9.6f, -2, 0, 10, 0, 10, 9.6f, -2, rgb(96, 196, 240)); Q(-3.4f, -2, 0, 10, 0, 10, 3.4f, -2, W); break;   // sparkly
    case 6: for (int i = -2; i <= 2; i++) { const float an = i * 0.62f, sx = sinf(an), cy = -cosf(an), l = 13 - 2.4f * abs(i); Q(0, 5, cy * -3.6f + sx * l * 0.5f, 5 + sx * 3.6f + cy * l * 0.5f, sx * l, 5 + cy * l * 1.25f, cy * 3.6f + sx * l * 0.5f, 5 - sx * 3.6f + cy * l * 0.5f, I); } for (int i = -2; i <= 2; i++) { const float an = i * 0.62f, sx = sinf(an), cy = -cosf(an), l = 11 - 2.2f * abs(i); Q(0, 4, cy * -2.2f + sx * l * 0.5f, 4.6f + sx * 2.2f + cy * l * 0.5f, sx * l, 4.6f + cy * l * 1.2f, cy * 2.2f + sx * l * 0.5f, 4.6f - sx * 2.2f + cy * l * 0.5f, rgb(110, 206, 100)); } B(-1, 4, 2, 8, I); break;   // a houseplant
    default: Q(-9, 11, -4, 11, -2, -4, -7, -7, I); Q(-3, 12, 4, 12, 5, -9, 0, -14, I); Q(3, 11, 9, 11, 12, 1, 8, -3, I); Q(-7.4f, 9.6f, -5, 9.6f, -3.4f, -3, -6.2f, -4.8f, rgb(120, 214, 255)); Q(-1.2f, 10.4f, 2.4f, 10.4f, 3.4f, -8, 0.6f, -10.8f, rgb(196, 240, 255)); Q(4.6f, 9.6f, 7.6f, 9.6f, 10, 1.4f, 7.8f, -0.6f, rgb(120, 214, 255)); break;   // rock candy, officer
    }
}
inline void wheelsBag(float x, float y, float s, RGB c, uint8_t a = 255) { rect2D(x - 16 * s, y - 4 * s, 32 * s, 16 * s, hud::INK, a); rect2D(x - 14 * s, y - 2 * s, 28 * s, 12 * s, c, a); rect2D(x - 14 * s, y + 2 * s, 28 * s, 2 * s, hud::INK, a); hud::quad2D(x - 9 * s, y - 4 * s, x - 5.5f * s, y - 4 * s, x - 3 * s, y - 11 * s, x - 6 * s, y - 13 * s, hud::INK, a); hud::quad2D(x + 5.5f * s, y - 4 * s, x + 9 * s, y - 4 * s, x + 6 * s, y - 13 * s, x + 3 * s, y - 11 * s, hud::INK, a); rect2D(x - 6 * s, y - 14 * s, 12 * s, 3.4f * s, hud::INK, a); }
// a car, turning, with its numbers under it
inline void car(int type, int color, float x, float y, float w, float h, float yaw) {
    const CarType &ct = CAR_TYPES[type]; rect2D(x - 3, y - 3, w + 6, h + 6, hud::INK, 255); end2D(); drawCarCard(type, color, x, y, w, h - 84, yaw); begin2D(); rect2D(x, y + h - 84, w, 84, rgb(43, 35, 31), 255); rect2D(x, y + h - 84, w, 3, hud::ORANGE, 255);
    const char *N[4] = {"SPEED", "GO", "CORNERS", "TRUNK"}; const float V[4] = {ct.top / 66, ct.accel / 22, (ct.grip - 6) / 5.4f, trunkCap(type) / 6.f}; const float cw = (w - 36) / 2; for (int i = 0; i < 4; i++) { const float bx = x + 12 + (i & 1) * (cw + 12), by = y + h - 70 + (i / 2) * 32; text2D(bx, by, N[i], 1.3f, rgb(214, 196, 166), 255, 0, false); rect2D(bx, by + 13, cw, 8, hud::INK, 255); rect2D(bx + 1, by + 14, (cw - 2) * clampf(V[i], 0.05f, 1), 6, hud::ORANGE, 255); }
}
}
