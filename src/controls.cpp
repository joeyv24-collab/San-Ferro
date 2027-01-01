// Buttons the player can move around. The game always asks for a job ("the sprint button"); this file decides which real
// button does that job, separately on foot and at the wheel. Menus always use the real buttons.
#include "spot.h"
#include "act.h"
#include "hud.h"
#include "audio.h"

extern bool wayArrows;   // main.cpp: the arrows on the ground
namespace controls {
static const uint32_t BIT[6] = {B_CROSS, B_CIRCLE, B_SQUARE, B_TRIANGLE, B_L, B_R};
static const int GLYPH[6] = {hud::BG_CROSS, hud::BG_CIRC, hud::BG_SQ, hud::BG_TRI, hud::BG_L, hud::BG_R};
static const char *BNAME[6] = {"X", "CIRCLE", "SQUARE", "TRIANGLE", "L", "R"};
static const char *JOB[2][6] = {{"SPRINT", "ROLL / HOLD: CROUCH", "RELOAD / HOLD: WEAPONS", "USE / STEAL A CAR", "LOCK ON / SHOUT / WHISTLE", "SHOOT / PUNCH"}, {"HANDBRAKE", "NITRO", "RELOAD / HOLD: WEAPONS", "GET OUT", "BRAKE / REVERSE", "GAS"}};
static uint8_t map_[2][6] = {{0, 1, 2, 3, 4, 5}, {0, 1, 2, 3, 4, 5}};   // job -> real button
static bool toggleSprint = false, running = false; static float idle = 0;
static int col = 0, row = 0; static bool waiting = false; static float blink = 0;

static int ctx() { return P.car >= 0 && !P.passenger ? 1 : 0; }
uint32_t phys(uint32_t job) { for (int i = 0; i < 6; i++) if (BIT[i] == job) return BIT[map_[ctx()][i]]; return job; }
const char *label(uint32_t job, bool driving) { for (int i = 0; i < 6; i++) if (BIT[i] == job) return BNAME[map_[driving][i]]; return ""; }
bool sprintToggles() { return toggleSprint; }
void apply(Input &in, float dt) {
    const uint8_t *m = map_[ctx()]; uint32_t all = 0, h = 0, p = 0; for (uint32_t b : BIT) all |= b;
    for (int i = 0; i < 6; i++) { if (in.held & BIT[m[i]]) h |= BIT[i]; if (in.pressed & BIT[m[i]]) p |= BIT[i]; }
    in.held = (in.held & ~all) | h; in.pressed = (in.pressed & ~all) | p;
    if (!toggleSprint || ctx()) { running = false; return; }
    // tap to run: stays on until you tap again, stop for a moment, or run out of puff
    if (in.pressed & B_CROSS) running = !running;
    idle = in.lx * in.lx + in.ly * in.ly < 0.1f ? idle + dt : 0; if (idle > 0.35f || act::stam() <= 0.01f) running = false;
    if (running) in.held |= B_CROSS; else in.held &= ~B_CROSS;
}
void glyphs(bool game) { for (int i = 0; i < 9; i++) hud::glyphMap[i] = i; if (game) for (int i = 0; i < 6; i++) hud::glyphMap[GLYPH[i]] = GLYPH[map_[ctx()][i]]; }
static void reset() { for (auto &m : map_) for (int i = 0; i < 6; i++) m[i] = i; toggleSprint = false; wayArrows = false; }

// the CONTROLS page of the PDA. true = it used the press
bool menu(const Input &in) {
    blink += 1 / 30.f; uint32_t p = in.pressed;
    if (waiting) {
        if (p & (B_START | B_SELECT)) { waiting = false; return true; }
        for (int b = 0; b < 6; b++) if (p & BIT[b]) {
            uint8_t *m = map_[col]; for (int i = 0; i < 6; i++) if (m[i] == b) m[i] = m[row];   // whoever had it takes the old one: nothing is ever left without a button
            m[row] = b; waiting = false; return true;
        }
        return true;
    }
    if (p & B_UP) row = (row + 9) % 10; if (p & B_DOWN) row = (row + 1) % 10; if (p & (B_LEFT | B_RIGHT)) col ^= 1;
    if (row == 7 && (p & B_CROSS)) { audio::setVolume(col, audio::volume(col) + 1); audio::ui(1); return true; }
    if (p & B_CROSS) { if (row < 6) { waiting = true; blink = 0; } else if (row == 6 && !col) toggleSprint = !toggleSprint; else if (row == 8 && !col) wayArrows = !wayArrows; else if (row == 9 && !col) spot::tips = !spot::tips; else if (row == 8) spot::chats = !spot::chats; else if (row == 6) { const bool was = saves::vitas(); saves::useVitas(!was); if (saves::vitas() == was) showPopup("NO SUCH THING HERE"); } else { reset(); showPopup("CONTROLS RESET"); } return true; }
    return (p & (B_UP | B_DOWN | B_LEFT | B_RIGHT)) != 0;
}
void leave() { waiting = false; }
void drawPage() {
    const RGB HI = hud::ORANGE, DIM = rgb(178, 163, 139), INK = rgb(236, 216, 184);
    for (int c = 0; c < 2; c++) {
        float x = c ? 496 : 44, w = 420; hud::frame2D(c ? 486 : 34, 84, 440, 294, 255); text2D(x + 44, 97, c ? "DRIVING" : "ON FOOT", 2.0f, HI, 255, 0, false);
        for (int i = 0; i < 10; i++) {
            float y = 120 + i * 25.4f; bool sel = c == col && i == row; RGB t = sel ? rgb(255, 255, 255) : INK;
            if (sel) { hud::slant2D(x, y - 4, w, 29, 7, hud::INK, 255); hud::slant2D(x + 2, y - 2, w - 4, 25, 7, rgb(196, 74, 24), 255); }
            if (i < 6) {
                text2D(x + 16, y + 3, JOB[c][i], 2.1f, t, 255, 0, false);
                if (sel && waiting) { if (fmodf(blink, 0.6f) < 0.4f) { const char *s = "PRESS A BUTTON"; text2D(x + w - 16 - textWidth(s, 1.9f), y + 4, s, 1.9f, rgb(255, 220, 90), 255, 0, false); } }
                else { int k = map_[c][i], g = GLYPH[k]; float gw = hud::buttonGlyph(0, 0, g, 2.4f, 255, false); hud::buttonGlyph(x + w - 46 - gw / 2, y + 11, g, 2.4f, 255); }
            } else if (i == 7) { text2D(x + 16, y + 3, c ? "RADIO VOLUME" : "SOUND VOLUME", 2.1f, t, 255, 0, false); const int v = audio::volume(c); for (int k = 0; k < 10; k++) rect2D(x + w - 162 + k * 14, y + 17 - k * 1.1f, 10, 5 + k * 1.1f, k < v ? sel ? rgb(255, 220, 90) : hud::ORANGE : rgb(78, 66, 58), 255); if (!v) text2D(x + w - 202, y + 4, "OFF", 1.8f, t, 255, 0, false);   // X turns it up, and past ten it comes back round to nothing
            } else if (i == 8 && !c) { text2D(x + 16, y + 3, "ARROWS ON THE GROUND", 2.1f, t, 255, 0, false); const char *s = wayArrows ? "ON" : "OFF"; text2D(x + w - 20 - textWidth(s, 2.f), y + 4, s, 2.f, sel ? rgb(255, 220, 90) : rgb(120, 230, 140), 255, 0, false);
            } else if ((i == 9 && !c) || (i == 8 && c)) { text2D(x + 16, y + 3, c ? "THE GIRLS CHAT ON THE WAY" : "THE GIRLS POINT THINGS OUT", 2.1f, t, 255, 0, false); const char *s = (c ? spot::chats : spot::tips) ? "ON" : "OFF"; text2D(x + w - 20 - textWidth(s, 2.f), y + 4, s, 2.f, sel ? rgb(255, 220, 90) : rgb(120, 230, 140), 255, 0, false);
            } else if (i == 6 && c) { text2D(x + 16, y + 3, "SAVE MENU", 2.1f, t, 255, 0, false); const char *s = saves::vitas() ? "THE VITA'S" : "BUILT IN"; text2D(x + w - 20 - textWidth(s, 2.f), y + 4, s, 2.f, sel ? rgb(255, 220, 90) : rgb(120, 230, 140), 255, 0, false);
            } else if (c == 0) { text2D(x + 16, y + 3, "SPRINT STYLE", 2.1f, t, 255, 0, false); const char *s = toggleSprint ? "TAP TO RUN" : "HOLD TO RUN"; text2D(x + w - 20 - textWidth(s, 2.f), y + 4, s, 2.f, sel ? rgb(255, 220, 90) : rgb(120, 230, 140), 255, 0, false); }
            else text2D(x + 16, y + 3, "RESET EVERYTHING", 2.1f, t, 255, 0, false);
        }
    }
    // the ones that stay put
    hud::frame2D(34, 392, 892, 88, 255); static const struct { const char *k, *t; bool girls; } FIX[] = {{"SQUARE TWICE", "SWORD, OR GUN", false}, {"R STICK", "AIM", false}, {"SELECT", "WORK, IN A WORK VAN", false}, {"D-PAD LEFT", "BEHIND YOU. HOLD: LOOK", false}, {"D-PAD UP", "HOLD: MASK", false}, {"D-PAD DOWN", "RADIO. HOLD: DROP A BAG", false}, {"D-PAD RIGHT", "THE GIRLS", true}, {"RIGHT TWICE", "THE OBVIOUS ORDER", true}, {"L + RIGHT", "SEND THEM", true}};
    for (int i = 0; i < 9; i++) { const float x = 58 + (i % 3) * 288, y = 406 + (i / 3) * 22, kw = textWidth(FIX[i].k, 1.25f) + 14; rect2D(x, y - 2, kw, 16, FIX[i].girls ? hud::ORANGE : rgb(235, 216, 184), 255); text2D(x + 7, y + 1.5f, FIX[i].k, 1.25f, rgb(29, 23, 21), 255, 0, false); const float s = std::min(1.55f, (282 - kw) / textWidth(FIX[i].t, 1)); text2D(x + kw + 8, y + 1, FIX[i].t, s, INK, 255, 0, false); }
    hud::drawPrompt(936, 514, waiting ? "START: NEVER MIND" : row == 7 ? "X: LOUDER" : row == 9 && col ? "X: PUT THEM ALL BACK" : row >= 6 ? "X: SWITCH" : "X: MOVE IT TO ANOTHER BUTTON", 1.8f, 255, 2, DIM, false);
}
void save(ByteW &w) { w.put(map_); w.put((uint8_t)toggleSprint); w.put((uint8_t)audio::volume(0)); w.put((uint8_t)audio::volume(1)); w.put((uint8_t)(wayArrows ? 2 : 0)); }
void load(ByteR &r) {
    uint8_t m[2][6]; for (auto &a : m) for (auto &b : a) b = r.get<uint8_t>(); uint8_t t = r.get<uint8_t>(); if (!r.ok) return;
    for (auto &a : m) { unsigned seen = 0; for (int b : a) seen |= b < 6 ? 1u << b : 0; if (seen != 63) return; }   // a damaged save never costs you a button
    memcpy(map_, m, sizeof m); toggleSprint = t != 0; const uint8_t a = r.get<uint8_t>(), b = r.get<uint8_t>(); if (r.ok) { audio::setVolume(0, std::min<int>(a, 10)); audio::setVolume(1, std::min<int>(b, 10)); } const uint8_t c = r.get<uint8_t>(); wayArrows = r.ok && c == 2;   // 1 is from when they were on for everybody, asked or not
}
bool debug(const char *s) { if (strcmp(s, "ctl")) return false; printf("CTL foot %d%d%d%d%d%d car %d%d%d%d%d%d toggle %d waiting %d row %d col %d sp %.1f\n", map_[0][0], map_[0][1], map_[0][2], map_[0][3], map_[0][4], map_[0][5], map_[1][0], map_[1][1], map_[1][2], map_[1][3], map_[1][4], map_[1][5], toggleSprint, waiting, row, col, P.speed); fflush(stdout); return true; }
}
