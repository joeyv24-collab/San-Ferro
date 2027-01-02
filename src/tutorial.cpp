// First night in San Ferro: a card in the corner that teaches one thing at a time, by doing it. Steps tick off whenever you do
// them, in any order. Hold SELECT to skip the lot. Saved with the game, so it only happens once.
#include "game.h"
#include "act.h"
#include "hud.h"
#include "audio.h"
#include <stdio.h>
#include <string.h>

namespace tutorial {
struct Step { const char *title, *key, *l1, *l2; };
static const Step S[] = {
    {"STRETCH YOUR LEGS", "X", "USE IT WHILE YOU RUN", "TO SPRINT"},
    {"STAY LOW", "O", "A TAP ROLLS. HOLD IT TO", "GET DOWN AND SNEAK"},
    {"TOOL UP", "SQUARE", "HOLD IT FOR YOUR GUNS.", "A TAP RELOADS"},
    {"BORROW A CAR", "TRIANGLE", "STAND BY ANY CAR AND", "PRESS IT"},
    {"GET SIDEWAYS", "X", "GAS, STEER, THEN TAP", "THIS TO DRIFT"},
    {"CALL YOUR SISTER", "D-PAD RIGHT", "OPEN THE CREW WHEEL", "AND PICK HANG OUT"},
    {"LET HER DRIVE", "D-PAD RIGHT", "IN A CAR TOGETHER? CREW", "WHEEL, THEN YOU DRIVE"},
    {"PICK A PLACE", "START", "OPEN THE MAP AND SET A", "WAYPOINT WITH X"}};
enum { N = 8 };
unsigned mask = 0;                 // steps done; all ones = finished
static float showT = 0, doneT = 0, skipT = 0, driftT = 0, inT = 0; static int shown = -1, doneStep = -1;
bool finished() { return (mask & 0xffu) == 0xffu; }
bool cardUp() { return !finished() && (mask & 0x0f) != 0x0f; }   // still on the very basics
static int current() { for (int i = 0; i < N; i++) if (!((mask >> i) & 1)) return i; return -1; }
static void did(int i) {
    if ((mask >> i) & 1) return; mask |= 1u << i; plat_log("tutorial: %s", S[i].title);
    if (i == shown) { doneT = 1.3f; doneStep = i; audio::ui(1); }
    if (finished()) { money += 500; showPopup("YOU KNOW THE ROPES: +$500. THE CITY'S YOURS"); }
}
void update(const Input &in, float dt) {
    if (finished() && doneT <= 0) return;
    showT += dt; if (doneT > 0) doneT -= dt;
    if (!playing()) return;
    if (guide::on()) return;   // one teacher at a time
    if (in.held & B_SELECT) { skipT += dt; if (skipT > 1.f) { mask = 0xff; doneT = 0; shown = -1; showPopup("TUTORIAL SKIPPED - CONTROLS ARE IN THE PDA"); return; } } else skipT = 0;
    if (P.car < 0 && P.speed > 8.6f) did(0);
    if (P.rollT > 0 || P.crouch) did(1);
    if (wheels::used & 1) did(2);
    if (P.car >= 0 && !P.passenger) did(3);
    if (P.car >= 0 && !P.passenger) { Car &c = cars[P.car]; if ((in.held & B_CROSS) && c.skid > 0.55f && c.vx * c.vx + c.vz * c.vz > 60) driftT += dt; if (driftT > 0.35f) did(4); }
    for (int i = 0; i < econ::CREW; i++) if (crew::partner(i)) did(5);
    if (P.passenger) did(6);
    if (ui::waypoint) did(7);
    int c = doneT > 0 ? doneStep : current(); if (c != shown) { shown = c; inT = 0; } inT += dt;
}
static float kwOf(const char *k) { return textWidth(k, 1.6f) + 12; }
void draw() {
    if (pit::on()) return;
    if (shown < 0 || (finished() && doneT <= 0) || showT < 1.5f || !playing() || rob::active() || guide::on()) return;
    Step s = S[shown]; static const uint32_t JOB[N] = {B_CROSS, B_CIRCLE, B_SQUARE, B_TRIANGLE, B_CROSS, 0, 0, 0}; if (JOB[shown]) s.key = controls::label(JOB[shown], shown == 4);
    bool ok = (mask >> shown) & 1; float k = clampf(inT / 0.25f, 0, 1); k = 1 - (1 - k) * (1 - k);
    float x = 22 - 330 * (1 - k), y = 118, w = 286, h = kwOf(s.key) < 60 ? 80 : 102; RGB col = ok ? rgb(96, 224, 128) : rgb(255, 206, 64);
    hud::cardAt(y + h); hud::panel2D(x, y, w, h, 8, rgb(43, 35, 31), 232); hud::slant2D(x + 6, y, w + 2, 22, 2, col, 255);
    text2D(x + 16, y + 5, s.title, 1.9f, rgb(29, 23, 21), 255, 0.1f, false);
    int n = 0; for (int i = 0; i < N; i++) n += (mask >> i) & 1; char b[16]; snprintf(b, sizeof b, "%d/%d", n, (int)N); text2D(x + w - textWidth(b, 1.7f) - 4, y + 6, b, 1.7f, rgb(29, 23, 21), 255, 0, false);
    if (ok) { hud::comicText(x + w / 2 - textWidth("NICE", 4) / 2, y + 40, "NICE", 4.f, col, 255, 0.15f, false); return; }
    float kw = textWidth(s.key, 1.6f) + 12; rect2D(x + 14, y + 31, kw, 20, rgb(240, 220, 188)); text2D(x + 21, y + 36, s.key, 1.6f, rgb(29, 23, 21), 255, 0, false);
    if (kw < 60) { text2D(x + 24 + kw, y + 32, s.l1, 1.6f, rgb(255, 255, 255)); text2D(x + 24 + kw, y + 47, s.l2, 1.6f, rgb(255, 255, 255)); }
    else { text2D(x + 14, y + 56, s.l1, 1.6f, rgb(255, 255, 255)); text2D(x + 14, y + 71, s.l2, 1.6f, rgb(255, 255, 255)); }
    const char *t = "HOLD SELECT: SKIP"; text2D(x + w - textWidth(t, 1.1f) - 4, y + h - 11, t, 1.1f, rgb(178, 163, 139), 255, 0, false);
    if (skipT > 0) rect2D(x + 2, y + h - 2, (w - 4) * clampf(skipT, 0, 1), 3, col);
}
}
