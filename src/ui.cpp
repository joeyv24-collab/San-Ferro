// Menus (safehouse, stash, garage, Pay 'n' Spray, trade, dealership) and the
// PDA (START): map + waypoint, email tip-offs, goods/turf, property, stats.
#include "citymap.h"
#include "town.h"
#include "game.h"
#include "world.h"
#include "audio.h"
#include "hud.h"
#include "act.h"
#include "phone.h"
#include <stdio.h>
#include <string.h>
#include <algorithm>

namespace ui {
bool waypoint; float wpX, wpZ;
enum Mode { NONE, PDA, HOUSE, BUYHOUSE, STASH, GARAGE, SPRAY, TRADE, DEALER_SHOP, TRUNK };
static Mode mode = NONE;
static int cur, target, tab, tradeValue, shopColor;
}
namespace gps { void line(float px, float pz, float gx, float gz, std::vector<V3> &out); }
namespace ui {
static float mapX, mapZ;   // PDA map cursor
static bool mapNear = false; static float mapK = 0;   // zoomed in (square), and how far through the zoom we are
static char note[64]; static float noteT;
static const char *TABS[] = {"MAP", "TEXTS", "TRADE", "MONEY", "PROPERTY", "STATS", "CONTROLS"};
static float animT, openT, selY = -1, selTY, selX, selW, selH = 30; static int selFrame, frameNo;
static const int NTABS = 7; static const float TABW = 130;
void setTab(int t) { tab = t < 0 ? 0 : t % NTABS; cur = 0; }

bool active() { return mode != NONE; }
bool covers() { return mode == PDA; }   // the phone fills the screen: nothing behind it needs drawing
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
        if (tab == 6 && controls::menu(in)) break;
        controls::leave();
        if (p & B_START || back) { close(); break; }
        if (p & B_R) tab = (tab + 1) % NTABS;
        if (p & B_L) tab = (tab + NTABS - 1) % NTABS;
        if (tab == 0) {   // map cursor
            float sp = (mapNear ? 420 : 900) / 30.f; if (p & B_SQUARE) mapNear = !mapNear;
            mapX = clampf(mapX + in.lx * sp + (right - left) * (mapNear ? 16.f : 40.f), 0, world::SIZE);
            mapZ = clampf(mapZ + in.ly * sp + (down - up) * (mapNear ? 16.f : 40.f), 0, world::SIZE);
            if (ok) { waypoint = true; wpX = mapX; wpZ = mapZ; say("WAYPOINT SET"); }
            if (p & B_TRIANGLE) { waypoint = false; say("WAYPOINT CLEARED"); }
        }
        if (tab == 2) { static int was = -9; if (was != frameNo - 1 && was != frameNo) phone::openTrade(); was = frameNo; bool shut = false; phone::updateTrade(in, shut); if (shut) { close(); break; } }
        if (tab == 3 && (left || right)) ledger::flip(right ? 1 : -1);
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
            ledger::tag(ledger::PROPERTY); if (!wallet::pay(h.price)) say("NOT ENOUGH MONEY");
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
                ledger::tag(ledger::CARS); wallet::pay(100); police::forgetCar(c.id); c.color = (c.color + 3 + rand() % 6) % 10; c.health = 100; fixDents(c); c.burnT = 0; c.gunT = 0; c.flat = false;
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
                ledger::tag(ledger::CARS); wallet::pay(cost);
                prop::pvs.push_back({c.type, c.color, home, true, true, c.id, {}});
                c.personal = (int)prop::pvs.size() - 1; c.health = 100; fixDents(c);
                char b[64]; snprintf(b, sizeof b, "REGISTERED -$%d  HOME: %s", cost, prop::houses[home].name); showPopup(b);
                close();
            } else if (cur == 2) {   // sell (3 a day)
                if (c.personal >= 0) { say("SELL FROM YOUR GARAGE? NOT HERE"); break; }
                if (c.cop || prop::sellValue(c.type) == 0) { say("NOBODY BUYS HOT COP CARS"); break; }
                if (prop::soldToday >= 3) { say("WE'VE BOUGHT ENOUGH TODAY"); break; }
                int v = prop::sellValue(c.type) * (int)(c.health + 20) / 120;
                ledger::tag(ledger::CARS); wallet::earn(v); prop::soldToday++;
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
static void drawMap() {
    const float X = 30, Y = 84, W = 590, Hh = 410; static float vx = 2304, vz = 2304; mapK = lerpf(mapK, mapNear ? 1.f : 0.f, 0.25f); if (fabsf(mapK - mapNear) < 0.004f) mapK = mapNear;
    float K = Hh / world::SIZE * (1 + mapK * 1.9f), half = world::SIZE / 2.f, hx = W / 2 / K, hz = Hh / 2 / K;   // px per metre; half the window in metres
    float cx = hx >= half ? half : clampf(mapX, hx, world::SIZE - hx), cz = hz >= half ? half : clampf(mapZ, hz, world::SIZE - hz); vx = mapK > 0 && mapK < 1 ? cx : lerpf(vx, cx, 0.5f); vz = mapK > 0 && mapK < 1 ? cz : lerpf(vz, cz, 0.5f); if (mapK == 0) { vx = cx; vz = cz; }
    hud::panel2D(X - 4, Y - 4, W + 8, Hh + 8, 0, hud::INK, 255); rect2D(X, Y, W, Hh, rgb(122, 196, 226));
    auto at = [&](float wx, float wz, float &sx, float &sy) { sx = X + W / 2 + (wx - vx) * K; sy = Y + Hh / 2 + (wz - vz) * K; };
    auto in = [&](float sx, float sy, float m) { return sx > X + m && sx < X + W - m && sy > Y + m && sy < Y + Hh - m; };
    { float x0, y0, x1, y1; at(0, 0, x0, y0); at(world::SIZE, world::SIZE, x1, y1); float cx0 = std::max(x0, X), cy0 = std::max(y0, Y), cx1 = std::min(x1, X + W), cy1 = std::min(y1, Y + Hh), u0 = (cx0 - x0) / (x1 - x0), v0 = (cy0 - y0) / (y1 - y0), u1 = (cx1 - x0) / (x1 - x0), v1 = (cy1 - y0) / (y1 - y0);
      glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, world::minimap());
      Vtx q[6] = {{cx0,cy0,0,u0,v0,255,255,255,255},{cx1,cy0,0,u1,v0,255,255,255,255},{cx1,cy1,0,u1,v1,255,255,255,255},{cx0,cy0,0,u0,v0,255,255,255,255},{cx1,cy1,0,u1,v1,255,255,255,255},{cx0,cy1,0,u0,v1,255,255,255,255}};
      drawArrays(q, 6); glDisable(GL_TEXTURE_2D); }
    static VtxVec B; B.clear(); float sx, sy;
    if (waypoint) {   // the way there
        static std::vector<V3> path; gps::line(P.x, P.z, wpX, wpZ, path);
        for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i + 1 < path.size(); i++) {
            float x0, y0, x1, y1; at(path[i].x, path[i].z, x0, y0); at(path[i + 1].x, path[i + 1].z, x1, y1); float dx = x1 - x0, dy = y1 - y0, t0 = 0, t1 = 1; bool ok = true;
            auto clip = [&](float p, float q) { if (fabsf(p) < 1e-5f) { if (q < 0) ok = false; return; } float r = q / p; if (p < 0) t0 = std::max(t0, r); else t1 = std::min(t1, r); };
            clip(-dx, x0 - X - 4); clip(dx, X + W - 4 - x0); clip(-dy, y0 - Y - 4); clip(dy, Y + Hh - 4 - y0); if (!ok || t0 >= t1) continue;
            float ax = x0 + dx * t0, ay = y0 + dy * t0, bx = x0 + dx * t1, by = y0 + dy * t1, l = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)); if (l < 0.3f) continue; float w = pass ? 1.8f : 3.2f, nx = -(by - ay) / l * w, ny = (bx - ax) / l * w; RGB c = pass ? hud::ORANGE : hud::INK;
            hud::bQuad(B, ax + nx, ay + ny, bx + nx, by + ny, bx - nx, by - ny, ax - nx, ay - ny, c, 255); hud::bCircle(B, bx, by, w, c, 255, 8);
        }
    }
    auto dot = [&](float wx, float wz, float r, RGB c, bool rim) { at(wx, wz, sx, sy); if (!in(sx, sy, r + 2)) return; if (rim) hud::bCircle(B, sx, sy, r + 2, hud::INK, 255, 12); hud::bCircle(B, sx, sy, r, c, 255, 12); };
    for (int d = 0; d < world::NTURF; d++) { RGB c; const char *gn; gangs::mapInfo(d, c, gn); dot(world::DISTRICTS[d].sx, world::DISTRICTS[d].sz, 6, c, true); }   // gang turf: a coloured flag on each district
    if (mapK > 0.6f) for (int i = 0; i < city::NSIGHTS; i++) dot(city::sights[i].x, city::sights[i].z, 3, rgb(255, 255, 255), true);
    for (auto &t : town::sites()) if (t.big) dot(t.x, t.z, 3, rgb(186, 130, 255), true);   // landmarks
    for (auto &h : prop::houses) dot(h.x, h.z, 4, h.owned ? rgb(80, 255, 120) : rgb(150, 150, 150), true);
    for (auto &s : prop::sprays) dot(s.x, s.z, 4, rgb(40, 170, 170), true);
    dot(prop::dealershipX, prop::dealershipZ, 4, rgb(90, 220, 255), true);
    for (int i = 0; i < farm::count(); i++) { float fx, fz; if (farm::spot(i, fx, fz)) dot(fx, fz, 4, rgb(255, 130, 40), true); }
    for (auto &d : econ::dealers) if (d.found) dot(d.x, d.z, 3, rgb(120, 255, 120), true);
    if (waypoint) dot(wpX, wpZ, 5, rgb(255, 230, 60), true);
    dot(P.x, P.z, 5, rgb(255, 255, 255), true); dot(P.x, P.z, 3, rgb(255, 60, 60), false);
    if (!B.empty()) drawArrays(B.data(), (int)B.size());
    if (mapK > 0.6f) for (int d = 0; d < world::NTURF; d++) {   // up close: district names under their flags
        at(world::DISTRICTS[d].sx, world::DISTRICTS[d].sz, sx, sy); float w = textWidth(world::DISTRICTS[d].name, 1.7f); if (in(sx - w / 2, sy + 10, 3) && in(sx + w / 2, sy + 24, 3)) text2D(sx - w / 2, sy + 10, world::DISTRICTS[d].name, 1.7f, rgb(255, 255, 255)); }
    at(mapX, mapZ, sx, sy); rect2D(sx - 11, sy - 2, 22, 4, hud::INK); rect2D(sx - 2, sy - 11, 4, 22, hud::INK); rect2D(sx - 10, sy - 1, 20, 2, HI); rect2D(sx - 1, sy - 10, 2, 20, HI);
    float lx = X + W + 26, ly = Y + 4; int d = world::cellAt(mapX, mapZ) == world::C_WATER && !city::lake(mapX, mapZ) ? -1 : world::districtAt(mapX, mapZ);
    text2D(lx, ly, d >= 0 ? world::districtName(d) : "THE BAY", 2.6f, HI, 255, 0.2f);
    if (d >= 0 && d < world::NTURF) { RGB gc; const char *gn; gangs::mapInfo(d, gc, gn); circle2D(lx + 6, ly + 37, 6, gc, 255, 10); text2D(lx + 20, ly + 30, gn, 1.9f, DIM, 255, 0, false); }
    const char *what = city::roadName(mapX, mapZ); float bd = 150 * 150; for (int i = 0; i < city::NSIGHTS; i++) { float ex = city::sights[i].x - mapX, ez = city::sights[i].z - mapZ, q = ex * ex + ez * ez; if (q < bd * (mapNear ? 0.3f : 1)) { bd = q; what = city::sights[i].name; } }
    for (auto &t : town::sites()) if (t.big) { float ex = t.x - mapX, ez = t.z - mapZ, q = ex * ex + ez * ez; if (q < std::min(bd, mapNear ? 70.f * 70 : 100.f * 100)) { bd = q; what = t.name; } }
    if (*what) { float sz = std::min(2.f, 2.f * 288 / textWidth(what, 2)); text2D(lx, ly + 54, what, sz, rgb(255, 255, 255), 255, 0, false); }
    const struct { RGB c; const char *t; } leg[] = {{rgb(80, 255, 120), "YOUR SAFEHOUSE"}, {rgb(150, 150, 150), "FOR SALE"}, {rgb(40, 170, 170), "PAY N SPRAY"},
                                                    {rgb(90, 220, 255), "FERRO MOTORS"}, {rgb(120, 255, 120), "DEALER"}, {rgb(255, 230, 60), "WAYPOINT"}, {rgb(255, 130, 40), "FARM OR LAB"}, {rgb(186, 130, 255), "LANDMARK"}};
    for (int i = 0; i < 8; i++) { circle2D(lx + 6, ly + 92 + i * 25 + 7, 6, leg[i].c, 255, 10); text2D(lx + 20, ly + 92 + i * 25, leg[i].t, 1.9f, INK, 255, 0, false); }
    hint(lx, Y + Hh - 66, "X SET WAYPOINT"); hint(lx, Y + Hh - 44, "TRIANGLE CLEAR"); hint(lx, Y + Hh - 22, mapNear ? "SQUARE ZOOM OUT" : "SQUARE ZOOM IN");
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
        rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(19, 15, 16), 255);
        for (int i = 0; i < 9; i++) hud::slant2D(-200 + i * 150, 0, 60, SCREEN_H, 180, rgb(53, 43, 38), 70);   // comic diagonal bands
        hud::slant2D(0, SCREEN_H - 40, SCREEN_W, 40, 0, rgb(32, 26, 23), 255);
        hud::slant2D(0, SCREEN_H - 42, SCREEN_W, 3, 0, hud::ORANGE, 255);
        static float tabX = -1; float ttx = 28 + tab * TABW; tabX = tabX < 0 ? ttx : lerpf(tabX, ttx, 0.35f);
        for (int i = 0; i < NTABS; i++) {
            float x = 28 + i * TABW;
            hud::slant2D(x + 3, 24 + 5, 120, 40, 10, rgb(0, 0, 0), 120);
            hud::slant2D(x - 3, 21, 126, 46, 10, hud::INK, 255);
            hud::slant2D(x, 24, 120, 40, 10, rgb(56, 46, 40), 255);
        }
        float pop = 1 - hud::easeBack(openT / 0.2f);
        hud::slant2D(tabX - 4, 16, 128, 54, 12, hud::INK, 255);
        hud::slant2D(tabX - 1, 19 + pop * 6, 122, 44, 12, hud::ORANGE, 255);
        hud::slant2D(tabX - 1, 59, 122, 4, 1, HI, 255);
        for (int i = 0; i < NTABS; i++) {
            float x = 28 + i * TABW;
            float ts = std::min(2.2f, 96 / textWidth(TABS[i], 1));
            if (i == tab) hud::comicText(x + 62 - textWidth(TABS[i], ts + 0.2f) / 2, 31, TABS[i], ts + 0.2f, rgb(255, 255, 255), 255, 0.15f, false);
            else text2D(x + 62 - textWidth(TABS[i], ts) / 2, 33, TABS[i], ts, DIM, 255, 0.1f, false);
        }
        selBar();
        hint(40, SCREEN_H - 28, "L/R CHANGE TAB    O OR START CLOSE");
        if (tab == 0) drawMap();
        else if (tab == 1) {
            phone::drawTexts(cur);
        } else if (tab == 2) phone::drawTrade();
        else if (tab == 3) {
            ledger::drawPage(34, 84, 892, 388); hud::drawPrompt(936, 512, "DPAD: OTHER WEEKS", 1.8f, 255, 2);
        } else if (tab == 4) {
            snprintf(a, sizeof a, "GARAGE SPACES %d/%d", (int)prop::pvs.size(), prop::slots()); text2D(60, 90, a, 2.4f, HI, 255, 0, false);
            for (size_t i = 0; i < prop::houses.size(); i++) {
                auto &h = prop::houses[i];
                snprintf(a, sizeof a, "%s\t\x17" "%s", h.name, h.garage ? "GARAGE" : "");
                if (h.owned) snprintf(b, sizeof b, "OWNED"); else snprintf(b, sizeof b, "$%d", h.price);
                float y = 122 + (i % 9) * 25, x = i < 9 ? 50 : 490;
                text2D(x, y, a, 1.9f, h.owned ? rgb(120, 255, 140) : INK, 255, 0, false);
                text2D(x + 420 - textWidth(b, 1.9f), y, b, 1.9f, h.owned ? rgb(120, 255, 140) : HI, 255, 0, false);
            }
            for (int i = 0; i < farm::count(); i++) { char l[40], r[40]; RGB c; if (!farm::line(i, l, sizeof l, r, sizeof r, c)) continue; float y = 390 + i * 24; text2D(490, y, l, 1.7f, c, 255, 0, false); text2D(910 - textWidth(r, 1.7f), y, r, 1.7f, c, 255, 0, false); }
            text2D(50, 362, "YOUR CARS", 2.2f, HI, 255, 0, false); text2D(490, 362, "FARMS + LABS", 2.2f, HI, 255, 0, false);
            for (size_t i = 0; i < prop::pvs.size() && i < 8; i++) {
                auto &v = prop::pvs[i];
                snprintf(a, sizeof a, "%s @ %s%s", CAR_TYPES[v.type].name, prop::houses[v.house].name, v.out ? " (OUT)" : "");
                text2D(50, 390 + i * 13.5f, a, 1.5f, INK, 255, 0, false);
            }
        } else if (tab == 5) {
            int owned = 0; for (auto &h : prop::houses) owned += h.owned;
            int found = 0; for (auto &d : econ::dealers) found += d.found;
            snprintf(a, sizeof a, "CASH $%d  BANK $%d", money, wallet::bank); text2D(60, 100, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "SAFEHOUSES\t\x10" "%d/%d", owned, (int)prop::houses.size()); text2D(60, 136, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "CARS OWNED\t\x10" "%d", (int)prop::pvs.size()); text2D(60, 172, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "DEALERS FOUND\t\x10" "%d/%d", found, (int)econ::dealers.size()); text2D(60, 208, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "CCTV DESTROYED\t\x10" "%d/%d", econ::camerasDestroyed(), econ::NCAMS); text2D(60, 244, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "DAY %d", day + 1); text2D(60, 280, a, 2.6f, INK, 255, 0, false);
            snprintf(a, sizeof a, "STORES ROBBED %d", rob::robbed); text2D(500, 100, a, 2.6f, INK, 255, 0, false);
            { char ls[24][48]; int n = 0; act::stats(ls, n); for (int i = 0; i < n && i < 7; i++) text2D(500, 140 + i * 26, ls[i], 2.f, INK, 255, 0, false); }
            text2D(60, 330, "SIDE JOBS", 2.4f, HI, 255, 0, false);
            for (int j = 0; j < NJOBS; j++) {
                bool g = jobs::gold(j);
                snprintf(a, sizeof a, "%s\t\x11" "%d/%d", jobs::name(j), std::min(jobs::best[j], jobs::goldMark(j)), jobs::goldMark(j));
                text2D(60, 362 + j * 23, a, 1.9f, g ? rgb(255, 210, 60) : INK, 255, 0, false);
                snprintf(a, sizeof a, "%s%s", g ? "GOLD: " : "PERK: ", jobs::perk(j));
                text2D(500, 362 + j * 23, a, 1.9f, g ? rgb(255, 210, 60) : rgb(163, 150, 128), 255, 0, false);
            }
        } else controls::drawPage();
    } else {
        float X = 190, Y = 70, W = 580;
        if (mode == HOUSE) {
            panel(X, Y, W, 250, prop::houses[target].name);
            const char *it[] = {"SAVE GAME", "STASH", "SLEEP 6 HOURS", "LEAVE"};
            for (int i = 0; i < 4; i++) row(X + 10, Y + 60 + i * 40, W - 20, i == cur, it[i], 0);
        } else if (mode == STASH) {
            panel(X - 60, Y, W + 120, 380, "STASH BOX");
            snprintf(a, sizeof a, "BAGS %d/%d", econ::carried(), econ::capacity());
            text2D(X - 40, Y + 52, a, 2, HI, 255, 0, false); for (int q = 0; q < 2; q++) { const char *t = q ? "STASH" : "ON YOU"; text2D(X + (q ? W + 38 : W - 72) - textWidth(t, 2), Y + 52, t, 2, DIM, 255, 0, false); }
            for (int g = 0; g < econ::NGOODS; g++) {
                row(X - 50, Y + 78 + g * 26, W + 100, g == cur, econ::GOODS[g].name, 0); for (int q = 0; q < 2; q++) { int v = q ? econ::stash[g] : econ::have(g); snprintf(b, sizeof b, "%d", v); text2D(X + (q ? W + 38 : W - 72) - textWidth(b, 2.4f), Y + 78 + g * 26, b, 2.4f, v ? INK : DIM, 255, 0, false); }
            }
            { int m = 0; for (auto &bg : econ::mine()) m += bg.marked;
              row(X - 50, Y + 78 + econ::NGOODS * 26, W + 100, cur == econ::NGOODS, "MARKED BILLS", 0); for (int q = 0; q < 2; q++) { int v = q ? econ::stashMarked : m; snprintf(b, sizeof b, "$%d", v); text2D(X + (q ? W + 38 : W - 72) - textWidth(b, 2.4f), Y + 78 + econ::NGOODS * 26, b, 2.4f, v ? INK : DIM, 255, 0, false); } }
            row(X - 50, Y + 78 + (econ::NGOODS + 1) * 26, W + 100, cur == econ::NGOODS + 1, "STORE EVERYTHING", "");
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
            text2D(X + 200, Y + 30, "HE SELLS\t\x0c" "HE PAYS\t\x19" "YOU HAVE", 2, DIM, 255, 0, false);
            for (int i = 0; i < econ::NDRUGS + 2; i++) {
                int g = econ::tradeGood(i), s = econ::sellPrice(target, g), bp = econ::buyPrice(target, g), base = econ::GOODS[g].base;
                float y = Y + 58 + i * 30;
                if (i == cur) select(X - 80, y - 5, W + 160, 27);
                rect2D(X - 70, y, 8, 18, econ::GOODS[g].col);
                text2D(X - 54, y, econ::GOODS[g].name, 2.3f, i == cur ? HI : INK, 255, 0, false);
                if (s) { snprintf(b, sizeof b, "$%d", s); text2D(X + 200, y, b, 2.3f, s < base ? rgb(110, 255, 120) : rgb(255, 120, 110), 255, 0, false); }
                else text2D(X + 200, y, "--", 2.3f, DIM, 255, 0, false);
                snprintf(b, sizeof b, "$%d", bp); text2D(X + 344, y, b, 2.3f, bp > base ? rgb(110, 255, 120) : rgb(255, 120, 110), 255, 0, false);
                snprintf(b, sizeof b, "%d", econ::have(g)); text2D(X + 500, y, b, 2.3f, INK, 255, 0, false);
            }
            snprintf(a, sizeof a, "CASH $%d   BANK $%d   BAGS %d/%d", money, wallet::bank, econ::carried(), econ::capacity()); text2D(X - 70, Y + 300, a, 2.2f, HI, 255, 0, false);
            {   // how you're paying: cash, or VENMOO (the friendly blue app with a cow on it)
                float px = X + 380, py = Y + 262;
                bool ok = wallet::venmooOK(target);
                hud::slant2D(px - 4, py - 4, 258, 34, 8, hud::INK, 255);
                hud::slant2D(px, py, 250, 26, 8, venmoo ? rgb(61, 149, 206) : rgb(60, 140, 70), 255);
                if (venmoo) { circle2D(px + 18, py + 13, 10, rgb(255, 255, 255), 255, 12); circle2D(px + 14, py + 10, 3, rgb(30, 30, 30), 255, 6); circle2D(px + 21, py + 15, 3, rgb(30, 30, 30), 255, 6); }   // cow spots
                else rect2D(px + 8, py + 6, 20, 13, rgb(170, 230, 160));                                                                                                 // a bill
                text2D(px + 36, py + 4, venmoo ? "VENMOO (BANK)" : "CASH (POCKET)", 2.1f, rgb(255, 255, 255), 255, 0, false);
                text2D(px + 4, py + 32, ok ? "SQUARE: SWITCH" : "CASH ONLY", 1.6f, DIM, 255, 0, false);
            }
            hint(X - 70, Y + 262, cur >= econ::NDRUGS ? "HOME-MADE: SPREAD IT ROUND, HE PAYS LESS EACH TIME" : "JEWELRY + ELECTRONICS: SEE A FENCE");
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
        hud::panel2D(SCREEN_W / 2 - w / 2 - 18, SCREEN_H - 92 + (36 - h) / 2, w + 36, h, 10, hud::ORANGE, 245);
        if (k > 0.8f) text2D(SCREEN_W / 2 - w / 2, SCREEN_H - 84, note, 2.6f, INK, 255, 0.12f, true);
    }
    end2D();
}
}
