// Val's stage. She keeps her balance with the stick, the four buttons are four things to do on a pole, and the front row all want something
// different. Different moves in a row are worth more and more; a bow puts what's on the floor in her pocket; falling off gives it to Richie's
// broom. It's a stage act: the spotlight's behind her, the costumes are terrible, and they stay on.
// How it all looks is stageart.inc.
#include "stage.h"
#include "hud.h"
#include "audio.h"
#include "platform.h"
#include "mapicons.h"
#include "town.h"
#include "radio.h"

namespace stage {
using act::dist; using act::rnd;
enum { SPIN, CLIMB, HANG, FLOORW, LISTEN, NMOVE }; enum { DOING_NOTHING = -1, BOW = 10, FALL = 11 };
static const char *const MOVE[NMOVE] = {"SPIN", "CLIMB", "HANG", "FLOOR", "LISTEN"}; static const int GL_[NMOVE] = {hud::BG_CROSS, hud::BG_TRI, hud::BG_SQ, hud::BG_CIRC, hud::BG_L};
static const float LEN[NMOVE] = {1.25f, 1.1f, 1.45f, 1.3f, 1.6f}; static const int PAYS[NMOVE] = {6, 5, 9, 6, 4}; static const float SONG = 60;
struct Combo { int a, b, c; const char *name; int cash; };
static const Combo COMBOS[] = {{CLIMB, HANG, SPIN, "THE SECOND MORTGAGE", 30}, {SPIN, FLOORW, CLIMB, "THE BOUNCED CHECK", 22}, {HANG, SPIN, FLOORW, "THE SOFT LANDING", 26}, {CLIMB, SPIN, HANG, "THE AUDIT", 34}, {HANG, LISTEN, FLOORW, "THE CUSTODY HEARING", 40}, {FLOORW, CLIMB, SPIN, "THE WET FLOOR SIGN", 24}}; static const int NCOMBO = sizeof COMBOS / sizeof COMBOS[0];
struct Act { const char *name, *line; int need; };
static const Act ACTS[] = {{"THE USUAL", "BLACK DRESS, BROKEN HEEL", 0}, {"THE ASTRONAUT", "ONE SMALL STEP. NO REFUNDS", 350}, {"THE TAX INSPECTOR", "SHE'LL NEED TO SEE SOME RECEIPTS", 600}, {"THE LOBSTER", "NOBODY ASKED. EVERYBODY STAYED", 900}}; static const int NACT = sizeof ACTS / sizeof ACTS[0];
struct Reg { const char *name; float x; const char *got[3]; const char *bored; };
static const Reg REG[] = {
    {"BARRY", 30, {"\"THAT'S HOW MY WIFE LEFT.\"", "\"I CAN SEE MY CAR FROM HERE.\"", "\"BEAUTIFUL. LIKE A CEILING FAN.\""}, "BARRY'S ASLEEP AGAIN"},
    {"THE COLONEL", 76, {"\"PERMISSION TO WEEP.\"", "\"WE HAD ONE OF THOSE IN THE NAVY.\"", "\"SHE'D HAVE MADE A FINE CANNON.\""}, "THE COLONEL HAS RETREATED"},
    {"MRS. PELL", 120, {"\"MY HIP DID THAT ONCE.\"", "\"LOVELY. I'M NEXT.\"", "\"I'VE GOT THAT POLE AT HOME.\""}, "MRS. PELL'S GOT HER KNITTING OUT"},
    {"THE TWO PHILS", 166, {"\"PHIL! PHIL, LOOK!\"", "\"I'M LOOKING, PHIL.\"", "\"WE SHOULD OPEN A SHOP.\""}, "THE PHILS ARE SPLITTING A CHECK"},
    {"GARY", 210, {"\"SHE LISTENS, YOU KNOW?\"", "\"SO ANYWAY, THE JUDGE SAYS...\"", "\"I'M IN A REALLY GOOD PLACE. THIS ISN'T IT.\""}, "GARY'S CALLED HIS SISTER"}}; static const int NREG = 5;

static bool on = false; static int need_ = 0, res = 0, best_ = 0, costume = 0, lastDay = -1, seenC = 0; enum { PICK, PLAY, OVER }; static int phase = PICK;
static float T = 0, phT = 0, left = 0, bal = 0, vel = 0, gust = 0, gustT = 0, moveT = 0, mult = 1, multT = 0, h = 0, sayT = 0, shoutT = 0, coinT = 0, crowd = 0, hold = 0; static int move = DOING_NOTHING, last3[3] = {-1, -1, -1}, floor_ = 0, kept = 0, rows = 0, falls = 0, bows = 0, tricks = 0; static bool paid = false, thin = false; static char say_[72] = "", shout_[40] = "", plus_[24] = ""; static float plusT = 0; static bool prac = false;
struct Want { int move = -1; float t = 0, full = 1, glad = 0, wait = 0; }; static Want want[NREG];
struct Bill { float x, y, vx, vy, r; bool down; }; static std::vector<Bill> bills;
bool active() { return on; } int best() { return best_; } int result() { const int r = res; res = 0; return r; }

// ---------------------------------------------------------------- her, in sticks. x: out from the pole, y: up from the boards, in drawn pixels
enum { HEAD, NECK, HIP, EL, HL, ER, HR, KL, FL, KR, FR, NJ }; struct Pose { float p[NJ][2]; }; static Pose cur; static float tail[5][2], tv[5][2];
static void mix(Pose &o, const Pose &a, const Pose &b, float k) { for (int i = 0; i < NJ; i++) for (int j = 0; j < 2; j++) o.p[i][j] = a.p[i][j] + (b.p[i][j] - a.p[i][j]) * k; }
static const Pose IDLE = {{{9, 55}, {10, 46}, {12, 28}, {20, 39}, {16, 30}, {5, 40}, {0, 46}, {9, 15}, {7, 1}, {17, 15}, {20, 1}}}, IDLE2 = {{{8, 54}, {9.5f, 46}, {10, 28}, {19, 38}, {14, 30}, {5, 40}, {0, 45}, {8, 15}, {8, 1}, {16, 16}, {19, 1}}};
static const Pose BOWP = {{{-13, 27}, {-4, 33}, {12, 30}, {-2, 24}, {-9, 14}, {8, 42}, {22, 47}, {10, 15}, {8, 1}, {17, 15}, {20, 1}}}, SPLAT = {{{34, 5}, {27, 5}, {12, 4}, {30, 9}, {38, 13}, {22, 3}, {25, 1}, {2, 9}, {-8, 13}, {4, 3}, {-6, 1}}};
static const Pose LIST = {{{5, 52}, {9, 45}, {13, 28}, {2, 44}, {4, 50}, {4, 38}, {0, 34}, {10, 15}, {9, 1}, {19, 16}, {15, 1}}};
static void target(Pose &o) {
    const float k = move >= 0 && move < NMOVE ? clampf(moveT / LEN[move], 0, 1) : 0; o = IDLE;
    if (phase != PLAY) { mix(o, IDLE, IDLE2, 0.5f + 0.5f * sinf(T * 2.2f)); return; }
    if (move == BOW) { mix(o, IDLE, BOWP, sinf(clampf(moveT / 1.0f, 0, 1) * PI)); return; }
    if (move == FALL) { if (moveT < 0.35f) { o = IDLE; for (auto &q : o.p) { q[1] += h * (1 - moveT / 0.35f); q[0] += sinf(moveT * 60 + q[1]) * 4; } } else { o = SPLAT; for (int i = 0; i < NJ; i++) o.p[i][1] += moveT < 0.6f ? 2 * fabsf(sinf(moveT * 20)) : 0; if (moveT > 1.4f) mix(o, SPLAT, IDLE, clampf((moveT - 1.4f) / 0.5f, 0, 1)); } return; }
    if (move == SPIN) {   // round and round: how far out she is goes with where she's got to
        const float a = k * 4 * PI, c = cosf(a), y = h + 3 * sinf(a * 0.5f); const float P0[NJ][2] = {{7, 53}, {10, 45}, {19, 30}, {5, 47}, {0, 53}, {5, 38}, {0, 36}, {27, 24}, {37, 19}, {24, 18}, {30, 8}};
        for (int i = 0; i < NJ; i++) { o.p[i][0] = P0[i][0] * c; o.p[i][1] = P0[i][1] + y; } return; }
    if (move == CLIMB) { const float s = sinf(moveT * 17), y = h; const float P0[NJ][2] = {{5, 47}, {5, 39}, {6, 22}, {6, 46 + 3 * s}, {0, 53 + 4 * s}, {6, 38 - 3 * s}, {0, 44 - 4 * s}, {13, 20 - 2 * s}, {1, 12 - 2 * s}, {-5, 15 + 2 * s}, {1, 7 + 2 * s}}; memcpy(o.p, P0, sizeof P0); for (auto &q : o.p) q[1] += y; return; }
    if (move == HANG) { const float s = sinf(moveT * 3.6f), y = h; const float P0[NJ][2] = {{10 + 2 * s, -11}, {8 + s, -3}, {4, 14}, {17 + 2 * s, -11}, {20 + 4 * s, -21}, {0 + 2 * s, -13}, {-3 + 4 * s, -22}, {-3, 25}, {9, 27}, {12, 27}, {1, 33}}; memcpy(o.p, P0, sizeof P0); for (auto &q : o.p) q[1] += y; return; }
    if (move == FLOORW) { const float s = sinf(moveT * 7), c = cosf(moveT * 7); const float P0[NJ][2] = {{31, 22}, {27, 15}, {13, 5}, {33, 8}, {36, 1}, {24, 7}, {22, 1}, {4, 12 + 5 * s}, {-9, 18 + 9 * s}, {4, 12 + 5 * c}, {-9, 17 + 9 * c}}; memcpy(o.p, P0, sizeof P0); return; }
    if (move == LISTEN) { o = LIST; o.p[HEAD][0] += 1.2f * sinf(moveT * 5); o.p[HEAD][1] += 1.0f * sinf(moveT * 10); return; }
    mix(o, IDLE, IDLE2, 0.5f + 0.5f * sinf(T * 5)); for (auto &q : o.p) q[1] += h; if (h > 4) { static const Pose HOLD = {{{7, 51}, {8, 43}, {9, 26}, {7, 50}, {0, 56}, {5, 38}, {0, 41}, {15, 20}, {4, 13}, {-3, 17}, {2, 8}}}; o = HOLD; for (auto &q : o.p) q[1] += h - 6 + 0.8f * sinf(T * 5); }
}
static void moveHer(float dt) {
    Pose t; target(t); const float k = 1 - expf(-dt * (move == FALL ? 22 : 15)); mix(cur, cur, t, k); const float hx = cur.p[HEAD][0], hy = cur.p[HEAD][1]; { const float ux = hx - cur.p[NECK][0], uy = hy - cur.p[NECK][1], l = std::max(1.f, sqrtf(ux * ux + uy * uy)); tail[0][0] = hx + ux / l * 4 + uy / l * 3; tail[0][1] = hy + uy / l * 4 - ux / l * 3; } const float seg[4] = {6, 7, 7, 7};
    for (int i = 1; i < 5; i++) { tv[i][1] -= 230 * dt; if (i == 1) { tv[i][0] += 420 * dt; tv[i][1] += 330 * dt; } tv[i][0] -= tv[i][0] * 3 * dt; tv[i][1] -= tv[i][1] * 3 * dt; float x = tail[i][0] + tv[i][0] * dt, y = tail[i][1] + tv[i][1] * dt; float dx = x - tail[i - 1][0], dy = y - tail[i - 1][1], l = std::max(0.01f, sqrtf(dx * dx + dy * dy)); const float s = seg[i - 1] / l; x = tail[i - 1][0] + dx * s; y = std::max(1.f, tail[i - 1][1] + dy * s); if (dt > 0) { tv[i][0] = clampf((x - tail[i][0]) / dt, -220, 220); tv[i][1] = clampf((y - tail[i][1]) / dt, -220, 220); } tail[i][0] = x; tail[i][1] = y; }
}

// ---------------------------------------------------------------- the night
static void say(const char *s) { snprintf(say_, sizeof say_, "%s", s); sayT = 2.3f; } static void shout(const char *s) { snprintf(shout_, sizeof shout_, "%s", s); shoutT = 1.5f; }
static void throwCash(int n, int from) { for (int i = 0; i < std::min(n / 7 + 1, 9) && bills.size() < 90; i++) { const float x0 = from >= 0 ? REG[from].x + 6 : 20 + rnd() * 200; bills.push_back({x0, 118, (120 - x0 + (rnd() - 0.5f) * 90) * 0.95f, -95 - rnd() * 45, rnd() * 6, false}); } }
static void tip(int n, int from) { n = std::max(1, n); floor_ += n; throwCash(n, from); snprintf(plus_, sizeof plus_, "+$%d", n); plusT = 1; if (coinT <= 0) { audio::pickup(); coinT = 0.16f; } }
bool spot(float &x, float &z) { for (auto &s : town::sites()) if (s.kind == town::PINKPELICAN) { x = s.x - 7.5f; z = s.z + s.hd + 1.4f; return true; } return false; }
static void begin() { phase = PLAY; phT = 0; left = SONG; bal = vel = gust = 0; gustT = 1.5f; move = DOING_NOTHING; mult = 1; h = 0; floor_ = kept = falls = bows = tricks = seenC = 0; last3[0] = last3[1] = last3[2] = -1; bills.clear(); for (auto &w : want) w = {-1, 0, 1, 0, 1.2f + rnd() * 5}; crowd = 0.35f; say("KEEP HER UP WITH THE LEFT STICK"); sayT = 3.6f; audio::arena(0); }
void open(int need) { on = true; need_ = need; phase = PICK; T = phT = 0; res = 0; hold = 0; move = DOING_NOTHING; h = 0; bal = 0; cur = IDLE; for (int i = 0; i < 5; i++) { tail[i][0] = 8; tail[i][1] = 58 - i * 6; tv[i][0] = tv[i][1] = 0; } if (ACTS[costume].need > best_ || need) costume = 0; thin = !need && lastDay == day; P.speed = 0; audio::club(1); plat_log("val's on"); }
static void shut() { on = false; audio::club(0); audio::ui(2); }
static int cut(int k) { if (story::noFees()) return 0; return kept * (k == 0 ? 20 : k == 1 ? 15 : 10) / 100; }   // house fee, pole fee, air fee
static int hers() { return kept - cut(0) - cut(1) - cut(2); }
static void curtain() {   // the song's over
    phase = OVER; phT = 0; if (move != FALL) { kept += floor_; floor_ = 0; } left = 0; const bool made = kept >= need_; best_ = std::max(best_, kept); lastDay = day; if (need_) { res = made ? 1 : 2; } else { ledger::tag(ledger::JOBS); wallet::earn(hers()); } if (made) audio::win(kept > 600 ? 1 : 0); audio::arena(made ? 0 : 1);
}
static void start(int m) {
    move = m; moveT = 0; paid = false; tricks++; const float k = (0.55f + 0.10f * mult) * (rnd() < 0.5f ? -1 : 1); if (m == LISTEN) vel *= 0.3f; else if (m == FLOORW) vel += k * 0.5f; else vel += k; audio::ui(m == CLIMB ? 5 : 0);
}
static void finishMove() {   // it's gone down well, or it hasn't
    paid = true; const int m = move; const bool same = last3[2] == m; last3[0] = last3[1]; last3[1] = last3[2]; last3[2] = m; if (same) { mult = std::max(1.f, mult - 1); say("THEY'VE SEEN THAT ONE"); audio::ui(4); } else mult = std::min(5.f, mult + 0.5f); multT = 0.4f;
    int n = (int)(PAYS[m] * mult * (same ? 0.4f : 1) * (0.7f + 0.6f * crowd) * (thin ? 0.5f : 1)); int from = (int)(rnd() * 4.99f);
    for (int i = 0; i < NREG; i++) if (want[i].move == m) { n += (int)((9 + 5 * mult) * (thin ? 0.5f : 1)); from = i; want[i] = {-1, 0, 1, 1.4f, 3 + rnd() * 4}; say(REG[i].got[(int)(rnd() * 2.99f)]); crowd = std::min(1.f, crowd + 0.10f); audio::arena(0); break; }
    for (int i = 0; i < NCOMBO; i++) if (COMBOS[i].a == last3[0] && COMBOS[i].b == last3[1] && COMBOS[i].c == last3[2]) { n += (int)(COMBOS[i].cash * (seenC >> i & 1 ? 0.5f : 1) * (thin ? 0.5f : 1)); shout(COMBOS[i].name); seenC |= 1 << i; crowd = std::min(1.f, crowd + 0.15f); audio::win(0); break; }
    tip(n, from); crowd = std::min(1.f, crowd + (same ? -0.05f : 0.03f));
}
static void fall() { move = FALL; moveT = 0; falls++; mult = 1; crowd = std::max(0.1f, crowd - 0.3f); if (floor_ > 0) { char b[64]; snprintf(b, sizeof b, "RICHIE'S GOT A BROOM. THAT'S $%d", floor_); say(b); } else say("\"SHE'S FINE! KEEP DRINKING!\""); sayT = 2.6f; floor_ = 0; for (auto &b : bills) { b.down = false; b.vx = -160 - rnd() * 60; b.vy = -8; } audio::arena(1); audio::bodyFall(P.x, P.z); bal = vel = 0; }
static void play(const Input &in, float dt) {
    left -= dt; for (float *q : {&sayT, &shoutT, &multT, &plusT, &coinT}) if (*q > 0) *q -= dt; crowd = std::max(0.15f, crowd - dt * 0.008f); moveT += dt; const uint32_t p = in.pressed;
    for (int i = 0; i < NREG; i++) { Want &w = want[i]; if (w.glad > 0) w.glad -= dt; if (w.move >= 0) { if ((w.t -= dt) <= 0) { w = {-1, 0, 1, 0, 3 + rnd() * 5}; say(REG[i].bored); crowd = std::max(0.15f, crowd - 0.05f); } } else if ((w.wait -= dt) <= 0) { int n = 0; for (auto &o : want) n += o.move >= 0; if (n >= 3 || left < 6) w.wait = 1.5f; else { w.move = i == 4 && rnd() < 0.7f ? LISTEN : (int)(rnd() * 4.99f); w.t = w.full = 10 + rnd() * 4; } } }
    for (size_t i = 0; i < bills.size();) { Bill &b = bills[i]; if (!b.down) { b.x += b.vx * dt; b.y += b.vy * dt; b.vy += 230 * dt; b.r += dt * 7; if (move != FALL && b.vy > 0 && b.y > 94 + (int)(b.x * 7) % 12) { b.down = true; b.vx = b.vy = 0; } } if (b.x < -20 || b.x > 260 || b.y > 140) { bills[i] = bills.back(); bills.pop_back(); } else i++; }
    if (move == FALL) { if (moveT > 1.9f) { move = DOING_NOTHING; h = 0; } if (left <= 0) curtain(); return; }
    if (move == BOW) { bal *= 1 - 5 * dt; vel = 0; h = std::max(0.f, h - dt * 60); if (!paid && moveT > 0.45f) { paid = true; bows++; kept += floor_; if (floor_ > 0) { snprintf(plus_, sizeof plus_, "$%d KEPT", floor_); plusT = 1.2f; } floor_ = 0; bills.clear(); mult = 1; last3[0] = last3[1] = last3[2] = -1; audio::arena(0); audio::pickup(); } if (moveT > 1.0f) move = DOING_NOTHING; if (left <= 0) curtain(); return; }
    // balance: she's a broom on a finger, and the finger's yours
    if ((gustT -= dt) <= 0) { gustT = 0.8f + rnd() * 1.4f; gust = (rnd() - 0.5f) * (1.1f + 0.25f * mult); } const float easy = move == LISTEN ? 0.35f : move == FLOORW ? 0.6f : 1, hard = 1 + 0.25f * (1 - left / SONG); vel += ((bal * 1.5f + gust) * easy * hard + in.lx * 4.6f) * dt; vel *= 1 - 0.9f * dt; bal += vel * dt; if (fabsf(bal) > 1) { fall(); return; }
    const bool can = move < 0 || moveT > LEN[move] * 0.72f; static int next_ = -1; static float nextT = 0; int w = p & B_CROSS ? SPIN : p & B_TRIANGLE ? CLIMB : p & B_SQUARE ? HANG : p & B_CIRCLE ? FLOORW : p & B_L ? LISTEN : p & B_R ? BOW : -1; if (w >= 0) { next_ = w; nextT = 0.45f; } if (nextT > 0) nextT -= dt; else next_ = -1;
    if (can && next_ >= 0) { if (move >= 0 && !paid) finishMove(); const int n = next_; next_ = -1; if (n == BOW) { move = BOW; moveT = 0; paid = false; audio::ui(1); } else start(n); } else if (move >= 0 && !paid && moveT > LEN[move] * 0.72f) finishMove(); if (move >= 0 && move < NMOVE && moveT > LEN[move]) move = DOING_NOTHING;
    const float to = move == CLIMB ? 25 : move == HANG ? std::max(h, 30.f) : move == SPIN ? std::max(0.f, h - 0.5f) : move == FLOORW || move == LISTEN ? 0 : h, v = move == CLIMB ? 42 : move == SPIN ? 16 : 70; h += clampf(to - h, -v * dt, v * dt); if (move == SPIN && h > 0) h = std::max(0.f, h - 14 * dt);
    if (left <= 0) curtain();
}
static int bot = 0;   // the test that plays it: 1 well, 2 badly
static void robot(Input &in) {
    in = Input(); if (phase != PLAY) { if (phT > (phase == OVER ? 2.4f : 0.3f)) in.pressed = B_CROSS; return; } in.lx = bot == 2 ? 0 : clampf(-(bal * 3.2f + vel * 1.5f), -1, 1); static float w8 = 0; if ((w8 -= 1 / 30.f) > 0 || move >= BOW) return; w8 = bot == 2 ? 0.9f : 0.62f; if (move >= 0 && moveT < LEN[move] * 0.5f) return;
    static const uint32_t K[NMOVE] = {B_CROSS, B_TRIANGLE, B_SQUARE, B_CIRCLE, B_L}; int m = -1; for (auto &w : want) if (w.move >= 0 && w.move != last3[2]) m = w.move; if (bot == 2) m = SPIN; else if (m < 0) m = (last3[2] + 1 + (int)(rnd() * 3.9f)) % NMOVE; in.pressed = floor_ > (left < 12 ? 40 : 170) && bot == 1 ? B_R : K[m];
}
void updateModal(const Input &in_, float dt) {
    Input in = in_; if (bot) robot(in); T += dt; phT += dt; const uint32_t p = in.pressed;
    if (phase == PICK) { if (!need_) { int d = p & B_LEFT ? NACT - 1 : p & B_RIGHT ? 1 : 0; if (d) { do costume = (costume + d) % NACT; while (ACTS[costume].need > best_); audio::ui(0); } } if (p & (B_CROSS | B_TRIANGLE)) { audio::ui(1); begin(); } else if (!need_ && (p & B_CIRCLE)) { shut(); return; } }
    else if (phase == PLAY) { if (in.pressed & B_START) { hold = 1; } if (hold > 0 && (hold -= dt) <= 0) hold = 0; play(in, dt); }
    else { for (float *q : {&sayT, &shoutT, &plusT}) if (*q > 0) *q -= dt; move = DOING_NOTHING; h = 0; bal = 0; if (phT > 1.2f && (p & (B_CROSS | B_CIRCLE | B_START))) { shut(); return; } }
    moveHer(dt);
}

// ---------------------------------------------------------------- the picture
#include "stageart.inc"
static void bubble(int i) {
    const Want &w = want[i]; if (w.move < 0) return; const float x = (REG[i].x + 9) * 4, y = 436 + 3 * sinf(T * 4 + i), k = hud::easeBack((w.full - w.t) / 0.3f), W_ = textWidth(MOVE[w.move], 2.1f) + 50; const bool late = w.t < 3 && fmodf(w.t, 0.4f) < 0.2f; const RGB c = late ? rgb(255, 196, 170) : rgb(255, 246, 226);
    hud::quad2D(x - 7, y + 14, x + 7, y + 14, x + 1, y + 27, x + 1, y + 27, hud::INK, 255); hud::slant2D(x - W_ / 2 * k - 3, y - 18, W_ * k + 6, 35, 5, hud::INK, 255); hud::slant2D(x - W_ / 2 * k, y - 15, W_ * k, 29, 4, c, 255); if (k < 0.9f) return; hud::buttonGlyph(x - W_ / 2 + 8, y - 1, GL_[w.move], 2.2f, 255); text2D(x - W_ / 2 + 37, y - 7, MOVE[w.move], 2.1f, hud::INK, 255, 0, false); rect2D(x - W_ / 2 + 6, y + 10, (W_ - 12) * clampf(w.t / w.full, 0, 1), 3, late ? rgb(220, 40, 30) : hud::ORANGE);
}
static void money(float x, float y, const char *a, int v, RGB c, float s) { char b[24]; snprintf(b, sizeof b, "$%d", v); const float w = std::max(textWidth(b, s), textWidth(a, 1.5f)) + 30; hud::panel2D(x, y, w, 58, 8, rgb(35, 29, 25), 230); text2D(x + 14, y + 7, a, 1.5f, rgb(220, 200, 176), 255, 0, false); text2D(x + 14, y + 23, b, s, c, 255, 0.08f); }
static void legend() {
    static const char *N[6] = {"SPIN", "CLIMB", "HANG", "FLOOR", "LISTEN", "BOW: KEEP IT"}; static const int G[6] = {hud::BG_CROSS, hud::BG_TRI, hud::BG_SQ, hud::BG_CIRC, hud::BG_L, hud::BG_R}; const float x = 772, y = 132; hud::panel2D(x, y, 176, 6 * 27 + 14, 8, rgb(35, 29, 25), 205);
    for (int i = 0; i < 6; i++) { const bool now = i < NMOVE ? move == i : move == BOW, stale = i < NMOVE && last3[2] == i && !now; if (now) hud::slant2D(x + 4, y + 7 + i * 27, 168, 25, 5, hud::ORANGE, 255); hud::buttonGlyph(x + 13, y + 20 + i * 27, G[i], 2.2f, stale ? 120 : 255); text2D(x + 44, y + 13 + i * 27, N[i], 2.0f, stale ? rgb(130, 116, 104) : i == 5 && floor_ > 0 ? rgb(130, 236, 130) : rgb(255, 255, 255), 255, 0, false); }
}
void draw() {
    begin2D(); room(); refl_ = true; her(); refl_ = false; { const float w = 30 + (h > 2 ? 0 : 10), hx = 480 + cur.p[HIP][0] * 4; oval(hx, 386, w * 1.7f, 9, rgb(24, 6, 16), rgb(24, 6, 16), (uint8_t)(190 * clampf(1 - h / 60, 0.2f, 1)), 0, 20); gflush(); }
    for (auto &b : bills) if (b.down || b.y < 96) note(b); gflush(); her();
    if (phase == PLAY && move == SPIN && sinf(clampf(moveT / LEN[SPIN], 0, 1) * 4 * PI) > 0) { pole_(true); gflush(); }   // round the back
    if (phase == PLAY && move == FALL && moveT > 0.4f && moveT < 1.7f) for (int i = 0; i < 4; i++) { const float a = T * 6 + i * PI / 2; text2D(480 + 130 + cosf(a) * 34, 340 + sinf(a) * 10, "*", 3.f, rgb(255, 226, 90), 255, 0, false); }
    glitter(); lip(); for (auto &b : bills) if (!b.down && b.y >= 96) note(b); gflush(); row_(); char b[80];
    if (phase == PLAY) {
        for (int i = 0; i < NREG; i++) bubble(i); if (need_) { hud::panel2D(330, 14, 300, 40, 8, rgb(35, 29, 25), 230); hud::slant2D(330, 14, 8, 40, 8, hud::ORANGE, 255); snprintf(b, sizeof b, "VAL NEEDS $%d", need_); text2D(480 - textWidth(b, 2.4f) / 2, 24, b, 2.4f, kept + floor_ >= need_ ? rgb(130, 236, 130) : rgb(255, 255, 255), 255, 0.08f); }
        money(24, 18, "ON THE FLOOR", floor_, rgb(255, 214, 90), 3.4f); money(24, 88, "IN HER BOOT", kept, rgb(130, 236, 130), 3.0f); hud::clock2D(904, 62, 34, left, SONG, rgb(255, 98, 36)); if (mult > 1) { snprintf(b, sizeof b, mult == (int)mult ? "X%.0f" : "X%.1f", mult); const float s = 5.f + (multT > 0 ? 6 * multT : 0) + 0.35f * mult; hud::comicText(34, 158, b, s, mult >= 4 ? rgb(255, 98, 36) : rgb(255, 214, 90), 255, 0.15f); } legend();
        { const float w = 260, x = 480 - w / 2, y = 398; hud::slant2D(x - 4, y - 4, w + 8, 18, 0, hud::INK, 235); for (int i = 0; i < 3; i++) { static const float A[4] = {0, 0.18f, 0.82f, 1}; rect2D(x + w * A[i], y, w * (A[i + 1] - A[i]), 10, i == 1 ? rgb(70, 160, 90) : rgb(200, 50, 40)); } rect2D(480 - 1, y, 2, 10, rgb(255, 255, 255)); const float q = 480 + bal * w / 2; hud::quad2D(q - 9, y - 9, q + 9, y - 9, q, y + 5, q, y + 5, hud::INK, 255); hud::quad2D(q - 6, y - 7, q + 6, y - 7, q, y + 2, q, y + 2, fabsf(bal) > 0.62f ? rgb(255, 90, 60) : rgb(255, 255, 255), 255); }
        if (plusT > 0) text2D(540, 250 - 40 * (1 - plusT), plus_, 3.2f, rgb(150, 246, 140), (uint8_t)(255 * clampf(plusT * 2, 0, 1)), 0.1f); if (shoutT > 0) { const float s = 4.6f * hud::easeBack((1.5f - shoutT) / 0.25f); hud::comicText(480 - textWidth(shout_, s) / 2, 92, shout_, s, rgb(255, 214, 70), (uint8_t)(255 * clampf(shoutT * 3, 0, 1)), 0.18f); }
    }
    if (sayT > 0 && phase == PLAY && shoutT <= 0) { const float w = textWidth(say_, 2.1f); const float cx = std::max(w / 2 + 24, std::min(262.f, 414 - w / 2)); hud::slant2D(cx - w / 2 - 16, 242, w + 32, 30, 6, hud::INK, 225); text2D(cx - w / 2, 250, say_, 2.1f, rgb(255, 246, 226), 255, 0, false); }
    if (phase == PICK) {
        hud::panel2D(26, 26, 400, 128, 10, rgb(35, 29, 25), 236); const char *t = need_ ? "AMATEUR NIGHT" : ACTS[costume].name; hud::comicText(228 - textWidth(t, 4.2f) / 2, 42, t, 4.2f, rgb(255, 214, 70), 255, 0.15f); if (need_) snprintf(b, sizeof b, "SHE NEEDS $%d BEFORE THE SONG RUNS OUT", need_); else snprintf(b, sizeof b, "%s", ACTS[costume].line); text2D(228 - textWidth(b, 1.7f) / 2, 90, b, 1.7f, rgb(255, 255, 255), 255, 0, false); int nx = 0; for (int i = 1; i < NACT; i++) if (!nx && ACTS[i].need > best_) nx = i;
        if (need_) snprintf(b, sizeof b, "BOW BEFORE YOU FALL, OR IT'S RICHIE'S"); else if (nx) snprintf(b, sizeof b, "BEST NIGHT $%d. $%d GETS HER A NEW COSTUME", best_, ACTS[nx].need); else snprintf(b, sizeof b, "BEST NIGHT $%d", best_); text2D(228 - textWidth(b, 1.45f) / 2, 118, b, 1.45f, rgb(214, 196, 166), 255, 0, false); if (thin) { const char *s = "SECOND SET TONIGHT: HALF OF THEM HAVE GONE HOME"; text2D(228 - textWidth(s, 1.45f) / 2, 135, s, 1.45f, rgb(255, 170, 120), 255, 0, false); } legend(); hud::slant2D(210, 486, 540, 40, 8, hud::INK, 235); hud::drawPrompt(480, 498, need_ ? "X: SHE'S ON" : "X: SHE'S ON   LEFT/RIGHT: COSTUME   O: LEAVE", 2.2f, 255, 1);
    }
    if (phase == OVER) {
        const float k = hud::easeOut(clampf(phT / 0.35f, 0, 1)); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(18, 13, 14), (uint8_t)(150 * k)); const bool made = kept >= need_; const char *t = need_ ? made ? "SHE DID IT" : "NOT ENOUGH" : kept >= 900 ? "THEY STOOD UP" : kept >= 600 ? "ENCORE" : kept >= 300 ? "NOT BAD" : kept > 0 ? "SOMEBODY CLAPPED" : "THE BROOM WON"; hud::panel2D(280, 70 - (1 - k) * 40, 400, 330, 10, rgb(43, 35, 31), 245); hud::comicText(480 - textWidth(t, 5.4f) / 2, 86 - (1 - k) * 40, t, 5.4f, made ? rgb(255, 214, 70) : rgb(255, 100, 80), 255, 0.18f);
        static const char *N[5] = {"IN HER BOOT", "HOUSE FEE", "POLE FEE", "AIR FEE", "WHAT VAL KEEPS"}; const int V[5] = {kept, -cut(0), -cut(1), -cut(2), hers()}; for (int i = 0; i < 5; i++) { if (phT < 0.5f + i * 0.28f) break; const float y = 150 + i * 36 + (i == 4 ? 10 : 0); if (i == 4) rect2D(306, y - 8, 348, 2, rgb(120, 96, 66)); text2D(306, y + 4, N[i], 2.4f, i == 4 ? rgb(255, 255, 255) : rgb(224, 206, 178), 255, 0, false); snprintf(b, sizeof b, V[i] < 0 ? "-$%d" : "$%d", abs(V[i])); text2D(654 - textWidth(b, 2.8f), y, b, 2.8f, i == 0 || i == 4 ? rgb(130, 236, 130) : rgb(255, 120, 100), 255, 0, false); }
        if (phT > 1.9f) { snprintf(b, sizeof b, "%d MOVE%s, %d FALL%s, ONE POLE", tricks, tricks == 1 ? "" : "S", falls, falls == 1 ? "" : "S"); text2D(480 - textWidth(b, 1.7f) / 2, 372, b, 1.7f, rgb(214, 196, 166), 255, 0, false); hud::drawPrompt(480, 424, "X: DONE", 2.4f, 255, 1); }
    }
    end2D();
}

// ---------------------------------------------------------------- the side door
bool tri() { float x, z; if (on || !playing() || story::active() || P.car >= 0 || police::stars() > 0 || !spot(x, z) || !act::near(x, z, 2.6f)) return false; if (!story::open(story::U_STAGE)) { showPopup("VAL'S NOT ON YET. SEE HER ABOUT AMATEUR NIGHT"); return true; } audio::ui(1); open(0); return true; }
const char *prompt() { float x, z; return !on && playing() && !story::active() && P.car < 0 && police::stars() == 0 && spot(x, z) && act::near(x, z, 2.6f) ? "TRIANGLE: VAL'S ON STAGE" : 0; }
void drawWorld(float t) { float x, z; if (!spot(x, z) || !act::visible(x, z) || !story::open(story::U_STAGE)) return; act::ring(x, z, 2.2f * (0.92f + 0.08f * sinf(t * 4)), rgb(255, 98, 160)); act::column(x, z, 1.1f, 9, rgb(255, 98, 160), 90); }
void blips(BlipFn f) { float x, z; if (spot(x, z) && story::open(story::U_STAGE)) { act::blipName = "VAL'S STAGE"; f(x, z, mk(MK_FUN), mi(MI_STAGE)); } }
void save(ByteW &w) { w.put((int32_t)best_); w.put((uint8_t)costume); w.put((int32_t)lastDay); } void load(ByteR &r) { best_ = r.get<int32_t>(); costume = r.get<uint8_t>() % NACT; lastDay = r.get<int32_t>(); if (!r.ok) reset(); } void reset() { best_ = 0; costume = 0; lastDay = -1; if (on) shut(); }
bool debug(const char *s) {
    int a; if (sscanf(s, "stagebest %d", &a) == 1) { best_ = a; return true; } if (sscanf(s, "stagesuit %d", &a) == 1) { costume = a % NACT; return true; } if (!strcmp(s, "stagego")) { float x, z; if (spot(x, z)) debugTeleport(x, z); return true; } if (sscanf(s, "stagebot %d", &a) == 1) { bot = a; return true; } if (sscanf(s, "stageopen %d", &a) == 1) { open(a); return true; } if (!strcmp(s, "stagefall")) { fall(); return true; } if (sscanf(s, "stageleft %d", &a) == 1) { left = a; return true; } if (sscanf(s, "stagecash %d", &a) == 1) { kept = a; return true; }
    if (!strcmp(s, "stagestat")) { printf("STAGE on %d phase %d left %.1f floor %d kept %d mult %.1f bal %.2f move %d falls %d tricks %d best %d day %d res %d\n", on, phase, left, floor_, kept, mult, bal, move, falls, tricks, best_, lastDay, res); fflush(stdout); return true; } return false;
}
}
