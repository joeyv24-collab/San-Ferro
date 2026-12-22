// Menus (safehouse, stash, garage, Pay 'n' Spray, trade, dealership) and the
// PDA (START): map + waypoint, email tip-offs, goods/turf, property, stats.
#include "game.h"
#include "world.h"
#include "audio.h"
#include "hud.h"
#include <stdio.h>
#include <string.h>
#include <algorithm>

namespace ui {
bool waypoint; float wpX, wpZ;
enum Mode { NONE, PDA, HOUSE, BUYHOUSE, STASH, GARAGE, SPRAY, TRADE, DEALER_SHOP, TRUNK };
static Mode mode = NONE;
static int cur, target, tab, tradeValue, shopColor;
static float mapX, mapZ;   // PDA map cursor
static char note[64]; static float noteT;
static const char *TABS[] = {"MAP", "MAIL", "GOODS", "PROPERTY", "STATS", "HELP"};
static const int NTABS = 6;

bool active() { return mode != NONE; }
static void say(const char *s) { snprintf(note, sizeof note, "%s", s); noteT = 2.5f; }
static void open(Mode m, int t) { mode = m; target = t; cur = 0; noteT = 0; audio::ui(1); }
void openPDA() { open(PDA, 0); mapX = P.x; mapZ = P.z; }
void openHouse(int h) { open(HOUSE, h); }
static bool stashOnly = false;
void openStash() { open(STASH, 0); stashOnly = true; }
void openBuyHouse(int h) { open(BUYHOUSE, h); }
void openGarage(int h) { open(GARAGE, h); }
void openSpray() { open(SPRAY, 0); }
static bool venmoo = false; static int vBought = 0, vSold = 0;   // VENMOO: deals straight from/to the bank (2% fee, leaves a paper trail)
void openTrade(int d) { open(TRADE, d); tradeValue = 0; venmoo = false; vBought = vSold = 0; }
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
static const int SHOP_TYPES[] = {CAR_PICO, CAR_FEROCE, CAR_CABBIE, CAR_BISON, CAR_MULE, CAR_VELA};
static const int SHOP_PRICES[] = {2500, 4000, 5000, 7000, 6000, 18000};
static const int NSHOP = 6;

void update(const Input &in) {
    if (noteT > 0) noteT -= 1 / 30.f;
    uint32_t p = in.pressed;
    bool up = p & B_UP, down = p & B_DOWN, left = p & B_LEFT, right = p & B_RIGHT, ok = p & B_CROSS, back = p & B_CIRCLE;
    int step = (in.held & (B_L | B_R)) ? 5 : 1;
    if (mode != NONE && p) audio::ui(ok ? 1 : back || (p & B_START) ? 2 : (p & (B_UP | B_DOWN | B_LEFT | B_RIGHT | B_L | B_R | B_TRIANGLE | B_SQUARE)) ? 0 : -1);
    auto move = [&](int n) { if (up) cur = (cur + n - 1) % n; if (down) cur = (cur + 1) % n; };
    switch (mode) {
    case NONE: break;
    case PDA: {
        if (p & B_START || back) { close(); break; }
        if (p & B_R) tab = (tab + 1) % NTABS;
        if (p & B_L) tab = (tab + NTABS - 1) % NTABS;
        if (tab == 0) {   // map cursor
            float sp = 900 / 30.f;
            mapX = clampf(mapX + in.lx * sp + (right - left) * 40.f, 0, world::SIZE);
            mapZ = clampf(mapZ + in.ly * sp + (down - up) * 40.f, 0, world::SIZE);
            if (ok) { waypoint = true; wpX = mapX; wpZ = mapZ; say("WAYPOINT SET"); }
            if (p & B_TRIANGLE) { waypoint = false; say("WAYPOINT CLEARED"); }
        }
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
            if (cur == 0) { if (prop::save(target)) say("GAME SAVED"); else say("SAVE FAILED"); }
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
            int n = 0;
            for (auto &b : bags) { for (int k = 0; k < econ::NGOODS; k++) { econ::stash[k] += b.goods[k]; n += b.goods[k]; b.goods[k] = 0; } econ::stashMarked += b.marked; n += b.marked > 0; b.marked = 0; }
            int c = rob::bankCash();
            econ::tidy(bags);
            char m[48]; snprintf(m, sizeof m, c ? "STASHED IT ALL + LAUNDERED $%d" : (n ? "STASHED IT ALL" : "NOTHING TO STASH"), c); say(m);
        }
        break;
    }
    case BUYHOUSE: {
        if (back) { close(); break; }
        auto &h = prop::houses[target];
        if (ok) {
            if (!wallet::pay(h.price)) say("NOT ENOUGH MONEY");
            else { h.owned = true; char b[64]; snprintf(b, sizeof b, "BOUGHT %s", h.name); showPopup(b); playerEmote(EM_CHEER); prop::save(target); close(); }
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
        move(4);
        Car &c = cars[P.car];
        if (ok) {
            if (cur == 0) {   // respray + repair; clears the wanted level if nobody saw you drive in
                if (wallet::total() < 100) { say("NOT ENOUGH MONEY"); break; }
                if (police::stars() > 0 && police::copSees(P.x, P.z, 70)) { say("COPS ARE WATCHING - LOSE THEM"); break; }
                wallet::pay(100); police::forgetCar(c.id); c.color = (c.color + 3 + rand() % 6) % 10; c.health = 100; fixDents(c); c.burnT = 0; c.gunT = 0; c.flat = false;
                if (c.personal >= 0) prop::pvs[c.personal].color = c.color;
                if (police::stars() > 0) { police::clearUnseen(); minutes += 180; if (minutes >= 1440) { minutes -= 1440; day++; } showPopup("NEW PAINT, NO HEAT"); }
                else showPopup("RESPRAYED & REPAIRED -$100");
                close();
            } else if (cur == 1) {   // register
                if (c.personal >= 0) { say("ALREADY YOURS"); break; }
                if (c.cop || prop::registerCost(c.type) == 0) { say("CAN'T REGISTER A COP CAR"); break; }
                if (prop::freeSlots() <= 0) { say("NO FREE GARAGE SPACE"); break; }
                int cost = prop::registerCost(c.type);
                if (wallet::total() < cost) { say("NOT ENOUGH MONEY"); break; }
                int home = nearestGarageHouse(c.x, c.z);
                if (home < 0) { say("BUY A SAFEHOUSE WITH A GARAGE"); break; }
                wallet::pay(cost);
                prop::pvs.push_back({c.type, c.color, home, true, true, c.id, {}});
                c.personal = (int)prop::pvs.size() - 1; c.health = 100; fixDents(c);
                char b[64]; snprintf(b, sizeof b, "REGISTERED -$%d  HOME: %s", cost, prop::houses[home].name); showPopup(b);
                close();
            } else if (cur == 2) {   // sell (3 a day)
                if (c.personal >= 0) { say("SELL FROM YOUR GARAGE? NOT HERE"); break; }
                if (c.cop || prop::sellValue(c.type) == 0) { say("NOBODY BUYS HOT COP CARS"); break; }
                if (prop::soldToday >= 3) { say("WE'VE BOUGHT ENOUGH TODAY"); break; }
                int v = prop::sellValue(c.type) * (int)(c.health + 20) / 120;
                wallet::earn(v); prop::soldToday++;
                char b[48]; snprintf(b, sizeof b, "SOLD +$%d", v); showPopup(b);
                int idx = P.car; P.car = -1; c.driven = false;
                P.x = c.x + cosf(c.h) * 2.2f; P.z = c.z - sinf(c.h) * 2.2f;
                removeCar(idx);
                close();
            } else close();
        }
        break;
    }
    case TRADE: {
        if (back || ok) { close(); break; }
        move(econ::NDRUGS);
        int g = cur;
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
                if (venmoo) { wallet::bank -= pr; vBought += pr; } else money -= pr;
                tradeValue += pr;
            }
        }
        if (left) {   // sell to dealer
            int pr = econ::buyPrice(target, g);
            for (int k = 0; k < step; k++) {
                if (!venmoo && money + pr > wallet::CAP) { say("POCKETS FULL ($50,000) - VENMOO IT, BANK IT OR SWITCH"); break; }
                if (!econ::takeGoods(g)) break;
                if (venmoo) { wallet::bank += pr - (pr + 49) / 50; vSold += pr; } else money += pr;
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
            wallet::pay(price);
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
static const RGB INK = {255, 255, 255}, DIM = {150, 145, 175}, HI = {255, 220, 90}, BG = {16, 12, 32};
// CTW PDA look: slanted ink-rimmed panels, red title tab with a yellow stripe,
// and a selection bar that slides between rows instead of jumping.
static float animT, openT, selY = -1, selTY, selX, selW, selH = 30; static int selFrame, frameNo;
static void selBar() {   // draws the highlight at its animated spot (target set by row() last frame)
    if (selY < 0 || selFrame < frameNo - 1) return;
    float pulse = 0.5f + 0.5f * sinf(animT * 6);
    hud::slant2D(selX - 3, selY - 3, selW + 6, selH + 6, 6, hud::INK, 255);
    hud::slant2D(selX, selY, selW, selH, 6, rgb(70, 50, 130), 255);
    hud::slant2D(selX, selY + selH - 4, selW, 4, 1, rgb(110, 80, 190), 255);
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
    for (int i = 0; i < 6; i++) hud::slant2D(x + w - 150 + i * 22, y + h - 30, 10, 30, 14, rgb(28, 22, 52), 255);   // speed stripes
    hud::slant2D(x - 10, y - 14, w * 0.62f, 48, 12, hud::INK, 255);
    hud::slant2D(x - 6, y - 10, w * 0.62f - 8, 40, 12, rgb(210, 40, 60), 255);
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
static void drawMap() {
    float S = 400, X = 60, Y = 92;
    hud::panel2D(X - 4, Y - 4, S + 8, S + 8, 0, hud::INK, 255);
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, world::minimap());
    Vtx q[6] = {{X,Y,0,0,0,255,255,255,255},{X+S,Y,0,1,0,255,255,255,255},{X+S,Y+S,0,1,1,255,255,255,255},
                {X,Y,0,0,0,255,255,255,255},{X+S,Y+S,0,1,1,255,255,255,255},{X,Y+S,0,0,1,255,255,255,255}};
    drawArrays(q, 6); glDisable(GL_TEXTURE_2D);
    auto at = [&](float wx, float wz, float &sx, float &sy) { sx = X + wx / world::SIZE * S; sy = Y + wz / world::SIZE * S; };
    float sx, sy;
    for (int d = 0; d < world::NDIST; d++) {   // gang turf: a coloured flag on each district
        RGB c; const char *gn; gangs::mapInfo(d, c, gn);
        at(world::DISTRICTS[d].sx, world::DISTRICTS[d].sz, sx, sy);
        circle2D(sx, sy, 11, hud::INK, 200, 14); circle2D(sx, sy, 8, c, 230, 14);
    }
    for (auto &h : prop::houses) { at(h.x, h.z, sx, sy); circle2D(sx, sy, 5, h.owned ? rgb(80, 255, 120) : rgb(150, 150, 150), 255, 10); }
    for (auto &s : prop::sprays) { at(s.x, s.z, sx, sy); circle2D(sx, sy, 5, rgb(255, 80, 200), 255, 10); }
    at(prop::dealershipX, prop::dealershipZ, sx, sy); circle2D(sx, sy, 5, rgb(90, 220, 255), 255, 10);
    for (auto &d : econ::dealers) if (d.found) { at(d.x, d.z, sx, sy); circle2D(sx, sy, 3, rgb(120, 255, 120), 255, 8); }
    if (waypoint) { at(wpX, wpZ, sx, sy); circle2D(sx, sy, 6, rgb(255, 230, 60), 255, 12); }
    at(P.x, P.z, sx, sy); circle2D(sx, sy, 5, rgb(255, 255, 255), 255, 10); circle2D(sx, sy, 3, rgb(255, 60, 60), 255, 8);
    at(mapX, mapZ, sx, sy);
    rect2D(sx - 10, sy - 1, 20, 2, HI); rect2D(sx - 1, sy - 10, 2, 20, HI);
    float lx = X + S + 30, ly = Y + 10;
    int d = world::districtAt(mapX, mapZ);
    text2D(lx, ly, d >= 0 ? world::districtName(d) : "THE BAY", 2.6f, HI, 255, 0.2f);
    if (d >= 0) { RGB gc; const char *gn; gangs::mapInfo(d, gc, gn); circle2D(lx + 6, ly + 37, 6, gc, 255, 10); text2D(lx + 20, ly + 30, gn, 2, DIM, 255, 0, false); }
    const struct { RGB c; const char *t; } leg[] = {{rgb(80, 255, 120), "YOUR SAFEHOUSE"}, {rgb(150, 150, 150), "FOR SALE"}, {rgb(255, 80, 200), "PAY N SPRAY"},
                                                    {rgb(90, 220, 255), "FERRO MOTORS"}, {rgb(120, 255, 120), "DEALER"}, {rgb(255, 230, 60), "WAYPOINT"}};
    for (int i = 0; i < 6; i++) { circle2D(lx + 6, ly + 80 + i * 28 + 7, 6, leg[i].c, 255, 10); text2D(lx + 20, ly + 80 + i * 28, leg[i].t, 2, INK, 255, 0, false); }
    hint(lx, Y + S - 30, "X SET WAYPOINT   TRIANGLE CLEAR");
}
void draw() {
    if (mode == NONE) return;
    begin2D();
    static Mode lastMode = NONE; static int lastTab = -1;
    if (mode != lastMode) { openT = 0; selY = -1; lastMode = mode; }
    if (tab != lastTab) { selY = -1; lastTab = tab; }
    frameNo++; animT += 1 / 30.f; openT += 1 / 30.f;
    if (selY >= 0) selY = lerpf(selY, selTY, 0.4f);
    char a[96], b[64];
    if (mode == PDA) {
        rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(10, 7, 22), 242);
        for (int i = 0; i < 9; i++) hud::slant2D(-200 + i * 150, 0, 60, SCREEN_H, 180, rgb(34, 24, 66), 70);   // comic diagonal bands
        hud::slant2D(0, SCREEN_H - 40, SCREEN_W, 40, 0, rgb(20, 14, 40), 255);
        hud::slant2D(0, SCREEN_H - 42, SCREEN_W, 3, 0, rgb(210, 40, 60), 255);
        static float tabX = -1; float ttx = 40 + tab * 146; tabX = tabX < 0 ? ttx : lerpf(tabX, ttx, 0.35f);
        for (int i = 0; i < NTABS; i++) {
            float x = 40 + i * 146;
            hud::slant2D(x + 3, 24 + 5, 134, 40, 10, rgb(0, 0, 0), 120);
            hud::slant2D(x - 3, 21, 140, 46, 10, hud::INK, 255);
            hud::slant2D(x, 24, 134, 40, 10, rgb(40, 32, 70), 255);
        }
        float pop = 1 - hud::easeBack(openT / 0.2f);
        hud::slant2D(tabX - 4, 16, 142, 54, 12, hud::INK, 255);
        hud::slant2D(tabX - 1, 19 + pop * 6, 136, 44, 12, rgb(210, 40, 60), 255);
        hud::slant2D(tabX - 1, 59, 136, 4, 1, HI, 255);
        for (int i = 0; i < NTABS; i++) {
            float x = 40 + i * 146;
            float ts = i == 3 ? 1.9f : 2.4f;   // PROPERTY is the long one
            if (i == tab) hud::comicText(x + 69 - textWidth(TABS[i], ts + 0.2f) / 2, 31, TABS[i], ts + 0.2f, rgb(255, 255, 255), 255, 0.15f, false);
            else text2D(x + 69 - textWidth(TABS[i], ts) / 2, 33, TABS[i], ts, DIM, 255, 0.1f, false);
        }
        selBar();
        hint(40, SCREEN_H - 28, "L/R CHANGE TAB    O OR START CLOSE");
        if (tab == 0) drawMap();
        else if (tab == 1) {
            if (econ::mail.empty()) text2D(60, 110, "NO NEW MAIL", 2.6f, DIM, 255, 0, false);
            for (size_t i = 0; i < econ::mail.size(); i++) {
                auto &m = econ::mail[i];
                float left = (m.expiresDay * 1440.f + m.expiresMin - (day * 1440.f + minutes)) / 60.f;
                snprintf(b, sizeof b, "%dH LEFT", (int)left);
                row(50, 100 + i * 44, 860, (int)i == cur, m.text, b, m.cheap ? rgb(120, 255, 120) : HI);
            }
            if (!econ::mail.empty()) hint(60, SCREEN_H - 60, "X SET WAYPOINT TO THAT DEALER");
        } else if (tab == 2) {
            snprintf(a, sizeof a, "YOUR BAGS %d/%d   %d/%d UNITS   STREET VALUE $%d", (int)econ::mine().size(), (int)econ::MAX_CARRY, econ::carried(), econ::capacity(), econ::valueCarried()); text2D(60, 96, a, 2.3f, HI, 255, 0, false);
            for (int g = 0; g < econ::NGOODS; g++) {
                snprintf(a, sizeof a, "%-12s CARRIED %3d   STASH %4d   STREET ~$%d", econ::GOODS[g].name, econ::have(g), econ::stash[g], econ::GOODS[g].base);
                rect2D(60, 140 + g * 30, 10, 18, econ::GOODS[g].col);
                text2D(80, 140 + g * 30, a, 2.1f, INK, 255, 0, false);
            }
            text2D(60, 356, "TURF: WHO DUMPS WHAT, WHO PAYS FOR WHAT", 2.2f, HI, 255, 0, false);
            static const char *gn[] = {"LANTERN TRIADS", "MISSION SAINTS", "BAYVIEW DOCKERS", "FOG ROW IRISH", "FINANCIAL SUITS", "HASHBURY HEADS"};
            static const int gs[] = {2, 0, 4, 3, 5, 1}, gb[] = {5, 3, 2, 4, 4, 2};
            for (int i = 0; i < 6; i++) {
                snprintf(a, sizeof a, "%-16s DUMPS %-11s PAYS FOR %s", gn[i], econ::GOODS[gs[i]].name, econ::GOODS[gb[i]].name);
                text2D(60, 386 + i * 22, a, 1.8f, INK, 255, 0, false);
            }
            int found = 0; for (auto &d : econ::dealers) found += d.found;
            snprintf(a, sizeof a, "DEALERS FOUND %d/%d   CCTV DOWN %d/%d (-%.1f%% PRICES)", found, (int)econ::dealers.size(), econ::camerasDestroyed(), econ::NCAMS, econ::cameraDiscount() * 100);
            text2D(60, 326, a, 2, DIM, 255, 0, false);
        } else if (tab == 3) {
            snprintf(a, sizeof a, "GARAGE SPACES %d/%d", (int)prop::pvs.size(), prop::slots()); text2D(60, 90, a, 2.4f, HI, 255, 0, false);
            for (size_t i = 0; i < prop::houses.size(); i++) {
                auto &h = prop::houses[i];
                snprintf(a, sizeof a, "%-22s %s", h.name, h.garage ? "GARAGE" : "");
                if (h.owned) snprintf(b, sizeof b, "OWNED"); else snprintf(b, sizeof b, "$%d", h.price);
                float y = 122 + (i % 9) * 30, x = i < 9 ? 50 : 490;
                text2D(x, y, a, 1.9f, h.owned ? rgb(120, 255, 140) : INK, 255, 0, false);
                text2D(x + 420 - textWidth(b, 1.9f), y, b, 1.9f, h.owned ? rgb(120, 255, 140) : HI, 255, 0, false);
            }
            text2D(50, 400, "YOUR CARS:", 2.2f, HI, 255, 0, false);
            for (size_t i = 0; i < prop::pvs.size() && i < 8; i++) {
                auto &v = prop::pvs[i];
                snprintf(a, sizeof a, "%s @ %s%s", CAR_TYPES[v.type].name, prop::houses[v.house].name, v.out ? " (OUT)" : "");
                text2D(50 + (i % 2) * 440, 428 + (i / 2) * 22, a, 1.8f, INK, 255, 0, false);
            }
        } else if (tab == 4) {
            int owned = 0; for (auto &h : prop::houses) owned += h.owned;
            int found = 0; for (auto &d : econ::dealers) found += d.found;
            snprintf(a, sizeof a, "CASH $%d  BANK $%d", money, wallet::bank); text2D(60, 100, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "SAFEHOUSES      %d/%d", owned, (int)prop::houses.size()); text2D(60, 136, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "CARS OWNED      %d", (int)prop::pvs.size()); text2D(60, 172, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "DEALERS FOUND   %d/%d", found, (int)econ::dealers.size()); text2D(60, 208, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "CCTV DESTROYED  %d/%d", econ::camerasDestroyed(), econ::NCAMS); text2D(60, 244, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "DAY %d", day + 1); text2D(60, 280, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "STORES ROBBED %d", rob::robbed); text2D(500, 100, a, 2.6f, INK, 255, 0, false);
            { char ls[12][48]; int n = 0; act::stats(ls, n); for (int i = 0; i < n && i < 7; i++) text2D(500, 140 + i * 26, ls[i], 2.f, INK, 255, 0, false); }
            text2D(60, 330, "SIDE JOBS", 2.4f, HI, 255, 0, false);
            for (int j = 0; j < NJOBS; j++) {
                bool g = jobs::gold(j);
                snprintf(a, sizeof a, "%-15s %2d/%d", jobs::name(j), std::min(jobs::best[j], jobs::goldMark(j)), jobs::goldMark(j));
                text2D(60, 362 + j * 23, a, 1.9f, g ? rgb(255, 210, 60) : INK, 255, 0, false);
                snprintf(a, sizeof a, "%s%s", g ? "GOLD: " : "PERK: ", jobs::perk(j));
                text2D(500, 362 + j * 23, a, 1.9f, g ? rgb(255, 210, 60) : rgb(140, 130, 170), 255, 0, false);
            }
        } else {   // HELP: the controls, so the first Vita test needs no README
            static const char *ON[][2] = {{"L STICK", "MOVE"}, {"R STICK", "AIM (SOFT LOCK-ON)"}, {"X", "SPRINT (HOLD)"}, {"R / L", "FIRE OR PUNCH / LOCK ON"}, {"TRIANGLE", "STEAL CAR / USE / ENTER"}, {"CIRCLE", "DODGE ROLL"},
                                          {"SQUARE", "WEAPON WHEEL (+ MASK)"}, {"D-PAD LEFT", "ROTATE CAMERA"}, {"D-PAD RIGHT", "CREW WHEEL"}, {"D-PAD UP/DOWN", "HOLD: OUTFIT / DROP BAG"}, {"START / SELECT", "PDA / DEBUG LINE (FPS)"}};
            static const char *IN[][2] = {{"L STICK", "STEER"}, {"R", "GAS"}, {"L", "BRAKE / REVERSE"}, {"X", "HANDBRAKE"}, {"TRIANGLE", "GET OUT"}, {"R STICK", "DRIVE-BY"}};
            text2D(60, 90, "ON FOOT", 2.4f, HI, 255, 0, false);
            for (int i = 0; i < 11; i++) { text2D(60, 122 + i * 27, ON[i][0], 1.8f, rgb(210, 40, 60), 255, 0, false); text2D(250, 122 + i * 27, ON[i][1], 1.8f, INK, 255, 0, false); }
            text2D(60, 430, "SWITCH CREW: CREW WHEEL    FPS + LOG: ux0:data/SanFerro/log.txt", 1.6f, DIM, 255, 0, false);
            text2D(560, 90, "DRIVING", 2.4f, HI, 255, 0, false);
            for (int i = 0; i < 6; i++) { text2D(560, 122 + i * 27, IN[i][0], 1.8f, rgb(210, 40, 60), 255, 0, false); text2D(700, 122 + i * 27, IN[i][1], 1.8f, INK, 255, 0, false); }
            text2D(560, 300, "L / R IN THIS MENU: CHANGE TAB", 1.7f, DIM, 255, 0, false);
        }
    } else {
        float X = 190, Y = 70, W = 580;
        if (mode == HOUSE) {
            panel(X, Y, W, 250, prop::houses[target].name);
            const char *it[] = {"SAVE GAME", "STASH", "SLEEP 6 HOURS", "LEAVE"};
            for (int i = 0; i < 4; i++) row(X + 10, Y + 60 + i * 40, W - 20, i == cur, it[i], 0);
        } else if (mode == STASH) {
            panel(X - 60, Y, W + 120, 380, "STASH BOX");
            snprintf(a, sizeof a, "BAGS %d/%d", econ::carried(), econ::capacity());
            text2D(X - 40, Y + 52, a, 2, HI, 255, 0, false); text2D(X + 260, Y + 52, "CARRIED     STASH", 2, DIM, 255, 0, false);
            for (int g = 0; g < econ::NGOODS; g++) {
                snprintf(b, sizeof b, "%4d   %5d", econ::have(g), econ::stash[g]);
                row(X - 50, Y + 80 + g * 30, W + 100, g == cur, econ::GOODS[g].name, b);
            }
            { int m = 0; for (auto &bg : econ::mine()) m += bg.marked;
              snprintf(b, sizeof b, "$%d  $%d", m, econ::stashMarked); row(X - 50, Y + 80 + econ::NGOODS * 30, W + 100, cur == econ::NGOODS, "MARKED BILLS", b); }
            row(X - 50, Y + 80 + (econ::NGOODS + 1) * 30, W + 100, cur == econ::NGOODS + 1, "STORE EVERYTHING", "X");
            hint(X - 40, Y + 350, "LEFT STORE  RIGHT TAKE  (HOLD L/R: x5)  O DONE");
        } else if (mode == BUYHOUSE) {
            auto &h = prop::houses[target];
            panel(X, Y, W, 210, "FOR SALE");
            text2D(X + 20, Y + 60, h.name, 3, INK, 255, 0, false);
            snprintf(a, sizeof a, "$%d   %s", h.price, h.garage ? "WITH 2-CAR GARAGE" : "NO GARAGE"); text2D(X + 20, Y + 100, a, 2.4f, HI, 255, 0, false);
            snprintf(a, sizeof a, "YOU HAVE $%d (CASH $%d + BANK $%d)", wallet::total(), money, wallet::bank); text2D(X + 20, Y + 134, a, 2.2f, DIM, 255, 0, false);
            hint(X + 20, Y + 176, "X BUY     O LEAVE");
        } else if (mode == GARAGE) {
            panel(X, Y, W, 280, "GARAGE");
            int n = 0;
            for (size_t i = 0; i < prop::pvs.size(); i++) if (prop::pvs[i].house == target && !prop::pvs[i].out) {
                row(X + 10, Y + 60 + n * 40, W - 20, n == cur, CAR_TYPES[prop::pvs[i].type].name, "TAKE OUT"); n++;
            }
            if (!n) text2D(X + 20, Y + 70, "EMPTY. DRIVE A REGISTERED CAR IN TO STORE IT.", 2, DIM, 255, 0, false);
            hint(X + 20, Y + 250, "X TAKE OUT     O LEAVE");
        } else if (mode == SPRAY && P.car >= 0) {
            Car &c = cars[P.car];
            panel(X, Y, W, 290, "PAY 'N' SPRAY");
            row(X + 10, Y + 60, W - 20, cur == 0, police::stars() ? "RESPRAY - LOSE THE HEAT" : "RESPRAY & REPAIR", "$100");
            if (c.personal >= 0) snprintf(b, sizeof b, "YOURS"); else if (c.cop) snprintf(b, sizeof b, "NO"); else snprintf(b, sizeof b, "$%d", prop::registerCost(c.type));
            row(X + 10, Y + 100, W - 20, cur == 1, "REGISTER TO GARAGE", b);
            snprintf(b, sizeof b, "+$%d (%d/3)", prop::sellValue(c.type) * (int)(c.health + 20) / 120, prop::soldToday);
            row(X + 10, Y + 140, W - 20, cur == 2, "SELL THIS CAR", c.cop || c.personal >= 0 ? "NO" : b);
            row(X + 10, Y + 180, W - 20, cur == 3, "LEAVE", 0);
            snprintf(a, sizeof a, "GARAGE SPACE %d FREE", prop::freeSlots()); hint(X + 20, Y + 236, a);
        } else if (mode == TRADE) {
            auto &d = econ::dealers[target];
            snprintf(a, sizeof a, "%s DEALER", world::districtName(d.district));
            panel(X - 90, Y - 20, W + 180, 400, a);
            text2D(X - 70, Y + 30, "GOOD", 2, DIM, 255, 0, false);
            text2D(X + 200, Y + 30, "HE SELLS    HE PAYS    YOU HAVE", 2, DIM, 255, 0, false);
            for (int g = 0; g < econ::NDRUGS; g++) {
                int s = econ::sellPrice(target, g), bp = econ::buyPrice(target, g), base = econ::GOODS[g].base;
                float y = Y + 62 + g * 38;
                if (g == cur) select(X - 80, y - 5, W + 160, 32);
                rect2D(X - 70, y, 8, 18, econ::GOODS[g].col);
                text2D(X - 54, y, econ::GOODS[g].name, 2.3f, g == cur ? HI : INK, 255, 0, false);
                if (s) { snprintf(b, sizeof b, "$%d", s); text2D(X + 200, y, b, 2.3f, s < base ? rgb(110, 255, 120) : rgb(255, 120, 110), 255, 0, false); }
                else text2D(X + 200, y, "--", 2.3f, DIM, 255, 0, false);
                snprintf(b, sizeof b, "$%d", bp); text2D(X + 344, y, b, 2.3f, bp > base ? rgb(110, 255, 120) : rgb(255, 120, 110), 255, 0, false);
                snprintf(b, sizeof b, "%d", econ::have(g)); text2D(X + 500, y, b, 2.3f, INK, 255, 0, false);
            }
            snprintf(a, sizeof a, "CASH $%d   BANK $%d   BAGS %d/%d", money, wallet::bank, econ::carried(), econ::capacity()); text2D(X - 70, Y + 300, a, 2.2f, HI, 255, 0, false);
            {   // how you're paying: cash, or VENMOO (the friendly blue app with a cow on it)
                float px = X + 300, py = Y + 246;
                bool ok = wallet::venmooOK(target);
                hud::slant2D(px - 4, py - 4, 268, 34, 8, hud::INK, 255);
                hud::slant2D(px, py, 260, 26, 8, venmoo ? rgb(61, 149, 206) : rgb(60, 140, 70), 255);
                if (venmoo) { circle2D(px + 18, py + 13, 10, rgb(255, 255, 255), 255, 12); circle2D(px + 14, py + 10, 3, rgb(30, 30, 30), 255, 6); circle2D(px + 21, py + 15, 3, rgb(30, 30, 30), 255, 6); }   // cow spots
                else rect2D(px + 8, py + 6, 20, 13, rgb(170, 230, 160));                                                                                                 // a bill
                text2D(px + 36, py + 4, venmoo ? "VENMOO (BANK)" : "CASH (POCKET)", 2.1f, rgb(255, 255, 255), 255, 0, false);
                text2D(px + 4, py + 32, ok ? "SQUARE: SWITCH" : "CASH ONLY", 1.6f, DIM, 255, 0, false);
            }
            hint(X - 70, Y + 228, "ELECTRONICS, JEWELRY + MARKED BILLS: TAKE THEM TO A FENCE");
            hint(X - 70, Y + 340, "RIGHT BUY  LEFT SELL  (HOLD L/R: x5)   GREEN = GOOD DEAL   X/O DONE");
        } else if (mode == TRUNK) {
            Car *c = bagMate >= 0 ? 0 : carById(trunkCar);
            if (bagMate >= 0) snprintf(a, sizeof a, "SWAP BAGS WITH %s", crew::name(bagMate));
            else snprintf(a, sizeof a, "%s TRUNK", c ? CAR_TYPES[c->type].name : "");
            panel(X - 40, Y, W + 80, 330, a);
            if (c || bagMate >= 0) {
                auto &mine = econ::mine(); auto &tr = c ? c->trunk : econ::carry[bagMate];
                int i = 0;
                auto bagRow = [&](const Bag &bg, float y, bool sel, const char *where) {
                    char s1[64], s2[32];
                    snprintf(s1, sizeof s1, "%s  %d/%d UNITS", where, econ::units(bg), econ::bagCap);
                    snprintf(s2, sizeof s2, "$%d", econ::value(bg));
                    row(X - 30, y, W + 60, sel, s1, s2, rgb(255, 210, 120));
                };
                snprintf(a, sizeof a, "ON YOU (%d/%d)", (int)mine.size(), (int)econ::MAX_CARRY); text2D(X - 20, Y + 52, a, 2, DIM, 255, 0, false);
                for (auto &bg : mine) { bagRow(bg, Y + 80 + i * 34, i == cur, "BAG"); i++; }
                float ty = Y + 90 + std::max(1, (int)mine.size()) * 34;
                if (c) snprintf(a, sizeof a, "IN TRUNK (%d/%d)", (int)tr.size(), trunkCap(c->type));
                else snprintf(a, sizeof a, "%s CARRIES (%d/%d)", crew::name(bagMate), (int)tr.size(), (int)econ::MAX_CARRY);
                text2D(X - 20, ty, a, 2, DIM, 255, 0, false);
                for (size_t k = 0; k < tr.size(); k++) { bagRow(tr[k], ty + 28 + k * 34, i == cur, "BAG"); i++; }
                if (!i) text2D(X - 20, Y + 90, "NOTHING TO MOVE", 2.2f, DIM, 255, 0, false);
            }
            hint(X - 20, Y + 306, bagMate >= 0 ? "X MOVE BAG   O CLOSE   (WHOEVER GETS BUSTED LOSES THEIR BAGS)" : "X MOVE BAG   O CLOSE   (BUSTED IN THIS CAR = TRUNK SEIZED)");
        } else if (mode == DEALER_SHOP) {
            panel(X, Y - 40, W, 380, "FERRO MOTORS");
            for (int i = 0; i < NSHOP; i++) { snprintf(b, sizeof b, "$%d", SHOP_PRICES[i]); row(X + 10, Y + 20 + i * 40, W - 20, i == cur, CAR_TYPES[SHOP_TYPES[i]].name, b); }
            row(X + 10, Y + 20 + NSHOP * 40, W - 20, cur == NSHOP, "LEAVE", 0);
            Car tmp; tmp.color = shopColor; rect2D(X + 20, Y + 306, 30, 18, carColor(tmp));
            hint(X + 60, Y + 308, "LEFT/RIGHT PAINT   X BUY   O LEAVE");
        }
    }
    if (noteT > 0) {
        float w = textWidth(note, 2.6f), k = hud::easeBack((2.5f - noteT) / 0.25f);
        float h = 36 * (0.5f + 0.5f * k);
        hud::panel2D(SCREEN_W / 2 - w / 2 - 18, SCREEN_H - 92 + (36 - h) / 2, w + 36, h, 10, rgb(210, 40, 60), 245);
        if (k > 0.8f) text2D(SCREEN_W / 2 - w / 2, SCREEN_H - 84, note, 2.6f, INK, 255, 0.12f, true);
    }
    end2D();
}
}
