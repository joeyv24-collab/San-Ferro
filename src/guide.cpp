// HOW TO: the last page of the phone. Every racket in town, a step at a time, and you learn it by doing it: SHOW ME puts a pin on the nearest place,
// a card in the corner says what to press next, and an arrow hangs over whatever (or whoever) it means. The first time you wander into something
// new the card turns up by itself. Each lesson pays once. Steps tick off when the thing actually happens; do one early and the ones before it count too.
#include "act.h"
#include "hud.h"
#include "audio.h"
#include "mapicons.h"
#include "world.h"
#include <string.h>
#include <algorithm>
bool toScreen(V3 p, float &sx, float &sy);   // main.cpp

namespace guide {
uint32_t done = 0, offered = 0;
static float fdt = 0; static rob::Look L; static int soldStart = 0, whoStart = 0, cleanStart = 0, crackStart = 0, have0 = 0; static bool sold_ = false, bought_ = false, home_ = false, met_ = false, farm_ = false, van_ = false;
enum { B_NONE = -1, BT = hud::BG_TRI, BO = hud::BG_CIRC, BX = hud::BG_CROSS, BQ = hud::BG_SQ, BL = hud::BG_L, BR = hud::BG_R, BSEL = hud::BG_SELECT, BPAD = hud::BG_DPAD, BLS = 20, BRS = 21, BDOT = 22 };
struct Step { int key; const char *t; bool (*ok)(); bool only; int arrow; };   // only: doesn't count until it's this one's turn
struct Lesson { const char *name, *line; int icon; RGB c; Step s[7]; };
static bool gunIn() { return L.inside && L.armed; } static bool robbing() { return L.robbing; } static bool inCar() { return P.car >= 0 && !P.passenger; }
static int homemade() { return econ::have(econ::G_WEED) + econ::have(econ::G_CRYSTAL); }
static bool ownFront() { char a[40], b[40]; RGB c; for (int i = 0; i < farm::count(); i++) if (farm::line(i, a, sizeof a, b, sizeof b, c) && farm::mine(i)) return true; return false; }
static bool workCar() { if (!inCar()) return false; const int t = cars[P.car].type; return t == CAR_CABBIE || t == CAR_AMBULANCE || t == CAR_ENGINE || t == CAR_CRUISER; }
static bool onBike() { return inCar() && isBike(cars[P.car].type); }
static bool outside() { return !L.inside; }
static bool swung = false, caught = false, out_ = false; static float fed = 0;   // what this slide has had in it so far
static void slides(const Input &in, float dt) {
    if (!inCar()) { swung = caught = out_ = false; fed = 0; return; } const Car &c = cars[P.car]; const bool x = (in.held & B_CROSS) != 0; static bool on = false; static float opp = 0;
    if (c.drift > 0) { if (!on) { swung = caught = out_ = false; fed = opp = 0; } if (c.slip > 0.26f && x) swung = true; const bool away = !x && in.lx * c.side < -0.3f; opp = away ? opp + dt : 0; if (opp > 0.18f) caught = true; if (away && c.tap > 0 && c.slip > 0.16f) fed += dt; }
    else if (on) out_ = fed > 0.7f && carSpeed(c) > 6 && (in.held & B_R); on = c.drift > 0;
}
static const Lesson LS[] = {
    {"HOLD UP A STORE", "THE CLASSIC. START WITH A 25/8.", MI_BASKET, rgb(255, 128, 48), {
        {BQ, "HOLD IT, PICK A GUN, AND WALK INTO THE STORE", gunIn, false, rob::PT_DOOR},
        {BRS, "POINT IT AT THE CLERK. THAT'S HOW YOU SAY HELLO", robbing, false, rob::PT_CLERK},
        {BL, "KEEP IT ON THEM WHILE THE TILL FILLS. L SHOUTS, AND THEY HURRY UP", [] { return L.robbing && (L.till == 1 || L.till == 2 || L.till == 3); }, true, rob::PT_CLERK},
        {BT, "GRAB THE CASH OFF THE COUNTER", [] { return L.till == 2; }, true, rob::PT_TILL},
        {BLS, "GET OUT BEFORE THE CLOCK UP TOP HITS ZERO", outside, true, B_NONE},
        {BLS, "TAKE IT HOME. A SAFEHOUSE TURNS DIRTY CASH INTO MONEY, AND IT'S THE ONLY PLACE YOU CAN SAVE", [] { return home_; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"TAKE A HOSTAGE", "NO COP SHOOTS WHILE YOU'RE HOLDING ONE.", MI_ALERT, rgb(255, 214, 60), {
        {BRS, "START A HOLD-UP: GUN OUT, AIM AT THE CLERK", robbing, false, rob::PT_CLERK},
        {BQ, "WALK RIGHT UP TO SOMEBODY WITH THEIR HANDS UP, OR ON THE FLOOR, AND TAP IT", [] { return L.hostage; }, false, rob::PT_HOSTAGE},
        {BLS, "WALK THEM OUT THE DOOR. COPS HOLD THEIR FIRE AND CAN'T ARREST YOU", [] { return L.hostage && !L.inside; }, false, rob::PT_DOOR},
        {BT, "NOW GET IN A CAR AND GO. THEY RUN FOR IT. OR TAP SQUARE TO LET THEM GO", [] { return !L.hostage; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"IN THE BACK DOOR", "SAME MONEY, NO SHOUTING, NO STARS.", MI_KEY, rgb(120, 200, 255), {
        {BT, "GO ROUND THE BACK. THERE'S A STAFF DOOR IN THE ALLEY", [] { return L.picking || L.backOpen; }, false, rob::PT_BACK},
        {BR, "R SNAPS THE PINS UP. THE MOMENT IT GOES GREEN, HIT L TO TURN IT", [] { return L.backOpen; }, false, B_NONE},
        {BT, "STAY LOW. HOLD IT AT THE ALARM BOX", [] { return L.alarmOff; }, false, rob::PT_ALARM},
        {BT, "HOLD IT AT THE DESK. THAT'S THE CAMERA TAPES GONE", [] { return L.tapes; }, false, rob::PT_DESK},
        {BT, "CREEP UP BEHIND THE CLERK: SWEET DREAMS. THEN HOLD IT AT THE TILL", [] { return L.till == 2; }, true, rob::PT_CLERK},
        {BLS, "NOW JUST WALK AWAY", [] { return L.clean > cleanStart || !L.near; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"CRACK A SAFE", "THERE'S ONE IN THE BACK OF EVERY STORE.", MI_GEM, rgb(255, 210, 60), {
        {BLS, "FIND THE SAFE. BACK CORNER OF THE STORE. A NOTE NEARBY HAS THE CODE, IF YOU SPOT IT", [] { return L.atSafe; }, false, rob::PT_SAFE},
        {BT, "START ON THE DIAL", [] { return L.cracking || L.safeOpen; }, false, rob::PT_SAFE},
        {BRS, "TURN IT SLOWLY. WHITE IS COLD, GREEN IS WARM", [] { return L.clicks > 0 || L.safeOpen; }, true, B_NONE},
        {BRS, "BRIGHT GREEN: STOP AND HOLD STILL TILL IT CLICKS. THREE CLICKS OPENS IT", [] { return L.safeOpen; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"ROB A BANK", "BRING A MASK. BRING YOUR SISTER.", MI_BANK, rgb(70, 130, 255), {
        {BPAD, "HOLD UP ON IT FOR YOUR MASK, THEN GUN OUT AND WALK IN", [] { return gunIn() && L.type == rob::BANK; }, false, rob::PT_DOOR},
        {BRS, "THE GUARDS FIRST. AIM AT THEM BEFORE THEY DRAW AND THEY GIVE UP", [] { return L.robbing && L.type == rob::BANK; }, false, rob::PT_GUARD},
        {BT, "WATCH THE TELLERS, OR ONE HITS THE ALARM. HOLD IT AT EACH OF THE THREE DRAWERS", [] { return L.drawers >= 3 && L.type == rob::BANK; }, true, rob::PT_DRAWER},
        {BDOT, "THE VAULT ONLY OPENS WHILE THE MONEY TRUCK'S OUT FRONT. THE ICON FLASHES GOLD", outside, true, B_NONE},
        {BDOT, "VAULT BILLS ARE MARKED. HOME WON'T WASH THEM: SELL THEM TO THE FENCE", [] { return !L.near; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"LOSE THE COPS", "THEY CAN'T ARREST WHAT THEY CAN'T FIND.", MI_BADGE, rgb(110, 150, 255), {
        {BDOT, "GET WANTED. YOU'LL THINK OF SOMETHING", [] { return police::stars() > 0; }, false, B_NONE},
        {BLS, "BREAK THEIR LINE OF SIGHT. TURN CORNERS, USE ALLEYS", [] { return police::stars() > 0 && police::searching(); }, true, B_NONE},
        {BDOT, "NOW STAY OUT OF THE RED RING TILL THE STARS GO. SPRAY & PRAY WORKS TOO, AND SO DOES WRECKING THEIR CARS", [] { return police::stars() == 0; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"GRAB SOMEBODY", "FOR POCKETS, FOR COVER, FOR A NAP.", MI_BAG, rgb(255, 130, 190), {
        {BO, "HOLD IT TO CROUCH", [] { return P.crouch || moves::holding(); }, false, B_NONE},
        {BT, "CREEP UP BEHIND SOMEBODY ON THE STREET", [] { return moves::holding(); }, false, B_NONE},
        {BQ, "SQUARE EMPTIES THEIR POCKETS, TRIANGLE PUTS THEM TO SLEEP, CIRCLE LETS GO. NOBODY SHOOTS WHILE YOU'VE GOT THEM", [] { return !moves::holding(); }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"BUY LOW, SELL HIGH", "SUPPLY, DEMAND, AND A MAN IN AN ALLEY.", MI_PILL, rgb(96, 224, 128), {
        {BT, "FIND A DEALER AND SAY HI", [] { return met_; }, false, B_NONE},
        {BPAD, "GREEN IS A GOOD PRICE. RIGHT BUYS, LEFT SELLS", [] { return bought_; }, false, B_NONE},
        {BDOT, "NOW SELL IT TO SOMEBODY WHO PAYS MORE. YOUR TEXTS SAY WHO'S DESPERATE", [] { return sold_; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"GROW YOUR OWN", "FARMS AND LABS. IT'S BASICALLY COOKING.", MI_LEAF, rgb(140, 220, 90), {
        {BT, "GO TO A FARM OR A LAB AND BUY THE PLACE", ownFront, false, B_NONE},
        {BT, "GO IN AND START A BATCH, OR TRIM WHAT'S THERE", [] { return farm_ && ownFront(); }, true, B_NONE},
        {BDOT, "BRING IT IN AND LOAD YOUR BAGS. IT TAKES A FEW HOURS TO GROW BACK", [] { return homemade() > 0; }, false, B_NONE},
        {BT, "ANY DEALER BUYS IT. SPREAD IT AROUND, THEY GET SICK OF IT", [] { return sold_ && homemade() < have0; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"YOUR CREW", "THEY DRIVE, THEY ROB, THEY CARRY BAGS.", MI_HOUSE, rgb(255, 98, 36), {
        {BPAD, "TAP RIGHT FOR THE CREW WHEEL, THEN HANG OUT", [] { for (int i = 0; i < econ::CREW; i++) if (crew::partner(i)) return true; return false; }, false, B_NONE},
        {BPAD, "SAME WHEEL GIVES ORDERS: FOLLOW, WAIT, ATTACK. IN A CAR: YOU DRIVE. IN A ROBBERY: GRAB LOOT", [] { return (wheels::used & 2) != 0; }, true, B_NONE},
        {BPAD, "SWITCH ON THE WHEEL MAKES YOU HER", [] { return econ::who != whoStart; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"CRACK A VAN", "GUN TRUCKS, GANG VANS, AND THE MONEY TRUCK.", MI_VAN, rgb(180, 120, 255), {
        {BT, "FIND A VAN ON THE MAP AND TAKE IT OFF THEM", [] { return heists::jacked(); }, false, B_NONE},
        {BLS, "LOSE THE COPS, THEN DRIVE IT TO THE PURPLE DROP ON THE MAP", [] { return van_; }, true, B_NONE},
        {BRS, "TRUCK: HOLD R AND FOLLOW THE SEAM. VAN: LEFT STICK UP AND DOWN, THEN PICK A PANEL", [] { return !heists::active() && !heists::jacked(); }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"HONEST WORK", "SOMEBODY HAS TO.", MI_TAXI, rgb(255, 214, 60), {
        {BT, "BORROW A CAB, AN AMBULANCE, A FIRE ENGINE OR A COP CAR", workCar, false, B_NONE},
        {BSEL, "STARTS THE JOB. TAP IT AGAIN TO QUIT", [] { return jobs::active(); }, false, B_NONE},
        {BDOT, "FOLLOW THE MARKER AND BEAT THE CLOCK. GOLD GETS YOU A PERK FOR GOOD", [] { return !jobs::active(); }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"GO SIDEWAYS", "PAYS NOTHING. LOOKS INCREDIBLE.", MI_CAR, rgb(255, 98, 36), {
        {BT, "GET IN SOMETHING LOW AND QUICK. A VAN WON'T THANK YOU FOR THIS", [] { return inCar() && canSideways(cars[P.car].type); }, false, B_NONE},
        {BX, "GET SOME SPEED UP, COME OFF THE GAS, TURN INTO A CORNER AND HOLD IT. THE BACK SWINGS OUT", [] { return swung; }, true, B_NONE},
        {BLS, "AGAIN. THE MOMENT THE BACK MOVES, LET GO OF X AND STEER THE OTHER WAY", [] { return caught; }, true, B_NONE},
        {BR, "AGAIN. STEERING THE OTHER WAY, GIVE IT SHORT PRESSES. TAP, TAP, TAP: YOU STAY SIDEWAYS", [] { return fed > 0.7f; }, true, B_NONE},
        {BR, "ONE MORE. THIS TIME LET THE STICK GO STRAIGHT AND FLOOR IT", [] { return out_; }, true, B_NONE}, {0, 0, 0, false, 0}}},
    {"TWO WHEELS", "BORROW A BIKE. BORROW SOME SKIN.", MI_CAR, rgb(110, 214, 120), {
        {BT, "GET ON ANY BIKE. THEY'RE PARKED ALL OVER, AND NOBODY LOCKS THEM", onBike, false, B_NONE},
        {BO, "GET IT ROLLING AND HOLD IT: UP ON ONE WHEEL", [] { return onBike() && cars[P.car].wheelie > 0.28f; }, true, B_NONE},
        {BDOT, "SHE TURNS TIGHTER THAN A CAR AND FITS WHERE A CAR WON'T. HIT SOMETHING HARD AND YOU COME OFF, SO GET OFF FIRST", [] { return !onBike(); }, true, B_NONE}, {0, 0, 0, false, 0}}},
};
enum { HOLDUP, HOSTAGE, BACKDOOR, SAFE, BANKJOB, COPS, GRAB, DEAL, GROW, SISTERS, VAN, WORK, SIDEWAYS, BIKES, N };
static_assert(sizeof LS / sizeof LS[0] == N && N <= 16, "lessons");
static const int ROW = 29; static int cur = -1, step = 0, sel = 0; static float inT = 0, okT = 0, skipT = 0, doneT = 0, quiet = 0; static bool byItself = false;
int count() { return N; } bool on() { return cur >= 0; }
static int steps(int i) { int n = 0; while (LS[i].s[n].t) n++; return n; }
void start(int i) { cur = i; step = 0; inT = okT = skipT = doneT = 0; byItself = false; offered |= 1u << i; whoStart = econ::who; cleanStart = rob::cleanJobs; sold_ = bought_ = home_ = met_ = farm_ = van_ = false; have0 = homemade(); swung = caught = out_ = false; fed = 0; wheels::used &= ~2; plat_log("lesson %d", i); }
static void stop() { cur = -1; quiet = 25; }
static bool place(int i, float &x, float &z) {   // the nearest somewhere to try it
    float bd = 1e18f; auto see = [&](float a, float b) { if (a < 0) return; const float d = (a - P.x) * (a - P.x) + (b - P.z) * (b - P.z); if (d < bd) { bd = d; x = a; z = b; } };
    if (i == HOLDUP || i == HOSTAGE || i == BACKDOOR || i == SAFE || i == BANKJOB) { for (int k = 0; k < rob::layoutCount(); k++) { const rob::Layout &q = rob::layout(k); if (rob::openNow(k) && (i == BANKJOB ? q.type == rob::BANK : i == BACKDOOR ? q.back && q.type == rob::MART : q.type == rob::MART)) see(q.x, q.z); } }
    else if (i == DEAL) for (auto &d : econ::dealers) see(d.x, d.z); else if (i == GROW) for (int k = 0; k < farm::count(); k++) { float a, b; if (farm::spot(k, a, b)) see(a, b); }
    else if (i == WORK) { float a, b; RGB c; const char *ch; for (int k = 0; jobs::depot(k, a, b, c, ch); k++) if (miOf(ch) == MI_TAXI || miOf(ch) == MI_CROSS) see(a, b); }
    return bd < 1e17f;
}
static void finish() { const int i = cur; const bool first = !((done >> i) & 1); done |= 1u << i; char b[72]; if (i == SIDEWAYS) showPopup("YOU CAN DRIFT. TELL NOBODY WHERE YOU LEARNED"); else if (first) { wallet::earn(250); int n = 0; for (int k = 0; k < SIDEWAYS; k++) n += (done >> k) & 1; if (n == SIDEWAYS) { wallet::earn(5000); snprintf(b, sizeof b, "THAT'S EVERY RACKET IN TOWN: +$5,250"); } else snprintf(b, sizeof b, "LEARNED: %s +$250", LS[i].name); showPopup(b); } audio::win(1); stop(); }
static void offer(int i) { if (cur >= 0 || quiet > 0 || ((offered | done) >> i) & 1) return; start(i); byItself = true; audio::popup(); }
void watch() { if (home::active()) home_ = true; if (farm::active()) farm_ = true; if (heists::active()) van_ = true; }   // screens of their own, which stop everything else
void update(const Input &in, float dt) {
    fdt = dt; rob::look(L); slides(in, dt); if (quiet > 0) quiet -= dt; { static int c0 = -1, m0 = 0; const int c = econ::carried(); if (ui::wasTrading() && c0 >= 0) { met_ = true; if (c > c0) bought_ = true; if (c < c0 || money > m0) sold_ = true; } c0 = c; m0 = money; }
    if (cur < 0) {   // new to you? Then somebody ought to say something
        if (tutorial::cardUp() || story::active()) return;   // one teacher at a time
        if (L.robbing && L.till == 0 && L.type != rob::BANK) offer((done >> HOLDUP) & 1 ? HOSTAGE : HOLDUP); if (L.robbing && L.type == rob::BANK) offer(BANKJOB); if (L.inside && L.armed && !L.robbing) offer(HOLDUP); if (L.atSafe) offer(SAFE); if (L.picking) offer(BACKDOOR);
        if (police::stars() > 0 && !L.robbing && playing()) offer(COPS); if (heists::jacked()) offer(VAN); if (econ::nearDealer(P.x, P.z, 5) >= 0) offer(DEAL); if (workCar()) offer(WORK);
        return;
    }
    if (story::active()) { stop(); return; } if (!playing()) { if (P.health <= 0) stop(); return; }
    if (in.held & B_SELECT) { skipT += dt; if (skipT > 0.9f) { showPopup("PUT AWAY. IT'S IN THE PHONE, UNDER HOW TO"); stop(); return; } } else skipT = 0;
    inT += dt; if (doneT > 0) { doneT -= dt; if (doneT <= 0) finish(); return; } if (okT > 0) { okT -= dt; return; }
    const int n = steps(cur); int to = step; for (int k = step; k < n; k++) if ((k == step || !LS[cur].s[k].only) && inT > 0.4f && LS[cur].s[k].ok()) to = k + 1;
    if (to != step) { step = to; home_ = farm_ = van_ = false; audio::ui(1); inT = 0; if (step >= n) { doneT = 1.3f; step = n; } else okT = 0.55f; }
}
// ---------------------------------------------------------------- words, broken to fit
static int wrap(const char *s, float sz, float w, char out[][64], int max) { int n = 0, len = 0; out[0][0] = 0; for (const char *p = s; *p && n < max;) { int k = 0; while (p[k] && p[k] != ' ') k++; char t[64]; snprintf(t, sizeof t, "%s%s%.*s", out[n], len ? " " : "", k, p); if (len && textWidth(t, sz) > w) { if (++n >= max) return max; len = 0; out[n][0] = 0; continue; } snprintf(out[n], 64, "%s", t); len = (int)strlen(t); p += k; while (*p == ' ') p++; } return std::min(max, n + 1); }
static void key(int k, float cx, float cy, float sz, uint8_t a) {
    if (k == BLS || k == BRS) { const float r = 5.2f * sz, o = 1.6f * sz * sinf(inT * 5); circle2D(cx, cy, r + 1.5f, hud::INK, a, 18); circle2D(cx, cy, r, rgb(74, 62, 54), a, 18); circle2D(cx + o, cy, r * 0.62f, rgb(235, 216, 184), a, 16); const char *t = k == BLS ? "L" : "R"; text2D(cx + o - textWidth(t, sz * 0.6f) / 2, cy - 2.1f * sz, t, sz * 0.6f, hud::INK, a, 0, false); return; }
    if (k == BDOT) { circle2D(cx, cy, 3.6f * sz, hud::INK, a, 16); circle2D(cx, cy, 2.6f * sz, hud::ORANGE, a, 16); return; }
    const int g = hud::glyphMap[k]; hud::buttonGlyph(cx - hud::buttonGlyph(0, 0, g, sz, a, false) / 2, cy, g, sz, a);
}
// the card itself, for whoever's teaching (missions borrow it). k of n; state 0 do this, 1 nice, 2 that's the lot
float cardLow = 0;   // how far down the card came this frame: whoever draws round the edge of the screen keeps off it
void card(const char *name, RGB c, int glyph, const char *t, int k, int n, int state, float slide, float skip, const char *foot) {
    char w[5][64]; const float sz = 1.62f, W = 304; const int nl = wrap(t, sz, W - 58, w, 5); static float h_ = 80; const float h = std::max(66.f, 40 + nl * 16.f) + (foot ? 9 : 0); h_ = lerpf(h_, h, 0.35f); const float x = 20 - 340 * (1 - hud::easeOut(slide)), y = 138; const RGB good = rgb(96, 224, 128), col = state ? good : c, ink = rgb(29, 23, 21);
    if (slide > 0.3f) cardLow = y + h_, hud::cardAt(y + h_); hud::panel2D(x, y, W, h_, 6, rgb(43, 35, 31), 236); hud::slant2D(x + 4, y, W + 2, 22, 2, col, 255); text2D(x + 12, y + 5, name, 1.85f, ink, 255, 0.1f, false); char b[24]; snprintf(b, sizeof b, "%d/%d", std::min(n, k + 1), n); text2D(x + W - textWidth(b, 1.7f) - 4, y + 6, b, 1.7f, ink, 255, 0, false);
    if (state) { const char *q = state == 2 ? "THAT'S IT" : "NICE"; hud::comicText(x + W / 2 - textWidth(q, 3.4f) / 2, y + 30, q, 3.4f, good, 255, 0.15f, false); return; }
    key(glyph, x + 27, y + 30 + nl * 8, 2.6f, 255); for (int i = 0; i < nl; i++) text2D(x + 52, y + 30 + i * 16, w[i], sz, rgb(255, 255, 255), 255, 0, false);
    if (skip > 0) rect2D(x + 2, y + h_ - 3, (W - 4) * clampf(skip, 0, 1), 3, col); else if (foot) text2D(x + W - textWidth(foot, 1.05f) - 8, y + h_ - 12, foot, 1.05f, rgb(178, 163, 139), 255, 0, false);
}
void arrow(V3 p, RGB c, float t) {   // bouncing over whoever, or whatever, it means
    float sx, sy; if (!toScreen(p, sx, sy) || sx < -40 || sy < -40 || sx > SCREEN_W + 40 || sy > SCREEN_H + 40) return; const float o = sy - 16 - 5 * fabsf(sinf(t * 5)); if ((sx < 344 && o > 116 && o < cardLow + 24) || (sx < 252 && o > 356) || (o < 62 && fabsf(sx - SCREEN_W / 2) < 270)) return;   // not over the words, the map or the goal
    VtxVec v; auto tri = [&](float r, float dy, RGB q) { v.push_back({sx - r, o - r * 1.15f + dy, 0, 0, 0, q.r, q.g, q.b, 255}); v.push_back({sx + r, o - r * 1.15f + dy, 0, 0, 0, q.r, q.g, q.b, 255}); v.push_back({sx, o + dy, 0, 0, 0, q.r, q.g, q.b, 255}); };
    tri(15, 4, hud::INK); tri(10.5f, 0, c); drawArrays(v.data(), (int)v.size());
}
void draw() {
    if (cur < 0 || !playing() || story::active()) return; const Lesson &q = LS[cur]; const int n = steps(cur); const bool fin = doneT > 0, ok = okT > 0 && step > 0; const int k = std::min(n - 1, ok || fin ? step - 1 : step); const Step &s = q.s[k]; static int was = -1; static float slide = 0; if (was != cur) { was = cur; slide = 0; } slide = std::min(1.f, slide + fdt * 4);
    card(q.name, q.c, s.key, s.t, k, n, fin ? 2 : ok ? 1 : 0, slide, skipT / 0.9f, "HOLD SELECT: HIDE"); if (fin || ok) return;
    if (s.arrow >= 0) for (int i = 0; i < 8; i++) { V3 p; if (!rob::point(s.arrow, i, p)) break; arrow(p, q.c, inT); }
}
// ---------------------------------------------------------------- the page in the phone
bool menu(const Input &in) {   // true: off you go, shut the phone
    const uint32_t p = in.pressed; if (p & B_UP) sel = (sel + N - 1) % N; if (p & B_DOWN) sel = (sel + 1) % N; static float rep = 0; if (const int q = stickRep(in.ly, rep)) { sel = (sel + N + q) % N; audio::ui(0); }
    static bool was = false; const bool t = in.touches > 0; bool go = (p & B_CROSS) != 0; if (t && !was) { if (in.tx < 350 && in.ty > 84 && in.ty < 84 + N * ROW) { sel = (int)((in.ty - 84) / ROW); audio::ui(0); } else if (in.tx > 640 && in.ty > 440 && in.ty < 500) go = true; } was = t;
    if (!go) return false; start(sel); float x, z; if (place(sel, x, z)) { ui::waypoint = true; ui::wpX = x; ui::wpZ = z; audio::waypoint(0); } return true;
}
void drawPage() {
    inT += cur < 0 ? FRAME : 0; for (int i = 0; i < N; i++) {
        const float y = 84 + i * ROW; const bool on = i == sel, dn = (done >> i) & 1; if (on) { hud::slant2D(31, y - 2, 318, 32, 5, hud::INK, 255); hud::slant2D(33, y, 314, 28, 5, hud::ORANGE, 255); } VtxVec v; hud::bCircle(v, 52, y + 14, 12, hud::INK, 255, 18); hud::bCircle(v, 52, y + 14, 10.5f, dn ? rgb(96, 224, 128) : LS[i].c, 255, 18); drawArrays(v.data(), (int)v.size()); VtxVec m; miAdd(m, LS[i].icon, 52, y + 14, 16, miInk(dn ? rgb(96, 224, 128) : LS[i].c), 255); miDraw(m);
        text2D(74, y + 7, LS[i].name, 2.05f, on ? rgb(255, 255, 255) : rgb(235, 222, 200), 255, 0, false); if (dn) text2D(338 - textWidth("GOT IT", 1.4f), y + 9, "GOT IT", 1.4f, on ? rgb(255, 255, 255) : rgb(96, 224, 128), 255, 0, false);
    }
    const Lesson &q = LS[sel]; hud::panel2D(372, 84, 556, 400, 8, rgb(43, 35, 31), 255); hud::slant2D(376, 84, 556, 40, 4, q.c, 255); text2D(394, 93, q.name, 3.2f, rgb(29, 23, 21), 255, 0.1f, false); text2D(394, 134, q.line, 1.9f, rgb(255, 214, 160), 255, 0, false);
    float y = 160; controls::glyphs(true); for (int i = 0; q.s[i].t; i++) { char w[4][64]; const int nl = wrap(q.s[i].t, 1.75f, 470, w, 4); const float h = std::max(30.f, nl * 17.f + 10); key(q.s[i].key, 408, y + h / 2 - 3, 2.4f, 255); for (int k = 0; k < nl; k++) text2D(438, y + (h - nl * 17) / 2 + k * 17 - 1, w[k], 1.75f, rgb(255, 255, 255), 255, 0, false); y += h + 5; } controls::glyphs(false);
    hud::slant2D(686, 446, 226, 32, 6, hud::INK, 255); hud::slant2D(689, 449, 220, 26, 6, hud::ORANGE, 255); hud::drawPrompt(799, 455, "X: SHOW ME", 2.2f, 255, 1, rgb(255, 255, 255), false); if (sel != SIDEWAYS && !((done >> sel) & 1)) text2D(394, 456, "PAYS $250, ONCE", 1.7f, rgb(150, 224, 110), 255, 0, false);
}
bool debug(const char *s) {
    int a; if (sscanf(s, "lesson %d", &a) == 1) { start(std::max(0, std::min((int)N - 1, a))); return true; } if (sscanf(s, "howto %d", &a) == 1) { sel = a % N; ui::openPDA(); ui::setTab(7); return true; }
    { float dx, dz; if (sscanf(s, "guidego %f %f", &dx, &dz) == 2) { V3 p; if (cur >= 0 && LS[cur].s[step].arrow >= 0 && rob::point(LS[cur].s[step].arrow, 0, p)) { P.x = p.x + dx; P.z = p.z + dz; P.y = world::height(P.x, P.z); } return true; } }   // test harness: stand by whatever the arrow's on
    if (!strncmp(s, "tut", 3) && strlen(s) < 6) { tutorial::mask = 0xff; return true; }
    if (!strncmp(s, "guidestat", 9)) { printf("GUIDE cur %d step %d done %x offered %x\n", cur, step, done, offered); fflush(stdout); return true; } if (sscanf(s, "learnt %x", &a) == 1) { done = offered = (uint32_t)a; return true; } return false;
}
}
