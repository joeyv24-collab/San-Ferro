// Wanted system, Chinatown Wars style: up to 6 stars. Cops have to witness most
// crimes. Lose stars by wrecking cop cars (takedowns) or by getting far
// enough away to break contact.
#include "game.h"
#include "world.h"
#include "act.h"
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>

namespace police {
static float H;            // heat; stars = floor(H)
static int done;           // takedowns toward the next star drop
static float escapeT, spawnT, probT, probLevel;  // probation: stars flash; a crime restores the old level
int stars() { return std::min(6, (int)floorf(H)); }
float heat() { return H; }
int takedownsNeeded() { return std::max(0, stars()); }   // CTW: wreck as many cruisers as you have stars
bool probation() { return probT > 0; }
int takedownsDone() { return done; }
bool heliSees(float x, float z);
void resetAir();
// line of sight on the cell grid: building lots block it (cheap - no box tests), a few metres of lot is a corner you can see past
static bool losClear(float x0, float z0, float x1, float z1) {
    float dx = x1 - x0, dz = z1 - z0, l = sqrtf(dx * dx + dz * dz);
    int n = (int)(l / 4.f), run = 0;
    for (int i = 1; i < n; i++) {
        float t = i / (float)n;
        if (world::cellAt(x0 + dx * t, z0 + dz * t) == world::C_LOT) { if (++run >= 2) return false; } else run = 0;
    }
    return true;
}
static float seenD = 1e9f, seenRefresh = 0, unseenT = 0;   // nearest cop with eyes on the player, refreshed 5x a second
// ---- GTA 6 police memory: the description they're working from, and the heat that lingers where they lost you
struct Desc { bool have = false; uint32_t look = 0; uint32_t car = 0; int carColor = -1; bool partner = false; };
static Desc desc;
static float zoneX, zoneZ, zoneR, zoneT = 0, carHotT = 0, susp = 0, zoneSpawnT = 0, trackerT = 0;
static int lostStars = 0;
static bool matchAny = true;   // refreshed each update: do you still look like the description?
static float knownT = 0;
static bool partnerClose() { return crew::partnerAt(P.x, P.z, 15) >= 0; }
bool idMatch(int k) {
    switch (k) {
    case ID_LOOK: return desc.have && biz::lookKey(econ::who) == desc.look;
    case ID_CAR: return desc.car && P.car >= 0 && cars[P.car].id == desc.car && cars[P.car].color == desc.carColor;
    case ID_PARTNER: return desc.partner && partnerClose();
    case ID_FACE: return knownT > 0;
    }
    return false;
}
bool idKnown(int k) { return k == ID_LOOK ? desc.have : k == ID_CAR ? desc.car != 0 : k == ID_PARTNER ? desc.partner : knownT > 0; }
static void record() {
    desc.have = true; desc.look = biz::lookKey(econ::who);
    if (P.car >= 0 && !cars[P.car].cop && !P.passenger) { desc.car = cars[P.car].id; desc.carColor = cars[P.car].color; }
    desc.partner = partnerClose();
}
void forgetCar(uint32_t id) { if (desc.car == id) desc.car = 0; }
void setTracker(float sec) { trackerT = std::max(trackerT, sec); }
float suspicion() { return susp; }
static float lkX, lkZ, lkVX, lkVZ;                          // last known position (+ heading) - where the search starts
static bool searchAnnounced = false;
static float dispatchT = 0;                               // a fresh report: dispatch talks them onto you for a few seconds
static float copSeesSlow(float x, float z, float r) {
    float best = 1e9f;
    for (auto &c : cars) if (c.cop && !c.wrecked && c.health > 0) {
        float dx = c.x - x, dz = c.z - z, d2 = dx * dx + dz * dz;
        if (d2 < r * r && d2 < best * best && (d2 < 14 * 14 || losClear(c.x, c.z, x, z))) best = sqrtf(d2);
    }
    for (auto &p : peds::list) if (p.cop && p.state != PED_DEAD && p.state != PED_DOWN) {
        float dx = p.x - x, dz = p.z - z, d2 = dx * dx + dz * dz;
        if (d2 < r * r && d2 < best * best && (d2 < 10 * 10 || losClear(p.x, p.z, x, z))) best = sqrtf(d2);
    }
    return best;
}
static bool hid = false; static float unseenRaw = 0; bool hidden() { return hid; }
bool copSees(float x, float z, float r) {
    float dx = x - P.x, dz = z - P.z; if (dx * dx + dz * dz < 4 && P.hide && hid) r = std::min(r, 6.5f); else if (heliSees(x, z)) return true;
    if (dx * dx + dz * dz < 4 && seenRefresh > -0.5f && r <= 90) return seenD < r;   // asking about the player: use this frame's answer
    return copSeesSlow(x, z, r) < r;
}
// changed your look (and nothing else matches)? a passing cop has to get much closer to pick you out
bool seen() { return stars() > 0 && (seenD < (hid ? 6.5f : matchAny ? 75.f : 28.f) || (!hid && heliSees(P.x, P.z)) || trackerT > 0); }
bool heatZone(float &x, float &z, float &r, float &left) { x = zoneX; z = zoneZ; r = zoneR; left = zoneT; return zoneT > 0 && stars() == 0; }
static void startZone(float x, float z, int s) {
    zoneX = x; zoneZ = z; zoneR = 110 + 25.f * s; zoneT = 120 + 30.f * s; carHotT = zoneT + 120; lostStars = s; susp = 0; zoneSpawnT = 4;
}
bool searching() { return stars() > 0 && !seen() && dispatchT <= 0 && unseenT > 1.5f; }
float unseenTime() { return unseenT; }
// GTA 6: the red search perimeter on the map - centred on where they last saw you, widening the longer you're gone
bool searchArea(float &x, float &z, float &r) { if (!searching()) return false; x = lkX; z = lkZ; r = std::min(60.f + unseenT * 5.f, 220.f); return true; }
// where a pursuing unit should head: you, if they can see you; otherwise the last place you were seen, and then a sweep round it
void chaseTarget(const Car &c, float &tx, float &tz, bool &live) {
    live = seen() || unseenT < 1.5f || dispatchT > 0;
    if (live) { tx = P.x; tz = P.z; return; }
    float a = (c.id % 7) * 0.9f + unseenT * 0.12f, rr = std::min(25.f + unseenT * 4.f, 110.f);
    float lead = std::min(unseenT, 6.f) * 0.6f;   // they guess you kept going the way you were heading
    tx = lkX + lkVX * lead + cosf(a) * rr * ((c.id & 1) ? 1 : 0.5f);
    tz = lkZ + lkVZ * lead + sinf(a) * rr * ((c.id & 1) ? 1 : 0.5f);
}
void crime(float minStars, float add, float x, float z, bool needWitness) { if (story::lawless()) return;
    if (pit::on()) return;   // what happens in the Palace
    if (needWitness && !copSees(x, z, 48)) {   // no cop saw it: it's down to whoever did - and they need time to make the call
        peds::reportCrime(x, z, minStars, add);
        return;
    }
    int before = stars();
    if (before == 0 && zoneT <= 0 && probT <= 0 && carHotT <= 0) desc = Desc();   // a fresh incident: they know nothing yet
    if (probT > 0) { H = std::max(H, probLevel); probT = 0; }   // broke probation
    if (H < minStars) H = minStars + 0.05f; else H = std::min(6.95f, H + add);
    escapeT = 0;
    if (stars() > 0) { lkX = x; lkZ = z; lkVX = lkVZ = 0; dispatchT = std::max(dispatchT, 8.f); unseenT = 0; searchAnnounced = false; record(); zoneT = 0; }
    if (stars() > before) showPopup(stars() >= 4 ? "THEY'RE SENDING EVERYONE" : "COPS ARE ON YOU");
}
void copCarWrecked() {
    if (stars() <= 0) return;
    done++;
    char b[48];
    if (done >= takedownsNeeded()) {
        probLevel = H; probT = 10;
        H = std::max(0.f, (float)stars() - 1.f + 0.05f);
        if (H < 1) H = 0;
        done = 0;
        snprintf(b, sizeof b, H < 1 ? "TAKEDOWN! YOU'RE CLEAR" : "TAKEDOWN! -1 STAR");
        if (H < 1) startZone(P.x, P.z, 1);
    } else snprintf(b, sizeof b, "TAKEDOWN %d/%d", done, takedownsNeeded());
    showPopup(b);
}
// they know your face: any cop who spots you in the next few minutes starts a chase
void setKnown(float sec) { knownT = std::max(knownT, sec); }
float known() { return knownT; }
// masked robber goes plain-clothes out of sight: the description no longer fits
// a partner draws the cops off you: shed a star and the chase loses your scent
void distract() { if (H >= 1) { H = std::max(0.f, H - 1.2f); escapeT = 0; if (H < 1) H = 0; } }
void incognito() { if (H >= 1) { H = std::max(0.f, H - 1.f); if (H < 1) H = 0; escapeT = 0; } }
void tickKnown(float dt) {
    if (knownT <= 0) return;
    knownT -= dt;
    if (stars() == 0 && copSees(P.x, P.z, 22)) { crime(2, 0, P.x, P.z, false); showPopup("A COP RECOGNIZED YOU!"); knownT = std::max(knownT, 120.f); }
}
void clearUnseen() { if (H >= 1) { probLevel = H; probT = 10; } H = 0; done = 0; escapeT = 0; unseenT = 0; }
void reset() {
    H = 0; done = 0; escapeT = 0; probT = 0; unseenT = 0; seenD = 1e9f;
    desc = Desc(); zoneT = carHotT = susp = trackerT = knownT = dispatchT = 0; lostStars = 0; searchAnnounced = false; matchAny = true;   // your face, your clothes, the car, the calls already in: all of it
    peds::hangUp();
    peds::clearCops(); resetAir();
    for (auto &c : cars) if (c.cop && (c.ai == AI_PURSUIT || c.ai == AI_IDLE)) { c.ai = AI_TRAFFIC; traffic::initLane(c); }
}
static float pitCool = 0;
static void pitCheck(float dt);
void update(float dt) {
    // who can see you (5x a second): drives the radar/HUD flash, crime witnesses and the search
    if ((seenRefresh -= dt) <= 0) { seenRefresh = 0.2f; seenD = copSeesSlow(P.x, P.z, 90); }
    unseenRaw = seenD < 75 ? 0 : unseenRaw + dt; if (!P.hide) hid = false; else if (!hid && unseenRaw > 0.4f) hid = true;   // it only works if nobody watched you do it
    tickKnown(dt);
    if (probT > 0) probT -= dt;
    if (dispatchT > 0) dispatchT -= dt;
    if (trackerT > 0) { trackerT -= dt; if (trackerT <= 0 && stars() > 0) showPopup("TRACKER'S DEAD - THEY'RE BLIND NOW"); }
    matchAny = idMatch(ID_LOOK) || idMatch(ID_CAR) || idMatch(ID_PARTNER) || idMatch(ID_FACE);
    int s = stars();
    if (s <= 0) {
        // lingering heat (GTA 6): cops round where they lost you keep looking, and the plate stays on file a while
        if (zoneT > 0) zoneT -= dt;
        if (carHotT > 0) { carHotT -= dt; if (carHotT <= 0) desc.car = 0; }
        if (zoneT <= 0 && carHotT <= 0 && probT <= 0) desc.have = desc.partner = false;
        bool inZone = zoneT > 0 && (P.x - zoneX) * (P.x - zoneX) + (P.z - zoneZ) * (P.z - zoneZ) < zoneR * zoneR;
        bool car = idMatch(ID_CAR), look = idMatch(ID_LOOK), pal = idMatch(ID_PARTNER);
        const char *why = 0;
        if (inZone && (car || look || pal) && seenD < (car ? 45.f : 30.f)) why = car ? "THAT'S THE CAR! THEY'RE BACK ON YOU" : look ? "SAME GET-UP - A COP RECOGNIZED YOU" : "THE PAIR FROM BEFORE - THEY'RE ON YOU";
        else if (carHotT > 0 && car && seenD < 25) why = "PLATE MATCH! THEY'RE BACK ON YOU";
        susp = why ? susp + dt / 1.4f : std::max(0.f, susp - dt * 0.5f);
        if (susp >= 1) {
            susp = 0; zoneT = 0;
            crime((float)std::max(1, lostStars - 1), 0, P.x, P.z, false);
            showPopup(why);
            return;
        }
        if (inZone && (zoneSpawnT -= dt) <= 0) {   // extra patrols working the area
            zoneSpawnT = 6;
            int near = 0; for (auto &c : cars) if (c.cop && c.ai == AI_TRAFFIC && (c.x - P.x) * (c.x - P.x) + (c.z - P.z) * (c.z - P.z) < 200 * 200) near++;
            Car c; if (near < 3 && traffic::laneSpawn(70, 150, c, true)) { c.type = CAR_CRUISER; c.cop = true; c.ai = AI_TRAFFIC; addCar(c); }
        }
        H = 0; done = 0; unseenT = 0; searchAnnounced = false; dispatchT = 0;
        for (auto &c : cars) if (c.cop && (c.ai == AI_PURSUIT || (c.ai == AI_IDLE && c.crewOut == 0))) { c.ai = AI_TRAFFIC; traffic::initLane(c); }
        return;
    }
    if (seen()) {
        record();   // eyes on you: they see what you look like and what you're driving right now
        if (searchAnnounced && unseenT > 3) showPopup("SPOTTED!");
        unseenT = 0; searchAnnounced = false;
        lkX = P.x; lkZ = P.z; lkVX = lkVZ = 0;
        if (P.car >= 0) { lkVX = cars[P.car].vx; lkVZ = cars[P.car].vz; }
    } else {
        unseenT += dt;
        if (unseenT > 2.5f && dispatchT <= 0 && !searchAnnounced) { searchAnnounced = true; showPopup("THEY'VE LOST SIGHT OF YOU - STAY HIDDEN"); }
    }
    pitCheck(dt);
    // recruit nearby patrols, then top up with fresh units
    int want = std::min(7, s + (s >= 3 ? 1 : 0) + (s >= 5 ? 1 : 0)), have = 0;
    float nearest = 1e9f;
    for (auto &c : cars) {
        if (!c.cop || c.wrecked || c.health <= 0) continue;
        float dx = c.x - P.x, dz = c.z - P.z, d = sqrtf(dx * dx + dz * dz);
        if (c.ai == AI_TRAFFIC && d < 260) { c.ai = AI_PURSUIT; c.hasDriver = true; }
        if (c.ai == AI_PURSUIT || c.ai == AI_IDLE) { have++; nearest = std::min(nearest, d); }
        // from 3 stars the passenger leans out and shoots
        c.sirenT -= dt;
        if (s >= 3 && c.ai == AI_PURSUIT && d < 30 && d > 4 && c.sirenT <= 0 && weapons::clearShot(c.x, c.z, P.x, P.z, c.y + 1.8f)) {
            weapons::fire(c.type == CAR_MULE || c.unit == 2 ? weapons::W_SMG : weapons::W_PISTOL, c.x, c.z, c.y + 1.8f, atan2f(P.x - c.x, P.z - c.z), weapons::BY_COP, c.id, 0.1f);
            c.sirenT = c.type == CAR_MULE || c.unit == 2 ? 0.3f : 1.2f + (rand() % 100) / 150.f;
        }
    }
    for (auto &p : peds::list) if (p.cop && p.state == PED_COP_CHASE) {
        float dx = p.x - P.x, dz = p.z - P.z; nearest = std::min(nearest, sqrtf(dx * dx + dz * dz));
    }
    spawnT -= dt;
    if (have < want && spawnT <= 0) {
        Car c;
        if (traffic::laneSpawn(90, 160, c, true)) {
            // CTW's ladder: LCPD cruisers; 3 stars NOOSE Enforcers (tough); 4 FIB (fast, a bit softer); 6 the army (very hard to stop)
            c.cop = true; c.ai = AI_PURSUIT; c.type = CAR_CRUISER; c.unit = 0;
            int roll = rand() % 100;
            if (s >= 6 && roll < 45) { c.type = CAR_MULE; c.unit = 3; c.armor = 2.4f; }
            else if (s >= 4 && roll < (s >= 6 ? 65 : 35)) { c.type = CAR_VELA; c.unit = 2; c.color = 3; c.armor = 1.15f; }
            else if (s >= 3 && roll < (s >= 4 ? 70 : 40)) { c.type = CAR_MULE; c.unit = 1; c.armor = 1.6f; }
            addCar(c);
            spawnT = s >= 5 ? 1.2f : s >= 4 ? 1.5f : 3.f;
            static int lastAnnounce = 0;
            if (c.unit && c.unit > lastAnnounce) { lastAnnounce = c.unit; showPopup(c.unit == 3 ? "THE ARMY'S ROLLING IN!" : c.unit == 2 ? "FYI AGENTS INBOUND" : "SWOT TEAM DEPLOYED"); }
            if (s <= 2) lastAnnounce = 0;
        }
    }
    // GTA-style search: out of sight, the stars flash while they comb the area round where they last saw you.
    // Stay unseen and the heat cools a star at a time (faster once you're well clear of that spot); get spotted and it resets.
    float lx = P.x - lkX, lz = P.z - lkZ, fromLK = sqrtf(lx * lx + lz * lz);
    bool clear = fromLK > 60 + s * 15.f;
    if (seen() || dispatchT > 0) escapeT = 0;
    else if (nearest > (hid ? 13.f : 35.f)) {   // a unit driving past without seeing you only pauses the clock
        int m = idMatch(ID_LOOK) + idMatch(ID_CAR) + idMatch(ID_PARTNER) + idMatch(ID_FACE);
        float id = m == 0 ? 1.8f : 1.f / (1 + 0.25f * (m - 1));   // nothing on you matches: they cool off fast
        escapeT += dt * (clear ? 1.f : 0.45f) * id * (hid ? 2.4f : 1.f);
        if (escapeT > 7 + s * 1.5f) {
            probLevel = H; probT = 10;
            H = std::max(0.f, (float)s - 1.f + 0.05f); if (H < 1) H = 0;
            escapeT = 0; done = 0;
            showPopup(H < 1 ? "YOU LOST THEM - BUT THE AREA'S STILL HOT" : "LOSING THEM...");
            if (H < 1) { playerEmote(EM_FLIP); startZone(lkX, lkZ, s); }
        }
    }
}
// PIT manoeuvre (3+ stars): a cruiser alongside your back wheels noses in and sends you round
static void pitCheck(float dt) {
    if (pitCool > 0) pitCool -= dt;
    if (stars() < 3 || P.car < 0 || P.passenger || pitCool > 0) return;
    Car &pc = cars[P.car];
    float sp = carSpeed(pc); if (sp < 14 || pc.air) return;
    float fx = sinf(pc.h), fz = cosf(pc.h), rx = cosf(pc.h), rz = -sinf(pc.h), L = CAR_TYPES[pc.type].len * 0.5f;
    for (auto &c : cars) {
        if (!c.cop || c.ai != AI_PURSUIT || c.wrecked || &c == &pc) continue;
        float dx = c.x - pc.x, dz = c.z - pc.z;
        if (dx * dx + dz * dz > 49) continue;
        float lon = dx * fx + dz * fz, lat = dx * rx + dz * rz;
        float rvl = (c.vx - pc.vx) * rx + (c.vz - pc.vz) * rz;   // closing speed sideways
        if (lon < -L - 2.5f || lon > 0.5f || fabsf(lat) > 2.9f || fabsf(lat) < 0.8f) continue;
        if (rvl * lat > -2.f) continue;                            // not moving in on us
        float side = lat > 0 ? 1.f : -1.f;
        pc.spin += side * 3.4f; pc.gripK = 0.2f;                    // rear kicked out: we spin away from them
        pc.vx -= rx * side * 2.f; pc.vz -= rz * side * 2.f;
        pc.bump = std::max(pc.bump, 0.6f);
        pitCool = 7.f; showPopup("PIT MANOEUVRE!");
        return;
    }
}
}

// ---------------------------------------------------------------- air support + roadblocks (CTW: 4+ stars)
namespace police {
struct Heli { bool on = false; float x, z, y, h, vx, vz, hp, rotor, fireT, spotX, spotZ, leaveT; };
static Heli heli;
struct Block { uint32_t ids[2]; float t; bool strip = false; float sx = 0, sz = 0, sh = 0; };   // + a spike strip on the approach (4+ stars)
static std::vector<Block> blocks;
static float blockT = 0;
static float rnd() { return (rand() & 1023) / 1023.f; }

bool heliOn() { return heli.on; } static void heliDown(); bool heliAt(float &x, float &y, float &z) { if (!heli.on) return false; x = heli.x; y = heli.y; z = heli.z; return true; }
static void heliSpawn() {
    float a = rnd() * 2 * PI;
    heli = Heli(); heli.on = true; heli.x = P.x + cosf(a) * 220; heli.z = P.z + sinf(a) * 220; heli.y = P.y + 18;
    heli.h = atan2f(P.x - heli.x, P.z - heli.z); heli.vx = heli.vz = 0; heli.hp = 100; heli.rotor = 0; heli.fireT = 3;
    heli.spotX = heli.x; heli.spotZ = heli.z; heli.leaveT = 0;
    showPopup("POLICE CHOPPER INBOUND");
}
static void heliDown() {
    V3 p = {heli.x, world::height(heli.x, heli.z) + 1, heli.z};
    fx::explosion(p); shakeCamera(1.2f);
    float dx = P.x - heli.x, dz = P.z - heli.z, d = sqrtf(dx * dx + dz * dz);
    if (d < 9) hurtPlayer(70 * (1 - d / 9) * (jobs::gold(J_FIRE) ? 0.35f : 1.f), heli.x, heli.z, 9);
    heli.on = false;
    copCarWrecked(); copCarWrecked();   // worth two takedowns
    showPopup("CHOPPER DOWN!");
}
// player bullets: a ray from (x,z) heading h; anything within ~2.5 m of the line hits the chopper
void shotAt(float x, float z, float h, float range, float dmg) {
    if (!heli.on) return;
    float fx = sinf(h), fz = cosf(h), dx = heli.x - x, dz = heli.z - z;
    float along = dx * fx + dz * fz, side = fabsf(dx * fz - dz * fx);
    if (along < 0 || along > range + 20 || side > 3.f) return;
    heli.hp -= dmg;
    fx::sparks({heli.x, heli.y, heli.z});
    if (heli.hp <= 0) heliDown();
}
bool heliSees(float x, float z) {
    if (!heli.on) return false;
    float dx = heli.spotX - x, dz = heli.spotZ - z;
    return dx * dx + dz * dz < 16 * 16;
}
static void updateHeli(float dt) {
    int s = stars();
    if (!heli.on) { if (s >= 3) heliSpawn(); return; }   // CTW: the chopper joins at three stars
    heli.rotor += dt * 30;
    if (s < 3) {                                   // called off: fly away and despawn
        heli.leaveT += dt;
        heli.vx = sinf(heli.h) * 30; heli.vz = cosf(heli.h) * 30; heli.y += dt * 6;
        heli.x += heli.vx * dt; heli.z += heli.vz * dt;
        if (heli.leaveT > 8) heli.on = false;
        return;
    }
    // chase with lag: hovers off your shoulder, spotlight drifting after you
    // hover a little "up-screen" of you (away from the camera) so it's in shot
    // hold off to one side of you (screen-left or right), so it frames the action instead of covering it
    static float side = 1; if (rand() % 900 == 0) side = -side;
    float cy = cameraYaw(), bx = seen() ? P.x : heli.spotX, bz = seen() ? P.z : heli.spotZ;   // lost you: hover over the searchlight
    float tx = bx + cosf(cy) * 12 * side - sinf(cy) * 2, tz = bz - sinf(cy) * 12 * side - cosf(cy) * 2;
    float ax = (tx - heli.x) * 1.2f - heli.vx * 1.4f, az = (tz - heli.z) * 1.2f - heli.vz * 1.4f;
    float am = sqrtf(ax * ax + az * az), amax = 14;
    if (am > amax) { ax *= amax / am; az *= amax / am; }
    heli.vx += ax * dt; heli.vz += az * dt;
    float sp = sqrtf(heli.vx * heli.vx + heli.vz * heli.vz), top = 32;
    if (sp > top) { heli.vx *= top / sp; heli.vz *= top / sp; }
    heli.x += heli.vx * dt; heli.z += heli.vz * dt;
    float want = atan2f(P.x - heli.x, P.z - heli.z);
    heli.h = wrapAngle(heli.h + wrapAngle(want - heli.h) * clampf(2 * dt, 0, 1));
    {   // fly below the camera so it stays on screen, but clear of the rooftops
        float roofs = world::tallestNear(heli.x, heli.z, 12) + 3, cap = cameraHeight() - 20;
        heli.y = approach(heli.y, std::min(cap, std::max(roofs, P.y + 14)), 8 * dt);
    }
    float k = clampf(3.5f * dt, 0, 1);
    {
        float sx = P.x - heli.spotX, sz = P.z - heli.spotZ;
        bool hasYou = sx * sx + sz * sz < 26 * 26 || seenD < 60;
        static float sweep = 0; sweep += dt * 0.7f;
        float gx = hasYou ? P.x : lkX + cosf(sweep) * 30, gz = hasYou ? P.z : lkZ + sinf(sweep * 1.3f) * 30;
        heli.spotX += (gx - heli.spotX) * k * (hasYou ? 1.f : 0.5f); heli.spotZ += (gz - heli.spotZ) * k * (hasYou ? 1.f : 0.5f);
    }
    // marksman from 5 stars, only when the light is on you
    heli.fireT -= dt;
    if (s >= 5 && heli.fireT <= 0 && heliSees(P.x, P.z)) {
        float h = atan2f(P.x - heli.x, P.z - heli.z);
        weapons::fire(weapons::W_SMG, heli.x, heli.z, P.y + 1.5f, h, weapons::BY_COP, 0, 0.08f);
        heli.fireT = 0.25f;
        static int burst; if (++burst % 5 == 0) heli.fireT = 2.2f;
    }
}
// roadblocks: two cruisers nosed across the road ahead, cops behind them
static void updateBlocks(float dt) {
    for (size_t i = 0; i < blocks.size(); i++) {
        blocks[i].t += dt;
        bool far = true;
        for (uint32_t id : blocks[i].ids) if (Car *c = carById(id)) {
            float dx = c->x - P.x, dz = c->z - P.z;
            if (dx * dx + dz * dz < 300 * 300) far = false;
        }
        Block &bk = blocks[i];
        if (bk.strip && P.car >= 0 && !P.passenger) {   // drove over the spikes?
            Car &pc = cars[P.car];
            float dx = pc.x - bk.sx, dz = pc.z - bk.sz, along = dx * sinf(bk.sh) + dz * cosf(bk.sh), across = dx * cosf(bk.sh) - dz * sinf(bk.sh);
            if (!pc.flat && !pc.air && fabsf(along) < 4.2f && fabsf(across) < 1.6f) {
                pc.flat = true; pc.bump = std::max(pc.bump, 0.5f); pc.gripK = 0.3f;
                showPopup("SPIKE STRIP! TYRES SHREDDED - SPRAY & PRAY FIXES THEM");
            }
        }
        if (far || blocks[i].t > 90) {
            for (uint32_t id : blocks[i].ids) if (Car *c = carById(id)) { c->ai = AI_PURSUIT; c->hasDriver = true; }
            blocks.erase(blocks.begin() + i); i--;
        }
    }
    if (stars() < 3 || P.car < 0 || blocks.size() >= 2) return;
    if ((blockT -= dt) > 0) return;
    blockT = 1;                                        // retry soon unless a roadblock actually goes up
    Car &pc = cars[P.car];
    float sp = carSpeed(pc);
    if (sp < 12) return;
    float fx = sinf(pc.h), fz = cosf(pc.h);
    float ax = pc.x + fx * 150, az = pc.z + fz * 150, x, z;
    if (!world::nearestCell(ax, az, world::C_ROAD, 30, x, z)) return;
    float bx = fmodf(x, 96.f), bz = fmodf(z, 96.f);
    bool ns = bx < 16 && bz >= 16, ew = bz < 16 && bx >= 16;
    if (!ns && !ew) return;                            // not mid-block: skip intersections
    float cx = ns ? floorf(x / 96) * 96 + 8 : x, cz = ew ? floorf(z / 96) * 96 + 8 : z;   // road centre line
    Block b; b.t = 0; int n = 0; const float yx = pc.x, yz = pc.z;   // where you are, before two more cars turn up and the list moves
    for (int s = -1; s <= 1; s += 2) {
        Car c; c.type = CAR_CRUISER; c.cop = true; c.ai = AI_IDLE; c.hasDriver = false; c.lights = true;
        c.x = cx + (ns ? s * 3.4f : 0); c.z = cz + (ew ? s * 3.4f : 0);
        c.h = (ns ? PI / 2 : 0) + s * 0.35f; c.y = world::height(c.x, c.z);
        bool clear = true; for (auto &o : cars) if (fabsf(o.x - c.x) < 5 && fabsf(o.z - c.z) < 5) clear = false;
        if (!clear) continue;
        int idx = addCar(c);
        b.ids[n++] = cars[idx].id;
        peds::spawnCops(cars[idx], 1);
    }
    if (n == 2 && stars() >= 4) {   // spikes laid across the road 20 m before the cars, on your side
        float dx = yx - cx, dz = yz - cz;
        float ux = ns ? 0.f : (dx > 0 ? 1.f : -1.f), uz = ns ? (dz > 0 ? 1.f : -1.f) : 0.f;
        b.strip = true; b.sx = cx + ux * 20; b.sz = cz + uz * 20; b.sh = ns ? PI / 2 : 0;   // strip runs across the road
    }
    if (n == 2) { blocks.push_back(b); showPopup(b.strip ? "ROADBLOCK + SPIKES AHEAD!" : "ROADBLOCK AHEAD!"); blockT = stars() >= 5 ? 12 : 20; }
    else for (int i = 0; i < n; i++) if (Car *c = carById(b.ids[i])) c->ai = AI_PURSUIT;
}
void updateAir(float dt) {
    updateHeli(dt); updateBlocks(dt);
}
void resetAir() { heli.on = false; blocks.clear(); }
static void drawStrips() {
    MeshBuilder m;
    for (auto &b : blocks) if (b.strip) {
        float dx = b.sx - P.x, dz = b.sz - P.z; if (dx * dx + dz * dz > 200 * 200) continue;
        float y = world::height(b.sx, b.sz);
        m.obox({b.sx, y + 0.06f, b.sz}, 0.35f, 0.06f, 4.2f, b.sh, rgb(30, 30, 34));
        float ax = sinf(b.sh), az = cosf(b.sh);
        for (int k = -6; k <= 6; k++) m.obox({b.sx + ax * k * 0.65f, y + 0.16f, b.sz + az * k * 0.65f}, 0.12f, 0.1f, 0.12f, b.sh + 0.785f, rgb(200, 200, 210));
    }
    if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size());
}
void drawAir(float t, float night) {
    drawStrips();
    if (!heli.on) return;
    static MeshBuilder m; m.clear();
    float y = heli.y, fx = sinf(heli.h), fz = cosf(heli.h);
    float bank = clampf((heli.vx * cosf(heli.h) - heli.vz * sinf(heli.h)) * 0.02f, -0.3f, 0.3f);
    // body built in local space, then placed with a matrix
    RGB body = rgb(25, 30, 60), stripe = rgb(235, 235, 240);
    m.box(-0.9f, -0.8f, -1.6f, 0.9f, 0.8f, 1.8f, body);
    m.box(-0.75f, -0.4f, 1.6f, 0.75f, 0.6f, 2.5f, rgb(70, 110, 150));      // glass nose
    m.box(-0.92f, -0.2f, -1.6f, 0.92f, 0.05f, 1.6f, stripe);
    m.box(-0.25f, -0.1f, -6.2f, 0.25f, 0.35f, -1.6f, body);                 // tail boom
    m.box(-0.08f, -0.1f, -6.3f, 0.08f, 1.4f, -5.6f, body);                  // fin
    m.box(-1.0f, -1.3f, -1.2f, -0.9f, -1.2f, 1.4f, rgb(40, 40, 45));        // skids
    m.box(0.9f, -1.3f, -1.2f, 1.0f, -1.2f, 1.4f, rgb(40, 40, 45));
    m.box(-0.2f, 0.8f, -0.2f, 0.2f, 1.1f, 0.2f, rgb(40, 40, 45));
    for (int i = 0; i < 2; i++) {                                            // main rotor: two blades
        float a = heli.rotor + i * PI / 2, ca = cosf(a) * 4.2f, sa = sinf(a) * 4.2f, w = 0.16f;
        float px = -sa * w / 4.2f, pz = ca * w / 4.2f;
        m.quad({-ca + px, 1.15f, -sa + pz}, {ca + px, 1.15f, sa + pz}, {ca - px, 1.15f, sa - pz}, {-ca - px, 1.15f, -sa - pz}, rgb(20, 20, 22));
    }
    bool flash = fmodf(t, 0.8f) < 0.4f;
    m.box(-0.12f, -0.9f, -0.12f, 0.12f, -0.75f, 0.12f, flash ? rgb(255, 40, 40) : rgb(40, 60, 255));
    M4 mat = m4trans(heli.x, y, heli.z) * m4roty(heli.h) * m4rotz(bank) * m4rotx(0.12f) * m4scale(0.8f);
    glPushMatrix(); glMultMatrixf(mat.m);
    drawArrays(m.v.data(), (int)m.v.size());
    glPopMatrix();
    (void)fx; (void)fz;
    // ground shadow + searchlight pool
    static VtxVec g; g.clear();
    auto disc = [&](float x, float z, float r, RGB c, uint8_t a) {
        float gy = world::height(x, z) + 0.35f;
        Vtx q[6] = {{x-r,gy,z-r,0,0,c.r,c.g,c.b,a},{x+r,gy,z-r,1,0,c.r,c.g,c.b,a},{x+r,gy,z+r,1,1,c.r,c.g,c.b,a},
                    {x-r,gy,z-r,0,0,c.r,c.g,c.b,a},{x+r,gy,z+r,1,1,c.r,c.g,c.b,a},{x-r,gy,z+r,0,1,c.r,c.g,c.b,a}};
        g.insert(g.end(), q, q + 6);
    };
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
    glEnable(GL_BLEND); glDepthMask(GL_FALSE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    { float gy = world::height(heli.x, heli.z), up = std::min(heli.y - gy, 30.f), kx, kz; weather::shadowDir(kx, kz); disc(heli.x + kx * up, heli.z + kz * up, 4, rgb(0, 0, 0), (uint8_t)(120 * weather::sun())); }
    drawArrays(g.data(), (int)g.size()); g.clear();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    disc(heli.spotX, heli.spotZ, 14, rgb(255, 246, 206), (uint8_t)(34 + night * 62));   // bright enough to know you're in it, not so bright that you can't see who's hitting you
    disc(heli.spotX, heli.spotZ, 7, rgb(255, 250, 226), (uint8_t)(18 + night * 36));
    drawArrays(g.data(), (int)g.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
bool heliBlip(float &x, float &z) { x = heli.x; z = heli.z; return heli.on; }
}
