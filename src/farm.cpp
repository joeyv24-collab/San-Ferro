// Fronts: a nursery that isn't really a nursery, a pool-supply shop that has never sold a pool. Buy one, set a batch going with a
// quick stick game, come back in a day or so, bring it in with another, and sell it round the city's dealers. Hired hands speed
// things up, look after a batch halfway through, and can do either job for you (not as well). Rivals sometimes try the door.
#include "act.h"
#include "hud.h"
#include "audio.h"

namespace farm {
using act::dist; using act::rnd;
enum { WEED, LAB };
enum { EMPTY, GROWING, READY };
struct Front {
    const char *name, *street; int kind; float sx, sz; int price, base;
    float x = 0, z = 0, h = 0; bool ok = false, owned = false;
    int stage = EMPTY; float t0 = 0, t1 = 0, qual = 0; int hands = 0; bool big = false, sec = false, tended = false, asked = false; int stock = 0, payDay = 0;
};
static Front F[] = {
    {"SUNNY DAYS NURSERY", "PLANTS. JUST PLANTS.", WEED, 2300, 2050, 30000, 30},
    {"GREEN THUMB GARDENS", "ASK ABOUT OUR FERNS", WEED, 3350, 2650, 55000, 44},
    {"DEEP END POOL SUPPLY", "NOBODY HERE OWNS A POOL", LAB, 2050, 3050, 90000, 22},
    {"SPARKLE + SONS CLEANING", "THERE ARE NO SONS", LAB, 3050, 850, 140000, 32},
};
static const int NF = sizeof F / sizeof F[0];
static const char *HANDS[2][3] = {{"BIG TERRY", "LITTLE TERRY", "TERRY (NO RELATION)"}, {"PROFESSOR DAVE", "STEVE (NOT A COP)", "GRANDMA RUTH"}};
static int good(const Front &f) { return f.kind == WEED ? econ::G_WEED : econ::G_CRYSTAL; }
static const char *what(const Front &f) { return econ::GOODS[good(f)].name; }
static int supplies(const Front &f) { return (f.kind == WEED ? 400 : 1500) * (f.big ? 3 : 2) / 2; }
static int wage(const Front &f) { return f.kind == WEED ? 150 : 300; }
static int hireFee(const Front &f) { return f.kind == WEED ? 500 : 1200; }
static int most(const Front &f) { return f.big ? f.base * 3 / 2 : f.base; }
static const char *mon(int n) { static char o[4][16]; static int k = 0; char *b = o[k = (k + 1) & 3]; if (n >= 1000) snprintf(b, 16, "$%d,%03d", n / 1000, n % 1000); else snprintf(b, 16, "$%d", n); return b; }
static float gm() { return day * 1440.f + minutes; }
static float length_(const Front &f) { return (f.kind == WEED ? 1800.f : 1440.f) * (1 - 0.1f * f.hands); }   // 30 or 24 game hours
static float grown(const Front &f) { return f.stage == EMPTY ? 0 : f.stage == READY ? 1 : clampf((gm() - f.t0) / std::max(1.f, f.t1 - f.t0), 0, 1); }
static RGB accent(int k) { return k == WEED ? rgb(120, 230, 110) : rgb(90, 220, 255); }
static int made = 0, saved_ = 0;   // units ever made; raids seen off

// ---------------------------------------------------------------- state of the screen
enum { M_OFF, M_ROOM, M_POUR, M_TRIM, M_DIAL, M_SEQ, M_CRACK, M_DONE };
static int mode = M_OFF, cur = 0, at_ = 0, job = 0;   // job: 0 starting a batch, 1 bringing it in, 2 looking after it
static float T = 0, inT = 0, mt = 0, denyT = 0; static char say_[80] = ""; static float sayT = 0;
static void say(const char *s) { snprintf(say_, sizeof say_, "%s", s); sayT = 3; }
bool active() { return mode != M_OFF; }

enum { A_BUY, A_START, A_START_CREW, A_TEND, A_BRING, A_BRING_CREW, A_TAKE, A_HIRE, A_BIG, A_SEC, A_LEAVE };
struct Row { int act; char label[40], right[24]; bool on; };
static std::vector<Row> rows;
static void add(int a, bool on, const char *l, const char *r = "") { Row q; q.act = a; q.on = on; snprintf(q.label, sizeof q.label, "%s", l); snprintf(q.right, sizeof q.right, "%s", r); rows.push_back(q); }
static void fill() {
    Front &f = F[at_]; rows.clear(); char b[40], l[40]; int cash = wallet::total();
    if (!f.owned) { snprintf(b, sizeof b, "%s", mon(f.price)); add(A_BUY, cash >= f.price, "BUY THE PLACE", b); add(A_LEAVE, true, "LEAVE"); return; }
    if (f.stock) { snprintf(b, sizeof b, "%d READY", f.stock); add(A_TAKE, true, "LOAD YOUR BAGS", b); }
    if (f.stage == EMPTY) {
        snprintf(b, sizeof b, "%s", mon(supplies(f))); bool need = f.kind == LAB && !f.hands;
        add(A_START, cash >= supplies(f) && !need, f.kind == WEED ? "PLANT A CROP" : "START A BATCH", need ? "HIRE SOMEONE FIRST" : b);
        if (f.hands) add(A_START_CREW, cash >= supplies(f), "LET THE CREW DO IT", b);
    } else if (f.stage == GROWING) { if (f.asked && !f.tended) add(A_TEND, true, f.kind == WEED ? "WATER THEM" : "CALM IT DOWN", "NOW!"); }
    else { snprintf(l, sizeof l, f.kind == WEED ? "BRING IN THE CROP" : "BREAK UP THE BATCH"); add(A_BRING, true, l); if (f.hands) add(A_BRING_CREW, true, "LET THE CREW DO IT"); }
    if (f.hands < 3) { snprintf(l, sizeof l, "HIRE %s", HANDS[f.kind][f.hands]); snprintf(b, sizeof b, "%s + $%d/DAY", mon(hireFee(f)), wage(f)); add(A_HIRE, cash >= hireFee(f), l, b); }
    if (!f.big) { snprintf(b, sizeof b, "%s", mon(f.price / 2)); add(A_BIG, cash >= f.price / 2, "KNOCK A WALL THROUGH", b); }
    if (!f.sec) { snprintf(b, sizeof b, "%s", mon(f.price / 4)); add(A_SEC, cash >= f.price / 4, "STEEL DOOR + CAMERAS", b); }
    add(A_LEAVE, true, "LEAVE");
}

// ---------------------------------------------------------------- the stick games
static struct { float x, v, fill[6]; bool pour; float hold; } pr;                                                  // watering
static struct { int n, btn; float r, sp, x, y, flash, score; bool hit; int grade; } tr;                                // trimming
static struct { float n, v, z, prog, heat, out, boom; } dl;                                                           // the dial
static struct { int seq[6], len, pos, round, slips; float t; bool show, stickUp; int lit; float litT; } sq;           // the valves
static struct { int n; float p, sp, score, shake; float hits[4]; } ck;                                             // the hammer
static char shout[24] = ""; static float shoutT = 0; static RGB shoutC;
static void yell(const char *s, RGB c) { snprintf(shout, sizeof shout, "%s", s); shoutT = 0.8f; shoutC = c; }
static float score = 0; static int got = 0;
static void nextBud() { tr.n++; tr.btn = rand() % 3; tr.r = 110; tr.sp = 78 + tr.n * 7.f; int k = rand() % 4; if (tr.n > 1 && fabsf(143 + k * 72.f - tr.y) < 20) k = (k + 1) % 4; tr.y = 143 + k * 72.f; tr.x = 480 + (rnd() - .5f) * (40 + k * 45); }
static void play(int m) {
    mode = m; mt = 0; shoutT = 0; score = 0;
    if (m == M_POUR) { memset(&pr, 0, sizeof pr); pr.x = 150; }
    if (m == M_TRIM) { memset(&tr, 0, sizeof tr); nextBud(); }
    if (m == M_DIAL) memset(&dl, 0, sizeof dl);
    if (m == M_SEQ) { memset(&sq, 0, sizeof sq); sq.len = 3; sq.show = true; sq.stickUp = true; sq.lit = -1; sq.t = -0.5f; for (int &i : sq.seq) i = rand() & 3; }
    if (m == M_CRACK) { memset(&ck, 0, sizeof ck); ck.sp = 1.5f; }
}
static void beginBatch(Front &f, float q) {
    f.stage = GROWING; f.qual = clampf(q, 0.1f, 1); f.t0 = gm(); f.t1 = gm() + length_(f); f.tended = f.asked = false; mode = M_ROOM; cur = 0; fill();
    char b[80]; snprintf(b, sizeof b, q > 0.85f ? "\"THAT'S THE CLEANEST START I'VE EVER SEEN.\"" : q > 0.5f ? "\"NOT BAD. I'VE SEEN WORSE. TODAY.\"" : "\"DID YOU DO THAT WITH YOUR FEET?\""); say(b);
}
static void bringIn(Front &f, float s) {
    got = std::max(3, (int)(most(f) * (0.45f + 0.55f * f.qual) * (0.65f + 0.35f * s) + 0.5f)); f.stage = EMPTY; f.stock += got; made += got; score = f.qual * 0.6f + s * 0.4f; mode = M_DONE; mt = 0; audio::pickup();
}
static void finish(float s) {   // a stick game's over
    Front &f = F[at_]; s = clampf(s, 0, 1);
    if (job == 0) beginBatch(f, s);
    else if (job == 1) bringIn(f, s);
    else { f.tended = true; f.qual = clampf(f.qual + 0.1f + 0.2f * s, 0, 1); mode = M_ROOM; fill(); say(s > 0.7f ? "\"LOOK AT THAT. GOOD AS NEW.\"" : "\"IT'LL LIVE. PROBABLY.\""); }
}
static void take(Front &f) {
    int n = 0; while (f.stock > 0 && econ::addGoods(good(f))) { f.stock--; n++; }
    char b[80]; if (!n) snprintf(b, sizeof b, "BAGS FULL - DROP SOME OFF AND COME BACK"); else if (f.stock) snprintf(b, sizeof b, "BAGS FULL - %d LEFT ON THE SHELF", f.stock); else snprintf(b, sizeof b, "%d %s IN YOUR BAGS. SPREAD IT ROUND", n, what(f));
    say(b); audio::ui(n ? 1 : 2);
}
static void settle() { for (size_t k = 0; k < rows.size() && !rows[cur].on; k++) cur = (cur + 1) % rows.size(); }   // never sit on something you can't have
static void choose() {
    Front &f = F[at_]; if (cur < 0 || cur >= (int)rows.size()) return; Row r = rows[cur]; if (!r.on) { denyT = 0.3f; audio::ui(2); return; } audio::ui(1); char b[80];
    switch (r.act) {
    case A_BUY: if (!wallet::pay(f.price)) return; f.owned = true; f.payDay = day; snprintf(b, sizeof b, "%s IS YOURS", f.name); say(b); showPopup(b); break;
    case A_START: if (!wallet::pay(supplies(f))) return; job = 0; play(f.kind == WEED ? M_POUR : M_DIAL); return;
    case A_START_CREW: if (!wallet::pay(supplies(f))) return; beginBatch(f, 0.4f + 0.1f * f.hands); break;
    case A_TEND: job = 2; play(f.kind == WEED ? M_POUR : M_DIAL); return;
    case A_BRING: job = 1; play(f.kind == WEED ? M_TRIM : M_CRACK); return;
    case A_BRING_CREW: bringIn(f, 0.25f + 0.1f * f.hands); return;
    case A_TAKE: take(f); break;
    case A_HIRE: if (!wallet::pay(hireFee(f))) return; snprintf(b, sizeof b, "%s STARTS TODAY", HANDS[f.kind][f.hands]); f.hands++; if (f.hands == 1) f.payDay = day; say(b); break;
    case A_BIG: if (!wallet::pay(f.price / 2)) return; f.big = true; say("HALF AS MUCH AGAIN FROM EVERY BATCH"); break;
    case A_SEC: if (!wallet::pay(f.price / 4)) return; f.sec = true; say("LET THEM TRY THAT DOOR NOW"); break;
    case A_LEAVE: mode = M_OFF; return;
    }
    fill(); cur = std::max(0, std::min(cur, (int)rows.size() - 1)); settle();
}
static void open(int i) { at_ = i; mode = M_ROOM; cur = 0; inT = 0; T = 0; sayT = 0; fill(); settle(); audio::ui(1); }

void updateModal(const Input &in, float dt) {
    dt = clampf(dt, 0.001f, 0.05f); T += dt; inT += dt; mt += dt; if (sayT > 0) sayT -= dt; if (denyT > 0) denyT -= dt; if (shoutT > 0) shoutT -= dt;
    if (mode == M_ROOM) {
        static float rep = 0; int mv = in.pressed & B_UP ? -1 : in.pressed & B_DOWN ? 1 : 0, n = (int)rows.size();
        if (fabsf(in.ly) > 0.6f) { if ((rep -= dt) <= 0) { mv = in.ly > 0 ? 1 : -1; rep = 0.2f; } } else rep = 0;
        if (mv && n) { cur = (cur + mv + n) % n; audio::ui(0); }
        if (in.pressed & B_CROSS) choose(); else if (in.pressed & (B_CIRCLE | B_START)) { mode = M_OFF; audio::ui(2); }
        return;
    }
    if (mode == M_DONE) { if (mt > 0.7f && (in.pressed & (B_CROSS | B_CIRCLE))) { mode = M_ROOM; cur = 0; take(F[at_]); fill(); } return; }
    bool quit = (in.pressed & B_CIRCLE) != 0;   // walk off halfway: you keep what you've managed
    if (mode == M_POUR) {
        pr.v += (in.lx * 460 - pr.v) * clampf(5 * dt, 0, 1); pr.x = clampf(pr.x + pr.v * dt, 70, 890); pr.pour = (in.held & (B_R | B_CROSS)) != 0 && mt > 0.3f;
        int under = -1; for (int i = 0; i < 6; i++) if (fabsf(pr.x + 44 - (130 + i * 140)) < 44) under = i;
        if (pr.pour && under >= 0) { float &q = pr.fill[under], was = q; q = std::min(1.15f, q + 0.62f * dt); if (was < 0.7f && q >= 0.7f) { yell("STOP!", rgb(130, 255, 140)); audio::ui(0); } if (was < 0.9f && q >= 0.9f) { yell("TOO MUCH!", rgb(255, 100, 90)); audio::ui(2); } }
        bool all = true; float s = 0; for (float q : pr.fill) { all = all && q >= 0.7f; s += q >= 0.7f && q <= 0.9f ? 1 : q < 0.7f ? q / 0.7f * 0.6f : 0.35f; }
        if (all && !pr.pour) pr.hold += dt; if (pr.hold > 0.5f || mt > 26 || quit) finish(s / 6);
    } else if (mode == M_TRIM) {
        tr.r -= tr.sp * dt; if (tr.flash > 0) tr.flash -= dt; int b = in.pressed & B_TRIANGLE ? 0 : in.pressed & B_SQUARE ? 1 : in.pressed & B_CROSS ? 2 : -1; bool judged = false;
        if (b >= 0 && mt > 0.2f) { float off = fabsf(tr.r - 34); judged = true; if (b != tr.btn || off > 24) { yell("SNAG!", rgb(255, 100, 90)); audio::ui(2); } else { bool p = off < 9; tr.score += p ? 1 : 0.65f; tr.hit = true; tr.flash = 0.25f; yell(p ? "PERFECT!" : "SNIP!", p ? rgb(255, 225, 80) : rgb(150, 255, 150)); audio::ui(p ? 1 : 0); } }
        else if (tr.r < 8) { judged = true; yell("TOO SLOW!", rgb(255, 100, 90)); audio::ui(2); }
        if (quit) finish(tr.score / 10); else if (judged) { if (tr.n >= 10) finish(tr.score / 10); else nextBud(); }
    } else if (mode == M_DIAL) {
        if (dl.boom > 0) { if ((dl.boom -= dt) <= 0) finish(0.1f); return; }
        float push = sinf(mt * 1.7f) * 0.9f + sinf(mt * 3.1f + 1) * 0.7f + sinf(mt * 0.6f) * 0.5f;
        dl.v += (in.lx * 5.2f + push * (1.f + mt * 0.06f)) * dt; dl.v *= 1 - clampf(2.2f * dt, 0, 1); dl.n += dl.v * dt; if (dl.n < -1) { dl.n = -1; dl.v = 0.2f; } if (dl.n > 1) { dl.n = 1; dl.v = -0.2f; }
        dl.z = 0.55f * sinf(mt * 0.55f); bool in_ = fabsf(dl.n - dl.z) < 0.24f; if (mt < 1) return;
        if (in_) { dl.prog += dt / 10; dl.heat = std::max(0.f, dl.heat - 0.22f * dt); } else { dl.heat += 0.27f * dt; dl.out += dt; }
        if (dl.heat >= 1) { dl.boom = 1.2f; yell("BOOM!", rgb(255, 160, 50)); audio::explosion(P.x, P.z); shakeCamera(0.5f); return; }
        if (dl.prog >= 1 || quit) { float s = clampf(dl.prog, 0, 1) - dl.out * 0.06f; if (quit || job == 2) finish(s); else { play(M_SEQ); score = s; } }
    } else if (mode == M_SEQ) {
        sq.t += dt; if (sq.litT > 0 && (sq.litT -= dt) <= 0) sq.lit = -1;
        if (quit) { finish(score * 0.5f + sq.round / 3.f * 0.5f); return; }
        if (sq.show) { int k = (int)floorf(sq.t / 0.5f); if (k >= sq.len) { sq.show = false; sq.pos = 0; sq.lit = -1; } else if (k >= 0) { int l = sq.t - k * 0.5f < 0.34f ? sq.seq[k] : -1; if (l != sq.lit && l >= 0) audio::ui(0); sq.lit = l; } return; }
        int d = in.pressed & (B_UP | B_TRIANGLE) ? 0 : in.pressed & B_RIGHT ? 1 : in.pressed & (B_DOWN | B_CROSS) ? 2 : in.pressed & (B_LEFT | B_SQUARE) ? 3 : -1;
        float m = in.lx * in.lx + in.ly * in.ly; if (m < 0.1f) sq.stickUp = true; else if (m > 0.5f && sq.stickUp) { sq.stickUp = false; d = fabsf(in.lx) > fabsf(in.ly) ? (in.lx > 0 ? 1 : 3) : (in.ly > 0 ? 2 : 0); }
        if (d < 0) return; sq.lit = d; sq.litT = 0.2f;
        if (d != sq.seq[sq.pos]) { sq.slips++; yell("WRONG VALVE!", rgb(255, 100, 90)); audio::ui(2); shakeCamera(0.15f); sq.show = true; sq.t = -0.7f; sq.lit = -1; if (sq.slips >= 3) finish(score * 0.5f); return; }
        audio::ui(1); if (++sq.pos >= sq.len) { sq.round++; if (sq.round >= 3) { finish(score * 0.6f + 0.4f * (1 - sq.slips * 0.3f)); return; } yell("NICE.", rgb(150, 255, 150)); sq.len++; for (int &i : sq.seq) i = rand() & 3; sq.show = true; sq.t = -0.8f; }
    } else if (mode == M_CRACK) {
        ck.p = 0.5f - 0.5f * cosf(mt * ck.sp * 2.2f); if (ck.shake > 0) ck.shake -= dt;
        if (quit) { finish(ck.score / 4); return; }
        if (ck.n >= 4) { if (ck.shake <= 0) finish(ck.score / 4); return; }
        if ((in.pressed & B_CROSS) && mt > 0.25f && ck.shake <= 0) { float s = clampf(1 - (fabsf(ck.p - 0.86f) - 0.07f) / 0.5f, 0.1f, 1); ck.hits[ck.n++] = s; ck.score += s; ck.shake = 0.45f; ck.sp += 0.3f; shakeCamera(0.2f); audio::punch(true, P.x, P.z); yell(s > 0.95f ? "SMASH!" : s > 0.6f ? "CRACK!" : "TINK.", s > 0.95f ? rgb(255, 225, 80) : s > 0.6f ? rgb(150, 235, 255) : rgb(190, 190, 200)); }
    }
}

// ---------------------------------------------------------------- pictures
static void ib(float x, float y, float w, float h, RGB c, float e = 4) { rect2D(x - e, y - e, w + 2 * e, h + 2 * e, hud::INK); rect2D(x, y, w, h, c); }
static void iq(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, RGB c, float e = 3.5f) {   // an inked quad: grown about its middle
    float mx = (x0 + x1 + x2 + x3) / 4, my = (y0 + y1 + y2 + y3) / 4; auto g = [&](float &x, float &y) { float dx = x - mx, dy = y - my, l = sqrtf(dx * dx + dy * dy) + 1e-3f; x += dx / l * e * 1.3f; y += dy / l * e * 1.3f; };
    float a[8] = {x0, y0, x1, y1, x2, y2, x3, y3}; for (int i = 0; i < 4; i++) g(a[i * 2], a[i * 2 + 1]);
    hud::quad2D(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], hud::INK, 255); hud::quad2D(x0, y0, x1, y1, x2, y2, x3, y3, c, 255);
}
static void ic(float x, float y, float r, RGB c, float e = 3.5f, int n = 20) { circle2D(x, y, r + e, hud::INK, 255, n); circle2D(x, y, r, c, 255, n); }
static void leaf(float x, float y, float a, float l, float w, RGB c, float e) {   // one blade
    float s = sinf(a), k = -cosf(a), px = -k * w, py = s * w, mx = x + s * l * 0.45f, my = y + k * l * 0.45f;
    if (e > 0) hud::quad2D(x - s * e, y - k * e, mx + px * (1 + e / w), my + py * (1 + e / w), x + s * (l + e * 2), y + k * (l + e * 2), mx - px * (1 + e / w), my - py * (1 + e / w), hud::INK, 255);
    else hud::quad2D(x, y, mx + px, my + py, x + s * l, y + k * l, mx - px, my - py, c, 255);
}
static void plant(float x, float y, float g, float s, float ph, bool sick) {   // g 0..1.  A cartoon houseplant with ideas above its station
    if (g <= 0) { circle2D(x, y - 2, 4 * s, rgb(70, 48, 34), 255, 8); return; }
    float sway = sinf(T * 1.3f + ph) * 0.05f, H = (18 + 105 * g) * s; RGB a = sick ? rgb(176, 168, 70) : rgb(70, 176, 74), b = sick ? rgb(206, 196, 96) : rgb(122, 220, 96); int tiers = 1 + (int)(g * 3.99f);
    auto at = [&](float t, float &ox, float &oy) { ox = x + sinf(sway * 3) * H * t * t * 0.4f; oy = y - H * t; };
    float tx, ty; at(1, tx, ty); hud::quad2D(x - 4 * s, y, x + 4 * s, y, tx + 3 * s, ty, tx - 3 * s, ty, hud::INK, 255); hud::quad2D(x - 2 * s, y, x + 2 * s, y, tx + s, ty, tx - s, ty, a, 255);
    for (int pass = 0; pass < 2; pass++) for (int t = 0; t < tiers; t++) {
        float k = (t + 1.f) / tiers, ox, oy, L = (20 + 34 * g) * s * (1.15f - 0.5f * k); at(k * 0.95f, ox, oy); static const float A[] = {-1.75f, -1.1f, -0.5f, 0.5f, 1.1f, 1.75f, 0};
        for (int i = 0; i < 7; i++) if (i < 6 || t == tiers - 1) leaf(ox, oy, A[i] + sway * (2 + t) + (t & 1 ? 0.12f : -0.08f), L * (i == 6 ? 1 : 1 - 0.1f * fabsf(A[i])), 5.5f * s, i & 1 ? a : b, pass ? 0 : 2.6f * s);
    }
    if (g > 0.72f) for (int t = 0; t < tiers; t++) { float k = (t + 1.f) / tiers, ox, oy; at(k, ox, oy); float r = (g - 0.6f) * 22 * s * (0.75f + 0.25f * k); ic(ox, oy - r * 0.6f, r, rgb(172, 226, 112), 2.5f * s, 12); circle2D(ox - r * 0.3f, oy - r, r * 0.35f, rgb(236, 170, 90), 255, 8); circle2D(ox + r * 0.35f, oy - r * 0.4f, r * 0.28f, rgb(236, 170, 90), 255, 8); }
}
static void pot(float x, float y, float s, RGB c) { iq(x - 34 * s, y, x + 34 * s, y, x + 25 * s, y + 48 * s, x - 25 * s, y + 48 * s, c); rect2D(x - 38 * s, y - 6 * s, 76 * s, 13 * s, hud::INK); rect2D(x - 35 * s, y - 3 * s, 70 * s, 7 * s, shade(c, 1.2f)); }
static void hand(float x, float y, float s, int kind, int who, bool busy) {   // hired help, from the front
    float b = sinf(T * (busy ? 5 : 2) + who * 2) * 3 * s; static const RGB SK[] = {rgb(238, 190, 150), rgb(150, 100, 70), rgb(222, 170, 130)}; RGB sk = SK[who % 3], su = kind == LAB ? rgb(250, 214, 60) : who == 0 ? rgb(80, 120, 190) : who == 1 ? rgb(200, 80, 70) : rgb(120, 90, 160);
    float w = kind == WEED && who == 0 ? 1.35f : kind == WEED && who == 1 ? 0.8f : 1, h = kind == WEED && who == 1 ? 0.78f : 1;   // big, little, no relation
    iq(x - 17 * s * w, y - 44 * s * h, x - 3 * s, y - 44 * s * h, x - 4 * s, y, x - 18 * s * w, y, rgb(48, 44, 70)); iq(x + 3 * s, y - 44 * s * h, x + 17 * s * w, y - 44 * s * h, x + 18 * s * w, y, x + 4 * s, y, rgb(48, 44, 70));
    float ty = y - 102 * s * h + b * 0.4f; iq(x - 26 * s * w, ty + 24 * s, x - 36 * s * w, ty + 50 * s + b, x - 26 * s * w, ty + 56 * s + b, x - 16 * s * w, ty + 34 * s, su); iq(x + 26 * s * w, ty + 24 * s, x + 36 * s * w, ty + 50 * s - b, x + 26 * s * w, ty + 56 * s - b, x + 16 * s * w, ty + 34 * s, su);
    iq(x - 25 * s * w, ty + 12 * s, x + 25 * s * w, ty + 12 * s, x + 20 * s * w, y - 40 * s * h, x - 20 * s * w, y - 40 * s * h, su); if (kind == WEED) iq(x - 14 * s * w, ty + 28 * s, x + 14 * s * w, ty + 28 * s, x + 16 * s * w, y - 34 * s * h, x - 16 * s * w, y - 34 * s * h, rgb(96, 170, 96), 2);
    float hy = ty - 6 * s;
    if (kind == LAB) { ic(x, hy, 23 * s, su); hud::panel2D(x - 16 * s, hy - 9 * s, 32 * s, 17 * s, 0, hud::INK, 255); rect2D(x - 13 * s, hy - 6 * s, 26 * s, 11 * s, rgb(120, 220, 240)); rect2D(x - 10 * s, hy - 5 * s, 6 * s, 4 * s, rgb(255, 255, 255)); ic(x, hy + 14 * s, 6 * s, rgb(90, 90, 104), 2.5f, 10); if (who == 2) { ic(x - 4 * s, hy - 26 * s, 9 * s, rgb(214, 210, 220), 3, 12); } }
    else { ic(x, hy, 19 * s, sk); rect2D(x - 9 * s, hy - 3 * s, 5 * s, 6 * s, hud::INK); rect2D(x + 4 * s, hy - 3 * s, 5 * s, 6 * s, hud::INK); rect2D(x - 7 * s, hy + 8 * s, 14 * s, 3 * s, hud::INK); iq(x - 19 * s, hy - 16 * s, x + 19 * s, hy - 16 * s, x + 21 * s, hy - 6 * s, x - 21 * s, hy - 6 * s, rgb(70, 160, 80), 2.5f); }
}
static void room(const Front &f, bool dim) {
    float W = SCREEN_W, H = SCREEN_H, g = grown(f); static const int LX[] = {130, 330, 530, 730, 900};
    if (f.kind == WEED) {
        rect2D(0, 0, W, H, rgb(74, 52, 112)); for (int r = 0; r < 8; r++) for (int i = 0; i < 11; i++) if ((r * 7 + i * 5) % 4 != 0) rect2D(i * 96 - (r & 1) * 48 + 3, r * 44 + 3, 90, 38, (r + i) % 3 ? rgb(82, 60, 122) : rgb(90, 66, 132));   // brick
        rect2D(0, 346, W, 6, hud::INK); rect2D(0, 352, W, 192, rgb(52, 40, 70)); for (int i = 0; i < 12; i++) hud::quad2D(480 + (i - 6) * 96, 352, 484 + (i - 6) * 96, 352, 486 + (i - 6) * 210, H, 478 + (i - 6) * 210, H, rgb(42, 32, 58), 255);
        ib(26, 112, 92, 118, rgb(250, 240, 210)); text2D(36, 122, "FERNS", 2.1f, rgb(60, 140, 70), 255, 0, false); text2D(36, 144, "ONLY", 2.1f, rgb(60, 140, 70), 255, 0, false); plant(72, 220, 0.35f, 0.7f, 2, false);   // the alibi
        for (int i = 0; i < 4; i++) { float x = LX[i]; hud::quad2D(x - 56, 62, x + 56, 62, x + 112, 352, x - 112, 352, rgb(255, 120, 230), (uint8_t)(34 + 6 * sinf(T * 7 + i))); rect2D(x - 34, 0, 3, 50, hud::INK); rect2D(x + 31, 0, 3, 50, hud::INK); ib(x - 58, 48, 116, 14, rgb(255, 170, 240)); }
        for (int i = 0; i < 6; i++) { float x = 92 + i * 104.f; ib(x - 46, 338, 92, 10, rgb(140, 96, 66), 3); if (f.owned) { pot(x, 296, 0.78f, rgb(206, 104, 70)); if (f.stage != EMPTY) plant(x, 292, std::max(0.06f, g * (0.9f + 0.1f * ((i * 37) % 3))), 0.95f, i * 1.7f, f.asked && !f.tended); } }
    } else {
        rect2D(0, 0, W, H, rgb(44, 92, 104)); for (int r = 0; r < 7; r++) for (int i = 0; i < 17; i++) rect2D(i * 58 + 2, r * 50 + 2, 54, 46, (r * 3 + i * 5) % 7 ? rgb(66, 124, 134) : rgb(80, 140, 146));   // tiles
        rect2D(0, 346, W, 6, hud::INK); rect2D(0, 352, W, 192, rgb(54, 60, 76)); for (int r = 0; r < 3; r++) rect2D(0, 380 + r * 56, W, 3, rgb(44, 50, 64));
        ib(28, 108, 118, 66, rgb(250, 240, 210)); text2D(38, 118, "DAYS SINCE", 1.8f, rgb(40, 40, 60), 255, 0, false); text2D(38, 136, "LAST ACCIDENT", 1.35f, rgb(40, 40, 60), 255, 0, false); { char b[4]; snprintf(b, sizeof b, "%d", day % 3); text2D(80, 151, b, 2.6f, rgb(220, 40, 50), 255, 0, false); }
        ib(0, 34, W, 16, rgb(150, 156, 170)); for (int i = 0; i < 3; i++) {   // three tanks on the pipe
            float x = 210 + i * 180.f, lv = !f.owned ? 0.1f : f.stage == EMPTY ? 0.15f : 0.35f + 0.5f * g; ib(x - 8, 50, 16, 76, rgb(150, 156, 170)); ib(x - 60, 122, 120, 210, rgb(196, 226, 232), 5); RGB lq = f.asked && !f.tended ? rgb(255, 130, 90) : rgb(70, 190, 250); rect2D(x - 60, 122 + 210 * (1 - lv), 120, 210 * lv, lq);
            if (f.stage != EMPTY) for (int k = 0; k < 9; k++) { float q = fmodf(T * (0.25f + k * 0.03f) + k * 0.31f + i * 0.2f, 1), yy = 330 - q * 200 * lv; circle2D(x - 46 + (k * 53 + i * 17) % 92, yy, 3 + k % 4, rgb(200, 240, 255), 190, 10); }
            rect2D(x - 50, 130, 10, 190, rgb(255, 255, 255), 90); ib(x - 66, 114, 132, 12, rgb(110, 116, 132)); ib(x - 66, 330, 132, 12, rgb(110, 116, 132)); }
        for (int i = 0; i < 2; i++) { float x = 58 + i * 34.f, y = 270 + i * 24.f; ib(x - 28, y, 56, 76, rgb(240, 190, 40)); rect2D(x - 28, y + 22, 56, 4, hud::INK); rect2D(x - 28, y + 50, 56, 4, hud::INK); }
    }
    static const float WX[] = {250, 440, 100}; if (f.owned) for (int i = 0; i < f.hands; i++) hand(WX[i], 440 + (i == 2 ? 22 : 0), 1.12f, f.kind, i, f.stage == GROWING);
    if (f.stock) { int n = std::min(6, 1 + f.stock / 8); for (int i = 0; i < n; i++) { float x = 520 + (i % 3) * 32 - (i / 3) * -16, y = 420 - (i / 3) * 26; ib(x, y, 28, 22, f.kind == WEED ? rgb(120, 190, 100) : rgb(130, 220, 250), 3); rect2D(x, y + 9, 28, 4, rgb(255, 255, 255), 130); } }
    if (dim) rect2D(0, 0, W, H, rgb(14, 8, 30), 170);
}
static void title(const char *t, RGB c) { float w = textWidth(t, 3.2f) + 54; hud::slant2D(30, 22, w, 46, 12, hud::INK, 255); hud::slant2D(34, 26, w - 8, 38, 12, c, 255); text2D(56, 34, t, 3.2f, hud::INK, 255, 0.12f, false); }
static void shoutDraw(float x, float y) { if (shoutT <= 0) return; float k = 1 - shoutT / 0.8f, s = 5.2f * (0.7f + 0.3f * hud::easeBack(clampf(k * 5, 0, 1))); hud::comicText(x - textWidth(shout, s) / 2, y - 26 * k, shout, s, shoutC, (uint8_t)(255 * clampf(shoutT / 0.25f, 0, 1)), 0.18f, true); }
static void arcBand(float cx, float cy, float r0, float r1, float a0, float a1, RGB c) { int n = std::max(2, (int)((a1 - a0) / 0.07f)); for (int i = 0; i < n; i++) { float p = a0 + (a1 - a0) * i / n, q = a0 + (a1 - a0) * (i + 1) / n; hud::quad2D(cx + sinf(p) * r0, cy - cosf(p) * r0, cx + sinf(p) * r1, cy - cosf(p) * r1, cx + sinf(q) * r1, cy - cosf(q) * r1, cx + sinf(q) * r0, cy - cosf(q) * r0, c, 255); } }
static void timeBar(float k) { rect2D(330, 34, 300, 12, hud::INK); rect2D(333, 37, 294 * clampf(k, 0, 1), 6, k < 0.25f ? rgb(255, 80, 90) : rgb(255, 90, 180)); }

void draw() {
    if (!active()) return; const Front &f = F[at_]; RGB ac = accent(f.kind); char b[96]; begin2D();
    if (mode == M_ROOM || mode == M_DONE) {
        room(f, mode == M_DONE); title(f.name, ac); text2D(58, 76, f.street, 1.8f, rgb(255, 255, 255));
    }
    if (mode == M_ROOM) {
        // status, bottom left
        rect2D(0, 474, SCREEN_W, 70, rgb(16, 11, 30), 225); float g = grown(f); const char *st = !f.owned ? "FOR SALE" : f.stage == EMPTY ? "EMPTY" : f.stage == READY ? "READY TO BRING IN" : f.asked && !f.tended ? (f.kind == WEED ? "GETTING THIRSTY" : "RUNNING HOT") : f.kind == WEED ? "GROWING" : "BUBBLING";
        text2D(30, 486, st, 2.6f, f.asked && !f.tended && f.stage == GROWING ? rgb(255, 150, 90) : rgb(255, 255, 255), 255, 0, false);
        if (!f.owned) { snprintf(b, sizeof b, "UP TO %d %s EVERY %d HOURS, WORTH ABOUT %s", most(f), what(f), f.kind == WEED ? 30 : 24, mon(most(f) * econ::GOODS[good(f)].base)); text2D(30, 514, b, 1.8f, rgb(190, 184, 215), 255, 0, false); }
        else if (f.stage != EMPTY) {
            rect2D(30, 514, 264, 14, hud::INK); rect2D(33, 517, 258 * g, 8, ac); if (f.stage == GROWING) { int m = (int)std::max(0.f, f.t1 - gm()); snprintf(b, sizeof b, "%dH %02dM", m / 60, m % 60); text2D(304, 513, b, 2, rgb(255, 255, 255), 255, 0, false); }
            text2D(420, 486, "QUALITY", 1.6f, rgb(170, 164, 200), 255, 0, false); for (int i = 0; i < 5; i++) star2D(430 + i * 24, 518, 10, f.qual * 5 > i + 0.4f ? rgb(255, 215, 70) : rgb(70, 62, 96), 255);
        } else { snprintf(b, sizeof b, "%d ON THE PAYROLL, $%d A DAY", f.hands, f.hands * wage(f)); text2D(30, 514, f.hands ? b : "NOBODY ON THE PAYROLL", 1.8f, rgb(190, 184, 215), 255, 0, false); }
        // the list, right: plain dark plate, one bright row
        float x = 572, w = 366, rh = 44, h = rows.size() * rh + 16, y = 92, in = hud::easeOut(inT / 0.25f); x += (1 - in) * 420;
        rect2D(x, y, w, h, rgb(16, 11, 30), 225); rect2D(x, y, 5, h, ac);
        for (size_t i = 0; i < rows.size(); i++) { bool s = (int)i == cur; Row &r = rows[i]; float ry = y + 8 + i * rh, sh = s && denyT > 0 ? sinf(denyT * 60) * 5 : 0; if (s) { rect2D(x + 10 + sh, ry, w - 18, rh - 4, r.on ? ac : rgb(110, 102, 134)); }
            RGB c = s ? hud::INK : r.on ? rgb(255, 255, 255) : rgb(122, 114, 146); float rw = textWidth(r.right, 1.7f), ls = std::min(2.1f, (w - 52 - rw) / textWidth(r.label, 1)); text2D(x + 20 + sh, ry + 20 - 3.5f * ls, r.label, ls, c, 255, 0, false); text2D(x + w - 18 - rw + sh, ry + 14, r.right, 1.7f, s ? hud::INK : r.on ? ac : c, 255, 0, false); }
        hud::drawPrompt(SCREEN_W - 24, 500, "X: SELECT   O: LEAVE", 2.1f, 255, 2);
        if (sayT > 0) { float a = clampf(sayT / 0.3f, 0, 1), s = std::min(2.2f, 500 / textWidth(say_, 1)), tw = textWidth(say_, s); hud::panel2D(30, 432, tw + 30, 32, 6, rgb(255, 255, 255), (uint8_t)(240 * a)); text2D(45, 448 - 3.5f * s, say_, s, hud::INK, (uint8_t)(255 * a), 0, false); }
        end2D(); return;
    }
    if (mode == M_DONE) {
        float k = hud::easeBack(clampf(mt / 0.35f, 0, 1)), w = 480, h = 250, x = 480 - w / 2, y = 150 + (1 - k) * 80; hud::panel2D(x, y, w, h, 0, rgb(20, 14, 38), 245); rect2D(x, y, w, 6, ac);
        const char *t = f.kind == WEED ? "CROP'S IN" : "BATCH DONE"; hud::comicText(480 - textWidth(t, 4.6f) / 2, y + 26, t, 4.6f, ac, 255, 0.15f, true);
        int n = (int)(got * clampf(mt / 0.8f, 0, 1)); snprintf(b, sizeof b, "%d %s", n, what(f)); text2D(480 - textWidth(b, 5) / 2, y + 84, b, 5, rgb(255, 255, 255)); for (int i = 0; i < 5; i++) star2D(400 + i * 40, y + 150, 17, score * 5 > i + 0.4f ? rgb(255, 215, 70) : rgb(70, 62, 96), 255);
        snprintf(b, sizeof b, "WORTH ABOUT %s ON THE STREET", mon(got * econ::GOODS[good(f)].base)); text2D(480 - textWidth(b, 2.1f) / 2, y + 184, b, 2.1f, rgb(140, 240, 140), 255, 0, false); if (mt > 0.7f) hud::drawPrompt(480, y + 214, "X: BAG IT UP", 2.2f, 255, 1); end2D(); return;
    }
    room(f, true); const char *pt = "";
    if (mode == M_POUR) {
        title(job == 2 ? "WATER THEM" : "PLANT + WATER", ac); timeBar(1 - mt / 26); pt = "R: POUR   O: ENOUGH";
        for (int i = 0; i < 6; i++) {
            float x = 130 + i * 140.f, y = 330, q = pr.fill[i]; ib(x - 48, y, 96, 130, rgb(52, 44, 74), 5); rect2D(x - 48, y + 130 * (1 - std::min(1.f, q)), 96, 130 * std::min(1.f, q), q > 0.9f ? rgb(230, 100, 90) : q >= 0.7f ? rgb(100, 220, 130) : rgb(80, 170, 250));
            rect2D(x - 48, y + 130 * 0.1f, 96, 130 * 0.2f, rgb(120, 255, 140), 70); rect2D(x - 48, y + 13, 96, 3, rgb(150, 255, 160)); rect2D(x - 48, y + 39, 96, 3, rgb(150, 255, 160)); rect2D(x - 58, y - 12, 116, 14, hud::INK); rect2D(x - 54, y - 9, 108, 8, rgb(206, 104, 70)); plant(x, y - 9, job == 2 ? 0.5f + 0.1f * q : 0.05f + 0.13f * q, 0.9f, i * 1.3f, job == 2 && q < 0.7f); }
        float cx = pr.x, cy = 168, tl = pr.pour ? 26 : 0;   // the can
        if (pr.pour) for (int k = 0; k < 10; k++) { float q = fmodf(mt * 2.4f + k * 0.1f, 1); circle2D(cx + 44 + sinf(k * 9.f) * 5, cy + 34 + q * 130, 5 - q * 2, rgb(130, 210, 255), 255, 8); }
        iq(cx + 6, cy + 4 + tl * 0.4f, cx + 50, cy + 14 + tl, cx + 44, cy + 26 + tl, cx + 6, cy + 24 + tl * 0.4f, rgb(230, 70, 90)); iq(cx - 62, cy - 30 - tl * 0.6f, cx + 6, cy - 22, cx + 10, cy + 38, cx - 58, cy + 34 - tl * 0.4f, rgb(240, 84, 104)); arcBand(cx - 30, cy - 28 - tl * 0.4f, 22, 32, -1.4f, 1.4f, hud::INK); arcBand(cx - 30, cy - 28 - tl * 0.4f, 25, 29, -1.3f, 1.3f, rgb(255, 180, 190));
        shoutDraw(480, 108);
    } else if (mode == M_TRIM) {
        title("TRIM IT", ac); pot(480, 440, 2.0f, rgb(206, 104, 70)); plant(480, 432, 1, 2.35f, 0, false); snprintf(b, sizeof b, "%d/10", std::min(10, tr.n)); text2D(SCREEN_W - 30 - textWidth(b, 4), 28, b, 4, rgb(255, 255, 255));
        static const int G[] = {hud::BG_TRI, hud::BG_SQ, hud::BG_CROSS}; float r = std::max(6.f, tr.r); circle2D(tr.x, tr.y, 38, hud::INK, 255, 28); circle2D(tr.x, tr.y, 34, rgb(26, 20, 46), 255, 28); arcBand(tr.x, tr.y, r - 8, r + 3, 0, 2 * PI, hud::INK); arcBand(tr.x, tr.y, r - 5, r, 0, 2 * PI, fabsf(tr.r - 34) < 9 ? rgb(255, 230, 90) : fabsf(tr.r - 34) < 24 ? rgb(150, 255, 150) : rgb(255, 90, 180)); hud::buttonGlyph(tr.x - 4.6f * 5, tr.y, G[tr.btn], 5, 255);
        pt = "PRESS THE BUTTON AS THE RING CLOSES   O: ENOUGH"; shoutDraw(480, 90);
    } else if (mode == M_DIAL) {
        title(job == 2 ? "CALM IT DOWN" : "HOLD IT STEADY", ac); float cx = 480, cy = 380, R = 190, sp = 1.35f, sh = dl.heat > 0.6f ? sinf(mt * 70) * 5 * (dl.heat - 0.5f) : 0; cx += sh; bool in_ = fabsf(dl.n - dl.z) < 0.24f;
        circle2D(cx, cy, 34, hud::INK, 255, 24); arcBand(cx, cy, R - 46, R + 8, -sp - 0.05f, sp + 0.05f, hud::INK); arcBand(cx, cy, R - 38, R, -sp, sp, rgb(58, 48, 84)); arcBand(cx, cy, R - 38, R, std::max(-sp, (dl.z - 0.24f) * sp), std::min(sp, (dl.z + 0.24f) * sp), in_ ? rgb(120, 255, 150) : rgb(255, 90, 180));
        float a = dl.n * sp, s = sinf(a), c = -cosf(a); hud::quad2D(cx - c * 12, cy + s * 12, cx + s * (R + 16), cy + c * (R + 16), cx + s * (R + 16), cy + c * (R + 16), cx + c * 12, cy - s * 12, hud::INK, 255); hud::quad2D(cx - c * 7, cy + s * 7, cx + s * (R + 6), cy + c * (R + 6), cx + s * (R + 6), cy + c * (R + 6), cx + c * 7, cy - s * 7, rgb(255, 255, 255), 255); ic(cx, cy, 20, ac);
        rect2D(280, 440, 400, 22, hud::INK); rect2D(284, 444, 392 * clampf(dl.prog, 0, 1), 14, ac); text2D(280, 418, "NEARLY THERE", 1.7f, rgb(210, 204, 235), 255, 0, false);
        rect2D(842, 120, 34, 300, hud::INK); rect2D(847, 125 + 290 * (1 - clampf(dl.heat, 0, 1)), 24, 290 * clampf(dl.heat, 0, 1), dl.heat > 0.6f ? rgb(255, 70, 60) : rgb(255, 180, 60)); text2D(859 - textWidth("HEAT", 2) / 2, 430, "HEAT", 2, rgb(255, 255, 255));
        if (dl.boom > 0) { float k = 1 - dl.boom / 1.2f; for (int i = 0; i < 12; i++) { float q = i * 0.52f, rr = 60 + 240 * hud::easeOut(k * 2); circle2D(480 + sinf(q) * rr, 270 + cosf(q) * rr * 0.7f, 70 * (1 - k * 0.6f), i & 1 ? rgb(255, 150, 40) : rgb(90, 80, 96), 255, 18); } star2D(480, 270, 190 * hud::easeBack(clampf(k * 3, 0, 1)), rgb(255, 225, 80), 255); }
        pt = "KEEP THE NEEDLE IN THE BAND WITH THE LEFT STICK   O: LEAVE IT"; shoutDraw(480, 108);
    } else if (mode == M_SEQ) {
        title("VALVES, IN ORDER", ac); static const float X[] = {0, 150, 0, -150}, Y[] = {-120, 0, 120, 0}; static const RGB C[] = {rgb(90, 230, 130), rgb(255, 90, 100), rgb(90, 170, 255), rgb(255, 210, 70)};
        for (int i = 0; i < 4; i++) { float x = 480 + X[i], y = 276 + Y[i]; hud::quad2D(480 - (i & 1 ? 0 : 9), 276 - (i & 1 ? 9 : 0), 480 + (i & 1 ? 0 : 9), 276 + (i & 1 ? 9 : 0), x + (i & 1 ? 0 : 9), y + (i & 1 ? 9 : 0), x - (i & 1 ? 0 : 9), y - (i & 1 ? 9 : 0), rgb(150, 156, 170), 255); }
        for (int i = 0; i < 4; i++) { float x = 480 + X[i], y = 276 + Y[i], l = sq.lit == i ? 1.f : 0.f, a = l * 0.6f; if (l) circle2D(x, y, 72, C[i], 90, 28); ic(x, y, 52, l ? C[i] : shade(C[i], 0.42f), 6, 28); for (int k = 0; k < 4; k++) { float q = a + k * PI / 2; iq(x + sinf(q) * 14 - cosf(q) * 5, y - cosf(q) * 14 - sinf(q) * 5, x + sinf(q) * 42 - cosf(q) * 5, y - cosf(q) * 42 - sinf(q) * 5, x + sinf(q) * 42 + cosf(q) * 5, y - cosf(q) * 42 + sinf(q) * 5, x + sinf(q) * 14 + cosf(q) * 5, y - cosf(q) * 14 + sinf(q) * 5, l ? rgb(255, 255, 255) : rgb(180, 176, 196), 2); } ic(x, y, 13, rgb(235, 232, 245), 3, 14); }
        const char *t = sq.show ? "WATCH..." : "NOW YOU"; text2D(480 - textWidth(t, 3) / 2, 466, t, 3, sq.show ? rgb(255, 210, 90) : rgb(255, 255, 255)); for (int i = 0; i < 3; i++) ic(830 + i * 36, 48, 11, i < sq.round ? ac : rgb(60, 52, 84), 3, 14);
        pt = "DPAD: TURN A VALVE   O: LEAVE IT"; shoutDraw(480, 108);
    } else if (mode == M_CRACK) {
        title("BREAK IT UP", ac); float sh = ck.shake > 0.25f ? sinf(mt * 90) * 6 : 0; iq(200 + sh, 250, 650 + sh, 250, 700 + sh, 450, 150 + sh, 450, rgb(130, 136, 152), 6); RGB cr = rgb(110, 214, 250); hud::quad2D(222 + sh, 262, 628 + sh, 262, 672 + sh, 436, 178 + sh, 436, cr, 255);
        for (int i = 0; i < 26; i++) { float u = (i * 37 % 100) / 100.f, v = (i * 61 % 100) / 100.f, x = 200 + sh + 40 + u * 390, y = 274 + v * 140, r = 10 + i % 4 * 5; hud::quad2D(x, y - r, x + r * 1.3f, y, x, y + r * 0.7f, x - r, y + 2, i % 3 ? rgb(170, 236, 255) : rgb(228, 250, 255), 255); }
        for (int n = 0; n < ck.n; n++) { float ox = 270 + n * 100 + sh, oy = 330 + (n & 1) * 40; int arms = 3 + (int)(ck.hits[n] * 5); for (int k = 0; k < arms; k++) { float a = k * 2 * PI / arms + n, l = 34 + 46 * ck.hits[n], mx = ox + sinf(a + 0.2f) * l * 0.5f, my = oy - cosf(a + 0.2f) * l * 0.34f; hud::quad2D(ox - 4, oy, ox + 4, oy, mx + 3, my, mx - 3, my, hud::INK, 255); hud::quad2D(mx - 3, my, mx + 3, my, ox + sinf(a) * l, oy - cosf(a) * l * 0.66f, ox + sinf(a) * l, oy - cosf(a) * l * 0.66f, hud::INK, 255); } }
        float hx = 300 + std::min(3, ck.n) * 100.f, down = ck.shake > 0 ? 1 : 0, a = down ? 0.1f : -0.5f - 0.5f * ck.p, px = hx + 170, py = down ? 330 : 250; float s = sinf(a - PI / 2), c = -cosf(a - PI / 2); (void)down;   // the hammer
        iq(px - c * 7, py + s * 7, px + s * 150 - c * 7, py + c * 150 + s * 7, px + s * 150 + c * 7, py + c * 150 - s * 7, px + c * 7, py - s * 7, rgb(190, 130, 80)); { float mx = px + s * 160, my = py + c * 160; iq(mx - s * 26 - c * 52, my - c * 26 + s * 52, mx + s * 26 - c * 52, my + c * 26 + s * 52, mx + s * 26 + c * 52, my + c * 26 - s * 52, mx - s * 26 + c * 52, my - c * 26 - s * 52, rgb(90, 94, 112), 5); }
        rect2D(800, 120, 44, 330, hud::INK); rect2D(805, 125, 34, 320, rgb(58, 48, 84)); rect2D(805, 125 + 320 * (1 - 0.93f), 34, 320 * 0.14f, rgb(120, 255, 150)); rect2D(792, 125 + 320 * (1 - ck.p) - 6, 60, 12, hud::INK); rect2D(796, 125 + 320 * (1 - ck.p) - 3, 52, 6, rgb(255, 255, 255)); snprintf(b, sizeof b, "%d/4", ck.n); text2D(822 - textWidth(b, 2.6f) / 2, 462, b, 2.6f, rgb(255, 255, 255));
        pt = "X: SWING IN THE GREEN   O: ENOUGH"; shoutDraw(430, 150);
    }
    rect2D(0, SCREEN_H - 48, SCREEN_W, 48, rgb(16, 11, 30), 225); hud::drawPrompt(SCREEN_W - 24, SCREEN_H - 32, pt, 2.1f, 255, 2); end2D();
}

// ---------------------------------------------------------------- out in the world
static int raid = -1, raidLeft = 0; static float raidEnd = 0, raidCool = 0; static bool raidLive = false, raidPin = false;
static void raidOver(bool won) {
    Front &f = F[raid]; for (auto &p : peds::list) if (p.post == -4 && p.state != PED_DEAD) { p.post = -1; p.alert = false; }
    char b[72]; if (won) { saved_++; int n = 600 + 200 * raidLeft; wallet::earn(n); snprintf(b, sizeof b, "SHOP'S SAFE. THEY DROPPED +$%d", n); if (P.car < 0) playerEmote(EM_CHEER); }
    else { int l = (f.stock + 1) / 2; f.stock -= l; if (f.stage != EMPTY) f.qual *= 0.6f; snprintf(b, sizeof b, "LOST: THEY WRECKED %s", f.name); }
    showPopup(b); if (raidPin) ui::waypoint = false; raidPin = raidLive = false; raid = -1; raidCool = gm() + 1440;
}
static void startRaid(int i) {
    raid = i; raidEnd = gm() + 200; raidLive = false; raidLeft = 4; char b[72]; snprintf(b, sizeof b, "ATTENTION: %s IS GETTING HIT", F[i].name); showPopup(b); showPopup("GET THERE BEFORE THEY CLEAN YOU OUT"); audio::popup();
    if (!ui::waypoint) { ui::waypoint = raidPin = true; ui::wpX = F[i].x; ui::wpZ = F[i].z; }
}
void init() {
    for (int i = 0; i < NF; i++) for (int k = 0; k < 24 && !F[i].ok; k++) {
        float a = k * 2.4f, r = k * 14.f, x, z, h; if (!act::shopSpot(F[i].sx + cosf(a) * r, F[i].sz + sinf(a) * r, x, z, h) || biz::doorNear(x, z, 9)) continue; bool clash = false;
        for (int j = 0; j < i; j++) clash |= dist(x, z, F[j].x, F[j].z) < 60; for (auto &hs : prop::houses) clash |= dist(x, z, hs.x, hs.z) < 12; for (auto &d : econ::dealers) clash |= dist(x, z, d.x, d.z) < 9; for (auto &s : prop::sprays) clash |= dist(x, z, s.x, s.z) < 14; if (clash) continue;
        F[i].x = x; F[i].z = z; F[i].h = h; F[i].ok = true;
    }
}
static int here() { for (int i = 0; i < NF; i++) if (F[i].ok && act::near(F[i].x, F[i].z, 2.6f)) return i; return -1; }
bool update(float dt, const Input &in, bool busy) {
    float now = gm(); char b[80];
    for (int i = 0; i < NF; i++) {
        Front &f = F[i]; if (!f.owned) continue;
        while (f.payDay < day) { f.payDay++; if (!f.hands) continue; if (!wallet::pay(f.hands * wage(f))) { f.hands--; snprintf(b, sizeof b, "NOT PAID: %s QUIT", HANDS[f.kind][f.hands]); showPopup(b); } }
        if (f.stage != GROWING) continue;
        if (!f.asked && grown(f) >= 0.5f) { f.asked = true; if (f.hands) { f.tended = true; f.qual = std::min(1.f, f.qual + 0.05f * f.hands); } else { snprintf(b, sizeof b, "%s: THE PLANTS NEED WATER", f.name); showPopup(b); } }
        if (now >= f.t1) { f.stage = READY; if (!f.tended) f.qual *= 0.65f; snprintf(b, sizeof b, f.kind == WEED ? "%s: CROP'S READY" : "%s: BATCH IS READY", f.name); showPopup(b); audio::popup(); }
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
        Front &f = F[i]; if (!f.ok || !act::visible(f.x, f.z)) continue; RGB c = raid == i ? rgb(255, 70, 60) : f.owned ? accent(f.kind) : rgb(255, 210, 60); act::ring(f.x, f.z, 2.4f * (0.85f + 0.15f * sinf(t * 4)), c); float y = world::height(f.x, f.z) + 2.7f + sinf(t * 2) * 0.2f, a = t * 1.4f; MeshBuilder &m = act::mesh();
        if (f.kind == WEED) { m.cylinder({f.x, y - 0.5f, f.z}, 0.34f, 0.24f, 0.45f, 8, rgb(206, 104, 70)); for (int k = 0; k < 3; k++) { m.obox({f.x, y + 0.15f + k * 0.28f, f.z}, 0.95f - k * 0.25f, 0.09f, 0.16f, a + k * 1.05f, rgb(80, 190, 80)); m.obox({f.x, y + 0.15f + k * 0.28f, f.z}, 0.16f, 0.09f, 0.95f - k * 0.25f, a + k * 1.05f, rgb(110, 214, 96)); } }
        else { m.cylinder({f.x, y - 0.5f, f.z}, 0.5f, 0.3f, 0.6f, 10, rgb(90, 210, 250)); m.cylinder({f.x, y + 0.1f, f.z}, 0.14f, 0.14f, 0.55f, 8, rgb(220, 244, 250)); m.cylinder({f.x, y + 0.62f, f.z}, 0.2f, 0.2f, 0.1f, 8, rgb(255, 255, 255)); }
        if (f.owned && (f.stage == READY || f.stock || raid == i)) act::column(f.x, f.z, 0.9f, 8, c, 150);
    }
}
void blips(BlipFn fn) { for (auto &f : F) if (f.ok) fn(f.x, f.z, !f.owned ? rgb(255, 210, 60) : f.stage == READY || f.stock ? rgb(255, 255, 255) : accent(f.kind), f.kind == WEED ? "F" : "L"); }
int markers(float *xz, RGB *col, int max) { if (raid < 0 || max < 1) return 0; xz[0] = F[raid].x; xz[1] = F[raid].z; col[0] = rgb(255, 70, 60); return 1; }
void hud() {
    if (raid < 0) return; char b[72]; int s = (int)std::max(0.f, raidEnd - gm()); if (raidLive) { int n = 0; for (auto &p : peds::list) if (p.post == -4 && p.state != PED_DEAD) n++; snprintf(b, sizeof b, "CLEAR THEM OUT   %d LEFT", n); } else snprintf(b, sizeof b, "DEFEND %s   %d:%02d", F[raid].name, s / 60, s % 60);
    float w = textWidth(b, 2.2f) + 44, x = SCREEN_W / 2 - w / 2; hud::panel2D(x, 14, w, 36, 8, rgb(24, 18, 44), 225); hud::slant2D(x, 14, 8, 36, 8, rgb(255, 70, 60), 255); text2D(x + 24, 24, b, 2.2f, rgb(255, 255, 255), 255, 0, false);
}
bool raiding() { return raid >= 0; }
int count() { return NF; }
// a line for the phone: what each place is up to
bool line(int i, char *l, int ln, char *r, int rn, RGB &c) {
    if (i < 0 || i >= NF) return false; Front &f = F[i]; snprintf(l, ln, "%s", f.name); c = f.owned ? accent(f.kind) : rgb(150, 142, 180);
    if (!f.owned) snprintf(r, rn, "%s", mon(f.price)); else if (f.stock) snprintf(r, rn, "%d %s TO COLLECT", f.stock, what(f)); else if (f.stage == READY) snprintf(r, rn, "READY"); else if (f.stage == GROWING) { int m = (int)std::max(0.f, f.t1 - gm()); snprintf(r, rn, f.asked && !f.tended ? "NEEDS YOU  %dH %02dM" : "%dH %02dM LEFT", m / 60, m % 60); } else snprintf(r, rn, "EMPTY"); return true;
}
bool spot(int i, float &x, float &z) { if (i < 0 || i >= NF || !F[i].ok) return false; x = F[i].x; z = F[i].z; return true; }
void stats(char out[][48], int &n) { int o = 0; for (auto &f : F) o += f.owned; snprintf(out[n++], 48, "FRONTS: %d/%d   UNITS MADE: %d", o, NF, made); }
void save(ByteW &w) {
    w.put((int)NF); for (auto &f : F) { w.put((uint8_t)(f.owned | f.big << 1 | f.sec << 2 | f.tended << 3 | f.asked << 4)); w.put((uint8_t)f.stage); w.put((uint8_t)f.hands); w.put(f.stock); w.put(f.payDay); w.put(f.t0); w.put(f.t1); w.put(f.qual); }
    w.put(made); w.put(saved_); w.put((int)econ::NDEALERS); for (int i = 0; i < econ::NDEALERS; i++) { w.put(econ::glut[i]); } w.put(econ::glutDay);
}
void load(ByteR &r) {
    int n = r.get<int>(); if (!r.ok || n < 0 || n > 64) return; float now = gm(); (void)now;
    for (int i = 0; i < n && r.ok; i++) { uint8_t b = r.get<uint8_t>(), s = r.get<uint8_t>(), h = r.get<uint8_t>(); int st = r.get<int>(), pd = r.get<int>(); float a = r.get<float>(), c = r.get<float>(), q = r.get<float>(); if (!r.ok || i >= NF) continue; Front &f = F[i]; f.owned = b & 1; f.big = b & 2; f.sec = b & 4; f.tended = b & 8; f.asked = b & 16; f.stage = s > READY ? EMPTY : s; f.hands = std::min<int>(h, 3); f.stock = std::max(0, st); f.payDay = pd; f.t0 = a; f.t1 = c; f.qual = clampf(q, 0, 1); }
    int m = r.get<int>(), sv = r.get<int>(); if (r.ok) { made = m; saved_ = sv; } int nd = r.get<int>(); for (int i = 0; i < nd && r.ok && i < 4096; i++) { float g = r.get<float>(); if (r.ok && i < econ::NDEALERS) econ::glut[i] = g; } int gd = r.get<int>(); if (r.ok) econ::glutDay = gd;
}
bool debug(const char *s) {
    int a; float q; if (sscanf(s, "goto front %d", &a) == 1 && a >= 0 && a < NF) { if (F[a].ok) debugTeleport(F[a].x, F[a].z); return true; }
    if (sscanf(s, "front open %d", &a) == 1 && a >= 0 && a < NF) { open(a); return true; }
    if (sscanf(s, "front own %d", &a) == 1 && a >= 0 && a < NF) { F[a].owned = true; F[a].payDay = day; return true; }
    if (sscanf(s, "front hands %d", &a) == 1) { F[at_].hands = a; fill(); return true; }
    if (sscanf(s, "front grow %f", &q) == 1) { Front &f = F[at_]; f.stage = GROWING; f.t0 = gm() - q * 1000; f.t1 = f.t0 + 1000; f.qual = 0.8f; f.asked = q > 0.5f; f.tended = f.hands > 0; fill(); return true; }
    if (sscanf(s, "front play %d", &a) == 1) { job = a == M_TRIM || a == M_CRACK; F[at_].stage = job ? READY : EMPTY; if (job) F[at_].qual = 0.8f; play(a); return true; }
    if (!strcmp(s, "front raid")) { for (int i = 0; i < NF; i++) if (F[i].owned) { startRaid(i); break; } return true; }
    if (!strcmp(s, "front stat")) { for (auto &f : F) printf("FRONT %s ok %d own %d stage %d g %.2f q %.2f hands %d stock %d at %.0f,%.0f\n", f.name, f.ok, f.owned, f.stage, grown(f), f.qual, f.hands, f.stock, f.x, f.z); printf("FRONTS mode %d raid %d live %d money %d weed %d crystal %d\n", mode, raid, raidLive, money, econ::have(6), econ::have(7)); fflush(stdout); return true; }
    if (!strcmp(s, "front kill")) { for (auto &p : peds::list) if (p.post == -4) p.state = PED_DEAD; return true; }
    return false;
}
}
