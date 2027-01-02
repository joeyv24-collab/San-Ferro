#pragma once
// Comic-book HUD pieces (Chinatown Wars style): slanted panels, thick-outlined
// titles, the popup queue, rolling money, hit-flash health bar, pulsing wanted
// stars, district card and the WASTED / BUSTED screens. Header-only so it can be
// shared by main.cpp (HUD) and ui.cpp (menus) without touching the build lists.
#include "render.h"
#include "platform.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <algorithm>
#include <vector>

namespace hud {
static const RGB INK = {14, 10, 26};

// dollars, with the commas in
inline const char *dollars(char *b, int n, int v) { const unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v; const char *m = v < 0 ? "-" : ""; if (u >= 1000000) snprintf(b, n, "%s$%u,%03u,%03u", m, u / 1000000, u / 1000 % 1000, u % 1000); else if (u >= 1000) snprintf(b, n, "%s$%u,%03u", m, u / 1000, u % 1000); else snprintf(b, n, "%s$%u", m, u); return b; }
// and the same for money in the middle of a sentence
inline void commas(char *o, int n, const char *s) {
    int k = 0; while (*s && k < n - 1) { o[k++] = *s; if (*s++ != '$') continue; int d = 0; while (s[d] >= '0' && s[d] <= '9') d++; for (int i = 0; i < d && k < n - 2; i++) { if (i && (d - i) % 3 == 0) o[k++] = ','; o[k++] = *s++; } } o[k] = 0;
}
// how far that is: feet when it's close, miles when it isn't
inline const char *away(char *b, int n, float m) { const float ft = m * 3.281f; if (ft < 200) snprintf(b, n, "%d FT", (int)(ft / 10 + 0.5f) * 10); else if (ft < 1000) snprintf(b, n, "%d FT", (int)(ft / 50 + 0.5f) * 50); else snprintf(b, n, "%.1f MI", m / 1609.3f); return b; }
inline float easeOut(float t) { t = clampf(t, 0, 1); return 1 - (1 - t) * (1 - t) * (1 - t); }
inline float easeBack(float t) { t = clampf(t, 0, 1) - 1; const float c1 = 1.9f; return 1 + (c1 + 1) * t * t * t + c1 * t * t; }

inline void quad2D(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, RGB c, uint8_t a = 255) {
    Vtx v[6] = {{x0, y0, 0, 0, 0, c.r, c.g, c.b, a}, {x1, y1, 0, 0, 0, c.r, c.g, c.b, a}, {x2, y2, 0, 0, 0, c.r, c.g, c.b, a},
                {x0, y0, 0, 0, 0, c.r, c.g, c.b, a}, {x2, y2, 0, 0, 0, c.r, c.g, c.b, a}, {x3, y3, 0, 0, 0, c.r, c.g, c.b, a}};
    drawArrays(v, 6);
}
// batched 2D shapes: append to a vertex list, flush with one drawArrays (radar etc.)
inline void bCircle(VtxVec &v, float cx, float cy, float r, RGB c, uint8_t a, int seg) {
    static float T[33][33][2]; static bool have[33]; if (seg > 32) seg = 32;   // the same few circle sizes, dozens of times a frame
    if (!have[seg]) { have[seg] = true; for (int i = 0; i <= seg; i++) { float an = i * 2 * 3.14159265f / seg; T[seg][i][0] = cosf(an); T[seg][i][1] = sinf(an); } }
    size_t n = v.size(); v.resize(n + seg * 3); Vtx *o = &v[n]; const float (*t)[2] = T[seg]; Vtx mid = {cx, cy, 0, 0, 0, c.r, c.g, c.b, a}, p = {cx + r, cy, 0, 0, 0, c.r, c.g, c.b, a};
    for (int i = 1; i <= seg; i++) { Vtx q = {cx + t[i][0] * r, cy + t[i][1] * r, 0, 0, 0, c.r, c.g, c.b, a}; o[0] = mid; o[1] = p; o[2] = q; o += 3; p = q; }
}
inline void bQuad(VtxVec &v, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, RGB c, uint8_t a) {
    Vtx q[4] = {{x0, y0, 0, 0, 0, c.r, c.g, c.b, a}, {x1, y1, 0, 0, 0, c.r, c.g, c.b, a}, {x2, y2, 0, 0, 0, c.r, c.g, c.b, a}, {x3, y3, 0, 0, 0, c.r, c.g, c.b, a}};
    v.push_back(q[0]); v.push_back(q[1]); v.push_back(q[2]); v.push_back(q[0]); v.push_back(q[2]); v.push_back(q[3]);
}
// parallelogram leaning right by s pixels (top edge shifted right)
inline void slant2D(float x, float y, float w, float h, float s, RGB c, uint8_t a = 255) {
    quad2D(x + s, y, x + w + s, y, x + w, y + h, x, y + h, c, a);
}
// slanted panel with a hard drop shadow and an ink rim
inline void panel2D(float x, float y, float w, float h, float s, RGB c, uint8_t a = 235) {
    slant2D(x + 5, y + 5, w, h, s, rgb(0, 0, 0), (uint8_t)(a * 0.45f));
    slant2D(x - 3, y - 3, w + 6, h + 6, s, INK, a);
    slant2D(x, y, w, h, s, c, a);
}
// big comic title: drop shadow, optional white outer stroke, thick ink stroke, fill
inline void comicText(float x, float y, const char *s, float size, RGB fill, uint8_t a = 255, float skew = 0.2f, bool stroke = true) {
    float o = std::max(1.f, size * 0.5f);   // stay under one font pixel so the stroke stays solid
    text2D(x + o * 2.6f, y + o * 3.f, s, size, rgb(0, 0, 0), (uint8_t)(a * 0.55f), skew, false);
    // white stroke: the outlined silhouette nudged four ways; then ink + fill in one baked pass (6 draws of text, was 18)
    if (stroke) for (int k = 0; k < 4; k++) textMask2D(x + (k & 1 ? o : -o) * 0.9f, y + (k & 2 ? o : -o) * 0.9f, s, size, rgb(255, 255, 255), a, skew);
    text2D(x, y, s, size, fill, a, skew, true);
}

// ------------------------------------------------------------ popups
enum { POP_INFO, POP_GOOD, POP_BAD };
static const RGB ORANGE = {255, 98, 36};   // the game's accent: Golden Gate paint on a sunny day
inline void round2D(float x, float y, float w, float h, float r, RGB c, uint8_t a) {
    static VtxVec v; v.clear(); float X[28], Y[28]; r = std::min(r, std::min(w, h) / 2);
    for (int k = 0; k < 4; k++) for (int i = 0; i < 7; i++) { float q = (k + i / 6.f) * 1.5707963f; X[k * 7 + i] = (k == 0 || k == 3 ? x + w - r : x + r) + cosf(q) * r; Y[k * 7 + i] = (k < 2 ? y + h - r : y + r) + sinf(q) * r; }
    float mx = x + w / 2, my = y + h / 2; for (int i = 0; i < 28; i++) { int j = (i + 1) % 28; v.push_back({mx, my, 0, 0, 0, c.r, c.g, c.b, a}); v.push_back({X[i], Y[i], 0, 0, 0, c.r, c.g, c.b, a}); v.push_back({X[j], Y[j], 0, 0, 0, c.r, c.g, c.b, a}); }
    drawArrays(v.data(), (int)v.size());
}
static const RGB CREAM = {246, 232, 204};
// the menu frame: dark lacquer, an orange edge and gold lattice in the corners
inline void frame2D(float x, float y, float w, float h, uint8_t a) {
    rect2D(x + 8, y + 10, w, h, rgb(0, 0, 0), (uint8_t)(a * 0.42f)); rect2D(x - 6, y - 6, w + 12, h + 12, INK, a); rect2D(x - 3, y - 3, w + 6, h + 6, ORANGE, a); rect2D(x, y, w, h, INK, a); rect2D(x + 2, y + 2, w - 4, h - 4, rgb(42, 34, 30), a);
    RGB g = {196, 150, 76}; auto L = [&](float px, float py, float pw, float ph) { rect2D(px, py, pw, ph, g, (uint8_t)(a * 0.75f)); };
    for (int c = 0; c < 4; c++) { float sx = c & 1 ? -1.f : 1.f, sy = c & 2 ? -1.f : 1.f, ox = c & 1 ? x + w - 7 : x + 7, oy = c & 2 ? y + h - 7 : y + 7;   // a squared-off key pattern
        auto B = [&](float u, float v, float du, float dv) { float x0 = ox + sx * u, y0 = oy + sy * v, x1 = ox + sx * (u + du), y1 = oy + sy * (v + dv); L(std::min(x0, x1), std::min(y0, y1), fabsf(x1 - x0), fabsf(y1 - y0)); };
        B(0, 0, 22, 2); B(0, 0, 2, 22); B(20, 0, 2, 7); B(6, 5, 16, 2); B(0, 20, 7, 2); B(5, 6, 2, 16); }
}
inline float plate2D(float x, float y, const char *t, uint8_t a, float sz = 3.f) { float w = textWidth(t, sz) + 44, h = 7 * sz + 19; slant2D(x - 4, y - 4, w + 8, h + 8, 11, INK, a); slant2D(x, y, w, h, 11, ORANGE, a); text2D(x + 24, y + 9, t, sz, rgb(255, 255, 255), a, 0.12f, true); return w; }
struct Pop { char text[72]; int type; float t, life, y, pulse; };
inline Pop pops[4]; inline int npops = 0;
inline bool has(const char *s, const char *k) { return strstr(s, k) != 0; }
inline int popType(const char *s) {
    static const char *bad[] = {"-$", "FINED", "BILL", "LOST", "COPS", "ALARM", "SWAT", "INBOUND", "ROADBLOCK", "OUT OF", "NOT ", "FIRE -",
                                "ON FIRE", "SPREADING", "SETUP", "DESTROYED", "BAILED", "BURNED", "EVERYONE", "ATTENTION", "LOSE THE", "CAN'T",
                                "FAIL", "DOESN'T", "JUMPED", "WASTED", "BUSTED", "OVER -", "FIRST", "IMPOUNDED", "FULL", "TOWED"};
    static const char *good[] = {"+$", "LAUNDERED", "GOT AWAY", "CLEANED OUT", "GOLD!", "BOUGHT", "DELIVERED", "SOLD", "DOWN!", "FIRE OUT", "NO HEAT"};
    for (const char *k : bad) if (has(s, k)) return POP_BAD;
    for (const char *k : good) if (has(s, k)) return POP_GOOD;
    return POP_INFO;
}
inline void pushPopup(const char *s) {
    if (!s || !*s) return;
    for (int i = 0; i < npops; i++) if (!strcmp(pops[i].text, s) && pops[i].t < pops[i].life - 0.4f) {   // same message: refresh, don't stack
        pops[i].life = pops[i].t + 3.f; pops[i].pulse = 1; return;
    }
    if (npops == 4) { memmove(pops, pops + 1, sizeof(Pop) * 3); npops = 3; }
    if (npops >= 2) pops[0].life = std::min(pops[0].life, pops[0].t + 0.5f);   // the oldest makes room
    Pop &p = pops[npops++];
    snprintf(p.text, sizeof p.text, "%s", s);
    p.type = popType(s); p.t = 0; p.life = 3.f + strlen(s) * 0.025f; p.y = -1; p.pulse = 0;
}
inline float cardLow_ = 0, popTop = 1e9f, popRight = 0; inline int cardAge = 9, taskAge = 9, plateAge = 9; inline float plateX = 0, plateY = 0;   // taskAge: frames since there was a task2D up. The lesson's card above them, and the space they're taking up themselves
inline void cardAt(float low) { cardLow_ = low; cardAge = 0; }
inline void drawPopups(float dt, float baseY, float x0, bool left = false) {   // x0: the left edge, or the right one
    const float top = left && ++cardAge <= 2 ? cardLow_ + 5 : 0; taskAge++; plateAge++; popTop = 1e9f; popRight = 0;
    static const RGB col[3] = {{255, 255, 255}, {150, 224, 110}, {255, 116, 84}}, acc[3] = {{255, 190, 60}, {96, 176, 70}, {214, 50, 28}};
    int w = 0; for (int i = 0; i < npops; i++) { pops[i].t += dt; if (pops[i].t < pops[i].life) pops[w++] = pops[i]; } npops = w; float y = baseY;
    for (int i = npops - 1; i >= 0; i--) {   // newest at the bottom, older ones stack upward; long ones take two lines
        Pop &p = pops[i]; p.pulse = std::max(0.f, p.pulse - dt * 3); float size = 1.95f; char a1[72], a2[72] = ""; snprintf(a1, sizeof a1, "%s", p.text);
        if (textWidth(a1, size) > 370) { int n = (int)strlen(a1), best = -1; for (int k = 1; k < n; k++) if (a1[k] == ' ' && (best < 0 || abs(k - n / 2) < abs(best - n / 2))) best = k; if (best > 0) { snprintf(a2, sizeof a2, "%s", a1 + best + 1); a1[best] = 0; } }
        float tw = std::max(textWidth(a1, size), textWidth(a2, size)); if (tw > 420) { size *= 420 / tw; tw = 420; } float h = a2[0] ? 47 : 27; y -= h + 5; if (y < top && i < npops - 1) break;   // no room: the oldest give way
        p.y = p.y < 0 ? y : p.y + (y - p.y) * clampf(16 * dt, 0, 1);
        float in = easeOut(p.t / 0.2f), out = clampf((p.life - p.t) / 0.2f, 0, 1), off = (1 - in) * 60 + (1 - out) * 40, bw = tw + 26, x = left ? x0 - off : x0 - bw + off; popTop = std::min(popTop, p.y); popRight = std::max(popRight, x + bw); uint8_t a = (uint8_t)(255 * clampf(p.t / 0.1f, 0, 1) * out);
        rect2D(x, p.y, bw, h, rgb(24, 18, 16), (uint8_t)(a * 0.84f)); rect2D(x, p.y, 5, h, p.pulse > 0.5f ? rgb(255, 255, 255) : acc[p.type], a); text2D(x + 15, p.y + 7, a1, size, col[p.type], a, 0, false); if (a2[0]) text2D(x + 15, p.y + 27, a2, size, col[p.type], a, 0, false);
    }
}

// ------------------------------------------------------------ money
inline float ammoT = 0; inline void ammoPoke() { ammoT = 1; }   // tapped reload with nothing to do: the count gives a little jump instead
inline double moneyShown = -1; inline int moneyLast = 0, moneyDelta = 0; inline float moneyT = 0;
// bills come up off the street and into the counter, one after another, and it jumps as each one lands
struct Bill { float x, y, bend, t, len, rot, spin; }; inline std::vector<Bill> bills; inline float moneyHop = 0, moneyWait = 0, fromX = -1, fromY = -1, fromT = 0; inline bool moneySwap = false;
inline void moneyFrom(float x, float y) { fromX = x; fromY = y; fromT = 0.5f; }   // where the next lot's coming from
inline void throwBills(int got) { const int n = std::min(14, 3 + (int)(2.2f * log10f(1 + got / 8.f) * 2)); const bool somewhere = fromT > 0; for (int i = 0; i < n && bills.size() < 28; i++) { const float a = (i * 2.4f), r = 8 + 26 * ((i * 37 % 17) / 17.f); bills.push_back({(somewhere ? fromX : 480) + cosf(a) * r, (somewhere ? fromY : 300) + sinf(a) * r * 0.7f, ((i & 1) ? 1.f : -1.f) * (40 + (i * 53 % 60)), -i * 0.045f, 0.46f + 0.02f * (i % 4), a, 7.f + i % 5}); } moneyWait = 0.42f; }
inline void drawBills(float dt, float tx, float ty) {
    if (fromT > 0) fromT -= dt; moneyHop = std::max(0.f, moneyHop - dt * 5); if (moneyWait > 0) moneyWait -= dt; if (bills.empty()) return; static std::vector<Vtx> v; v.clear(); size_t w = 0;
    for (auto &b : bills) {
        b.t += dt; const float k = b.t / b.len; if (k >= 1) { moneyHop = std::min(1.f, moneyHop + 0.55f); continue; } bills[w++] = b; if (b.t < 0) continue;
        const float e = k * k * (1.9f - 0.9f * k), dx = tx - b.x, dy = ty - b.y, l = sqrtf(dx * dx + dy * dy) + 1, arc = sinf(k * 3.14159f) * b.bend, x = b.x + dx * e - dy / l * arc, y = b.y + dy * e + dx / l * arc - sinf(std::min(1.f, k * 3) * 3.14159f) * 14, r = b.rot + b.spin * b.t, c = cosf(r), s = sinf(r), S = (1 - 0.35f * k) * (b.t < 0.08f ? 0.4f + b.t * 7.5f : 1), f = 0.45f + 0.55f * fabsf(cosf(b.t * 13 + b.rot));
        auto box = [&](float hw, float hh, RGB q) { const float P_[4][2] = {{-hw, -hh}, {hw, -hh}, {hw, hh}, {-hw, hh}}; static const int O[6] = {0, 1, 2, 0, 2, 3}; for (int i : O) v.push_back({x + P_[i][0] * c - P_[i][1] * s, y + P_[i][0] * s + P_[i][1] * c, 0, 0, 0, q.r, q.g, q.b, 255}); };
        box(13.5f * S, 8.0f * S * f + 1, INK); box(11 * S, 5.8f * S * f, rgb(104, 210, 120)); box(3.6f * S, 3.0f * S * f, rgb(214, 250, 206));
    }
    bills.resize(w); if (!v.empty()) drawArrays(v.data(), (int)v.size());
}
inline void drawMoney(float dt, int money, float rightX, float y, uint8_t al = 255) {
    if (moneyShown < 0 || moneySwap) { moneyShown = money; moneyLast = money; if (moneySwap) { moneySwap = false; moneyT = 0; moneyDelta = 0; } }   // somebody else's pocket isn't a payday
    if (money != moneyLast) { moneyDelta = (moneyT > 0 ? moneyDelta : 0) + money - moneyLast; if (money > moneyLast) throwBills(money - moneyLast); moneyLast = money; moneyT = 2.2f; }
    drawBills(dt, rightX - 70, y + 12);
    double diff = money - moneyShown;
    double step = moneyWait > 0 && diff > 0 ? 0 : std::max(fabs(diff) * 7.0 * dt, 500.0 * dt);
    moneyShown = fabs(diff) <= step ? money : moneyShown + (diff > 0 ? step : -step);
    bool rolling = (int)moneyShown != money;
    if (!al) { if (moneyT > 0) moneyT -= dt; return; }
    char b[32]; dollars(b, sizeof b, (int)moneyShown);
    float size = 3.4f * (1 + 0.20f * moneyHop), w = textWidth(b, size); const float yy = y - 4 * moneyHop;
    RGB c = rgb(120, 225, 120);
    if (rolling) c = diff > 0 ? rgb(190, 255, 170) : rgb(255, 120, 110);
    if (moneyHop > 0.4f) c = rgb(214, 255, 196);
    text2D(rightX - w, yy, b, size, c, al, 0.12f);
    {   // GTA 6: a green card for the cash you're carrying
        float ix = rightX - w - 36, iy = y + 3;
        rect2D(ix - 2, iy - 2, 30, 22, INK, al); rect2D(ix, iy, 26, 18, rgb(90, 200, 110), al); rect2D(ix, iy + 4, 26, 4, rgb(40, 110, 60), al); rect2D(ix + 3, iy + 11, 9, 3, rgb(220, 255, 220), al);
        w += 40;
    }
    if (moneyT > 0 && moneyDelta) {
        moneyT -= dt;
        b[0] = '+'; dollars(moneyDelta > 0 ? b + 1 : b, sizeof b - 1, moneyDelta);
        float k = clampf(moneyT / 0.4f, 0, 1), rise = (1 - easeOut((2.2f - moneyT) / 0.3f)) * 10;
        text2D(rightX - w - textWidth(b, 2.2f) - 14, y + 5 + rise, b, 2.2f, moneyDelta > 0 ? rgb(120, 255, 120) : rgb(255, 90, 80), (uint8_t)(255 * k), 0.12f);
    }
}

// ------------------------------------------------------------ health bars
inline float hpLast = -1, hpGhost = 1, hpGhostWait = 0, hitT = 0;
inline void drawHealth(float dt, float health, float hpMax, float clock, float x, float y) {
    float hp = clampf(health / hpMax, 0, 1);
    if (hpLast < 0) { hpLast = health; hpGhost = hp; }
    if (health < hpLast - 0.3f) { hitT = 0.45f; hpGhostWait = 0.5f; }
    if (health > hpLast) hpGhost = std::min(hpGhost, hp);
    hpLast = health;
    if (hpGhostWait > 0) hpGhostWait -= dt; else hpGhost = std::max(hp, hpGhost - dt * 0.6f);
    hpGhost = std::max(hpGhost, hp);
    float jx = hitT > 0.25f ? sinf(clock * 90) * 3 * (hitT - 0.25f) * 5 : 0;
    float W = 164 * hpMax / 100, H = 20, s = 6;
    x += jx;
    panel2D(x, y, W, H, s, INK, 225);
    float inner = W - 6;
    slant2D(x + 3, y + 3, inner, H - 6, s, rgb(60, 20, 30), 255);
    slant2D(x + 3, y + 3, inner * hpGhost, H - 6, s, rgb(255, 230, 140), 255);
    bool low = hp <= 0.3f;
    RGB fill = low && fmodf(clock, 0.5f) < 0.25f ? rgb(255, 150, 150) : rgb(225, 45, 55);
    if (hitT > 0) fill = mix(fill, rgb(255, 255, 255), clampf(hitT / 0.45f, 0, 1) * (fmodf(clock, 0.1f) < 0.05f ? 1.f : 0.5f));
    slant2D(x + 3, y + 3, inner * hp, H - 6, s, fill, 255);
    slant2D(x + 3 + s * 0.6f, y + 4, inner * hp, 3, 0, rgb(255, 255, 255), 70);   // shine
    if (hitT > 0) hitT -= dt;
}
inline void drawBar(float x, float y, float W, float k, RGB fill) {   // small slanted gauge (car health)
    panel2D(x, y, W, 12, 4, INK, 220);
    slant2D(x + 2, y + 2, (W - 4) * clampf(k, 0, 1), 8, 4, fill, 255);
}
// screen-edge frame in one draw: colour c at the border fading to clear `t` pixels in
inline void edgeFrame(float W, float H, float t, RGB c, uint8_t a) {
    Vtx v[48]; int n = 0;
    float ox[4] = {0, W, W, 0}, oy[4] = {0, 0, H, H}, ix[4] = {t, W - t, W - t, t}, iy[4] = {t, t, H - t, H - t};
    for (int i = 0; i < 4; i++) {
        int j = (i + 1) & 3;
        Vtx A = {ox[i], oy[i], 0, 0, 0, c.r, c.g, c.b, a}, B = {ox[j], oy[j], 0, 0, 0, c.r, c.g, c.b, a};
        Vtx C = {ix[j], iy[j], 0, 0, 0, c.r, c.g, c.b, 0}, D = {ix[i], iy[i], 0, 0, 0, c.r, c.g, c.b, 0};
        v[n++] = A; v[n++] = B; v[n++] = C; v[n++] = A; v[n++] = C; v[n++] = D;
    }
    drawArrays(v, n);
}
// red flash at the screen edges when hurt, and a slow heartbeat throb when nearly dead
inline void drawHurtEdges(float W, float H, float hpK = 1, float clock = 0) {
    float k = hitT > 0 ? clampf(hitT / 0.45f, 0, 1) : 0;
    if (hpK < 0.3f) {   // lub-dub: two quick beats then a rest, stronger the closer to death
        float ph = fmodf(clock, 1.1f), beat = std::max(expf(-ph * 9), 0.7f * expf(-fabsf(ph - 0.26f) * 9));
        float low = clampf((0.3f - hpK) / 0.3f, 0, 1);
        k = std::max(k, 0.12f + low * 0.3f + beat * (0.3f + 0.45f * low));
    }
    if (k <= 0.01f) return;
    edgeFrame(W, H, 70 + 30 * k, rgb(220, 20, 30), (uint8_t)(150 * clampf(k, 0, 1)));
}

// ------------------------------------------------------------ wanted star pulse
inline int starsLast = 0; inline float starPulse[6];
inline float updateStars(int s, int i, float dt) {   // returns pulse 0..1 for star i
    if (i == 0) {
        if (s > starsLast) for (int k = starsLast; k < s && k < 6; k++) starPulse[k] = 1.f + (k - starsLast) * 0.15f;
        starsLast = s;
    }
    if (i < 6) { starPulse[i] = std::max(0.f, starPulse[i] - dt * 0.9f); return clampf(starPulse[i], 0, 1); }
    return 0;
}

// ------------------------------------------------------------ what you're in the middle of: one card at the top for every job, race, robbery and war
struct Card { float x, y, w, h; };
inline Card task2D(const char *title, RGB c, const char *right, float w, float body, float y = 16, float pad = 0) { taskAge = 0;   // pad: room at the end for a clock
    w = std::max(w, textWidth(title, 2.0f) + (right ? textWidth(right, 1.8f) + 36 + pad : 0) + 34); const float x = SCREEN_W / 2 - w / 2, h = 25 + body; panel2D(x, y, w, h, 8, rgb(43, 35, 31), 236); slant2D(x + 6, y, w + 2, 25, 2, c, 255); slant2D(x + 6, y, w + 2, 4, 1, mix(c, rgb(255, 255, 255), 0.4f), 255);
    text2D(x + 17, y + 7, title, 2.0f, INK, 255, 0.1f, false); if (right) text2D(x + w - 6 - pad - textWidth(right, 1.8f), y + 8, right, 1.8f, INK, 255, 0, false); return {x, y + 25, w, body};
}
inline void meter2D(float x, float y, float w, float h, float k, RGB c) { rect2D(x - 2, y - 2, w + 4, h + 4, INK); rect2D(x, y, w, h, rgb(78, 64, 55)); rect2D(x, y, w * clampf(k, 0, 1), h, c); rect2D(x, y, w * clampf(k, 0, 1), h * 0.35f, rgb(255, 255, 255), 60); }
inline void clock2D(float cx, float cy, float r, float secs, float full, RGB c) {   // hanging off the end of the card, emptying
    const bool late = secs < 10; const int s = (int)ceilf(std::max(0.f, secs)); const float R = r * (late ? 1 + 0.06f * fabsf(sinf(secs * 6)) : 1), k = full > 0 ? clampf(secs / full, 0, 1) : 1; const RGB q = late ? rgb(255, 80, 66) : c; circle2D(cx + 3, cy + 4, R + 3, rgb(0, 0, 0), 90, 28); circle2D(cx, cy, R + 3, INK, 255, 32); circle2D(cx, cy, R, rgb(78, 64, 55), 255, 32);
    for (int i = 0; i < 36 * k; i++) { const float a0 = -PI / 2 + i * 2 * PI / 36, a1 = a0 + 2 * PI / 36 + 0.02f; quad2D(cx, cy, cx + cosf(a0) * R, cy + sinf(a0) * R, cx + cosf(a1) * R, cy + sinf(a1) * R, cx, cy, q); } circle2D(cx, cy, R - 7, rgb(35, 29, 25), 255, 28); char b[12]; snprintf(b, sizeof b, s >= 60 ? "%d:%02d" : "%d", s >= 60 ? s / 60 : s, s % 60); const float z = s >= 60 ? 1.8f : 2.6f; text2D(cx - textWidth(b, z) / 2 + 1, cy - z * 3.5f, b, z, late ? rgb(255, 130, 116) : rgb(255, 255, 255), 255, 0, false);
}
// ------------------------------------------------------------ district card
inline void drawDistrict(const char *name, float t, float W, float H) {   // t counts down 3.5 -> 0
    if (t <= 0) return;
    float age = 3.5f - t;
    float in = easeBack(age / 0.4f), out = easeOut(t / 0.45f);
    float size = 3.4f, tw = textWidth(name, size);
    float x = W - tw - 44 + (1 - in) * (tw + 120) + (1 - out) * (tw + 120), y = H - 82; plateAge = 0; plateX = x; plateY = y;
    unsigned hsh = 0; for (const char *c = name; *c; c++) hsh = hsh * 31 + (unsigned char)*c;
    static const RGB acc[] = {{230, 50, 70}, {255, 190, 40}, {60, 180, 255}, {120, 220, 90}, {200, 90, 230}, {255, 130, 50}};
    RGB a = acc[hsh % 6];
    panel2D(x - 20, y - 6, tw + 60, 7 * size + 14, 14, rgb(35, 29, 25), 230);
    slant2D(x - 20, y + 7 * size + 4, tw + 60, 4, 1, a, 255);
    slant2D(x - 4, y - 26, 132, 20, 6, a, 255);
    text2D(x + 4, y - 22, "NOW ENTERING", 1.8f, INK, 255, 0.1f, false);
    text2D(x + 6, y + 1, name, size, rgb(255, 255, 255), 255, 0.22f);
}

// ------------------------------------------------------------ WASTED / BUSTED
inline int stPrev = 0, flavour = 0; inline float fadeIn = 0;
inline void drawStateScreen(int st, float stateT, float dt, float W, float H) {   // st: 0 play, 1 busted, 2 wasted
    static const char *wl[] = {"HOSPITAL FOOD AGAIN", "THAT'S GONNA LEAVE A MARK", "SAN FERRO WINS THIS ROUND", "WALK IT OFF, NEATO", "SHOULD'VE TAKEN THE BUS"};
    static const char *bl[] = {"YOU HAVE THE RIGHT TO REMAIN NEATO", "HANDS WHERE WE CAN SEE 'EM", "SFPD SENDS ITS REGARDS", "ONE PHONE CALL. MAKE IT COUNT", "CRIME DOESN'T PAY. TODAY."};
    if (st != stPrev) { if (st) flavour = rand() % 5; else fadeIn = 0.7f; stPrev = st; }
    if (!st) {
        if (fadeIn > 0) { rect2D(0, 0, W, H, rgb(0, 0, 0), (uint8_t)(255 * clampf(fadeIn / 0.7f, 0, 1))); fadeIn -= dt; }
        return;
    }
    bool busted = st == 1;
    float k = easeOut(stateT / 0.6f);
    // wash out the colour (blend toward grey), then multiply a tint
    rect2D(0, 0, W, H, rgb(120, 118, 126), (uint8_t)(150 * k));
    RGB tint = busted ? rgb(150, 175, 255) : rgb(255, 140, 130);
    glBlendFunc(GL_DST_COLOR, GL_ZERO);
    rect2D(0, 0, W, H, mix(rgb(255, 255, 255), tint, k), 255);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // letterbox
    float lb = 56 * k;
    rect2D(0, 0, W, lb, rgb(0, 0, 0), 255); rect2D(0, H - lb, W, lb, rgb(0, 0, 0), 255);
    // tilted banner sweeping in from the left
    float e = easeOut(stateT / 0.35f), cy = H / 2 - 10, bh = 128, tilt = 26;
    float x1 = -40 + (W + 80) * e;
    RGB edge = busted ? rgb(60, 110, 255) : rgb(230, 30, 40);
    quad2D(-40, cy - bh / 2 - 10 + tilt, x1, cy - bh / 2 - 10 - tilt, x1, cy + bh / 2 + 10 - tilt, -40, cy + bh / 2 + 10 + tilt, edge, 235);
    quad2D(-40, cy - bh / 2 + tilt, x1, cy - bh / 2 - tilt, x1, cy + bh / 2 - tilt, -40, cy + bh / 2 + tilt, INK, 240);
    // title slams in
    const char *t = busted ? "BUSTED" : "WASTED";
    float e2 = clampf((stateT - 0.15f) / 0.28f, 0, 1);
    if (e2 > 0) {
        float size = 14 * (1 + 0.9f * (1 - easeOut(e2)) * (1 - easeOut(e2)));
        float tw = textWidth(t, size), th = 7 * size;
        float jit = stateT < 0.6f ? sinf(stateT * 80) * 5 * (0.6f - stateT) : 0;
        comicText(W / 2 - tw / 2 + jit, cy - th / 2 - 4, t, size, busted ? rgb(110, 165, 255) : rgb(240, 40, 45), (uint8_t)(255 * e2), 0.22f);
    }
    // flavour line
    float e3 = clampf((stateT - 0.75f) / 0.35f, 0, 1);
    if (e3 > 0) {
        const char *f = busted ? bl[flavour] : wl[flavour];
        float fs = 2.4f, fw = textWidth(f, fs);
        float fx = W / 2 - fw / 2 + (1 - easeBack(e3)) * 300, fy = cy + bh / 2 + 22;
        panel2D(fx - 18, fy - 8, fw + 36, 7 * fs + 16, 10, rgb(255, 215, 60), (uint8_t)(255 * e3));
        text2D(fx, fy, f, fs, INK, (uint8_t)(255 * e3), 0.15f, false);
    }
    // fade to black before the respawn
    if (stateT > 3.2f) rect2D(0, 0, W, H, rgb(0, 0, 0), (uint8_t)(255 * clampf((stateT - 3.2f) / 0.75f, 0, 1)));
}
// ------------------------------------------------------------ button prompts (GTA 6: white text with real button glyphs)
enum { BG_NONE = -1, BG_TRI, BG_CIRC, BG_CROSS, BG_SQ, BG_L, BG_R, BG_START, BG_SELECT, BG_DPAD };
inline int glyphMap[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};   // controls.cpp: the button that does the job, if it's been moved
inline int buttonWord(const char *w, int n) {
    struct K { const char *s; int g; } ks[] = {{"TRIANGLE", BG_TRI}, {"CIRCLE", BG_CIRC}, {"O", BG_CIRC}, {"CROSS", BG_CROSS}, {"X", BG_CROSS},
        {"SQUARE", BG_SQ}, {"L", BG_L}, {"R", BG_R}, {"START", BG_START}, {"SELECT", BG_SELECT}, {"DPAD", BG_DPAD}};
    for (auto &k : ks) if ((int)strlen(k.s) == n && !strncmp(k.s, w, n)) return k.g;
    return BG_NONE;
}
// one glyph, centred vertically on cy; returns its width. measure-only when draw is false
inline float buttonGlyph(float x, float cy, int g, float sz, uint8_t a, bool draw = true) {
    float r = 4.6f * sz;
    bool shoulder = g == BG_L || g == BG_R || g == BG_START || g == BG_SELECT;
    const char *lab = g == BG_L ? "L" : g == BG_R ? "R" : g == BG_START ? "START" : g == BG_SELECT ? "SEL" : "";
    float w = shoulder ? std::max(2 * r, textWidth(lab, sz * 0.62f) + r) : 2 * r;
    if (!draw) return w;
    float cx = x + w / 2;
    if (shoulder) {   // a rounded pill with the letter
        rect2D(x - 1.5f, cy - r * 0.8f - 1.5f, w + 3, r * 1.6f + 3, INK, a);
        rect2D(x, cy - r * 0.8f, w, r * 1.6f, rgb(235, 216, 184), a);
        text2D(cx - textWidth(lab, sz * 0.62f) / 2, cy - 3.2f * sz * 0.62f, lab, sz * 0.62f, INK, a, 0, false);
        return w;
    }
    circle2D(cx, cy, r + 1.5f, INK, a, 18);
    circle2D(cx, cy, r, rgb(42, 34, 30), a, 18);
    float k = r * 0.52f, t = std::max(1.6f, r * 0.16f);
    RGB c;
    switch (g) {
    case BG_TRI: c = rgb(70, 225, 175);   // outline triangle
        for (int i = 0; i < 3; i++) { float a0 = -PI / 2 + i * 2 * PI / 3, a1 = a0 + 2 * PI / 3;
            float x0 = cx + cosf(a0) * k, y0 = cy + 1 + sinf(a0) * k, x1 = cx + cosf(a1) * k, y1 = cy + 1 + sinf(a1) * k;
            float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy), nx = -dy / l * t / 2, ny = dx / l * t / 2;
            quad2D(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c, a); }
        break;
    case BG_CIRC: c = rgb(255, 95, 110); circle2D(cx, cy, k, c, a, 16); circle2D(cx, cy, k - t, rgb(42, 34, 30), a, 16); break;
    case BG_CROSS: c = rgb(120, 170, 255);
        for (int s2 = -1; s2 <= 1; s2 += 2) { float d = k * 0.75f, e = t * 0.5f;
            quad2D(cx - d - e * s2, cy - d * s2 + e, cx - d + e * s2, cy - d * s2 - e, cx + d + e * s2, cy + d * s2 - e, cx + d - e * s2, cy + d * s2 + e, c, a); }
        break;
    case BG_SQ: c = rgb(255, 140, 210); { float d = k * 0.72f;
        rect2D(cx - d, cy - d, 2 * d, t, c, a); rect2D(cx - d, cy + d - t, 2 * d, t, c, a); rect2D(cx - d, cy - d, t, 2 * d, c, a); rect2D(cx + d - t, cy - d, t, 2 * d, c, a); }
        break;
    default: c = rgb(235, 216, 184); rect2D(cx - k, cy - t / 2, 2 * k, t, c, a); rect2D(cx - t / 2, cy - k, t, 2 * k, c, a); break;
    }
    return w;
}
// "TRIANGLE: STEAL A CAR   X: SPRINT" -> [glyph] STEAL A CAR   [glyph] SPRINT. align: 0 left at x, 1 centred on x, 2 right at x
inline float drawPrompt(float x, float y, const char *s, float sz, uint8_t a = 255, int align = 1, RGB col = {255, 255, 255}, bool outline = true) {
    if (!s || !*s) return 0;
    char buf[256]; commas(buf, sizeof buf, s);
    struct Seg { int g[3]; int ng; const char *txt; bool hold; } seg[12];   // "HOLD TRIANGLE: OPEN IT" -> HOLD [glyph] OPEN IT
    const float holdW = textWidth("HOLD", sz) + 5 * sz * 0.8f; int ns = 0;
    char *p = buf;
    while (*p && ns < 12) {
        while (*p == ' ') p++;
        if (!*p) break;
        char *end = strstr(p, "   "); if (end) *end = 0;
        Seg &sg = seg[ns++]; sg.ng = 0; sg.txt = p; sg.hold = false; if (!strncmp(p, "HOLD ", 5)) { int m = 0; while (p[5 + m] && p[5 + m] != ':' && p[5 + m] != ' ') m++; if (p[5 + m] == ':' && buttonWord(p + 5, m) >= 0) { sg.hold = true; p += 5; } }
        int n = 0; while (p[n] && p[n] != ':' && p[n] != ' ') n++;     // the first word: a button (or R/X)?
        int g[3], ng = 0; bool all = n > 0; int st = 0;
        for (int i = 0; i <= n && all; i++) if (i == n || p[i] == '/') { int b = buttonWord(p + st, i - st); if (b < 0 || ng >= 3) all = false; else g[ng++] = glyphMap[b]; st = i + 1; }
        if (all && ng) { for (int i = 0; i < ng; i++) sg.g[i] = g[i]; sg.ng = ng; const char *q = p + n; while (*q == ':' || *q == ' ') q++; sg.txt = q; }
        p = end ? end + 3 : p + strlen(p);
    }
    float gap = 5 * sz, sep = 16 * sz, total = 0;
    for (int i = 0; i < ns; i++) { if (seg[i].hold) total += holdW; for (int k = 0; k < seg[i].ng; k++) total += buttonGlyph(0, 0, seg[i].g[k], sz, a, false) + gap * 0.6f; total += textWidth(seg[i].txt, sz) + (i < ns - 1 ? sep : 0); }
    float cx = align == 0 ? x : align == 1 ? x - total / 2 : x - total, cy = y + 3.5f * sz;
    for (int i = 0; i < ns; i++) {
        if (seg[i].hold) { text2D(cx, y, "HOLD", sz, col, a, 0, outline); cx += holdW; }
        for (int k = 0; k < seg[i].ng; k++) cx += buttonGlyph(cx, cy, seg[i].g[k], sz, a) + gap * 0.6f;
        if (*seg[i].txt) { text2D(cx, y, seg[i].txt, sz, col, a, 0, outline); cx += textWidth(seg[i].txt, sz); }
        cx += sep;
    }
    return total;
}
// GTA 6 contextual HUD: elements fade out when nothing needs them, and snap back the moment something does
inline float fadeTo(float &v, bool want, float dt, float inRate = 6, float outRate = 1.2f) { v += (want ? inRate : -outRate) * dt; v = clampf(v, 0, 1); return v; }

// GTA 6 vitals, top-left: thin bars with an icon each - health (pink, heart), stamina (bolt), the car (when driving)
enum { VI_HEART, VI_BOLT, VI_CAR };
inline void vitalIcon(float cx, float cy, int k, RGB c, uint8_t a) {
    circle2D(cx, cy, 11.5f, INK, a, 16); circle2D(cx, cy, 9.5f, c, a, 16);
    RGB w = rgb(255, 255, 255);
    if (k == VI_HEART) { circle2D(cx - 2.6f, cy - 1.5f, 3.2f, w, a, 10); circle2D(cx + 2.6f, cy - 1.5f, 3.2f, w, a, 10); quad2D(cx - 5.6f, cy - 0.5f, cx + 5.6f, cy - 0.5f, cx + 0.3f, cy + 5.5f, cx - 0.3f, cy + 5.5f, w, a); }
    else if (k == VI_BOLT) { quad2D(cx + 1.5f, cy - 6, cx + 3.5f, cy - 6, cx - 0.5f, cy + 0.5f, cx - 3.5f, cy + 0.5f, w, a); quad2D(cx + 0.5f, cy - 0.5f, cx + 3.5f, cy - 0.5f, cx - 1.5f, cy + 6, cx - 3.5f, cy + 6, w, a); }
    else { rect2D(cx - 6, cy - 1, 12, 5, w, a); rect2D(cx - 3.5f, cy - 4.5f, 7, 4, w, a); circle2D(cx - 3.5f, cy + 4.5f, 1.8f, w, a, 8); circle2D(cx + 3.5f, cy + 4.5f, 1.8f, w, a, 8); }
}
inline void vitalBar(float x, float y, float W, float k, float ghost, RGB fill, uint8_t a, float tick = -1) {
    float H = 10, s = 4;
    slant2D(x - 2, y - 2, W + 4, H + 4, s, INK, a);
    slant2D(x, y, W, H, s, rgb(50, 26, 44), a);
    if (ghost > k) slant2D(x, y, W * ghost, H, s, rgb(255, 230, 150), a);
    slant2D(x, y, W * clampf(k, 0, 1), H, s, fill, a);
    slant2D(x + s * 0.5f, y + 1, W * clampf(k, 0, 1), 2.5f, 0, rgb(255, 255, 255), (uint8_t)(a * 0.3f));
    if (tick > 0 && tick < 1) rect2D(x + W * tick + s * 0.5f - 1, y - 1, 2, H + 2, INK, a);   // the divider: past it is bonus health
}
inline float vitFade = 1, stamFade = 0;
inline void drawVitals(float dt, float health, float hpMax, float stam, float carHp, bool alert, float clock, float x, float y) {
    float hp = clampf(health / hpMax, 0, 1);
    if (hpLast < 0) { hpLast = health; hpGhost = hp; }
    if (health < hpLast - 0.3f) { hitT = 0.45f; hpGhostWait = 0.5f; }
    if (health > hpLast) hpGhost = std::min(hpGhost, hp);
    hpLast = health;
    if (hpGhostWait > 0) hpGhostWait -= dt; else hpGhost = std::max(hp, hpGhost - dt * 0.6f);
    hpGhost = std::max(hpGhost, hp);
    // contextual: the bars only show when they matter (hurt, wanted, driving, a fight)
    float f = fadeTo(vitFade, alert || hp < 0.999f || hitT > 0 || carHp >= 0, dt, 6, 0.8f);
    float sf = fadeTo(stamFade, stam < 0.995f, dt, 6, 1.5f);
    if (f < 0.01f && sf < 0.01f) { if (hitT > 0) hitT -= dt; return; }
    float jx = hitT > 0.25f ? sinf(clock * 90) * 3 * (hitT - 0.25f) * 5 : 0;
    uint8_t a = (uint8_t)(255 * f);
    bool low = hp <= 0.3f;
    RGB fill = low && fmodf(clock, 0.5f) < 0.25f ? rgb(255, 200, 150) : ORANGE;
    if (hitT > 0) fill = mix(fill, rgb(255, 255, 255), clampf(hitT / 0.45f, 0, 1) * (fmodf(clock, 0.1f) < 0.05f ? 1.f : 0.5f));
    float W = 150 * std::min(hpMax, 150.f) / 100.f;
    if (a) { vitalIcon(x + 12 + jx, y + 11, VI_HEART, rgb(214, 66, 20), a); vitalBar(x + 30 + jx, y + 6, W, hp, hpGhost, fill, a, hpMax > 100 ? 100 / hpMax : 0.5f); }
    float ry = y + 26;
    if (sf > 0.01f) {
        uint8_t sa = (uint8_t)(255 * sf);
        bool winded = stam < 0.2f && fmodf(clock, 0.4f) < 0.2f;
        vitalIcon(x + 12, ry + 11, VI_BOLT, rgb(60, 170, 120), sa); vitalBar(x + 30, ry + 6, 110, stam, stam, winded ? rgb(255, 200, 80) : rgb(110, 230, 150), sa);
        ry += 26;
    }
    if (carHp >= 0 && a) {
        bool bad = carHp < 0.4f;
        vitalIcon(x + 12, ry + 11, VI_CAR, rgb(60, 110, 200), a);
        vitalBar(x + 30, ry + 6, 110, carHp, carHp, bad ? (fmodf(clock, 0.4f) < 0.2f ? rgb(255, 150, 40) : rgb(255, 220, 120)) : rgb(110, 180, 255), a);
    }
    if (hitT > 0) hitT -= dt;
}

}
