#include "errands.h"
#include "texts.h"
#include "hud.h"
#include "audio.h"
namespace errands {
using act::dist;
enum { NONE, SELL, FARM };
struct Job { int type = NONE, good = 0, n = 0, dealer = 0, front = 0; float t = 0, dur = 1, x = 0, z = 0; bool half = false; };
static Job job[econ::CREW];
bool out(int w) { return w >= 0 && w < econ::CREW && job[w].type != NONE; }
static const char *mon(int n) { static char o[6][16]; static int k = 0; char *b = o[k = (k + 1) % 6]; if (n >= 1000) snprintf(b, 16, "$%d,%03d", n / 1000, n % 1000); else snprintf(b, 16, "$%d", n); return b; }
const char *place(int d) {   // "FOG ROW" as you'd write it
    static char o[2][40]; static int k = 0; char *b = o[k ^= 1]; const char *s = world::districtName(econ::dealers[d].district); int i = 0; bool up = true; for (; s[i] && i < 27; i++) { char c = s[i]; b[i] = !up && c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; up = c == ' '; } b[i] = 0; int same = 0; for (auto &o2 : econ::dealers) same += o2.district == econ::dealers[d].district;
    if (same > 1) { float dx = econ::dealers[d].x - world::DISTRICTS[econ::dealers[d].district].sx, dz = econ::dealers[d].z - world::DISTRICTS[econ::dealers[d].district].sz; snprintf(b + i, 40 - i, fabsf(dx) > 2.4f * fabsf(dz) ? dx > 0 ? ", east" : ", west" : fabsf(dz) > 2.4f * fabsf(dx) ? dz > 0 ? ", south" : ", north" : dz > 0 ? dx > 0 ? ", southeast" : ", southwest" : dx > 0 ? ", northeast" : ", northwest"); } return b;
}
static const int CAN[6] = {0, 1, 2, 3, econ::G_WEED, econ::G_CRYSTAL};   // fences don't deal with strangers
static int has(int w, int g) { int n = econ::stash[g]; for (auto &b : econ::carry[w]) n += b.goods[g]; return n; }
static int load_(int w, int g) { return std::min(has(w, g), econ::capacity()); }
static int worth(int d, int g, int n) { if (g < econ::G_WEED) return econ::buyPrice(d, g) * n; float keep = econ::glut[d]; int s = 0; for (int i = 0; i < n; i++) { s += econ::buyPrice(d, g); econ::glut[d] += 1; } econ::glut[d] = keep; return s; }
static float trip(float x, float z, int d) { return 22 + dist(x, z, econ::dealers[d].x, econ::dealers[d].z) / 30.f; }
static void from(int w, float &x, float &z) { if (out(w)) { float k = clampf(job[w].t / job[w].dur, 0, 1); x = job[w].x + (econ::dealers[job[w].dealer].x - job[w].x) * k; z = job[w].z + (econ::dealers[job[w].dealer].z - job[w].z) * k; } else if (crew::where(w, x, z) || crew::outAt(w, x, z)) {} else { int h = std::max(0, prop::lastHouse()); x = prop::houses[h].x; z = prop::houses[h].z; } }

// ---------------------------------------------------------------- the page
static bool on = false; static int who = 0, row = 0, sel = 0, first = 0; static float T = 0, deny = 0; static std::vector<int> goods, list;
bool active() { return on; }
static void sortDealers() {
    list.clear(); if (goods.empty()) return; int g = goods[row]; for (size_t i = 0; i < econ::dealers.size(); i++) if (econ::dealers[i].found) list.push_back((int)i);
    int n = out(who) ? job[who].n : load_(who, g); std::sort(list.begin(), list.end(), [&](int a, int b) { int x = worth(a, g, n), y = worth(b, g, n); return x != y ? x > y : a < b; });
    sel = first = 0;
}
void open(int w) {
    who = w; row = 0; T = 0; deny = 0; goods.clear(); if (out(w)) { if (job[w].type != SELL) { texts::say(w, "BUSY"); return; } goods.push_back(job[w].good); } else for (int g : CAN) if (has(w, g)) goods.push_back(g);
    on = true; sortDealers(); audio::ui(1);
}
static int takeOut(int w, int g, int n) { int k = std::min(n, econ::stash[g]); econ::stash[g] -= k; auto &bags = econ::carry[w]; for (auto &b : bags) { int m = std::min(n - k, b.goods[g]); b.goods[g] -= m; k += m; } econ::tidy(bags); return k; }
static void send() {
    int g = goods[row], d = list[sel]; Job &j = job[who]; float x, z; from(who, x, z);
    if (out(who)) { if (j.dealer == d) { on = false; return; } j.x = x; j.z = z; j.dealer = d; j.t = 0; j.dur = trip(x, z, d); j.half = false; texts::fact(econ::who, "REROUTE", 0, "Change of plan. Go to %s, he pays %s.", place(d), mon(econ::buyPrice(d, g))); texts::say(who, "SELL REROUTE"); }
    else { j = Job(); j.type = SELL; j.good = g; j.n = takeOut(who, g, load_(who, g)); j.dealer = d; j.x = x; j.z = z; j.dur = trip(x, z, d); crew::sendOut(who); char nm[16]; snprintf(nm, sizeof nm, "%s", econ::GOODS[g].name); for (char *p = nm; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
        texts::fact(econ::who, "SELL", 0, "Can you take %d %s to %s? He's paying %s.", j.n, nm, place(d), mon(econ::buyPrice(d, g))); texts::say(who, "GO SELL"); }
    on = false; audio::ui(1);
}
void farm(int w, int fr) {
    Job &j = job[w]; j = Job(); j.type = FARM; j.front = fr; j.dur = 60; farm::spot(fr, j.x, j.z); crew::sendOut(w); static const char *L[] = {"Can you do the farm today?", "farm duty!! ur turn", "The plants are ready. Your turn."}; texts::fact(econ::who, "FARM", 0, "%s", L[econ::who % 3]); texts::say(w, "GO FARM");
}
void cancel(int w) {   // you took over from her: whatever she had goes back on the shelf
    if (!out(w)) return; Job &j = job[w]; if (j.type == SELL) econ::stash[j.good] += j.n; else farm::release(j.front); j.type = NONE;
}
void updateModal(const Input &in, float dt) {
    T += dt; if (deny > 0) deny -= dt; static float rep = 0; rep -= dt; float m = std::max(fabsf(in.lx), fabsf(in.ly)); int dx = in.pressed & B_LEFT ? -1 : in.pressed & B_RIGHT ? 1 : 0, dy = in.pressed & B_UP ? -1 : in.pressed & B_DOWN ? 1 : 0;
    if (m < 0.4f) rep = 0; else if (rep <= 0 && m > 0.6f) { if (fabsf(in.lx) > fabsf(in.ly)) dx = in.lx > 0 ? 1 : -1; else dy = in.ly > 0 ? 1 : -1; rep = 0.17f; }
    if (dx && goods.size() > 1) { row = (row + dx + (int)goods.size()) % (int)goods.size(); sortDealers(); audio::ui(0); }
    if (dy && !list.empty()) { sel = (sel + dy + (int)list.size()) % (int)list.size(); audio::ui(0); }
    if (sel < first) first = sel; if (sel > first + 5) first = sel - 5;
    if (in.pressed & (B_CIRCLE | B_START)) { on = false; audio::ui(2); return; }
    if (in.pressed & B_CROSS) { if (goods.empty() || list.empty()) { deny = 0.3f; audio::ui(2); } else send(); }
}
void draw() {
    if (!on) return; float k = hud::easeOut(T / 0.14f); uint8_t A = (uint8_t)(255 * k); begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(16, 12, 10), (uint8_t)(150 * k)); char b[64];
    const float X = 150, W = 660, Y = 62 + (1 - k) * 30, H = 402; hud::frame2D(X, Y, W, H, A); snprintf(b, sizeof b, out(who) ? "%s: CHANGE THE PLAN" : "SEND %s TO SELL", crew::name(who)); hud::plate2D(X - 12, Y - 26, b, A);
    if (goods.empty()) { const char *t = "Nothing to sell. Fill the stash at any safehouse first."; chat2D(480 - chatWidth(t, 2.4f) / 2, Y + 180, t, 2.4f, hud::CREAM, A); }
    else if (list.empty()) { const char *t = "You haven't found a dealer yet. Look for them on street corners."; chat2D(480 - chatWidth(t, 2.4f) / 2, Y + 180, t, 2.4f, hud::CREAM, A); }
    if (!goods.empty()) {
        float x = X + 20; for (size_t i = 0; i < goods.size(); i++) { const econ::Good &G = econ::GOODS[goods[i]]; bool s = (int)i == row; int n = out(who) ? job[who].n : load_(who, goods[i]); snprintf(b, sizeof b, "%s  %d", G.name, n); float w = textWidth(b, 1.8f) + 30; rect2D(x - 3, Y + 31, w + 6, 32, hud::INK, A); rect2D(x, Y + 34, w, 26, s ? hud::ORANGE : rgb(74, 64, 56), A); rect2D(x + 8, Y + 41, 7, 12, G.col, A); text2D(x + 21, Y + 41, b, 1.8f, s ? rgb(255, 255, 255) : rgb(190, 178, 160), A, 0, false); x += w + 10; }
        int g = goods[row], n = out(who) ? job[who].n : load_(who, g); float px, pz; from(who, px, pz); int best = list.empty() ? -1 : list[0], quick = -1; for (int d : list) if (quick < 0 || trip(px, pz, d) < trip(px, pz, quick)) quick = d;
        text2D(X + 24, Y + 76, "WHERE", 1.5f, rgb(160, 146, 126), A, 0, false); text2D(X + 300, Y + 76, "PAYS EACH", 1.5f, rgb(160, 146, 126), A, 0, false); text2D(X + 420, Y + 76, "TIME", 1.5f, rgb(160, 146, 126), A, 0, false); text2D(X + W - 24 - textWidth("YOU GET", 1.5f), Y + 76, "YOU GET", 1.5f, rgb(160, 146, 126), A, 0, false);
        for (int i = first; i < (int)list.size() && i < first + 6; i++) {
            int d = list[i], p = econ::buyPrice(d, g), tot = worth(d, g, n) * 95 / 100; float y = Y + 92 + (i - first) * 45; bool s = i == sel; RGB fg = s ? hud::INK : hud::CREAM; if (s) { rect2D(X + 11, y - 3, W - 22, 45, hud::INK, A); rect2D(X + 14, y, W - 28, 39, hud::CREAM, A); rect2D(X + 14, y, 7, 39, hud::ORANGE, A); } else if ((i - first) & 1) rect2D(X + 14, y, W - 28, 40, rgb(255, 240, 210), (uint8_t)(10 * k));
            float ps = std::min(2.3f, 250 / chatWidth(place(d), 1)); const char *tag = d == best ? "BEST PAY" : d == quick ? "CLOSEST" : 0; if (out(who) && job[who].dealer == d) tag = "HEADING THERE"; chat2D(X + 32, y + (tag ? 5 : 13), place(d), ps, fg, A); if (tag) { float tx = X + 32, tw = textWidth(tag, 1.2f) + 12; rect2D(tx, y + 22, tw, 14, d == best ? hud::ORANGE : rgb(96, 128, 110), A); text2D(tx + 6, y + 25, tag, 1.2f, rgb(255, 255, 255), A, 0, false); }
            bool up = p >= econ::GOODS[g].base; text2D(X + 300, y + 13, mon(p), 2.2f, up ? s ? rgb(30, 120, 50) : rgb(140, 220, 130) : s ? rgb(180, 50, 30) : rgb(240, 130, 100), A, 0, false);
            int sec = (int)trip(px, pz, d); snprintf(b, sizeof b, "%d:%02d", sec / 60, sec % 60); text2D(X + 420, y + 13, b, 2.2f, fg, A, 0, false); snprintf(b, sizeof b, "%s", mon(tot)); text2D(X + W - 26 - textWidth(b, 2.5f), y + 12, b, 2.5f, fg, A, 0, false);
        }
        chat2D(X + 38, Y + H - 29, "She keeps 5% for gas. The money goes straight in the bank.", 1.8f, rgb(176, 162, 142), A);
    }
    hud::drawPrompt(480, 496, goods.size() > 1 ? "X: SEND HER   L/R STICK: PRODUCT   O: BACK" : "X: SEND HER   O: BACK", 2.0f, A, 1); end2D();
}

// ---------------------------------------------------------------- while she's gone
void update(float dt) {
    for (int w = 0; w < econ::CREW; w++) {
        Job &j = job[w]; if (j.type == NONE) continue; j.t += dt;
        if (!j.half && j.t > j.dur * 0.6f) { j.half = true; texts::say(w, j.type == SELL ? "SELL HALF" : "FARM HALF"); }
        if (j.t < j.dur) continue;
        if (j.type == FARM) { int n = farm::crewCrop(j.front); econ::stash[econ::G_WEED] += n; static const char *L[] = {"All done. %d in the stash. I need a shower.", "done!! %d in the stash. kevin says bye", "Done. %d in the stash."}; texts::fact(w, "FARM DONE", 0, L[w % 3], n); }
        else {
            int n = j.n, lost = 0, val = worth(j.dealer, j.good, n); float r = act::rnd(), risk = clampf(0.05f + val / 90000.f, 0.05f, 0.22f); bool lucky = r > 0.9f;
            if (r < risk) { lost = std::max(1, n * 3 / 10); n -= lost; }
            int pay = 0; for (int i = 0; i < n; i++) { pay += econ::buyPrice(j.dealer, j.good); if (j.good >= econ::G_WEED) econ::soldHome(j.dealer, 1); } if (lucky) pay = pay * 115 / 100; pay = pay * 95 / 100; ledger::tag(ledger::DEALS); wallet::bank += pay;
            static const char *OK[] = {"Sold it all. %s, it's in the bank.", "SOLD!! %s. drinks on u", "Sold. %s in the bank."}, *BAD[] = {"Cops rolled by, I had to dump %d. Still got %s.", "ok so. cops. lost %d. BUT %s in the bank!!", "Police. I dropped %d. %s in the bank."}, *UP[] = {"He wanted a discount. He paid extra. %s.", "told him a sad story he paid MORE. %s!!", "I talked him up. %s in the bank."};
            if (lost) texts::fact(w, "SOLD SOME", 0, BAD[w % 3], lost, mon(pay)); else texts::fact(w, "SOLD", 0, lucky ? UP[w % 3] : OK[w % 3], mon(pay)); hud::moneyT = std::max(hud::moneyT, 2.f);
        }
        j.type = NONE; crew::backFromErrand(w);
    }
}
const char *status(int w) { static char b[4][24]; char *o = b[w & 3]; Job &j = job[w]; int s = (int)std::max(0.f, j.dur - j.t); snprintf(o, 24, j.type == SELL ? "SELLING  %d:%02d" : "AT THE FARM  %d:%02d", s / 60, s % 60); return o; }
bool blip(int w, float &x, float &z) { if (!out(w)) return false; if (job[w].type == FARM) { x = job[w].x; z = job[w].z; } else from(w, x, z); return true; }
void save(ByteW &w) { w.put((int)econ::CREW); for (auto &j : job) { w.put(j.type); w.put(j.good); w.put(j.n); w.put(j.dealer); w.put(j.front); w.put(j.t); w.put(j.dur); w.put(j.x); w.put(j.z); } }
void load(ByteR &r) { int n = r.get<int>(); for (int i = 0; i < n && i < 16 && r.ok; i++) { Job j; j.type = r.get<int>(); j.good = r.get<int>(); j.n = r.get<int>(); j.dealer = r.get<int>(); j.front = r.get<int>(); j.t = r.get<float>(); j.dur = r.get<float>(); j.x = r.get<float>(); j.z = r.get<float>();
    if (!r.ok || i >= econ::CREW || j.type < 0 || j.type > FARM || j.good < 0 || j.good >= econ::NGOODS || j.dealer < 0 || j.dealer >= (int)econ::dealers.size() || j.n < 0 || j.n > 999 || !(j.dur > 0)) continue; j.half = j.t > j.dur * 0.6f; job[i] = j; if (j.type) crew::sendOut(i); if (j.type == FARM) farm::claim(j.front, i); } }
bool debug(const char *s) {
    int a, b; if (sscanf(s, "sell %d %d", &a, &b) == 2) { for (auto &d : econ::dealers) d.found = true; econ::stash[b] += 40; open(a); return true; }
    if (sscanf(s, "errand skip %d", &a) == 1) { for (auto &j : job) if (j.type) j.t = std::max(j.t, j.dur - a); return true; }
    if (!strcmp(s, "errand stat")) { for (int i = 0; i < econ::CREW; i++) printf("ERRAND %d type %d good %d n %d dealer %d t %.0f/%.0f\n", i, job[i].type, job[i].good, job[i].n, job[i].dealer, job[i].t, job[i].dur); printf("ERRANDS bank %d stash weed %d crystal %d\n", wallet::bank, econ::stash[6], econ::stash[7]); fflush(stdout); return true; }
    return false;
}
}
