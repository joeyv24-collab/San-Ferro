#include <initializer_list>
// Pedestrians and cops on foot. Procedural low-poly people (CTW-scale), built
// into one dynamic vertex batch per frame.
#include "game.h"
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
enum { ACT_NONE, ACT_CHAT, ACT_PHONE };
static float s_clock = 0;
Ped &spawnGang(float x, float z, int gang, int weapon) {
    Ped p; p.x = x; p.z = z; p.y = world::height(x, z); p.h = rnd() * 2 * PI; p.state = PED_GANG;
    p.look = rand(); p.gang = gang; p.postX = x; p.postZ = z; p.hp = 60; p.lastHp = 60; p.weapon = (uint8_t)weapon; p.shootT = 0.5f + rnd();
    list.push_back(p); return list.back();
}
static void addPed(float x, float z, int state) {
    Ped p; p.x = x; p.z = z; p.y = world::height(x, z); p.h = rnd() * 2 * PI; p.state = state;
    p.look = rand(); p.dir = rand() & 3;
    { uint32_t k = hash32((uint32_t)p.look * 7u + 3u); p.tough = k % 5 == 0; p.armed = p.tough && (k >> 8) % 4 == 0; }   // 1 in 5 won't take it lying down; 1 in 20 carries
    if (state == PED_WALK && hash32(p.look) % 11 == 0) { p.dog = true; p.dogX = x - sinf(p.h) * 1.5f; p.dogZ = z - cosf(p.h) * 1.5f; p.dogH = p.h; }
    list.push_back(p);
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
    int want = 26 - 5 * g_quality;
    int d = world::districtAt(P.x, P.z);
    if (d == 9 || d == 10 || d == 6 || d == 12) want = 36 - 6 * g_quality; // busy: Financial, Lantern, Mission, Pier Row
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
        c.crewOut++;
    }
}
void scare(float x, float z, float r) {
    for (auto &p : list) {
        if (p.cop || p.state == PED_DOWN || p.state == PED_DEAD) continue;
        if (p.gang >= 0) { if ((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < r * r) p.alert = true; continue; }   // gangsters don't run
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
static void knock(Ped &p, float vx, float vz, float up, bool dead) {
    if (dead && p.state != PED_DEAD) { act::onKill(p.x, p.z); if (p.gang >= 0) gangs::onKill(p); }
    p.state = dead ? PED_DEAD : PED_DOWN; p.vx = vx; p.vz = vz; p.vy = up; p.stateT = dead ? 25 : 3.5f;
    p.y += 0.1f;
}
void flung(float x, float z, float vx, float vz) {   // the driver who was just hauled out lands on the road
    if (list.empty()) return;
    Ped &p = list.back(); p.x = x; p.z = z; p.y = world::height(x, z) + 0.3f;
    if (!p.cop && p.state == PED_FLEE) knock(p, vx, vz, 2.5f, false), p.stateT = 1.6f;
}
int punch(float x, float z, float h) {
    float fx = sinf(h), fz = cosf(h); int best = -1; float bd = 9;
    for (size_t i = 0; i < list.size(); i++) {
        Ped &p = list[i];
        if (p.state == PED_DOWN || p.state == PED_DEAD) continue;
        float dx = p.x - x, dz = p.z - z, d2 = dx * dx + dz * dz;
        if (d2 > 3.2f * 3.2f) continue;
        float d = sqrtf(d2); if ((dx * fx + dz * fz) / (d + 1e-4f) < 0.35f) continue;
        if (d2 < bd) { bd = d2; best = (int)i; }
    }
    if (best >= 0) {
        Ped &p = list[best];
        knock(p, fx * 5, fz * 5, 3.5f, false);
        if (p.cop) police::crime(2, 0.6f, x, z, false);
        else if (p.ev != 1) police::crime(1, 0.25f, x, z, true);   // flooring a thief is a public service
        scare(x, z, 18);
    }
    return best;
}
// GTA 6-style witnesses: whoever saw it pulls out a phone. Knock them down, scare them off or rob them before they finish and it never gets called in
bool reportCrime(float x, float z, float stars, float add) {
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
    for (auto &p : list) if (p.state == PED_FIGHT && (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < 2.2f * 2.2f) {
        float dx = p.x - x, dz = p.z - z, l = sqrtf(dx * dx + dz * dz) + 1e-3f;
        knock(p, dx / l * 4, dz / l * 4, 3, false); p.tough = false; p.armed = false; return true;
    }
    return false;
}
void clearCops() {
    list.erase(std::remove_if(list.begin(), list.end(), [](const Ped &p) { return p.cop && p.state != PED_DEAD; }), list.end());
    for (auto &c : cars) c.crewOut = 0;
}
static void move(Ped &p, float mx, float mz, float dt, bool collide, float turn = 6) {
    p.x += mx * dt; p.z += mz * dt;
    if (collide) {
        float px, pz;
        if (world::collide(p.x, p.z, 0.5f, 0.6f, p.y, px, pz)) { p.x += px; p.z += pz; }
    }
    if (collide && (p.cop || p.gang >= 0 || p.state == PED_FIGHT)) {   // people in a fight go round cars, not over them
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
        if (c.driven || c.type == CAR_TRAM || isBoat(c.type) || c.vx * c.vx + c.vz * c.vz > 2 || (c.burnT > 0 && !c.wrecked)) continue;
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
    float dx = (px - p.x) / dp, dz = (pz - p.z) / dp, side = (hash32(p.look * 13 + 1) & 1) ? 1.f : -1.f;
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
    int aimed = s_aimed; s_aimed = -1;
    for (size_t pi = 0; pi < list.size(); pi++) {
        Ped &p = list[pi];
        p.stateT -= dt;
        float dxp = px - p.x, dzp = pz - p.z, dp = sqrtf(dxp * dxp + dzp * dzp) + 1e-4f;
        // a gun on them (GTA 6): civilians freeze with their hands up, then hand over what they've got; a tough one with a piece draws on you
        if ((int)pi == aimed && !p.cop && p.gang < 0 && dp < 14 && !playerInCar && p.state != PED_DOWN && p.state != PED_DEAD && p.state != PED_FIGHT) {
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
        if (p.hp < p.lastHp - 0.01f) { p.hitT = 0.5f; p.cowerT = 0; }    // took a bullet: flinch + stagger
        p.lastHp = p.hp; p.hitT = std::max(0.f, p.hitT - dt);
        float stagger = clampf(1 - p.hitT * 1.6f, 0.2f, 1);
        if (p.duck > 0 && p.tac != T_DUCK) p.duck = std::max(0.f, p.duck - 6 * dt);
        if (p.tac && ((p.state != PED_COP_CHASE && p.state != PED_GANG && p.state != PED_FIGHT) || dp <= 3.f || dp >= (p.cop ? 27.f : 32.f) || (p.cop && (police::stars() < 2 || (playerInCar && pcarSp < 1.5f && dp < 9))))) { p.tac = T_NONE; p.tacT = 0; }   // the fight moved on: stand up
        switch (p.state) {
        case PED_WALK: {
            p.speed = (hash32(p.look) >> 24) % 9 == 0 ? 1.3f : 1.9f;   // elderly walk slower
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
            if (p.act == ACT_CHAT) {   // keep facing the middle of the group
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
            if (p.vy != 0 || p.vx != 0 || p.vz != 0) {
                p.vy -= 22 * dt; p.x += p.vx * dt; p.z += p.vz * dt; p.y += p.vy * dt;
                float g = world::height(p.x, p.z);
                if (p.y <= g) { p.y = g; p.vy = 0; p.vx *= 0.5f; p.vz *= 0.5f; if (fabsf(p.vx) + fabsf(p.vz) < 0.3f) p.vx = p.vz = 0; }
                float qx, qz; if (world::collide(p.x, p.z, 0.4f, 0.6f, p.y, qx, qz)) { p.x += qx; p.z += qz; p.vx = -p.vx * 0.3f; p.vz = -p.vz * 0.3f; }
            }
            p.lie = std::min(1.f, p.lie + dt * 5);
            if (p.state == PED_DOWN && p.stateT <= 0) {
                p.lie = 0; p.state = p.cop ? PED_COP_CHASE : PED_FLEE; p.stateT = 6; p.fleeX = px; p.fleeZ = pz;
                if (!p.cop && p.gang < 0 && p.tough && dp < 20) { p.state = PED_FIGHT; p.stateT = 9; p.shootT = 0.6f; }   // gets up swinging
            }
            break;
        }
        case PED_COP_CHASE: {
            if (police::stars() == 0) { p.state = PED_COP_RETURN; break; }
            // CTW ladder on foot: 1 star - nightstick and cuffs; 2+ - they shoot; NOOSE/FIB/army bring SMGs (army: shotguns too)
            int st = police::stars();
            p.speed = p.unit == 3 ? 5.6f : 6.3f;
            float stop = playerInCar ? 3.2f : 1.9f;
            p.shootT -= dt;
            bool armed = st >= 2 && dp < 26 && weapons::clearShot(p.x, p.z, px, pz, p.y + 2.f);
            // surround, don't conga-line: each officer takes their own side of you
            float slot = ((hash32(p.look * 13 + 1) & 1023) / 1023.f) * 2 * PI;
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
            if (st == 1 && !playerInCar && dp < 1.8f && p.shootT <= 0 && P.downT <= 0) {   // CTW: one star is the nightstick
                hurtPlayer(7, p.x, p.z, 1.2f); p.shootT = 1.1f + rnd() * 0.4f; p.hitT = 0.12f;
            }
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
            if (p.hitT > 0.45f) { p.alert = true; gangs::provoke(p.gang); }   // shot or punched
            bool hostile = p.alert || gangs::hostile(p.gang, p.x, p.z);
            if (hostile && dp < 32 && P.health > 0) {
                p.alert = true;
                bool clear = weapons::clearShot(p.x, p.z, px, pz, p.y + 2.f);
                float want = atan2f(dxp, dzp);
                p.h = wrapAngle(p.h + wrapAngle(want - p.h) * clampf(8 * dt, 0, 1));
                // close the distance if they can't see you, otherwise hold and shoot
                float keep = p.weapon == weapons::W_FISTS ? 1.4f : clear ? 11.f : 3.f; bool fire = true;
                if (p.weapon != weapons::W_FISTS && dp > 3) fire = gunfight(p, px, pz, dp, clear, 5.2f * stagger, dt);
                else if (dp > keep) { p.speed = 5.2f * stagger; move(p, dxp / dp * p.speed, dzp / dp * p.speed, dt, true, 9); }
                else p.speed = 0;
                p.shootT -= dt;
                if (p.shootT <= 0 && p.weapon != weapons::W_FISTS && clear && fire && dp < 26) {
                    float moving = playerInCar ? pcarSp * 0.005f : P.speed * 0.012f;
                    weapons::fire(p.weapon, p.x, p.z, p.y + 2.1f, want, weapons::BY_COP, 0, 0.07f + moving);
                    p.shootT = p.weapon == weapons::W_SMG ? 0.25f + (rnd() < 0.2f ? 1.f : 0) : p.weapon == weapons::W_SHOTGUN ? 1.3f : 0.8f + rnd() * 0.6f;
                } else if (p.shootT <= 0 && p.weapon == weapons::W_FISTS && dp < 1.6f && !playerInCar) { hurtPlayer(8, p.x, p.z, 2); p.shootT = 0.9f; }
            } else {
                // hanging out: drift back to the post, look around
                float dx = p.postX - p.x, dz = p.postZ - p.z, l = sqrtf(dx * dx + dz * dz);
                if (l > 1.5f) { p.speed = 2.2f; move(p, dx / l * p.speed, dz / l * p.speed, dt, true); }
                else { p.speed = 0; if (p.stateT <= 0) { p.h = wrapAngle(p.h + (rnd() - 0.5f) * 2); p.stateT = 2 + rnd() * 3; } }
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
                if (dp > 1.3f) { p.speed = 5.4f * stagger; move(p, dxp / dp * p.speed, dzp / dp * p.speed, dt, true, 9); } else p.speed = 0;
                if (dp < 1.6f && p.shootT <= 0 && !playerInCar) { hurtPlayer(6, p.x, p.z, 1.5f); p.shootT = 0.85f + rnd() * 0.3f; p.hitT = 0.15f; }
            }
            break;
        }
        case PED_HANDSUP: {
            p.speed = 0;
            p.h = wrapAngle(p.h + wrapAngle(atan2f(dxp, dzp) - p.h) * clampf(6 * dt, 0, 1));
            if (p.stateT <= 0) { p.state = PED_FLEE; p.stateT = 6; p.fleeX = px; p.fleeZ = pz; }
            break;
        }
        case PED_WANDER_OFF: {
            p.speed = 2.5f;
            move(p, DX[p.dir] * p.speed, DZ[p.dir] * p.speed, dt, true);
            break;
        }
        }
        p.animT += dt * (p.speed > 0.05f ? 5.4f + 1.36f * p.speed : 1.f);   // stride phase (radians)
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
                bool dead = sp > 11;
                knock(p, c.vx * 0.9f + (rnd() - 0.5f) * 3, c.vz * 0.9f + (rnd() - 0.5f) * 3, 3 + sp * 0.25f, dead);
                c.vx *= 0.93f; c.vz *= 0.93f;
                bool byPlayer = P.car >= 0 && &cars[P.car] == &c;
                if (byPlayer) {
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
    if (anyCopAdjacent && !rob::hostageHeld()) P.bustT += dt; else P.bustT = std::max(0.f, P.bustT - dt * 2);
    // remove: far away, dead for a while, or cops who got back in their car
    list.erase(std::remove_if(list.begin(), list.end(), [&](const Ped &p) {
        float dx = p.x - px, dz = p.z - pz, d2 = dx * dx + dz * dz;
        if (p.stateT < -900) return true;
        if (p.state == PED_DEAD && p.stateT <= 0 && d2 > 50 * 50) return true;
        bool keep = p.cop && (p.state == PED_COP_CHASE);
        return !keep && d2 > 150.f * 150.f;
    }), list.end());
}

// ---------------------------------------------------------------- drawing
static MeshBuilder mb;
static VtxVec s_ink;   // CTW ink outline: slightly fattened near-black copy of every part, drawn first
static bool s_inkOn = false;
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
// ---- shaped parts: a stack of soft-cornered cross-sections, bottom to top, capped. Limbs taper, heads round off, coats flare
struct Ring { float y, hx, hz, cz; };
static void ringPts(const M4 &m, const Ring &r, float e, float dy, VtxW *o, int n) {
    float a = r.hx + e, b = r.hz + e, y = r.y + dy; V3 c = m4xform(m, v3(0, y, r.cz)); const float *M = m.m;
    auto P = [&](int i, float dx, float dyy, float dz) { o[i].x = c.x + dx; o[i].y = c.y + dyy; o[i].z = c.z + dz; };
    if (n == 4) { a *= 0.94f; b *= 0.94f; float xx = M[0] * a, xy = M[1] * a, xz = M[2] * a, zx = M[8] * b, zy = M[9] * b, zz = M[10] * b; P(0, zx - xx, zy - xy, zz - xz); P(1, xx + zx, xy + zy, xz + zz); P(2, xx - zx, xy - zy, xz - zz); P(3, -xx - zx, -xy - zy, -xz - zz); return; }
    float xx = M[0] * a, xy = M[1] * a, xz = M[2] * a, zx = M[8] * b, zy = M[9] * b, zz = M[10] * b, ux = xx * 0.56f, uy = xy * 0.56f, uz = xz * 0.56f, wx = zx * 0.56f, wy = zy * 0.56f, wz = zz * 0.56f;   // counter-clockwise from above, starting front left
    P(0, zx - ux, zy - uy, zz - uz); P(1, zx + ux, zy + uy, zz + uz); P(2, xx + wx, xy + wy, xz + wz); P(3, xx - wx, xy - wy, xz - wz); P(4, ux - zx, uy - zy, uz - zz); P(5, -ux - zx, -uy - zy, -uz - zz); P(6, -xx - wx, -xy - wy, -xz - wz); P(7, wx - xx, wy - xy, wz - xz);
}
static bool s_detail = true;   // faces, belts, badges, soft corners: only close enough to read (Vita vertex budget)
static void rings(const M4 &m, const Ring *r, int k, RGB c, bool ink = true) {
    int n = s_detail ? 8 : 4; static VtxW buf[2][9]; const Bands K(c); static const uint32_t INKW = pack(rgb(14, 8, 24));   // (texture coordinates in buf stay 0)
    for (int pass = s_inkOn && ink ? 0 : 1; pass < 2; pass++) {
        float e = pass ? 0.f : 0.028f; int step = pass || !s_detail ? n : 4;   // the ink copy is always the simple shape
        VtxVec &out = pass ? mb.v : s_ink; size_t at = out.size(); out.resize(at + (k - 1) * step * 6 + (step - 2) * 3); Vtx *o = &out[at]; uint32_t q = INKW;
        VtxW *a = buf[0], *b = buf[1]; ringPts(m, r[0], e, pass ? 0 : -0.012f, a, step); a[step] = a[0];
        for (int i = 1; i < k; i++) {
            ringPts(m, r[i], e, pass ? 0 : i == k - 1 ? 0.014f : 0, b, step); b[step] = b[0];
            for (int j = 0; j < step; j++) {
                const VtxW &p0 = a[j], &p1 = a[j + 1], &q1 = b[j + 1], &q0 = b[j];
                if (pass) { float ex = p1.x - p0.x, ey = p1.y - p0.y, ez = p1.z - p0.z, fx = q0.x - p0.x, fy = q0.y - p0.y, fz = q0.z - p0.z; q = K.of({ey * fz - ez * fy, ez * fx - ex * fz, ex * fy - ey * fx}); }
                putC(o, p0, q); putC(o + 1, p1, q); putC(o + 2, q1, q); putC(o + 3, p0, q); putC(o + 4, q1, q); putC(o + 5, q0, q); o += 6;
            }
            std::swap(a, b);
        }
        if (pass) { V3 u = {a[1].x - a[0].x, a[1].y - a[0].y, a[1].z - a[0].z}, w = {a[2].x - a[1].x, a[2].y - a[1].y, a[2].z - a[1].z}; q = K.of(cross(u, w)); }
        for (int j = 1; j + 1 < step; j++) { putC(o, a[0], q); putC(o + 1, a[j], q); putC(o + 2, a[j + 1], q); o += 3; }
    }
}
// a flat patch on the front (+z) plane of a part's space at depth z: faces, badges, prints. One quad, never inked.
static void patch(const M4 &m, float x0, float y0, float x1, float y1, float z, RGB c) {
    V3 a = m4xform(m, v3(x0, y0, z)), b = m4xform(m, v3(x1, y0, z)), cc = m4xform(m, v3(x1, y1, z)), d = m4xform(m, v3(x0, y1, z));
    size_t n = mb.v.size(); mb.v.resize(n + 6); Vtx *o = &mb.v[n]; putQuad(o, a, b, cc, d, c);
}
// same, on the back (-z) plane, facing out the back
static void patchBack(const M4 &m, float x0, float y0, float x1, float y1, float z, RGB c) {
    V3 a = m4xform(m, v3(x1, y0, z)), b = m4xform(m, v3(x0, y0, z)), cc = m4xform(m, v3(x0, y1, z)), d = m4xform(m, v3(x1, y1, z));
    size_t n = mb.v.size(); mb.v.resize(n + 6); Vtx *o = &mb.v[n]; putQuad(o, a, b, cc, d, c);
}
// a part with no ink copy (small details that would blot into the outline)
static void partNI(const M4 &m, float x0, float y0, float z0, float x1, float y1, float z1, RGB c) {
    bool k = s_inkOn; s_inkOn = false; part(m, x0, y0, z0, x1, y1, z1, c); s_inkOn = k;
}
static M4 m4scale3(float x, float y, float z) { M4 r = m4id(); r.m[0] = x; r.m[5] = y; r.m[10] = z; return r; }
static bool s_hands = false;
// a chunky rod between two world points (dog leash)
static void rod(V3 a, V3 b, float w, RGB c) {
    V3 d = b - a, sd = norm(cross(d, v3(0, 1, 0))) * w, up = norm(cross(sd, d)) * w;
    mb.quadShaded(a - sd + up, a + sd + up, b + sd + up, b - sd + up, c);
    mb.quadShaded(a + sd + up, a + sd - up, b + sd - up, b + sd + up, c);
    mb.quadShaded(a - sd - up, a - sd + up, b - sd + up, b - sd - up, c);
}
static void drawDog(const Ped &p, V3 hand) {
    uint32_t L = hash32(p.look * 7u + 3u);
    RGB fur = DOGC[L % 5], dark = shade(fur, 0.55f);
    float sz = 0.9f + ((L >> 4) % 3) * 0.18f;
    float gy = world::height(p.dogX, p.dogZ);
    M4 m = m4trans(p.dogX, gy, p.dogZ) * m4roty(p.dogH) * m4scale(PLAYER_SCALE * sz);
    float sw = sinf(p.dogPh) * clampf(p.dogSp / 2.5f, 0, 1) * 0.7f;
    part(m, -0.09f, 0.17f, -0.23f, 0.09f, 0.34f, 0.2f, fur);                                // body
    if (L & 64) part(m, -0.092f, 0.25f, -0.13f, 0.092f, 0.345f, 0.08f, dark);              // saddle patch
    part(m, -0.08f, 0.27f, 0.16f, 0.08f, 0.45f, 0.32f, fur);                                // head
    part(m, -0.045f, 0.28f, 0.3f, 0.045f, 0.36f, 0.41f, dark);                              // snout
    part(m, -0.085f, 0.42f, 0.19f, -0.025f, 0.51f, 0.26f, dark); part(m, 0.025f, 0.42f, 0.19f, 0.085f, 0.51f, 0.26f, dark);  // ears
    float lx[4] = {-0.05f, 0.05f, -0.05f, 0.05f}, lz[4] = {0.13f, 0.13f, -0.16f, -0.16f}, ls[4] = {sw, -sw, -sw, sw};
    for (int i = 0; i < 4; i++) part(m * m4trans(lx[i], 0.2f, lz[i]) * m4rotx(ls[i]), -0.035f, -0.2f, -0.035f, 0.035f, 0, 0.035f, fur);
    part(m * m4trans(0, 0.3f, -0.22f) * m4rotx(-2.3f) * m4rotz(sinf(s_clock * 14 + p.dogX) * 0.5f), -0.025f, -0.2f, -0.025f, 0.025f, 0, 0.025f, fur); // wagging tail
    // leash, sagging a little in the middle
    V3 col = m4xform(m, v3(0, 0.36f, 0.19f)), mid = (hand + col) * 0.5f; mid.y -= 0.35f;
    rod(hand, mid, 0.06f, rgb(230, 40, 50)); rod(mid, col, 0.06f, rgb(230, 40, 50));
}
static const Actor *s_act = 0;   // somebody with a part to play (comic.cpp): their clothes and pose come from the script
static void person(const Ped &p, bool far) {
    uint32_t L = hash32(p.look), K = hash32(p.look ^ 0x9e3779b9u);
    RGB skin = SKIN[L % 4], shirt = SHIRT[(L >> 3) % 10], pants = PANTS[(L >> 7) % 5], hair = HAIR2[(K >> 20) % 8];
    if ((K >> 20) % 8 >= 5 && (K >> 23) % 3) hair = HAIR[(L >> 11) % 5];   // dyed hair stays rare
    float wide = (L >> 15) % 3 == 0 ? 0.86f : (L >> 15) % 3 == 1 ? 1.f : 1.22f;
    float tall = 0.9f + ((L >> 17) % 5) * 0.04f;
    int style = (K) % 8;                  // 0 short, 1 long, 2 bald, 3 bun, 4 ponytail, 5 afro, 6 mohawk, 7 bob
    int hat = (K >> 3) % 11;              // 0-5 none, 6 cap, 7 beanie, 8 sun hat, 9 fedora, 10 cap backwards
    int top = (K >> 7) % 7;               // 0-1 tee, 2 long sleeves, 3 coat, 4 hoodie, 5 suit, 6 tank top
    int acc = (K >> 10) % 13;             // 0-5 none, 6-7 backpack, 8 shoulder bag, 9 shopping bags, 10-11 phone, 12 briefcase
    bool skirt = (L >> 22) % 4 == 0, old = (L >> 24) % 9 == 0, shorts = !skirt && (K >> 14) % 6 == 0;
    if (old) { hair = rgb(200, 200, 205); if (style >= 4) style = (K >> 16) % 2 ? 2 : 0; if (hat == 6 || hat == 10) hat = 9; if (acc >= 6 && acc <= 7) acc = 0; }
    if (style == 6 && hat >= 6) hat = 0;
    if (style == 5 && hat != 7) hat = 0;
    RGB topCol = shirt, coat = COAT[(K >> 24) % 6];
    if (top == 3) topCol = coat; else if (top == 5) topCol = SUIT[(K >> 24) % 4];
    if (p.dog && acc >= 9) acc = 0;
    if (p.gang >= 0) {   // gang colours: top in the colour, bandana hat, no shopping bags
        topCol = shirt = gangs::color(p.gang); if (top == 3 || top == 5) top = 4; acc = 0;
        hat = (L >> 5) % 2 ? 6 : 10; skirt = false; old = false; if (style == 1) style = 0;
    }
    if (p.cop) {
        shirt = topCol = p.swat ? rgb(30, 32, 36) : rgb(40, 60, 120); pants = p.swat ? rgb(30, 32, 36) : rgb(30, 36, 60);
        hair = rgb(30, 24, 20); style = 0; hat = p.swat ? 12 : 11; top = 2; skirt = shorts = false; acc = 0; wide = 1.08f; tall = 1;
        if (p.unit == 2) { shirt = rgb(235, 235, 240); topCol = SUIT[0]; pants = rgb(26, 26, 32); hat = 0; top = 5; }   // FIB: dark suits
        if (p.unit == 3) { shirt = topCol = rgb(86, 98, 58); pants = rgb(70, 78, 48); hat = 12; }                         // army fatigues
    }
    if (s_act) { const Actor &A = *s_act; skin = A.skin; hair = A.hair; shirt = topCol = A.top; pants = A.pants; style = A.style; hat = A.hat; top = A.cut; acc = 0; wide = A.wide; tall = A.tall; skirt = shorts = old = false; }
    bool down = p.state == PED_DOWN || p.state == PED_DEAD;
    bool idle = p.state == PED_IDLE, cower = p.state == PED_FLEE && p.cowerT > 0 && !down;
    bool phone = !down && !cower && !p.cop && ((idle && p.act == ACT_PHONE) || p.state == PED_CALL || (acc >= 10 && acc <= 11 && p.state == PED_WALK));
    s_hands = p.state == PED_HANDSUP && !down;
    bool chat = idle && p.act == ACT_CHAT;
    float sp = down ? 0 : p.speed, ph = p.animT, run = clampf((sp - 3.f) / 2.f, 0, 1);
    float amt = clampf(sp / 1.9f, 0, 1), hit = p.hitT / 0.5f;
    bool aiming = p.duck > 0.35f ? false : (p.cop && p.speed == 0 && p.state == PED_COP_CHASE && police::stars() >= 2) || (p.gang >= 0 && p.alert && p.state == PED_GANG && p.weapon != weapons::W_FISTS) || (p.state == PED_FIGHT && p.armed);

    // ------------------------------------------------------------ pose
    float A = lerpf(0.5f * amt, 0.95f, run);                       // leg swing
    float s1 = sinf(ph), c1 = cosf(ph);
    float thL = s1 * A, thR = -s1 * A;
    float knL = std::max(0.f, -c1) * lerpf(0.5f * amt, 1.5f, run) + 0.05f, knR = std::max(0.f, c1) * lerpf(0.5f * amt, 1.5f, run) + 0.05f;
    float arL = -s1 * A * lerpf(0.8f, 1.f, run) - 0.15f * run, arR = s1 * A * lerpf(0.8f, 1.f, run) - 0.15f * run;
    float elL = lerpf(0.2f, 1.6f, run), elR = elL, sprL = 0, sprR = 0;
    float lean = 0.3f * run - 0.5f * hit, bob = fabsf(s1) * (0.02f * amt + 0.07f * run), drop = 0;
    float headTilt = 0, headTurn = 0, roll = sinf(p.hitT * 30) * 0.18f * hit;
    if (down) { thL = thR = knL = knR = 0; arL = arR = 0; elL = elR = 0.1f; sprL = -0.5f; sprR = 0.5f; lean = 0; bob = 0; }
    if (cower) {
        thL = thR = -0.55f; knL = knR = 1.1f; drop = 0.11f; lean = 0.35f; bob = 0;
        arL = arR = -2.5f; elL = elR = 1.5f; sprL = -0.35f; sprR = 0.35f; headTilt = 0.35f;
    }
    if (p.duck > 0.02f && !down && !cower) {   // down behind a car, gun up by the shoulder
        float k = p.duck; thL = lerpf(thL, -1.55f, k); thR = lerpf(thR, -0.35f, k); knL = lerpf(knL, 1.75f, k); knR = lerpf(knR, 1.75f, k); drop = 0.40f * k; lean = lerpf(lean, 0.34f, k); bob *= 1 - k;
        arR = lerpf(arR, -0.9f, k); elR = lerpf(elR, 1.7f, k); arL = lerpf(arL, -0.7f, k); elL = lerpf(elL, 1.5f, k);
    }
    if (hit > 0 && !down && !cower) { sprL -= 0.9f * hit; sprR += 0.9f * hit; elL += 0.6f * hit; elR += 0.6f * hit; }
    float tt = s_clock + (L & 1023) * 0.01f;
    if (chat) {   // takes turns talking with big hand gestures; listeners nod
        bool talk = sinf(tt * 0.7f) > 0;
        if (talk) { arR = -0.6f - 0.4f * sinf(tt * 3.1f); elR = 1.1f + 0.3f * sinf(tt * 4.3f); sprR = 0.2f;
                    if (sinf(tt * 1.3f) > 0.3f) { arL = -0.5f; elL = 1.0f; sprL = -0.2f; } headTurn = 0.15f * sinf(tt * 1.7f); }
        else { headTilt = 0.12f * std::max(0.f, sinf(tt * 5)); if ((L >> 5) & 1) { arL = -0.2f; arR = -0.2f; sprL = -0.55f; sprR = 0.55f; elL = elR = 1.9f; } }  // hands on hips
        lean = 0.03f * sinf(tt * 0.9f);
    }
    if (phone) { arR = -0.45f; elR = 1.55f; sprR = -0.15f; headTilt = 0.4f; if (!idle) arL *= 0.6f; }
    if (idle && !chat && !phone) headTurn = 0.4f * sinf(tt * 0.5f);
    if (p.dog && !down && !cower) { arL = -0.45f; elL = 0.35f; sprL = 0; }
    if (acc == 12 && !down && !cower) { arR *= 0.4f; elR = 0.1f; }        // briefcase swings less
    if (acc == 9 && !down && !cower && !phone) { arL *= 0.5f; arR *= 0.5f; elL = elR = 0.1f; sprL = -0.12f; sprR = 0.12f; }
    // rain: about two in three had the sense to bring an umbrella; the rest hunch and hurry
    bool brolly = false; float rainy = weather::rain();
    if (rainy > 0.25f && !down && !cower && !aiming && !s_hands && !phone && !p.cop && p.gang < 0 && p.state != PED_FLEE && p.speed < 3.5f && p.lie <= 0 && acc != 9 && acc != 12) {
        if (((L >> 7) % 100) < 66) { brolly = true; arR = -0.62f; elR = 1.35f; sprR = -0.10f; if (!chat) headTilt = 0; }
        else { lean += 0.14f; headTilt += 0.22f; }
    }
    if (aiming) { arR = -PI / 2; elR = 0; sprR = 0; }
    if (s_hands) { arL = arR = PI * 0.92f; elL = elR = 0; sprL = -0.15f; sprR = 0.15f; }
    // ------------------------------------------------------------ life: breathing, sway, twist, looking at you
    float twist = 0, sway = 0, breath = 0;
    if (!down && !cower && p.lie <= 0) {
        float st = s_clock * (1.6f + (L & 7) * 0.05f) + (L & 255) * 0.1f;
        breath = (idle || sp < 0.3f) ? sinf(st) * 0.012f : 0;                       // chest rises and falls
        if (idle && !chat) sway = sinf(s_clock * 0.45f + (K & 255) * 0.05f) * 0.035f;   // weight from foot to foot
        if (sp > 0.3f) { twist = s1 * (0.1f * amt + 0.06f * run); sway = s1 * 0.025f * amt; }   // shoulders counter the hips
        if (aiming) { arL = -PI / 2 + 0.05f; elL = 0.25f; sprL = 0.55f; twist = -0.12f; }    // two hands on the gun
        // head tracks the player as they pass (or the gun on them) - CTW's crowd notices you
        float dx = P.x - p.x, dz = P.z - p.z, d2 = dx * dx + dz * dz;
        if (d2 < 10 * 10 && d2 > 0.5f && !chat && p.state != PED_FLEE) {
            float rel = wrapAngle(atan2f(dx, dz) - p.h);
            if (fabsf(rel) < 1.9f) { float k = clampf((10 - sqrtf(d2)) / 4, 0, 1); headTurn = lerpf(headTurn, clampf(rel, -1.1f, 1.1f), k); }
        }
        if (run > 0.5f) headTilt -= 0.1f;   // chin up when sprinting
    }

    if (s_act) { const Actor &A = *s_act; arL = A.arL; elL = A.elL; sprL = A.sprL; arR = A.arR; elR = A.elR; sprR = A.sprR; lean = A.lean; headTurn = A.headTurn; headTilt = A.headTilt; twist = A.twist; sway = 0; breath = 0; thL = -0.04f; thR = 0.06f; knL = knR = 0.04f; bob = 0; }
    // ------------------------------------------------------------ body
    M4 base = m4trans(p.x, p.y, p.z) * m4roty(p.hs < 1e8f ? p.hs : p.h) * m4scale(PLAYER_SCALE);
    if (p.lie > 0) base = base * m4trans(0, 0.15f * p.lie, 0) * m4rotx(-PI / 2 * p.lie);
    base = base * m4trans(0, bob - drop, 0) * m4rotz(roll) * m4scale3(wide, tall, 1.f);
    base = base * m4trans(0, 0.85f, 0) * m4rotz(sway) * m4trans(0, -0.85f, 0);
    // cops are built sturdier: longer legs, broad shoulders, a thicker frame, a head one size down (proportions blocked out in Blender)
    const float lift = p.cop ? 0.07f : 0.f, du = p.cop ? 0.02f : 0.f, lw = p.cop ? 1.1f : 1.f;
    M4 base0 = base;
    base = base * m4trans(0, lift, 0);
    M4 ub = base * m4trans(0, 0.85f, 0) * m4rotx(lean) * m4roty(twist) * m4scale3(1 + breath * 0.6f, 1 + breath, 1 + breath * 1.4f) * m4trans(0, -0.85f, 0);
    RGB legTop = skirt ? skin : pants, legLow = skirt || shorts ? skin : pants, shoe = rgb(35, 30, 30);
    if (!p.cop && (K >> 27) % 4 == 0) shoe = (K >> 29) & 1 ? rgb(250, 250, 245) : rgb(220, 40, 40);   // sneakers
    if (p.cop && p.unit != 2) shoe = rgb(22, 20, 22);
    bool fem = skirt || style == 1 || style == 3 || style == 4 || style == 7;   // slimmer shoulders, narrower waist
    float sh = fem ? 0.198f : 0.236f, wa = fem ? 0.146f : 0.180f;
    if (p.cop) { sh = 0.268f; wa = 0.205f; }                 // chest / waist half-widths
    RGB sole = shoe.r > 200 ? rgb(60, 55, 55) : rgb(235, 230, 220);
    for (int s = 0; s < 2; s++) {
        float sx = (s ? 0.11f : -0.11f) * lw;
        M4 hip = base0 * m4trans(sx, 0.85f + lift, 0) * m4rotx(s ? thR : thL);
        float k2 = lift * 0.5f, hipW = (fem ? 0.112f : 0.104f) * lw, kneeW = (fem ? 0.064f : 0.072f) * lw; bool bare = skirt || shorts;
        { Ring r[] = {{-0.43f - k2, kneeW, kneeW * 1.06f, 0.004f}, {-0.20f, hipW * 0.90f, hipW * 0.96f, 0.006f}, {0.03f, hipW, hipW * 1.06f, -0.004f}}; rings(hip, r, 3, legTop); }          // thigh
        M4 kn = hip * m4trans(0, -0.42f - lift * 0.5f, 0) * m4rotx(s ? knR : knL);
        if (bare) { Ring r[] = {{-0.41f - k2, 0.042f, 0.046f, -0.004f}, {-0.15f, 0.064f * lw, 0.072f * lw, -0.012f}, {0.02f, kneeW * 0.95f, kneeW, 0}}; rings(kn, r, 3, legLow); }              // calf
        else { float cuff = (L >> 27) % 3 == 0 ? 0.098f : 0.072f; Ring r[] = {{-0.40f - k2, cuff * lw, cuff * 1.12f * lw, 0.004f}, {-0.16f, 0.066f * lw, 0.074f * lw, -0.006f}, {0.02f, kneeW * 0.97f, kneeW * 1.03f, 0}}; rings(kn, r, 3, legLow); }   // straight or flared trousers
        if (shorts && s_detail) { Ring r[] = {{-0.10f, 0.098f, 0.104f, 0}, {0.03f, 0.088f, 0.094f, 0}}; rings(kn, r, 2, pants, false); }   // shorts hem
        { Ring r[] = {{-0.44f, 0.078f, 0.135f, 0.045f}, {-0.39f, 0.076f, 0.128f, 0.042f}, {-0.335f, 0.056f, 0.070f, 0}}; rings(kn, r, 3, shoe); }                   // shoe, toe forward
        if (s_detail) { Ring r[] = {{-0.447f, 0.083f, 0.142f, 0.046f}, {-0.420f, 0.083f, 0.142f, 0.046f}}; rings(kn, r, 2, sole, false); }   // sole
    }
    // pelvis ties the legs into the body; belt on top of it
    { float hp = fem ? 0.205f : 0.196f * lw; Ring r[] = {{0.76f, hp * 0.80f, 0.105f, 0}, {0.84f, hp, 0.128f, -0.006f}, {0.94f, wa + 0.012f, 0.112f, 0}}; rings(base, r, 3, skirt ? pants : legTop); }
    if (skirt) { float len = (L >> 29) & 1 ? 0.40f : 0.56f; Ring r[] = {{len, 0.262f, 0.226f, 0}, {0.80f, 0.212f, 0.150f, 0}, {0.94f, wa + 0.016f, 0.118f, 0}}; rings(base, r, 3, pants); }
    else if (s_detail && top != 3 && top != 4) {
        RGB belt = p.cop ? rgb(20, 18, 20) : rgb(70, 45, 30);
        { Ring r[] = {{0.905f, wa + 0.024f, 0.126f, 0}, {0.952f, wa + 0.020f, 0.122f, 0}}; rings(base, r, 2, belt, false); }
        patch(base, -0.030f, 0.908f, 0.030f, 0.950f, 0.128f, rgb(220, 190, 90));     // buckle
    }
    if (top == 3) { Ring r[] = {{0.46f, 0.262f, 0.205f, -0.01f}, {0.74f, 0.222f, 0.156f, 0}, {0.98f, wa + 0.03f, 0.126f, 0}}; rings(ub, r, 3, coat); }            // long coat tails
    // torso: a waist block under a broader chest - a V instead of a brick
    bool big = wide > 1.1f && !p.cop; float puff = top == 3 || top == 4 || top == 5 ? 0.014f : 0.f;   // heavier clothes
    { Ring r[] = {{0.90f, wa + 0.012f + puff, (big ? 0.150f : 0.116f) + puff, big ? 0.025f : 0}, {1.03f, wa + puff, (big ? 0.158f : 0.110f) + puff, big ? 0.032f : 0},
                  {1.22f, sh * 0.93f + puff, (fem ? 0.138f : 0.132f) + puff, fem ? 0.020f : 0.008f}, {1.345f, sh + puff * 0.7f, 0.118f + puff, 0}, {1.435f, sh * 0.56f, 0.078f, -0.004f}}; rings(ub, r, 5, topCol); }
    if (!far && (top == 3 || top == 5)) { RGB in = top == 5 ? rgb(250, 250, 245) : shirt; V3 q[4] = {m4xform(ub, v3(-0.034f, 0.98f, 0.142f)), m4xform(ub, v3(0.034f, 0.98f, 0.142f)), m4xform(ub, v3(0.092f, 1.385f, 0.166f)), m4xform(ub, v3(-0.092f, 1.385f, 0.166f))}; size_t n = mb.v.size(); mb.v.resize(n + 6); Vtx *o = &mb.v[n]; putQuad(o, q[0], q[1], q[2], q[3], in); } // open front, a V of shirt
    if (top == 5 && s_detail) patch(ub, -0.022f, 1.06f, 0.022f, 1.385f, 0.169f, p.unit == 2 ? rgb(20, 20, 24) : HATC[(K >> 12) % 6]);   // tie
    if (top == 4) {
        { Ring r[] = {{1.22f, 0.10f, 0.05f, -0.15f}, {1.38f, 0.150f, 0.085f, -0.135f}, {1.49f, 0.125f, 0.060f, -0.110f}}; rings(ub, r, 3, shade(topCol, 0.8f)); }   // hood
        if (s_detail) { patch(ub, -0.13f, 0.95f, 0.13f, 1.08f, 0.156f, shade(topCol, 0.78f));   // front pocket
                        patch(ub, -0.05f, 1.2f, -0.035f, 1.38f, 0.158f, rgb(240, 240, 235)); patch(ub, 0.035f, 1.2f, 0.05f, 1.38f, 0.158f, rgb(240, 240, 235)); }   // drawstrings
    }
    if ((top <= 1 || top == 6) && s_detail && !p.cop && p.gang < 0 && (K >> 5) % 3 == 0)   // a bold chest print on some tees
        patch(ub, -0.075f, 1.17f, 0.075f, 1.30f, 0.160f, SHIRT[(K >> 21) % 10].r == topCol.r ? rgb(250, 250, 245) : SHIRT[(K >> 21) % 10]);
    if (p.cop && !p.swat && p.unit < 2 && s_detail) {   // badge, shirt pockets, radio on the shoulder
        patch(ub, -0.17f, 1.27f, -0.11f, 1.34f, 0.146f, rgb(235, 200, 80));
        patch(ub, 0.06f, 1.2f, 0.17f, 1.3f, 0.156f, shade(topCol, 0.8f));
        partNI(ub, 0.14f, 1.36f, 0.05f, 0.22f, 1.46f, 0.13f, rgb(25, 25, 28));
        partNI(base, 0.19f, 0.72f, -0.05f, 0.27f, 0.92f, 0.07f, rgb(25, 22, 24));   // holster
    }
    if (p.swat) {
        { Ring r[] = {{0.95f, wa + 0.045f, 0.160f, 0}, {1.20f, sh + 0.018f, 0.176f, 0}, {1.39f, sh * 0.80f, 0.140f, 0}}; rings(ub, r, 3, rgb(62, 66, 74)); }   // vest
        if (s_detail) { for (int i = 0; i < 3; i++) partNI(ub, -0.2f + i * 0.14f, 1.0f, 0.165f, -0.1f + i * 0.14f, 1.12f, 0.22f, rgb(45, 48, 52));   // mag pouches
                        patchBack(ub, -0.2f, 1.2f, 0.2f, 1.3f, -0.172f, rgb(235, 235, 230)); }   // white band across the back
    }
    if (p.cop && p.unit == 3 && s_detail) partNI(ub, -0.18f, 0.95f, -0.3f, 0.18f, 1.36f, -0.14f, rgb(70, 78, 48));   // army pack
    if (s_detail) { Ring r[] = {{1.40f, 0.058f, 0.060f, -0.004f}, {1.49f, 0.050f, 0.052f, 0.006f}}; rings(ub, r, 2, shade(skin, 0.9f), false); }   // neck
    if (p.gang >= 0 && s_detail && (L >> 4) % 2) { Ring r[] = {{1.34f, 0.128f, 0.128f, 0.012f}, {1.46f, 0.088f, 0.088f, 0.006f}}; rings(ub, r, 2, gangs::color(p.gang)); }   // bandana round the neck
    if (s_act && s_act->loud) {   // a shirt with a holiday on it, open at the neck, and a chain
        static const float FX[9][2] = {{-0.15f, 1.02f}, {0.02f, 0.98f}, {0.16f, 1.06f}, {-0.07f, 1.13f}, {0.11f, 1.18f}, {-0.17f, 1.22f}, {0.18f, 1.29f}, {-0.09f, 1.30f}, {0.05f, 1.07f}}; const RGB C1[3] = {rgb(250, 226, 150), rgb(60, 140, 120), rgb(240, 240, 226)};
        for (int i = 0; i < 9; i++) { float x = FX[i][0], y = FX[i][1], z = 0.192f - fabsf(x) * 0.22f - std::max(0.f, y - 1.12f) * 0.14f; patch(ub, x - 0.03f, y - 0.010f, x + 0.03f, y + 0.010f, z, C1[i % 3]); patch(ub, x - 0.010f, y - 0.03f, x + 0.010f, y + 0.03f, z + 0.002f, C1[i % 3]); }
        V3 q[3] = {m4xform(ub, v3(-0.075f, 1.415f, 0.135f)), m4xform(ub, v3(0.075f, 1.415f, 0.135f)), m4xform(ub, v3(0, 1.20f, 0.186f))}; for (V3 v : {q[0], q[2], q[1]}) mb.v.push_back({v.x, v.y, v.z, 0, 0, skin.r, skin.g, skin.b, 255});
        for (int i = 0; i < 7; i++) { float a = -1.f + i / 3.f, y = 1.33f + a * a * 0.075f; patch(ub, a * 0.07f - 0.009f, y - 0.009f, a * 0.07f + 0.009f, y + 0.009f, 0.176f, rgb(250, 204, 70)); } }
    // arms: upper arm + forearm (elbow) + hand
    RGB slvTop = top == 6 ? skin : topCol, slvLow = top <= 1 || top == 6 ? skin : topCol;
    M4 fore[2];
    for (int s = 0; s < 2; s++) {
        float sx = s ? sh + 0.028f : -sh - 0.028f, sl = puff;
        M4 a = ub * m4trans(sx, 1.38f, 0) * m4rotx(s ? arR : arL) * m4rotz(s ? sprR : sprL);
        { Ring r[] = {{-0.31f - du, (0.048f + sl) * lw, (0.052f + sl) * lw, 0}, {-0.10f, (0.060f + sl) * lw, (0.066f + sl) * lw, 0}, {0.012f, 0.050f * lw, 0.056f * lw, 0}}; rings(a, r, 3, top <= 1 ? skin : slvTop);
          if (top <= 1) { Ring t2[] = {{-0.17f, 0.076f, 0.082f, 0}, {-0.04f, 0.070f, 0.076f, 0}, {0.026f, 0.050f, 0.056f, 0}}; rings(a, t2, 3, slvTop); } }   // short sleeve over a bare arm
        fore[s] = a * m4trans(0, -0.29f - du, 0) * m4rotx(-(s ? elR : elL));
        { Ring r[] = {{-0.285f - du, (0.036f + sl * 1.4f) * lw, (0.040f + sl * 1.4f) * lw, 0}, {-0.08f, (0.050f + sl) * lw, (0.054f + sl) * lw, 0}, {0.02f, (0.046f + sl) * lw, (0.050f + sl) * lw, 0}}; rings(fore[s], r, 3, slvLow); }
        { Ring r[] = {{-0.395f - du, 0.030f, 0.036f, 0.004f}, {-0.34f - du, 0.040f, 0.050f, 0.004f}, {-0.27f - du, 0.032f, 0.036f, 0}}; rings(fore[s], r, 3, skin); }
    }
    M4 &rf = fore[1], &lf = fore[0];
    if (brolly) {   // open canopy over the head: eight panels in two tones, from the hand up
        static const RGB UC[] = {rgb(228, 52, 66), rgb(250, 190, 40), rgb(44, 150, 220), rgb(36, 34, 52), rgb(240, 110, 170), rgb(60, 180, 130), rgb(36, 34, 52), rgb(245, 240, 230)};
        RGB u = UC[(L >> 12) & 7], u2 = (L >> 15) & 1 ? shade(u, 0.84f) : mix(u, rgb(255, 250, 240), 0.55f);
        V3 hand = m4xform(rf, v3(0, -0.34f - du, 0)); float k = PLAYER_SCALE, top2 = p.y + 2.22f * k * tall + 0.02f * sinf(s_clock * 3 + (L & 63)), R1 = 0.66f * k, R0 = 0.36f * k;
        V3 tip = {lerpf(hand.x, p.x, 0.75f), top2, lerpf(hand.z, p.z, 0.75f)}; float cs[9], sn[9];
        for (int i = 0; i <= 8; i++) { cs[i] = cosf(i * PI / 4 + p.h); sn[i] = sinf(i * PI / 4 + p.h); }
        auto tri = [&](VtxVec &o, V3 a, V3 b, V3 c, RGB q) { for (V3 v : {a, b, c}) o.push_back({v.x, v.y, v.z, 0, 0, q.r, q.g, q.b, 255}); };
        for (int i = 0; i < 8; i++) {
            auto at = [&](int j, float r, float y) { return v3(tip.x + cs[j] * r, tip.y - y * k, tip.z + sn[j] * r); };
            V3 a = at(i, R0, 0.07f), b = at(i + 1, R0, 0.07f), c = at(i, R1, 0.25f), d = at(i + 1, R1, 0.25f);
            RGB q = i & 1 ? u2 : u, q0 = shade(q, lightK(sunDot(cross(b - tip, a - tip)))), q1 = shade(q, lightK(sunDot(cross(b - a, c - a))));
            tri(mb.v, tip, b, a, q0); tri(mb.v, a, b, d, q1); tri(mb.v, a, d, c, q1);
            if (s_inkOn) { V3 e = at(i, R1 + 0.05f * k, 0.30f), f = at(i + 1, R1 + 0.05f * k, 0.30f); tri(s_ink, at(i, 0, 0.16f), f, e, rgb(14, 8, 24)); }
        }
        if (s_detail) { V3 e = {0.02f, 0, 0}; Vtx t[6], *tp = t; RGB q = rgb(60, 56, 66); putQuad(tp, hand - e, hand + e, tip + e, tip - e, q); mb.v.insert(mb.v.end(), t, t + 6); }
    }
    if (s_act && s_act->prop == 1) { RGB o = s_act->talk == 2 ? rgb(0, 0, 0) : rgb(232, 120, 30); part(rf, -0.05f, -0.52f, -0.05f, 0.05f, -0.30f, 0.06f, rgb(30, 28, 32)); part(rf, -0.055f, -0.54f, -0.02f, 0.055f, -0.42f, 0.26f, o); partNI(rf, -0.012f, -0.492f, 0.26f, 0.012f, -0.468f, 0.46f, rgb(200, 200, 206)); part(rf, -0.06f, -0.30f, -0.06f, 0.06f, -0.22f, 0.10f, rgb(30, 28, 32)); }   // the drill
    if (aiming) part(rf, -0.05f, -0.51f, -0.12f, 0.05f, -0.33f, 0.02f, rgb(25, 25, 28));  // gun
    if (phone) part(rf, -0.065f, -0.46f, -0.04f, 0.065f, -0.26f, 0.07f, rgb(20, 20, 24));
    if (!down && !cower && !s_hands) {
        RGB bc = BAGC[(K >> 16) % 6];
        if (acc == 6 || acc == 7) { Ring r[] = {{0.90f, 0.150f, 0.075f, -0.21f}, {0.98f, 0.168f, 0.095f, -0.22f}, {1.26f, 0.160f, 0.085f, -0.21f}, {1.38f, 0.115f, 0.050f, -0.18f}}; rings(ub, r, 4, bc); if (s_detail) patchBack(ub, -0.10f, 0.96f, 0.10f, 1.12f, -0.322f, shade(bc, 0.75f)); }       // backpack
        if (acc == 8) { M4 st = ub * m4trans(0, 1.12f, 0) * m4rotz(0.75f);                          // shoulder bag + strap
                        partNI(st, -0.026f, -0.30f, -0.150f, 0.026f, 0.30f, 0.164f, shade(bc, 0.6f));
                        { Ring r[] = {{0.70f, 0.050f, 0.115f, 0}, {0.94f, 0.058f, 0.122f, 0}, {0.99f, 0.040f, 0.090f, 0}}; rings(ub * m4trans(0.30f, 0, 0), r, 3, bc); } }
        if (acc == 9) { part(rf, -0.08f, -0.72f, -0.16f, 0.08f, -0.36f, 0.16f, bc);                   // shopping bags
                        if ((K >> 30) & 1) part(lf, -0.08f, -0.68f, -0.14f, 0.08f, -0.36f, 0.14f, BAGC[(K >> 19) % 6]); }
        if (acc == 12) part(rf, -0.06f, -0.66f, -0.21f, 0.06f, -0.36f, 0.19f, (K >> 18) & 1 ? rgb(120, 70, 30) : rgb(30, 30, 34));
    }
    // head + hair + hat
    M4 hd = ub * m4trans(0, 1.44f, 0) * m4rotx(headTilt) * m4roty(headTurn) * m4scale(p.cop ? 1.03f : 1.12f) * m4trans(0, -1.44f, 0);   // CTW heads read a size up (cops a bit less)
    { float jw = fem ? 0.078f : 0.098f; Ring r[] = {{1.452f, jw * 0.72f, 0.070f, 0.042f}, {1.500f, jw * 1.22f, 0.112f, 0.024f}, {1.585f, 0.134f, 0.132f, 0.006f}, {1.690f, 0.134f, 0.132f, 0.002f}, {1.765f, 0.092f, 0.090f, -0.006f}}; rings(hd, r, 5, skin); }
    bool hatOn = hat >= 6;
    if (s_detail) {   // a face: you look down on these people, so eyes, brows and a nose carry the character
        RGB eye = rgb(24, 18, 30), brow = style == 2 && !old ? shade(skin, 0.6f) : shade(hair, 0.85f), lip = fem && !old ? mix(shade(skin, 0.8f), rgb(214, 60, 90), 0.6f) : shade(skin, 0.72f);
        float ey = old ? 1.575f : 1.58f;
        patch(hd, -0.094f, ey - 0.006f, -0.030f, ey + 0.050f, 0.1415f, rgb(252, 250, 246)); patch(hd, 0.030f, ey - 0.006f, 0.094f, ey + 0.050f, 0.1415f, rgb(252, 250, 246));   // whites
        patch(hd, -0.078f, ey - 0.004f, -0.036f, ey + 0.046f, 0.1425f, eye); patch(hd, 0.036f, ey - 0.004f, 0.078f, ey + 0.046f, 0.1425f, eye);
        patch(hd, -0.098f, ey + 0.044f, -0.026f, ey + 0.056f, 0.143f, eye); patch(hd, 0.026f, ey + 0.044f, 0.098f, ey + 0.056f, 0.143f, eye);   // lids
        if (!down) { patch(hd, -0.072f, ey + 0.022f, -0.056f, ey + 0.040f, 0.1435f, rgb(255, 255, 255)); patch(hd, 0.042f, ey + 0.022f, 0.058f, ey + 0.040f, 0.1435f, rgb(255, 255, 255)); }   // catchlights
        float bt = cower || hit > 0.3f ? 0.02f : 0;   // brows shoot up when scared
        patch(hd, -0.1f, ey + 0.06f + bt, -0.03f, ey + 0.08f + bt, 0.142f, brow); patch(hd, 0.03f, ey + 0.06f + bt, 0.1f, ey + 0.08f + bt, 0.142f, brow);
        partNI(hd, -0.014f, 1.535f, 0.13f, 0.014f, 1.572f, 0.156f, shade(skin, 0.93f));   // nose
        if (s_act && s_act->tache) { partNI(hd, -0.062f, 1.512f, 0.128f, 0.062f, 1.532f, 0.152f, hair); partNI(hd, -0.066f, 1.490f, 0.126f, -0.046f, 1.520f, 0.148f, hair); partNI(hd, 0.046f, 1.490f, 0.126f, 0.066f, 1.520f, 0.148f, hair); }
        float mo = s_act ? (s_act->talk ? 0.026f : 0.010f) : cower || s_hands ? 0.03f : 0.012f;   // open mouth when frightened
        patch(hd, -0.04f, 1.495f, 0.04f, 1.495f + mo, 0.142f, cower || s_hands ? rgb(60, 20, 30) : lip);
        if (p.unit == 2 || (p.cop && !p.swat && (L >> 21) % 3 == 0) || (!p.cop && p.gang < 0 && (K >> 3) % 9 == 0))   // shades: FIB always, some cops and civilians
            partNI(hd, -0.115f, ey - 0.01f, 0.142f, 0.115f, ey + 0.055f, 0.158f, rgb(18, 16, 22));
        if (style == 0 || style == 2 || style == 5 || style == 6 || hatOn) {   // ears show with short hair
            partNI(hd, -0.150f, 1.56f, -0.02f, -0.128f, 1.625f, 0.03f, skin); partNI(hd, 0.128f, 1.56f, -0.02f, 0.150f, 1.625f, 0.03f, skin);
        }
        if (!old && (L >> 26) % 5 == 0 && !fem && style != 5) { Ring r[] = {{1.440f, 0.066f, 0.060f, 0.060f}, {1.490f, 0.122f, 0.108f, 0.036f}, {1.545f, 0.139f, 0.098f, 0.010f}}; rings(hd, r, 3, hair, false); }   // beard
    }
    // hair: rounded volumes that wrap the skull, with a fringe that leaves the face clear
    auto H = [&](std::initializer_list<Ring> q) { rings(hd, q.begin(), (int)q.size(), hair); };
    RGB hl = shade(hair, 1.25f);
    if (!hatOn && style != 2 && style != 5 && style != 6) {
        H({{1.600f, 0.146f, 0.098f, -0.052f}, {1.690f, 0.155f, 0.128f, -0.028f}, {1.772f, 0.132f, 0.128f, -0.010f}, {1.822f, 0.074f, 0.074f, -0.016f}});
        bool part2 = (K >> 11) & 1; Ring f[] = {{style == 7 ? 1.648f : 1.672f, 0.128f, 0.024f, 0.128f}, {1.735f, 0.138f, 0.034f, 0.116f}, {1.790f, 0.104f, 0.030f, 0.080f}}; rings(hd, f, 3, hair, false);   // fringe
        if (s_detail) { V3 q[4] = {m4xform(hd, v3(part2 ? -0.06f : 0.01f, 1.800f, 0.086f)), m4xform(hd, v3(part2 ? -0.01f : 0.06f, 1.800f, 0.086f)), m4xform(hd, v3(part2 ? 0.0f : 0.05f, 1.832f, -0.03f)), m4xform(hd, v3(part2 ? -0.05f : 0.0f, 1.832f, -0.03f))}; size_t n = mb.v.size(); mb.v.resize(n + 6); Vtx *o = &mb.v[n]; putQuad(o, q[0], q[1], q[2], q[3], hl); }   // shine
    }
    switch (style) {
    case 1: H({{1.170f, 0.105f, 0.030f, -0.150f}, {1.320f, 0.150f, 0.050f, -0.132f}, {1.540f, 0.158f, 0.082f, -0.080f}, {1.680f, 0.152f, 0.090f, -0.060f}}); break;     // long
    case 3: if (!hatOn) H({{1.735f, 0.050f, 0.050f, -0.120f}, {1.800f, 0.082f, 0.080f, -0.120f}, {1.868f, 0.074f, 0.072f, -0.112f}, {1.905f, 0.036f, 0.036f, -0.108f}}); break;   // bun
    case 4: H({{1.240f, 0.020f, 0.022f, -0.225f}, {1.400f, 0.056f, 0.052f, -0.225f}, {1.580f, 0.052f, 0.050f, -0.200f}, {1.680f, 0.030f, 0.034f, -0.150f}}); break;     // ponytail
    case 5: H({{1.630f, 0.158f, 0.112f, -0.060f}, {1.715f, 0.190f, 0.166f, -0.026f}, {1.800f, 0.192f, 0.172f, -0.026f}, {1.880f, 0.140f, 0.126f, -0.028f}, {1.915f, 0.070f, 0.064f, -0.030f}}); break;   // afro
    case 6: H({{1.560f, 0.034f, 0.040f, -0.135f}, {1.720f, 0.036f, 0.140f, -0.020f}, {1.860f, 0.030f, 0.150f, -0.010f}, {1.905f, 0.014f, 0.110f, -0.020f}}); break;      // mohawk
    case 7: H({{1.440f, 0.146f, 0.085f, -0.055f}, {1.520f, 0.170f, 0.105f, -0.045f}, {1.690f, 0.160f, 0.108f, -0.040f}}); break;                                          // bob
    default: break;
    }
    auto HT = [&](RGB c, std::initializer_list<Ring> q) { rings(hd, q.begin(), (int)q.size(), c); };
    RGB hc = HATC[(K >> 26) % 6];
    switch (hat) {
    case 6: case 10: { RGB cap = SHIRT[(L >> 9) % 10]; float f = hat == 10 ? -1.f : 1.f;
        HT(cap, {{1.655f, 0.154f, 0.152f, -0.004f}, {1.740f, 0.152f, 0.150f, -0.006f}, {1.806f, 0.116f, 0.114f, -0.010f}, {1.832f, 0.052f, 0.052f, -0.012f}});
        part(hd, -0.14f, 1.66f, f > 0 ? 0.1f : -0.27f, 0.14f, 1.69f, f > 0 ? 0.27f : -0.1f, shade(cap, 0.8f)); break; }
    case 7: { RGB bn = BAGC[(K >> 13) % 6]; HT(bn, {{1.690f, 0.150f, 0.148f, -0.006f}, {1.790f, 0.140f, 0.138f, -0.010f}, {1.868f, 0.084f, 0.082f, -0.014f}}); HT(shade(bn, 0.78f), {{1.640f, 0.160f, 0.158f, -0.006f}, {1.710f, 0.158f, 0.156f, -0.006f}}); } break;   // beanie
    case 8: HT(hc, {{1.665f, 0.262f, 0.262f, 0}, {1.705f, 0.216f, 0.216f, 0}}); HT(hc, {{1.700f, 0.150f, 0.150f, 0}, {1.800f, 0.138f, 0.138f, 0}, {1.852f, 0.086f, 0.086f, 0}}); break; // sun hat
    case 9: { RGB f = (K >> 26) & 1 ? rgb(45, 40, 40) : rgb(150, 110, 60);                          // fedora
        HT(f, {{1.680f, 0.224f, 0.230f, 0}, {1.712f, 0.214f, 0.222f, 0}}); HT(shade(f, 0.55f), {{1.710f, 0.150f, 0.148f, 0}, {1.750f, 0.148f, 0.146f, 0}}); HT(f, {{1.750f, 0.146f, 0.144f, 0}, {1.830f, 0.132f, 0.136f, 0}, {1.880f, 0.092f, 0.112f, 0}}); break; }
    case 11: HT(rgb(20, 24, 54), {{1.655f, 0.150f, 0.150f, 0}, {1.725f, 0.152f, 0.152f, 0}}); HT(rgb(36, 46, 104), {{1.725f, 0.158f, 0.158f, 0}, {1.790f, 0.190f, 0.186f, 0}, {1.830f, 0.150f, 0.140f, -0.01f}}); if (s_detail) patch(hd, -0.03f, 1.70f, 0.03f, 1.76f, 0.168f, rgb(240, 206, 90));                 // police cap
        part(hd, -0.14f, 1.66f, 0.1f, 0.14f, 1.69f, 0.28f, rgb(15, 15, 18)); break;
    case 12: { RGB hm = p.unit == 3 ? rgb(78, 88, 54) : rgb(40, 42, 50); HT(hm, {{1.600f, 0.176f, 0.150f, -0.026f}, {1.690f, 0.178f, 0.174f, 0}, {1.790f, 0.152f, 0.150f, -0.004f}, {1.852f, 0.080f, 0.080f, -0.008f}}); if (s_detail && p.unit != 3) partNI(hd, -0.12f, 1.700f, 0.150f, 0.12f, 1.760f, 0.186f, rgb(20, 22, 30)); } break;          // SWAT helmet
    default: break;
    }
}
void drawFixture(float x, float z, float h, uint32_t look, float lie, bool handsUp) {
    Ped p; p.x = x; p.z = z; p.y = world::height(x, z); p.h = h; p.look = (int)look; p.state = lie > 0 ? PED_DOWN : PED_WALK; p.speed = 0; p.lie = lie;
    s_hands = handsUp;
    mb.clear(); s_ink.clear(); s_inkOn = true; person(p, false); s_inkOn = false;
    glDepthMask(GL_FALSE); drawArrays(s_ink.data(), (int)s_ink.size()); glDepthMask(GL_TRUE);
    drawArrays(mb.v.data(), (int)mb.v.size());
    s_hands = false;
}
void drawActor(const Actor &A, float x, float y, float z, float h, float scale) {   // on a set, not in the street
    Ped p; p.x = p.z = 0; p.y = 0; p.h = h; p.look = 77; p.state = PED_WALK; p.speed = 0; s_act = &A; bool det = s_detail; s_detail = true; mb.clear(); s_ink.clear(); s_inkOn = true; person(p, false); s_inkOn = false; s_act = 0; s_detail = det;
    glPushMatrix(); M4 m = m4trans(x, y, z) * m4scale(scale / PLAYER_SCALE); glMultMatrixf(m.m); if (A.shadow) for (auto &v : mb.v) { v.r = A.top.r; v.g = A.top.g; v.b = A.top.b; } else for (auto &v : mb.v) { v.r = (uint8_t)std::min(255.f, v.r * A.lit[0]); v.g = (uint8_t)std::min(255.f, v.g * A.lit[1]); v.b = (uint8_t)std::min(255.f, v.b * A.lit[2]); }
    glDepthMask(GL_FALSE); drawArrays(s_ink.data(), (int)s_ink.size()); glDepthMask(GL_TRUE); drawArrays(mb.v.data(), (int)mb.v.size()); glPopMatrix();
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
int debugLineup = 0; float debugLineupH = 0;   // test harness: a row of posed models beside the player (SF model sheet)
static void lineup() {
    static float t = 0; t += 1 / 60.f;
    for (int i = 0; i < 12; i++) {
        Ped q; q.look = i * 7919 + debugLineup * 104729; q.state = PED_WALK;
        int row = i / 6, col = i % 6;
        q.x = P.x - 10.f + col * 4.f; q.z = P.z + 2.5f - row * 6.f; q.h = debugLineupH; q.y = world::height(q.x, q.z);
        q.speed = col % 3 == 0 ? 0 : col % 3 == 1 ? 1.6f : 5.f; q.animT = t * (q.speed > 3 ? 11 : 6); if (q.speed == 0) q.state = PED_IDLE;
        if (debugLineup == 2) { q.cop = i < 4; q.swat = i == 2 || i == 3; q.unit = i >= 4 && i < 6 ? 2 : i >= 6 && i < 8 ? 3 : 0; if (i >= 4 && i < 8) q.cop = true; if (i >= 8) q.gang = i - 8; }
        if (debugLineup == 3) { q.state = i % 4 == 0 ? PED_HANDSUP : i % 4 == 1 ? PED_DOWN : i % 4 == 2 ? PED_FLEE : PED_IDLE; q.cowerT = 1; q.act = i % 4 == 3 ? (i & 4 ? ACT_PHONE : ACT_CHAT) : 0; q.speed = 0; }
        s_inkOn = true; person(q, false); s_inkOn = false;
    }
}
void draw() {
    PROF_SCOPE(P_PEDDRAW);
    mb.clear(); s_ink.clear();
    if (debugLineup) lineup();
    { PROF_SCOPE(P_PEDBUILD);
    for (auto &p : list) {
        float dx = p.x - P.x, dz = p.z - P.z;
        float d2 = dx * dx + dz * dz;
        { float bd = 130.f - 22.f * g_quality; if (d2 > bd * bd) continue; }
        if (!cull::sphere(p.x, p.y + 0.9f, p.z, 2.6f)) continue;   // off screen: skip the whole body build
        if (p.hs > 1e8f || p.state == PED_DOWN || p.state == PED_DEAD) p.hs = p.h; else { float dh = wrapAngle(p.h - p.hs); p.hs = wrapAngle(p.hs + clampf(dh, -0.2f, 0.2f)); }
        const float zoom = clampf(1 - (cameraHeight() - P.y - 60) / 14, 0.22f, 1), inkD = 60.f - 16.f * g_quality, detD = (42.f - 11.f * g_quality) * zoom;   // pulled right out (landmarks), nobody has a face
        bool outline = d2 < inkD * inkD;   // ink only where it reads (keeps Vita vertex cost down)
        s_inkOn = outline;
        s_detail = d2 < detD * detD;
        person(p, d2 > 70 * 70);
        if (p.state == PED_CALL) {   // a witness on the phone: a red phone bobbing over their head - get to them first
            float bob = 3.0f + 0.15f * sinf(s_clock * 8), k = 0.9f + 0.25f * (1 - clampf(p.callT / 4.5f, 0, 1));
            mb.obox({p.x, p.y + bob, p.z}, 0.22f * k, 0.36f * k, 0.08f, s_clock * 2, rgb(230, 40, 50));
            mb.obox({p.x, p.y + bob + 0.12f * k, p.z}, 0.15f * k, 0.12f * k, 0.1f, s_clock * 2, rgb(255, 235, 235));
        }
        if (p.dog && d2 < 110 * 110) {   // hand holding the leash: end of the left forearm
            M4 b = m4trans(p.x, p.y, p.z) * m4roty(p.h) * m4scale(PLAYER_SCALE);
            V3 hand = p.state == PED_DOWN || p.state == PED_DEAD ? v3(p.x, p.y + 0.3f, p.z) : m4xform(b, v3(-0.36f, 0.95f, 0.45f));
            drawDog(p, hand);
        }
        s_inkOn = false; s_detail = true;
    }
    }
#ifndef __vita__
    if (getenv("SF_PEDSTAT")) { static int fr = 0; if (++fr % 100 == 0) { int ch = 0, dg = 0, ph = 0; for (auto &p : list) { float dx = p.x - P.x, dz = p.z - P.z; if (dx * dx + dz * dz < 45 * 45) { ch += p.act == ACT_CHAT; dg += p.dog; ph += p.act == ACT_PHONE; } }
        printf("PEDSTAT peds %d verts %d ink %d near: chat %d dog %d phone %d\n", (int)list.size(), (int)mb.v.size(), (int)s_ink.size(), ch, dg, ph); } }
#endif
    glDepthMask(GL_FALSE);
    drawArrays(s_ink.data(), (int)s_ink.size());
    glDepthMask(GL_TRUE);
    drawArrays(mb.v.data(), (int)mb.v.size());
}
void drawShadows() {
    static VtxVec v; v.clear();
    for (auto &p : list) {
        float dx = p.x - P.x, dz = p.z - P.z;
        if (dx * dx + dz * dz > 130 * 130) continue;
        if (!cull::sphere(p.x - 0.9f, p.y, p.z - 0.75f, 1.4f)) continue;
        float cx = p.x - 0.9f, cz = p.z - 0.75f, y = world::height(cx, cz) + 0.17f, r = 0.9f, gx = clampf(world::height(cx + r, cz) + 0.17f - y, -0.6f, 0.6f), gz = clampf(world::height(cx, cz + r) + 0.17f - y, -0.6f, 0.6f);   // it lies on the hill
        static float cs[9], sn[9]; static bool init = false;   // the octagon's corners, once
        if (!init) { for (int i = 0; i <= 8; i++) { cs[i] = cosf(i * PI / 4); sn[i] = sinf(i * PI / 4); } init = true; }
        for (int i = 0; i < 8; i++) {
            v.push_back({cx, y, cz, 0, 0, 10, 8, 30, 100});
            v.push_back({cx + cs[i] * r, y + cs[i] * gx + sn[i] * gz, cz + sn[i] * r, 0, 0, 10, 8, 30, 100});
            v.push_back({cx + cs[i + 1] * r, y + cs[i + 1] * gx + sn[i + 1] * gz, cz + sn[i + 1] * r, 0, 0, 10, 8, 30, 100});
        }
    }
    drawArrays(v.data(), (int)v.size());
}
}
