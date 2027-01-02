// Owning the city: buy businesses that earn while you're out (collect at the counter, upgrade once),
// plus Threadz (clothes) and Clipperz (hair). Outfits recolour the character's own texture: the shirt,
// trousers and hair keep their own shading and print and take a new dye (wear.cpp). You try things on in a mirror.
#include "act.h"
#include "town.h"
#include "mapicons.h"
#include "citymap.h"
#include "hud.h"
#include "audio.h"
#include "platform.h"
#include "wear.h"
#include "vehicle.h"
void drawMirror(int who, float x, float y, float w, float h, float close, float t);   // main.cpp
#include <stdlib.h>
#include <algorithm>

namespace biz {
using act::dist;
struct Business { const char *name; float sx, sz; int price, perDay; float x, z, h; bool ok, owned, upgraded; float earned; };
static Business list[] = {
    {"SUDS CITY CAR WASH", 2900, 1700, 8000, 420, 0, 0, 0, false, false, false, 0},
    {"PIER 9 BAIT + TACKLE", 3000, 1000, 6000, 300, 0, 0, 0, false, false, false, 0},
    {"FOLD + HOLD LAUNDROMAT", 2550, 2300, 12000, 560, 0, 0, 0, false, false, false, 0},
    {"THE RUSTY ANCHOR", 2200, 2700, 20000, 900, 0, 0, 0, false, false, false, 0},
    {"GOLDEN GATE ARCADE", 3350, 2100, 25000, 1150, 0, 0, 0, false, false, false, 0},
    {"FERRO TOWING", 1900, 2200, 30000, 1300, 0, 0, 0, false, false, false, 0},
    {"LANTERN TEA HOUSE", 3250, 1150, 15000, 700, 0, 0, 0, false, false, false, 0},
    {"NIGHTOWL CLUB", 2750, 3200, 50000, 2400, 0, 0, 0, false, false, false, 0},
};
static const int NB = sizeof list / sizeof list[0];
struct Shop { const char *name; float sx, sz; int kind; float x, z, h; bool ok; };   // kind 0 clothes, 1 barber, 2 guns
static Shop shops[] = {
    {"THREADZ", 3080, 1420, 0, 0, 0, 0, false},
    {"THREADZ", 2350, 2550, 0, 0, 0, 0, false},
    {"CLIPPERZ", 3180, 1520, 1, 0, 0, 0, false},
    {"CLIPPERZ", 1800, 2800, 1, 0, 0, 0, false},
    {"PEW & SONS", 0, 0, 2, 0, 0, 0, false}, {"PEW & SONS", 0, 0, 2, 0, 0, 0, false}, {"PEW & SONS", 0, 0, 2, 0, 0, 0, false}, {"PEW & SONS", 0, 0, 2, 0, 0, 0, false}, {"PEW & SONS", 0, 0, 2, 0, 0, 0, false},   // where town.cpp built them (settle)
};
static const int NS = sizeof shops / sizeof shops[0];

// ---------------------------------------------------------------- outfits
struct Look { const char *name; RGB c; int price; };
// saved by number: new ones go on the end. The first of each is what she came in, and it's called something different on each of them (ORIG)
static const Look SHIRTS[] = {{"", {0, 0, 0}, 0}, {"CHERRY", {220, 40, 50}, 120}, {"OCEAN", {40, 110, 220}, 120}, {"MINT", {90, 220, 160}, 150},
                              {"MIDNIGHT", {40, 40, 60}, 180}, {"LILAC", {180, 130, 240}, 150}, {"TANGERINE", {255, 130, 30}, 120}, {"SNOW", {240, 240, 240}, 200}, {"GOLD RUSH", {255, 200, 40}, 400},
                              {"BLUSH", {255, 150, 180}, 130}, {"ARMY SURPLUS", {112, 122, 70}, 90}, {"BOXED WINE", {128, 26, 58}, 160}, {"FOG BANK", {150, 160, 176}, 110}};
static const Look PANTS[] = {{"", {0, 0, 0}, 0}, {"DENIM", {70, 110, 170}, 90}, {"KHAKI", {180, 160, 110}, 90}, {"BLACK", {28, 28, 32}, 110},
                             {"OXBLOOD", {110, 30, 40}, 140}, {"OLIVE", {90, 100, 50}, 110}, {"WHITE", {230, 230, 225}, 160},
                             {"PLUM", {96, 66, 130}, 120}, {"HOT PINK", {240, 70, 150}, 130}, {"HONEY MUSTARD", {214, 160, 40}, 120}, {"SEAFOAM", {96, 190, 170}, 130}};
static const Look HAIR[] = {{"", {0, 0, 0}, 0}, {"JET BLACK", {30, 26, 34}, 40}, {"PLATINUM", {245, 235, 200}, 120}, {"BUBBLEGUM", {255, 120, 200}, 90},
                            {"ELECTRIC BLUE", {40, 140, 255}, 90}, {"TOXIC GREEN", {90, 240, 80}, 90}, {"COPPER", {200, 100, 40}, 60}, {"SILVER FOX", {170, 170, 180}, 70}, {"PURPLE HAZE", {130, 60, 200}, 90},
                            {"YOUR SISTER'S BLONDE", {250, 214, 40}, 80}, {"YOUR SISTER'S RED", {168, 22, 54}, 80}, {"TRAFFIC CONE", {255, 116, 24}, 90}, {"ICE MACHINE", {150, 226, 240}, 110}};
static const char *ORIG[3][3] = {{"SUNSHINE (HERS)", "NAVY FLARES (HERS)", "CRIMSON (HERS)"}, {"BUMBLEBEE (HERS)", "RIPPED PLUM (HERS)", "BLONDE (HERS)"}, {"AFTER HOURS (HERS)", "OPERA GLOVES (HERS)", "INK (HERS)"}};
static const char *nameOf(int who, int part, int i) { return !i ? ORIG[who % 3][part] : part == 2 && who == 2 && (i == 9 || i == 10) ? i == 9 ? "NYX'S BLONDE" : "NEATO'S RED" : part == 0 ? SHIRTS[i].name : part == 1 ? PANTS[i].name : HAIR[i].name; }
static const char *partName(int who, int part) { static const char *N[3][3] = {{"SHIRTS", "PANTS", "HAIR"}, {"JACKETS", "TIGHTS", "HAIR"}, {"DRESSES", "GLOVES", "HAIR"}}; return N[who % 3][part]; }
static const int NSH = sizeof SHIRTS / sizeof SHIRTS[0], NPA = sizeof PANTS / sizeof PANTS[0], NHA = sizeof HAIR / sizeof HAIR[0];
static int girl = 0;                         // whose clothes these are: yours, or whoever's home or stood next to you (L and R)
static uint8_t look[econ::CREW][3];          // shirt, pants, hair per crew member
static uint16_t ownedLook[3] = {1, 1, 1};    // bit per item bought (anyone in the crew can wear it); bit 0 = the original
static RGB dyeOf(int part, int i) { return part == 0 ? SHIRTS[i % NSH].c : part == 1 ? PANTS[i % NPA].c : HAIR[i % NHA].c; }
static void dress(int who, int slot, const uint8_t *l) { RGB c[3]; const RGB *p[3]; for (int k = 0; k < 3; k++) { c[k] = dyeOf(k, l[k]); p[k] = l[k] ? &c[k] : 0; } wear::set(who, slot, p); if (!slot) riderLook(who, p[0], p[2]); }
void applyLook(int who) { if (who >= 0 && who < econ::CREW) dress(who, 0, look[who]); }

// ---------------------------------------------------------------- hats + glasses
// Swapping them is the fastest way to stop matching what the cops have on you (police.cpp reads lookKey).
enum { H_NONE, H_CAP, H_BEANIE, H_BUCKET, H_COWBOY, H_TOP, H_CROWN, H_BOSS };
enum { G_NONE, G_SHADES, G_AVIATOR, G_NERD, G_STAR, G_VISOR, G_3D };
struct Acc { const char *name; int shape; RGB c, c2; int price; };
static const Acc HATS[] = {{"NO HAT", H_NONE, {0, 0, 0}, {0, 0, 0}, 0}, {"BALL CAP", H_CAP, {210, 40, 50}, {240, 240, 240}, 60},
    {"BEANIE", H_BEANIE, {40, 50, 110}, {230, 230, 230}, 45}, {"BUCKET HAT", H_BUCKET, {190, 170, 120}, {150, 130, 90}, 80},
    {"TRUCKER CAP", H_CAP, {240, 240, 240}, {60, 160, 80}, 55}, {"COWBOY HAT", H_COWBOY, {130, 80, 40}, {40, 26, 16}, 150},
    {"TOP HAT", H_TOP, {28, 26, 32}, {200, 40, 50}, 220}, {"FISHERMAN", H_BUCKET, {250, 210, 40}, {200, 160, 20}, 70},
    {"GOLD CROWN", H_CROWN, {255, 205, 50}, {220, 40, 60}, 900},
    {"THE MANAGEMENT", H_BOSS, {126, 52, 176}, {246, 190, 64}, 4000}};   // Big Teddy's, and the fur that goes with it. The story gives you it
static const Acc SPECS[] = {{"NO GLASSES", G_NONE, {0, 0, 0}, {0, 0, 0}, 0}, {"SHADES", G_SHADES, {20, 20, 24}, {20, 20, 24}, 40},
    {"AVIATORS", G_AVIATOR, {230, 190, 60}, {70, 50, 40}, 120}, {"NERD SPECS", G_NERD, {20, 18, 22}, {190, 230, 255}, 60},
    {"STAR SHADES", G_STAR, {255, 90, 190}, {60, 20, 60}, 90}, {"SKI VISOR", G_VISOR, {240, 240, 240}, {60, 220, 255}, 150},
    {"3D GLASSES", G_3D, {245, 245, 245}, {230, 40, 40}, 30}};
static const int NHT = sizeof HATS / sizeof HATS[0], NGL = sizeof SPECS / sizeof SPECS[0];
static uint8_t acc[econ::CREW][2];             // hat, glasses per crew member
static uint16_t accOwned[2] = {1, 1};
void gift() { const bool had = accOwned[0] >> (NHT - 1) & 1; accOwned[0] |= 1 << (NHT - 1); acc[0][0] = NHT - 1; if (had) return; audio::item(); showPopup("NEW HAT: THE MANAGEMENT. SQUARE, THEN OUTFIT, TO CHANGE IT"); } bool furs(int who) { return who >= 0 && who < econ::CREW && HATS[acc[who][0] % NHT].shape == H_BOSS; }   // off the walk, home with Neato
int hat(int who) { return who >= 0 && who < econ::CREW ? acc[who][0] : 0; }
int glasses(int who) { return who >= 0 && who < econ::CREW ? acc[who][1] : 0; }
uint32_t lookKey(int who) {
    if (who < 0 || who >= econ::CREW) return 0;
    return act::hashi(look[who][0] | look[who][1] << 8 | look[who][2] << 16, acc[who][0] | acc[who][1] << 8, who + 1);
}
#include "hats.inc"
static float discount() { return tattoo::done() >= 25 ? 0.8f : 1.f; }   // tattoo artists get the trade discount
// the mirror: her, on the right of the list, in whatever you're pointing at. Right stick turns her round
static std::vector<std::pair<int, int>> onList;   // each line: part (0-2 dye, 3 hat, 4 glasses, -1 nothing) and which one
static void mirror(int cur, float t) {
    const int who = girl; uint8_t l[3] = {look[who][0], look[who][1], look[who][2]}, was[2] = {acc[who][0], acc[who][1]}; if (cur >= 0 && cur < (int)onList.size()) { const int p = onList[cur].first, i = onList[cur].second; if (p >= 0 && p < 3) l[p] = (uint8_t)i; else if (p >= 3) acc[who][p - 3] = (uint8_t)i; }
    dress(who, 1, l); wear::trying = true; const int part = cur >= 0 && cur < (int)onList.size() ? onList[cur].first : -1; const float face = part == 3 ? 0.80f : part >= 2 ? 1.f : 0.f; drawMirror(who, 640, 54, 292, 436, face, t); wear::trying = false; acc[who][0] = was[0]; acc[who][1] = was[1];
}
static void openThreadz();
enum { PG_WARD, PG_LIST, PG_ACC, PG_SHOP }; static int page = PG_WARD; static void reopen();
static int others() { int n = 0; for (int i = 0; i < econ::CREW; i++) n += i != girl && crew::handy(i); return n; }
static void nextGirl(int d) { for (int k = 0; k < econ::CREW; k++) { girl = (girl + d + econ::CREW) % econ::CREW; if (crew::handy(girl)) break; } act::mirrorYaw = 0; reopen(); }
static const char *titled(const char *what) { static char b[48]; snprintf(b, sizeof b, girl == econ::who ? "%s" : "%s: %s", girl == econ::who ? what : crew::name(girl), what); return b; }
static const char *hint(const char *s) { static char b[96]; snprintf(b, sizeof b, others() ? "%s   R: NEXT GIRL" : "%s", s); return b; }
static void mirrored(int pg, int at) { page = pg; act::withMirror(mirror, at); if (others()) act::onSides(nextGirl); }
static int accCat = 0;   // 0 hats, 1 glasses (shop list)
static void openAccList(int c, int at = -1);
static void accPick(int i) {
    if (i < 0) { openThreadz(); return; }
    const Acc *L = accCat ? SPECS : HATS; int n = accCat ? NGL : NHT, who = girl;
    if (i >= n) return;
    if (acc[who][accCat] == i) i = 0;   // pressing what you've got on takes it off
    else if (!((accOwned[accCat] >> i) & 1)) {
        int pr = (int)(L[i].price * discount());
        ledger::tag(ledger::STYLE); if (!wallet::pay(pr)) { showPopup("CAN'T AFFORD IT"); openAccList(accCat, i); return; }
        accOwned[accCat] |= 1 << i;
    }
    const int back = i; acc[who][accCat] = (uint8_t)i; if (i) act::mirrorCheer(); audio::item(); openAccList(accCat, back);
}
static void openAccList(int c, int at) {
    accCat = c;
    const Acc *L = c ? SPECS : HATS; int n = c ? NGL : NHT;
    std::vector<act::Item> it(n); onList.clear();
    for (int i = 0; i < n; i++) {
        snprintf(it[i].label, 44, "%s", L[i].name);
        if (acc[girl][c] == i) snprintf(it[i].right, 24, "WEARING");
        else if ((accOwned[c] >> i) & 1) snprintf(it[i].right, 24, "OWNED");
        else snprintf(it[i].right, 24, "$%d", (int)(L[i].price * discount()));
        it[i].enabled = true; onList.push_back({3 + c, i});
    }
    act::openMenu(titled(c ? "GLASSES" : "HATS"), it, accPick, hint("X BUY / WEAR   O BACK")); mirrored(PG_ACC, at >= 0 ? at : acc[girl][c]);
}
// hold D-pad up anywhere: the hats + glasses you own, on or off in a second
static int qlCat[24], qlIdx[24];
static void quickPick(int c) {
    if (c < 0 || c >= 24 || qlCat[c] < 0) return;
    int who = econ::who, k = qlCat[c], i = qlIdx[c];
    acc[who][k] = (uint8_t)i;
    const Acc *L = k ? SPECS : HATS;
    char b[64];
    if (i == 0) snprintf(b, sizeof b, k ? "GLASSES OFF" : "HAT OFF");
    else snprintf(b, sizeof b, "ON: %s", L[i].name);
    showPopup(b);
}
void openQuickLook() {
    std::vector<act::Item> it; int n = 0;
    for (int k = 0; k < 2; k++) {
        const Acc *L = k ? SPECS : HATS; int cnt = k ? NGL : NHT;
        for (int i = 0; i < cnt && n < 24; i++) if ((accOwned[k] >> i) & 1) {
            act::Item x{}; snprintf(x.label, 44, "%s", i == 0 ? (k ? "TAKE GLASSES OFF" : "TAKE HAT OFF") : L[i].name);
            snprintf(x.right, 24, acc[econ::who][k] == i && i ? "ON" : ""); x.enabled = acc[econ::who][k] != i;
            it.push_back(x); qlCat[n] = k; qlIdx[n] = i; n++;
        }
    }
    if (n <= 2) { showPopup("NO HATS OR GLASSES YET - THREADZ SELLS THEM"); return; }
    act::openMenu("QUICK CHANGE", it, quickPick, "X PUT ON   O BACK   (NEW LOOK = NEW DESCRIPTION)");
}
void saveAcc(ByteW &w) { w.put(accOwned[0]); w.put(accOwned[1]); for (int c = 0; c < econ::CREW; c++) { w.put(acc[c][0]); w.put(acc[c][1]); } }
void loadAcc(ByteR &r) {
    uint16_t a = r.get<uint16_t>(), b = r.get<uint16_t>(); if (!r.ok) return;
    accOwned[0] = a | 1; accOwned[1] = b | 1;
    for (int c = 0; c < econ::CREW; c++) { uint8_t h = r.get<uint8_t>(), g = r.get<uint8_t>(); if (r.ok) { acc[c][0] = h % NHT; acc[c][1] = g % NGL; } }
}

// ---------------------------------------------------------------- shop menus
static int curShop = -1, curBiz = -1, cat = 0;
static int priceOf(int c, int i) { const Look *L = c == 0 ? SHIRTS : c == 1 ? PANTS : HAIR; return (int)(L[i].price * discount()); }
static void openList(int c, int at = -1);
static void listPick(int c) {
    if (c < 0) { if (cat < 2) openThreadz(); return; }
    if (c >= (int)onList.size()) return; const int i = onList[c].second, who = girl;
    if (look[who][cat] == i) { showPopup("YOU'RE ALREADY WEARING IT"); openList(cat, i); return; }
    if (!((ownedLook[cat] >> i) & 1)) { ledger::tag(ledger::STYLE); if (!wallet::pay(priceOf(cat, i))) { showPopup("CAN'T AFFORD IT"); openList(cat, i); return; } }
    if (!((ownedLook[cat] >> i) & 1) && cat == 2) showPopup("THE BOTTLE'S YOURS. DO THE OTHERS' AT HOME, FREE");
    look[who][cat] = (uint8_t)i; ownedLook[cat] |= 1 << i; applyLook(who); act::mirrorCheer(); audio::item(); openList(cat, i);
}
static void openList(int c, int at) {
    cat = c; const int who = girl, n = c == 0 ? NSH : c == 1 ? NPA : NHA;
    if (!wear::can(who, c)) { showPopup(c == 2 ? "SHE'S NOT LETTING ANYBODY NEAR THAT HAIR" : "NOTHING IN HER SIZE. TRY THE HATS"); return; }   // the third sister's a stand-in: no wardrobe till the real one's here
    std::vector<act::Item> it; onList.clear(); int row = 0; if (at < 0) at = look[who][c];
    for (int i = 0; i < n; i++) {
        if (c == 2 && who < 2 && i == (who == 1 ? 9 : 10) && look[who][c] != i) continue;   // that's just her own
        act::Item x{}; snprintf(x.label, 44, "%s", nameOf(who, c, i)); if (i == at) row = (int)it.size();
        if (look[who][c] == i) snprintf(x.right, 24, "WEARING"); else if ((ownedLook[c] >> i) & 1) snprintf(x.right, 24, "OWNED"); else snprintf(x.right, 24, "$%d", priceOf(c, i));
        x.enabled = true; it.push_back(x); onList.push_back({c, i});
    }
    char t[48]; snprintf(t, sizeof t, "%s", c == 2 ? titled("CLIPPERZ") : titled(partName(who, c)));
    act::openMenu(t, it, listPick, hint("X BUY / WEAR   O BACK")); mirrored(PG_LIST, row);
}
// the safehouse wardrobe: everything you've bought, free to swap
static void openWardrobeAt(int at);
static void wardPick(int c) {
    if (c < 0 || c >= (int)onList.size() || onList[c].first < 0) return; const int who = girl, p = onList[c].first, i = onList[c].second;
    if (p >= 3) acc[who][p - 3] = (uint8_t)(acc[who][p - 3] == i ? 0 : i); else { look[who][p] = (uint8_t)i; applyLook(who); }
    act::mirrorCheer(); audio::item(); openWardrobeAt(c);
}
static void openWardrobeAt(int at) {
    std::vector<act::Item> it; onList.clear(); const int who = girl, cnt[3] = {NSH, NPA, NHA}; static const char *cn[3][3] = {{"SHIRT", "PANTS", "HAIR"}, {"JACKET", "TIGHTS", "HAIR"}, {"DRESS", "GLOVES", "HAIR"}}; static const int ORDER[3] = {2, 0, 1};   // hair first: it's what everybody asks for
    int dyes = 0; for (int c : ORDER) if (wear::can(who, c)) for (int i = 0; i < cnt[c]; i++) if ((ownedLook[c] >> i) & 1) { act::Item x{}; snprintf(x.label, 44, "%s: %s", cn[who % 3][c], nameOf(who, c, i)); snprintf(x.right, 24, look[who][c] == i ? "ON" : ""); x.enabled = true; it.push_back(x); onList.push_back({c, i}); dyes += c == 2 && i; }
    for (int k = 0; k < 2; k++) for (int i = 0; i < (k ? NGL : NHT); i++) if ((accOwned[k] >> i) & 1) { act::Item x{}; snprintf(x.label, 44, "%s", (k ? SPECS : HATS)[i].name); snprintf(x.right, 24, acc[who][k] == i ? "ON" : ""); x.enabled = true; it.push_back(x); onList.push_back({3 + k, i}); }
    if (at < 0) { at = 0; for (size_t i = 0; i < onList.size(); i++) if (onList[i].first == 2 && onList[i].second == look[who][2]) at = (int)i; }
    act::openMenu(titled("WARDROBE"), it, wardPick, hint(dyes ? "X WEAR   O DONE" : "X WEAR   O DONE   (HAIR DYE: CLIPPERZ)")); mirrored(PG_WARD, at);
}
void openWardrobe(int who) { girl = who < 0 ? econ::who : who; openWardrobeAt(-1); }
static void reopen() { if (page == PG_WARD) openWardrobeAt(-1); else if (page == PG_ACC) openAccList(accCat); else if (page == PG_LIST && wear::can(girl, cat)) openList(cat); else openThreadz(); }
static void clothesPick(int i) { if (i == 0) openList(0); else if (i == 1) openList(1); else if (i == 2) openAccList(0); else if (i == 3) openAccList(1); }
static void openThreadz() {
    std::vector<act::Item> it(5); const char *N[5] = {partName(girl, 0), partName(girl, 1), "HATS", "GLASSES", "LEAVE"}; onList.clear(); for (int i = 0; i < 5; i++) { snprintf(it[i].label, 44, "%s", N[i]); it[i].enabled = i > 1 || wear::can(girl, i); if (!it[i].enabled) snprintf(it[i].right, 24, "NOT HER SIZE"); }
    act::openMenu(titled("THREADZ"), it, clothesPick, hint("X SELECT   O BACK")); mirrored(PG_SHOP, 0);
}
static void bizPick(int c) {
    if (curBiz < 0 || c < 0) return;
    Business &b = list[curBiz];
    char m[64];
    if (!b.owned) {
        if (c == 0) {
            ledger::tag(ledger::PROPERTY); if (!wallet::pay(b.price)) { showPopup("NOT ENOUGH MONEY"); return; }
            b.owned = true; b.earned = 0;
            snprintf(m, sizeof m, "YOU OWN %s!", b.name); showPopup(m); playerEmote(EM_CHEER);
        }
        return;
    }
    if (c == 0) { int e = (int)b.earned; if (e > 0) { ledger::tag(ledger::TAKINGS); wallet::earn(e); b.earned = 0; snprintf(m, sizeof m, "COLLECTED $%d", e); showPopup(m); } else showPopup("NOTHING TO COLLECT YET"); }
    else if (c == 1 && !b.upgraded) {
        int cost = b.price / 2;
        ledger::tag(ledger::PROPERTY); if (!wallet::pay(cost)) { showPopup("NOT ENOUGH MONEY"); return; }
        b.upgraded = true; showPopup("UPGRADED - INCOME +50%");
    }
}
static int rate(const Business &b) { return b.upgraded ? b.perDay * 3 / 2 : b.perDay; }
static void openBiz(int i) {
    curBiz = i; Business &b = list[i];
    std::vector<act::Item> it;
    act::Item x{};
    if (!b.owned) {
        snprintf(x.label, 44, "BUY IT"); snprintf(x.right, 24, "$%d", b.price); x.enabled = wallet::total() >= b.price; it.push_back(x);
        snprintf(x.label, 44, "EARNS PER DAY"); snprintf(x.right, 24, "$%d", b.perDay); x.enabled = false; it.push_back(x);
    } else {
        snprintf(x.label, 44, "COLLECT EARNINGS"); snprintf(x.right, 24, "$%d", (int)b.earned); x.enabled = true; it.push_back(x);
        if (!b.upgraded) { snprintf(x.label, 44, "UPGRADE (+50%% INCOME)"); snprintf(x.right, 24, "$%d", b.price / 2); x.enabled = wallet::total() >= b.price / 2; it.push_back(x); }
        snprintf(x.label, 44, "EARNS PER DAY"); snprintf(x.right, 24, "$%d", rate(b)); x.enabled = false; it.push_back(x);
    }
    snprintf(x.label, 44, "LEAVE"); x.right[0] = 0; x.enabled = true; it.push_back(x);
    act::openMenu(b.name, it, bizPick, b.owned ? "X SELECT   O BACK   (SAFE HOLDS 3 DAYS OF TAKINGS)" : "X SELECT   O BACK");
}

// ---------------------------------------------------------------- world
void init() {
    for (auto &b : list) city::remap(b.sx, b.sz); for (auto &q : shops) city::remap(q.sx, q.sz);   // the tables are in the old map's coordinates
    for (auto &b : list) b.ok = act::shopSpot(b.sx, b.sz, b.x, b.z, b.h);
    for (auto &s : shops) s.ok = s.kind != 2 && act::shopSpot(s.sx, s.sz, s.x, s.z, s.h);
    // never two counters on the same door
    for (int i = 0; i < NB; i++) for (int j = 0; j < i; j++) if (list[i].ok && list[j].ok && dist(list[i].x, list[i].z, list[j].x, list[j].z) < 6) list[i].ok = act::shopSpot(list[i].sx + 60, list[i].sz + 40, list[i].x, list[i].z, list[i].h);
}
bool where(const char *name, float &x, float &z) { for (auto &b : list) if (b.ok && !strcmp(b.name, name)) { x = b.x; z = b.z; return true; } return false; }
bool shopAt(int kind, float &x, float &z) { for (auto &s : shops) if (s.ok && s.kind == kind) { x = s.x; z = s.z; return true; } return false; }
bool doorNear(float x, float z, float r) { for (auto &b : list) if (b.ok && dist(b.x, b.z, x, z) < r) return true; for (auto &s : shops) if (s.ok && dist(s.x, s.z, x, z) < r) return true; return false; }
static int atBiz() { for (int i = 0; i < NB; i++) if (list[i].ok && act::near(list[i].x, list[i].z, 2.4f)) return i; return -1; }
static int atShop() { for (int i = 0; i < NS; i++) if (shops[i].ok && act::near(shops[i].x, shops[i].z, 2.4f)) return i; return -1; }
static void settle() { static bool done = false; if (done) return; done = true; int k = 0; for (auto &t : town::sites()) if (t.kind == town::GUNSHOP) for (; k < NS;) { auto &s = shops[k++]; if (s.kind == 2) { s.x = t.x; s.z = t.z + 3.2f; s.h = PI; s.ok = true; break; } } }
bool update(float dt, const Input &in) {
    settle();
    // takings build up with game time (1 day = 1440 game minutes), the safe holds 3 days' worth
    static float lastMin = -1;
    float gm = day * 1440.f + minutes;
    if (lastMin >= 0 && gm > lastMin) {
        float d = (gm - lastMin) / 1440.f;
        for (auto &b : list) if (b.owned) b.earned = std::min(b.earned + rate(b) * d, rate(b) * 3.f);
    }
    lastMin = gm; (void)dt;
    if (!(in.pressed & B_TRIANGLE)) return false;
    int b = atBiz();
    if (b >= 0) { openBiz(b); return true; }
    int s = atShop();
    if (s >= 0) {
        curShop = s; girl = econ::who;
        if (shops[s].kind == 2) ui::openWeb(2, true); else if (shops[s].kind == 1) openList(2);
        else openThreadz();
        return true;
    }
    return false;
}
const char *prompt() {
    static char b[64];
    int i = atBiz();
    if (i >= 0) {
        if (!list[i].owned) snprintf(b, sizeof b, "TRIANGLE: %s - $%d", list[i].name, list[i].price);
        else snprintf(b, sizeof b, "TRIANGLE: COLLECT $%d", (int)list[i].earned);
        return b;
    }
    int s = atShop();
    if (s >= 0) { snprintf(b, sizeof b, "TRIANGLE: %s", shops[s].kind == 2 ? "PEW & SONS - GUNS" : shops[s].kind ? "CLIPPERZ - HAIRCUTS" : "THREADZ - CLOTHES"); return b; }
    return 0;
}
void drawWorld(float t) {
    float pulse = 0.85f + 0.15f * sinf(t * 4);
    for (auto &b : list) {
        if (!b.ok || !act::visible(b.x, b.z)) continue;
        RGB c = b.owned ? rgb(80, 255, 120) : rgb(255, 210, 60);
        act::ring(b.x, b.z, 2.2f * pulse, c);
        float y = world::height(b.x, b.z) + 3 + sinf(t * 2) * 0.25f;   // a spinning $ sign: two boxes
        act::mesh().obox({b.x, y, b.z}, 0.5f, 0.12f, 0.08f, t * 1.5f, c);
        act::mesh().obox({b.x, y, b.z}, 0.08f, 0.6f, 0.1f, t * 1.5f, c);
        if (b.owned && b.earned >= rate(b) * 0.5f) act::column(b.x, b.z, 0.8f, 6, rgb(80, 255, 120), 140);
    }
    for (auto &s : shops) {
        if (!s.ok || !act::visible(s.x, s.z)) continue;
        RGB c = s.kind == 2 ? rgb(255, 96, 72) : s.kind ? rgb(120, 200, 255) : rgb(255, 140, 220);
        act::ring(s.x, s.z, 2.0f * pulse, c);
        float y = world::height(s.x, s.z) + 3 + sinf(t * 2) * 0.25f;
        if (s.kind == 2) {   // it's got a revolver on the roof. You'll cope
        } else if (s.kind) {   // barber pole
            act::mesh().cylinder({s.x, y - 0.6f, s.z}, 0.22f, 0.22f, 1.2f, 8, rgb(240, 240, 240));
            for (int k = 0; k < 3; k++) act::mesh().obox({s.x, y - 0.4f + k * 0.4f, s.z}, 0.24f, 0.06f, 0.24f, t * 2 + k, k % 2 ? rgb(40, 80, 220) : rgb(220, 40, 40));
        } else {        // a t-shirt
            act::mesh().obox({s.x, y, s.z}, 0.45f, 0.5f, 0.08f, t * 1.5f, c);
            act::mesh().obox({s.x, y + 0.3f, s.z}, 0.75f, 0.15f, 0.07f, t * 1.5f, c);
        }
    }
}
bool forSale(float r, V3 &p, int &price) { bool any = false; for (auto &b : list) if (b.ok && !b.owned) { const float d = act::dist(b.x, b.z, P.x, P.z); if (d < r) { r = d; p = {b.x, world::height(b.x, b.z) + 3, b.z}; price = b.price; any = true; } } return any; }
int hatsOwned() { int n = 0; for (int i = 1; i < NHT; i++) n += accOwned[0] >> i & 1; for (int i = 1; i < NGL; i++) n += accOwned[1] >> i & 1; return n; }
void blips(BlipFn f) {
    for (auto &b : list) if (b.ok) act::blipName = b.name, f(b.x, b.z, mk(b.owned ? MK_YOURS : MK_SPEND), mi(MI_STORE));
    for (auto &s : shops) if (s.ok) act::blipName = s.name, f(s.x, s.z, mk(MK_SPEND), mi(s.kind == 2 ? MI_GUN : s.kind ? MI_SCISSORS : MI_SHIRT));
}
void finish() { for (auto &b : list) b.owned = true; }   // test harness
void stats(char out[][48], int &n) {
    int o = 0, inc = 0; for (auto &b : list) if (b.owned) { o++; inc += rate(b); }
    snprintf(out[n++], 48, "BUSINESSES: %d/%d  ($%d/DAY)", o, NB, inc);
}
void save(ByteW &w) {
    w.put((int)NB); for (auto &b : list) { w.put((uint8_t)b.owned); w.put((uint8_t)b.upgraded); w.put(b.earned); }
    for (int c = 0; c < econ::CREW; c++) for (int k = 0; k < 3; k++) w.put(look[c][k]);
    for (int k = 0; k < 3; k++) w.put(ownedLook[k]);
}
void load(ByteR &r) {
    int n = r.get<int>(); if (!r.ok) return;
    for (int i = 0; i < n && r.ok; i++) { uint8_t o = r.get<uint8_t>(), u = r.get<uint8_t>(); float e = r.get<float>(); if (r.ok && i < NB) { list[i].owned = o; list[i].upgraded = u; list[i].earned = e; } }
    for (int c = 0; c < econ::CREW; c++) for (int k = 0; k < 3; k++) { uint8_t v = r.get<uint8_t>(); static const int most[3] = {NSH, NPA, NHA}; if (r.ok) look[c][k] = v < most[k] ? v : 0; }
    for (int k = 0; k < 3; k++) { uint16_t v = r.get<uint16_t>(); if (r.ok) ownedLook[k] = v | 1; }
    for (int c = 0; c < econ::CREW; c++) for (int k = 0; k < 3; k++) ownedLook[k] |= 1 << look[c][k];   // older saves: whatever you're wearing is yours
}
bool debug(const char *s) {
    int a, b;
    if (!strcmp(s, "goto biz")) { if (list[0].ok) debugTeleport(list[0].x, list[0].z); return true; }
    if (!strcmp(s, "goto pew")) { for (auto &q : shops) if (q.kind == 2) printf("PEW %d at %.0f %.0f %s\n", q.ok, q.x, q.z, world::districtName(world::districtAt(q.x, q.z))); for (auto &q : shops) if (q.kind == 2 && q.ok) { debugTeleport(q.x, q.z); break; } return true; }
    if (!strcmp(s, "goto threadz")) { if (shops[0].ok) debugTeleport(shops[0].x, shops[0].z); return true; }
    if (sscanf(s, "look %d %d", &a, &b) == 2) { look[econ::who][a % 3] = (uint8_t)b; applyLook(econ::who); return true; }
    if (sscanf(s, "mask %d", &a) == 1) { rob::maskOwned = rob::maskOn = a; return true; }
    if (!strncmp(s, "wearstat", 8)) { const int w = econ::who; printf("WEAR who %d %d,%d,%d cash %d spill %d\n", w, look[w][0], look[w][1], look[w][2], money, wear::spilled(w)); return true; }
    if (!strcmp(s, "openhair")) { girl = econ::who; openList(2); return true; }
    if (sscanf(s, "dye %d %d", &a, &b) == 2) { look[a % 3][2] = (uint8_t)(b % NHA); ownedLook[2] |= 1 << (b % NHA); applyLook(a % 3); return true; }
    if (!strcmp(s, "dyestat")) { printf("DYE %d %d %d owned %x girl %d can %d%d%d spill %d %d %d\n", look[0][2], look[1][2], look[2][2], ownedLook[2], girl, wear::can(0, 2), wear::can(1, 2), wear::can(2, 2), wear::spilled(0), wear::spilled(1), wear::spilled(2)); fflush(stdout); return true; }
    if (!strcmp(s, "ownbiz")) { list[0].owned = true; return true; }
    if (!strcmp(s, "accinfo")) { printf("ACC hat %d glasses %d owned %x %x key %08x\n", acc[econ::who][0], acc[econ::who][1], accOwned[0], accOwned[1], lookKey(econ::who)); return true; }
    if (sscanf(s, "hat %d", &a) == 1) { acc[econ::who][0] = (uint8_t)(a % NHT); accOwned[0] |= 1 << (a % NHT); return true; }
    if (sscanf(s, "glasses %d", &a) == 1) { acc[econ::who][1] = (uint8_t)(a % NGL); accOwned[1] |= 1 << (a % NGL); return true; }
    if (!strcmp(s, "bizinfo")) { for (auto &q : list) printf("BIZ %s ok %d owned %d earned %.0f\n", q.name, q.ok, q.owned, q.earned); printf("OUTFIT neato %d nyx %d val %d\n", wear::has(0), wear::has(1), wear::has(2)); return true; }
    return false;
}
}
