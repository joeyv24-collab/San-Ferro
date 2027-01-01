// Two kinds of front. The nursery: own it and there's always a crop on the way; trim it yourself, or send one of the girls and she'll
// text when it's done. The lab: hire somebody, start a batch with a steady hand and four valves, come back tomorrow with a hammer.
// Either way it's sold round the city's dealers. Rivals sometimes try the door.
#include "act.h"
#include "mapicons.h"
#include "citymap.h"
#include "hud.h"
#include "audio.h"
#include "sets.h"
#include "errands.h"
#include "texts.h"
extern float crewDrawScale;

namespace farm {
using act::dist; using act::rnd;
enum { WEED, LAB };
enum { EMPTY, GROWING, READY };
struct Front {
    const char *name, *street; int kind; float sx, sz; int price, base;
    float x = 0, z = 0, h = 0; bool ok = false, owned = false;
    int stage = EMPTY; float t0 = 0, t1 = 0, qual = 0; int hands = 0; bool big = false, sec = false, tended = false, asked = false; int stock = 0, payDay = 0, by = -1;   // by: which of the girls is on it
};
static Front F[] = {
    {"SUNNY DAYS NURSERY", "Plants. Just plants.", WEED, 2300, 2050, 30000, 26},
    {"GREEN THUMB GARDENS", "Ask about our ferns", WEED, 3350, 2650, 55000, 38},
    {"DEEP END POOL SUPPLY", "Nobody here owns a pool", LAB, 2050, 3050, 90000, 22},
    {"SPARKLE + SONS CLEANING", "There are no sons", LAB, 3050, 850, 140000, 32},
};
static const int NF = sizeof F / sizeof F[0];
static const char *HANDS[3] = {"PROFESSOR DAVE", "STEVE (NOT A COP)", "GRANDMA RUTH"};
static const float REGROW = 720, COOK = 1440;   // game minutes
static int good(const Front &f) { return f.kind == WEED ? econ::G_WEED : econ::G_CRYSTAL; }
static const char *what(const Front &f) { return econ::GOODS[good(f)].name; }
static int supplies(const Front &f) { return f.big ? 2250 : 1500; }
static const int WAGE = 300, FEE = 1200;
static int most(const Front &f) { return f.big ? f.base * 3 / 2 : f.base; }
static const char *mon(int n) { static char o[4][16]; static int k = 0; char *b = o[k = (k + 1) & 3]; if (n >= 1000) snprintf(b, 16, "$%d,%03d", n / 1000, n % 1000); else snprintf(b, 16, "$%d", n); return b; }
static float gm() { return day * 1440.f + minutes; }
static float grown(const Front &f) { return f.stage == EMPTY ? 0 : f.stage == READY ? 1 : clampf((gm() - f.t0) / std::max(1.f, f.t1 - f.t0), 0, 1); }
static int made = 0, saved_ = 0;   // units ever made; raids seen off
static void replant(Front &f) { f.stage = GROWING; f.qual = 1; f.t0 = gm(); f.t1 = f.t0 + REGROW; f.asked = f.tended = false; f.by = -1; }

// ---------------------------------------------------------------- state of the screen
enum { M_OFF, M_ROOM, M_TRIM, M_DIAL, M_SEQ, M_CRACK, M_DONE };
static int mode = M_OFF, cur = 0, at_ = 0, job = 0;   // job: 0 starting a batch, 1 bringing it in, 2 looking after it
static float T = 0, inT = 0, mt = 0, denyT = 0; static char say_[96] = ""; static float sayT = 0;
static void say(const char *s) { snprintf(say_, sizeof say_, "%s", s); sayT = 3.2f; }
bool active() { return mode != M_OFF; }

enum { A_BUY, A_START, A_START_CREW, A_TEND, A_BRING, A_BRING_CREW, A_TAKE, A_HIRE, A_BIG, A_SEC, A_LEAVE, A_SEND };
struct Row { int act; char label[40], right[24]; bool on; };
static std::vector<Row> rows;
static void add(int a, bool on, const char *l, const char *r = "") { Row q; q.act = a; q.on = on; snprintf(q.label, sizeof q.label, "%s", l); snprintf(q.right, sizeof q.right, "%s", r); rows.push_back(q); }
static void fill() {
    Front &f = F[at_]; rows.clear(); char b[40], l[40]; int cash = wallet::total();
    if (!f.owned) { add(A_BUY, cash >= f.price, "BUY THE PLACE", mon(f.price)); add(A_LEAVE, true, "LEAVE"); return; }
    if (f.stock) { snprintf(b, sizeof b, "%d", f.stock); add(A_TAKE, true, "LOAD YOUR BAGS", b); }
    if (f.kind == WEED) {
        if (f.by >= 0) { snprintf(l, sizeof l, "%s IS ON IT", crew::name(f.by)); add(A_BRING, false, l, "WAIT FOR HER TEXT"); }
        else if (f.stage == READY) { add(A_BRING, true, "TRIM THE PLANTS", "READY"); for (int i = 0; i < econ::CREW; i++) if (i != econ::who) { snprintf(l, sizeof l, "SEND %s", crew::name(i)); bool out = errands::out(i), hurt = crew::healthOf(i) <= 0; add(A_SEND + i, !out && !hurt, l, out ? "SHE'S OUT" : hurt ? "SHE'S HURT" : "ABOUT AN HOUR"); } }
        else { int m = (int)std::max(0.f, f.t1 - gm()); snprintf(b, sizeof b, "%dH %02dM", m / 60, m % 60); add(A_BRING, false, "TRIM THE PLANTS", b); }
    } else if (f.stage == EMPTY) {
        add(A_START, cash >= supplies(f) && f.hands, "START A BATCH", !f.hands ? "HIRE SOMEONE FIRST" : mon(supplies(f))); if (f.hands) add(A_START_CREW, cash >= supplies(f), "LET THE CREW DO IT", mon(supplies(f)));
    } else if (f.stage == GROWING) { if (f.asked && !f.tended) add(A_TEND, true, "CALM IT DOWN", "NOW!"); }
    else { add(A_BRING, true, "BREAK UP THE BATCH", "READY"); if (f.hands) add(A_BRING_CREW, true, "LET THE CREW DO IT"); }
    if (f.kind == LAB && f.hands < 3) { snprintf(l, sizeof l, "HIRE %s", HANDS[f.hands]); snprintf(b, sizeof b, "%s + $%d/DAY", mon(FEE), WAGE); add(A_HIRE, cash >= FEE, l, b); }
    if (!f.big) add(A_BIG, cash >= f.price / 2, "KNOCK A WALL THROUGH", mon(f.price / 2));
    if (!f.sec) add(A_SEC, cash >= f.price / 4, "STEEL DOOR + CAMERAS", mon(f.price / 4));
    add(A_LEAVE, true, "LEAVE");
}

// ---------------------------------------------------------------- the stick games
static const int NBUD = 10; static const float SPOT[NBUD][3] = {{0.02f, 1.02f, 0.05f}, {-0.2f, 0.84f, 0.17f}, {0.21f, 0.80f, 0.18f}, {-0.07f, 0.67f, 0.27f}, {-0.29f, 0.58f, 0.18f}, {0.29f, 0.54f, 0.2f}, {0.1f, 0.45f, 0.31f}, {-0.2f, 0.37f, 0.28f}, {0.22f, 0.29f, 0.29f}, {-0.02f, 0.24f, 0.34f}};
static const V3 PLANT = {0, 1.02f, 0.72f}; static const float PSIZE = 0.98f;
static struct { int n, btn, at, order[NBUD]; float r, sp, snip, score; bool cut[NBUD]; float fly[NBUD]; int good; } tr;        // trimming
static struct { float n, v, z, prog, heat, out, boom; } dl;                                                   // the gauge
static struct { int seq[6], len, pos, round, slips; float t; bool show, stickUp; int lit; float litT, turn[4]; } sq;   // the valves
static struct { int n; float sp, score, shake, swing; float hits[4]; float p; } ck;                            // the hammer
static struct { float x, y, vx, vy, t, a; int k; } bit[24]; static int nbit = 0;                                  // leaves, splinters, sparks
static void burst(float x, float y, int k, int n) { for (int i = 0; i < n; i++) { auto &b = bit[nbit++ % 24]; float a = rnd() * 6.28f, s = 90 + rnd() * 190; b.x = x; b.y = y; b.vx = cosf(a) * s; b.vy = sinf(a) * s - 90; b.t = 0.55f + rnd() * 0.25f; b.a = rnd() * 6; b.k = k; } }
static char shout[24] = ""; static float shoutT = 0; static RGB shoutC;
static void yell(const char *s, RGB c) { snprintf(shout, sizeof shout, "%s", s); shoutT = 0.75f; shoutC = c; }
static const RGB GOLD = {255, 214, 92}, FINE = {168, 226, 130}, OUCH = {255, 96, 66};
static float score = 0; static int got = 0;
static void nextBud() { tr.at = tr.order[tr.n]; tr.n++; tr.btn = rand() % 3; tr.r = 118; tr.sp = 84 + tr.n * 7.5f; }
static void play(int m) {
    mode = m; mt = 0; shoutT = 0; score = 0; for (auto &b : bit) b.t = 0;
    if (m == M_TRIM) { memset(&tr, 0, sizeof tr); for (int i = 0; i < NBUD; i++) tr.order[i] = i; for (int i = NBUD - 1; i > 0; i--) std::swap(tr.order[i], tr.order[rand() % (i + 1)]); nextBud(); }
    if (m == M_DIAL) memset(&dl, 0, sizeof dl);
    if (m == M_SEQ) { memset(&sq, 0, sizeof sq); sq.len = 3; sq.show = true; sq.stickUp = true; sq.lit = -1; sq.t = -0.6f; for (int &i : sq.seq) i = rand() & 3; }
    if (m == M_CRACK) { memset(&ck, 0, sizeof ck); ck.sp = 1.5f; }
}
static void beginBatch(Front &f, float q) {
    f.stage = GROWING; f.qual = clampf(q, 0.1f, 1); f.t0 = gm(); f.t1 = gm() + COOK * (1 - 0.1f * f.hands); f.tended = f.asked = false; mode = M_ROOM; cur = 0; fill();
    say(q > 0.85f ? "\"That's the cleanest start I've ever seen.\"" : q > 0.5f ? "\"Not bad. I've seen worse. Today.\"" : "\"Did you do that with your feet?\"");
}
static void bringIn(Front &f, float s) {
    float k = f.kind == WEED ? 0.5f + 0.5f * s : (0.45f + 0.55f * f.qual) * (0.65f + 0.35f * s); got = std::max(3, (int)(most(f) * k + 0.5f)); score = f.kind == WEED ? s : f.qual * 0.6f + s * 0.4f;
    f.stock += got; made += got; if (f.kind == WEED) replant(f); else f.stage = EMPTY; mode = M_DONE; mt = 0; audio::pickup();
}
int crewCrop(int i) { if (i < 0 || i >= NF) return 0; Front &f = F[i]; int n = std::max(3, most(f) * 3 / 4); made += n; replant(f); return n; }   // one of the girls did it
void release(int i) { if (i >= 0 && i < NF) F[i].by = -1; }
static float cook_ = -1;
static void finish(float s) {   // a stick game's over
    if (job == 3) { cook_ = clampf(s, 0, 1); mode = M_OFF; return; }   /* not ours: somebody else's batch */
    Front &f = F[at_]; s = clampf(s, 0, 1);
    if (job == 0) beginBatch(f, s); else if (job == 1) bringIn(f, s);
    else { f.tended = true; f.qual = clampf(f.qual + 0.1f + 0.2f * s, 0, 1); mode = M_ROOM; fill(); say(s > 0.7f ? "\"Look at that. Good as new.\"" : "\"It'll live. Probably.\""); }
}
static void take(Front &f) {
    int n = 0; while (f.stock > 0 && econ::addGoods(good(f))) { f.stock--; n++; }
    char b[96]; if (!n) snprintf(b, sizeof b, "Bags full. Drop some off and come back."); else if (f.stock) snprintf(b, sizeof b, "Bags full. %d left on the shelf.", f.stock); else snprintf(b, sizeof b, "%d in your bags. Spread it round.", n);
    say(b); audio::ui(n ? 1 : 2);
}
static void settle() { for (size_t k = 0; k < rows.size() && !rows[cur].on; k++) cur = (cur + 1) % rows.size(); }   // never sit on something you can't have
static void choose() {
    Front &f = F[at_]; if (cur < 0 || cur >= (int)rows.size()) return; Row r = rows[cur]; if (!r.on) { denyT = 0.3f; audio::ui(2); return; } audio::ui(1); char b[96];
    if (r.act >= A_SEND) { f.by = r.act - A_SEND; errands::farm(f.by, at_); mode = M_OFF; return; }
    switch (r.act) {
    case A_BUY: ledger::tag(ledger::PROPERTY); if (!wallet::pay(f.price)) return; f.owned = true; f.payDay = day; if (f.kind == WEED) { f.stage = READY; f.qual = 1; } snprintf(b, sizeof b, "%s IS YOURS", f.name); showPopup(b); comic::once(f.kind == WEED ? 1 : 2); say(f.kind == WEED ? "It came with a crop. Lucky." : "Now you need somebody who knows what they're doing."); break;
    case A_START: ledger::tag(ledger::SUPPLIES); if (!wallet::pay(supplies(f))) return; job = 0; play(M_DIAL); return;
    case A_START_CREW: ledger::tag(ledger::SUPPLIES); if (!wallet::pay(supplies(f))) return; beginBatch(f, 0.4f + 0.1f * f.hands); break;
    case A_TEND: job = 2; play(M_DIAL); return;
    case A_BRING: job = 1; play(f.kind == WEED ? M_TRIM : M_CRACK); return;
    case A_BRING_CREW: bringIn(f, 0.25f + 0.1f * f.hands); return;
    case A_TAKE: take(f); break;
    case A_HIRE: ledger::tag(ledger::WAGES); if (!wallet::pay(FEE)) return; snprintf(b, sizeof b, "%s starts today.", f.hands == 0 ? "Professor Dave" : f.hands == 1 ? "Steve (not a cop)" : "Grandma Ruth"); f.hands++; if (f.hands == 1) f.payDay = day; say(b); break;
    case A_BIG: ledger::tag(ledger::PROPERTY); if (!wallet::pay(f.price / 2)) return; f.big = true; say("Half as much again from every batch."); break;
    case A_SEC: ledger::tag(ledger::PROPERTY); if (!wallet::pay(f.price / 4)) return; f.sec = true; say("Let them try that door now."); break;
    case A_LEAVE: mode = M_OFF; return;
    }
    fill(); cur = std::max(0, std::min(cur, (int)rows.size() - 1)); settle();
}
static int labAt(float x, float z) { int b = -1; float bd = 1e18f; for (int i = 0; i < NF; i++) if (F[i].ok && F[i].kind == LAB) { const float d = dist(x, z, F[i].x, F[i].z); if (d < bd) { bd = d; b = i; } } return b; }
bool labNear(float x, float z, float &ox, float &oz) { const int i = labAt(x, z); if (i < 0) return false; ox = F[i].x; oz = F[i].z; return true; }
float cooked() { return cook_; }
void cook(float x, float z) { const int i = labAt(x, z); if (i < 0) { cook_ = 1; return; } at_ = i; cook_ = -1; job = 3; cur = 0; inT = T = sayT = 0; fill(); play(M_DIAL); audio::ui(1); }
static void open(int i) { at_ = i; mode = M_ROOM; cur = 0; inT = 0; T = 0; sayT = 0; fill(); settle(); audio::ui(1); }

// where a point of the panel's little 3D scene lands on screen
static const float PX = 150, PY = 52, PW = 660, PH = 424; static const float Q[4][2] = {{172, 82}, {802, 58}, {790, 452}, {160, 470}};   // the panel's box, and its tilted corners
static M4 pView, pProj;
static void toScreen(V3 p, float &x, float &y) { M4 m = pProj * pView; float X = m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12], Y = m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13], W = m.m[3] * p.x + m.m[7] * p.y + m.m[11] * p.z + m.m[15]; x = PX + (X / W + 1) / 2 * PW; y = PY + (1 - Y / W) / 2 * PH; }
static V3 budAt(int i) { return {PLANT.x + SPOT[i][0] * PSIZE, PLANT.y + SPOT[i][1] * PSIZE, PLANT.z + SPOT[i][2] * PSIZE}; }

void updateModal(const Input &in, float dt) {
    dt = clampf(dt, 0.001f, 0.05f); T += dt; inT += dt; mt += dt; if (sayT > 0) sayT -= dt; if (denyT > 0) denyT -= dt; if (shoutT > 0) shoutT -= dt;
    for (auto &b : bit) if (b.t > 0) { b.t -= dt; b.x += b.vx * dt; b.y += b.vy * dt; b.vy += 620 * dt; b.a += 7 * dt; }
    if (mode == M_ROOM) {
        static float rep = 0; int mv = in.pressed & B_UP ? -1 : in.pressed & B_DOWN ? 1 : 0, n = (int)rows.size();
        if (fabsf(in.ly) > 0.6f) { if ((rep -= dt) <= 0) { mv = in.ly > 0 ? 1 : -1; rep = 0.2f; } } else rep = 0;
        if (mv && n) { for (int k = 0; k < n; k++) { cur = (cur + mv + n) % n; if (rows[cur].on) break; } audio::ui(0); }
        if (in.pressed & B_CROSS) choose(); else if (in.pressed & (B_CIRCLE | B_START)) { mode = M_OFF; audio::ui(2); }
        return;
    }
    if (mode == M_DONE) { if (mt > 0.7f && (in.pressed & (B_CROSS | B_CIRCLE))) { mode = M_ROOM; cur = 0; take(F[at_]); fill(); settle(); } return; }
    bool quit = (in.pressed & B_CIRCLE) != 0;   // walk off halfway: you keep what you've managed
    if (mode == M_TRIM) {
        tr.r -= tr.sp * dt; if (tr.snip > 0) tr.snip -= dt; for (float &f : tr.fly) if (f > 0 && f < 1) f = std::min(1.f, f + dt * 2.6f); int b = in.pressed & B_TRIANGLE ? 0 : in.pressed & B_SQUARE ? 1 : in.pressed & B_CROSS ? 2 : -1; bool judged = false; float sx, sy; toScreen(budAt(tr.at), sx, sy);
        if (b >= 0 && mt > 0.2f) { float off = fabsf(tr.r - 34); judged = true; tr.snip = 0.2f; if (b != tr.btn || off > 25) { yell("SNAG!", OUCH); audio::ui(2); burst(sx, sy, 0, 3); } else { bool p = off < 9.5f; tr.score += p ? 1 : 0.65f; tr.cut[tr.at] = true; tr.fly[tr.at] = 0.01f; tr.good++; yell(p ? "PERFECT!" : "SNIP!", p ? GOLD : FINE); audio::ui(p ? 1 : 0); burst(sx, sy, 0, p ? 9 : 5); } }
        else if (tr.r < 8) { judged = true; yell("TOO SLOW!", OUCH); audio::ui(2); }
        if (quit) finish(tr.score / NBUD); else if (judged) { if (tr.n >= NBUD) finish(tr.score / NBUD); else nextBud(); }
    } else if (mode == M_DIAL) {
        if (dl.boom > 0) { if ((dl.boom -= dt) <= 0) finish(0.1f); return; }
        float push = sinf(mt * 1.7f) * 0.9f + sinf(mt * 3.1f + 1) * 0.7f + sinf(mt * 0.6f) * 0.5f;
        dl.v += (in.lx * 5.2f + push * (1.f + mt * 0.06f)) * dt; dl.v *= 1 - clampf(2.2f * dt, 0, 1); dl.n += dl.v * dt; if (dl.n < -1) { dl.n = -1; dl.v = 0.2f; } if (dl.n > 1) { dl.n = 1; dl.v = -0.2f; }
        dl.z = 0.55f * sinf(mt * 0.55f); bool in_ = fabsf(dl.n - dl.z) < 0.24f; if (mt < 1) return;
        if (in_) { dl.prog += dt / 10; dl.heat = std::max(0.f, dl.heat - 0.22f * dt); } else { dl.heat += 0.27f * dt; dl.out += dt; }
        if (dl.heat >= 1) { dl.boom = 1.2f; yell("BOOM!", rgb(255, 160, 50)); audio::explosion(P.x, P.z); shakeCamera(0.5f); return; }
        if (dl.prog >= 1 || quit) { float s = clampf(dl.prog, 0, 1) - dl.out * 0.06f; if (quit || job == 2) finish(s); else { play(M_SEQ); score = s; } }
    } else if (mode == M_SEQ) {
        sq.t += dt; if (sq.litT > 0 && (sq.litT -= dt) <= 0) sq.lit = -1; for (int i = 0; i < 4; i++) sq.turn[i] += ((sq.lit == i ? 1.f : 0.f) - sq.turn[i]) * clampf(14 * dt, 0, 1);
        if (quit) { finish(score * 0.5f + sq.round / 3.f * 0.5f); return; }
        if (sq.show) { int k = (int)floorf(sq.t / 0.5f); if (k >= sq.len) { sq.show = false; sq.pos = 0; sq.lit = -1; } else if (k >= 0) { int l = sq.t - k * 0.5f < 0.34f ? sq.seq[k] : -1; if (l != sq.lit && l >= 0) audio::ui(0); sq.lit = l; } return; }
        int d = in.pressed & (B_UP | B_TRIANGLE) ? 0 : in.pressed & B_RIGHT ? 1 : in.pressed & (B_DOWN | B_CROSS) ? 2 : in.pressed & (B_LEFT | B_SQUARE) ? 3 : -1;
        float m = in.lx * in.lx + in.ly * in.ly; if (m < 0.1f) sq.stickUp = true; else if (m > 0.5f && sq.stickUp) { sq.stickUp = false; d = fabsf(in.lx) > fabsf(in.ly) ? (in.lx > 0 ? 1 : 3) : (in.ly > 0 ? 2 : 0); }
        if (d < 0) return; sq.lit = d; sq.litT = 0.2f;
        if (d != sq.seq[sq.pos]) { sq.slips++; yell("WRONG VALVE!", OUCH); audio::ui(2); shakeCamera(0.15f); sq.show = true; sq.t = -0.7f; sq.lit = -1; if (sq.slips >= 3) finish(score * 0.5f); return; }
        audio::ui(1); if (++sq.pos >= sq.len) { sq.round++; if (sq.round >= 3) { finish(score * 0.6f + 0.4f * (1 - sq.slips * 0.3f)); return; } yell("NICE.", FINE); sq.len++; for (int &i : sq.seq) i = rand() & 3; sq.show = true; sq.t = -0.8f; }
    } else if (mode == M_CRACK) {
        ck.p = 0.5f - 0.5f * cosf(mt * ck.sp * 2.2f); if (ck.shake > 0) ck.shake -= dt; ck.swing += ((ck.shake > 0.2f ? 1.f : 0.f) - ck.swing) * clampf((ck.shake > 0.2f ? 40 : 7) * dt, 0, 1);
        if (quit) { finish(ck.score / 4); return; }
        if (ck.n >= 4) { if (ck.shake <= -0.25f) finish(ck.score / 4); else ck.shake -= ck.shake <= 0 ? dt : 0; return; }
        if ((in.pressed & B_CROSS) && mt > 0.25f && ck.shake <= 0) { float s = clampf(1 - (fabsf(ck.p - 0.86f) - 0.07f) / 0.5f, 0.1f, 1), sx, sy; toScreen({-0.42f + ck.n * 0.28f, 1.02f, 0.8f}, sx, sy); burst(sx, sy, 1, 6 + (int)(s * 10)); ck.hits[ck.n++] = s; ck.score += s; ck.shake = 0.42f; ck.sp += 0.3f; shakeCamera(0.2f); audio::punch(true, P.x, P.z); yell(s > 0.95f ? "SMASH!" : s > 0.6f ? "CRACK!" : "TINK.", s > 0.95f ? GOLD : s > 0.6f ? rgb(150, 226, 236) : rgb(190, 184, 176)); }
    }
}

// ---------------------------------------------------------------- pictures
static void camera(V3 eye, V3 at, float fov, float asp) { glMatrixMode(GL_PROJECTION); pProj = m4persp(fov * PI / 180.f, asp, 0.2f, 40.f); glLoadMatrixf(pProj.m); glMatrixMode(GL_MODELVIEW); pView = m4lookat(eye, at, {0, 1, 0}); glLoadMatrixf(pView.m); }
static void person(int who, float x, float z, float h) { static Player s[econ::CREW]; Player &p = s[who]; p.x = x; p.z = z; p.y = 0; p.h = h; p.speed = 0; p.idleT = T + who * 1.7f; float k = crewDrawScale; crewDrawScale = 0.5f; drawCrewBody(p, rgb(255, 236, 208), false, 0, false, who); crewDrawScale = k; }
static void stuff(const Front &f, bool people, bool front) {   // everything in the room that depends on how things are going
    float g = grown(f); if (f.kind == WEED) {
        for (int i = 0; i < 5; i++) if (f.owned) sets::plant(-3.65f + i * 1.02f, 1.07f, -2.35f, i * 1.9f, 0.82f + 0.07f * ((i * 37) % 3), f.stage == READY ? 1 : 0.1f + g * 0.86f, sinf(T * 1.1f + i * 1.3f) * 0.022f);
        if (f.owned && front) sets::plant(PLANT.x - 0.05f, 0.9f, 0.75f, 0.5f, 0.42f, f.stage == READY ? 1 : 0.1f + g * 0.86f, sinf(T * 1.3f) * 0.02f);
        if (people && f.owned) { person(f.by >= 0 && f.stage == READY ? f.by : econ::who, -0.55f, -0.15f, 0.12f); if (f.by >= 0) person(econ::who, 1.55f, 1.7f, -2.3f); }
    } else { static const float H[3][3] = {{-0.15f, -1.45f, 2.6f}, {2.75f, -1.5f, 2.9f}, {-2.75f, -0.9f, 1.2f}}; for (int i = 0; i < f.hands; i++) sets::figure(H[i][0], H[i][1], H[i][2], 0, i, T); if (people && f.owned) person(econ::who, 0.15f, -0.2f, 0.1f); }
    if (f.stock && front) { static sets::Built box; static bool have = false; if (!have) { have = true; sets::Kit k; k.box(sets::MT_CLOTH, -0.13f, 0, -0.1f, 0.13f, 0.13f, 0.1f, rgb(214, 196, 150), 0.012f); k.box(sets::MT_PLAIN, -0.132f, 0.045f, -0.102f, 0.132f, 0.085f, 0.102f, rgb(196, 70, 40), 0); box.make(k); }
        int n = std::min(8, 1 + f.stock / 6); for (int i = 0; i < n; i++) { M4 m = m4trans(2.15f + (i % 4) * 0.3f - (i / 4) * -0.12f, (i / 4) * 0.135f, 2.25f) * m4roty(0.1f * ((i * 7) % 5 - 2)); glPushMatrix(); glMultMatrixf(m.m); box.draw(); glPopMatrix(); } }
}
static void room(const Front &f, uint8_t dim) {
    sfSync(); glClearColor(0.05f, 0.035f, 0.045f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); cull::off(); float e = hud::easeOut(inT / 0.5f);
    camera({1.5f, 3.75f + (1 - e) * 0.5f, 7.9f + (1 - e) * 1.0f}, {1.5f, 1.12f, -0.75f}, 36, (float)SCREEN_W / SCREEN_H); int s = f.kind == WEED ? sets::GROW : sets::LAB;
    sets::draw(s); stuff(f, mode == M_ROOM, mode == M_ROOM); sets::glow(s, T, f.stage == GROWING || f.asked ? 1.f : 0.3f); sets::ortho();
    if (dim) { begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(14, 8, 10), dim); end2D(); }
}
// a tilted, white-edged window with its own little scene in it (Chinatown Wars does its hot-wiring like this). Everything outside the
// tilted shape is masked at the front of the depth buffer
static void openPanel() {
    sfSync(); glViewport((int)PX, (int)(SCREEN_H - PY - PH), (int)PW, (int)PH); glClear(GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_TEXTURE_2D); glMatrixMode(GL_PROJECTION); M4 o = m4ortho(-1, 1, -1, 1, -1, 1); glLoadMatrixf(o.m); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    static VtxVec v; v.clear(); float n[4][2]; for (int i = 0; i < 4; i++) { n[i][0] = (Q[i][0] - PX) / PW * 2 - 1; n[i][1] = 1 - (Q[i][1] - PY) / PH * 2; }
    auto V = [&](float x, float y, RGB c, uint8_t a, float z) { v.push_back({x, y, z, 0, 0, c.r, c.g, c.b, a}); }; RGB k = {0, 0, 0};
    for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; float ax = n[i][0], ay = n[i][1], bx = n[j][0], by = n[j][1]; V(ax, ay, k, 0, 0.99f); V(ax * 4, ay * 4, k, 0, 0.99f); V(bx * 4, by * 4, k, 0, 0.99f); V(ax, ay, k, 0, 0.99f); V(bx * 4, by * 4, k, 0, 0.99f); V(bx, by, k, 0, 0.99f); }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); drawArrays(v.data(), (int)v.size()); v.clear(); RGB bg = {30, 24, 24}; for (int i : {0, 1, 2, 0, 2, 3}) V(n[i][0], n[i][1], bg, 255, -0.99f); drawArrays(v.data(), (int)v.size()); glDisable(GL_BLEND);
}
static void closePanel() { sfSync(); sets::ortho(); glViewport(0, 0, SCREEN_W, SCREEN_H); }
static void panelEdge() { auto E = [&](float o, RGB c) { for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; float dx = Q[j][0] - Q[i][0], dy = Q[j][1] - Q[i][1], l = sqrtf(dx * dx + dy * dy), ux = dx / l * o, uy = dy / l * o; hud::quad2D(Q[i][0] - ux + uy, Q[i][1] - uy - ux, Q[j][0] + ux + uy, Q[j][1] + uy - ux, Q[j][0], Q[j][1], Q[i][0], Q[i][1], c, 255); } }; E(13, hud::INK); E(9, rgb(255, 255, 255)); }
static void panelBack(int mt, RGB c, float s) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, sets::tex(mt)); Vtx v[6]; int k = 0; for (int i : {0, 1, 2, 0, 2, 3}) { RGB q = i < 2 ? shade(c, 1.12f) : shade(c, 0.72f); v[k++] = {Q[i][0], Q[i][1], 0, Q[i][0] * s, Q[i][1] * s, q.r, q.g, q.b, 255}; } drawArrays(v, 6); glDisable(GL_TEXTURE_2D); }   // a painted sheet across the panel
static void ring(float cx, float cy, float r0, float r1, RGB c, uint8_t al = 255, float a0 = 0, float a1 = 2 * PI) { int n = std::max(3, (int)((a1 - a0) / 0.13f)); for (int i = 0; i < n; i++) { float p = a0 + (a1 - a0) * i / n, q = a0 + (a1 - a0) * (i + 1) / n; hud::quad2D(cx + sinf(p) * r0, cy - cosf(p) * r0, cx + sinf(p) * r1, cy - cosf(p) * r1, cx + sinf(q) * r1, cy - cosf(q) * r1, cx + sinf(q) * r0, cy - cosf(q) * r0, c, al); } }
static void bar(float x, float y, float w, float k, RGB c) { hud::round2D(x - 4, y - 4, w + 8, 20, 10, hud::INK, 255); hud::round2D(x, y, w, 12, 6, rgb(66, 58, 54), 255); if (k > 0.03f) { hud::round2D(x, y, w * clampf(k, 0, 1), 12, 6, c, 255); hud::round2D(x + 3, y + 2, std::max(1.f, w * clampf(k, 0, 1) - 6), 3, 1.5f, mix(c, rgb(255, 255, 255), 0.45f), 255); } }
static void bits() { for (auto &b : bit) if (b.t > 0) { uint8_t a = (uint8_t)(255 * clampf(b.t / 0.25f, 0, 1)); float s = b.k ? 6 : 9, c = cosf(b.a) * s, d = sinf(b.a) * s; RGB k = b.k ? rgb(190, 238, 240) : rgb(128, 160, 76); hud::quad2D(b.x - c * 1.3f, b.y - d * 1.3f, b.x + d * 0.75f, b.y - c * 0.75f, b.x + c * 1.3f, b.y + d * 1.3f, b.x - d * 0.75f, b.y + c * 0.75f, hud::INK, a); hud::quad2D(b.x - c * 0.9f, b.y - d * 0.9f, b.x + d * 0.42f, b.y - c * 0.42f, b.x + c * 0.9f, b.y + d * 0.9f, b.x - d * 0.42f, b.y + c * 0.42f, k, a); } }
static void shoutDraw(float x, float y) { if (shoutT <= 0) return; float k = 1 - shoutT / 0.75f, s = 5.4f * (0.7f + 0.3f * hud::easeBack(clampf(k * 5, 0, 1))); hud::comicText(x - textWidth(shout, s) / 2, y - 24 * k, shout, s, shoutC, (uint8_t)(255 * clampf(shoutT / 0.22f, 0, 1)), 0.16f, true); }

static void trimScene(const Front &f) {
    openPanel(); camera({0.12f, 1.98f, 3.05f}, {0.02f, 1.52f, 0.7f}, 33, PW / PH); sets::draw(sets::GROW); sets::distant = true; stuff(f, false, false); sets::distant = false;
    static sets::Built pot, cutA, cutB; static bool have = false; if (!have) { have = true; sets::Kit k; k.cyl(sets::MT_PLAIN, {0, 0, 0}, 0.13f, 0.17f, 0.16f, 14, rgb(178, 90, 58), 0.012f); k.cyl(sets::MT_PLAIN, {0, 0.13f, 0}, 0.185f, 0.185f, 0.04f, 14, rgb(196, 102, 66), 0.012f); k.cyl(sets::MT_CONC, {0, 0.16f, 0}, 0.155f, 0.155f, 0.014f, 14, rgb(80, 56, 40), 0); pot.make(k);
        for (int s = 0; s < 2; s++) { sets::Kit c; float q = s ? 1.f : -1.f; c.beam(sets::MT_METAL, {0, 0, 0}, {q * 0.004f, 0.15f, 0}, 0.024f, rgb(214, 214, 208), 0.007f); c.beam(sets::MT_PLAIN, {0, 0, 0}, {-q * 0.035f, -0.07f, 0}, 0.018f, rgb(206, 66, 36), 0.006f); for (int i = 0; i < 9; i++) { float a = i * 0.698f, b = (i + 1) * 0.698f; c.beam(sets::MT_PLAIN, {-q * 0.05f + cosf(a) * 0.036f, -0.105f + sinf(a) * 0.042f, 0}, {-q * 0.05f + cosf(b) * 0.036f, -0.105f + sinf(b) * 0.042f, 0}, 0.017f, rgb(206, 66, 36), 0.006f); } (s ? cutB : cutA).make(c); } }
    auto at = [&](const sets::Built &b, M4 m) { glPushMatrix(); glMultMatrixf(m.m); b.draw(); glPopMatrix(); }; at(pot, m4trans(PLANT.x, 0.86f, PLANT.z)); sets::plant(PLANT.x, PLANT.y - 0.02f, PLANT.z, 0.35f, PSIZE * 1.02f, 0.97f, sinf(T * 1.2f) * 0.012f + (tr.snip > 0 ? sinf(tr.snip * 60) * 0.02f : 0));
    int in = 0; V3 pail = {0.35f, 0.97f, 0.6f}; for (int i = 0; i < NBUD; i++) { V3 p = budAt(i); float s = 0.062f; if (tr.cut[i]) { float k = tr.fly[i]; if (k >= 1) { float a = in * 2.4f, r = 0.04f + 0.03f * (in % 4); p = {pail.x + cosf(a) * r, pail.y + 0.02f + (in / 4) * 0.045f, pail.z + sinf(a) * r}; in++; } else { p = p * (1 - k) + pail * k; p.y += sinf(k * PI) * 0.35f; p.z += sinf(k * PI) * 0.2f; } s = 0.054f; } else if (i == tr.at) s *= 1.1f + 0.06f * sinf(T * 9); sets::bud(m4trans(p.x, p.y, p.z) * m4rotz(tr.cut[i] ? i * 1.1f : SPOT[i][0] * -1.2f) * m4rotx(0.35f) * m4scale(s)); }
    { V3 p = budAt(tr.at); float open_ = tr.snip > 0 ? 0.02f : 0.12f + 0.42f * clampf((tr.r - 34) / 84.f, 0, 1); V3 e = {0.12f, 1.98f, 3.05f}; p = p + (e - p) * 0.24f; M4 b = m4trans(p.x + 0.075f, p.y - 0.095f, p.z) * m4rotz(0.62f) * m4scale(0.78f); at(cutA, b * m4rotz(open_)); at(cutB, b * m4trans(0, 0, 0.012f) * m4rotz(-open_)); }
    sets::glow(sets::GROW, T, 1); closePanel();
}
static void crackScene(const Front &f) {
    openPanel(); camera({0.0f, 2.35f, 2.35f}, {0, 0.98f, 0.72f}, 34, PW / PH); sets::draw(sets::LAB); (void)f;
    static sets::Built tray, ham; static bool have = false; if (!have) { have = true; sets::Kit k; k.box(sets::MT_METAL, -0.66f, 0.9f, 0.42f, 0.66f, 0.945f, 1.2f, rgb(150, 150, 146), 0.014f); for (int s = -1; s <= 1; s += 2) { k.box(sets::MT_METAL, s * 0.66f - 0.02f, 0.9f, 0.42f, s * 0.66f + 0.02f, 1.02f, 1.2f, rgb(176, 176, 170), 0.012f); k.box(sets::MT_METAL, -0.66f, 0.9f, 0.81f + s * 0.39f - 0.02f, 0.66f, 1.02f, 0.81f + s * 0.39f + 0.02f, rgb(176, 176, 170), 0.012f); } tray.make(k); sets::Kit h; h.beam(sets::MT_WOOD, {0, 0, 0}, {0, 0, -0.62f}, 0.05f, rgb(196, 140, 84), 0.012f); h.box(sets::MT_METAL, -0.075f, -0.15f, -0.72f, 0.075f, 0.15f, -0.57f, rgb(120, 122, 126), 0.014f); h.box(sets::MT_METAL, -0.085f, -0.17f, -0.73f, 0.085f, -0.12f, -0.56f, rgb(150, 152, 156), 0.01f); ham.make(h); }
    tray.draw(); static MeshBuilder m, k; m.clear(); k.clear(); const int NX = 9, NZ = 5; float gx[NX + 1][NZ + 1], gz[NX + 1][NZ + 1];
    for (int j = 0; j <= NZ; j++) for (int i = 0; i <= NX; i++) { uint32_t h = act::hashi(i, j, 77); bool ex = i == 0 || i == NX, ez = j == 0 || j == NZ; gx[i][j] = -0.62f + 1.24f * i / NX + (ex ? 0 : ((h & 255) / 255.f - 0.5f) * 0.09f); gz[i][j] = 0.46f + 0.70f * j / NZ + (ez ? 0 : ((h >> 8 & 255) / 255.f - 0.5f) * 0.09f); }
    for (int j = 0; j < NZ; j++) for (int i = 0; i < NX; i++) {   // the slab: shards that only come apart near where you've hit it
        V3 c = {(gx[i][j] + gx[i + 1][j + 1]) / 2, 0, (gz[i][j] + gz[i + 1][j + 1]) / 2}, d = {0, 0, 0}; float loose = 0; uint32_t h = act::hashi(i, j, 5); for (int n = 0; n < ck.n; n++) { float hx = -0.42f + n * 0.28f, hz = 0.8f, dx = c.x - hx, dz = c.z - hz, l = sqrtf(dx * dx + dz * dz) + 0.02f, q = clampf(1 - l / (0.16f + 0.3f * ck.hits[n]), 0, 1) * ck.hits[n]; if (n == ck.n - 1 && ck.shake > 0.2f) q *= 0.6f; loose += q; d.x += dx / l * q * 0.05f; d.z += dz / l * q * 0.05f; d.y += q * 0.035f * ((h >> 5 & 7) / 7.f); }
        loose = std::min(1.f, loose); float gap = 1 - 0.16f * loose, a = loose * (((h & 255) / 255.f) - 0.5f) * 1.1f, tilt = loose * (((h >> 9 & 255) / 255.f) - 0.5f) * 0.09f, cs = cosf(a), sn = sinf(a); auto P3 = [&](int u, int v, float y, float g) { float x = (gx[i + u][j + v] - c.x) * g, z = (gz[i + u][j + v] - c.z) * g; return V3{c.x + d.x + x * cs + z * sn, y + d.y + tilt * (x + z) * 4, c.z + d.z - x * sn + z * cs}; };
        static const RGB C[] = {rgb(118, 196, 208), rgb(142, 214, 220), rgb(98, 178, 196), rgb(172, 228, 230)}; RGB t = C[h % 4]; V3 A = P3(0, 1, 1.0f, gap), B2 = P3(1, 1, 1.0f, gap), C2 = P3(1, 0, 1.0f, gap), D = P3(0, 0, 1.0f, gap), a0 = P3(0, 1, 0.945f, gap), b0 = P3(1, 1, 0.945f, gap), c0 = P3(1, 0, 0.945f, gap), d0 = P3(0, 0, 0.945f, gap), M = (A + B2 + C2 + D) * 0.25f; M.y += 0.012f * ((h >> 3 & 3) - 0.5f);
        m.tri(A, B2, M, shade(t, 1.06f)); m.tri(B2, C2, M, shade(t, 0.92f)); m.tri(C2, D, M, shade(t, 1.16f)); m.tri(D, A, M, t); RGB sd = shade(t, 0.55f); m.quad(a0, b0, B2, A, sd); m.quad(b0, c0, C2, B2, shade(sd, 0.9f)); m.quad(d0, a0, A, D, shade(sd, 1.1f)); (void)d0; float g2 = gap + 0.10f; V3 lo = {0, -0.012f, 0}; if (loose > 0.05f) k.quad(P3(0, 1, 1.0f, g2) + lo, P3(1, 1, 1.0f, g2) + lo, P3(1, 0, 1.0f, g2) + lo, P3(0, 0, 1.0f, g2) + lo, rgb(20, 18, 26)); }
    drawArrays(k.v.data(), (int)k.v.size()); drawArrays(m.v.data(), (int)m.v.size());
    { float hx = -0.42f + std::min(3, ck.swing > 0.3f ? ck.n - 1 : ck.n) * 0.28f, up = 0.75f + 0.35f * ck.p; float a = up * (1 - ck.swing) - 0.04f * ck.swing; M4 b = m4trans(hx + 0.05f, 1.14f, 1.46f) * m4roty(0.08f) * m4rotx(a); glPushMatrix(); glMultMatrixf(b.m); ham.draw(); glPopMatrix(); }
    sets::glow(sets::LAB, T, 0.5f); closePanel();
}
static void gauge(float cx, float cy, float R) {   // a pressure dial off some old boiler
    float sp = 2.05f; bool in_ = fabsf(dl.n - dl.z) < 0.24f; circle2D(cx + 6, cy + 9, R + 12, rgb(0, 0, 0), 110, 40); circle2D(cx, cy, R + 12, hud::INK, 255, 44); circle2D(cx, cy, R + 8, rgb(150, 122, 74), 255, 44); ring(cx, cy, R + 1, R + 6, rgb(206, 176, 112), 255, -1.9f, 0.4f); circle2D(cx, cy, R, hud::INK, 255, 44); circle2D(cx, cy, R - 4, rgb(232, 220, 190), 255, 44);
    ring(cx, cy, R - 34, R - 14, rgb(206, 192, 158), 255, -sp, sp); ring(cx, cy, R - 34, R - 14, rgb(206, 74, 40), 255, sp * 0.86f, sp); ring(cx, cy, R - 34, R - 14, rgb(206, 74, 40), 255, -sp, -sp * 0.86f); float z0 = std::max(-1.f, dl.z - 0.24f) * sp, z1 = std::min(1.f, dl.z + 0.24f) * sp; ring(cx, cy, R - 36, R - 12, hud::INK, 255, z0 - 0.03f, z1 + 0.03f); ring(cx, cy, R - 34, R - 14, in_ ? rgb(126, 190, 84) : hud::ORANGE, 255, z0, z1);
    for (int i = 0; i <= 20; i++) { float a = -sp + 2 * sp * i / 20, l = i % 5 ? 7 : 13, s = sinf(a), c = -cosf(a), r = R - 10; hud::quad2D(cx + s * r - c * 1.2f, cy + c * r + s * 1.2f, cx + s * r + c * 1.2f, cy + c * r - s * 1.2f, cx + s * (r - l) + c * 1.2f, cy + c * (r - l) - s * 1.2f, cx + s * (r - l) - c * 1.2f, cy + c * (r - l) + s * 1.2f, hud::INK, 255); }
    text2D(cx - textWidth("PRESSURE", 1.3f) / 2, cy + R * 0.36f, "PRESSURE", 1.3f, rgb(110, 96, 80), 255, 0, false); text2D(cx - textWidth("OF SOME KIND", 1.0f) / 2, cy + R * 0.36f + 14, "OF SOME KIND", 1.0f, rgb(140, 124, 102), 255, 0, false); circle2D(cx - R * 0.35f, cy + R * 0.1f, R * 0.22f, rgb(150, 126, 84), 26, 16); circle2D(cx + R * 0.45f, cy + R * 0.42f, R * 0.16f, rgb(150, 126, 84), 30, 14);
    float jit = dl.heat > 0.6f ? sinf(mt * 70) * 0.04f : 0, a = dl.n * sp + jit, s = sinf(a), c = -cosf(a), L = R - 22; hud::quad2D(cx - c * 8 + 4, cy + s * 8 + 5, cx + s * L + 4, cy + c * L + 5, cx + s * L + 4, cy + c * L + 5, cx + c * 8 + 4, cy - s * 8 + 5, rgb(60, 44, 34), 90); hud::quad2D(cx - s * 26 - c * 7, cy - c * 26 + s * 7, cx + s * L - c * 1.5f, cy + c * L + s * 1.5f, cx + s * L + c * 1.5f, cy + c * L - s * 1.5f, cx - s * 26 + c * 7, cy - c * 26 - s * 7, hud::INK, 255);
    hud::quad2D(cx + s * L * 0.62f - c * 3, cy + c * L * 0.62f + s * 3, cx + s * L, cy + c * L, cx + s * L, cy + c * L, cx + s * L * 0.62f + c * 3, cy + c * L * 0.62f - s * 3, rgb(214, 70, 36), 255); circle2D(cx, cy, 15, hud::INK, 255, 20); circle2D(cx, cy, 11, rgb(186, 156, 96), 255, 20); circle2D(cx - 3, cy - 3, 3.5f, rgb(240, 222, 170), 255, 10); hud::quad2D(cx - R * 0.62f, cy - R * 0.5f, cx - R * 0.34f, cy - R * 0.74f, cx - R * 0.02f, cy - R * 0.78f, cx - R * 0.5f, cy - R * 0.3f, rgb(255, 255, 255), 46);
}
static void rivets() { for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; for (int k = 0; k < 9; k++) { float q = (k + 0.5f) / 9, x = Q[i][0] + (Q[j][0] - Q[i][0]) * q, y = Q[i][1] + (Q[j][1] - Q[i][1]) * q, mx = 481, my = 265, l = sqrtf((mx - x) * (mx - x) + (my - y) * (my - y)); if ((i & 1) && (k & 1)) continue; x += (mx - x) / l * 20; y += (my - y) / l * 18; circle2D(x + 1, y + 2, 6, rgb(20, 14, 16), 150, 10); circle2D(x, y, 5, rgb(120, 112, 102), 255, 10); circle2D(x - 1.2f, y - 1.4f, 2, rgb(214, 206, 190), 255, 8); } } }
static void pipe(float x0, float y0, float x1, float y1, float w, RGB c) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy), nx = -dy / l, ny = dx / l; if (ny > 0 || (fabsf(ny) < 1e-3f && nx > 0)) { nx = -nx; ny = -ny; } auto S = [&](float a, float b, RGB k) { hud::quad2D(x0 + nx * a, y0 + ny * a, x1 + nx * a, y1 + ny * a, x1 + nx * b, y1 + ny * b, x0 + nx * b, y0 + ny * b, k, 255); }; S(w / 2 + 4, -w / 2 - 4, hud::INK); S(w / 2, -w / 2, c); S(w * 0.36f, w * 0.14f, mix(c, rgb(255, 255, 255), 0.4f)); S(-w * 0.18f, -w / 2, shade(c, 0.66f)); }
static void valve(float x, float y, float R, RGB c, float turn, bool lit) {
    RGB k = lit ? mix(c, rgb(255, 255, 255), 0.25f) : shade(c, 0.78f); circle2D(x + 5, y + 8, R + 4, rgb(0, 0, 0), 96, 30); if (lit) circle2D(x, y, R + 16, mix(c, rgb(255, 255, 255), 0.3f), 70, 32); ring(x, y, R - 17, R + 4, hud::INK); ring(x, y, R - 13, R, k); ring(x, y, R - 5, R - 1.5f, mix(k, rgb(255, 255, 255), 0.5f), 255, -1.7f, 0.5f); ring(x, y, R - 13, R - 9, shade(k, 0.66f), 255, 1.2f, 3.9f);
    for (int i = 0; i < 5; i++) { float a = turn * 1.3f + i * 2 * PI / 5, s = sinf(a), q = -cosf(a); auto S = [&](float w, RGB e) { hud::quad2D(x - q * w, y + s * w, x + s * (R - 11) - q * w, y + q * (R - 11) + s * w, x + s * (R - 11) + q * w, y + q * (R - 11) - s * w, x + q * w, y - s * w, e, 255); }; S(8.5f, hud::INK); S(5, k); } circle2D(x, y, 17, hud::INK, 255, 20); circle2D(x, y, 13, rgb(176, 168, 152), 255, 20); circle2D(x - 3, y - 4, 4.5f, rgb(240, 232, 214), 255, 10);
}

void draw() {
    if (!active()) return; const Front &f = F[at_]; char b[96]; room(f, mode == M_ROOM ? 0 : mode == M_DONE ? 120 : 165);
    if (mode == M_ROOM) {
        begin2D(); float pw = hud::plate2D(28, 22, f.name, 255, 3.1f); chat2D(pw + 50, 35, f.street, 2.3f, rgb(214, 198, 172));
        rect2D(0, 480, SCREEN_W, 64, rgb(22, 16, 14), 232); rect2D(0, 480, SCREEN_W, 3, hud::ORANGE); float g = grown(f);
        const char *st = !f.owned ? "FOR SALE" : f.by >= 0 ? "SHE'S ON IT" : f.stage == EMPTY ? "EMPTY" : f.stage == READY ? "READY" : f.asked && !f.tended ? "RUNNING HOT" : f.kind == WEED ? "GROWING" : "BUBBLING"; text2D(30, 491, st, 2.4f, f.asked && !f.tended && f.stage == GROWING ? OUCH : hud::CREAM, 255, 0, false);
        if (!f.owned) { snprintf(b, sizeof b, "Up to %d %s every %d hours. Worth about %s.", most(f), f.kind == WEED ? "weed" : "crystal", f.kind == WEED ? 12 : 24, mon(most(f) * econ::GOODS[good(f)].base)); chat2D(30, 517, b, 1.9f, rgb(196, 182, 160)); }
        else if (f.stage != EMPTY) { bar(30, 520, 240, g, rgb(126, 190, 84)); if (f.stage == GROWING) { int m = (int)std::max(0.f, f.t1 - gm()); snprintf(b, sizeof b, "%dh %02dm", m / 60, m % 60); chat2D(286, 517, b, 2.1f, hud::CREAM); } }
        else { snprintf(b, sizeof b, "%d on the payroll, $%d a day", f.hands, f.hands * WAGE); chat2D(30, 517, f.hands ? b : "Nobody on the payroll", 1.9f, rgb(196, 182, 160)); }
        float x = 560, w = 380, rh = 42, h = rows.size() * rh + 16, y = 78, in = hud::easeOut(inT / 0.22f); x += (1 - in) * 440; hud::frame2D(x, y, w, h + 8, 255);
        for (size_t i = 0; i < rows.size(); i++) { bool s = (int)i == cur; Row &r = rows[i]; float ry = y + 12 + i * rh, sh = s && denyT > 0 ? sinf(denyT * 60) * 5 : 0; if (s) { rect2D(x + 9 + sh, ry - 3, w - 18, rh - 2, hud::INK); rect2D(x + 12 + sh, ry, w - 24, rh - 8, r.on ? hud::ORANGE : rgb(110, 98, 88)); }
            RGB c = s ? rgb(255, 255, 255) : r.on ? hud::CREAM : rgb(128, 114, 100); float rw = textWidth(r.right, 1.6f), ls = std::min(2.0f, (w - 58 - rw) / textWidth(r.label, 1)); text2D(x + 24 + sh, ry + 17 - 3.5f * ls, r.label, ls, c, 255, 0, s); text2D(x + w - 24 - rw + sh, ry + 11.5f, r.right, 1.6f, s ? rgb(255, 255, 255) : r.on ? rgb(255, 178, 92) : c, 255, 0, s); }
        hud::drawPrompt(SCREEN_W - 24, 503, "X: SELECT   O: LEAVE", 2.1f, 255, 2);
        if (sayT > 0) { float a = clampf(sayT / 0.25f, 0, 1), s = std::min(2.3f, 470 / chatWidth(say_, 1)), tw = chatWidth(say_, s); hud::round2D(28, 432, tw + 34, 36, 12, hud::INK, (uint8_t)(255 * a)); hud::round2D(31, 435, tw + 28, 30, 10, rgb(255, 250, 238), (uint8_t)(255 * a)); chat2D(45, 450 - 3.5f * s, say_, s, hud::INK, (uint8_t)(255 * a)); }
        end2D(); return;
    }
    if (mode == M_DONE) {
        begin2D(); float k = hud::easeBack(clampf(mt / 0.3f, 0, 1)), w = 470, h = 244, x = 480 - w / 2, y = 148 + (1 - k) * 70; hud::frame2D(x, y, w, h, 255); const char *t = f.kind == WEED ? "CROP'S IN" : "BATCH DONE"; hud::plate2D(480 - (textWidth(t, 3.6f) + 44) / 2, y - 26, t, 255, 3.6f);
        int n = (int)(got * clampf(mt / 0.6f, 0, 1)); snprintf(b, sizeof b, "%d %s", n, what(f)); text2D(480 - textWidth(b, 5.4f) / 2, y + 50, b, 5.4f, hud::CREAM); for (int i = 0; i < 5; i++) { star2D(400 + i * 40, y + 128, 19, hud::INK, 255); star2D(400 + i * 40, y + 128, 15, score * 5 > i + 0.4f ? GOLD : rgb(84, 72, 64), 255); }
        snprintf(b, sizeof b, "Worth about %s on the street", mon(got * econ::GOODS[good(f)].base)); chat2D(480 - chatWidth(b, 2.3f) / 2, y + 162, b, 2.3f, rgb(168, 226, 130)); if (mt > 0.7f) hud::drawPrompt(480, y + 200, "X: BAG IT UP", 2.3f, 255, 1); end2D(); return;
    }
    const char *pt = "", *title = "";
    if (mode == M_TRIM) {
        trimScene(f); begin2D(); static const int G[] = {hud::BG_TRI, hud::BG_SQ, hud::BG_CROSS}; float x, y; toScreen(budAt(tr.at), x, y); float off = fabsf(tr.r - 34), r = std::max(8.f, tr.r); ring(x, y, 31, 37, hud::INK); ring(x, y, 32.5f, 35.5f, rgb(255, 255, 255)); RGB rc = off < 9.5f ? GOLD : off < 25 ? FINE : hud::ORANGE; ring(x, y, r - 5.5f, r + 3.5f, hud::INK); ring(x, y, r - 3, r + 1, rc);
        float bx = x + (x > 560 ? -62 : 62), by = y - 34; circle2D(bx, by, 25, hud::INK, 255, 24); circle2D(bx, by, 22, rgb(255, 250, 238), 255, 24); hud::buttonGlyph(bx - 4.6f * 3.9f, by, G[tr.btn], 3.9f, 255); bits(); title = "TRIM"; pt = "PRESS IT AS THE RING CLOSES   O: ENOUGH"; bar(330, 490, 300, (tr.n - 1) / (float)NBUD, rgb(126, 190, 84)); shoutDraw(480, 128);
    } else if (mode == M_CRACK) {
        crackScene(f); begin2D(); bits(); title = "BREAK IT UP"; pt = "X: SWING IN THE GREEN   O: ENOUGH"; float x = 726, y = 104, h = 316; hud::round2D(x - 6, y - 6, 42, h + 12, 12, hud::INK, 255); hud::round2D(x, y, 30, h, 8, rgb(214, 200, 170), 255); rect2D(x, y + h * 0.07f, 30, h * 0.14f, rgb(126, 190, 84)); rect2D(x, y + h * 0.07f - 2, 30, 2.5f, hud::INK); rect2D(x, y + h * 0.21f, 30, 2.5f, hud::INK); for (int i = 1; i < 10; i++) rect2D(x + (i % 5 ? 20 : 14), y + h * i / 10, i % 5 ? 10 : 16, 2, rgb(120, 104, 84)); float py = y + h * (1 - ck.p); hud::quad2D(x - 20, py - 12, x + 8, py, x + 8, py, x - 20, py + 12, hud::INK, 255); hud::quad2D(x - 16, py - 7, x + 3, py, x + 3, py, x - 16, py + 7, hud::ORANGE, 255); rect2D(x, py - 2, 30, 4, hud::INK); bar(330, 490, 300, ck.n / 4.f, rgb(126, 190, 84)); shoutDraw(430, 150);
    } else if (mode == M_DIAL) {
        begin2D(); panelBack(sets::MT_METAL, rgb(150, 142, 128), 0.0042f); pipe(160, 150, 330, 150, 34, rgb(170, 104, 62)); pipe(612, 392, 800, 384, 30, rgb(150, 144, 132)); pipe(688, 70, 688, 392, 26, rgb(170, 104, 62)); rivets(); gauge(446, 262, 156);
        float x = 718, y = 118, h = 232; hud::round2D(x - 16, y - 26, 58, h + 62, 8, hud::INK, 255); hud::round2D(x - 12, y - 22, 50, h + 54, 6, rgb(190, 142, 88), 255); hud::round2D(x + 3, y - 10, 20, h + 14, 10, hud::INK, 255); hud::round2D(x + 6, y - 7, 14, h + 8, 7, rgb(236, 232, 214), 255); float q = clampf(dl.heat, 0, 1); circle2D(x + 13, y + h + 8, 16, hud::INK, 255, 18); circle2D(x + 13, y + h + 8, 12.5f, rgb(214, 56, 32), 255, 18); rect2D(x + 8.5f, y + h * (1 - q), 9, h * q + 4, rgb(214, 56, 32)); for (int i = 0; i < 6; i++) rect2D(x + 25, y + h * i / 5, 9, 2, hud::INK); text2D(x + 13 - textWidth("HOT", 1.3f) / 2, y - 20, "HOT", 1.1f, hud::INK, 255, 0, false);
        if (dl.boom > 0) { float k = 1 - dl.boom / 1.2f; for (int i = 0; i < 14; i++) { float a = i * 0.45f, rr = 40 + 260 * hud::easeOut(k * 2); circle2D(446 + sinf(a) * rr, 262 + cosf(a) * rr * 0.62f, 74 * (1 - k * 0.6f) + 4, hud::INK, 255, 18); } for (int i = 0; i < 14; i++) { float a = i * 0.45f, rr = 40 + 260 * hud::easeOut(k * 2); circle2D(446 + sinf(a) * rr, 262 + cosf(a) * rr * 0.62f, 74 * (1 - k * 0.6f), i & 1 ? rgb(240, 140, 50) : rgb(110, 98, 92), 255, 18); } star2D(446, 262, 200 * hud::easeBack(clampf(k * 3, 0, 1)), hud::INK, 255); star2D(446, 262, 186 * hud::easeBack(clampf(k * 3, 0, 1)), GOLD, 255); }
        title = job == 2 ? "CALM IT DOWN" : "HOLD IT STEADY"; pt = "LEFT STICK KEEPS THE NEEDLE IN THE BAND   O: LEAVE IT"; bar(330, 490, 300, dl.prog, rgb(126, 190, 84)); shoutDraw(446, 130);
    } else if (mode == M_SEQ) {
        begin2D(); panelBack(sets::MT_TILE, rgb(176, 182, 166), 0.0052f); static const float X[] = {0, 168, 0, -168}, Y[] = {-112, 4, 120, -4}; static const RGB C[] = {rgb(112, 164, 78), rgb(208, 66, 40), rgb(70, 122, 156), rgb(228, 176, 60)}; float cx = 480, cy = 258;
        pipe(162, cy - 4, 800, cy + 2, 30, rgb(168, 118, 74)); pipe(cx, 72, cx, 460, 30, rgb(168, 118, 74)); circle2D(cx, cy, 40, hud::INK, 255, 28); circle2D(cx, cy, 35, rgb(150, 144, 132), 255, 28); circle2D(cx, cy, 23, rgb(110, 104, 96), 255, 24); for (int i = 0; i < 6; i++) circle2D(cx + sinf(i * 1.047f) * 29, cy + cosf(i * 1.047f) * 29, 3.2f, hud::INK, 255, 8);
        for (int i = 0; i < 4; i++) valve(cx + X[i], cy + Y[i], 62, C[i], sq.turn[i], sq.lit == i); rivets(); for (int i = 0; i < 3; i++) { circle2D(700 + i * 30, 92 - i, 11, hud::INK, 255, 16); circle2D(700 + i * 30, 92 - i, 8, i < sq.round ? rgb(150, 220, 96) : rgb(96, 88, 78), 255, 16); }
        const char *t = sq.show ? "WATCH..." : "YOUR TURN"; float tw = textWidth(t, 2.4f); hud::round2D(196, 412, tw + 30, 34, 8, hud::INK, 255); text2D(211, 421, t, 2.4f, sq.show ? GOLD : rgb(255, 255, 255), 255, 0, false); title = "VALVES, IN ORDER"; pt = "DPAD: TURN A VALVE   O: LEAVE IT"; bar(330, 490, 300, (sq.round + (sq.show ? 0 : sq.pos / (float)sq.len)) / 3.f, rgb(126, 190, 84)); shoutDraw(480, 140);
    }
    panelEdge(); hud::plate2D(150, 40, title, 255, 3.f); hud::drawPrompt(480, 515, pt, 1.9f, 255, 1); end2D();
}

// ---------------------------------------------------------------- out in the world
static RGB tone(int k) { return k == WEED ? rgb(130, 200, 90) : rgb(110, 206, 226); }
static int raid = -1, raidLeft = 0; static float raidEnd = 0, raidCool = 0; static bool raidLive = false, raidPin = false;
static void raidOver(bool won) {
    Front &f = F[raid]; for (auto &p : peds::list) if (p.post == -4 && p.state != PED_DEAD) { p.post = -1; p.alert = false; }
    char b[72]; if (won) { saved_++; int n = 600 + 200 * raidLeft; wallet::earn(n); snprintf(b, sizeof b, "SHOP'S SAFE. THEY DROPPED +$%d", n); if (P.car < 0) playerEmote(EM_CHEER); }
    else { int l = (f.stock + 1) / 2; f.stock -= l; if (f.kind == LAB && f.stage != EMPTY) f.qual *= 0.6f; if (f.kind == WEED && f.by < 0) replant(f); snprintf(b, sizeof b, "LOST: THEY WRECKED %s", f.name); }
    showPopup(b); if (raidPin) ui::waypoint = false; raidPin = raidLive = false; raid = -1; raidCool = gm() + 1440;
}
static void startRaid(int i) {
    raid = i; raidEnd = gm() + 200; raidLive = false; raidLeft = 4; char b[72]; snprintf(b, sizeof b, "ATTENTION: %s IS GETTING HIT", F[i].name); showPopup(b); showPopup("GET THERE BEFORE THEY CLEAN YOU OUT"); audio::popup();
    if (!ui::waypoint) { ui::waypoint = raidPin = true; ui::wpX = F[i].x; ui::wpZ = F[i].z; }
}
void init() {
    for (int i = 0; i < NF; i++) city::remap(F[i].sx, F[i].sz);
    for (int i = 0; i < NF; i++) for (int k = 0; k < 24 && !F[i].ok; k++) {
        float a = k * 2.4f, r = k * 14.f, x, z, h; if (!act::shopSpot(F[i].sx + cosf(a) * r, F[i].sz + sinf(a) * r, x, z, h) || biz::doorNear(x, z, 9)) continue; bool clash = false;
        for (int j = 0; j < i; j++) clash |= dist(x, z, F[j].x, F[j].z) < 60; for (auto &hs : prop::houses) clash |= dist(x, z, hs.x, hs.z) < 12; for (auto &d : econ::dealers) clash |= dist(x, z, d.x, d.z) < 9; for (auto &s : prop::sprays) clash |= dist(x, z, s.x, s.z) < 14; if (clash) continue;
        F[i].x = x; F[i].z = z; F[i].h = h; F[i].ok = true;
    }
}
static int here() { if (story::active() || !story::open(story::U_LAB)) return -1; for (int i = 0; i < NF; i++) if (F[i].ok && act::near(F[i].x, F[i].z, 2.6f)) return i; return -1; }
bool update(float dt, const Input &in, bool busy) {
    float now = gm(); char b[80];
    for (int i = 0; i < NF; i++) {
        Front &f = F[i]; if (!f.owned) continue;
        while (f.payDay < day) { f.payDay++; if (!f.hands) continue; ledger::tag(ledger::WAGES); if (!wallet::pay(f.hands * WAGE)) { f.hands--; snprintf(b, sizeof b, "NOT PAID: %s QUIT", HANDS[f.hands]); showPopup(b); } }
        if (f.kind == WEED) { if (f.stage == EMPTY) { f.stage = READY; f.qual = 1; } if (f.stage == GROWING && now >= f.t1) { f.stage = READY; snprintf(b, sizeof b, "%s: CROP'S READY", f.name); showPopup(b); audio::popup(); } continue; }
        if (f.stage != GROWING) continue;
        if (!f.asked && grown(f) >= 0.5f) { f.asked = true; if (f.hands) { f.tended = true; f.qual = std::min(1.f, f.qual + 0.05f * f.hands); } }
        if (now >= f.t1) { f.stage = READY; if (!f.tended) f.qual *= 0.65f; snprintf(b, sizeof b, "%s: BATCH IS READY", f.name); showPopup(b); audio::popup(); }
    }
    if (raid < 0) {   // rivals: only while there's something worth taking, and never when you're busy or next door
        static float nextRoll = 0; if (now < nextRoll - 120) nextRoll = now; if (now > nextRoll) { nextRoll = now + 60;
            if (!busy && now > raidCool && police::stars() == 0 && playing()) for (int i = 0; i < NF; i++) { Front &f = F[i]; if (!f.owned || (!f.stock && f.stage == EMPTY) || dist(P.x, P.z, f.x, f.z) < 120) continue; if (rnd() < (f.sec ? 0.004f : 0.02f)) { startRaid(i); break; } } }
    } else {
        Front &f = F[raid]; float d = dist(P.x, P.z, f.x, f.z);
        if (!raidLive && d < 62) { raidLive = true; raidLeft = 0; for (int k = 0; k < 4; k++) { float x, z; if (!world::nearestCell(f.x + cosf(k * 1.6f) * 7, f.z + sinf(k * 1.6f) * 7, world::C_WALK, 14, x, z)) continue; Ped &q = peds::spawnGang(x + (rnd() - .5f) * 3, z + (rnd() - .5f) * 3, gangs::turfGang(f.x, f.z), k == 0 ? weapons::W_SMG : weapons::W_PISTOL); q.post = -4; q.alert = true; q.shootT = 1.2f + rnd(); raidLeft++; } if (!raidLeft) { raidOver(true); return false; } }
        else if (raidLive) { int n = 0; for (auto &p : peds::list) if (p.post == -4 && p.state != PED_DEAD) n++; if (!n) raidOver(true); else if (d > 160 || !playing()) raidOver(false); }
        if (raid >= 0 && !raidLive && now > raidEnd) raidOver(false);
    }
    (void)dt; if (!(in.pressed & B_TRIANGLE) || P.car >= 0) return false;
    int i = here(); if (i < 0 || raid == i || police::stars() > 0) { if (i >= 0 && police::stars() > 0) { showPopup("LOSE THE COPS FIRST"); return true; } return false; } open(i); return true;
}
const char *prompt() { int i = P.car < 0 ? here() : -1; if (i < 0 || raid == i) return 0; static char b[64]; if (F[i].owned) snprintf(b, sizeof b, F[i].stage == READY ? "TRIANGLE: %s (READY)" : "TRIANGLE: %s", F[i].name); else snprintf(b, sizeof b, "TRIANGLE: %s, FOR SALE %s", F[i].name, mon(F[i].price)); return b; }
void drawWorld(float t) {
    for (int i = 0; i < NF; i++) {
        Front &f = F[i]; if (!f.ok || !act::visible(f.x, f.z)) continue; RGB c = raid == i ? rgb(255, 70, 60) : f.owned ? tone(f.kind) : rgb(255, 210, 60); act::ring(f.x, f.z, 2.4f * (0.85f + 0.15f * sinf(t * 4)), c); float y = world::height(f.x, f.z) + 2.7f + sinf(t * 2) * 0.2f, a = t * 1.4f; MeshBuilder &m = act::mesh();
        if (f.kind == WEED) { m.cylinder({f.x, y - 0.5f, f.z}, 0.34f, 0.24f, 0.45f, 8, rgb(206, 104, 70)); for (int k = 0; k < 3; k++) { m.obox({f.x, y + 0.15f + k * 0.28f, f.z}, 0.95f - k * 0.25f, 0.09f, 0.16f, a + k * 1.05f, rgb(80, 190, 80)); m.obox({f.x, y + 0.15f + k * 0.28f, f.z}, 0.16f, 0.09f, 0.95f - k * 0.25f, a + k * 1.05f, rgb(110, 214, 96)); } }
        else { m.cylinder({f.x, y - 0.5f, f.z}, 0.5f, 0.3f, 0.6f, 10, rgb(90, 210, 250)); m.cylinder({f.x, y + 0.1f, f.z}, 0.14f, 0.14f, 0.55f, 8, rgb(220, 244, 250)); m.cylinder({f.x, y + 0.62f, f.z}, 0.2f, 0.2f, 0.1f, 8, rgb(255, 255, 255)); }
        if (f.owned && (f.stage == READY || f.stock || raid == i)) act::column(f.x, f.z, 0.9f, 8, c, 150);
    }
}
void blips(BlipFn fn) { if (story::open(story::U_LAB)) for (auto &f : F) if (f.ok) act::blipName = f.name, fn(f.x, f.z, !f.owned ? mk(MK_DEAL) : f.stage == READY || f.stock ? mk(MK_YOURS) : mkOff(MK_YOURS), mi(f.kind == WEED ? MI_LEAF : MI_FLASK)); }
int markers(float *xz, RGB *col, int max) { if (raid < 0 || max < 1) return 0; xz[0] = F[raid].x; xz[1] = F[raid].z; col[0] = rgb(255, 70, 60); return 1; }
void hud() {
    if (raid < 0) return; char b[72]; const float left = std::max(0.f, raidEnd - gm()); const RGB rc = rgb(255, 96, 80); int n = 0; for (auto &p : peds::list) if (p.post == -4 && p.state != PED_DEAD) n++;
    const hud::Card k = hud::task2D("RAID", rc, F[raid].name, 340, 32, 16, raidLive ? 0.f : 24.f); if (raidLive) snprintf(b, sizeof b, "CLEAR THEM OUT. %d LEFT", n); else snprintf(b, sizeof b, "GET BACK THERE AND STOP THEM"); text2D(k.x + 20, k.y + 9, b, 1.9f, rgb(255, 255, 255), 255, 0, false); if (!raidLive) hud::clock2D(k.x + k.w + 6, k.y + 6, 26, left, 120, rc);
}
bool raiding() { return raid >= 0; }
int count() { return NF; } bool mine(int i) { return i >= 0 && i < NF && F[i].owned; }
// a line for the phone: what each place is up to
bool line(int i, char *l, int ln, char *r, int rn, RGB &c) {
    if (i < 0 || i >= NF) return false; Front &f = F[i]; snprintf(l, ln, "%s", f.name); c = f.owned ? tone(f.kind) : rgb(186, 170, 146);
    if (!f.owned) snprintf(r, rn, "%s", mon(f.price)); else if (f.stock) snprintf(r, rn, "%d %s TO COLLECT", f.stock, what(f)); else if (f.by >= 0) snprintf(r, rn, "%s IS THERE", crew::name(f.by)); else if (f.stage == READY) snprintf(r, rn, "READY"); else if (f.stage == GROWING) { int m = (int)std::max(0.f, f.t1 - gm()); snprintf(r, rn, "%dH %02dM LEFT", m / 60, m % 60); } else snprintf(r, rn, "EMPTY"); return true;
}
bool spot(int i, float &x, float &z) { if (i < 0 || i >= NF || !F[i].ok) return false; x = F[i].x; z = F[i].z; return true; }
void claim(int i, int w) { if (i >= 0 && i < NF) F[i].by = w; }
void finish() { for (auto &f : F) f.owned = true; }   // test harness
void stats(char out[][48], int &n) { int o = 0; for (auto &f : F) o += f.owned; snprintf(out[n++], 48, "FRONTS: %d/%d   UNITS MADE: %d", o, NF, made); }
void save(ByteW &w) {
    w.put((int)NF); for (auto &f : F) { w.put((uint8_t)(f.owned | f.big << 1 | f.sec << 2 | f.tended << 3 | f.asked << 4)); w.put((uint8_t)f.stage); w.put((uint8_t)f.hands); w.put(f.stock); w.put(f.payDay); w.put(f.t0); w.put(f.t1); w.put(f.qual); }
    w.put(made); w.put(saved_); w.put((int)econ::NDEALERS); for (int i = 0; i < econ::NDEALERS; i++) { w.put(econ::glut[i]); } w.put(econ::glutDay);
}
void load(ByteR &r) {
    int n = r.get<int>(); if (!r.ok || n < 0 || n > 64) return; float now = gm(); 
    for (int i = 0; i < n && r.ok; i++) { uint8_t b = r.get<uint8_t>(), s = r.get<uint8_t>(), h = r.get<uint8_t>(); int st = r.get<int>(), pd = r.get<int>(); float a = r.get<float>(), c = r.get<float>(), q = r.get<float>(); if (!r.ok || i >= NF) continue; Front &f = F[i]; f.owned = b & 1; f.big = b & 2; f.sec = b & 4; f.tended = b & 8; f.asked = b & 16; f.stage = s > READY ? EMPTY : s; f.hands = std::min<int>(h, 3); f.stock = std::max(0, st); f.payDay = pd; f.t0 = a; f.t1 = c; f.qual = clampf(q, 0, 1); f.by = -1; if (f.kind == WEED) { f.hands = 0; f.qual = 1; if (f.stage == GROWING) f.t1 = std::min(f.t1, now + REGROW); } }
    int m = r.get<int>(), sv = r.get<int>(); if (r.ok) { made = m; saved_ = sv; } int nd = r.get<int>(); for (int i = 0; i < nd && r.ok && i < 4096; i++) { float g = r.get<float>(); if (r.ok && i < econ::NDEALERS) econ::glut[i] = g; } int gd = r.get<int>(); if (r.ok) econ::glutDay = gd;
}
bool debug(const char *s) {
    int a; float q; if (sscanf(s, "goto front %d", &a) == 1 && a >= 0 && a < NF) { if (F[a].ok) debugTeleport(F[a].x, F[a].z); return true; }
    if (sscanf(s, "front open %d", &a) == 1 && a >= 0 && a < NF) { open(a); return true; }
    if (sscanf(s, "front own %d", &a) == 1 && a >= 0 && a < NF) { F[a].owned = true; F[a].payDay = day; if (F[a].kind == WEED) { F[a].stage = READY; F[a].qual = 1; } return true; }
    if (sscanf(s, "front hands %d", &a) == 1) { F[at_].hands = a; fill(); return true; }
    if (sscanf(s, "front grow %f", &q) == 1) { Front &f = F[at_]; f.stage = GROWING; f.t0 = gm() - q * 1000; f.t1 = f.t0 + 1000; f.qual = 0.8f; f.asked = q > 0.5f; f.tended = f.hands > 0; if (q >= 1) f.stage = READY; fill(); return true; }
    if (sscanf(s, "front play %d", &a) == 1) { job = a == M_TRIM || a == M_CRACK; F[at_].stage = job ? READY : EMPTY; if (job) F[at_].qual = 0.8f; play(a); return true; }
    if (!strcmp(s, "front raid")) { for (int i = 0; i < NF; i++) if (F[i].owned) { startRaid(i); break; } return true; }
    if (!strcmp(s, "front stat")) { for (auto &f : F) printf("FRONT %s ok %d own %d stage %d g %.2f q %.2f hands %d stock %d at %.0f,%.0f\n", f.name, f.ok, f.owned, f.stage, grown(f), f.qual, f.hands, f.stock, f.x, f.z); printf("FRONTS mode %d raid %d live %d money %d weed %d crystal %d\n", mode, raid, raidLive, money, econ::have(6), econ::have(7)); fflush(stdout); return true; }
    if (!strcmp(s, "front kill")) { for (auto &p : peds::list) if (p.post == -4) p.state = PED_DEAD; return true; }
    return false;
}
}
