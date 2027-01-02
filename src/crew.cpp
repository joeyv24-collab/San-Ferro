// The crew: three playable characters. Neato and Nyx are sisters; Val dances where they work. One model each, and Val's is on loan (val.mdl)
// till hers is finished.
// D-PAD RIGHT stops time and opens the crew wheel (wheels.cpp): switch to them, follow / wait, drive, rob, fight, bags.
// Partners read the situation: they follow, ride along, cover the clerk while you crack the safe, pin
// down runners, shoot back at cops and guards, and get downed instead of dying - reach them in time.
// Each character carries their own bags; whoever gets busted or wasted loses only theirs.
#include "game.h"
#include "world.h"
#include "hud.h"
#include "texts.h"
#include "errands.h"
#include "audio.h"
#include "kit.h"
#include "act.h"
#include "home.h"
#include "stage.h"
#include "town.h"
#include "citymap.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>
#include <vector>

namespace crew {
enum { M_FOLLOW, M_WAIT, M_GUARD, M_LEAVE, M_DRIVER, M_BOARD, M_DISTRACT, M_LOOT, M_FETCH };
struct Member {
    const char *name; RGB col, tint;
    bool inWorld = false; int mode = M_FOLLOW;
    Player p; weapons::Inventory inv; float wetT = 0;
    bool inCar = false; uint32_t carId = 0;
    float downT = 0, fireT = 0, stuckT = 0, waitX = 0, waitZ = 0, aimT = 0;
    int slot = 0;
    bool driving = false; uint32_t boardId = 0; float boardT = 0; bool rooted = false; bool ordered = false;   // rooted: a job needs her to stay exactly there
    int short_ = 0; bool meetUp = false;      // driving over to meet you: park, get out, tag along
    bool convoy = false;      // no room on the back: she's on her own bike, right behind you
    bool chauffeur = false;   // YOU DRIVE: they drive, you ride (to your waypoint, or home)
    float rode = 0, leftT = 0; bool there = false;   // the lift so far: how long you've been in it, how long since you got out, and whether it got you where you were going
    float hurryT = 0, distractT = 0, meetT = 0; bool here = false; float toldT = 0;   // here: she's told you the car's outside
    float detour = 0, detourT = 0;   // walking round an obstacle: which way (+/-) and for how long
    float calmT = 10, sideT = 0, side = 1;   // seconds since the last fight (callouts, healing up) / stepping out of your line of fire
    float atkT = 0, blindT = 0;               // ATTACK order running / how long since they had a clean shot
    float eta = 0; bool after = false;        // on her way over (seconds until she turns the corner) / coming once her errand's done
    std::vector<V3> path; float pathT = 0; bool boxed = false;   // a walked route round buildings, and when to re-plan it
    int ack = 0; float ackT = 9; bool going = false; float still = 0, pace = -1;   // the order she's just nodded at / keeping up with you
    arms::Mate cut; float bladeT = 0; int edge = 0;                                 // something sharp of her own, while it's out
    float flank = 0, flankT = 0; float fightT = 0, fidget = 8, puff = 0; float helpT = 0; bool post = false; uint32_t tgt = 0; float slowT = 0;                            // getting somebody up / she was sent to that spot / stuck in traffic
    bool hang = false, waved = false; int hangV = 0; float hangT = 0;   // out on her own somewhere, and you've bumped into her
    bool aboard = false; float hopT = 0, hopX = 0, hopY = 0, hopZ = 0;   // hanging off the same cable car as you
    uint32_t bag = 0, noBag = 0; float bagT = 0, reachT = 0;   // a duffel on the ground she's going for / one she's been told to leave, or can't get to
    int lootIdx = -1; float lootT = 0;        // GRAB LOOT: time spent on the current register / case / drawer / trolley
};
static bool holdFire = false;   // HOLD FIRE ON COPS: the crew won't shoot police (keeps the stars from climbing)
bool holdingFire() { return holdFire; }
static float calloutT = 0;   // one shout at a time across the crew
// names/colours are placeholders: rename freely
static Member M[econ::CREW] = {
    {"NEATO", rgb(255, 98, 36), rgb(255, 255, 255)},
    {"NYX", rgb(255, 210, 44), rgb(245, 224, 191)},
    {"VAL",   rgb(190, 150, 255), rgb(245, 224, 191)},
};
static void say(Member &mm, const char *what, float wait = 0) { texts::say(mm.slot, what, wait); }
static void nod(Member &mm, int icon) { mm.ack = icon; mm.ackT = 0; }   // a picture over her head: heard you
// the one you've picked out: they all go for him first
static uint32_t markKey = 0; static float markT = 0; static bool markOrder = false; struct Spot { float x, z, t; int who; }; static Spot spots[econ::CREW];
static Ped *marked() { if (markT <= 0) return 0; for (auto &p : peds::list) if ((uint32_t)p.look == markKey) { if (p.state == PED_DEAD || p.state == PED_DOWN || p.state == PED_HELD) break; return &p; } markT = 0; return 0; }
static bool foe(const Ped &p) { return (p.state == PED_FIGHT && !p.sleepy) || (p.gang >= 0 && p.alert && p.state == PED_GANG) || (p.cop && p.state == PED_COP_CHASE && police::stars() >= 2); }
static int target() {   // who you mean: the one in your sights, or with a sword out, whoever's coming at you
    const int L = lockedPed(); if (L >= 0 || weapons::isGun(weapons::inv.cur)) return L; int b = -1; float bs = 16; for (size_t i = 0; i < peds::list.size(); i++) { const Ped &p = peds::list[i]; if (!foe(p)) continue; const float d = hypotf(p.x - P.x, p.z - P.z), s = d + 4 * fabsf(wrapAngle(atan2f(p.x - P.x, p.z - P.z) - P.h)); if (s < bs) { bs = s; b = (int)i; } } return b;
}
static Ped *pedAt(float x, float z) { Ped *b = 0; float bd = 1.2f; for (auto &p : peds::list) { if (p.state == PED_DEAD || p.state == PED_DOWN) continue; const float d = hypotf(p.x - x, p.z - z); if (d < bd) { bd = d; b = &p; } } return b; }
static int focus = -1;            // the partner last given an order
static float switchT = 0;
static uint32_t lastCar = 0;      // the car you last drove: first pick for a getaway driver

const char *name(int i) { return M[i].name; }

static float dist(float ax, float az, float bx, float bz) { return sqrtf((ax - bx) * (ax - bx) + (az - bz) * (az - bz)); }
static int seats(int type) { return type == CAR_NOBRAKES ? 1 : type == CAR_JETSKI || isBike(type) ? 2 : type == CAR_VELA || type == CAR_ENGINE || type == CAR_RAGAZZA || type == CAR_CROUTON ? 3 : 4; }   // all three of you fit in anything with doors

void init() {
    for (int i = 0; i < econ::CREW; i++) {
        M[i].inWorld = false; M[i].mode = M_FOLLOW; M[i].p = Player(); M[i].inv = weapons::Inventory(); M[i].inCar = false; M[i].downT = 0; M[i].slot = i;
        M[i].inv.ammo[weapons::W_PISTOL] = 120; if (i == 1) M[i].inv.ammo[weapons::W_BAT] = 1; if (i == 2) M[i].inv.ammo[weapons::W_MACHETE] = 1;
    }
    M[econ::who].inWorld = true;
}
static int me() { return econ::who; }
bool partner(int i) { return i != me() && M[i].inWorld; }
uint32_t ridingIn(int i) { return partner(i) && M[i].inCar ? M[i].carId : 0; }

// someone armed of ours standing within r of (x,z) - lets the robbery code treat the room as covered
bool armedPartnerNear(float x, float z, float r) {
    for (int i = 0; i < econ::CREW; i++) if (partner(i) && !M[i].inCar && M[i].downT <= 0 && dist(M[i].p.x, M[i].p.z, x, z) < r) return true;
    return false;
}
int fetching(uint32_t bag) { if (bag) for (int i = 0; i < econ::CREW; i++) if (partner(i) && M[i].mode == M_FETCH && M[i].bag == bag) return i; return -1; }
bool handy(int i) { return i == me() || atHome(i) || (partner(i) && !M[i].inCar && M[i].downT <= 0 && dist(M[i].p.x, M[i].p.z, P.x, P.z) < 25); }
static bool roomy(int i) { return (int)econ::carry[i].size() < econ::MAX_CARRY; }
// what she shoots with: not the launcher, and with a bag in each hand, nothing that needs two of them
static int gunOf(const Member &m) { const int w = m.inv.cur; return weapons::isGun(w) && w != weapons::W_ROCKET && w != weapons::W_FLAME && !(weapons::heavy(w) && econ::carry[m.slot].size() >= 2) ? w : (int)weapons::W_PISTOL; }
int partnerAt(float x, float z, float r) {
    for (int i = 0; i < econ::CREW; i++) if (partner(i) && !M[i].inCar && M[i].downT <= 0 && dist(M[i].p.x, M[i].p.z, x, z) < r) return i;
    return -1;
}

// ---------------------------------------------------------------- summoning / sending home
static void spawnNear(Member &m) {
    // walk in from just off screen, from a sidewalk behind you
    float bx = P.x - sinf(P.h) * 30, bz = P.z - cosf(P.h) * 30, x = bx, z = bz;
    if (!world::nearestCell(bx, bz, world::C_WALK, 40, x, z) && !world::nearestCell(bx, bz, world::C_ROAD, 40, x, z)) { x = P.x; z = P.z; }
    m.p = Player(); m.p.x = x; m.p.z = z; m.p.y = world::height(x, z); m.p.h = atan2f(P.x - x, P.z - z); m.p.health = 100;
    m.inWorld = true; m.mode = M_FOLLOW; m.inCar = false; m.downT = 0;
}
[[maybe_unused]] static void callCrew() {
    int n = 0;
    for (int i = 0; i < econ::CREW; i++) if (i != me() && !M[i].inWorld) { spawnNear(M[i]); n++; }
    for (int i = 0; i < econ::CREW; i++) if (partner(i)) M[i].mode = M_FOLLOW;
    showPopup(n ? "CREW'S ON THE WAY" : "EVERYONE'S ALREADY HERE");
}
// ---------------------------------------------------------------- safehouse rooms (home.cpp)
RGB color(int i) { return M[i < 0 || i >= econ::CREW ? 0 : i].col; }
static int venueOf(int i); static void hangOff(int i); static float stayHome(int i, float min_);
bool atHome(int i) { return i != me() && i >= 0 && i < econ::CREW && !M[i].inWorld && !errands::out(i) && venueOf(i) < 0; }
bool where(int i, float &x, float &z) { if (i < 0 || i >= econ::CREW || !M[i].inWorld) return false; x = M[i].p.x; z = M[i].p.z; return true; }
void sendOut(int i) {   // if she's here she walks off round the corner first
    Member &m = M[i]; if (i == me()) return; hangOff(i); m.eta = 0; m.after = false; if (!m.inWorld) return; if (m.driving) { if (Car *c = carById(m.carId)) { c->ai = AI_NONE; c->hasDriver = false; } m.driving = false; } m.inCar = false; m.mode = M_LEAVE; }
int comeInside(float x, float z) {   // partners right behind you follow you through the door
    int who = 0; for (int i = 0; i < econ::CREW; i++) if (partner(i) && !M[i].inCar && !M[i].hang && M[i].downT <= 0 && !M[i].driving && dist(M[i].p.x, M[i].p.z, x, z) < 25) { M[i].inWorld = false; M[i].mode = M_FOLLOW; M[i].bag = 0; stayHome(i, 200); who |= 1 << i; } return who;
}
void joinFromHome(int i, float x, float z) {
    Member &m = M[i];
    m.p = Player(); m.p.x = x + 1.2f * (i - 1); m.p.z = z + 1.0f; m.p.y = world::height(m.p.x, m.p.z); m.p.health = 100;
    m.inWorld = true; m.inCar = false; m.driving = false; m.mode = M_FOLLOW; m.downT = 0;
}
void seat(int i) { if (i == me() || P.car < 0) return; Member &m = M[i]; if (!m.inWorld) joinFromHome(i, P.x, P.z); m.mode = M_FOLLOW; m.downT = 0; m.driving = false; m.inCar = true; m.carId = cars[P.car].id; }   // straight into the car you're driving
void away(int i) { if (i == me()) return; Member &m = M[i]; if (m.driving) if (Car *c = carById(m.carId)) { c->ai = AI_NONE; c->hasDriver = false; } m.driving = m.inCar = false; m.inWorld = false; m.mode = M_FOLLOW; }   // somewhere else entirely
void hold(bool on) { for (int i = 0; i < econ::CREW; i++) if (partner(i) && !M[i].inCar) { Member &m = M[i]; m.rooted = on; if (on) { m.mode = M_WAIT; m.waitX = m.p.x; m.waitZ = m.p.z; } else if (m.mode == M_WAIT) m.mode = M_FOLLOW; } if (!on) for (auto &m : M) m.rooted = false; }
void gather(float x, float z) { for (int i = 0; i < econ::CREW; i++) if (partner(i)) { Member &m = M[i]; m.inCar = m.driving = false; m.mode = M_FOLLOW; m.downT = 0; m.p.x = x + 1.3f * (i - 1); m.p.z = z + 1.2f; m.p.y = world::height(m.p.x, m.p.z); if (m.p.health < 40) m.p.health = 60; } }
void homeSwap(int t) {
    int o = me(); if (t == o || t < 0 || t >= econ::CREW) return;
    M[o].p = P; M[o].inv = weapons::inv; M[o].inWorld = false; M[o].inCar = false;
    Player np = M[t].p; float hp = np.health > 0 ? np.health : 100;
    P = Player(); P.health = hp;
    weapons::inv = M[t].inv; wallet::switchTo(o, t); econ::who = t; M[t].inWorld = true;
}
void react(int e) { for (int i = 0; i < econ::CREW; i++) if (partner(i) && !M[i].inCar && M[i].downT <= 0 && M[i].p.speed < 0.4f && M[i].calmT > 0.5f && dist(M[i].p.x, M[i].p.z, P.x, P.z) < 14) { M[i].p.emo = e; M[i].p.emoT = 0; } }
void sendHome() { for (int i = 0; i < econ::CREW; i++) if (partner(i)) { M[i].mode = M_LEAVE; M[i].inCar = false; } }
void onRespawn() {   // you went down: the others scatter and lie low at home, bags and all
    for (int i = 0; i < econ::CREW; i++) if (i != me()) { if (!M[i].hang && M[i].inWorld) stayHome(i, 200); hangOff(i); M[i].inWorld = false; M[i].inCar = false; M[i].downT = 0; }
}

// ---------------------------------------------------------------- cars
static uint32_t together = 0;
// With you is where they are unless there's a reason not to be: getting in a car picks up anybody who's near enough to run for it, whatever they were up to
static bool willing(const Member &m) { return !m.inCar && m.downT <= 0 && !m.rooted && (m.mode == M_FOLLOW || m.mode == M_WAIT || m.mode == M_GUARD || m.mode == M_LOOT); }
static int aboard(uint32_t id) { int n = P.car >= 0 && cars[P.car].id == id ? 1 : 0; for (int k = 0; k < econ::CREW; k++) if (k != me() && M[k].inWorld && M[k].inCar && M[k].carId == id) n++; return n; }
bool stillComing(uint32_t id) { for (int k = 0; k < econ::CREW; k++) if (partner(k) && !M[k].inCar && M[k].mode == M_BOARD && M[k].boardId == id && M[k].boardT < (police::stars() > 2 ? 3.5f : 8.f)) return true; return false; }   // whoever's driving holds on for them
static void runFor(Member &m, uint32_t id) { m.mode = M_BOARD; m.boardId = id; m.boardT = 0; m.post = false; m.stuckT = 0; }
void pileIn(uint32_t id) { if (Car *c = carById(id)) for (int i = 0; i < econ::CREW; i++) if (partner(i) && willing(M[i]) && dist(M[i].p.x, M[i].p.z, c->x, c->z) < 45) runFor(M[i], id); }
void boarding(uint32_t id) {   // you've got hold of the door handle: they go for theirs. 0: you changed your mind
    for (int i = 0; i < econ::CREW; i++) {
        Member &m = M[i]; if (!partner(i) || m.downT > 0) continue; Car *c = carById(id ? id : together);
        if (id && m.mode == M_FETCH) { float bx, bz; if (bags::spot(m.bag, bx, bz) && dist(bx, bz, m.p.x, m.p.z) < 3.5f && bags::take(m.bag, econ::carry[i])) audio::bag(true); m.mode = M_FOLLOW; m.bag = 0; }
        if (id) { if (c && willing(m) && dist(m.p.x, m.p.z, c->x, c->z) < 45) runFor(m, id); }
        else if (together && m.mode == M_BOARD && m.boardId == together) m.mode = M_FOLLOW; else if (together && c && P.car < 0 && m.inCar && !m.driving && m.carId == together) m.inCar = false;
    }
    together = id;
}
void onEnterCar(int carIdx) {
    Car &c = cars[carIdx];
    int free = seats(c.type) - 1;
    for (int i = 0; i < econ::CREW && free > 0; i++) {
        Member &m = M[i];
        if (partner(i) && m.inCar && m.carId == c.id) { free--; continue; }   // she beat you to it
        if (!partner(i) || m.inCar || m.downT > 0 || !(willing(m) || (m.mode == M_BOARD && m.boardId == c.id))) continue; const float d = dist(m.p.x, m.p.z, c.x, c.z);
        if (d > 7) { if (d < 45 && m.mode != M_BOARD) runFor(m, c.id); continue; }   // she's on her way, you can see her coming
        m.mode = M_FOLLOW; m.inCar = true; m.carId = c.id; free--;
    }
}
static bool walkable(float x, float z);
void onExitCar() {
    for (int i = 0; i < econ::CREW; i++) {
        Member &m = M[i];
        if (!partner(i) || !m.inCar || m.convoy) continue;   // she's on her own bike: she'll stop when she gets here
        Car *c = carById(m.carId); m.inCar = false;
        if (!c) continue;
        float s = 1.f, W = CAR_TYPES[c->type].wid / 2 + 1.0f; for (int k = 0; k < i; k++) if (partner(k) && dist(M[k].p.x, M[k].p.z, c->x, c->z) < 4) s = P.car < 0 ? 1.f : -1.f;
        m.p.x = c->x - cosf(c->h) * W * s + sinf(c->h) * (m.slot - 1) * 1.2f; m.p.z = c->z + sinf(c->h) * W * s + cosf(c->h) * (m.slot - 1) * 1.2f;
        if (isBoat(c->type)) { const float a0 = P.h + PI + (m.slot - 1) * 1.1f; m.p.x = P.x; m.p.z = P.z; for (int k = 0; k < 12; k++) { const float a = a0 + ((k + 1) / 2) * (k & 1 ? 0.5f : -0.5f), x = P.x + sinf(a) * 1.7f, z = P.z + cosf(a) * 1.7f; if (!world::isWater(x, z) && walkable(x, z)) { m.p.x = x; m.p.z = z; break; } } }   // up onto the pier with you, not over the side
        m.p.y = world::height(m.p.x, m.p.z); m.p.h = c->h;
    }
}

// ---------------------------------------------------------------- swapping
static void stopDriving(Member &m) {
    if (!m.driving) return;
    m.driving = false;
    if (Car *c = carById(m.carId)) { if (c->ai == AI_CREW) { c->ai = AI_NONE; c->hasDriver = false; } }
}
static void swapTo(int t) {
    if (errands::out(t)) { errands::cancel(t); texts::say(econ::who, "NEVER MIND"); } M[t].eta = 0;
    int o = me(); const bool with_ = M[t].inWorld && !M[t].hang;
    Member &old = M[o], &nw = M[t]; float ox, oz; const bool isOut = !nw.inWorld && outAt(t, ox, oz); hangOff(t);
    if (isOut) { nw.p = Player(); nw.p.x = ox; nw.p.z = oz; nw.p.y = world::height(ox, oz); nw.p.health = 100; nw.inWorld = true; nw.inCar = nw.driving = false; nw.mode = M_FOLLOW; }   // wherever she'd got to
    if (!nw.inWorld) {   // they're at home: switch to them there (GTA V-style), the old one carries on
        int h = prop::lastHouse(); if (h < 0 || h >= (int)prop::houses.size()) h = 0;
        nw.p = Player(); nw.p.x = prop::houses[h].x; nw.p.z = prop::houses[h].z + 1; nw.p.y = world::height(nw.p.x, nw.p.z); nw.p.health = 100;
        nw.inWorld = true; nw.inCar = false; nw.driving = false; nw.mode = M_FOLLOW;
    }
    bool sameCar = P.car >= 0 && nw.inCar && carById(nw.carId) == &cars[P.car];
    float fromX = P.x, fromZ = P.z;
    old.p = P; old.inv = weapons::inv;
    if (sameCar) {   // same car: the new one takes the wheel, the old one rides along
        Car &c = cars[P.car];
        old.inCar = true; old.carId = c.id; old.driving = false;
        bool wasPassenger = P.passenger;
        nw.inCar = false;
        Player np = nw.p; np.car = P.car; np.x = P.x; np.z = P.z; np.y = P.y;
        if (!wasPassenger) {   // you were driving: jump into the passenger, the old one keeps the wheel and drives the getaway
            old.driving = true; old.mode = M_DRIVER; old.chauffeur = true;
            c.driven = false; c.hasDriver = true; c.ai = AI_CREW; c.evadeT = 0;
            getawayTarget(c.goX, c.goZ);
            if (ui::waypoint) { c.goX = ui::wpX; c.goZ = ui::wpZ; }
            c.goMode = police::stars() > 0 ? 2 : 3;
            np.passenger = true; P = np;
        } else {               // you were riding: jump into the driver, the old one rides along and shoots
            if (nw.driving) { nw.driving = false; c.ai = AI_NONE; c.hasDriver = false; c.goMode = 0; c.goFast = false; }
            nw.chauffeur = false;
            np.passenger = false; P = np;
            c.driven = true;
        }
    } else {
        if (P.car >= 0 && P.passenger) {   // the old one stays riding in the crew car
            old.inCar = true; old.carId = cars[P.car].id; old.driving = false; old.p.car = -1; old.p.passenger = false;
        } else if (P.car >= 0) {   // the old character parks it and waits beside the car
            Car &c = cars[P.car]; c.driven = false;
            float W = CAR_TYPES[c.type].wid / 2 + 1.0f;
            old.p.x = c.x + cosf(c.h) * W; old.p.z = c.z - sinf(c.h) * W; old.p.y = world::height(old.p.x, old.p.z); old.p.car = -1;
            for (int i = 0; i < econ::CREW; i++) if (partner(i) && M[i].inCar && M[i].carId == c.id && i != t) { M[i].inCar = false; M[i].p.x = old.p.x + 1.5f; M[i].p.z = old.p.z; M[i].mode = M_FOLLOW; }
        }
        P = nw.p; P.car = -1; P.passenger = false; P.bustT = -2.4f;   // somebody's standing right next to her? You get a moment to see it
        if (nw.inCar) {   // they were in a car: take the wheel
            Car *c = carById(nw.carId);
            if (c) {
                if (nw.driving) { c->ai = AI_NONE; c->hasDriver = false; nw.driving = false; }
                for (size_t k = 0; k < cars.size(); k++) if (&cars[k] == c) { P.car = (int)k; c->driven = true; break; }
            }
            nw.inCar = false;
        }
        if (!old.inCar) old.mode = with_ || dist(old.p.x, old.p.z, P.x, P.z) < 150 ? M_FOLLOW : M_WAIT;   // you were together, so you still are
        old.waitX = old.p.x; old.waitZ = old.p.z;
    }
    weapons::inv = nw.inv;
    wallet::switchTo(econ::who, t);
    econ::who = t;
    old.inWorld = true;
    switchT = 0.6f;
    // switching to someone far away and out of sight: the heat stays with the old character
    if (police::stars() > 0 && dist(fromX, fromZ, P.x, P.z) > 150 && !police::copSees(P.x, P.z, 40)) {
        police::reset();
        char b[64]; snprintf(b, sizeof b, "THE HEAT STAYS WITH %s", old.name); showPopup(b);
        old.inWorld = false;   // they lie low
    } else { char b[64]; snprintf(b, sizeof b, "NOW PLAYING: %s ($%d ON HAND)", nw.name, money); showPopup(b); }
}
void debugSwap(int t) { if (t >= 0 && t < econ::CREW && t != me()) swapTo(t); }

// ---------------------------------------------------------------- partner AI
static void partnerFire(Member &m, float tx, float tz, float dt) {
    m.fireT -= dt; if (m.blindT > 0) m.blindT -= dt;
    float h = atan2f(tx - m.p.x, tz - m.p.z);
    m.p.h = h; m.aimT = 0.4f;
    if (m.fireT > 0) return;
    int w = gunOf(m);
    if (!weapons::clearShot(m.p.x, m.p.z, tx, tz, m.p.y + 1.6f)) { m.blindT = 0.7f; m.fireT = 0.15f; return; }   // nothing to hit from here: move (see fighting)
    {   // you're in the way: don't shoot through you - step out to the side instead
        float fx = sinf(h), fz = cosf(h), dx = P.x - m.p.x, dz = P.z - m.p.z, along = dx * fx + dz * fz, side = fabsf(dx * fz - dz * fx);
        float tdist = dist(m.p.x, m.p.z, tx, tz);
        if (P.car < 0 && along > 0 && along < tdist && side < 1.3f) { m.sideT = 0.6f; m.side = (dx * fz - dz * fx) > 0 ? -1.f : 1.f; return; }
    }
    weapons::fire(w, m.p.x, m.p.z, m.p.y + 2.1f, h, weapons::BY_PLAYER, 0, 0.06f);
    m.fireT = w == weapons::W_SMG || w == weapons::W_RIFLE || w == weapons::W_MINIGUN ? 0.25f : w == weapons::W_SHOTGUN || w == weapons::W_MAGNUM ? 1.0f : 0.55f; if (story::upHigh()) m.fireT *= 2.4f;
}
static bool threatAt(float x, float z, float r, float &hx, float &hz) {
    if (rob::hostileNear(x, z, r, hx, hz)) return true;
    if (gangs::hostileNear(x, z, r, hx, hz)) return true;
    if (peds::nearestFighter(x, z, r, hx, hz)) return true;
    if (!holdFire && police::stars() >= 2 && peds::nearestCop(x, z, r, hx, hz)) return true;   // one star: cuffs, not bullets - don't start a shootout
    return false;
}
// whoever's on YOU comes first (they protect you), then whatever's closest to them
static bool hostileNear(Member &m, float r, float &hx, float &hz) {
    if (Ped *q = marked()) if (markOrder && dist(q->x, q->z, P.x, P.z) < 46 && !(holdFire && q->cop)) { hx = q->x; hz = q->z; m.tgt = markKey; return true; }   // the one you pointed at
    const int yours = target(); Ped *b = 0; float bs = 1e9f; const float far_ = m.atkT > 0 ? 34.f : r;   // otherwise they share: not the one you're busy with, not the one she's busy with
    for (size_t i = 0; i < peds::list.size(); i++) {
        Ped &p = peds::list[i]; if (!foe(p) && !(m.atkT > 0 && p.cop && p.state == PED_COP_CHASE && police::stars() > 0)) continue; if (holdFire && p.cop) continue; const float d = dist(p.x, p.z, m.p.x, m.p.z), dp = dist(p.x, p.z, P.x, P.z); if (d > far_ && !(dp < 14 && d < far_ + 8)) continue;
        float s = d * 0.6f + dp * 0.6f + ((int)i == yours ? 11 : 0) - (p.windT > 0 && dp < 4 ? 8 : 0) - ((uint32_t)p.look == m.tgt ? 3 : 0); for (auto &o : M) if (&o != &m && o.inWorld && o.slot != me() && o.tgt == (uint32_t)p.look && o.calmT < 1) s += 7; if (s < bs) { bs = s; b = &p; }
    }
    if (b) { hx = b->x; hz = b->z; m.tgt = (uint32_t)b->look; return true; } m.tgt = 0;
    if (m.atkT > 0 && (threatAt(P.x, P.z, 34, hx, hz) || threatAt(m.p.x, m.p.z, 34, hx, hz))) return true;
    if (dist(m.p.x, m.p.z, P.x, P.z) < r && threatAt(P.x, P.z, 14, hx, hz) && dist(hx, hz, m.p.x, m.p.z) < r + 8) return true;
    return threatAt(m.p.x, m.p.z, r, hx, hz);
}
// cover (CTW gunfights): the far side of the nearest car from the threat
static bool coverSpot(Member &m, float hx, float hz, float &cx, float &cz) {
    float bd = 12 * 12; bool any = false;
    for (auto &c : cars) {
        if (c.wrecked || c.driven || c.hasDriver || c.type == CAR_TRAM || isBoat(c.type) || isBike(c.type)) continue;
        float d2 = (c.x - m.p.x) * (c.x - m.p.x) + (c.z - m.p.z) * (c.z - m.p.z);
        if (d2 > bd) continue;
        float ax = c.x - hx, az = c.z - hz, l = sqrtf(ax * ax + az * az) + 1e-3f;
        if (l < 6) continue;                                   // the threat's right on top of it
        float x = c.x + ax / l * (CAR_TYPES[c.type].wid * 0.5f + 1.3f), z = c.z + az / l * (CAR_TYPES[c.type].wid * 0.5f + 1.3f);
        if (dist(x, z, P.x, P.z) > 18) continue;               // stay with you
        bd = d2; cx = x; cz = z; any = true;
    }
    return any;
}
static void callout(Member &m, float hx, float hz) {   // a shout when trouble starts, so you know where it's coming from
    if (calloutT > 0 || m.calmT < 8) return;
    calloutT = 12;
    const char *what = police::stars() > 0 && peds::nearestCop(hx, hz, 4, hx, hz) ? "COPS" : "TROUBLE";
    const float cy = cameraYaw(), dx = hx - P.x, dz = hz - P.z, right = -dx * cosf(cy) + dz * sinf(cy), up = dx * sinf(cy) + dz * cosf(cy);   // the way it looks from up here
    char b[64]; snprintf(b, sizeof b, "%s: %s %s!", m.name, what, fabsf(right) > fabsf(up) ? right > 0 ? "ON THE RIGHT" : "ON THE LEFT" : up > 0 ? "UP AHEAD" : "BEHIND US");
    showPopup(b);
}
// ---- walking round buildings: A* over a small grid between them and where they're headed, only when the straight line is blocked
static bool walkable(float x, float z) { float px, pz; return !world::collide(x, z, 0.5f, 0.6f, world::height(x, z), px, pz); }
#include "whereabouts.inc"
static float stayHome(int i, float m) { return stayT[i] = std::max(stayT[i], m); }
static bool lineClear(float x0, float z0, float x1, float z1) {
    float d = dist(x0, z0, x1, z1); int n = (int)(d / 0.9f) + 1;
    for (int i = 1; i <= n; i++) { float t = i / (float)n; if (!walkable(x0 + (x1 - x0) * t, z0 + (z1 - z0) * t)) return false; }
    return true;
}
static void plan(Member &m, float tx, float tz) {
    enum { N = 44 }; const float C = 1.4f;
    m.path.clear();
    float d = dist(m.p.x, m.p.z, tx, tz), lim = N * C * 0.36f; if (d > lim) { tx = m.p.x + (tx - m.p.x) / d * lim; tz = m.p.z + (tz - m.p.z) / d * lim; }
    float ox = (m.p.x + tx) / 2 - N * C / 2, oz = (m.p.z + tz) / 2 - N * C / 2;
    static uint8_t st[N * N]; static float g[N * N]; static short from[N * N];   // st: 0 unseen 1 open 2 closed 3 wall
    memset(st, 0, sizeof st);
    static std::vector<std::pair<float, int>> heap; heap.clear();
    auto X = [&](int i) { return ox + (i % N + 0.5f) * C; }; auto Z = [&](int i) { return oz + (i / N + 0.5f) * C; };
    auto H = [&](int i) { return dist(X(i), Z(i), tx, tz); };
    int s = (int)((m.p.z - oz) / C) * N + (int)((m.p.x - ox) / C), best = s; if (s < 0 || s >= N * N) return;
    g[s] = 0; from[s] = -1; st[s] = 1; heap.push_back({-H(s), s}); int seen = 0;
    while (!heap.empty() && seen++ < 900) {
        std::pop_heap(heap.begin(), heap.end()); int c = heap.back().second; heap.pop_back(); if (st[c] == 2) continue; st[c] = 2;
        if (H(c) < H(best)) best = c; if (H(c) < C) break;
        int cx = c % N, cz = c / N;
        for (int k = 0; k < 8; k++) {
            static const int DX8[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DZ8[8] = {0, 0, 1, -1, 1, -1, 1, -1};
            int nx = cx + DX8[k], nz = cz + DZ8[k]; if (nx < 0 || nz < 0 || nx >= N || nz >= N) continue; int n = nz * N + nx;
            if (st[n] >= 2) continue;
            if (st[n] == 0 && !walkable(X(n), Z(n))) { st[n] = 3; continue; }
            if (k > 3 && (st[cz * N + nx] == 3 || st[nz * N + cx] == 3)) continue;   // no cutting corners
            float ng = g[c] + (k > 3 ? 1.414f : 1.f) * C; if (st[n] == 1 && ng >= g[n]) continue;
            g[n] = ng; from[n] = (short)c; st[n] = 1; heap.push_back({-(ng + H(n)), n}); std::push_heap(heap.begin(), heap.end());
        }
    }
    std::vector<V3> raw; for (int c = best; c >= 0; c = from[c]) raw.push_back({X(c), 0, Z(c)});
    for (size_t i = raw.size(); i-- > 0;) m.path.push_back(raw[i]);
}
static void moveTo(Member &m, float tx, float tz, float dt, float arrive = 3.5f) {
    if (m.pathT > 0) m.pathT -= dt;
    // into or out of a store: go through the door, not the wall
    bool targetIn = rob::inActiveRoom(tx, tz), selfIn = rob::inActiveRoom(m.p.x, m.p.z);
    if (targetIn != selfIn) {
        float ox, oz, ix, iz;
        if (rob::doorPoints(ox, oz, ix, iz)) {
            float ax = selfIn ? ix : ox, az = selfIn ? iz : oz, bx = selfIn ? ox : ix, bz = selfIn ? oz : iz;
            float ux = bx - ax, uz = bz - az, l2 = ux * ux + uz * uz + 1e-4f, t = ((m.p.x - ax) * ux + (m.p.z - az) * uz) / l2, off = fabsf((m.p.x - ax) * uz - (m.p.z - az) * ux) / sqrtf(l2);
            if (dist(m.p.x, m.p.z, ax, az) > 1.0f && !(t > 0 && t < 1.3f && off < 0.6f)) { tx = ax; tz = az; } else { tx = bx; tz = bz; }   // lined up with the doorway: keep going, don't turn back on the step
            arrive = 0.3f;
        }
    }
    float dx = tx - m.p.x, dz = tz - m.p.z, d = sqrtf(dx * dx + dz * dz);
    float sp = d > 9 ? 9.0f : d > arrive ? 5.2f : 0; const bool paced = m.pace >= 0;
    if (paced) { sp = m.pace; m.pace = -1; } else if (m.hurryT > 0 && sp > 0) sp = 11.f;
    if (sp <= 0) { m.p.speed = approach(m.p.speed, 0, 20 * dt); return; }
    if (!paced && d > 14 && sp < 10.8f) sp = 10.8f;   // you're sprinting away: they sprint too
    m.p.speed = approach(m.p.speed, sp, 20 * dt);
    if (d > 3 && m.pathT <= 0) {   // is there a wall in the way? then plan a way round it (staggered, never more than ~2 a second)
        m.pathT = 0.45f + 0.1f * m.slot; float l = std::min(d, 14.f);
        m.boxed = !lineClear(m.p.x, m.p.z, m.p.x + dx / d * l, m.p.z + dz / d * l);
        if (m.boxed) plan(m, tx, tz); else m.path.clear();
    }
    if (m.boxed && m.path.size() > 1) {   // head for the furthest corner they can already see
        while (m.path.size() > 1 && (dist(m.p.x, m.p.z, m.path[0].x, m.path[0].z) < 1.0f || lineClear(m.p.x, m.p.z, m.path[1].x, m.path[1].z))) m.path.erase(m.path.begin());
        dx = m.path[0].x - m.p.x; dz = m.path[0].z - m.p.z;
    }
    float want = atan2f(dx, dz);
    // feel round obstacles: probe a body-length ahead; if it's a wall, swing off to one side (and keep to that side a while)
    if (P.car < 0) { const float px = P.x - m.p.x, pz = P.z - m.p.z, pd = sqrtf(px * px + pz * pz), a = wrapAngle(atan2f(px, pz) - want); if (pd < 2.2f && pd < d && fabsf(a) < 0.95f) want += a > 0 ? a - 1.25f : a + 1.25f; }   // round you, not through you
    if (m.detourT > 0) { m.detourT -= dt; want += m.detour; }
    else if (d > 2.f) {
        float px, pz, ahead = 1.4f;
        if (world::collide(m.p.x + sinf(want) * ahead, m.p.z + cosf(want) * ahead, 0.45f, 0.6f, m.p.y, px, pz)) {
            for (float a : {0.7f, 1.4f, 2.1f}) {
                bool l = !world::collide(m.p.x + sinf(want + a) * ahead, m.p.z + cosf(want + a) * ahead, 0.45f, 0.6f, m.p.y, px, pz);
                bool r = !world::collide(m.p.x + sinf(want - a) * ahead, m.p.z + cosf(want - a) * ahead, 0.45f, 0.6f, m.p.y, px, pz);
                if (l || r) { m.detour = (l && r) ? (m.detour >= 0 ? a : -a) : l ? a : -a; m.detourT = 0.6f; want += m.detour; break; }
            }
        }
    }
    m.p.h = wrapAngle(m.p.h + wrapAngle(want - m.p.h) * clampf(10 * dt, 0, 1));
    float ox = m.p.x, oz = m.p.z;
    m.p.x += sinf(want) * m.p.speed * dt; m.p.z += cosf(want) * m.p.speed * dt;
    float px, pz; if (world::collide(m.p.x, m.p.z, 0.45f, 0.6f, m.p.y, px, pz)) { m.p.x += px; m.p.z += pz; }
    // don't stroll through parked cars
    for (auto &c : cars) {
        float ex = c.x - m.p.x, ez = c.z - m.p.z; if (ex * ex + ez * ez > 36) continue;
        float cc[2][2], r; carCircles(c, cc, r);
        for (auto &k : cc) { float qx = m.p.x - k[0], qz = m.p.z - k[1], q2 = qx * qx + qz * qz, rr = r + 0.5f; if (q2 < rr * rr && q2 > 1e-6f) { float q = sqrtf(q2); m.p.x += qx / q * (rr - q); m.p.z += qz / q * (rr - q); } }
    }
    m.p.y = world::height(m.p.x, m.p.z);
    float moved = dist(ox, oz, m.p.x, m.p.z);
    m.stuckT = moved < sp * dt * 0.25f ? m.stuckT + dt : 0;
}
// keeping up with you: your pace, plus whatever closes the gap. She sets off when you do, and stops once, not five times
static float flankOf(Member &m, float fh, float dt) {   // whichever side of you she's already on; with two of them, one each, and no crossing over for the sake of it
    auto lat = [&](const Member &q) { return (q.p.x - P.x) * cosf(fh) - (q.p.z - P.z) * sinf(fh); }; const Member *o = 0; for (auto &q : M) if (&q != &m && q.slot != me() && q.inWorld && q.mode == M_FOLLOW && !q.inCar && q.downT <= 0) o = &q;
    const float mine = lat(m), want = o ? (mine > lat(*o) ? 1.f : -1.f) : mine >= 0 ? 1.f : -1.f; if (m.flank == 0) m.flank = want; if (o && o->flank == m.flank) { m.flank = want; m.flankT = 0; } else if (want != m.flank && (o || fabsf(mine) > 0.8f)) { if ((m.flankT += dt) > 0.7f) { m.flank = want; m.flankT = 0; } } else m.flankT = 0; return m.flank;
}
static void tagAlong(Member &m, float fh, float dt) {
    Player &p = m.p; const float ps = P.car >= 0 ? 0 : P.speed, side = flankOf(m, fh, dt), wide = ps > 8.5f ? 2.3f : ps > 1 ? 2.0f : 1.8f, back = ps > 8.5f ? 1.0f : ps > 1 ? 1.5f : 1.9f;   // flat out they're at your shoulders, where you can see them
    float tx = P.x - sinf(fh) * back + cosf(fh) * side * wide, tz = P.z - cosf(fh) * back - sinf(fh) * side * wide; const float d = dist(p.x, p.z, tx, tz), dp = dist(p.x, p.z, P.x, P.z);
    if (ps < 0.5f && dp < 4.4f && dp > 1.55f && !m.going) { p.speed = approach(p.speed, 0, 22 * dt); return; }   // you've stopped, she's close: that'll do
    m.going = m.going ? d > 0.55f && !(ps < 0.5f && dp < 3.0f && dp > 1.9f) : d > (ps > 0.5f ? 0.9f : 2.2f) || dp < 1.55f; if (!m.going) { p.speed = approach(p.speed, ps > 0.5f ? ps * 0.9f : 0, 22 * dt); if (p.speed < 0.3f) return; }
    const float along = (tx - p.x) * sinf(fh) + (tz - p.z) * cosf(fh); float pace = clampf(ps + (d - 0.35f) * 2.0f, 2.4f, d > 11 ? 13.2f : 11.8f);
    if (ps > 1.5f && along < 0.2f && d < 6) { tx += sinf(fh) * 5; tz += cosf(fh) * 5; pace = clampf(ps * (0.92f + along * 0.12f), 1.6f, 11.f); }   // she's got ahead of herself: ease off, don't turn round
    m.pace = pace; moveTo(m, tx, tz, dt, 0.4f);
}
static float followH = 0;   // the way you're heading (not facing: aiming doesn't send them running round you)
// where the getaway driver waits: on the street outside the store you're robbing, else the road by you
static void pickupPoint(float &x, float &z) {
    float ox, oz, ix, iz;
    if (rob::doorPoints(ox, oz, ix, iz) && (rob::active() || rob::inActiveRoom(P.x, P.z))) {
        float dx = ox - ix, dz = oz - iz, l = sqrtf(dx * dx + dz * dz) + 1e-3f;
        if (world::nearestCell(ox + dx / l * 10, oz + dz / l * 10, world::C_ROAD, 24, x, z)) return;
    }
    if (!world::nearestCell(P.x, P.z, world::C_ROAD, 40, x, z)) { x = P.x; z = P.z; }
}
// once you're in: run for the nearest safehouse you own (or the hospital road if you own none)
void getawayTarget(float &x, float &z) {
    float bd = 1e9f; x = 2640; z = 1720;
    for (auto &h : prop::houses) if (h.owned) { float d = dist(h.x, h.z, P.x, P.z); if (d < bd && d > 60) { bd = d; x = h.x; z = h.z; } }
    float rx, rz; if (world::nearestCell(x, z, world::C_ROAD, 40, rx, rz)) { x = rx; z = rz; }
}
static float marchT[econ::CREW] = {};   // walkin.cpp's got her
void march(int i, float x, float z, float h, float sp) {
    if (i == me() || i < 0 || i >= econ::CREW) return; if (!M[i].inWorld) joinFromHome(i, x, z); Member &m = M[i]; if (m.driving) if (Car *c = carById(m.carId)) { c->ai = AI_NONE; c->hasDriver = false; } hangOff(i); m.driving = m.inCar = false; m.mode = M_FOLLOW; m.downT = m.aimT = 0;
    Player &p = m.p; p.x = x; p.z = z; p.y = world::height(x, z); p.h = h; p.speed = sp; p.walkW = 1; p.emo = -1; p.pose = -1; p.crouch = false; marchT[i] = 0.2f;
}
static void convoyUp(Member &m, int i) {   // you've gone off on something she won't fit on. She's got one of her own, and it was just round the corner
    float x, z; if (!world::nearestCell(m.p.x, m.p.z, world::C_ROAD, 40, x, z) && !world::nearestCell(P.x - sinf(P.h) * 40, P.z - cosf(P.h) * 40, world::C_ROAD, 40, x, z)) return;
    static const int T[3] = {CAR_DONOR, CAR_KNEECAP, CAR_MIDLIFE}, C[3] = {0, 9, 7}; Car c; c.type = P.car >= 0 && isPedal(cars[P.car].type) ? (int)CAR_NOBRAKES : T[i % 3]; c.color = C[i % 3]; c.x = x; c.z = z; c.y = world::height(x, z); c.h = atan2f(P.x - x, P.z - z); c.hasDriver = true; c.ai = AI_CREW; c.lights = true; c.goMode = 0; c.goFast = true; c.prop = 0; c.goX = P.x; c.goZ = P.z;
    const uint32_t id = cars[addCar(c)].id; m.p.x = x; m.p.z = z; m.p.y = c.y; m.inCar = m.driving = m.convoy = true; m.carId = id; m.mode = M_DRIVER; m.meetUp = m.chauffeur = false; m.meetT = 0; static int told = 0; if (told < 2) { told++; say(m, "RIGHT BEHIND YOU"); }
}
static void updatePartner(int i, float dt) {
    Member &m = M[i];
    Player &p = m.p;
    if (marchT[i] > 0) { marchT[i] -= dt; p.idleT += dt; p.animT += dt * (0.6f + p.speed * 0.32f); return; }
    p.idleT += dt; if (m.aimT > 0) m.aimT -= dt;
    if (p.emo >= 0 && ((p.emoT += dt) > emoteLen(p.emo) || p.speed > 0.4f || m.aimT > 0 || m.downT > 0 || m.inCar)) p.emo = -1;
    if (!m.inCar && m.downT <= 0) {   // not a mannequin: gets her breath back, has a laugh when it's over, gets bored
        m.puff = p.speed > 9.5f ? m.puff + dt : std::max(0.f, m.puff - dt * 0.6f); if (p.speed < 0.3f && m.puff > 5) { m.puff = 0; bodyClip(p, "Winded", true); }
        if (m.calmT <= 0) m.fightT += dt; else if (m.calmT > 1.4f && m.fightT > 0) { if (m.fightT > 2.2f && p.speed < 0.4f && p.emo < 0) { static const int WON[4] = {EM_CHEER, EM_LAUGH, EM_FLIP, EM_CHEER}; if (rand() % 3) { p.emo = WON[rand() % 4]; p.emoT = 0; } } m.fightT = 0; }
        if (m.still > m.fidget && p.emo < 0 && m.calmT > 4 && police::stars() == 0 && !P.crouch) { static const int BORED[5] = {EM_CROSS, EM_THINK, EM_CROSS, EM_LAUGH, EM_SHRUG}; p.emo = BORED[rand() % 5]; p.emoT = 0; m.still = 0; m.fidget = 7 + rand() % 9; }
    }
    if (m.inCar && m.driving) {   // getaway driver: bring the car round and wait with the engine running
        Car *c = carById(m.carId);
        if (!c || c->wrecked || c->health <= 0) { m.inCar = false; m.driving = false; m.mode = M_FOLLOW; if (c) { p.x = c->x + 2.5f; p.z = c->z; p.y = world::height(p.x, p.z); } return; }
        p.x = c->x; p.z = c->z; p.y = c->y; p.h = c->h;
        bool riding = P.car >= 0 && &cars[P.car] == c;
        c->goFast = m.hurryT > 0 || c->goFast;
        if (riding) { m.rode += dt; m.leftT = 0; if (c->goMode == 1 && m.rode > 3) m.there = true; else if (c->goMode != 1) m.there = false; }
        else if (m.chauffeur && m.rode > 0.5f && P.car < 0 && police::stars() == 0 && ((m.leftT += dt) > (m.there ? 0.9f : 7.f)) && fabsf(carSpeed(*c)) < 2) {   // lift's over: she gets out as well, and the car's anybody's. One favor, not a career
            stopDriving(m); m.inCar = false; m.mode = M_FOLLOW; m.chauffeur = false; m.rode = m.leftT = 0; m.there = false; const float W = CAR_TYPES[c->type].wid / 2 + 1.0f; p.x = c->x + cosf(c->h) * W; p.z = c->z - sinf(c->h) * W; p.y = world::height(p.x, p.z); bodyClip(p, "CarOut"); return;
        }
        if (m.toldT > 0) m.toldT -= dt; if (riding) m.toldT = 0; if (riding || c->goMode == 0) m.here = false;
        if (m.convoy) {   // keeping up, and off it again when you are
            const float cd = dist(c->x, c->z, P.x, P.z); c->goFast = cd > 22; m.meetT = cd > 90 ? m.meetT + dt : 0; if (P.car < 0 && cd < 26 && fabsf(carSpeed(*c)) < 9) { c->goMode = 1; if (fabsf(carSpeed(*c)) < 1.5f) { m.convoy = false; stopDriving(m); m.inCar = false; m.mode = M_FOLLOW; const float W = CAR_TYPES[c->type].wid / 2 + 1.0f; p.x = c->x + cosf(c->h) * W; p.z = c->z - sinf(c->h) * W; p.y = world::height(p.x, p.z); return; } }
            if (m.mode != M_DRIVER) m.convoy = false; float rx, rz; const float a = cameraYaw() + PI; if (m.meetT > 3.5f && world::nearestCell(P.x + sinf(a) * 40, P.z + cosf(a) * 40, world::C_ROAD, 26, rx, rz)) { m.meetT = 0; c->x = rx; c->z = rz; c->y = world::height(rx, rz); c->h = floorf(atan2f(P.x - rx, P.z - rz) / (PI / 2) + 0.5f) * (PI / 2); c->vx = sinf(c->h) * 12; c->vz = cosf(c->h) * 12; traffic::initLane(*c); }
        }
        if (!riding && !m.meetUp && !m.convoy && c->goMode == 1 && !m.here && dist(c->x, c->z, P.x, P.z) < 50) { m.here = true; m.meetT = 0; if (m.toldT <= 0) { audio::lock(5, c->x, c->z); say(m, m.chauffeur ? "I'M OUTSIDE - HOP IN" : "PARKED UP, ENGINE'S RUNNING"); } m.toldT = 60; }   // once: if you walk off she just follows along
        if (m.meetUp || (m.chauffeur && !riding && c->goMode == 0)) {   // taking the scenic route? cut it short: put them on the road nearby
            m.meetT += dt;
            float rx, rz;
            const float a = cameraYaw() + PI; if (m.meetT > 7 && dist(c->x, c->z, P.x, P.z) > 42 && world::nearestCell(P.x + sinf(a) * 34, P.z + cosf(a) * 34, world::C_ROAD, 26, rx, rz)) {   // just out of shot, behind you
                c->x = rx; c->z = rz; c->y = world::height(rx, rz); c->vx = c->vz = 0; c->h = atan2f(P.x - rx, P.z - rz); m.meetT = 2;
                if (!m.meetUp) { if (++m.short_ > 1) c->goMode = 1; else { const float q = floorf(c->h / (PI / 2) + 0.5f) * (PI / 2), jx = floorf(rx / 96) * 96 + 8, jz = floorf(rz / 96) * 96 + 8; c->h = q; if (fabsf(sinf(q)) > 0.5f) { if (fabsf(rz - jz) < 9) c->z = jz + 4.2f * sinf(q); } else if (fabsf(rx - jx) < 9) c->x = jx - 4.2f * cosf(q); c->vx = sinf(q) * 7; c->vz = cosf(q) * 7; traffic::initLane(*c); } }   // pointing at you down the right side of the street: she does the last of it herself
            }
        }
        const float cd = dist(c->x, c->z, P.x, P.z); m.slowT = fabsf(carSpeed(*c)) < 3 && c->goMode == 0 ? m.slowT + dt : 0; if (m.meetUp) { c->goFast = cd > 40; if (!riding && cd < 48 && (m.slowT > 0.4f || cd < 24)) c->goMode = 1; }   // near enough: she'll run the rest
        if (m.meetUp && c->goMode == 1 && !riding) {   // arrived to meet you: hop out and tag along
            m.meetUp = false; stopDriving(m); m.inCar = false; m.mode = M_FOLLOW;
            float W = CAR_TYPES[c->type].wid / 2 + 1.0f; p.x = c->x + cosf(c->h) * W; p.z = c->z - sinf(c->h) * W; p.y = world::height(p.x, p.z);
            say(m, "IS HERE"); bodyClip(p, "Hail"); { static bool told = false; if (!told) { told = true; showPopup("DPAD RIGHT TWICE: THE OBVIOUS ORDER"); } }
            return;
        }
        if (c->goMode == 4) {   // split up & take: drive off and go home
            if (dist(c->x, c->z, P.x, P.z) > 160) { stopDriving(m); m.inCar = false; m.inWorld = false; c->ai = AI_NONE; }
            return;
        }
        if (!riding && c->goMode != 2 && c->goMode != 3) {
            float tx, tz; pickupPoint(tx, tz);
            if (dist(tx, tz, c->goX, c->goZ) > (P.speed < 1 ? 7.f : 16.f) || (c->goMode == 1 && dist(c->x, c->z, tx, tz) > (P.speed < 1 ? 14.f : 22.f))) { c->goX = tx; c->goZ = tz; c->goMode = 0; }
        }
        if (m.mode != M_DRIVER) {   // given another order: park and get out
            stopDriving(m); m.inCar = false;
            float W = CAR_TYPES[c->type].wid / 2 + 1.0f; p.x = c->x + cosf(c->h) * W; p.z = c->z - sinf(c->h) * W; p.y = world::height(p.x, p.z);
        }
        return;
    }
    if (m.mode == M_DRIVER && !m.inCar) {   // find wheels: the car you last drove, or anything empty nearby
        Car *best = carById(lastCar);
        if (best && (best->wrecked || isBike(best->type) || best->hasDriver || best->driven || dist(best->x, best->z, p.x, p.z) > 80)) best = 0;
        if (!best) { float bd = 60; for (auto &c : cars) { if (c.wrecked || c.hasDriver || c.driven || c.cop || c.type == CAR_ENGINE || isBike(c.type) || isBoat(c.type)) continue; float d = dist(c.x, c.z, p.x, p.z); if (d < bd) { bd = d; best = &c; } } }
        if (!best) {   // nothing to borrow nearby: they turn up in their own ride, from just out of sight
            float bx = P.x - sinf(P.h) * 70, bz = P.z - cosf(P.h) * 70, x, z;
            if (!world::nearestCell(bx, bz, world::C_ROAD, 40, x, z) && !world::nearestCell(P.x, P.z, world::C_ROAD, 90, x, z)) { m.mode = M_FOLLOW; return; }
            Car c; c.type = (i % 2) ? CAR_FEROCE : CAR_PICO; c.color = 3 + i; c.x = x; c.z = z; c.y = world::height(x, z);
            c.h = atan2f(P.x - x, P.z - z);
            int idx = addCar(c); best = &cars[idx];
            p.x = x; p.z = z; p.y = c.y;
        }
        moveTo(m, best->x, best->z, dt, 2.0f);
        if (dist(p.x, p.z, best->x, best->z) < 3.2f) {
            m.inCar = true; m.driving = true; m.carId = best->id;
            best->hasDriver = true; best->ai = AI_CREW; best->lights = true; best->goMode = 0;
            pickupPoint(best->goX, best->goZ);
            say(m, "IS BRINGING THE CAR");
        }
        p.walkW = approach(p.walkW, clampf(p.speed / 3.f, 0, 1), 6 * dt); p.animT += dt * (0.6f + p.speed * 0.32f);
        return;
    }
    if (m.mode == M_BOARD && !m.inCar) {   // everyone in: run for the car
        Car *c = carById(m.boardId);
        if (!c || c->wrecked) { m.mode = M_FOLLOW; }
        else {
            const float W = CAR_TYPES[c->type].wid / 2 + 0.9f, sd = m.boardId == together ? -1.f : (p.x - c->x) * cosf(c->h) - (p.z - c->z) * sinf(c->h) > 0 ? 1.f : -1.f, gx = c->x + cosf(c->h) * W * sd, gz = c->z - sinf(c->h) * W * sd;   // her door, not the middle of the bonnet
            m.boardT += dt; const float off_ = dist(p.x, p.z, c->x, c->z); m.hurryT = std::max(m.hurryT, 0.3f); moveTo(m, gx, gz, dt, 0.5f);
            if (m.boardT > 9 || off_ > 60 || aboard(c->id) >= seats(c->type)) { m.mode = M_FOLLOW; return; }
            if (dist(p.x, p.z, gx, gz) < 1.7f || (m.stuckT > 0.8f && off_ < 5) || (sd < 0 && dist(p.x, p.z, c->x, c->z) < 3.2f && (p.x - c->x) * cosf(c->h) - (p.z - c->z) * sinf(c->h) < 0)) {
                int used = (P.car >= 0 && &cars[P.car] == c) ? 1 : 0;
                for (int k = 0; k < econ::CREW; k++) if (partner(k) && M[k].inCar && M[k].carId == c->id) used++;
                if (used < seats(c->type)) { m.inCar = true; m.carId = c->id; }
                m.mode = M_FOLLOW;
            }
            p.walkW = approach(p.walkW, clampf(p.speed / 3.f, 0, 1), 6 * dt); p.animT += dt * (0.6f + p.speed * 0.32f);
            return;
        }
    }
    if (m.inCar) {   // riding along: follow the car, lean out and shoot at cops
        Car *c = carById(m.carId);
        if (!c || c->wrecked) { m.inCar = false; if (c) { p.x = c->x + 2; p.z = c->z; } return; }
        p.x = c->x; p.z = c->z; p.y = c->y;
        float hx, hz;
        Ped *mk = marked(); if (mk && !(holdFire && mk->cop) && dist(mk->x, mk->z, c->x, c->z) < 34 && (markOrder || foe(*mk))) { hx = mk->x; hz = mk->z; } else mk = 0;
        if (mk || (!holdFire && police::stars() >= 2 && peds::nearestCop(c->x, c->z, 30, hx, hz)) || gangs::hostileNear(c->x, c->z, 30, hx, hz)) {
            m.fireT -= dt;
            if (m.fireT <= 0) { float h = atan2f(hx - c->x, hz - c->z); weapons::fire(weapons::W_PISTOL, c->x, c->z, c->y + 1.6f, h, weapons::BY_PLAYER, c->id, 0.1f); m.fireT = 0.8f; }
        }
        return;
    }
    if (world::isWater(p.x, p.z) && p.y < 3) { m.wetT += dt; float x, z; if (m.wetT > 0.3f && (world::nearestCell(p.x, p.z, world::C_WALK, 60, x, z) || world::nearestCell(p.x, p.z, world::C_WALK, 600, x, z))) { p.x = x; p.z = z; p.y = world::height(x, z); m.wetT = 0; if (m.downT <= 0) say(m, "I'M SOAKED"); } } else m.wetT = 0;   // her boat's gone from under her
    if (m.downT > 0) {
        m.downT -= dt;
        if (m.downT <= 0) {
            char b[80]; const int left = (int)econ::carry[i].size(); snprintf(b, sizeof b, left ? "%s WAS TAKEN TO HOSPITAL (-$150). HER BAG%s STILL THERE" : "%s WAS TAKEN TO HOSPITAL (-$150)", m.name, left > 1 ? "S ARE" : "'S"); showPopup(b);
            ledger::tag(ledger::TROUBLE); wallet::charge(150); bags::dropAll(p.x, p.z, econ::carry[i], i);   // the same as yours: where she fell, for a day
            m.inWorld = false;
        }
        return;
    }
    for (int k = 0; k < econ::CREW; k++) if (k != i && k != me() && M[k].inWorld && M[k].downT > 0 && !M[k].inCar && (m.mode == M_FOLLOW || m.mode == M_LOOT || (m.mode == M_WAIT && dist(p.x, p.z, M[k].p.x, M[k].p.z) < 22))) {   // one of us is on the floor
        Member &q = M[k]; const float d = dist(p.x, p.z, q.p.x, q.p.z), mine = dist(P.x, P.z, q.p.x, q.p.z); float hx, hz; float rk; reviveTime(rk); if (d > 42 || (mine < 2.2f && P.car < 0 && (rk > 0 || q.downT > 26)) || (d > 2 && threatAt(p.x, p.z, 7, hx, hz))) break;   // unless you've got it, or somebody's in the way
        if (m.ack != IC_FOLLOW || m.ackT > 4) nod(m, IC_FOLLOW); m.aimT = 0; if (d > 1.5f) { m.helpT = 0; m.pace = 11.6f; moveTo(m, q.p.x, q.p.z, dt, 1.2f); }
        else { p.speed = approach(p.speed, 0, 30 * dt); p.h = atan2f(q.p.x - p.x, q.p.z - p.z); if (m.helpT <= 0) bodyClip(p, "HelpUp", true); if ((m.helpT += dt) > 2.0f) { m.helpT = 0; q.downT = 0; q.p.health = 50; q.calmT = 0; say(m, "UP YOU GET"); } }
        p.walkW = approach(p.walkW, clampf(p.speed / 3.f, 0, 1), 6 * dt); p.animT += dt * (0.6f + p.speed * 0.32f); return;
    }
    if (m.hurryT > 0) m.hurryT -= dt; if (m.bladeT > 0) m.bladeT -= dt; if (m.edge && arms::mate(p, m.edge, m.cut, dt, false)) m.bladeT = std::max(m.bladeT, 1.5f); p.squared = m.bladeT > 0.6f;
    if (m.atkT > 0 && (m.atkT -= dt) <= 0) m.atkT = 0;
    if (m.mode == M_LOOT) {   // GRAB LOOT (GTA 6): they work the place themselves and fill their own bags
        float lx, lz; int kind, idx;
        char b[80];
        static float waitT[econ::CREW]; int hers = -1; for (int k = 0; k < econ::CREW; k++) if (k != i && partner(k) && M[k].mode == M_LOOT) hers = M[k].lootIdx;
        if (!rob::crewLootSpot(p.x, p.z, lx, lz, kind, idx) && !gangs::crewLootSpot(p.x, p.z, lx, lz, kind, idx, hers)) {
            float wx, wz;
            if (rob::active() && econ::carry[i].empty() && (waitT[i] += dt) < 30 && rob::crewWaitSpot(wx, wz)) {   // nothing out yet: hover by the counter for it
                if (waitT[i] < dt * 1.5f) { say(m, "WAITING ON THE CASH"); }
                float hx, hz;
                if (hostileNear(m, 12, hx, hz)) partnerFire(m, hx, hz, dt);
                else if (dist(p.x, p.z, wx, wz) > 2.2f) moveTo(m, wx, wz, dt, 0.6f);
                else p.speed = approach(p.speed, 0, 20 * dt);
                return;
            }
            waitT[i] = 0;
            m.mode = M_FOLLOW; say(m, rob::active() ? "NOTHING LEFT I CAN GRAB" : gangs::safeLeft() ? "THE SAFE'S YOURS" : "JOB'S OVER - RIGHT BEHIND YOU"); return;
        }
        waitT[i] = 0;
        float hx, hz;
        if (hostileNear(m, kind >= 10 ? 18.f : 7.f, hx, hz)) { p.speed = approach(p.speed, 0, 20 * dt); partnerFire(m, hx, hz, dt); m.lootT = 0; return; }   // someone right on them first
        m.lootIdx = kind >= 10 ? idx : -1; const float ld = dist(p.x, p.z, lx, lz);
        if (ld > (kind >= 10 ? 1.6f : 1.3f) && !(kind >= 10 && ld < 3 && m.stuckT > 0.35f)) { moveTo(m, lx, lz, dt, 0.9f); m.lootT = 0; return; }   // it's on a table: near enough
        p.speed = approach(p.speed, 0, 20 * dt); p.h = wrapAngle(p.h + wrapAngle(atan2f(lx - p.x, lz - p.z) - p.h) * clampf(10 * dt, 0, 1));
        m.lootT += dt; m.aimT = 0;
        if (m.lootT < dt * 1.5f) bodyClip(p, "Pickup");
        if (m.lootT >= (kind >= 10 ? 1.6f : rob::crewLootTime(kind))) {
            m.lootT = 0;
            char w[48];
            if (kind >= 10 ? gangs::crewTake(kind, idx, econ::carry[i], w, sizeof w) : rob::crewTake(kind, idx, econ::carry[i], w, sizeof w)) { say(m, w); audio::bag(true); }
            else { m.mode = M_FOLLOW; say(m, "MY BAGS ARE FULL"); }
        }
        return;
    }
    if (act::riding() && m.mode == M_FOLLOW) {   // you've hopped on a cable car: so does she, and hangs on
        int n = 1; for (int k = 0; k < i; k++) if (partner(k) && !M[k].inCar && M[k].mode == M_FOLLOW && !M[k].hang) n++; float x, y, z, h, side; if (n < 3 && cable::spot(n, x, y, z, h, side)) {
            if (!m.aboard && (dist(p.x, p.z, x, z) < 2.6f || cable::alongside(p.x, p.z, 2.4f))) { m.aboard = true;   // anywhere along it will do: then along the board to her pole
                m.hopT = 0; m.hopX = p.x; m.hopY = p.y; m.hopZ = p.z; }
            if (m.aboard) { m.hopT += dt; const float k = smooth(clampf(m.hopT / 0.45f, 0, 1)); float ox, oz; cable::moved(ox, oz); m.hopX += ox; m.hopZ += oz; p.x = lerpf(m.hopX, x, k); p.z = lerpf(m.hopZ, z, k); p.y = lerpf(m.hopY, y, k) + sinf(k * PI) * 0.35f; p.speed = 0; p.walkW = 0; float hx, hz; if (police::stars() > 0 && !holdFire && hostileNear(m, 24, hx, hz)) { p.pose = -1; partnerFire(m, hx, hz, dt); } else { p.h = h; p.pose = homeClip(side > 0 ? HA_RIDE : HA_RIDER); p.poseT = m.hopT + i * 0.7f; } return; }
            m.pace = 12.5f; moveTo(m, x, z, dt, 0.4f); p.walkW = approach(p.walkW, clampf(p.speed / 3.f, 0, 1), 6 * dt); p.animT += dt * (0.6f + p.speed * 0.32f); return; }
    }
    if (m.aboard) { m.aboard = false; p.pose = -1; float px, pz; const float a = atan2f(P.x - p.x, P.z - p.z); for (float r = 0; r < 4; r += 0.8f) { px = p.x + sinf(a) * r; pz = p.z + cosf(a) * r; if (walkable(px, pz)) { p.x = px; p.z = pz; break; } } p.y = world::height(p.x, p.z); }   // your stop
    if (m.mode == M_FETCH) {   // there's a bag on the ground and she's got a hand free
        float bx, bz, hx, hz; m.bagT += dt; m.aimT = 0; auto done = [&]() { m.mode = M_FOLLOW; m.bag = 0; m.reachT = 0; };
        if (!roomy(i) || !bags::spot(m.bag, bx, bz)) { done(); return; }   // you got there first
        if (hostileNear(m, 10, hx, hz)) { p.speed = approach(p.speed, 0, 20 * dt); partnerFire(m, hx, hz, dt); m.reachT = 0; m.bagT -= dt; return; }
        const float d = dist(p.x, p.z, bx, bz); if (m.bagT > 14 || dist(P.x, P.z, bx, bz) > 70) { m.noBag = m.bag; done(); say(m, "CAN'T GET THE BAG"); return; }
        if (d > 1.15f && !(d < 2.6f && m.stuckT > 0.5f)) { m.pace = clampf(d * 2.6f, 4.f, 10.f); moveTo(m, bx, bz, dt, 0.8f); m.reachT = 0; }
        else {
            p.speed = approach(p.speed, 0, 40 * dt); p.h = wrapAngle(p.h + wrapAngle(atan2f(bx - p.x, bz - p.z) - p.h) * clampf(14 * dt, 0, 1)); if (m.reachT <= 0) bodyClip(p, "Pickup");
            if ((m.reachT += dt) > 0.30f) {
                const bool yours = bags::whose(m.bag) == me(); if (bags::take(m.bag, econ::carry[i])) { if (dist(p.x, p.z, P.x, P.z) < 45) audio::bag(true); nod(m, IC_BAG); say(m, !roomy(i) ? "BOTH HANDS FULL" : yours ? "GOT YOUR BAG" : "GOT THE BAG"); } done(); m.noBag = 0;
                if (roomy(i)) if (const uint32_t next = bags::nearest(p.x, p.z, 12)) { m.mode = M_FETCH; m.bag = next; m.bagT = 0; }   // and the other one, while she's here
            }
        }
        p.walkW = approach(p.walkW, clampf(p.speed / 3.f, 0, 1), 6 * dt); p.animT += dt * (0.6f + p.speed * 0.32f); return;
    }
    if (m.mode == M_DISTRACT) {   // drawing the cops off: sprint away, then vanish and lie low
        m.distractT += dt; m.hurryT = 1;
        float ax = p.x - P.x, az = p.z - P.z, l = sqrtf(ax * ax + az * az) + 1e-3f;
        moveTo(m, p.x + ax / l * 40, p.z + az / l * 40, dt, 0.5f);
        if (m.distractT > 14 || l > 120) {
            m.inWorld = false; m.mode = M_FOLLOW;
            char b[64];
            if (rand() % 4 == 0) { snprintf(b, sizeof b, "%s GOT PICKED UP - BAIL $400, BAGS SEIZED", m.name); ledger::tag(ledger::TROUBLE); wallet::charge(400); econ::carry[i].clear(); }
            else snprintf(b, sizeof b, "%s SHOOK THEM - LYING LOW AT HOME", m.name);
            showPopup(b);
        }
        p.walkW = approach(p.walkW, clampf(p.speed / 3.f, 0, 1), 6 * dt); p.animT += dt * (0.6f + p.speed * 0.32f);
        return;
    }
    // what's going on?
    float hx, hz;
    bool robbingHere = rob::active() && (rob::inActiveRoom(p.x, p.z) || rob::inActiveRoom(P.x, P.z)) && m.mode != M_WAIT;
    float cx, cz, ch;
    if (robbingHere && rob::coverSpot(i, cx, cz, ch)) {   // hold the room: stand by the door covering the staff
        moveTo(m, cx, cz, dt, 0.35f);
        if (dist(p.x, p.z, cx, cz) < 1.2f) { p.h = ch; m.aimT = 0.4f; }
        if (hostileNear(m, 20, hx, hz)) partnerFire(m, hx, hz, dt);
    } else if (m.mode == M_LEAVE) {
        moveTo(m, p.x + sinf(p.h) * 20, p.z + cosf(p.h) * 20, dt);
        float dx = p.x - P.x, dz = p.z - P.z;
        if (dx * dx + dz * dz > 60 * 60) { m.inWorld = false; stayHome(i, 150); }
    } else {
        float tx, tz;
        if (m.mode == M_FOLLOW && P.car >= 0 && dist(p.x, p.z, P.x, P.z) > 45) { p.speed = 0; return; }   // no room in there: she waits, and turns up when you get out
        if (m.mode == M_FOLLOW) {   // a step behind and to the side, each in their own slot
            float side = (m.slot % 2) ? 1.6f : -1.6f, fh = followH;
            tx = P.x - sinf(fh) * 2.6f + cosf(fh) * side; tz = P.z - cosf(fh) * 2.6f - sinf(fh) * side;
            if (dist(p.x, p.z, P.x, P.z) < 4.5f && P.speed < 0.5f) { tx = p.x; tz = p.z; }   // you've stopped and they're close: stay put
        } else { tx = m.waitX; tz = m.waitZ; }
        bool fighting = (m.mode != M_WAIT || police::stars() > 0) && !m.hang && hostileNear(m, m.mode == M_GUARD ? 30.f : 24.f, hx, hz);
        if (fighting) {
            callout(m, hx, hz); if (m.calmT > 0.3f && peds::unarmedFighterAt(hx, hz)) m.fireT = std::max(m.fireT, 0.6f); m.calmT = 0;   // a beat to see what is going on
            float cx2, cz2; Ped *q = pedAt(hx, hz); const int mine = weapons::kind(weapons::inv.cur); const bool gun = q && (q->cop || q->armed || (q->gang >= 0 && weapons::isGun(q->weapon))), up = q && q->foe == 3 && q->roofY > 0, close = q && dist(p.x, p.z, hx, hz) < (mine == weapons::K_BLADE ? 15.f : 7.f);
            const bool fists = peds::unarmedFighterAt(hx, hz) && mine != weapons::K_BLADE, steel = !fists && q && !up && close && (mine == weapons::K_BLADE || !gun) && m.mode != M_WAIT && p.health > 30;   // you've got a sword out, so she has too
            if (steel) {
                if (!m.edge || m.inv.ammo[m.edge] <= 0) { static const int FAV[3] = {weapons::W_KATANA, weapons::W_BAT, weapons::W_MACHETE}; m.edge = weapons::kind(m.inv.cur) == weapons::K_BLADE && m.inv.cur != weapons::W_SAW ? m.inv.cur : m.inv.ammo[FAV[i % 3]] > 0 ? FAV[i % 3] : (int)weapons::W_KATANA; } if (m.bladeT <= 0) { audio::blade(6, p.x, p.z); }
                m.bladeT = 2.5f; m.aimT = 0; const float d = dist(p.x, p.z, hx, hz), reach = arms::bladeReach(m.edge); float ax = hx, az = hz; if (q->foe == 2 && q->shieldT <= 0) { ax -= sinf(q->h) * 1.8f; az -= cosf(q->h) * 1.8f; }   // round the back of a shield
                if (d > reach * 0.72f || (q->foe == 2 && dist(p.x, p.z, ax, az) > 1.6f)) { m.pace = clampf(d * 3.2f, 6.f, 12.2f); moveTo(m, ax, az, dt, 0.8f); } else { p.speed = approach(p.speed, 0, 40 * dt); p.h = wrapAngle(p.h + wrapAngle(atan2f(hx - p.x, hz - p.z) - p.h) * clampf(18 * dt, 0, 1)); }
                if (d < reach + 0.6f && fabsf(wrapAngle(atan2f(hx - p.x, hz - p.z) - p.h)) < 0.9f && m.fireT <= 0) { arms::mate(p, m.edge, m.cut, 0, true); m.fireT = 0.34f; } m.fireT -= dt;
            } else if (fists) {}   // no ducking behind cars from somebody with no gun
            else if (m.sideT > 0) {   // stepping out of your line of fire
                m.sideT -= dt; float a = atan2f(hx - p.x, hz - p.z) + m.side * PI / 2;
                moveTo(m, p.x + sinf(a) * 3, p.z + cosf(a) * 3, dt, 0.3f);
            } else if (m.atkT <= 0 && m.mode == M_FOLLOW && dist(p.x, p.z, tx, tz) > 12) moveTo(m, tx, tz, dt);
            else if (m.blindT > 0 && m.mode != M_WAIT && dist(p.x, p.z, hx, hz) > 4) moveTo(m, hx, hz, dt, 3.f);          // can't see them from here: come round for a shot
            else if (m.atkT > 0 && p.health > 35 && dist(p.x, p.z, hx, hz) > 13) { m.hurryT = std::max(m.hurryT, 0.2f); moveTo(m, hx, hz, dt, 11.f); }   // ATTACK: push up
            else if (p.health < 35 && m.mode == M_FOLLOW && dist(p.x, p.z, P.x, P.z) > 5) moveTo(m, P.x - (hx - P.x) * 0.15f, P.z - (hz - P.z) * 0.15f, dt, 2.f);   // hurt: fall back behind you
            else if (m.mode != M_WAIT && coverSpot(m, hx, hz, cx2, cz2) && dist(p.x, p.z, cx2, cz2) > 0.8f) moveTo(m, cx2, cz2, dt, 0.4f);   // into cover behind a car
            else p.speed = approach(p.speed, 0, 20 * dt);
            if (steel) {} else if (fists) {   // a civilian throwing punches: they step in and floor him, no shooting
                if (dist(p.x, p.z, hx, hz) > 2.3f) { m.hurryT = std::max(m.hurryT, 0.2f); moveTo(m, hx, hz, dt, 1.2f); }
                else if (m.fireT <= 0) { p.h = atan2f(hx - p.x, hz - p.z); p.punchN++; p.punchKind = 2; p.punchT = 0.4f; if (peds::subdue(p.x, p.z)) audio::strike(peds::HIT_FLOOR, 2, p.x, p.z); m.fireT = 0.8f; }
                m.fireT -= dt;
            } else partnerFire(m, hx, hz, dt);
        }
        else {
            m.calmT += dt; if (m.mode == M_FOLLOW && P.car < 0) tagAlong(m, followH, dt); else moveTo(m, tx, tz, dt, m.mode == M_WAIT ? 0.6f : 3.5f);
            m.still = p.speed < 0.2f ? m.still + dt : 0; if (m.still > 0.9f && m.calmT > 1) { const float side = m.flank == 0 ? 1.f : m.flank, w = m.mode == M_WAIT ? p.h : P.h + side * 0.75f; p.h = wrapAngle(p.h + wrapAngle(w - p.h) * clampf(2.2f * dt, 0, 1)); }   // stood with you, watching the other way
        }
        if (m.calmT > 6 && p.health < 100) p.health = std::min(100.f, p.health + 5 * dt);   // patch themselves up between fights
        if (m.mode == M_FOLLOW && P.car >= 0 && !m.rooted) { Car &c = cars[P.car]; if (!isBoat(c.type) && c.type != CAR_TRAM && !c.wrecked && fabsf(carSpeed(c)) < 4.5f && dist(p.x, p.z, c.x, c.z) < 26 && aboard(c.id) < seats(c.type)) runFor(m, c.id); else if (isBike(c.type) && !P.passenger && police::stars() < 9 && aboard(c.id) >= seats(c.type) && dist(p.x, p.z, c.x, c.z) > 27 && m.downT <= 0) { convoyUp(m, i); if (m.inCar) return; } }
        if ((m.mode == M_WAIT || m.mode == M_GUARD) && !m.rooted && dist(p.x, p.z, P.x, P.z) > 65 && P.downT <= 0) { m.mode = M_FOLLOW; m.post = false; say(m, "RIGHT BEHIND YOU"); }   // you've gone. So she has too
        // lost: catch up out of sight
        if (m.mode == M_FOLLOW && (dist(p.x, p.z, P.x, P.z) > 55 || m.stuckT > 2.2f)) {   // reappear behind you, just off screen
            if (getenv("SF_LOG")) printf("LAGGED %d d %.0f stuck %.1f at %.0f %.0f you %.0f %.0f\n", i, dist(p.x, p.z, P.x, P.z), m.stuckT, p.x, p.z, P.x, P.z);
            float x, z; if (world::nearestCell(P.x - sinf(followH) * 26, P.z - cosf(followH) * 26, world::C_WALK, 20, x, z) ||
                            world::nearestCell(P.x - sinf(followH) * 12, P.z - cosf(followH) * 12, world::C_WALK, 20, x, z)) { p.x = x; p.z = z; p.y = world::height(x, z); }
            m.stuckT = 0;
        }
    }
    // gentle personal space
    float dx = p.x - P.x, dz = p.z - P.z, d = sqrtf(dx * dx + dz * dz);
    if (d < 0.9f && d > 0.01f) { p.x += dx / d * (0.9f - d); p.z += dz / d * (0.9f - d); }
    for (int k = 0; k < econ::CREW; k++) if (k != i && partner(k) && !M[k].inCar && M[k].downT <= 0) { const float ex = p.x - M[k].p.x + (i > k ? 0.01f : -0.01f), ez = p.z - M[k].p.z, e = sqrtf(ex * ex + ez * ez) + 1e-4f; if (e < 1.35f) { const float q = std::min(1.35f - e, 4 * dt); p.x += ex / e * q; p.z += ez / e * q; } }
    p.walkW = approach(p.walkW, clampf(p.speed / 3.f, 0, 1), 6 * dt);
    p.animT += dt * (0.6f + p.speed * 0.32f);
}
// cop / guard bullets: anyone of ours standing in the line of fire can be hit
void shotAt(float x, float z, float h, float range, float dmg) {
    float fx = sinf(h), fz = cosf(h);
    for (int i = 0; i < econ::CREW; i++) {
        Member &m = M[i];
        if (!partner(i) || m.inCar || m.downT > 0) continue;
        float dx = m.p.x - x, dz = m.p.z - z, along = dx * fx + dz * fz, side = fabsf(dx * fz - dz * fx);
        if (along < 0 || along > range || side > 0.7f) continue;
        m.p.health -= dmg * 0.7f;
        fx::blood({m.p.x, m.p.y + 1.5f, m.p.z});
        if (m.p.health <= 0) { m.downT = 30; char b[64]; snprintf(b, sizeof b, "%s IS DOWN - GET TO THEM!", m.name); showPopup(b); }
        return;
    }
}

// ---------------------------------------------------------------- partner menu (GTA 6)
// context for the focused partner decides what the four face buttons do
enum { O_NONE, O_YOU_DRIVE, O_SPLIT_UP, O_DISTRACT, O_MEET_UP, O_PULL_OVER, O_SPEED, O_SPLIT_TAKE, O_HOLD_ROOM, O_GETAWAY, O_WAIT, O_FOLLOW, O_TAKE_WHEEL, O_HAND_BAG,
       O_HOLD_FIRE, O_TAKE_BACK, O_LOOT, O_SWITCH, O_ATTACK, O_TAKE_BAG, O_SELL, O_FETCH };
static bool groupChat = false;   // one message to both of them
static Car *myCar() { return P.car >= 0 ? &cars[P.car] : 0; }
static void pullUp(Member &mm, int i);
static void meetUp(Member &mm, int i) {
    if (mm.inWorld && mm.driving) { Car *pc = carById(mm.carId); if (pc) { pc->goMode = 0; pc->goX = P.x; pc->goZ = P.z; } mm.meetUp = true; say(mm, "TURNING AROUND"); return; }
    if (mm.inWorld && dist(mm.p.x, mm.p.z, P.x, P.z) < 60) { hangOff(i); mm.mode = M_FOLLOW; say(mm, "ON MY WAY"); return; } if (mm.hang) { hangOff(i); mm.inWorld = false; }
    if (errands::out(i)) { mm.after = true; say(mm, "BUSY"); return; }
    if (mm.eta > 0) return; mm.eta = police::stars() > 0 || rob::active() ? 1.6f : 2.2f + i % 2 * 1.6f; say(mm, "PULLING UP NOW");
}
static void pullUp(Member &mm, int i) {   // the last stretch: she drives over from just out of sight
    float bx = P.x - sinf(P.h) * 70, bz = P.z - cosf(P.h) * 70, x, z;
    if (!world::nearestCell(bx, bz, world::C_ROAD, 40, x, z) && !world::nearestCell(P.x, P.z, world::C_ROAD, 90, x, z)) { spawnNear(mm); return; }
    Car c; c.type = (i % 2) ? CAR_FEROCE : CAR_PICO; c.color = 3 + i; c.x = x; c.z = z; c.y = world::height(x, z); c.h = atan2f(P.x - x, P.z - z);
    c.hasDriver = true; c.ai = AI_CREW; c.lights = true; c.goMode = 0;
    float px, pz; if (!world::nearestCell(P.x, P.z, world::C_ROAD, 40, px, pz)) { px = P.x; pz = P.z; }
    c.goX = px; c.goZ = pz;
    int idx = addCar(c);
    mm.p = Player(); mm.p.x = x; mm.p.z = z; mm.p.y = c.y; mm.p.health = 100;
    mm.inWorld = true; mm.inCar = true; mm.driving = true; mm.carId = cars[idx].id; mm.mode = M_DRIVER; mm.meetUp = true; mm.meetT = 0; mm.downT = 0;
}
void backFromErrand(int i) { if (i == me()) return; if (M[i].after) { M[i].after = false; M[i].eta = 6; say(M[i], "PULLING UP NOW", 1.5f); } }
void enterCarFromCrew(int idx);
static int iconOf(int op) { switch (op) { case O_FOLLOW: case O_MEET_UP: case O_HOLD_ROOM: return IC_FOLLOW; case O_WAIT: return IC_WAIT; case O_YOU_DRIVE: case O_TAKE_WHEEL: case O_TAKE_BACK: return IC_WHEEL; case O_GETAWAY: case O_PULL_OVER: return IC_CAR; case O_SPEED: return IC_FAST; case O_LOOT: return IC_LOOT; case O_HOLD_FIRE: return IC_HOLD; case O_SPLIT_UP: case O_DISTRACT: case O_SPLIT_TAKE: return IC_SPLIT; case O_ATTACK: return IC_ATTACK; case O_HAND_BAG: case O_TAKE_BAG: return IC_BAG; } return IC_NONE; }
static void doOption(int f, int op) {
    Member &mm = M[f]; Car *mc = myCar(); nod(mm, iconOf(op)); if (op != O_WAIT && op != O_ATTACK) mm.post = false;
    switch (op) {
    case O_MEET_UP: if (!mm.inWorld && !errands::out(f) && !groupChat) texts::say(econ::who, "HANG"); meetUp(mm, f); break;
    case O_SELL: errands::open(f); break;
    case O_YOU_DRIVE:
        if (!mm.inWorld || dist(mm.p.x, mm.p.z, P.x, P.z) > 60) { bool gone = !mm.inWorld; if (errands::out(f)) { mm.after = true; say(mm, "BUSY"); break; } if (gone) pullUp(mm, f); else meetUp(mm, f); mm.meetUp = false; mm.chauffeur = true; mm.toldT = 0; mm.short_ = 0; say(mm, "COMING TO PICK YOU UP"); break; }
        for (int i = 0; i < econ::CREW; i++) if (partner(i) && i != f && M[i].mode == M_DRIVER) { stopDriving(M[i]); if (!(P.car >= 0 && cars[P.car].id == M[i].carId)) M[i].inCar = false; M[i].mode = M_FOLLOW; }
        if (!mm.driving) mm.inCar = false; mm.meetUp = false; mm.mode = M_DRIVER; mm.chauffeur = true; mm.rode = mm.leftT = 0; mm.there = false; mm.short_ = 0; mm.meetT = 0; say(mm, "I'LL DRIVE - GET IN");
        break;
    case O_TAKE_WHEEL:   // you're driving them: they slide over and take the wheel at speed - you're free to shoot
        if (mc) {
            mc->driven = false; mc->hasDriver = true; mc->ai = AI_CREW; getawayTarget(mc->goX, mc->goZ);
            if (ui::waypoint) { mc->goX = ui::wpX; mc->goZ = ui::wpZ; }
            mc->goMode = police::stars() > 0 ? 2 : 3; mc->evadeT = 0;
            mm.inCar = true; mm.driving = true; mm.carId = mc->id; mm.mode = M_DRIVER; mm.chauffeur = true;
            P.passenger = true; say(mm, police::stars() > 0 ? "I'VE GOT IT - SHOOT!" : "SCOOT OVER");
        }
        break;
    case O_TAKE_BACK:    // they're driving you: back behind the wheel, they ride shotgun (and shoot)
        if (mc) {
            mc->ai = AI_NONE; mc->hasDriver = false; mc->driven = true; mc->goMode = 0; mc->goFast = false;
            mm.driving = false; mm.inCar = true; mm.carId = mc->id; mm.mode = M_FOLLOW; mm.chauffeur = false;
            P.passenger = false; say(mm, "ALL YOURS");
        }
        break;
    case O_HOLD_FIRE:
        holdFire = !holdFire;
        say(mm, holdFire ? "HOLDING FIRE ON THE COPS" : "WEAPONS FREE");
        break;
    case O_LOOT:
        if (mm.mode == M_LOOT) { mm.mode = M_FOLLOW; say(mm, "OKAY, STOPPING"); }
        else { stopDriving(mm); mm.inCar = false; mm.mode = M_LOOT; mm.lootT = 0; say(mm, "ON IT - FILLING MY BAG"); }
        break;
    case O_SPLIT_UP:
        if (mm.inCar && mc && mm.carId == mc->id) { mm.inCar = false; float W = CAR_TYPES[mc->type].wid / 2 + 1; mm.p.x = mc->x - cosf(mc->h) * W; mm.p.z = mc->z + sinf(mc->h) * W; mm.p.y = world::height(mm.p.x, mm.p.z); }
        stopDriving(mm); mm.inCar = false; mm.mode = M_LEAVE; say(mm, "CATCH YOU LATER");
        break;
    case O_DISTRACT: stopDriving(mm); mm.inCar = false; mm.mode = M_DISTRACT; mm.distractT = 0; police::distract(); say(mm, "I'LL DRAW THEM OFF!"); break;
    case O_PULL_OVER: if (mc) { mc->goMode = 1; mc->pullOver = true; mc->goX = mc->x; mc->goZ = mc->z; } say(mm, "PULLING OVER"); break;
    case O_SPEED: if (mc) { if (mc->goMode == 1 && ui::waypoint && dist(mc->x, mc->z, ui::wpX, ui::wpZ) > 20) mc->goMode = 3; mc->goFast = !mc->goFast; say(mm, mc->goFast ? "HOLD ON!" : "EASING OFF"); } break;
    case O_SPLIT_TAKE: {   // you get out, they keep the car and head home
        if (!mc) break;
        int idx = P.car; (void)idx;
        mc->goMode = 4; getawayTarget(mc->goX, mc->goZ);
        P.passenger = false;
        float W = CAR_TYPES[mc->type].wid / 2 + 1.0f;
        P.x = mc->x - cosf(mc->h) * W; P.z = mc->z + sinf(mc->h) * W; P.y = world::height(P.x, P.z); P.car = -1;
        mc->vx *= 0.2f; mc->vz *= 0.2f;
        for (int i = 0; i < econ::CREW; i++) if (partner(i) && i != f && M[i].inCar && M[i].carId == mc->id) { M[i].inCar = false; M[i].p.x = P.x + 1.2f; M[i].p.z = P.z; M[i].mode = M_FOLLOW; }
        say(mm, "SEE YOU AT HOME");
    } break;
    case O_HOLD_ROOM: stopDriving(mm); mm.inCar = false; mm.mode = M_FOLLOW; say(mm, "I'VE GOT THE ROOM"); break;
    case O_GETAWAY:
        for (int i = 0; i < econ::CREW; i++) if (partner(i) && i != f && M[i].mode == M_DRIVER) { stopDriving(M[i]); if (!(P.car >= 0 && cars[P.car].id == M[i].carId)) M[i].inCar = false; M[i].mode = M_FOLLOW; }
        if (!mm.driving) mm.inCar = false; mm.meetUp = false; mm.mode = M_DRIVER; mm.chauffeur = false; say(mm, "I'LL GET THE CAR"); for (int i = 0; i < econ::CREW; i++) if (partner(i) && i != f && !M[i].rooted && (M[i].mode == M_WAIT || M[i].mode == M_GUARD)) M[i].mode = M_FOLLOW;   // the other one sticks with you
        break;
    case O_WAIT: stopDriving(mm); mm.inCar = false; mm.mode = M_WAIT; mm.post = false; mm.waitX = mm.p.x; mm.waitZ = mm.p.z; say(mm, "WAITING HERE"); break;
    case O_FOLLOW: mm.mode = M_FOLLOW; say(mm, "RIGHT BEHIND YOU"); break;
    case O_HAND_BAG: { auto &mine = econ::mine(); if (!roomy(f)) say(mm, "MY HANDS ARE FULL - 2 BAGS MAX"); else if (!mine.empty()) { econ::carry[f].push_back(mine.back()); mine.pop_back(); audio::bag(true); if (P.car < 0) { if (P.speed < 5) bodyClip(P, "DropBag"); bodyClip(mm.p, "Pickup"); } say(mm, roomy(f) ? "GOT YOUR BAG" : "BOTH HANDS FULL"); } } break;
    case O_FETCH: if (mm.mode == M_FETCH) { mm.noBag = mm.bag; mm.bag = 0; mm.mode = M_FOLLOW; say(mm, "LEAVING THE BAG"); } else if (const uint32_t b = bags::nearest(P.x, P.z, 45)) { stopDriving(mm); mm.inCar = false; mm.mode = M_FETCH; mm.bag = b; mm.bagT = 0; mm.noBag = 0; say(mm, "ON THE BAG"); } break;
    case O_TAKE_BAG: { auto &theirs = econ::carry[f]; if (theirs.empty()) break; if ((int)econ::mine().size() >= econ::MAX_CARRY) { showPopup("HANDS FULL - 2 BAGS MAX"); break; } econ::mine().push_back(theirs.back()); theirs.pop_back(); audio::bag(true); if (P.car < 0) { if (P.speed < 5) bodyClip(P, "Pickup"); bodyClip(mm.p, "DropBag"); } say(mm, "ALL YOURS"); } break;
    case O_ATTACK: if (const int L = target(); L >= 0) { markKey = (uint32_t)peds::list[L].look; markT = 25; markOrder = true; } holdFire = false; mm.atkT = 25; mm.blindT = 0; if (mm.mode != M_FOLLOW) { stopDriving(mm); mm.inCar = false; mm.mode = M_FOLLOW; } say(mm, "ON IT - COVER ME"); break;
    default: break;
    }
}
// ---------------------------------------------------------------- the crew wheel's eight orders. Every order keeps its place on
// the wheel, whatever's going on, so your thumb can learn it; the ones that make no sense right now go grey and say why
static bool canSwitch(int f, const char *&why) {
    if (P.downT > 0 || rob::controlsLocked() || rob::hostageHeld()) { why = "NOT RIGHT NOW"; return false; }
    if (M[f].inWorld && M[f].downT > 0) { why = "SHE'S DOWN - GO AND HELP HER UP"; return false; }
    return true;
}
static void slotsFor(int f, WheelSlot *o) {
    Member &mm = M[f]; Car *mc = myCar(); float d = dist(mm.p.x, mm.p.z, P.x, P.z);
    for (int i = 0; i < 8; i++) o[i] = {"", "", O_NONE, IC_NONE, false};
    auto S = [&](int i, int ic, const char *n, const char *t, int op, bool ok = true) { o[i] = {n, t, op, ic, ok}; };
    bool down = mm.inWorld && mm.downT > 0, here = mm.inWorld && !down && mm.mode != M_LEAVE && mm.mode != M_DISTRACT;
    if (here && mm.driving) { Car *pc = carById(mm.carId); if (pc && pc->goMode == 4) here = false; }
    bool drivesMe = mc && P.passenger && mm.driving && mm.carId == mc->id, ridesWithMe = mc && !P.passenger && mm.inCar && mm.carId == mc->id;
    if (here && ((d > 60 && !mm.driving) || (mm.hang && d > 25))) here = false;
    const char *away = down ? "SHE'S DOWN - GO AND HELP HER UP" : "SHE'S NOT WITH YOU - CALL HER OVER FIRST", *why = "";
    float lx_, lz_; int lk, li; bool robbing = rob::active() || (P.car < 0 && (rob::inActiveRoom(P.x, P.z) || gangs::crewLootSpot(P.x, P.z, lx_, lz_, lk, li))), hot = police::stars() > 0;
    bool sw = canSwitch(f, why); S(0, IC_SWITCH, "SWITCH", sw ? "PLAY AS HER, WHEREVER SHE IS" : why, O_SWITCH, sw);
    // follow / wait / come here
    if (down) S(1, IC_FOLLOW, "FOLLOW", away, O_NONE, false);
    else if (!here) S(1, IC_CALL, "HANG OUT", errands::out(f) ? "SHE COMES OVER ONCE SHE'S DONE" : mm.eta > 0 ? "SHE'S ON HER WAY" : "TEXT HER TO COME AND JOIN YOU", O_MEET_UP, mm.eta <= 0 && !mm.after);
    else if (drivesMe || ridesWithMe) S(1, IC_FOLLOW, "FOLLOW", "SHE'S ALREADY IN THE CAR WITH YOU", O_NONE, false);
    else if (mm.mode != M_FOLLOW) S(1, IC_FOLLOW, "FOLLOW ME", "DROP WHAT SHE'S DOING AND STICK WITH YOU", O_FOLLOW);
    else S(1, IC_WAIT, "WAIT HERE", "SHE HOLDS THIS SPOT UNTIL YOU CALL HER", O_WAIT);
    // who drives
    if (drivesMe) S(2, IC_WHEEL, "I'LL DRIVE", "TAKE THE WHEEL BACK - SHE RIDES AND SHOOTS", O_TAKE_BACK);
    else if (ridesWithMe && !(P.car >= 0 && isBike(cars[P.car].type))) S(2, IC_WHEEL, "YOU DRIVE", ui::waypoint ? "SHE TAKES THE WHEEL AND HEADS FOR YOUR WAYPOINT" : "SHE TAKES THE WHEEL - YOU'RE FREE TO SHOOT", O_TAKE_WHEEL);
    else if (down) S(2, IC_WHEEL, "PICK ME UP", away, O_NONE, false);
    else S(2, IC_WHEEL, "PICK ME UP", ui::waypoint ? "SHE BRINGS A CAR AND DRIVES YOU TO YOUR WAYPOINT" : "SHE BRINGS A CAR AND DRIVES YOU HOME", O_YOU_DRIVE);
    // the car as a tool
    if (drivesMe) S(3, IC_CAR, "PULL OVER", "STOP AT THE SIDE OF THE ROAD", O_PULL_OVER);
    else if (ridesWithMe) S(3, IC_CAR, "GETAWAY", "SHE'S ALREADY IN THE CAR WITH YOU", O_NONE, false);
    else S(3, IC_CAR, "GETAWAY", here ? "SHE WAITS OUTSIDE WITH THE ENGINE RUNNING" : away, O_GETAWAY, here);
    // robbing, or how fast she drives
    if (drivesMe) S(4, mc->goFast ? IC_SLOW : IC_FAST, mc->goFast ? "SLOW DOWN" : "STEP ON IT", mc->goFast ? "EASE OFF AND DRIVE NORMALLY" : "FORGET THE SPEED LIMIT", O_SPEED);
    else if (here && mm.mode == M_LOOT) S(4, IC_LOOT, "STOP LOOTING", "SHE GOES BACK TO COVERING YOU", O_LOOT);
    else if (here && robbing) S(4, IC_LOOT, "GRAB LOOT", "SHE EMPTIES THE PLACE INTO HER OWN BAGS", O_LOOT);
    else if (errands::out(f)) S(4, IC_BAG, "CHANGE PLAN", "SEND HER TO A DIFFERENT DEALER", O_SELL);
    else S(4, IC_BAG, "GO SELL", down ? away : hot ? "LOSE THE COPS FIRST" : "SHE TAKES PRODUCT TO THE DEALER YOU PICK", O_SELL, !down && !hot && !robbing);
    // guns
    S(5, IC_HOLD, holdFire ? "FIRE AT WILL" : "HOLD FIRE", !here ? away : holdFire ? "THE CREW MAY SHOOT AT COPS AGAIN" : "NOBODY SHOOTS AT COPS - KEEPS THE HEAT DOWN", O_HOLD_FIRE, here);
    // leave: up at the top left. The left's for what you want in a hurry
    if (drivesMe) S(7, IC_SPLIT, "SPLIT UP", "YOU HOP OUT, SHE TAKES THE CAR HOME", O_SPLIT_TAKE);
    else if (hot) S(7, IC_SPLIT, "DISTRACT", here ? "SHE DRAWS THE COPS AWAY FROM YOU" : away, O_DISTRACT, here);
    else S(7, IC_SPLIT, "SPLIT UP", here ? "SHE HEADS HOME" : away, O_SPLIT_UP, here);
    // attack, if there's anybody to. The rest of the time it's bags: hers or yours
    float hx, hz; const bool foes = hot || threatAt(P.x, P.z, 34, hx, hz), sameCar = drivesMe || ridesWithMe, nearBy = here && (sameCar || (!mm.inCar && P.car < 0 && d < 14));
    const int mine = (int)econ::mine().size(), hers = (int)econ::carry[f].size(); const char *closer = here ? "GET CLOSER TO HER" : away;
    if (foes) S(6, IC_ATTACK, "ATTACK", !here ? away : mm.inCar ? "SHE SHOOTS FROM THE CAR WHEN COPS GET CLOSE" : "SHE PUSHES UP AND TAKES THEM ON", O_ATTACK, here && !mm.inCar);
    else if (here && mm.mode == M_FETCH) S(6, IC_BAG, "LEAVE IT", "SHE LEAVES THE BAG WHERE IT IS", O_FETCH);
    else if (here && !mm.inCar && P.car < 0 && roomy(f) && bags::nearest(P.x, P.z, 45)) S(6, IC_BAG, "GRAB BAG", "SHE GOES AND GETS THE BAG ON THE GROUND", O_FETCH);
    else if (mine && roomy(f) && hers <= mine) S(6, IC_BAG, "GIVE BAG", nearBy ? "HAND HER ONE OF YOUR BAGS" : closer, O_HAND_BAG, nearBy);
    else if (hers) S(6, IC_BAG, "TAKE BAG", mine >= econ::MAX_CARRY ? "YOU'VE BOTH GOT YOUR HANDS FULL" : nearBy ? "TAKE ONE OF HER BAGS" : closer, O_TAKE_BAG, nearBy && mine < econ::MAX_CARRY);
    else S(6, IC_BAG, "GIVE BAG", here ? "NEITHER OF YOU HAS GOT A BAG" : away, O_HAND_BAG, false);
}
// f = a crew member, or econ::CREW for both partners at once
void wheelSlots(int f, WheelSlot *o) {
    if (f < econ::CREW) { slotsFor(f, o); return; }
    WheelSlot a[2][8]; int n = 0; for (int i = 0; i < econ::CREW && n < 2; i++) if (i != me()) slotsFor(i, a[n++]);
    for (int k = 0; k < 8; k++) {
        o[k] = a[0][k].ok ? a[0][k] : a[1][k];
        if (k == 0 || k == 2 || k == 3 || (k == 4 && o[k].op != O_LOOT)) { o[k] = {k == 0 ? "SWITCH" : k == 2 ? "DRIVE" : k == 4 ? "GO SELL" : "GETAWAY", "PICK ONE OF THEM FOR THIS", O_NONE, k == 0 ? IC_SWITCH : k == 2 ? IC_WHEEL : k == 4 ? IC_BAG : IC_CAR, false}; }
        if (k == 6 && o[k].op != O_ATTACK) o[k] = {"BAGS", "PICK ONE OF THEM FOR THIS", O_NONE, IC_BAG, false};
    }
}
bool wheelPick(int f, int slot) {
    WheelSlot s[8]; wheelSlots(f, s); if (slot < 0 || slot > 7 || !s[slot].ok) return false;
    if (getenv("SF_LOG")) printf("ORDER %d %s\n", f, s[slot].name);
    plat_log("order: %s -> %s", f < econ::CREW ? M[f].name : "BOTH", s[slot].name);
    if (s[slot].op == O_SWITCH) { swapTo(f); focus = -1; return true; }
    if (f < econ::CREW) { focus = f; doOption(f, s[slot].op); return true; }
    int want = s[slot].op; bool once = want == O_HOLD_FIRE; if (want == O_MEET_UP) { texts::say(econ::who, "HANG BOTH"); groupChat = true; }
    for (int i = 0; i < econ::CREW; i++) if (i != me()) { WheelSlot q[8]; slotsFor(i, q); if (q[slot].ok && q[slot].op == want) { doOption(i, want); if (once) break; } }
    groupChat = false; return true;
}
// ---- all of them at once, and the order that's obvious right now
static bool with(int i) { return partner(i) && !M[i].hang && M[i].downT <= 0 && M[i].mode != M_LEAVE && M[i].mode != M_DISTRACT; }
int partners() { return econ::CREW - 1; }
bool canAll(int want) { if (want == O_NONE || want == O_SWITCH || want == O_YOU_DRIVE || want == O_TAKE_WHEEL || want == O_TAKE_BACK || want == O_GETAWAY || want == O_SELL || want == O_HAND_BAG || want == O_TAKE_BAG || want == O_FETCH || want == O_SPLIT_TAKE || want == O_PULL_OVER || want == O_SPEED) return false; return true; }
void orderAll(int slot, int want) {
    if (!canAll(want)) return; if (getenv("SF_LOG")) printf("ORDER ALL %d op %d\n", slot, want); if (want == O_MEET_UP) { texts::say(econ::who, "HANG BOTH"); groupChat = true; }
    for (int i = 0; i < econ::CREW; i++) if (i != me()) { WheelSlot q[8]; slotsFor(i, q); if (q[slot].ok && q[slot].op == want) { doOption(i, want); if (want == O_HOLD_FIRE) break; } }
    groupChat = false;
}
Smart smart() {
    Smart r; int n = 0, away = 0, busy = 0, inOurCar = -1, first = -1; bool looting = false; for (int i = 0; i < econ::CREW; i++) if (i != me()) { if (first < 0) first = i; const Member &m = M[i]; if (!with(i) || (dist(m.p.x, m.p.z, P.x, P.z) > 60 && !m.driving)) { away++; continue; } n++; if (P.car >= 0 && m.inCar && m.carId == cars[P.car].id) { if (inOurCar < 0 || m.driving) inOurCar = i; } else if (m.mode != M_FOLLOW || m.driving) busy++; looting |= m.mode == M_LOOT; }
    WheelSlot q[8]; auto take = [&](int who, int slot, int op, const char *t) { for (int i = 0; i < econ::CREW; i++) if (i != me() && (who == i || who == econ::CREW)) { slotsFor(i, q); if (q[slot].ok && q[slot].op == op) { r.name = t; r.slot = slot; r.who = who; return true; } } return false; };
    float hx, hz; int lk, li; const bool hot = police::stars() >= 2 || threatAt(P.x, P.z, 30, hx, hz), robbing = rob::active() || (P.car < 0 && (rob::inActiveRoom(P.x, P.z) || gangs::crewLootSpot(P.x, P.z, hx, hz, lk, li)));
    if (inOurCar >= 0) { if (P.passenger) { if (take(inOurCar, 4, O_SPEED, "STEP ON IT")) return r; } else if (take(inOurCar, 2, O_TAKE_WHEEL, "YOU DRIVE")) return r; }
    if (!n) { if (!take(econ::CREW, 1, O_MEET_UP, "COME HERE")) take(econ::CREW, 1, O_FOLLOW, "ON ME"); return r; }
    if (hot && take(econ::CREW, 6, O_ATTACK, "ATTACK")) return r;
    if (robbing && !looting && take(econ::CREW, 4, O_LOOT, "GRAB LOOT")) return r;
    if (busy && take(econ::CREW, 1, O_FOLLOW, "ON ME")) return r;
    take(econ::CREW, 1, O_WAIT, "WAIT HERE"); return r;
}
bool smartGo() {
    const Smart q = smart(); if (q.slot < 0) return false; if (getenv("SF_LOG")) printf("SMART %s %d\n", q.name, q.who); if (q.who < econ::CREW) return wheelPick(q.who, q.slot);
    static const struct { int slot, op; } T[] = {{1, O_MEET_UP}, {6, O_ATTACK}, {4, O_LOOT}, {1, O_FOLLOW}, {1, O_WAIT}}; static const char *N[] = {"COME HERE", "ATTACK", "GRAB LOOT", "ON ME", "WAIT HERE"}; for (int i = 0; i < 5; i++) if (!strcmp(N[i], q.name)) { orderAll(T[i].slot, T[i].op); if (P.car < 0 && P.aimT <= 0 && P.downT <= 0) bodyClip(P, i == 0 ? "Hail" : i == 3 ? "Beckon" : "Send"); } return true;
}
int sendAt() { const int L = target(); return L >= 0 && (foe(peds::list[L]) || aimPush > 0.16f) ? L : -1; }   // somebody who's asked for it, or somebody you're making a point of aiming at. Not just whoever's nearest
// L held, then D-PAD RIGHT. Got your sights on somebody: him. Otherwise: go and stand over there
void point(float h) {
    int n = 0; for (int i = 0; i < econ::CREW; i++) if (i != me() && with(i) && !M[i].inCar && dist(M[i].p.x, M[i].p.z, P.x, P.z) < 60) n++; if (!n) { showPopup("NOBODY WITH YOU TO SEND"); audio::ui(2); return; }
    const int L = sendAt(); audio::ui(1); if (L >= 0) { for (int i = 0; i < econ::CREW; i++) if (i != me() && with(i) && !M[i].inCar) doOption(i, O_ATTACK); if (getenv("SF_LOG")) printf("POINT AT %d by %d\n", L, n); bodyClip(P, "Send"); return; }
    float d = 2; for (; d < 13; d += 0.7f) if (!walkable(P.x + sinf(h) * d, P.z + cosf(h) * d)) break; d = std::max(1.5f, d - 1.2f); int k = 0;
    for (int i = 0; i < econ::CREW; i++) if (i != me() && with(i) && !M[i].inCar && dist(M[i].p.x, M[i].p.z, P.x, P.z) < 60) {
        Member &m = M[i]; stopDriving(m); const float o = n > 1 ? (k++ ? 1.3f : -1.3f) : 0; float x = P.x + sinf(h) * d + cosf(h) * o, z = P.z + cosf(h) * d - sinf(h) * o; if (!walkable(x, z)) { x = P.x + sinf(h) * d; z = P.z + cosf(h) * d; }
        m.mode = M_WAIT; m.post = true; m.waitX = x; m.waitZ = z; m.atkT = 0; nod(m, IC_WAIT); spots[i] = {x, z, 4.5f, i}; }
    say(M[(me() + 1) % econ::CREW].inWorld ? M[(me() + 1) % econ::CREW] : M[(me() + 2) % econ::CREW], "ON MY WAY"); if (getenv("SF_LOG")) printf("POINT %.1f away, %d going\n", d, n); bodyClip(P, "Send");
}
int homebodies(int on) { allIn = on != 0; return 0; }
static int nearestPartner(float r);
int defaultFocus() { int i = nearestPartner(1e9f); if (i < 0) i = (me() + 1) % econ::CREW; if (focus >= 0 && focus != me() && M[focus].inWorld) i = focus; return i; }
float healthOf(int i) { return i == me() ? P.health / jobs::maxHealth() : !M[i].inWorld ? 1.f : M[i].downT > 0 ? 0.f : M[i].p.health / 100.f; }
const char *status(int i) {
    Member &f = M[i]; if (i == me()) return "YOU";
    const int v = venueOf(i); return errands::out(i) ? errands::status(i) : v >= 0 ? ven[v].status : !f.inWorld ? f.eta > 0 ? "ON HER WAY" : "AT HOME" : f.downT > 0 ? "DOWN!" : f.driving ? "DRIVING" : f.atkT > 0 ? "ATTACKING" : f.mode == M_WAIT ? "WAITING" : f.mode == M_DISTRACT ? "RUNNING" : f.mode == M_LEAVE ? "LEAVING" : f.mode == M_LOOT ? "LOOTING" : f.mode == M_FETCH ? "GETTING A BAG" : f.mode == M_DRIVER ? "GETTING A CAR" : f.inCar ? "IN THE CAR" : "WITH YOU";
}
static int nearestPartner(float r) {
    int b = -1; float bd = r;
    for (int i = 0; i < econ::CREW; i++) if (partner(i)) { float d = dist(M[i].p.x, M[i].p.z, P.x, P.z); if (M[i].inCar) d = 0.5f; if (d < bd) { bd = d; b = i; } }
    return b;
}
// ---------------------------------------------------------------- input
// a bag on the ground near you and somebody behind you with a hand free: she gets it without being asked
static void lookForBags(float dt) {
    static float t = 0; if ((t -= dt) > 0) return; t = 0.25f; if (P.car >= 0 || P.downT > 0 || !playing() || rob::active() || story::active()) return;
    const uint32_t b = bags::nearest(P.x, P.z, 20, 1.3f); if (!b) return; float x, z, bd = 32; bags::spot(b, x, z); int w = -1;
    for (int i = 0; i < econ::CREW; i++) { const Member &m = M[i]; if (!partner(i) || m.mode != M_FOLLOW || m.inCar || m.downT > 0 || m.atkT > 0 || m.calmT < 1.2f || m.noBag == b || !roomy(i)) continue; const float d = dist(m.p.x, m.p.z, x, z); if (d < bd) { bd = d; w = i; } }
    if (w >= 0) { M[w].mode = M_FETCH; M[w].bag = b; M[w].bagT = 0; M[w].reachT = 0; if (getenv("SF_LOG")) printf("FETCH %d bag %u\n", w, b); }
}
static float reviveT = 0; void reviveTime(float &k) { k = clampf(reviveT / 1.5f, 0, 1); }
static void steps(float dt); static bool update_(float dt, const Input &in, bool squareFree);
bool update(float dt, const Input &in, bool squareFree) { const bool r = update_(dt, in, squareFree); steps(dt); return r; }
static bool update_(float dt, const Input &in, bool squareFree) {
    (void)squareFree;
    bool used = false;
    if (switchT > 0) switchT -= dt;
    if (calloutT > 0) calloutT -= dt;
    for (auto &m : M) m.ackT += dt; for (auto &q : spots) if (q.t > 0) q.t -= dt; if (markT > 0) markT -= dt;
    if (P.car >= 0 && !P.passenger) lastCar = cars[P.car].id;
    lookForBags(dt); pastTime(dt);
    if (const int hn = hangNear(2.1f); hn >= 0 && (in.pressed & B_TRIANGLE)) { joinIn(hn); used = true; }
    // revive a downed partner: stand over them and hold triangle
    int down = -1;
    for (int i = 0; i < econ::CREW; i++) if (partner(i) && M[i].downT > 0 && P.car < 0 && dist(M[i].p.x, M[i].p.z, P.x, P.z) < 1.8f) down = i;
    if (down >= 0 && (in.held & B_TRIANGLE)) {
        if (reviveT <= 0) { P.h = atan2f(M[down].p.x - P.x, M[down].p.z - P.z); bodyClip(P, "HelpUp", true); } reviveT += dt; used = true;
        if (reviveT > 1.5f) { M[down].downT = 0; M[down].p.health = 50; reviveT = 0; nod(M[down], IC_FOLLOW); char b[48]; snprintf(b, sizeof b, "%s IS BACK UP", M[down].name); showPopup(b); }
    } else reviveT = 0;
    {
        static float lx = P.x, lz = P.z;
        float vx = P.x - lx, vz = P.z - lz; lx = P.x; lz = P.z;
        if (P.car >= 0) followH = P.h;
        else if (dt > 0 && vx * vx + vz * vz > dt * dt && vx * vx + vz * vz < 25) followH = wrapAngle(followH + wrapAngle(atan2f(vx, vz) - followH) * clampf(4 * dt, 0, 1));
    }
    for (int i = 0; i < econ::CREW; i++) if (partner(i)) updatePartner(i, dt); else if (i != me() && M[i].eta > 0 && (M[i].eta -= dt) <= 0) { M[i].eta = 0; if (!M[i].inWorld && !errands::out(i)) { pullUp(M[i], i); say(M[i], "ALMOST THERE"); } }
    // chauffeur: once you're riding with a YOU DRIVE partner, head for your waypoint (or home)
    if (P.passenger && P.car >= 0) {
        Car &c = cars[P.car]; static float wx = 0, wz = 0; static bool had = false;
        if (ui::waypoint && (!had || fabsf(wx - ui::wpX) + fabsf(wz - ui::wpZ) > 5) && c.goMode == 1 && driverOf(c.id) >= 0 && dist(c.x, c.z, ui::wpX, ui::wpZ) > 30) c.goMode = 3;   // parked, and you've just picked somewhere new: off we go again
        had = ui::waypoint; wx = ui::wpX; wz = ui::wpZ;
        for (int i = 0; i < econ::CREW; i++) if (partner(i) && M[i].driving && M[i].carId == c.id && c.goMode != 2 && c.goMode != 4 && c.goMode != 1) {
            if (ui::waypoint) { c.goX = ui::wpX; c.goZ = ui::wpZ; } c.goMode = police::stars() > 0 ? 2 : 3;
        }
    }
    static int dbg; if (getenv("SF_CREWLOG") && ++dbg % 30 == 0) for (int i = 0; i < econ::CREW; i++) if (partner(i)) printf("CREW %s %.0f %.0f mode %d car %d down %.0f  P %.0f %.0f\n", M[i].name, M[i].p.x, M[i].p.z, M[i].mode, M[i].inCar, M[i].downT, P.x, P.z);
    return used;
}
int nearestTo(float x, float z, float r) { int b = -1; for (int i = 0; i < econ::CREW; i++) if (partner(i) && !M[i].hang && M[i].downT <= 0) { const float d = inYourCar(i) ? 0.1f * i : dist(M[i].p.x, M[i].p.z, x, z); if (d < r && !(M[i].inCar && !inYourCar(i))) { r = d; b = i; } } return b; }
void pointAt(int i, float x, float z) { if (!partner(i) || M[i].inCar || M[i].mode != M_FOLLOW || M[i].p.speed > 2.5f || M[i].calmT < 2 || M[i].downT > 0) return; M[i].p.h = atan2f(x - M[i].p.x, z - M[i].p.z); bodyClip(M[i].p, "Send"); }   // over there
bool inYourCar(int i) { return partner(i) && M[i].inCar && P.car >= 0 && M[i].carId == cars[P.car].id; }
V3 where(int i) { return inYourCar(i) ? V3{P.x, P.y, P.z} : V3{M[i].p.x, M[i].p.y, M[i].p.z}; }
int driverOf(uint32_t id) { for (int i = 0; i < econ::CREW; i++) if (partner(i) && M[i].driving && M[i].carId == id) return i; return -1; }
int waitingFor(uint32_t id) { const int i = driverOf(id); if (i < 0 || M[i].meetUp) return -1; Car *c = carById(id); return c && c->goMode == 1 && fabsf(carSpeed(*c)) < 3 ? i : -1; }   // her car's outside for you
const char *ridePrompt() {
    if (P.car >= 0) return 0; static char b[48];
    for (int i = 0; i < econ::CREW; i++) if (partner(i) && M[i].driving && waitingFor(M[i].carId) == i) { Car *c = carById(M[i].carId); if (dist(c->x, c->z, P.x, P.z) < 11) { snprintf(b, sizeof b, "TRIANGLE: GET IN WITH %s", M[i].name); return b; } }
    return 0;
}
bool chauffeur(uint32_t carId) { for (int i = 0; i < econ::CREW; i++) if (partner(i) && M[i].driving && M[i].carId == carId && M[i].chauffeur) return true; return false; }
int bagMate() {   // bags on somebody, both standing still, nothing bigger to press it for
    static float s = 0, last = 0; if (minutes != last) { s = P.car < 0 && P.speed < 0.4f ? s + FRAME : 0; last = minutes; } if (P.car >= 0 || s < 0.35f || police::stars() > 0) return -1; const int i = partnerAt(P.x, P.z, 1.6f); if (i < 0 || (econ::carry[i].empty() && econ::mine().empty())) return -1;
    for (auto &c : cars) if (!c.wrecked && c.type != CAR_TRAM && dist(c.x, c.z, P.x, P.z) < 4.6f) return -1; return i;
}
const char *prompt() {
    static char b[64];
    if (P.car >= 0) return 0; if (const int hn = hangNear(2.1f); hn >= 0) { snprintf(b, sizeof b, "TRIANGLE: SAY HI TO %s", M[hn].name); return b; }
    for (int i = 0; i < econ::CREW; i++) if (partner(i) && !M[i].inCar && dist(M[i].p.x, M[i].p.z, P.x, P.z) < 1.4f) {
        if (M[i].downT > 0) snprintf(b, sizeof b, "HOLD TRIANGLE: REVIVE %s", M[i].name);
        else { if (bagMate() != i) continue; snprintf(b, sizeof b, "TRIANGLE: SWAP BAGS WITH %s", M[i].name); }
        return b;
    }
    return 0;
}
bool debug(const char *s) {
    float a, b; if (!strcmp(s, "crewhere")) { for (int i = 0; i < econ::CREW; i++) if (i != me()) { joinFromHome(i, P.x, P.z); M[i].p.y = world::height(M[i].p.x, M[i].p.z); } return true; }
    if (sscanf(s, "crewdown %f", &a) == 1) { M[(int)a % 3].downT = 30; M[(int)a % 3].p.health = 0; return true; } if (sscanf(s, "crewhp %f %f", &a, &b) == 2) { M[(int)a % 3].p.health = b; return true; }
    { int k; if (sscanf(s, "homebody %d", &k) == 1) { allIn = k != 0; return true; } if (sscanf(s, "goto girl %d", &k) == 1) { float x, z; if (outAt(k % 3, x, z)) { debugTeleport(x - 5, z + 1); printf("GIRL %d %s\n", k, status(k % 3)); } else printf("GIRL %d HOME\n", k); fflush(stdout); return true; } if (!strcmp(s, "daily")) { for (int i = 0; i < econ::CREW; i++) { printf("DAY %s ", M[i].name); for (int h = 0; h < 48; h++) { int v = planned(i, day, h / 2.f); if (v < 0) v = planned(i, day - 1, h / 2.f + 24); printf("%c", v < 0 ? '.' : (char)('a' + v)); } printf("  now %s at %d\n", status(i), atHome(i)); } findVenues(); for (int v = 0; v < NVENUE; v++) printf("VENUE %d %s ok %d %.0f %.0f\n", v, ven[v].tag, ven[v].ok, ven[v].x, ven[v].z); fflush(stdout); return true; } }
    if (!strcmp(s, "wheelstat")) { for (int f = 0; f <= econ::CREW; f++) if (f != me()) { WheelSlot q[8]; wheelSlots(f, q); printf("WHEEL %d", f); for (auto &w : q) printf(" | %s%s", w.ok ? "" : "-", w.name); printf("\n"); } fflush(stdout); return true; }
    if (!strcmp(s, "crewstat")) { const Smart q = smart(); printf("SMARTNOW %s %d mark %d hold %d\n", q.name, q.who, marked() ? (markOrder ? 2 : 1) : 0, holdFire); for (int i = 0; i < econ::CREW; i++) if (i != me()) { Member &m = M[i]; printf("MATE %d in %d mode %d car %d drv %d d %.1f sp %.1f down %.0f hp %.0f edge %d blade %.1f atk %.0f to %.1f off %.1f\n", i, m.inWorld, m.mode, m.inCar, m.driving, dist(m.p.x, m.p.z, P.x, P.z), m.p.speed, m.downT, m.p.health, m.edge, m.bladeT, m.atkT, m.mode == M_WAIT ? dist(m.p.x, m.p.z, m.waitX, m.waitZ) : 0.f, m.stuckT); if (m.inCar && m.driving) if (Car *c = carById(m.carId)) printf("HERCAR at %.0f %.0f mode %d going %.0f %.0f left %.0f v %.1f\n", c->x, c->z, c->goMode, c->goX, c->goZ, dist(c->x, c->z, c->goX, c->goZ), carSpeed(*c)); } fflush(stdout); return true; }
    return false;
}
bool downedNear(float x, float z) { for (int i = 0; i < econ::CREW; i++) if (partner(i) && M[i].downT > 0 && dist(M[i].p.x, M[i].p.z, x, z) < 1.8f) return true; return false; }

// ---------------------------------------------------------------- in and out of cars: a door, a leg, the rest of her, the door
static struct Step { bool was = false; int kind = 0; float t = 0, side = -1, back = 0; uint32_t car = 0; } stp[econ::CREW];   // kind: 1 getting in, 2 getting out
static void steps(float dt) {
    for (int i = 0; i < econ::CREW; i++) {
        Member &m = M[i]; Step &s = stp[i]; m.p.extra = -1; m.p.shrink = 0; const bool in = partner(i) && m.inCar; if (!partner(i)) { s.was = false; s.kind = 0; continue; }
        if (in != s.was) {
            s.was = in; if (in) s.car = m.carId; Car *c = carById(s.car); s.kind = 0; const float dx = c ? m.p.x - c->x : 99, dz = c ? m.p.z - c->z : 99;
            if (c && !c->wrecked && !isBoat(c->type) && !isBike(c->type) && c->type != CAR_TRAM && dist(c->x, c->z, P.x, P.z) < 45 && dx * dx + dz * dz < 50 && fabsf(carSpeed(*c)) < 5) {
                s.kind = in ? 1 : 2; s.t = 0; s.side = m.driving ? 1.f : -1.f; s.back = 0; if (!in && !m.driving) s.side = dx * cosf(c->h) - dz * sinf(c->h) > 0 ? 1.f : -1.f;
                for (int k = 0; k < econ::CREW; k++) if (k != i && stp[k].kind && stp[k].car == s.car && stp[k].side == s.side && stp[k].back == 0) s.back = 1.1f; if (P.car < 0 || s.side > 0) for (int k = 0; k < 1; k++) if (dist(P.x, P.z, m.p.x, m.p.z) < 1.0f) s.back = 1.1f;   // the back door, then
            }
        }
        if (!s.kind) continue; Car *c = carById(s.car); if (!c || c->wrecked || m.downT > 0 || fabsf(carSpeed(*c)) > 7) { s.kind = 0; continue; }
        s.t += dt * (s.kind == 1 ? 1.35f : 1.45f); const float L = s.kind == 1 ? 0.84f : 0.76f; if (s.t >= L) { s.kind = 0; continue; }
        const CarType &ct = CAR_TYPES[c->type]; const float W = s.side * (ct.wid / 2 + 0.85f), f = (carTall(c->type) ? ct.len * 0.5f - 2.4f : -0.60f) - s.back, k = cosf(c->h), n = sinf(c->h); m.p.x = c->x + k * W + n * f; m.p.z = c->z - n * W + k * f; m.p.y = world::height(m.p.x, m.p.z); m.p.h = c->h; m.p.speed = 0;
        if (s.back == 0 && (s.kind == 1 ? s.t > 0.12f && s.t < 0.62f : s.t < 0.44f)) swingDoor(*c, s.side, 0.05f);
        auto ramp = [](float t, float a, float b) { return smooth(clampf((t - a) / (b - a), 0, 1)); }; const float q = s.kind == 1 ? ramp(s.t, 0.27f, 0.60f) : 1 - ramp(s.t, 0.08f, 0.42f);
        m.p.extra = s.kind == 1 ? (s.side < 0 ? 6 : 5) : (s.side < 0 ? 8 : 7); m.p.extraT = s.t; m.p.shrink = q; const float o = -s.side * 0.50f * q, g = 0.42f * q; m.p.offX = k * o + n * g; m.p.offZ = -n * o + k * g;
    }
}
// ---------------------------------------------------------------- drawing
void draw(bool poseOnly) {
    for (int i = 0; i < econ::CREW; i++) {
        Member &m = M[i];
        if (!partner(i) || (m.inCar && stp[i].kind != 1)) continue;
        if (dist(m.p.x, m.p.z, P.x, P.z) > 120) continue;
        m.p.cool = m.inv.cool;
        { static float hpWas[econ::CREW]; if (m.p.health < hpWas[i] - 0.5f && m.downT <= 0) m.p.hitN++; hpWas[i] = m.p.health; }   // flinch when hit
        m.p.crouch = P.crouch && m.mode == M_FOLLOW && m.aimT <= 0 && m.downT <= 0 && m.p.speed < 4.2f && dist(m.p.x, m.p.z, P.x, P.z) < 18; drawCrewBody(m.p, rgb(255, 255, 255), m.aimT > 0 && m.downT <= 0 && m.bladeT <= 0, m.bladeT > 0 && m.downT <= 0 ? m.edge : gunOf(m), m.downT > 0, i); if (poseOnly) continue;
        if (m.mode == M_WAIT && m.post && (spots[i].t > 0 || dist(m.p.x, m.p.z, m.waitX, m.waitZ) > 1.5f)) act::ring(m.waitX, m.waitZ, 1.0f + 0.12f * sinf(minutes * 8), m.col, 200);
        // a coloured ring at their feet so you can tell them apart (and from the crowd)
        float y = m.p.y + 0.2f, r = 1.0f; RGB c = m.col; uint8_t a = 150;
        Vtx q[6] = {{m.p.x-r,y,m.p.z-r,0,0,c.r,c.g,c.b,a},{m.p.x+r,y,m.p.z-r,1,0,c.r,c.g,c.b,a},{m.p.x+r,y,m.p.z+r,1,1,c.r,c.g,c.b,a},
                    {m.p.x-r,y,m.p.z-r,0,0,c.r,c.g,c.b,a},{m.p.x+r,y,m.p.z+r,1,1,c.r,c.g,c.b,a},{m.p.x-r,y,m.p.z+r,0,1,c.r,c.g,c.b,a}};
        glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
        drawArrays(q, 6);   // straight from the stack: no per-frame vector
        glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
    }
}
bool blip(int i, float &x, float &z, RGB &c) {
    if (i < 0 || i >= econ::CREW || !partner(i)) return false;
    Member &m = M[i];
    if (m.inCar) { Car *cc = carById(m.carId); if (cc) { x = cc->x; z = cc->z; } } else { x = m.p.x; z = m.p.z; }
    c = m.downT > 0 && fmodf(minutes, 1.f) < 0.5f ? rgb(255, 60, 60) : m.col;
    return true;
}
const char *initial(int i) { return i == 0 ? "N" : i == 1 ? "Y" : "V"; }   // Neato, nYx, Val
// where she is on the big map, whether she's with you, on an errand, on her way or at home with her feet up
bool mapSpot(int i, float &x, float &z) {
    RGB c; if (i < 0 || i >= econ::CREW || i == me()) return false; if (blip(i, x, z, c)) return true; if (errands::out(i)) return errands::blip(i, x, z); if (outAt(i, x, z)) return true;
    float bd = 1e18f; for (auto &h : prop::houses) if (h.owned) { float d = (h.x - P.x) * (h.x - P.x) + (h.z - P.z) * (h.z - P.z); if (d < bd) { bd = d; x = h.x; z = h.z; } } if (bd > 1e17f) return false; x += i == 1 ? 14.f : -14.f; return true;
}
void drawHUDInner();
void drawHUD() {
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    drawHUDInner();
    glDisable(GL_BLEND);
}
bool stripUp = false;
// ---- over the street: what she's just agreed to, who's off the edge and which way, who's on the floor and for how long, who's got it coming
static void pie(float x, float y, float r, float k, RGB c, uint8_t a) { const int N = 28; for (int i = 0; i < N; i++) { const float f = i / (float)N; if (f >= k) break; const float a0 = -PI / 2 + f * 2 * PI, a1 = -PI / 2 + std::min(k, (i + 1) / (float)N) * 2 * PI; hud::quad2D(x + cosf(a0) * r, y + sinf(a0) * r, x + cosf(a1) * r, y + sinf(a1) * r, x + cosf(a1) * (r - 5), y + sinf(a1) * (r - 5), x + cosf(a0) * (r - 5), y + sinf(a0) * (r - 5), c, a); } }
static void drawMarks() { story::stripAge++;
    const float t = fmodf(minutes * 2.0f, 1000.f), under = std::max(215.f, guide::cardLow > 0 ? guide::cardLow + 24 : 0.f); guide::cardLow = 0; float sx, sy;
    if (Ped *q = marked()) if (markOrder && screenAt({q->x, q->y + 4.6f, q->z}, sx, sy)) {   // him
        const float b = 3 * sinf(minutes * 9), y = sy - 6 + b; hud::quad2D(sx - 15, y - 16, sx + 15, y - 16, sx + 1, y + 5, sx - 1, y + 5, hud::INK, 255); hud::quad2D(sx - 10, y - 13, sx + 10, y - 13, sx + 0.5f, y + 0.5f, sx - 0.5f, y + 0.5f, rgb(255, 78, 62), 255); }
    for (int i = 0; i < econ::CREW; i++) {
        Member &m = M[i]; if (i == me() || !m.inWorld || m.mode == M_LEAVE || m.hang) continue; float wx = m.p.x, wz = m.p.z, wy = m.p.y; Car *c = m.inCar ? carById(m.carId) : 0; if (c) { wx = c->x; wz = c->z; wy = c->y + 1; if (P.car >= 0 && &cars[P.car] == c) continue; }
        const float d = dist(wx, wz, P.x, P.z); const bool on = screenAt({wx, wy + (m.downT > 0 ? 2.2f : 4.4f), wz}, sx, sy); const char ini[2] = {*initial(i), 0};
        if (m.downT > 0 && on) {   // on the floor: how long she's got, and how far along you are
            float k; reviveTime(k); const bool mine = k > 0 && dist(P.x, P.z, m.p.x, m.p.z) < 1.9f, late = m.downT < 10; const float y = sy - 14, p = late ? 1 + 0.08f * sinf(minutes * 14) : 1; circle2D(sx, y, 23 * p, hud::INK, 235, 28); pie(sx, y, 21 * p, mine ? k : m.downT / 30, mine ? rgb(130, 255, 140) : late ? rgb(255, 78, 62) : rgb(255, 200, 80), 255); circle2D(sx, y, 14 * p, m.col, 255, 22); text2D(sx - textWidth(ini, 2.4f) / 2 + 1, y - 8, ini, 2.4f, rgb(255, 255, 255), 255, 0, false); continue; }
        if (on && m.ackT < 1.5f && m.ack) {   // heard you
            const float in = hud::easeBack(clampf(m.ackT / 0.18f, 0, 1)), out = clampf((1.5f - m.ackT) / 0.25f, 0, 1), k = 0.5f + 0.5f * in, w = 21 * k, y = sy - 20 - 5 * in; const uint8_t a = (uint8_t)(255 * out);
            hud::quad2D(sx - 7, y + w - 3, sx + 7, y + w - 3, sx + 1, y + w + 11, sx - 1, y + w + 11, hud::INK, a); circle2D(sx, y, w + 3, hud::INK, a, 26); circle2D(sx, y, w, m.col, a, 26); wheels::orderIcon(m.ack, sx, y, 0.72f * k, rgb(29, 23, 21), m.col, a); continue; }
        if (on || (d < 16 && m.downT <= 0) || (m.downT <= 0 && d > 260)) continue;
        // off the edge: her letter, pushed up against the side she's on
        const float cy = cameraYaw(), dx = wx - P.x, dz = wz - P.z, u = -dx * cosf(cy) + dz * sinf(cy), v = -(dx * sinf(cy) + dz * cosf(cy)), l = sqrtf(u * u + v * v) + 1e-3f, ux = u / l, uy = v / l; float k = std::min(438.f / std::max(0.05f, fabsf(ux)), (uy < 0 ? 186.f : 196.f) / std::max(0.05f, fabsf(uy))), x = 480 + ux * k, y = 262 + uy * k;
        if (x < 262 && y > 290) { if (ux * ux > uy * uy * 2) y = 290; else x = 262; } if (x > 640 && y < 150) y = 150; if (x > 800 && y < 286) y = 286; if ((rob::active() || story::active() || hud::taskAge < 3) && x > 250 && x < 730 && y < 132) y = 132; if (x < (under > 216 ? 352 : 330) && y < under) y = under; if (story::stripAge < 3 && x > story::stripBox[0] - 18 && x < story::stripBox[1] + 18 && y > story::stripBox[2] - 30) y = story::stripBox[2] - 30;   // not over the map, the money or the bars
        if (x < hud::popRight + 20 && y > hud::popTop - 36 && y < 372) x = hud::popRight + 26;   // and off whatever's being said
        if (texts::showing() && x > 600 && y > texts::top() - 36) y = texts::top() - 36;
        if (hud::plateAge < 3 && x > hud::plateX - 24 && y > hud::plateY - 60 && y < hud::plateY + 64) y = hud::plateY - 60;   // or the name of the place
        static float px[econ::CREW], py[econ::CREW]; px[i] = x; py[i] = y; for (int k = 0; k < i; k++) if (k != me() && M[k].inWorld && (hypotf(px[k] - x, py[k] - y) < 34 || (fabsf(px[k] - x) < 50 && fabsf(py[k] - y) < 14))) { if (fabsf(uy) * 438 > fabsf(ux) * 190 || (story::stripAge < 3 && y > story::stripBox[2] - 40)) x = px[k] + (x > px[k] || (x == px[k] && x < 480) ? 54 : -54); else y += y < 262 ? 44 : -44; if (x < (under > 216 ? 352 : 330) && y < under) { y = under; if (hypotf(px[k] - x, py[k] - y) < 34) x += 38; } if (x < 262 && y > 290) x = px[k] + 40; px[i] = x; py[i] = y; }   // both that way: side by side
        const bool dn = m.downT > 0; const float s = dn ? 1.15f + 0.12f * sinf(minutes * 14) : 1; const RGB c0 = dn ? rgb(255, 78, 62) : m.col; hud::quad2D(x + ux * 26 * s, y + uy * 26 * s, x + ux * 9 - uy * 13 * s, y + uy * 9 + ux * 13 * s, x, y, x + ux * 9 + uy * 13 * s, y + uy * 9 - ux * 13 * s, hud::INK, 255); hud::quad2D(x + ux * 21 * s, y + uy * 21 * s, x + ux * 8 - uy * 9 * s, y + uy * 8 + ux * 9 * s, x, y, x + ux * 8 + uy * 9 * s, y + uy * 8 - ux * 9 * s, c0, 255);
        circle2D(x, y, 15 * s, hud::INK, 255, 22); circle2D(x, y, 12.5f * s, c0, 255, 22); text2D(x - textWidth(ini, 2.1f) / 2 + 1, y - 7, ini, 2.1f, rgb(255, 255, 255), 255, 0, false);
        char b[12]; if (dn) snprintf(b, sizeof b, "%d", (int)m.downT + 1); else hud::away(b, sizeof b, d); if (dn || d > 30) text2D(x - textWidth(b, 1.5f) / 2, y + (uy > 0.5f ? -32 : 20), b, 1.5f, dn ? rgb(255, 120, 100) : rgb(255, 255, 255));
    }
    (void)t;
}
void drawHUDInner() {
    drawMarks();
    // crew strip, top-left under the health bar: who's out, their health, their bags
    static float sf = 0, st = 6; static int lw = -1; if (lw != me()) { lw = me(); st = 5; } st -= FRAME; bool need = st > 0 || P.health < jobs::maxHealth() * 0.5f || holdFire;
    for (int i = 0; i < econ::CREW; i++) if (i != me() && M[i].inWorld && !M[i].hang) need = true;
    if (hud::fadeTo(sf, need, FRAME, 5, 1.5f) < 0.01f) { stripUp = false; return; }
    stripUp = true;   // on your own, nothing wrong: nothing to show
    float x = 250, y = SCREEN_H - 36 + 50 * (1 - hud::easeOut(sf));   // bottom row, right of the radar
    for (int i = 0; i < econ::CREW; i++) {
        Member &m = M[i];
        bool mine = i == me(), out = mine || (m.inWorld && !m.hang);
        float w = mine ? 138 : 118;
        // chip in the HUD's ink style: drop shadow, ink frame, a colour avatar with their initial, hp in a track
        rect2D(x + 3, y + 3, w, 26, rgb(0, 0, 0), 100);
        rect2D(x - 2, y - 2, w + 4, 30, hud::INK, out ? 235 : 150);
        rect2D(x, y, w, 26, mine ? rgb(66, 53, 47) : rgb(37, 30, 26), out ? 235 : 140);
        if (mine) rect2D(x, y, w, 2, m.col);   // active character: a lit top edge
        circle2D(x + 13, y + 13, 11, hud::INK, 255, 14);
        circle2D(x + 13, y + 13, 9, out ? m.col : rgb(80, 65, 57), 255, 14);
        char ini[2] = {"NYV"[(&m - M) % 3], 0};
        text2D(x + 9, y + 7, ini, 1.6f, rgb(255, 255, 255), 255, 0, false);
        RGB tc = !out ? rgb(134, 123, 105) : m.downT > 0 ? rgb(255, 80, 80) : rgb(255, 255, 255);
        text2D(x + 30, y + 4, m.name, 1.7f, tc);
        float hp = mine ? P.health / jobs::maxHealth() : m.p.health / 100.f;
        if (out) { float bw = w - 40;
            rect2D(x + 30, y + 18, bw, 4, rgb(16, 13, 11));
            rect2D(x + 30, y + 18, bw * clampf(hp, 0, 1), 4, m.downT > 0 ? rgb(255, 60, 60) : hp < 0.35f ? rgb(255, 170, 60) : rgb(120, 220, 120)); }
        int nb = (int)econ::carry[i].size();
        { static int was[econ::CREW] = {}; static float pop[econ::CREW] = {}; if (nb != was[i]) { pop[i] = 1; was[i] = nb; } pop[i] = std::max(0.f, pop[i] - FRAME * 2.2f); for (int q = 0; q < std::min(nb, 2); q++) kit::wheelsBag(x + w - 15 - q * 26, y - 7 - 7 * sinf(pop[i] * PI), 0.70f, q ? rgb(96, 140, 96) : rgb(214, 128, 60)); }   // sat on top of her name
        if (!out) { const int v = venueOf(i); const char *t = v >= 0 ? ven[v].tag : errands::out(i) ? "BUSY" : "HOME"; const float sz = std::min(1.3f, 1.3f * (w - 44 - textWidth(m.name, 1.7f)) / textWidth(t, 1.3f)); text2D(x + w - 6 - textWidth(t, sz), y + 6, t, sz, rgb(134, 123, 105)); }
        else if (!mine && m.mode != M_FOLLOW && m.downT <= 0) { const char *t = m.mode == M_WAIT ? "WAIT" : m.mode == M_GUARD ? "GUARD" : m.mode == M_DRIVER ? "DRIVE" : m.mode == M_BOARD ? "CAR" : m.mode == M_LOOT ? "LOOT" : m.mode == M_FETCH ? "BAG" : "BYE"; float room = w - 44 - textWidth(m.name, 1.7f), sz = std::min(1.4f, 1.4f * room / textWidth(t, 1.4f)); text2D(x + w - 4 - textWidth(t, sz), y + 5, t, sz, rgb(211, 194, 165)); }
        x += w + 6;
    }
    if (holdFire && police::stars() > 0 && !texts::showing()) {   // the order's on: a chip so you don't forget
        const char *t = "CREW: HOLDING FIRE ON COPS";
        float tw = textWidth(t, 1.5f) + 16;
        rect2D(x, y + 2, tw, 22, rgb(32, 26, 23), 210); rect2D(x, y + 2, 4, 22, rgb(90, 200, 255));
        text2D(x + 10, y + 7, t, 1.5f, rgb(170, 220, 255));
    }
    if (switchT > 0) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(255, 255, 255), (uint8_t)(switchT / 0.6f * 160));   // swap flash
}
}
