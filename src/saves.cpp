// The save menu, done the way a handheld used to do it: your saves in a column down the left, the one you're on blown up big, what's in it written
// out on the right, and the game's own art gone dark behind. The autosave has a box of its own and never touches yours. Art: tools/mksave.py
#include "game.h"
#include "hud.h"
#include "audio.h"
#include "world.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>

namespace saves {
enum { ASK_NO, ASK_OVER, ASK_NEW };
static bool saving = false, isOpen = false; static int home_ = 0, cur = 0, result = -2, ask = ASK_NO, tries = 0; static float at = 0, inT = 0, busyT = 0, doneT = 0, repT = 0; static bool failed = false, touchWas = false; static double last = 0; static float tch0 = 0, dragAt = 0, tx0 = 0; static bool drag = false;
static std::vector<int> rows; static prop::Peek info[prop::SLOTS];   // rows: slots, and -1 for a new game
static GLuint tex[3] = {0, 0, 0}; enum { BACK, NEATO_, NYX_ };
static void loadArt() {
    if (tex[0]) return; long n = 0; uint8_t *d = (uint8_t *)plat_load("save.bin", &n); if (!d || n < 8 || memcmp(d, "SFV1", 4)) { free(d); return; } const uint8_t *p = d + 4, *e = d + n; std::vector<uint8_t> px;
    for (int k = 0; k < 3; k++) { uint16_t wh[2]; if (p + 1028 > e) break; memcpy(wh, p, 4); const uint8_t *pal = p + 4, *ix = pal + 1024; const int m = wh[0] * wh[1]; if (ix + m > e) break; px.resize(m * 4); for (int i = 0; i < m; i++) memcpy(&px[i * 4], pal + ix[i] * 4, 4); tex[k] = makeTexture(wh[0], wh[1], px.data(), true, false); p = ix + m; }
    free(d);
}
void shut() { for (GLuint &t : tex) if (t) { glDeleteTextures(1, &t); t = 0; } isOpen = false; }
static void read() { rows.clear(); for (int i = 0; i < prop::SLOTS; i++) { prop::peek(i, info[i]); if (saving ? i > 0 : info[i].used) rows.push_back(i); } if (!saving) rows.push_back(-1); }
void open(bool s, int house) {
    saving = s; home_ = house; isOpen = true; result = -2; ask = ASK_NO; inT = busyT = doneT = repT = 0; failed = false; last = plat_time(); touchWas = true; drag = false; tries = 0; loadArt(); read();
    cur = 0; uint32_t best = 0; for (int i = 0; i < (int)rows.size(); i++) if (rows[i] >= 0) { if (saving ? rows[i] == prop::mySlot : info[rows[i]].seq > best) { cur = i; best = info[rows[i]].seq; } } at = (float)cur;
}
int picked() { return result; }
static void go(int d) { const int n = std::max(0, std::min((int)rows.size() - 1, cur + d)); if (n != cur) { cur = n; audio::ui(0); } }
bool update(const Input &in) {
    const double now = plat_time(); const float dt = plat_fixed_step() ? 1 / 30.f : clampf((float)(now - last), 0.001f, 0.05f); last = now; inT += dt; at = lerpf(at, (float)cur, 1 - expf(-dt * 16)); const uint32_t p = in.pressed;
    if (busyT > 0) {   // the bar's for you; the writing's done in one go near the start of it
        const float was = busyT; busyT += dt; if (was < 0.35f && busyT >= 0.35f) { const int s = rows[cur]; failed = !prop::save(home_, s); prop::peek(s, info[s]); }
        if (busyT > 1.25f) { busyT = 0; doneT = 0.001f; audio::ui(failed ? 2 : 1); } return false;
    }
    if (doneT > 0) { doneT += dt; if ((p & (B_CROSS | B_CIRCLE | B_START)) || in.touches > 0 || doneT > (failed ? 6.f : 1.8f)) { if (failed) { doneT = 0; return false; } audio::ui(2); shut(); return true; } return false; }
    bool ok = (p & B_CROSS) != 0, back = (p & B_CIRCLE) != 0; const bool t = in.touches > 0;
    if (ask == ASK_NO) {   // a finger flicks the column, taps one to pick it, taps it again to use it
        if (t && !touchWas) { tch0 = in.ty; tx0 = in.tx; dragAt = (float)cur; drag = false; } else if (t && touchWas) { if (fabsf(in.ty - tch0) > 16) drag = true; if (drag) { const int w = std::max(0, std::min((int)rows.size() - 1, (int)floorf(dragAt - (in.ty - tch0) / 92 + 0.5f))); if (w != cur) { cur = w; audio::ui(0); } } }
        else if (!t && touchWas && !drag && inT > 0.3f && tx0 < 350 && tx0 > 0) { const int d = tch0 < 184 ? -(int)ceilf((184 - tch0) / 92) : tch0 > 360 ? (int)ceilf((tch0 - 360) / 92) : 0; if (d) go(d); else ok = true; }
        const int dir = (p & B_UP) ? -1 : (p & B_DOWN) ? 1 : 0, held = (in.held & B_UP) || in.ly < -0.55f ? -1 : (in.held & B_DOWN) || in.ly > 0.55f ? 1 : 0; if (dir) { go(dir); repT = 0.36f; } else if (held) { repT -= dt; if (repT <= 0) { go(held); repT = 0.15f; } } else repT = 0;
    } else if (t && !touchWas) { if (in.ty > 300 && in.ty < 380) { if (in.tx < 480) ok = true; else back = true; } }
    touchWas = t; const int s = rows[cur];
    if (ask != ASK_NO) { if (back) { ask = ASK_NO; audio::ui(2); } else if (ok) { audio::ui(1); if (ask == ASK_NEW) { result = -1; shut(); return true; } ask = ASK_NO; busyT = 0.001f; } return false; }
    if (back || (p & B_START)) { audio::ui(2); shut(); return true; }
    if (ok) { audio::ui(1); if (!saving) { if (s < 0) { if (rows.size() > 1) ask = ASK_NEW; else { result = -1; shut(); return true; } } else { result = s; shut(); return true; } } else if (info[s].used) ask = ASK_OVER; else busyT = 0.001f; }
    return false;
}
// ---------------------------------------------------------------- drawing
static void pic(GLuint t, float x, float y, float w, float h, uint8_t c, uint8_t a) { if (!t) { rect2D(x, y, w, h, rgb(60, 44, 70), a); return; } const Vtx v[6] = {{x, y, 0, 0, 0, c, c, c, a}, {x + w, y, 0, 1, 0, c, c, c, a}, {x + w, y + h, 0, 1, 1, c, c, c, a}, {x, y, 0, 0, 0, c, c, c, a}, {x + w, y + h, 0, 1, 1, c, c, c, a}, {x, y + h, 0, 0, 1, c, c, c, a}}; glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, t); drawArrays(v, 6); glDisable(GL_TEXTURE_2D); }
static void words(float x, float y, const char *s, float sz, uint8_t a, RGB c = {240, 240, 244}) { chat2D(x + 2, y + 2, s, sz, rgb(0, 0, 0), (uint8_t)(a * 0.7f)); chat2D(x, y, s, sz, c, a); }
static const char *money_(int n) { static char o[4][20]; static int k = 0; char *b = o[k = (k + 1) & 3]; const int a = abs(n); if (a >= 1000000) snprintf(b, 20, "$%d,%03d,%03d", a / 1000000, a / 1000 % 1000, a % 1000); else if (a >= 1000) snprintf(b, 20, "$%d,%03d", a / 1000, a % 1000); else snprintf(b, 20, "$%d", a); return b; }
static void clock12(int h, int m, char *b, int n) { snprintf(b, n, "%d:%02d %s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM"); }
// what you were last up to, by where the money came from
static const char *DOING[ledger::NCAT] = {"Open For Business", "Withdrawal, No Account", "Honest Work", "Passive Income", "Finders Keepers", "Open For Business", "Open For Business", "Payroll", "Location, Location", "Parking Pending", "Retail Therapy", "Police Matter", "Just Looking Around", "Feeling Lucky"};
static void box(int row, float x, float y, float w, float h, float big, uint8_t a) {
    const int s = rows[row]; const bool used = s >= 0 && info[s].used;
    for (int i = 6; i > 0; i--) { const float g = i * 3.2f * big; rect2D(x - g, y - g, w + 2 * g, h + 2 * g, rgb(255, 255, 255), (uint8_t)(a * 0.085f * big * (0.85f + 0.15f * sinf(inT * 3.2f)))); }
    rect2D(x - 3, y - 3, w + 6, h + 6, big > 0.5f ? rgb(255, 255, 255) : rgb(8, 8, 12), a);
    if (used) pic(tex[info[s].who == 1 ? NYX_ : NEATO_], x, y, w, h, (uint8_t)(120 + 135 * big), a);
    else { rect2D(x, y, w, h, rgb(34, 33, 44), a); const float cx = x + w / 2, cy = y + h / 2 - h * 0.08f, r = h * 0.17f, t = std::max(3.f, h * 0.045f); rect2D(cx - r, cy - t / 2, 2 * r, t, rgb(170, 170, 186), a); rect2D(cx - t / 2, cy - r, t, 2 * r, rgb(170, 170, 186), a); const char *n = s < 0 ? "New Game" : "Empty"; const float sz = 1.5f + 0.9f * big; chat2D(cx - chatWidth(n, sz) / 2, y + h * 0.72f, n, sz, rgb(170, 170, 186), a); }
    const char *tag = 0; char b[8]; if (s == 0) tag = "AUTO"; else if (s > 0) { snprintf(b, sizeof b, "%d", s); tag = b; } if (tag) { const float sz = 1.5f + 0.7f * big, tw = textWidth(tag, sz); rect2D(x, y, tw + 14, sz * 7 + 9, s == 0 ? hud::ORANGE : hud::INK, a); text2D(x + 7, y + 5, tag, sz, rgb(255, 255, 255), a, 0, false); }
}
void draw() {
    if (!isOpen) return; begin2D(); const uint8_t A = 255; const float e = hud::easeOut(inT / 0.35f); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(9, 9, 13), 255); pic(tex[BACK], -12 * (1 - e), 0, SCREEN_W + 12, SCREEN_H, (uint8_t)(255 * e), 255);
    { VtxVec v; const float w = 330; auto q = [&](float x0, float x1, uint8_t a0, uint8_t a1) { v.push_back({x0, 0, 0, 0, 0, 5, 5, 9, a0}); v.push_back({x1, 0, 0, 0, 0, 5, 5, 9, a1}); v.push_back({x1, SCREEN_H, 0, 0, 0, 5, 5, 9, a1}); v.push_back({x0, 0, 0, 0, 0, 5, 5, 9, a0}); v.push_back({x1, SCREEN_H, 0, 0, 0, 5, 5, 9, a1}); v.push_back({x0, SCREEN_H, 0, 0, 0, 5, 5, 9, a0}); }; q(0, w + 60, 190, 0); drawArrays(v.data(), (int)v.size()); }
    // the column: the one you're on is big, the rest line up above and below it
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < (int)rows.size(); i++) {
        const float d = i - at, b = clampf(1 - fabsf(d), 0, 1); if ((b > 0.5f) != (pass == 1)) continue; const float w = 160 + 128 * b, h = 88 + 72 * b, side = d < 0 ? -1.f : 1.f, m = fabsf(d), yc = 272 + side * (m < 1 ? m * 138 : 138 + (m - 1) * 94); if (yc < -60 || yc > SCREEN_H + 60) continue;
        box(i, 184 - w / 2 - 30 * (1 - e), yc - h / 2, w, h, b, (uint8_t)(A * e * clampf(1.55f - m * 0.3f, 0.35f, 1)));
    }
    { VtxVec v; const float px = 13 + 2 * sinf(inT * 4); v.push_back({px, 272, 0, 0, 0, 240, 240, 244, 255}); v.push_back({px + 11, 264, 0, 0, 0, 240, 240, 244, 255}); v.push_back({px + 11, 280, 0, 0, 0, 240, 240, 244, 255}); drawArrays(v.data(), 3); }
    char b[96], t[24]; { int c[5]; plat_clock(c); clock12(c[3], c[4], t, sizeof t); snprintf(b, sizeof b, "%d/%d  %s", c[1], c[2], t); const float w = chatWidth(b, 2.5f); words(900 - w, 20, b, 2.5f, 255); const int bt = plat_battery(); rect2D(912, 22, 30, 15, rgb(240, 240, 244)); rect2D(908, 26, 4, 7, rgb(240, 240, 244)); rect2D(914, 24, 26, 11, rgb(20, 20, 26)); const float bw = 22 * (bt < 0 ? 1.f : clampf(bt / 100.f, 0.08f, 1)); rect2D(938 - bw, 26, bw, 7, bt >= 0 && bt < 20 ? rgb(255, 90, 70) : rgb(240, 240, 244)); }
    words(352, 20, saving ? "Save" : "Load", 2.5f, 255, rgb(255, 160, 110));
    // what's in it
    const int s = rows[cur]; const float moving = clampf(1 - fabsf(at - cur) * 2.2f, 0, 1), x = 352 + 14 * (1 - moving); const uint8_t a = (uint8_t)(255 * moving * e);
    const bool used = s >= 0 && info[s].used; words(x, 168, used ? "San Ferro" : s < 0 ? "New Game" : "New Saved Data", 3.9f, a); rect2D(x, 210, 590, 2, rgb(240, 240, 244), a);
    if (used) {
        const prop::Peek &q = info[s]; if (q.when[0] > 2000) { clock12(q.when[3], q.when[4], t, sizeof t); snprintf(b, sizeof b, "%d/%d/%d   %s   %d KB", q.when[1], q.when[2], q.when[0], t, (q.bytes + 1023) / 1024); } else snprintf(b, sizeof b, "From before the save menu   %d KB", (q.bytes + 1023) / 1024);
        words(x, 220, b, 2.6f, a); snprintf(b, sizeof b, "%s%s", s == 0 ? "(AUTO) " : "", q.pct < 0 ? "Back In The Day" : DOING[q.cat < ledger::NCAT ? q.cat : ledger::OTHER]); words(x, 262, b, 3.f, a, s == 0 ? rgb(255, 178, 136) : rgb(240, 240, 244));
        float y = 308; auto ln = [&](const char *l) { words(x, y, l, 2.5f, a); y += 30; }; if (q.pct >= 0) { snprintf(b, sizeof b, "%d%% complete", q.pct); ln(b); } auto title = [](const char *from, char *to, int n) { bool up = true; int i = 0; for (; from[i] && i < n - 1; i++) { to[i] = up ? from[i] : (char)tolower(from[i]); up = from[i] == ' ' || from[i] == '-'; } to[i] = 0; };
        char pl[48]; title(prop::houses[q.house].name, pl, sizeof pl); snprintf(b, sizeof b, "%s safehouse", pl); ln(b); clock12((int)q.minutes / 60 % 24, (int)q.minutes % 60, t, sizeof t); snprintf(b, sizeof b, "Day %d, %s", q.day + 1, t); ln(b); snprintf(b, sizeof b, q.bank ? "%s, %s in the bank" : "%s", money_(q.money), money_(q.bank)); ln(b);
    } else if (s < 0) { words(x, 222, "Off the bus with nothing. Again.", 2.6f, a); words(x, 256, "Your own saves stay where they are.", 2.2f, a, rgb(176, 176, 190)); words(x, 284, "The autosave starts over with you.", 2.2f, a, rgb(176, 176, 190)); }
    else words(x, 222, "Nobody's been here yet.", 2.6f, a);
    if (saving) words(352, 494, "The autosave has a slot of its own.", 1.9f, 255, rgb(150, 150, 166));
    hud::panel2D(690, 480, 280, 36, 8, rgb(40, 40, 52), 215); hud::drawPrompt(700, 491, saving ? "X: SAVE   O: BACK" : s < 0 ? "X: START   O: BACK" : "X: LOAD   O: BACK", 2.f, 255, 0);
    if (ask != ASK_NO || busyT > 0 || doneT > 0) {
        rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(0, 0, 0), 190); rect2D(0, 134, SCREEN_W, 276, rgb(8, 8, 12), 225); rect2D(0, 132, SCREEN_W, 2, rgb(240, 240, 244), 120); rect2D(0, 410, SCREEN_W, 2, rgb(240, 240, 244), 120); auto mid = [&](float y, const char *l, float sz) { words(480 - chatWidth(l, sz) / 2, y, l, sz, 255); };
        if (ask == ASK_OVER) { snprintf(b, sizeof b, "Write over slot %d?", s); mid(200, b, 3.4f); mid(246, "What's in there now will be gone.", 2.4f); } else if (ask == ASK_NEW) { mid(200, "Start again from nothing?", 3.4f); mid(246, "Your own saves are safe. The autosave will be written over.", 2.4f); }
        if (ask != ASK_NO) hud::drawPrompt(480, 330, "X: YES   O: NO", 3.f, 255, 1);
        else if (busyT > 0) { mid(204, "Saving...", 3.4f); mid(250, "Don't turn it off. We know you're thinking about it.", 2.3f); rect2D(280, 318, 400, 12, rgb(70, 70, 84)); rect2D(282, 320, 396 * hud::easeOut(busyT / 1.15f), 8, hud::ORANGE); }
        else if (failed) { mid(204, "That didn't save.", 3.4f); mid(250, "Is the memory card full?", 2.4f); hud::drawPrompt(480, 330, "O: BACK", 2.6f, 255, 1); }
        else { mid(222, "Saved.", 3.8f); hud::drawPrompt(480, 330, "X: OK", 2.6f, 255, 1); }
    }
    end2D();
}
}
