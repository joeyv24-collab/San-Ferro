#include "saddle.h"
#include <initializer_list>
// Pedestrians and cops on foot. Procedural low-poly people (CTW-scale), built
// into one dynamic vertex batch per frame.
#include "sideshow.h"
#include "wham.h"
#include "beat.h"
#include "game.h"
#include "act.h"
#include "audio.h"
#include "world.h"
#include "prof.h"
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>
#include <string.h>

namespace peds {
std::vector<Ped> list;
static const float DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
static float rnd() { return (rand() & 1023) / 1023.f; }
static bool walkable(float x, float z) { uint8_t c = world::cellAt(x, z); return c == world::C_WALK || c == world::C_PLAZA; }

static const RGB SKIN[] = {rgb(242, 204, 172), rgb(214, 160, 118), rgb(160, 108, 72), rgb(98, 66, 46)};
static const RGB SHIRT[] = {rgb(210, 60, 60), rgb(60, 120, 200), rgb(240, 240, 235), rgb(250, 200, 60), rgb(60, 160, 90),
                            rgb(150, 80, 180), rgb(240, 140, 60), rgb(50, 50, 55), rgb(120, 190, 200), rgb(230, 120, 160)};
static const RGB PANTS[] = {rgb(45, 55, 95), rgb(60, 60, 64), rgb(130, 110, 80), rgb(28, 28, 32), rgb(90, 120, 160)};
static const RGB HAIR[] = {rgb(30, 22, 18), rgb(90, 60, 30), rgb(200, 170, 90), rgb(150, 60, 30), rgb(180, 180, 185)};

static const RGB HAIR2[] = {rgb(25, 20, 18), rgb(60, 40, 25), rgb(120, 80, 40), rgb(225, 195, 110), rgb(170, 70, 35),
                            rgb(235, 110, 170), rgb(80, 150, 230), rgb(150, 90, 200)};   // last three: dyed
static const RGB COAT[] = {rgb(215, 125, 45), rgb(45, 80, 190), rgb(215, 40, 55), rgb(240, 190, 50), rgb(40, 160, 95), rgb(140, 60, 185)};
static const RGB SUIT[] = {rgb(35, 35, 48), rgb(40, 65, 160), rgb(150, 30, 55), rgb(30, 130, 140)};
static const RGB BAGC[] = {rgb(200, 140, 70), rgb(240, 240, 235), rgb(220, 60, 90), rgb(60, 140, 220), rgb(250, 210, 60), rgb(40, 40, 45)};
static const RGB HATC[] = {rgb(245, 215, 120), rgb(250, 250, 245), rgb(250, 120, 170), rgb(230, 50, 50), rgb(60, 200, 200), rgb(60, 100, 220)};
static const RGB DOGC[] = {rgb(230, 200, 140), rgb(60, 45, 35), rgb(240, 240, 235), rgb(160, 100, 50), rgb(40, 40, 42)};
enum { ACT_NONE, ACT_CHAT, ACT_PHONE, ACT_GAWK };
static float s_clock = 0, s_dt = 1 / 60.f;
static void roomy() {   // the same as the cars: the list never moves
#ifndef SF_HARSH
    if (list.capacity() < 320) list.reserve(320);
#endif
}
Ped &spawnGang(float x, float z, int gang, int weapon) {
    Ped p; p.x = x; p.z = z; p.y = world::height(x, z); p.h = rnd() * 2 * PI; p.state = PED_GANG;
    p.look = rand(); p.gang = gang; p.postX = x; p.postZ = z; p.hp = 60; p.lastHp = 60; p.weapon = (uint8_t)weapon; p.shootT = 0.5f + rnd();
    if (weapon == weapons::W_BAT) { p.foe = 1; p.hp = p.lastHp = 80; }
    roomy(); list.push_back(p); return list.back();
}
// A flat bit of roof looking down on the street near here, not too high to hit back at. From a pavement, go towards the buildings; how tall is the first one?
bool rooftop(float x, float z, float r, float &ox, float &oz, float &oy, float &h) {
    for (int t = 0; t < 26; t++) {
        const float a = rnd() * 2 * PI, q = rnd() * r; float wx, wz; if (!world::nearestCell(x + cosf(a) * q, z + sinf(a) * q, world::C_WALK, 16, wx, wz)) continue; static const float DX4[4] = {0, 1, 0, -1}, DZ4[4] = {1, 0, -1, 0}; const float g = world::height(wx, wz);
        for (int d = 0; d < 4; d++) for (float s = 2; s < 13; s += 0.7f) {
            const float px = wx + DX4[d] * s, pz = wz + DZ4[d] * s; if (world::cellAt(px, pz) == world::C_ROAD) break; if (!world::blocksShot(px, pz, g + 1.6f)) continue; const float ix = px + DX4[d] * 1.1f, iz = pz + DZ4[d] * 1.1f; float top = g + 3.4f; if (!world::blocksShot(ix, iz, top)) break; while (top < g + 17 && world::blocksShot(ix, iz, top)) top += 0.4f;
            if (top >= g + 15.5f || !world::blocksShot(ix + DX4[d] * 1.4f, iz + DZ4[d] * 1.4f, top - 0.8f)) break; bool taken = false; for (auto &p : list) if (p.foe == 3 && (p.x - ix) * (p.x - ix) + (p.z - iz) * (p.z - iz) < 100) taken = true; if (taken) break; ox = ix; oz = iz; oy = top; h = atan2f(-DX4[d], -DZ4[d]); return true;
        }
    }
    return false;
}
bool spawnThrower(float x, float z, int gang, float r) { float ox, oz, oy, h; if (!rooftop(x, z, r, ox, oz, oy, h)) return false; Ped &p = spawnGang(ox, oz, gang, weapons::W_MOLOTOV); p.foe = 3; p.roofY = p.y = oy; p.h = h; p.hp = p.lastHp = 45; p.hurlT = 1.2f + rnd() * 1.5f; return true; }
static void addPed(float x, float z, int state) {
    Ped p; p.x = x; p.z = z; p.y = world::height(x, z); p.h = rnd() * 2 * PI; p.state = state;
    p.look = rand(); p.dir = rand() & 3;
    { uint32_t k = hash32((uint32_t)p.look * 7u + 3u); p.tough = k % 5 == 0; p.armed = p.tough && (k >> 8) % 4 == 0; }   // 1 in 5 won't take it lying down; 1 in 20 carries
    if (state == PED_WALK && hash32(p.look) % 11 == 0) { p.dog = true; p.dogX = x - sinf(p.h) * 1.5f; p.dogZ = z - cosf(p.h) * 1.5f; p.dogH = p.h; }
    roomy(); list.push_back(p);
}
static void pickDir(Ped &p) {
    int opts[4], n = 0, back = (p.dir + 2) & 3;
    for (int d = 0; d < 4; d++) if (d != back && walkable(p.x + DX[d] * 2.5f, p.z + DZ[d] * 2.5f)) opts[n++] = d;
    p.dir = n ? opts[rand() % n] : back;
}
// a few friends standing around chatting
static void addGroup(float cx, float cz) {
    for (auto &o : list) if (fabsf(o.x - cx) + fabsf(o.z - cz) < 5.f) return;   // keep groups apart
    int n = 2 + (rand() % 3 == 0);
    float a0 = rnd() * 2 * PI, life = 15 + rnd() * 35;
    for (int i = 0; i < n; i++) {
        float a = a0 + i * 2 * PI / n, x = cx + sinf(a) * 1.7f, z = cz + cosf(a) * 1.7f;
        if (!walkable(x, z)) continue;
        addPed(x, z, PED_IDLE);
        Ped &p = list.back(); p.dog = false; p.act = ACT_CHAT; p.gx = cx; p.gz = cz; p.stateT = life + rnd() * 3;
        p.h = atan2f(cx - x, cz - z);
    }
}
static void spawnOne(float x, float z) {
    float k = rnd();
    if (k < 0.12f) addGroup(x, z);
    else if (k < 0.18f) { addPed(x, z, PED_IDLE); Ped &p = list.back(); p.act = ACT_PHONE; p.stateT = 4 + rnd() * 10; }
    else { addPed(x, z, PED_WALK); pickDir(list.back()); }
}
static void spawnRing() {
    static float lastX = -1e9f, lastZ = -1e9f;
    bool jumped = fabsf(P.x - lastX) + fabsf(P.z - lastZ) > 60;   // game start / teleport: fill in close too
    lastX = P.x; lastZ = P.z;
    int want = 30 - 6 * g_quality;
    int d = world::districtAt(P.x, P.z);
    if (d == 9 || d == 10 || d == 6 || d == 12) want = 42 - 8 * g_quality; // busy: Financial, Lantern, Mission, Pier Row
    { const float hr = minutes / 60.f; const bool night = d == 10 || d == 6 || d == 8; float k = hr < 1 ? 0.7f : hr < 5 ? 0.42f : hr < 7 ? 0.7f : hr > 22.5f ? 0.8f : 1.f; if (night && (hr > 20 || hr < 3)) k = 1.05f; k *= 1 - 0.22f * weather::rain(); want = (int)(want * k + 0.5f); if (sideshow::on()) want -= 8; }   // the small hours are quiet, except where the bars are
#ifndef __vita__
    if (jumped && getenv("SF_PEDDEMO")) {   // test harness: a chat group, a phone checker and a dog walker right by the player
        int made = 0;
        for (int t = 0; t < 300 && made < 3; t++) {
            float a = rnd() * 2 * PI, r = 5 + rnd() * 14, x = P.x + cosf(a) * r, z = P.z + sinf(a) * r;
            if (!walkable(x, z)) continue;
            if (made == 0) addGroup(x, z);
            else if (made == 1) { addPed(x, z, PED_IDLE); list.back().act = ACT_PHONE; list.back().dog = false; list.back().stateT = 30; }
            else { addPed(x, z, PED_WALK); Ped &q = list.back(); q.dog = true; q.dogX = x; q.dogZ = z; pickDir(q); }
            made++;
        }
    }
#endif
    int civ = 0; for (auto &p : list) if (!p.cop && (!jumped || fabsf(p.x - P.x) + fabsf(p.z - P.z) < 150)) civ++;
    for (int t = 0; t < (jumped ? 400 : 4) && civ < want; t++) {
        float a = rnd() * 2 * PI, r = jumped ? 6 + rnd() * 100 : 42 + rnd() * 70;
        float x = P.x + cosf(a) * r, z = P.z + sinf(a) * r;
        if (!walkable(x, z)) continue;
        size_t before = list.size();
        spawnOne(x, z); civ += (int)(list.size() - before);
    }
}
void ejectDriver(const Car &c, bool cop) {
    float W = CAR_TYPES[c.type].wid / 2 + 1.2f;
    float x = c.x + cosf(c.h) * W, z = c.z - sinf(c.h) * W;
    addPed(x, z, cop ? PED_COP_CHASE : PED_FLEE);
    Ped &p = list.back(); p.cop = cop; p.stateT = 6; p.fleeX = c.x; p.fleeZ = c.z; p.dog = false;
    if (cop) { p.hp = 70; p.copCar = 0; p.shootT = 1; p.unit = c.unit; }
    else if (p.tough) { p.state = PED_FIGHT; p.stateT = 9; p.shootT = 0.8f; showPopup("\"HEY! THAT'S MY CAR!\""); }   // CTW: some drivers come after you
}
Ped &extra(float x, float z) { addPed(x, z, PED_SCENE); Ped &p = list.back(); p.dog = p.tough = p.armed = false; p.stateT = 0; return p; }
void outOf(Ped &p, Car &c, float s) { p.outT = 0.46f; p.outS = s; p.outCar = c.id; p.h = p.hs = c.h; swingDoor(c, s, 0.42f); }
Ped &spawnThief(float x, float z) { addPed(x, z, PED_FLEE); Ped &p = list.back(); p.ev = 1; p.tough = p.armed = p.dog = false; p.stateT = 9; p.fleeX = P.x; p.fleeZ = P.z; return p; }
void spawnCops(Car &c, int n) {
    for (int i = 0; i < n; i++) {
        float W = CAR_TYPES[c.type].wid / 2 + 1.2f, s = i ? -1.f : 1.f;
        addPed(c.x + cosf(c.h) * W * s, c.z - sinf(c.h) * W * s, PED_COP_CHASE);
        Ped &p = list.back(); p.cop = true; p.copCar = c.id; p.hp = 70; p.dog = false; p.unit = c.unit;
        if (c.type == CAR_MULE && c.unit != 3) { p.swat = true; p.hp = 100; p.unit = 1; }
        if (c.unit == 2) { p.hp = 85; }                                   // FIB: suits and SMGs
        if (c.unit == 3) { p.hp = 140; p.weapon = rnd() < 0.3f ? weapons::W_SHOTGUN : weapons::W_SMG; }   // the army
        p.shootT = 0.8f + rnd();
        if (c.type == CAR_MULE && c.unit != 3 && i == 0) { p.foe = 2; p.hp = 130; p.punchT = 9; p.shootT = 1.5f; }   // first out of the van has the shield
        c.crewOut++; p.outT = 0.46f; p.outS = s; p.outCar = c.id; p.h = p.hs = c.h; swingDoor(c, s, 0.42f);
    }
}
void scare(float x, float z, float r) {
    for (auto &p : list) {
        if (p.cop || p.state == PED_DOWN || p.state == PED_DEAD || p.state == PED_HELD) continue;
        if (p.gang >= 0) { if ((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < r * r) p.alert = true; continue; }   // gangsters don't run
        if (r < 30 && (p.state == PED_FIGHT || p.stunT > 0)) continue;   // somebody already swinging doesn't run from a punch-up
        float dx = p.x - x, dz = p.z - z;
        float d2 = dx * dx + dz * dz;
        if (d2 < r * r) {
            if (p.armed && r >= 30 && d2 < 25 * 25 && p.state != PED_FIGHT && p.state != PED_CALL) { p.state = PED_FIGHT; p.stateT = 10; p.shootT = 0.9f; p.act = ACT_NONE; continue; }   // he's carrying: shoots back
            // gunfire close by: some freeze and cower first, hands over their heads
            if (p.state != PED_FLEE && r >= 30 && d2 < 16 * 16 && rnd() < 0.45f) p.cowerT = 0.6f + rnd() * 1.1f;
            p.state = PED_FLEE; p.stateT = 5 + rnd() * 3; p.fleeX = x; p.fleeZ = z; p.act = ACT_NONE;
        }
    }
}
static const int FALL[6] = {cast::C_FALLB, cast::C_FALLF, cast::C_DEATH, cast::C_FALLSPIN, cast::C_FALLK, cast::C_TIMBER}; static const float FALLRATE = 1.15f; using cast::C_HITL; using cast::C_HITR; using cast::C_HITGUT; using cast::C_HITBK;
static void move(Ped &p, float mx, float mz, float dt, bool collide, float turn = 6);   // forward decl swing/circle
static void knock(Ped &p, float vx, float vz, float up, bool dead) {
    if (dead && p.state != PED_DEAD) { act::onKill(p.x, p.z); if (p.gang >= 0) gangs::onKill(p); }
    { bool was = p.state == PED_DOWN || p.state == PED_DEAD; float sp2 = vx * vx + vz * vz; if (!was) { p.downT = 0; p.fall = dead && sp2 < 9 && up < 2 ? 2 : sinf(p.h) * vx + cosf(p.h) * vz > 0 ? 1 : 0; } }
    p.takeT = 9; p.snap = p.fell = false; p.thud = up > 1.8f; p.airT = up / 11 + 0.02f; p.turns = (uint8_t)clampf(floorf(p.airT * 7 / (2 * PI) + (up > 4.8f ? 0.75f : 0.5f)), 0, 3); if (!p.thud && up > 0) audio::bodyFall(p.x, p.z); p.koed = false; p.state = dead ? PED_DEAD : PED_DOWN; p.vx = vx; p.vz = vz; p.vy = up; p.stateT = dead ? 25 : 3.5f;
    p.y += 0.1f;
}
void flung(float x, float z, float vx, float vz) {   // the driver who was just hauled out lands on the road
    if (list.empty()) return;
    Ped &p = list.back(); p.x = x; p.z = z; p.y = world::height(x, z) + 0.3f;
    if (!p.cop && p.state == PED_FLEE) knock(p, vx, vz, 2.5f, false), p.stateT = 1.6f;
}
// ---------------------------------------------------------------- fists
// Two jabs rock them, the third puts them away. They wind up before they swing (a "!" over the head): hit them in that moment and it's a
// counter, roll through it and they stumble. They come at you one or two at a time; the rest circle.
static float swingGap = 0, clearT = 0;   // clearT: there's a thief in reach, or was a moment ago. Fists mean him, and not the policeman a yard behind
static bool hostile(const Ped &p) { return p.state == PED_FIGHT || (p.gang >= 0 && p.alert) || (p.cop && p.state == PED_COP_CHASE); }
static bool sought(const Ped &p) { return (p.ev == 1 || (p.ev == 2 && p.goSp > 4)) && p.speed > 2; }   // running from the law, or with somebody's purse: that's who you meant, whoever else is standing about
static bool canHit(const Ped &p) { return p.state != PED_DOWN && p.state != PED_DEAD && p.state != PED_HELD && (clearT <= 0 || hostile(p) || sought(p)); }
int punchTarget(float x, float z, float h, bool steer, float reach) {
    int best = -1; float bs = 1e9f;
    for (size_t i = 0; i < list.size(); i++) {
        const Ped &p = list[i]; float dx = p.x - x, dz = p.z - z, d2 = dx * dx + dz * dz; if (d2 > reach * reach || !canHit(p)) continue;
        float d = sqrtf(d2), off = fabsf(wrapAngle(atan2f(dx, dz) - h)); const bool run = sought(p); if (off > (steer && !run ? 0.95f : run || hostile(p) ? 2.4f : 0.9f)) continue;
        float s = d + off * 1.6f - (run ? 4.f : hostile(p) ? 1.5f : 0) - (p.windT > 0 ? 1.0f : 0); if (s < bs) { bs = s; best = (int)i; }
    }
    return best;
}
static void take(Ped &p, int clip) { p.take = (uint8_t)clip; p.takeT = 0; p.snap = true; }
static bool onBack(const Ped &p) { return p.fall == 0 || p.fall >= 3; }   // once they're lying there (a spun one ends up face down, but the other way round)
static void floorHim(Ped &p, float dx, float dz, float force, float up) {
    p.stunT = p.windT = 0; p.daze = 0; knock(p, dx * force, dz * force, up, false); p.flung = true;
    p.koed = true; if (!p.cop && !p.paid && p.gang < 0 && p.ev == 0) { p.paid = true; p.purse = 8 + (int)(hash32((uint32_t)p.look * 53u) % 45); }
}
void flingPed(Ped &p, float vx, float vz, float up, bool dead) { if (p.state == PED_HELD) p.state = PED_WALK; p.windT = p.stunT = 0; p.act = ACT_NONE; knock(p, vx, vz, up, dead); p.flung = true; }
void shove(Ped &p, float dx, float dz) { if (p.state == PED_HELD) p.state = PED_WALK; p.fall = 1; floorHim(p, dx, dz, 7.5f, 2.6f); p.fall = 1; p.sleepy = false; }
void toSleep(Ped &p) { p.fell = p.state == PED_DOWN && !p.sleepy; p.state = PED_DOWN; p.stateT = 80; p.sleepy = true; p.tough = false; p.speed = 0; p.back = false; if (!p.fell) { p.downT = 5; p.lie = 1; p.vx = p.vz = p.vy = 0; p.air = 0; } }   // knocked out: he still has to get to the floor
int standing(float x, float z, float r) { int n = 0; for (auto &p : list) if (hostile(p) && p.state != PED_DOWN && p.state != PED_DEAD && (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < r * r) n++; return n; }
static int downs = 0, fallAs = -1;
void forceFall(int how) { fallAs = how; }   // test harness
int punch(float x, float z, float h, int kind) {
    const float fx = sinf(h), fz = cosf(h); int res = HIT_NONE, left = kind >= 2 ? 3 : 1;
    int first = punchTarget(x, z, h, true, 2.9f); if (first < 0) return HIT_NONE;
    for (int n = -1; n < (int)list.size() && left > 0; n++) {   // the one you meant, then (for the big ones) whoever's standing too close to him
        const int i = n < 0 ? first : n; if (n == first) continue; Ped &p = list[i]; if (!canHit(p)) continue;
        float dx = p.x - x, dz = p.z - z, d = sqrtf(dx * dx + dz * dz) + 1e-4f; if (n >= 0 && (d > 2.6f || (dx * fx + dz * fz) / d < 0.45f)) continue;
        left--; dx /= d; dz /= d; const bool counter = p.windT > 0.02f, fresh = p.daze == 0; p.act = ACT_NONE; p.cowerT = 0;
        if (p.gang >= 0) { p.alert = true; gangs::provoke(p.gang); }
        if (sought(p)) clearT = 2.2f; if (kind >= 2 || counter || sought(p) || ++p.daze >= 3) {   // somebody running flat out only needs the one
            const bool behind = sinf(p.h) * dx + cosf(p.h) * dz > 0.3f; const uint32_t dice = hash32((uint32_t)p.look * 7u + (uint32_t)downs++) % 20; int how = behind ? 1 : counter || kind == 3 ? 4 : kind == 2 ? (dice < 10 ? 3 : dice < 16 ? 4 : 5) : kind == 1 ? (dice < 12 ? 3 : 4) : dice < 11 ? 5 : 4; if (fallAs >= 0) how = fallAs;
            if (how == 5) floorHim(p, dx, dz, 1.4f, 0); else if (how == 3) floorHim(p, dx, dz, 5.0f, 3.0f); else floorHim(p, dx, dz, kind == 3 ? 8.5f : counter ? 7.5f : 6.5f, counter ? 5.f : 4.2f);
            p.fall = (uint8_t)how; p.turns = 0; p.snap = true; p.takeT = 9; p.hitT = 0.45f; if (how == 5) p.flung = false; if (!behind) p.h = p.hs = atan2f(-dx, -dz);   // square on to it, so they go the way they were hit
            res = std::max(res, counter ? (int)HIT_COUNTER : (int)HIT_FLOOR);
        } else {
            p.fall = sinf(p.h) * dx + cosf(p.h) * dz > 0 ? 1 : 0; p.hitT = 0.45f; p.stunT = 0.62f; p.windT = 0; const float kb = kind == 1 ? 7.f : 5.f; p.kx = dx * kb; p.kz = dz * kb; res = std::max(res, (int)HIT_JAB); take(p, p.fall ? C_HITBK : kind == 1 ? C_HITR : p.daze == 2 || (p.look & 3) == 0 ? C_HITGUT : C_HITL);
        }
        if (p.cop) police::crime(2, fresh ? 0.6f : 0.1f, x, z, false); else if (!p.ev && fresh) police::crime(1, 0.25f, x, z, true);   // flooring a thief is a public service
    }
    if (res) scare(x, z, 18);
    return res;
}
// ---------------------------------------------------------------- blades, bats, bread. Everybody the thing passes through gets it, once a swing
static bool shielded(const Ped &p, float fromX, float fromZ, float wide = 1.05f) { return p.foe == 2 && p.shieldT <= 0 && p.stunT <= 0 && (p.state == PED_COP_CHASE || p.state == PED_GANG) && fabsf(wrapAngle(atan2f(fromX - p.x, fromZ - p.z) - p.h)) < wide; }
bool blocks(const Ped &p, float dx, float dz) { return shielded(p, p.x - dx, p.z - dz); }
Hurt hack(float x, float z, float h, const Blow &b) {
    Hurt r;
    for (auto &p : list) {
        if (p.cutId == b.id || p.state == PED_DEAD || p.state == PED_HELD || (p.foe == 3 && p.roofY > 0)) continue; float dx = p.x - x, dz = p.z - z; const float d = sqrtf(dx * dx + dz * dz) + 1e-4f; if (d > b.reach || fabsf(p.y - P.y) > 2.6f) continue;
        if (d > 0.9f && fabsf(wrapAngle(atan2f(dx, dz) - h)) > b.arc) continue; dx /= d; dz /= d; const bool lying = p.state == PED_DOWN; if (lying && !b.sharp) continue; p.cutId = b.id; r.n++;
        if (!b.heavy && shielded(p, x, z)) { r.blocked++; p.kx = dx * 3.2f; p.kz = dz * 3.2f; p.hitT = 0.25f; p.shieldT = -0.4f; fx::sparks({p.x - dx * 0.8f, p.y + 1.9f, p.z - dz * 0.8f}); continue; }
        const bool fresh = p.daze == 0; p.act = ACT_NONE; p.cowerT = 0; p.windT = 0; if (p.gang >= 0) { p.alert = true; gangs::provoke(p.gang); }
        p.hitT = b.sharp ? 0.5f : 0.45f;
        const float lx = cosf(h) * b.side, lz = -sinf(h) * b.side, ux = dx * 0.75f + lx * 0.65f, uz = dz * 0.75f + lz * 0.65f, l = sqrtf(ux * ux + uz * uz) + 1e-4f, gx = ux / l, gz = uz / l;   // they go the way the edge was going
        if (b.sharp) fx::gore({p.x, p.y + (lying ? 0.6f : 1.7f), p.z}, gx, gz); p.hp -= b.dmg; p.lastHp = p.hp; if (shielded(p, x, z)) p.shieldT = 1.6f;
        if (p.hp <= 0) {
            r.dead++; if (b.sharp) fx::splat(p.x + gx * 0.8f, p.z + gz * 0.8f, 1.1f + (rnd() * 0.9f)); if (!p.paid && p.ev == 0 && p.foe < 2 && rnd() < 0.55f) { p.paid = true; p.purse = 6 + (int)(hash32((uint32_t)p.look * 53u) % 48); }
            const bool cop = p.cop; if (!lying) { knock(p, gx * b.fling, gz * b.fling, b.up, true); p.flung = b.fling > 7; } else { act::onKill(p.x, p.z); if (p.gang >= 0) gangs::onKill(p); p.state = PED_DEAD; p.stateT = 25; }
            if (cop) { police::crime(3, 1.0f, p.x, p.z, false); if (rnd() < 0.5f) weapons::spawnPickup(p.x, p.z, weapons::W_PISTOL, 12, 0); } else if (p.ev != 1) police::crime(1, 0.4f, p.x, p.z, true);
        } else {
            if (lying) continue; if (p.big > 1.1f) { p.kx = gx * 1.5f; p.kz = gz * 1.5f; p.hitT = 0.3f; if (++p.daze >= 5) { p.daze = 0; p.stunT = 1.1f; } } else if (!b.sharp && (b.dmg > 40 || sought(p) || ++p.daze >= 3)) { r.floored++; floorHim(p, gx, gz, b.fling, b.up); } else { p.fall = sinf(p.h) * dx + cosf(p.h) * dz > 0 ? 1 : 0; p.hitT = b.sharp ? 0.5f : 0.45f; p.stunT = 0.55f; p.kx = gx * 4; p.kz = gz * 4; take(p, p.fall ? C_HITBK : !b.sharp && p.daze == 2 ? C_HITGUT : b.side > 0 ? C_HITL : C_HITR); }
            if (p.cop) police::crime(2, 0.5f, x, z, false); else if (!p.ev && fresh) police::crime(1, 0.25f, x, z, true);
        }
    }
    if (r.n) scare(x, z, b.sharp ? 26 : 18);
    return r;
}
void burn(float x, float z, float r, float secs, int by) { for (auto &p : list) if (p.state != PED_DEAD && !(p.foe == 3 && p.roofY > 0) && (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < r * r) { if (p.fireT <= 0) p.cowerT = 0; p.fireT = std::max(p.fireT, secs); p.burnBy = (uint8_t)by; } }
// alight: they run about in it, and it finishes them unless they were somebody
static void alight(Ped &p, float dt) {
    p.fireT -= dt; p.hp -= 24 * dt; p.lastHp = p.hp; if (((int)(p.fireT * 11) != (int)((p.fireT + dt) * 11))) fx::fire({p.x, p.y + (p.state == PED_DOWN || p.state == PED_DEAD ? 0.5f : 1.0f + rnd() * 1.4f), p.z}, 0.9f);
    if (p.state == PED_DOWN || p.state == PED_DEAD) { if (p.hp <= 0 && p.state == PED_DOWN) { p.state = PED_DEAD; p.stateT = 25; } return; }
    if (p.hp <= 0) { const bool cop = p.cop; knock(p, sinf(p.h) * 2.4f, cosf(p.h) * 2.4f, 1.4f, true); fx::scorch(p.x, p.z, 1.2f); if (p.burnBy == weapons::BY_PLAYER) { arms::onDown(p.x, p.z); if (cop) police::crime(3, 0.8f, p.x, p.z, false); else police::crime(1, 0.4f, p.x, p.z, true); } }
}
// somebody with fists or a nightstick, in range: wind up, swing, and find out. Returns true while they're busy with it
static bool swing(Ped &p, float dp, float dmg, float kn, float rest, float dt) {
    if (p.windT <= 0) {
        if (p.shootT > 0 || dp > 1.9f || swingGap > 0 || P.downT > 0) return false;
        p.windT = 0.52f; swingGap = 0.42f;
    }
    p.speed = 0; const bool pulled = p.windT > 0.15f; p.windT -= dt;
    if (pulled && p.windT <= 0.15f) { p.punchT = 0; p.punchN++; }
    if (p.windT <= 0) {
        p.windT = 0; p.shootT = rest + rnd() * 0.4f;
        if (P.rollT > 0.05f && dp < 4) { p.stunT = 0.8f; p.hitT = 0.3f; }   // rolled clean through it
        else if (dp < 2.2f) { hurtPlayer(dmg, p.x, p.z, kn); hitPause(0.05f); audio::punch(true, p.x, p.z); } else audio::punch(false, p.x, p.z);
    }
    return true;
}
// ---- three who won't be handled like the rest
// 1. The runner. Quicker than you jog, and he doesn't slow down to think. He plants his feet, winds right up, and if you've rolled he goes round after it
static void batter(Ped &p, float dx, float dz, float dp, float dt, bool car) {
    const float want = atan2f(dx, dz); p.h = wrapAngle(p.h + wrapAngle(want - p.h) * clampf((p.windT > 0.2f ? 6 : p.windT > 0 ? 1.5f : 10) * dt, 0, 1)); p.shootT -= dt;
    if (p.windT > 0) {
        const float was = p.windT; p.windT -= dt; p.speed = p.windT > 0.22f && dp > 1.9f ? 4.5f : 0; if (p.speed > 0) move(p, dx / dp * p.speed, dz / dp * p.speed, dt, true, 0); if (was > 0.20f && p.windT <= 0.20f) { p.punchT = 0; audio::blade(6, p.x, p.z, 0.8f); }
        if (p.windT <= 0) { p.windT = 0; p.shootT = 1.0f + rnd() * 0.5f; const bool on = dp < 3.1f && fabsf(wrapAngle(want - p.h)) < 1.1f; if (car && dp < 3.4f) { damageCar(cars[P.car], 14); addDent(cars[P.car], p.x, p.z, 9); audio::blade(2, p.x, p.z, 0.75f); } else if (on && P.rollT <= 0.05f && P.downT <= 0) { hurtPlayer(20, p.x, p.z, 6.5f); hitPause(0.09f); audio::blade(3, p.x, p.z); } else { p.stunT = on ? 1.15f : 0.7f; p.kx = sinf(p.h) * 3; p.kz = cosf(p.h) * 3; p.hitT = 0; } }
        return;
    }
    if (dp < (car ? 3.0f : 3.2f) && p.shootT <= 0 && P.downT <= 0) { p.windT = 0.62f; p.speed = 0; return; } const float keep = P.downT > 0 ? 3.4f : p.shootT > 0.25f ? 2.8f : 1.8f; if (dp > keep) { p.speed = dp > 6 ? 8.3f : 6.4f; move(p, dx / dp * p.speed, dz / dp * p.speed, dt, true, 0); } else p.speed = 0;
}
// 2. The shield. Nothing gets through the front of it but something very heavy, and he only ever comes forwards. He turns like a wardrobe, and when he shoves with it he's open
static void shieldman(Ped &p, float dx, float dz, float dp, float dt, bool car) {
    p.shootT -= dt; if (p.shieldT > 0) { p.shieldT -= dt; if (p.windT <= 0) { p.speed = 0; return; } } else if (p.shieldT < 0) p.shieldT = std::min(0.f, p.shieldT + dt);
    const float want = atan2f(dx, dz), off = wrapAngle(want - p.h); if (p.windT <= 0) p.h = wrapAngle(p.h + clampf(off, -1.9f * dt, 1.9f * dt));
    if (p.windT > 0) { const float was = p.windT; p.windT -= dt; if (was > 0.34f && p.windT <= 0.34f) p.punchT = 0; p.speed = 0; if (p.windT <= 0) { p.windT = 0; p.shieldT = 1.5f; p.shootT = 1.9f; if (dp < 3.0f && fabsf(off) < 0.9f && P.rollT <= 0.05f && P.downT <= 0 && !car) { hurtPlayer(12, p.x, p.z, 7); audio::blade(2, p.x, p.z, 0.6f); } else audio::blade(6, p.x, p.z, 0.7f); } return; }
    if (dp < 2.7f && fabsf(off) < 0.7f && p.shootT <= 0 && P.downT <= 0 && !car) { p.windT = 0.62f; return; }
    if (dp > 2.55f) { p.speed = 3.7f; move(p, sinf(p.h) * p.speed, cosf(p.h) * p.speed, dt, true, 0); } else p.speed = 0;
    if (dp > 5 && dp < 19 && p.shootT <= 0 && fabsf(off) < 0.25f && weapons::clearShot(p.x, p.z, P.x, P.z, p.y + 2)) { p.shootT = 1.4f + rnd() * 0.6f; weapons::fire(weapons::W_PISTOL, p.x + cosf(p.h) * -0.6f, p.z + sinf(p.h) * 0.6f, p.y + 2.1f, want, weapons::BY_COP, 0, 0.10f + P.speed * 0.012f); }
}
// 3. Up on a roof with a crate of bottles. You see where it's coming before it's there. Shoot him down, or be somewhere else
static void thrower(Ped &p, float dx, float dz, float dp, float dt, bool car) {
    p.speed = 0; const float want = atan2f(dx, dz); p.h = wrapAngle(p.h + wrapAngle(want - p.h) * clampf(6 * dt, 0, 1)); p.hurlT -= dt;
    if (p.windT > 0) { p.windT -= dt; if (p.windT <= 0) { p.windT = 0; const float t = 1.10f, vx = car ? cars[P.car].vx : sinf(P.h) * P.speed, vz = car ? cars[P.car].vz : cosf(P.h) * P.speed, k = 0.62f; arms::toss(weapons::W_MOLOTOV, {p.x + sinf(p.h) * 1.4f, p.y + 2.8f, p.z + cosf(p.h) * 1.4f}, P.x + vx * t * k, P.z + vz * t * k, weapons::BY_COP, t); } return; }
    if (p.hurlT <= 0 && dp < 34 && dp > 3 && P.downT <= 0 && P.health > 0) { p.windT = 0.17f; p.punchT = 0; p.hurlT = 2.6f + rnd() * 1.6f; }
}
// not his turn: keep just out of reach and work round to the side
static void elbow(Ped &p, float dp, float dt) {   // room to swing: they don't stand in each other, or in you
    float ax = 0, az = 0; for (auto &o : list) { if (&o == &p || !hostile(o) || o.state == PED_DOWN || o.state == PED_DEAD) continue; const float x = p.x - o.x, z = p.z - o.z, d = sqrtf(x * x + z * z); if (d > 1.7f) continue; const float a = d > 0.05f ? 1 / d : 0, k = 1.7f - d; ax += (d > 0.05f ? x * a : ((uint32_t)p.look & 1 ? 1.f : -1.f)) * k; az += (d > 0.05f ? z * a : 0.3f) * k; }
    if (dp < 1.35f && P.downT <= 0) { const float k = (1.35f - dp) * 1.5f; ax += (p.x - P.x) / dp * k; az += (p.z - P.z) / dp * k; }
    if (fabsf(ax) + fabsf(az) < 0.02f) return; const float l = sqrtf(ax * ax + az * az), v = std::min(4.5f, l * 5) / l, h = p.h; move(p, ax * v, az * v, dt, true, 0.01f); p.h = h;
}
static void circle(Ped &p, float dx, float dz, float dp, float spd, float dt) {
    const uint32_t k = hash32((uint32_t)p.look * 17u); const float ready = p.shootT <= 0.1f && swingGap <= 0.1f ? 1.3f : 2.5f + (k & 3) * 0.25f, side = k & 16 ? 1.f : -1.f, ux = dx / dp, uz = dz / dp;
    float in = dp > ready + 0.25f ? 1.f : dp < ready - 0.35f ? -0.45f : 0.f, across = dp < 4.5f ? side * 0.30f : 0; p.speed = spd * std::min(1.f, fabsf(in) + fabsf(across));
    const float h = p.h; move(p, (ux * in - uz * across) * spd, (uz * in + ux * across) * spd, dt, true, 0.01f); p.h = h;
}
// GTA 6-style witnesses: whoever saw it pulls out a phone. Knock them down, scare them off or rob them before they finish and it never gets called in
bool reportCrime(float x, float z, float stars, float add) {
    if (pit::on()) return false;
    for (auto &p : list) if (p.state == PED_CALL && (p.callX - x) * (p.callX - x) + (p.callZ - z) * (p.callZ - z) < 60 * 60) {   // already on the phone: it gets worse
        p.callStars = std::max(p.callStars, stars); p.callAdd += add; p.callX = x; p.callZ = z; return true;
    }
    Ped *best = 0; float bd = 38 * 38;
    for (auto &p : list) {
        if (p.cop || p.gang >= 0 || p.tough || (p.state != PED_WALK && p.state != PED_IDLE && p.state != PED_FLEE && p.state != PED_CROSS)) continue;
        float d2 = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z);
        if (d2 > bd || d2 < 4 || !weapons::clearShot(p.x, p.z, x, z, p.y + 1.6f)) continue;
        bd = d2; best = &p;
    }
    if (!best) return false;
    Ped &p = *best;
    p.state = PED_CALL; p.act = ACT_PHONE; p.speed = 0; p.cowerT = 0;
    p.callT = 3.0f + rnd() * 1.5f; p.callStars = stars; p.callAdd = add; p.callX = x; p.callZ = z; p.stateT = 30;
    return true;
}
static int s_aimed = -1;
void aimedAt(int idx) { s_aimed = idx; }
float debugMugT = 0;   // test harness: keep a gun on the nearest civilian for a few seconds
bool nearestFighter(float x, float z, float r, float &hx, float &hz) {
    float bd = r * r; bool any = false;
    for (auto &p : list) if (p.state == PED_FIGHT) { float d2 = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z); if (d2 < bd) { bd = d2; hx = p.x; hz = p.z; any = true; } }
    return any;
}
bool unarmedFighterAt(float x, float z) {
    for (auto &p : list) if (p.state == PED_FIGHT && !p.armed && (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < 1) return true;
    return false;
}
// a partner puts them on the floor (no bullets, no stars): they get up and think better of it
bool subdue(float x, float z) {
    for (auto &p : list) if (p.state == PED_FIGHT && (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < 2.8f * 2.8f) {
        float dx = p.x - x, dz = p.z - z, l = sqrtf(dx * dx + dz * dz) + 1e-3f;
        knock(p, dx / l * 4, dz / l * 4, 3, false); p.tough = false; p.armed = false; return true;
    }
    return false;
}
int calling() { int n = 0; for (auto &p : list) n += p.state == PED_CALL; return n; }
int hear(float x, float z, float r) {   // somebody went psst: whoever's near stops and turns round. How many did
    int n = 0; for (auto &p : list) { const float dx = x - p.x, dz = z - p.z; if (dx * dx + dz * dz > r * r || !(p.state == PED_WALK || p.state == PED_IDLE || p.state == PED_WANDER_OFF) || p.downT > 0) continue; if (p.state == PED_WALK) { p.state = PED_IDLE; p.act = ACT_NONE; } if (p.state == PED_IDLE) p.stateT = std::max(p.stateT, 2.4f); p.hearT = 2.2f; p.hearX = x; p.hearZ = z; n++; }
    return n;
}
void hangUp() { for (auto &p : list) if (p.state == PED_CALL) { p.state = PED_WALK; p.act = ACT_NONE; p.callT = 0; p.stateT = 0; } }
void allCall() { int k = 0; for (auto &p : list) if (!p.cop && p.gang < 0 && !p.tough) { p.state = PED_CALL; p.act = ACT_PHONE; p.callT = 6 + k++ * 0.7f; p.callStars = 2; p.callAdd = 0; p.callX = P.x; p.callZ = P.z; p.stateT = 30; } }   // test harness
void clearCops() {
    list.erase(std::remove_if(list.begin(), list.end(), [](const Ped &p) { return p.cop && p.state != PED_DEAD; }), list.end());
    for (auto &c : cars) c.crewOut = 0;
}
static void move(Ped &p, float mx, float mz, float dt, bool collide, float turn) {
    p.x += mx * dt; p.z += mz * dt;
    if (collide) {
        float px, pz;
        if (world::collide(p.x, p.z, 0.5f, 0.6f, p.y, px, pz)) { p.x += px; p.z += pz; }
    }
    if (collide && (p.cop || p.gang >= 0 || p.state == PED_FIGHT || p.state == PED_SCENE)) {   // people in a fight go round cars, not over them
        for (auto &c : cars) {
            float ex = c.x - p.x, ez = c.z - p.z; if (ex * ex + ez * ez > 40) continue;
            float fx = sinf(c.h), fz = cosf(c.h), lz = -(ex * fx + ez * fz), lx = -(ex * fz - ez * fx), hw = CAR_TYPES[c.type].wid * 0.5f + 0.45f, hl = CAR_TYPES[c.type].len * 0.5f + 0.45f;
            if (fabsf(lx) >= hw || fabsf(lz) >= hl) continue;   // in the car's own frame: slide out the nearest side
            float ox = hw - fabsf(lx), oz = hl - fabsf(lz), sx = lx > 0 ? 1.f : -1.f, sz = lz > 0 ? 1.f : -1.f, nx, nz;
            if (ox < oz) { nx = fz * sx * ox; nz = -fx * sx * ox; float go = (mx * fx + mz * fz) > 0 ? 1.f : -1.f; nx += fx * go * 2.2f * dt; nz += fz * go * 2.2f * dt; }
            else { nx = fx * sz * oz; nz = fz * sz * oz; float go = (mx * fz - mz * fx) > 0 ? 1.f : -1.f; nx += fz * go * 2.2f * dt; nz -= fx * go * 2.2f * dt; }
            p.x += nx; p.z += nz;
        }
    }
    p.y = world::height(p.x, p.z);
    if (fabsf(mx) + fabsf(mz) > 0.05f) {
        float want = atan2f(mx, mz);
        p.h = wrapAngle(p.h + wrapAngle(want - p.h) * clampf(turn * dt, 0, 1));
    }
}
// two walkers meeting near the player sometimes stop for a chat
static void chatUp(float dt) {
    static float t = 0;
    if ((t -= dt) > 0) return;
    t = 0.5f;
    int chatting = 0, near = 0;
    for (auto &p : list) if (!p.cop) { float dx = p.x - P.x, dz = p.z - P.z; if (dx * dx + dz * dz < 50 * 50) { near++; chatting += p.act == ACT_CHAT; } }
    if (chatting * 3 > near) return;
    for (size_t i = 0; i < list.size(); i++) {
        Ped &a = list[i];
        if (a.cop || a.dog || a.state != PED_WALK) continue;
        float ax = a.x - P.x, az = a.z - P.z;
        if (ax * ax + az * az > 45 * 45) continue;
        for (size_t j = i + 1; j < list.size(); j++) {
            Ped &b = list[j];
            if (b.cop || b.dog || b.state != PED_WALK) continue;
            float dx = b.x - a.x, dz = b.z - a.z, d2 = dx * dx + dz * dz;
            if (d2 > 3.2f * 3.2f || d2 < 0.5f || rnd() > 0.3f) continue;
            float d = sqrtf(d2), cx = (a.x + b.x) / 2, cz = (a.z + b.z) / 2, life = 6 + rnd() * 12;
            if (!walkable(cx + dx / d * 1.6f, cz + dz / d * 1.6f) || !walkable(cx - dx / d * 1.6f, cz - dz / d * 1.6f)) continue;
            bool crowded = false;   // don't squeeze in on top of another group
            for (auto &o : list) if (&o != &a && &o != &b && fabsf(o.x - cx) + fabsf(o.z - cz) < 4.5f) crowded = true;
            if (crowded) continue;
            a.x = cx - dx / d * 1.6f; a.z = cz - dz / d * 1.6f; b.x = cx + dx / d * 1.6f; b.z = cz + dz / d * 1.6f;
            for (Ped *q : {&a, &b}) { q->state = PED_IDLE; q->act = ACT_CHAT; q->gx = cx; q->gz = cz; q->stateT = life + rnd() * 2; q->speed = 0; }
            return;
        }
    }
}
// the dog trots around its owner on a short leash
static void dogUpdate(Ped &p, float dt) {
    const float LEASH = 2.7f;
    float tx = p.dogX, tz = p.dogZ;
    if (p.state != PED_DOWN && p.state != PED_DEAD) {
        float hx = sinf(p.h), hz = cosf(p.h), ph = (hash32(p.look) & 255) * 0.05f;
        float side = sinf(s_clock * 0.35f + ph) * 1.4f, ahead = p.speed > 0.5f ? 1.3f : 0.3f + sinf(s_clock * 0.23f + ph) * 0.8f;
        tx = p.x + hx * ahead + hz * side; tz = p.z + hz * ahead - hx * side;
    }
    float dx = tx - p.dogX, dz = tz - p.dogZ, d = sqrtf(dx * dx + dz * dz);
    float sp = d > 0.35f ? std::min(d * 2.2f, std::max(p.speed * 1.35f, 3.f)) : 0;
    p.dogSp = approach(p.dogSp, sp, dt * 20);
    if (d > 1e-3f) { p.dogX += dx / d * p.dogSp * dt; p.dogZ += dz / d * p.dogSp * dt; }
    if (p.dogSp > 0.2f) p.dogH = wrapAngle(p.dogH + wrapAngle(atan2f(dx, dz) - p.dogH) * clampf(7 * dt, 0, 1));
    float lx = p.dogX - p.x, lz = p.dogZ - p.z, l = sqrtf(lx * lx + lz * lz);
    if (l > LEASH) { p.dogX = p.x + lx / l * LEASH; p.dogZ = p.z + lz / l * LEASH; }
    p.dogPh += dt * (p.dogSp > 0.2f ? 6 + p.dogSp * 2.5f : 0);
}
// ---------------------------------------------------------------- gunfights: cover, peeking and flanking, shared by cops, gangs and armed civilians
enum { T_NONE, T_COVER, T_DUCK, T_PEEK, T_FLANK, T_HOLD };
static bool findCover(const Ped &p, float px, float pz, float &cx, float &cz) {   // the far side of a parked car from you, not already taken
    float bd = 13 * 13; bool any = false;
    for (auto &c : cars) {
        if (c.driven || c.type == CAR_TRAM || isBoat(c.type) || isBike(c.type) || c.vx * c.vx + c.vz * c.vz > 2 || (c.burnT > 0 && !c.wrecked)) continue;
        float dx = c.x - p.x, dz = c.z - p.z, d2 = dx * dx + dz * dz; if (d2 > bd) continue;
        float ax = c.x - px, az = c.z - pz, l = sqrtf(ax * ax + az * az); if (l < 6 || l > 26) continue;
        float fx = sinf(c.h), fz = cosf(c.h), along = fabsf(ax * fx + az * fz) / l;   // stand off its flank or its end, whichever faces away from you
        float off = lerpf(CAR_TYPES[c.type].wid, CAR_TYPES[c.type].len, along) * 0.5f + 0.95f, x = c.x + ax / l * off, z = c.z + az / l * off;
        bool taken = false; for (auto &o : list) if (&o != &p && (o.tac == T_COVER || o.tac == T_DUCK || o.tac == T_PEEK) && (o.coverX - x) * (o.coverX - x) + (o.coverZ - z) * (o.coverZ - z) < 1.6f * 1.6f) taken = true;
        float qx, qz; if (taken || world::collide(x, z, 0.4f, 0.6f, p.y, qx, qz)) continue;
        bd = d2; cx = x; cz = z; any = true;
    }
    return any;
}
// moves them for this frame; true = they may shoot. dp = distance to you, clear = nothing between you
static bool gunfight(Ped &p, float px, float pz, float dp, bool clear, float run, float dt) {
    float dx = (px - p.x) / dp, dz = (pz - p.z) / dp, side = (hash32((uint32_t)p.look * 13u + 1u) & 1) ? 1.f : -1.f;
    p.tacT -= dt;
    bool inCover = p.tac == T_COVER || p.tac == T_DUCK || p.tac == T_PEEK;
    if (inCover) {   // still behind it? if you've come round the side, or right up close, it's no use any more
        float ax = p.coverX - px, az = p.coverZ - pz, l = sqrtf(ax * ax + az * az) + 1e-3f; bool there = (p.coverX - p.x) * (p.coverX - p.x) + (p.coverZ - p.z) * (p.coverZ - p.z) < 4;
        if (dp < 5 || l > 30 || (there && (ax * -dx + az * -dz) / l < 0.6f)) { p.tac = T_HOLD; p.tacT = 0.8f; inCover = false; }
    }
    if (p.tacT <= 0) {
        float r = rnd();
        if (p.tac == T_DUCK) { p.tac = T_PEEK; p.tacT = 1.2f + r * 0.9f; p.shootT = std::max(p.shootT, 0.28f); }          // a beat to aim: that's your moment
        else if (p.tac == T_PEEK && r > 0.22f) { p.tac = T_DUCK; p.tacT = 0.7f + r * 0.9f; }
        else if (p.tac != T_FLANK && r < 0.38f) { p.tac = T_FLANK; p.tacT = 1.6f + r * 3; }
        else if (dp < 25 && findCover(p, px, pz, p.coverX, p.coverZ)) { p.tac = T_COVER; p.tacT = 4; }
        else { p.tac = T_HOLD; p.tacT = 1.2f + r; }
    }
    switch (p.tac) {
    case T_COVER: {
        float cx = p.coverX - p.x, cz = p.coverZ - p.z, l = sqrtf(cx * cx + cz * cz) + 1e-4f;
        if (l < 0.6f) { p.tac = T_DUCK; p.tacT = 0.5f + rnd() * 0.6f; p.speed = 0; return false; }
        p.speed = run; move(p, cx / l * run, cz / l * run, dt, true, 9); return false;
    }
    case T_DUCK: p.speed = 0; p.duck = approach(p.duck, 1, 7 * dt); p.h = wrapAngle(p.h + wrapAngle(atan2f(dx, dz) - p.h) * clampf(10 * dt, 0, 1)); return false;
    case T_PEEK: p.speed = 0; p.h = wrapAngle(p.h + wrapAngle(atan2f(dx, dz) - p.h) * clampf(12 * dt, 0, 1)); return p.duck < 0.3f;
    case T_FLANK: {   // swing round your side, closing in if far, backing off if near
        float in = dp > 13 ? 0.7f : dp < 8 ? -0.6f : 0.f, vx = -dz * side + dx * in, vz = dx * side + dz * in, l = sqrtf(vx * vx + vz * vz) + 1e-4f;
        p.speed = run * 0.8f; move(p, vx / l * p.speed, vz / l * p.speed, dt, true, 9); return dp < 14 && clear;
    }
    default:
        if (!clear || dp > 20) { p.speed = run; move(p, dx * run, dz * run, dt, true, 9); return clear; }   // can't see you: come and look
        { float s = sinf(s_clock * 0.9f + (p.look & 63)) > 0 ? 1.f : -1.f; move(p, -dz * s * 1.6f, dx * s * 1.6f, dt, true, 0); p.h = atan2f(dx, dz); p.speed = 0; return true; }
    }
}
void update(float dt) {
    s_dt = dt;
    spawnRing();
    float px = P.x, pz = P.z;
    bool playerInCar = P.car >= 0;
    float pcarSp = playerInCar ? fabsf(carSpeed(cars[P.car])) : 0;
    bool anyCopAdjacent = false;
    s_clock += dt;
    chatUp(dt);
    // cars fast enough to knock someone over: their hit circles once per frame, not once per ped
    struct MovingCar { int i; float cc[2][2], r, x, z, reach2; };
    static std::vector<MovingCar> mover; mover.clear();
    for (size_t i = 0; i < cars.size(); i++) {
        const Car &c = cars[i];
        if (c.vx * c.vx + c.vz * c.vz < 9) continue;
        MovingCar m; m.i = (int)i; carCircles(c, m.cc, m.r); m.x = c.x; m.z = c.z;
        float reach = CAR_TYPES[c.type].len + m.r + PED_RADIUS + 1; m.reach2 = reach * reach;
        mover.push_back(m);
    }
    if (debugMugT > 0) {
        debugMugT -= dt; float bd = 12 * 12;
        for (size_t i = 0; i < list.size(); i++) { Ped &q = list[i]; if (q.cop || q.gang >= 0 || q.state == PED_DEAD || q.state == PED_DOWN) continue; float d2 = (q.x - P.x) * (q.x - P.x) + (q.z - P.z) * (q.z - P.z); if (d2 < bd) { bd = d2; s_aimed = (int)i; } }
    }
    int aimed = s_aimed; s_aimed = -1; swingGap = std::max(0.f, swingGap - dt); clearT = std::max(0.f, clearT - dt); for (auto &p : list) if (p.ev && sought(p) && (p.x - P.x) * (p.x - P.x) + (p.z - P.z) * (p.z - P.z) < 64) clearT = std::max(clearT, 0.4f);
    for (size_t pi = 0; pi < list.size(); pi++) {
        Ped &p = list[pi];
        p.stateT -= dt;
        float dxp = px - p.x, dzp = pz - p.z, dp = sqrtf(dxp * dxp + dzp * dzp) + 1e-4f;
        // a gun on them (GTA 6): civilians freeze with their hands up, then hand over what they've got; a tough one with a piece draws on you
        if ((int)pi == aimed && !p.cop && p.gang < 0 && p.state != PED_HELD && dp < 14 && !playerInCar && p.state != PED_DOWN && p.state != PED_DEAD && p.state != PED_FIGHT) {
            if (p.armed) { p.state = PED_FIGHT; p.stateT = 10; p.shootT = 0.7f; p.act = ACT_NONE; }
            else {
                if (p.state != PED_HANDSUP) { p.state = PED_HANDSUP; p.act = ACT_NONE; p.aimHold = 0; p.speed = 0; }
                p.stateT = 1.6f; p.aimHold += dt;
                if (p.aimHold > 1.6f && !p.mugged) {
                    p.mugged = true;
                    int cash = 20 + (int)(hash32((uint32_t)p.look * 31u) % 160);
                    wallet::dropCash(p.x + dxp / dp * 0.8f, p.z + dzp / dp * 0.8f, cash);
                    char b[48]; snprintf(b, sizeof b, "MUGGED - $%d ON THE GROUND", cash); showPopup(b);
                    police::crime(1, 0.2f, p.x, p.z, true);
                }
            }
        }
        if (p.fireT > 0) { alight(p, dt); if (p.state != PED_DOWN && p.state != PED_DEAD && p.state != PED_HELD) {   /* nobody fights on fire: a mad run in no particular direction */
            const float a = p.h + sinf(s_clock * 2.3f + (p.look & 63)) * 3.0f * dt; p.h = wrapAngle(a); p.speed = 6.4f; move(p, sinf(p.h) * p.speed, cosf(p.h) * p.speed, dt, true, 0); p.punchT += dt; p.animT += dt * 14; continue; } }
        if (p.hp < p.lastHp - 0.01f) { p.hitT = 0.5f; p.cowerT = 0; }    // took a bullet: flinch + stagger
        p.lastHp = p.hp; p.hitT = std::max(0.f, p.hitT - dt); if (p.takeT < 9) p.takeT += dt;
        float stagger = clampf(1 - p.hitT * 1.6f, 0.2f, 1);
        if (p.stunT > 0 && p.state != PED_DOWN && p.state != PED_DEAD) {   // seeing stars: shoved back, going nowhere
            p.stunT -= dt; p.speed = 0; p.windT = 0; const float h = p.h; if (fabsf(p.kx) + fabsf(p.kz) > 0.2f) move(p, p.kx, p.kz, dt, true, 0); p.h = h; const float k = expf(-7 * dt); p.kx *= k; p.kz *= k; p.punchT += dt; p.animT += dt;
            if (p.stunT <= 0 && !p.cop && p.gang < 0) { if (p.tough && p.ev == 0) { p.state = PED_FIGHT; p.stateT = 10; p.shootT = 0.35f; } else { p.state = PED_FLEE; p.stateT = 6; p.fleeX = px; p.fleeZ = pz; } }
            continue;
        }
        if (p.outT > 0) { p.outT -= dt; p.speed = 0; p.animT += dt; if (Car *c = carById(p.outCar)) { const float W = CAR_TYPES[c->type].wid / 2 + 0.95f; const float bk = carTall(c->type) ? CAR_TYPES[c->type].len * 0.5f - 2.4f : -0.60f; p.x = c->x + cosf(c->h) * W * p.outS + sinf(c->h) * bk; p.z = c->z - sinf(c->h) * W * p.outS + cosf(c->h) * bk; p.h = p.hs = c->h; } p.y = world::height(p.x, p.z); continue; }   // one leg out of the car
        if (p.bargeT > 0 && p.state != PED_DOWN && p.state != PED_DEAD) { p.bargeT -= dt; p.speed = 0; const float h = p.h; move(p, p.kx, p.kz, dt, true, 0); p.h = h; const float k = expf(-6 * dt); p.kx *= k; p.kz *= k; continue; }   // shouldered aside: getting their feet back
        if (p.windT > 0 && !(p.state == PED_FIGHT && !p.armed) && p.state != PED_GANG && p.state != PED_COP_CHASE) p.windT = 0;
        if (p.duck > 0 && p.tac != T_DUCK) p.duck = std::max(0.f, p.duck - 6 * dt);
        if (p.tac && ((p.state != PED_COP_CHASE && p.state != PED_GANG && p.state != PED_FIGHT) || dp <= 3.f || dp >= (p.cop ? 27.f : 32.f) || (p.cop && (police::stars() < 2 || (playerInCar && pcarSp < 1.5f && dp < 9))))) { p.tac = T_NONE; p.tacT = 0; }   // the fight moved on: stand up
        if (p.cop && (p.state == PED_WALK || p.state == PED_IDLE || p.state == PED_WANDER_OFF) && dp < 55 && police::stars() > 0 && (dp < 12 || police::seen())) { p.state = PED_COP_CHASE; p.act = ACT_NONE; p.shootT = 0.8f; }   // off his break
        switch (p.state) {
        case PED_WALK: {
            p.speed = !p.cop && (hash32(p.look) >> 24) % 9 == 0 ? 1.3f : p.cop ? 1.5f : 1.9f;   // elderly walk slower, and so does anybody paid by the hour
            float ax = p.x + DX[p.dir] * 1.4f, az = p.z + DZ[p.dir] * 1.4f;
            if (!walkable(ax, az)) {
                // at a signalised corner facing the road: cross when cross-traffic has a red
                int ix = (int)floorf((p.x - 8) / 96.f + 0.5f), iz = (int)floorf((p.z - 8) / 96.f + 0.5f);
                float ox = fabsf(p.x - (ix * 96 + 8)), oz = fabsf(p.z - (iz * 96 + 8));
                bool corner = ox > 7 && ox < 17 && oz > 7 && oz < 17;
                int axis = (p.dir == 1 || p.dir == 3) ? 0 : 1;  // walking east/west crosses the north-south road
                if (corner && world::cellAt(ax, az) == world::C_ROAD && world::signalized(ix, iz) &&
                    traffic::signal(ix, iz, axis) == 0 && rnd() < 0.8f) { p.state = PED_CROSS; p.stateT = 12; break; }
                pickDir(p);
            }
            else if (rnd() < dt * 0.04f) pickDir(p);
            // near the player some stop to check their phone
            else if (dp < 60 && !p.dog && rnd() < dt * 0.02f) { p.state = PED_IDLE; p.act = ACT_PHONE; p.stateT = 3 + rnd() * 5; p.speed = 0; break; }
            // fast car close by: jump out of the way
            if (playerInCar && pcarSp > 14 && dp < 14) { p.state = PED_FLEE; p.stateT = 3; p.fleeX = px; p.fleeZ = pz; }
            move(p, DX[p.dir] * p.speed, DZ[p.dir] * p.speed, dt, false);
            break;
        }
        case PED_CROSS: {
            p.speed = 2.4f;
            move(p, DX[p.dir] * p.speed, DZ[p.dir] * p.speed, dt, false);
            if ((walkable(p.x, p.z) && p.stateT < 10.5f) || p.stateT <= 0) p.state = PED_WALK;
            break;
        }
        case PED_IDLE: {
            p.speed = 0;
            if (p.act == ACT_CHAT || p.act == ACT_GAWK) {   // keep facing the middle of the group
                float want = atan2f(p.gx - p.x, p.gz - p.z);
                p.h = wrapAngle(p.h + wrapAngle(want - p.h) * clampf(4 * dt, 0, 1));
            }
            if (playerInCar && pcarSp > 14 && dp < 14) { p.state = PED_FLEE; p.stateT = 3; p.fleeX = px; p.fleeZ = pz; p.act = ACT_NONE; break; }
            if (p.stateT <= 0) { p.state = PED_WALK; p.act = ACT_NONE; pickDir(p); }
            break;
        }
        case PED_FLEE: {
            if (p.ev == 1) { p.stateT = 5; p.fleeX = px; p.fleeZ = pz; p.cowerT = 0; }
            float dx = p.x - p.fleeX, dz = p.z - p.fleeZ, l = sqrtf(dx * dx + dz * dz) + 1e-4f;
            if (p.cowerT > 0) {   // frozen, cowering, facing the danger
                p.cowerT -= dt; p.speed = 0;
                float want = atan2f(-dx, -dz);
                p.h = wrapAngle(p.h + wrapAngle(want - p.h) * clampf(8 * dt, 0, 1));
                break;
            }
            // scatter: each runs off at their own angle instead of in a line
            float sa = (((hash32(p.look) >> 5) % 100) / 100.f - 0.5f) * 1.3f, cs = cosf(sa), sn = sinf(sa);
            float rx = dx * cs - dz * sn, rz = dx * sn + dz * cs;
            p.speed = (p.ev == 1 ? 6.1f : 5.6f) * stagger;
            move(p, rx / l * p.speed, rz / l * p.speed, dt, true, 9);
            if (p.stateT <= 0) { p.state = PED_WALK; pickDir(p); }
            break;
        }
        case PED_DOWN: case PED_DEAD: {
            { const float was = p.downT; p.downT += dt; const float t0 = was * FALLRATE, t1 = p.downT * FALLRATE;
                if (p.fall == 5 && t0 < 1.11f && t1 >= 1.11f) { const float u = cast::LEG * PLAYER_SCALE * p.big, bx = p.x - sinf(p.h) * u * 0.7f, bz = p.z - cosf(p.h) * u * 0.7f; audio::bodyFall(bx, bz); if (dp < 70) wham::land({bx, p.y, bz}, 1.1f); if (dp < 16) shakeCamera(0.08f); if (p.purse > 0) { wham::bits({bx, p.y + 0.8f, bz}, 0, 0, 0, 5); wallet::dropCash(bx, bz, p.purse); p.purse = 0; } }
                if (p.fall >= 3 && t1 >= cast::len(FALL[p.fall])) {   // down for good: hand over to the ordinary way of lying there, without them moving
                    if (p.fall == 3) { p.h = p.hs = wrapAngle(p.h + PI); p.fall = 1; } else { if (p.fall == 5) { const float u = 0.82f * cast::LEG * PLAYER_SCALE * p.big; p.x -= sinf(p.h) * u; p.z -= cosf(p.h) * u; } p.fall = 0; } p.snap = true; } }
            if (p.vy != 0 || p.y > world::height(p.x, p.z) + 0.4f) p.air += dt; else p.air = 0;
            if (p.vy != 0 || p.vx != 0 || p.vz != 0) {
                p.vy -= 22 * dt; p.x += p.vx * dt; p.z += p.vz * dt; p.y += p.vy * dt;
                float g = world::height(p.x, p.z);
                if (p.y <= g) { p.y = g; const float fell = -p.vy; p.vy = 0;
                    if (p.thud) { p.thud = false; audio::bodyFall(p.x, p.z); const float k = clampf(fell / 6, 0.4f, 1.6f); if (dp < 70) { wham::land({p.x, p.y, p.z}, k); if (p.flung && dp < 16) shakeCamera(0.07f * k); } if (fell > 3.5f) p.vy = fell * 0.26f; }
                    if (p.purse > 0 && p.fall != 5) { wham::bits({p.x, p.y + 0.8f, p.z}, 0, 0, 0, 5); wallet::dropCash(p.x, p.z, p.purse); p.purse = 0; } p.vx *= 0.5f; p.vz *= 0.5f; if (fabsf(p.vx) + fabsf(p.vz) < 0.3f) p.vx = p.vz = 0; }
                float qx, qz; if (p.flung && p.vx * p.vx + p.vz * p.vz > 6) for (auto &o : list) if (&o != &p && canHit(o) && o.stunT <= 0 && (o.x - p.x) * (o.x - p.x) + (o.z - p.z) * (o.z - p.z) < 1.7f) {   // into his mates
                    o.stunT = 0.9f; o.hitT = 0.45f; o.kx = p.vx * 0.6f; o.kz = p.vz * 0.6f; o.windT = 0; o.daze++; o.act = ACT_NONE; audio::punch(true, o.x, o.z); take(o, C_HITBK); o.fall = 1; }
                if (world::collide(p.x, p.z, 0.4f, 0.6f, p.y, qx, qz)) { if (p.flung && p.vx * p.vx + p.vz * p.vz > 9) { p.stateT += 2; wham::land({p.x, p.y, p.z}, 1); fx::dust({p.x, p.y + 1.2f, p.z}); fx::dust({p.x, p.y + 0.5f, p.z}); audio::punch(true, p.x, p.z); shakeCamera(0.12f); p.flung = false; } p.x += qx; p.z += qz; p.vx = -p.vx * 0.3f; p.vz = -p.vz * 0.3f; }
            }
            p.lie = std::min(1.f, p.lie + dt * 5);
            if (p.state == PED_DOWN && p.stateT <= 0) {
                p.lie = 0; p.downT = p.air = 0; p.flung = false; p.daze = 0; if (p.sleepy) { p.sleepy = false; p.state = PED_WALK; if (p.cop) p.state = police::stars() > 0 ? PED_COP_CHASE : PED_WANDER_OFF; else if (p.gang >= 0) p.state = PED_GANG; p.stateT = 5; break; } p.state = p.cop ? PED_COP_CHASE : PED_FLEE; p.stateT = 6; p.fleeX = px; p.fleeZ = pz;
                if (!p.cop && p.gang < 0 && p.tough && dp < 20) { p.state = PED_FIGHT; p.stateT = 9; p.shootT = 0.6f; }   // gets up swinging
            }
            break;
        }
        case PED_COP_CHASE: {
            if (police::stars() == 0) { p.state = PED_COP_RETURN; break; }
            if (p.foe == 2) { shieldman(p, dxp, dzp, dp, dt, playerInCar); if (playerInCar ? (pcarSp < 1.5f && dp < 4.2f) : (dp < 2.6f && P.downT <= 0.5f && P.downT > 0)) anyCopAdjacent = true; if (playerInCar && pcarSp > 6 && dp > 45) p.state = PED_COP_RETURN; break; }
            // CTW ladder on foot: 1 star - nightstick and cuffs; 2+ - they shoot; NOOSE/FIB/army bring SMGs (army: shotguns too)
            int st = police::stars();
            p.speed = p.unit == 3 ? 6.6f : 7.5f;
            float stop = playerInCar ? 3.2f : 1.9f;
            p.shootT -= dt;
            bool armed = st >= 2 && dp < 26 && weapons::clearShot(p.x, p.z, px, pz, p.y + 2.f);
            // surround, don't conga-line: each officer takes their own side of you
            float slot = ((hash32((uint32_t)p.look * 13u + 1u) & 1023) / 1023.f) * 2 * PI;
            float tx = px, tz = pz;
            if (dp > 4) { float rr = std::min(dp * 0.35f, 7.f); tx += sinf(slot) * rr; tz += cosf(slot) * rr; }
            float dxt = tx - p.x, dzt = tz - p.z, dt2 = sqrtf(dxt * dxt + dzt * dzt) + 1e-4f;
            p.speed *= stagger;
            if (st >= 2 && dp > 4 && dp < 27 && !(playerInCar && pcarSp < 1.5f && dp < 9)) armed = gunfight(p, px, pz, dp, armed, p.speed, dt) && armed;
            else if (dp > stop) {
                float ux = dxt / dt2, uz = dzt / dt2; p.jamT += dt;
                if (p.jamT > 0.5f) { float mx = p.x - p.jamX, mz = p.z - p.jamZ; if (mx * mx + mz * mz < 1.2f && p.sideT <= 0) { p.sideT = 1.1f; p.sideA = p.sideA > 0 ? -1.75f : 1.75f; } p.jamT = 0; p.jamX = p.x; p.jamZ = p.z; }   // their own cruiser's in the way: go round it
                if (p.sideT > 0) { p.sideT -= dt; float c = cosf(p.sideA), n = sinf(p.sideA), rx = ux * c - uz * n; uz = ux * n + uz * c; ux = rx; }
                move(p, ux * p.speed, uz * p.speed, dt, true, 9);
            }
            else { p.speed = 0; p.h = atan2f(dxp, dzp); }
            if (armed && p.shootT <= 0) {
                float moving = playerInCar ? pcarSp * 0.004f : P.speed * 0.01f;
                int w = p.unit == 3 ? p.weapon : (p.swat || p.unit == 2) ? weapons::W_SMG : weapons::W_PISTOL;
                weapons::fire(w, p.x, p.z, p.y + 2.1f, atan2f(dxp, dzp), weapons::BY_COP, 0, 0.05f + moving);
                p.shootT = w == weapons::W_SMG ? 0.22f : w == weapons::W_SHOTGUN ? 1.2f : 0.9f + rnd() * 0.5f;
                if (w == weapons::W_SMG && rnd() < 0.25f) p.shootT = 1.2f;   // burst pause
            }
            if (st == 1 && !playerInCar && (dp < 1.95f || p.windT > 0)) { swing(p, dp, 7, 1.2f, 1.1f, dt); elbow(p, dp, dt); } else p.windT = 0;   // CTW: one star is the nightstick
            bool canArrest = playerInCar ? (pcarSp < 1.5f && dp < 4.2f) : (dp < 2.6f && P.downT <= 0.5f);
            if (canArrest) anyCopAdjacent = true;
            if (playerInCar && pcarSp > 6 && dp > 45) p.state = PED_COP_RETURN;
            break;
        }
        case PED_COP_RETURN: {
            Car *c = carById(p.copCar);
            if (!c || c->wrecked) { p.state = PED_WANDER_OFF; break; }
            float dx = c->x - p.x, dz = c->z - p.z, l = sqrtf(dx * dx + dz * dz) + 1e-4f;
            p.speed = 6.3f;
            move(p, dx / l * p.speed, dz / l * p.speed, dt, true);
            if (l < 4) { c->crewOut = std::max(0, c->crewOut - 1); p.stateT = -999; }
            if (police::stars() > 0 && !playerInCar && dp < 40) p.state = PED_COP_CHASE;
            break;
        }
        case PED_GANG: {
            if (p.foe == 3) p.y = p.roofY; if (p.miffT > 0) p.miffT -= dt;
            if (p.hitT > 0.45f && !p.notYou) { p.alert = true; gangs::provoke(p.gang); }   // shot or punched, by you or yours. A cop who missed you isn't your fault
            if (p.hitT <= 0) p.notYou = false;
            bool hostile = p.alert || gangs::hostile(p.gang, p.x, p.z);
            if (hostile && dp < 32 && P.health > 0) {
                p.alert = true; if (p.foe == 1) { batter(p, dxp, dzp, dp, dt, playerInCar); break; } if (p.foe == 2) { shieldman(p, dxp, dzp, dp, dt, playerInCar); break; } if (p.foe == 3) { thrower(p, dxp, dzp, dp, dt, playerInCar); break; }
                bool clear = weapons::clearShot(p.x, p.z, px, pz, p.y + 2.f);
                float want = atan2f(dxp, dzp);
                p.h = wrapAngle(p.h + wrapAngle(want - p.h) * clampf(8 * dt, 0, 1));
                // close the distance if they can't see you, otherwise hold and shoot
                float keep = p.weapon == weapons::W_FISTS ? 1.4f : clear ? 11.f : 3.f; bool fire = true;
                if (p.weapon != weapons::W_FISTS && dp > 3) fire = gunfight(p, px, pz, dp, clear, 5.2f * stagger, dt);
                else if (p.weapon == weapons::W_FISTS && !playerInCar && dp < 6) { if (!swing(p, dp, 8, 2, 0.9f, dt)) circle(p, dxp, dzp, dp, 5.2f * stagger, dt); elbow(p, dp, dt); }
                else if (dp > keep) { p.speed = 5.2f * stagger; move(p, dxp / dp * p.speed, dzp / dp * p.speed, dt, true, 9); }
                else p.speed = 0;
                p.shootT -= dt;
                if (p.shootT <= 0 && p.weapon != weapons::W_FISTS && clear && fire && dp < 26) {
                    float moving = playerInCar ? pcarSp * 0.005f : P.speed * 0.012f;
                    weapons::fire(p.weapon, p.x, p.z, p.y + 2.1f, want, weapons::BY_COP, 0, 0.07f + moving);
                    p.shootT = p.weapon == weapons::W_SMG ? 0.25f + (rnd() < 0.2f ? 1.f : 0) : p.weapon == weapons::W_SHOTGUN ? 1.3f : 0.8f + rnd() * 0.6f;
                }
            } else if (p.foe == 3) { p.speed = 0; if (dp > 90) p.alert = false; if (p.stateT <= 0) { p.h = wrapAngle(p.h + (rnd() - 0.5f) * 1.2f); p.stateT = 2 + rnd() * 3; }
            } else {
                // hanging out: drift back to the post, look around
                float dx = p.postX - p.x, dz = p.postZ - p.z, l = sqrtf(dx * dx + dz * dz);
                if (l > (p.ev == 2 && p.goSp > 0 ? 2.1f : 1.5f)) { p.speed = p.ev == 2 && p.goSp > 0 ? p.goSp : 2.2f; move(p, dx / l * p.speed, dz / l * p.speed, dt, true); }   /* goSp: he's been sent to do something there */
                else if (p.ev == 2 && p.goSp > 0) { p.speed = 0; p.h = wrapAngle(p.h + wrapAngle(atan2f(dx, dz) - p.h) * clampf(8 * dt, 0, 1)); }
                else { p.speed = 0; if (p.stateT <= 0) { p.h = wrapAngle(p.h + (rnd() - 0.5f) * 2); p.stateT = 2 + rnd() * 3; }
                    if (!playerInCar && dp < 14 && dp < sneak::noise() * 1.15f) { p.h = wrapAngle(p.h + wrapAngle(atan2f(dxp, dzp) - p.h) * clampf(5 * dt, 0, 1)); p.stateT = 2.4f; } }   // he heard that
                if (dp > 60) p.alert = false;
            }
            break;
        }
        case PED_CALL: {   // phone to ear, turned away from the trouble; finish the call and the cops are coming
            p.speed = 0;
            float want = atan2f(p.x - p.callX, p.z - p.callZ);
            p.h = wrapAngle(p.h + wrapAngle(want - p.h) * clampf(5 * dt, 0, 1));
            if (playerInCar && pcarSp > 14 && dp < 14) { p.state = PED_FLEE; p.stateT = 3; p.fleeX = px; p.fleeZ = pz; p.act = ACT_NONE; break; }   // dives clear, drops the call
            if ((p.callT -= dt) <= 0) {
                p.state = PED_FLEE; p.stateT = 5; p.fleeX = p.callX; p.fleeZ = p.callZ; p.act = ACT_NONE;
                police::crime(p.callStars, p.callAdd, p.callX, p.callZ, false);
                if (police::stars() > 0) showPopup("A WITNESS CALLED THE COPS");
            }
            break;
        }
        case PED_FIGHT: {   // CTW: a tough guy (or the driver you just dumped) comes at you
            if (p.stateT <= 0 || dp > 35 || (playerInCar && pcarSp > 8) || P.health <= 0) { p.state = PED_FLEE; p.stateT = 4; p.fleeX = px; p.fleeZ = pz; break; }
            float want = atan2f(dxp, dzp);
            p.h = wrapAngle(p.h + wrapAngle(want - p.h) * clampf(9 * dt, 0, 1));
            p.shootT -= dt;
            if (p.armed) {   // keep a little distance and shoot
                bool clear = weapons::clearShot(p.x, p.z, px, pz, p.y + 2.f);
                bool fire = dp > 3 ? gunfight(p, px, pz, dp, clear, 4.6f * stagger, dt) : true;
                if (clear && fire && dp < 22 && p.shootT <= 0) { weapons::fire(weapons::W_PISTOL, p.x, p.z, p.y + 2.1f, want, weapons::BY_COP, 0, 0.12f); p.shootT = 0.9f + rnd() * 0.7f; }
            } else {
                if (!playerInCar && dp < 6) { if (!swing(p, dp, 6, 1.5f, 0.85f, dt)) circle(p, dxp, dzp, dp, 5.4f * stagger, dt); elbow(p, dp, dt); }
                else if (dp > 1.3f) { p.speed = 5.4f * stagger; move(p, dxp / dp * p.speed, dzp / dp * p.speed, dt, true, 9); } else p.speed = 0;
            }
            break;
        }
        case PED_SCENE: {   // beat.cpp says where and what; this does the walking
            p.clipT += dt; if (p.inT > 0) { p.inT += dt * 1.35f; p.speed = 0; if (p.inT > 0.84f) p.stateT = -999; break; }
            const float dx = p.goX - p.x, dz = p.goZ - p.z, l = sqrtf(dx * dx + dz * dz);
            if (p.goSp > 0 && l < 0.30f) { p.goSp = 0; p.jamT = p.sideT = 0; }
            if (p.goSp > 0) {
                p.speed = std::min(p.goSp, 0.9f + l * 3.2f) * stagger; float ux = dx / l, uz = dz / l; p.jamT += dt;
                if (p.jamT > 0.5f) { const float mx = p.x - p.jamX, mz = p.z - p.jamZ; if (mx * mx + mz * mz < 0.05f * p.goSp * p.goSp && l > 0.8f && p.sideT <= 0) { p.sideT = 0.8f; p.sideA = p.sideA > 0 ? -1.4f : 1.4f; } p.jamT = 0; p.jamX = p.x; p.jamZ = p.z; }   // round the postbox
                if (p.sideT > 0) { p.sideT -= dt; const float c = cosf(p.sideA), n = sinf(p.sideA), rx = ux * c - uz * n; uz = ux * n + uz * c; ux = rx; }
                move(p, ux * p.speed, uz * p.speed, dt, true, 9);
            } else { p.speed = 0; if (p.wantH < 1e8f) p.h = wrapAngle(p.h + wrapAngle(p.wantH - p.h) * clampf(8 * dt, 0, 1)); }
            if (p.lift > 0) p.y = world::height(p.x, p.z) + p.lift;
            break;
        }
        case PED_HELD: if (!moves::holding()) { p.state = PED_FLEE; p.stateT = 5; p.fleeX = px; p.fleeZ = pz; } break;   // moves.cpp has them
        case PED_HANDSUP: {
            p.speed = 0;
            p.h = wrapAngle(p.h + wrapAngle(atan2f(dxp, dzp) - p.h) * clampf(6 * dt, 0, 1));
            if (p.stateT <= 0) { p.state = PED_FLEE; p.stateT = 6; p.fleeX = px; p.fleeZ = pz; }
            break;
        }
        case PED_WANDER_OFF: {
            if (p.hearT > 0) { p.speed = 0; break; }
            p.speed = 2.5f;
            move(p, DX[p.dir] * p.speed, DZ[p.dir] * p.speed, dt, true);
            break;
        }
        }
        if (p.hearT > 0) { p.hearT -= dt; if (p.state == PED_IDLE || p.state == PED_WANDER_OFF) { if (p.hearT < 1.95f) p.h = wrapAngle(p.h + wrapAngle(atan2f(p.hearX - p.x, p.hearZ - p.z) - p.h) * clampf(6 * dt, 0, 1)); } else p.hearT = 0; }
        p.punchT += dt; p.animT += dt * (p.speed > 0.05f ? 5.4f + 1.36f * p.speed : 1.f);   // stride phase (radians)
        if (p.dog) dogUpdate(p, dt);
        // getting hit by cars
        if (p.state != PED_DEAD && p.state != PED_DOWN) {
            for (auto &m : mover) {
                if ((p.x - m.x) * (p.x - m.x) + (p.z - m.z) * (p.z - m.z) > m.reach2 || m.i >= (int)cars.size()) continue;
                Car &c = cars[m.i];
                float sp = sqrtf(c.vx * c.vx + c.vz * c.vz);
                if (sp < 3) continue;
                float (&cc)[2][2] = m.cc; float r = m.r;
                bool hit = false;
                for (auto &k : cc) { float dx = p.x - k[0], dz = p.z - k[1]; if (dx * dx + dz * dz < (r + PED_RADIUS) * (r + PED_RADIUS)) hit = true; }
                if (!hit) continue;
                if (&c != (P.car >= 0 ? &cars[P.car] : 0) && sp < 5.2f && (p.state == PED_WALK || p.state == PED_CROSS || p.state == PED_IDLE) && !p.cop) {   // a nudge: off the bumper and on their way, with a word for the driver
                    if (p.bargeT <= 0) { const float sd = (p.x - c.x) * cosf(c.h) - (p.z - c.z) * sinf(c.h) > 0 ? 1.f : -1.f; p.bargeT = 0.62f; p.kx = cosf(c.h) * sd * 4.2f + c.vx * 0.6f; p.kz = -sinf(c.h) * sd * 4.2f + c.vz * 0.6f; c.vx *= 0.3f; c.vz *= 0.3f; static const char *N[] = {"I'M CROSSING HERE! OBVIOUSLY!", "MY LAWYER IS MY COUSIN!", "NICE BRAKES, GRANDPA!", "I'M KEEPING THAT HUBCAP!"}; if (rnd() < 0.5f && dp < 34) beat::shout(p, N[rand() & 3]); } break; }
                bool dead = sp > 11; if (getenv("SF_LOG")) printf("RUNOVER by type %d ai %d siren %d cop %d speed %.1f ped state %d sc %d cell %d dead %d\n", c.type, c.ai, c.siren, c.cop, sp, p.state, p.sc, world::cellAt(p.x, p.z), dead);
                p.hitT = 0.5f; knock(p, c.vx * 0.9f + (rnd() - 0.5f) * 3, c.vz * 0.9f + (rnd() - 0.5f) * 3, 3 + sp * 0.25f, dead); p.koed = !dead; wham::mown(c, {p.x, p.y, p.z}, sp, P.car >= 0 && &cars[P.car] == &c && !P.passenger);
                c.vx *= 0.93f; c.vz *= 0.93f;
                bool byPlayer = P.car >= 0 && &cars[P.car] == &c;
                if (byPlayer && !P.passenger) {   // somebody else's driving isn't on you
                    shakeCamera(0.25f);
                    if (p.cop) police::crime(3, 1.0f, p.x, p.z, false);
                    else police::crime(1, 0.4f, p.x, p.z, true);
                }
                scare(p.x, p.z, 20);
                break;
            }
        }
    }
    // the arrest clock: any cop touching the player keeps it running
    if (anyCopAdjacent && !rob::hostageHeld() && !moves::holding()) P.bustT += dt; else P.bustT = P.bustT < 0 ? std::min(0.f, P.bustT + dt) : std::max(0.f, P.bustT - dt * 2);
    // remove: far away, dead for a while, or cops who got back in their car
    list.erase(std::remove_if(list.begin(), list.end(), [&](const Ped &p) {
        float dx = p.x - px, dz = p.z - pz, d2 = dx * dx + dz * dz;
        if (p.gone || p.stateT < -900) return true;
        if (p.state == PED_DEAD && p.stateT <= 0 && d2 > 50 * 50) return true;
        bool keep = p.cop && (p.state == PED_COP_CHASE);
        return !keep && d2 > 150.f * 150.f;
    }), list.end());
}

// ---------------------------------------------------------------- drawing
static MeshBuilder mb;
static VtxVec s_ink;   // CTW ink outline: slightly fattened near-black copy of every part, drawn first
static bool s_inkOn = false;
static float inkWidth(float x, float y, float z);
// one box of a person: corners from the matrix axes (3 scaled columns + adds instead of 8 full
// transforms), and the 5 face shades from 3 normals (a box's opposite faces share one) instead
// of a cross product + two normalisations per face. The ink copy goes straight into s_ink.
static const V3 SUN_N = norm(v3(0.5f, 0.75f, 0.42f));   // same sun as render.cpp's faceLight
static inline float sunDot(V3 n) { float l = len(n); return l > 1e-6f ? dot(n, SUN_N) / l : dot(n, SUN_N); }
// toon bands, like the DS toon table: lit / mid / shadow instead of a smooth ramp - crisp comic shapes from above
static inline float lightK(float d) { return d > 0.5f ? 1.06f : d > 0.05f ? 0.88f : d > -0.45f ? 0.72f : 0.62f; }
static inline void boxCorners(const M4 &m, float x0, float y0, float z0, float x1, float y1, float z1, V3 p[8], V3 &ex, V3 &ey, V3 &ez) {
    V3 o = m4xform(m, v3(x0, y0, z0));
    ex = v3(m.m[0], m.m[1], m.m[2]) * (x1 - x0); ey = v3(m.m[4], m.m[5], m.m[6]) * (y1 - y0); ez = v3(m.m[8], m.m[9], m.m[10]) * (z1 - z0);
    p[0] = o; p[1] = o + ex; p[3] = o + ez; p[2] = p[1] + ez; p[4] = o + ey; p[5] = p[1] + ey; p[6] = p[2] + ey; p[7] = p[3] + ey;
}
static inline uint32_t pack(RGB c) { Vtx v; v.r = c.r; v.g = c.g; v.b = c.b; v.a = 255; uint32_t w; memcpy(&w, &v.r, 4); return w; }
struct Bands {   // lit / mid / shadow / deep, ready to store; the band test needs no square root
    uint32_t c[4]; Bands(RGB q) { c[0] = pack(shade(q, 1.06f)); c[1] = pack(shade(q, 0.88f)); c[2] = pack(shade(q, 0.72f)); c[3] = pack(shade(q, 0.62f)); }
    inline uint32_t of(V3 n) const { float d = n.x * SUN_N.x + n.y * SUN_N.y + n.z * SUN_N.z, l2 = n.x * n.x + n.y * n.y + n.z * n.z, d2 = d * d; return d > 0 ? (d2 > 0.25f * l2 ? c[0] : d2 > 0.0025f * l2 ? c[1] : c[2]) : (d2 < 0.2025f * l2 ? c[2] : c[3]); }
};
struct VtxW { float x, y, z, u, v; uint32_t c; };
static inline void putV(Vtx *o, V3 p, uint32_t c) { VtxW *w = (VtxW *)(void *)o; w->x = p.x; w->y = p.y; w->z = p.z; w->u = 0; w->v = 0; w->c = c; }
static inline void putC(Vtx *o, const VtxW &p, uint32_t c) { VtxW *w = (VtxW *)(void *)o; *w = p; w->c = c; }
static inline void putQuadW(Vtx *&o, V3 a, V3 b, V3 c, V3 d, uint32_t k) { putV(o, a, k); putV(o + 1, b, k); putV(o + 2, c, k); putV(o + 3, a, k); putV(o + 4, c, k); putV(o + 5, d, k); o += 6; }
static inline void putQuad(Vtx *&o, V3 a, V3 b, V3 c, V3 d, RGB col) {
    Vtx A = {a.x, a.y, a.z, 0, 0, col.r, col.g, col.b, 255}, B = {b.x, b.y, b.z, 0, 0, col.r, col.g, col.b, 255};
    Vtx C = {c.x, c.y, c.z, 0, 0, col.r, col.g, col.b, 255}, D = {d.x, d.y, d.z, 0, 0, col.r, col.g, col.b, 255};
    o[0] = A; o[1] = B; o[2] = C; o[3] = A; o[4] = C; o[5] = D; o += 6;
}
static void part(const M4 &m, float x0, float y0, float z0, float x1, float y1, float z1, RGB c) {
    V3 p[8], ex, ey, ez;
    if (s_inkOn) {   // CTW ink: a slightly fattened near-black copy, nudged down a hair
        const float e = 0.03f;
        boxCorners(m, x0 - e, y0 - e * 0.5f, z0 - e, x1 + e, y1 + e * 0.5f, z1 + e, p, ex, ey, ez);
        for (auto &q : p) q.y -= 0.01f;
        size_t n = s_ink.size(); s_ink.resize(n + 30); Vtx *o = &s_ink[n]; RGB k = rgb(14, 8, 24);
        putQuad(o, p[3], p[2], p[6], p[7], k); putQuad(o, p[1], p[0], p[4], p[5], k);
        putQuad(o, p[2], p[1], p[5], p[6], k); putQuad(o, p[0], p[3], p[7], p[4], k);
        putQuad(o, p[7], p[6], p[5], p[4], k);
    }
    boxCorners(m, x0, y0, z0, x1, y1, z1, p, ex, ey, ez);
    V3 nz = cross(ex, ey), nx = cross(ey, ez), ny = cross(ez, ex); const Bands K(c);
    size_t n = mb.v.size(); mb.v.resize(n + 30); Vtx *o = &mb.v[n];
    putQuadW(o, p[3], p[2], p[6], p[7], K.of(nz)); putQuadW(o, p[1], p[0], p[4], p[5], K.of(nz * -1.f));
    putQuadW(o, p[2], p[1], p[5], p[6], K.of(nx)); putQuadW(o, p[0], p[3], p[7], p[4], K.of(nx * -1.f));
    putQuadW(o, p[7], p[6], p[5], p[4], K.of(ny));
}
static M4 m4scale3(float x, float y, float z) { M4 r = m4id(); r.m[0] = x; r.m[5] = y; r.m[10] = z; return r; }
// a chunky rod between two world points (dog leash)
static void rod(V3 a, V3 b, float w, RGB c) {
    V3 d = b - a, sd = norm(cross(d, v3(0, 1, 0))) * w, up = norm(cross(sd, d)) * w;
    mb.quadShaded(a - sd + up, a + sd + up, b + sd + up, b - sd + up, c);
    mb.quadShaded(a + sd + up, a + sd - up, b + sd - up, b + sd + up, c);
    mb.quadShaded(a - sd - up, a - sd + up, b - sd + up, b - sd - up, c);
}
static void drawDog(const Ped &p, V3 hand) {
    uint32_t L = hash32(p.look * 7u + 3u); int breed = (L >> 9) % 4; float gy = world::height(p.dogX, p.dogZ);
    cast::on(umbra::under(p.dogX, p.dogZ)); V3 nk = cast::dog(breed, DOGC[L % 5], (L & 64) != 0, p.dogX, gy, p.dogZ, p.dogH, p.dogPh, clampf(p.dogSp / 2.5f, 0, 1), s_clock + p.dogX, inkWidth(p.dogX, gy, p.dogZ) * (s_inkOn ? 1 : 0)); cast::on(umbra::Ground());
    V3 mid = (hand + nk) * 0.5f; mid.y -= 0.30f; rod(hand, mid, 0.026f, rgb(230, 40, 50)); rod(mid, nk, 0.026f, rgb(230, 40, 50));   // the lead sags a bit
}
// how wide an outline has to be to come out a bit over a pixel, from wherever the camera is
static float inkWidth(float x, float y, float z) { float dy = cameraHeight() - y, dx = x - P.x, dz = z - P.z; return clampf(sqrtf(dy * dy + dx * dx + dz * dz) * 0.00102f, 0.018f, 0.062f); }
// ---- people. What they're doing is worked out here; what they look like and how it moves is cast.cpp's job
// what the awkward ones carry: worked out from where their hands ended up
static void kit(const Ped &p, int full, float ink) {
    const V3 r = cast::hand(true), l = cast::hand(false), f = {sinf(p.h), 0, cosf(p.h)}, side = {cosf(p.h), 0, -sinf(p.h)}; s_inkOn = ink > 0; const bool down = p.state == PED_DOWN || p.state == PED_DEAD;
    if (p.foe == 1) { V3 d = r - l; const float n = sqrtf(dot(d, d)); const bool two = p.alert && n > 0.05f && n < 0.7f; d = two ? d * (1 / n) : norm(f * -0.5f + v3(0, 0.75f, 0)); const V3 a = r - d * 0.35f, b = r + d * 0.75f, c = r + d * 1.75f; if (s_inkOn) { const size_t n0 = mb.v.size(); rod(a - d * 0.04f, b, 0.085f, rgb(14, 8, 24)); rod(b, c + d * 0.05f, 0.140f, rgb(14, 8, 24)); s_ink.insert(s_ink.end(), mb.v.begin() + n0, mb.v.end()); mb.v.resize(n0); s_inkOn = false; } rod(a, b, 0.055f, rgb(200, 140, 80)); rod(b, c, 0.105f, rgb(232, 178, 108)); }
    else if (p.foe == 3) { if (full != cast::C_HURL || p.punchT < 0.17f) { const V3 q = r + v3(0, 0.1f, 0); mb.obox(q, 0.10f, 0.20f, 0.10f, p.h, rgb(104, 172, 90)); mb.obox({q.x, q.y + 0.30f, q.z}, 0.05f, 0.10f, 0.05f, p.h, rgb(255, 170, 60)); } }
    else {   // a curved black slab with a slot to look through, taller than it needs to be
        const float open = down ? 1 : clampf(p.shieldT * 3, 0, 1); const V3 at = down ? V3{p.x + side.x * 1.2f, world::height(p.x, p.z) + 0.12f, p.z + side.z * 1.2f} : l + f * 0.28f + side * (0.25f * open) + v3(0, -0.30f - 0.35f * open, 0); const V3 up = down ? f : norm(v3(0, 1, 0) + f * (-0.10f - 0.5f * open)), out = down ? v3(0, 1, 0) : norm(f + side * (0.75f * open)), sd = norm(cross(up, out));
        for (int k = -1; k <= 1; k++) { const V3 n = norm(out + sd * (0.38f * k)), u = up, x = norm(cross(u, n)), c = at + sd * (0.52f * k) - out * (0.10f * k * k); M4 m = {{x.x, x.y, x.z, 0, u.x, u.y, u.z, 0, n.x, n.y, n.z, 0, c.x, c.y, c.z, 1}}; part(m, -0.29f, -0.95f, -0.045f, 0.29f, 1.02f, 0.045f, p.shieldT < 0 ? rgb(214, 222, 236) : rgb(52, 58, 74)); if (!s_inkOn || 1) { const bool was = s_inkOn; s_inkOn = false; part(m, -0.27f, 0.58f, 0.03f, 0.27f, 0.82f, 0.06f, rgb(150, 206, 232)); part(m, -0.29f, 0.02f, 0.03f, 0.29f, 0.30f, 0.058f, rgb(236, 240, 246)); s_inkOn = was; } }
    }
    s_inkOn = false;
}
// what a scene puts in their hands: 1 a pad and pen, 2 a coffee and a doughnut, 3 the paddles, 4 the bag, 5 a burrito, 6 a marker pen
static void props(const Ped &p, float ink) {
    const V3 r = cast::hand(true), l = cast::hand(false); s_inkOn = ink > 0; auto bx = [&](V3 q, float a, float b, float c, RGB k) { mb.obox(q, a, b, c, p.h, k); };
    switch (p.hands) {
    case 1: bx(l + v3(0, 0.10f, 0), 0.17f, 0.03f, 0.22f, rgb(250, 246, 226)); bx(r + v3(0, 0.12f, 0), 0.03f, 0.13f, 0.03f, rgb(40, 60, 160)); break;
    case 2: mb.cylinder(r + v3(0, 0.02f, 0), 0.09f, 0.115f, 0.27f, 7, rgb(248, 244, 232)); mb.cylinder(r + v3(0, 0.29f, 0), 0.125f, 0.11f, 0.05f, 7, rgb(120, 74, 44)); mb.cylinder(l + v3(0, 0.03f, 0), 0.19f, 0.17f, 0.09f, 8, rgb(246, 128, 180)); mb.cylinder(l + v3(0, 0.122f, 0), 0.07f, 0.07f, 0.004f, 6, rgb(110, 60, 70)); break;
    case 3: for (const V3 &q : {r, l}) { bx(q, 0.15f, 0.06f, 0.12f, rgb(250, 206, 60)); bx(q + v3(0, 0.09f, 0), 0.05f, 0.05f, 0.09f, rgb(40, 40, 48)); } break;
    case 4: bx(r + v3(0, -0.24f, 0), 0.15f, 0.20f, 0.34f, rgb(238, 70, 50)); bx(r + v3(0, -0.22f, 0), 0.155f, 0.05f, 0.345f, rgb(250, 248, 240)); break;
    case 5: bx(r + v3(0, 0.10f, 0), 0.09f, 0.19f, 0.09f, rgb(214, 218, 224)); bx(r + v3(0, 0.33f, 0), 0.085f, 0.06f, 0.085f, rgb(236, 196, 128)); break;
    case 6: bx(r + v3(0, 0.10f, 0), 0.035f, 0.15f, 0.035f, rgb(30, 26, 34)); break;
    }
    s_inkOn = false;
}
static int kindOf(const Ped &p) { return p.medic ? (int)cast::MEDIC : p.cop ? (p.unit == 2 ? cast::FIB : p.unit == 3 ? cast::ARMY : p.swat ? cast::SWAT : cast::COP) : p.gang >= 0 ? cast::GANG : cast::CIV; }
static void person(Ped &p, bool detail, float ink) {
    using namespace cast;
    const Who &w = who((uint32_t)p.look, kindOf(p), p.gang); Act a; uint32_t L = hash32(p.look), K = hash32(p.look ^ 0x9e3779b9u);
    a.x = p.x; a.y = p.y; a.z = p.z; a.h = p.hs < 1e8f ? p.hs : p.h; a.scale = PLAYER_SCALE * p.big; a.dt = s_dt; a.t = s_clock + (L & 1023) * 0.013f; a.seed = (uint32_t)p.look;
    bool down = p.state == PED_DOWN || p.state == PED_DEAD, idle = p.state == PED_IDLE, cower = p.state == PED_FLEE && p.cowerT > 0 && !down, up = p.state == PED_HANDSUP && !down;
    if (!down) a.speed = p.speed;
    if (p.outT > 0 && !down) {   // people are drawn larger than cars: they unfold as they come out (main.cpp does the same for you)
        const float t = 0.60f - p.outT * 1.30f, in = 1 - smooth(clampf((t - 0.02f) / 0.34f, 0, 1)); a.full = p.outS > 0 ? C_CAROUT : C_CAROUTR; a.fullT = std::max(0.f, t); a.scale *= 1 - 0.55f * in; a.x -= cosf(p.h) * p.outS * 0.45f * in; a.z += sinf(p.h) * p.outS * 0.45f * in; a.speed = 0;
    } else if (p.inT > 0 && !down) {
        const float t = p.inT, in = smooth(clampf((t - 0.27f) / 0.33f, 0, 1)); a.full = p.outS > 0 ? C_CARIN : C_CARINR; a.fullT = t; a.scale *= 1 - 0.55f * in; a.x -= cosf(p.h) * p.outS * 0.45f * in; a.z += sinf(p.h) * p.outS * 0.45f * in; a.speed = 0;
    } else if (p.state == PED_SCENE && p.stunT <= 0 && p.bargeT <= 0) {
        if (p.full >= 0 && p.speed < 0.3f) { a.full = p.full; a.fullT = p.clipT; } if (p.upc >= 0) { a.up = p.upc; a.upT = p.clipT; a.phone = p.upc == C_PHONE || p.upc == C_TEXT; }
        if (p.hitT > 0) { a.hit = p.fall == 1 ? C_HITB : C_HITF; a.hitT = 0.5f - p.hitT; a.hitW = clampf(p.hitT / 0.15f, 0, 1); } a.panic = p.hands == 9;
    } else if (p.state == PED_HELD) {
        if (p.sleepy) { a.full = C_LIMP; a.fullT = p.heldT; a.speed = 0; } else if (p.heldT < 0.34f) { a.full = C_GRABBED; a.fullT = p.heldT; a.speed = 0; } else if (p.speed < 0.3f) { a.full = C_HELD; a.fullT = p.heldT; a.speed = 0; } else { a.up = C_HELD; a.upT = p.heldT; a.back = p.back; }
    } else if (p.bargeT > 0 && !down) { a.full = C_STAGGER; a.fullT = 0.62f - p.bargeT; a.speed = 0;
    } else if (down && p.sleepy && !p.fell) { a.full = C_LIMP; a.fullT = 9; if (p.stateT < 1.6f) { a.full = C_GETUPB; a.fullT = 1.6f - p.stateT; }
    } else if (down) {
        a.full = FALL[p.fall]; a.fullT = p.downT * FALLRATE; a.snap = p.snap; p.snap = false; float g = len(onBack(p) ? C_GETUPB : C_GETUPF) / 1.5f;
        if (p.state == PED_DOWN && p.stateT < g) { a.full = onBack(p) ? C_GETUPB : C_GETUPF; a.fullT = (g - p.stateT) * 1.5f; }
        if (p.air > 0 && p.thud && p.turns) a.tumble = (onBack(p) ? -1 : 1) * p.turns * 2 * PI * clampf(p.air / p.airT, 0, 1);   // end over end, and the right way up again by the time they land
        a.hit = -1;
    } else if (cower) { a.full = C_COWER; a.fullT = a.t; }
    else if (up) { a.full = C_HANDSUP; a.fullT = a.t; }
    else {
        const bool batman = p.foe == 1 && (p.alert || p.stunT > 0), shield = p.foe == 2 && (p.state == PED_COP_CHASE || p.state == PED_GANG);
        bool armed = !batman && !shield && p.foe != 3 && ((p.cop && p.state == PED_COP_CHASE && police::stars() >= 2) || (p.gang >= 0 && p.alert && p.state == PED_GANG && p.weapon != weapons::W_FISTS) || (p.state == PED_FIGHT && p.armed));
        if (p.foe == 3 && p.punchT < 0.55f) { a.full = C_HURL; a.fullT = p.punchT; }
        if (batman) { if (p.punchT < 0.60f) { a.full = C_BATSW; a.fullT = p.punchT; } else if (p.stunT <= 0) { if (p.speed < 0.4f) { a.full = C_BATHOLD; a.fullT = a.t; } else { a.up = C_BATHOLD; a.upT = a.t; } } }
        if (shield) { a.gun = 1; if (p.punchT < 0.80f) { a.full = C_BASH; a.fullT = p.punchT; } else if (p.speed < 0.3f) { a.full = C_SHIELD; a.fullT = a.t; } else { a.up = C_SHIELD; a.upT = a.t; } }
        bool fists = !p.foe && (p.windT > 0 || (p.state == PED_FIGHT && !p.armed) || (p.gang >= 0 && p.alert && p.state == PED_GANG && p.weapon == weapons::W_FISTS));
        if (batman || shield || p.foe == 3) {} else if (armed) {
            a.gun = p.cop ? (p.unit == 3 || p.swat || p.unit == 2 ? 2 : 1) : p.weapon == weapons::W_SMG || p.weapon == weapons::W_SHOTGUN ? 2 : 1;
            if (p.duck > 0.35f) { a.full = C_DUCK; a.fullT = a.t; } else if (p.speed < 0.3f) { a.full = C_PISTOL; a.fullT = a.t; } else { a.up = C_PISTOL; a.upT = a.t; a.upW = p.speed > 4.5f ? 0.55f : 1; }
        } else if (fists) {
            if (p.stunT > 0) {} else if (p.punchT < 0.36f) { a.full = p.punchN & 1 ? C_PUNCHR : C_PUNCHL; a.fullT = p.punchT; } else if (p.speed < 0.4f) { a.full = p.daze >= 2 ? C_WOOZY : C_GUARD; a.fullT = a.t; }
        } else if (p.state == PED_CALL || (idle && p.act == ACT_PHONE)) { a.phone = true; a.up = C_PHONE; a.upT = a.t; }
        else if (idle && p.act == ACT_GAWK) { const int k = L % 4; if (k == 0) a.up = C_LAUGH; else if (k == 1) { a.up = C_LISTEN; } else { a.full = C_IDLEPHOTO; a.fullT = a.t; } a.upT = a.t; }   // something's going on
        else if (idle && p.act == ACT_CHAT) {   // somebody holds the floor, the rest nod along
            int turn = (int)(s_clock / 3.4f + (p.gx + p.gz) * 0.37f); bool mine = ((uint32_t)turn + (L & 3)) % 3 == 0; uint32_t r = hash32((uint32_t)turn * 31u + L); a.up = mine ? (r & 1 ? C_TALKA : C_TALKB) : r % 5 == 0 ? C_LAUGH : r % 3 ? C_LISTEN : -1; a.upT = a.t;
        } else if (!p.cop && p.gang < 0 && p.state != PED_FLEE && !w.handR && (K >> 9) % 6 == 0 && p.speed < 2.6f) { a.phone = true; a.up = (K >> 13) & 1 ? C_TEXT : C_PHONE; a.upT = a.t; if (p.dog) a.mask = M_ARMR; }   // one in six is on it
        a.panic = p.fireT > 0 || (p.state == PED_FLEE && p.ev != 1 && !p.cop && p.gang < 0 && (K >> 15) % 5 < 2);
        float rainy = weather::rain();   // about two in three had the sense to bring an umbrella; the rest hunch and hurry
        if (rainy > 0.25f && !p.cop && p.gang < 0 && p.state != PED_FLEE && p.state != PED_FIGHT && p.speed < 3.5f && a.up < 0 && !w.bagR) { if (((L >> 7) % 100) < 66) { a.brolly = true; a.up = C_BROLLY; a.mask = M_ARMR; a.upT = a.t; } else a.hunch = 0.30f; }
        if (p.dog && a.up < 0 && !w.handL) { a.up = C_HOLD; a.mask = M_ARMR; a.upT = a.t; }
        if (p.hitT > 0) { a.hit = p.fall == 1 ? C_HITB : C_HITF; a.hitT = 0.5f - p.hitT; a.hitW = clampf(p.hitT / 0.15f, 0, 1); }
        // the crowd notices you
        float dx = P.x - p.x, dz = P.z - p.z, d2 = dx * dx + dz * dz; if (d2 < 100 && d2 > 0.5f && p.act != ACT_CHAT && p.state != PED_FLEE && !a.phone) { float rel = wrapAngle(atan2f(dx, dz) - p.h); if (fabsf(rel) < 1.9f) a.look = clampf(rel, -1.05f, 1.05f) * clampf((10 - sqrtf(d2)) / 4, 0, 1); }
        if (idle && p.speed < 0.3f && (w.flags & 2)) { a.full = C_JOG; a.fullT = a.t * 0.8f; }   // joggers don't stop at lights
    }
    if (!down && p.takeT < len(p.take) && p.stunT > 0 && p.outT <= 0 && p.inT <= 0) { a.full = p.take; a.fullT = p.takeT; a.speed = 0; a.up = a.hit = -1; a.phone = a.brolly = false; a.look = a.hunch = 0; a.snap = p.snap; p.snap = false; if (a.snap) p.headTurn = 0; }   // the whole of them takes it
    if (p.hitT > 0.452f) a.hot = true; if (p.hitT > 0.40f) { if (heldStill()) { const float j = (hitFrame() & 1) ? 0.07f : -0.07f; a.x += cosf(p.h) * j; a.z -= sinf(p.h) * j; } }   // the flash, and a shiver while the world's holding its breath
    p.headTurn += (a.look - p.headTurn) * clampf(s_dt * 7, 0, 1); a.look = p.headTurn;
    { const bool cart = p.state == PED_SCENE && p.lift > 0; const float in = p.outT > 0 && !down ? 1 - smooth(clampf((0.60f - p.outT * 1.30f - 0.02f) / 0.34f, 0, 1)) : p.inT > 0 && !down ? smooth(clampf((p.inT - 0.27f) / 0.33f, 0, 1)) : 0; if (in > 0.9f || cart) on(umbra::Ground()); else { const umbra::Ground g = umbra::under(a.x, a.z, 1 - in); on(g); const float off = clampf(1 - (p.y - g.y) * 0.8f, 0, 1); if (down && p.downT > 0.3f) { const float d = onBack(p) ? -0.8f : 0.8f; umbra::touch(g, a.x + sinf(a.h) * d, a.z + cosf(a.h) * d, a.h, 0.95f, 1.7f, 100 * off); } else umbra::touch(g, a.x, a.z, a.h, 0.92f, 0.80f, 112 * off * (1 - in)); } }   // getting into a car, it goes in with them
    add(w, a, &p.memo, detail, ink); if (p.koed && p.state == PED_DOWN && !p.sleepy && p.stateT > 0.7f && p.downT > 0.45f && detail) wham::dizzy(cast::head(), s_clock + (L & 63), clampf((p.downT - 0.45f) * 4, 0, 1)); if (p.hands) props(p, ink); if (p.foe && !(p.foe != 2 && down)) kit(p, a.full, ink); on(umbra::Ground());
}
void drawFixture(float x, float z, float h, uint32_t look, float lie, bool handsUp, int kind, int act, float y) {   // somebody who belongs to a place, not to the crowd
    using namespace cast; const Who &w = who(look, kind); Act a; a.x = x; a.z = z; a.y = y < -900 ? world::height(x, z) : y; a.h = h; a.scale = PLAYER_SCALE; a.t = s_clock + (hash32(look) & 1023) * 0.013f; a.seed = look;
    if (lie > 0) { a.full = hash32(look) & 1 ? C_FALLB : C_DEATH; a.fullT = 9; } else if (handsUp) { a.full = C_HANDSUP; a.fullT = a.t; } else if (act >= 0) { a.full = act; a.fullT = a.t; if (act == C_PHONE || act == C_TALKA || act == C_TALKB || act == C_LISTEN || act == C_TEXT) { a.full = -1; a.up = act; a.upT = a.t; a.phone = act == C_PHONE || act == C_TEXT; } }
    if (y < -900) { const umbra::Ground g = umbra::under(x, z); on(g); umbra::touch(g, x, z, h, 0.92f, lie > 0 ? 1.6f : 0.80f, 108); } else on(umbra::Ground()); begin(); add(w, a, 0, true, inkWidth(x, a.y, z)); flush(); on(umbra::Ground());
}
bool nearestCop(float x, float z, float r, float &cx, float &cz) {
    float best = r * r; bool found = false;
    for (auto &p : list) {
        if (!p.cop || p.state == PED_DEAD || p.state == PED_DOWN) continue;
        float dx = p.x - x, dz = p.z - z, d = dx * dx + dz * dz;
        if (d < best) { best = d; cx = p.x; cz = p.z; found = true; }
    }
    return found;
}
void hose(float x, float z, float h, float range) {
    float fx = sinf(h), fz = cosf(h);
    for (auto &p : list) {
        if (p.state == PED_DOWN || p.state == PED_DEAD) continue;
        float dx = p.x - x, dz = p.z - z, along = dx * fx + dz * fz, side = fabsf(dx * fz - dz * fx);
        if (along < 0 || along > range || side > 1.0f + along * 0.06f) continue;
        knock(p, fx * 7, fz * 7, 2.5f, false);
        if (!p.cop) { p.fleeX = x; p.fleeZ = z; }
    }
}
int debugLineup = 0; float debugLineupH = 0;   // test harness: 1 everybody, 2 the uniforms, 3 what they get up to, 4+ one kind in all their clothes
static void lineup(float ink) {
    static Ped q[48]; static int was = -1; bool fresh = was != debugLineup; was = debugLineup; int n = debugLineup == 1 ? std::min(48, cast::recipes()) : debugLineup == 3 ? 24 : 24, cols = debugLineup == 1 ? 10 : 8;
    for (int i = 0; i < n; i++) {
        float x = P.x + (i % cols - (cols - 1) / 2.f) * 2.7f, z = P.z - 3.4f - (i / cols) * 4.0f;
        if (debugLineup >= 100) {   // one of the working clips per person, medics and cops
            using namespace cast; const int k = C_KNEEL + i + (debugLineup - 100); if (k >= NCLIP) break; const bool over = k == C_WRITE || k == C_SIP || k == C_CUFFED || k == C_PUSH || k == C_BALANCE || k == C_SALUTE; Act a; a.x = x; a.z = z; a.y = world::height(x, z); a.h = debugLineupH; a.dt = s_dt; a.t = s_clock; a.speed = k == C_CUFFED || k == C_PUSH || k == C_BALANCE ? 1.4f : 0;
            const float T = fmodf(s_clock, len(k) + 0.4f); if (over) { a.up = k; a.upT = T; } else { a.full = k; a.fullT = T; } add(who((uint32_t)i * 7919u + 3u, i & 1 ? COP : MEDIC), a, &q[i].memo, true, ink); continue;
        }
        if (debugLineup == 3 || debugLineup == 2) {
            Ped &p = q[i]; if (fresh) { p = Ped(); p.look = i * 7919 + 5; } p.x = x; p.z = z; p.y = world::height(x, z); p.h = debugLineupH; p.hs = p.h; p.stateT = 9;
            if (debugLineup == 2) { p.cop = i < 16; p.swat = i >= 4 && i < 8; p.unit = i >= 8 && i < 12 ? 2 : i >= 12 && i < 16 ? 3 : p.swat ? 1 : 0; if (i >= 16) p.gang = (i - 16) % 6; p.state = i % 4 == 1 ? PED_COP_CHASE : PED_IDLE; p.speed = i % 4 == 2 ? 1.6f : i % 4 == 3 ? 5.5f : 0; if (p.speed > 0) p.state = p.cop ? PED_COP_RETURN : PED_GANG; }
            else { static const int ST[24] = {PED_WALK, PED_WALK, PED_WALK, PED_WALK, PED_WALK, PED_WALK, PED_WALK, PED_WALK, PED_FLEE, PED_FLEE, PED_FLEE, PED_FLEE, PED_HANDSUP, PED_DOWN, PED_DEAD, PED_CALL, PED_IDLE, PED_IDLE, PED_IDLE, PED_IDLE, PED_FIGHT, PED_FIGHT, PED_IDLE, PED_IDLE}; p.state = ST[i]; p.speed = i < 8 ? 1.7f : i < 11 ? 5.6f : 0; p.cowerT = i == 11 ? 1 : 0; p.act = i >= 16 && i < 20 ? ACT_CHAT : i == 22 ? ACT_PHONE : 0; p.downT = 4; p.fall = i == 14 ? 2 : 0; p.armed = i == 20; p.punchT = fmodf(s_clock, 0.8f); }
            person(p, true, ink); if (debugLineup == 3 && i < 8) { p.dog = true; p.dogX = x; p.dogZ = P.z + 0.6f; p.dogH = i < 4 ? 0.9f : -0.5f; p.look = i * 7919 + 5; p.dogPh = s_clock * 9; p.dogSp = i < 4 ? 2.5f : 0; p.look = (p.look & ~0u); s_inkOn = true; drawDog(p, cast::hand(true)); s_inkOn = false; } continue;
        }
        cast::Act a; const cast::Who &w = cast::sample(debugLineup == 1 ? i : debugLineup - 4, (uint32_t)(debugLineup == 1 ? i * 13 + 1 : i * 7919 + 3)); a.x = x; a.z = z; a.y = world::height(x, z); a.h = debugLineupH; a.dt = s_dt; a.t = s_clock + i * 0.37f; a.speed = (i + i / cols) % 2 ? 1.7f : 0; cast::add(w, a, &q[i].memo, true, ink);
    }
}
static bool built = false;
// Everybody else who's out on two wheels. Most of them have a helmet
static void riders() {
    for (auto &c : cars) {
        const bool wet = isBoat(c.type); if (!(wet || isBike(c.type)) || !c.hasDriver || c.driven || c.wrecked || c.ai == AI_CREW) continue; const float dx = c.x - P.x, dz = c.z - P.z, d2 = dx * dx + dz * dz; if (d2 > 110 * 110 || !cull::sphere(c.x, c.y + 1.5f, c.z, wet ? 5.f : 3.2f)) continue;
        const M4 F = saddle::frame(c); const float ink = d2 < 60 * 60 ? inkWidth(c.x, c.y, c.z) : 0; cast::on(umbra::under(c.x, c.z));
        for (int n = 0; n < (c.type == CAR_SPEEDER ? 2 : c.type != CAR_NOBRAKES && c.id % 5 == 2 ? 2 : 1); n++) {
            uint32_t L = hash32(c.id * 977u + n * 31u); const cast::Who *w = &cast::who(L); for (int t = 0; t < 5 && (w->stick || w->bagR || w->tall > 1.08f); t++) { L = hash32(L); w = &cast::who(L); }
            const float S = PLAYER_SCALE * saddle::SMALL * w->tall; saddle::Want s = saddle::seat(c, n, s_clock + n); cast::Pose ps; saddle::pose(ps, w->body, s, carScale(c.type) / S);
            cast::Act a; a.x = c.x; a.y = c.y; a.z = c.z; a.h = c.h; a.scale = PLAYER_SCALE * saddle::SMALL; a.t = s_clock; a.pose = &ps; a.frame = &F; cast::add(*w, a, 0, d2 < 40 * 40, ink);
            const uint32_t k = L >> 9; if (wet || k % 8 == 7 || (c.type == CAR_NOBRAKES && k % 3)) continue;   // and a lid on it
            static const RGB LID[6] = {rgb(240, 240, 244), rgb(214, 46, 44), rgb(44, 44, 54), rgb(250, 190, 40), rgb(48, 120, 220), rgb(120, 210, 90)}; const RGB col = c.type == CAR_MIDLIFE ? rgb(40, 38, 46) : LID[k / 8 % 6]; const V3 j = cast::head(), up = norm(v3(F.m[4], F.m[5], F.m[6])), f0 = norm(v3(F.m[8], F.m[9], F.m[10])); const float q = s.look + s.twist * 0.6f; const V3 r0 = cross(up, f0), f = f0 * cosf(q) + r0 * sinf(q), r = cross(up, f), o = j + up * (0.198f * S) + f * (0.002f * S);
            const bool open = c.type == CAR_MIDLIFE || c.type == CAR_NOBRAKES; for (int pass = ink > 0 ? 0 : 1; pass < 2; pass++) { const float e = pass ? 0 : 0.055f; static const float Y[4] = {-0.120f, 0.045f, 0.185f, 0.245f}, R[4] = {0.152f, 0.186f, 0.146f, 0.055f}; V3 p[4][8]; VtxVec &out = pass ? mb.v : s_ink; for (int y = 0; y < 4; y++) for (int i = 0; i < 8; i++) { const float t = (i + 0.5f) * PI / 4, R_ = R[y] * S + e, yy = (open && !y ? 0.01f : Y[y]) * S + (y == 3 ? e : y == 0 ? -e : 0); p[y][i] = o + up * yy + f * (cosf(t) * R_ * 1.12f) + r * (sinf(t) * R_); }
                auto put = [&](V3 a_, V3 b_, V3 c_, RGB k_) { for (const V3 &v : {a_, b_, c_}) out.push_back({v.x, v.y, v.z, 0, 0, k_.r, k_.g, k_.b, 255}); }; for (int y = 0; y < 3; y++) for (int i = 0; i < 8; i++) { const int m = (i + 1) & 7; const bool visor = pass && !open && y == 0 && (i == 7 || i == 0 || i == 6 || i == 1); const float l = 0.72f + 0.16f * y + 0.10f * ((i + 7) % 8 < 4); const RGB k_ = !pass ? rgb(14, 8, 24) : visor ? rgb(30, 36, 56) : shade(col, std::min(1.08f, l)); put(p[y][i], p[y][m], p[y + 1][m], k_); put(p[y][i], p[y + 1][m], p[y + 1][i], k_); } for (int i = 1; i < 7; i++) put(p[3][0], p[3][i], p[3][i + 1], pass ? shade(col, 1.10f) : rgb(14, 8, 24)); }
        }
    }
}
void build() {   // before the city's drawn, so the second core can be bending limbs while the first draws streets
    built = true; mb.clear(); s_ink.clear(); cast::begin();
    if (debugLineup) lineup(inkWidth(P.x, P.y, P.z - 6));
    { PROF_SCOPE(P_PEDBUILD);
    const float bd = 130.f - 22.f * g_quality, zoom = clampf(1 - (cameraHeight() - P.y - 60) / 14, 0.22f, 1), inkD = 66.f - 16.f * g_quality, detD = (46.f - 11.f * g_quality) * zoom;   // pulled right out (landmarks), nobody has a face
    for (auto &p : list) {
        float dx = p.x - P.x, dz = p.z - P.z, d2 = dx * dx + dz * dz; if (d2 > bd * bd) continue;
        if (!cull::sphere(p.x, p.y + 0.9f, p.z, 2.6f)) { p.memo.has = false; continue; }   // off screen: skip the whole body build
        if (p.hs > 1e8f || p.state == PED_DOWN || p.state == PED_DEAD) p.hs = p.h; else { float dh = wrapAngle(p.h - p.hs); p.hs = wrapAngle(p.hs + clampf(dh, -0.2f, 0.2f)); }
        person(p, d2 < detD * detD, d2 < inkD * inkD ? inkWidth(p.x, p.y, p.z) : 0); V3 hd = cast::hand(true);
        if (p.state == PED_CALL) {   // a witness on the phone: a red phone bobbing over their head - get to them first
            float bob = 3.9f + 0.15f * sinf(s_clock * 8), k = 0.9f + 0.25f * (1 - clampf(p.callT / 4.5f, 0, 1));
            mb.obox({p.x, p.y + bob, p.z}, 0.22f * k, 0.36f * k, 0.08f, s_clock * 2, rgb(230, 40, 50));
            mb.obox({p.x, p.y + bob + 0.12f * k, p.z}, 0.15f * k, 0.12f * k, 0.1f, s_clock * 2, rgb(255, 235, 235));
        }
        if (p.hearT > 0.25f && p.hearT < 2.05f) {   // heard that: a little !
            const float k = std::min(1.f, (2.05f - p.hearT) * 8), y = p.y + 3.6f + 0.5f * k; mb.obox({p.x, y + 0.34f, p.z}, 0.11f * k, 0.30f * k, 0.11f, 0, rgb(120, 214, 255)); mb.obox({p.x, y - 0.12f, p.z}, 0.11f * k, 0.09f * k, 0.11f, 0, rgb(120, 214, 255));
        }
        if (p.dog && d2 < 110 * 110) { s_inkOn = d2 < inkD * inkD; drawDog(p, p.state == PED_DOWN || p.state == PED_DEAD ? v3(p.x, p.y + 0.3f, p.z) : hd); s_inkOn = false; }
    }
    }
    { PROF_SCOPE(P_PEDBUILD); riders(); }
    cast::kick();
}
void draw() {
    PROF_SCOPE(P_PEDDRAW);
    if (!built) build(); built = false;
#ifndef __vita__
    if (getenv("SF_PEDSTAT")) { static int fr = 0; if (++fr % 100 == 0) { int ch = 0, dg = 0, ph = 0; for (auto &p : list) { float dx = p.x - P.x, dz = p.z - P.z; if (dx * dx + dz * dz < 45 * 45) { ch += p.act == ACT_CHAT; dg += p.dog; ph += p.act == ACT_PHONE; } }
        printf("PEDSTAT peds %d verts %d idx %d ink verts %d idx %d dogs %d near: chat %d dog %d phone %d\n", (int)list.size(), cast::statV, cast::statI, cast::statInkV, cast::statInkI, (int)mb.v.size(), ch, dg, ph); } }
#endif
    if (!s_ink.empty()) { glDepthMask(GL_FALSE); drawArrays(s_ink.data(), (int)s_ink.size()); glDepthMask(GL_TRUE); }
    cast::flush();
    if (!mb.v.empty()) drawArrays(mb.v.data(), (int)mb.v.size());
}
void drawShadows() { cast::shadows(); }   // everybody's own outline, laid on the ground (shade.cpp)
}
