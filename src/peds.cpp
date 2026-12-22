// Pedestrians and cops on foot. Procedural low-poly people (CTW-scale), built
// into one dynamic vertex batch per frame.
#include "game.h"
#include "world.h"
#include "prof.h"
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>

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
    { uint32_t k = hash32(p.look * 7 + 3); p.tough = k % 5 == 0; p.armed = p.tough && (k >> 8) % 4 == 0; }   // 1 in 5 won't take it lying down; 1 in 20 carries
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
        else police::crime(1, 0.25f, x, z, true);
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
                    int cash = 20 + (int)(hash32(p.look * 31) % 160);
                    wallet::dropCash(p.x + dxp / dp * 0.8f, p.z + dzp / dp * 0.8f, cash);
                    char b[48]; snprintf(b, sizeof b, "MUGGED - $%d ON THE GROUND", cash); showPopup(b);
                    police::crime(1, 0.2f, p.x, p.z, true);
                }
            }
        }
        if (p.hp < p.lastHp - 0.01f) { p.hitT = 0.5f; p.cowerT = 0; }    // took a bullet: flinch + stagger
        p.lastHp = p.hp; p.hitT = std::max(0.f, p.hitT - dt);
        float stagger = clampf(1 - p.hitT * 1.6f, 0.2f, 1);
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
            p.speed = 5.6f * stagger;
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
            if (armed && dp < 15 && dp > stop) stop = dp;      // hold position and shoot
            p.speed *= stagger;
            if (armed && dp <= stop + 0.01f && dp > 4) {        // holding: sidestep while they fire, harder to hit
                float side = sinf(s_clock * 0.9f + slot * 3) > 0 ? 1.f : -1.f;
                move(p, -dzp / dp * side * 1.6f, dxp / dp * side * 1.6f, dt, true, 0); p.h = atan2f(dxp, dzp); p.speed = 0;
            } else if (dp > stop) move(p, dxt / dt2 * p.speed, dzt / dt2 * p.speed, dt, true, 9);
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
                float keep = p.weapon == weapons::W_FISTS ? 1.4f : clear ? 11.f : 3.f;
                if (dp > keep) { p.speed = 5.2f * stagger; move(p, dxp / dp * p.speed, dzp / dp * p.speed, dt, true, 9); }
                else p.speed = 0;
                p.shootT -= dt;
                if (p.shootT <= 0 && p.weapon != weapons::W_FISTS && clear && dp < 26) {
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
                if (dp > (clear ? 9.f : 2.5f)) { p.speed = 4.6f * stagger; move(p, dxp / dp * p.speed, dzp / dp * p.speed, dt, true, 9); } else p.speed = 0;
                if (clear && dp < 22 && p.shootT <= 0) { weapons::fire(weapons::W_PISTOL, p.x, p.z, p.y + 2.1f, want, weapons::BY_COP, 0, 0.12f); p.shootT = 0.9f + rnd() * 0.7f; }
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
static std::vector<Vtx> s_ink;   // CTW ink outline: slightly fattened near-black copy of every part, drawn first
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
    float dz = sunDot(cross(ex, ey)), dx = sunDot(cross(ey, ez)), dy = sunDot(cross(ez, ex));
    size_t n = mb.v.size(); mb.v.resize(n + 30); Vtx *o = &mb.v[n];
    putQuad(o, p[3], p[2], p[6], p[7], shade(c, lightK(dz))); putQuad(o, p[1], p[0], p[4], p[5], shade(c, lightK(-dz)));
    putQuad(o, p[2], p[1], p[5], p[6], shade(c, lightK(dx))); putQuad(o, p[0], p[3], p[7], p[4], shade(c, lightK(-dx)));
    putQuad(o, p[7], p[6], p[5], p[4], shade(c, lightK(dy)));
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
static bool s_detail = true;   // faces, belts, badges: only close enough to read (Vita vertex budget)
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
    bool down = p.state == PED_DOWN || p.state == PED_DEAD;
    bool idle = p.state == PED_IDLE, cower = p.state == PED_FLEE && p.cowerT > 0 && !down;
    bool phone = !down && !cower && !p.cop && ((idle && p.act == ACT_PHONE) || p.state == PED_CALL || (acc >= 10 && acc <= 11 && p.state == PED_WALK));
    s_hands = p.state == PED_HANDSUP && !down;
    bool chat = idle && p.act == ACT_CHAT;
    float sp = down ? 0 : p.speed, ph = p.animT, run = clampf((sp - 3.f) / 2.f, 0, 1);
    float amt = clampf(sp / 1.9f, 0, 1), hit = p.hitT / 0.5f;
    bool aiming = (p.cop && p.speed == 0 && p.state == PED_COP_CHASE && police::stars() >= 2) || (p.gang >= 0 && p.alert && p.state == PED_GANG && p.weapon != weapons::W_FISTS) || (p.state == PED_FIGHT && p.armed);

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
    float sh = fem ? 0.23f : 0.26f, wa = fem ? 0.18f : 0.21f;
    if (p.cop) { sh = 0.30f; wa = 0.235f; }                 // chest / waist half-widths
    RGB sole = shoe.r > 200 ? rgb(60, 55, 55) : rgb(235, 230, 220);
    for (int s = 0; s < 2; s++) {
        float sx = (s ? 0.11f : -0.11f) * lw;
        M4 hip = base0 * m4trans(sx, 0.85f + lift, 0) * m4rotx(s ? thR : thL);
        part(hip, -0.095f * lw, -0.43f - lift * 0.5f, -0.095f * lw, 0.095f * lw, 0.02f, 0.095f * lw, legTop);          // thigh
        M4 kn = hip * m4trans(0, -0.42f - lift * 0.5f, 0) * m4rotx(s ? knR : knL);
        part(kn, -0.08f * lw, -0.4f - lift * 0.5f, -0.08f * lw, 0.08f * lw, 0.02f, 0.08f * lw, legLow);                 // shin, a touch slimmer
        if (shorts && s_detail) partNI(kn, -0.085f, -0.06f, -0.085f, 0.085f, 0.02f, 0.085f, pants);   // shorts hem
        part(kn, -0.1f, -0.44f, -0.07f, 0.1f, -0.33f, 0.15f, shoe);                   // shoe, toe forward
        if (s_detail) partNI(kn, -0.102f, -0.445f, -0.072f, 0.102f, -0.415f, 0.152f, sole);   // sole stripe
    }
    // pelvis ties the legs into the body; belt on top of it
    part(base, -wa - 0.01f, 0.76f, -0.13f, wa + 0.01f, 0.93f, 0.13f, skirt ? pants : legTop);
    if (skirt) part(base, -0.28f, 0.45f, -0.17f, 0.28f, 0.9f, 0.17f, pants);
    else if (s_detail && top != 3 && top != 4) {
        RGB belt = p.cop ? rgb(20, 18, 20) : rgb(70, 45, 30);
        partNI(base, -wa - 0.015f, 0.88f, -0.135f, wa + 0.015f, 0.94f, 0.135f, belt);
        patch(base, -0.035f, 0.885f, 0.035f, 0.935f, 0.137f, rgb(220, 190, 90));     // buckle
    }
    if (top == 3) part(ub, -0.27f, 0.5f, -0.16f, 0.27f, 0.88f, 0.16f, coat);            // long coat tails
    // torso: a waist block under a broader chest - a V instead of a brick
    part(ub, -wa, 0.9f, -0.13f, wa, 1.14f, 0.13f, topCol);
    part(ub, -sh, 1.1f, -0.145f, sh, 1.42f, 0.145f, topCol);
    if (wide > 1.1f && !p.cop) part(ub, -0.2f, 0.88f, 0.1f, 0.2f, 1.18f, 0.19f, topCol); // belly
    if (!far && (top == 3 || top == 5)) part(ub, -0.1f, 0.95f, 0.13f, 0.1f, 1.42f, 0.16f, top == 5 ? rgb(250, 250, 245) : shirt); // open front
    if (top == 5 && s_detail) patch(ub, -0.025f, 1.04f, 0.025f, 1.4f, 0.162f, p.unit == 2 ? rgb(20, 20, 24) : HATC[(K >> 12) % 6]);   // tie
    if (top == 4) {
        part(ub, -0.17f, 1.26f, -0.25f, 0.17f, 1.5f, -0.1f, shade(topCol, 0.8f));   // hood
        if (s_detail) { patch(ub, -0.13f, 0.95f, 0.13f, 1.08f, 0.132f, shade(topCol, 0.78f));   // front pocket
                        patch(ub, -0.05f, 1.2f, -0.035f, 1.38f, 0.147f, rgb(240, 240, 235)); patch(ub, 0.035f, 1.2f, 0.05f, 1.38f, 0.147f, rgb(240, 240, 235)); }   // drawstrings
    }
    if ((top <= 1 || top == 6) && s_detail && !p.cop && p.gang < 0 && (K >> 5) % 3 == 0)   // a bold chest print on some tees
        patch(ub, -0.09f, 1.2f, 0.09f, 1.34f, 0.147f, SHIRT[(K >> 21) % 10].r == topCol.r ? rgb(250, 250, 245) : SHIRT[(K >> 21) % 10]);
    if (p.cop && !p.swat && p.unit < 2 && s_detail) {   // badge, shirt pockets, radio on the shoulder
        patch(ub, -0.17f, 1.27f, -0.11f, 1.34f, 0.147f, rgb(235, 200, 80));
        patch(ub, 0.06f, 1.2f, 0.17f, 1.3f, 0.147f, shade(topCol, 0.8f));
        partNI(ub, 0.14f, 1.36f, 0.05f, 0.22f, 1.46f, 0.13f, rgb(25, 25, 28));
        partNI(base, 0.19f, 0.72f, -0.05f, 0.27f, 0.92f, 0.07f, rgb(25, 22, 24));   // holster
    }
    if (p.swat) {
        part(ub, -0.27f, 0.95f, -0.17f, 0.27f, 1.38f, 0.17f, rgb(55, 58, 64));   // vest
        if (s_detail) { for (int i = 0; i < 3; i++) partNI(ub, -0.2f + i * 0.14f, 1.0f, 0.165f, -0.1f + i * 0.14f, 1.12f, 0.22f, rgb(45, 48, 52));   // mag pouches
                        patchBack(ub, -0.2f, 1.2f, 0.2f, 1.3f, -0.172f, rgb(235, 235, 230)); }   // white band across the back
    }
    if (p.cop && p.unit == 3 && s_detail) partNI(ub, -0.18f, 0.95f, -0.3f, 0.18f, 1.36f, -0.14f, rgb(70, 78, 48));   // army pack
    if (s_detail) partNI(ub, -0.065f, 1.38f, -0.065f, 0.065f, 1.47f, 0.065f, skin);   // neck
    if (p.gang >= 0 && s_detail && (L >> 4) % 2) part(ub, -0.15f, 1.36f, -0.15f, 0.15f, 1.45f, 0.155f, gangs::color(p.gang));   // bandana round the neck
    // arms: upper arm + forearm (elbow) + hand
    RGB slvTop = top == 6 ? skin : topCol, slvLow = top <= 1 || top == 6 ? skin : topCol;
    M4 fore[2];
    for (int s = 0; s < 2; s++) {
        float sx = s ? sh + 0.07f : -sh - 0.07f;
        M4 a = ub * m4trans(sx, 1.38f, 0) * m4rotx(s ? arR : arL) * m4rotz(s ? sprR : sprL);
        part(a, -0.07f * lw, -0.3f - du, -0.07f * lw, 0.07f * lw, 0, 0.07f * lw, slvTop);
        fore[s] = a * m4trans(0, -0.29f - du, 0) * m4rotx(-(s ? elR : elL));
        part(fore[s], -0.065f * lw, -0.29f - du, -0.065f * lw, 0.065f * lw, 0, 0.065f * lw, slvLow);
        part(fore[s], -0.06f, -0.39f - du, -0.06f, 0.06f, -0.27f - du, 0.06f, skin);
    }
    M4 &rf = fore[1], &lf = fore[0];
    if (aiming) part(rf, -0.05f, -0.51f, -0.12f, 0.05f, -0.33f, 0.02f, rgb(25, 25, 28));  // gun
    if (phone) part(rf, -0.065f, -0.46f, -0.04f, 0.065f, -0.26f, 0.07f, rgb(20, 20, 24));
    if (!down && !cower && !s_hands) {
        RGB bc = BAGC[(K >> 16) % 6];
        if (acc == 6 || acc == 7) part(ub, -0.19f, 0.86f, -0.33f, 0.19f, 1.38f, -0.13f, bc);       // backpack
        if (acc == 8) { M4 st = ub * m4trans(0, 1.12f, 0) * m4rotz(0.75f);                          // shoulder bag + strap
                        part(st, -0.045f, -0.4f, -0.152f, 0.045f, 0.4f, 0.152f, shade(bc, 0.6f));
                        part(ub, 0.25f, 0.68f, -0.13f, 0.39f, 1.0f, 0.13f, bc); }
        if (acc == 9) { part(rf, -0.08f, -0.72f, -0.16f, 0.08f, -0.36f, 0.16f, bc);                   // shopping bags
                        if ((K >> 30) & 1) part(lf, -0.08f, -0.68f, -0.14f, 0.08f, -0.36f, 0.14f, BAGC[(K >> 19) % 6]); }
        if (acc == 12) part(rf, -0.06f, -0.66f, -0.21f, 0.06f, -0.36f, 0.19f, (K >> 18) & 1 ? rgb(120, 70, 30) : rgb(30, 30, 34));
    }
    // head + hair + hat
    M4 hd = ub * m4trans(0, 1.44f, 0) * m4rotx(headTilt) * m4roty(headTurn) * m4scale(p.cop ? 1.03f : 1.12f) * m4trans(0, -1.44f, 0);   // CTW heads read a size up (cops a bit less)
    part(hd, -0.14f, 1.45f, -0.13f, 0.14f, 1.74f, 0.14f, skin);
    bool hatOn = hat >= 6;
    if (s_detail) {   // a face: you look down on these people, so eyes, brows and a nose carry the character
        RGB eye = rgb(24, 18, 30), brow = style == 2 && !old ? shade(skin, 0.6f) : shade(hair, 0.85f), lip = shade(skin, 0.72f);
        float ey = old ? 1.575f : 1.58f;
        patch(hd, -0.09f, ey, -0.035f, ey + 0.045f, 0.142f, eye); patch(hd, 0.035f, ey, 0.09f, ey + 0.045f, 0.142f, eye);
        if (!down) { patch(hd, -0.075f, ey + 0.012f, -0.05f, ey + 0.04f, 0.143f, rgb(250, 250, 245)); patch(hd, 0.05f, ey + 0.012f, 0.075f, ey + 0.04f, 0.143f, rgb(250, 250, 245)); }   // catchlights
        float bt = cower || hit > 0.3f ? 0.02f : 0;   // brows shoot up when scared
        patch(hd, -0.1f, ey + 0.06f + bt, -0.03f, ey + 0.08f + bt, 0.142f, brow); patch(hd, 0.03f, ey + 0.06f + bt, 0.1f, ey + 0.08f + bt, 0.142f, brow);
        partNI(hd, -0.022f, 1.53f, 0.14f, 0.022f, 1.585f, 0.17f, shade(skin, 0.95f));   // nose
        float mo = cower || s_hands ? 0.03f : 0.012f;   // open mouth when frightened
        patch(hd, -0.04f, 1.495f, 0.04f, 1.495f + mo, 0.142f, cower || s_hands ? rgb(60, 20, 30) : lip);
        if (p.unit == 2 || (p.cop && !p.swat && (L >> 21) % 3 == 0) || (!p.cop && p.gang < 0 && (K >> 3) % 9 == 0))   // shades: FIB always, some cops and civilians
            partNI(hd, -0.115f, ey - 0.01f, 0.142f, 0.115f, ey + 0.055f, 0.158f, rgb(18, 16, 22));
        if (style == 0 || style == 2 || style == 5 || style == 6 || hatOn) {   // ears show with short hair
            partNI(hd, -0.165f, 1.55f, -0.02f, -0.14f, 1.63f, 0.04f, skin); partNI(hd, 0.14f, 1.55f, -0.02f, 0.165f, 1.63f, 0.04f, skin);
        }
        if (!old && (L >> 26) % 5 == 0 && !fem && style != 5) partNI(hd, -0.142f, 1.46f, 0.06f, 0.142f, 1.53f, 0.15f, hair);   // beard
    }
    if (!hatOn && (style == 0 || style == 1 || style == 3 || style == 4)) partNI(hd, -0.145f, 1.67f, 0.08f, 0.145f, 1.765f, 0.155f, hair);   // fringe
    if (!hatOn && style == 7) partNI(hd, -0.155f, 1.63f, 0.06f, 0.155f, 1.76f, 0.155f, hair);   // bob bangs
    switch (style) {
    case 0: if (!hatOn) part(hd, -0.14f, 1.62f, -0.15f, 0.14f, 1.76f, 0.1f, hair); break;
    case 1: if (!hatOn) part(hd, -0.14f, 1.62f, -0.15f, 0.14f, 1.76f, 0.1f, hair); part(hd, -0.15f, 1.2f, -0.17f, 0.15f, 1.7f, -0.06f, hair); break;
    case 3: if (!hatOn) { part(hd, -0.14f, 1.62f, -0.15f, 0.14f, 1.76f, 0.1f, hair); part(hd, -0.08f, 1.7f, -0.21f, 0.08f, 1.86f, -0.05f, hair); } break;
    case 4: if (!hatOn) part(hd, -0.14f, 1.62f, -0.15f, 0.14f, 1.76f, 0.1f, hair); part(hd, -0.06f, 1.28f, -0.26f, 0.06f, 1.64f, -0.13f, hair); break;
    case 5: part(hd, -0.21f, 1.52f, -0.21f, 0.21f, 1.9f, 0.12f, hair); break;
    case 6: part(hd, -0.05f, 1.68f, -0.17f, 0.05f, 1.88f, 0.11f, hair); break;
    case 7: if (!hatOn) part(hd, -0.14f, 1.62f, -0.15f, 0.14f, 1.76f, 0.11f, hair); part(hd, -0.155f, 1.42f, -0.16f, 0.155f, 1.7f, 0.03f, hair); break;
    default: break;
    }
    RGB hc = HATC[(K >> 26) % 6];
    switch (hat) {
    case 6: case 10: { RGB cap = SHIRT[(L >> 9) % 10]; float f = hat == 10 ? -1.f : 1.f;
        part(hd, -0.15f, 1.66f, -0.15f, 0.15f, 1.79f, 0.15f, cap);
        part(hd, -0.14f, 1.66f, f > 0 ? 0.1f : -0.27f, 0.14f, 1.69f, f > 0 ? 0.27f : -0.1f, shade(cap, 0.8f)); break; }
    case 7: part(hd, -0.155f, 1.6f, -0.155f, 0.155f, 1.86f, 0.155f, BAGC[(K >> 13) % 6]); break;   // beanie
    case 8: part(hd, -0.24f, 1.68f, -0.24f, 0.24f, 1.72f, 0.24f, hc); part(hd, -0.15f, 1.68f, -0.15f, 0.15f, 1.87f, 0.15f, hc); break; // sun hat
    case 9: { RGB f = (K >> 26) & 1 ? rgb(45, 40, 40) : rgb(150, 110, 60);                          // fedora
        part(hd, -0.22f, 1.69f, -0.22f, 0.22f, 1.72f, 0.22f, f); part(hd, -0.15f, 1.69f, -0.14f, 0.15f, 1.87f, 0.14f, f); break; }
    case 11: part(hd, -0.16f, 1.66f, -0.16f, 0.16f, 1.82f, 0.16f, rgb(25, 30, 70));                 // police cap
        part(hd, -0.14f, 1.66f, 0.1f, 0.14f, 1.69f, 0.28f, rgb(15, 15, 18)); break;
    case 12: part(hd, -0.17f, 1.58f, -0.17f, 0.17f, 1.84f, 0.17f, rgb(22, 22, 25)); break;          // SWAT helmet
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
        const float inkD = 60.f - 16.f * g_quality, detD = 42.f - 11.f * g_quality;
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
    static std::vector<Vtx> v; v.clear();
    for (auto &p : list) {
        float dx = p.x - P.x, dz = p.z - P.z;
        if (dx * dx + dz * dz > 130 * 130) continue;
        if (!cull::sphere(p.x - 0.9f, p.y, p.z - 0.75f, 1.4f)) continue;
        float cx = p.x - 0.9f, cz = p.z - 0.75f, y = world::height(cx, cz) + 0.17f, r = 0.9f;
        static float cs[9], sn[9]; static bool init = false;   // the octagon's corners, once
        if (!init) { for (int i = 0; i <= 8; i++) { cs[i] = cosf(i * PI / 4); sn[i] = sinf(i * PI / 4); } init = true; }
        for (int i = 0; i < 8; i++) {
            v.push_back({cx, y, cz, 0, 0, 10, 8, 30, 100});
            v.push_back({cx + cs[i] * r, y, cz + sn[i] * r, 0, 0, 10, 8, 30, 100});
            v.push_back({cx + cs[i + 1] * r, y, cz + sn[i + 1] * r, 0, 0, 10, 8, 30, 100});
        }
    }
    drawArrays(v.data(), (int)v.size());
}
}
