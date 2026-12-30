// Saving and loading go through the console's own save menu, the one every cartridge game uses (sysdlg.h): the second half of this file does the asking.
// If it won't open, or it was opened once and never closed (it took the game down with it), there's the old one, which only needs us:
// the front of the fridge at home. A save's a photograph: whichever of them you were, whatever time of day it was, stuck up with a
// magnet. The one you're on comes off the door at you, and what's in it is written on the pad. Saving takes a new photo and waits for it to develop.
// Eight places of your own, the autosave's down the bottom with a sticky note on it and never touches yours. Art: tools/mksave.py
#include "game.h"
#include "hud.h"
#include "audio.h"
#include "world.h"
#include "sysdlg.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>

namespace saves {
enum { ASK_NO, ASK_OVER, ASK_NEW };
static bool saving = false, isOpen = false; static int home_ = 0, cur = 0, result = -2, ask = ASK_NO; static float inT = 0, busyT = 0, doneT = 0, repT = 0; static bool failed = false, touchWas = false; static double last = 0;
static std::vector<int> rows; static prop::Peek info[prop::SLOTS];   // rows: slots, and -1 for a new game
enum { DOOR, SHOTS, NTEX = SHOTS + 6 }; static GLuint tex[NTEX] = {0};
static float lift[12] = {0}, flashT = 0, devT = 9; static int devCell = -1, binned = -1; static float binT = 9;   // how far each one's come off the door; the camera going off; the picture coming up; the old one on its way to the floor
static void loadArt() {
    if (tex[0]) return; long n = 0; uint8_t *d = (uint8_t *)plat_load("save.bin", &n); if (!d || n < 8 || memcmp(d, "SFV2", 4)) { free(d); return; } const uint8_t *p = d + 4, *e = d + n; std::vector<uint8_t> px;
    for (int k = 0; k < NTEX; k++) { uint16_t wh[2]; if (p + 1028 > e) break; memcpy(wh, p, 4); const uint8_t *pal = p + 4, *ix = pal + 1024; const int m = wh[0] * wh[1]; if (ix + m > e) break; px.resize(m * 4); for (int i = 0; i < m; i++) memcpy(&px[i * 4], pal + ix[i] * 4, 4); tex[k] = makeTexture(wh[0], wh[1], px.data(), true, false); p = ix + m; }
    free(d);
}
static bool sysUpdate(const Input &in, float dt); static void sysDraw(); enum { SY_OFF, SY_LABELS, SY_LIST, SY_ASK, SY_BUSY, SY_HUSH, SY_DONE, SY_BYE, SY_LETGO }; static int sy = SY_OFF, syAt = 0; static float syT = 0; static bool syBroke = false;
bool system() { return isOpen && sy != SY_OFF; }
static bool sysWanted() { return !syBroke && sysdlg::strikes() < 1 && sysdlg::ready(); }
bool vitas() { return sysWanted(); } void useVitas(bool yes) { syBroke = false; sysdlg::strike(yes ? 0 : 9); }
void shut() { for (GLuint &t : tex) if (t) { glDeleteTextures(1, &t); t = 0; } isOpen = false; }
static void read() { rows.clear(); for (int i = 0; i < prop::SLOTS; i++) { prop::peek(i, info[i]); if (saving ? i > 0 : info[i].used) rows.push_back(i); } if (!saving) rows.push_back(-1); }
// ---- where things are on the door: four across. Yours are the top two rows, the autosave's bottom left, a fresh start's bottom right
static int cellOf(int slot) { return slot < 0 ? 11 : slot == 0 ? 8 : slot - 1; }
static void spot(int cell, float &x, float &y) { static const int8_t J[12][2] = {{0, 2}, {2, -3}, {-2, 1}, {1, 3}, {2, 0}, {-3, 2}, {1, -2}, {0, 1}, {0, 0}, {0, 0}, {0, 0}, {4, 0}}; x = 132 + (cell % 4) * 147 + J[cell][0]; y = 148 + (cell / 4) * 150 + J[cell][1]; }
static float tiltOf(int cell) { static const float T[12] = {-2.4f, 1.6f, -1.2f, 2.6f, 1.9f, -2.1f, 2.3f, -1.5f, -1.8f, 0, 0, 2.0f}; return T[cell] * PI / 180; }
void open(bool s, int house) {
    saving = s; home_ = house; isOpen = true; result = -2; ask = ASK_NO; inT = busyT = doneT = flashT = 0; devT = binT = 9; devCell = binned = -1; failed = false; last = plat_time(); touchWas = true; for (float &l : lift) l = 0; read();
    sy = sysWanted() ? SY_LABELS : SY_OFF; syT = 0; syAt = 0; if (sy == SY_OFF) loadArt();
    cur = 0; uint32_t best = 0; for (int i = 0; i < (int)rows.size(); i++) if (rows[i] >= 0) { if (saving ? rows[i] == prop::mySlot : info[rows[i]].seq > best) { cur = i; best = info[rows[i]].seq; } }
}
int picked() { return result; }
static void go(int dx, int dy) {   // whichever's nearest that way
    float x, y; spot(cellOf(rows[cur]), x, y); int b = -1; float bs = 1e9f; for (int i = 0; i < (int)rows.size(); i++) { if (i == cur) continue; float a, c; spot(cellOf(rows[i]), a, c); const float on = (a - x) * dx + (c - y) * dy, off = fabsf((a - x) * dy) + fabsf((c - y) * dx); if (on < 40) continue; const float q = on + off * 1.7f; if (q < bs) { bs = q; b = i; } }
    if (b < 0 && dx) { const int n = cur + dx; if (n >= 0 && n < (int)rows.size()) b = n; }   // off the end of a row: on to the next
    if (b >= 0) { cur = b; audio::ui(0); }
}
bool update(const Input &in) {
    if (sy != SY_OFF) return sysUpdate(in, plat_fixed_step() ? 1 / 30.f : clampf((float)(plat_time() - last), 0.001f, 0.05f));
    if (sysdlg::up()) { int q; bool u; sysdlg::mock(in); sysdlg::poll(q, u); inT = 0; return false; }   // still going away
    if ((in.pressed & B_SELECT) && busyT <= 0 && doneT <= 0 && ask == ASK_NO && sysdlg::ready()) { audio::ui(1); syBroke = false; sysdlg::strike(0); open(saving, home_); return false; }   // give the console's another go
    const double now = plat_time(); const float dt = plat_fixed_step() ? 1 / 30.f : clampf((float)(now - last), 0.001f, 0.05f); last = now; inT += dt; devT += dt; binT += dt; flashT = std::max(0.f, flashT - dt); const uint32_t p = in.pressed; const int here = cellOf(rows[cur]);
    for (int i = 0; i < 12; i++) lift[i] += ((i == here ? 1.f : 0.f) - lift[i]) * (1 - expf(-dt * 15));
    if (busyT > 0) {   // say cheese. The writing's done in one go behind the flash; the rest is the picture coming up
        const float was = busyT; busyT += dt; if (was < 0.30f && busyT >= 0.30f) { const int s = rows[cur]; if (info[s].used) { binned = here; binT = 0; } failed = !prop::save(home_, s); prop::peek(s, info[s]); flashT = 0.42f; devT = 0; devCell = here; audio::lock(1); }
        if (busyT > 1.75f) { busyT = 0; doneT = 0.001f; audio::ui(failed ? 2 : 1); } return false;
    }
    if (doneT > 0) { doneT += dt; if ((p & (B_CROSS | B_CIRCLE | B_START)) || in.touches > 0 || doneT > (failed ? 6.f : 1.6f)) { if (failed) { doneT = 0; return false; } audio::ui(2); shut(); return true; } return false; }
    bool ok = (p & B_CROSS) != 0, back = (p & B_CIRCLE) != 0; const bool t = in.touches > 0;
    if (ask == ASK_NO) {   // a finger picks one, and picks it again to use it
        if (t && !touchWas && inT > 0.3f) for (int i = 0; i < (int)rows.size(); i++) { float x, y; spot(cellOf(rows[i]), x, y); if (fabsf(in.tx - x) < 66 && fabsf(in.ty - y) < 72) { if (i == cur) ok = true; else { cur = i; audio::ui(0); } break; } }
        const int px = (p & B_LEFT) ? -1 : (p & B_RIGHT) ? 1 : 0, py = (p & B_UP) ? -1 : (p & B_DOWN) ? 1 : 0; int hx = (in.held & B_LEFT) || in.lx < -0.55f ? -1 : (in.held & B_RIGHT) || in.lx > 0.55f ? 1 : 0, hy = (in.held & B_UP) || in.ly < -0.55f ? -1 : (in.held & B_DOWN) || in.ly > 0.55f ? 1 : 0; if (hx && hy) { if (fabsf(in.lx) > fabsf(in.ly)) hy = 0; else hx = 0; }
        if (px || py) { go(px, px ? 0 : py); repT = 0.36f; } else if (hx || hy) { repT -= dt; if (repT <= 0) { go(hx, hy); repT = 0.20f; } } else repT = 0;
    } else if (t && !touchWas) { if (in.ty > 300 && in.ty < 380) { if (in.tx < 480) ok = true; else back = true; } }
    touchWas = t; const int s = rows[cur];
    if (ask != ASK_NO) { if (back) { ask = ASK_NO; audio::ui(2); } else if (ok) { audio::ui(1); if (ask == ASK_NEW) { result = -1; shut(); return true; } ask = ASK_NO; busyT = 0.001f; } return false; }
    if (back || (p & B_START)) { audio::ui(2); shut(); return true; }
    if (ok) { audio::ui(1); if (!saving) { if (s < 0) { if (rows.size() > 1) ask = ASK_NEW; else { result = -1; shut(); return true; } } else { result = s; shut(); return true; } } else if (info[s].used) ask = ASK_OVER; else busyT = 0.001f; }
    return false;
}
// ---------------------------------------------------------------- drawing
static const char *money_(int n) { static char o[4][20]; static int k = 0; char *b = o[k = (k + 1) & 3]; const int a = abs(n); if (a >= 1000000) snprintf(b, 20, "$%d,%03d,%03d", a / 1000000, a / 1000 % 1000, a % 1000); else if (a >= 1000) snprintf(b, 20, "$%d,%03d", a / 1000, a % 1000); else snprintf(b, 20, "$%d", a); return b; }
static void clock12(int h, int m, char *b, int n) { snprintf(b, n, "%d:%02d %s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM"); }
// what you were last up to, by where the money came from
static const char *DOING[ledger::NCAT] = {"OPEN FOR BUSINESS", "WITHDRAWAL, NO ACCOUNT", "HONEST WORK", "PASSIVE INCOME", "FINDERS KEEPERS", "OPEN FOR BUSINESS", "OPEN FOR BUSINESS", "PAYROLL", "LOCATION, LOCATION", "PARKING PENDING", "RETAIL THERAPY", "POLICE MATTER", "JUST LOOKING AROUND", "FEELING LUCKY"};
static const RGB PEN = {38, 44, 92}, RED = {200, 52, 44}; static const float CW = 118, CH = 136;
struct Turn { float x, y, c, s, k; V3 at(float a, float b) const { return {x + (a * c - b * s) * k, y + (a * s + b * c) * k, 0}; } };
static void card(const Turn &T, float x0, float y0, float x1, float y1, RGB q, uint8_t a) { const V3 A = T.at(x0, y0), B = T.at(x1, y0), C = T.at(x1, y1), D = T.at(x0, y1); hud::quad2D(A.x, A.y, B.x, B.y, C.x, C.y, D.x, D.y, q, a); }
static void shot(const Turn &T, GLuint t, float x0, float y0, float x1, float y1, float up, uint8_t a) {   // up: how far it's developed. It comes up out of the brown
    if (!t) { card(T, x0, y0, x1, y1, rgb(60, 44, 70), a); return; } const RGB c = {(uint8_t)(70 + 185 * up), (uint8_t)(52 + 203 * up), (uint8_t)(46 + 209 * up)}; const V3 P[4] = {T.at(x0, y0), T.at(x1, y0), T.at(x1, y1), T.at(x0, y1)}; const float U[4] = {0, 1, 1, 0}, V[4] = {0, 0, 1, 1}; Vtx v[6]; const int I[6] = {0, 1, 2, 0, 2, 3}; for (int i = 0; i < 6; i++) v[i] = {P[I[i]].x, P[I[i]].y, 0, U[I[i]], V[I[i]], c.r, c.g, c.b, a};
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, t); drawArrays(v, 6); glDisable(GL_TEXTURE_2D);
}
static void magnet(float x, float y, int k, float up) { static const RGB M[5] = {{63, 134, 220}, {247, 197, 59}, {63, 166, 90}, {242, 240, 230}, {229, 70, 58}}; const RGB c = M[k % 5]; circle2D(x + 2 + 2 * up, y + 3 + 4 * up, 10, rgb(0, 0, 0), 70, 18); circle2D(x, y, 10, hud::INK, 255, 20); circle2D(x, y, 7.6f, c, 255, 20); circle2D(x - 2.2f, y - 2.4f, 2.4f, mix(c, rgb(255, 255, 255), 0.7f), 255, 10); }
static void label(float x, float y, const char *s, float sz, float most, RGB c, uint8_t a, float skew = 0.1f) { sz = std::min(sz, sz * most / std::max(1.f, textWidth(s, sz))); text2D(x - textWidth(s, sz) / 2, y - sz * 3.5f, s, sz, c, a, skew, false); }
static int lightOf(const prop::Peek &q) { const float h = q.minutes / 60; return h >= 7.5f && h < 17.5f ? 0 : (h >= 17.5f && h < 20.5f) || (h >= 5 && h < 7.5f) ? 1 : 2; }
static void photo(int cell, int slot, float up) {   // up: 0 flat on the door, 1 the one you're looking at
    const bool used = slot >= 0 && info[slot].used, mine = slot > 0; float x, y; spot(cell, x, y); const float in_ = hud::easeBack(clampf((inT - 0.04f - cell * 0.022f) / 0.26f, 0, 1)), k = (1 + 0.20f * up) * (0.7f + 0.3f * in_), an = tiltOf(cell) * (1 - up) + up * 0.012f * sinf(inT * 2.2f); const uint8_t a = (uint8_t)(255 * clampf((inT - 0.04f - cell * 0.022f) / 0.12f, 0, 1)); y -= 5 * up; const Turn T = {x, y, cosf(an), sinf(an), k}; char b[24];
    if (!used && slot >= 0) {   // nothing there yet: a clean patch where one could go
        const RGB c = up > 0.05f ? mix(rgb(255, 176, 138), rgb(255, 255, 255), up) : rgb(240, 146, 106); const float w = CW / 2 - 4, h = CH / 2 - 4, l = 20, t = 3; for (int i = 0; i < 4; i++) { const float sx = i & 1 ? 1.f : -1.f, sy = i & 2 ? 1.f : -1.f; card(T, std::min(sx * w, sx * (w - l)), std::min(sy * h, sy * (h - t)), std::max(sx * w, sx * (w - l)), std::max(sy * h, sy * (h - t)), c, a); card(T, std::min(sx * w, sx * (w - t)), std::min(sy * h, sy * (h - l)), std::max(sx * w, sx * (w - t)), std::max(sy * h, sy * (h - l)), c, a); }
        if (up > 0.02f) card(T, -w, -h, w, h, rgb(255, 255, 255), (uint8_t)(46 * up)); snprintf(b, sizeof b, "%d", slot); label(x, y - 6, b, 5.f * k, 90, c, a, 0.1f); label(x, y + 34 * k, "EMPTY", 1.7f * k, 90, c, a); return;
    }
    const float sh = 3 + 9 * up; { const Turn S = {T.x + sh, T.y + sh * 1.2f, T.c, T.s, T.k}; card(S, -CW / 2, -CH / 2, CW / 2, CH / 2, rgb(20, 8, 10), (uint8_t)(a * (0.36f - 0.10f * up))); }
    if (up > 0.02f) card(T, -CW / 2 - 6.5f, -CH / 2 - 6.5f, CW / 2 + 6.5f, CH / 2 + 6.5f, rgb(255, 226, 92), (uint8_t)(a * up * (0.85f + 0.15f * sinf(inT * 5)))); card(T, -CW / 2 - 2.6f, -CH / 2 - 2.6f, CW / 2 + 2.6f, CH / 2 + 2.6f, hud::INK, a); card(T, -CW / 2, -CH / 2, CW / 2, CH / 2, rgb(246, 243, 232), a); card(T, -CW / 2, CH / 2 - 4, CW / 2, CH / 2, rgb(222, 214, 196), a); card(T, -CW / 2 + 6, -CH / 2 + 8, CW / 2 - 6, CH / 2 - 27, hud::INK, a);
    if (slot < 0) {   // one that hasn't been taken yet
        card(T, -CW / 2 + 8, -CH / 2 + 10, CW / 2 - 8, CH / 2 - 29, rgb(58, 46, 56), a); card(T, -15, -14, 15, -7, rgb(246, 243, 232), a); card(T, -3.5f, -25.5f, 3.5f, 4.5f, rgb(246, 243, 232), a); label(T.at(0, 0).x, T.at(0, CH / 2 - 13.5f).y, "NEW GAME", 1.9f * k, 104 * k, PEN, a);
    } else {
        const prop::Peek &q = info[slot]; const float dev = cell == devCell ? clampf((devT - 0.25f) / 1.1f, 0, 1) : 1; shot(T, tex[SHOTS + (q.who == 1 ? 3 : 0) + lightOf(q)], -CW / 2 + 8, -CH / 2 + 10, CW / 2 - 8, CH / 2 - 29, smooth(dev), a); if (dev < 1) card(T, -CW / 2 + 8, -CH / 2 + 10, CW / 2 - 8, CH / 2 - 29, rgb(64, 48, 40), (uint8_t)(a * (1 - smooth(dev))));
        snprintf(b, sizeof b, "DAY %d", q.day + 1); const V3 m = T.at(0, CH / 2 - 13.5f); label(m.x, m.y, b, 2.1f * k, 100 * k, PEN, a);
        if (mine) { snprintf(b, sizeof b, "%d", slot); const V3 n = T.at(-CW / 2 + 17, CH / 2 - 39); circle2D(n.x, n.y, 10.5f * k, hud::INK, a, 18); circle2D(n.x, n.y, 8.5f * k, rgb(246, 243, 232), a, 18); label(n.x + 0.5f, n.y, b, 1.7f * k, 30, hud::INK, a, 0); }
        else { const V3 n = T.at(30, -CH / 2 + 24); const Turn N = {n.x, n.y, cosf(an + 0.10f), sinf(an + 0.10f), k}; card({N.x + 2, N.y + 3, N.c, N.s, N.k}, -25, -13, 25, 13, rgb(0, 0, 0), (uint8_t)(a * 0.3f)); card(N, -25, -13, 25, 13, rgb(255, 226, 92), a); label(n.x, n.y, "AUTO", 1.7f * k, 46 * k, hud::INK, a); }
    }
    const V3 g = T.at(0, -CH / 2 + 1); if (slot >= 0) magnet(g.x, g.y, cell * 3 + 1, up); else { const Turn G = {g.x, g.y, cosf(an - 0.12f), sinf(an - 0.12f), k}; card(G, -22, -7, 22, 7, rgb(236, 226, 190), (uint8_t)(a * 0.85f)); }   // tape will do
}
void draw() {
    if (!isOpen) return; if (sy != SY_OFF) { sysDraw(); return; } begin2D(); const float e = hud::easeOut(inT / 0.30f); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(42, 31, 43), 255); { const Turn F = {SCREEN_W / 2.f, SCREEN_H / 2.f, 1, 0, 1.05f - 0.05f * e}; if (tex[DOOR]) shot(F, tex[DOOR], -SCREEN_W / 2, -SCREEN_H / 2, SCREEN_W / 2, SCREEN_H / 2, 1, 255); else rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(214, 100, 62)); }
    hud::plate2D(46, 14, saving ? "SAVE YOUR GAME" : "LOAD A GAME", 255, 3.0f);
    const int here = cellOf(rows[cur]); auto one = [&](int cell) { int slot = -9; for (int r : rows) if (cellOf(r) == cell) slot = r; if (saving && cell == 8 && info[0].used) slot = 0; if (slot != -9) photo(cell, slot, lift[cell]); };   // with a save to make, the autosave's still up there to look at
    for (int c = 0; c < 12; c++) if (c != here) one(c);
    if (binned >= 0 && binT < 0.7f) { float x, y; spot(binned, x, y); const float u = binT / 0.7f, an = u * 1.1f; const Turn T = {x - 40 * u, y + 520 * u * u - 40 * u, cosf(an), sinf(an), 1.15f}; card(T, -CW / 2 - 2.6f, -CH / 2 - 2.6f, CW / 2 + 2.6f, CH / 2 + 2.6f, hud::INK, 255); card(T, -CW / 2, -CH / 2, CW / 2, CH / 2, rgb(246, 243, 232), 255); card(T, -CW / 2 + 8, -CH / 2 + 10, CW / 2 - 8, CH / 2 - 29, rgb(58, 46, 56), 255); }   // the old one goes in the trash
    one(here);
    // ---- the pad
    const int s = rows[cur]; const bool used = s >= 0 && info[s].used; char b[96], t[24]; const uint8_t A = (uint8_t)(255 * clampf((inT - 0.12f) / 0.2f, 0, 1)); float y = 128; const float X = 708;
    auto ln = [&](const char *l, float sz, RGB c) { sz = std::min(sz, sz * 200 / std::max(1.f, textWidth(l, sz))); text2D(X - (y - 260) * 0.021f, y + (28 - sz * 7) * 0.62f, l, sz, c, A, 0.12f, false); y += 28; };
    { snprintf(b, sizeof b, s < 0 ? "NEW GAME" : s == 0 ? "AUTOSAVE" : "PHOTO %d", s); label(712, 100, b, 2.0f, 84, hud::INK, A); }
    if (used) {
        const prop::Peek &q = info[s]; clock12((int)q.minutes / 60 % 24, (int)q.minutes % 60, t, sizeof t); snprintf(b, sizeof b, "DAY %d, %s", q.day + 1, t); ln(b, 2.5f, PEN); snprintf(b, sizeof b, "%s", prop::houses[q.house].name); ln(b, 2.1f, PEN); snprintf(b, sizeof b, "PLAYING %s", crew::name(q.who)); ln(b, 2.1f, PEN);
        ln(money_(q.money), 2.7f, rgb(38, 128, 62)); if (q.bank) { snprintf(b, sizeof b, "+ %s IN THE BANK", money_(q.bank)); ln(b, 1.9f, rgb(38, 128, 62)); } if (q.pct >= 0) { snprintf(b, sizeof b, "%d%% OF EVERYTHING", q.pct); ln(b, 2.1f, PEN); }
        ln(q.pct < 0 ? "BACK IN THE DAY" : DOING[q.cat < ledger::NCAT ? q.cat : ledger::OTHER], 2.0f, RED); y = 380; if (q.when[0] > 2000) { clock12(q.when[3], q.when[4], t, sizeof t); snprintf(b, sizeof b, "TAKEN %d/%d/%d, %s", q.when[1], q.when[2], q.when[0], t); } else snprintf(b, sizeof b, "TAKEN BEFORE THERE WAS A FRIDGE"); ln(b, 1.7f, rgb(120, 116, 128));
    } else if (s < 0) { ln("OFF THE BUS", 2.5f, PEN); ln("WITH NOTHING. AGAIN.", 2.1f, PEN); y += 28; ln("YOUR PHOTOS STAY UP.", 1.9f, rgb(120, 116, 128)); ln("THE AUTOSAVE STARTS OVER.", 1.9f, rgb(120, 116, 128)); }
    else { ln("NOTHING HERE YET.", 2.4f, PEN); ln("STAND STILL AND", 2.1f, PEN); ln("LOOK NATURAL.", 2.1f, PEN); }
    if (saving && !used) { y = 380; ln("AUTOSAVE: WHEN YOU GET HOME", 1.7f, rgb(120, 116, 128)); }
    if (busyT <= 0 && doneT <= 0 && ask == ASK_NO) { hud::panel2D(668, 478, 300, 38, 8, rgb(40, 33, 29), 240); hud::drawPrompt(684, 489, saving ? "X: TAKE A PHOTO   O: BACK" : s < 0 ? "X: START   O: BACK" : "X: LOAD   O: BACK", 2.f, 255, 0); if (sysdlg::ready()) { hud::panel2D(700, 446, 270, 28, 8, rgb(40, 33, 29), 225); hud::drawPrompt(714, 453, "SELECT: THE VITA'S OWN MENU", 1.6f, 255, 0); } }
    if (ask != ASK_NO || doneT > 0 || (busyT > 0 && busyT > 0.7f)) {   // a strip across the middle, not a black screen: you can still see which one you mean
        const float u = ask != ASK_NO ? 1.f : busyT > 0 ? clampf((busyT - 0.7f) / 0.15f, 0, 1) : 1.f; const uint8_t a = (uint8_t)(255 * u); const float w = ask != ASK_NO ? 600 : 470, h = ask != ASK_NO ? 150 : 92, x = 480 - w / 2, y0 = ask != ASK_NO ? 236 : 404; if (ask != ASK_NO) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(20, 8, 14), 120);
        hud::panel2D(x, y0, w, h, 10, rgb(43, 35, 31), (uint8_t)(a * 0.97f)); auto mid = [&](float yy, const char *l, float sz, RGB c) { sz = std::min(sz, sz * (w - 50) / std::max(1.f, textWidth(l, sz))); text2D(480 - textWidth(l, sz) / 2, yy, l, sz, c, a, 0.12f, false); }; const RGB W = rgb(255, 255, 255), D = rgb(224, 206, 178);
        if (ask == ASK_OVER) { snprintf(b, sizeof b, "TAKE PHOTO %d AGAIN?", s); mid(y0 + 20, b, 3.6f, W); mid(y0 + 62, "THE OLD ONE GOES IN THE TRASH.", 2.f, D); } else if (ask == ASK_NEW) { mid(y0 + 20, "START AGAIN FROM NOTHING?", 3.4f, W); mid(y0 + 62, "YOUR PHOTOS ARE SAFE. ONLY THE AUTOSAVE GETS WRITTEN OVER.", 2.f, D); }
        if (ask != ASK_NO) hud::drawPrompt(480, y0 + 104, "X: YES   O: NO", 3.f, 255, 1);
        else if (busyT > 0) { mid(y0 + 18, "DEVELOPING...", 3.2f, W); mid(y0 + 56, "DON'T SHAKE IT. DON'T TURN IT OFF.", 1.9f, D); } else if (failed) { mid(y0 + 18, "THAT ONE DIDN'T COME OUT", 3.0f, rgb(255, 120, 96)); mid(y0 + 56, "IS THE MEMORY CARD FULL?   O: BACK", 1.9f, D); } else { mid(y0 + 18, "SAVED", 3.6f, rgb(126, 224, 160)); mid(y0 + 60, "NOBODY BLINKED.", 1.9f, D); }
    }
    if (flashT > 0) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(255, 255, 255), (uint8_t)(235 * clampf(flashT / 0.34f, 0, 1)));
    end2D();
}
// ---------------------------------------------------------------- the console's own menu
static int sySlot = -1; static float escT = 0; static bool syWrote = false;
static const char *proper(const char *s) { static char o[2][64]; static int k = 0; char *b = o[k ^= 1]; int n = 0; bool first = true; for (; s[n] && n < 63; n++) { b[n] = !first && s[n] >= 'A' && s[n] <= 'Z' ? s[n] + 32 : s[n]; first = s[n] == ' ' || s[n] == '-' || s[n] == '('; } b[n] = 0; return b; }   // it's not our menu: it doesn't shout
static void labelFor(int slot, sysdlg::Card &c) {
    const prop::Peek &q = info[slot]; char t[24], b[24]; clock12((int)q.minutes / 60 % 24, (int)q.minutes % 60, t, sizeof t); memset(&c, 0, sizeof c); if (slot) snprintf(c.title, sizeof c.title, "%d. Day %d, %s", slot, q.day + 1, t); else snprintf(c.title, sizeof c.title, "Autosave. Day %d, %s", q.day + 1, t);
    char pc[16] = ""; if (q.pct >= 0) snprintf(pc, sizeof pc, "   %d%% done", q.pct); snprintf(c.sub, sizeof c.sub, "%.18s   %s%s   %s", proper(prop::houses[q.house].name), money_(q.money), pc, proper(crew::name(q.who)));
    snprintf(b, sizeof b, "%s", money_(q.bank)); snprintf(c.detail, sizeof c.detail, "%s\nPlaying %s\n%s in your pocket, %s in the bank%s", proper(prop::houses[q.house].name), proper(crew::name(q.who)), money_(q.money), b, slot ? "" : "\nWritten by itself whenever you get home");
    memcpy(c.when, q.when, sizeof c.when); if (c.when[0] < 2000) plat_clock(c.when); c.photo = (q.who == 1 ? 3 : 0) + lightOf(q);
    uint32_t h = 2166136261u; auto mix_ = [&](const void *p, size_t n) { for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 16777619u; }; mix_(c.title, strlen(c.title)); mix_(c.sub, strlen(c.sub)); mix_(c.detail, strlen(c.detail)); mix_(&q.seq, 4); mix_(&c.photo, 4); c.key = h | 1;
}
static bool sysLabel(int slot) { sysdlg::Card c; if (info[slot].used) labelFor(slot, c); return sysdlg::label(slot, info[slot].used ? &c : 0); }
static bool sysList(int focus) { int s[prop::SLOTS], n = 0; for (int r : rows) if (r >= 0) s[n++] = r; sy = SY_LIST; syT = 0; return sysdlg::list(saving, s, n, focus); }
static void toFridge(const char *why) { plat_log("save menu: back to the fridge, %s", why); if (getenv("SF_LOG")) printf("SAVES to the fridge: %s\n", why); sysdlg::abandon(); loadArt(); sy = SY_OFF; syBroke = true; inT = 0; touchWas = true; }
static bool sysUpdate(const Input &in, float dt) {
    last = plat_time(); syT += dt; sysdlg::mock(in); int q = -1; bool used = false;
    escT = (in.held & B_L) && (in.held & B_R) ? escT + dt : 0; if (escT > 1.5f && sy < SY_BUSY) { escT = 0; toFridge("you asked"); sysdlg::strike(9); return false; }   // nothing on the screen? hold L and R
    if (sy == SY_LABELS) {
        if (syAt < prop::SLOTS) { if (!sysLabel(syAt++)) toFridge("it wouldn't take a label"); return false; } syAt = 0;
        if (!saving) { bool any = false; for (int r : rows) if (r >= 0) any = true; if (!any) { result = -2; shut(); sy = SY_OFF; return true; } }
        if (sysdlg::strikes() >= 0) sysdlg::strike(sysdlg::strikes() + 1); const int at = rows[cur]; if (!sysList(at >= 0 && info[at].used ? at : -1)) toFridge("it wouldn't open"); return false;
    }
    const sysdlg::Ev e = sy == SY_LETGO ? sysdlg::WAIT : sysdlg::poll(q, used); if (e == sysdlg::LOST) { toFridge("it went away"); return false; } bool ok = true;
    switch (sy) {
    case SY_LIST: if (e == sysdlg::PICK) { sySlot = q; bool mine = false; for (size_t i = 0; i < rows.size(); i++) if (rows[i] == q) { cur = (int)i; mine = true; } if (!mine) { toFridge("it picked something that isn't there"); return false; } used = info[q].used; sy = SY_ASK; syT = 0; ok = sysdlg::ask(saving && used ? sysdlg::OVERWRITE : sysdlg::CONFIRM, saving, q); } else if (e == sysdlg::BACK) { sySlot = -1; sysdlg::finish(); sy = SY_BYE; syT = 0; } break;
    case SY_ASK: if (e == sysdlg::YES) { if (saving) { sy = SY_BUSY; syT = 0; syWrote = false; ok = sysdlg::ask(sysdlg::BUSY, true, sySlot); } else { result = sySlot; sysdlg::finish(); sy = SY_BYE; syT = 0; } } else if (e == sysdlg::NO || e == sysdlg::BACK) ok = sysList(sySlot); break;
    case SY_BUSY: if (!syWrote && syT > 0.35f) { syWrote = true; failed = !prop::save(home_, sySlot); prop::peek(sySlot, info[sySlot]); if (!failed) sysLabel(sySlot); if (getenv("SF_LOG")) printf("SAVED slot %d %s\n", sySlot, failed ? "FAILED" : "ok"); } if (syWrote && syT > 1.0f) { sysdlg::hush(); sy = SY_HUSH; syT = 0; } break;   // once it's had time to say so
    case SY_HUSH: if (e == sysdlg::OVER) { sy = SY_DONE; syT = 0; ok = sysdlg::ask(failed ? sysdlg::TROUBLE : sysdlg::DONE, true, sySlot); } else if (syT > 4) { toFridge("the message wouldn't go"); doneT = 0.001f; return false; } break;
    case SY_DONE: if (e != sysdlg::WAIT) { sysdlg::finish(); sy = SY_BYE; syT = 0; } break;
    case SY_BYE: if (e == sysdlg::CLOSED) { sysdlg::strike(-1); sy = SY_LETGO; syT = 0; } else if (syT > 4) { sysdlg::abandon(); if (syT > 6) sy = SY_LETGO; } break;
    case SY_LETGO: if ((syT > 0.1f && !in.held && !in.touches) || syT > 1.5f) { sy = SY_OFF; shut(); return true; } break;   // the button that closed it isn't meant for us
    }
    if (!ok) { const bool wrote = sy == SY_DONE; toFridge("it wouldn't go on"); if (wrote) doneT = 0.001f; } return false;
}
static void sysDraw() {
    if (sy == SY_LABELS && syT > 0.4f) { begin2D(); hud::panel2D(330, 246, 300, 52, 8, rgb(43, 35, 31), 240); const char *t = "GETTING YOUR SAVES..."; text2D(480 - textWidth(t, 2.2f) / 2, 264, t, 2.2f, rgb(255, 255, 255), 255, 0.12f, false); end2D(); } sysdlg::draw();
}
}
