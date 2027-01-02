// Gangs, turf and hideouts.
//  - Every district belongs to a gang. Their crews hang on its corners in their colours; leave them alone and
//    they leave you alone. Hit one and the whole gang is gunning for you on their turf for a while.
//  - Drug territory: dealing on your own turf pays better (and a cut of the corner trade comes to you every
//    day); selling on someone else's turf heats them up, and sometimes they come to collect.
//  - Turf wars (GTA SA style): drop enough of a gang's soldiers on their own turf and they send waves at you.
//    Survive three waves and the district is yours. They'll try to take it back - turn up and defend it.
//  - Hideouts (GTA 6's illegal operations): guarded rooms full of product, a safe and a key valuable. They only
//    count as robbed once every key valuable is bagged; cops are slow to care about gang-on-gang noise; they
//    restock after a few days.
#include "act.h"
#include "mapicons.h"
#include "hud.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>

namespace gangs {
using act::dist; using act::rnd;
static const char *NAMES[NGANGS + 1] = {"LANTERN TRIADS", "MISSION SAINTS", "BAYVIEW DOCKERS", "FOG ROW IRISH", "FINANCIAL SUITS", "HASHBURY HEADS", "YOUR CREW"};
static const RGB COLS[NGANGS + 1] = {rgb(220, 40, 40), rgb(70, 110, 230), rgb(250, 160, 40), rgb(50, 170, 80), rgb(150, 150, 160), rgb(170, 90, 220), rgb(255, 230, 60)};
static const int SELLS[NGANGS] = {2, 0, 4, 3, 5, 1};   // the product in their stash houses (matches econ's gangs)
RGB color(int g) { return COLS[g < 0 || g > NGANGS ? 0 : g]; }
const char *name(int g) { return NAMES[g < 0 || g > NGANGS ? 0 : g]; }
static const int MAXD = 32;
static uint8_t own[MAXD];
static float heat[NGANGS];
static int warKills[MAXD];
static int turfTaken = 0, opsCleared = 0, lastPayDay = -1;
int owner(int d) { return d < 0 || d >= MAXD ? 0 : own[d]; }
static int ndist() { return std::min(world::NTURF, MAXD); }
static int districtHere() { return world::districtAt(P.x, P.z); }

// ---------------------------------------------------------------- hideouts
struct Item { float lx, lz; int kind; bool taken; int left; };   // kind 0 safe, 1 stash crate, 2 key valuable
struct Hideout {
    rob::Layout L; int gang, district; const char *name;
    bool found = false, codeKnown = false, spawned = false, alerted = false;
    float readyAt = 0;   // game minutes (day*1440 + minutes) when it restocks
    std::vector<Item> items;
    float noiseT = 0;
    bool boosted = false;   // a supply van you tailed just dropped a fresh load: double the score
};
static std::vector<Hideout> hides;
static const char *HNAME[NGANGS][2] = {{"TRIAD COUNTING HOUSE", "LANTERN MAHJONG PARLOR"}, {"SAINTS TRAP HOUSE", "MISSION CHOP SHOP"},
                                       {"DOCKERS SMUGGLING SHED", "PIER 40 LOCKUP"}, {"FOG ROW BACKROOM", "IRISH BOOKIE DEN"},
                                       {"SUITS LAUNDRY FRONT", "OFFSHORE OFFICE"}, {"HASHBURY GROW HOUSE", "HEADSHOP STOCKROOM"}};
bool rumor(int i, float &x, float &z, const char *&where) {   // one nobody's found yet: roughly where the talk says it is, never exactly
    if (!story::open(story::U_DEN)) return false; for (auto &h : hides) if (!h.found && i-- == 0) { const uint32_t k = (uint32_t)(h.L.x * 31 + h.L.z * 17) * 2654435761u; const float a = (k >> 8 & 1023) * 0.00614f, r = 34 + (k >> 20 & 31); x = h.L.x + sinf(a) * r; z = h.L.z + cosf(a) * r; where = world::districtName(h.district); return true; }
    return false;
}
int hideoutCount() { return (int)hides.size(); }
const rob::Layout &hideout(int i) { return hides[i].L; }
static void roomRect(const rob::Layout &L, float &x0, float &z0, float &x1, float &z1, float pad) {
    V3 a = L.at(-L.w / 2 - pad, 0.5f), b = L.at(L.w / 2 + pad, -L.d - pad);
    x0 = std::min(a.x, b.x); x1 = std::max(a.x, b.x); z0 = std::min(a.z, b.z); z1 = std::max(a.z, b.z);
}
bool blocksLot(float x0, float z0, float x1, float z1) {
    struct K { float x0, z0, x1, z1; }; static std::vector<K> ks; static size_t n = ~(size_t)0; static float at = 0; const float w = hides.empty() ? 0 : hides.back().L.x + hides.back().L.z;   // measured once, not every time somebody asks
    if (n != hides.size() || at != w) { n = hides.size(); at = w; ks.clear(); for (auto &h : hides) { K k; roomRect(h.L, k.x0, k.z0, k.x1, k.z1, 1); ks.push_back(k); } }
    for (auto &k : ks) if (x1 > k.x0 && x0 < k.x1 && z1 > k.z0 && z0 < k.z1) return true;
    return false;
}
static float gameMin() { return day * 1440.f + minutes; }
static bool ready(const Hideout &h) { return gameMin() >= h.readyAt; }
static void restock(Hideout &h) {
    h.items.clear();
    float hw = h.L.w / 2, d = h.L.d;
    h.items.push_back({-hw + 1.3f, -d + 1.1f, 0, false, 0});            // the safe, back corner of the office
    h.items.push_back({hw - 1.4f, -d + 1.2f, 1, false, 12});            // product crates
    h.items.push_back({hw - 1.4f, -d + 3.4f, 1, false, 12});
    h.items.push_back({hw - 3.6f, -d + 1.2f, 1, false, 8});
    h.items.push_back({0.4f, -d * 0.5f, 2, false, 0});                   // key valuable on the table
    h.codeKnown = false; h.spawned = false; h.alerted = false; h.noiseT = 0; h.boosted = false;
}
static void placeHideouts() {
    uint32_t seed = 0xB16B00B5u;
    auto rr = [&]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.f; };
    for (int g = 0; g < NGANGS; g++) for (int k = 0; k < 2; k++) {
        std::vector<int> ds; for (int d = 0; d < ndist(); d++) if (own[d] == g) ds.push_back(d);
        if (ds.empty()) continue;
        int d = ds[(k * 7 + g) % ds.size()];
        const world::District &D = world::DISTRICTS[d];
        for (int tries = 0; tries < 120; tries++) {
            float a = rr() * 2 * PI, r = 60 + rr() * 300, wx, wz;
            if (!world::nearestCell(D.sx + cosf(a) * r, D.sz + sinf(a) * r, world::C_WALK, 60, wx, wz)) continue;
            if (world::districtAt(wx, wz) != d) continue;
            float h = -1;
            for (int q = 0; q < 4; q++) { float hh = q * PI / 2, dx = sinf(hh), dz = cosf(hh);
                if (world::cellAt(wx + dx * 8, wz + dz * 8) == world::C_ROAD && world::cellAt(wx - dx * 8, wz - dz * 8) == world::C_LOT) { h = hh; break; } }
            if (h < 0) continue;
            rob::Layout L; L.type = 50; L.h = h; L.w = 16; L.d = 13;
            L.x = roundf((wx - sinf(h) * 4) * 2) / 2; L.z = roundf((wz - cosf(h) * 4) * 2) / 2;
            bool ok = true; float gmin = 1e9f, gmax = -1e9f;
            for (float lz = -L.d + 0.5f; lz <= -0.5f && ok; lz += 2) for (float lx = -L.w / 2 + 0.5f; lx <= L.w / 2 - 0.5f; lx += 2) {
                L.floorY = 0; V3 p = L.at(lx, lz);
                if (world::cellAt(p.x, p.z) != world::C_LOT) { ok = false; break; }
                float y = world::height(p.x, p.z); gmin = std::min(gmin, y); gmax = std::max(gmax, y);
            }
            if (!ok || gmax - gmin > 0.6f) continue;
            L.floorY = gmax + 0.02f;
            float x0, z0, x1, z1; roomRect(L, x0, z0, x1, z1, 8);
            bool clash = false;
            for (int i = 0; i < rob::layoutCount(); i++) { float a0, b0, a1, b1; roomRect(rob::layout(i), a0, b0, a1, b1, 8); if (x1 > a0 - 16 && x0 < a1 + 16 && z1 > b0 - 16 && z0 < b1 + 16) clash = true; }
            for (auto &o : hides) { float a0, b0, a1, b1; roomRect(o.L, a0, b0, a1, b1, 8); if (x1 > a0 - 40 && x0 < a1 + 40 && z1 > b0 - 40 && z0 < b1 + 40) clash = true; }
            for (auto &hs : prop::houses) if (hs.x > x0 - 8 && hs.x < x1 + 8 && hs.z > z0 - 8 && hs.z < z1 + 8) clash = true;
            for (auto &dl : econ::dealers) if (dl.x > x0 - 6 && dl.x < x1 + 6 && dl.z > z0 - 6 && dl.z < z1 + 6) clash = true;
            if (clash) continue;
            Hideout hd; hd.L = L; hd.gang = g; hd.district = d; hd.name = HNAME[g][k];
            restock(hd);
            hides.push_back(hd);
            break;
        }
    }
    // fallback: any gang still without a hideout (hilly turf like Hashbury) gets one with a wider search and a
    // looser flatness test. Runs after the main pass so the other hideouts keep their places and save slots.
    for (int g = 0; g < NGANGS; g++) {
        bool has = false; for (auto &h : hides) has |= h.gang == g;
        std::vector<int> ds; for (int d = 0; d < ndist(); d++) if (own[d] == g) ds.push_back(d);
        if (has || ds.empty()) continue;
        uint32_t s2 = 0x5EED0000u + g;
        auto r2 = [&]() { s2 = s2 * 1664525u + 1013904223u; return (s2 >> 8) / 16777216.f; };
        for (int tries = 0; tries < 2000 && !has; tries++) {
            int d = ds[tries % ds.size()]; const world::District &D = world::DISTRICTS[d];
            float a = r2() * 2 * PI, r = 30 + r2() * 450, wx, wz;
            if (!world::nearestCell(D.sx + cosf(a) * r, D.sz + sinf(a) * r, world::C_WALK, 60, wx, wz) || world::districtAt(wx, wz) != d) continue;
            float h = -1;
            for (int q = 0; q < 4; q++) { float hh = q * PI / 2, dx = sinf(hh), dz = cosf(hh);
                if (world::cellAt(wx + dx * 8, wz + dz * 8) == world::C_ROAD && world::cellAt(wx - dx * 8, wz - dz * 8) == world::C_LOT) { h = hh; break; } }
            if (h < 0) continue;
            rob::Layout L; L.type = 50; L.h = h; L.w = 16; L.d = 13;
            L.x = roundf((wx - sinf(h) * 4) * 2) / 2; L.z = roundf((wz - cosf(h) * 4) * 2) / 2;
            bool ok = true; float gmin = 1e9f, gmax = -1e9f;
            for (float lz = -L.d + 0.5f; lz <= -0.5f && ok; lz += 2) for (float lx = -L.w / 2 + 0.5f; lx <= L.w / 2 - 0.5f; lx += 2) {
                L.floorY = 0; V3 p = L.at(lx, lz);
                if (world::cellAt(p.x, p.z) != world::C_LOT) { ok = false; break; }
                float y = world::height(p.x, p.z); gmin = std::min(gmin, y); gmax = std::max(gmax, y);
            }
            if (!ok || gmax - gmin > 2.5f) continue;
            L.floorY = gmax + 0.02f;
            float x0, z0, x1, z1; roomRect(L, x0, z0, x1, z1, 8);
            bool clash = false;
            for (int i = 0; i < rob::layoutCount(); i++) { float a0, b0, a1, b1; roomRect(rob::layout(i), a0, b0, a1, b1, 8); if (x1 > a0 - 16 && x0 < a1 + 16 && z1 > b0 - 16 && z0 < b1 + 16) clash = true; }
            for (auto &o : hides) { float a0, b0, a1, b1; roomRect(o.L, a0, b0, a1, b1, 8); if (x1 > a0 - 40 && x0 < a1 + 40 && z1 > b0 - 40 && z0 < b1 + 40) clash = true; }
            for (auto &hs : prop::houses) if (hs.x > x0 - 8 && hs.x < x1 + 8 && hs.z > z0 - 8 && hs.z < z1 + 8) clash = true;
            for (auto &dl : econ::dealers) if (dl.x > x0 - 6 && dl.x < x1 + 6 && dl.z > z0 - 6 && dl.z < z1 + 6) clash = true;
            if (clash) continue;
            Hideout hd; hd.L = L; hd.gang = g; hd.district = d; hd.name = HNAME[g][0];
            restock(hd); hides.push_back(hd); has = true;
        }
    }
}
static bool inRoom(const Hideout &h, float x, float z, float pad = 0) {
    float fx = sinf(h.L.h), fz = cosf(h.L.h), rx = cosf(h.L.h), rz = -sinf(h.L.h);
    float dx = x - h.L.x, dz = z - h.L.z, lx = dx * rx + dz * rz, lz = dx * fx + dz * fz;
    return fabsf(lx) < h.L.w / 2 + pad && lz < 0.5f + pad && lz > -h.L.d - pad;
}
static void spawnGuards(int i) {
    Hideout &h = hides[i];
    static const float POS[][2] = {{-4, -3}, {3, -4}, {-5, -9}, {5, -8}, {0, -10.5f}, {-1.5f, -6}};
    int n = 4 + std::min(2, opsCleared / 2);
    for (int k = 0; k < n; k++) {
        V3 p = h.L.at(POS[k][0], POS[k][1]);
        int w = k == 4 ? weapons::W_SHOTGUN : k == 2 ? weapons::W_BAT : (k == 1 && opsCleared >= 2) ? weapons::W_SMG : weapons::W_PISTOL;
        Ped &q = peds::spawnGang(p.x, p.z, h.gang, w); q.post = 100 + i; q.y = h.L.floorY; q.hp = q.lastHp = std::max(q.hp, 70.f);   /* both: the ones with bats used to turn up already hurt, and it was always your fault */
    }
    for (int k = 0; k < 2; k++) {   // two on the door
        V3 p = h.L.at(k ? 2.2f : -2.2f, 2.0f);
        Ped &q = peds::spawnGang(p.x, p.z, h.gang, weapons::W_PISTOL); q.post = 100 + i;
    }
    h.spawned = true;
}

void bare(int i, bool on) { if (i < 0 || i >= (int)hides.size()) return; Hideout &h = hides[i]; restock(h); h.readyAt = on ? gameMin() + 9e5f : 0; if (on) { h.items.clear(); h.spawned = h.codeKnown = true; } }   // nothing in it: somebody else is using the room
void staged(int i) { if (i < 0 || i >= (int)hides.size()) return; Hideout &h = hides[i]; restock(h); h.readyAt = 0; h.spawned = h.codeKnown = h.found = true; }
// ---------------------------------------------------------------- turf wars + attacks
static int warD = -1, warGang = -1, wave = 0; static float warX, warZ, waveT = 0;
static int attackD = -1, attackGang = -1; static float attackDeadline = 0; static bool attackLive = false;
static void spawnWave() {
    int n = 3 + wave * 2;
    for (int k = 0; k < n; k++) {
        float x, z, a = rnd() * 2 * PI;
        if (!world::nearestCell(P.x + cosf(a) * 45, P.z + sinf(a) * 45, world::C_WALK, 30, x, z)) { x = P.x + cosf(a) * 30; z = P.z + sinf(a) * 30; }
        int w = wave >= 2 && k % 3 == 0 ? weapons::W_SMG : k % 5 == 4 ? weapons::W_SHOTGUN : k % 3 == 1 ? weapons::W_BAT : weapons::W_PISTOL;
        Ped &q = peds::spawnGang(x, z, warGang, w); q.post = -2; q.alert = true; q.shootT = 1 + rnd() * 2;
    }
    for (int k = 0; k < std::min(2, wave); k++) if (peds::spawnThrower(P.x, P.z, warGang, 26)) { peds::list.back().post = -2; peds::list.back().alert = true; }   // and somebody's gone up on a roof
    char b[64]; if (wave == 0) snprintf(b, sizeof b, "TURF WAR! %s INCOMING", NAMES[warGang]); else snprintf(b, sizeof b, "WAVE %d INCOMING", wave + 1);
    showPopup(b); shakeCamera(0.2f);
}
static int waveLeft() { int n = 0; for (auto &p : peds::list) if (p.gang == warGang && p.post == -2 && p.state != PED_DEAD) n++; return n; }
static void endWar(bool won) {
    for (auto &p : peds::list) if (p.post == -2 && p.state != PED_DEAD) { p.post = -1; }
    if (won) {
        own[warD] = CREW_TURF; turfTaken++; heat[warGang] = 1;
        char b[72]; snprintf(b, sizeof b, "%s IS YOUR TURF NOW", world::districtName(warD)); showPopup(b); playerEmote(EM_CHEER);
        wallet::earn(1000);
    } else showPopup("TURF WAR LOST - THEY HELD THEIR GROUND");
    warKills[warD] = 0; warD = -1; warGang = -1;
}
void onKill(const Ped &p) {
    if (p.gang < 0 || p.gang >= NGANGS || pit::on()) return;
    heat[p.gang] = 1;
    // a dead guard may have the safe code on him
    if (p.post >= 100 && p.post - 100 < (int)hides.size()) {
        Hideout &h = hides[p.post - 100];
        if (!h.codeKnown && rnd() < 0.4f) { h.codeKnown = true; showPopup("HE HAD THE SAFE CODE ON HIM"); }
        return;
    }
    if (warD >= 0 || p.post == -2) return;
    int d = world::districtAt(p.x, p.z);
    if (d < 0 || d >= MAXD || own[d] != p.gang || dist(p.x, p.z, P.x, P.z) > 80) return;
    if (attackLive && d == attackD) return;
    if (!story::open(story::U_TURF)) return;
    warKills[d]++;
    if (warKills[d] == 5) showPopup("THEY'RE NOT HAPPY. KEEP THIS UP AND IT'S WAR");
    if (warKills[d] >= 8) { warD = d; warGang = p.gang; wave = 0; warX = P.x; warZ = P.z; waveT = 3; }
}
int turfGang(float x, float z) { int d = world::districtAt(x, z); int g = d >= 0 && d < MAXD ? own[d] : 0; return g >= 0 && g < NGANGS ? g : rand() % NGANGS; }
int angry() { int n = 0; for (int g = 0; g < NGANGS; g++) n += heat[g] > 0.5f; return n; }
void calm() { for (float &h : heat) h = std::min(h, 0.35f); }
void provoke(int g) { if (pit::on()) return; if (g >= 0 && g < NGANGS) heat[g] = std::max(heat[g], 0.9f); }
bool hostile(int g, float x, float z) {
    if (g < 0 || g >= NGANGS) return false;
    if (g == warGang || (attackLive && g == attackGang)) return true;
    if (g == 1 && story::saints()) return false;   // they came to his gig. So did you
    int d = world::districtAt(x, z);
    return heat[g] > 0.5f && d >= 0 && d < MAXD && own[d] == g;
}
bool hostileNear(float x, float z, float r, float &hx, float &hz) {
    float bd = r * r; bool f = false;
    for (auto &p : peds::list) {
        if (p.gang < 0 || p.gang >= NGANGS || p.state == PED_DEAD || p.state == PED_DOWN || !p.alert) continue;
        float d2 = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z);
        if (d2 < bd) { bd = d2; hx = p.x; hz = p.z; f = true; }
    }
    return f;
}
float priceMod(int d, bool youSell) {
    if (d < 0 || d >= MAXD) return 1;
    if (own[d] == CREW_TURF) return youSell ? 1.2f : 0.9f;
    if (heat[own[d]] > 0.5f) return youSell ? 1.1f : 1.f;   // risky corners pay a premium
    return 1;
}
void onDeal(int d, int value) {
    if (d < 0 || d >= MAXD || value <= 0 || own[d] == CREW_TURF) return;
    int g = own[d];
    heat[g] = std::min(1.f, heat[g] + 0.1f + value / 25000.f);
    if (rnd() < 0.12f + value / 60000.f) {   // they saw you working their corner
        for (int k = 0; k < 3; k++) {
            float a = rnd() * 2 * PI, x, z;
            if (!world::nearestCell(P.x + cosf(a) * 28, P.z + sinf(a) * 28, world::C_WALK, 20, x, z)) continue;
            Ped &q = peds::spawnGang(x, z, g, k == 0 ? weapons::W_SMG : k == 2 ? weapons::W_BAT : weapons::W_PISTOL); q.alert = true;
        }
        char b[64]; snprintf(b, sizeof b, "%s: THIS IS OUR CORNER!", NAMES[g]); showPopup(b);
    }
}

// ---------------------------------------------------------------- interaction state
static int holdHide = -1, holdItem = -1; static float holdT = 0, drillProg = 0, drillAng = -100;
bool drilling() { return holdHide >= 0 && drillAng > -99; }
static int nearItem(int &hi) {
    for (int i = 0; i < (int)hides.size(); i++) {
        Hideout &h = hides[i]; if (!ready(h) || P.car >= 0 || !story::open(story::U_DEN)) continue;
        if (!inRoom(h, P.x, P.z, 0.5f)) continue;
        for (int k = 0; k < (int)h.items.size(); k++) {
            Item &it = h.items[k]; if (it.taken) continue;
            V3 p = h.L.at(it.lx, it.lz);
            if (dist(P.x, P.z, p.x, p.z) < 1.7f) { hi = i; return k; }
        }
    }
    return -1;
}
static void cleared(Hideout &h);
// into your bags, or a partner's. False (and nothing's moved) if there's no room for any of it
static bool bagItem(Hideout &h, Item &it, std::vector<Bag> &bags, char *b, size_t n) {
    if (it.kind == 0) {
        int cash = (1800 + rand() % 2500 + opsCleared * 300) * (h.boosted ? 2 : 1);
        if (bags.empty()) bags.push_back(Bag());
        bags[0].cash += cash;
        it.taken = true; snprintf(b, n, "SAFE: +$%d (DIRTY) IN YOUR BAG", cash);
    } else if (it.kind == 1) {
        int g = SELLS[h.gang], got = 0;
        while (it.left > 0 && econ::addTo(bags, g)) { it.left--; got++; }
        if (it.left <= 0) it.taken = true;
        if (got == 0) { snprintf(b, n, "BAGS FULL - HAND ONE OFF OR STASH IT"); return false; }
        snprintf(b, n, it.taken ? "BAGGED %d %s" : "BAGGED %d %s - BAGS FULL", got, econ::GOODS[g].name);
    } else {
        int got = 0; for (int k = 0; k < 2; k++) got += econ::addTo(bags, 5);
        weapons::inv.ammo[weapons::W_SMG] += 120; weapons::inv.ammo[weapons::W_SHOTGUN] += 16;
        if (got || true) it.taken = true;
        snprintf(b, n, got ? "KEY VALUABLE: GOLD WATCHES + THEIR GUNS" : "TOOK THEIR GUNS - NO ROOM FOR THE WATCHES");
    }
    return true;
}
static void takeItem(Hideout &h, Item &it) { char b[72]; bagItem(h, it, econ::mine(), b, sizeof b); showPopup(b); cleared(h); }
static void cleared(Hideout &h) {
    char b[72];
    bool all = true; for (auto &q : h.items) if (!q.taken) all = false;
    if (all) {
        opsCleared++; h.readyAt = gameMin() + 3 * 1440;
        snprintf(b, sizeof b, "OPERATION CLEARED: %s", h.name); showPopup(b); playerEmote(EM_CHEER);
        heat[h.gang] = 1;
    }
}

// GRAB LOOT in a hideout: she does the crates and the table. The safe needs the code, or somebody with patience
static Hideout *youreIn() { if (P.car < 0 && story::open(story::U_DEN)) for (auto &h : hides) if (ready(h) && inRoom(h, P.x, P.z, 1.5f)) return &h; return 0; }
bool crewLootSpot(float x, float z, float &lx, float &lz, int &kind, int &idx, int taken) {
    Hideout *h = youreIn(); if (!h) return false; float bd = 1e9f; bool any = false;
    for (int k = 0; k < (int)h->items.size(); k++) { const Item &it = h->items[k]; if (it.taken || (it.kind == 0 && !h->codeKnown) || (holdItem == k && holdHide == (int)(h - &hides[0]))) continue; const V3 p = h->L.at(it.lx, it.lz); const float d = dist(x, z, p.x, p.z) + ((int)(h - &hides[0]) * 64 + k == taken ? 200 : 0); if (d < bd) { bd = d; lx = p.x; lz = p.z; kind = 10 + it.kind; idx = (int)(h - &hides[0]) * 64 + k; any = true; } }
    return any;
}
bool crewTake(int, int idx, std::vector<Bag> &bags, char *what, int n) {
    const int hi = idx / 64, k = idx % 64; if (hi < 0 || hi >= (int)hides.size() || k >= (int)hides[hi].items.size() || hides[hi].items[k].taken) return false;
    if (!bagItem(hides[hi], hides[hi].items[k], bags, what, n)) return false; cleared(hides[hi]); return true;
}
bool den(float x, float z, float r, V3 &p) { if (!story::open(story::U_DEN)) return false; bool any = false; for (auto &h : hides) if (!h.found && ready(h)) { const float d = act::dist(h.L.x, h.L.z, x, z); if (d < r) { r = d; p = {h.L.x, h.L.floorY + 2.6f, h.L.z}; any = true; } } return any; }
bool safeAt(V3 &p) { Hideout *h = youreIn(); if (h) for (auto &it : h->items) if (!it.taken && it.kind == 0) { p = h->L.at(it.lx, it.lz, 2.0f); return true; } return false; }
bool safeLeft() { Hideout *h = youreIn(); if (h) for (auto &it : h->items) if (!it.taken && it.kind == 0) return true; return false; }

// ---------------------------------------------------------------- update
void init() {
    for (int d = 0; d < MAXD; d++) own[d] = (uint8_t)econ::gangOf(d, 0);
    placeHideouts();
}
static float spawnT = 0;
static void ambient(float dt) {
    if ((spawnT -= dt) > 0) return;
    spawnT = 1.2f;
    int d = districtHere(); if (d < 0 || d >= MAXD) return;
    int g = own[d];
    int have = 0; for (auto &p : peds::list) if (p.gang == g && p.post == -1 && p.state != PED_DEAD && dist(p.x, p.z, P.x, P.z) < 130) have++;
    int want = g == CREW_TURF ? 3 : 5;
    if (have >= want) return;
    // a crew of 2-3 on a corner, out of sight
    for (int t = 0; t < 6; t++) {
        float a = rnd() * 2 * PI, r = 60 + rnd() * 45, x, z;
        if (!world::nearestCell(P.x + cosf(a) * r, P.z + sinf(a) * r, world::C_WALK, 20, x, z)) continue;
        if (world::districtAt(x, z) != d || dist(x, z, P.x, P.z) < 50) continue;
        int n = 2 + rand() % 2;
        for (int k = 0; k < n; k++) {
            int w = g == CREW_TURF ? weapons::W_PISTOL : rand() % 7 == 0 ? weapons::W_FISTS : rand() % 4 == 0 ? weapons::W_BAT : rand() % 7 == 0 ? weapons::W_SMG : weapons::W_PISTOL;
            Ped &q = peds::spawnGang(x + (k - 1) * 1.3f, z + ((k & 1) ? 1.f : -0.6f), g, w);
            q.h = atan2f(-(float)(k - 1), 1.f);
        }
        if (g != CREW_TURF && rand() % 5 < 2) peds::spawnThrower(x, z, g, 16);
        break;
    }
}
bool update(float dt, const Input &in) {
    bool used = false;
    for (int g = 0; g < NGANGS; g++) heat[g] = std::max(0.f, heat[g] - dt * 0.004f);   // ~4 minutes to cool off
    ambient(dt);
    int dHere = districtHere();
    // turf cut, once a day
    if (lastPayDay < 0) lastPayDay = day;
    if (day != lastPayDay) {
        int n = 0; for (int d = 0; d < ndist(); d++) n += own[d] == CREW_TURF;
        if (n) { int c = n * 250; wallet::earn(c); char b[64]; snprintf(b, sizeof b, "TURF CUT FROM %d DISTRICT%s: +$%d", n, n > 1 ? "S" : "", c); showPopup(b); }
        lastPayDay = day;
        // a rival moves on one of your districts
        std::vector<int> mine; for (int d = 0; d < ndist(); d++) if (own[d] == CREW_TURF) mine.push_back(d);
        if (!mine.empty() && attackD < 0 && rand() % 3 != 0) {
            attackD = mine[rand() % mine.size()]; attackGang = econ::gangOf(attackD, 0); attackDeadline = gameMin() + 6 * 60; attackLive = false;
            char b[80]; snprintf(b, sizeof b, "%s ARE MOVING ON %s - DEFEND IT", NAMES[attackGang], world::districtName(attackD)); showPopup(b);
        }
    }
    // defending your turf
    if (attackD >= 0) {
        if (!attackLive && dHere == attackD) {
            attackLive = true;
            for (int k = 0; k < 7; k++) {
                float a = rnd() * 2 * PI, x, z;
                if (!world::nearestCell(P.x + cosf(a) * 40, P.z + sinf(a) * 40, world::C_WALK, 30, x, z)) continue;
                Ped &q = peds::spawnGang(x, z, attackGang, k % 3 == 0 ? weapons::W_SMG : k % 3 == 1 ? weapons::W_BAT : weapons::W_PISTOL); q.post = -3; q.alert = true;
            }
            if (peds::spawnThrower(P.x, P.z, attackGang, 26)) { peds::list.back().post = -3; peds::list.back().alert = true; }
            showPopup("THEY'RE HERE - DROP THEM ALL");
        }
        if (attackLive) {
            int left = 0; for (auto &p : peds::list) if (p.post == -3 && p.state != PED_DEAD) left++;
            if (left == 0) { showPopup("TURF DEFENDED! +$600"); wallet::earn(600); attackD = -1; attackLive = false; }
            else if (dist(P.x, P.z, world::DISTRICTS[attackD].sx, world::DISTRICTS[attackD].sz) > 900 || P.health <= 0) {
                own[attackD] = (uint8_t)attackGang; char b[72]; snprintf(b, sizeof b, "YOU LOST %s", world::districtName(attackD)); showPopup(b);
                for (auto &p : peds::list) if (p.post == -3) p.post = -1;
                attackD = -1; attackLive = false;
            }
        } else if (gameMin() > attackDeadline) {
            own[attackD] = (uint8_t)attackGang; char b[72]; snprintf(b, sizeof b, "NOBODY SHOWED - %s TOOK %s", NAMES[attackGang], world::districtName(attackD)); showPopup(b);
            attackD = -1;
        }
    }
    // turf war waves
    if (warD >= 0) {
        if (P.health <= 0 || dist(P.x, P.z, warX, warZ) > 260) endWar(false);
        else if (waveT > 0) { if ((waveT -= dt) <= 0) spawnWave(); }
        else if (waveLeft() == 0) { wave++; if (wave >= 3) endWar(true); else waveT = 4; }
    }
    // hideouts: discover, staff, alarm, noise
    for (int i = 0; i < (int)hides.size(); i++) {
        Hideout &h = hides[i];
        float d = dist(P.x, P.z, h.L.x, h.L.z);
        if (!h.found && d < 90) { h.found = true; char b[72]; snprintf(b, sizeof b, "ROBBERY OPPORTUNITY: %s", h.name); showPopup(b); }
        if (!ready(h) || !story::open(story::U_DEN)) continue;
        { bool all = true; for (auto &q : h.items) if (!q.taken) all = false; if (all) restock(h); }   // cooldown over: back in business
        if (!h.spawned && d < 95 && d > 25) spawnGuards(i);
        if (h.spawned && d > 160) { h.spawned = false; h.alerted = false; }   // they go back to normal when you leave
        if (!h.spawned) continue;
        // seen inside, or any guard alerted: everyone is
        bool any = false;
        for (auto &p : peds::list) if (p.post == 100 + i && p.state != PED_DEAD) {
            if (!p.alert && P.car < 0 && dist(p.x, p.z, P.x, P.z) < 8 && inRoom(h, P.x, P.z, 1)) p.alert = true;
            any |= p.alert;
        }
        if (any && !h.alerted) { h.alerted = true; showPopup("THEY MADE YOU!"); }
        if (h.alerted) for (auto &p : peds::list) if (p.post == 100 + i) p.alert = true;
        // gang-on-gang noise: cops take their time, unless it drags on
        if (h.alerted && d < 60) { h.noiseT += dt; if (h.noiseT > 45 && police::stars() == 0) { police::crime(1, 0.3f, h.L.x, h.L.z, false); showPopup("THE NEIGHBORS CALLED IT IN"); h.noiseT = -60; } }
    }
    // looting: hold triangle (safe without the code: spin the right stick to drill it)
    int hi = -1, k = nearItem(hi);
    if (k >= 0) {
        Hideout &h = hides[hi]; Item &it = h.items[k];
        bool drill = it.kind == 0 && !h.codeKnown;
        if (drill) {
            float m = sqrtf(in.rx * in.rx + in.ry * in.ry);
            if (m > 0.6f) { float a = atan2f(in.ry, in.rx); if (drillAng > -99) drillProg += std::min(fabsf(wrapAngle(a - drillAng)), 1.2f); drillAng = a; holdHide = hi; holdItem = k; P.speed = 0; }
            else drillAng = -100;
            if (drillProg >= 2 * PI * 6) { drillProg = 0; takeItem(h, it); holdHide = -1; }
        } else if (in.held & B_TRIANGLE) {
            used = true;
            if (holdHide != hi || holdItem != k) { holdHide = hi; holdItem = k; holdT = 0; }
            holdT += dt; P.speed = 0;
            if (holdT > (it.kind == 0 ? 1.2f : 1.0f)) { takeItem(h, it); holdT = 0; holdHide = -1; }
        } else { holdT = 0; }
        if (in.pressed & B_TRIANGLE) used = true;
    } else { holdT = 0; holdHide = -1; drillProg = 0; drillAng = -100; }
    return used;
}
const char *prompt() {
    static char b[64];
    int hi = -1, k = nearItem(hi);
    if (k >= 0) {
        Hideout &h = hides[hi]; Item &it = h.items[k];
        if (it.kind == 0) return h.codeKnown ? "HOLD TRIANGLE: OPEN THE SAFE" : "SPIN THE RIGHT STICK: DRILL THE SAFE";
        if (it.kind == 1) { snprintf(b, sizeof b, "HOLD TRIANGLE: BAG THE %s (%d)", econ::GOODS[SELLS[h.gang]].name, it.left); return b; }
        return "HOLD TRIANGLE: TAKE THE KEY VALUABLE";
    }
    return 0;
}
void drawWorld(float t) {
    MeshBuilder &m = act::mesh();
    for (auto &h : hides) {
        if (!act::visible(h.L.x, h.L.z, 170) || !ready(h)) continue;
        for (auto &it : h.items) {
            if (it.taken) continue;
            V3 p = h.L.at(it.lx, it.lz);
            float y = h.L.floorY;
            if (it.kind == 0) { m.obox({p.x, y + 0.55f, p.z}, 0.45f, 0.55f, 0.45f, h.L.h, rgb(70, 72, 80)); m.obox({p.x, y + 0.6f, p.z}, 0.1f, 0.1f, 0.47f, h.L.h, rgb(220, 200, 90)); }
            else if (it.kind == 1) {
                RGB c = econ::GOODS[SELLS[h.gang]].col;
                m.obox({p.x, y + 0.4f, p.z}, 0.6f, 0.4f, 0.5f, h.L.h, rgb(130, 95, 55));
                if (it.left > 4) m.obox({p.x, y + 0.95f, p.z}, 0.45f, 0.15f, 0.35f, h.L.h + 0.3f, c);
            } else {
                float b = sinf(t * 3) * 0.05f;
                m.obox({p.x, y + 1.05f + b, p.z}, 0.25f, 0.06f, 0.18f, t, rgb(255, 215, 80));
                act::column(p.x, p.z, 0.3f, 2.5f, rgb(255, 215, 80), 90);
            }
        }
        if (h.found) {   // their colours over the door
            V3 dpos = h.L.at(0, 0.4f);
            act::ring(dpos.x, dpos.z, 1.6f, COLS[h.gang], 150);
        }
    }
}
void hud() {
    char b[80];
    if (warD >= 0) {
        const RGB gc = mix(COLS[warGang], rgb(255, 255, 255), 0.25f); snprintf(b, sizeof b, "WAVE %d OF 3", wave + 1); const hud::Card k = hud::task2D("TURF WAR", gc, b, 340, 34); if (waveT > 0) snprintf(b, sizeof b, "%s. GET READY", world::districtName(warD)); else snprintf(b, sizeof b, "%d LEFT", waveLeft()); text2D(k.x + 20, k.y + 10, b, 2.1f, rgb(255, 255, 255), 255, 0, false);
        for (int i = 0; i < 3; i++) { const float cx = k.x + k.w - 62 + i * 21, cy = k.y + 17; circle2D(cx, cy, 8.5f, hud::INK, 255, 14); circle2D(cx, cy, 6.5f, i < wave ? rgb(110, 214, 120) : i == wave ? gc : rgb(92, 76, 66), 255, 14); }
    } else if (attackD >= 0) {
        const float left = std::max(0.f, attackDeadline - gameMin()); const RGB gc = mix(COLS[attackGang], rgb(255, 255, 255), 0.25f); const hud::Card k = hud::task2D(attackLive ? "THEY'RE HERE" : "THEY'RE COMING", gc, NAMES[attackGang], 340, 32, 16, attackLive ? 0.f : 24.f); snprintf(b, sizeof b, "DEFEND %s", world::districtName(attackD)); text2D(k.x + 20, k.y + 9, b, 2.0f, rgb(255, 255, 255), 255, 0, false); if (!attackLive) hud::clock2D(k.x + k.w + 6, k.y + 6, 26, left, 180, gc);
    }
    if (holdHide >= 0 && holdItem >= 0 && holdHide < (int)hides.size()) {
        Hideout &h = hides[holdHide];
        bool drill = h.items[holdItem].kind == 0 && !h.codeKnown;
        float k = drill ? drillProg / (2 * PI * 6) : holdT / 1.1f;
        float w = 200, x = SCREEN_W / 2 - w / 2, y = SCREEN_H - 150;
        rect2D(x - 3, y - 3, w + 6, 20, rgb(14, 8, 24)); rect2D(x, y, w * clampf(k, 0, 1), 14, drill ? rgb(255, 170, 60) : rgb(120, 220, 120));
    }
    // whose turf: a small tag under the district banner when it changes hands
    const int d = districtHere(); static int was = -2; static float t = 0, in_ = 0; const bool cross = d >= 0 && d < MAXD && own[d] < NGANGS && heat[own[d]] > 0.5f; if (d != was) { was = d; t = 5; }
    const bool up = d >= 0 && d < MAXD && P.car < 0 && !story::upHigh() && !bannerUp() && (t > 0 || cross); if (!bannerUp() && t > 0) t -= FRAME; in_ = clampf(in_ + (up ? 7 : -7) * FRAME, 0, 1);   // when you walk into it, and for as long as they're looking for you
    if (in_ > 0.01f && d >= 0 && d < MAXD) {
        snprintf(b, sizeof b, cross ? "%s TURF. THEY KNOW YOU" : "%s TURF", own[d] == CREW_TURF ? "YOUR" : NAMES[own[d]]); const float w = textWidth(b, 1.6f) + 26, x = SCREEN_W - w * hud::easeOut(in_), y = 288; hud::slant2D(x - 3, y - 3, w + 20, 30, 7, hud::INK, 255); hud::slant2D(x, y, w + 14, 24, 6, rgb(43, 35, 31), 255); hud::slant2D(x, y, 8, 24, 6, COLS[own[d]], 255); text2D(x + 16, y + 6, b, 1.6f, cross ? rgb(255, 120, 100) : rgb(236, 226, 206), 255, 0, false);
    }
}
void blips(BlipFn f) {
    if (story::open(story::U_DEN)) for (auto &h : hides) if (h.found) act::blipName = h.name, f(h.L.x, h.L.z, ready(h) ? mk(MK_TROUBLE) : mkOff(MK_TROUBLE), mi(MI_SKULL));
    if (attackD >= 0) act::blipName = "TURF UNDER ATTACK", f(world::DISTRICTS[attackD].sx, world::DISTRICTS[attackD].sz, mk(MK_TROUBLE), mi(MI_ALERT));
}
void mapInfo(int d, RGB &c, const char *&n) { c = COLS[owner(d)]; n = NAMES[owner(d)]; }
const char *hideoutName(int i) { return hides[i].name; }
int hideoutGang(int i) { return hides[i].gang; }
int product(int g) { return SELLS[g % NGANGS]; }
void hideoutRoad(int i, float &x, float &z) { const rob::Layout &L = hides[i].L; x = L.x + sinf(L.h) * 10.5f; z = L.z + cosf(L.h) * 10.5f; }
// the van you followed dropped a fresh load: back in business now, crates fuller, safe twice as fat
void shipment(int i) {
    Hideout &h = hides[i];
    if (!ready(h)) { restock(h); h.readyAt = 0; }
    h.boosted = true; h.found = true;
    for (auto &it : h.items) if (it.kind == 1 && !it.taken) it.left *= 2;
}
void finish() { for (int d = 0; d < ndist(); d++) own[d] = CREW_TURF; for (auto &h : hides) h.found = true; }   // test harness
void stats(char out[][48], int &n) {
    int mine = 0; for (int d = 0; d < ndist(); d++) mine += own[d] == CREW_TURF;
    snprintf(out[n++], 48, "TURF: %d/%d DISTRICTS", mine, ndist());
    int f = 0; for (auto &h : hides) f += h.found;
    snprintf(out[n++], 48, "HIDEOUTS FOUND %d/%d  CLEARED %d", f, (int)hides.size(), opsCleared);
}
void save(ByteW &w) {
    w.put((int)MAXD); for (int d = 0; d < MAXD; d++) w.put(own[d]);
    for (int g = 0; g < NGANGS; g++) w.put(heat[g]);
    w.put(turfTaken); w.put(opsCleared);
    w.put((int)hides.size()); for (auto &h : hides) { w.put((uint8_t)h.found); w.put(h.readyAt); }
}
void load(ByteR &r) {
    int n = r.get<int>(); if (!r.ok || n != MAXD) return;
    for (int d = 0; d < MAXD; d++) { uint8_t v = r.get<uint8_t>(); if (r.ok && v <= CREW_TURF) own[d] = v; }
    for (int g = 0; g < NGANGS; g++) { float v = r.get<float>(); if (r.ok) heat[g] = v; }
    int a = r.get<int>(), b = r.get<int>(); if (r.ok) { turfTaken = a; opsCleared = b; }
    int nh = r.get<int>();
    for (int i = 0; i < nh && r.ok; i++) { uint8_t f = r.get<uint8_t>(); float ra = r.get<float>(); if (r.ok && i < (int)hides.size()) { hides[i].found = f; hides[i].readyAt = ra; if (ra > gameMin()) for (auto &q : hides[i].items) q.taken = true; } }
}
bool debug(const char *s) {
    int i;
    if (!strcmp(s, "warhud")) { warD = districtHere(); warGang = 2; wave = 1; waveT = 0; return true; } if (!strcmp(s, "atthud")) { warD = -1; attackD = districtHere(); attackGang = 1; attackDeadline = gameMin() + 100; attackLive = false; return true; }
    if (sscanf(s, "goto hideout %d", &i) == 1) { if (i < (int)hides.size()) { V3 p = hides[i].L.at(0, 45); debugTeleport(p.x, p.z); } return true; }
    if (sscanf(s, "inhideout %d", &i) == 1) { if (i < (int)hides.size()) { V3 p = hides[i].L.at(0, -2); debugTeleport(p.x, p.z); } return true; }
    if (!strcmp(s, "clearguards")) { for (auto &p : peds::list) if (p.post >= 100) { p.state = PED_DEAD; p.hp = 0; } return true; }
    if (sscanf(s, "lootall %d", &i) == 1) { if (i < (int)hides.size()) { Hideout &h = hides[i]; h.codeKnown = true; for (auto &it : h.items) { if (!it.taken) takeItem(h, it); } } return true; }
    if (!strcmp(s, "turfwar")) { int d = districtHere(); if (d >= 0) { warD = d; warGang = own[d] == CREW_TURF ? 0 : own[d]; wave = 0; warX = P.x; warZ = P.z; waveT = 0.5f; } return true; }
    if (!strcmp(s, "killwave")) { for (auto &p : peds::list) if (p.post == -2 || p.post == -3) { p.state = PED_DEAD; p.hp = 0; } return true; }
    if (!strcmp(s, "provoke")) { int d = districtHere(); if (d >= 0 && own[d] < NGANGS) provoke(own[d]); return true; }
    if (!strcmp(s, "ganginfo")) {
        for (auto &h : hides) printf("HIDEOUT %s gang %d at %.0f %.0f\n", h.name, h.gang, h.L.x, h.L.z);
        int d = districtHere(); printf("TURF here %d owner %d\n", d, owner(d));
        int n = 0; for (auto &p : peds::list) if (p.gang >= 0) n++; printf("GANGPEDS %d\n", n);
        return true;
    }
    return false;
}
}
