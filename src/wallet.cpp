// Money, GTA 6 style: the cash in your pocket is what you lose when you're wasted or busted; the bank is safe.
// ATMs stand on street corners all over the city. Dealers who take VENMOO (the friendly blue app with the cow)
// pay straight into the bank - minus a 2% fee, and every payment leaves a paper trail the cops can follow.
#include "act.h"
#include "mapicons.h"
#include "hud.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>

bool toScreen(V3 p, float &sx, float &sy);   // main.cpp
namespace wallet {
using act::dist;
int bank = 0;
int pocket[4] = {0, 200, 200, 0};   // per crew member; the active one's is `money`
struct Pile { float x, z, until; int cash; };   // overflow when your pockets are full: grab it with someone else
static std::vector<Pile> piles;
static float gmin() { return day * 1440.f + minutes; }
int earn(int n) {
    if (n <= 0) return 0;
    int take = std::max(0, std::min(n, CAP - money)), over = n - take;
    money += take;
    if (over > 0) {
        bool merged = false;
        for (auto &p : piles) if (dist(p.x, p.z, P.x, P.z) < 3) { p.cash += over; p.until = gmin() + 1440; merged = true; break; }
        if (!merged) piles.push_back({P.x - sinf(P.h) * 1.2f, P.z - cosf(P.h) * 1.2f, gmin() + 1440, over});
        char b[96]; snprintf(b, sizeof b, "POCKETS FULL - $%d DROPPED. SWITCH OR BANK IT", over); showPopup(b);
    }
    return take;
}
void dropCash(float x, float z, int n) {
    if (n <= 0) return;
    for (auto &p : piles) if (dist(p.x, p.z, x, z) < 2) { p.cash += n; p.until = gmin() + 1440; return; }
    piles.push_back({x, z, gmin() + 1440, n});
}
void switchTo(int from, int to) {
    if (from < 0 || from >= econ::CREW || to < 0 || to >= econ::CREW || from == to) return;
    pocket[from] = money; money = pocket[to]; hud::moneySwap = true;
}
static float trail = 0;            // dollars through VENMOO lately; fades a little every game day
static float lastMin = -1;
struct ATM { float x, z, h; };
static std::vector<ATM> atms;

int total() { return money + bank; }
bool pay(int n) {
    if (n <= 0) return true;
    if (money + bank < n) return false;
    int a = std::min(money, n); money -= a; bank -= n - a;
    return true;
}
void charge(int n) { int a = std::min(money, n); money -= a; n -= a; bank = std::max(0, bank - n); }
int atmCount() { return (int)atms.size(); }
void atmPos(int i, float &x, float &z) { x = atms[i].x; z = atms[i].z; }

// one ATM per few blocks: the curb in front of a building, clear of store doors, hideouts, dealers and safehouses
void init() {
    atms.clear();
    const float STEP = 384;
    for (float gz = 0; gz < world::SIZE; gz += STEP) for (float gx = 0; gx < world::SIZE; gx += STEP) {
        uint32_t h = act::hashi((int)gx, (int)gz, 77);
        float sx = gx + STEP * (0.3f + 0.4f * (h & 255) / 255.f), sz = gz + STEP * (0.3f + 0.4f * ((h >> 8) & 255) / 255.f);
        ATM a;
        if (!act::shopSpot(sx, sz, a.x, a.z, a.h)) continue;
        if (dist(a.x, a.z, sx, sz) > 150) continue;
        bool clash = rob::blocksLot(a.x - 1, a.z - 1, a.x + 1, a.z + 1) || gangs::blocksLot(a.x - 1, a.z - 1, a.x + 1, a.z + 1);
        for (auto &o : atms) if (dist(o.x, o.z, a.x, a.z) < 120) clash = true;
        for (int i = 0; i < rob::layoutCount() && !clash; i++) if (dist(rob::layout(i).x, rob::layout(i).z, a.x, a.z) < 9) clash = true;
        for (auto &d : econ::dealers) if (dist(d.x, d.z, a.x, a.z) < 6) clash = true;
        for (auto &hs : prop::houses) if (dist(hs.x, hs.z, a.x, a.z) < 6 || dist(hs.gx, hs.gz, a.x, a.z) < 6) clash = true;
        if (!clash) atms.push_back(a);
    }
}
bool nearestATM(float x, float z, float &ax, float &az) {
    float bd = 1e18f; bool any = false;
    for (auto &a : atms) { float d = (a.x - x) * (a.x - x) + (a.z - z) * (a.z - z); if (d < bd) { bd = d; ax = a.x; az = a.z; any = true; } }
    return any;
}
static int atATM() {
    if (P.car >= 0 || P.downT > 0) return -1;
    for (int i = 0; i < (int)atms.size(); i++) if (dist(P.x, P.z, atms[i].x, atms[i].z) < 2.2f) return i;
    return -1;
}

// ---------------------------------------------------------------- the ATM screen
static void pick(int c) {
    char b[64];
    auto dep = [&](int n) { n = std::min(n, money); if (n <= 0) { showPopup("NO CASH ON YOU"); return; } money -= n; bank += n; snprintf(b, sizeof b, "DEPOSITED $%d - BANK $%d", n, bank); showPopup(b); };
    auto wd = [&](int n) { if (bank < n) { showPopup("INSUFFICIENT FUNDS"); return; } n = std::min(n, CAP - money); if (n <= 0) { showPopup("YOUR POCKETS ARE FULL ($50,000)"); return; } bank -= n; money += n; snprintf(b, sizeof b, "WITHDREW $%d - BANK $%d", n, bank); showPopup(b); };
    switch (c) {
    case 0: dep(money); break;
    case 1: dep(500); break;
    case 2: wd(500); break;
    case 3: wd(2000); break;
    case 4: wd(10000); break;
    default: break;
    }
}
static void openATM() {
    std::vector<act::Item> it(6);
    snprintf(it[0].label, 44, "DEPOSIT ALL CASH"); snprintf(it[0].right, 24, "$%d", money); it[0].enabled = money > 0;
    snprintf(it[1].label, 44, "DEPOSIT $500"); it[1].enabled = money > 0;
    snprintf(it[2].label, 44, "WITHDRAW $500"); it[2].enabled = bank >= 500 && money < CAP;
    snprintf(it[3].label, 44, "WITHDRAW $2,000"); it[3].enabled = bank >= 2000 && money < CAP;
    snprintf(it[4].label, 44, "WITHDRAW $10,000"); it[4].enabled = bank >= 10000 && money < CAP;
    snprintf(it[5].label, 44, "TAKE YOUR CARD"); it[5].enabled = true;
    static char hint[80]; snprintf(hint, sizeof hint, "BALANCE $%d   CASH ON YOU $%d / $50,000", bank, money);
    act::openMenu("BANK OF SAN FERRO", it, pick, hint);
}
bool update(float dt, const Input &in) {
    (void)dt;
    float gm = day * 1440.f + minutes;
    if (lastMin >= 0 && gm > lastMin) trail *= powf(0.5f, (gm - lastMin) / 1440.f);   // the trail goes cold over a few days
    lastMin = gm;
    // cash piles: walk over one with room in your pockets and it's yours; nobody touches it for a day
    for (size_t i = 0; i < piles.size(); i++) {
        Pile &p = piles[i];
        if (gm > p.until || p.cash <= 0) { piles.erase(piles.begin() + i); i--; continue; }
        if (P.car >= 0 || P.downT > 0 || dist(P.x, P.z, p.x, p.z) > 1.6f || money >= CAP) continue;
        int take = std::min(p.cash, CAP - money); money += take; p.cash -= take;
        char b[64]; snprintf(b, sizeof b, p.cash > 0 ? "+$%d - STILL $%d THERE" : "+$%d", take, p.cash); showPopup(b);
        hud::moneyT = 0; bodyClip(P, "Pickup"); { float sx, sy; if (toScreen({p.x, world::height(p.x, p.z) + 0.5f, p.z}, sx, sy)) hud::moneyFrom(sx, sy); }
    }
    if (!(in.pressed & B_TRIANGLE)) return false;
    if (atATM() < 0) return false;
    if (police::seen()) { showPopup("NOT WITH COPS WATCHING"); return true; }
    openATM();
    return true;
}
const char *prompt() {
    if (atATM() < 0) return 0;
    static char b[64]; snprintf(b, sizeof b, "TRIANGLE: ATM  (BANK $%d)", bank); return b;
}
void drawWorld(float t) {
    MeshBuilder &m = act::mesh();
    for (auto &a : atms) {
        float d = dist(a.x, a.z, P.x, P.z);
        if (d > 110 || !cull::sphere(a.x, world::height(a.x, a.z) + 1, a.z, 2)) continue;
        float y = world::height(a.x, a.z), fx = sinf(a.h), fz = cosf(a.h);
        V3 c = {a.x - fx * 0.2f, y, a.z - fz * 0.2f};
        m.obox({c.x, y + 0.85f, c.z}, 0.42f, 0.85f, 0.3f, a.h, rgb(70, 76, 92));                                       // the cabinet
        m.obox({c.x, y + 1.75f, c.z}, 0.46f, 0.12f, 0.34f, a.h, rgb(40, 150, 90));                                     // green header
        m.obox({c.x + fx * 0.31f, y + 1.25f, c.z + fz * 0.31f}, 0.26f, 0.2f, 0.02f, a.h, rgb(120, 230, 255));          // screen
        m.obox({c.x + fx * 0.33f, y + 0.92f, c.z + fz * 0.33f}, 0.22f, 0.06f, 0.06f, a.h, rgb(30, 30, 36));            // keypad ledge
        if (d < 26) act::ring(a.x + fx * 0.9f, a.z + fz * 0.9f, 1.3f * (0.9f + 0.1f * sinf(t * 4)), rgb(80, 230, 120), 170);
    }
    for (auto &p : piles) {   // a stack of bills, bobbing
        if (!act::visible(p.x, p.z, 120)) continue;
        float y = world::height(p.x, p.z) + 0.3f + 0.08f * sinf(t * 3);
        for (int k = 0; k < 3; k++) m.obox({p.x, y + k * 0.14f, p.z}, 0.32f, 0.06f, 0.18f, t + k * 0.4f, k == 1 ? rgb(60, 170, 80) : rgb(120, 220, 120));
        act::ring(p.x, p.z, 1.2f, rgb(120, 230, 120), 150);
    }
}
void blips(BlipFn f) {
    float x, z;
    if (nearestATM(P.x, P.z, x, z)) act::blipName = "CASH MACHINE", f(x, z, mk(MK_YOURS), mi(MI_CARD));
    for (auto &p : piles) act::blipName = "DROPPED CASH", f(p.x, p.z, mk(MK_YOURS), mi(MI_CASH));
}

// ---------------------------------------------------------------- VENMOO
bool venmooOK(int d) { return d % 5 != 2; }   // one dealer in five is cash only
void venmooDone(int d, int bought, int sold) {
    static const char *MEMO[] = {"PIZZA", "RENT LOL", "FOR THE THING", "BIRTHDAY GIFT", "TUTORING", "NOT DRUGS", "GAS MONEY", "CONCERT TIX", "UR SHARE"};
    const char *memo = MEMO[(d * 7 + bought + sold) % 9];
    trail += bought + sold;
    if (!strcmp(memo, "NOT DRUGS")) trail += 3000;   // the feed is public, genius
    char b[80];
    if (sold && bought) snprintf(b, sizeof b, "VENMOO: +$%d -$%d  MEMO: \"%s\"", sold - (sold + 49) / 50, bought, memo);
    else if (sold) snprintf(b, sizeof b, "VENMOO: +$%d TO YOUR BANK  MEMO: \"%s\"", sold - (sold + 49) / 50, memo);
    else snprintf(b, sizeof b, "VENMOO: PAID $%d  MEMO: \"%s\"", bought, memo);
    showPopup(b);
    (void)d;
}
float trailRisk() { return clampf(trail / 50000.f, 0, 0.18f); }

void save(ByteW &w) { w.put(bank); w.put(trail); pocket[econ::who] = money; for (int i = 0; i < econ::CREW; i++) w.put(pocket[i]); }
void load(ByteR &r) {
    int b = r.get<int>(); float t = r.get<float>(); if (r.ok) { bank = std::max(0, b); trail = t; }
    int pk[econ::CREW]; for (int i = 0; i < econ::CREW; i++) pk[i] = r.get<int>();
    if (r.ok) for (int i = 0; i < econ::CREW; i++) pocket[i] = std::max(0, std::min(CAP, pk[i]));   // the active one is overwritten by `money` on the next swap
}
bool debug(const char *s) {
    int a;
    if (!strcmp(s, "atm")) {   // stand a step in front of the nearest one
        int b = -1; float bd = 1e18f; for (int i = 0; i < (int)atms.size(); i++) { float d = dist(atms[i].x, atms[i].z, P.x, P.z); if (d < bd) { bd = d; b = i; } }
        if (b >= 0) { debugTeleport(atms[b].x + sinf(atms[b].h) * 1.4f, atms[b].z + cosf(atms[b].h) * 1.4f); P.h = atms[b].h + PI; }
        return true;
    }
    if (sscanf(s, "deposit %d", &a) == 1) { a = std::min(a, money); money -= a; bank += a; return true; }
    if (sscanf(s, "bank %d", &a) == 1) { bank = a; return true; }
    if (!strcmp(s, "gopile")) { if (!piles.empty()) debugTeleport(piles[0].x, piles[0].z); return true; }
    if (sscanf(s, "swapto %d", &a) == 1) { crew::debugSwap(a); return true; }
    if (sscanf(s, "earn %d", &a) == 1) { earn(a); return true; }
    if (!strcmp(s, "walletinfo")) { pocket[econ::who] = money; printf("WALLET cash %d bank %d atms %d trail %.0f risk %.3f who %d pockets %d %d %d piles %d\n", money, bank, (int)atms.size(), trail, trailRisk(), econ::who, pocket[0], pocket[1], pocket[2], (int)piles.size()); return true; }
    return false;
}
}
