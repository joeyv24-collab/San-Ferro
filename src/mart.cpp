// The corner shop. The page is a shelf and a rack of scratch cards; a card is scratched for real, with a finger on the screen or a
// coin on the left stick. What a card pays is settled the moment it's bought, from the tables in ODDS, and the printed numbers are
// then made to fit it: "mart sim" checks both the return and that reading the card by its own rules always gives the same prize.
#include "mart.h"
#include "texts.h"
#include "hud.h"
#include "audio.h"
#include <time.h>
namespace mart {
using hud::INK; using hud::CREAM; using hud::ORANGE;
static const char *mon(int n) { static char o[8][16]; static int k = 0; char *b = o[k = (k + 1) & 7]; if (n >= 1000) snprintf(b, 16, "$%d,%03d", n / 1000, n % 1000); else snprintf(b, 16, "$%d", n); return b; }

// ---------------------------------------------------------------- the stock
struct Good { const char *name, *line; int price, heal; };
enum { G_TREMOR = 5, G_KIT, G_MASK, NGOODS };
static const Good GOODS[NGOODS] = {
    {"FOG PUFFS", "Mostly air. Locally sourced air.", 4, 15},
    {"SEAL BAR", "Milk chocolate. Barks when you open it.", 3, 10},
    {"HOT DOG, PROBABLY", "It's been going round since Tuesday.", 6, 30},
    {"BRIDGE WATER", "From under the bridge. That's the whole recipe.", 2, 8},
    {"SOURDOUGHNUT", "The starter is 170 years old. So is this one.", 5, 22},
    {"TREMOR", "Energy drink. 7.1 on the caffeine scale.", 8, 0},
    {"WALK IT OFF", "First aid kit. Two plasters and some advice.", 40, 999},
    {"A MASK", "\"For dust, officer.\" Goes on from the weapons page.", 60, 0}};

struct Tier { int prize, per; };   // per million cards
struct Kind { const char *name, *rule; int price, stock, zx, zy, zw, zh; Tier odds[6]; RGB foil, theme; };
enum { PELICAN, FOGBANK, LANDLORD, BIGONE, CRABS, PARKED, NKIND };   // new ones go on the end: saves count them in this order
static const int ORDER[NKIND] = {PELICAN, CRABS, FOGBANK, PARKED, LANDLORD, BIGONE};   // on the rack: cheapest first
static int placeOf(int k) { for (int i = 0; i < NKIND; i++) if (ORDER[i] == k) return i; return 0; }
static const Kind KIND[NKIND] = {
    {"LUCKY PELICAN", "Find the pelican, win the prize.", 5, 5, 20, 164, 588, 220, {{5, 170000}, {10, 90000}, {20, 32000}, {50, 8000}, {250, 1000}, {5000, 90}}, {186, 206, 210}, {38, 150, 164}},
    {"FOG BANK", "Match three amounts, win that amount.", 20, 4, 114, 134, 392, 236, {{20, 182000}, {40, 77000}, {100, 17000}, {500, 2500}, {1000, 500}, {10000, 380}}, {190, 196, 206}, {70, 98, 134}},
    {"BEAT THE LANDLORD", "Any number higher than his wins its prize.", 50, 3, 8, 176, 604, 132, {{50, 190000}, {100, 85000}, {250, 20000}, {1000, 2200}, {15000, 640}, {0, 0}}, {214, 190, 134}, {96, 142, 110}},
    {"THE BIG ONE", "Match a lucky number, win its prize. Find the fault line: jackpot.", 100, 2, 14, 24, 594, 346, {{100, 200000}, {200, 82000}, {500, 20000}, {2500, 2000}, {25000, 800}, {0, 0}}, {212, 150, 108}, {40, 32, 28}},
    {"CRABS AGAIN", "Three crabs in a row, any way, wins the prize. See a doctor.", 10, 5, 36, 108, 556, 284, {{10, 170000}, {20, 85000}, {50, 28000}, {100, 8000}, {500, 900}, {7500, 130}}, {204, 186, 160}, {206, 84, 52}},
    {"DOUBLE PARKED", "Two matching fines and you win it, times whatever's in the clamp.", 30, 3, 30, 146, 560, 212, {{30, 180000}, {60, 80000}, {150, 22000}, {300, 8000}, {1500, 1400}, {20000, 150}}, {178, 190, 200}, {58, 76, 96}}};
static const int FINES[12] = {10, 15, 20, 30, 50, 60, 75, 100, 150, 300, 500, 2000}, TIMES[5] = {1, 2, 3, 5, 10};
static const int ROWS[8][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}};   // three in a row
static int topPrize(int k) { int m = 0; for (auto &t : KIND[k].odds) m = std::max(m, t.prize); return m; }

// how a store's rack stands today. A few of each, then it's tomorrow's problem
struct Rack { int store, day, left[NKIND]; };
static std::vector<Rack> racks; static int nBought = 0, nSpent = 0, nWon = 0, nBest = 0, nCold = 0, coldSpent = 0; static uint64_t seed = 0;
static uint32_t rn() { if (!seed) seed = plat_fixed_step() ? 0x5AFE25ull * 0x9E3779B97F4A7C15ull : ((uint64_t)time(0) << 20) ^ (uint64_t)rand() ^ 0x9E3779B97F4A7C15ull; seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return (uint32_t)((seed * 0x2545F4914F6CDD1Dull) >> 32); }
static int rn(int n) { return (int)(((uint64_t)rn() * (uint32_t)n) >> 32); }
static Rack &rackAt(int store) {
    for (auto &r : racks) if (r.store == store) { if (r.day != day) { r.day = day; for (int k = 0; k < NKIND; k++) r.left[k] = KIND[k].stock; } return r; }
    Rack r; r.store = store; r.day = day; for (int k = 0; k < NKIND; k++) r.left[k] = KIND[k].stock; racks.push_back(r); return racks.back();
}

// ---------------------------------------------------------------- a card
enum { S_PEL, S_FISH, S_BOOT, S_CAN, S_CRAB, S_GULL, NSYM };
static const int CRACK = 99;
struct Spot { float x, y, w, h, r; int val, amt; bool key, open, clean; float left, pop; };   // x, y: the middle. val: a symbol or a number, amt: money printed there
struct Card { int kind, prize, n; Spot s[12]; };
static int drawPrize(int k) { int t = rn(1000000); for (auto &o : KIND[k].odds) { if (t < o.per) return o.prize; t -= o.per; } return 0; }
static int anyAmount(int k) { int n = 0; while (n < 6 && KIND[k].odds[n].prize) n++; return KIND[k].odds[rn(n)].prize; }
static int split(int k, int prize, int *o) {   // one big prize, or a few that add up to it
    if (rn(100) < 45) switch (k * 100000 + prize) {
        case 200100: o[0] = o[1] = 50; return 2; case 200250: o[0] = o[1] = 100; o[2] = 50; return 3;
        case 300200: o[0] = o[1] = 100; return 2; case 300500: o[0] = o[1] = 200; o[2] = 100; return 3; }
    o[0] = prize; return 1;
}
static void shuffle(Spot *s, int n) { for (int i = n - 1; i > 0; i--) { int j = rn(i + 1); std::swap(s[i].val, s[j].val); std::swap(s[i].amt, s[j].amt); } }
static void print(Card &c, int k, int prize) {   // lay the card out, then make the numbers tell the truth
    c.kind = k; c.prize = prize; c.n = 0; auto add = [&](float x, float y, float w, float h, float r) { Spot &s = c.s[c.n++]; s = {x, y, w, h, r, 0, 0, false, false, false, 1, 0}; };
    int w[4], nw = prize ? split(k, prize, w) : 0;
    if (k == PELICAN) {
        for (int i = 0; i < 6; i++) add(80 + i % 3 * 116, 224 + i / 3 * 108, 88, 88, 44);
        add(502, 340, 164, 50, 6); for (int i = 0; i < 6; i++) c.s[i].val = 1 + rn(NSYM - 1); if (prize) c.s[rn(6)].val = S_PEL; c.s[6].amt = prize ? prize : anyAmount(k);
    } else if (k == FOGBANK) {
        for (int i = 0; i < 9; i++) add(181 + i % 3 * 129, 174 + i / 3 * 75, 112, 58, 8);
        int used[6] = {0}; for (int i = 0; i < 9; i++) { if (prize && i < 3) { c.s[i].amt = prize; continue; } int j; do j = rn(6); while (used[j] >= 2 || KIND[k].odds[j].prize == prize); used[j]++; c.s[i].amt = KIND[k].odds[j].prize; } shuffle(c.s, 9);
    } else if (k == LANDLORD) {
        int his = 12 + rn(20); for (int i = 0; i < 6; i++) add(60 + i * 100, 242, 82, 112, 6);
        c.s[0].val = his; for (int i = 1; i < 6; i++) { bool win = i <= nw; c.s[i].val = win ? his + 1 + rn(39 - his) : 1 + rn(his - 1); c.s[i].amt = win ? w[i - 1] : anyAmount(k); } shuffle(c.s + 1, 5);
    } else if (k == CRABS) {
        for (int i = 0; i < 9; i++) add(84 + i % 3 * 96, 156 + i / 3 * 94, 86, 86, 10); add(476, 354, 214, 52, 6); c.s[9].amt = prize ? prize : anyAmount(k);
        for (;;) {   // a loser is all near misses: plenty of crabs, never three in a line. A winner has one line and only one
            for (int i = 0; i < 9; i++) { int v; do v = 1 + rn(NSYM - 1); while (v == S_CRAB); c.s[i].val = v; } const int line = prize ? rn(8) : -1; if (prize) for (int i : ROWS[line]) c.s[i].val = S_CRAB; for (int n = prize ? rn(3) : 5 + rn(3); n > 0; n--) c.s[rn(9)].val = S_CRAB;
            int lines = 0; for (auto &r : ROWS) lines += c.s[r[0]].val == S_CRAB && c.s[r[1]].val == S_CRAB && c.s[r[2]].val == S_CRAB; if (lines == (prize ? 1 : 0)) break;
        }
    } else if (k == PARKED) {
        for (int i = 0; i < 6; i++) add(96 + i % 3 * 136, 198 + i / 3 * 110, 120, 90, 6); add(520, 252, 104, 104, 52); int fine = 0, times = TIMES[rn(5)];
        if (prize) { int f[60], m[60], n = 0; for (int a : FINES) for (int b : TIMES) if (a * b == prize) { f[n] = a; m[n] = b; n++; } const int q = rn(n); fine = f[q]; times = m[q]; }
        int bag[12]; for (int i = 0; i < 12; i++) bag[i] = FINES[i]; for (int i = 11; i > 0; i--) std::swap(bag[i], bag[rn(i + 1)]); int at = 0; for (int i = 0; i < 6; i++) { if (prize && i < 2) { c.s[i].amt = fine; continue; } if (prize && bag[at] == fine) at++; c.s[i].amt = bag[at++]; } shuffle(c.s, 6); c.s[6].val = times;
    } else {
        add(464, 82, 66, 66, 33); add(552, 82, 66, 66, 33); for (int i = 0; i < 8; i++) add(86 + i % 4 * 149.3f, 200 + i / 4 * 112, 132, 96, 8);
        int no[10]; for (int i = 0; i < 10; i++) { bool ok; do { no[i] = 1 + rn(49); ok = true; for (int j = 0; j < i; j++) ok = ok && no[j] != no[i]; } while (!ok); c.s[i].val = no[i]; if (i > 1) c.s[i].amt = anyAmount(k); }
        if (prize == topPrize(k)) { c.s[2].val = CRACK; c.s[2].amt = prize; } else for (int i = 0; i < nw; i++) { c.s[2 + i].val = no[(i + no[9]) & 1]; c.s[2 + i].amt = w[i]; } shuffle(c.s + 2, 8);
    }
}
static int judge(Card &c) {   // read it the way anyone would, and mark what won
    int sum = 0; if (c.kind == PELICAN) { for (int i = 0; i < 6; i++) if (c.s[i].val == S_PEL) { c.s[i].key = c.s[6].key = true; sum = c.s[6].amt; } }
    else if (c.kind == FOGBANK) { for (int i = 0; i < 9; i++) { int n = 0; for (int j = 0; j < 9; j++) n += c.s[j].amt == c.s[i].amt; if (n >= 3) { c.s[i].key = true; sum = c.s[i].amt; } } }
    else if (c.kind == LANDLORD) { for (int i = 1; i < 6; i++) if (c.s[i].val > c.s[0].val) { c.s[i].key = true; sum += c.s[i].amt; } }
    else if (c.kind == CRABS) { for (auto &r : ROWS) if (c.s[r[0]].val == S_CRAB && c.s[r[1]].val == S_CRAB && c.s[r[2]].val == S_CRAB) { for (int i : r) c.s[i].key = true; c.s[9].key = true; sum = c.s[9].amt; } }
    else if (c.kind == PARKED) { for (int i = 0; i < 6; i++) for (int j = i + 1; j < 6; j++) if (c.s[i].amt == c.s[j].amt) { c.s[i].key = c.s[j].key = c.s[6].key = true; sum = c.s[i].amt * c.s[6].val; } }
    else for (int i = 2; i < 10; i++) for (int j = 0; j < 2; j++) if (c.s[i].val == c.s[j].val || (!j && c.s[i].val == CRACK)) { c.s[i].key = true; if (c.s[i].val != CRACK) c.s[j].key = true; sum += c.s[i].amt; }
    return sum;
}

// ---------------------------------------------------------------- the pen: everything's drawn in its own units, then placed and scaled
static float ox = 0, oy = 0, ks = 1, T = 0; static uint8_t A = 255;
static void pen(float x, float y, float s, uint8_t a = 255) { ox = x; oy = y; ks = s; A = a; }
static uint8_t al(int a) { return (uint8_t)(a * A / 255); }
static void R(float x, float y, float w, float h, RGB c, int a = 255) { rect2D(ox + x * ks, oy + y * ks, w * ks, h * ks, c, al(a)); }
static void D(float x, float y, float w, float h, float r, RGB c, int a = 255) { hud::round2D(ox + x * ks, oy + y * ks, w * ks, h * ks, r * ks, c, al(a)); }
static void C(float x, float y, float r, RGB c, int a = 255) { circle2D(ox + x * ks, oy + y * ks, r * ks, c, al(a), r * ks > 30 ? 40 : r * ks > 10 ? 24 : 12); }
static void Q(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, RGB c, int a = 255) { hud::quad2D(ox + x0 * ks, oy + y0 * ks, ox + x1 * ks, oy + y1 * ks, ox + x2 * ks, oy + y2 * ks, ox + x3 * ks, oy + y3 * ks, c, al(a)); }
static void V(float x, float y, float w, float h, RGB t, RGB b) {   // a rect that runs from one colour to another
    Vtx v[6]; float X[4] = {x, x + w, x + w, x}, Y[4] = {y, y, y + h, y + h}; int k = 0; for (int i : {0, 1, 2, 0, 2, 3}) { RGB c = i < 2 ? t : b; v[k++] = {ox + X[i] * ks, oy + Y[i] * ks, 0, 0, 0, c.r, c.g, c.b, A}; } drawArrays(v, 6);
}
static void VR(float x, float y, float w, float h, float r, RGB t, RGB b) {   // the same with round corners, for the face of a card
    Vtx v[126]; int k = 0; float yy[21], in[21]; for (int i = 0; i <= 20; i++) { float d = i <= 10 ? r * (1 - cosf(i * PI / 20)) : r * (1 - cosf((20 - i) * PI / 20)); yy[i] = i <= 10 ? d : h - d; float q = 1 - d / r; in[i] = r * (1 - sqrtf(std::max(0.f, 1 - q * q))); }
    for (int i = 0; i < 20; i++) { RGB c0 = mix(t, b, yy[i] / h), c1 = mix(t, b, yy[i + 1] / h); auto P = [&](int j, bool rt, RGB c) { v[k++] = {ox + (rt ? x + w - in[j] : x + in[j]) * ks, oy + (y + yy[j]) * ks, 0, 0, 0, c.r, c.g, c.b, A}; }; P(i, false, c0); P(i, true, c0); P(i + 1, true, c1); P(i, false, c0); P(i + 1, true, c1); P(i + 1, false, c1); } drawArrays(v, k);
}
static void E(float x, float y, float rx, float ry, RGB c, int a = 255, float ang = 0) {   // an oval, tipped over if you like
    Vtx v[28 * 3]; int n = rx * ks > 9 ? 28 : 12, k = 0; float ca = cosf(ang), sa = sinf(ang); auto P2 = [&](float q) { float u = cosf(q) * rx, w = sinf(q) * ry; return Vtx{ox + (x + u * ca - w * sa) * ks, oy + (y + u * sa + w * ca) * ks, 0, 0, 0, c.r, c.g, c.b, al(a)}; };
    Vtx m = P2(0); m.x = ox + x * ks; m.y = oy + y * ks; for (int i = 0; i < n; i++) { v[k++] = m; v[k++] = P2(i * 2 * PI / n); v[k++] = P2((i + 1) * 2 * PI / n); } drawArrays(v, k);
}
static void L(float x0, float y0, float x1, float y1, float t, RGB c, int a = 255) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy) + 1e-4f, nx = -dy / l * t / 2, ny = dx / l * t / 2; Q(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c, a); }
static void W(float x, float y, const char *s, float sz, RGB c, int a = 255, bool ink = false, float skew = 0) { if (sz * ks > 0.75f) text2D(ox + x * ks, oy + y * ks, s, sz * ks, c, al(a), skew, ink); }
static void WC(float x, float y, const char *s, float sz, RGB c, int a = 255, bool ink = false) { W(x - textWidth(s, sz) / 2, y, s, sz, c, a, ink); }
static void title(float x, float y, const char *s, float sz, RGB c) { hud::comicText(ox + x * ks, oy + y * ks, s, sz * ks, c, A, 0.12f, true); }

// ---------------------------------------------------------------- the shelf
static void product(int g) {   // stands on (0, 0), about 60 wide and 76 tall
    RGB w = rgb(255, 255, 255); E(0, -1, 30, 5, rgb(0, 0, 0), 90);
    switch (g) {
    case 0: {   // a pillow bag, mostly air
        RGB b = rgb(126, 160, 182), d = rgb(84, 114, 138); D(-25, -70, 50, 69, 9, b); D(-25, -30, 50, 29, 9, d); R(-23, -71, 46, 8, rgb(196, 214, 224)); R(-23, -8, 46, 8, rgb(196, 214, 224)); for (int i = 0; i < 9; i++) { R(-22 + i * 5.1f, -70, 1.4f, 6, d, 150); R(-22 + i * 5.1f, -7, 1.4f, 6, d, 150); }
        C(-11, -40, 9, w); C(0, -45, 11, w); C(12, -40, 8, w); R(-12, -41, 25, 10, w); WC(0, -61, "FOG", 1.7f, w, 255, true); WC(0, -27, "PUFFS", 1.35f, w); E(-6, -14, 7, 5, rgb(250, 226, 160), 255, 0.4f); E(7, -13, 7, 4.5f, rgb(255, 238, 186), 255, -0.3f); Q(-21, -62, -16, -62, -18, -12, -22, -12, w, 90); } break;
    case 1: {   // chocolate, wearing half its wrapper
        RGB c = rgb(104, 60, 38), d = rgb(78, 42, 26); D(-18, -74, 36, 50, 3, d); for (int j = 0; j < 3; j++) for (int i = 0; i < 2; i++) { D(-16 + i * 17, -72 + j * 14, 15, 12, 2, c); R(-15 + i * 17, -71 + j * 14, 13, 2, rgb(146, 92, 60)); }
        Q(-20, -36, -12, -41, -14, 0, -20, 0, rgb(210, 214, 220)); Q(20, -38, 11, -42, 12, 0, 20, 0, rgb(188, 194, 202)); R(-20, -34, 40, 34, rgb(38, 132, 146)); R(-20, -34, 40, 3, rgb(120, 206, 206)); E(1, -8, 13, 6, rgb(222, 226, 230)); E(-8, -14, 6, 6, rgb(222, 226, 230)); C(-10, -15, 1.3f, INK); Q(13, -9, 19, -14, 18, -6, 13, -6, rgb(222, 226, 230)); WC(1, -30, "SEAL", 1.5f, w); } break;
    case 2: {   // turning since Tuesday
        Q(-31, -15, 31, -15, 26, 0, -26, 0, rgb(250, 244, 232)); for (int i = 0; i < 6; i++) Q(-29 + i * 10, -15, -24 + i * 10, -15, -22 + i * 8.6f, 0, -25 + i * 8.6f, 0, rgb(226, 72, 40)); D(-29, -34, 58, 20, 10, rgb(212, 150, 82)); D(-34, -38, 68, 15, 7.5f, rgb(166, 62, 42)); D(-31, -37, 62, 5, 2.5f, rgb(214, 104, 72)); D(-28, -27, 56, 14, 7, rgb(236, 182, 112)); D(-25, -26, 50, 4, 2, rgb(250, 212, 150));
        for (int i = 0; i < 9; i++) L(-26 + i * 5.8f, i & 1 ? -28 : -36, -20.2f + i * 5.8f, i & 1 ? -36 : -28, 3, rgb(255, 206, 60)); L(18, -34, 18, -72, 1.8f, rgb(222, 190, 140)); Q(18, -73, 39, -69, 39, -57, 18, -53, ORANGE); WC(28, -69, "?", 1.7f, w); for (int i = 0; i < 2; i++) { float y = fmodf(T * 11 + i * 9, 18); L(-14 + i * 14 + sinf(T * 3 + i) * 2, -42 - y, -12 + i * 14 + sinf(T * 3 + i + 1) * 2, -50 - y, 2, w, (int)(110 * (1 - y / 18))); } } break;
    case 3: {   // a bottle with the bridge on the label, and a bit of the bridge in the bottle
        RGB b = rgb(134, 204, 222); R(-7, -76, 14, 9, ORANGE); R(-7, -76, 14, 3, rgb(255, 160, 110)); R(-6, -67, 12, 6, rgb(190, 232, 240)); D(-17, -63, 34, 63, 8, b); D(-17, -26, 34, 26, 8, rgb(92, 172, 198)); R(-17, -46, 34, 27, rgb(252, 244, 226)); R(-17, -26, 34, 7, rgb(80, 150, 178));
        for (int s = -1; s <= 1; s += 2) { R(s * 8 - 1.5f, -43, 3, 22, rgb(222, 76, 36)); L(s * 8, -42, s * 17, -31, 1.4f, rgb(222, 76, 36)); L(s * 8, -42, 0, -32, 1.4f, rgb(222, 76, 36)); } R(-17, -30, 34, 2.4f, rgb(222, 76, 36)); R(-13, -59, 4, 11, w, 170); R(-13, -16, 4, 11, w, 120); C(8, -11, 1.8f, w, 170); C(4, -55, 1.5f, w, 170); } break;
    case 4: {   // bread that thinks it's a doughnut
        Q(-29, -6, 27, -9, 31, 0, -31, 0, rgb(248, 242, 230)); C(0, -34, 31, rgb(120, 70, 34)); C(0, -35, 30, rgb(190, 118, 56)); C(-1, -37, 26, rgb(218, 152, 84)); for (int i = 0; i < 5; i++) { float q = 0.5f + i * 2 * PI / 5; E(cosf(q) * 19, -36 + sinf(q) * 19, 8, 2.6f, rgb(255, 234, 190), 255, q + 1.1f); }
        C(0, -35, 11, rgb(140, 82, 40)); C(0, -34, 9.5f, rgb(52, 38, 30)); for (int i = 0; i < 16; i++) { float q = i * 2.4f, r = 13 + (i * 7) % 15; C(cosf(q) * r, -36 + sinf(q) * r, 1.1f, w, 190); } } break;
    case G_TREMOR: {   // a can with a pulse
        float s = sinf(T * 34) * (fmodf(T, 1.8f) < 0.5f ? 1.1f : 0); D(-17 + s, -74, 34, 74, 5, rgb(34, 28, 28)); R(-14 + s, -77, 28, 5, rgb(206, 210, 216)); R(-17 + s, -70, 34, 3, rgb(150, 154, 162)); R(-17 + s, -6, 34, 3, rgb(150, 154, 162)); static const float J[9] = {0, 0, -5, 9, -17, 13, -7, 2, 0}; for (int i = 0; i < 8; i++) L(-17 + s + i * 4.25f, -32 + J[i], -12.75f + s + i * 4.25f, -32 + J[i + 1], 2.6f, ORANGE);
        WC(s, -64, "7.1", 1.9f, rgb(255, 214, 90)); if (ks > 0.9f) WC(s, -15, "TREMOR", 0.95f, w); R(-14 + s, -66, 3, 56, w, 60); } break;
    case G_KIT: {   // a tin with a cross on it
        D(-13, -56, 26, 14, 5, rgb(150, 40, 28)); D(-9, -52, 18, 12, 3, rgb(58, 42, 34)); D(-31, -48, 62, 48, 6, rgb(214, 60, 38)); D(-31, -48, 62, 20, 6, rgb(238, 92, 62)); R(-31, -31, 62, 3, rgb(150, 40, 28)); C(0, -23, 16, w); R(-4, -34, 8, 22, rgb(214, 60, 38)); R(-11, -27, 22, 8, rgb(214, 60, 38)); E(19, -8, 11, 4.4f, rgb(240, 200, 158), 255, -0.5f); R(16.5f, -10.5f, 5, 5, rgb(220, 172, 128)); } break;
    default: {   // a knit cap and a bandana on a stand
        R(-3, -14, 6, 14, rgb(120, 84, 54)); D(-15, -5, 30, 5, 2, rgb(146, 104, 66)); E(0, -36, 20, 25, rgb(238, 214, 180)); E(-8, -41, 3, 2, INK); E(8, -41, 3, 2, INK); E(0, -53, 21, 17, rgb(200, 34, 40)); D(-23, -54, 46, 9, 4, rgb(150, 20, 32)); C(0, -71, 6, w); for (int i = 0; i < 6; i++) R(-17 + i * 6.4f, -53, 1.6f, 7, rgb(200, 34, 40)); Q(-20, -35, 20, -35, 9, -13, -9, -13, rgb(200, 34, 40)); Q(-9, -13, 9, -13, 1, -6, -1, -6, rgb(170, 24, 34)); for (int i = 0; i < 5; i++) C(-11 + i * 5.5f, -28 + (i & 1) * 7, 1.6f, w, 220); } break;
    }
}

// ---------------------------------------------------------------- what's printed under the foil
static void pelicanHead(float x, float y, float s) {
    float X = ox, Y = oy, K = ks; ox += x * ks; oy += y * ks; ks *= s; RGB w = rgb(255, 252, 244), g = rgb(214, 206, 190);
    Q(4, 4, 22, 4, 27, 34, 6, 34, g); Q(2, 4, 18, 4, 22, 34, 4, 34, w); C(9, -7, 17, w); Q(14, -22, 22, -28, 21, -15, 13, -12, g); Q(-2, -8, -2, 5, -46, 9, -48, 5, rgb(244, 140, 32)); Q(-2, 4, 5, 9, -8, 25, -30, 20, rgb(255, 188, 64)); Q(-2, 3, -30, 20, -46, 8, -46, 7, rgb(255, 188, 64)); L(-46, 7, -1, 1, 1.8f, rgb(196, 92, 20));
    C(4, -10, 6.4f, rgb(250, 206, 84)); C(4, -10, 4.4f, INK); C(2.6f, -11.8f, 1.5f, rgb(255, 255, 255)); ox = X; oy = Y; ks = K;
}
static void symbol(int v, float s) {   // on (0, 0), about 70 across
    float K = ks; ks *= s; RGB w = rgb(255, 255, 255);
    switch (v) {
    case S_PEL: pelicanHead(8, -1, 0.92f); break;
    case S_FISH: Q(14, 0, 32, -14, 28, 0, 32, 14, rgb(48, 120, 150)); E(-3, 0, 25, 14, rgb(70, 156, 184)); E(-3, 5, 21, 7, rgb(190, 226, 226)); Q(-8, -13, 8, -12, 12, -20, -2, -21, rgb(48, 120, 150)); C(-17, -3, 3.6f, w); C(-17.6f, -3, 1.8f, INK); for (int i = 0; i < 3; i++) L(-5 + i * 8, -5, -2 + i * 8, 4, 2, rgb(48, 120, 150)); break;
    case S_BOOT: D(-13, -30, 24, 44, 5, rgb(120, 86, 52)); D(-29, 2, 40, 19, 8, rgb(120, 86, 52)); D(-31, 16, 44, 7, 2, rgb(58, 40, 28)); R(-13, -30, 24, 7, rgb(158, 116, 74)); for (int i = 0; i < 3; i++) L(-12, -16 + i * 8, 0, -13 + i * 8, 2.4f, rgb(236, 220, 186)); E(4, -34, 5, 7, rgb(96, 160, 90), 255, 0.5f); break;
    case S_CAN: D(-15, -26, 30, 52, 5, rgb(176, 182, 190)); R(-15, -14, 30, 28, rgb(206, 92, 48)); R(-15, -14, 30, 4, rgb(240, 220, 180)); R(-15, 10, 30, 4, rgb(240, 220, 180)); E(0, -25, 15, 5, rgb(214, 218, 224)); E(0, -25, 10, 3, rgb(120, 124, 132)); Q(-2, -28, 12, -42, 18, -36, 4, -25, rgb(200, 204, 210)); R(-11, -20, 3, 40, w, 100); break;
    case S_CRAB: for (int q = -1; q <= 1; q += 2) { for (int i = 0; i < 3; i++) L(q * 14, 4 + i * 5, q * 30, 8 + i * 8, 3.4f, rgb(196, 62, 36)); L(q * 15, -4, q * 26, -16, 5, rgb(196, 62, 36)); C(q * 26, -20, 8, rgb(224, 84, 48)); Q(q * 26, -20, q * 22, -32, q * 26, -30, q * 28, -30, rgb(255, 248, 232)); L(q * 6, -8, q * 7, -18, 2.4f, rgb(196, 62, 36)); C(q * 7, -20, 4, w); C(q * 7, -20, 2, INK); } E(0, 3, 21, 14, rgb(224, 84, 48)); E(0, -2, 15, 6, rgb(246, 132, 88)); break;
    default: E(-4, 6, 24, 11, rgb(240, 240, 238), 255, -0.12f); C(18, -8, 10, rgb(240, 240, 238)); Q(26, -10, 26, -4, 39, -3, 39, -4, rgb(255, 186, 56)); C(20, -10, 2, INK); E(-10, 2, 22, 7, rgb(140, 152, 164), 255, 0.2f); Q(-28, 2, -38, 8, -30, 14, -20, 8, INK); L(-4, 16, -4, 26, 2.4f, rgb(240, 150, 40)); L(4, 16, 4, 26, 2.4f, rgb(240, 150, 40)); break;
    }
    ks = K;
}
static void crack(float x, float y, float s) { static const float P[7][2] = {{-6, -40}, {7, -22}, {-7, -10}, {10, 6}, {-3, 16}, {5, 26}, {-4, 42}}; for (int p = 0; p < 2; p++) for (int i = 0; i < 6; i++) L(x + P[i][0] * s, y + P[i][1] * s, x + P[i + 1][0] * s, y + P[i + 1][1] * s, (p ? 5 : 11) * s, p ? rgb(255, 236, 140) : ORANGE); }
static void under(const Card &c, int i, bool won) {   // one spot, scratched
    const Spot &s = c.s[i]; float p = s.pop > 0 ? 1 + 0.22f * sinf(s.pop * PI) : 1, hot = won && s.key ? 0.5f + 0.5f * sinf(T * 9 - i) : 0; char b[16]; RGB paper = won && s.key ? mix(rgb(255, 232, 130), rgb(255, 250, 214), hot) : rgb(252, 246, 230), ink = won && !s.key ? rgb(150, 136, 118) : INK, pay = won && !s.key ? rgb(150, 136, 118) : rgb(188, 58, 22);
    D(s.x - s.w / 2, s.y - s.h / 2, s.w, s.h, s.r, paper); if (won && s.key) { float g = 3 + 3 * hot; D(s.x - s.w / 2 - g, s.y - s.h / 2 - g, s.w + 2 * g, s.h + 2 * g, s.r + g, ORANGE); D(s.x - s.w / 2, s.y - s.h / 2, s.w, s.h, s.r, paper); }
    float X = ox, Y = oy, K = ks; ox += s.x * ks; oy += s.y * ks; ks *= p; auto fit = [&](const char *t, float sz, float w) { return std::min(sz, w / textWidth(t, 1)); };
    if (c.kind == PELICAN) { if (i < 6) symbol(s.val, 1); else { const char *t = mon(s.amt); float z = fit(t, 4.4f, s.w - 16); WC(0, -3.5f * z, t, z, pay); } }
    else if (c.kind == FOGBANK) { const char *t = mon(s.amt); float z = fit(t, 3.6f, s.w - 14); WC(0, -3.5f * z, t, z, won && !s.key ? ink : rgb(28, 62, 104)); }
    else if (c.kind == LANDLORD) { snprintf(b, 16, "%d", s.val); if (!i) { WC(0, -22, b, 6, rgb(176, 40, 24)); } else { WC(0, -40, b, 5.2f, ink); R(-28, 8, 56, 1.6f, rgb(206, 192, 164)); const char *t = mon(s.amt); float z = fit(t, 2.7f, s.w - 10); WC(0, 30 - 3.5f * z, t, z, pay); } }
    else if (c.kind == CRABS) { if (i < 9) symbol(s.val, 1.04f); else { const char *t = mon(s.amt); float z = fit(t, 4.6f, s.w - 16); WC(0, -3.5f * z, t, z, pay); } }
    else if (c.kind == PARKED) { if (i < 6) { WC(0, -36, "FINE", 1.5f, won && !s.key ? ink : rgb(176, 40, 24)); R(-44, -20, 88, 1.6f, rgb(206, 192, 164)); const char *t = mon(s.amt); float z = fit(t, 4.0f, s.w - 14); WC(0, 9 - 3.5f * z, t, z, ink); } else { snprintf(b, 16, "x%d", s.val); float z = fit(b, 6.4f, 78); WC(0, -3.5f * z, b, z, won && !s.key ? ink : rgb(176, 40, 24)); } }
    else if (i < 2) { snprintf(b, 16, "%d", s.val); WC(0, -14, b, 4, rgb(176, 40, 24)); }
    else { if (s.val == CRACK) crack(0, -15, 0.74f); else { snprintf(b, 16, "%d", s.val); WC(0, -36, b, 4.6f, ink); } const char *t = mon(s.amt); float z = fit(t, 2.8f, s.w - 14); WC(0, 27 - 3.5f * z, t, z, pay); }
    ox = X; oy = Y; ks = K;
}

// ---------------------------------------------------------------- the cards, 620 x 412
static void stock(RGB c) { D(8, 10, 620, 412, 14, rgb(0, 0, 0), 90); D(-3, -3, 626, 418, 16, INK); D(0, 0, 620, 412, 14, c); }
static void ribbon(float x, float y, float w, const char *t, float sz, RGB bg, RGB fg) { Q(x + 8, y, x + w + 8, y, x + w, y + 24, x, y + 24, bg); WC(x + w / 2 + 4, y + 12 - 3.5f * sz, t, sz, fg); }
static void artPelican() {
    stock(rgb(255, 196, 84)); VR(5, 5, 610, 402, 10, rgb(255, 230, 140), rgb(255, 116, 40)); for (int i = 0; i < 14; i++) { float a = 2.2f + i * 0.31f, b = a + 0.15f; if (sinf(a) < 0.93f) { float r = 430; auto X = [&](float q) { return clampf(500 + cosf(q) * r, 6, 614); }; auto Y = [&](float q) { return clampf(150 + sinf(q) * r, 6, 250); }; Q(500, 150, X(a), Y(a), X(b), Y(b), 500, 150, rgb(255, 244, 186), 120); } }
    C(500, 140, 92, rgb(255, 240, 170)); C(500, 140, 78, rgb(255, 250, 214)); E(360, 250, 90, 22, rgb(196, 112, 66)); VR(5, 250, 610, 157, 10, rgb(44, 160, 170), rgb(16, 92, 116)); V(5, 250, 610, 12, rgb(44, 160, 170), rgb(42, 155, 166)); for (int r = 0; r < 4; r++) for (int i = 0; i < 9; i++) { float x = 18 + i * 70 + (r & 1) * 34 + sinf(T * 1.3f + r) * 5, y = 262 + r * 38; if (x < 580) { L(x, y, x + 11, y - 4, 2.4f, rgb(150, 220, 218), 150); L(x + 11, y - 4, x + 24, y, 2.4f, rgb(150, 220, 218), 150); } }
    // the far shore, and a bridge that's definitely not anybody's trademark
    R(8, 238, 300, 4, rgb(206, 78, 40)); for (int i = 0; i < 2; i++) { float x = 96 + i * 130; R(x - 4, 168, 8, 84, rgb(206, 78, 40)); if (!i) for (int j = 0; j < 8; j++) { float a = j / 8.f, b = (j + 1) / 8.f; L(x + 130 * a, 170 + 64 * 4 * a * (1 - a), x + 130 * b, 170 + 64 * 4 * b * (1 - b), 2.4f, rgb(206, 78, 40)); } }
    // the bird, on its post, with your money
    R(484, 226, 40, 180, rgb(116, 74, 46)); R(484, 226, 10, 180, rgb(150, 100, 62)); R(516, 226, 8, 180, rgb(84, 52, 34)); E(504, 226, 20, 7, rgb(186, 134, 86)); RGB w = rgb(255, 252, 244), g = rgb(212, 204, 190); L(494, 206, 492, 226, 5, rgb(240, 150, 40)); L(514, 206, 516, 226, 5, rgb(240, 150, 40)); Q(538, 170, 566, 196, 552, 206, 530, 196, INK);
    E(510, 172, 38, 44, g); E(505, 170, 36, 42, w); E(528, 176, 21, 36, rgb(176, 186, 194), 255, -0.35f); E(531, 180, 14, 28, rgb(128, 142, 154), 255, -0.35f); Q(478, 100, 512, 96, 522, 150, 474, 156, w); pelicanHead(492, 84, 1.42f); C(452, 104, 15, rgb(150, 96, 24)); C(451, 103, 13, rgb(255, 214, 84)); WC(451, 96, "$", 2, rgb(150, 96, 24));
    title(24, 22, "LUCKY", 5.6f, rgb(255, 255, 255)); title(24, 74, "PELICAN", 7.2f, ORANGE); ribbon(24, 136, 318, "FIND THE PELICAN, WIN THE PRIZE", 1.75f, INK, rgb(255, 226, 132));
    for (int i = 0; i < 6; i++) { float x = 80 + i % 3 * 116, y = 224 + i / 3 * 108; C(x + 2, y + 4, 52, rgb(0, 0, 0), 70); C(x, y, 52, w); for (int q = 0; q < 4; q++) for (int j = 0; j < 4; j++) { float a = q * PI / 2 + 0.38f + j * 0.2f, b = a + 0.21f; Q(x + cosf(a) * 52, y + sinf(a) * 52, x + cosf(b) * 52, y + sinf(b) * 52, x + cosf(b) * 43, y + sinf(b) * 43, x + cosf(a) * 43, y + sinf(a) * 43, ORANGE); } C(x, y, 44.5f, rgb(20, 74, 92)); }
    D(408, 292, 188, 84, 6, rgb(70, 44, 30)); D(410, 292, 184, 80, 6, rgb(196, 142, 90)); R(414, 330, 176, 2, rgb(150, 100, 62)); C(418, 300, 2.6f, INK); C(586, 300, 2.6f, INK); WC(502, 297, "PRIZE", 1.7f, INK);
}
static void fog(float x, float y, float s, int a, float ph) { x += sinf(T * 0.5f + ph) * 9; RGB f = rgb(236, 242, 246); E(x, y, 74 * s, 15 * s, f, a); E(x - 34 * s, y - 9 * s, 34 * s, 16 * s, f, a); E(x + 20 * s, y - 14 * s, 42 * s, 20 * s, f, a); E(x + 58 * s, y - 3 * s, 30 * s, 13 * s, f, a); }
static void artFog() {
    stock(rgb(70, 98, 134)); VR(5, 5, 610, 402, 10, rgb(36, 54, 86), rgb(138, 166, 190)); for (int i = 0; i < 22; i++) { uint32_t h = act::hashi(i, 7, 3); C(12 + h % 596, 12 + (h >> 12) % 90, 1.2f, rgb(255, 250, 220), 190); } fog(92, 66, 0.9f, 90, 1); fog(520, 52, 0.8f, 90, 3);
    RGB st = rgb(224, 220, 206), sh = rgb(176, 174, 166), dk = rgb(118, 122, 128); Q(310, 10, 310, 10, 590, 82, 30, 82, dk); Q(310, 18, 310, 18, 562, 78, 58, 78, st); C(310, 54, 17, rgb(150, 96, 24)); C(310, 53, 15, rgb(255, 214, 84)); WC(310, 45, "$", 2.3f, rgb(150, 96, 24));
    R(30, 80, 560, 48, dk); R(34, 80, 552, 44, st); R(34, 80, 552, 4, rgb(248, 246, 236)); R(34, 119, 552, 5, sh); float tw = textWidth("FOG BANK", 5.2f); W(310 - tw / 2 + 2, 86, "FOG BANK", 5.2f, rgb(255, 255, 255)); W(310 - tw / 2, 84, "FOG BANK", 5.2f, rgb(36, 58, 96));
    R(44, 128, 532, 236, rgb(74, 84, 100)); R(104, 128, 412, 236, rgb(52, 60, 76)); for (int s = 0; s < 2; s++) { float x = s ? 528 : 44; R(x, 128, 48, 236, st); for (int i = 0; i < 4; i++) R(x + 7 + i * 10, 142, 4, 210, sh); R(x - 6, 128, 60, 10, st); R(x - 6, 138, 60, 3, sh); R(x - 6, 354, 60, 10, st); }
    for (int i = 0; i < 9; i++) { float x = 181 + i % 3 * 129, y = 174 + i / 3 * 75; D(x - 61, y - 34, 122, 68, 6, rgb(28, 32, 42)); D(x - 60, y - 35, 120, 67, 6, rgb(168, 176, 188)); D(x - 58, y - 32, 116, 61, 9, rgb(112, 120, 134)); }
    R(26, 364, 568, 16, st); R(26, 377, 568, 4, sh); VR(5, 381, 610, 26, 10, rgb(196, 194, 184), rgb(180, 178, 168)); R(5, 381, 610, 12, rgb(196, 194, 184)); WC(310, 387, "MATCH THREE AMOUNTS, WIN THAT AMOUNT", 1.95f, rgb(36, 58, 96)); fog(82, 370, 0.8f, 130, 0); fog(538, 366, 0.75f, 130, 2);
}
static void house(float x, int i) {   // a painted lady, 92 wide, standing on y = 372
    static const RGB BODY[6] = {{108, 100, 94}, {238, 178, 92}, {126, 176, 150}, {236, 130, 86}, {134, 178, 206}, {244, 214, 146}}, TRIM[6] = {{70, 62, 58}, {255, 246, 224}, {252, 244, 226}, {255, 240, 220}, {255, 248, 232}, {198, 92, 52}};
    RGB b = BODY[i], t = TRIM[i], d = shade(b, 0.72f); Q(x + 46, 112, x + 46, 112, x + 98, 172, x - 6, 172, INK); Q(x + 46, 119, x + 46, 119, x + 91, 170, x + 1, 170, t); Q(x + 46, 128, x + 46, 128, x + 82, 169, x + 10, 169, b); R(x, 170, 92, 202, INK); R(x + 2, 170, 88, 202, b); R(x + 2, 170, 6, 202, d); R(x + 84, 170, 6, 202, d);
    C(x + 46, 152, 9, t); C(x + 46, 152, 6.5f, rgb(60, 52, 48)); if (i) C(x + 46, 152, 6.5f, rgb(255, 226, 130)); R(x - 2, 170, 96, 6, t); for (int k = 0; k < 8; k++) R(x + 2 + k * 11.6f, 176, 5, 4, t); D(x + 1, 182, 90, 120, 8, t); D(x + 4, 185, 84, 114, 7, rgb(60, 52, 48)); R(x + 6, 305, 80, 3, t);
    R(x + 30, 312, 32, 60, t); R(x + 34, 317, 24, 55, i ? shade(TRIM[i], 0.45f) : rgb(40, 34, 32)); R(x + 38, 321, 16, 18, i ? rgb(255, 226, 130) : rgb(90, 82, 76)); C(x + 54, 348, 2, rgb(255, 214, 84)); for (int k = 0; k < 3; k++) R(x + 26 - k * 5, 360 + k * 4, 40 + k * 10, 4, k & 1 ? shade(t, 0.9f) : t); if (i) for (int k = 0; k < 2; k++) { C(x + 14 + k * 64, 364, 8, rgb(76, 128, 74)); C(x + 12 + k * 64, 360, 2.4f, ORANGE); C(x + 17 + k * 64, 363, 2.4f, rgb(255, 226, 130)); }
}
static void artLandlord() {
    stock(rgb(126, 190, 186)); VR(5, 5, 610, 402, 10, rgb(104, 178, 184), rgb(250, 228, 184)); E(196, 70, 60, 9, rgb(255, 255, 255), 110); E(560, 118, 50, 8, rgb(255, 255, 255), 110); for (int i = 0; i < 9; i++) { uint32_t h = act::hashi(i, 3, 9); float w = 34 + h % 26, x = 6 + i * 68, t = 70 + (h >> 8) % 46; R(x, 170 - t * 0.7f, std::min(w, 614 - x), 130, rgb(150, 192, 186)); if (i == 5) Q(x + 17, 34, x + 17, 34, x + 36, 170, x - 4, 170, rgb(150, 192, 186)); }
    title(24, 18, "BEAT THE", 3.4f, rgb(255, 255, 255)); title(24, 50, "LANDLORD", 6.4f, rgb(255, 206, 72));
    // the man himself: a cat, a hat, a cigar
    { float X = 516, Y = 74; Q(X - 58, Y + 60, X + 58, Y + 60, X + 38, Y + 18, X - 38, Y + 18, rgb(48, 42, 46)); Q(X - 13, Y + 20, X + 13, Y + 20, X + 5, Y + 60, X - 5, Y + 60, rgb(255, 250, 240)); Q(X - 4, Y + 24, X + 4, Y + 24, X + 6, Y + 54, X - 6, Y + 54, rgb(206, 60, 34)); RGB f = rgb(214, 132, 62), fl = rgb(250, 214, 164);
      Q(X - 36, Y - 14, X - 34, Y - 36, X - 14, Y - 22, X - 20, Y - 10, f); Q(X + 36, Y - 14, X + 34, Y - 36, X + 14, Y - 22, X + 20, Y - 10, f); E(X, Y, 39, 30, f); E(X, Y + 11, 25, 17, fl); for (int s = -1; s <= 1; s += 2) { E(X + s * 14, Y - 4, 7.5f, 5, rgb(255, 250, 226)); E(X + s * 14 - 1, Y - 3, 2.6f, 4.4f, INK); Q(X + s * 22, Y - 14, X + s * 5, Y - 8, X + s * 5, Y - 5, X + s * 22, Y - 11, rgb(120, 66, 30)); for (int k = 0; k < 2; k++) L(X + s * 18, Y + 9 + k * 5, X + s * 42, Y + 5 + k * 9, 1.4f, INK); }
      E(X, Y + 5, 5, 3.4f, rgb(120, 60, 44)); L(X, Y + 8, X - 8, Y + 14, 2, INK); L(X, Y + 8, X + 8, Y + 14, 2, INK); L(X + 8, Y + 14, X + 40, Y + 22, 7, rgb(120, 74, 44)); L(X + 38, Y + 21.5f, X + 43, Y + 22.8f, 7, rgb(255, 120, 40)); for (int k = 0; k < 3; k++) C(X + 46 + k * 5 + sinf(T * 2 + k) * 3, Y + 12 - k * 11, 4 + k * 1.8f, rgb(255, 255, 255), 130 - k * 34);
      R(X - 34, Y - 27, 68, 7, INK); R(X - 23, Y - 62, 46, 36, INK); R(X - 23, Y - 35, 46, 7, rgb(206, 60, 34)); R(X - 18, Y - 60, 5, 24, rgb(90, 80, 84)); }
    for (int i = 0; i < 6; i++) house(14 + i * 100, i); Q(9, 160, 107, 157, 107, 176, 9, 179, INK); Q(11, 162, 105, 159, 105, 174, 11, 177, rgb(206, 60, 34)); WC(58, 163, "LANDLORD", 1.38f, rgb(255, 255, 255));
    VR(5, 372, 610, 35, 10, rgb(212, 204, 190), rgb(170, 162, 150)); R(5, 372, 610, 14, rgb(212, 204, 190)); R(5, 372, 610, 3, rgb(244, 238, 226)); WC(310, 382, "ANY NUMBER HIGHER THAN HIS WINS ITS PRIZE", 1.95f, INK);
}
static void artBig() {
    stock(rgb(34, 27, 24)); VR(5, 5, 610, 402, 10, rgb(62, 42, 33), rgb(22, 17, 16)); RGB go = rgb(240, 186, 84); for (int i = 0; i < 2; i++) { float m = 7 + i * 4, t = i ? 1 : 2.4f; R(m, m, 620 - 2 * m, t, go); R(m, 412 - m - t, 620 - 2 * m, t, go); R(m, m, t, 412 - 2 * m, go); R(620 - m - t, m, t, 412 - 2 * m, go); }
    // the fault, splitting the card from the title down
    static const float P[12][2] = {{250, 12}, {236, 40}, {262, 62}, {240, 92}, {270, 118}, {252, 146}, {300, 158}, {336, 146}, {390, 160}, {452, 146}, {520, 158}, {608, 142}}, P2[7][2] = {{252, 146}, {200, 156}, {160, 143}, {104, 157}, {60, 145}, {30, 154}, {12, 148}}; float gl = 0.75f + 0.25f * sinf(T * 5);
    for (int p = 0; p < 3; p++) { RGB c = p == 0 ? rgb(170, 44, 12) : p == 1 ? ORANGE : rgb(255, 232, 140); float w = p == 0 ? 15 : p == 1 ? 7 : 2.6f; int a = p == 0 ? (int)(110 * gl) : 255; for (int i = 0; i < 11; i++) { float f = 1 - i * 0.055f; L(P[i][0], P[i][1], P[i + 1][0], P[i + 1][1], w * f, c, a); C(P[i + 1][0], P[i + 1][1], w * f / 2, c, a); } for (int i = 0; i < 6; i++) L(P2[i][0], P2[i][1], P2[i + 1][0], P2[i + 1][1], w * (0.8f - i * 0.09f), c, a); }
    for (int i = 0; i < 44; i++) { auto Y = [&](int n) { float u = fabsf(n - 26 - 6 * sinf(T * 0.7f)) / 9.f; return 80 + sinf(n * 2.3f + T * 9) * (3 + 26 * expf(-u * u)); }; L(284 + i * 3.1f, Y(i), 287.1f + i * 3.1f, Y(i + 1), 1.8f, rgb(255, 214, 130), 150); }
    // letters that won't stand still
    const char *t = "THE BIG ONE"; float x = 26; bool sh = fmodf(T, 2.6f) < 0.7f; static const float DY[11] = {0, 5, -3, 0, 4, -5, 3, 0, -4, 5, -1}; char b[2] = {0, 0}; for (int row = 0, i = 0; row < 2; row++) { x = row ? 24 : 30; float sz = row ? 7.0f : 3.0f, y = row ? 58 : 24; for (int n = 0; row ? t[i] != 0 : n < 4; n++, i++) { b[0] = t[i]; if (b[0] != ' ') title(x, y + DY[i] * (row ? 1 : 0.3f) + (sh ? sinf(T * 60 + i * 2) * 2 : 0), b, sz, row ? go : rgb(255, 255, 255)); x += textWidth(b, sz) + (b[0] == ' ' ? -8 : 1); } }
    for (int i = 0; i < 2; i++) { float X = 464 + i * 88; C(X, 82, 40, go); C(X, 82, 37.5f, rgb(44, 32, 28)); } WC(508, 22, "LUCKY NUMBERS", 1.75f, go);
    for (int i = 0; i < 8; i++) { float X = 86 + i % 4 * 149.3f, Y = 200 + i / 4 * 112; D(X - 70, Y - 52, 140, 104, 10, go); D(X - 68, Y - 50, 136, 100, 9, rgb(44, 32, 28)); }
    WC(310, 378, "MATCH A LUCKY NUMBER, WIN ITS PRIZE. FIND THE FAULT LINE: $25,000", 1.52f, rgb(255, 226, 160));
}
static void bigCrab(float X, float Y) {   // reclining, thriving, not going anywhere
    const RGB c = rgb(226, 78, 44), d = rgb(168, 48, 28), l = rgb(255, 136, 88); const float cl = 0.5f + 0.5f * sinf(T * 5);
    for (int s = -1; s <= 1; s += 2) { for (int i = 0; i < 3; i++) { L(X + s * 60, Y + 16 + i * 10, X + s * (98 + i * 3), Y + 24 + i * 20, 9, INK); L(X + s * (98 + i * 3), Y + 24 + i * 20, X + s * (92 + i * 8), Y + 50 + i * 18, 7, INK); L(X + s * 60, Y + 16 + i * 10, X + s * (98 + i * 3), Y + 24 + i * 20, 5, d); L(X + s * (98 + i * 3), Y + 24 + i * 20, X + s * (92 + i * 8), Y + 50 + i * 18, 4, d); }
        L(X + s * 58, Y - 4, X + s * 96, Y - 34, 17, INK); L(X + s * 58, Y - 4, X + s * 96, Y - 34, 12, c); C(X + s * 102, Y - 48, 25, INK); C(X + s * 102, Y - 48, 22, c); C(X + s * 98, Y - 54, 9, l); Q(X + s * 102, Y - 48, X + s * (90 - 6 * cl), Y - 84, X + s * 102, Y - 74, X + s * (114 + 6 * cl), Y - 84, rgb(255, 214, 150)); }
    E(X, Y + 12, 76, 48, INK); E(X, Y + 10, 72, 45, c); E(X, Y - 4, 60, 26, l, 120); E(X, Y + 30, 52, 20, rgb(255, 196, 140));
    for (int s = -1; s <= 1; s += 2) { L(X + s * 20, Y - 26, X + s * 24, Y - 52, 9, INK); L(X + s * 20, Y - 26, X + s * 24, Y - 52, 5, c); C(X + s * 25, Y - 58, 15, INK); C(X + s * 25, Y - 58, 12.5f, d); E(X + s * 25, Y - 53.5f, 12, 7.6f, rgb(255, 252, 240)); C(X + s * 25 + 3 * sinf(T * 0.9f), Y - 53, 5, INK); L(X + s * 25 - 12, Y - 60, X + s * 25 + 12, Y - 60, 2.4f, INK); }   // bedroom eyes
    L(X - 20, Y + 20, X - 8, Y + 27, 4, INK); L(X - 8, Y + 27, X + 8, Y + 26, 4, INK); L(X + 8, Y + 26, X + 24, Y + 13, 4, INK); C(X - 46, Y + 4, 4, d); C(X + 48, Y + 8, 5, d); C(X + 38, Y - 8, 3, d);
}
static void artCrabs() {
    stock(rgb(250, 206, 130)); VR(5, 5, 610, 402, 10, rgb(255, 170, 104), rgb(255, 226, 160)); for (int i = 0; i < 16; i++) { const float a = PI + i * PI / 8 + T * 0.03f, b = a + PI / 16; Q(476, 210, 476, 210, clampf(476 + cosf(a) * 520, 6, 614), clampf(210 + sinf(a) * 520, 6, 406), clampf(476 + cosf(b) * 520, 6, 614), clampf(210 + sinf(b) * 520, 6, 406), rgb(255, 214, 140), 150); }
    // a towel, with sand that's been places
    VR(5, 300, 610, 107, 10, rgb(244, 210, 146), rgb(224, 178, 108)); Q(346, 268, 600, 268, 610, 398, 338, 398, rgb(72, 164, 172)); for (int i = 0; i < 5; i++) Q(364 + i * 50, 268, 384 + i * 50, 268, 390 + i * 51, 398, 366 + i * 51, 398, rgb(240, 246, 236)); for (int i = 0; i < 40; i++) { const uint32_t h = act::hashi(i, 17, 5); C(12 + h % 596, 316 + (h >> 10) % 84, 1.3f, rgb(180, 132, 78), 170); }
    bigCrab(476, 212); title(22, 14, "CRABS", 6.6f, rgb(226, 60, 32)); title(22, 66, "AGAIN", 4.2f, rgb(255, 255, 255)); ribbon(330, 18, 268, "ITCHING? THEN SCRATCH.", 1.75f, INK, rgb(255, 226, 132)); 
    D(28, 104, 300, 292, 12, rgb(0, 0, 0), 60); D(26, 100, 304, 298, 12, INK); D(29, 103, 298, 292, 10, rgb(255, 246, 224)); for (int i = 1; i < 3; i++) { R(35 + i * 96 - 0.5f, 110, 2, 278, rgb(222, 198, 160)); R(36, 109 + i * 94 - 0.5f, 284, 2, rgb(222, 198, 160)); }   // the gap between the cells
    D(362, 304, 228, 84, 7, rgb(70, 44, 30)); D(364, 304, 224, 80, 7, rgb(196, 142, 90)); WC(476, 310, "PRIZE", 1.6f, INK);
}
static void parkedCar(float X, float Y, float s, RGB c) {   // side on, hazards going
    const RGB d = shade(c, 0.68f); E(X, Y + 23 * s, 66 * s, 7 * s, rgb(0, 0, 0), 80); Q(X - 34 * s, Y - 8 * s, X - 18 * s, Y - 30 * s, X + 20 * s, Y - 30 * s, X + 40 * s, Y - 8 * s, INK); Q(X - 29 * s, Y - 8 * s, X - 16 * s, Y - 26 * s, X + 18 * s, Y - 26 * s, X + 34 * s, Y - 8 * s, rgb(176, 214, 226)); R(X - 1 * s, Y - 27 * s, 4 * s, 20 * s, c); D(X - 63 * s, Y - 11 * s, 126 * s, 32 * s, 9 * s, INK); D(X - 60 * s, Y - 8 * s, 120 * s, 26 * s, 7 * s, c); R(X - 60 * s, Y + 6 * s, 120 * s, 5 * s, d);
    for (int i = -1; i <= 1; i += 2) { C(X + i * 36 * s, Y + 17 * s, 13 * s, INK); C(X + i * 36 * s, Y + 17 * s, 6 * s, rgb(206, 210, 214)); } const bool on = fmodf(T, 0.9f) < 0.45f; for (int i = -1; i <= 1; i += 2) C(X + i * 57 * s, Y - 1 * s, 4 * s, on ? rgb(255, 190, 60) : rgb(150, 96, 40)); if (on) for (int i = -1; i <= 1; i += 2) C(X + i * 57 * s, Y - 1 * s, 9 * s, rgb(255, 200, 80), 80);
}
static void artParked() {
    stock(rgb(58, 76, 96)); VR(5, 5, 610, 402, 10, rgb(92, 150, 176), rgb(204, 214, 206)); for (int i = 0; i < 11; i++) { const uint32_t h = act::hashi(i, 5, 31); const float x = 5 + i * 56, t = 40 + h % 50; R(x, 122 - t, std::min(55.f, 611 - x), t + 10, rgb(120 + h % 24, 134 + h % 18, 150)); if (i < 10) for (int j = 0; j < 3; j++) for (int q = 0; q < 3; q++) R(x + 8 + q * 15, 130 - t + j * 17, 8, 9, (h >> (j * 3 + q)) & 1 ? rgb(255, 230, 150) : rgb(86, 100, 120)); }
    VR(5, 126, 610, 281, 10, rgb(74, 74, 80), rgb(52, 50, 56)); R(5, 126, 610, 6, rgb(206, 60, 44)); R(5, 132, 610, 3, rgb(160, 156, 148)); for (int i = 0; i < 9; i++) R(16 + i * 68, 376, 40, 5, rgb(255, 206, 72), 190);
    parkedCar(438, 58, 0.80f, rgb(236, 170, 60)); parkedCar(470, 96, 1.0f, rgb(206, 66, 52)); title(20, 16, "DOUBLE", 5.0f, rgb(255, 255, 255)); title(20, 62, "PARKED", 6.2f, rgb(255, 206, 72));
    for (int i = 0; i < 6; i++) { const float x = 96 + i % 3 * 136, y = 198 + i / 3 * 110; Q(x - 60, y - 50, x + 66, y - 47, x + 65, y + 54, x - 62, y + 52, rgb(0, 0, 0), 90); D(x - 64, y - 49, 128, 98, 6, INK); D(x - 62, y - 47, 124, 94, 5, rgb(255, 226, 120)); }   // tickets
    C(526, 260, 70, rgb(0, 0, 0), 90); C(520, 252, 70, INK); C(520, 252, 66, rgb(248, 196, 44)); for (int i = 0; i < 12; i++) { const float a = i * PI / 6 + 0.1f; C(520 + cosf(a) * 60, 252 + sinf(a) * 60, 3, rgb(150, 100, 20)); } Q(566, 294, 604, 330, 588, 346, 550, 312, INK); Q(566, 299, 598, 330, 588, 340, 555, 312, rgb(248, 196, 44)); WC(520, 164, "TIMES", 1.7f, rgb(255, 226, 120));   // the clamp
    WC(310, 385, "TWO FINES THE SAME: WIN IT, TIMES THE CLAMP", 1.85f, rgb(255, 255, 255));
}
static void art(int k) { if (k == CRABS) artCrabs(); else if (k == PARKED) artParked(); else if (k == PELICAN) artPelican(); else if (k == FOGBANK) artFog(); else if (k == LANDLORD) artLandlord(); else artBig(); }
static RGB silver(int k, float q) { return shade(KIND[k].foil, q); }
static void thumb(int k, float x, float y, float s, uint8_t a) {   // the card as it hangs on the rack, foil and all
    static Card c[NKIND]; static bool made = false; if (!made) { made = true; uint64_t keep = seed; seed = 77; for (int i = 0; i < NKIND; i++) print(c[i], i, 0); seed = keep; }
    pen(x, y, s, a); art(k); float sh = fmodf(T * 0.5f + k * 0.35f, 2.4f); for (int i = 0; i < c[k].n; i++) { Spot &p = c[k].s[i]; float u = (p.x + p.y) / 900 - sh + 0.4f, q = 1 + 0.22f * expf(-u * u * 60); D(p.x - p.w / 2, p.y - p.h / 2, p.w, p.h, p.r, silver(k, q)); D(p.x - p.w / 2 + 4, p.y - p.h / 2 + 4, p.w - 8, p.h * 0.32f, p.r * 0.6f, rgb(255, 255, 255), 60); }
}

// ---------------------------------------------------------------- the foil: a small picture that's rubbed out as you go
enum { FW = 512, FH = 256 };
static std::vector<uint8_t> foil; static GLuint foilTex = 0; static bool foilDirty = false;
struct Flake { float x, y, vx, vy, a, va, r, t; RGB c; };
static std::vector<Flake> flakes;
static float U(const Kind &K, float x) { return (x - K.zx) * FW / K.zw; } static float Vv(const Kind &K, float y) { return (y - K.zy) * FH / K.zh; }
static float rf() { return (rand() & 1023) / 1023.f; }
static void layFoil(const Card &c) {
    const Kind &K = KIND[c.kind]; foil.assign(FW * FH * 4, 0); flakes.clear(); foilDirty = true;
    for (int i = 0; i < FW * FH; i++) { foil[i * 4] = K.foil.r; foil[i * 4 + 1] = K.foil.g; foil[i * 4 + 2] = K.foil.b; }   // so the soft edges don't go dark
    for (int n = 0; n < c.n; n++) { const Spot &s = c.s[n]; int u0 = std::max(0, (int)U(K, s.x - s.w / 2) - 2), u1 = std::min((int)FW, (int)U(K, s.x + s.w / 2) + 3), v0 = std::max(0, (int)Vv(K, s.y - s.h / 2) - 2), v1 = std::min((int)FH, (int)Vv(K, s.y + s.h / 2) + 3);
        for (int v = v0; v < v1; v++) for (int u = u0; u < u1; u++) {
            float x = K.zx + (u + 0.5f) * K.zw / FW, y = K.zy + (v + 0.5f) * K.zh / FH, qx = fabsf(x - s.x) - s.w / 2 + s.r, qy = fabsf(y - s.y) - s.h / 2 + s.r, mx = std::max(qx, 0.f), my = std::max(qy, 0.f), d = sqrtf(mx * mx + my * my) + std::min(std::max(qx, qy), 0.f) - s.r, in = clampf(0.5f - d, 0, 1); if (in <= 0) continue;
            float g = 0.98f + 0.13f * sinf((x * 0.8f + y) * 0.045f) + 0.05f * sinf((x - y) * 0.21f) + ((int)(act::hashi(u, v, 5) & 31) - 15) * 0.0024f; int a = ((int)(x + y) % 22 + 22) % 22, b2 = ((int)(x - y) % 22 + 22) % 22; if (a < 2 || b2 < 2) g -= 0.10f; if (d > -3.2f) g += d > -1.6f ? -0.16f : 0.2f; if (y < s.y - s.h * 0.18f) g += 0.05f;
            RGB q = shade(K.foil, g); uint8_t *p = &foil[(v * FW + u) * 4]; p[0] = q.r; p[1] = q.g; p[2] = q.b; p[3] = (uint8_t)(255 * in);
        } }
}
static float remains(const Card &c, const Spot &s) { const Kind &K = KIND[c.kind]; int n = 0, m = 0; for (float y = s.y - s.h / 2 + 3; y < s.y + s.h / 2 - 2; y += 3) for (float x = s.x - s.w / 2 + 3; x < s.x + s.w / 2 - 2; x += 3) { if (s.r > 20 && (x - s.x) * (x - s.x) + (y - s.y) * (y - s.y) > (s.r - 3) * (s.r - 3)) continue; m++; n += foil[(((int)Vv(K, y)) * FW + (int)U(K, x)) * 4 + 3] > 100; } return m ? n / (float)m : 0; }
static void flake(float x, float y, float dx, float dy, RGB c) { if (flakes.size() >= 260) flakes.erase(flakes.begin()); float a = atan2f(dy, dx) + (rf() - 0.5f) * 2.4f, v = 40 + rf() * 210; flakes.push_back({x, y, cosf(a) * v, sinf(a) * v, rf() * 6, (rf() - 0.5f) * 14, 1.4f + rf() * 2.3f, 0, shade(c, 0.8f + rf() * 0.45f)}); }
static bool rub(Card &c, float x0, float y0, float x1, float y1, float r) {   // one stroke, in card units; true if anything came off
    const Kind &K = KIND[c.kind]; float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy), ux = l > 0.01f ? dx / l : 1, uy = l > 0.01f ? dy / l : 0; int off = 0; static uint32_t turn = 0; turn++;
    int u0 = std::max(0, (int)U(K, std::min(x0, x1) - r)), u1 = std::min((int)FW, (int)U(K, std::max(x0, x1) + r) + 1), v0 = std::max(0, (int)Vv(K, std::min(y0, y1) - r)), v1 = std::min((int)FH, (int)Vv(K, std::max(y0, y1) + r) + 1);
    for (int v = v0; v < v1; v++) for (int u = u0; u < u1; u++) {
        uint8_t *p = &foil[(v * FW + u) * 4]; if (!p[3]) continue; float x = K.zx + (u + 0.5f) * K.zw / FW, y = K.zy + (v + 0.5f) * K.zh / FH, k = l > 0.01f ? clampf(((x - x0) * ux + (y - y0) * uy) / l, 0, 1) : 0, ex = x - x0 - dx * k, ey = y - y0 - dy * k, d = sqrtf(ex * ex + ey * ey);
        float side = (x - x0) * -uy + (y - y0) * ux, n = (act::hashi((int)floorf(side * 0.9f), (int)turn / 3, 11) & 255) / 255.f;   // ragged in lines that run with the coin
        float e = r * (0.66f + 0.34f * n); if (d < e) { off += p[3] > 128; p[3] = 0; if (off % 110 == 1) flake(x, y, dx, dy, K.foil); } else if (d < e + 1.6f) p[3] = (uint8_t)(p[3] * 0.45f);
    }
    if (off) foilDirty = true; return off > 0;
}

static void reveal(Spot &s) {   // enough's off: it's open, and the bits on top of it get blown clear
    s.open = true; s.pop = 1; audio::win(0); for (auto &f : flakes) { float dx = f.x - s.x, dy = f.y - s.y; if (fabsf(dx) > s.w / 2 + 6 || fabsf(dy) > s.h / 2 + 6) continue; float l = sqrtf(dx * dx + dy * dy) + 1, v = 260 + rf() * 260; f.vx = dx / l * v; f.vy = dy / l * v; f.va = 14; f.t = std::max(f.t, 5.7f + rf() * 0.5f); }
}
// ---------------------------------------------------------------- the visit
enum { OFF, SHOP, CARD }; enum { SLIDE, PLAY, DONE };
static int page = OFF, store = 0, hits = 0; static bool brand = true; static float openT = 0, deny = 0, toastT = 0, buyT = 0; static int bx = 0, by = 0, buyG = 0; static char toast[72] = "", clerk[96] = "";
static Card card; static int phase = SLIDE, won = 0, pile[6], npile = 0; static float pt = 0, coinX = 480, coinY = 420, px_ = 0, py_ = 0, tilt = 0, shake = 0, autoT = -1, shown = 0; static int autoI = -1; static bool rubbing = false; static const char *quip = "";
struct Drop { float x, y, vx, vy, a, va, r; int kind; RGB c; }; static std::vector<Drop> drops;   // coins and confetti
static const float CX = 170, CY = 20;   // where the card lies
static bool fakeOn = false; static float fakeX = 480, fakeY = 300, fakeTX = 480, fakeTY = 300;   // tests: a finger
bool active() { return page != OFF; } bool full() { return page == CARD; }
static void say(const char *s) { snprintf(clerk, sizeof clerk, "%s", s); }
void open(int s, bool b, int h) {
    static const char *HI[] = {"Welcome to 25/8. We never sleep. Please send help.", "Hi. The hot dogs are a decision. Yours.", "If it's on the shelf, it's for sale. Including the shelf.", "Welcome. Yes, it's always this bright.", "Bathroom's for customers. And it's broken."},
        *GAS[] = {"Pump two's a bit emotional today.", "Gas is outside. Regrets are in here.", "No, the water's not free. Yes, I'm sorry."}, *AGAIN[] = {"Oh. You. The till's empty, by the way.", "Hands where I can... no? Shopping? Okay.", "We've got your photo by the microwave."};
    store = s; brand = b; hits = h; page = SHOP; openT = 0; deny = toastT = buyT = 0; npile = 0; if (by) bx = std::min(bx, NKIND - 1); say(h > 0 ? AGAIN[rand() % 3] : b ? HI[rand() % 5] : GAS[rand() % 3]); audio::ui(1);
}
static int mood = 0;   // 0 bad news, 1 good, 2 neither
static void note(const char *s, int m) { snprintf(toast, sizeof toast, "%s", s); toastT = 1.8f; mood = m; }
static void buyGood(int g) {
    const Good &G = GOODS[g]; if (g == G_MASK && rob::maskOwned) { note("You've already got one.", 0); deny = 0.3f; audio::ui(2); return; }
    ledger::tag(g == G_MASK ? ledger::STYLE : ledger::OTHER); if (!wallet::pay(G.price)) { note("You can't afford that. Nobody look.", 0); deny = 0.3f; audio::ui(2); return; }
    buyT = 0.6f; buyG = g; audio::ui(1); char b[72];
    if (g == G_MASK) { rob::maskOwned = true; note("It's on the weapons page.", 1); say("For dust. Sure. We sell a lot for dust."); }
    else if (g == G_TREMOR) { act::sprintBoost(45); note("45 seconds of not getting tired.", 1); say("Don't have two. The last guy had two."); }
    else { float m = jobs::maxHealth(), h = P.health; P.health = std::min(m, h + G.heal); if (h >= m) note("Delicious. You were fine already.", 2); else { snprintf(b, sizeof b, "+%d health", (int)(P.health - h + 0.5f)); note(b, 1); } }
    plat_log("mart: bought %s", G.name);
}
static void deal(int k, int prize) {
    print(card, k, prize); for (int i = 0; i < card.n; i++) card.s[i].key = false; layFoil(card); page = CARD; phase = SLIDE; pt = 0; won = 0; shown = 0; autoI = -1; autoT = -1; rubbing = false; shake = 0; drops.clear(); coinX = 806; coinY = 250; quip = ""; audio::ui(1);
}
static bool buyCard(int k) {
    Rack &r = rackAt(store); if (r.left[k] <= 0) { note("Sold out. There's more tomorrow.", 0); deny = 0.3f; audio::ui(2); return false; }
    ledger::tag(ledger::LUCK); if (!wallet::pay(KIND[k].price)) { note("You can't afford to lose that.", 0); deny = 0.3f; audio::ui(2); return false; }
    r.left[k]--; nBought++; nSpent += KIND[k].price; deal(k, drawPrize(k)); return true;
}
static void sisters(int prize) {   // the group chat hears about it
    static const char *JP[3][2] = {{"You won HOW much? Put it in the bank. Now. Then call me.", "%s. On a scratch card. I need to sit down."}, {"%s??????? WE EAT TONIGHT", "omg omg %s im telling EVERYONE"}, {"%s. The odds of that are insulting.", "%s? I had a spreadsheet proving that can't happen."}};
    float w = 0.8f; for (int i = 0; i < econ::CREW; i++) if (i != econ::who) { texts::fact(i, "JACKPOT", w, JP[i % 3][rn(2)], mon(prize)); w = 0.6f; }
}
static void cold() {   // six duds on the trot
    static const char *L[3] = {"%s on scratch cards that lost. I can see the account, you know.", "%s of losers lol. one more. the next one FEELS good", "%s gone, no winners. The cards don't owe you anything."}; int w; do w = rn(econ::CREW); while (w == econ::who && econ::CREW > 1); texts::fact(w, "COLD STREAK", 0.6f, L[w % 3], mon(coldSpent));
}
static void pay(bool quiet) {   // settle up: small wins in the hand, big ones wired
    if (phase == DONE) return; phase = DONE; pt = 0; for (auto &f : flakes) f.t = std::max(f.t, 5.4f + rf()); won = judge(card); int cost = KIND[card.kind].price; if (won > 0) { nWon += won; nBest = std::max(nBest, won); nCold = coldSpent = 0; ledger::tag(ledger::LUCK); if (won >= 1000) { wallet::bank += won; hud::moneyT = std::max(hud::moneyT, 2.f); } else wallet::earn(won); if (won >= 5000) sisters(won); }
    else { nCold++; coldSpent += cost; if (nCold == 6) { cold(); nCold = coldSpent = 0; } }
    plat_log("mart: card %d paid %d", card.kind, won); if (getenv("SF_LOG")) { printf("SCRATCH: %s paid %d of %d\n", KIND[card.kind].name, won, cost); fflush(stdout); }
    if (quiet) { if (won) { char b[72]; snprintf(b, sizeof b, "The clerk checked it for you: %s!", mon(won)); note(b, 1); } else note("The clerk checked it for you. Nothing.", 2); return; }
    static const char *OWN[NKIND] = {"The pelican has never heard of you.", "The bank regrets to inform you.", "Your rent just went up.", "The ground didn't even tremble.", "All clear. The clinic will be thrilled.", "And they've towed the car."};
    const char *LOSE[] = {"It's a bookmark now.", "Recyclable, at least.", OWN[card.kind], "Somebody won. Somebody else.", "The house thanks you.", "So close. It really wasn't.", "That's what the bin's for."}, *EVEN[] = {"Your money back. Quit while you're level.", "You broke even. Technically a triumph."}, *WIN[] = {"Told you it was an investment.", "Quit now. You won't.", "Lunch is on 25/8.", "Act normal. Act normal."};
    static int last = -1; int q; do q = rn(7); while (q == last); last = q; quip = won >= 5000 ? "They'll wire it to the bank. The clerk is crying." : won >= 1000 ? "Too much for the till. It's gone to the bank." : won > cost ? WIN[rn(4)] : won ? EVEN[rn(2)] : LOSE[q];
    bool jp = won >= 5000; if (won) { audio::win(jp ? 2 : 1); shake = jp ? 1 : 0.35f; for (int i = 0; i < card.n; i++) if (card.s[i].key) for (int n = 0; n < (jp ? 20 : 9); n++) { float a = rf() * 2 * PI, v = 120 + rf() * 330; drops.push_back({CX + card.s[i].x, CY + card.s[i].y, cosf(a) * v, sinf(a) * v - 260, rf() * 6, 5 + rf() * 9, 8 + rf() * 6, 0, rgb(255, 208, 84)}); } } else audio::ui(2);
}
static void toShop() { if (phase != DONE) pay(true); else if (npile < 6) pile[npile++] = card.kind; page = SHOP; openT = 0.2f; by = 1; bx = placeOf(card.kind); audio::ui(2); if (won >= 5000) say("I need you to know I've never seen that happen."); else if (won > 0) say("A winner! They'll put your photo up. We won't."); else say("Every card's a winner. For somebody. Us."); }
void updateModal(const Input &in0, float dt) {
    Input in = in0; if (fakeOn) { float dx = fakeTX - fakeX, dy = fakeTY - fakeY, l = sqrtf(dx * dx + dy * dy), m = 900 * dt; if (l > m) { fakeX += dx / l * m; fakeY += dy / l * m; } else { fakeX = fakeTX; fakeY = fakeTY; } in.touches = 1; in.tx = fakeX; in.ty = fakeY; }
    T += dt; openT += dt; pt += dt; if (deny > 0) deny -= dt; if (toastT > 0) toastT -= dt; if (buyT > 0) buyT -= dt; if (shake > 0) shake -= dt * 0.9f; static float rep = 0; rep -= dt;
    if (page == SHOP) {
        float m = std::max(fabsf(in.lx), fabsf(in.ly)); int dx = in.pressed & B_LEFT ? -1 : in.pressed & B_RIGHT ? 1 : 0, dy = in.pressed & B_UP ? -1 : in.pressed & B_DOWN ? 1 : 0;
        if (m < 0.4f) rep = 0; else if (rep <= 0 && m > 0.6f) { if (fabsf(in.lx) > fabsf(in.ly)) dx = in.lx > 0 ? 1 : -1; else dy = in.ly > 0 ? 1 : -1; rep = 0.19f; }
        if (dy) { by ^= 1; bx = by ? std::min(NKIND - 1, bx * NKIND / NGOODS) : std::min(NGOODS - 1, (bx * NGOODS + NGOODS / 2) / NKIND); audio::ui(0); } if (dx) { int n = by ? (int)NKIND : (int)NGOODS; bx = (bx + dx + n) % n; audio::ui(0); }
        if (in.pressed & (B_CIRCLE | B_START)) { page = OFF; audio::ui(2); return; } if (in.pressed & B_CROSS) { if (by) buyCard(ORDER[bx]); else buyGood(bx); } return;
    }
    // ---- the card
    for (size_t i = 0; i < flakes.size();) { Flake &f = flakes[i]; f.t += dt; float d = std::max(0.f, 1 - 6.5f * dt); f.x += f.vx * dt; f.y += f.vy * dt; f.vx *= d; f.vy *= d; f.a += f.va * dt; f.va *= d; if (f.t > 7) { flakes[i] = flakes.back(); flakes.pop_back(); } else i++; }
    for (size_t i = 0; i < drops.size();) { Drop &d = drops[i]; d.vy += (d.kind ? 260 : 900) * dt; if (d.kind) d.vx += sinf(T * 5 + d.r * 9) * 160 * dt; d.x += d.vx * dt; d.y += d.vy * dt; d.a += d.va * dt; if (d.y > SCREEN_H + 30) { drops[i] = drops.back(); drops.pop_back(); } else i++; }
    for (int i = 0; i < card.n; i++) { Spot &s = card.s[i]; if (s.pop > 0) s.pop = std::max(0.f, s.pop - dt * 3.6f); if (s.open && !s.clean) {   // the last crumbs blow away on their own
        const Kind &K = KIND[card.kind]; bool any = false; for (int v = std::max(0, (int)Vv(K, s.y - s.h / 2) - 2); v < std::min((int)FH, (int)Vv(K, s.y + s.h / 2) + 3); v++) for (int u = std::max(0, (int)U(K, s.x - s.w / 2) - 2); u < std::min((int)FW, (int)U(K, s.x + s.w / 2) + 3); u++) { uint8_t &a = foil[(v * FW + u) * 4 + 3]; if (a) { int n = a - (int)(1500 * dt); a = (uint8_t)std::max(0, n); any |= a > 0; } } foilDirty = true; if (!any) s.clean = true; } }
    if (phase == SLIDE) { if (pt > 0.38f) { phase = PLAY; pt = 0; } return; }
    if (phase == DONE) {
        shown += (won - shown) * clampf(dt * 5, 0, 1); if (won - shown < 1) shown = (float)won; if (won >= 5000 && pt < 6 && drops.size() < 150) for (int i = 0; i < 3; i++) { int k = rand() % 3; static const RGB CF[4] = {{255, 98, 36}, {255, 214, 84}, {246, 232, 204}, {70, 176, 180}}; drops.push_back({rf() * SCREEN_W, -20, (rf() - 0.5f) * 80, 60 + rf() * 160, rf() * 6, 4 + rf() * 9, 7 + rf() * 6, k, CF[rand() & 3]}); }
        if (pt < (won >= 5000 ? 1.6f : 0.45f)) return; if (in.pressed & B_CROSS) { if (npile < 6) pile[npile++] = card.kind; if (!buyCard(card.kind)) { toShop(); npile--; } return; } if (in.pressed & (B_CIRCLE | B_START)) toShop(); return;
    }
    if (in.pressed & (B_CIRCLE | B_START)) { toShop(); return; }
    float x = coinX, y = coinY; bool down = false; float r = 21;
    if (autoI < 0 && (in.pressed & B_TRIANGLE)) { autoI = 0; autoT = 0; audio::ui(0); in.pressed &= ~B_TRIANGLE; }
    if (autoI >= 0) {   // the lot: she goes at it spot by spot. Press again if even that's too slow
        while (autoI < card.n && card.s[autoI].open) { autoI++; autoT = 0; } if (in.pressed & (B_TRIANGLE | B_CROSS)) { for (int i = 0; i < card.n; i++) if (!card.s[i].open) { card.s[i].open = true; card.s[i].pop = 1; } audio::win(0); return; }
        if (autoI < card.n) { Spot &s = card.s[autoI]; if (autoT <= 0) { rubbing = false; } autoT += dt; float q = clampf(autoT / 0.26f, 0, 1), z = q * 5, f = z - floorf(z); int n = (int)z; float sx = s.x + (n & 1 ? 1 - 2 * f : 2 * f - 1) * s.w * 0.44f, sy = s.y + (q - 0.5f) * s.h * 0.86f; x = CX + sx; y = CY + sy; down = true; r = 21; if (q >= 1) { reveal(s); autoT = 0; } }
    } else if (in.touches > 0) { x = clampf(in.tx, 0, SCREEN_W); y = clampf(in.ty, 0, SCREEN_H); down = true; if (!rubbing) { px_ = x; py_ = y; } }
    else { float m = sqrtf(in.lx * in.lx + in.ly * in.ly); down = (in.held & B_CROSS) != 0; if (m > 0.15f) { float sp = (down ? 560.f : 640.f) * std::min(1.f, m * m + 0.12f) * dt / m; x = clampf(x + in.lx * sp, 20, SCREEN_W - 20); y = clampf(y + in.ly * sp, 20, SCREEN_H - 20); } }
    float dx = x - coinX, dy = y - coinY, l = sqrtf(dx * dx + dy * dy); tilt += ((down && l > 0.5f ? 1.f : 0.f) - tilt) * clampf(dt * 14, 0, 1);
    if (down) {
        float x0 = rubbing ? px_ : x, y0 = rubbing ? py_ : y; bool off = rub(card, x0 - CX, y0 - CY, x - CX, y - CY, r); bool on = false; for (int i = 0; i < card.n; i++) { Spot &s = card.s[i]; if (s.open || fabsf(x - CX - s.x) > s.w / 2 + 60 || fabsf(y - CY - s.y) > s.h / 2 + 60) continue; if (fabsf(x - CX - s.x) < s.w / 2 && fabsf(y - CY - s.y) < s.h / 2) on = true; if (!off) continue; s.left = remains(card, s); if (s.left < 0.42f) reveal(s); }
        if (off || (on && l > 1)) audio::scratch(clampf(l / (560 * std::max(dt, 0.01f)), 0.25f, 1)); px_ = x; py_ = y;
    }
    rubbing = down; coinX = x; coinY = y; bool all = true; for (int i = 0; i < card.n; i++) all = all && card.s[i].open; static float wait = 0; if (!all) wait = 0; else if ((wait += dt) > 0.4f) { wait = 0; pay(false); }
}
// ---------------------------------------------------------------- the page
static void heart(float x, float y, RGB c, uint8_t a) { circle2D(x - 3.4f, y - 2, 4.2f, c, a, 12); circle2D(x + 3.4f, y - 2, 4.2f, c, a, 12); hud::quad2D(x - 7.2f, y - 0.6f, x + 7.2f, y - 0.6f, x + 0.4f, y + 7.4f, x - 0.4f, y + 7.4f, c, a); }
static void drawShop() {
    float k = hud::easeOut(openT / 0.14f); uint8_t a = (uint8_t)(255 * k); char b[64]; begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(16, 12, 10), (uint8_t)(150 * k));
    const float X = 96, W0 = 768, H = 404, Y = 62 + (1 - k) * 30; RGB dim = rgb(176, 162, 142), white = rgb(255, 255, 255); hud::frame2D(X, Y, W0, H, a); float pw = hud::plate2D(X - 12, Y - 26, brand ? "25/8" : "THE KIOSK", a);
    float cs = std::min(2.0f, (W0 - pw - 236) / chatWidth(clerk, 1)); chat2D(X + pw + 14, Y + 14, clerk, cs, CREAM, a);
    // what you've got: cash and health
    { snprintf(b, sizeof b, "%s", mon(wallet::total())); float w = textWidth(b, 2.3f), R0 = X + W0 - 36; text2D(R0 - w, Y + 12, b, 2.3f, rgb(150, 224, 110), a, 0, false); float hp = clampf(P.health / jobs::maxHealth(), 0, 1), bw = 92, hx = R0 - bw; hud::round2D(hx, Y + 34, bw, 8, 4, rgb(74, 58, 48), a); if (hp > 0.02f) hud::round2D(hx, Y + 34, std::max(8.f, bw * hp), 8, 4, rgb(236, 84, 60), a); heart(hx - 13, Y + 38, rgb(236, 84, 60), a); }
    // the shelf
    float sy = Y + 54, sh = 104; pen(0, 0, 1, a); V(X + 14, sy, W0 - 28, sh, rgb(104, 78, 58), rgb(66, 48, 38)); for (int i = 1; i < 8; i++) R(X + 14 + i * (W0 - 28) / 8 - 0.5f, sy, 1, sh, rgb(0, 0, 0), 40); grad2D(X + 14, sy, W0 - 28, 40, rgb(255, 236, 190), 70, 70, 0, 0); R(X + 14, sy, W0 - 28, 3, rgb(255, 246, 214)); 
    float cw = (W0 - 28) / NGOODS, base = sy + sh - 6; if (!by) { float cx = X + 14 + cw * bx; R(cx + 3, sy + 5, cw - 6, sh - 5, ORANGE, 70); grad2D(cx + 3, sy + 5, cw - 6, sh - 5, rgb(255, 214, 120), 20, 20, 130, 130); }
    R(X + 10, sy + sh, W0 - 20, 24, INK); R(X + 12, sy + sh, W0 - 24, 21, rgb(214, 196, 164)); R(X + 12, sy + sh, W0 - 24, 3, rgb(255, 244, 218)); R(X + 12, sy + sh + 18, W0 - 24, 3, ORANGE);
    for (int i = 0; i < NGOODS; i++) {
        bool s = !by && i == bx, gone = i == G_MASK && rob::maskOwned; float cx = X + 14 + cw * (i + 0.5f), lift = s ? 5 + 2 * sinf(T * 5) : 0, sc = s ? 1.18f : 1.0f; if (buyT > 0 && buyG == i) { float q = 1 - buyT / 0.6f; lift += sinf(std::min(1.f, q * 1.6f) * PI) * 6; sc *= 1 + 0.06f * sinf(q * PI); }
        pen(cx, base - lift, sc, gone ? (uint8_t)(a * 0.35f) : a); product(i); pen(0, 0, 1, a); snprintf(b, sizeof b, gone ? "GOT IT" : "$%d", GOODS[i].price); float z = gone ? 1.3f : 1.75f, w = textWidth(b, z) + 14; D(cx - w / 2, sy + sh + 2, w, 17, 3, s ? ORANGE : rgb(255, 250, 236)); WC(cx, sy + sh + 10.5f - 3.5f * z, b, z, s ? white : INK);
    }
    // the rack
    float ry = sy + sh + 34; Rack &rk = rackAt(store); R(X + 14, ry, W0 - 28, 122, rgb(28, 22, 20)); R(X + 14, ry, W0 - 28, 19, ORANGE); W(X + 24, ry + 4, "SCRATCHERS", 1.7f, white); { const char *t = "SOMEBODY HAS TO WIN. STATISTICALLY."; W(X + W0 - 24 - textWidth(t, 1.3f), ry + 5.5f, t, 1.3f, rgb(255, 232, 214)); }
    float ww = (W0 - 28) / (float)NKIND; for (int j = 0; j < NKIND; j++) {
        const int i = ORDER[j]; bool s = by && j == bx, none = rk.left[i] <= 0; float cx = X + 14 + ww * (j + 0.5f), sc = s ? 0.186f : 0.172f, w = 620 * sc, h = 412 * sc, yy = ry + 70 - h / 2; if (s) { D(cx - w / 2 - 5, yy - 5, w + 10, h + 10, 6, ORANGE); D(cx - w / 2 - 3, yy - 3, w + 6, h + 6, 5, rgb(255, 226, 150)); }
        thumb(i, cx - w / 2, yy, sc, a); pen(0, 0, 1, a); if (none) { D(cx - w / 2, yy, w, h, 4, rgb(20, 16, 14), 170); Q(cx - w / 2, yy + h * 0.36f, cx + w / 2, yy + h * 0.30f, cx + w / 2, yy + h * 0.62f, cx - w / 2, yy + h * 0.68f, rgb(206, 52, 30)); WC(cx, yy + h * 0.49f - 6, "SOLD OUT", 1.8f, white); }
        snprintf(b, sizeof b, "$%d", KIND[i].price); float tw = textWidth(b, 1.9f) + 14; float ty = yy + h - 14; D(cx - w / 2 - 7, ty - 1, tw + 2, 21, 4, INK); D(cx - w / 2 - 6, ty, tw, 19, 3, rgb(255, 214, 84)); W(cx - w / 2 + 1, ty + 3, b, 1.9f, INK); if (!none) { snprintf(b, sizeof b, "%d LEFT", rk.left[i]); float lw = textWidth(b, 1.25f) + 10; D(cx + w / 2 - lw + 4, yy + h - 9, lw, 14, 3, INK); W(cx + w / 2 - lw + 9, yy + h - 6.4f, b, 1.25f, CREAM); }
    }
    // what you're looking at
    float iy = ry + 128, dx = deny > 0 ? sinf(deny * 60) * 5 * deny / 0.3f : 0; R(X + 2, iy, W0 - 4, Y + H - 2 - iy, rgb(58, 46, 40)); R(X + 2, iy, W0 - 4, 2, rgb(92, 74, 62)); R(X + 14, iy + 9, 6, 48, ORANGE); const int kd = by ? ORDER[bx] : 0; const char *nm = by ? KIND[kd].name : GOODS[bx].name; W(X + 34, iy + 10, nm, 2.7f, CREAM);
    if (toastT > 0) { float q = clampf(toastT / 0.25f, 0, 1); chat2D(X + 34, iy + 35, toast, 2.1f, mood == 0 ? rgb(255, 170, 120) : mood == 1 ? rgb(170, 230, 130) : CREAM, (uint8_t)(a * q)); } else chat2D(X + 34, iy + 35, by ? KIND[kd].rule : GOODS[bx].line, 2.1f, dim, a);
    int price = by ? KIND[kd].price : GOODS[bx].price; snprintf(b, sizeof b, "$%d", price); float R1 = X + W0 - 28 + dx; W(R1 - textWidth(b, 3.6f), iy + 9, b, 3.6f, wallet::total() < price ? rgb(255, 120, 90) : white); char c[40]; if (by) snprintf(c, sizeof c, "TOP PRIZE %s", mon(topPrize(kd))); else if (bx == G_TREMOR) snprintf(c, sizeof c, "45 SEC OF SPRINT"); else if (bx == G_MASK) snprintf(c, sizeof c, rob::maskOwned ? "YOURS" : "HIDES YOUR FACE"); else if (bx == G_KIT) snprintf(c, sizeof c, "FULL HEALTH"); else snprintf(c, sizeof c, "+%d HEALTH", GOODS[bx].heal);
    float cw2 = textWidth(c, 1.5f) + 16; D(R1 - cw2, iy + 39, cw2, 16, 3, by ? rgb(176, 122, 34) : rgb(66, 120, 84)); W(R1 - cw2 + 8, iy + 42, c, 1.5f, white);
    hud::drawPrompt(480, 498, by ? "X: BUY AND SCRATCH   STICK: LOOK AROUND   O: LEAVE" : "X: BUY   STICK: LOOK AROUND   O: LEAVE", 2.0f, a, 1); end2D();
}
// ---------------------------------------------------------------- the counter, from above
static void token(float x, float y, float s, float squash, float ang) {   // your scratching coin
    pen(x, y, s); E(5, 9, 27, 26 * squash, rgb(0, 0, 0), 80, ang); E(0, 3, 27, 27 * squash, rgb(104, 66, 22), 255, ang); E(0, 0, 27, 27 * squash, rgb(236, 180, 72), 255, ang); E(0, 0, 23.5f, 23.5f * squash, rgb(176, 118, 36), 255, ang); E(0.6f, 0.8f, 22, 22 * squash, rgb(224, 164, 60), 255, ang); WC(0, -5.6f * squash, "25/8", 1.65f, rgb(128, 80, 24)); WC(0.8f, -4.8f * squash, "25/8", 1.65f, rgb(255, 226, 140)); E(-10, -13 * squash, 9, 3, rgb(255, 246, 208), 190, -0.7f); pen(0, 0, 1);
}
static void counter() {
    static GLuint tex = 0; if (!tex) { std::vector<uint8_t> px(128 * 128 * 4); for (int i = 0; i < 128 * 128; i++) { uint32_t h = act::hashi(i % 128 / 2, i / 256, 21); int v = (int)(act::hashi(i, 3, 8) & 7) - 4; RGB c = (h & 63) == 0 ? rgb(214, 132, 78) : (h & 63) == 1 ? rgb(120, 150, 140) : (h & 63) < 5 ? rgb(196, 176, 146) : rgb(226, 208, 176); px[i * 4] = (uint8_t)(c.r + v); px[i * 4 + 1] = (uint8_t)(c.g + v); px[i * 4 + 2] = (uint8_t)(c.b + v); px[i * 4 + 3] = 255; } tex = makeTexture(128, 128, px.data(), true, true); }
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tex); Vtx v[6]; int k = 0; for (int i : {0, 1, 2, 0, 2, 3}) { float x = i == 1 || i == 2 ? 960.f : 0, y = i > 1 ? 544.f : 0; v[k++] = {x, y, 0, x / 190, y / 190, 255, 255, 255, 255}; } drawArrays(v, 6); glDisable(GL_TEXTURE_2D);
    pen(0, 0, 1); grad2D(0, 0, 960, 200, rgb(255, 244, 214), 70, 40, 0, 0); grad2D(0, 260, 960, 284, rgb(70, 40, 22), 0, 0, 130, 130); grad2D(0, 0, 150, 544, rgb(70, 40, 22), 70, 0, 0, 70); grad2D(810, 0, 150, 544, rgb(70, 40, 22), 0, 70, 70, 0);
    // the rubber mat
    D(133, -30, 700, 488, 16, rgb(0, 0, 0), 70); D(128, -36, 700, 488, 16, rgb(44, 36, 33)); D(134, -30, 688, 476, 12, rgb(58, 47, 42)); for (int i = 0; i < 26; i++) for (int s = 0; s < 2; s++) C(s ? 812 : 145, 6 + i * 17, 2.6f, rgb(40, 33, 30));
}
static void rays(float r, int al0) {   // light coming off a winner, gone by the time it reaches the edges
    Vtx v[14 * 3]; int k = 0; for (int i = 0; i < 14; i++) { float a = T * 0.35f + i * 2 * PI / 14, b = a + PI / 14; v[k++] = {480, 226, 0, 0, 0, 255, 214, 96, (uint8_t)al0}; v[k++] = {480 + cosf(a) * r, 226 + sinf(a) * r, 0, 0, 0, 255, 206, 84, 0}; v[k++] = {480 + cosf(b) * r, 226 + sinf(b) * r, 0, 0, 0, 255, 206, 84, 0}; } drawArrays(v, k);
}
static void props() {
    // the edge of the counter, on your side
    R(0, 510, 960, 34, rgb(58, 40, 30)); R(0, 510, 960, 4, ORANGE); R(0, 508, 960, 2, rgb(255, 232, 200)); R(0, 514, 960, 3, rgb(30, 20, 16));
    // leave a penny
    C(64, 98, 58, rgb(0, 0, 0), 60); C(60, 92, 57, rgb(150, 58, 30)); C(60, 91, 53, rgb(226, 92, 48)); C(60, 93, 43, rgb(150, 54, 26)); C(60, 95, 40, rgb(186, 72, 36)); static const float PN[7][3] = {{44, 84, 0}, {70, 76, 1}, {60, 104, 0}, {82, 98, 0}, {38, 106, 1}, {76, 118, 0}, {54, 122, 0}}; for (auto &p : PN) { C(p[0] + 1.5f, p[1] + 2.5f, 10, rgb(70, 26, 12), 160); C(p[0], p[1], 10, p[2] ? rgb(176, 182, 188) : rgb(178, 98, 52)); C(p[0], p[1], 7.6f, p[2] ? rgb(214, 218, 222) : rgb(216, 136, 80)); E(p[0] - 3, p[1] - 4, 3, 1.4f, rgb(255, 255, 255), 130, -0.7f); }
    Q(14, 160, 108, 154, 110, 184, 17, 190, rgb(255, 250, 236)); W(24, 164, "LEAVE A", 1.25f, INK); W(24, 175, "PENNY. OR TWENTY", 0.9f, rgb(188, 58, 22));
    // coffee, from above
    E(896, 456, 58, 56, rgb(0, 0, 0), 60); C(886, 446, 54, rgb(250, 246, 236)); C(886, 446, 47, rgb(206, 196, 178)); C(886, 446, 44, rgb(86, 48, 28)); C(886, 446, 38, rgb(112, 66, 38)); E(880, 440, 22, 14, rgb(168, 112, 70), 150, 0.5f); E(888, 450, 13, 8, rgb(200, 150, 104), 150, 0.5f); for (int i = 0; i < 3; i++) { float q = fmodf(T * 0.22f + i / 3.f, 1); E(884 + sinf(T * 1.1f + i * 2) * 14, 440 - q * 46, 10 + q * 13, 7 + q * 10, rgb(255, 255, 255), (int)(46 * sinf(q * PI))); }
}
static void drawCard() {
    char b[64]; const Kind &K = KIND[card.kind]; bool jp = phase == DONE && won >= 5000; begin2D(); counter(); if (phase == DONE && won > 0) { rays((jp ? 900 : 680) * hud::easeOut(pt / 0.4f), jp ? 255 : 210); if (jp) rays(620 * hud::easeOut(pt / 0.6f), 200); } props();
    // the ones that came before
    for (int i = std::max(0, npile - 4), n = 0; i < npile; i++, n++) { static Card c; static int have = -1; if (have != pile[i]) { uint64_t keep = seed; seed = 91; print(c, pile[i], 0); seed = keep; have = pile[i]; } pen(12 + (i * 7 % 5) * 3, 214 + n * 50, 0.158f); art(pile[i]); for (int j = 0; j < c.n; j++) D(c.s[j].x - c.s[j].w / 2, c.s[j].y - c.s[j].h / 2, c.s[j].w, c.s[j].h, c.s[j].r, rgb(238, 230, 212)); D(0, 0, 620, 412, 14, rgb(60, 34, 18), 70); pen(0, 0, 1); }
    // a receipt with the state of play
    { float x = 836, y = 24; Q(x + 5, y + 6, x + 119, y + 4, x + 121, y + 160, x + 6, y + 162, rgb(0, 0, 0), 60); R(x, y, 114, 154, rgb(252, 248, 236)); for (int i = 0; i < 9; i++) Q(x + i * 12.67f, y + 154, x + (i + 1) * 12.67f, y + 154, x + (i + 0.5f) * 12.67f, y + 160, x + (i + 0.5f) * 12.67f, y + 160, rgb(252, 248, 236)); WC(x + 57, y + 10, brand ? "25/8" : "KIOSK", 2.4f, ORANGE); for (int i = 0; i < 12; i++) R(x + 9 + i * 8.2f, y + 34, 5, 1.4f, rgb(170, 158, 140)); chat2D(x + 10, y + 42, "Cash", 1.6f, rgb(120, 106, 88)); snprintf(b, sizeof b, "%s", mon(wallet::total())); float z = std::min(2.2f, 94 / textWidth(b, 1)); W(x + 10, y + 57, b, z, rgb(38, 120, 58)); chat2D(x + 10, y + 82, "Last prize", 1.6f, rgb(120, 106, 88));
      static int lastWon = 0; if (phase == DONE) lastWon = won; W(x + 10, y + 97, lastWon ? mon(lastWon) : "NOPE", std::min(2.2f, 94 / textWidth(mon(std::max(1, lastWon)), 1)), INK); for (int i = 0; i < 12; i++) R(x + 9 + i * 8.2f, y + 120, 5, 1.4f, rgb(170, 158, 140)); snprintf(b, sizeof b, "%d LEFT TODAY", rackAt(store).left[card.kind]); WC(x + 57, y + 130, b, std::min(1.4f, 98 / textWidth(b, 1)), INK); }
    // the card: slid across the counter, squared up
    float q = phase == SLIDE ? hud::easeBack(pt / 0.36f) : 1, ang = phase == SLIDE ? (1 - q) * 0.5f : shake > 0 ? sinf(T * 46) * 0.012f * shake : 0; bool turned = fabsf(ang) > 1e-4f; float ddx = shake > 0 ? sinf(T * 61) * 7 * shake : 0, ddy = (1 - q) * -520;
    if (turned) { sfSync(); glPushMatrix(); float c = cosf(ang), s = sinf(ang), mx = CX + 310, my = CY + 206; M4 m = m4trans(mx + ddx, my + ddy, 0); m.m[0] = c; m.m[1] = s; m.m[4] = -s; m.m[5] = c; M4 t = m * m4trans(-mx, -my, 0); glMultMatrixf(t.m); }
    pen(CX, CY, 1); art(card.kind); bool lit = phase == DONE; if (lit) for (int p = 0; p < 2; p++) for (int i = 0; i < card.n; i++) { if (card.s[i].key == (p == 1)) under(card, i, true); } else for (int i = 0; i < card.n; i++) under(card, i, false);
    if (!foilTex) foilTex = makeTexture(FW, FH, foil.data(), true, false); else { glBindTexture(GL_TEXTURE_2D, foilTex); if (foilDirty) glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, FW, FH, 0, GL_RGBA, GL_UNSIGNED_BYTE, foil.data()); } foilDirty = false;
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, foilTex); { Vtx v[6]; int k = 0; for (int i : {0, 1, 2, 0, 2, 3}) { float u = i == 1 || i == 2, w = i > 1; v[k++] = {CX + K.zx + u * K.zw, CY + K.zy + w * K.zh, 0, u, w, 255, 255, 255, 255}; } drawArrays(v, 6); } glDisable(GL_TEXTURE_2D);
    if (phase != DONE) { float u = fmodf(T * 0.4f, 1.9f); for (int i = 0; i < card.n; i++) { Spot &s = card.s[i]; if (s.open || s.left < 0.97f) continue; float x = s.x + ((s.x + s.y) / 900 - u + 0.3f) * -260; if (fabsf(x - s.x) < s.w / 2 - 12) { float h = s.h / 2 - 6; if (s.r > 20) { float e = x - s.x; h = sqrtf(std::max(0.f, (s.r - 4) * (s.r - 4) - e * e)) - 4; } if (h > 4) Q(x - 2, s.y - h, x + 6, s.y - h, x + 2, s.y + h, x - 6, s.y + h, rgb(255, 255, 255), 110); } } }   // a glint on whatever's still covered
    pen(CX, CY, 1); for (auto &f : flakes) { float c = cosf(f.a) * f.r, s = sinf(f.a) * f.r; int a = f.t > 5 ? (int)(255 * (7 - f.t) / 2) : 255; Q(f.x - c * 1.5f + 1, f.y - s * 1.5f + 1.6f, f.x + s + 1, f.y - c + 1.6f, f.x + c * 1.5f + 1, f.y + s * 1.5f + 1.6f, f.x - s + 1, f.y + c + 1.6f, INK, a / 3); Q(f.x - c * 1.5f, f.y - s * 1.5f, f.x + s, f.y - c, f.x + c * 1.5f, f.y + s * 1.5f, f.x - s, f.y + c, f.c, a); }
    if (turned) { sfSync(); glPopMatrix(); } pen(0, 0, 1);
    for (auto &d : drops) { if (d.kind) { float c = cosf(d.a) * d.r, s = sinf(d.a) * d.r * 0.5f; Q(d.x - c, d.y - s, d.x + s, d.y - c * 0.5f, d.x + c, d.y + s, d.x - s, d.y + c * 0.5f, d.c); } else { float sq = std::max(0.16f, fabsf(cosf(d.a))); E(d.x, d.y + 1.5f, d.r, d.r * sq, rgb(140, 88, 26)); E(d.x, d.y, d.r, d.r * sq, rgb(255, 208, 84)); E(d.x, d.y, d.r * 0.66f, d.r * 0.66f * sq, rgb(236, 172, 56)); } }
    if (phase != DONE && phase != SLIDE) { float w = tilt * sinf(T * 40) * 0.10f; token(coinX + 9, coinY - 24, 1, 1 - 0.16f * tilt + w, 0.5f); }
    if (jp && pt < 3.2f) { float in = clampf(pt / 0.3f, 0, 1), out = clampf((3.2f - pt) / 0.35f, 0, 1), z = 13 * (1 + (1 - in) * 1.2f) * (0.94f + 0.06f * sinf(T * 9)); uint8_t a = (uint8_t)(255 * std::min(in, out)); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(20, 13, 9), (uint8_t)(a * 0.68f)); float tw = textWidth("JACKPOT", z), jx = sinf(T * 50) * 4 * clampf(1 - pt, 0, 1); hud::comicText(480 - tw / 2 + jx, 116, "JACKPOT", z, fmodf(T, 0.3f) < 0.15f ? rgb(255, 214, 84) : ORANGE, a, 0.14f, true); snprintf(b, sizeof b, "%s", mon((int)shown)); z = 8; hud::comicText(480 - textWidth(b, z) / 2, 252, b, z, rgb(255, 255, 255), a, 0.1f, false); }
    if (phase == DONE) {   // how it went
        float e = hud::easeBack(pt / 0.32f), y = 444; uint8_t a = (uint8_t)(255 * clampf(pt / 0.12f, 0, 1)); RGB bg = won ? ORANGE : rgb(70, 58, 52); float x = 150 - (1 - e) * 240, w = 660; pen(0, 0, 1, a); hud::slant2D(x + 7, y + 8, w, 58, 16, rgb(0, 0, 0), al(110)); hud::slant2D(x - 5, y - 5, w + 10, 68, 17, INK, a); hud::slant2D(x, y, w, 58, 16, bg, a);
        int cost = K.price; const char *t = jp ? "JACKPOT!" : won > cost ? "WINNER!" : won ? "MONEY BACK" : "NOT A WINNER"; W(x + 30, y + (won ? 9 : 10), t, won ? 3.3f : 2.7f, rgb(255, 255, 255)); chat2D(x + 24, y + 37, quip, 1.95f, won ? rgb(255, 236, 214) : rgb(200, 186, 166), a);
        if (won) { snprintf(b, sizeof b, "+%s", mon((int)shown)); float z = 5.2f, bw = textWidth(b, z); hud::comicText(x + w - 24 - bw, y + 10, b, z, rgb(255, 226, 120), a, 0.1f, false); }
    }
    static char pr[96]; if (phase == DONE) { if (rackAt(store).left[card.kind] > 0) snprintf(pr, sizeof pr, "X: ANOTHER ONE, $%d   O: BACK TO THE SHOP", K.price); else snprintf(pr, sizeof pr, "O: BACK TO THE SHOP"); if (pt > (jp ? 1.6f : 0.45f)) hud::drawPrompt(480, 524, pr, 1.75f, 255, 1); }
    else { if (autoI >= 0) snprintf(pr, sizeof pr, "X: JUST SHOW ME"); else snprintf(pr, sizeof pr, "RUB THE SCREEN, OR   X: HOLD AND STEER   TRIANGLE: SCRATCH IT ALL   O: LEAVE"); float w = autoI >= 0 ? 210 : 716; hud::round2D(480 - w / 2, 464, w, 36, 18, INK, 215); hud::drawPrompt(480, 476, pr, 1.75f, 255, 1); }
    end2D();
}
void draw() { if (page == SHOP) drawShop(); else if (page == CARD) drawCard(); }

// ---------------------------------------------------------------- books and tests
void save(ByteW &w) { rn(); w.put((int)1); w.put(seed); w.put(nBought); w.put(nSpent); w.put(nWon); w.put(nBest); w.put(nCold); w.put(coldSpent); int n = 0; for (auto &r : racks) n += r.day == day; w.put(n); for (auto &r : racks) if (r.day == day) { w.put(r.store); w.put(r.day); w.put((int)NKIND); for (int l : r.left) w.put(l); } }
void load(ByteR &r) {
    int v = r.get<int>(); if (!r.ok || v != 1) return; uint64_t s = r.get<uint64_t>(); int a[6]; for (int &i : a) i = r.get<int>(); int n = r.get<int>(); if (!r.ok || n < 0 || n > 256) return; if (s) seed = s; nBought = a[0]; nSpent = a[1]; nWon = a[2]; nBest = a[3]; nCold = std::max(0, std::min(5, a[4])); coldSpent = a[5];
    racks.clear(); for (int i = 0; i < n && r.ok; i++) { Rack k; k.store = r.get<int>(); k.day = r.get<int>(); int nk = r.get<int>(); if (!r.ok || nk < 0 || nk > 16) return; for (int j = 0; j < NKIND; j++) k.left[j] = KIND[j].stock; for (int j = 0; j < nk; j++) { int l = r.get<int>(); if (j < NKIND) k.left[j] = std::max(0, std::min(KIND[j].stock, l)); } if (r.ok && k.store >= 0 && k.store < rob::count()) racks.push_back(k); }
}
static bool sim(int n) {   // what the cards really give back, and whether they're honest about it
    bool ok = true; uint64_t keep = seed; seed = 0x25825825825ull; for (int k = 0; k < NKIND; k++) {
        double paid = 0, exact = 0; int wins = 0, bad = 0, checked = std::min(n, 40000); for (auto &o : KIND[k].odds) exact += o.prize * (o.per / 1e6); for (int i = 0; i < n; i++) { int p = drawPrize(k); paid += p; wins += p > 0; }
        for (auto &o : KIND[k].odds) for (int i = 0; i < 400; i++) { Card c; print(c, k, o.prize); bad += judge(c) != o.prize; } for (int i = 0; i < checked; i++) { Card c; int p = drawPrize(k); print(c, k, p); bad += judge(c) != p; }
        double got = 100 * paid / n / KIND[k].price, ex = 100 * exact / KIND[k].price; bool good = got > 65 && got < 75 && ex > 65 && ex < 75 && !bad; ok &= good; printf("MART %s $%d: gives back %.1f%% (on paper %.1f%%), wins 1 in %.2f, misprints %d %s\n", KIND[k].name, KIND[k].price, got, ex, n / (double)std::max(1, wins), bad, good ? "ok" : "BAD"); }
    seed = keep; printf("MART SIM %s\n", ok ? "OK" : "FAILED"); fflush(stdout); return ok;
}
bool debug(const char *s) {
    int a, b; float x, y; if (strncmp(s, "mart ", 5)) return false; s += 5;
    if (sscanf(s, "open %d", &a) == 1) open(a, true, 0); else if (sscanf(s, "look %d,%d", &a, &b) == 2) { bx = a; by = b; } else if (sscanf(s, "hp %d", &a) == 1) P.health = (float)a;
    else if (sscanf(s, "deal %d,%d", &a, &b) == 2) deal(a, b); else if (sscanf(s, "buy %d", &a) == 1) buyCard(a); else if (sscanf(s, "eat %d", &a) == 1) buyGood(a); else if (sscanf(s, "sim %d", &a) == 1) sim(a);
    else if (sscanf(s, "finger %f,%f", &x, &y) == 2) { if (!fakeOn) { fakeX = x; fakeY = y; } fakeOn = true; fakeTX = x; fakeTY = y; } else if (!strncmp(s, "lift", 4)) fakeOn = false; else if (sscanf(s, "coin %f,%f", &x, &y) == 2) { coinX = x; coinY = y; }
    else if (!strncmp(s, "stat", 4)) { int op = 0; for (int i = 0; i < card.n; i++) op += card.s[i].open; Rack &r = rackAt(store); printf("MART page %d phase %d open %d of %d won %d | bought %d spent %d paid %d best %d | store %d left %d %d %d %d | hp %.0f cash %d bank %d mask %d\n", page, phase, op, card.n, won, nBought, nSpent, nWon, nBest, store, r.left[0], r.left[1], r.left[2], r.left[3], P.health, money, wallet::bank, rob::maskOwned); fflush(stdout); }
    return true;
}
}
