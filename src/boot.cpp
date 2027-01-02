#include "boot.h"
#include "game.h"
#include "hud.h"
#include "audio.h"
#include "act.h"
#include "fetch.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

namespace boot {
struct Layer { GLuint tex = 0; float x = 0, y = 0, w = 0, h = 0; };
static Layer L[3]; static bool ok = false; enum { CITY, GIRLS, NAME };
static float barK = 0;
static void load() {
    long n = 0; uint8_t *d = (uint8_t *)plat_load("boot.bin", &n); if (!d || n < 20 || memcmp(d, "SFB1", 4)) { free(d); return; }
    int32_t at[4]; memcpy(at, d + 4, 16); const uint8_t *p = d + 20, *e = d + n; std::vector<uint8_t> px; ok = true;
    for (int k = 0; k < 3; k++) {   // 256 colours each: a third of the size on the card, and unpacked once
        uint16_t wh[2]; if (p + 4 + 1024 > e) { ok = false; break; } memcpy(wh, p, 4); const uint8_t *pal = p + 4, *ix = pal + 1024; const int m = wh[0] * wh[1]; if (ix + m > e) { ok = false; break; }
        px.resize(m * 4); for (int i = 0; i < m; i++) memcpy(&px[i * 4], pal + ix[i] * 4, 4); L[k].tex = makeTexture(wh[0], wh[1], px.data(), true, false); L[k].w = wh[0]; L[k].h = wh[1]; p = ix + m;
    }
    L[GIRLS].x = at[0]; L[GIRLS].y = at[1]; L[NAME].x = at[2]; L[NAME].y = at[3]; free(d);
}
static void quad(const Layer &q, float dx, float dy, float s, uint8_t a, float cx = 0.5f, float cy = 0.5f) {   // about a point inside it
    const float x0 = q.x + dx + q.w * cx * (1 - s), y0 = q.y + dy + q.h * cy * (1 - s), x1 = x0 + q.w * s, y1 = y0 + q.h * s; const Vtx v[6] = {{x0, y0, 0, 0, 0, 255, 255, 255, a}, {x1, y0, 0, 1, 0, 255, 255, 255, a}, {x1, y1, 0, 1, 1, 255, 255, 255, a}, {x0, y0, 0, 0, 0, 255, 255, 255, a}, {x1, y1, 0, 1, 1, 255, 255, 255, a}, {x0, y1, 0, 0, 1, 255, 255, 255, a}};
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, q.tex); drawArrays(v, 6); glDisable(GL_TEXTURE_2D);
}
static void puff(VtxVec &B, float x, float y, float rx, float ry, uint8_t a) {   // fog: nothing at the edges
    for (int i = 0; i < 16; i++) { const float a0 = i * PI / 8, a1 = (i + 1) * PI / 8; B.push_back({x, y, 0, 0, 0, 255, 214, 184, a}); B.push_back({x + cosf(a0) * rx, y + sinf(a0) * ry, 0, 0, 0, 255, 200, 170, 0}); B.push_back({x + cosf(a1) * rx, y + sinf(a1) * ry, 0, 0, 0, 255, 200, 170, 0}); }
}
static void clear() { glViewport(0, 0, SCREEN_W, SCREEN_H); glClearColor(0.06f, 0.04f, 0.10f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); }
static void bar(float k, uint8_t a) {
    static const char *SAY[] = {"PARKING BADLY", "WAKING THE SEA LIONS", "ROLLING IN THE FOG", "RAISING THE RENT", "HIDING THE BODIES OF WATER", "TUNING THE CAR ALARMS", "FEEDING GREG", "NEARLY THERE. PROBABLY"};
    const int n = sizeof SAY / sizeof SAY[0]; const char *t = SAY[std::min(n - 1, (int)(k * n))]; const float x = 48, y = 512, w = 392; text2D(x + 2, y - 23, t, 1.9f, rgb(255, 236, 206), a, 0.12f);
    hud::slant2D(x - 3, y - 3, w + 6, 16, 5, hud::INK, a); hud::slant2D(x, y, w, 10, 3, rgb(70, 40, 60), a); if (k > 0.02f) hud::slant2D(x, y, w * k, 10, 3, hud::ORANGE, a);
}
void begin() { load(); step(0); }
void step(float k) {
    barK = k; clear(); begin2D(); if (ok) { quad(L[CITY], 0, 0, 1, 255); quad(L[GIRLS], 0, 0, 1, 255); quad(L[NAME], 0, 0, 1, 255); } else text2D(48, 440, "SAN FERRO", 6, rgb(255, 255, 255), 255, 0.2f);
    bar(k, 255); end2D(); plat_swap(); if (fetch::meanwhile) fetch::meanwhile();
}
int title(int newest) {
    prop::Peek pk; const bool back = newest >= 0 && prop::peek(newest, pk); int pick = back ? newest : -1; bool listing = false, asking = false, up = true; int row = 0; bool tw = true; static const char *ROW[3] = {"CONTINUE", "LOAD GAME", "NEW GAME"};
    audio::title(true); float T = 0, out = -1; double last = plat_time(); VtxVec B; Input in; char line[96]; if (back) { char cash[24]; const int m = pk.money + pk.bank; if (m >= 1000) snprintf(cash, sizeof cash, "$%d,%03d", m / 1000, m % 1000); else snprintf(cash, sizeof cash, "$%d", m); snprintf(line, sizeof line, "%sDAY %d   %s", newest == 0 ? "AUTOSAVE   " : "", pk.day + 1, cash); } else snprintf(line, sizeof line, "A NEW START. NO WITNESSES.");
    while (!plat_quit()) {
        memset(&in, 0, sizeof in); plat_poll(in); const double now = plat_time(); const float dt = plat_fixed_step() ? FIXED : clampf((float)(now - last), 0.001f, 0.05f); last = now; T += dt; if (fetch::meanwhile) fetch::meanwhile();   // the street you'll wake up in is still going up behind this
        if (listing) {
            if (saves::update(in)) { listing = false; up = false; if (saves::picked() != -2) { pick = saves::picked(); out = 0; audio::ui(3); } } else if (!saves::system()) { saves::draw(); audio::update(); plat_swap(); continue; }   // the fridge fills the screen. The console's own goes over the top of all this
            in.pressed = 0; in.touches = 0;
        }
        if (asking && up) {   // a fresh start, when there's something to lose by it
            if (in.pressed & B_CROSS) { asking = up = false; pick = -1; out = 0; audio::ui(3); in.pressed = 0; } else if (in.pressed) { asking = up = false; audio::ui(2); }
        }
        if (!up) { up = !in.held && !in.touches; in.pressed = 0; in.touches = 0; }   // let go of the button first
        if (back && !asking && !listing && out < 0 && T > 0.35f) {   // three things to choose from, along the bottom. The buttons that used to do it still do
            static float rep = 0; const int hd = in.lx < -0.55f ? -1 : in.lx > 0.55f ? 1 : 0; int d = in.pressed & (B_LEFT | B_UP) ? -1 : in.pressed & (B_RIGHT | B_DOWN) ? 1 : 0; if (d) rep = 0; else if (hd) { if ((rep -= dt) <= 0) { d = hd; rep = 0.35f; } } else rep = 0; if (d) { row = (row + d + 3) % 3; audio::ui(0); } in.pressed &= ~(B_LEFT | B_RIGHT | B_UP | B_DOWN);
            const bool t = in.touches > 0; int hit = -1; if (t && !tw && in.ty > 488) for (int i = 0; i < 3; i++) if (in.tx > 36 + i * 196 && in.tx < 36 + (i + 1) * 196) hit = i; tw = t; in.touches = 0; if (hit >= 0) { row = hit; in.pressed = B_CROSS; }
            if (in.pressed & B_CROSS) in.pressed = row == 0 ? B_START : row == 1 ? B_TRIANGLE : B_SQUARE;
        }
        if (asking) { in.pressed = 0; in.touches = 0; } else if (out < 0 && T > 0.35f && back && (in.pressed & B_SQUARE)) { audio::ui(1); asking = true; up = false; in.pressed = 0; }
        if (out < 0 && T > 0.35f && back && (in.pressed & (B_TRIANGLE | B_CIRCLE))) { audio::ui(1); listing = true; saves::open(false, 0); continue; }
        if (out < 0 && T > 0.35f && (in.pressed || in.touches > 0)) { out = 0; audio::ui(1); audio::ui(3); } if (out >= 0 && (out += dt) > 0.62f) break;
        const float in_ = hud::easeOut(T / 1.1f), go = out < 0 ? 0 : (out / 0.55f) * (out / 0.55f), kick = T < 0.32f ? 1 + 0.10f * sinf(clampf(T / 0.32f, 0, 1) * PI) : 1 + 0.006f * sinf(T * 2.1f) + (T > 2.24f ? 0.06f * expf(-(T - 2.24f) * 5) + 0.014f * expf(-fmodf(T - 2.24f, 1.1111f) * 7) : 0);   // the name takes a breath, and everything starts to drift
        clear(); begin2D();
        if (ok) {
            quad(L[CITY], -8 * sinf(T * 0.17f) * in_, 0, 1 + 0.035f * in_ + 0.10f * go, 255, 0.66f, 0.55f);
            for (int i = 0; i < 9; i++) { const float v = 9 + i * 3.1f, x = fmodf(i * 173.f + T * v, 1360.f) - 200, y = 372 + (i * 37 % 60) + 5 * sinf(T * 0.4f + i); puff(B, x, y, 190 + i * 9, 26 + (i * 13 % 18), (uint8_t)((46 + i * 5) * in_)); } drawArrays(B.data(), (int)B.size()); B.clear();
            quad(L[GIRLS], 5 * sinf(T * 0.31f) * in_ + 620 * go, 3.5f * sinf(T * 1.15f) * in_, 1 + 0.012f * in_, 255, 0.5f, 1.0f);
            for (int i = 0; i < 6; i++) { const float x = fmodf(i * 251.f + T * (21 + i * 5), 1440.f) - 240; puff(B, x, 528 + 6 * sinf(T * 0.5f + i * 2), 250, 40, (uint8_t)((60 + i * 6) * in_)); } drawArrays(B.data(), (int)B.size()); B.clear();
            quad(L[NAME], -560 * go, 0, kick, 255);
        } else text2D(48, 440, "SAN FERRO", 6, rgb(255, 255, 255), 255, 0.2f);
        if (T < 0.30f) bar(1, (uint8_t)(255 * (1 - T / 0.30f)));
        if (T > 0.45f && out < 0 && !listing && !asking) { const float e = hud::easeBack((T - 0.45f) / 0.35f), p = 0.72f + 0.28f * sinf(T * 4.2f), x = 50 - 60 * (1 - e); const uint8_t a = (uint8_t)(255 * clampf((T - 0.45f) * 5, 0, 1)); if (!back) { hud::slant2D(x - 14, 497, 340, 34, 8, hud::INK, (uint8_t)(a * 0.86f)); hud::drawPrompt(x, 506, "START: HIT THE STREETS", 2.1f, (uint8_t)(a * p), 0); }
            else for (int i = 0; i < 3; i++) { const float X = x - 14 + i * 196; const bool sel = i == row; hud::slant2D(X, 497, 188, 34, 8, hud::INK, (uint8_t)(a * 0.86f)); if (sel) hud::slant2D(X + 3, 500, 182, 28, 7, hud::ORANGE, (uint8_t)(a * (0.80f + 0.20f * p))); text2D(X + 94 - textWidth(ROW[i], 2.5f) / 2, 505.5f, ROW[i], 2.5f, sel ? rgb(255, 255, 255) : rgb(214, 200, 190), a, 0.12f); } text2D(x + 2, 478, line, 1.5f, rgb(255, 226, 186), a, 0.12f); }
        if (asking) { hud::panel2D(180, 214, 600, 128, 10, rgb(43, 35, 31), 248); const char *a = "START AGAIN FROM NOTHING?", *b = "YOUR OWN SAVES ARE SAFE. ONLY THE AUTOSAVE GETS WRITTEN OVER."; text2D(480 - textWidth(a, 3.4f) / 2, 232, a, 3.4f, rgb(255, 255, 255), 255, 0.12f, false); text2D(480 - textWidth(b, 1.7f) / 2, 274, b, 1.7f, rgb(224, 206, 178), 255, 0.12f, false); hud::drawPrompt(480, 304, "X: YES   O: NO", 2.6f, 255, 1); }
        if (out >= 0) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(10, 6, 16), (uint8_t)(255 * clampf(go * 1.1f - 0.1f, 0, 1)));
        end2D(); if (listing) saves::draw(); audio::update(); plat_swap();
    }
    audio::title(false); for (Layer &q : L) if (q.tex) { glDeleteTextures(1, &q.tex); q.tex = 0; } ok = false; return pick;
}
}
