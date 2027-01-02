// Things to do between jobs (CTW / classic GTA): unique stunt jumps off ramps in the parks and beaches,
// dumpster diving, hidden packages, rampages, street races and time trials.
#include "act.h"
#include "mapicons.h"
#include "citymap.h"
#include "hud.h"
#include "audio.h"
#include <stdlib.h>
#include <string.h>
#include <algorithm>

namespace extras {
using act::dist; using act::rnd;
struct Rng { uint32_t s; float f() { s = s * 1664525u + 1013904223u; return (s >> 8) / 16777216.f; } int i(int n) { return (int)(f() * n) % n; } };

// ---------------------------------------------------------------- stunt ramps
struct Ramp { float x, z, h, len, wid, hgt, need; bool done; };   // (x,z) = foot of the ramp, h = launch direction
static std::vector<Ramp> ramps;
// world::height() asks this on every call (cars, peds, fx...): a coarse 64 m grid flags the few
// cells with a ramp nearby, so almost every query is one byte lookup
enum { RG = 64, RGN = world::SIZE / RG };
static uint8_t rampGrid[RGN * RGN];
static void buildRampGrid() {
    memset(rampGrid, 0, sizeof rampGrid);
    for (auto &r : ramps) {
        int x0 = std::max(0, (int)floorf((r.x - 15) / RG)), x1 = std::min(RGN - 1, (int)floorf((r.x + 15) / RG));
        int z0 = std::max(0, (int)floorf((r.z - 15) / RG)), z1 = std::min(RGN - 1, (int)floorf((r.z + 15) / RG));
        for (int j = z0; j <= z1; j++) for (int i = x0; i <= x1; i++) rampGrid[j * RGN + i] = 1;
    }
}
float rampH(float x, float z) {
    if (x < 0 || z < 0) return 0; const int gi = (int)(x * (1.f / RG)), gj = (int)(z * (1.f / RG));   // asked thousands of times a frame: no floorf, that's a library call on the Vita
    if (gi >= RGN || gj >= RGN || !rampGrid[gj * RGN + gi]) return 0;
    float best = 0;
    for (auto &r : ramps) {
        float dx = x - r.x, dz = z - r.z;
        if (fabsf(dx) > 14 || fabsf(dz) > 14) continue;
        float fx = sinf(r.h), fz = cosf(r.h);
        float a = dx * fx + dz * fz, s = dx * fz - dz * fx;
        if (a < 0 || a > r.len || fabsf(s) > r.wid / 2) continue;
        best = std::max(best, a / r.len * r.hgt);
    }
    return best;
}
bool clearZone(float x, float z) {
    for (auto &r : ramps) {
        float dx = x - r.x, dz = z - r.z; if (fabsf(dx) > 70 || fabsf(dz) > 70) continue;
        float fx = sinf(r.h), fz = cosf(r.h), a = dx * fx + dz * fz, s = dx * fz - dz * fx;
        if (a > -6 && a < r.len + 50 && fabsf(s) < 7) return true;
    }
    return false;
}
static void genRamps() {
    Rng g{0xC0FFEE};
    static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {1, 0, -1, 0};
    for (int tries = 0; tries < 80000 && ramps.size() < 20; tries++) {
        int cx = 30 + g.i(world::NC - 60), cz = 30 + g.i(world::NC - 60);
        float x = cx * 8 + 4.f, z = cz * 8 + 4.f;
        uint8_t c = world::cellAt(x, z);
        if (c != world::C_PARK && c != world::C_BEACH && c != world::C_PLAZA) continue;
        if (x > 3050 && z > 2680 && z < 2800) continue;   // Ferro Creek banks: its jumps are hand-placed (keeps the old ramps' order)
        int di = world::districtAt(x, z); if (di >= 0 && world::DISTRICTS[di].style == world::S_FOREST) continue;
        int d = g.i(4);
        // a road behind for the run-up, and open ground ahead for the landing
        { uint8_t b1 = world::cellAt(x - DX[d] * 8, z - DZ[d] * 8), b2 = world::cellAt(x - DX[d] * 16, z - DZ[d] * 16);
          if (!(b1 == world::C_ROAD || (b1 == world::C_WALK && b2 == world::C_ROAD))) continue; }
        bool clear = true;
        for (int k = 1; k <= 6 && clear; k++) { uint8_t a = world::cellAt(x + DX[d] * 8 * k, z + DZ[d] * 8 * k); clear = a == world::C_PARK || a == world::C_BEACH || a == world::C_PLAZA || a == world::C_ROAD || a == world::C_WALK; }
        if (!clear) continue;
        bool far = true; for (auto &r : ramps) if (dist(r.x, r.z, x, z) < 200) far = false;
        if (!far) continue;
        Ramp r; r.x = x - DX[d] * 3.5f; r.z = z - DZ[d] * 3.5f; r.h = atan2f((float)DX[d], (float)DZ[d]); r.len = 9; r.wid = 4.5f; r.hgt = 2.9f; r.need = 20; r.done = false;
        ramps.push_back(r);
    }
}
// hand-placed signature jumps, appended after the generated ones (save slots stay in order):
// Ferro Creek's two bridge-out streets, down two piers, along Sunset beach and the Golden Fields park road
static void addRamp(float x, float z, float h, float need) {
    float fx = sinf(h), fz = cosf(h);
    uint8_t a = world::cellAt(x - fx * 10, z - fz * 10), b = world::cellAt(x + fx * 30, z + fz * 30);
    if (a == world::C_WATER || b == world::C_WATER) return;
    Ramp r; r.x = x; r.z = z; r.h = h; r.len = 9; r.wid = 4.5f; r.hgt = 2.9f; r.need = need; r.done = false;
    ramps.push_back(r);
}
static void handRamps() {
    float ca, cb, c0, c1; world::creekJumps(ca, cb, c0, c1);
    addRamp(ca, c0 - 9.5f, 0, 18);          // Ferro Creek, southbound over the gap
    addRamp(cb, c1 + 9.5f, PI, 18);         // Ferro Creek, northbound
    for (auto &p : city::piers) if (p.kind == 0) {              // down the open wharves toward the tip
        if (p.vert) { float px = (p.x0 + p.x1) / 2, base = p.z0; for (float z = p.z0; z < p.z1; z += 8) if (world::cellAt(px, z) == world::C_PIER) base = z; if (base - p.z0 > 90) addRamp(px, base - 40, PI, 20); }
        else { float pz = (p.z0 + p.z1) / 2, base = p.x1; for (float x = p.x1 - 4; x > p.x0; x -= 8) if (world::cellAt(x, pz) == world::C_PIER) base = x; if (p.x1 - base > 90) addRamp(base + 40, pz, PI / 2, 20); }
    }
    for (float z : {2700.f, 3600.f}) {                          // along the Sunset beach sand
        for (float x = 130; x < 600; x += 8) if (world::cellAt(x, z) == world::C_BEACH && world::cellAt(x + 8, z) == world::C_BEACH && world::cellAt(x + 16, z) == world::C_BEACH) {
            addRamp(x + 14, z, z < 3200 ? 0 : PI, 20); break; }
    }
    for (int k : {1, 2}) {                                      // 19th Avenue where it cuts through Golden Fields
        float x = 13 * 96 + 8, z = 21 * 96 + 30 + k * 96;
        if (world::cellAt(x, z) == world::C_ROAD) addRamp(x, z, k == 1 ? 0 : PI, 20);
    }
}
static bool airOn = false; static float airX, airZ, airT; static int airRamp = -1; static int stuntsDone = 0;
static void updateStunts(float dt) {
    if (P.car < 0 || P.passenger) { airOn = false; return; }
    Car &c = cars[P.car];
    if (c.air && !airOn) {
        airOn = true; airX = c.x; airZ = c.z; airT = 0; airRamp = -1;
        for (size_t i = 0; i < ramps.size(); i++) {
            Ramp &r = ramps[i]; float ex = r.x + sinf(r.h) * r.len, ez = r.z + cosf(r.h) * r.len;
            if (dist(c.x, c.z, ex, ez) < 7) airRamp = (int)i;
        }
    }
    if (airOn) {
        airT += dt;
        if (!c.air) {
            airOn = false;
            float d = dist(airX, airZ, c.x, c.z);
            if (airRamp >= 0 && !ramps[airRamp].done && d >= ramps[airRamp].need && c.health > 0) {
                ramps[airRamp].done = true; stuntsDone++;
                int cash = 500 + stuntsDone * 50; wallet::earn(cash);
                char b[64]; snprintf(b, sizeof b, "UNIQUE STUNT BONUS! +$%d (%d/%d)", cash, stuntsDone, (int)ramps.size()); showPopup(b);
                playerEmote(EM_CHEER);
            } else if (airT > 1.1f && d > 18) {
                int cash = (int)(d * 2 + airT * 30); wallet::earn(cash);
                char b[64]; snprintf(b, sizeof b, "%s STUNT BONUS +$%d", airT > 2 ? "INSANE" : "SWEET", cash); showPopup(b);
            } else if (airRamp >= 0 && !ramps[airRamp].done) { char b[64]; char far_[16]; hud::away(far_, sizeof far_, d); snprintf(b, sizeof b, "%s - NOT FAR ENOUGH, FASTER!", far_); showPopup(b); if (getenv("SF_LOG")) printf("STUNT air %.2f d %.1f\n", airT, d); }
        }
    }
}

// ---------------------------------------------------------------- dumpsters
struct Dumpster { float x, z, h; int day; };
static std::vector<Dumpster> dumps;
static int diving = -1; static float diveT = 0; static int dumpsLooted = 0;
// digging (CTW PSP style): flick the stick the way each arrow points to shove the trash aside
static int digDir[4], digStep = 0; static bool digReady = true;
static void genDumpsters() {
    Rng g{0xD0D0};
    static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {1, 0, -1, 0};
    for (int tries = 0; tries < 40000 && dumps.size() < 90; tries++) {
        int cx = 20 + g.i(world::NC - 40), cz = 20 + g.i(world::NC - 40);
        float x = cx * 8 + 4.f, z = cz * 8 + 4.f;
        if (world::cellAt(x, z) != world::C_WALK || world::districtAt(x, z) < 0) continue;
        int d = g.i(4);
        if (world::cellAt(x + DX[d] * 8, z + DZ[d] * 8) != world::C_LOT) continue;
        bool far = true; for (auto &q : dumps) if (dist(q.x, q.z, x, z) < 90) far = false;
        if (!far) continue;
        dumps.push_back({x + DX[d] * 2.6f, z + DZ[d] * 2.6f, atan2f((float)DX[d], (float)DZ[d]), -1});
    }
}
// one down every other alley too. Asked for once the town's all been put somewhere, since the alleys go round it
static void alleyDumps() { static bool done = false; if (done) return; done = true; std::vector<V3> v; world::alleyBins(v); int n = 0; for (auto &p : v) { bool far = true; for (auto &q : dumps) if (dist(q.x, q.z, p.x, p.z) < 60) { far = false; break; } if (far) { dumps.push_back({p.x, p.z, p.y, -1}); n++; } } plat_log("alleys %d, bins in %d", (int)v.size(), n); }
static int nearDump() { for (size_t i = 0; i < dumps.size(); i++) if (act::near(dumps[i].x, dumps[i].z, 2.4f)) return (int)i; return -1; }
static void loot(Dumpster &d) {
    d.day = day; dumpsLooted++;
    float k = rnd(); char b[64];
    if (k < 0.28f) { int g = rand() % 6, n = 1 + rand() % 3, got = 0; for (int i = 0; i < n; i++) got += econ::addGoods(g); snprintf(b, sizeof b, got ? "FOUND %d %s!" : "FOUND GOODS - NO ROOM IN YOUR BAGS", got, econ::GOODS[g].name); }
    else if (k < 0.48f) { int c = 20 + rand() % 140; wallet::earn(c); snprintf(b, sizeof b, "FOUND $%d IN A SHOEBOX", c); }
    else if (k < 0.63f) { int w = rand() % 3 ? weapons::W_PISTOL : weapons::W_SMG, n = w == weapons::W_PISTOL ? 14 : 24; weapons::inv.ammo[w] += n; snprintf(b, sizeof b, "FOUND %d %s ROUNDS", n, weapons::DEFS[w].name); }
    else if (k < 0.69f) { weapons::inv.ammo[weapons::W_SHOTGUN] += 8; snprintf(b, sizeof b, "A SAWN-OFF'S WORTH OF SHELLS!"); }
    else if (k < 0.76f) { P.health = std::min(jobs::maxHealth(), P.health + 30); snprintf(b, sizeof b, "HALF A SANDWICH. STILL GOOD. +HEALTH"); }
    else if (k < 0.8f) { hurtPlayer(8, d.x, d.z, 1); snprintf(b, sizeof b, "A RAT BIT YOU!"); }
    else { static const char *J[] = {"JUST TRASH", "A SINGLE SOCK", "SOMEONE'S HOMEWORK", "A BROKEN UKULELE", "NOTHING. GROSS."}; snprintf(b, sizeof b, "%s", J[rand() % 5]); }
    showPopup(b);
}

// ---------------------------------------------------------------- hidden packages
enum { NPKG = 40 };
struct Pkg { float x, z; };
static std::vector<Pkg> pkgs; static uint64_t pkgGot = 0;
static int pkgCount() { int n = 0; for (int i = 0; i < NPKG; i++) n += (pkgGot >> i) & 1; return n; }
static void genPackages() {
    Rng g{0xBEEF5};
    for (int tries = 0; tries < 60000 && (int)pkgs.size() < NPKG; tries++) {
        int cx = 20 + g.i(world::NC - 40), cz = 20 + g.i(world::NC - 40);
        float x = cx * 8 + 2 + g.f() * 4, z = cz * 8 + 2 + g.f() * 4;
        uint8_t c = world::cellAt(x, z);
        if (c != world::C_PARK && c != world::C_BEACH && c != world::C_PIER && c != world::C_PLAZA && !(c == world::C_WALK && g.f() < 0.15f)) continue;
        float px, pz; if (world::collide(x, z, 0.8f, 0.6f, world::height(x, z), px, pz)) continue;
        bool far = true; for (auto &q : pkgs) if (dist(q.x, q.z, x, z) < 160) far = false;
        if (!far) continue;
        pkgs.push_back({x, z});
    }
}
static void rewardPackage() {
    int n = pkgCount(); char b[72];
    wallet::earn(100);
    if (n == 10) { econ::bagCap += 5; snprintf(b, sizeof b, "10 PACKAGES! BAGS HOLD 5 MORE"); }
    else if (n == 20) { wallet::earn(5000); snprintf(b, sizeof b, "20 PACKAGES! +$5000"); }
    else if (n == 30) { for (int w = 1; w < weapons::NW; w++) if (weapons::isGun(w)) weapons::inv.ammo[w] += w == weapons::W_ROCKET ? 5 : 120; else if (weapons::armed(w)) weapons::inv.ammo[w] += 5; snprintf(b, sizeof b, "30 PACKAGES! AMMO RESUPPLY"); }
    else if (n == NPKG) { wallet::earn(25000); snprintf(b, sizeof b, "ALL %d PACKAGES! +$25000", NPKG); }
    else snprintf(b, sizeof b, "HIDDEN PACKAGE %d/%d  +$100", n, NPKG);
    showPopup(b);
}

// ---------------------------------------------------------------- rampages
enum { NRAMP = 10 };
struct Rampage { float x, z; int weapon, goal; bool done; };
static std::vector<Rampage> rampages; static int rampActive = -1, rampKills = 0; static float rampT = 0;
static void genRampages() {
    Rng g{0x5CA1};
    static const int W[] = {weapons::W_SMG, weapons::W_SHOTGUN, weapons::W_PISTOL, weapons::W_KATANA};
    for (int tries = 0; tries < 40000 && (int)rampages.size() < NRAMP; tries++) {
        int cx = 20 + g.i(world::NC - 40), cz = 20 + g.i(world::NC - 40);
        float x = cx * 8 + 4.f, z = cz * 8 + 4.f;
        if (world::cellAt(x, z) != world::C_WALK && world::cellAt(x, z) != world::C_PLAZA) continue;
        if (world::districtAt(x, z) < 0) continue;
        bool far = true; for (auto &q : rampages) if (dist(q.x, q.z, x, z) < 380) far = false;
        if (!far) continue;
        int w = W[rampages.size() % 4];
        rampages.push_back({x, z, w, w == weapons::W_KATANA ? 18 : w == weapons::W_PISTOL ? 10 : 15, false});
    }
}
void onKill(float x, float z) { if (rampActive >= 0 && dist(x, z, P.x, P.z) < 120) rampKills++; }
static void startRampage(int i) {
    Rampage &r = rampages[i];
    rampActive = i; rampKills = 0; rampT = 60;
    if (r.weapon == weapons::W_KATANA) weapons::inv.ammo[r.weapon] = 1; else { weapons::inv.ammo[r.weapon] += r.weapon == weapons::W_SHOTGUN ? 40 : 200; }
    weapons::inv.cur = r.weapon;
    char b[64]; snprintf(b, sizeof b, "RAMPAGE! %d KILLS IN 60 SECONDS - %s ONLY", r.goal, weapons::DEFS[r.weapon].name); showPopup(b);
    shakeCamera(0.3f);
}
static void updateRampage(float dt) {
    if (rampActive < 0) return;
    Rampage &r = rampages[rampActive];
    rampT -= dt;
    if (weapons::inv.cur != r.weapon && r.weapon != weapons::W_FISTS && weapons::inv.ammo[r.weapon] > 0) weapons::inv.cur = r.weapon;
    if (rampKills >= r.goal) {
        r.done = true; int cash = 1000 + rampActive * 150; wallet::earn(cash);
        char b[64]; snprintf(b, sizeof b, "RAMPAGE COMPLETE! +$%d", cash); showPopup(b); playerEmote(EM_LAUGH);
        rampActive = -1;
    } else if (rampT <= 0 || P.health <= 0) { showPopup("RAMPAGE FAILED"); rampActive = -1; }
}

// ---------------------------------------------------------------- street races + time trials
enum { NRACE = 5 };
struct Race { float x, z; uint32_t seed; float bestT; bool won; std::vector<V3> cps; };
static std::vector<Race> races;
// SPECIAL: one the story's laid on. raceRes: where you came in it, -1 if you never finished
static int raceOn = -1, raceRes = 0; static Race special; enum { SPECIAL = 99 }; static Race &raceNow() { return raceOn == SPECIAL ? special : races[raceOn]; } static bool trial = false; static int cpIdx = 0; static float raceT = 0, countT = 0, goT = 0;
static struct Racer { uint32_t id; int cp; bool done; float t; } racers[3]; static int nRacers = 0, finishers = 0;
static bool roadSeg(float x0, float z0, float x1, float z1) {
    int n = (int)(dist(x0, z0, x1, z1) / 6);
    for (int i = 0; i <= n; i++) { float t = i / (float)std::max(1, n); uint8_t c = world::cellAt(x0 + (x1 - x0) * t, z0 + (z1 - z0) * t); if (c != world::C_ROAD && c != world::C_BRIDGE) return false; }
    return true;
}
static void buildRoute(Race &r) {
    Rng g{r.seed};
    int ix = (int)floorf((r.x - 8) / 96.f + 0.5f), iz = (int)floorf((r.z - 8) / 96.f + 0.5f);
    static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {1, 0, -1, 0};
    int dir = g.i(4), steps = 0;
    r.cps.clear(); r.cps.push_back({ix * 96 + 8.f, 0, iz * 96 + 8.f});
    for (int tries = 0; tries < 400 && r.cps.size() < 10; tries++) {
        int nd = g.f() < 0.55f ? dir : (dir + (g.f() < 0.5f ? 1 : 3)) % 4;
        int len = 1 + g.i(3);
        float x0 = ix * 96 + 8.f, z0 = iz * 96 + 8.f, x1 = (ix + DX[nd] * len) * 96 + 8.f, z1 = (iz + DZ[nd] * len) * 96 + 8.f;
        if (x1 < 150 || z1 < 300 || x1 > world::SIZE - 300 || z1 > world::SIZE - 300 || !roadSeg(x0, z0, x1, z1)) continue;
        bool repeat = false; for (auto &c : r.cps) if (dist(c.x, c.z, x1, z1) < 30) repeat = true;
        if (repeat) continue;
        ix += DX[nd] * len; iz += DZ[nd] * len; dir = nd; steps++;
        r.cps.push_back({x1, 0, z1});
    }
}
static void genRaces() {
    static const float SPOTS[NRACE][2] = {{3000, 1500}, {2300, 2400}, {1500, 3000}, {3300, 2800}, {2600, 1200}};
    for (int i = 0; i < NRACE; i++) {
        Race r; float x, z;
        float sx = SPOTS[i][0], sz = SPOTS[i][1]; city::remap(sx, sz); if (!world::nearestCell(sx, sz, world::C_ROAD, 260, x, z)) continue;
        int ix = (int)floorf((x - 8) / 96.f + 0.5f), iz = (int)floorf((z - 8) / 96.f + 0.5f);
        r.x = ix * 96 + 8.f; r.z = iz * 96 + 8.f; r.seed = 1234 + i * 77; r.bestT = 0; r.won = false;
        buildRoute(r);
        if (r.cps.size() >= 6) races.push_back(r);
    }
}
static float routeLen(const Race &r) { float L = 0; for (size_t i = 1; i < r.cps.size(); i++) L += dist(r.cps[i - 1].x, r.cps[i - 1].z, r.cps[i].x, r.cps[i].z); return L; }
static float par(const Race &r) { return routeLen(r) / 24.f + 6; }
static int nearRace() {
    if (P.car < 0 || P.passenger || isBoat(cars[P.car].type)) return -1;
    for (size_t i = 0; i < races.size(); i++) if (dist(P.x, P.z, races[i].x, races[i].z) < 12) return (int)i;
    return -1;
}
static void endRace(const char *why) {
    for (int i = 0; i < nRacers; i++) if (Car *c = carById(racers[i].id)) { c->ai = AI_TRAFFIC; traffic::initLane(*c); }
    nRacers = 0; raceOn = -1;
    if (why) showPopup(why);
}
static void line_up(Race &r, bool tt) {
    trial = tt; cpIdx = 1; raceT = 0; countT = 3; finishers = 0; nRacers = 0;
    Car &me = cars[P.car];
    float hx = r.cps[1].x - r.cps[0].x, hz = r.cps[1].z - r.cps[0].z, hl = sqrtf(hx * hx + hz * hz); hx /= hl; hz /= hl;
    me.x = r.cps[0].x + hx * 4; me.z = r.cps[0].z + hz * 4; me.h = atan2f(hx, hz); me.vx = me.vz = 0; me.y = world::height(me.x, me.z); const float gx = me.x, gz = me.z, gh = me.h;   // not through 'me' once they start turning up: the list moves
    if (!tt) {
        for (int k = 0; k < 3; k++) {
            Car c; c.type = k == 0 ? CAR_VELA : k == 1 ? CAR_FEROCE : CAR_VELA; c.color = (k * 3 + 1) % 10;
            float side = (k % 2 ? 1 : -1) * 3.2f, back = -6.f * (k / 2 + 1) + (k == 0 ? 6 : 0);
            c.x = gx - hz * side + hx * back; c.z = gz + hx * side + hz * back; c.h = gh; c.y = world::height(c.x, c.z);
            c.ai = AI_RACE; c.hasDriver = false; c.goX = r.cps[1].x; c.goZ = r.cps[1].z; c.health = 160; traffic::initLane(c);
            racers[nRacers++] = {cars[addCar(c)].id, 1, false, 0};
        }
    }
}
static void startRace(int i, bool tt) { if (!story::open(story::U_RACE)) { showPopup("THEY DON'T KNOW YOU. GO AND SEE GRAN FIRST"); return; } if (!tt && !wallet::pay(100)) { showPopup("ENTRY IS $100"); return; } raceOn = i; line_up(races[i], tt); showPopup(tt ? "TIME TRIAL - BEAT THE CLOCK" : "STREET RACE - $800 TO THE WINNER"); }
bool planRace(float x0, float z0, float x1, float z1, V3 &at, float &h) {   // corner to corner, by the shortest way: where it starts, and which way you're pointing
    enum { G = 48 }; static int16_t step[G * G]; for (auto &v : step) v = -1; static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {1, 0, -1, 0}; auto X = [](int i) { return i * 96 + 8.f; }; auto in = [](int i) { return i > 1 && i < G - 1 && i * 96 < world::SIZE - 150; };
    auto open_ = [&](int ix, int iz, int d) { return in(ix + DX[d]) && in(iz + DZ[d]) && roadSeg(X(ix), X(iz), X(ix + DX[d]), X(iz + DZ[d])); };
    auto node = [&](float x, float z, int &bx, int &bz) { float bd = 1e18f; const int cx = (int)floorf((x - 8) / 96 + 0.5f), cz = (int)floorf((z - 8) / 96 + 0.5f); for (int j = cz - 2; j <= cz + 2; j++) for (int i = cx - 2; i <= cx + 2; i++) { if (!in(i) || !in(j)) continue; int n = 0; for (int d = 0; d < 4; d++) n += open_(i, j, d); const float q = dist(X(i), X(j), x, z); if (n >= 2 && q < bd) { bd = q; bx = i; bz = j; } } return bd < 1e17f; };
    int ax, az, ex, ez; if (!node(x0, z0, ax, az) || !node(x1, z1, ex, ez) || (ax == ex && az == ez)) return false; std::vector<int> q; q.push_back(ez * G + ex); step[ez * G + ex] = 0; for (size_t i = 0; i < q.size() && step[az * G + ax] < 0; i++) { const int ix = q[i] % G, iz = q[i] / G; for (int d = 0; d < 4; d++) if (open_(ix, iz, d)) { const int k = (iz + DZ[d]) * G + ix + DX[d]; if (step[k] < 0) { step[k] = step[q[i]] + 1; q.push_back(k); } } }
    if (step[az * G + ax] < 3) return false; Race &r = special; r = Race(); r.seed = 1; r.bestT = 0; r.won = false; r.x = X(ax); r.z = X(az); r.cps.push_back({r.x, 0, r.z}); int ix = ax, iz = az, dir = -1, run = 0;
    while (step[iz * G + ix] > 0) { int go = -1; for (int k = 0; k < 4; k++) { const int d = dir < 0 ? k : (dir + (k ? k : 0)) % 4; const int n = in(ix + DX[d]) && in(iz + DZ[d]) ? step[(iz + DZ[d]) * G + ix + DX[d]] : -1; if (n >= 0 && n == step[iz * G + ix] - 1 && open_(ix, iz, d)) { go = d; break; } } if (go < 0) return false; if ((dir >= 0 && go != dir && run) || run >= 2) { r.cps.push_back({X(ix), 0, X(iz)}); run = 0; } dir = go; ix += DX[go]; iz += DZ[go]; run++; }
    r.cps.push_back({X(ex), 0, X(ez)}); const V3 a = r.cps[0], b = r.cps[1]; const float l = dist(a.x, a.z, b.x, b.z), hx = (b.x - a.x) / l, hz = (b.z - a.z) / l; at = {a.x + hx * 4, 0, a.z + hz * 4}; h = atan2f(hx, hz); return true;
}
int raceKind = 0;   // how many times they've beaten you: they get a bit lazier each time, up to three
bool raceGo() { if (P.car < 0 || special.cps.size() < 3) return false; raceRes = 0; raceOn = SPECIAL; line_up(special, false); return true; }
bool raceEnd(float &x, float &z) { if (special.cps.empty()) return false; x = special.cps.back().x; z = special.cps.back().z; return true; }
int raceResult() { return raceRes; } bool raceAim(float &x, float &z) { if (raceOn < 0 || countT > 0) return false; const V3 &c = raceNow().cps[std::min(cpIdx, (int)raceNow().cps.size() - 1)]; x = c.x; z = c.z; return true; } void raceOff() { if (raceOn == SPECIAL) endRace(0); raceRes = 0; }
static void updateRace(float dt) {
    if (raceOn < 0) return;
    Race &r = raceNow();
    if (P.car < 0 && raceOn == SPECIAL) { raceRes = -1; endRace(0); return; }
    if (P.car < 0) { endRace(trial ? "TIME TRIAL ABANDONED" : "RACE ABANDONED - YOU LEFT YOUR CAR"); return; }
    Car &me = cars[P.car];
    if (countT > 0) {
        float before = countT; countT -= dt;
        me.vx *= 0.5f; me.vz *= 0.5f;
        for (int k = 3; k >= 1; k--) if (before > k - 1 && countT <= k - 1 && k > 1) audio::ui(5);
        if (countT <= 0) { goT = 0.9f; audio::ui(1); for (int i = 0; i < nRacers; i++) if (Car *c = carById(racers[i].id)) c->hasDriver = true; }
        return;
    }
    raceT += dt;
    V3 cp = r.cps[cpIdx];
    if (dist(me.x, me.z, cp.x, cp.z) < 15) {
        cpIdx++; audio::ui(0);
        if (cpIdx >= (int)r.cps.size()) {
            int place = finishers + 1; char b[72]; if (raceOn == SPECIAL) { raceRes = place; endRace(0); return; }
            if (trial) {
                bool beat = raceT <= par(r), best = r.bestT <= 0 || raceT < r.bestT;
                if (best) r.bestT = raceT;
                int cash = beat ? (r.won ? 150 : 1000) : 0; wallet::earn(cash);
                if (beat) snprintf(b, sizeof b, "TIME %.1fs - PAR BEATEN! +$%d", raceT, cash); else snprintf(b, sizeof b, "TIME %.1fs - PAR IS %.1fs", raceT, par(r));
                if (beat) r.won = true;
            } else {
                int cash = place == 1 ? 800 : place == 2 ? 300 : place == 3 ? 100 : 0; wallet::earn(cash);
                if (place == 1) r.won = true;
                                if (place == 1) snprintf(b, sizeof b, "1ST PLACE! +$%d", cash);
                else if (place == 2) snprintf(b, sizeof b, "2ND PLACE  +$%d", cash);
                else if (place == 3) snprintf(b, sizeof b, "3RD PLACE  +$%d", cash);
                else snprintf(b, sizeof b, "LAST PLACE. EMBARRASSING.");
            }
            endRace(0); showPopup(b);
            if (place == 1) playerEmote(EM_CHEER);
            return;
        }
    }
    const int togo = (int)r.cps.size() - 1 - cpIdx; const float lead = (togo <= 1 ? -25.f : togo == 2 ? -4.f : 16.f) - 9 * raceKind, easy = (togo <= 1 ? 0.5f : togo == 2 ? 0.58f : 0.66f) - 0.04f * raceKind;
    for (int i = 0; i < nRacers; i++) {
        Racer &rc = racers[i]; if (rc.done) continue;
        Car *c = carById(rc.id); if (!c) { rc.done = true; continue; }
        if (c->wrecked || c->health <= 0) { rc.done = true; continue; }
        V3 q = r.cps[rc.cp];
        const bool more = rc.cp + 1 < (int)r.cps.size(); const V3 nx = r.cps[more ? rc.cp + 1 : rc.cp]; if (dist(c->x, c->z, q.x, q.z) < 16 || (more && dist(c->x, c->z, nx.x, nx.z) < dist(q.x, q.z, nx.x, nx.z) - 14)) {
            rc.cp++;
            if (rc.cp >= (int)r.cps.size()) { rc.done = true; rc.t = raceT; finishers++; c->ai = AI_TRAFFIC; traffic::initLane(*c); continue; }
            q = r.cps[rc.cp];
        }
        c->goX = q.x; c->goZ = q.z; c->easy = raceOn == SPECIAL && (rc.cp > cpIdx || (rc.cp == cpIdx && dist(c->x, c->z, q.x, q.z) < dist(P.x, P.z, q.x, q.z) - lead)) ? easy : 1;   // Gran's got a reputation: they don't like being too far in front of her
        // rubber band: stragglers out of sight get a nudge forward
        float dme = dist(c->x, c->z, P.x, P.z);
        if (rc.cp < cpIdx - 1 && dme > 160) { V3 a = r.cps[rc.cp]; c->x = a.x; c->z = a.z; c->y = world::height(a.x, a.z); c->vx = c->vz = 0; c->h = atan2f(r.cps[std::min(rc.cp + 1, (int)r.cps.size() - 1)].x - a.x, r.cps[std::min(rc.cp + 1, (int)r.cps.size() - 1)].z - a.z); traffic::initLane(*c); }
    }
    if (trial && raceT > par(r) * 1.8f) endRace("TOO SLOW - TIME TRIAL OVER");
}
static int racePosition() {
    if (raceOn < 0) return 0;
    Race &r = raceNow(); int pos = 1 + finishers;
    V3 mycp = r.cps[std::min(cpIdx, (int)r.cps.size() - 1)];
    float myd = dist(P.x, P.z, mycp.x, mycp.z);
    for (int i = 0; i < nRacers; i++) {
        Racer &rc = racers[i]; if (rc.done) continue;
        Car *c = carById(rc.id); if (!c) continue;
        V3 q = r.cps[std::min(rc.cp, (int)r.cps.size() - 1)];
        if (rc.cp > cpIdx || (rc.cp == cpIdx && dist(c->x, c->z, q.x, q.z) < myd)) pos++;
    }
    return pos;
}
static void raceMenu(int c) {
    int i = nearRace(); if (i < 0) return;
    if (c == 0) startRace(i, false); else if (c == 1) startRace(i, true);
}

// ---------------------------------------------------------------- update / interface
void init() { genRamps(); handRamps(); buildRampGrid(); genDumpsters(); genPackages(); genRampages(); genRaces(); }
bool busy() { return raceOn >= 0 || rampActive >= 0 || pit::on(); }
bool digging() { return diving >= 0; }
bool update(float dt, const Input &in) {
    bool used = false; alleyDumps();
    updateStunts(dt); updateRampage(dt); updateRace(dt);
    // packages + rampage tokens: walk (or drive) through them
    for (int i = 0; i < (int)pkgs.size(); i++) if (!((pkgGot >> i) & 1) && dist(P.x, P.z, pkgs[i].x, pkgs[i].z) < 2.2f) { pkgGot |= 1ull << i; rewardPackage(); audio::ui(1); }
    if (rampActive < 0 && P.car < 0 && police::stars() < 3)
        for (int i = 0; i < (int)rampages.size(); i++) if (!rampages[i].done && dist(P.x, P.z, rampages[i].x, rampages[i].z) < 1.8f) { startRampage(i); break; }
    // dumpster diving
    if (diving >= 0) {
        diveT += dt; P.speed = 0; used = true;
        float sx = fabsf(in.rx) + fabsf(in.ry) > fabsf(in.lx) + fabsf(in.ly) ? in.rx : in.lx, sy = fabsf(in.rx) + fabsf(in.ry) > fabsf(in.lx) + fabsf(in.ly) ? in.ry : in.ly;
        float m = sqrtf(sx * sx + sy * sy);
        if (m < 0.35f) digReady = true;
        else if (m > 0.8f && digReady) {
            digReady = false;
            static const float DXS[4] = {0, 1, 0, -1}, DYS[4] = {-1, 0, 1, 0};   // up right down left (screen)
            float dot = (sx * DXS[digDir[digStep]] + sy * DYS[digDir[digStep]]) / m;
            if (dot > 0.8f) { digStep++; audio::ui(0); } else { diveT += 0.6f; audio::ui(2); }
        }
        if (digStep >= 4) { loot(dumps[diving]); diving = -1; }
        else if (diveT > 5 || P.downT > 0) { dumps[diving].day = day; showPopup("TOO SLOW - THE GOOD STUFF SANK"); diving = -1; }
    } else if (in.pressed & B_TRIANGLE) {
        int d = nearDump();
        if (d >= 0) {
            used = true;
            if (dumps[d].day == day) showPopup("ALREADY PICKED CLEAN TODAY");
            else {
                diving = d; diveT = 0; digStep = 0; digReady = false; P.h = atan2f(dumps[d].x - P.x, dumps[d].z - P.z); playerEmote(EM_THINK);
                for (int k = 0; k < 4; k++) digDir[k] = rand() % 4;
            }
        }
    }
    // race flags: stop on one
    if ((in.pressed & B_TRIANGLE) && !used && raceOn < 0) {
        int r = nearRace();
        if (r >= 0 && fabsf(carSpeed(cars[P.car])) < 4 && !jobs::active() && police::stars() == 0) {
            used = true;
            std::vector<act::Item> it(3);
            snprintf(it[0].label, 44, "STREET RACE"); snprintf(it[0].right, 24, "$100 IN"); it[0].enabled = wallet::total() >= 100;
            snprintf(it[1].label, 44, "TIME TRIAL"); if (races[r].bestT > 0) snprintf(it[1].right, 24, "BEST %.1fs", races[r].bestT); else snprintf(it[1].right, 24, "PAR %.0fs", par(races[r])); it[1].enabled = true;
            snprintf(it[2].label, 44, "NOT NOW"); it[2].enabled = true;
            char t[48]; snprintf(t, sizeof t, "RACE %d: %d CHECKPOINTS", r + 1, (int)races[r].cps.size() - 1);
            act::openMenu(t, it, raceMenu);
        }
    }
    return used;
}
const char *prompt() {
    static char b[64];
    if (raceOn >= 0 || rampActive >= 0 || diving >= 0) return 0;
    int r = nearRace();
    if (r >= 0) return police::stars() ? "LOSE THE COPS TO RACE" : "TRIANGLE: RACE / TIME TRIAL";
    int d = nearDump();
    if (d >= 0) { snprintf(b, sizeof b, dumps[d].day == day ? "PICKED CLEAN" : "TRIANGLE: DUMPSTER DIVE"); return b; }
    return 0;
}
int markers(float *xz, RGB *col, int max) {
    int n = 0;
    auto add = [&](float x, float z, RGB c) { if (n < max) { xz[n * 2] = x; xz[n * 2 + 1] = z; col[n] = c; n++; } };
    if (raceOn >= 0) {
        Race &r = raceNow();
        for (int i = cpIdx; i < (int)r.cps.size() && i < cpIdx + 2; i++) add(r.cps[i].x, r.cps[i].z, i == cpIdx ? rgb(255, 230, 60) : rgb(255, 160, 60));
    }
    return n;
}
// the nearest thing like that within r that you haven't had: 0 a dumpster, 1 a package, 2 a ramp, 3 a race, 4 a rampage
bool find(int what, float r, V3 &p) {
    bool any = false; auto see = [&](float x, float z, float up) { const float d = dist(x, z, P.x, P.z); if (d < r) { r = d; p = {x, world::height(x, z) + up, z}; any = true; } };
    if (what == 0) { for (auto &d : dumps) if (d.day != day) see(d.x, d.z, 2.4f); } else if (what == 1) { for (size_t i = 0; i < pkgs.size(); i++) if (!(pkgGot >> i & 1)) see(pkgs[i].x, pkgs[i].z, 1.6f); } else if (what == 2) { for (auto &q : ramps) if (!q.done) see(q.x, q.z, 3.4f); }
    else if (what == 3) { if (raceOn < 0) for (auto &q : races) if (!q.won) see(q.x, q.z, 3); } else if (rampActive < 0) for (auto &q : rampages) if (!q.done) see(q.x, q.z, 2.4f); return any;
}
// places the town builder leaves alone
void spots(BlipFn f) { RGB c = rgb(0, 0, 0); for (auto &d : dumps) f(d.x, d.z, c, ""); for (auto &p : pkgs) f(p.x, p.z, c, ""); for (auto &r : rampages) f(r.x, r.z, c, ""); for (auto &r : races) f(r.x, r.z, c, ""); }
void blips(BlipFn f) {
    for (auto &r : races) act::blipName = "STREET RACE", f(r.x, r.z, r.won ? mkOff(MK_FUN) : mk(MK_FUN), mi(MI_FLAG));
    for (auto &r : rampages) if (!r.done && dist(r.x, r.z, P.x, P.z) < 400) act::blipName = "RAMPAGE", f(r.x, r.z, mk(MK_FUN), mi(MI_BOOM));
}
void drawWorld(float t) {
    MeshBuilder &m = act::mesh();
    float pulse = 0.85f + 0.15f * sinf(t * 4);
    for (auto &r : ramps) {   // ramps: a wooden wedge with chevrons
        if (!act::visible(r.x, r.z, 220)) continue;
        float fx = sinf(r.h), fz = cosf(r.h), rx = fz, rz = -fx, w = r.wid / 2;
        float y0 = world::height(r.x - fx * 0.5f, r.z - fz * 0.5f) - rampH(r.x - fx * 0.5f, r.z - fz * 0.5f);
        V3 a = {r.x - rx * w, y0 + 0.02f, r.z - rz * w}, b = {r.x + rx * w, y0 + 0.02f, r.z + rz * w};
        V3 c = {b.x + fx * r.len, y0 + r.hgt, b.z + fz * r.len}, d = {a.x + fx * r.len, y0 + r.hgt, a.z + fz * r.len};
        V3 c0 = {c.x, y0, c.z}, d0 = {d.x, y0, d.z};
        RGB wood = r.done ? rgb(140, 120, 100) : rgb(200, 140, 70);
        m.quad(a, b, c, d, wood); m.quad(d0, c0, c, d, shade(wood, 0.6f));
        m.tri(a, d, d0, shade(wood, 0.75f)); m.tri(b, c0, c, shade(wood, 0.75f));
        for (int k = 1; k < 4; k++) {   // chevrons
            float u = k / 4.f; V3 p = {r.x + fx * r.len * u, y0 + r.hgt * u + 0.03f, r.z + fz * r.len * u};
            m.quad({p.x - rx * 0.9f, p.y, p.z - rz * 0.9f}, {p.x, p.y + 0.05f, p.z}, {p.x + fx * 0.5f, p.y + 0.15f, p.z + fz * 0.5f}, {p.x - rx * 0.9f + fx * 0.5f, p.y + 0.1f, p.z - rz * 0.9f + fz * 0.5f}, r.done ? rgb(200, 200, 200) : rgb(255, 230, 60));
        }
    }
    for (auto &d : dumps) {
        if (!act::visible(d.x, d.z, 160)) continue;
        float y = world::height(d.x, d.z);
        RGB g = d.day == day ? rgb(60, 90, 60) : rgb(40, 130, 70);
        m.obox({d.x, y + 0.65f, d.z}, 1.1f, 0.65f, 0.7f, d.h + PI / 2, g);
        m.obox({d.x, y + 1.36f, d.z}, 1.15f, 0.06f, 0.75f, d.h + PI / 2, shade(g, 0.7f));
    }
    for (int i = 0; i < (int)pkgs.size(); i++) {
        if ((pkgGot >> i) & 1) continue;
        float d = dist(pkgs[i].x, pkgs[i].z, P.x, P.z); if (d > 70) continue;
        float y = world::height(pkgs[i].x, pkgs[i].z) + 0.9f + sinf(t * 3 + i) * 0.2f;
        m.obox({pkgs[i].x, y, pkgs[i].z}, 0.4f, 0.4f, 0.4f, t * 2 + i, rgb(200, 150, 60));
        m.obox({pkgs[i].x, y, pkgs[i].z}, 0.42f, 0.08f, 0.42f, t * 2 + i, rgb(230, 40, 40));
        act::column(pkgs[i].x, pkgs[i].z, 0.4f, 3, rgb(255, 210, 90), 110);
    }
    for (int i = 0; i < (int)rampages.size(); i++) {
        Rampage &r = rampages[i]; if (r.done || i == rampActive || !act::visible(r.x, r.z, 160)) continue;
        float y = world::height(r.x, r.z) + 1.2f + sinf(t * 3) * 0.25f;   // a red skull: two eye holes on a box
        m.obox({r.x, y, r.z}, 0.45f, 0.42f, 0.4f, t * 1.5f, rgb(230, 40, 40));
        m.obox({r.x, y - 0.42f, r.z}, 0.3f, 0.12f, 0.3f, t * 1.5f, rgb(230, 40, 40));
        act::ring(r.x, r.z, 1.5f * pulse, rgb(255, 40, 40));
    }
    for (auto &r : races) {
        if (!act::visible(r.x, r.z, 220) || raceOn >= 0) continue;
        act::ring(r.x, r.z, 5 * pulse, r.won ? rgb(180, 180, 180) : rgb(255, 120, 40));
        float y = world::height(r.x, r.z);   // chequered flag on a pole
        m.box(r.x - 0.08f, y, r.z - 0.08f, r.x + 0.08f, y + 5, r.z + 0.08f, rgb(220, 220, 220));
        for (int a = 0; a < 4; a++) for (int b = 0; b < 3; b++)
            m.box(r.x + 0.1f + a * 0.4f, y + 3.8f + b * 0.4f, r.z - 0.03f, r.x + 0.5f + a * 0.4f, y + 4.2f + b * 0.4f, r.z + 0.03f, (a + b) % 2 ? rgb(20, 20, 20) : rgb(245, 245, 245));
    }
    if (raceOn >= 0) {
        Race &r = raceNow();
        for (int i = cpIdx; i < (int)r.cps.size() && i < cpIdx + 2; i++) {
            bool next = i == cpIdx, last = i == (int)r.cps.size() - 1;
            RGB c = last ? rgb(255, 255, 255) : next ? rgb(255, 230, 60) : rgb(255, 160, 60);
            act::ring(r.cps[i].x, r.cps[i].z, (next ? 9 : 6) * pulse, c);
            act::column(r.cps[i].x, r.cps[i].z, next ? 2.5f : 1.5f, 22, c, next ? 170 : 90);
        }
    }
}
void hud() {
    char b[64];
    if (raceOn >= 0) {
        Race &r = raceNow();
        const int n = (int)r.cps.size() - 1, at = std::min(cpIdx, n); char q[32]; if (trial) snprintf(q, sizeof q, "PAR %.0f", par(r)); else snprintf(q, sizeof q, "%s OF %d", racePosition() == 1 ? "1ST" : racePosition() == 2 ? "2ND" : racePosition() == 3 ? "3RD" : "LAST", nRacers + 1);
        const RGB c = trial ? raceT < par(r) * 0.8f ? rgb(130, 226, 130) : raceT < par(r) ? rgb(255, 206, 64) : rgb(255, 96, 80) : racePosition() == 1 ? rgb(130, 226, 130) : rgb(255, 140, 60); const hud::Card k = hud::task2D(trial ? "TIME TRIAL" : raceOn == SPECIAL ? "THE PHARMACY RUN" : "STREET RACE", c, q, 340, 40); snprintf(b, sizeof b, "%d:%04.1f", (int)raceT / 60, fmodf(raceT, 60)); text2D(k.x + 20, k.y + 9, b, 2.9f, rgb(255, 255, 255), 255, 0.08f, false); snprintf(b, sizeof b, "%d/%d", at, n); const float bw = textWidth(b, 1.8f); text2D(k.x + k.w - 14 - bw, k.y + 14, b, 1.8f, rgb(214, 196, 166), 255, 0, false); hud::meter2D(k.x + 142, k.y + 16, k.w - 170 - bw, 9, at / (float)std::max(1, n), c);
        if (countT > 0 || goT > 0) {   // each one lands and shrinks; GO goes
            const bool go = countT <= 0; if (go) goT -= FRAME; const float f = go ? 1 - goT / 0.9f : ceilf(countT) - countT, z = go ? 11 + 7 * hud::easeOut(f * 3) + 10 * clampf(f - 0.6f, 0, 1) : 13 - 4 * hud::easeOut(clampf(f * 4, 0, 1)); const uint8_t al = go ? (uint8_t)(255 * clampf((1 - f) * 3, 0, 1)) : 255; snprintf(b, sizeof b, go ? "GO!" : "%d", (int)ceilf(countT)); hud::comicText(SCREEN_W / 2 - textWidth(b, z) / 2, SCREEN_H / 2 - 60 - z * 3.5f, b, z, go ? rgb(130, 240, 130) : rgb(255, 230, 90), al, 0.15f);
        }
    }
    if (rampActive >= 0) {
        Rampage &r = rampages[rampActive];
        snprintf(b, sizeof b, "%d OF %d", rampKills, r.goal); const hud::Card k = hud::task2D("RAMPAGE", rgb(255, 86, 74), b, 340, 26, 16, 24); hud::meter2D(k.x + 20, k.y + 9, k.w - 64, 9, rampKills / (float)std::max(1, r.goal), rgb(255, 86, 74)); hud::clock2D(k.x + k.w + 6, k.y + 4, 26, rampT, 60, rgb(255, 86, 74));
    }
    if (diving >= 0) {   // four arrows: flick the stick each way in turn
        float w = 300, x = SCREEN_W / 2 - w / 2, y = SCREEN_H / 2 + 40;
        hud::panel2D(x, y, w, 92, 6, rgb(43, 35, 31), 236); hud::plate2D(x - 6, y - 18, "DIG", 255, 2.0f); text2D(x + 92, y + 8, "FLICK THE STICK", 1.8f, rgb(255, 255, 255), 255, 0, false);
        for (int k = 0; k < 4; k++) {
            float cx = x + 45 + k * 70, cy = y + 56;
            bool done = k < digStep, cur = k == digStep;
            circle2D(cx, cy, cur ? 26 : 24, hud::INK, 255, 22); circle2D(cx, cy, cur ? 23 : 21, done ? rgb(90, 200, 110) : cur ? rgb(255, 210, 60) : rgb(92, 76, 66), 255, 22);
            static const float AX[4] = {0, 1, 0, -1}, AY[4] = {-1, 0, 1, 0};
            float ax = AX[digDir[k]], ay = AY[digDir[k]];
            RGB ink = hud::INK;   // arrow: shaft + head
            float px = -ay, py = ax;
            hud::quad2D(cx - ax * 12 + px * 3, cy - ay * 12 + py * 3, cx + ax * 2 + px * 3, cy + ay * 2 + py * 3, cx + ax * 2 - px * 3, cy + ay * 2 - py * 3, cx - ax * 12 - px * 3, cy - ay * 12 - py * 3, ink, 255);
            hud::quad2D(cx + ax * 15, cy + ay * 15, cx + ax * 15, cy + ay * 15, cx + ax * 1 - px * 10, cy + ay * 1 - py * 10, cx + ax * 1 + px * 10, cy + ay * 1 + py * 10, ink, 255);
        }
        rect2D(x, y + 88, w * clampf(1 - diveT / 5, 0, 1), 4, rgb(255, 120, 80));
    }
}
void finish() { for (auto &r : ramps) r.done = true; pkgGot = (1ull << NPKG) - 1; for (auto &r : rampages) r.done = true; for (auto &r : races) r.won = true; }   // test harness
void stats(char out[][48], int &n) {
    int rd = 0; for (auto &r : ramps) rd += r.done;
    snprintf(out[n++], 48, "UNIQUE STUNTS: %d/%d", rd, (int)ramps.size());
    snprintf(out[n++], 48, "HIDDEN PACKAGES: %d/%d", pkgCount(), NPKG);
    int rp = 0; for (auto &r : rampages) rp += r.done;
    snprintf(out[n++], 48, "RAMPAGES: %d/%d", rp, (int)rampages.size());
    int rw = 0; for (auto &r : races) rw += r.won;
    snprintf(out[n++], 48, "RACES + TRIALS WON: %d/%d", rw, (int)races.size());
    snprintf(out[n++], 48, "DUMPSTERS DIVED: %d", dumpsLooted);
}
void save(ByteW &w) {
    w.put(pkgGot);
    uint32_t rd = 0; for (size_t i = 0; i < ramps.size() && i < 32; i++) if (ramps[i].done) rd |= 1u << i; w.put(rd);
    uint32_t rp = 0; for (size_t i = 0; i < rampages.size() && i < 32; i++) if (rampages[i].done) rp |= 1u << i; w.put(rp);
    w.put((int)races.size()); for (auto &r : races) { w.put(r.bestT); w.put((uint8_t)r.won); }
    w.put(dumpsLooted);
}
void load(ByteR &r) {
    uint64_t pg = r.get<uint64_t>(); uint32_t rd = r.get<uint32_t>(), rp = r.get<uint32_t>(); if (!r.ok) return;
    pkgGot = pg;
    for (size_t i = 0; i < ramps.size() && i < 32; i++) ramps[i].done = (rd >> i) & 1;
    stuntsDone = 0; for (auto &q : ramps) stuntsDone += q.done;
    for (size_t i = 0; i < rampages.size() && i < 32; i++) rampages[i].done = (rp >> i) & 1;
    int nr = r.get<int>();
    for (int i = 0; i < nr && r.ok; i++) { float b = r.get<float>(); uint8_t won = r.get<uint8_t>(); if (r.ok && i < (int)races.size()) { races[i].bestT = b; races[i].won = won; } }
    int dl = r.get<int>(); if (r.ok) dumpsLooted = dl;
}
bool debug(const char *s) {
    int i;
    if (sscanf(s, "goto ramp %d", &i) == 1 || !strcmp(s, "goto ramp")) {
        if (strcmp(s, "goto ramp") == 0) i = 0;
        if (i < (int)ramps.size()) { Ramp &r = ramps[i]; float x = r.x - sinf(r.h) * 25, z = r.z - cosf(r.h) * 25;
            debugTeleport(x, z);
            if (P.car >= 0) { Car &c = cars[P.car]; c.h = r.h; c.vx = sinf(r.h) * 28; c.vz = cosf(r.h) * 28; } }
        return true; }
    if (!strcmp(s, "rampinfo")) { for (auto &r : ramps) printf("RAMP %.0f %.0f h %.2f car %.2f %.0f %.0f cell %d\n", r.x, r.z, r.h, P.car >= 0 ? cars[P.car].h : -9.f, P.x, P.z, world::cellAt(r.x + sinf(r.h) * 12, r.z + cosf(r.h) * 12)); return true; }
    { int k; if (sscanf(s, "goalley %d", &k) == 1 || sscanf(s, "goto alley%d", &k) == 1) { std::vector<V3> v; world::alleyBins(v); if (!v.empty()) { const V3 p = v[k % v.size()]; P.car = -1; P.x = p.x - sinf(p.y) * 1.9f; P.z = p.z - cosf(p.y) * 1.9f; P.y = world::height(P.x, P.z); printf("ALLEY %d of %d at %.0f %.0f %s\n", k, (int)v.size(), P.x, P.z, fabsf(sinf(p.y)) > 0.5f ? "ns" : "ew"); } return true; } }
    if (!strcmp(s, "alleyaudit")) { world::alleyAudit(); fflush(stdout); return true; }
    { int k; if (sscanf(s, "alleyrun %d", &k) == 1) { std::vector<V3> v; world::alleyBins(v); if (v.empty()) return true; const V3 p = v[k % v.size()]; const bool ns = fabsf(sinf(p.y)) > 0.5f; Car c; c.type = CAR_VELA; c.color = 3; c.h = ns ? PI : -PI / 2; c.x = ns ? p.x - sinf(p.y) * 2.2f : p.x + 44; c.z = ns ? p.z + 44 : p.z - cosf(p.y) * 2.2f; c.y = world::height(c.x, c.z); world::stream(c.x, c.z, true); addCar(c); debugEnterCar((int)cars.size() - 1); printf("RUN %d %s\n", k, ns ? "ns" : "ew"); return true; } }
    if (!strncmp(s, "alleylist", 9)) { std::vector<V3> v; world::alleyBins(v); for (size_t i = 0; i < v.size(); i++) printf("AL %d %.0f %.0f %s %s\n", (int)i, v[i].x, v[i].z, fabsf(sinf(v[i].y)) > 0.5f ? "ns" : "ew", world::districtName(world::districtAt(v[i].x, v[i].z))); return true; }
    if (!strcmp(s, "goto dump")) { if (!dumps.empty()) { P.x = dumps[0].x - sinf(dumps[0].h) * 1.5f; P.z = dumps[0].z - cosf(dumps[0].h) * 1.5f; P.y = world::height(P.x, P.z); } return true; }
    if (!strcmp(s, "goto pkg")) { if (!pkgs.empty()) { P.x = pkgs[0].x + 4; P.z = pkgs[0].z; P.y = world::height(P.x, P.z); } return true; }
    if (!strcmp(s, "goto rampage")) { if (!rampages.empty()) { P.x = rampages[0].x + 4; P.z = rampages[0].z; P.y = world::height(P.x, P.z); } return true; }
    if (sscanf(s, "goto race %d", &i) == 1) { if (i < (int)races.size()) { Race &r = races[i]; if (P.car >= 0) { Car &c = cars[P.car]; c.x = r.x + 3; c.z = r.z + 3; c.vx = c.vz = 0; c.y = world::height(c.x, c.z); } else { P.x = r.x + 3; P.z = r.z + 3; } } return true; }
    if (sscanf(s, "race %d", &i) == 1) { if (i < (int)races.size() && P.car >= 0) startRace(i, false); return true; }
    if (sscanf(s, "trial %d", &i) == 1) { if (i < (int)races.size() && P.car >= 0) startRace(i, true); return true; }
    if (!strcmp(s, "racestat")) { printf("RACE on %d cp %d of %d t %.1f res %d:", raceOn, cpIdx, raceOn < 0 ? 0 : (int)raceNow().cps.size(), raceT, raceRes); for (int k = 0; k < nRacers; k++) { Car *c = carById(racers[k].id); printf(" [%d %s cp %d v %.0f d %.0f]", k, racers[k].done ? "done" : "on", racers[k].cp, c ? fabsf(carSpeed(*c)) : -1.f, c ? dist(c->x, c->z, P.x, P.z) : -1.f); } printf("\n"); fflush(stdout); return true; }
    if (!strcmp(s, "racecp")) {   // test: warp to the next checkpoint
        if (raceOn >= 0 && P.car >= 0) { V3 c = raceNow().cps[cpIdx]; Car &me = cars[P.car]; me.x = c.x; me.z = c.z; me.y = world::height(c.x, c.z); me.vx = me.vz = 0; }
        return true;
    }
    if (!strcmp(s, "rampgo")) { startRampage(0); return true; }
    if (!strcmp(s, "rampkill")) { if (rampActive >= 0) rampKills = rampages[rampActive].goal; return true; }
    if (!strcmp(s, "extrasinfo")) { printf("EXTRAS ramps %d dumps %d pkgs %d rampages %d races %d\n", (int)ramps.size(), (int)dumps.size(), (int)pkgs.size(), (int)rampages.size(), (int)races.size()); return true; }
    return false;
}
}
