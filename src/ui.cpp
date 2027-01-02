// Menus (safehouse, stash, garage, Pay 'n' Spray, trade, dealership) and the
// PDA (START): map + waypoint, email tip-offs, goods/turf, property, stats.
#include "citymap.h"
#include "mapicons.h"
#include "town.h"
#include "game.h"
#include "world.h"
#include "audio.h"
#include "hud.h"
#include "act.h"
#include "phone.h"
#include "web.h"
#include "taxi.h"
#include "kit.h"
#include <stdio.h>
#include <string.h>
#include <algorithm>

namespace ui {
bool waypoint; float wpX, wpZ;
enum Mode { NONE, PDA, HOUSE, BUYHOUSE, STASH, GARAGE, SPRAY, TRADE, DEALER_SHOP, TRUNK, SAVES };
static Mode mode = NONE;
static int cur, target, tab, tradeValue, shopColor;
}
#include "gps.h"
#include "rideme.h"
namespace ui {
static float mapX, mapZ;   // PDA map cursor
static float mapK = 0.36f, mapWant = 0.36f; static int mapPin = -1;   // zoom, 0 the whole city .. 1 street by street, and the icon you're on
static void propInput(uint32_t p); static void pinsUpdate(); static void mapInput(const Input &in); static float mapPx();
static char note[64]; static float noteT;
static const char *TABS[] = {"MAP", "TEXTS", "TRADE", "MONEY", "PROPERTY", "STATS", "CONTROLS", "HOW TO", "WEB", "STORY", "RIDE ME"};
static float animT, openT, selY = -1, selTY, selX, selW, selH = 30; static int selFrame, frameNo;
static const int NTABS = 11; enum { WEB = 8, STORYTAB = 9, RIDES = 10 }; static const int AT[NTABS] = {0, 9, 10, 1, 2, 8, 3, 4, 5, 6, 7};   // the order they sit in along the top
static int place(int t) { for (int i = 0; i < NTABS; i++) if (AT[i] == t) return i; return 0; }
void setTab(int t) { tab = t < 0 ? 0 : t % NTABS; cur = 0; }

bool active() { return mode != NONE; }
static bool dealt = false; bool wasTrading() { const bool d = dealt; dealt = false; return d; }
bool covers() { return mode == PDA || (mode == SAVES && !saves::system()); }   // the phone fills the screen: nothing behind it needs drawing
static void say(const char *s) { snprintf(note, sizeof note, "%s", s); noteT = 2.5f; }
static void open(Mode m, int t) { mode = m; target = t; cur = 0; noteT = 0; audio::ui(1); }
void openPDA() { open(PDA, 0); web::open(0, false); mapX = P.x; mapZ = P.z; mapPin = -1; }
void openWeb(int site, bool counter) { open(PDA, 0); tab = WEB; web::open(site, counter); }
void openHouse(int h) { open(HOUSE, h); }
static int savesFrom = NONE; void openSaves(int h) { savesFrom = mode == HOUSE ? HOUSE : NONE; open(SAVES, h); saves::open(true, h); }
static bool stashOnly = false;
void openStash() { open(STASH, 0); stashOnly = true; }
void openBuyHouse(int h) { open(BUYHOUSE, h); }
void openGarage(int h) { open(GARAGE, h); }
void openSpray() { open(SPRAY, 0); }
static bool venmoo = false; static int vBought = 0, vSold = 0;   // VENMOO: deals straight from/to the bank (2% fee, leaves a paper trail)
void openTrade(int d) { open(TRADE, d); if (story::tradeRow() >= 0) cur = story::tradeRow(); tradeValue = 0; venmoo = false; vBought = vSold = 0; }
void openDealership() { open(DEALER_SHOP, 0); shopColor = 0; }
static uint32_t trunkCar;
static int bagMate = -1;   // >= 0: the TRUNK screen is swapping bags with this crew member instead of a car
void openTrunk(uint32_t id) { open(TRUNK, 0); trunkCar = id; bagMate = -1; }
void openCrewBags(int member) { open(TRUNK, 0); trunkCar = 0; bagMate = member; }
static void close() {
    if (mode == TRADE) { if (vBought || vSold) wallet::venmooDone(target, vBought, vSold); econ::finishDeal(target, tradeValue); }
    mode = NONE;
}
static int nearestGarageHouse(float x, float z) {
    int best = -1; float bd = 1e18f;
    for (size_t i = 0; i < prop::houses.size(); i++) {
        auto &h = prop::houses[i]; if (!h.owned || !h.garage) continue;
        float d = (h.x - x) * (h.x - x) + (h.z - z) * (h.z - z);
        if (d < bd) { bd = d; best = (int)i; }
    }
    return best;
}
static const int SHOP_TYPES[] = {CAR_PICO, CAR_FEROCE, CAR_CABBIE, CAR_MULE, CAR_BISON, CAR_VELA};
static const int SHOP_PRICES[] = {2500, 4000, 5000, 6000, 7000, 18000};
static const int NSHOP = 6, KIT = 5000;

// Hold a direction and it keeps going: a moment, then quickly. L and R the same, a page at a time
static void again(Input &in) {
    static float t[6] = {0}; static const uint32_t B[6] = {B_UP, B_DOWN, B_LEFT, B_RIGHT, B_L, B_R}; const bool pages = mode == PDA, map = pages && tab == 0;
    for (int i = 0; i < 6; i++) { const bool side = i > 3; if (!(in.held & B[i]) || (side ? !pages : map)) { t[i] = 0; continue; } if (in.pressed & B[i]) { t[i] = side ? 0.42f : 0.34f; continue; } if (t[i] > 0 && (t[i] -= FRAME) <= 0) { t[i] = side ? 0.15f : 0.085f; in.pressed |= B[i]; } }
    static float ry = 0, rx = 0; if (!pages || tab == 3 || tab == 4 || tab == 6 || tab == STORYTAB) {   // the stick does too, on the pages that haven't got their own ideas about it
        const bool ud = fabsf(in.ly) >= fabsf(in.lx); if (const int q = stickRep(ud ? in.ly : 0, ry)) in.pressed |= q < 0 ? B_UP : B_DOWN; if (const int q = stickRep(ud ? 0 : in.lx, rx)) in.pressed |= q < 0 ? B_LEFT : B_RIGHT; }
}
static float tabX[NTABS], tabW[NTABS]; static int pageDir = 0; static float pageT = 9;
static bool touched(const Input &in) {   // or put a finger on the page you want
    static bool was = false; const bool now = in.touches > 0, hit = now && !was && in.ty < 74; was = now; if (!hit) return false; for (int i = 0; i < NTABS; i++) if (in.tx >= tabX[i] - 3 && in.tx < tabX[i] + tabW[i] + 3) { if (AT[i] != tab) { audio::ui(3); tab = AT[i]; cur = 0; } return true; } return false;
}
void update(const Input &in0) {
    Input in = in0; if (mode != NONE && mode != SAVES) again(in);
    if (noteT > 0) noteT -= FRAME;
    uint32_t p = in.pressed;
    bool up = p & B_UP, down = p & B_DOWN, left = p & B_LEFT, right = p & B_RIGHT, ok = p & B_CROSS, back = p & B_CIRCLE;
    int step = (in.held & (B_L | B_R)) ? 5 : 1;
    if (mode == TRADE || (mode == PDA && tab == 2)) dealt = true;
    if (mode == SAVES) { if (saves::update(in)) { mode = (Mode)savesFrom; cur = 0; } return; }
    if (mode != NONE && p) audio::ui(ok ? 1 : back || (p & B_START) ? 2 : (p & (B_UP | B_DOWN | B_LEFT | B_RIGHT | B_L | B_R | B_TRIANGLE | B_SQUARE)) ? 0 : -1);
    auto move = [&](int n) { if (up) cur = (cur + n - 1) % n; if (down) cur = (cur + 1) % n; };
    switch (mode) {
    case NONE: case SAVES: break;
    case PDA: {
        if (touched(in)) break;
        if (tab == 6 && controls::menu(in)) break;
        controls::leave();
        if (tab == 7 && guide::menu(in)) { close(); break; }
        if (tab == WEB && web::menu(in)) break;
        if (tab == RIDES && rideme::menu(in)) break;
        if (tab == STORYTAB && story::menu(in)) { close(); break; }
        if (p & B_START || back) { close(); break; }
        if (p & (B_R | B_L)) audio::ui(3);
        if (p & B_R) tab = AT[(place(tab) + 1) % NTABS];
        if (p & B_L) tab = AT[(place(tab) + NTABS - 1) % NTABS];
        if (tab == 0) {   // map cursor
            mapInput(in);
        }
        if (tab == 2) { static int was = -9; if (was != frameNo - 1 && was != frameNo) phone::openTrade(); was = frameNo; bool shut = false; phone::updateTrade(in, shut); if (shut) { close(); break; } }
        if (tab == 3 && (left || right)) ledger::flip(right ? 1 : -1);
        if (tab == 4) propInput(p);
        if (tab == 1 && !econ::mail.empty()) {
            move((int)econ::mail.size());
            econ::Mail &m = econ::mail[cur % econ::mail.size()];
            m.read = true;
            if (ok) { auto &d = econ::dealers[m.dealer]; waypoint = true; wpX = d.x; wpZ = d.z; say("WAYPOINT SET TO DEALER"); }
        }
        break;
    }
    case HOUSE: {
        if (back) { close(); break; }
        move(4);
        if (ok) {
            if (cur == 0) openSaves(target);
            else if (cur == 1) { mode = STASH; cur = 0; }
            else if (cur == 2) { minutes += 360; if (minutes >= 1440) { minutes -= 1440; day++; } P.health = jobs::maxHealth(); say("SLEPT 6 HOURS"); }
            else close();
        }
        break;
    }
    case STASH: {   // CTW: one stash shared by every safehouse; anything in your bags can go in
        int rows = econ::NGOODS + 2, MK = econ::NGOODS, ALL = econ::NGOODS + 1;
        if (back || (ok && cur != ALL)) { if (stashOnly) { stashOnly = false; close(); } else { mode = HOUSE; cur = 1; } break; }
        move(rows);
        int g = cur;
        auto &bags = econ::mine();
        if (g < econ::NGOODS) {
            if (left) for (int k = 0; k < step && econ::takeGoods(g); k++) econ::stash[g]++;          // store
            if (right) for (int k = 0; k < step && econ::stash[g] > 0; k++) { if (!econ::addGoods(g)) { say("BAGS FULL"); break; } econ::stash[g]--; }
        } else if (g == MK) {
            if (left) { int m = 0; for (auto &b : bags) { m += b.marked; b.marked = 0; } econ::stashMarked += m; econ::tidy(bags); if (m) say("MARKED BILLS STASHED"); }
            if (right && econ::stashMarked > 0) {
                if (bags.empty()) bags.push_back(Bag());
                bags[0].marked += econ::stashMarked; econ::stashMarked = 0; say("MARKED BILLS IN YOUR BAG");
            }
        } else if (ok) {   // store everything you're carrying
            int n = 0, hers = 0;
            for (int i = 0; i < econ::CREW; i++) if (crew::handy(i)) { for (auto &b : econ::carry[i]) { const int was = n; for (int k = 0; k < econ::NGOODS; k++) { econ::stash[k] += b.goods[k]; n += b.goods[k]; b.goods[k] = 0; } econ::stashMarked += b.marked; n += b.marked > 0; b.marked = 0; if (i != econ::who) hers += n - was; } }
            int c = rob::bankCash();
            for (auto &v : econ::carry) econ::tidy(v);
            char m[64]; snprintf(m, sizeof m, c ? "STASHED IT ALL + LAUNDERED $%d" : (n ? hers ? "STASHED IT ALL, THE GIRLS' BAGS TOO" : "STASHED IT ALL" : "NOTHING TO STASH"), c); say(m);
        }
        break;
    }
    case BUYHOUSE: {
        if (back) { close(); break; }
        auto &h = prop::houses[target];
        if (ok) {
            ledger::tag(ledger::PROPERTY); if (!wallet::pay(h.price)) say("NOT ENOUGH MONEY");
            else { h.owned = true; char b[64]; snprintf(b, sizeof b, "BOUGHT %s", h.name); showPopup(b); playerEmote(EM_CHEER); prop::save(target, 0); close(); }
        }
        break;
    }
    case GARAGE: {
        if (back) { close(); break; }
        std::vector<int> list;
        for (size_t i = 0; i < prop::pvs.size(); i++) if (prop::pvs[i].house == target && !prop::pvs[i].out) list.push_back((int)i);
        if (list.empty()) { if (ok) close(); break; }
        move((int)list.size());
        if (ok) {
            auto &h = prop::houses[target];
            bool vert = world::cellAt(h.gx, h.gz - 30) == world::C_ROAD;
            prop::spawnPV(list[cur % list.size()], h.gx, h.gz, vert ? 0.f : PI / 2);
            close();
        }
        break;
    }
    case SPRAY: {
        if (back || P.car < 0) { close(); break; }
        move(5);
        Car &c = cars[P.car];
        if (ok) {
            if (cur == 0) {   // respray + repair; clears the wanted level if nobody saw you drive in
                const int PAINT = story::halfPrice() ? 50 : 100; if (wallet::total() < PAINT) { say("NOT ENOUGH MONEY"); break; }
                if (police::stars() > 0 && police::copSees(P.x, P.z, 70)) { say("COPS ARE WATCHING - LOSE THEM"); break; }
                ledger::tag(ledger::CARS); wallet::pay(PAINT); police::forgetCar(c.id); c.color = (c.color + 3 + rand() % 6) % 10; c.health = 100; fixDents(c); c.burnT = 0; c.gunT = 0; c.flat = false;
                if (c.personal >= 0) prop::pvs[c.personal].color = c.color;
                if (police::stars() > 0) { police::clearUnseen(); minutes += 180; if (minutes >= 1440) { minutes -= 1440; day++; } showPopup("NEW PAINT, NO HEAT"); }
                else { audio::spray(); showPopup(PAINT < 100 ? "RESPRAYED & REPAIRED -$50. GRAN SAYS HELLO" : "RESPRAYED & REPAIRED -$100"); }
                close();
            } else if (cur == 1) {   // register
                if (c.personal >= 0) { say("ALREADY YOURS"); break; }
                if (c.cop || prop::registerCost(c.type) == 0) { say("CAN'T REGISTER A COP CAR"); break; }
                if (prop::freeSlots() <= 0) { say("NO FREE GARAGE SPACE"); break; }
                int cost = prop::registerCost(c.type);
                if (wallet::total() < cost) { say("NOT ENOUGH MONEY"); break; }
                int home = nearestGarageHouse(c.x, c.z);
                if (home < 0) { say("BUY A SAFEHOUSE WITH A GARAGE"); break; }
                ledger::tag(ledger::CARS); wallet::pay(cost);
                prop::pvs.push_back({c.type, c.color, home, true, true, c.id, {}});
                c.personal = (int)prop::pvs.size() - 1; c.health = 100; fixDents(c);
                char b[64]; snprintf(b, sizeof b, "REGISTERED -$%d  HOME: %s", cost, prop::houses[home].name); showPopup(b);
                close();
            } else if (cur == 2) {   // wheels that turn further, and a back end that's been spoken to
                if (c.personal < 0) { say("ONLY ON A CAR THAT'S YOURS"); break; } if (!canSideways(c.type)) { say("NOBODY MAKES A KIT FOR THAT"); break; } if (c.sideways) { say("SHE'S ALREADY SIDEWAYS"); break; }
                if (wallet::total() < KIT) { say("NOT ENOUGH MONEY"); break; } ledger::tag(ledger::CARS); wallet::pay(KIT); c.sideways = prop::pvs[c.personal].sideways = true; audio::spray(); showPopup("DRIFT SETUP FITTED. TUG X EARLY, TUG IT OFTEN"); close();
            } else if (cur == 3) {   // sell (3 a day)
                if (c.personal >= 0) { say("SELL FROM YOUR GARAGE? NOT HERE"); break; }
                if (c.cop || prop::sellValue(c.type) == 0) { say("NOBODY BUYS HOT COP CARS"); break; }
                if (prop::soldToday >= 3) { say("WE'VE BOUGHT ENOUGH TODAY"); break; }
                int v = prop::sellValue(c.type) * (int)(c.health + 20) / 120;
                ledger::tag(ledger::CARS); wallet::earn(v); prop::soldToday++;
                char b[48]; snprintf(b, sizeof b, "SOLD +$%d", v); showPopup(b);
                int idx = P.car; story::carSold(c.id); P.car = -1; c.driven = false;
                P.x = c.x + cosf(c.h) * 2.2f; P.z = c.z - sinf(c.h) * 2.2f;
                removeCar(idx);
                close();
            } else close();
        }
        break;
    }
    case TRADE: {
        if (back || ok) { close(); break; }
        move(econ::NDRUGS + 2);
        int g = econ::tradeGood(cur);
        if (p & B_SQUARE) {
            if (!wallet::venmooOK(target)) { venmoo = false; say("CASH ONLY. \"I DON'T DO APPS, MAN\""); }
            else { venmoo = !venmoo; say(venmoo ? "PAYING BY VENMOO - SAFE IN THE BANK, 2% FEE" : "PAYING CASH"); }
        }
        if (right) {  // buy from dealer
            int pr = econ::sellPrice(target, g);
            if (!pr) say("NOT SELLING THAT");
            else for (int k = 0; k < step; k++) {
                if ((venmoo ? wallet::bank : money) < pr) { say(venmoo ? "NOT ENOUGH IN THE BANK" : "NOT ENOUGH CASH"); break; }
                if (!econ::addGoods(g)) { say("BAGS FULL"); break; }
                ledger::tag(ledger::PRODUCT); if (venmoo) { wallet::bank -= pr; vBought += pr; } else money -= pr;
                tradeValue += pr;
            }
        }
        if (left) {   // sell to dealer
            int pr = econ::buyPrice(target, g);
            for (int k = 0; k < step; k++) {
                pr = econ::buyPrice(target, g);   // home-made drops a little with every unit
                if (!venmoo && money + pr > wallet::CAP) { say("POCKETS FULL ($50,000) - VENMOO IT, BANK IT OR SWITCH"); break; }
                if (!econ::takeGoods(g)) break;
                if (g >= econ::G_WEED) { econ::soldHome(target, 1); }
                ledger::tag(ledger::DEALS); if (venmoo) { wallet::bank += pr - (pr + 49) / 50; vSold += pr; } else money += pr;
                tradeValue += pr;
            }
        }
        break;
    }
    case TRUNK: {
        Car *c = bagMate >= 0 ? 0 : carById(trunkCar);
        if (back || (!c && bagMate < 0)) { close(); break; }
        auto &mine = econ::mine(); auto &tr = c ? c->trunk : econ::carry[bagMate];
        int cap = c ? trunkCap(c->type) : (int)econ::MAX_CARRY;
        int n = (int)mine.size() + (int)tr.size();
        if (n == 0) { if (ok) close(); break; }
        move(n);
        if (left || right) { const int a = (int)mine.size(), b = (int)tr.size(); if (cur < a && b) cur = a + std::min(cur, b - 1); else if (cur >= a && a) cur = std::min(cur - a, a - 1); }   // across to the other side
        cur = std::min(cur, n - 1);
        if (ok) {   // move the selected bag to the other side
            if (cur < (int)mine.size()) {
                if (c && police::stars() > 0) say("LOSE THE COPS FIRST");
                else if ((int)tr.size() >= cap) say(c ? "TRUNK FULL" : "THEIR HANDS ARE FULL");
                else { tr.push_back(mine[cur]); mine.erase(mine.begin() + cur); }
            } else {
                int k = cur - (int)mine.size();
                if ((int)mine.size() >= econ::MAX_CARRY) say("HANDS FULL - 2 BAGS MAX");
                else { mine.push_back(tr[k]); tr.erase(tr.begin() + k); }
            }
            if (c && c->personal >= 0) prop::pvs[c->personal].trunk = tr;
        }
        break;
    }
    case DEALER_SHOP: {
        if (back) { close(); break; }
        move(NSHOP + 1);
        if (left) shopColor = (shopColor + 9) % 10;
        if (right) shopColor = (shopColor + 1) % 10;
        if (ok) {
            if (cur == NSHOP) { close(); break; }
            int price = SHOP_PRICES[cur];
            if (wallet::total() < price) { say("NOT ENOUGH MONEY"); break; }
            if (prop::freeSlots() <= 0) { say("NO FREE GARAGE SPACE"); break; }
            int home = nearestGarageHouse(P.x, P.z);
            if (home < 0) { say("BUY A SAFEHOUSE WITH A GARAGE"); break; }
            ledger::tag(ledger::CARS); wallet::pay(price);
            prop::pvs.push_back({SHOP_TYPES[cur], shopColor, home, false, true, 0, {}});
            float rx, rz;
            if (world::nearestCell(P.x, P.z, world::C_ROAD, 40, rx, rz)) prop::spawnPV((int)prop::pvs.size() - 1, rx, rz, P.h);
            char b[64]; snprintf(b, sizeof b, "%s DELIVERED - HOME: %s", CAR_TYPES[SHOP_TYPES[cur]].name, prop::houses[home].name); showPopup(b);
            close();
        }
        break;
    }
    }
}

// ---------------------------------------------------------------- drawing
static const RGB INK = {255, 255, 255}, DIM = {176, 160, 136}, HI = {255, 206, 90}, BG = {26, 21, 18};
// CTW PDA look: slanted ink-rimmed panels, red title tab with a yellow stripe,
// and a selection bar that slides between rows instead of jumping.
static void selBar() {   // draws the highlight at its animated spot (target set by row() last frame)
    if (selY < 0 || selFrame < frameNo - 1) return;
    float pulse = 0.5f + 0.5f * sinf(animT * 6);
    hud::slant2D(selX - 3, selY - 3, selW + 6, selH + 6, 6, hud::INK, 255);
    hud::slant2D(selX, selY, selW, selH, 6, rgb(176, 66, 22), 255);
    hud::slant2D(selX, selY + selH - 4, selW, 4, 1, rgb(226, 100, 40), 255);
    hud::slant2D(selX - 2, selY, 9, selH, 6, mix(HI, rgb(255, 255, 255), pulse * 0.5f), 255);
    float ax = selX + selW + 10 + pulse * 4, ay = selY + selH / 2;   // little arrow nudging at the row
    hud::quad2D(ax, ay - 8, ax, ay - 8, ax - 10, ay, ax, ay + 8, HI, 255);
}
static void select(float x, float y, float w, float h) {
    if (selY < 0 || selFrame < frameNo - 1 || fabsf(x - selX) > 1) { selY = y; }
    selTY = y; selX = x; selW = w; selH = h; selFrame = frameNo;
}
static void panel(float x, float y, float w, float h, const char *title) {
    hud::panel2D(x, y, w, h, 0, BG, 240);
    for (int i = 0; i < 6; i++) hud::slant2D(x + w - 150 + i * 22, y + h - 30, 10, 30, 14, rgb(42, 34, 30), 255);   // speed stripes
    hud::slant2D(x - 10, y - 14, w * 0.62f, 48, 12, hud::INK, 255);
    hud::slant2D(x - 6, y - 10, w * 0.62f - 8, 40, 12, hud::ORANGE, 255);
    hud::slant2D(x - 6, y + 26, w * 0.62f - 8, 4, 1, HI, 255);
    hud::comicText(x + 14, y - 2, title, 3, rgb(255, 255, 255), 255, 0.2f, false);
    selBar();
}
static void row(float x, float y, float w, bool sel, const char *a, const char *b, RGB bc = INK) {
    if (sel) select(x, y - 4, w, 30);
    text2D(x + 16, y, a, 2.4f, sel ? HI : INK, 255, sel ? 0.12f : 0, sel);
    if (b) text2D(x + w - 12 - textWidth(b, 2.4f), y, b, 2.4f, bc, 255, 0, sel);
}
static void hint(float x, float y, const char *s) { text2D(x, y, s, 1.8f, DIM, 255, 0, false); }
#include "map.inc"
#include "menus.inc"
void draw() {
    if (mode == NONE) return;
    if (mode == SAVES) { saves::draw(); return; }
    begin2D();
    static Mode lastMode = NONE; static int lastTab = -1;
    if (mode != lastMode) { openT = 0; selY = -1; lastMode = mode; pageT = 9; }
    if (tab != lastTab) { if (lastTab >= 0 && openT > 0) { const int a = place(lastTab), b = place(tab); pageDir = (b - a + NTABS) % NTABS <= NTABS / 2 ? 1 : -1; pageT = 0; } selY = -1; lastTab = tab; } pageT += FRAME;
    frameNo++; animT += FRAME; openT += FRAME;
    if (selY >= 0) selY = lerpf(selY, selTY, 0.4f);
    char a[96], b[64];
    if (mode == PDA) {
        rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(19, 15, 16), 255);
        for (int i = 0; i < 9; i++) hud::slant2D(-200 + i * 150, 0, 60, SCREEN_H, 180, rgb(53, 43, 38), 70);   // comic diagonal bands
        hud::slant2D(0, SCREEN_H - 40, SCREEN_W, 40, 0, rgb(32, 26, 23), 255);
        hud::slant2D(0, SCREEN_H - 42, SCREEN_W, 3, 0, hud::ORANGE, 255);
        tabs();
        selBar();
        hud::drawPrompt(30, SCREEN_H - 30, tab == WEB ? "L: BACK A PAGE   R: NEXT PAGE   START: CLOSE" : "L: BACK A PAGE   R: NEXT PAGE   O: CLOSE", 1.8f, 255, 0, DIM, false); if (tab == 0) { const int mi_ = prop::minutesOut(); if (mi_ < 1) snprintf(a, sizeof a, "SAVED JUST NOW"); else snprintf(a, sizeof a, "%d MIN SINCE YOU SAVED. GET TO A SAFEHOUSE", mi_); text2D(936 - textWidth(a, 1.8f), SCREEN_H - 28, a, 1.8f, mi_ < 5 ? rgb(150, 224, 110) : mi_ < 20 ? rgb(255, 214, 110) : rgb(255, 116, 84), 255, 0, false); }
        const float in_ = 1 - hud::easeOut(pageT / 0.18f), up_ = 1 - hud::easeOut(openT / 0.20f); const bool slide = (in_ > 0.01f || up_ > 0.01f) && tab != RIDES && tab != WEB; if (slide) { end2D(); shift2DX = pageDir * 46 * in_; shift2DY = 30 * up_; begin2D(); }   // pages come in from the side you went, and the whole thing comes up off the bottom
        if (tab == 0) drawMap();
        else if (tab == 1) {
            phone::drawTexts(cur);
        } else if (tab == 2) phone::drawTrade();
        else if (tab == 3) {
            ledger::drawPage(34, 84, 892, 388); hud::drawPrompt(936, 512, "DPAD: OTHER WEEKS", 1.8f, 255, 2);
        } else if (tab == 4) { drawProperty();
        } else if (tab == 5) { drawStats();
        } else if (tab == WEB) web::drawPage(); else if (tab == STORYTAB) story::drawPage(); else if (tab == RIDES) rideme::drawPage(); else if (tab == 7) guide::drawPage();
        else controls::drawPage();
        if (slide) { end2D(); shift2DX = shift2DY = 0; begin2D(); }
    } else sheets();
    if (noteT > 0) {
        float w = textWidth(note, 2.6f), k = hud::easeBack((2.5f - noteT) / 0.25f);
        float h = 36 * (0.5f + 0.5f * k);
        hud::panel2D(SCREEN_W / 2 - w / 2 - 18, SCREEN_H - 92 + (36 - h) / 2, w + 36, h, 10, hud::ORANGE, 245);
        if (k > 0.8f) text2D(SCREEN_W / 2 - w / 2, SCREEN_H - 84, note, 2.6f, INK, 255, 0.12f, true);
    }
    end2D();
}
}
