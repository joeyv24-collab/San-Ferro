// Robberies, GTA 6-style, in CTW top-down: real store rooms with a clerk, customers and (in banks) guards
// and tellers. Hold the clerk at gunpoint to start; keep them covered or they stall, hit the silent alarm or
// pull a shotgun. Customers either hit the floor or run outside to call it in - knock the phone out of their
// hand. Nothing is "wanted" until it's reported; then gray stars and a police ETA. Masks and the store camera
// decide whether they know your face. Safes need the code (a note somewhere nearby) or a cracked dial.
// Banks: tellers' drawers, the manager's safe, and a vault that only opens while the armoured truck is
// delivering - step inside and the alarm goes, 30 seconds until the cavalry. Vault cash is marked: fences only.
#include "wham.h"
#include "game.h"
#include "mapicons.h"
#include "world.h"
#include "mart.h"
#include "citymap.h"
#include "audio.h"
#include "hud.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <algorithm>

namespace rob {
static const char *TYPE_NAME[NTYPES] = {"GAS STATION", "25/8", "PAWN SHOP", "JEWELERS", "BANK"};
static const RGB TYPE_COL[NTYPES] = {rgb(60, 200, 90), rgb(240, 120, 40), rgb(200, 160, 60), rgb(240, 200, 60), rgb(90, 140, 255)};
static const float ROOM_W[NTYPES] = {12, 14, 13, 14, 24}, ROOM_D[NTYPES] = {10, 11, 11, 12, 20};
static const int REG_MIN[NTYPES] = {90, 40, 300, 400, 0}, REG_MAX[NTYPES] = {240, 180, 500, 700, 0};   // corner shops: quick, easy and hardly worth it
static const int SAFE_MIN[NTYPES] = {180, 120, 400, 1500, 4000}, SAFE_MAX[NTYPES] = {420, 320, 800, 2500, 7000};
static const float REG_TIME[NTYPES] = {3.4f, 2.8f, 7, 7, 0};
static const int STARS[NTYPES] = {1, 1, 3, 3, 3};
static const float ETA[NTYPES] = {40, 40, 40, 35, 30};
static const float FIGHT_CHANCE[NTYPES] = {0.08f, 0.05f, 0.35f, 0.2f, 0};

// ---------------------------------------------------------------- stores
struct Store {
    Layout L;
    int district;
    float closedUntil = -1;
    int code[3]; bool codeKnown = false;
    float noteX, noteZ; bool noteInside;
    bool safeOpen = false, camAlive = true;
    bool caseSmashed[6] = {false};
    bool drawerTaken[3] = {false};
    bool trolleyTaken[3] = {false};
    int truckHour = 9;
    int hits = 0;                    // times you've robbed it: the clerk remembers
    int claimedSlot = -1, skipSlot = -1;   // delivery slot (day*24+hour) a real truck was sent for / that got called off
    bool backOpen = false, alarmOff = false, tapeGone = false; float armT = -1;   // the staff door, the alarm box, the camera's recorder; seconds left to find the box at night
    bool truckHere = false, tailed = false;   // the real truck is parked out front unloading
};
static std::vector<Store> stores;
int robbed = 0, cleanJobs = 0;
bool maskOwned = false, maskOn = false;
// type per district: banks downtown and in the money districts, jewellers where the money shops
static const int PLAN[][2] = {
    {0, GAS}, {1, MART}, {1, PAWN}, {2, GAS}, {2, MART}, {3, MART}, {4, BANK}, {4, GAS}, {5, MART}, {5, PAWN},
    {6, GAS}, {7, MART}, {8, PAWN}, {8, GAS}, {9, BANK}, {9, JEWEL}, {9, MART}, {10, PAWN}, {10, MART}, {10, JEWEL},
    {11, BANK}, {11, JEWEL}, {11, GAS}, {12, PAWN}, {13, MART}, {13, GAS}, {14, MART}, {15, GAS}, {15, PAWN}, {16, MART}, {16, GAS}};   // and a 25/8 for every district that's still without one: those go on the end, so everything here keeps its spot
// fences: marked bills and nothing-asked
struct Fence { float x, z, h; };
static std::vector<Fence> fences;

int layoutCount() { return (int)stores.size(); }
const Layout &layout(int i) { return stores[i].L; }
int count() { return (int)stores.size(); }
static float now() { return day * 1440.f + minutes; }
static float rndf() { return (rand() & 1023) / 1023.f; }
static float rnd(uint32_t &s) { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; }
static float dist(float ax, float az, float bx, float bz) { return sqrtf((ax - bx) * (ax - bx) + (az - bz) * (az - bz)); }

// world-space rectangle of a store room (+ the strip of sidewalk in front of its door)
static void roomRect(const Layout &L, float &x0, float &z0, float &x1, float &z1, float front = 0) {
    V3 a = L.at(-L.w / 2, -L.d), b = L.at(L.w / 2, front);
    x0 = std::min(a.x, b.x); x1 = std::max(a.x, b.x); z0 = std::min(a.z, b.z); z1 = std::max(a.z, b.z);
}
static const float ALLEY = 3.4f;
static bool nightShut(const Store &s) { return (s.L.type == PAWN || s.L.type == JEWEL) && (minutes >= 21 * 60 || minutes < 7 * 60); }   // the ones with anything worth having go home at nine
static V3 panelAt(const Layout &L) { return L.type == JEWEL ? L.at(4.3f, -L.d + 2.0f) : L.at(L.type == PAWN ? -3.75f : 3.9f, -L.d + 0.95f); }   // where you stand to reach the box: nobody out front can see you do it
static float deskX(const Layout &L) { return L.type == PAWN ? -4.85f : L.type == JEWEL ? 5.9f : 4.15f; }
static V3 deskAt(const Layout &L) { return L.at(deskX(L), -L.d + 1.7f); }
// The rectangles nobody may build on, worked out once and filed by neighbourhood: the city asks tens of thousands of times while it goes up
struct Keep { float x0, z0, x1, z1; }; static std::vector<Keep> keeps; static size_t keepsFor = ~(size_t)0; static const int KG = 48; static uint8_t keepGrid[KG * KG]; static const float KC = world::SIZE / (float)KG;
static void keepOut() {
    keepsFor = stores.size(); keeps.clear(); memset(keepGrid, 0, sizeof keepGrid); auto add = [&](V3 a, V3 b, float pad) { const Keep k = {std::min(a.x, b.x) - pad, std::min(a.z, b.z) - pad, std::max(a.x, b.x) + pad, std::max(a.z, b.z) + pad}; keeps.push_back(k); for (int j = std::max(0, (int)(k.z0 / KC)); j <= std::min(KG - 1, (int)(k.z1 / KC)); j++) for (int i = std::max(0, (int)(k.x0 / KC)); i <= std::min(KG - 1, (int)(k.x1 / KC)); i++) keepGrid[j * KG + i] = 1; };
    for (auto &s : stores) {
        const Layout &L = s.L; if (L.back) { const float hw = L.w / 2, o = L.side * (hw + ALLEY); V3 a = L.at(L.side * hw, 0), b = L.at(o, -L.d - ALLEY), c = L.at(L.bx - L.side * 1.6f, -L.d); add(a, b, 0); add(c, b, 0); }   // the way round the back stays open
        add(L.at(-L.w / 2, -L.d), L.at(L.w / 2, 0), 1); add(L.at(-2.5f, 0), L.at(2.5f, 7), 0);   // the shop, and the pavement in front of its door
    }
}
bool blocksLot(float x0, float z0, float x1, float z1) {
    if (keepsFor != stores.size()) keepOut(); const int i0 = std::max(0, (int)(x0 / KC)), i1 = std::min(KG - 1, (int)(x1 / KC)), j0 = std::max(0, (int)(z0 / KC)), j1 = std::min(KG - 1, (int)(z1 / KC)); bool any = false; for (int j = j0; j <= j1 && !any; j++) for (int i = i0; i <= i1; i++) if (keepGrid[j * KG + i]) { any = true; break; }
    if (any) for (auto &k : keeps) if (x1 > k.x0 && x0 < k.x1 && z1 > k.z0 && z0 < k.z1) return true;
    return false;
}

void init() {
    stores.clear(); fences.clear(); keepsFor = ~(size_t)0;
    uint32_t seed = 0x5F3759DFu;
    int slot[64] = {0};
    float gx = 0, gz = 0;   // d < 0: anywhere round here, whoever's turf it is
    auto place = [&](int d, int type, int most, float steep) {
        const bool any = d < 0; const world::District &D = world::DISTRICTS[any ? 0 : d];
        for (int tries = 0; tries < most; tries++) {
            float a = rnd(seed) * 2 * PI, r = any ? rnd(seed) * (40 + tries * 0.7f) : 50 + rnd(seed) * (tries < 80 ? 260 : 420) + slot[d] * 30;
            float wx, wz;
            if (!world::nearestCell((any ? gx : D.sx) + cosf(a) * r, (any ? gz : D.sz) + sinf(a) * r, world::C_WALK, 60, wx, wz)) continue;
            if (any) { d = world::districtAt(wx, wz); if (d < 0 || d >= world::NTURF) continue; } else if (world::districtAt(wx, wz) != d) continue;
            // facing: road on one side of this sidewalk cell, lot on the other
            float h = -1;
            for (int k = 0; k < 4; k++) {
                float hh = k * PI / 2, dx = sinf(hh), dz = cosf(hh);
                if (world::cellAt(wx + dx * 8, wz + dz * 8) == world::C_ROAD && world::cellAt(wx - dx * 8, wz - dz * 8) == world::C_LOT) { h = hh; break; }
            }
            if (h < 0) continue;
            Layout L; L.type = type; L.h = h; L.w = ROOM_W[type]; L.d = ROOM_D[type];
            L.x = wx - sinf(h) * 4; L.z = wz - cosf(h) * 4;          // door on the sidewalk/lot line
            L.x = roundf(L.x * 2) / 2; L.z = roundf(L.z * 2) / 2;
            // the whole room must sit on lot cells, on fairly flat ground
            bool ok = true; float gmin = 1e9f, gmax = -1e9f;
            for (float lz = -L.d + 0.5f; lz <= -0.5f && ok; lz += 2) for (float lx = -L.w / 2 + 0.5f; lx <= L.w / 2 - 0.5f; lx += 2) {
                L.floorY = 0; V3 p = L.at(lx, lz);
                if (world::cellAt(p.x, p.z) != world::C_LOT || (any && city::reserved(p.x, p.z))) { ok = false; break; }
            }
            for (float lz = -L.d + 0.5f; lz <= -0.5f && ok; lz += 2) for (float lx = -L.w / 2 + 0.5f; lx <= L.w / 2 - 0.5f; lx += 2) { const V3 p = L.at(lx, lz); const float y = world::height(p.x, p.z); gmin = std::min(gmin, y); gmax = std::max(gmax, y); }   // (looking up how high it is costs more: only once it fits)
            if (!ok || gmax - gmin > steep) continue;
            L.floorY = gmax + 0.02f;
            float x0, z0, x1, z1; roomRect(L, x0, z0, x1, z1, 8);
            bool clash = false;
            for (auto &s : stores) { float a0, b0, a1, b1; roomRect(s.L, a0, b0, a1, b1, 8); if (x1 > a0 - 20 && x0 < a1 + 20 && z1 > b0 - 20 && z0 < b1 + 20) clash = true; }
            for (auto &hs : prop::houses) if (hs.x > x0 - 8 && hs.x < x1 + 8 && hs.z > z0 - 8 && hs.z < z1 + 8) clash = true;
            for (auto &dl : econ::dealers) if (dl.x > x0 - 6 && dl.x < x1 + 6 && dl.z > z0 - 6 && dl.z < z1 + 6) clash = true;
            if (clash) continue;
            Store s; s.L = L; s.district = d;
            for (int k = 0; k < 3; k++) s.code[k] = (int)(rnd(seed) * 40);
            // the safe code: on the office desk, or dropped somewhere outside (alley, back lot)
            s.noteInside = rnd(seed) < 0.5f;
            if (s.noteInside) {   // on the office desk
                float hw = L.w / 2, dx = type == BANK ? -7.9f : type == PAWN ? (-hw - 0.6f) / 2 : type == JEWEL ? (3.4f + hw) / 2 : (0.9f + hw) / 2;
                V3 n = L.at(dx - 0.3f, -L.d + 1.0f); s.noteX = n.x; s.noteZ = n.z;
            }
            else {
                float nx = wx, nz = wz;
                for (int t2 = 0; t2 < 10; t2++) {
                    float aa = rnd(seed) * 2 * PI, rr = 14 + rnd(seed) * 18, cx, cz;
                    if (world::nearestCell(wx + cosf(aa) * rr, wz + sinf(aa) * rr, world::C_WALK, 12, cx, cz)) { nx = cx + (rnd(seed) - 0.5f) * 4; nz = cz + (rnd(seed) - 0.5f) * 4; break; }
                }
                s.noteX = nx; s.noteZ = nz;
            }
            s.truckHour = 9 + (int)(rnd(seed) * 3);
            stores.push_back(s); slot[d]++;
            return true;
        }
        return false;
    };
    std::vector<int> missed; for (int i = 0; i < (int)(sizeof PLAN / sizeof *PLAN); i++) if (PLAN[i][0] < world::NTURF && !place(PLAN[i][0], PLAN[i][1], 80, 0.6f)) missed.push_back(i);
    for (int i : missed) place(PLAN[i][0], PLAN[i][1], 600, 0.6f);   // a second look, further out
    for (int d = 0; d < world::NTURF; d++) {
        bool any = false; for (auto &s : stores) any = any || (s.district == d && s.L.type == MART);
        if (!any && !place(d, MART, 500, 0.6f)) place(d, MART, 900, 1.1f);   // the hills make you look harder
    }
    // the map thins out towards the south and the sea: find the street corner that's furthest from anything and put something there, till nowhere's more than a few blocks out
    static const int FILL[] = {GAS, MART, PAWN, GAS, MART, GAS, MART, PAWN};
    struct Corner { float x, z, d; }; std::vector<Corner> cs; auto near_ = [&](float x, float z) { for (auto &c : cs) c.d = std::min(c.d, (x - c.x) * (x - c.x) + (z - c.z) * (z - c.z)); };   // each corner remembers how far it's got: only the new shop's measured
    for (float z = 96; z < world::SIZE; z += 64) for (float x = 96; x < world::SIZE; x += 64) {
        const uint8_t c = world::cellAt(x, z); if (c != world::C_LOT && c != world::C_WALK && c != world::C_ROAD) continue; const int dd = world::districtAt(x, z); if (dd >= 0 && dd < world::NTURF) cs.push_back({x, z, 1e18f});
    }
    for (auto &s : stores) near_(s.L.x, s.L.z);
    for (int n = 0; n < 14 && !cs.empty(); n++) {
        const Corner *b = &cs[0]; for (auto &c : cs) if (c.d > b->d) b = &c; if (b->d < 430.f * 430.f) break; gx = b->x; gz = b->z;
        if (place(-1, FILL[n % 8], 260, 0.9f)) near_(stores.back().L.x, stores.back().L.z); else near_(gx, gz);
    }
    for (size_t i = 0; i < stores.size(); i++) {   // which of them have a back door? wherever there's room to walk round
        Layout &L = stores[i].L; if (L.type == GAS || L.type == BANK) continue; float hw = L.w / 2; L.bx = L.type == PAWN ? -1.85f : L.type == JEWEL ? 4.65f : 2.15f;
        for (int t = 0; t < 2 && !L.back; t++) {
            int sd = (t ? -1 : 1) * (i % 3 == 0 ? -1 : 1); bool ok = true;
            auto test = [&](float lx, float lz) { V3 p = L.at(lx, lz); uint8_t c = world::cellAt(p.x, p.z); if ((c != world::C_LOT && c != world::C_WALK && c != world::C_PLAZA) || fabsf(world::height(p.x, p.z) - L.floorY) > 1.5f || city::reserved(p.x, p.z)) ok = false; };
            for (float lz = 0; lz > -L.d - ALLEY && ok; lz -= 1.5f) { test(sd * (hw + 0.4f), lz); test(sd * (hw + ALLEY - 0.4f), lz); }
            for (float lx = std::min(L.bx - 1, sd * (hw + ALLEY - 0.4f)); lx <= std::max(L.bx + 1, sd * (hw + ALLEY - 0.4f)) && ok; lx += 1.5f) { test(lx, -L.d - 0.4f); test(lx, -L.d - ALLEY + 0.4f); }
            if (ok) { L.back = true; L.side = sd; keepsFor = ~(size_t)0; }
        }
        if (L.back && stores[i].noteInside) { V3 n = L.at(deskX(L) - 0.3f, -L.d + 2.45f); stores[i].noteX = n.x; stores[i].noteZ = n.z; }
    }
    // two fences: back of Pier Row and the Mission
    static const float FS[][2] = {{3000, 760}, {2560, 2350}};
    for (auto &f : FS) { float a = f[0], b = f[1], x, z; city::remap(a, b); if (world::nearestCell(a, b, world::C_WALK, 240, x, z)) fences.push_back({x, z, 0}); }
}

// ---------------------------------------------------------------- people inside
enum { R_CLERK, R_CUSTOMER, R_GUARD, R_TELLER };
enum { N_IDLE, N_HANDSUP, N_DOWN, N_FLEE, N_CALL, N_KO, N_DEAD, N_FIGHT, N_HOSTAGE, N_GONE };
struct Npc {
    int role, state = N_IDLE; float x, z, h, t = 0, hp = 60, fireT = 0, noticeT = 0, callT = 0, walkT = 0;
    float homeX, homeZ; uint32_t look; int drawer = -1;
    float susp = 0, lookT = 0, lookH = 0, nextLook = 2, baseH = 0, chkT = 0, cx = 0, cz = 0; bool phone = false;   // unrobbed, they've got a life: they look about, hear things, go and check
};
static std::vector<Npc> npcs;
static int act = -1;                     // store whose people are spawned
// robbery state for the active store
static bool robbing = false;
static float regProg = 0, regCash = 0; static int regState = 0;   // 0 filling, 1 bag on the counter, 2 taken, 3 smashable (clerk down)
static const char *shoutTxt = ""; static float stallT = 0, sayT = 0, shoutT = 0, shoutCool = 0, warnT = 0;
static int report = 0;                   // 0 nobody knows, 1 cops on the way, 2 they're here
static float etaT = 0; static int reportStars = 2; static float etaFull(float e) { static float f = 1, l = 0; if (e > l + 0.5f) f = std::max(1.f, e); l = e; return f; }   // how long it was to start with
static bool sawFace = false, camSaw = false, maskedRobbery = false, incognitoUsed = false;
static int hostage = -1;
static bool triUsed = false, locked = false;
static float holdT = 0; static int holdWhat = -1, holdIdx = -1;   // hold-triangle actions
// safe cracking
// the quiet way in
static const char *promptTxt = 0;
static bool picking = false, quietJob = false; static float haul = 0, seenPick = 0; static int chokeI = -1; static float chokeT = 0;
static bool cracking = false; static int crackStep = 0; static float dial = 0, crackHold = 0, lastAng = 0; static bool angValid = false, crackTouch = false;
static float vaultAlarmT = -1;
static bool corner(int t) { return t == GAS || t == MART; }   // small shops: nobody's paid enough to argue
static float shrugT = 0;                                       // the clerk's got something to say about it
static const char *shrug() {
    static const char *L[] = {"\"TAKE IT. IT ISN'T MY MONEY.\"", "\"YOU WANT A BAG FOR THAT?\"", "\"TAKE THE PENNIES TOO. PLEASE.\"", "\"DO YOU HAVE A REWARDS CARD?\"", "\"THAT'S THE WHOLE TILL. PEOPLE USE PHONES NOW.\"", "\"YOU'RE MY SECOND ONE TODAY.\"",
        "\"I GET OFF IN TEN MINUTES. JUST GO.\"", "\"RECEIPT?\"", "\"THEY PAY ME ELEVEN DOLLARS AN HOUR.\"", "\"COOL MASK. AISLE THREE.\"", "\"SMILE. MY MOM WATCHES THE CAMERA.\""};
    static int last = -1; int k; do k = rand() % 11; while (k == last || (k == 9 && !maskOn) || (k == 10 && act >= 0 && !stores[act].camAlive)); last = k; return L[k];
}

static bool armed() { int w = weapons::inv.cur; return w != weapons::W_FISTS && weapons::inv.ammo[w] > 0; }
static bool inRoom(const Store &s, float x, float z, float pad = 0) {
    float x0, z0, x1, z1; roomRect(s.L, x0, z0, x1, z1, 0);
    return x > x0 - pad && x < x1 + pad && z > z0 - pad && z < z1 + pad;
}
static int slotOf(int hr) { return day * 24 + hr; }
bool vaultKey = false, lulled = false;   // Closing Costs: the manager's lent somebody his keys, and the guards are looking at her
static bool vaultOpenNow(const Store &s) {
    if (s.L.type != BANK) return false;
    if (s.truckHere || vaultKey) return true;
    int hr = (int)(minutes / 60);
    if (s.claimedSlot == slotOf(hr) || s.skipSlot == slotOf(hr)) return false;   // a real truck is on its way (or was stopped)
    // the armoured truck delivers every four hours from truckHour; the vault stays open for 50 minutes
    for (int k = 0; k < 4; k++) { int dh = s.truckHour + k * 4; if (hr == dh && fmodf(minutes, 60) < 50) return true; }
    return false;
}
static int nextDelivery(const Store &s) {
    int hr = (int)(minutes / 60);
    for (int k = 0; k < 6; k++) { int dh = s.truckHour + k * 4; if (dh > hr || (dh == hr && fmodf(minutes, 60) < 50)) return dh % 24; }
    return s.truckHour;
}
static void spawnPeople(int si) {
    npcs.clear(); act = si;
    Store &s = stores[si]; const Layout &L = s.L; picking = quietJob = false; haul = 0; chokeI = -1; chokeT = 0; s.armT = -1;
    if (s.closedUntil > 0 && now() >= s.closedUntil) {   // a day later: shelves full, locks changed, lesson not learned
        s.closedUntil = -1; s.safeOpen = s.backOpen = s.alarmOff = s.tapeGone = false; s.camAlive = true; for (bool &b : s.caseSmashed) b = false; for (bool &b : s.drawerTaken) b = false;
    }
    robbing = false; regProg = 0; regState = 0; regCash = REG_MIN[L.type] + rndf() * (REG_MAX[L.type] - REG_MIN[L.type]);
    report = 0; etaT = 0; sawFace = camSaw = false; hostage = -1; vaultAlarmT = -1; cracking = false; stallT = shrugT = 0;
    if (now() < s.closedUntil || nightShut(s)) return;              // closed: lights off, nobody home
    auto add = [&](int role, float lx, float lz, float hrel) {
        Npc n; n.role = role; V3 p = L.at(lx, lz); n.x = n.homeX = p.x; n.z = n.homeZ = p.z; n.h = L.h + hrel;
        n.look = (uint32_t)rand(); n.baseH = n.h; n.nextLook = 2 + rndf() * 4; n.hp = role == R_GUARD ? 90 : 55; npcs.push_back(n); return (int)npcs.size() - 1;
    };
    float hw = L.w / 2;
    switch (L.type) {
    case GAS: case MART: add(R_CLERK, hw - 3.2f, -4.4f, 0); break;
    case PAWN: add(R_CLERK, 0, -7.2f, 0); break;
    case JEWEL: add(R_CLERK, 0, -8.8f, 0); break;
    case BANK:
        for (int i = -1; i <= 1; i++) { int k = add(R_TELLER, i * 5.0f - 0.5f, -9.2f, 0); npcs[k].drawer = i + 1; if (i == 0 && vaultKey + lulled) npcs[k].look = cast::DOUG; }
        add(R_GUARD, -hw + 2.0f, -1.6f, PI * 0.5f); add(R_GUARD, hw - 2.0f, -1.6f, -PI * 0.5f);
        break;
    }
    int nc = L.type == BANK ? 3 + rand() % 3 : rand() % 3 + (L.type == MART ? 1 : 0);
    for (int i = 0; i < nc; i++) {
        float lx = (rndf() - 0.5f) * (L.w - 4), lz = L.type == BANK ? -1.5f - rndf() * 5 : -1.5f - rndf() * 2.5f;
        add(R_CUSTOMER, lx, lz, rndf() * 6.28f);
    }
}
bool active() { return robbing; }
bool hostageHeld() { return hostage >= 0 && hostage < (int)npcs.size() && npcs[hostage].state == N_HOSTAGE; }
bool consumedTriangle() { return triUsed; }
int shoutJob() { if (P.car >= 0 || (lulled && !robbing && !armed()) || act < 0 || hostageHeld() || (!robbing && npcs.empty()) || !(robbing || (inRoom(stores[act], P.x, P.z) && !P.crouch))) return 0; return robbing ? 2 : armed() && story::open(story::U_ROB) ? 1 : 3; }   // what L would do right now: start it, get them down, just yell
bool canShout() { return shoutCool <= 0; }
float shoutAge(const char *&t) { t = shoutTxt; return sayT > 0 ? 2.2f - sayT : 9.f; }
void toggleMask() {   // D-PAD UP held, or from the weapons page
    if (!maskOwned) { showPopup("NO MASK - BUY ONE AT A 25/8"); return; }
    if (P.car >= 0) { showPopup("NOT WHILE YOU'RE SITTING IN A CAR"); return; }
    maskOn = !maskOn; bodyClip(P, maskOn ? "MaskOn" : "MaskOff"); audio::bag(maskOn);
    if (maskOn) { static const char *N[3] = {"MASK ON. TRASH PANDA", "MASK ON. STREET PIGEON", "MASK ON. PIER LOUDMOUTH"}; showPopup(N[econ::who % 3]); return; }
    if (police::stars() > 0 && police::copSees(P.x, P.z, 40)) { showPopup("THEY SAW YOUR FACE"); police::setKnown(360); }
    else if (police::stars() > 0 && maskedRobbery && !incognitoUsed) { incognitoUsed = true; police::incognito(); showPopup("INCOGNITO - THEY'RE LOOKING FOR A MASK"); }
    else showPopup("MASK OFF");
}
bool controlsLocked() { return locked; }

// ---------------------------------------------------------------- reporting, heat, identification
static void beginReport(const char *why, bool wired = false) {   // wired: it's the alarm talking, not a person with a phone
    if (report || act < 0) return;
    Store &s = stores[act];
    if (wired && s.alarmOff) { static int said = -1; if (said != act * 100 + day) { said = act * 100 + day; showPopup("THEY'RE PRESSING THE BUTTON. NOTHING'S HAPPENING"); } return; }
    if (!robbing) { robbing = true; maskedRobbery = maskOn; incognitoUsed = false; }
    report = 1; etaT = ETA[s.L.type]; reportStars = STARS[s.L.type];
    if (!maskOn) sawFace = true;
    showPopup(why);
}
static void arrive() {
    Store &s = stores[act];
    report = 2;
    float d = dist(P.x, P.z, s.L.x, s.L.z);
    int st = reportStars;
    if (maskedRobbery && !sawFace && d > 120 && !police::copSees(P.x, P.z, 40)) st = std::max(0, st - 2);   // long gone, faceless
    if (st > 0) police::crime((float)st, 0.3f, s.L.x, s.L.z, false);
    else showPopup("COPS SHOWED UP TO AN EMPTY STORE");
    if ((sawFace || camSaw) && !maskedRobbery) police::setKnown(360);
    if (d < 45) {   // still here: they surround the place
        float fx = sinf(s.L.h), fz = cosf(s.L.h), rx = cosf(s.L.h), rz = -sinf(s.L.h);
        for (int k = -1; k <= 1; k += 2) {
            if (k > 0 && corner(s.L.type)) break;   // for forty dollars they send one car
            Car c; c.type = CAR_CRUISER; c.cop = true; c.ai = AI_IDLE; c.hasDriver = false; c.lights = true;
            c.x = s.L.x + fx * 11 + rx * k * 5; c.z = s.L.z + fz * 11 + rz * k * 5; c.h = s.L.h + PI / 2 + k * 0.4f; c.y = world::height(c.x, c.z);
            bool clear = true; for (auto &o : cars) if (fabsf(o.x - c.x) < 4 && fabsf(o.z - c.z) < 4) clear = false;
            if (!clear) continue;
            int idx = addCar(c); peds::spawnCops(cars[idx], 2);
        }
        showPopup(hostageHeld() ? "SURROUNDED - THEY WON'T SHOOT WHILE YOU HOLD A HOSTAGE" : corner(s.L.type) ? "ONE COP CAR OUT FRONT. ONE." : "THE STORE IS SURROUNDED!");
    }
}
static void startRobbery(const char *line) {
    if (robbing || act < 0) return; if (!story::open(story::U_ROB)) { static float said = -99; if (now() - said > 5 || now() < said) showPopup("NOT YET. VAL'S GOT A JOB FOR YOU FIRST"); said = now(); return; } if (stores[act].L.type == BANK && !story::open(story::U_BANK)) { static float said = -99; if (now() - said > 5 || now() < said) showPopup("NOT A BANK. NOT YET"); said = now(); return; }
    quietJob = false; robbing = true; maskedRobbery = maskOn; incognitoUsed = false;
    Store &s = stores[act];
    if (!maskOn) sawFace = true;
    peds::scare(s.L.x, s.L.z, 30);
    showPopup(line);
    if (corner(s.L.type)) { shrugT = 0.9f; if (rndf() < 0.4f) regProg = 0.75f; }   // some of them had the bag ready
    // customers: some drop, some bolt for the door to call it in
    for (auto &n : npcs) {
        if (n.role == R_CUSTOMER && n.state == N_IDLE) { n.state = rndf() < 0.55f ? N_DOWN : N_FLEE; n.t = 0; }
        if (n.role == R_GUARD && n.state == N_IDLE) n.noticeT = 1.1f;
        if (n.role == R_TELLER && n.state == N_IDLE) n.state = N_HANDSUP;
    }
}
void onShot() {
    if (!robbing) {   // shooting inside a store starts a robbery the hard way
        if (act >= 0 && inRoom(stores[act], P.x, P.z)) startRobbery("EVERYBODY DOWN!");
        return;
    }
    warnT = 2.0f; stallT = 0;
    for (auto &n : npcs) if (n.state == N_FLEE && dist(n.x, n.z, P.x, P.z) < 14) n.state = N_DOWN;
}

// ---------------------------------------------------------------- loot
static Bag *bagWithRoom() {
    auto &b = econ::mine();
    if (b.empty()) { b.push_back(Bag()); return &b[0]; }
    return &b[0];
}
static void takeCash(int c, const char *what) {
    Bag *b = bagWithRoom(); b->cash += c; haul += c;
    char m[64]; snprintf(m, sizeof m, "%s +$%d (DIRTY)", what, c); showPopup(m);
}
static bool takeGoods(int g, int n) {
    int got = 0; for (int i = 0; i < n; i++) if (econ::addGoods(g)) got++;
    haul += got * econ::GOODS[g].base * 0.5f;
    if (got < n) showPopup("YOUR BAGS ARE FULL");
    return got > 0;
}
static void openSafe() {
    Store &s = stores[act];
    s.safeOpen = true; cracking = false; locked = false;
    int c = (int)(SAFE_MIN[s.L.type] + rndf() * (SAFE_MAX[s.L.type] - SAFE_MIN[s.L.type]));
    takeCash(c, "SAFE");
    if (s.L.type == PAWN) takeGoods(rand() & 1 ? 4 : 5, 4);
    if (s.L.type == JEWEL) takeGoods(5, 3);
    if (!robbing) { quietJob = true; if (!corner(s.L.type)) beginReport("THE SAFE WAS WIRED TO THE ALARM", true); }
}

// ---------------------------------------------------------------- NPC brains
static bool aimedAt(const Npc &n, float maxD, float cone) {
    const bool blade = weapons::kind(weapons::inv.cur) == weapons::K_BLADE; if (P.car >= 0 || !armed() || (blade ? !arms::ready() : P.aimT <= 0)) return false; if (blade) maxD = std::min(maxD, 6.f);   // a sword only talks up close
    float dx = n.x - P.x, dz = n.z - P.z, d = sqrtf(dx * dx + dz * dz);
    if (d > maxD) return false;
    return fabsf(wrapAngle(atan2f(dx, dz) - P.h)) < cone;
}
static void walkTo(Npc &n, float tx, float tz, float sp, float dt) {
    float dx = tx - n.x, dz = tz - n.z, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.1f) return;
    n.h = atan2f(dx, dz);
    float s = std::min(d, sp * dt); n.x += dx / d * s; n.z += dz / d * s; n.walkT += dt * sp;
    float px, pz; if (world::collide(n.x, n.z, 0.35f, 0.5f, world::height(n.x, n.z), px, pz)) { n.x += px; n.z += pz; }
}
static void npcFire(Npc &n, int w, float cool) {
    if ((n.fireT -= FRAME) > 0) return;
    if (hostageHeld()) return;   // nobody risks the hostage
    float h = atan2f(P.x - n.x, P.z - n.z);
    if (!weapons::clearShot(n.x, n.z, P.x, P.z, world::height(n.x, n.z) + 1.4f)) return;
    weapons::fire(w, n.x, n.z, world::height(n.x, n.z) + 1.8f, h, weapons::BY_COP, 0, 0.1f);
    n.fireT = cool; n.h = h;
}
#include "backdoor.inc"
static void updateNpcs(float dt) {
    Store &s = stores[act]; const Layout &L = s.L;
    V3 door = L.at(0, 0.8f), outside = L.at(0, 7);
    bool shout = shoutT > 0;
    if (shrugT > 0 && robbing && (shrugT -= dt) <= 0 && !npcs.empty() && npcs[0].state == N_HANDSUP && !doug) showPopup(shrug());
    for (int i = 0; i < (int)npcs.size(); i++) {
        Npc &n = npcs[i];
        n.t += dt;
        if (n.state == N_DEAD || n.state == N_GONE) continue;
        if (n.state == N_KO) { if (n.t > 25) { n.state = N_DOWN; n.t = 0; } continue; }
        if (n.state == N_HOSTAGE) {
            n.x = P.x + sinf(P.h) * 0.75f; n.z = P.z + cosf(P.h) * 0.75f; n.h = P.h + PI;
            continue;
        }
        switch (n.role) {
        case R_CLERK:
        case R_TELLER: {
            if (!robbing) { if (i != chokeI) dayDream(n, dt); break; }
            if (n.state == N_FIGHT) { npcFire(n, n.role == R_CLERK ? weapons::W_SHOTGUN : weapons::W_PISTOL, 1.3f); if (aimedAt(n, 9, 0.35f) && rndf() < dt * 0.6f) n.state = N_HANDSUP; break; }
            bool covered = aimedAt(n, 10, 0.5f) || shout || warnT > 0 || crew::armedPartnerNear(n.x, n.z, 12);
            if (n.state == N_IDLE || n.state == N_DOWN) n.state = N_HANDSUP;
            if (n.role == R_CLERK && regState == 0) {
                if (covered) { stallT = 0; regProg += dt / REG_TIME[L.type] * (shout ? 1.7f : 1.f); }
                else {
                    stallT += dt;
                    if (stallT > 1.7f) {   // they've had time to think
                        stallT = -2.5f;
                        if (rndf() < FIGHT_CHANCE[L.type]) { n.state = N_FIGHT; n.fireT = 0.6f; showPopup("THE CLERK'S GOT A SHOTGUN!"); beginReport("SILENT ALARM TRIPPED", true); }
                        else if (!report && rndf() < 0.5f) beginReport("THE CLERK HIT THE SILENT ALARM!", true);
                    }
                }
                if (regProg >= 1) { regState = 1; showPopup("CASH ON THE COUNTER - GRAB IT"); }
            } else if (n.role == R_TELLER && !covered && !report) {
                n.callT += dt; if (n.callT > 6) { beginReport("A TELLER HIT THE ALARM!", true); }
            }
        } break;
        case R_CUSTOMER: {
            if (i == chokeI) break;
            if (!robbing) {   // browse: drift between spots, idle
                if (n.lookT > 0) { n.lookT -= dt; n.h = wrapAngle(n.h + wrapAngle(n.lookH - n.h) * clampf(6 * dt, 0, 1)); break; }
                if (n.t > 3 + (n.look % 5)) { n.t = 0; V3 p = L.at((rndf() - 0.5f) * (L.w - 4), -1.5f - rndf() * (L.type == BANK ? 5 : 2.5f)); n.homeX = p.x; n.homeZ = p.z; }
                walkTo(n, n.homeX, n.homeZ, 1.2f, dt);
                break;
            }
            if (n.state == N_FLEE) {
                if ((aimedAt(n, 12, 0.5f) || shout || crew::armedPartnerNear(n.x, n.z, 5)) && inRoom(s, n.x, n.z, 0.5f)) { n.state = N_DOWN; n.t = 0; break; }
                float dd = dist(n.x, n.z, door.x, door.z);
                if (inRoom(s, n.x, n.z, -0.3f) && dd > 0.6f) walkTo(n, door.x, door.z, 4.5f, dt);
                else { walkTo(n, outside.x + (n.look % 7 - 3.f), outside.z + (n.look % 5 - 2.f), 4.5f, dt);
                       if (dist(n.x, n.z, outside.x, outside.z) < 4.5f) { n.state = N_CALL; n.callT = 0; } }
            } else if (n.state == N_CALL) {
                n.callT += dt; n.h = atan2f(L.x - n.x, L.z - n.z);
                if (n.callT > 4.5f) {   // done: they've called it in and wander off
                    if (!report) beginReport("A WITNESS CALLED THE COPS");
                    n.state = N_IDLE; n.role = -1; n.t = 0; n.homeX = n.x + sinf(L.h) * 40; n.homeZ = n.z + cosf(L.h) * 40;
                }
            } else if (n.state == N_DOWN || n.state == N_HANDSUP) {
                // cowering; if nobody's watching for a while, make a break for it
                if (!report && n.t > 7 && !aimedAt(n, 14, 1.2f) && !crew::armedPartnerNear(n.x, n.z, 14) && rndf() < dt * 0.25f) { n.state = N_FLEE; n.t = 0; }
            }
        } break;
        case R_GUARD: {
            if (lulled && n.state == N_IDLE) { n.noticeT = 0; n.h = wrapAngle(n.h + wrapAngle(n.baseH + PI - n.h) * clampf(3 * dt, 0, 1)); break; }   // thinking about how she walked
            if (n.state == N_FIGHT) { npcFire(n, weapons::W_PISTOL, 0.8f); if (!report) beginReport("THE GUARD RADIOED IT IN"); break; }
            if (n.state == N_HANDSUP) break;
            if (aimedAt(n, 12, 0.45f) || (n.noticeT > 0 && crew::armedPartnerNear(n.x, n.z, 6))) { n.state = N_HANDSUP; showPopup("GUARD DISARMED"); break; }
            if (n.noticeT > 0 && (n.noticeT -= dt) <= 0) { n.state = N_FIGHT; n.fireT = 0.2f; showPopup("GUARD!"); }
            if (!robbing && P.car < 0 && armed() && P.aimT > 0 && inRoom(s, P.x, P.z, 1) && n.noticeT <= 0) n.noticeT = 0.9f;
        } break;
        default: {   // a witness who's done their bit: walks off and is gone
            walkTo(n, n.homeX, n.homeZ, 3.5f, dt);
            if (dist(n.x, n.z, P.x, P.z) > 70) n.state = N_GONE;
        } break;
        }
    }
}

// ---------------------------------------------------------------- shots and punches
static bool rayHit(float x, float z, float h, float range, float tx, float tz, float r, float &along) {
    float fx = sinf(h), fz = cosf(h), dx = tx - x, dz = tz - z;
    along = dx * fx + dz * fz; float side = fabsf(dx * fz - dz * fx);
    return along > 0 && along < range && side < r;
}
void shotAt(float x, float z, float y, float h, float range, float dmg) {
    if (act < 0) return;
    Store &s = stores[act];
    float best = range; int bi = -1, kind = 0;   // 0 npc, 1 camera, 2 case
    float al;
    for (int i = 0; i < (int)npcs.size(); i++) {
        Npc &n = npcs[i]; if (n.state == N_DEAD || n.state == N_GONE || n.state == N_HOSTAGE) continue;
        if (rayHit(x, z, h, best, n.x, n.z, 0.55f, al)) { best = al; bi = i; kind = 0; }
    }
    if (s.camAlive) { V3 c = s.L.at(s.L.w / 2 - 0.65f, -0.7f); if (rayHit(x, z, h, best, c.x, c.z, 0.7f, al)) { best = al; bi = 0; kind = 1; } }
    if (s.L.type == JEWEL) for (int k = 0; k < 6; k++) if (!s.caseSmashed[k]) {
        V3 c = s.L.at((k % 3 - 1) * 4.0f, k < 3 ? -2.9f : -5.6f);
        if (rayHit(x, z, h, best, c.x, c.z, 0.8f, al)) { best = al; bi = k; kind = 2; }
    }
    if (bi < 0) return;
    // walls in the way?
    for (float t = 1; t < best - 0.6f; t += 1.2f) if (world::blocksShot(x + sinf(h) * t, z + cosf(h) * t, y - 0.6f)) return;
    if (kind == 1) { s.camAlive = false; fx::sparks(s.L.at(s.L.w / 2 - 0.65f, -0.7f, 3.2f)); showPopup(camSaw ? "CAMERA DOWN - FOOTAGE GONE" : "CAMERA DOWN"); camSaw = false; return; }
    if (kind == 2) {
        s.caseSmashed[bi] = true; fx::sparks(s.L.at((bi % 3 - 1) * 4.0f, bi < 3 ? -2.9f : -5.6f, 1.0f));
        takeGoods(5, 2);
        if (!robbing) startRobbery("SMASH AND GRAB!");
        beginReport("THE ALARM'S RINGING", true);
        return;
    }
    Npc &n = npcs[bi];
    n.hp -= dmg; fx::blood({n.x, world::height(n.x, n.z) + 1.4f, n.z});
    if (n.hp <= 0) { n.state = N_DEAD; n.t = 0; if (n.role == R_CLERK && regState == 0) regState = 3; }
    else if (n.state != N_FIGHT) { n.state = N_DOWN; n.t = 0; }
    if (!robbing) startRobbery("EVERYBODY DOWN!");
}
void punchAt(float x, float z, float h) {
    if (act < 0) return;
    Store &s = stores[act];
    float tx = x + sinf(h) * 1.0f, tz = z + cosf(h) * 1.0f;
    for (auto &n : npcs) {
        if (n.state == N_DEAD || n.state == N_GONE || n.state == N_HOSTAGE || n.state == N_KO) continue;
        if (dist(n.x, n.z, tx, tz) < 1.1f) {
            bool wasCalling = n.state == N_CALL;
            n.state = N_KO; n.t = 0; { const float hx = sinf(h), hz = cosf(h); wham::kick(hx, hz, 0.7f); wham::landSoon(n.x + hx * 0.6f, n.z + hz * 0.6f, 0.7f, 0.42f); hitPause(0.11f); shakeCamera(0.18f); audio::strike(peds::HIT_FLOOR, 2, n.x, n.z); }
            showPopup(wasCalling ? "PHONE SMASHED - CALL CUT OFF" : "KNOCKED OUT");
            if (n.role == R_CLERK && regState == 0) regState = 3;
            if (!robbing && inRoom(s, P.x, P.z, 1)) startRobbery("THIS IS A ROBBERY!");
            return;
        }
    }
    if (s.L.type == JEWEL) for (int k = 0; k < 6; k++) if (!s.caseSmashed[k]) {
        V3 c = s.L.at((k % 3 - 1) * 4.0f, k < 3 ? -2.9f : -5.6f);
        if (dist(c.x, c.z, tx, tz) < 1.3f) {
            s.caseSmashed[k] = true; fx::sparks({c.x, c.y + 1.0f, c.z});
            takeGoods(5, 2);
            if (!robbing) startRobbery("SMASH AND GRAB!");
            beginReport("THE ALARM'S RINGING", true);
            return;
        }
    }
}

// ---------------------------------------------------------------- interactions
static char promptBuf[72];
const char *prompt() { return promptTxt; }
const char *clip(float &t) { t = chokeT; return chokeT > 0 ? "Choke" : 0; }
void cancel() {
    if (hostage >= 0 && hostage < (int)npcs.size()) npcs[hostage].state = N_DOWN;
    hostage = -1; robbing = false; cracking = false; locked = false; report = 0; picking = quietJob = false; chokeI = -1; chokeT = 0;
}
static void finishRobbery() {
    if (!robbing || act < 0) return;
    stores[act].closedUntil = now() + 1440; stores[act].hits++;
    robbing = false; robbed++;
}
void wrap() { finishRobbery(); cancel(); }   // they're out, and somebody else has got the wheel
// ---------------------------------------------------------------- fences
static int fenceAt = -1;
static float fenceRate(int fi, int kind) {   // kind 0 marked bills, 1 electronics, 2 jewelry (street product is for dealers)
    uint32_t h = (uint32_t)(fi * 7919 + kind * 104729 + day * 15485863); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    float j = (h % 1000) / 1000.f;
    static const float LO[2][3] = {{0.60f, 0.55f, 0.50f}, {0.55f, 0.48f, 0.65f}}, SPAN = 0.15f;
    return LO[fi % 2][kind] + j * SPAN;
}
static void loot(int &marked, int &product, int &jewels) {
    marked = product = jewels = 0;
    for (auto &b : econ::mine()) { marked += b.marked; product += b.goods[4] * econ::GOODS[4].base; jewels += b.goods[5] * econ::GOODS[5].base; }
}
static void fencePick(int c) {
    if (c < 0 || fenceAt < 0) return;
    int m, p, j; loot(m, p, j);
    int pay = 0; bool sm = c == 0 || c == 3, sp = c == 1 || c == 3, sj = c == 2 || c == 3;
    if (sm && m) { pay += (int)(m * fenceRate(fenceAt, 0)); for (auto &b : econ::mine()) b.marked = 0; }
    if (sp && p) { pay += (int)(p * fenceRate(fenceAt, 1)); for (auto &b : econ::mine()) b.goods[4] = 0; }
    if (sj && j) { pay += (int)(j * fenceRate(fenceAt, 2)); for (auto &b : econ::mine()) b.goods[5] = 0; }
    econ::tidy(econ::mine());
    if (pay > 0) { ledger::tag(ledger::HEISTS); wallet::earn(pay); char b[48]; snprintf(b, sizeof b, "FENCED: +$%d", pay); showPopup(b); }
}
static void openFence(int fi) {
    fenceAt = fi;
    int m, p, j; loot(m, p, j);
    std::vector<act::Item> it(5);
    snprintf(it[0].label, 44, "MARKED BILLS  (%d%%)", (int)(fenceRate(fi, 0) * 100)); snprintf(it[0].right, 24, m ? "$%d" : "-", (int)(m * fenceRate(fi, 0))); it[0].enabled = m > 0;
    snprintf(it[1].label, 44, "ELECTRONICS  (%d%%)", (int)(fenceRate(fi, 1) * 100)); snprintf(it[1].right, 24, p ? "$%d" : "-", (int)(p * fenceRate(fi, 1))); it[1].enabled = p > 0;
    snprintf(it[2].label, 44, "JEWELRY + WATCHES  (%d%%)", (int)(fenceRate(fi, 2) * 100)); snprintf(it[2].right, 24, j ? "$%d" : "-", (int)(j * fenceRate(fi, 2))); it[2].enabled = j > 0;
    int all = (int)(m * fenceRate(fi, 0) + p * fenceRate(fi, 1) + j * fenceRate(fi, 2));
    snprintf(it[3].label, 44, "SELL EVERYTHING"); snprintf(it[3].right, 24, "$%d", all); it[3].enabled = all > 0;
    snprintf(it[4].label, 44, "LEAVE"); it[4].enabled = true;
    act::openMenu(fi == 0 ? "PIER ROW FENCE" : "MISSION FENCE", it, fencePick, "X SELL   O BACK   (STREET PRODUCT GOES TO DEALERS)");
}
void update(float dt, const Input &in0) {
    Input in = in0;
    triUsed = false; promptTxt = 0;
    if (sayT > 0) sayT -= dt; if (shoutT > 0) shoutT -= dt; if (shoutCool > 0) shoutCool -= dt; if (warnT > 0) warnT -= dt;
    // fences work anywhere: like GTA 6 each buyer has their own price per kind of loot, and it moves day to day
    for (int fi = 0; fi < (int)fences.size(); fi++) {
        Fence &f = fences[fi];
        if (P.car >= 0 || dist(P.x, P.z, f.x, f.z) > 2.2f) continue;
        snprintf(promptBuf, sizeof promptBuf, "TRIANGLE: FENCE - SELL YOUR BAGS");
        promptTxt = promptBuf;
        if (in.pressed & B_TRIANGLE) { triUsed = true; openFence(fi); }
    }
    // pick the store we're near
    if (!robbing && !hostageHeld() && !picking && !quietJob && chokeT <= 0) {
        int best = -1; float bd = 55;
        for (int i = 0; i < (int)stores.size(); i++) { float d = dist(P.x, P.z, stores[i].L.x, stores[i].L.z); if (d < bd) { bd = d; best = i; } }
        if (best != act) { if (best >= 0) spawnPeople(best); else { act = -1; npcs.clear(); } }
    }
    if (act < 0) return;
    Store &s = stores[act]; const Layout &L = s.L;
    if (dist(P.x, P.z, L.x, L.z) > 110 && !hostageHeld() && report != 1) {
        if (robbing) {
            if (report == 0) showPopup(sawFace && !maskedRobbery ? "CLEAN GETAWAY - BUT THEY SAW YOUR FACE" : "CLEAN GETAWAY");
            if (report == 0 && sawFace && !maskedRobbery) police::setKnown(360);
            finishRobbery();
        }
        act = -1; npcs.clear(); report = 0; return;
    }
    bool inside = P.car < 0 && inRoom(s, P.x, P.z);
    float hw = L.w / 2;
    // code note
    if (!s.codeKnown && P.car < 0 && dist(P.x, P.z, s.noteX, s.noteZ) < 1.3f) {
        s.codeKnown = true;
        char b[64]; snprintf(b, sizeof b, "SAFE CODE: %02d-%02d-%02d", s.code[0], s.code[1], s.code[2]); showPopup(b);
    }
    // the hold-up starts when you hold the clerk (or any staff) at gunpoint
    if (!robbing && inside && armed() && P.aimT > 0) for (auto &n : npcs)
        if ((n.role == R_CLERK || n.role == R_TELLER) && aimedAt(n, 10, 0.5f)) { static const char *L1[] = {"EVERYBODY STAY COOL!", "THE TILL. NOW.", "NOBODY BE A HERO", "FILL THE BAG!"}; startRobbery(L1[rand() % 4]); break; }
    // shout: L on foot
    if ((in.pressed & B_L) && shoutJob() && canShout()) {
        static const char *SH[] = {"GET ON THE FLOOR!", "HANDS WHERE I CAN SEE 'EM!", "MOVE IT, MOVE IT!", "NOBODY TOUCHES A PHONE!"};
        static const char *MILD[] = {"HELLO? ANYBODY?", "SHOP!", "I WANT TO SPEAK TO THE MANAGER", "ARE THESE FRESH?"}; const bool gun = robbing || armed();
        shoutTxt = gun ? SH[rand() % 4] : MILD[rand() % 4]; sayT = 2.2f; if (gun) shoutT = 2.5f; shoutCool = 2.0f; bodyClip(P, "Shout");
        if (!robbing && armed() && story::open(story::U_ROB)) { shoutTxt = "THIS IS A ROBBERY!"; startRobbery("IT'S A ROBBERY. FILL THE BAG"); }
        if (gun) for (auto &n : npcs) if ((n.state == N_FLEE || n.state == N_IDLE) && n.role == R_CUSTOMER && dist(n.x, n.z, P.x, P.z) < 14 && inRoom(s, n.x, n.z, 0.5f)) { n.state = N_DOWN; n.t = 0; }
    }
    // hostage: square next to someone cowering
    if ((in.pressed & B_SQUARE) && P.car < 0) {
        if (hostageHeld()) { npcs[hostage].state = N_FLEE; npcs[hostage].role = -1; npcs[hostage].homeX = npcs[hostage].x - sinf(P.h) * 40; npcs[hostage].homeZ = npcs[hostage].z - cosf(P.h) * 40; hostage = -1; showPopup("HOSTAGE RELEASED"); triUsed = true; }
        else for (int i = 0; i < (int)npcs.size(); i++) {
            Npc &n = npcs[i];
            if ((n.state == N_DOWN || n.state == N_HANDSUP || n.state == N_IDLE) && n.role != R_GUARD && dist(n.x, n.z, P.x, P.z) < 1.8f && armed()) {
                n.state = N_HOSTAGE; hostage = i; triUsed = true; if (!robbing) startRobbery("NOBODY MOVE OR SHE GETS IT!"); showPopup("HOSTAGE - COPS WON'T SHOOT"); break;
            }
        }
    }
    if (hostageHeld() && P.car >= 0) { npcs[hostage].state = N_FLEE; npcs[hostage].role = -1; hostage = -1; }
    updateNpcs(dt);
    if (backdoor(dt, in, inside)) return;
    // vault: closed door blocks the way; stepping in sets off the alarm
    if (L.type == BANK) {
        bool open = vaultOpenNow(s) || vaultAlarmT >= 0;
        V3 a = L.at(6.0f, -13.6f), b = L.at(8.5f, -13.0f);
        float x0 = std::min(a.x, b.x), x1 = std::max(a.x, b.x), z0 = std::min(a.z, b.z), z1 = std::max(a.z, b.z);
        if (!open && P.x > x0 - 0.3f && P.x < x1 + 0.3f && P.z > z0 - 0.3f && P.z < z1 + 0.3f) {   // push back out to the lobby
            V3 o = L.at(7.25f, -12.0f); float dx = o.x - P.x, dz = o.z - P.z, d = sqrtf(dx * dx + dz * dz) + 1e-3f; P.x += dx / d * 0.3f; P.z += dz / d * 0.3f;
            if (inside) { snprintf(promptBuf, sizeof promptBuf, "VAULT LOCKED - NEXT DELIVERY %02d:00", nextDelivery(s)); promptTxt = promptBuf; }
        }
        V3 vin = L.at(7.25f, -15.5f);
        if (open && vaultAlarmT < 0 && dist(P.x, P.z, vin.x, vin.z) < 2.2f) {
            vaultAlarmT = 0; if (!robbing) startRobbery("HIT THE VAULT!");
            report = 0; beginReport(vaultKey ? "VAULT ALARM! ONE MINUTE" : "VAULT ALARM! 30 SECONDS"); reportStars = vaultKey ? 3 : 4; etaT = vaultKey ? 60 : 30;
        }
    }
    // police ETA
    if (report == 1) { etaT -= dt; if (etaT <= 0) arrive(); }
    // camera watching an unmasked robber
    if (robbing && s.camAlive && !s.tapeGone && !maskOn && inside) camSaw = true;
    // ---- hold-triangle interactions inside
    triUsed = triUsed || false;
    if (cracking) {
        locked = true;
        if (in.pressed & B_CIRCLE) { cracking = false; locked = false; showPopup("GAVE UP ON THE SAFE"); return; }
        float m = sqrtf(in.rx * in.rx + in.ry * in.ry);
        crackTouch = m > 0.5f;
        if (m > 0.5f) {
            float a = atan2f(in.rx, -in.ry);
            if (angValid) { float da = wrapAngle(a - lastAng); dial = fmodf(dial + da / (2 * PI) * 40 + 400, 40); }
            lastAng = a; angValid = true;
        } else angValid = false;
        int target = s.code[crackStep];
        float off = fabsf(dial - target); off = std::min(off, 40 - off);
        if (off < 0.9f && m > 0.5f) { crackHold += dt; if (crackHold > 0.6f) { crackStep++; crackHold = 0; showPopup("CLICK"); if (crackStep >= 3) openSafe(); } }
        else crackHold = std::max(0.f, crackHold - dt * 2);
        return;
    }
    locked = false;
    if (!inside && !hostageHeld()) { holdT = 0; holdWhat = -1; return; }
    // what can we do from here?
    int what = -1, idx = -1; const char *txt = 0; float need = 0;
    V3 reg = L.type == PAWN ? L.at(0, -5.9f) : L.type == JEWEL ? L.at(0, -7.7f) : L.at(hw - 4.2f, -3.0f);
    V3 safe = L.type == BANK ? L.at(-10.8f, -19.0f) : L.type == PAWN ? L.at(-hw + 1.2f, -L.d + 1.0f) : L.at(hw - 1.2f, -L.d + 1.0f);
    {   // things you can do without a word to anybody
        V3 pa = panelAt(L), de = deskAt(L); bool awake = false; for (auto &n : npcs) awake |= n.role != R_CUSTOMER && n.role >= 0 && n.state != N_KO && n.state != N_DEAD && n.state != N_GONE;
        if (L.back && !s.alarmOff && dist(P.x, P.z, pa.x, pa.z) < 1.15f) { what = 6; need = 1.5f; txt = "HOLD TRIANGLE: KILL THE ALARM"; }
        else if (L.back && !s.tapeGone && dist(P.x, P.z, de.x, de.z) < 1.3f) { what = 7; need = 1.3f; txt = "HOLD TRIANGLE: WIPE THE TAPES"; }
        else if (regState == 4 && dist(P.x, P.z, reg.x, reg.z) < 2.6f) { what = 9; need = 1.4f; txt = "HOLD TRIANGLE: EMPTY THE TILL"; }
        else if (L.type == JEWEL && !awake) for (int k = 0; k < 6; k++) { V3 c = L.at((k % 3 - 1) * 4.0f, k < 3 ? -2.9f : -5.6f); if (!s.caseSmashed[k] && dist(P.x, P.z, c.x, c.z) < 1.75f) { what = 8; idx = k; need = 1.4f; txt = "HOLD TRIANGLE: LIFT THE GLASS OUT"; } }
    }
    if (what >= 0) {}
    else if (regState == 1 && dist(P.x, P.z, reg.x, reg.z) < 2.6f) { what = 0; txt = "TRIANGLE: GRAB THE CASH"; }
    else if (regState == 3 && dist(P.x, P.z, reg.x, reg.z) < 2.6f) { what = 1; txt = "HOLD TRIANGLE: SMASH THE REGISTER"; need = 2.5f; }
    else if (!s.safeOpen && dist(P.x, P.z, safe.x, safe.z) < 1.8f) {
        what = 2; txt = s.codeKnown ? "HOLD TRIANGLE: DIAL THE CODE" : "TRIANGLE: CRACK THE SAFE (NO CODE)"; need = s.codeKnown ? 1.5f : 0;
    } else if (L.type == BANK && robbing) {
        for (int k = 0; k < 3; k++) { V3 dpos = L.at((k - 1) * 5.0f - 0.5f, -8.9f); if (!s.drawerTaken[k] && dist(P.x, P.z, dpos.x, dpos.z) < 1.6f) { what = 3; idx = k; txt = "HOLD TRIANGLE: EMPTY THE DRAWER"; need = 1.8f; } }
        for (int k = 0; k < 3; k++) { V3 tp = L.at(4.8f + k * 2.2f, -18.0f); if (!s.trolleyTaken[k] && dist(P.x, P.z, tp.x, tp.z) < 1.5f) { what = 4; idx = k; txt = "HOLD TRIANGLE: BAG THE VAULT CASH"; need = 3.0f; } }
    }
    const bool may = story::open(story::U_ROB); if (what < 0 && corner(L.type) && !robbing && now() >= s.closedUntil && P.aimT <= 0 && dist(P.x, P.z, reg.x, reg.z) < 2.6f && !npcs.empty() && npcs[0].state == N_IDLE) {
        what = 5; txt = armed() && may ? "TRIANGLE: SHOP   OR AIM AT THE CLERK" : "TRIANGLE: SHOP";   // shopping with a gun out: this is San Ferro
    }
    if (!txt && may && !robbing && armed() && !npcs.empty() && npcs[0].state == N_IDLE) txt = L.type == BANK ? "AIM AT A TELLER TO START" : "AIM AT THE CLERK TO START";
    if (txt && !sleepy) promptTxt = txt;
    if (what < 0) { holdT = 0; holdWhat = -1; return; }
    if (what != holdWhat || idx != holdIdx) { holdT = 0; holdWhat = what; holdIdx = idx; }
    bool press = in.pressed & B_TRIANGLE, held = in.held & B_TRIANGLE;
    if (press || held) triUsed = true;
    if (need <= 0) {
        if (!press) return;
        if (what == 0) { regState = 2; takeCash((int)regCash, "REGISTER"); if (!report) {} }
        else if (what == 2) { cracking = true; crackStep = 0; crackHold = 0; dial = 0; angValid = false; showPopup("SPIN THE RIGHT STICK - FEEL FOR THE CLICK"); }
        else if (what == 5) mart::open(act, L.type == MART, s.hits);
        return;
    }
    if (!held) { holdT = 0; return; }
    holdT += dt;
    if (holdT < need) return;
    holdT = 0;
    if (what == 6) { s.alarmOff = true; s.armT = -1; audio::lock(3); showPopup("ALARM'S DEAD"); }
    else if (what == 7) { s.tapeGone = true; camSaw = false; audio::lock(1); showPopup("TAPES WIPED. YOU WERE NEVER HERE"); }
    else if (what == 8) { s.caseSmashed[idx] = true; if (!robbing) quietJob = true; takeGoods(5, 2); audio::lock(1); if (!s.alarmOff) beginReport("THE CASES ARE WIRED", true); }
    else if (what == 9) { regState = 2; if (!robbing) quietJob = true; takeCash((int)regCash, "TILL"); }
    else if (what == 1) { regState = 2; takeCash((int)(regCash * 0.6f), "SMASHED REGISTER"); }
    else if (what == 2) openSafe();
    else if (what == 3) { s.drawerTaken[idx] = true; takeCash(1500 + rand() % 1500, "TELLER DRAWER"); }
    else if (what == 4) {
        auto &b = econ::mine();
        if ((int)b.size() >= econ::MAX_CARRY && b[0].marked + b.back().marked > 0 && b.size() >= 2) { showPopup("NO ROOM - STASH A BAG FIRST"); return; }
        if ((int)b.size() >= econ::MAX_CARRY) { showPopup("NO ROOM - STASH A BAG FIRST"); return; }
        Bag nb; nb.marked = (12000 + rand() % 6000) * (s.tailed ? 3 : 2) / 2; b.push_back(nb);
        s.trolleyTaken[idx] = true;
        char m[64]; snprintf(m, sizeof m, "VAULT CASH +$%d (MARKED)", nb.marked); showPopup(m);
    }
}
// ---------------------------------------------------------------- crew looting (GTA 6: a partner fills their own bag)
// kinds: 0 register, 1 display case, 2 teller drawer, 3 vault trolley. Only while the robbery's on
static V3 lootPos(const Store &s, int kind, int k) {
    const Layout &L = s.L; float hw = L.w / 2;
    if (kind == 0) return L.type == PAWN ? L.at(0, -5.9f) : L.type == JEWEL ? L.at(0, -7.7f) : L.at(hw - 4.2f, -3.0f);
    if (kind == 1) return L.at((k % 3 - 1) * 4.0f, k < 3 ? -2.9f : -5.6f);
    if (kind == 2) return L.at((k - 1) * 5.0f - 0.5f, -8.9f);
    return L.at(4.8f + k * 2.2f, -18.0f);
}
bool crewLootSpot(float x, float z, float &lx, float &lz, int &kind, int &idx) {
    if (act < 0 || !robbing) return false;
    Store &s = stores[act];
    float bd = 1e9f; bool any = false;
    auto consider = [&](int kd, int k) { V3 p = lootPos(s, kd, k); float d = dist(x, z, p.x, p.z); if (d < bd) { bd = d; lx = p.x; lz = p.z; kind = kd; idx = k; any = true; } };
    if (regState == 1 || regState == 3) consider(0, 0);
    if (s.L.type == JEWEL) for (int k = 0; k < 6; k++) if (!s.caseSmashed[k]) consider(1, k);
    if (s.L.type == BANK) {
        for (int k = 0; k < 3; k++) if (!s.drawerTaken[k]) consider(2, k);
        if (vaultOpenNow(s)) for (int k = 0; k < 3; k++) if (!s.trolleyTaken[k]) consider(3, k);
    }
    return any;
}
// nothing to grab yet (the clerk's still filling the bag, the vault's shut): where to wait for it
bool crewWaitSpot(float &lx, float &lz) {
    if (act < 0 || !robbing) return false;
    V3 p = lootPos(stores[act], 0, 0); lx = p.x; lz = p.z; return true;
}
float crewLootTime(int kind) { return kind == 0 ? 1.0f : kind == 1 ? 1.2f : kind == 2 ? 1.8f : 3.0f; }
// into the partner's own bags; false (and nothing taken) if they've no room
bool crewTake(int kind, int idx, std::vector<Bag> &bags, char *what, int n) {
    if (act < 0 || !robbing) return false;
    Store &s = stores[act];
    auto cashBag = [&]() -> Bag * { if (bags.empty()) { bags.push_back(Bag()); return &bags[0]; } for (auto &b : bags) if (!b.marked) return &b; if ((int)bags.size() < econ::MAX_CARRY) { bags.push_back(Bag()); return &bags.back(); } return &bags[0]; };
    if (kind == 0) {
        if (regState != 1 && regState != 3) return false;
        int c = (int)(regCash * (regState == 3 ? 0.6f : 1.f)); regState = 2;
        cashBag()->cash += c; snprintf(what, n, "REGISTER +$%d", c); return true;
    }
    if (kind == 1) {
        if (s.caseSmashed[idx]) return false;
        int room = 0; for (auto &b : bags) room += econ::bagCap - econ::units(b); room += (econ::MAX_CARRY - (int)bags.size()) * econ::bagCap;
        if (room < 1) return false;
        s.caseSmashed[idx] = true; V3 c = lootPos(s, 1, idx); fx::sparks({c.x, c.y + 1.0f, c.z});
        int got = 0;
        for (int i = 0; i < 2; i++) {
            bool put = false;
            for (auto &b : bags) if (econ::units(b) < econ::bagCap) { b.goods[5]++; put = true; break; }
            if (!put && (int)bags.size() < econ::MAX_CARRY) { Bag b; b.goods[5] = 1; bags.push_back(b); put = true; }
            got += put;
        }
        beginReport("THE ALARM'S RINGING", true);
        snprintf(what, n, "JEWELRY +%d", got); return true;
    }
    if (kind == 2) {
        if (s.drawerTaken[idx]) return false;
        s.drawerTaken[idx] = true; int c = 1500 + rand() % 1500; cashBag()->cash += c;
        snprintf(what, n, "TELLER DRAWER +$%d", c); return true;
    }
    if (s.trolleyTaken[idx] || !vaultOpenNow(s)) return false;
    if ((int)bags.size() >= econ::MAX_CARRY) return false;   // a vault trolley fills a whole bag
    Bag nb; nb.marked = (12000 + rand() % 6000) * (s.tailed ? 3 : 2) / 2; bags.push_back(nb);
    s.trolleyTaken[idx] = true;
    snprintf(what, n, "VAULT CASH +$%d", nb.marked); return true;
}
// ---------------------------------------------------------------- armoured truck deliveries (the truck itself lives in heists.cpp)
int deliveryDue(float x, float z, float r, float soonMin) {
    for (int i = 0; i < (int)stores.size(); i++) {
        Store &s = stores[i];
        if (s.L.type != BANK || dist(x, z, s.L.x, s.L.z) > r || now() < s.closedUntil) continue;
        for (int k = 0; k < 7; k++) {
            int dh = s.truckHour + k * 4, dayOff = dh / 24; dh %= 24;
            float at = (day + dayOff) * 1440.f + dh * 60.f, until = at - now();
            if (until < 0 || until > soonMin) continue;
            int slot = (day + dayOff) * 24 + dh;
            if (s.claimedSlot == slot) break;
            s.claimedSlot = slot; return i;
        }
    }
    return -1;
}
void truckParked(int i, bool on, bool tailed) {
    if (i < 0 || i >= (int)stores.size()) return;
    stores[i].truckHere = on; stores[i].tailed = on && tailed;
    if (on) for (int k = 0; k < 3; k++) stores[i].trolleyTaken[k] = false;   // a fresh delivery on the trolleys
}
void cancelDelivery(int i) { if (i >= 0 && i < (int)stores.size()) { stores[i].skipSlot = stores[i].claimedSlot; stores[i].truckHere = false; } }
void frontRoad(int i, float &x, float &z, float &h) { const Layout &L = stores[i].L; x = L.x + sinf(L.h) * 10.5f; z = L.z + cosf(L.h) * 10.5f; h = L.h + PI / 2; }
const char *storeName(int i) { static char b[48]; snprintf(b, sizeof b, "%s %s", world::districtName(stores[i].district), TYPE_NAME[stores[i].L.type]); for (char *c = b; *c; c++) *c = (char)toupper(*c); return b; }
int bankCash() {
    int sum = 0;
    for (int i = 0; i < econ::CREW; i++) if (crew::handy(i)) { for (auto &b : econ::carry[i]) { sum += b.cash; b.cash = 0; } econ::tidy(econ::carry[i]); }   // hers as well
    ledger::tag(ledger::HEISTS); wallet::bank += sum;   // laundered straight into the account
    // a robbery you got home from is a robbery that's over
    if (robbing && act >= 0 && dist(P.x, P.z, stores[act].L.x, stores[act].L.z) > 60) finishRobbery();
    return sum;
}

// ---------------------------------------------------------------- drawing
bool blip(int i, float &x, float &z, RGB &c, const char *&ch) {
    int n = (int)stores.size();
    if (i < 0 || i >= n + (int)fences.size()) return false;
    if (i >= n) { x = fences[i - n].x; z = fences[i - n].z; c = mk(MK_SELL); ch = mi(MI_FENCE); return true; }
    Store &s = stores[i];
    x = s.L.x; z = s.L.z;
    bool vault = vaultOpenNow(s);
    c = now() < s.closedUntil ? mkOff(MK_EARN) : vault && fmodf(minutes, 2.f) < 1 ? mk(MK_YOURS) : mk(MK_EARN);   // the vault standing open: it flashes
    static const int IC[NTYPES] = {MI_GAS, MI_BASKET, MI_PAWN, MI_GEM, MI_BANK}; ch = mi(IC[s.L.type]);
    return true;
}
bool hostileNear(float x, float z, float r, float &hx, float &hz) {
    float best = r;
    bool f = false;
    for (auto &n : npcs) if (n.state == N_FIGHT) { float d = dist(n.x, n.z, x, z); if (d < best) { best = d; hx = n.x; hz = n.z; f = true; } }
    return f;
}
void look(Look &o) {
    memset(&o, 0, sizeof o); o.type = -1; o.store = act; o.eta = o.arm = -1; o.armed = armed(); o.robbing = robbing; o.hostage = hostageHeld(); o.clean = cleanJobs; o.clicks = crackStep; o.cracking = cracking; o.picking = picking; o.till = regState; if (act < 0) return;
    const Store &s = stores[act]; o.near = true; o.cam = s.camAlive && !s.tapeGone; o.filmed = camSaw; if (report == 1) o.eta = etaT; if (s.armT > 0 && !s.alarmOff && !report) o.arm = s.armT; o.type = s.L.type; o.inside = P.car < 0 && inRoom(s, P.x, P.z); o.safeOpen = s.safeOpen; o.alarmOff = s.alarmOff; o.tapes = s.tapeGone; o.backOpen = s.backOpen; for (int k = 0; k < 3; k++) { o.drawers += s.drawerTaken[k]; o.trolleys += s.trolleyTaken[k]; } V3 p; o.atSafe = o.inside && !s.safeOpen && point(PT_SAFE, 0, p) && dist(P.x, P.z, p.x, p.z) < 2.2f;
}
bool doug = false; bool clerkDead() { return act >= 0 && !npcs.empty() && npcs[0].role == R_CLERK && npcs[0].state == N_DEAD; }
void fresh(int i) { if (i < 0 || i >= (int)stores.size()) return; Store &s = stores[i]; s.closedUntil = -1; s.safeOpen = s.alarmOff = s.tapeGone = false; s.camAlive = true; if (act == i) { act = -1; npcs.clear(); } }   // morning again
bool fenceSpot(int i, float &x, float &z) { if (i < 0 || i >= (int)fences.size()) return false; x = fences[i].x; z = fences[i].z; return true; }
void stageBank(int i) { if (i < 0 || i >= (int)stores.size()) return; lulled = true; vaultKey = false; fresh(i); Store &s = stores[i]; for (bool &b : s.drawerTaken) b = false; for (bool &b : s.trolleyTaken) b = false; }
bool shutNow(int i) { return i >= 0 && i < (int)stores.size() && (now() < stores[i].closedUntil || nightShut(stores[i])); }
int passing(float x, float z, float r) { int b = -1; for (int i = 0; i < (int)stores.size(); i++) { const float d = dist(x, z, stores[i].L.x, stores[i].L.z); if (d < r && !shutNow(i)) { r = d; b = i; } } return b; }
bool openNow(int i) { return i >= 0 && i < (int)stores.size() && now() >= stores[i].closedUntil; }
bool point(int what, int n, V3 &p) {
    if (act < 0) return false; const Store &s = stores[act]; const Layout &L = s.L; const float hw = L.w / 2; auto one = [&](V3 q, float up) { if (n) return false; p = q; p.y = L.floorY + up; return true; };
    if (what == PT_CLERK || what == PT_HOSTAGE || what == PT_GUARD) {
        for (auto &q : npcs) { if (q.role < 0 || q.state == N_KO || q.state == N_DEAD || q.state == N_GONE || q.state == N_FLEE) continue; const bool yes = what == PT_CLERK ? q.role == R_CLERK || (q.role == R_TELLER && L.type == BANK) : what == PT_GUARD ? q.role == R_GUARD : q.role != R_GUARD && (q.state == N_DOWN || q.state == N_HANDSUP); if (yes && n-- == 0) { p = {q.x, L.floorY + (q.state == N_DOWN ? 1.6f : 2.9f), q.z}; return true; } } return false;
    }
    if (what == PT_TILL) return one(L.type == PAWN ? L.at(0, -5.9f) : L.type == JEWEL ? L.at(0, -7.7f) : L.at(hw - 4.2f, -3.0f), 1.9f); if (what == PT_ALARM) return !s.alarmOff && one(panelAt(L), 2.2f); if (what == PT_DESK) return !s.tapeGone && one(deskAt(L), 1.8f);
    if (what == PT_BACK) return L.back && !s.backOpen && one(L.at(L.bx, -L.d - 0.55f), 2.6f); if (what == PT_SAFE) return !s.safeOpen && one(L.type == BANK ? L.at(-10.8f, -19.0f) : L.type == PAWN ? L.at(-hw + 1.2f, -L.d + 1.0f) : L.at(hw - 1.2f, -L.d + 1.0f), 1.9f);
    if (what == PT_NOTE) { if (n || s.codeKnown || s.safeOpen) return false; p = {s.noteX, (s.noteInside ? L.floorY : world::height(s.noteX, s.noteZ)) + 1.2f, s.noteZ}; return true; } if (what == PT_CAM) return s.camAlive && !s.tapeGone && one(L.at(hw - 0.65f, -0.7f), 3.6f); if (what == PT_VAULT) return L.type == BANK && (vaultOpenNow(s) || vaultAlarmT >= 0) && !(s.trolleyTaken[0] && s.trolleyTaken[1] && s.trolleyTaken[2]) && one(L.at(7.2f, -14.0f), 2.2f);
    if (what == PT_DOOR) return one(L.at(0, 0), 2.6f); if (what == PT_DRAWER) { for (int k = 0; k < 3; k++) if (!s.drawerTaken[k] && n-- == 0) { p = L.at((k - 1) * 5.0f - 0.5f, -8.9f); p.y = L.floorY + 1.8f; return true; } } return false;
}
bool inActiveRoom(float x, float z) { return act >= 0 && inRoom(stores[act], x, z, 0.5f); }
// the way in or out of the active store: a point just outside and just inside the door
bool doorPoints(float &ox, float &oz, float &ix, float &iz) {
    if (act < 0) return false;
    V3 a = stores[act].L.at(0, 1.6f), b = stores[act].L.at(0, -1.4f);
    ox = a.x; oz = a.z; ix = b.x; iz = b.z; return true;
}
bool coverSpot(int slot, float &x, float &z, float &h) {
    if (act < 0 || npcs.empty()) return false;
    const Layout &L = stores[act].L;
    float side = (slot % 2) ? 1.f : -1.f;
    V3 p = L.type == BANK ? L.at(side * 3.5f, -4.5f) : L.at(side * 1.1f, -2.2f);
    x = p.x; z = p.z;
    // face whoever matters: the clerk (or the middle teller)
    const Npc &t = npcs[L.type == BANK ? 1 : 0];
    h = atan2f(t.x - x, t.z - z);
    return true;
}
void debugStores() {
    int n[NTYPES] = {0}, has[32] = {0}, dn = 0; for (auto &s : stores) { n[s.L.type]++; if (s.L.type == MART && s.district < 32) has[s.district]++; } for (int d = 0; d < world::NTURF; d++) dn += has[d] > 0;
    for (int d = 0; d < world::NTURF; d++) if (!has[d]) printf("NO 25/8 IN %s\n", world::districtName(d)); { int b[NTYPES] = {0}; for (auto &s : stores) b[s.L.type] += s.L.back; printf("BACKDOORS mart %d pawn %d jewel %d\n", b[MART], b[PAWN], b[JEWEL]); } printf("STORES %d (%d planned) gas %d mart %d pawn %d jewel %d bank %d | districts with a 25/8 %d of %d\n", (int)stores.size(), (int)(sizeof PLAN / sizeof *PLAN), n[GAS], n[MART], n[PAWN], n[JEWEL], n[BANK], dn, world::NTURF); fflush(stdout);
}
void debugCode() { if (act >= 0) { stores[act].codeKnown = true; stores[act].truckHour = (int)(minutes / 60); } }
bool debugLocal(float lx, float lz, float &x, float &z) {
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < (int)stores.size(); i++) { float d = dist(P.x, P.z, stores[i].L.x, stores[i].L.z); if (d < bd) { bd = d; best = i; } }
    if (best < 0) return false;
    V3 p = stores[best].L.at(lx, lz); x = p.x; z = p.z; return true;
}
void debugBack(float &x, float &z, int n) { for (auto &s : stores) if (s.L.back && n-- <= 0) { V3 p = s.L.at(s.L.bx, -s.L.d - 1.2f); x = p.x; z = p.z; return; } }
void debugGoto(float &x, float &z, int type) {
    if (type == 9 && !fences.empty()) { x = fences[0].x; z = fences[0].z + 1; return; }
    for (auto &s : stores) if (type < 0 || s.L.type == type) { V3 p = s.L.at(0, 3); x = p.x; z = p.z; return; }
}
static void drawSight(float tm); static void drawStealthHUD();
static void quadFlat(VtxVec &v, float x, float y, float z, float r, RGB c, uint8_t a) {
    Vtx q[6] = {{x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z-r,1,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},
                {x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},{x-r,y,z+r,0,1,c.r,c.g,c.b,a}};
    v.insert(v.end(), q, q + 6);
}
static void drawBack(MeshBuilder &m, VtxVec &glow, const Store &s, float tm);
void debugCalm() { for (int i = (int)npcs.size() - 1; i >= 0; i--) { if (npcs[i].role == R_CUSTOMER) npcs.erase(npcs.begin() + i); else { npcs[i].nextLook = 1e9f; npcs[i].lookT = 0; } } }
void drawWorld(float tm) {
    static MeshBuilder m; static VtxVec glow; static uint32_t turn = 0;   // kept from frame to frame: they grow once, and with nothing going on they're redone every other frame
    const bool redo = act >= 0 || (turn++ & 1) == 0; if (redo) { m.v.clear(); glow.clear(); }
    auto lbox = [&](const Layout &L, float lx0, float lz0, float lx1, float lz1, float ya, float yb, RGB c) {
        V3 a = L.at(lx0, lz0, ya), b = L.at(lx1, lz1, yb);
        m.box(std::min(a.x, b.x), a.y, std::min(a.z, b.z), std::max(a.x, b.x), b.y, std::max(a.z, b.z), c);
    };
    if (redo) for (size_t i = 0; i < stores.size(); i++) {
        Store &s = stores[i]; const Layout &L = s.L;
        if (dist(P.x, P.z, L.x, L.z) > 140) continue;
        { V3 c = L.at(0, -L.d / 2, 1.5f); if (act != (int)i && !cull::sphere(c.x, c.y, c.z, (L.w + L.d) * 0.6f + 5)) continue; }   // not in the picture
        float hw = L.w / 2;
        bool closed = now() < s.closedUntil || nightShut(s);
        // dynamic fittings
        if (L.back) drawBack(m, glow, s, tm);
        V3 sp = L.type == BANK ? L.at(-10.8f, -19.0f) : L.type == PAWN ? L.at(-hw + 1.2f, -L.d + 1.0f) : L.at(hw - 1.2f, -L.d + 1.0f);
        m.box(sp.x - 0.5f, sp.y, sp.z - 0.5f, sp.x + 0.5f, sp.y + 1.1f, sp.z + 0.5f, rgb(70, 75, 85));                      // safe
        if (s.safeOpen) m.box(sp.x - 0.45f, sp.y + 0.1f, sp.z - 0.45f, sp.x + 0.45f, sp.y + 1.0f, sp.z + 0.45f, rgb(20, 20, 24));
        else m.cylinder({sp.x, sp.y + 1.1f, sp.z}, 0.22f, 0.22f, 0.05f, 8, rgb(220, 200, 90));
        if (s.camAlive) {                                                                                                 // camera with a red eye
            V3 c = L.at(hw - 0.65f, -0.7f, L.type == BANK ? 4.0f : 3.0f);
            m.box(c.x - 0.25f, c.y, c.z - 0.25f, c.x + 0.25f, c.y + 0.3f, c.z + 0.25f, rgb(230, 230, 235));
            if (fmodf(tm, 1.f) < 0.5f) quadFlat(glow, c.x, c.y + 0.35f, c.z, 0.4f, rgb(255, 40, 40), 220);
        }
        if (L.type == JEWEL) for (int k = 0; k < 6; k++) {
            float cx = (k % 3 - 1) * 4.0f, cz = k < 3 ? -2.9f : -5.6f;
            if (!s.caseSmashed[k]) {
                lbox(L, cx - 0.9f, cz - 0.4f, cx + 0.9f, cz + 0.4f, 0.75f, 1.25f, rgb(170, 220, 240));
                for (int g = 0; g < 3; g++) lbox(L, cx - 0.6f + g * 0.5f, cz - 0.15f, cx - 0.4f + g * 0.5f, cz + 0.15f, 0.76f, 0.86f, g == 1 ? rgb(80, 220, 255) : rgb(255, 210, 60));
            } else lbox(L, cx - 0.9f, cz - 0.4f, cx + 0.9f, cz + 0.4f, 0.75f, 0.78f, rgb(80, 65, 57));
        }
        if (L.type == BANK) {
            bool open = vaultOpenNow(s) || (act == (int)i && vaultAlarmT >= 0);
            if (!open) lbox(L, 6.0f, -13.55f, 8.5f, -13.05f, 0, 3.4f, rgb(150, 155, 165));                                   // vault door, shut
            else lbox(L, 8.4f, -15.9f, 8.9f, -13.4f, 0, 3.4f, rgb(150, 155, 165));                                          // swung open
            V3 wh = open ? L.at(8.65f, -14.6f, 1.7f) : L.at(7.25f, -13.0f, 1.7f);
            m.cylinder({wh.x, wh.y, wh.z}, 0.6f, 0.6f, 0.1f, 8, rgb(210, 190, 90));
            for (int k = 0; k < 3; k++) {
                V3 t = L.at(4.8f + k * 2.2f, -18.0f);
                m.box(t.x - 0.5f, t.y, t.z - 0.4f, t.x + 0.5f, t.y + 0.9f, t.z + 0.4f, rgb(125, 114, 98));
                if (!s.trolleyTaken[k]) m.box(t.x - 0.45f, t.y + 0.9f, t.z - 0.35f, t.x + 0.45f, t.y + 1.3f, t.z + 0.35f, rgb(90, 170, 80));
            }
            for (int k = 0; k < 3; k++) if (!s.drawerTaken[k] || act != (int)i) {
                V3 d = L.at((k - 1) * 5.0f - 0.5f, -7.8f, 1.3f);
                m.box(d.x - 0.25f, d.y, d.z - 0.2f, d.x + 0.25f, d.y + 0.08f, d.z + 0.2f, rgb(90, 170, 80));
            }
        }
        if (closed) {   // shutter over the doorway
            lbox(L, -1.5f, -0.3f, 1.5f, 0.1f, 0, 3.0f, rgb(150, 150, 155));
            for (int k = 0; k < 6; k++) lbox(L, -1.5f, 0.1f, 1.5f, 0.14f, 0.3f + k * 0.45f, 0.36f + k * 0.45f, rgb(110, 110, 115));
        }
        // the code note, a bright scrap of paper
        if (!s.codeKnown && dist(P.x, P.z, s.noteX, s.noteZ) < 40) {
            float y = s.noteInside ? L.floorY + 0.85f : world::height(s.noteX, s.noteZ) + 0.08f;
            m.box(s.noteX - 0.18f, y, s.noteZ - 0.13f, s.noteX + 0.18f, y + 0.02f, s.noteZ + 0.13f, rgb(255, 250, 200));
            quadFlat(glow, s.noteX, y + 0.05f, s.noteZ, 0.5f + 0.15f * sinf(tm * 6), rgb(255, 240, 120), 160);
        }
        // interior lights after dark
        if (!closed) { V3 c = L.at(0, -L.d / 2, 0.08f); quadFlat(glow, c.x, c.y, c.z, std::max(L.w, L.d) * 0.45f, rgb(255, 230, 170), 45); }
    }
    // register cash bag on the counter
    if (act >= 0 && regState == 1) {
        const Layout &L = stores[act].L; float hw = L.w / 2;
        V3 r = L.type == PAWN ? L.at(0, -5.9f, 1.05f) : L.type == JEWEL ? L.at(0, -7.7f, 1.12f) : L.at(hw - 4.2f, -3.0f, 1.15f);
        m.box(r.x - 0.3f, r.y, r.z - 0.25f, r.x + 0.3f, r.y + 0.35f, r.z + 0.25f, rgb(40, 40, 45));
        quadFlat(glow, r.x, r.y + 0.4f, r.z, 0.8f + 0.2f * sinf(tm * 6), rgb(120, 255, 120), 170);
    }
    // fences: a guy in a doorway
    for (auto &f : fences) if (dist(P.x, P.z, f.x, f.z) < 120) peds::drawFixture(f.x, f.z, atan2f(P.x - f.x, P.z - f.z), 0xFE11CEu, 0, false);
    drawArrays(m.v.data(), (int)m.v.size());
    drawSight(tm);
    // people
    if (act >= 0) for (int i = 0; i < (int)npcs.size(); i++) {
        Npc &n = npcs[i];
        if (n.state == N_GONE) continue;
        float lie = n.state == N_DEAD || n.state == N_KO ? 1.f : 0.f;
        bool up = n.state == N_HANDSUP || n.state == N_HOSTAGE || (n.state == N_DOWN && n.role != R_CUSTOMER);
        uint32_t look = n.role == R_GUARD ? 0xC0FFEEu : n.role == R_TELLER && (n.look & ~31u) != cast::CAST ? (n.look | 1u) : n.look;
        const int kind = n.role == R_GUARD ? cast::COP : n.role == R_TELLER ? cast::BANKER : n.role == R_CLERK ? (stores[act].L.type == JEWEL ? cast::BANKER : cast::CLERK) : cast::CIV;
        const int doing = n.state == N_DOWN && n.role == R_CUSTOMER ? cast::C_COWER : n.state == N_CALL ? cast::C_PHONE : n.state == N_FIGHT ? cast::C_GUARD : -1;
        peds::drawFixture(n.x, n.z, n.h, look, lie, up && doing != cast::C_COWER, kind, doing);
        if (n.state == N_CALL) {   // phone to the ear
            VtxVec ph; quadFlat(ph, n.x, world::height(n.x, n.z) + 4.2f, n.z, 0.45f, rgb(255, 255, 255), 255);
            MeshBuilder pm; pm.box(n.x - 0.2f, world::height(n.x, n.z) + 4.0f, n.z - 0.12f, n.x + 0.2f, world::height(n.x, n.z) + 4.6f, n.z + 0.12f, rgb(40, 32, 28));
            drawArrays(pm.v.data(), (int)pm.v.size());
        }
        if (n.state == N_FIGHT && n.role == R_CLERK) {
            MeshBuilder gm; float y = world::height(n.x, n.z) + 2.4f;
            gm.box(n.x + sinf(n.h) * 0.4f - 0.06f, y, n.z + cosf(n.h) * 0.4f - 0.06f, n.x + sinf(n.h) * 1.2f + 0.06f, y + 0.1f, n.z + cosf(n.h) * 1.2f + 0.06f, rgb(40, 40, 45));
            drawArrays(gm.v.data(), (int)gm.v.size());
        }
    }
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    drawArrays(glow.data(), (int)glow.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
#include "backdraw.inc"
#include "masks.inc"
void drawHUD() {
    if (holdWhat >= 0 && holdT > 0.05f) {   // hold-triangle progress
        static const float NEED[10] = {1, 2.5f, 1.5f, 1.8f, 3, 1, 1.5f, 1.3f, 1.4f, 1.4f}; float need = NEED[holdWhat];
        float w = 200, x = SCREEN_W / 2 - w / 2, y = SCREEN_H - 150;
        rect2D(x - 3, y - 3, w + 6, 20, rgb(19, 16, 14));
        rect2D(x, y, w * clampf(holdT / need, 0, 1), 14, rgb(120, 220, 120));
    }
    // safe-cracking dial
    if (cracking && act >= 0) {
        Store &s = stores[act];
        float cx = SCREEN_W / 2, cy = SCREEN_H / 2 - 30, r = 80;
        circle2D(cx + 6, cy + 6, r + 12, rgb(0, 0, 0), 120, 32);
        circle2D(cx, cy, r + 12, rgb(19, 16, 14), 255, 32);
        // the dial face is white when you're not touching it or you're far off; it turns greener the closer
        // you get, and goes full bright green (with a pulse) when you're on the sweet spot
        int target = s.code[crackStep];
        float off = fabsf(dial - target); off = std::min(off, 40 - off);
        bool onSpot = crackTouch && off < 0.9f;
        float k = crackTouch ? clampf(1 - (off - 0.9f) / 9.f, 0, 1) : 0;
        k = k * k;                                                   // stays white-ish until you're properly close
        RGB face = onSpot ? rgb(40, 230, 80) : rgb((uint8_t)(245 - k * 175), (uint8_t)(245 - k * 45), (uint8_t)(245 - k * 165));
        if (onSpot) { float p = 0.5f + 0.5f * sinf(now() * 40); circle2D(cx, cy, r + 12 + p * 6, rgb(120, 255, 140), 120, 32); }
        circle2D(cx, cy, r, face, 255, 32);
        circle2D(cx, cy, r * 0.55f, shade(face, 0.86f), 255, 24);    // hub
        for (int t = 0; t < 40; t += 5) {
            float a = t / 40.f * 2 * PI - dial / 40.f * 2 * PI;
            circle2D(cx + sinf(a) * (r - 12), cy - cosf(a) * (r - 12), t % 10 ? 3 : 5, rgb(19, 16, 14), 255, 6);
        }
        rect2D(cx - 4, cy - r - 18, 8, 22, rgb(255, 60, 60));
        char b[48]; snprintf(b, sizeof b, "%02d", (int)roundf(dial) % 40);
        text2D(cx - textWidth(b, 3.4f) / 2, cy - 12, b, 3.4f, rgb(19, 16, 14));
        for (int k = 0; k < 3; k++) {
            const char *t = k < crackStep ? "OK" : "--";
            text2D(cx - 90 + k * 70, cy + r + 24, t, 2.6f, k < crackStep ? rgb(120, 255, 120) : rgb(200, 200, 200));
        }
        if (crackHold > 0) rect2D(cx - 60, cy + r + 56, 120 * clampf(crackHold / 0.6f, 0, 1), 8, rgb(255, 220, 60));
        const char *h = "RIGHT STICK: TURN   O: GIVE UP";
        text2D(cx - textWidth(h, 1.8f) / 2, cy - r - 52, h, 1.8f, rgb(255, 230, 90));
        return;
    }
    drawStealthHUD();
    if (act < 0 || (!robbing && report == 0 && !hostageHeld())) {
        if (maskOn) text2D(20, SCREEN_H - 200, "MASKED", 2.0f, rgb(255, 80, 80));
        return;
    }
    Store &s = stores[act]; const Layout &L = s.L;
    char b[80]; const RGB tc = mix(TYPE_COL[L.type], rgb(255, 255, 255), 0.2f); snprintf(b, sizeof b, "%s", TYPE_NAME[L.type]); const hud::Card q = hud::task2D("ROBBERY", tc, b, 440, 62, 16, report == 1 ? 26.f : 0.f); const float w = q.w, x = q.x, y = q.y - 27;
    // what there is, and how much of it you've had: a chip each
    float cx = x + 18; auto chip = [&](const char *t, int st, float k) {   // st: 0 not yet, 1 now, 2 done
        const float cw = textWidth(t, 1.5f) + 22; hud::slant2D(cx - 2, y + 34, cw + 4, 22, 5, hud::INK, 255); hud::slant2D(cx, y + 36, cw, 18, 4, st == 2 ? rgb(84, 176, 96) : rgb(92, 76, 66), 255); if (st == 1) hud::slant2D(cx, y + 36, cw * clampf(k, 0, 1), 18, 4, rgb(236, 168, 50), 255); text2D(cx + 11, y + 40, t, 1.5f, st ? rgb(255, 255, 255) : rgb(206, 189, 161), 255, 0, false); cx += cw + 7; };
    const int safe = s.safeOpen ? 2 : s.codeKnown ? 1 : 0; const char *sf = s.safeOpen ? "SAFE" : s.codeKnown ? "SAFE: YOU'VE GOT THE CODE" : "SAFE";
    if (L.type == BANK) { int dr = 0, tr = 0; for (int k = 0; k < 3; k++) { dr += s.drawerTaken[k]; tr += s.trolleyTaken[k]; } char d[24]; snprintf(d, sizeof d, "DRAWERS %d/3", dr); chip(d, dr >= 3 ? 2 : 1, dr / 3.f); chip(s.codeKnown && !s.safeOpen ? "SAFE: GOT CODE" : "SAFE", safe, 1); const bool vo = vaultOpenNow(s) || vaultAlarmT >= 0; char v[24]; snprintf(v, sizeof v, vo ? "VAULT %d/3" : "VAULT", tr); chip(v, tr >= 3 ? 2 : vo ? 1 : 0, tr / 3.f + 0.05f); }
    else if (L.type == JEWEL) { int sm = 0; for (int k = 0; k < 6; k++) sm += s.caseSmashed[k]; char d[24]; snprintf(d, sizeof d, "CASES %d/6", sm); chip(d, sm >= 6 ? 2 : 1, sm / 6.f); chip(sf, safe, 1); }
    else { chip(regState == 0 ? "THE TILL" : regState == 1 ? "IT'S ON THE COUNTER" : regState == 2 ? "THE TILL" : "SMASH THE TILL", regState == 2 ? 2 : 1, regState == 0 ? robbing ? regProg : 0 : 1); chip(sf, safe, 1); }
    // heat line
    RGB hc; const char *ht;
    int calling = 0; for (auto &n : npcs) if (n.state == N_CALL) calling++;
    if (report == 2) { ht = "POLICE ON SCENE"; hc = rgb(255, 80, 80); snprintf(b, sizeof b, "%s", ht); }
    else if (report == 1) { int sec = (int)ceilf(etaT); (void)sec; snprintf(b, sizeof b, "COPS ON THE WAY"); hc = fmodf(etaT, 0.5f) < 0.25f ? rgb(255, 80, 80) : rgb(255, 255, 255); }
    else if (calling) { snprintf(b, sizeof b, "WITNESS CALLING - STOP THEM!"); hc = fmodf(now(), 1.f) < 0.5f ? rgb(255, 160, 60) : rgb(255, 255, 255); }
    else { snprintf(b, sizeof b, "NOT REPORTED%s", s.camAlive && !maskOn ? " - CAMERA'S ON YOU" : ""); hc = rgb(120, 220, 120); }
    if (report == 1) hud::clock2D(x + w + 6, y + 38, 28, etaT, etaFull(etaT), rgb(255, 170, 80)); text2D(x + 18, y + 66, b, 1.8f, hc, 255, 0, false);
    // gray stars while it's only been reported
    if (report == 1) for (int k = 0; k < reportStars; k++) star2D(x + w - 24 - k * 24, y + 73, 10, rgb(163, 150, 128), (uint8_t)(fmodf(now(), 1.f) < 0.5f ? 255 : 150));
    if (!maskOn && robbing) text2D(x + w - (report == 1 ? 40 : 14) - textWidth("NO MASK", 1.6f), y + 40, "NO MASK", 1.6f, rgb(255, 120, 120), 255, 0, false);
    bool reach = false; if (robbing && !hostageHeld() && P.car < 0 && armed()) for (auto &n : npcs) if ((n.state == N_DOWN || n.state == N_HANDSUP || n.state == N_IDLE) && n.role != R_GUARD && n.role >= 0 && dist(n.x, n.z, P.x, P.z) < 1.8f) reach = true;   // only when there's somebody to grab
    const float hy = y + 106; if (hostageHeld()) hud::drawPrompt(SCREEN_W / 2 + 60, hy, P.car < 0 && inRoom(s, P.x, P.z) ? "COPS HOLD THEIR FIRE. WALK OUT   SQUARE: LET GO" : "COPS HOLD THEIR FIRE   SQUARE: LET GO", 1.9f, 255, 1, rgb(255, 230, 90));
    else if (robbing && regState == 0 && L.type != BANK && L.type != JEWEL && stallT > 0.6f) hud::drawPrompt(SCREEN_W / 2 + 60, hy, "KEEP THEM COVERED   L: SHOUT", 1.9f, 255, 1, rgb(255, 90, 90));
    else if (reach) hud::drawPrompt(SCREEN_W / 2 + 60, hy, "SQUARE: TAKE THEM HOSTAGE", 1.9f, 255, 1, rgb(255, 230, 90));
}
}
