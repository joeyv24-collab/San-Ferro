#include "phone.h"
#include "texts.h"
#include "errands.h"
#include "hud.h"
#include "audio.h"
namespace phone {
static const RGB DIM = {176, 162, 142}, GOODC = {150, 214, 110}, BADC = {255, 128, 88};
static const char *mon(int n) { static char o[8][16]; static int k = 0; char *b = o[k = (k + 1) & 7]; if (n >= 1000) snprintf(b, 16, "$%d,%03d", n / 1000, n % 1000); else snprintf(b, 16, "$%d", n); return b; }
static void nice(const char *s, char *o, size_t n) { size_t i = 0; bool up = true; for (; s[i] && i + 1 < n; i++) { char c = s[i]; o[i] = !up && c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; up = c == ' '; } o[i] = 0; }
static void right(float x, float y, const char *t, float s, RGB c) { chat2D(x - chatWidth(t, s), y, t, s, c); }
int tips() { return (int)econ::mail.size(); }
// ---------------------------------------------------------------- the group chat, the way it looks on a phone
void drawTexts(int cur) {
    float X = 40, Y = 84, W = 520, H = 396; hud::frame2D(X, Y, W, H, 255); rect2D(X + 2, Y + 2, W - 4, 34, rgb(58, 46, 40)); chat2D(X + 60, Y + 11, "The Girls", 2.4f, hud::CREAM); chat2D(X + W - 60 - chatWidth("3 people", 1.8f), Y + 13, "3 people", 1.8f, DIM);
    float y = Y + H - 16; int n = texts::count(), shown = 0; static float fx[12], fy[12]; static int fw[12]; int nf = 0; if (!n) { const char *t = "Nobody's said anything yet."; chat2D(X + W / 2 - chatWidth(t, 2.2f) / 2, Y + H / 2, t, 2.2f, DIM); }
    for (int i = 0; i < n && nf < 12; i++) {
        const texts::Entry &e = texts::entry(i); char row[3][72]; int k = chatWrap(e.text, 2.0f, 300, row, 3); float w = 0; for (int r = 0; r < k; r++) w = std::max(w, chatWidth(row[r], 2.0f)); w += 26; float h = k * 19 + 15; if (y - h < Y + 44) break; y -= h; bool mine = e.who == econ::who; float x = mine ? X + W - 24 - w - 34 : X + 58; bool first = i + 1 >= n || texts::entry(i + 1).who != e.who;
        hud::round2D(x, y, w, h, 11, mine ? hud::ORANGE : rgb(240, 230, 212), 255); for (int r = 0; r < k; r++) chat2D(x + 13, y + 9 + r * 19, row[r], 2.0f, mine ? rgb(255, 255, 255) : hud::INK); if (first) { fx[nf] = mine ? X + W - 38 : X + 36; fy[nf] = y + h - 15; fw[nf++] = e.who; char t[40], nm[16]; nice(crew::name(e.who), nm, sizeof nm); snprintf(t, sizeof t, "%s  %d:%02d", nm, (int)e.min / 60, (int)e.min % 60); y -= 15; chat2D(mine ? x + w - chatWidth(t, 1.5f) - 4 : x + 4, y + 1, t, 1.5f, DIM); } y -= 7; shown++;
    }
    X = 590; W = 330; hud::frame2D(X, Y, W, H, 255); rect2D(X + 2, Y + 2, W - 4, 34, rgb(58, 46, 40)); chat2D(X + 54, Y + 11, "Tip-offs", 2.4f, hud::CREAM); float ty = Y + 48; if (econ::mail.empty()) chat2D(X + 20, ty + 8, "Nothing from the dealers today.", 2.0f, DIM);
    for (size_t i = 0; i < econ::mail.size() && ty < Y + H - 60; i++) { auto &m = econ::mail[i]; bool s = (int)i == cur; char low[96], row[3][72], b[24]; snprintf(low, sizeof low, "%s", m.text); { bool up = true; for (char *p = low; *p; p++) { if (*p >= 'A' && *p <= 'Z') { if (!up) *p += 32; up = false; } if (*p == '.' || *p == ':' || *p == '!') up = true; } } int k = chatWrap(low, 1.9f, W - 62, row, 3); float h = k * 18 + 30; if (s) { rect2D(X + 10, ty - 3, W - 20, h + 2, hud::INK); rect2D(X + 13, ty, W - 26, h - 4, hud::CREAM); rect2D(X + 13, ty, 6, h - 4, hud::ORANGE); } for (int r = 0; r < k; r++) chat2D(X + 28, ty + 7 + r * 18, row[r], 1.9f, s ? hud::INK : hud::CREAM); int left = (int)((m.expiresDay * 1440.f + m.expiresMin - (day * 1440.f + minutes)) / 60.f); snprintf(b, sizeof b, m.cheap ? "Selling cheap  %dh left" : "Paying extra  %dh left", left); chat2D(X + 28, ty + 8 + k * 18, b, 1.6f, m.cheap ? rgb(70, 150, 80) : hud::ORANGE); ty += h + 6; }
    if (!econ::mail.empty()) hud::drawPrompt(936, 512, "X: SET WAYPOINT", 1.8f, 255, 2);
    end2D(); for (int i = 0; i < nf; i++) drawFace(fw[i], fx[i], fy[i], 14, crew::color(fw[i])); begin2D(); (void)shown; texts::readAll();
}

// ---------------------------------------------------------------- everything about product, on one page
struct Deal { int dealer, good, price, left; bool buy; float k; };   // buy: he's selling cheap, you'd be buying
static std::vector<Deal> deals; static int cur = 0, first = 0; static const int ORDER[8] = {0, 1, 2, 3, 6, 7, 4, 5};
void openTrade() {
    deals.clear(); cur = first = 0; float now = day * 1440.f + minutes;
    for (auto &m : econ::mail) { Deal d; d.dealer = m.dealer; d.good = m.good; d.buy = m.cheap; d.price = m.cheap ? econ::sellPrice(m.dealer, m.good) : econ::buyPrice(m.dealer, m.good); d.left = std::max(0, (int)((m.expiresDay * 1440.f + m.expiresMin - now) / 60)); d.k = 100 + (float)d.price / econ::GOODS[m.good].base; deals.push_back(d); }
    for (int g : {0, 1, 2, 3, 6, 7}) for (int side = 0; side < 2; side++) { Deal b = {-1, g, 0, -1, side == 1, 0}; for (size_t i = 0; i < econ::dealers.size(); i++) { if (!econ::dealers[i].found) continue; int p = side ? econ::sellPrice((int)i, g) : econ::buyPrice((int)i, g); if (!p) continue; float r = (float)p / econ::GOODS[g].base, k = side ? 2 - r : r; if (b.dealer < 0 || k > b.k) { b.dealer = (int)i; b.price = p; b.k = k; } }
        if (b.dealer >= 0 && b.k > 1.03f) { bool dup = false; for (auto &d : deals) dup |= d.dealer == b.dealer && d.good == g && d.buy == b.buy; if (!dup) { int have = econ::stash[g]; for (int c = 0; c < econ::CREW; c++) for (auto &q : econ::carry[c]) have += q.goods[g]; if (!side && have) b.k += 10; deals.push_back(b); } } }
    std::stable_sort(deals.begin(), deals.end(), [](const Deal &a, const Deal &b) { return a.k > b.k; });
}
void updateTrade(const Input &in, bool &close) {
    static float rep = 0; int n = (int)deals.size(), mv = in.pressed & B_UP ? -1 : in.pressed & B_DOWN ? 1 : 0; if (fabsf(in.ly) > 0.6f) { if ((rep -= 1 / 30.f) <= 0) { mv = in.ly > 0 ? 1 : -1; rep = 0.18f; } } else rep = 0; if (!n) return; if (mv) { cur = (cur + mv + n) % n; audio::ui(0); } if (cur < first) first = cur; if (cur > first + 6) first = cur - 6;
    if (in.pressed & B_CROSS) { auto &d = econ::dealers[deals[cur].dealer]; ui::waypoint = true; ui::wpX = d.x; ui::wpZ = d.z; showPopup("WAYPOINT SET"); close = true; }
    if (in.pressed & B_SQUARE) for (int i = 0; i < econ::CREW; i++) if (i != econ::who && !errands::out(i)) { close = true; errands::open(i); break; }
}
void drawTrade() {
    float X = 28, Y = 84, W = 494, H = 396; char b[64]; hud::frame2D(X, Y, W, H, 255); text2D(X + 54, Y + 14, "WHAT YOU'VE GOT", 2.0f, hud::ORANGE, 255, 0, false); int nb = 0, cap = econ::MAX_CARRY; (void)cap; snprintf(b, sizeof b, "Your bags: %d of %d", econ::carried(), econ::capacity()); right(X + W - 52, Y + 14, b, 1.9f, hud::CREAM); (void)nb;
    int trunk[8] = {0}; for (auto &v : prop::pvs) for (auto &q : v.trunk) for (int g = 0; g < 8; g++) trunk[g] += q.goods[g]; if (Car *c = P.car >= 0 ? &cars[P.car] : 0) if (c->personal < 0) for (auto &q : c->trunk) for (int g = 0; g < 8; g++) trunk[g] += q.goods[g];
    float cx[7] = {X + 178, X + 232, X + 286, X + 340, X + 404, X + 474, 0}; const char *H1[6] = {"YOU", 0, 0, "CARS", "HOME", "EACH"}; int o[2], no = 0; for (int i = 0; i < econ::CREW && no < 2; i++) if (i != econ::who) o[no++] = i; H1[1] = crew::name(o[0]); H1[2] = crew::name(o[1]); float y = Y + 44; for (int i = 0; i < 6; i++) { float s = std::min(1.35f, 50 / textWidth(H1[i], 1)); text2D(cx[i] - textWidth(H1[i], s), y, H1[i], s, DIM, 255, 0, false); } y += 18; int all = 0;
    for (int r = 0; r < 8; r++) { int g = ORDER[r], v[5] = {econ::have(g), 0, 0, trunk[g], econ::stash[g]}; for (int q = 0; q < 2; q++) for (auto &bg : econ::carry[o[q]]) v[1 + q] += bg.goods[g]; int tot = 0; for (int q : v) tot += q; all += tot * econ::GOODS[g].base; if (r & 1) rect2D(X + 14, y - 6, W - 28, 31, rgb(255, 238, 210), 12); rect2D(X + 20, y - 1, 9, 19, hud::INK); rect2D(X + 22, y + 1, 5, 15, econ::GOODS[g].col); chat2D(X + 38, y + 1, econ::GOODS[g].name, 2.1f, tot ? hud::CREAM : rgb(122, 110, 98)); for (int q = 0; q < 5; q++) { snprintf(b, sizeof b, "%d", v[q]); if (v[q]) right(cx[q], y + 1, b, 2.1f, q == 4 ? GOODC : hud::CREAM); else right(cx[q], y + 1, "-", 2.1f, rgb(96, 84, 74)); } right(cx[5], y + 1, mon(econ::GOODS[g].base), 1.9f, DIM); y += 31; }
    rect2D(X + 16, y + 1, W - 32, 2, rgb(120, 96, 66)); y += 13; chat2D(X + 20, y, "All of it, at street price", 2.0f, DIM); right(cx[5], y - 2, mon(all), 2.7f, GOODC); int marked = econ::stashMarked; for (auto &bg : econ::mine()) marked += bg.marked; if (marked) { snprintf(b, sizeof b, "Plus %s in marked bills. See a fence.", mon(marked)); chat2D(X + 20, y + 24, b, 1.8f, BADC); } int found = 0; for (auto &d : econ::dealers) found += d.found; snprintf(b, sizeof b, "Dealers found: %d of %d", found, (int)econ::dealers.size()); chat2D(X + 20, y + (marked ? 43 : 26), b, 1.8f, DIM);
    X = 548; W = 384; hud::frame2D(X, Y, W, H, 255); text2D(X + 54, Y + 14, "TODAY'S DEALS", 2.0f, hud::ORANGE, 255, 0, false); y = Y + 42; if (deals.empty()) { char row[4][72]; int k = chatWrap("Nothing good going. Find more dealers on street corners, or wait for a tip-off.", 2.1f, W - 60, row, 4); for (int r = 0; r < k; r++) chat2D(X + 26, y + 14 + r * 21, row[r], 2.1f, DIM); }
    for (int i = first; i < (int)deals.size() && i < first + 7; i++, y += 49) {
        Deal &d = deals[i]; bool s = i == cur; RGB fg = s ? hud::INK : hud::CREAM; if (s) { rect2D(X + 9, y - 3, W - 18, 49, hud::INK); rect2D(X + 12, y, W - 24, 43, hud::CREAM); rect2D(X + 12, y, 7, 43, d.buy ? rgb(70, 150, 80) : hud::ORANGE); } const char *pl = errands::place(d.dealer); rect2D(X + 28, y + 7, 7, 13, econ::GOODS[d.good].col); snprintf(b, sizeof b, "%s", econ::GOODS[d.good].name); chat2D(X + 42, y + 6, b, 2.2f, fg); chat2D(X + 28, y + 26, pl, 1.75f, s ? rgb(110, 92, 74) : DIM);
        const char *t = d.buy ? "SELLING CHEAP" : "PAYING EXTRA"; float tw = textWidth(t, 1.15f) + 12; rect2D(X + 48 + chatWidth(b, 2.2f), y + 6, tw, 15, d.buy ? rgb(70, 150, 80) : hud::ORANGE); text2D(X + 54 + chatWidth(b, 2.2f), y + 9.5f, t, 1.15f, rgb(255, 255, 255), 255, 0, false); right(X + W - 26, y + 5, mon(d.price), 2.5f, s ? d.buy ? rgb(30, 120, 50) : rgb(200, 66, 20) : d.buy ? GOODC : rgb(255, 170, 100)); int pc = (int)(100.f * d.price / econ::GOODS[d.good].base - 100 + (d.price >= econ::GOODS[d.good].base ? 0.5f : -0.5f)); if (d.left >= 0) snprintf(b, sizeof b, "%+d%%, %dh left", pc, d.left); else snprintf(b, sizeof b, "%+d%%", pc); right(X + W - 26, y + 26, b, 1.7f, s ? rgb(110, 92, 74) : DIM); }
    if (!deals.empty()) hud::drawPrompt(936, 512, "X: SET WAYPOINT   SQUARE: SEND ONE OF THE GIRLS", 1.8f, 255, 2);
}
}
