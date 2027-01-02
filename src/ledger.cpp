// The books. Every change in what you're worth is filed under a heading; the phone shows the week, day by day, and a slip drops down
// on Monday morning with the damage.
#include "act.h"
#include "hud.h"
#include "audio.h"
namespace ledger {
static const char *NAME[NCAT] = {"Dealing", "Robberies", "Side jobs", "Businesses", "Street money", "Product", "Supplies", "Wages", "Property", "Cars", "Clothes + style", "Cops + hospital", "Everything else", "Scratchers"};
struct Week { int in[NCAT], out[NCAT], day[7][2]; };
static std::vector<Week> book; static int week0 = 0, last = -1, tagged = -1, look = 0; static float cardT = 0;
static const int KEEP = 8; int latest = OTHER;
static const char *mon(int n) { static char o[8][16]; static int k = 0; char *b = o[k = (k + 1) & 7]; int a = abs(n); if (a >= 1000000) snprintf(b, 16, "%s$%d,%03d,%03d", n < 0 ? "-" : "", a / 1000000, a / 1000 % 1000, a % 1000); else if (a >= 1000) snprintf(b, 16, "%s$%d,%03d", n < 0 ? "-" : "", a / 1000, a % 1000); else snprintf(b, 16, "%s$%d", n < 0 ? "-" : "", a); return b; }
void tag(int c) { tagged = c; }
static int worth() { int t = money + wallet::bank; for (int i = 0; i < econ::CREW; i++) if (i != econ::who) t += wallet::pocket[i]; return t; }
static int sum(const int *a) { int s = 0; for (int i = 0; i < NCAT; i++) s += a[i]; return s; }
void update() {
    int wk = day / 7; if (book.empty()) { book.push_back(Week()); week0 = wk; }
    if (wk < week0) { week0 = wk; } while (week0 < wk) { bool any = sum(book.back().in) + sum(book.back().out) > 0; book.push_back(Week()); if ((int)book.size() > KEEP) book.erase(book.begin()); week0++; if (any) { cardT = 9; audio::popup(); } }
    int w = worth(); if (last < 0) last = w; int d = w - last; last = w; if (!d) { tagged = -1; return; }
    int c = tagged; tagged = -1; if (c < 0) { if (!playing()) c = TROUBLE; else if (d > 0) c = rob::active() ? HEISTS : jobs::active() ? JOBS : STREET; else c = jobs::active() ? OTHER : act::modal() || ui::active() ? STYLE : OTHER; }
    if (d > 0 || c == TROUBLE) latest = c;
    Week &k = book.back(); (d > 0 ? k.in : k.out)[c] += abs(d); k.day[((day % 7) + 7) % 7][d < 0] += abs(d);
}
static const Week *at(int back) { int i = (int)book.size() - 1 - back; return i >= 0 ? &book[i] : 0; }
void flip(int d) { int n = look - d; if (n >= 0 && n < (int)book.size()) { look = n; } }
static void paper(float x, float y, float w, float h, uint8_t a) {   // a till receipt: torn edges, a coffee ring
    rect2D(x + 7, y + 9, w, h, rgb(0, 0, 0), (uint8_t)(a * 0.4f)); rect2D(x - 3, y - 3, w + 6, h + 6, hud::INK, a); rect2D(x, y, w, h, rgb(244, 234, 210), a); for (float q = x; q < x + w - 1; q += 12) { hud::quad2D(q, y + h - 1, std::min(q + 12, x + w), y + h - 1, q + 6, y + h + 7, q + 6, y + h + 7, hud::INK, a); hud::quad2D(q + 2, y + h - 1, std::min(q + 10, x + w), y + h - 1, q + 6, y + h + 3, q + 6, y + h + 3, rgb(244, 234, 210), a); }
}
static void right(float x, float y, const char *t, float s, RGB c, uint8_t a = 255) { chat2D(x - chatWidth(t, s), y, t, s, c, a); }
void drawPage(float x, float y, float w, float h) {
    if (look >= (int)book.size()) look = 0; const Week *k = at(look); static Week none; if (!k) k = &none; int in = sum(k->in), out = sum(k->out), net = in - out; RGB ink = hud::INK, dim = rgb(120, 106, 88), gr = rgb(38, 120, 58), rd = rgb(190, 56, 30); char b[48];
    paper(x, y, w * 0.6f, h, 255); float px = x + 22, R = x + w * 0.6f - 22, yy = y + 16; int wn = week0 - look + 1; snprintf(b, sizeof b, look ? "WEEK %d" : "WEEK %d, SO FAR", wn); text2D(px, yy, b, 2.8f, ink, 255, 0, false); text2D(R - textWidth("SAN FERRO HOLDINGS", 1.4f), yy + 5, "SAN FERRO HOLDINGS", 1.4f, dim, 255, 0, false); yy += 30;
    auto dash = [&](float q) { for (float a = px; a < R; a += 10) rect2D(a, q, 6, 1.6f, dim, 190); }; dash(yy); yy += 10; int big = 1; for (int i = 0; i < NCAT; i++) big = std::max(big, std::max(k->in[i], k->out[i]));
    for (int side = 0; side < 2; side++) { const int *v = side ? k->out : k->in; text2D(px, yy, side ? "WENT OUT" : "CAME IN", 1.6f, side ? rd : gr, 255, 0, false); right(R, yy - 3, mon(side ? -out : in), 2.3f, side ? rd : gr); yy += 19; int order[NCAT]; for (int i = 0; i < NCAT; i++) order[i] = i; std::sort(order, order + NCAT, [&](int a, int c) { return v[a] > v[c]; }); int shown = 0;
        for (int j = 0; j < NCAT && shown < 5; j++) { int i = order[j]; if (!v[i]) break; chat2D(px, yy, NAME[i], 1.95f, ink); float bw = 150.f * v[i] / big; rect2D(px + 176, yy + 2, std::max(2.f, bw), 10, side ? rd : gr, 210); right(R, yy, mon(v[i]), 1.95f, ink); yy += 19.5f; shown++; } if (!shown) { chat2D(px, yy, side ? "Nothing. Suspicious." : "Nothing yet.", 1.95f, dim); yy += 19.5f; } yy += 7; }
    dash(yy); yy += 10; text2D(px, yy + 3, net >= 0 ? "PROFIT" : "LOSS", 2.4f, ink, 255, 0, false); right(R, yy, mon(net), 3.4f, net >= 0 ? gr : rd);
    // the week, a day at a time
    float gx = x + w * 0.6f + 26, gw = w * 0.4f - 26, gy = y, gh = h * 0.62f; hud::frame2D(gx, gy + 4, gw, gh, 255); text2D(gx + 36, gy + 17, "DAY BY DAY", 1.6f, hud::CREAM, 255, 0, false); int top = 1; for (auto &d : k->day) top = std::max(top, std::max(d[0], d[1])); static const char *DN[] = {"M", "T", "W", "T", "F", "S", "S"}; float base = gy + gh * 0.60f, up = gh * 0.36f, dn = gh * 0.22f;
    for (int i = 0; i < 7; i++) { float bx = gx + 22 + i * (gw - 44) / 7, bw = (gw - 44) / 7 - 7, a = up * k->day[i][0] / top, c = dn * k->day[i][1] / top; if (k->day[i][0]) rect2D(bx, base - a, bw, a, rgb(126, 190, 84)); if (k->day[i][1]) rect2D(bx, base + 3, bw, c, hud::ORANGE); bool now = !look && i == day % 7; text2D(bx + bw / 2 - textWidth(DN[i], 1.5f) / 2, gy + gh - 18, DN[i], 1.5f, now ? hud::ORANGE : rgb(176, 162, 142), 255, 0, false); } rect2D(gx + 18, base, gw - 36, 2.5f, hud::CREAM);
    // and what there is of it altogether, wherever it's kept
    const float fy = gy + gh + 20, fh = h - gh - 16; hud::frame2D(gx, fy, gw, fh, 255); int best = 0; for (int i = 1; i < NCAT; i++) if (k->in[i] > k->in[best]) best = i; int others = 0, stash = 0; for (int i = 0; i < econ::CREW; i++) if (i != econ::who) others += wallet::pocket[i]; for (int g = 0; g < econ::NGOODS; g++) stash += econ::stash[g] * econ::GOODS[g].base;
    struct Row { const char *n; int v; } rw[4] = {{"ON YOU", money}, {"ON THE OTHER TWO", others}, {"IN VENMOO", wallet::bank}, {"GOODS AT HOME", stash}}; float ty = fy + 14; for (auto &q : rw) { text2D(gx + 36, ty, q.n, 1.6f, rgb(198, 182, 156), 255, 0, false); const char *m = mon(q.v); text2D(gx + gw - 36 - textWidth(m, 1.8f), ty - 1, m, 1.8f, q.v ? hud::CREAM : rgb(132, 118, 100), 255, 0, false); ty += 19; }
    for (float a = gx + 36; a < gx + gw - 36; a += 10) rect2D(a, ty + 1, 6, 1.6f, rgb(132, 110, 84), 200); ty += 9; const Week *p = at(look + 1); if (p) { const int df = net - (sum(p->in) - sum(p->out)); snprintf(b, sizeof b, "%s%s", df >= 0 ? "+" : "", mon(df)); } else snprintf(b, sizeof b, "%s", k->in[best] ? NAME[best] : "NOBODY");
    text2D(gx + 36, ty, p ? "ON LAST WEEK" : "BEST EARNER", 1.6f, rgb(198, 182, 156), 255, 0, false); for (char *c = b; *c; c++) if (*c >= 'a' && *c <= 'z') *c -= 32; text2D(gx + gw - 36 - textWidth(b, 1.8f), ty - 1, b, 1.8f, p && b[0] != '+' ? rgb(255, 120, 80) : rgb(150, 214, 110), 255, 0, false);
}
bool slip() { return cardT > 0; }
void card(float dt) {   // Monday's slip
    if (cardT <= 0) return; cardT -= dt; const Week *k = at(1); if (!k) return; int in = sum(k->in), out = sum(k->out), net = in - out; float e = hud::easeOut((9 - cardT) / 0.35f) * clampf(cardT / 0.3f, 0, 1), w = 270, h = 122, x = 480 - w / 2, y = 14 - (1 - e) * (h + 40); RGB dim = rgb(120, 106, 88);
    paper(x, y, w, h, 255); char b[32]; snprintf(b, sizeof b, "WEEK %d", week0); text2D(x + 16, y + 12, b, 2.2f, hud::INK, 255, 0, false); text2D(x + w - 16 - textWidth("THE BOOKS", 1.4f), y + 15, "THE BOOKS", 1.4f, dim, 255, 0, false); chat2D(x + 16, y + 37, "Came in", 1.9f, dim); right(x + w - 16, y + 37, mon(in), 1.9f, rgb(38, 120, 58)); chat2D(x + 16, y + 56, "Went out", 1.9f, dim); right(x + w - 16, y + 56, mon(-out), 1.9f, rgb(190, 56, 30)); for (float a = x + 16; a < x + w - 18; a += 10) rect2D(a, y + 76, 6, 1.6f, dim, 190); text2D(x + 16, y + 90, net >= 0 ? "PROFIT" : "LOSS", 1.9f, hud::INK, 255, 0, false); right(x + w - 16, y + 86, mon(net), 2.9f, net >= 0 ? rgb(38, 120, 58) : rgb(190, 56, 30));
}
void save(ByteW &w) { w.put(week0); w.put((int)NCAT); w.put((int)book.size()); for (auto &k : book) { for (int i = 0; i < NCAT; i++) { w.put(k.in[i]); w.put(k.out[i]); } for (auto &d : k.day) { w.put(d[0]); w.put(d[1]); } } }
void load(ByteR &r) { int w0 = r.get<int>(), nc = r.get<int>(), n = r.get<int>(); if (!r.ok || nc < 0 || nc > 64 || n < 0 || n > 64) return; book.clear(); for (int q = 0; q < n && r.ok; q++) { Week k = Week(); for (int i = 0; i < nc; i++) { int a = r.get<int>(), b = r.get<int>(); if (i < NCAT) { k.in[i] = a; k.out[i] = b; } } for (auto &d : k.day) { d[0] = r.get<int>(); d[1] = r.get<int>(); } if (r.ok) book.push_back(k); } week0 = w0; last = -1; }
bool debug(const char *s) {
    if (!strcmp(s, "ledger stat")) { if (book.empty()) update(); Week &k = book.back(); printf("LEDGER week %d in %d out %d", week0, sum(k.in), sum(k.out)); for (int i = 0; i < NCAT; i++) if (k.in[i] || k.out[i]) printf(" | %s +%d -%d", NAME[i], k.in[i], k.out[i]); printf("\n"); fflush(stdout); return true; }
    if (!strcmp(s, "ledger demo")) { if (book.empty()) update(); for (int q = 0; q < 2; q++) { Week &k = q ? book.back() : book.front(); k.in[DEALS] = 18400 - q * 5200; k.in[HEISTS] = 9600; k.in[JOBS] = 1240; k.in[TAKINGS] = 3360; k.in[STREET] = 870; k.out[PRODUCT] = 6200; k.out[SUPPLIES] = 3000; k.out[WAGES] = 1800; k.out[TROUBLE] = 550; k.out[STYLE] = 340; for (int i = 0; i < 7; i++) { k.day[i][0] = 900 + (i * 3701) % 7400; k.day[i][1] = 300 + (i * 1709) % 3100; } if (!q) { Week n = Week(); book.push_back(n); } } cardT = 9; return true; }
    return false;
}
}
