#include <time.h>
extern int gpsRuns;
// San Ferro: main loop, player, camera, HUD.
#include "tread.h"
#include "sideshow.h"
#include "beat.h"
#include "kit.h"
#include "wham.h"
#include "walkin.h"
#include "club.h"
#include "spot.h"
#include "sets.h"
#include "fetch.h"
#include "wear.h"
#include "platform.h"
#include "boot.h"
#include "wear.h"
#include "mapicons.h"
#include "render.h"
extern long vboBytes;
#include "world.h"
#include "model.h"
#include "vehicle.h"
#include "par.h"
#include "taxi.h"
#include "rideme.h"
#include "game.h"
#include "prof.h"
#include "audio.h"
#include "texts.h"
#include "act.h"
#include "stage.h"
#include "town.h"
#include "radio.h"
#include "mart.h"
#include "web.h"
#include <functional>
static std::function<void(float, float, RGB, const char *, bool)> radarBlip;
float crewDrawScale = 1;   // safehouse rooms draw people life-size (the street view exaggerates them)
#include "hud.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <vector>
#include <algorithm>

Player P;
std::vector<Car> cars;
#include "animator.h"
#include "saddle.h"
#include "home.h"
static const int NMODELS = 3;
static unsigned shownN = 1; static Model models[NMODELS];   // 0 = Neato, 1 = Nyx, 2 = Nexa (crew slots 0..2): same rig and animation list, different mesh
static float MODEL_SCALE[NMODELS] = {1.f, 0.94f, 1.15f};   // Nyx is the short sister, Nexa the tall older one
static Model *nmp = &models[0];
#define neato (*nmp)
struct ModelInfo { int headV = 0; V3 headLo = {0, 0, 0}, headHi = {0, 0, 0}; };
static ModelInfo minfo[NMODELS]; static int curModel = 0;
static int A_IDLE, A_WALK, A_PUNCH, A_DOWN, A_AIM, A_SURPRISED, headV = 0;
static Animator animr[NMODELS]; static float animDt = 0;   // one per sister; animDt = this frame's real time step
static V3 headLo, headHi;   // head bounds relative to headV (idle pose): where hats and glasses sit
// emotes: one-shot reactions and idle fidgets
static const char *EMOTE_ANIM[NEMOTES] = {"Power", "Laugh", "Shrug", "Surprised", "Wave", "Cross", "Think", "Flip"};
static int emA[NEMOTES], emote = -1;
static float emoteT = 0, stillT = 0;
// getting in and out of cars: walk to the door, open it, (haul the driver out,) climb in. The car only becomes yours at the end
enum { BD_NONE, BD_IN, BD_JACK, BD_OUT };
static struct Board { int kind = 0; uint32_t car = 0; float t = 0, side = 1, walk = 0; bool thrown = false; int ai = 0; } board;
static float boardLen(int kind) { using namespace clip; return neato.len(id[kind == BD_JACK ? CARJACK : kind == BD_OUT ? CAROUT : CARIN]); }
static void selectModel(int m) {   // crew slot 1 is Nyx; everyone else wears Neato's mesh. Anim indices match (same --anim list)
    if (m < 0 || m >= NMODELS || models[m].anims.empty()) m = 0;
    if (m == curModel) return;
    minfo[curModel] = {headV, headLo, headHi};
    curModel = m; nmp = &models[m];
    headV = minfo[m].headV; headLo = minfo[m].headLo; headHi = minfo[m].headHi;
}
struct Outfit {   // while this is alive the model wears what its owner bought (wear.cpp)
    GLuint was[12]; int m, n = 0; Outfit(int who) : m(curModel) { if (who != curModel || !wear::has(who)) return; n = std::min(12, (int)models[m].tex.size()); for (int i = 0; i < n; i++) { was[i] = models[m].tex[i]; if (GLuint t = wear::tex(who, i)) models[m].tex[i] = t; } }
    void off() { for (int i = 0; i < n; i++) models[m].tex[i] = was[i]; n = 0; } ~Outfit() { off(); }
};
static float animLen(int a) { return neato.len(a); }
void emoteOff() { emote = -1; stillT = 0; }
void playerEmote(int e) {
    if (P.car >= 0 || P.downT > 0 || board.kind || e < 0 || e >= NEMOTES || emA[e] < 0) return;
    emote = e; emoteT = 0; stillT = 0; if (e == EM_CHEER) crew::react(e);
}
static const char *HOME_ANIM[NHA] = {"SitPhone", "SitGame", "Sleep", "Arcade", "DanceA", "DanceB", "Drink", "Pet", "Write", "Yoga", "Primp", "FloorEat", "Text", "Ride", "RideR"}; static int homeA[NHA];
int homeClip(int a) { return a < 0 || a >= NHA || homeA[a] <= 0 ? -1 : homeA[a]; }   // the same place in all three of their files
float emoteLen(int e) { return e < 0 || e >= NEMOTES || emA[e] < 0 ? 0 : animLen(emA[e]); }
void bodyClip(Player &p, const char *c, bool whole) { for (int i = 0; i < clip::COUNT; i++) if (!strcmp(clip::NAME[i], c)) { if (whole) { p.oneClip = i; p.oneN++; } else { p.bitClip = i; p.bitN++; } return; } }
static void poseOf(AnimIn &an, const Player &p) { an.turnN = p.turnN; an.oneN = p.oneN; an.oneClip = p.oneClip; an.bitN = p.bitN; an.bitClip = p.bitClip; an.hold = p.hold; an.look = p.look; an.nod = p.nod; an.lookW = p.lookW; }
static uint32_t nextCarId = 1; static const char *prompt(); static const char *lSays = ""; /* what L would do right now, in words */ static float doorBack(const Car &c);
enum { ST_PLAY, ST_BUSTED, ST_WASTED };
#include "gps.h"
static bool autoDrive = false; static float racerK = 0;   // test harness: drives the race for you, this well
#ifndef __vita__
// test harness: somebody with thumbs. Foot down, a look down the road, a tenth of a second late, on the brakes for corners (1) or not (2)
static int thumbs = 0; static bool thAuto = false; static float thX = 0, thZ = 0; static struct { float t, drift, maxV, dist, worst, off; int bumps, n, slides, spins; } th; static uint32_t thRnd = 1;
static CarInput thumbDrive(Car &c, float dt) {
    static std::vector<V3> way; static float re = 0, late[4] = {0}; static int li = 0; CarInput in = {0, 0, 0, false};
    if (thAuto) { const char *g; float x, z; if (!story::target(x, z, g)) { in.brake = hypotf(c.vx, c.vz) > 2; return in; } if (thX != x || thZ != z) re = 0; thX = x; thZ = z; if (hypotf(c.x - thX, c.z - thZ) < 9.f + hypotf(c.vx, c.vz) * 0.45f) { in.brake = hypotf(c.vx, c.vz) > 2.f; if (hypotf(c.x - thX, c.z - thZ) < 13) return in; in.brake = 0; } }   // wherever the job says, and stop there
    if (hypotf(c.x - thX, c.z - thZ) < 22) { if (!th.n || th.t > 0) th.n++; th.t = std::max(th.t, 0.01f); }
    if ((re -= dt) <= 0) { re = 0.25f; way.clear(); gps::line(c.x, c.z, thX, thZ, way, 0); }
    const float v = sqrtf(c.vx * c.vx + c.vz * c.vz), a = v > 3 ? atan2f(c.vx, c.vz) : c.h; if (way.size() < 2) { in.throttle = 0.4f; return in; }
    // where to look: along the route, from the bit of it nearest the car
    int bi = 0; float bt = 0, bd = 1e9f; for (int i = 0; i + 1 < (int)way.size() && i < 60; i++) { const float dx = way[i + 1].x - way[i].x, dz = way[i + 1].z - way[i].z, l2 = dx * dx + dz * dz + 1e-6f, t = clampf(((c.x - way[i].x) * dx + (c.z - way[i].z) * dz) / l2, 0, 1), d = hypotf(way[i].x + dx * t - c.x, way[i].z + dz * t - c.z); if (d < bd - 0.01f) { bd = d; bi = i; bt = t; } }
    auto at = [&](float s, float &x, float &z) { float t = bt; for (int i = bi; i + 1 < (int)way.size(); i++, t = 0) { const float l = hypotf(way[i + 1].x - way[i].x, way[i + 1].z - way[i].z), left = l * (1 - t); if (s <= left || i + 2 == (int)way.size()) { const float q = std::min(1.f, t + s / std::max(l, 1e-3f)); x = way[i].x + (way[i + 1].x - way[i].x) * q; z = way[i].z + (way[i + 1].z - way[i].z) * q; return; } s -= left; } };
    float x = c.x, z = c.z, x2, z2; at(7 + v * 0.55f, x, z); const float err = wrapAngle(atan2f(x - c.x, z - c.z) - a);
    late[li] = clampf(-err * 2.4f, -1, 1); li = (li + 1) % 4; in.steer = late[li]; in.throttle = 1;
    if (abs(thumbs) == 1) for (float s = 10; s < 90; s += 8) { float x1, z1; at(s, x1, z1); at(s + 12, x2, z2); if (hypotf(x2 - x1, z2 - z1) < 3) break; const float b = fabsf(wrapAngle(atan2f(x2 - x1, z2 - z1) - a)); if (b > 0.7f) { const float ok = 15 + std::max(0.f, s - 14) * 0.75f; if (v > ok) { in.throttle = 0; in.brake = 1; } break; } }
    static float foot = 0; foot = std::max(0.f, foot - dt); if (in.brake > 0 && foot <= 0) foot = 0.4f; if (foot > 0) { in.brake = foot > 0.06f ? 1.f : 0.f; in.throttle = 0; }   // nobody's thumb goes on and off thirty times a second
    if (getenv("SF_EMPTY")) for (int i = (int)cars.size() - 1; i >= 0; i--) if (i != P.car && hypotf(cars[i].x - c.x, cars[i].z - c.z) < 200 && !(cars[i].ai == AI_GANG && thumbs < 0)) { cars[i].x += 900; cars[i].vx = cars[i].vz = 0; cars[i].hasDriver = false; cars[i].ai = AI_NONE; }
    static bool was = false; const float ang = v > 4 ? fabsf(wrapAngle(c.h - a)) : 0; th.t += dt; th.drift += c.drift > 0 ? dt : 0; th.slides += c.drift > 0 && !was; was = c.drift > 0; th.maxV = std::max(th.maxV, v); th.dist += v * dt; th.worst = std::max(th.worst, ang); th.off += bd > 9 ? dt : 0; if (c.bump > 0.3f) th.bumps++; if (ang > 1.4f) th.spins++; return in;
}
#endif
static bool handsFull() { return sneak::busy() || wires::on(); }   // a lock, or somebody else's dashboard: the camera leaves room for it and nothing else gets the buttons
static uint32_t bustCarId = 0;
static int lockPed = -1; static uint32_t lockKey = 0; static float lockAt = -9;
static float clock_ = 0;
int lockedPed() { if (clock_ - lockAt > 0.25f) return -1; for (size_t i = 0; i < peds::list.size(); i++) if ((uint32_t)peds::list[i].look == lockKey && peds::list[i].state != PED_DEAD) return (int)i; return -1; }
static bool rideLock = false, rideCar = false; static float rideX = 0, rideZ = 0, rideR = 1.5f;   // passenger-seat lock-on
static struct { bool on = false; int idx = -1; float x = 0, z = 0, idle = 0; } hard;
// CTW hotwire: parked sports cars need the right stick spun (or the screen rubbed) to start
static float aimX, aimY; // test harness right stick override
V3 hudEye = {0, 60, 0};
static int gameState = ST_PLAY; static float stateT = 0;
static float camX, camZ, camY, camYaw = PI, camH = 26, shake;
float cameraHeight() { return camY + camH; }
float cameraYaw() { return camYaw; }
float minutes = 17 * 60 + 10; int day = 0;
int money = 500;
static int lastDistrict = -1; static float districtT = 0; static char popup[48];
static float popupT = 0; static char popup2[72];
int g_quality = 0;   // auto quality governor (see main loop)
static int footWay = 0; static void followArrows(Input &in, float dt);   // test harness: somebody on foot who does exactly what the arrows on the ground say
static float hintT = 12; static bool showDebug = false, hideHUD = false; static float fps = 30;
static const char *DAYS[] = {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"};

static float nightFactor() {
    float h = minutes / 60.f;
    if (h >= 21 || h < 5) return 1;
    if (h >= 18) return (h - 18) / 3.f;
    if (h < 7) return 1 - (h - 5) / 2.f;
    return 0;
}
static RGB ambient() { return weather::todAmbient(minutes / 60.f); }   // weather.cpp owns the palette
// parked cars: every kerb spot of the loaded blocks is remembered, but only the ones near you hold a car
struct Spot { world::Spawn s; uint32_t car = 0; bool gone = false; };
static std::vector<Spot> spots;
static void spawnCars() {
    auto &sp = world::pendingSpawns();
    for (auto &s : sp) {
        bool dup = false; for (auto &q : spots) if (fabsf(q.s.x - s.x) < 5.5f && fabsf(q.s.z - s.z) < 5.5f) { dup = true; break; }
        if (!dup && !jobs::depotSpot(s.x, s.z, 11)) { Spot q; q.s = s;
            if ((s.seed >> 13) % 9 == 0 && s.type != CAR_CRUISER && !isBoat(s.type) && s.type != CAR_TRAM) {   // a space with bikes in it: two or three, back wheel to the kerb
                const int n = 2 + (s.seed >> 17) % 2, kind = world::localBike(world::districtAt(s.x, s.z), ((s.seed >> 19) & 255) / 256.f); for (int k = 0; k < n; k++) { Spot b = q; const float o = (k - (n - 1) * 0.5f) * 1.75f; b.s.x += sinf(s.heading) * o; b.s.z += cosf(s.heading) * o; b.s.heading = wrapAngle(s.heading - PI / 2 + 0.18f * ((int)((s.seed >> (4 + k)) & 3) - 1.5f)); b.s.seed = hash32(s.seed + k * 77u); b.s.type = k == 1 && (s.seed >> 21 & 1) ? (int)CAR_NOBRAKES : kind; spots.push_back(b); } continue; }
            spots.push_back(q); }
    }
    sp.clear();
    const float IN = 150.f, OUT = 210.f;
    for (size_t i = 0; i < spots.size();) {
        Spot &q = spots[i]; float dx = q.s.x - P.x, dz = q.s.z - P.z, d2 = dx * dx + dz * dz;
        if (d2 > 760.f * 760.f) { spots[i] = spots.back(); spots.pop_back(); continue; }   // its block is unloaded: comes back fresh next time
        if (q.car) {
            Car *c = carById(q.car);
            if (!c || c->ai != AI_NONE || c->driven || c->personal >= 0) { q.car = 0; q.gone = true; }                   // taken
            else if (d2 > OUT * OUT) {
                bool moved = fabsf(c->x - q.s.x) + fabsf(c->z - q.s.z) > 3 || c->wrecked || c->health < 95; if (c->trunk.empty() && !c->job) { int k = (int)(c - &cars[0]); if (k != P.car) removeCar(k); q.car = 0; q.gone = moved; }
            }
        } else if (!q.gone && d2 < IN * IN && cars.size() < 78) {
            bool near = false; const bool two = isBike(q.s.type); for (auto &c : cars) { const float r = two ? isBike(c.type) ? 1.3f : 4.2f : 6.3f; if (fabsf(c.x - q.s.x) < r && fabsf(c.z - q.s.z) < r) { near = true; break; } }
            if (!near) {
                Car c; c.type = q.s.type; c.color = (int)(q.s.seed % 10); c.x = q.s.x; c.z = q.s.z; c.h = q.s.heading;
                c.y = world::height(c.x, c.z); c.lights = (q.s.seed >> 8) % 3 == 0; c.cop = c.type == CAR_CRUISER; c.locked = !c.cop && !isBoat(c.type) && !isBike(c.type) && (c.type == CAR_VELA || c.type == CAR_RAGAZZA || (q.s.seed >> 11) % 100 < 52);
                q.car = cars[addCar(c)].id;
            }
        }
        i++;
    }
    // drop abandoned cars far away
    for (int i = (int)cars.size() - 1; i >= 0; i--) {
        if (i == P.car || cars[i].ai != AI_NONE || cars[i].personal >= 0 || !cars[i].trunk.empty() || cars[i].job) continue;
        float dx = cars[i].x - P.x, dz = cars[i].z - P.z;
        if (dx * dx + dz * dz > 420.f * 420.f) removeCar(i);
    }
}
void showPopup(const char *a) { plat_log("popup: %s", a); if (story::lesson() && (!strcmp(a, "ARRIVED") || strstr(a, "ROBBERY OPPORTUNITY") || (strstr(a, "DEALER FOUND") && strcmp(story::title(), "SPECIAL BLEND")))) return;   // not while somebody's explaining something else
    snprintf(popup2, sizeof popup2, "%s", a); popupT = 3.f; audio::popup(); { char c[112]; hud::commas(c, sizeof c, a); hud::pushPopup(c); } if (getenv("SF_LOG")) printf("POPUP: %s (in car: %d, bags %d, value %d)\n", a, P.car >= 0, (int)econ::mine().size(), econ::valueCarried()); }
bool playing() { return gameState == ST_PLAY; }
void shakeCamera(float a) { shake = std::max(shake, a); }
static float hitStop = 0, hitStopWait = 0;   // a few frames of near-freeze when something connects
static void freeze(float t); void hitPause(float t) { freeze(t); }
bool heldStill() { return hitStop > 0; } static int frameNo = 0; int hitFrame() { return frameNo; }
static void freeze(float t) { if (hitStopWait > 0) return; if (getenv("SF_LOG")) printf("FREEZE %.3f\n", t); hitStop = t; hitStopWait = t + 0.12f; }
// ids are handed out in increasing order and cars only ever get appended (addCar) or erased
// in place (removeCar), so the vector stays sorted by id: binary search instead of a linear scan
Car *carById(uint32_t id) {
    if (!id) return 0;
    size_t lo = 0, hi = cars.size();
    while (lo < hi) { size_t mid = (lo + hi) >> 1; if (cars[mid].id < id) lo = mid + 1; else hi = mid; }
    return lo < cars.size() && cars[lo].id == id ? &cars[lo] : 0;
}
int addCar(const Car &c) {
#ifndef SF_HARSH
    if (cars.capacity() < 320) cars.reserve(320);   // more than there ever are: so the list stays put, and nobody's left holding a car that's moved
#endif
    cars.push_back(c); cars.back().id = nextCarId++; return (int)cars.size() - 1; }
void removeCar(int i) {
    if (i == P.car) return;
    cars.erase(cars.begin() + i);
#ifdef SF_HARSH
    cars.shrink_to_fit();   // test builds: everything moves, so anybody still holding on to one gets caught
#endif
    if (P.car > i) P.car--;
}
void hurtPlayer(float dmg, float fx, float fz, float knock) {
    static const bool hlog = getenv("SF_LOG") != 0; if (hlog && P.health > 0) printf("HURT %.0f of %.0f from %.1f %.1f at %.1f %.1f stars %d\n", dmg, P.health, fx, fz, P.x, P.z, police::stars());
    if (gameState != ST_PLAY) return;
    if (P.car < 0 && P.rollT > 0.14f) return;   // rolling: it goes right past you
    P.health -= dmg;
    if (P.car < 0) {
        float dx = P.x - fx, dz = P.z - fz, l = sqrtf(dx * dx + dz * dz) + 1e-4f;
        P.hitDir = l > 0.05f ? wrapAngle(atan2f(-dx, -dz) - P.h) : 0;
        if (knock > 0) {
            P.vx = dx / l * knock; P.vz = dz / l * knock;
            bool floor = knock > 3; if (floor || P.downT <= 0) P.stagger = !floor;   // fists and nightsticks stagger you; cars and blasts put you on your back
            P.downT = std::max(P.downT, floor ? 1.2f : 0.4f); wham::kick(dx / l, dz / l, std::min(0.9f, 0.22f + knock * 0.07f)); if (floor) { const float t = 0.34f; wham::landSoon(P.x + P.vx * t * 0.7f, P.z + P.vz * t * 0.7f, std::min(1.5f, knock / 6), t); }
        }
        if (P.downT <= 0 || P.stagger) P.hitN++;
    }
    shakeCamera(0.3f);
}
static void carCollisions() {
    // sweep along x for candidate pairs (generous 16 m margin vs the 10 m test below, so pushes
    // made earlier this frame can't hide a pair), then resolve them in the same i<j order as before
    static std::vector<int> ord; static std::vector<std::pair<int, int>> pairs;
    int n = (int)cars.size(); ord.resize(n); pairs.clear();
    for (int i = 0; i < n; i++) ord[i] = i;
    std::sort(ord.begin(), ord.end(), [](int a, int b) { return cars[a].x < cars[b].x; });
    for (int s = 0; s < n; s++) for (int t = s + 1; t < n && cars[ord[t]].x - cars[ord[s]].x < 16; t++)
        if (fabsf(cars[ord[t]].z - cars[ord[s]].z) < 16) pairs.push_back({std::min(ord[s], ord[t]), std::max(ord[s], ord[t])});
    std::sort(pairs.begin(), pairs.end());
    for (auto &pr : pairs) {
        Car &a = cars[pr.first], &b = cars[pr.second];
        float dx = a.x - b.x, dz = a.z - b.z; if (dx * dx + dz * dz > 100) continue;
        float ca[2][2], cb[2][2], ra, rb; carCircles(a, ca, ra); carCircles(b, cb, rb);
        for (int p = 0; p < 2; p++) for (int q = 0; q < 2; q++) {
            float ex = ca[p][0] - cb[q][0], ez = ca[p][1] - cb[q][1], d2 = ex * ex + ez * ez, rr = ra + rb;
            if (d2 >= rr * rr || d2 < 1e-6f) continue;
            float d = sqrtf(d2), nx = ex / d, nz = ez / d, pen = rr - d;
            float ma = CAR_TYPES[a.type].mass * (a.driven || a.ai == AI_CREW ? 1.5f : 1.f), mb = CAR_TYPES[b.type].mass * (b.driven || b.ai == AI_CREW ? 1.5f : 1.f);
            float wa = mb / (ma + mb), wb = ma / (ma + mb);
            a.x += nx * pen * wa; a.z += nz * pen * wa; b.x -= nx * pen * wb; b.z -= nz * pen * wb;
            float rv = (a.vx - b.vx) * nx + (a.vz - b.vz) * nz;
            if (rv < 0) {
                float imp = -1.3f * rv / (1 / ma + 1 / mb);
                a.vx += imp / ma * nx; a.vz += imp / ma * nz; b.vx -= imp / mb * nx; b.vz -= imp / mb * nz;
                // off-centre hits spin the car
                a.h = wrapAngle(a.h + (p == 0 ? 1 : -1) * rv * 0.006f); b.h = wrapAngle(b.h - (q == 0 ? 1 : -1) * rv * 0.006f);
                { const V3 at = {(ca[p][0] + cb[q][0]) / 2, (a.y + b.y) / 2, (ca[p][1] + cb[q][1]) / 2}; const bool aFirst = P.car < 0 || &cars[P.car] != &b; wham::crash(aFirst ? a : b, at, aFirst ? nx : -nx, aFirst ? nz : -nz, -rv * (aFirst ? wa : wb) * 1.4f); wham::crash(aFirst ? b : a, at, aFirst ? -nx : nx, aFirst ? -nz : nz, -rv * (aFirst ? wb : wa) * 1.4f); }
                if (-rv > 2) { if (a.driven) a.shoved = 0.7f; if (b.driven) b.shoved = 0.7f; }
                float s = -rv * 0.06f; a.bump = std::max(a.bump, s); b.bump = std::max(b.bump, s);
                if (-rv > 5) { damageCar(a, (-rv - 5) * 1.3f * mb); damageCar(b, (-rv - 5) * 1.3f * ma); }
                if (-rv > 4) { addDent(a, cb[q][0], cb[q][1], -rv * wa * 1.7f + 1); addDent(b, ca[p][0], ca[p][1], -rv * wb * 1.7f + 1); }
                bool pa = P.car >= 0 && &cars[P.car] == &a, pb = P.car >= 0 && &cars[P.car] == &b;
                if (-rv > 4 && ((pa && b.cop) || (pb && a.cop)) && police::stars() == 0 && !P.passenger) police::crime(1, 0.2f, a.x, a.z, false);
            }
        }
    }
}
static void enterCar(int best);
static char lastCmd[40]; static int cmdAge = 999;   // test harness: what it was last told to do, and how many frames ago
static void debugCmd(const char *s);
#ifndef __vita__
// test harness: how well is everybody driving? Seconds, speed, bumps, crashes, time on the pavement, time stood still, and anybody stuck for good
struct Meter { float t = 0, d = 0, off = 0, still = 0, top = 0; int hits = 0, hard = 0, jams = 0, revs = 0; }; static Meter meters[12]; static bool aiMeter = false;
struct MeterCar { uint32_t id = 0; float still = 0, cool = 0, v = 0; bool rev = false, parked = false, air = false; }; static std::vector<MeterCar> meterCars;
static void meterTick(float dt) {
    for (auto &c : cars) {
        if (c.wrecked || !c.hasDriver || c.driven || isBoat(c.type) || c.ai == AI_NONE || c.ai == AI_CABLE || c.ai == AI_IDLE) continue; Meter &m = meters[c.ai == AI_TRAFFIC && c.cop ? 11 : c.ai]; MeterCar *q = 0; for (auto &k : meterCars) if (k.id == c.id) q = &k; if (!q) { meterCars.push_back(MeterCar()); q = &meterCars.back(); q->id = c.id; }
        const float sp = hypotf(c.vx, c.vz); m.t += dt; m.d += sp * dt; m.top = std::max(m.top, sp); if (!world::drivable(world::cellAt(c.x, c.z))) m.off += dt; q->cool -= dt; if (c.bump > 0.2f && q->cool <= 0) { q->cool = 0.6f; if (!q->air) { m.hits++; if (c.bump > 0.6f) m.hard++; } if (getenv("SF_HITLOG")) { int w = -1; float wd = 49; if (getenv("SF_CUTLOG") && c.ai == AI_CREW) for (auto &o : cars) if (&o != &c && fabsf(o.x - c.x) < 9 && fabsf(o.z - c.z) < 9) printf("  NEAR ai %d type %d rel %.1f %.1f v %.1f %.1f h %.2f dir %d next %d lock %.1f pass %.1f yield %.1f wait %.1f\n", o.ai, o.type, o.x - c.x, o.z - c.z, o.vx, o.vz, o.h, o.dir, o.nextDir, o.lockT, o.passT, o.yieldT, o.waitT); for (auto &o : cars) if (&o != &c) { const float d = (o.x - c.x) * (o.x - c.x) + (o.z - c.z) * (o.z - c.z); if (d < wd) { wd = d; w = o.ai * 100 + o.type; } } printf(q->air ? "LAND ai %d %.2f at %.0f %.0f sp %.1f dir %d pass %.1f with %d %.1f rib %d drift %.0f why %d v %.1f\n" : "HIT ai %d %.2f at %.0f %.0f sp %.1f dir %d pass %.1f with %d %.1f rib %d drift %.0f why %d v %.1f\n", c.ai, c.bump, c.x, c.z, sp, c.dir, c.passT, w, sqrtf(wd), c.rib, c.drift, c.why, q->v); } q->v = sp; }
        q->air = c.air; const bool parked = (c.ai == AI_CREW || c.ai == AI_ROUTE) && c.goMode == 1; if (c.ai == AI_CREW && parked && m.t > 3 && !q->parked) printf("ARRIVED %.1f s %.0f m\n", m.t, m.d); q->parked = parked; if (sp < 0.5f && !parked) { m.still += dt; const float w = q->still; q->still += dt; if (w < 25 && q->still >= 25) { m.jams++; if (getenv("SF_HITLOG")) printf("JAM ai %d at %.0f %.0f h %.2f dir %d next %d rib %d wait %.1f stuck %.1f\n", c.ai, c.x, c.z, c.h, c.dir, c.nextDir, c.rib, c.waitT, c.stuckT); } } else q->still = 0;
        const bool rev = c.reverseT > 0; if (rev && !q->rev) m.revs++; q->rev = rev;
    }
}
static void meterPrint() {
    static const char *N[12] = {"", "TRAFFIC", "CHASERS", "", "SPOOKED", "CREW", "GANG", "RACERS", "", "DELIVERY", "", "PATROL"}; for (int i = 0; i < 12; i++) if (meters[i].t > 1) { const Meter &m = meters[i]; printf("DRIVE %-8s mins %.1f avg %.1f top %.1f hits/min %.2f hard/min %.2f off %.1f%% still %.1f%% jams %d revs/min %.2f\n", N[i], m.t / 60, m.d / m.t, m.top, m.hits * 60 / m.t, m.hard * 60 / m.t, 100 * m.off / m.t, 100 * m.still / m.t, m.jams, m.revs * 60 / m.t); }
    fflush(stdout); for (auto &m : meters) m = Meter(); meterCars.clear(); aiMeter = true;
}
#endif
static void doorSpot(const Car &c, float side, float &x, float &z);
static void enterCar(int best);
void debugTeleport(float x, float z) { char t[64]; snprintf(t, sizeof t, "tp %.1f %.1f", x, z); debugCmd(t); }
void debugEnterCar(int idx) { enterCar(idx); }
static int dbgTris = 0, dbgDraws = 0;
bool toScreen(V3 p, float &sx, float &sy);
static void debugCmd(const char *s) {
    snprintf(lastCmd, sizeof lastCmd, "%s", s); cmdAge = 0;
    float a, b; static float harnessV = 22; char w[32];
    { char t[64]; snprintf(t, sizeof t, "%s", s); int n = (int)strlen(t); while (n > 0 && t[n - 1] == ' ') t[--n] = 0; if (act::debug(t) || town::debug(t) || sneak::debug(t) || moves::debug(t)) return; }
#ifndef __vita__
    if (!strncmp(s, "aimeter", 7)) { meterPrint(); return; }
    if (!strncmp(s, "outcar", 6)) { leaveCar(); return; }
    if (!strncmp(s, "mark ", 5)) { printf("MARK %s\n", s + 5); fflush(stdout); return; }
    if (!strncmp(s, "sane", 4)) {   // test harness: is anything in the city not a number, somewhere that isn't a place, or left over from something that's finished
        int bad = 0; auto no = [&](const char *w, int i) { printf("INSANE %s %d\n", w, i); bad++; }; auto ok = [](float v, float lim = 9000) { return v == v && fabsf(v) < lim; };
        if (!ok(P.x) || !ok(P.y) || !ok(P.z) || !ok(P.h, 50) || !ok(P.health, 1000)) no("you", 0); if (P.car >= (int)cars.size()) no("your car", P.car); if (P.health <= 0 && gameState == ST_PLAY) no("dead and walking", 0);
        for (size_t i = 0; i < cars.size(); i++) { const Car &c = cars[i]; if (!ok(c.x, 20000) || !ok(c.y) || !ok(c.z) || !ok(c.h, 50) || !ok(c.vx) || !ok(c.vz) || !ok(c.spin, 500)) no("car", (int)i); for (size_t j = 0; j < i; j++) if (cars[j].id == c.id) no("two cars with one id", c.id); if (c.y < -40 || c.y > 300) no("car height", (int)c.y); }
        for (size_t i = 0; i < peds::list.size(); i++) { const Ped &p = peds::list[i]; if (!ok(p.x) || !ok(p.y) || !ok(p.z) || !ok(p.h, 50) || !ok(p.hp, 5000)) no("ped", (int)i); if (!story::active() && p.ev == 2 && p.state != PED_DEAD && !pit::on()) no("somebody from a job", p.state); if (p.y < -40 || p.y > 300) no("ped height", (int)p.y); }
        if (cars.size() > 160) no("cars", (int)cars.size()); if (peds::list.size() > 160) no("peds", (int)peds::list.size()); if (money < 0 || wallet::bank < 0) no("money", money); for (int w = 0; w < weapons::NW; w++) if (weapons::inv.ammo[w] < 0 || weapons::inv.ammo[w] > 99999) no("ammo", w); if (rob::vaultKey && !story::active()) no("vault key", 0); if (rob::doug && !story::active()) no("doug", 0);
        for (int i = 0; i < econ::CREW; i++) if (econ::carry[i].size() > econ::MAX_CARRY) no("bags", i); act::whichModal(); printf("SANE bad %d cars %d peds %d state %d ui %d modal %d home %d car %d hold %d\n", bad, (int)cars.size(), (int)peds::list.size(), gameState, ui::active(), act::modal(), home::active(), P.car, P.hold); fflush(stdout); return;
    }
#endif
    if (!strncmp(s, "whereami", 8)) { int up = 0, bk = 0; for (auto &c : cars) if (isBike(c.type) && c.hasDriver) { bk++; up += c.wheelie > 0.3f; } printf("BIKES ridden %d up %d\n", bk, up); float sx = 0, sy = 0; toScreen({P.x, P.y + 1.3f, P.z}, sx, sy); printf("SCREEN %.0f %.0f\n", sx, sy); return; }
    if (!strcmp(s, "tris  ")) { printf("TRIS %.0f %.0f: %d in %d\n", P.x, P.z, dbgTris, dbgDraws); return; }
    if (sscanf(s, "tp %f %f", &a, &b) == 2) {
        P.x = a; P.z = b; P.y = world::height(a, b);
        if (P.car >= 0) { Car &c = cars[P.car]; c.x = a; c.z = b; c.y = P.y; c.vx = c.vz = 0; }
        camX = a; camZ = b; camY = P.y; camH = std::max(30.f, std::min(world::tallestNear(a, b, 22) - P.y + 12, 90.f));
        world::stream(a, b, true); spawnCars();
    }
    else if (sscanf(s, "tpw %f %f", &a, &b) == 2) { float x, z; if (world::nearestCell(a, b, world::C_WALK, 300, x, z)) { P.x = x; P.z = z; P.y = world::height(x, z); P.car = -1; camX = x; camZ = z; camY = P.y; camH = 30; world::stream(x, z, true); spawnCars(); } }   // the nearest pavement
    else if (!strcmp(s, "pos  ")) {   // state trace for play-feel scripts
        if (P.car >= 0) { Car &c = cars[P.car]; printf("POS car %.1f %.1f h %.2f v %.1f side %.1f hp %.0f stars %d cam %.1f yaw %.2f\n", c.x, c.z, c.h, carSpeed(c), c.vx * cosf(c.h) - c.vz * sinf(c.h), c.health, police::stars(), camH, camYaw); }
        else printf("POS foot %.1f %.1f h %.2f sp %.1f hp %.0f stars %d cam %.1f lock %d hard %d peds %d\n", P.x, P.z, P.h, P.speed, P.health, police::stars(), camH, lockPed, (int)hard.on, (int)peds::list.size());
    }
    else if (sscanf(s, "time %f", &a) == 1) minutes = a * 60;
    else if (!strcmp(s, "lightning  ")) weather::strike();
    else if (sscanf(s, "cabto %f %f", &a, &b) == 2) taxi::debugRide(a, b);
    else if (!strcmp(s, "bakeplan  ")) { if (const char *f = getenv("SF_BAKE")) town::bakePlan(f); }
    else if (sscanf(s, "slide %f %f", &a, &b) == 2) { P.x = a; P.z = b; P.y = world::height(a, b); P.car = -1; }   // there, but without waiting for the streets to be built
    else if (!strcmp(s, "worldhash  ")) world::worldHash(true);
    else if (!strcmp(s, "signcount  ")) world::signCount();
    else if (!strcmp(s, "taxistat  ")) taxi::debug();
    else if (sscanf(s, "brawl %f", &a) == 1) { int n = (int)a, k = 0; for (auto &q : peds::list) if (k < n && !q.cop && q.gang < 0 && !q.dog && q.state != PED_DEAD) { float an = P.h + (k - (n - 1) / 2.f) * 0.8f; q = Ped(q); q.x = P.x + sinf(an) * 5; q.z = P.z + cosf(an) * 5; q.tough = true; q.armed = false; q.state = PED_FIGHT; q.stateT = 30; q.shootT = 0.3f * k; q.lie = 0; k++; } }
    else if (!strcmp(s, "brawlstat  ")) { int f = 0, d = 0, w = 0, st = 0; for (auto &q : peds::list) { f += q.state == PED_FIGHT; d += q.state == PED_DOWN; w += q.windT > 0; st += q.stunT > 0; } printf("BRAWL fight %d down %d wind %d stun %d hp %.0f focus %.2f\n", f, d, w, st, P.health, weapons::focus); }
#ifndef __vita__
    else if (sscanf(s, "runv %f", &a) == 1) harnessV = a;
    else if (sscanf(s, "runat %f %f", &a, &b) == 2) { if (P.car >= 0) { Car &c = cars[P.car]; float x, z; if (world::nearestCell(a, b, world::C_ROAD, 200, x, z)) { c.x = x; c.z = z; c.y = world::height(x, z); const float h = city::driveDist(x, z, 0, 0, 24, false) >= 0 && world::cellAt(x + 24, z) == world::C_ROAD && world::cellAt(x - 24, z) == world::C_ROAD ? PI / 2 : 0; c.h = h; c.vx = sinf(h) * harnessV; c.vz = cosf(h) * harnessV; c.drift = 0; c.slip = 0; c.health = 100; P.steer = 0; P.x = x; P.z = z; printf("RUNAT %.0f %.0f\n", x, z); } } }
    else if (sscanf(s, "aimcar %f %f", &a, &b) == 2) { if (P.car >= 0) { Car &c = cars[P.car]; c.h = wrapAngle(a * PI / 180); c.vx = sinf(c.h) * b; c.vz = cosf(c.h) * b; } }
    else if (sscanf(s, "drifthold %f", &a) == 1) driftHold((int)a);
    else if (sscanf(s, "driftmap %f", &a) == 1) { if (P.car >= 0) driftMap((int)a); }
    else if (!strncmp(s, "blocktest", 9)) { if (P.car >= 0) for (int i = 0; i < NCARTYPES; i++) if (!isBoat(i) && i != CAR_TRAM) blockTest(i); }
    else if (sscanf(s, "footway %f", &a) == 1) footWay = (int)a;
    else if (!strncmp(s, "footing", 7)) { for (int j = -12; j <= 12; j++) { for (int i = -16; i <= 16; i++) { const float k = world::footing(P.x + i, P.z + j); putchar(!i && !j ? '@' : k <= 0 ? '#' : k >= 6 ? 'o' : k > 3 ? '=' : k > 1.6f ? '-' : k > 1.02f ? ',' : '.'); } putchar('\n'); } }
    else if (sscanf(s, "thumbsto %f %f", &a, &b) == 2) { thX = a; thZ = b; memset(&th, 0, sizeof th); }
    else if (sscanf(s, "thumbauto %f", &a) == 1) thAuto = a != 0;
    else if (sscanf(s, "thumbs %f", &a) == 1) thumbs = (int)a;
    else if (!strncmp(s, "becar", 5)) { if (P.car >= 0) { int k = 0; sscanf(s, "becar %d", &k); cars[P.car].type = k % NCARTYPES; } }
    else if (!strncmp(s, "thumbstat", 9)) printf("THUMBS %-11s t %.1f there %d dist %.0f avg %.1f max %.1f slides %d (%.1fs) worst %.0f spins %d bumps %d off %.1fs hp %.0f\n", P.car >= 0 ? CAR_TYPES[cars[P.car].type].name : "-", th.t, th.n, th.dist, th.dist / std::max(th.t, 0.1f), th.maxV, th.slides, th.drift, th.worst * 57.3f, th.spins, th.bumps, th.off, P.car >= 0 ? cars[P.car].health : 0);
#endif
    else if (!strcmp(s, "mine  ")) { if (P.car >= 0 && cars[P.car].personal < 0) { Car &c = cars[P.car]; prop::pvs.push_back({c.type, c.color, 0, true, true, c.id, {}}); c.personal = (int)prop::pvs.size() - 1; } }   // test harness: it's yours
    else if (!strcmp(s, "kit  ")) { if (P.car >= 0) { cars[P.car].sideways = !cars[P.car].sideways; if (cars[P.car].personal >= 0) prop::pvs[cars[P.car].personal].sideways = cars[P.car].sideways; } }
    else if (!strcmp(s, "pvstat  ")) { for (size_t i = 0; i < prop::pvs.size(); i++) printf("PV %d %s sideways %d out %d\n", (int)i, CAR_TYPES[prop::pvs[i].type].name, prop::pvs[i].sideways, prop::pvs[i].out); printf("PVMONEY %d\n", wallet::total()); }
    else if (!strcmp(s, "cornertest  ")) { if (P.car >= 0) for (int i = 0; i < NCARTYPES; i++) if (!isBoat(i) && i != CAR_TRAM) cornerTest(i); fflush(stdout); }
    else if (!strcmp(s, "fixcar  ")) { if (P.car >= 0) { cars[P.car].health = 100; cars[P.car].burnT = 0; } }
    else if (!strncmp(s, "drivetest", 9)) { if (P.car >= 0) for (int i = 0; i < NCARTYPES; i++) if (!isBoat(i) && i != CAR_TRAM) driveTest(i); }
    else if (sscanf(s, "vol %f %f", &a, &b) == 2) audio::setVolume((int)a, (int)b);
    else if (!strncmp(s, "mixcost", 7)) printf("MIXCOST %.4f\n", audio::mixCost());
    else if (sscanf(s, "radio %f", &a) == 1) { for (int i = 0; i < 10 && audio::stationNow() != (int)a; i++) audio::radioStep(1); }
    else if (!strncmp(s, "sunstat", 7)) world::sunStat();
    else if (!strncmp(s, "roadaudit", 9)) world::roadAudit();
    else if (!strncmp(s, "wx ", 3)) { float v[5] = {1, 0, 0, 0, 0}; sscanf(s + 3, "%f,%f,%f,%f,%f", v, v + 1, v + 2, v + 3, v + 4); weather::mixForTest(v, v[4]); }
    else if (sscanf(s, "weather %f", &a) == 1) weather::force((int)a);   // 0 clear 1 overcast 2 fog 3 rain, -1 auto
    else if (sscanf(s, "yaw %f", &a) == 1) camYaw = a;
    else if (!strcmp(s, "debug  ")) showDebug = true;
    else if (!strcmp(s, "nohud  ")) hideHUD = true;
    else if (sscanf(s, "boom %f", &a) == 1) {   // set the nearest other car on fire
        int best = -1; float bd = 1e9f;
        for (size_t i = 0; i < cars.size(); i++) if ((int)i != P.car && !cars[i].wrecked) {
            float dx = cars[i].x - P.x, dz = cars[i].z - P.z; if (dx * dx + dz * dz < bd) { bd = dx * dx + dz * dz; best = (int)i; } }
        if (best >= 0) damageCar(cars[best], 1000);
    }
    else if (!strcmp(s, "pedtp  ")) {           // walk up behind the nearest pedestrian
        Ped *best = 0; float bd = 1e9f;
        for (auto &q : peds::list) { float dx = q.x - P.x, dz = q.z - P.z; if (!q.cop && dx * dx + dz * dz < bd) { bd = dx * dx + dz * dz; best = &q; } }
        if (best) { P.x = best->x - sinf(best->h) * 2.2f; P.z = best->z - cosf(best->h) * 2.2f; P.h = best->h; camX = P.x; camZ = P.z; }
    }
    else if (sscanf(s, "give %f", &a) == 1) { int w = (int)a; weapons::inv.ammo[w] += 200; weapons::inv.cur = w; }
    else if (sscanf(s, "aim %f %f", &a, &b) == 2) { aimX = a; aimY = b; }
    else if (sscanf(s, "robtp %f %f", &a, &b) == 2) { float x, z; if (rob::debugLocal(a, b, x, z)) { P.x = x; P.z = z; P.y = world::height(x, z); } }
    else if (sscanf(s, "robaim %f %f", &a, &b) == 2) {   // aim at a point in the nearest store's local frame
        float x, z; if (rob::debugLocal(a, b, x, z)) {
            float h = atan2f(x - P.x, z - P.z), dx = sinf(h), dz = cosf(h);
            float fx = sinf(camYaw), fz = cosf(camYaw), rx = -cosf(camYaw), rz = sinf(camYaw);
            aimX = dx * rx + dz * rz; aimY = -(dx * fx + dz * fz);
        }
    }
    else if (!strcmp(s, "mask  ")) { rob::maskOwned = true; }
    else if (!strcmp(s, "robcode  ")) rob::debugCode();
    else if (!strcmp(s, "stores  ")) rob::debugStores();
    else if (!strcmp(s, "crewcar  ")) { for (auto &c : cars) if (c.ai == AI_CREW) { P.x = c.x + cosf(c.h) * 2.2f; P.z = c.z - sinf(c.h) * 2.2f; P.y = world::height(P.x, P.z); break; } }
    else if (sscanf(s, "money %f", &a) == 1) money = (int)a;
    else if (!strcmp(s, "enter  ")) { int best = -1; float bd = 1e9f; for (size_t i = 0; i < cars.size(); i++) { float dx = cars[i].x - P.x, dz = cars[i].z - P.z; if (dx * dx + dz * dz < bd) { bd = dx * dx + dz * dz; best = (int)i; } } if (best >= 0) enterCar(best); }
    else if (!strcmp(s, "trunkinfo  ")) { for (auto &c : cars) if (c.personal >= 0) printf("PV car %s trunk %d bags value %d\n", CAR_TYPES[c.type].name, (int)c.trunk.size(), c.trunk.empty() ? 0 : econ::value(c.trunk[0])); }
    else if (!strcmp(s, "stowbag  ")) { if (P.car >= 0 && !econ::mine().empty()) { cars[P.car].trunk.push_back(econ::mine()[0]); econ::mine().erase(econ::mine().begin()); } }
    else if (sscanf(s, "goods %f %f", &a, &b) == 2) { for (int k = 0; k < (int)b; k++) econ::addGoods((int)a); }
    else if (!strcmp(s, "copinfo  ")) { printf("COPS P %.0f %.0f stars %d:", P.x, P.z, police::stars()); for (auto &c : cars) if (c.cop && !c.wrecked) printf(" [ai%d %.0f,%.0f v%.0f h%.1f dir%d stuck%.1f]", (int)c.ai, c.x - P.x, c.z - P.z, carSpeed(c), c.h, c.dir, c.stuckT); printf("\n"); }
    else if (!strcmp(s, "drivestat  ")) { int on = 0, civ = 0, still = 0; float v = 0; for (auto &c : cars) if (c.ai == AI_TRAFFIC || c.ai == AI_PURSUIT) { civ++; if (c.rib >= 0) { on++; float sp = fabsf(carSpeed(c)); v += sp; still += sp < 0.5f; } } printf("DRIVES cars %d on drives %d still %d mean %.1f\n", civ, on, still, on ? v / on : 0); }
    else if (!strcmp(s, "save  ")) prop::save(0, 1);
    else if (guide::debug(s)) {}
    else if (!strncmp(s, "aimclerk", 8)) { V3 p; if (rob::point(rob::PT_CLERK, 0, p)) { const float dx = p.x - P.x, dz = p.z - P.z, l = sqrtf(dx * dx + dz * dz) + 1e-3f; aimX = dx / l; aimY = dz / l; } }
    else if (sscanf(s, "job %f", &a) == 1) {   // spawn that job's vehicle, get in, start
        static const int veh[] = {CAR_CABBIE, CAR_CRUISER, CAR_ENGINE, CAR_AMBULANCE, CAR_PICO, CAR_BISON};
        float x, z; if (world::nearestCell(P.x, P.z, world::C_ROAD, 60, x, z)) { P.x = x; P.z = z; }
        int jj = std::min(5, std::max(0, (int)a));
        Car c; c.type = veh[jj]; c.cop = c.type == CAR_CRUISER; c.jobVeh = jj >= J_NOODLE ? jj : -1; c.x = P.x; c.z = P.z; c.h = P.h; c.y = world::height(c.x, c.z);
        enterCar(addCar(c));
        Input fake; memset(&fake, 0, sizeof fake); fake.pressed = B_SELECT; jobs::update(fake, 0, camYaw);
    }
    else if (!strcmp(s, "jobgo  ")) { float xz[16]; RGB col[8]; if (jobs::markers(xz, col, 8) > 0) { char t2[48]; snprintf(t2, sizeof t2, "tp %.1f %.1f", xz[0] + 3, xz[1]); debugCmd(t2); } }
    else if (sscanf(s, "jobt %f", &a) == 1) jobs::addTimeForTest(a);
    else if (!strncmp(s, "parked", 6)) { int bi = -1; float bd = 1e9f; for (size_t i = 0; i < cars.size(); i++) if (cars[i].locked) { float dx = cars[i].x - P.x, dz = cars[i].z - P.z, d = dx * dx + dz * dz; if (d < bd) { bd = d; bi = (int)i; } } if (bi >= 0) { float x, z; doorSpot(cars[bi], s[6] == '2' ? -1.f : 1.f, x, z); P.x = x; P.z = z; P.y = world::height(x, z); camX = x; camZ = z; } }
    else if (!strncmp(s, "robcalm", 7)) rob::debugCalm();
    else if (sscanf(s, "back %f", &a) == 1) { float x = P.x, z = P.z; rob::debugBack(x, z, (int)a); char t2[48]; snprintf(t2, sizeof t2, "tp %.1f %.1f", x, z); debugCmd(t2); }
    else if (sscanf(s, "rob %f", &a) == 1) { float x = P.x, z = P.z; rob::debugGoto(x, z, (int)a); char t2[48]; snprintf(t2, sizeof t2, "tp %.1f %.1f", x, z); debugCmd(t2); }
    else if (!strcmp(s, "mail  ")) { extern void forceMailHook(); forceMailHook(); }
    else if (!strcmp(s, "trap  ")) {   // could you walk out of here?
        const int N = 90; static uint8_t st[N * N]; memset(st, 0, sizeof st); const float C = 0.6f; std::vector<int> q; q.push_back(N / 2 * N + N / 2); st[q[0]] = 1; bool out = false; size_t h = 0; float px, pz; const float sx = P.x, sz = P.z;
        if (world::collide(sx, sz, 0.45f, 0.6f, world::height(sx, sz), px, pz)) { printf("TRAP inside something %.1f %.1f\n", sx, sz); }
        for (; h < q.size() && !out; h++) { const int c = q[h], cx = c % N, cz = c / N; if (cx < 2 || cz < 2 || cx > N - 3 || cz > N - 3) { out = true; break; } for (int k = 0; k < 4; k++) { const int nx = cx + (k == 0) - (k == 1), nz = cz + (k == 2) - (k == 3), n = nz * N + nx; if (st[n]) continue; st[n] = 1; const float x = sx + (nx - N / 2) * C, z = sz + (nz - N / 2) * C; if (world::cellAt(x, z) == world::C_WATER || world::collide(x, z, 0.40f, 0.6f, world::height(x, z), px, pz)) continue; q.push_back(n); } }
        printf("TRAP %s %.1f %.1f cells %d cell %d\n", out ? "ok" : "SHUT", sx, sz, (int)q.size(), world::cellAt(sx, sz)); fflush(stdout);
    }
    else if (sscanf(s, "screen %f", &a) == 1) { const int k = (int)a; if (k == 0) ui::openTrade(0); else if (k == 1) ui::openBuyHouse(3); else if (k == 2) ui::openGarage(0); else if (k == 3) ui::openSpray(); else if (k == 4) ui::openDealership(); else if (k == 5) ui::openStash(); else if (k == 6) ui::openCrewBags(1); else if (k == 7) ui::openHouse(0); else if (k == 8) { int b = 0; for (size_t i = 0; i < cars.size(); i++) if (!cars[i].wrecked && cars[i].type != CAR_TRAM) { b = (int)i; break; } ui::openTrunk(cars[b].id); } }
    else if (sscanf(s, "pda %f", &a) == 1) { ui::openPDA(); ui::setTab((int)a); }
    else if (sscanf(s, "goto %31s", w) == 1) {   // teleport to a named feature
        float tx = P.x, tz = P.z;
        if (!strcmp(w, "spray") && !prop::sprays.empty()) { tx = prop::sprays[0].x; tz = prop::sprays[0].z - (P.car >= 0 ? 0 : 14); }
        else if (!strcmp(w, "shop")) { tx = prop::dealershipX; tz = prop::dealershipZ + 2; }
        else if (!strcmp(w, "dealer") && !econ::dealers.empty()) { tx = econ::dealers[0].x + 1.5f; tz = econ::dealers[0].z; }
        else if (!strcmp(w, "house1")) { tx = prop::houses[5].x; tz = prop::houses[5].z; }
        else if (!strcmp(w, "cam")) {
            for (int i = 0; i < econ::NCAMS; i++) if (!econ::camDead[i]) {
                float bx2 = 1e9f, bz2 = 0; (void)bx2; (void)bz2;
                // stand 9 m south of the first live camera, facing north
                extern V3 camPos(int); V3 c = camPos(i); tx = c.x; tz = c.z + 9; P.h = PI; break;
            }
        }
        else if (!strcmp(w, "home")) { tx = prop::houses[0].x; tz = prop::houses[0].z; }
        else if (!strcmp(w, "garage")) { tx = prop::houses[0].gx; tz = prop::houses[0].gz - (P.car >= 0 ? 0 : 2); }
        P.x = tx; P.z = tz; P.y = world::height(tx, tz);
        if (P.car >= 0) { Car &c = cars[P.car]; c.x = tx; c.z = tz; c.y = P.y; c.vx = c.vz = 0; }
        camX = tx; camZ = tz; camY = P.y; world::stream(tx, tz, true); spawnCars();
    }
    else if (!strcmp(s, "auto  ")) { autoDrive = true; if (P.car >= 0) traffic::initLane(cars[P.car]); }
    else if (sscanf(s, "racer %f", &a) == 1) racerK = a;
    else if (sscanf(s, "wanted %f", &a) == 1) police::crime(a, 0, P.x, P.z, false);
    else if (sscanf(s, "order %f %f", &a, &b) == 2) { if (!crew::wheelPick((int)a, (int)b)) printf("ORDER refused %d %d\n", (int)a, (int)b); }
    else if (sscanf(s, "wp %f %f", &a, &b) == 2) { ui::waypoint = true; ui::wpX = a; ui::wpZ = b; }
    else if (sscanf(s, "hurt %f", &a) == 1) hurtPlayer(a, P.x, P.z, 0);
    else if (!strncmp(s, "maplist", 7)) ui::mapList();
    else if (!strncmp(s, "promptstat", 10)) { const char *p = prompt(); float cd = 999; int ct = -1; for (auto &c : cars) { const float d = sqrtf((c.x - P.x) * (c.x - P.x) + (c.z - P.z) * (c.z - P.z)); if (d < cd && c.ai != AI_TRAFFIC) { cd = d; ct = c.type; } } printf("PROMPTAT %.1f %.1f cell %d parked %d at %.1f | %s\n", P.x, P.z, world::cellAt(P.x, P.z), ct, cd, p ? p : "-"); }
    else if (!strncmp(s, "fists", 5)) weapons::inv.cur = weapons::W_FISTS;
    else if (sscanf(s, "known %f", &a) == 1) police::setKnown(a);
    else if (!strncmp(s, "padstat", 7)) { float ct, k; const int w = weapons::inv.cur; printf("PADSTAT crouch %d rolls %d gun %d mag %d ammo %d reload %d page %d mask %d station %d L %s car %d\n", P.crouch, P.rollN, w, weapons::inv.mag[w], weapons::inv.ammo[w], weapons::reloading(ct, k), wheels::page(), rob::maskOn, audio::stationNow(), lSays[0] ? lSays : "-", P.car >= 0); }
    else if (!strncmp(s, "heatlog", 7)) printf("HEATLOG stars %d known %.0f gang %d calls %d at %.0f %.0f\n", police::stars(), police::known(), gangs::angry(), peds::calling(), P.x, P.z);
    else if (!strncmp(s, "tellall", 7)) peds::allCall();
    else if (sscanf(s, "wreck %f", &a) == 1) { if (P.car >= 0) damageCar(cars[P.car], a * 10); }
    else if (!strcmp(s, "smash  ")) { int k = 0; for (auto &c : cars) if (fabsf(c.x - P.x) < 14 && fabsf(c.z - P.z) < 14) { float fx = sinf(c.h), fz = cosf(c.h); int m = k++ % 4;   // test harness: a different crash for each car around
        if (m == 0) addDent(c, c.x + fz * 2, c.z - fx * 2, 14); else if (m == 1) addDent(c, c.x + fx * 4 + fz * 0.5f, c.z + fz * 4 - fx * 0.5f, 16); else if (m == 2) addDent(c, c.x - fx * 4, c.z - fz * 4, 10); else { addDent(c, c.x - fz * 2 + fx * 1.2f, c.z + fx * 2 + fz * 1.2f, 8); addDent(c, c.x + fx * 4, c.z + fz * 4, 20); } } }
    else if (sscanf(s, "ridershow %f", &a) == 1) { void showRiders(int); showRiders((int)a); }
    else if (!strncmp(s, "ridepack", 8)) { for (int i = 0; i < 4; i++) { Car c; c.type = i == 2 ? CAR_DONOR : CAR_KNEECAP; c.color = i * 3; c.h = P.h; c.x = P.x - sinf(P.h) * (i * 6.5f - 8); c.z = P.z - cosf(P.h) * (i * 6.5f - 8); c.y = world::height(c.x, c.z); c.hasDriver = true; c.ai = AI_TRAFFIC; c.prop = 0; c.vx = sinf(c.h) * 10; c.vz = cosf(c.h) * 10; traffic::initLane(c); addCar(c); } }
    else if (sscanf(s, "bikers %f", &a) == 1) { for (int i = 0; i < 10; i++) { Car c; c.type = CAR_NOBRAKES + i % 5; c.color = i; c.h = P.h; c.x = P.x + cosf(P.h) * (i % 5 - 2) * 3.2f + sinf(P.h) * (5 + i / 5 * 6); c.z = P.z - sinf(P.h) * (i % 5 - 2) * 3.2f + cosf(P.h) * (5 + i / 5 * 6); c.y = world::height(c.x, c.z); c.hasDriver = true; c.ai = AI_IDLE; c.crewOut = 1; c.prop = 0; c.vx = sinf(c.h) * a; c.vz = cosf(c.h) * a; addCar(c); } }
    else if (sscanf(s, "bikepark %f %f", &a, &b) >= 1) { for (int i = 0; i < 10; i++) { Car c; c.type = CAR_NOBRAKES + i % 5; c.color = i == 8 ? 3 : i; c.h = a + (i / 5) * PI; c.x = P.x - 7.2f + (i % 5) * 3.6f; c.z = P.z - 3 - (i / 5) * 5.0f; c.y = world::height(c.x, c.z); addCar(c); } }   // test harness
    else if (sscanf(s, "carpark3 %f", &a) == 1) { for (int i = 0; i < 12; i++) { static const int T[12] = {CAR_SOFA, CAR_VIRTUE, CAR_WAYNO, CAR_LANDLORD, CAR_SOFA, CAR_VIRTUE, CAR_SOFA, CAR_SOFA, CAR_SOFA, CAR_LANDLORD, CAR_SUAVE, CAR_SHUTTLE}; Car c; c.type = T[i]; c.color = i; c.h = a; c.x = P.x - 9 + (i % 6) * 3.9f; c.z = P.z - 3 - (i / 6) * 8.8f; c.y = world::height(c.x, c.z); addCar(c); } }
    else if (sscanf(s, "carpark %f", &a) == 1) {   // test harness: one of everything, side by side
        static const int T[] = {CAR_FEROCE, CAR_CABBIE, CAR_VELA, CAR_CRUISER, CAR_PICO, CAR_BISON, CAR_MULE, CAR_AMBULANCE, CAR_FEROCE, CAR_VELA, CAR_PICO, CAR_BISON}, T2[] = {CAR_THUNDER, CAR_SUAVE, CAR_CROUTON, CAR_TOASTR, CAR_DAYDREAM, CAR_RAGAZZA, CAR_THUNDER, CAR_SUAVE, CAR_CROUTON, CAR_TOASTR, CAR_DAYDREAM, CAR_RAGAZZA};
        for (int i = 0; i < 12; i++) { Car c; c.type = (a < 0 ? T2 : T)[i]; c.color = i; c.h = a; c.x = P.x - 9 + (i % 6) * 3.7f; c.z = P.z - 3 - (i / 6) * 7.5f; c.y = world::height(c.x, c.z); c.cop = c.type == CAR_CRUISER; addCar(c); }
    }
    else if (!strcmp(s, "hopstat  ")) { if (P.car >= 0) { const Car &c = cars[P.car]; printf("HOP front %.2f back %.2f side %.2f in a row %d\n", c.hopY[0], c.hopY[1], c.hopY[2] * c.hopS, c.hops); } fflush(stdout); }
    else if (sscanf(s, "lockpark %f %f", &a, &b) == 2) { extern float dbgLock; dbgLock = b; static const int T[20] = {CAR_FEROCE, CAR_CABBIE, CAR_VELA, CAR_CRUISER, CAR_PICO, CAR_BISON, CAR_THUNDER, CAR_SUAVE, CAR_CROUTON, CAR_TOASTR, CAR_MULE, CAR_AMBULANCE, CAR_DAYDREAM, CAR_RAGAZZA, CAR_SOFA, CAR_VIRTUE, CAR_WAYNO, CAR_LANDLORD, CAR_SHUTTLE, CAR_ENGINE}; for (int i = 0; i < 10; i++) { Car c; c.type = T[((int)a * 10 + i) % 20]; c.color = i; c.h = PI; c.x = P.x - 9.2f + (i % 5) * 4.6f; c.z = P.z + 1 - (i / 5) * 8.5f; c.y = world::height(c.x, c.z); addCar(c); } }
    else if (!strcmp(s, "carmix  ")) { int n[NCARTYPES] = {0}, d[NCARTYPES] = {0}; for (auto &c : cars) { n[c.type]++; d[c.type] += c.ai == AI_TRAFFIC; } printf("CARMIX %s:", world::districtName(std::max(0, world::districtAt(P.x, P.z)))); for (int i = 0; i < NCARTYPES; i++) if (n[i]) printf(" %s %d(%d)", CAR_TYPES[i].name, n[i], d[i]); printf("\n"); fflush(stdout); }
    else if (!strcmp(s, "lightstat  ")) printf("LIGHTS met %d run %d\n", traffic::lightsMet, traffic::lightsRun);
    else if (!strcmp(s, "trafstat  ")) { int n = 0, st = 0, w8 = 0; float v = 0, hp = 0; for (auto &c : cars) if (c.ai == AI_TRAFFIC && c.hasDriver) { float q = sqrtf(c.vx * c.vx + c.vz * c.vz); n++; v += q; st += q < 0.5f; hp += c.health; } else if (c.wrecked) w8++; printf("TRAF n %d v %.1f stopped %d hp %.0f wrecks %d\n", n, v / (n + 1e-3f), st, hp / (n + 1e-3f), w8); }
    else if (sscanf(s, "car %31s", w) == 1) {
        Car c; c.type = atoi(w) % NCARTYPES; c.color = rand() % 10; c.h = P.h;
        c.x = P.x + sinf(P.h) * 4; c.z = P.z + cosf(P.h) * 4; c.y = world::height(c.x, c.z); c.cop = c.type == CAR_CRUISER; addCar(c);
    }
}
// standing right behind a parked car with a trunk: open it
static int trunkAt(float x, float z) {
    for (size_t i = 0; i < cars.size(); i++) {
        Car &c = cars[i];
        if (c.wrecked || c.hasDriver || trunkCap(c.type) == 0) continue;
        if (c.trunk.empty() && econ::mine().empty()) continue;   // nothing to move: triangle steals the car instead
        if (c.vx * c.vx + c.vz * c.vz > 1) continue;
        float L = CAR_TYPES[c.type].len / 2 + 0.9f;
        float rx = c.x - sinf(c.h) * L, rz = c.z - cosf(c.h) * L;
        if ((x - rx) * (x - rx) + (z - rz) * (z - rz) < 1.6f * 1.6f) return (int)i;
    }
    return -1;
}
void crew::enterCarFromCrew(int idx) { if (P.car < 0) enterCar(idx); }
static void throwDriver(Car &c) {
    if (c.type == CAR_WAYNO) { showPopup(c.id & 1 ? "NOBODY TO THROW OUT. IT SAYS THANK YOU" : "\"PLEASE RATE YOUR RIDE\""); police::crime(1, 0.2f, c.x, c.z, true); return; }
    peds::ejectDriver(c, c.cop);
    if (c.cop) police::crime(2, 0.5f, c.x, c.z, false);
    else police::crime(1, 0.3f, c.x, c.z, true);
    peds::scare(c.x, c.z, 15);
}
// ---- coming off. Anything that would have put a dent in a car puts you over the handlebars
static void bikeFalls() {
    for (size_t i = 0; i < cars.size(); i++) {
        Car &c = cars[i]; if (c.thrown <= 0) continue; const float v = c.thrown; c.thrown = 0; if (!isBike(c.type)) continue; const bool mine = P.car == (int)i; if (!mine && !c.hasDriver) { if (v > 5) c.tipped = true; continue; } if (v < (mine ? 12.5f : 6.5f)) continue;
        const float fx = sinf(c.h), fz = cosf(c.h), into = c.thX * fx + c.thZ * fz, dx = norm(v3(fx * 0.6f + c.thX * (into > 0 ? 0.15f : 0.8f), 0, fz * 0.6f + c.thZ * (into > 0 ? 0.15f : 0.8f))).x, dz = norm(v3(fx * 0.6f + c.thX * (into > 0 ? 0.15f : 0.8f), 0, fz * 0.6f + c.thZ * (into > 0 ? 0.15f : 0.8f))).z, go = std::min(11.f, v * 0.55f); c.tipped = true; c.fallen = std::max(c.fallen, 0.05f); c.wheelie = c.wheelieV = 0;
        if (!mine) { const bool girl = c.ai == AI_CREW; if (girl) continue; c.hasDriver = false; c.ai = AI_NONE; c.crewOut = 0; peds::ejectDriver(c, c.cop); peds::flung(c.x, c.z, dx * go, dz * go); audio::bodyFall(c.x, c.z); if (P.car >= 0 && !P.passenger && hypotf(c.x - P.x, c.z - P.z) < 7) police::crime(1, 0.4f, c.x, c.z, true); continue; }
        float x = c.x + fx * 0.4f, z = c.z + fz * 0.4f, px, pz; if (world::collide(x, z, 0.5f, 0.6f, c.y, px, pz)) { x += px; z += pz; } P.stepX = P.stepY = P.stepZ = 0; c.driven = false; P.car = -1; P.passenger = false; board = Board(); P.x = x; P.z = z; P.y = world::height(x, z); P.h = atan2f(dx, dz); P.vx = dx * go; P.vz = dz * go; P.downT = 1.35f; P.stagger = false; P.hitDir = PI; P.rollT = 0; P.speed = 0; P.crouch = false; P.punchT = 0; emoteOff();
        if (gameState == ST_PLAY) P.health = std::max(P.health > 25 ? 8.f : 0.f, P.health - (v - 10) * 1.5f); audio::bodyFall(P.x, P.z); shakeCamera(0.5f); hitPause(0.05f); for (int k = 0; k < 6; k++) fx::dust({x + (rand() % 9 - 4) * 0.2f, P.y + 0.4f, z + (rand() % 9 - 4) * 0.2f});
        static const char *const S[6] = {"OVER THE HANDLEBARS", "SKIN: OPTIONAL", "TEN OUT OF TEN. TERRIBLE LANDING", "THAT'S WHY HELMETS", "THE ROAD WON", "BRAKES ARE ON THE LEFT"}; static int n = 0; showPopup(c.type == CAR_NOBRAKES && n % 2 ? "IT SAID NO BRAKES ON THE FRAME" : S[n % 6]); n++; crew::onExitCar();
    }
}
static void enterCar(int best) {
    Car &c = cars[best];
    if (c.ai == AI_CREW && c.hasDriver) {   // our getaway driver: hop in the passenger side and go
        P.car = best; P.passenger = true; if (taxi::mine(c.id)) { taxi::boarded(); crew::onEnterCar(best); hintT = 0; return; }
        c.goMode = 2; crew::getawayTarget(c.goX, c.goZ);
        if (crew::chauffeur(c.id) && police::stars() == 0) {   // YOU DRIVE: a calm ride to your waypoint, or home
            c.goMode = 3; if (ui::waypoint) { c.goX = ui::wpX; c.goZ = ui::wpZ; }
            showPopup(ui::waypoint ? "HEADING TO YOUR WAYPOINT" : "HEADING HOME - SET A WAYPOINT TO GO SOMEWHERE ELSE");
        } else
        showPopup(police::stars() > 0 ? "DRIVE! LOSE THEM!" : "GO GO GO!");
        crew::onEnterCar(best);
        hintT = 0; return;
    }
    audio::rideOn(!c.hasDriver && !(board.car == c.id && board.thrown));
    if (c.hasDriver) throwDriver(c);                // carjack: driver gets thrown out
    else if (c.cop && !(board.car == c.id && board.thrown)) police::crime(1, 0.3f, c.x, c.z, true);
    if (!(board.car == c.id && board.thrown)) heists::onCarjack(c);   // a van with cargo: CTW hijack
    c.hasDriver = false; c.ai = AI_NONE; c.crewOut = 0;
    if (isBike(c.type) || isBoat(c.type)) { P.stepX = P.x - c.x; P.stepY = P.y - c.y; P.stepZ = P.z - c.z; if (c.wheelie > 0) c.wheelie = 0; }
    P.car = best; c.driven = true; c.lights = true;
    crew::onEnterCar(best);
    char b[48]; snprintf(b, sizeof b, "%s", c.type == CAR_ENGINE && c.color == 11 ? "Number Two" : CAR_TYPES[c.type].name); showPopup(b);
    hintT = 0;
}
static void stepOut(const Car &c, float side) {   // play the climb-out from where exitCar just put her
    if (gameState != ST_PLAY || c.wrecked) return;
    board = Board(); board.kind = BD_OUT; board.car = c.id; board.side = side; P.h = c.h; P.walkW = 0;
}
static void exitCar();
void leaveCar() { if (P.car >= 0) exitCar(); }
static void exitCar() {
    Car &c = cars[P.car]; board = Board();
    if (P.passenger) {   // hop out the passenger side; the driver waits right here
        float W = CAR_TYPES[c.type].wid / 2 + 1.0f;
        P.x = c.x - cosf(c.h) * W; P.z = c.z + sinf(c.h) * W;
        float px, pz; if (world::collide(P.x, P.z, 0.45f, 0.6f, P.y, px, pz)) { P.x += px; P.z += pz; }
        P.y = world::height(P.x, P.z); P.speed = 0; P.car = -1; P.passenger = false;
        if (c.ai == AI_CREW) { c.goMode = 1; c.goX = c.x; c.goZ = c.z; }
        stepOut(c, -1);
        crew::onExitCar();
        return;
    }
    if (isBoat(c.type)) {   // no swimming: step off onto the nearest pier, beach or kerb
        float bx = 0, bz = 0, bd = 1e9f, lim = c.wrecked ? 300.f : 9.f;
        for (float r = 1; r <= lim; r += r < 12 ? 1.f : 6.f) for (int k = 0; k < 16; k++) {
            float x = c.x + cosf(k * PI / 8) * r, z = c.z + sinf(k * PI / 8) * r;
            if (world::isWater(x, z) || world::cellAt(x, z) == world::C_BRIDGE) continue;
            float px, pz; if (world::collide(x, z, 0.45f, 0.6f, world::height(x, z), px, pz)) continue;
            float d = (x - c.x) * (x - c.x) + (z - c.z) * (z - c.z); if (d < bd) { bd = d; bx = x; bz = z; }
            if (bd < 1e8f && r > 2) break;
        }
        if (bd > 1e8f) { showPopup("GET CLOSER TO SHORE"); return; }
        P.x = bx; P.z = bz; P.y = world::height(bx, bz); P.speed = 0; if (!c.wrecked) { P.stepX = c.x - P.x; P.stepY = c.y - P.y; P.stepZ = c.z - P.z; P.h = atan2f(P.x - c.x, P.z - c.z); }
        c.driven = false; c.vx *= 0.3f; c.vz *= 0.3f; P.car = -1;
        crew::onExitCar();
        return;
    }
    float W = CAR_TYPES[c.type].wid / 2 + 1.0f;
    const float back = isBoat(c.type) || c.type == CAR_TRAM ? 0 : doorBack(c); P.x = c.x + cosf(c.h) * W + sinf(c.h) * back; P.z = c.z - sinf(c.h) * W + cosf(c.h) * back;
    float px, pz; if (world::collide(P.x, P.z, 0.45f, 0.6f, P.y, px, pz)) { P.x += px; P.z += pz; }
    P.y = world::height(P.x, P.z); P.speed = 0;
    c.driven = false; P.car = -1; if (isBike(c.type)) { P.stepX = c.x - P.x; P.stepY = c.y - P.y; P.stepZ = c.z - P.z; P.h = c.h; crew::onExitCar(); return; }
    stepOut(c, 1);
    crew::onExitCar();
}
static bool carShot = false;
static void lobOut(const Car &c, float h, float d) {   // out of the window: it takes the car's speed with it, so it's aimed a bit behind
    const int w = weapons::inv.cur; if (weapons::inv.cool > 0 || weapons::inv.ammo[w] <= 0) return; const V3 win = armRoot(c, h); arms::toss(w, {win.x, c.y + 2.f, win.z}, c.x + sinf(h) * std::min(d, 24.f) + c.vx * 0.25f, c.z + cosf(h) * std::min(d, 24.f) + c.vz * 0.25f, weapons::BY_PLAYER); weapons::inv.cool = 0.55f; carShot = true;
    if (--weapons::inv.ammo[w] <= 0) { showPopup("THAT WAS THE LAST ONE"); weapons::cycle(-1); }
}
static void explode(Car &c) {
    plat_log("explosion: %s at %.0f %.0f", CAR_TYPES[c.type].name, c.x, c.z);
    V3 p = {c.x, c.y + 1, c.z};
    fx::explosion(p);
    for (int i = 0; i < 5; i++) { float a = i * 1.257f + c.h; addDent(c, c.x + sinf(a) * 3, c.z + cosf(a) * 3, 9 + (rand() % 8)); }   // blown out all round
    wham::scrap(c); c.wrecked = true; c.exploded = true; c.vy = 9; c.air = true; c.burnT = 0;
    shakeCamera(1.0f);
    for (auto &o : cars) if (&o != &c) {
        float dx = o.x - c.x, dz = o.z - c.z, d = sqrtf(dx * dx + dz * dz);
        if (d < 9) { damageCar(o, 70 * (1 - d / 9) * CAR_TYPES[o.type].mass); o.vx += dx / (d + 0.1f) * 6; o.vz += dz / (d + 0.1f) * 6; }
    }
    for (auto &q : peds::list) {
        float dx = q.x - c.x, dz = q.z - c.z, d = sqrtf(dx * dx + dz * dz);
        if (d < 9 && q.state != PED_DEAD) { q.state = PED_DEAD; q.stateT = 25; q.vx = dx / (d + .1f) * 9; q.vz = dz / (d + .1f) * 9; q.vy = 7; }
    }
    peds::scare(c.x, c.z, 40);
    if (P.car >= 0 && &cars[P.car] == &c) P.health = 0;
    else if (P.car < 0) {
        float dx = P.x - c.x, dz = P.z - c.z, d = sqrtf(dx * dx + dz * dz);
        if (d < 9) hurtPlayer(85 * (1 - d / 9) * (jobs::gold(J_FIRE) ? 0.35f : 1.f), c.x, c.z, 9);
    }
}
static void updateCarsFx(float dt) {
    tread::update(dt); hydraulics(dt);
    static float acc, ac2; acc += dt; ac2 += dt; bool emit = acc > 0.06f; if (emit) acc = 0; const bool puff = ac2 > 0.045f; if (puff) ac2 = 0;
    for (auto &c : cars) {
        float dx = c.x - P.x, dz = c.z - P.z; bool near = dx * dx + dz * dz < 200 * 200;
        if (c.alarmT > 0) { float o = c.alarmT; c.alarmT -= dt; c.blink = c.alarmT > 0 ? 2 : 0; c.blinkT += dt; if ((int)(o * 2.2f) != (int)(c.alarmT * 2.2f) && near) audio::lock(5, c.x, c.z); if (c.driven && c.alarmT > 2.5f) c.alarmT = 2.5f; }   // shouting for help
        // skid marks + tyre smoke from the rear wheels when sliding
        float sp = sqrtf(c.vx * c.vx + c.vz * c.vz);
        if (near && !c.air && c.skid > 0.4f && (sp > 5 || c.donut > 0.25f || (c.driven && c.skid > 0.6f && sp > 0.5f))) {
            const CarType &t = CAR_TYPES[c.type];
            float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h), L = t.len * 0.34f, W = isBike(c.type) ? 0.06f : t.wid * 0.46f;
            float wx[2], wz[2];
            for (int k = 0; k < 2; k++) { float s = k ? -1.f : 1.f; wx[k] = c.x - fx * L + rx * W * s; wz[k] = c.z - fz * L + rz * W * s; }
            if (c.skidOn) for (int k = 0; k < (isBike(c.type) ? 1 : 2); k++) {
                float ox = c.skidPos[k * 2], oz = c.skidPos[k * 2 + 1], ex = rx * 0.18f, ez = rz * 0.18f;
                float y0 = world::height(ox, oz) + 0.1f, y1 = world::height(wx[k], wz[k]) + 0.1f;
                fx::skid({ox - ex, y0, oz - ez}, {ox + ex, y0, oz + ez}, {wx[k] - ex, y1, wz[k] - ez}, {wx[k] + ex, y1, wz[k] + ez});
                if ((c.driven || c.hoon) && c.skid > 0.55f) { if (puff) { const uint8_t g = world::cellAt(wx[k], wz[k]); const bool dirt = g == world::C_PARK || g == world::C_BEACH; if (dirt || weather::wetness() < 0.4f) fx::tyre({wx[k], y1 + 0.35f, wz[k]}, {c.vx * 0.22f - fx * 2.2f, 0, c.vz * 0.22f - fz * 2.2f}, c.skid * (isBike(c.type) ? 0.45f : 1.f), dirt); else fx::dust({wx[k], y1 + 0.3f, wz[k]}); } }
                else if (emit && c.skid > 0.65f) fx::dust({wx[k], y1 + 0.4f, wz[k]});
            }
            for (int k = 0; k < 2; k++) { c.skidPos[k * 2] = wx[k]; c.skidPos[k * 2 + 1] = wz[k]; }
            c.skidOn = true;
        } else c.skidOn = false;
        // a disabled cruiser counts as a takedown
        if (c.gunT > 0) c.gunT -= dt;
        if (c.cop && !c.counted && c.health <= 0) {
            c.counted = true; c.ai = AI_NONE; c.hasDriver = false;
            if (c.gunT > 0) { police::crime(1, 0.6f, c.x, c.z, false); showPopup("SHOOTING COPS DOESN'T COUNT - RAM THEM"); }
            else police::copCarWrecked();
        }
        if (!c.wrecked && c.burnT > 0) {
            c.burnT -= dt;
            if (near && emit) { fx::fire({c.x, c.y + CAR_TYPES[c.type].hgt, c.z}, 2.2f); fx::smoke({c.x, c.y + 2.5f, c.z}, 2.5f); }
            if (c.burnT <= 0) explode(c);
        } else if (near && emit && !c.wrecked && c.health < 40 && (rand() % 100) < (40 - c.health) * 2)
            fx::smoke({c.x + sinf(c.h) * CAR_TYPES[c.type].len * 0.35f, c.y + 1.4f, c.z + cosf(c.h) * CAR_TYPES[c.type].len * 0.35f}, 1.4f);
        else if (near && emit && c.wrecked && (rand() % 100) < 12) fx::smoke({c.x, c.y + 1.5f, c.z}, 2.f);
    }
}
// ---- L hard lock-on (CTW / GTA style): tap L with a gun out to lock the best target ahead, tap again to cycle round.
// Peds live in a vector that reshuffles, so the lock remembers where its target was and re-finds it each frame.
static bool lockable(const Ped &p) { return p.state != PED_DEAD && p.state != PED_DOWN && p.state != PED_HELD && !p.dog; }
static bool threat(const Ped &p) { return (p.cop && police::stars() > 0) || (p.gang >= 0 && p.alert); }
static bool resolveHard() {
    if (!hard.on) return false;
    auto &L = peds::list;
    if (hard.idx >= 0 && hard.idx < (int)L.size()) {
        Ped &p = L[hard.idx]; float dx = p.x - hard.x, dz = p.z - hard.z;
        if (dx * dx + dz * dz < 4 && lockable(p)) { hard.x = p.x; hard.z = p.z; return true; }
    }
    int best = -1; float bd = 4;
    for (size_t i = 0; i < L.size(); i++) { float dx = L[i].x - hard.x, dz = L[i].z - hard.z, d = dx * dx + dz * dz; if (d < bd && lockable(L[i])) { bd = d; best = (int)i; } }
    if (best < 0) { hard.on = false; return false; }
    hard.idx = best; hard.x = L[best].x; hard.z = L[best].z; return true;
}
static void cycleHard(float aimH, float range) {
    auto &L = peds::list;
    bool anyThreat = false;
    for (auto &p : L) if (lockable(p) && threat(p)) { float dx = p.x - P.x, dz = p.z - P.z; if (dx * dx + dz * dz < range * range) { anyThreat = true; break; } }
    float refH = hard.on ? atan2f(hard.x - P.x, hard.z - P.z) : aimH;
    int best = -1; float bs = 1e9f;
    for (size_t i = 0; i < L.size(); i++) {
        Ped &p = L[i];
        if (!lockable(p) || (hard.on && (int)i == hard.idx) || (anyThreat && !threat(p))) continue;
        float dx = p.x - P.x, dz = p.z - P.z, d2 = dx * dx + dz * dz;
        if (d2 > range * range || d2 < 0.25f) continue;
        float da = wrapAngle(atan2f(dx, dz) - refH), score;
        if (hard.on) score = da > 0.01f ? da : da + 2 * PI;               // next one clockwise round you
        else { if (fabsf(da) > 1.2f) continue; score = sqrtf(d2) * (1 + fabsf(da)); }   // the best one ahead
        if (score < bs && weapons::clearShot(P.x, P.z, p.x, p.z, P.y + 2)) { bs = score; best = (int)i; }
    }
    if (best >= 0) { hard.on = true; hard.idx = best; hard.x = L[best].x; hard.z = L[best].z; hard.idle = 0; audio::ui(0); }
}
// L does one thing at a time, and the corner of the screen says what (drawL): a shout in a shop, a whistle when you're crouched, a lock when there's a gun in your hand
enum { LJ_NONE, LJ_SHOUT, LJ_WHISTLE, LJ_LOCK }; static int lJobNow = LJ_NONE; static bool lLive = false; float aimPush = 0; static float lHit = 0, lHeldT = 0, lTabW = 0;
static float doorBack(const Car &c) { return carTall(c.type) ? CAR_TYPES[c.type].len * 0.5f - 2.4f : -0.60f; }   // just behind where the door swings
static void doorSpot(const Car &c, float side, float &x, float &z) {
    float o = side * (CAR_TYPES[c.type].wid / 2 + 0.85f), f = doorBack(c);
    x = c.x + cosf(c.h) * o + sinf(c.h) * f; z = c.z - sinf(c.h) * o + cosf(c.h) * f;
}
static void boardCar(int idx) {
    Car &c = cars[idx]; bool ride = c.ai == AI_CREW && c.hasDriver;
    if (isBoat(c.type) && !story::open(story::U_BOAT)) { showPopup("IT'S CHAINED UP. A WOMAN CALLED SAGE HAS THE KEY"); return; }
    if (isBoat(c.type) || c.wrecked || fabsf(carSpeed(c)) > 8) { enterCar(idx); return; }   // no door, or no time
    float s = (P.x - c.x) * cosf(c.h) - (P.z - c.z) * sinf(c.h) >= 0 ? 1.f : -1.f;
    if (isBike(c.type) && ride) { showPopup("NO ROOM FOR THREE"); return; }
    board = Board(); board.kind = c.hasDriver && !ride ? BD_JACK : BD_IN; board.car = c.id; board.side = ride ? -1.f : s; board.ai = c.ai;
    if (!ride) { c.ai = AI_NONE; if (!c.hasDriver) crew::boarding(c.id); } else crew::pileIn(c.id);   // they've seen you: the car stops
    emote = -1; P.aimT = 0; P.punchT = 0; hard.on = false; kirby::invite(c.id, board.side, board.kind == BD_JACK);
}
static void rock(Car &c, float side, float k) { if (c.driven) c.leanV -= side * k * 9; else c.roll = clampf(c.roll - side * k, -0.25f, 0.25f); }   // somebody's weight on one side of it
void rockCar(Car &c, float dx, float dz, float k) { rock(c, dx * cosf(c.h) - dz * sinf(c.h) > 0 ? -1.f : 1.f, k); }   // hit from that side: it leans away
static bool updateBoard(const Input &in, float dt) {   // true while she's busy with the door
    if (board.kind == BD_NONE) return false;
    Car *c = carById(board.car); const float tWas = board.t; board.t += board.kind == BD_OUT ? dt * 1.45f : 0; auto at = [&](float t) { return tWas < t && board.t >= t; };
    if (c && board.kind == BD_OUT && at(0.22f)) rock(*c, board.side, 0.045f);
    if (board.kind == BD_OUT) {
        if (c && board.t < 0.44f) swingDoor(*c, board.side, 0.05f);
        bool push = in.lx * in.lx + in.ly * in.ly > 0.1f || (in.held & B_R) || in.rx * in.rx + in.ry * in.ry > 0.1f;
        if (P.downT > 0 || board.t >= boardLen(BD_OUT) || (push && board.t > 0.48f)) board = Board();
        return false;
    }
    if (!c || c->wrecked || P.downT > 0 || gameState != ST_PLAY || ((in.pressed & B_CIRCLE) && !board.thrown)) {
        if (c && !board.thrown && c->ai == AI_NONE && c->hasDriver) c->ai = board.ai;   // they drive off
        crew::boarding(0); board = Board(); return false;
    }
    if (board.kind == BD_IN ? board.t > 0.12f && board.t < 0.62f : board.t > 0.10f && board.t < 1.14f) swingDoor(*c, board.side, 0.05f);
    float k = std::max(0.f, 1 - 9 * dt); c->vx *= k; c->vz *= k;
    float dx, dz; doorSpot(*c, board.side, dx, dz); dx -= P.x; dz -= P.z; float d = sqrtf(dx * dx + dz * dz);
    if (board.t <= 0 && d > 0.3f && board.walk < 0.9f) {
        float dl = dx * cosf(c->h) - dz * sinf(c->h), df = dx * sinf(c->h) + dz * cosf(c->h);   // get clear of the bodywork first, then along it
        if (fabsf(dl) > 0.3f && fabsf(df) > 0.8f) { df *= 0.12f; dx = cosf(c->h) * dl + sinf(c->h) * df; dz = -sinf(c->h) * dl + cosf(c->h) * df; d = sqrtf(dx * dx + dz * dz); }
        float st = std::min(d, 9.f * dt); P.x += dx / d * st; P.z += dz / d * st; P.speed = 7; board.walk += dt;
        P.h = wrapAngle(P.h + wrapAngle(atan2f(dx, dz) - P.h) * clampf(16 * dt, 0, 1));
    } else {
        P.x += dx * clampf(18 * dt, 0, 1); P.z += dz * clampf(18 * dt, 0, 1); P.speed = 0;
        P.h = wrapAngle(P.h + wrapAngle(c->h - P.h) * clampf(20 * dt, 0, 1));
        if (isBike(c->type)) {   // no door: a leg over, once whoever's leg was there already has been dealt with
            const float was = board.t; if (board.kind != BD_IN || was <= 0 || !kirby::coming()) board.t += dt;   /* cats first */ if (board.kind == BD_JACK) { if (was <= 0) bodyClip(P, "Shove", true); if (!board.thrown && board.t > 0.20f && c->hasDriver) { const float s = -board.side; throwDriver(*c); heists::onCarjack(*c); c->hasDriver = false; c->ai = AI_NONE; board.thrown = true; crew::boarding(c->id); shakeCamera(0.10f); audio::punch(true, c->x, c->z); rock(*c, s, 0.1f); peds::flung(c->x + cosf(c->h) * s * 1.9f, c->z - sinf(c->h) * s * 1.9f, cosf(c->h) * s * 6, -sinf(c->h) * s * 6); } }
            if (board.t > (board.kind == BD_JACK ? 0.62f : 0.05f)) { enterCar((int)(c - &cars[0])); board = Board(); return true; } P.y = world::height(P.x, P.z); P.idleT += dt; P.walkW = 0; return true;
        }
        if (board.kind == BD_IN && board.t > 0.30f && board.t < 0.40f && kirby::coming()) swingDoor(*c, board.side, 0.05f);   // after you
        else board.t += dt * (board.kind == BD_JACK ? 1.30f : 1.35f);
        if (at(board.kind == BD_JACK ? 1.06f : 0.46f)) rock(*c, board.side, 0.055f);
        if (board.kind == BD_JACK && !board.thrown && board.t > 0.48f && c->hasDriver) { rock(*c, board.side, 0.09f); shakeCamera(0.05f);
            throwDriver(*c); heists::onCarjack(*c); c->hasDriver = false; c->ai = AI_NONE; c->crewOut = 0; board.thrown = true; crew::boarding(c->id);
            peds::flung(c->x + cosf(c->h) * board.side * (CAR_TYPES[c->type].wid / 2 + 2.2f) - sinf(c->h) * 1.2f, c->z - sinf(c->h) * board.side * (CAR_TYPES[c->type].wid / 2 + 2.2f) - cosf(c->h) * 1.2f, cosf(c->h) * board.side * 4, -sinf(c->h) * board.side * 4);
        }
        if (board.t >= boardLen(board.kind) - 0.04f) { int i = (int)(c - &cars[0]); enterCar(i); board = Board(); return true; }
    }
    P.y = world::height(P.x, P.z); P.idleT += dt; P.walkW = P.speed > 1;
    return true;
}
// ---- locked cars: work the slim jim down inside the door, or put an elbow through the glass
static uint32_t smashCar = 0, jimId = 0; static float jimSide = 1; static float smashT = 0, smashSide = 1;
static void soundAlarm(Car &c) { if (c.alarmT > 0) return; c.alarmT = 13; showPopup("CAR ALARM!"); sneak::bang(26); police::crime(1, 0.3f, c.x, c.z, true); peds::scare(c.x, c.z, 12); }
static void toDoor(Car &c, float side, float dt) { float dx, dz; doorSpot(c, side, dx, dz); P.x += (dx - P.x) * clampf(14 * dt, 0, 1); P.z += (dz - P.z) * clampf(14 * dt, 0, 1); P.y = world::height(P.x, P.z); float want = c.h - side * PI / 2; P.h = wrapAngle(P.h + wrapAngle(want - P.h) * clampf(16 * dt, 0, 1)); }
static bool needsWiring(const Car &c) { return (c.type == CAR_VELA || c.type == CAR_RAGAZZA) && !c.wired; }
static void startHotwire(Car &bc) { wires::start(bc.id, bc.type == CAR_RAGAZZA); P.speed = 0; P.h = atan2f(bc.x - P.x, bc.z - P.z); }
static void getIn(Car &c) { c.locked = false; P.crouch = false; if (needsWiring(c)) startHotwire(c); else boardCar((int)(&c - &cars[0])); }
static void smashGlass(Car &c, float side) { smashCar = c.id; smashT = 0.0001f; smashSide = side; P.crouch = false; }
static void breakIn(Car &c) {
    float side = (P.x - c.x) * cosf(c.h) - (P.z - c.z) * sinf(c.h) >= 0 ? 1.f : -1.f; emote = -1; P.aimT = 0; P.punchT = 0; hard.on = false;
    if (police::stars() > 0) smashGlass(c, side); else { jimId = c.id; jimSide = side; sneak::startJim(c.id, side); }   // no time for finesse
}
static bool carGame(float dt) {
    if (smashT > 0) {
        Car *c = carById(smashCar); float o = smashT; smashT += dt; if (!c || c->wrecked || P.downT > 0) { smashT = 0; return false; } toDoor(*c, smashSide, dt);
        if (o < 0.21f && smashT >= 0.21f) {
            c->glass |= smashSide > 0 ? 1 : 2; audio::lock(4, c->x, c->z); shakeCamera(0.12f); float w = CAR_TYPES[c->type].wid / 2; V3 g = {c->x + cosf(c->h) * smashSide * w, c->y + CAR_TYPES[c->type].hgt * 0.72f, c->z - sinf(c->h) * smashSide * w}; fx::sparks(g); fx::sparks(g); fx::dust(g); sneak::bang(13);
            if (c->type == CAR_VELA || c->type == CAR_RAGAZZA || (c->id * 2654435761u >> 24) % 100 < 58) soundAlarm(*c); else { police::crime(1, 0.2f, c->x, c->z, true); showPopup("NO ALARM. LUCKY."); }
        }
        if (smashT > 0.5f) { smashT = 0; getIn(*c); return false; } return true;
    }
    int r = jimId ? sneak::result() : 0; if (r) { Car *c = carById(jimId); jimId = 0; if (c) { if (r == 1) { c->locked = false; getIn(*c); } else if (r == 2) { smashGlass(*c, jimSide); return true; } else if (r == 4) { soundAlarm(*c); } } }
    if (sneak::jimming()) { Car *c = carById(jimId); if (!c || c->wrecked || c->hasDriver || police::stars() > 0) { if (c && police::stars() > 0) { smashGlass(*c, jimSide); } jimId = 0; sneak::quit(); return smashT > 0; } toDoor(*c, jimSide, dt); return true; }
    return sneak::busy();   // a door lock: rob.cpp's waiting for the answer
}
static bool camSnapped = false;   // D-PAD LEFT was tapped: the stick is read afresh
// Shooting from a car: the right stick only points (a ring on whoever that is, a line where there's nobody), a trigger does the rest.
// Best target: pursuing cop cars and their crews, gang shooters, armed civilians; with the stick you pick the side, and at the wheel anybody at all
static void lJob(float dt) {
    static float look = 0; static bool any = false; look -= dt; lJobNow = LJ_NONE; lSays = ""; lLive = false; const int w = weapons::inv.cur;
    if (P.car >= 0 || P.downT > 0 || board.kind || wires::on() || smashT > 0 || gameState != ST_PLAY || sneak::busy() || moves::holding() || act::riding() || act::frozen()) return;
    if (const int k = rob::shoutJob()) { lJobNow = LJ_SHOUT; lLive = rob::canShout(); lSays = k == 1 ? "START THE ROBBERY" : k == 2 ? "SHOUT: GET DOWN" : "SHOUT AT THEM"; return; }
    if (P.crouch && P.aimT <= 0) { lJobNow = LJ_WHISTLE; lLive = sneak::canWhistle(); lSays = "WHISTLE"; return; }
    if (!weapons::isGun(w) || rob::active() || rob::inActiveRoom(P.x, P.z)) return;
    if (look <= 0) { look = 0.2f; any = false; const float r = weapons::DEFS[w].range * 0.9f; for (auto &p : peds::list) if (lockable(p) && (p.x - P.x) * (p.x - P.x) + (p.z - P.z) * (p.z - P.z) < r * r) { any = true; break; } }
    lJobNow = LJ_LOCK; lLive = any; lSays = hard.on ? "NEXT TARGET" : any ? "LOCK ON" : "";
}
static bool carAim = false; static float carAimH = 0, rideAimT = 0;
static void aimFromCar(Car &c, bool stick, float stickH, bool anyone) {
    static uint32_t was = 0; uint32_t now = 0; float best = 1e9f; rideLock = false;
    auto consider = [&](float tx, float tz, float r, bool car, uint32_t key, float extra) {
        float dx = tx - c.x, dz = tz - c.z, d = sqrtf(dx * dx + dz * dz); if (d > 42 || d < 2) return; float score = d;
        if (stick) { float off = fabsf(wrapAngle(atan2f(dx, dz) - stickH)); if (off > (anyone ? 0.42f : 0.7f)) return; score = off * 60 + d * 0.3f + extra; }
        if (key == was) score -= 7;   // no flicking between two
        if (score >= best || !weapons::clearShot(c.x, c.z, tx, tz, c.y + 1.9f)) return; best = score; rideLock = true; rideX = tx; rideZ = tz; rideR = r; rideCar = car; now = key;
    };
    for (auto &o : cars) if (!o.wrecked && &o != &c && ((police::stars() > 0 && o.cop && o.ai == AI_PURSUIT) || o.ai == AI_GANG || o.ai == AI_STORY || (anyone && stick && (o.job == JT_TARGET || o.hasDriver) && o.ai != AI_CREW && o.type != CAR_TRAM))) consider(o.x, o.z, 2.6f, true, o.id * 2 + 1, o.cop || o.ai == AI_GANG || o.ai == AI_STORY || o.job ? 0.f : 16.f);
    for (auto &q : peds::list) {
        if (q.state == PED_DEAD || q.state == PED_DOWN) continue; bool hostile = (q.cop && police::stars() > 0 && q.state == PED_COP_CHASE) || (q.gang >= 0 && q.alert) || (q.state == PED_FIGHT && q.armed);
        if (hostile || (anyone && stick)) consider(q.x, q.z, 1.5f, false, (uint32_t)q.look * 2 + 2, hostile ? 0.f : 8.f);
    }
    was = now;
}
static void updatePlayer(const Input &in0, float dt) {
    Input in = in0; if (P.car < 0 || P.passenger) carAim = false;
    float fx = sinf(camYaw), fz = cosf(camYaw), rx = -cosf(camYaw), rz = sinf(camYaw);
    bool busyWas = wires::on() || board.kind;   // CIRCLE cancels these: the same press mustn't roll too
    if (wires::on() || board.kind || P.car >= 0) P.rollT = 0;   // a roll ends when she gets busy with a car
    if (P.car < 0 && wires::on()) {
        Car *hc = carById(wires::car()); const float hd = hc ? hypotf(hc->x - P.x, hc->z - P.z) : 99;
        if (!hc || hc->wrecked || hc->hasDriver || hd > 7 || P.downT > 0) wires::quit();
        else { const int r = wires::update(dt, in); if (r == 1) { hc->wired = true; boardCar((int)(hc - &cars[0])); } else if (r == 3) soundAlarm(*hc); }
        if (wires::on()) { traffic::update(dt); carCollisions(); updateCarsFx(dt); return; }
    }
    if (P.car < 0) { bool was = sneak::busy(); sneak::update(dt, in); if (was) in.pressed &= ~(B_CIRCLE | B_SQUARE | B_TRIANGLE | B_CROSS | B_L | B_R); }   // the lock had those
    if (P.car < 0 && carGame(dt)) { P.speed = 0; P.walkW = 0; P.idleT += dt; traffic::update(dt); carCollisions(); updateCarsFx(dt); return; }
    if (P.car < 0 && moves::sliding(dt)) { traffic::update(dt); carCollisions(); updateCarsFx(dt); return; }
    if (P.car < 0 && !act::riding() && updateBoard(in, dt)) { traffic::update(dt); carCollisions(); updateCarsFx(dt); return; }
    if (P.car < 0 && act::riding()) act::ride(in, dt);
    else if (P.car < 0) {
        bool down = P.downT > 0;
        if (down) {
            P.downT -= dt;
            P.x += P.vx * dt; P.z += P.vz * dt; P.vx *= 1 - 4 * dt; P.vz *= 1 - 4 * dt;
            P.speed = 0;
        }
        if (P.downT <= 0) P.stagger = false;
        bool still = down || (board.kind == BD_OUT && board.t < 0.42f);   // feet not on the ground yet
        float lx = still ? 0 : in.lx, ly = still ? 0 : in.ly;
        // The view swings round behind you while you run (updateCamera), so the first moment after you push the stick it goes on meaning the way it meant when
        // you pushed it, or every corner would turn into a circle. But it never stops listening: any movement of the thumb turns her by that much there and then, a new
        // direction is read straight off the screen, and if you go on holding it to one side she goes on coming round that way
        static float held0 = 0, ref = 0, heldT = 0, to = 0; static bool holding = false; const float sa = atan2f(lx, -ly), sm = sqrtf(lx * lx + ly * ly);
        if (sm < 0.15f) holding = false; else if (!holding || camSnapped) { holding = true; held0 = sa; ref = to = camYaw; heldT = 0; } camSnapped = false;
        if (holding) {
            const float mv = wrapAngle(sa - held0); heldT += dt; if (fabsf(mv) > 0.38f) { held0 = sa; to = camYaw; heldT = 0; } else held0 = wrapAngle(held0 + mv * clampf(1.2f * dt, 0, 1));   // somewhere new: as the screen was when you pushed it
            if (heldT > 0.50f) { const float off = wrapAngle(camYaw - ref), most = (fabsf(off) < 0.25f ? 1.2f : 0.70f) * dt; ref = to = wrapAngle(ref + clampf(off, -most, most)); } else { const float off = wrapAngle(to - ref), most = 15 * dt; ref = wrapAngle(ref + clampf(off, -most, most)); }
        }
        const float ux = sinf(ref), uz = cosf(ref); lx = sinf(sa) * sm; ly = -cosf(sa) * sm; float mx = -uz * lx - ux * ly, mz = ux * lx - uz * ly;
        float mag = clampf(sqrtf(lx * lx + ly * ly), 0, 1);
        float target = mag < 0.15f ? 0 : mag < 0.72f ? 2.0f + mag * 2.0f : ((in.held & B_CROSS) && act::canSprint() ? 10.4f * act::sprintMul() : 7.2f);   // half a push walks, a full one jogs, X sprints
        if (P.crouch) target = mag < 0.15f ? 0 : mag < 0.72f ? 1.2f + mag * 1.6f : 3.6f;
        if (P.punchT > 0) target = std::min(target, 1.f); target = arms::topSpeed(target);
        static float rollCool = 0, rollWant = 0; static TapHold cir; if (rollCool > 0) rollCool -= dt; if (rollWant > 0) rollWant -= dt;
        const bool grabbing = P.hold != 0; if (grabbing) { P.crouch = false; const float side = fabsf(wrapAngle(atan2f(mx, mz) - P.h)); target = mag < 0.15f ? 0 : side > 2.f ? 2.1f : 1.4f + mag * 1.5f; }
        // CIRCLE: a tap rolls, holding it gets her down. She stays down until it's held again, or she sprints
        if (grabbing || down || still || board.kind || rob::hostageHeld() || act::frozen()) cir = TapHold(), rollWant = 0;
        else {
            const int c = cir.step((in.pressed & B_CIRCLE) && !busyWas, (in.held & B_CIRCLE) != 0, dt, 0.24f);
            if (c == 2 && P.rollT <= 0) { P.crouch = !P.crouch; emote = -1; audio::step(9, false); } else if (c == 1) rollWant = 0.30f;   // still finishing the last one? it goes as soon as she's up
        }
        P.dip = cir.thinking() && !P.crouch && P.rollT <= 0;   // the knees go the moment you press, whichever it turns out to be
        if (P.crouch && (down || ((in.held & B_CROSS) && mag > 0.7f && P.rollT <= 0))) P.crouch = false;   // nobody sprints on their knees
        if (rollWant > 0 && P.rollT <= 0 && rollCool <= 0) {
            rollWant = 0; P.rollH = mag > 0.15f ? atan2f(mx, mz) : P.h; P.rollT = 0.52f; P.rollN++; P.punchT = 0; rollCool = 0.68f; emote = -1; audio::punch(false, P.x, P.z);
        }
        bool rolling = P.rollT > 0 && !down; if (P.rollT > 0) P.rollT -= dt;
        if (rolling) target = 0;
        if (!rolling && !still && mag > 0.7f && P.speed > 5.4f && P.punchT <= 0 && in.rx * in.rx + in.ry * in.ry < 0.09f && fabsf(wrapAngle(atan2f(mx, mz) - P.h)) > 2.15f) { P.turnN++; P.speed *= 0.22f; audio::step(9, false); }   // doubling back: she has to stop herself first
        P.speed = approach(P.speed, target, 30 * dt);
        float aimMag = sqrtf(in.rx * in.rx + in.ry * in.ry);
        float want = P.h;
        if (rolling) want = P.rollH;
        else if (aimMag > 0.3f) want = atan2f(rx * in.rx - fx * in.ry, rz * in.rx - fz * in.ry);
        else if (mag > 0.15f) want = atan2f(mx, mz);
        if (grabbing && aimMag <= 0.3f && fabsf(wrapAngle(want - P.h)) > 1.75f) want = P.h;   // pull back on the stick and you drag them backwards
        if (!down) P.h = wrapAngle(P.h + wrapAngle(want - P.h) * clampf((rolling ? 30 : grabbing ? 5 : 14) * dt, 0, 1));
        if (rolling) { P.speed = 5.2f + 4.6f * clampf(P.rollT / 0.4f, 0, 1); P.x += sinf(P.rollH) * P.speed * dt; P.z += cosf(P.rollH) * P.speed * dt; }
        else if (mag > 0.15f) {
            float l = sqrtf(mx * mx + mz * mz); mx /= l; mz /= l;
            P.x += mx * P.speed * dt; P.z += mz * P.speed * dt;
        }
        if (P.lungeT > 0 && !down && !rolling) { P.lungeT -= dt; P.x += P.lungeX * dt; P.z += P.lungeZ * dt; }
        for (int it = 0; it < 2; it++) {
            float px, pz;
            if (world::collide(P.x, P.z, 0.45f, 0.6f, P.y, px, pz)) { P.x += px; P.z += pz; }
            for (auto &c : cars) {
                float cc[2][2], r; carCircles(c, cc, r);
                for (auto &k : cc) {
                    float dx = P.x - k[0], dz = P.z - k[1], d2 = dx * dx + dz * dz, rr = r + 0.6f;
                    if (d2 < rr * rr && d2 > 1e-6f) { float d = sqrtf(d2); P.x += dx / d * (rr - d); P.z += dz / d * (rr - d); }
                }
            }
            for (auto &q : peds::list) {
                if (q.state == PED_DEAD || q.state == PED_DOWN || q.state == PED_HELD) continue;
                float dx = P.x - q.x, dz = P.z - q.z, d2 = dx * dx + dz * dz, rr = 1.2f;
                if (d2 < rr * rr && d2 > 1e-6f) { float d = sqrtf(d2); P.x += dx / d * (rr - d) * 0.5f; P.z += dz / d * (rr - d) * 0.5f; }
            }
        }
        P.y = world::height(P.x, P.z);
#ifndef __vita__
        { static const bool fl = getenv("SF_FOOTLOG") != 0; static int fno = 0; fno++; if (fl) printf("FT %d %.2f %.2f h %.3f cam %.3f ref %.3f st %.2f %.2f sp %.1f dt %.4f\n", fno, P.x, P.z, P.h, camYaw, ref, in.lx, in.ly, P.speed, dt); }
#endif
        P.walkW = approach(P.walkW, P.speed > 0.3f ? 1.f : 0.f, 6 * dt);
        P.animT += dt * clampf(P.speed / 2.4f, 0.6f, 2.6f);
        P.idleT += dt;
        bool busy = P.speed > 0.4f || P.aimT > 0 || P.punchT > 0 || P.downT > 0 || board.kind;
        if (emote >= 0) { emoteT += dt; if (busy || emoteT > animLen(emA[emote])) emote = -1; }
        stillT = busy || emote >= 0 ? 0 : stillT + dt;
        if (stillT > 9) {     // standing around: fidget
            static const int FIDGET[] = {EM_CROSS, EM_THINK, EM_FLIP, EM_CROSS, EM_WAVE};
            playerEmote(FIDGET[rand() % 5]);
        }
        if (P.punchT > 0) P.punchT -= dt;
        if (P.aimT > 0) P.aimT -= dt;
        int w = weapons::inv.cur;
        const weapons::Def &wd = weapons::DEFS[w];
        int prevLock = lockPed; lockPed = -1;
        if (w == weapons::W_FISTS) {
            hard.on = false;
            // left, right, then the big one. Press during a swing and the next one is queued; the blow lands when the fist does
            static float chainT = 0, landT = 0; static int chain = 0; static bool queued = false;
            static const float SWING[3] = {0.30f, 0.34f, 0.56f}, LAND[3] = {0.12f, 0.14f, 0.22f};
            chainT -= dt;
            if (landT > 0 && (landT -= dt) <= 0 && !down) {
                int hit = peds::punch(P.x, P.z, P.h, P.punchKind); audio::strike(hit, P.punchKind, P.x, P.z); rob::punchAt(P.x, P.z, P.h);
                if (hit == peds::HIT_COUNTER) { freeze(0.16f); shakeCamera(0.24f); chain = 2; } else if (hit == peds::HIT_FLOOR) { freeze(0.12f); shakeCamera(0.20f); } else if (hit) { freeze(P.punchKind == 1 ? 0.075f : 0.055f); shakeCamera(0.05f); } else if (P.punchKind >= 2) shakeCamera(0.06f);
                if (hit) wham::kick(sinf(P.h), cosf(P.h), hit >= peds::HIT_FLOOR ? 0.85f : P.punchKind == 1 ? 0.34f : 0.22f); if (hit >= peds::HIT_FLOOR) wham::floored(1);
            }
            if ((in.pressed & B_R) && !down && !rolling) queued = true;
            if (down) { queued = false; landT = 0; P.lungeT = 0; }
            if (queued && P.punchT <= 0) {
                const bool run = P.speed > 8.4f; queued = false; chain = run ? 2 : chainT > 0 ? (chain + 1) % 3 : 0; P.punchKind = run ? 3 : chain; P.punchN++;
                P.punchT = SWING[chain]; landT = LAND[chain]; chainT = SWING[chain] + 0.45f;
                // turn to whoever you meant and step into it, so the fist lands where the eye thinks it should
                int t = peds::punchTarget(P.x, P.z, mag > 0.3f ? want : P.h, mag > 0.3f, run ? 6.f : 4.2f);
                if (t >= 0) { const Ped &q = peds::list[t]; float dx = q.x - P.x, dz = q.z - P.z, d = sqrtf(dx * dx + dz * dz) + 1e-4f, v = clampf((d - 1.35f) / landT, 0, run ? 15.f : 11.f); P.h = atan2f(dx, dz); P.lungeX = dx / d * v; P.lungeZ = dz / d * v; P.lungeT = landT; }
                else { float v = run ? 7.5f : chain == 2 ? 3.f : 1.6f; P.lungeX = sinf(P.h) * v; P.lungeZ = cosf(P.h) * v; P.lungeT = landT; }
            }
        } else if (weapons::kind(w) == weapons::K_BLADE) { hard.on = false; arms::melee(in, dt, down, rolling, mag, want, mag > 0.3f || aimMag > 0.3f);
        } else if (weapons::kind(w) == weapons::K_THROW) { hard.on = false; arms::lob(in, dt, down || rolling, aimMag > 0.3f, aimMag > 0.3f ? want : P.h, aimMag);
        } else if (!down) {
            bool stick = aimMag > 0.3f;
            float aimH = stick ? want : P.h;
            if ((in.pressed & B_L) && lJobNow == LJ_LOCK) cycleHard(aimH, wd.range * 0.9f);
            if (resolveHard()) {
                float dx = hard.x - P.x, dz = hard.z - P.z, th = atan2f(dx, dz);
                hard.idle += dt; if (stick || (in.held & B_R)) hard.idle = 0;
                // let go: target out of range, you've wandered off for a while, or you've pushed the stick well away from them
                if (dx * dx + dz * dz > wd.range * wd.range * 1.3f || hard.idle > 5 || (stick && fabsf(wrapAngle(want - th)) > 1.0f)) hard.on = false;
                else { lockPed = hard.idx; aimH = th; want = th; P.aimT = std::max(P.aimT, 0.3f); P.h = wrapAngle(P.h + wrapAngle(th - P.h) * clampf(16 * dt, 0, 1)); }
            }
            if (!hard.on && (stick || (in.held & B_R))) {   // soft lock only while actually aiming or shooting
                // sticky: keep the target you already had while it stays roughly where you're pointing (no flicking between two)
                if (prevLock >= 0 && prevLock < (int)peds::list.size() && lockable(peds::list[prevLock])) {
                    Ped &t = peds::list[prevLock]; float dx = t.x - P.x, dz = t.z - P.z, d = sqrtf(dx * dx + dz * dz);
                    if (d < wd.range * 0.9f && d > 0.5f && (dx * sinf(aimH) + dz * cosf(aimH)) / d > 0.74f) lockPed = prevLock;
                }
                if (lockPed < 0) lockPed = weapons::autoTarget(P.x, P.z, aimH, wd.range * 0.85f);
                if (lockPed >= 0) { Ped &t = peds::list[lockPed]; aimH = atan2f(t.x - P.x, t.z - P.z); }
            }
            if (stick) P.aimT = 0.3f;
            {   // settle on one target and your aim closes up; look away, run or pull the trigger and it opens again
                static int on = -1; static float held = 0; if (lockPed < 0 || lockPed != on) { on = lockPed; weapons::focus = 0; held = 0; } else { held += dt; weapons::focus = approach(weapons::focus, 1.f, dt * (P.speed > 4 ? 0.35f : P.speed > 0.5f ? 0.8f : P.crouch ? 1.6f : 1.15f)); }
            }
            if (lockPed >= 0) { lockKey = (uint32_t)peds::list[lockPed].look; lockAt = clock_; } if (lockPed >= 0 && (stick || hard.on)) peds::aimedAt(lockPed);   // a gun on someone: hands up (GTA 6 muggings)
            bool trig = !rolling && (wd.autoFire ? (in.held & B_R) != 0 : (in.pressed & B_R) != 0);
            if (trig && weapons::inv.cool <= 0) {
                if (weapons::inv.ammo[w] > 0) { if (!weapons::trigger(true)) P.aimT = std::max(P.aimT, 0.3f); else {
                    P.h = aimH; P.aimT = 0.6f;
                    weapons::fire(w, P.x, P.z, P.y + 2.1f, aimH, weapons::BY_PLAYER, 0); weapons::focus *= wd.autoFire ? 0.8f : 0.15f;
                    rob::onShot();
                    shakeCamera(w == weapons::W_SHOTGUN || w == weapons::W_MAGNUM ? 0.15f : w == weapons::W_MINIGUN ? 0.06f : 0.04f);
                    weapons::spent();
                } }
            }
        }
        int dealer = econ::nearDealer(P.x, P.z, 3.f), house = prop::atHouse(P.x, P.z), garage = prop::atGarage(P.x, P.z);
        int trunk = trunkAt(P.x, P.z);
        if (garage >= 0) {   // only a garage with something in it takes the button
            bool any = false; for (auto &v : prop::pvs) if (v.house == garage && !v.out) any = true;
            if (!any) garage = -1;
        }
        bool shop = prop::atDealership(P.x, P.z), usedTri = false;
        const int mate = crew::bagMate(); static int ran = -9; static float outT = 9; outT = frameNo - ran > 1 ? 0 : outT + dt; ran = frameNo;   // outT: how long you've been back out on the street
        if ((in.pressed & B_TRIANGLE) && !down && (dealer >= 0 || house >= 0 || garage >= 0 || shop || trunk >= 0 || mate >= 0)) {
            if (dealer >= 0 && !story::open(story::U_DEAL)) showPopup("\"DO I KNOW YOU?\" GO AND SEE AUNTIE MO FIRST"); else if (dealer >= 0) ui::openTrade(dealer);
            else if (mate >= 0) ui::openCrewBags(mate);
            else if (trunk >= 0) ui::openTrunk(cars[trunk].id);
            else if (house >= 0) {
                if (outT < 0.7f) {}   // the press that got you out doesn't put you straight back in
                else if (prop::houses[house].owned) {
                    int c = rob::bankCash();
                    if (c > 0) { char cb[48]; snprintf(cb, sizeof cb, "LAUNDERED $%d", c); showPopup(cb); }
                    home::enter(house);
                } else ui::openBuyHouse(house);
            }
            else if (garage >= 0) ui::openGarage(garage);
            else ui::openDealership();
            usedTri = true; taxi::busyButton();
        }
        if ((in.pressed & B_TRIANGLE) && !down && !usedTri) {
            int best = -1; float bd = 5.5f * 5.5f;
            for (size_t i = 0; i < cars.size(); i++) {
                if (cars[i].wrecked || cars[i].type == CAR_TRAM) continue;
                float dx = cars[i].x - P.x, dz = cars[i].z - P.z, d2 = dx * dx + dz * dz;
                if ((taxi::mine(cars[i].id) || crew::waitingFor(cars[i].id) >= 0) && d2 < 11 * 11 && fabsf(carSpeed(cars[i])) < 3) { best = (int)i; break; }   // your cab: that's the one you meant
                if (d2 < bd) { bd = d2; best = (int)i; }
            }
            if (best >= 0) {
                Car &bc = cars[best]; taxi::busyButton();
                const bool cold = !bc.hasDriver && bc.personal < 0 && !bc.cop;
                if (cold && bc.locked) breakIn(bc);
                else if (cold && needsWiring(bc)) startHotwire(bc);
                else { P.crouch = false; boardCar(best); }
            }
        }
        // getting run over
        for (auto &c : cars) {
            float sp = sqrtf(c.vx * c.vx + c.vz * c.vz);
            if (sp < 5 || P.downT > 0) continue;
            float cc[2][2], r; carCircles(c, cc, r);
            for (auto &k : cc) {
                float dx = P.x - k[0], dz = P.z - k[1];
                if (dx * dx + dz * dz < (r + 0.9f) * (r + 0.9f)) { hurtPlayer((sp - 4) * 3.2f, k[0], k[1], 4 + sp * 0.4f); break; }
            }
        }
    } else if (P.passenger) {   // riding shotgun: the crew drives, you shoot - with a proper lock-on
        hard.on = false;
        Car &c = cars[P.car];
        float rmag = sqrtf(in.rx * in.rx + in.ry * in.ry);
        int w = weapons::inv.cur;
        if (!weapons::armed(w)) { for (int k = 1; k < weapons::NW; k++) if (weapons::isGun(k) && weapons::inv.ammo[k] > 0) { weapons::inv.cur = k; w = k; break; } }   // pull the gun out
        float stickH = rmag > 0.4f ? atan2f(rx * in.rx - fx * in.ry, rz * in.rx - fz * in.ry) : 0; aimFromCar(c, rmag > 0.4f, stickH, false);
        bool trig = weapons::DEFS[w].autoFire ? (in.held & B_R) != 0 : (in.pressed & B_R) != 0; rideAimT = trig || rmag > 0.4f ? 1.2f : rideAimT - dt; if (rideAimT > 0) carAimH = rideLock ? atan2f(rideX - c.x, rideZ - c.z) : rmag > 0.4f ? stickH : c.h;
        if (weapons::trigger(trig)) {
            float aimH = rideLock ? atan2f(rideX - c.x, rideZ - c.z) : rmag > 0.4f ? stickH : c.h;
            const V3 win = armRoot(c, aimH); weapons::fire(w, win.x, win.z, c.y + 1.9f, rideLock ? atan2f(rideX - win.x, rideZ - win.z) : aimH, weapons::BY_PLAYER, c.id, rideLock ? 0.02f : 0.05f); carShot = true;
            weapons::spent();
        }
        if (weapons::kind(w) == weapons::K_THROW && (in.pressed & B_R)) lobOut(c, rideLock ? atan2f(rideX - c.x, rideZ - c.z) : rmag > 0.4f ? stickH : c.h, rideLock ? hypotf(rideX - c.x, rideZ - c.z) : 15.f);
        P.x = c.x; P.z = c.z; P.y = c.y; P.h = c.h;
        if (c.wrecked || !c.hasDriver) exitCar();
        else if (in.pressed & B_TRIANGLE) { if (fabsf(carSpeed(c)) < 9) exitCar(); else showPopup("WAIT TILL WE SLOW DOWN"); }
    } else {
        Car &c = cars[P.car];
        CarInput ci;
        {   // parked, CIRCLE held: engine off, lights off, everybody down
            static bool meant = false; if (in.pressed & B_CIRCLE) meant = fabsf(carSpeed(c)) < 1.8f && !(in.held & B_R); if (in.held & B_R) meant = false;   // it has to start with the car stopped and your foot off the gas: nitro into a wall isn't asking to hide
            bool can = meant && !isBoat(c.type) && !isBike(c.type) && c.type != CAR_TRAM && fabsf(carSpeed(c)) < 1.8f && !c.wrecked && (in.held & B_CIRCLE); P.hideT = can ? P.hideT + dt : 0; bool was = P.hide; P.hide = can && P.hideT > 0.22f;
            if (P.hide) { in.held &= ~(B_R | B_L); in.lx = 0; in.rx = in.ry = 0; c.lights = false; in.held |= B_CROSS; if (!was) audio::ui(2); } else if (was) { c.lights = true; audio::ui(1); }
        }
#ifndef __vita__
        if (thumbs) { const CarInput q = thumbDrive(c, dt); in.lx = q.steer; in.held &= ~(B_R | B_L | B_CROSS | B_CIRCLE); if (q.throttle > 0) in.held |= B_R; if (q.brake > 0) in.held |= B_L; if (q.handbrake) in.held |= B_CROSS; }
#endif
        ci.throttle = (in.held & B_R) ? 1.f : 0.f;
        ci.brake = (in.held & B_L) ? 1.f : 0.f;
        P.steer = approach(P.steer, in.lx, (in.lx * P.steer < 0 ? 26.f : fabsf(in.lx) > fabsf(P.steer) ? 12.f : 15.f) * dt);   // a tenth of a second from nothing to full lock, and the same again to go over to the other side
        ci.steer = P.steer * (0.62f + 0.38f * fabsf(P.steer)); ci.handbrake = (in.held & B_CROSS) != 0;
        if (autoDrive) ci = traffic::autopilot(c, dt); if (racerK > 0 && extras::raceAim(c.goX, c.goZ)) ci = traffic::racer(c, dt, racerK);
#ifndef __vita__
        { static const bool cl = getenv("SF_CARLOG") != 0; static int fno = 0; fno++; if (cl) printf("CL %d %.2f %.2f h %.3f v %.2f sp %.2f steer %.2f hb %d gas %.0f drift %.0f slip %.2f side %d stop %d dt %.4f air %d vy %.1f y %.1f\n", fno, c.x, c.z, c.h, carSpeed(c), hypotf(c.vx, c.vz), ci.steer, ci.handbrake, ci.throttle, c.drift, c.slip, (int)c.side, hitStop > 0, dt, c.air, c.vy, c.y); }
        if (thumbs && getenv("SF_THLOG")) { static int k = 0; if (++k % 3 == 0) printf("TH %.1f %.1f h %.2f v %.1f steer %.2f gas %.0f br %.0f drift %.0f ang %.2f spin %.2f grip %.2f\n", c.x, c.z, c.h, carSpeed(c), ci.steer, ci.throttle, ci.brake, c.drift, wrapAngle(c.h - atan2f(c.vx, c.vz)), c.spin, c.gripK); }
#endif
        // drive-by: the right stick aims, L shoots (it's only the brake when you're not aiming)
        float rmag = sqrtf(in.rx * in.rx + in.ry * in.ry); int w = weapons::inv.cur; static float heldAim = 0; const bool armed = c.type != CAR_ENGINE && !P.hide; bool was = carAim;
        heldAim = rmag > 0.35f && armed ? 0.25f : heldAim - dt; carAim = armed && heldAim > 0; if (!carAim) rideLock = false;
        if (carAim) {
            if (!was && !weapons::armed(w)) { for (int k = 1; k < weapons::NW; k++) if (weapons::isGun(k) && weapons::inv.ammo[k] > 0) { weapons::inv.cur = k; w = k; break; } }   // pull the gun out
            if (rmag > 0.35f) carAimH = atan2f(rx * in.rx - fx * in.ry, rz * in.rx - fz * in.ry); aimFromCar(c, true, carAimH, true); ci.brake = 0;
            bool trig = weapons::DEFS[w].autoFire ? (in.held & B_L) != 0 : (in.pressed & B_L) != 0; if (weapons::kind(w) == weapons::K_THROW && trig) lobOut(c, rideLock ? atan2f(rideX - c.x, rideZ - c.z) : carAimH, rideLock ? hypotf(rideX - c.x, rideZ - c.z) : 15.f);
            if (weapons::trigger(trig)) {
                const V3 win = armRoot(c, rideLock ? atan2f(rideX - c.x, rideZ - c.z) : carAimH); weapons::fire(w, win.x, win.z, c.y + 1.9f, rideLock ? atan2f(rideX - win.x, rideZ - win.z) : carAimH, weapons::BY_PLAYER, c.id, rideLock ? 0.02f : 0.04f); carShot = true; shakeCamera(0.03f);
                weapons::spent();
            }
        }
        { static float ph = 0; float w = wrapAngle(c.h - ph) / std::max(dt, 1e-3f), v = carSpeed(c); ph = c.h; static float hold = 0; int8_t b = v > 2 && v < 15 && fabsf(w) > 0.30f && !ci.handbrake && c.drift <= 0 ? (w > 0 ? 1 : -1) : 0; c.blinkT += dt; if (b) { if (!c.blink) c.blinkT = 0; c.blink = b; hold = 0.7f; } else if ((hold -= dt) <= 0) c.blink = 0; }   // yours come on as you turn in
        updateCar(c, ci, dt);
        if (c.type == CAR_SUAVE && fabsf(carSpeed(c)) < 6 && !P.hide) {   // hydraulics: stick forward for the front, back for the back, left or right for that side, nothing for the lot
            static bool told = false; if (!told && fabsf(carSpeed(c)) < 0.5f && popupT <= 0 && !bannerUp()) { told = true; showPopup("HYDRAULICS! STOP, THEN TAP X. THE STICK PICKS WHICH END GOES UP"); }
            if ((in.pressed & B_CROSS) && !(in.held & B_R)) { if (fabsf(in.lx) > 0.5f && fabsf(in.lx) > fabsf(in.ly)) hop(c, 0, 0, in.lx); else hop(c, in.ly > 0.4f ? 0.f : 1.f, in.ly < -0.4f ? 0.f : 1.f); static int n = 0; static const char *const S[5] = {"AYYYY!", "HIT IT AGAIN!", "THAT'S CLEAN!", "DO THE BACK! DO THE BACK!", "MY CAR DOESN'T EVEN START"}; if (++n % 4 == 0) for (auto &p : peds::list) if (p.state == PED_WALK && !p.cop && !p.sc && p.gang < 0 && hypotf(p.x - c.x, p.z - c.z) < 11) { beat::shout(p, S[n / 4 % 5]); break; } }
        }
        audio::playerInput(ci.throttle);
        P.x = c.x; P.z = c.z; P.y = c.y; P.h = c.h;
        if (c.burnT > 0 && !c.wrecked && popupT <= 0) showPopup("IT'S ON FIRE - GET OUT!");
        bool slow = fabsf(carSpeed(c)) < 5;
        int spray = prop::atSpray(c.x, c.z), garage = prop::atGarage(c.x, c.z);
        if ((in.pressed & B_TRIANGLE) && slow && spray >= 0) { if (story::open(story::U_SPRAY)) ui::openSpray(); else showPopup("\"WE DON'T DO WALK-INS.\" ASK RICHIE"); }
        else if ((in.pressed & B_TRIANGLE) && slow && garage >= 0 && c.personal >= 0) {   // park it in the garage
            prop::PV &pv = prop::pvs[c.personal];
            pv.house = garage; pv.out = false; pv.trunk = c.trunk;
            int idx = P.car; exitCar(); removeCar(idx);
            showPopup("CAR STORED");
        }
        else if ((in.pressed & B_TRIANGLE) && fabsf(carSpeed(c)) < 8) {
            if (garage >= 0 && slow) showPopup("REGISTER IT AT A SPRAY & PRAY FIRST");
            exitCar();
        }
        else if ((in.pressed & B_TRIANGLE) && !isBoat(c.type) && c.type != CAR_TRAM) moves::bail(c);   // didn't fancy waiting for it to stop
    }
    { PROF_SCOPE(P_TRAFFIC); traffic::update(dt); }
    { PROF_SCOPE(P_CARCOL); carCollisions(); } bikeFalls();
#ifndef __vita__
    if (aiMeter) meterTick(dt);
#endif
    if (P.car >= 0) { Car &c = cars[P.car]; shake = std::max(shake, c.bump); if (c.bump > 1.0f) freeze(0.045f); c.bump = 0; }   // only for a proper crash
#ifndef __vita__
    { static const bool bl = getenv("SF_BUMPLOG") != 0; if (bl && P.car >= 0 && cars[P.car].bump > 0.15f) printf("BUMP %.2f at %.0f %.0f\n", cars[P.car].bump, P.x, P.z); }
#endif
    audio::carBumps();
    for (auto &c : cars) c.bump = 0;
    { PROF_SCOPE(P_CARFX); updateCarsFx(dt); }
}
static V2 takenTo(bool busted) { return busted ? V2{3270.f, 1388.f} : V2{2640.f, 1718.f}; }   // the station, the hospital: where the map says they are
static void respawn(bool busted) {
    float deathX = P.x, deathZ = P.z; const V2 to = takenTo(busted); const float tx = to.x, tz = to.z;
    // nearest sidewalk to the station / hospital
    float bx = tx, bz = tz;
    for (int r = 0; r < 200; r += 4) {
        bool found = false;
        for (int a = 0; a < 16 && !found; a++) {
            float x = tx + cosf(a * PI / 8) * r, z = tz + sinf(a * PI / 8) * r;
            if (world::cellAt(x, z) == world::C_WALK) { bx = x; bz = z; found = true; }
        }
        if (found) break;
    }
    if (P.car >= 0) { cars[P.car].driven = false; P.car = -1; }
    weapons::hands(false); moves::cancel(); jobs::cancel(); rob::cancel(); wires::quit(); sneak::quit(); smashT = 0; jimId = 0; P.crouch = false; crew::onRespawn();
    police::reset(); gangs::calm();                                                  // dying or getting nicked settles it. With everybody
    arms::reset(); wham::reset(); tread::reset(); sideshow::reset(); P = Player(); P.x = bx; P.z = bz; P.y = world::height(bx, bz); P.health = jobs::maxHealth();
    if (story::down(busted)) bustCarId = 0; else if (busted && story::favor()) { bustCarId = 0; showPopup("ORTIZ LOST THE PAPERWORK. YOU'VE STILL GOT EVERYTHING"); } else {   // in the middle of somebody's job? You go again, and it costs you nothing
    int fee, seized = 0; bool impounded = false;
    int pocket = money; money = 0;   // GTA 6: whatever cash was on you is gone - the bank's what's safe
    if (busted) {
        fee = std::min(wallet::bank, std::max(100, wallet::bank / 20));
        for (int w = 0; w < weapons::NW; w++) if (weapons::kind(w) != weapons::K_BLADE) weapons::inv.ammo[w] = 0;   // guns, yes. Nobody at the station wanted to write up a loaf of bread
        weapons::inv.cur = weapons::W_FISTS;
        int lostBags = (int)econ::mine().size(), lostTrunk = 0;
        econ::mine().clear();
        if (Car *c = bustCarId ? carById(bustCarId) : 0) {
            lostTrunk = (int)c->trunk.size();
            c->trunk.clear();
            if (c->personal >= 0) { prop::pvs[c->personal].trunk.clear(); prop::pvs[c->personal].out = false; }
            for (size_t i = 0; i < cars.size(); i++) if (&cars[i] == c) { c->personal = -1; removeCar((int)i); impounded = true; break; }
        }
        bustCarId = 0;
        seized = lostBags + lostTrunk; impounded = lostTrunk > 0 || impounded;
    } else {
        fee = std::min(wallet::bank, std::max(50, wallet::bank / 40));
        seized = (int)econ::mine().size();
        bags::dropAll(deathX, deathZ, econ::mine());   // GTA 6: they stay where you fell - go back for them
    }
    wallet::bank -= fee;
    char b[96];
    if (!busted) {
        if (seized) snprintf(b, sizeof b, "HOSPITAL BILL: -$%d. %d BAG%s LEFT WHERE YOU FELL", fee, seized, seized > 1 ? "S" : "");
        else snprintf(b, sizeof b, "HOSPITAL BILL: -$%d", fee);
    }
    else if (seized) snprintf(b, sizeof b, "FINED $%d. LOST YOUR GUNS + %d BAG%s%s", fee, seized, seized > 1 ? "S" : "", impounded ? ". CAR IMPOUNDED" : "");
    else snprintf(b, sizeof b, "FINED $%d. LOST YOUR GUNS", fee);
    showPopup(b);
    if (pocket > 0) { snprintf(b, sizeof b, busted ? "THEY TOOK THE $%d IN YOUR POCKETS" : "THE $%d IN YOUR POCKETS IS GONE", pocket); showPopup(b); }
    }
    camX = P.x; camZ = P.z; camY = P.y;
    world::stream(P.x, P.z, true);
    gameState = ST_PLAY; for (auto &a : animr) a.respawn(); board = Board(); P.stagger = false; bodyClip(P, "ShakeOff");
}
static float lookX, lookZ;   // smoothed look-ahead offset
// switching to someone across town (GTA V): pull up and away, wipe to her colour while her block gets built, drop in on her.
// The city holds still meanwhile, so nothing stalls and nothing happens to you while you can't see
static int trMode = 0; static float trT = 0, trA = 0;
void wipe() { trMode = 1; trT = 0; } bool wiping() { return trMode != 0; }
void cut() { trMode = 2; trT = 0; trA = 1; camX = P.x; camZ = P.z; camY = P.y; camH = 60; camYaw = P.h; }   // no pulling up first: you were already somewhere else
static bool transit(float realDt) {   // true = hold the game this frame
    if (trMode == 0) {
        static int whoWas = -1; bool swapped = whoWas >= 0 && whoWas != econ::who; whoWas = econ::who; float dx = camX - P.x, dz = camZ - P.z; if (!swapped || gameState != ST_PLAY || dx * dx + dz * dz < 300 * 300) return false;
        trMode = 1; trT = 0;
    }
    trT += realDt;
    if (trMode == 1) { camH += (40 + 260 * trT) * realDt; trA = clampf(trT / 0.42f, 0, 1); if (trT > 0.42f) { trMode = 2; trT = 0; camX = P.x; camZ = P.z; camY = P.y; lookX = lookZ = 0; camH = 105; } return true; }
    if (trMode == 2) { trA = 1; if (hypotf(camX - P.x, camZ - P.z) > 40) { camX = P.x; camZ = P.z; camY = P.y; }   /* whoever asked for the cut moved you after they asked */ if (trT > 0.25f && world::ready(P.x, P.z)) { trMode = 3; trT = 0; } return true; }
    trA = 1 - clampf(trT / 0.45f, 0, 1); camH += (38 - camH) * clampf(3.2f * realDt, 0, 1); if (trT > 0.9f) trMode = 0;
    return false;
}
static void drawTransit() {
    if (trMode == 0 || trA <= 0) return; begin2D();
    RGB c = crew::color(econ::who), d = shade(c, 0.45f); float w = (SCREEN_W + 260) * trA; int from = trMode == 3 ? 1 : 0;   // slanted bars sweep across, then off the other side
    for (int i = 0; i < 6; i++) { float h = SCREEN_H / 6.f, x = from ? SCREEN_W + 130 - w * (0.75f + 0.05f * i + 0.0f) - 0.f : -130; float ww = trMode == 2 ? SCREEN_W + 260 : w * (0.75f + 0.05f * i); if (trMode == 2) x = -130; if (trMode == 3) x = SCREEN_W + 130 - ww; hud::slant2D(x, i * h, ww, h + 1, 26, i & 1 ? mix(d, c, 0.12f) : d); }
    if (trA > 0.75f) { const char *n = story::titled() ? story::title() : crew::name(econ::who); float t = trT * 5; hud::comicText(SCREEN_W / 2 - textWidth(n, 7) / 2, SCREEN_H / 2 - 40, n, 7, rgb(255, 255, 255), 255, 0.15f, false);
        for (int i = 0; i < 3; i++) circle2D(SCREEN_W / 2 - 26 + i * 26, SCREEN_H / 2 + 46, 6 + 2.5f * sinf(t - i * 0.9f), c, 255, 14); }
    end2D();
}
// ---------------------------------------------------------------- comic words: pop up where it happened, gone in half a second
struct Word { V3 p; char s[20]; float t, size, tilt; RGB c; }; static Word words[6]; static int wordAt = 0; static M4 hudView;
void word(V3 at, const char *s, RGB c, float size) { if (getenv("SF_LOG")) printf("WORD %s\n", s); Word &w = words[wordAt++ % 6]; w.p = at; snprintf(w.s, sizeof w.s, "%s", s); w.t = 0.7f; w.size = size; w.c = c; w.tilt = 0.12f + 0.05f * (wordAt % 3); }
static bool toHud(V3 p, float &x, float &y) {
    const float *m = hudView.m; float cx = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], cy = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], cz = -(m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]); if (cz < 3) return false;
    const float k = SCREEN_H / 2 / tanf(19.f * PI / 180.f) / cz; x = SCREEN_W / 2 + cx * k; y = SCREEN_H / 2 - cy * k; return x > -80 && x < SCREEN_W + 80 && y > -40 && y < SCREEN_H + 40;
}
bool screenAt(V3 p, float &x, float &y) { return toHud(p, x, y) && x > 24 && x < SCREEN_W - 24 && y > 40 && y < SCREEN_H - 30; }
static void drawWords(float dt) {
    float x, y; bool open = false; auto go = [&] { if (!open) { begin2D(); open = true; } };
    for (auto &w : words) if (w.t > 0) { w.t -= dt; w.p.y += dt * 1.6f; if (!toHud(w.p, x, y)) continue; go(); const float k = 1 - w.t / 0.7f, z = w.size * (0.55f + 0.45f * hud::easeBack(clampf(k * 5.5f, 0, 1))); hud::comicText(x - textWidth(w.s, z) / 2, y - z * 4, w.s, z, w.c, (uint8_t)(255 * clampf(w.t * 6, 0, 1)), w.tilt); }
    if (P.car < 0) for (auto &q : peds::list) if (q.windT > 0 && toHud({q.x, q.y + 4.6f, q.z}, x, y)) { go(); const float z = 5.2f + 1.4f * clampf((q.windT - 0.38f) / 0.14f, 0, 1); hud::comicText(x - textWidth("!", z) / 2, y - z * 5, "!", z, rgb(255, 60, 50)); }
    if (open) end2D();
}
// The Chinatown Wars camera: always the same high angle, always trying to get round behind you so that the way you're going is up the screen.
// It turns like something with a little weight (no jerks), leaves your aim alone, and D-PAD LEFT puts it straight there.
static float camTurn = 0, camSnap = 0, shut = 0;   // shut: how closed in it is where you are, eased
static void swingTo(float h, float k, float most, float dt) {
    const float d = wrapAngle(h - camYaw), w = fabsf(d) < 0.03f ? 0.f : clampf(d * k, -most, most); camTurn = approach(camTurn, w, (fabsf(w) > fabsf(camTurn) ? 9.f : 16.f) * dt);
}
void centreCamera() { camSnap = 0.35f; camSnapped = true; }
static void updateCamera(float dt) {
    float tx = P.x, tz = P.z, wantH = 30, wlx = 0, wlz = 0; bool turning = false;
    if (P.car >= 0) {
        Car &c = cars[P.car]; float sp = fabsf(carSpeed(c)), vel = sqrtf(c.vx * c.vx + c.vz * c.vz);
        wlx = c.vx * 0.6f; wlz = c.vz * 0.6f; wantH = P.hide ? 27 : 38 + std::min(sp, 45.f) * 0.7f;
        float l = sqrtf(wlx * wlx + wlz * wlz); if (l > 22) { wlx *= 22 / l; wlz *= 22 / l; }
        // behind the way you're travelling, leaning towards where the nose points: a drift opens the corner up, a spin doesn't whip it round. Reversing leaves it be
        const float v = carSpeed(c); if ((v > 1.5f || vel > 6) && v > -1 && !c.air && c.donut < 0.15f) {   /* donuts: the street stays put and she goes round */ const float trav = vel > 4 ? atan2f(c.vx, c.vz) : c.h; swingTo(wrapAngle(trav + clampf(wrapAngle(c.h - trav), -0.9f, 0.9f) * 0.45f), 1.5f + vel * 0.07f, 2.9f, dt); turning = true; }
    } else if (P.aimT > 0 && weapons::armed(weapons::inv.cur) && gameState == ST_PLAY) {   // aiming: ease in a little, peek ahead
        wantH = 25; wlx = sinf(P.h) * 4; wlz = cosf(P.h) * 4;
    } else if (gameState == ST_PLAY) {   // on foot: lead a little where you're running; pull back when the cops are on you
        float lead = P.speed * 0.45f; wlx = sinf(P.h) * lead; wlz = cosf(P.h) * lead;
        if (police::stars() >= 2) wantH = 34;
        static float still = 0; still = P.speed > 0.6f ? 0 : still + dt; const bool busy = P.aimT > 0 || P.punchT > 0 || P.downT > 0 || P.lungeT > 0 || P.rollT > 0 || rob::controlsLocked() || handsFull();
        if (pit::on()) { swingTo(PI, 2.2f, 2.2f, dt); turning = true; }   // ringside: the seats don't move
        else if (!busy && (P.speed > 0.6f || (still > 0.35f && still < 2.5f))) { swingTo(P.h, P.speed > 0.6f ? 2.2f : 1.8f, (P.speed > 0.6f ? 1.0f + 0.22f * P.speed : 1.6f) * (rob::inActiveRoom(P.x, P.z) ? 0.5f : 1), dt); turning = true; }
    }
    {   // down an alley, or anywhere with a wall at each elbow: come in close
        static float ask = 0, is = 0; if ((ask -= dt) <= 0) { ask = 0.10f; is = gameState == ST_PLAY && !P.hide ? world::tight(P.x, P.z, P.y) : 0; } shut = approach(shut, is, (is > shut ? 2.4f : 1.1f) * dt); const float k = smooth(clampf(shut, 0, 1)); wantH *= 1 - (P.car >= 0 ? 0.22f : 0.27f) * k; wlx *= 1 - 0.35f * k; wlz *= 1 - 0.35f * k;
    }
    if (!turning) camTurn = approach(camTurn, 0, 16 * dt);
    if (camSnap > 0) { camSnap -= dt; camTurn = 0; float h = P.car >= 0 ? cars[P.car].h : P.h, d = wrapAngle(h - camYaw); camYaw = wrapAngle(camYaw + d * (1 - expf(-24 * dt))); if (fabsf(d) < 0.02f) camSnap = 0; }
    else camYaw = wrapAngle(camYaw + camTurn * dt);
    float lk = clampf((P.car >= 0 ? 2.2f : 3.f) * dt, 0, 1);
    lookX = lerpf(lookX, wlx, lk); lookZ = lerpf(lookZ, wlz, lk);
    tx += lookX; tz += lookZ;
    {   // frame the landmarks, look a little further ahead than behind, and never let a building stand in the way
        float sp = P.car >= 0 ? fabsf(carSpeed(cars[P.car])) : 0; bool calm = gameState == ST_PLAY && !(P.car < 0 && P.aimT > 0) && !P.hide && trMode == 0;
        look::update(dt, camYaw, wantH, P.car >= 0, sp, calm, tx, tz); float fwd = P.car >= 0 ? 2.f : 3.f; tx += look::shiftX() + sinf(camYaw) * fwd; tz += look::shiftZ() + cosf(camYaw) * fwd;
        // whatever it's showing off, you stay on the screen: well clear of the bottom edge, the top and the sides
        float fx = sinf(camYaw), fz = cosf(camYaw), ox = tx - P.x, oz = tz - P.z, f = ox * fx + oz * fz, s = ox * fz - oz * fx, p = look::pitch(), back = camH / tanf(p), m = P.car >= 0 ? 0.30f : 0.235f;
        f = clampf(f, back - camH / tanf(p - 0.24f), back - camH / tanf(std::min(p + m, 1.5f))); s = clampf(s, -camH * 0.5f, camH * 0.5f); tx = P.x + fx * f + fz * s; tz = P.z + fz * f - fx * s;
    }
    if (handsFull()) { wantH = std::max(24.f, world::tallestNear(P.x, P.z, 22) - P.y + 9.f); float o = wantH * 0.34f; tx = P.x - cosf(camYaw) * o; tz = P.z + sinf(camYaw) * o; }   // hands at work on the left, the lock itself on the right
    float k = clampf(5 * dt, 0, 1); story::camera(tx, tz, wantH);
    camX = lerpf(camX, tx, k); camZ = lerpf(camZ, tz, k);
    pit::camera(tx, tz, wantH);
    if (moves::holding()) wantH *= 0.80f;   // closer while she's got somebody
    camY = lerpf(camY, P.y, k); camH = lerpf(camH, wantH, clampf((handsFull() ? 4.f : moves::holding() ? 3.f : shut > 0.02f ? 2.8f : 1.5f) * dt, 0, 1));
    shake = std::max(0.f, shake - dt * (1.5f + shake * 3));
}
float debugCamH = 0;   // test harness: pull the camera in for model close-ups
static M4 viewMatrix(V3 &eyeOut) {
    float camH = debugCamH > 0 ? debugCamH : ::camH;
    if (walkin::on()) { V3 e, a; walkin::view(e, a); eyeOut = e; return m4lookat(e, a, {0, 1, 0}); }
    if (cine::on()) { V3 e, a; cine::view(e, a); eyeOut = e; return m4lookat(e, a, {0, 1, 0}); }
    camH *= wham::closer(); float back = camH / tanf(look::pitch());
    V3 at = {camX, camY, camZ};
    V3 eye = {camX - sinf(camYaw) * back, camY + camH, camZ - cosf(camYaw) * back};
    if (shake > 0) {   // smooth layered sines instead of white noise: punchy, not nauseating
        float a = std::min(sqrtf(shake) * 0.7f, 1.f), t = clock_;
        float ox = (sinf(t * 37) + 0.6f * sinf(t * 23 + 1.3f)) * a, oz = (sinf(t * 31 + 2) + 0.6f * sinf(t * 19 + 0.4f)) * a, oy = sinf(t * 29 + 0.7f) * a * 0.4f;
        eye.x += ox; eye.y += oy; eye.z += oz; at.x += ox * 0.6f; at.z += oz * 0.6f;
    }
    wham::nudge(eye, at);
    eyeOut = eye;
    return m4lookat(eye, at, {0, 1, 0});
}
static M4 s_vp;   // the last city view, for putting words over people
bool toScreen(V3 p, float &sx, float &sy) { const float *m = s_vp.m, X = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], Y = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], W = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]; if (W < 0.1f) return false; sx = (X / W * 0.5f + 0.5f) * SCREEN_W; sy = (0.5f - Y / W * 0.5f) * SCREEN_H; return true; }
static void setup3D(const M4 &view) {
    glMatrixMode(GL_PROJECTION);
    M4 p = m4persp(38.f * PI / 180.f, (float)SCREEN_W / SCREEN_H, 2.f, 900.f);
    glLoadMatrixf(p.m);
    glMatrixMode(GL_MODELVIEW); glLoadMatrixf(view.m);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
    s_vp = p * view; cull::set(p, view);   // city view only; switched off again before the HUD
}
#include "arms.inc"
// the weapon, in her right hand: along the forearm while it's being drawn, level with her aim once it's up
static V3 rideAim; static bool rideGun; static const Car *bikeUnder();
static void drawGun(const Animator &A, int w) {
    static int HB[NMODELS], FB[NMODELS]; static bool got[NMODELS]; if (!got[curModel]) { got[curModel] = true; HB[curModel] = neato.bone("hand.R"); FB[curModel] = neato.bone("forearm.R"); } const int hb = HB[curModel], fb = FB[curModel];   // each of them has her own skeleton: Nyx's hands aren't where Neato's are
    if (hb < 0 || fb < 0) return; if (w > weapons::W_SHOTGUN) { drawArms(A, w, neato.bonePos(hb), norm(neato.bonePos(hb) - neato.bonePos(fb))); return; }
    V3 wrist = neato.bonePos(hb), arm = norm(wrist - neato.bonePos(fb)), aim = {0, sinf(A.recoil * (w == weapons::W_SMG ? 0.10f : 0.38f)), cosf(A.recoil * 0.38f)}; if (bikeUnder()) { rideGun = true; aim = norm(v3(rideAim.x, sinf(A.recoil * 0.38f), rideAim.z)); }
    float k = smooth((A.aimW - 0.35f) / 0.5f) * smooth(A.drawT / 0.14f); if (A.holsterT < 1) k *= 1 - smooth(A.holsterT / 0.1f);
    const bool sg = w == weapons::W_SHOTGUN, smg = w == weapons::W_SMG; const float rl = smooth(A.reW), rt = A.reT; float slide = 0; bool noMag = false, inHand = false;   // see weapons.cpp for the times
    V3 f = norm(arm * (1 - k) + aim * k);
    if (rl > 0) {   // tipped up and in towards the other hand while she's busy with it
        const float in_ = smg ? 0.76f : 0.62f, rk = smg ? 1.06f : 0.84f, up = sg ? clampf(rt / 0.18f, 0, 1) * (1 - clampf((rt - 0.54f) / 0.1f, 0, 1)) : clampf(rt / 0.14f, 0, 1) * (1 - clampf((rt - rk - 0.03f) / 0.1f, 0, 1));
        f = norm(f * (1 - up * rl) + (sg ? norm(v3(0.62f, 0.10f, 0.78f)) : norm(v3(0.40f, 0.42f, 0.82f))) * (up * rl)); if (sg) { const float t = rt - 0.20f; inHand = rt > 0.10f && t < 0.20f; if (t > 0.42f) slide = sinf(clampf((t - 0.44f) / 0.16f, 0, 1) * PI) * 0.09f; }
        else { noMag = rt > (smg ? 0.24f : 0.20f) && rt < in_; inHand = noMag && rt > in_ - 0.30f; slide = rt < rk + 0.05f ? clampf((rt - rk + 0.09f) / 0.09f, 0, 1) * 0.05f : 0; }
    }
    V3 r = norm(cross(v3(0, 1, 0), f)), u = cross(f, r), h = wrist + arm * 0.045f;
    M4 m = {{r.x, r.y, r.z, 0, u.x, u.y, u.z, 0, f.x, f.y, f.z, 0, h.x, h.y, h.z, 1}};
    MeshBuilder gm; const RGB metal = rgb(40, 42, 48), grip = rgb(70, 50, 35), lit = rgb(92, 96, 108);
    const float len = sg ? 0.46f : smg ? 0.30f : 0.15f;
    if (w == weapons::W_PISTOL) { gm.box(-0.024f, -0.012f, -0.02f, 0.024f, 0.022f, len, metal); gm.box(-0.026f, 0.02f, -0.025f - slide, 0.026f, 0.052f, len - slide, slide > 0 ? lit : metal); }
    else gm.box(-0.025f, -0.01f, -0.02f, 0.025f, 0.05f, len, metal);
    gm.box(-0.02f, -0.09f, -0.03f, 0.02f, 0, 0.02f, sg ? grip : metal);
    if (smg) { if (!noMag) gm.box(-0.015f, -0.12f, 0.06f, 0.015f, -0.01f, 0.1f, metal); gm.box(-0.012f, 0, -0.14f, 0.012f, 0.03f, -0.02f, metal); if (slide > 0) gm.box(-0.045f, 0.02f, 0.10f - slide, -0.02f, 0.04f, 0.13f - slide, lit); }
    if (sg) { gm.box(-0.03f, -0.04f, -0.22f, 0.03f, 0.04f, -0.02f, grip); const float p = slide > 0 ? slide : A.fireT > 0.2f && A.fireT < 0.5f ? sinf((A.fireT - 0.2f) / 0.3f * PI) * 0.09f : 0; gm.box(-0.032f, -0.035f, 0.18f - p, 0.032f, 0.015f, 0.32f - p, grip); }
    if (inHand && rl > 0.4f) {   // the fresh one, in her other hand
        static int LB[NMODELS], LF[NMODELS]; static bool gotL[NMODELS]; if (!gotL[curModel]) { gotL[curModel] = true; LB[curModel] = neato.bone("hand.L"); LF[curModel] = neato.bone("forearm.L"); } const int lb = LB[curModel], lf = LF[curModel]; const V3 lw = neato.bonePos(lb), la = norm(lw - neato.bonePos(lf)), q = lw + la * 0.07f; const float hw = 0.026f, hh = sg ? 0.055f : smg ? 0.10f : 0.075f;   // bigger than life, so it reads from up there
        MeshBuilder lm; lm.box(q.x - hw, q.y - hh, q.z - hw * 1.4f, q.x + hw, q.y + hh, q.z + hw * 1.4f, sg ? rgb(232, 52, 42) : rgb(150, 158, 176)); lm.box(q.x - hw, sg ? q.y - hh : q.y + hh, q.z - hw * 1.4f, q.x + hw, sg ? q.y - hh + 0.02f : q.y + hh + 0.014f, q.z + hw * 1.4f, rgb(232, 190, 84)); drawArrays(lm.v.data(), (int)lm.v.size());
    }
    glPushMatrix(); glMultMatrixf(m.m); drawArrays(gm.v.data(), (int)gm.v.size()); glPopMatrix();
}
// a crew member who isn't the one you're playing: same model, own tint, simpler animation
struct Gaze { float t = 0.5f, x = 0, z = 0, up = 0; bool on = false; };   // who she's looking at, and for how much longer
void gaze(Player &p, Gaze &g, bool you, float dt);
static int crewPass = 0;   // 1: only work out the pose (the bending goes to the second core), 2: only draw it, 0: both, here and now
// what she's carrying: one slung across her back, one in her hand. They ride on her chest and her hand, so they lean and swing with her
static void drawDuffels(int who) {
    const int n = std::min<int>(2, (int)econ::carry[who].size()); if (!n) return; static MeshBuilder bm; struct Ch { int sb = -1, ch = -1, hl = -1; }; static Ch C[NMODELS]; Ch &c = C[curModel]; if (c.ch < 0) { c.ch = neato.bone("spine.003"); c.hl = neato.bone("hand.L"); } if (c.ch < 0) return;
    auto rig = [&](int b) { const V3 c0 = neato.bones[b].head, cp = neato.bonePos(b), X = neato.boneDir(b, v3(1, 0, 0)), Y = neato.boneDir(b, v3(0, 1, 0)), Z = neato.boneDir(b, v3(0, 0, 1)), t = cp - X * c0.x - Y * c0.y - Z * c0.z; return M4{{X.x, X.y, X.z, 0, Y.x, Y.y, Y.z, 0, Z.x, Z.y, Z.z, 0, t.x, t.y, t.z, 1}}; };
    const V3 b0 = neato.bones[c.ch].head; bm.clear(); bags::duffel(bm, {0, 0, 0}, 0.24f, 0.11f, 0.12f, 0, 0); M4 m = rig(c.ch) * m4trans(b0.x - 0.01f, b0.y + 0.06f, b0.z - 0.24f) * m4rotz(0.42f) * m4rotx(-1.15f);
    glPushMatrix(); glMultMatrixf(m.m); drawArrays(bm.v.data(), (int)bm.v.size()); glPopMatrix(); if (n < 2) return;
    const V3 h0 = neato.bonePos(c.hl < 0 ? c.ch : c.hl); bm.clear(); bags::duffel(bm, {h0.x + 0.02f, h0.y - 0.20f, h0.z}, 0.27f, 0.12f, 0.12f, PI / 2, 1); bm.obox({h0.x + 0.02f, h0.y - 0.05f, h0.z}, 0.015f, 0.05f, 0.09f, 0, rgb(30, 26, 32)); drawArrays(bm.v.data(), (int)bm.v.size());
}
// phone, controller, mug, pizza, marker
static void drawInHand(int kind, float t) {
    static int HR[NMODELS], HL[NMODELS], FR[NMODELS]; static bool got[NMODELS]; if (!got[curModel]) { got[curModel] = true; HR[curModel] = neato.bone("hand.R"); HL[curModel] = neato.bone("hand.L"); FR[curModel] = neato.bone("forearm.R"); } if (HR[curModel] < 0 || HL[curModel] < 0 || FR[curModel] < 0) return;
    const V3 r = neato.bonePos(HR[curModel]), l = neato.bonePos(HL[curModel]), arm = norm(r - neato.bonePos(FR[curModel])), h = r + arm * 0.05f; static MeshBuilder m; m.clear();
    if (kind == 1) { m.obox({h.x, h.y + 0.05f, h.z + 0.01f}, 0.036f, 0.062f, 0.010f, 0, rgb(26, 24, 32)); m.obox({h.x, h.y + 0.05f, h.z - 0.004f}, 0.030f, 0.054f, 0.010f, 0, fmodf(t, 3.1f) < 1.6f ? rgb(150, 222, 255) : rgb(255, 214, 236)); }
    else if (kind == 2) { const V3 c = (r + l) * 0.5f; m.obox({c.x, c.y + 0.02f, c.z + 0.07f}, 0.085f, 0.018f, 0.045f, 0, rgb(236, 236, 242)); m.obox({c.x + 0.045f, c.y + 0.043f, c.z + 0.07f}, 0.014f, 0.008f, 0.014f, 0, rgb(255, 98, 36)); m.obox({c.x - 0.045f, c.y + 0.043f, c.z + 0.07f}, 0.014f, 0.008f, 0.014f, 0, rgb(60, 60, 72)); }
    else if (kind == 3) { m.cylinder({h.x, h.y - 0.02f, h.z + 0.02f}, 0.042f, 0.046f, 0.10f, 8, rgb(255, 98, 36)); m.cylinder({h.x, h.y + 0.081f, h.z + 0.02f}, 0.038f, 0.038f, 0.002f, 8, rgb(84, 48, 30)); }
    else if (kind == 4) { const float y = h.y + 0.035f, z = h.z + 0.02f; const RGB ch = rgb(255, 204, 92), cr = rgb(206, 140, 70); for (int k = 0; k < 2; k++) { const float q = y - k * 0.012f; const V3 a = {h.x - 0.06f, q, z - 0.03f}, b = {h.x + 0.06f, q, z - 0.03f}, c = {h.x, q, z + 0.13f}; m.tri(a, b, c, k ? cr : ch); m.tri(c, b, a, k ? cr : ch); } m.obox({h.x, y, z - 0.035f}, 0.065f, 0.014f, 0.014f, 0, cr); m.obox({h.x - 0.015f, y + 0.006f, z + 0.02f}, 0.014f, 0.004f, 0.014f, 0.5f, rgb(210, 50, 40)); m.obox({h.x + 0.02f, y + 0.006f, z + 0.05f}, 0.012f, 0.004f, 0.012f, 0.2f, rgb(210, 50, 40)); }
    else if (kind == 5) { m.obox({h.x + arm.x * 0.05f, h.y + arm.y * 0.05f, h.z + arm.z * 0.05f}, 0.012f, 0.012f, 0.055f, atan2f(arm.x, arm.z), rgb(228, 40, 50)); }
    const V3 o = kind == 2 ? (r + l) * 0.5f : h; for (auto &q : m.v) { q.x = o.x + (q.x - o.x) * 1.7f; q.y = o.y + (q.y - o.y) * 1.7f; q.z = o.z + (q.z - o.z) * 1.7f; }   // a real phone would be two pixels
    drawArrays(m.v.data(), (int)m.v.size());
}
static void drawFurs(int who) {   // round her shoulders, if the hat says so. From up here it's the first thing you see
    if (!biz::furs(who)) return; static int B_[NMODELS][3]; static bool got[NMODELS]; if (!got[curModel]) { got[curModel] = true; B_[curModel][0] = neato.bone("upper_arm.L"); B_[curModel][1] = neato.bone("upper_arm.R"); B_[curModel][2] = neato.bone("spine.004"); } const int *b = B_[curModel]; if (b[0] < 0 || b[1] < 0 || b[2] < 0) return;
    const V3 l = neato.bonePos(b[0]), r = neato.bonePos(b[1]), n = neato.bonePos(b[2]), mid = (l + r) * 0.5f, ax = norm(l - r), fw = norm(cross(ax, v3(0, 1, 0))); const float w = len(l - r) * 0.5f; static MeshBuilder m; m.clear();
    static const float S_[13][4] = {{0.55f, -0.34f, 0.17f, 0.058f}, {0.70f, -0.17f, 0.16f, 0.068f}, {0.86f, 0.00f, 0.11f, 0.078f}, {0.98f, 0.10f, 0.02f, 0.084f}, {0.84f, 0.12f, -0.09f, 0.082f}, {0.46f, 0.15f, -0.14f, 0.080f}, {0, 0.16f, -0.155f, 0.080f}, {-0.46f, 0.15f, -0.14f, 0.080f}, {-0.84f, 0.12f, -0.09f, 0.082f}, {-0.98f, 0.10f, 0.02f, 0.084f}, {-0.86f, 0.00f, 0.11f, 0.078f}, {-0.70f, -0.17f, 0.16f, 0.068f}, {-0.55f, -0.34f, 0.17f, 0.058f}};   // across, up, forward, how fat
    struct Tuft { V3 d; RGB c; }; enum { NB = 4 * 7 * 6 }; static Tuft B[13][NB]; static bool made = false; if (!made) { made = true;   // thirteen lumpy balls, worked out once
        for (int i = 0; i < 13; i++) { int n = 0; for (int j = 0; j < 4; j++) for (int k = 0; k < 7; k++) { auto P_ = [&](int a, int d) { const float v = -PI / 2 + PI * d / 4, u = 2 * PI * (a + 0.5f * (d & 1)) / 7, f = 1 + 0.16f * ((a % 7 * 5 + d * 3 + i) % 3 - 1); return V3{sinf(u) * cosf(v) * f, sinf(v) * f, cosf(u) * cosf(v) * f}; }; const V3 a = P_(k, j), d = P_(k + 1, j), e = P_(k + 1, j + 1), f = P_(k, j + 1); const float sh = (a + d + e + f).y * 0.25f; const RGB col = sh > 0.45f ? rgb(255, 252, 255) : sh > 0 ? rgb(240, 230, 244) : rgb(188, 168, 200); for (const V3 &q : {a, d, e, a, e, f}) B[i][n++] = {q, col}; } } }
    m.v.resize(13 * NB); V3 c[13]; for (int i = 0; i < 13; i++) { const float *q = S_[i]; c[i] = mid + ax * (q[0] * w * 1.06f) + v3(0, (n.y - mid.y) * 0.25f + q[1] * 0.42f, 0) + fw * q[2]; }
    for (int pass = 0; pass < 2; pass++) { Vtx *o = m.v.data(); for (int i = 0; i < 13; i++) { const float R = S_[i][3] * (pass ? 1.f : 1.20f); for (const Tuft &t : B[i]) { const RGB k = pass ? t.c : rgb(20, 10, 26); *o++ = {c[i].x + t.d.x * R, c[i].y + t.d.y * R, c[i].z + t.d.z * R, 0, 0, k.r, k.g, k.b, 255}; } }
        if (!pass) glDepthMask(GL_FALSE); drawArrays(m.v.data(), (int)m.v.size()); if (!pass) glDepthMask(GL_TRUE); }
}
void drawCrewBody(const Player &p, RGB tint, bool gun, int weapon, bool down, int who) {
    if (!cull::sphere(p.x, p.y + 0.9f, p.z, 2.5f)) return;   // off screen (always drawn when culling is off, e.g. safehouse)
    selectModel(who);
    Outfit dressed(who);
    AnimIn an; an.x = p.x; an.z = p.z; an.h = p.h; an.speed = p.speed; an.idleT = p.idleT; an.unit = PLAYER_SCALE * 1.15f * crewDrawScale * MODEL_SCALE[curModel];
    { static Gaze gz[NMODELS]; if (crewPass != 2 && who >= 0 && who < NMODELS && !down && crewDrawScale == 1) gaze(const_cast<Player &>(p), gz[who], false, animDt); }
    poseOf(an, p); if (p.extra >= 0) { static const int C[4] = {clip::CARIN, clip::CARINR, clip::CAROUT, clip::CAROUTR}; an.extra = clip::id[C[(p.extra - 5) & 3]]; an.extraT = p.extraT; } else if (p.emo >= 0 && p.speed < 0.4f && !down && !gun) { an.extra = emA[p.emo]; an.extraT = p.emoT; } else if (p.pose >= 0 && !down && !gun) { an.extra = p.pose; an.extraT = p.poseT; an.easy = true; } an.weapon = weapon; an.aiming = gun; if (weapons::kind(weapon) == weapons::K_BLADE && !down) { an.blade = weapon == weapons::W_SAW ? 3 : weapon == weapons::W_BAT || weapon == weapons::W_BREAD || weapon == weapons::W_GOLF ? 2 : 1; an.guard = p.squared; } an.crouch = p.crouch; an.cool = p.cool; an.down = down; an.downLeft = down ? 9.f : 0.f; an.hitN = p.hitN; an.hitDir = p.hitDir;
    Animator &A = animr[curModel]; if (crewPass != 2) { neato.later = crewPass == 1; A.update(neato, an, animDt); neato.later = false; } if (crewPass == 1) return;
    M4 m = m4trans(p.x + (p.shrink > 0 ? p.offX : 0), p.y, p.z + (p.shrink > 0 ? p.offZ : 0)) * m4roty(p.h) * m4scale(PLAYER_SCALE * 1.15f * crewDrawScale * MODEL_SCALE[curModel] * (1 - 0.6f * p.shrink)); neato.stood = m; neato.stoodAt = {p.x, 0, p.z}; neato.stoodN = p.shrink > 0.9f ? 0 : shownN;
    glPushMatrix(); glMultMatrixf(m.m);
    {
        M4 o = m4trans(0, -0.01f, 0) * m4scale3(1.09f, 1.015f, 1.09f);
        glPushMatrix(); glMultMatrixf(o.m); glDepthMask(GL_FALSE);
        neato.render(false, rgb(14, 8, 24), 255);
        glDepthMask(GL_TRUE); glPopMatrix();
    }
    glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.5f);
    neato.render(true, tint);
    glDisable(GL_ALPHA_TEST);
    if (who >= 0 && neato.headBone >= 0) { M4 hm = neato.boneMatrix(neato.headBone); glPushMatrix(); glMultMatrixf(hm.m); if (rob::maskT > 0.5f && crewDrawScale == 1) rob::drawMask(who, headLo, headHi, neato.fit, 1); else biz::drawAccessories(who, headLo, headLo, headHi); glPopMatrix(); } drawFurs(who);
    if (A.gunShow > 0) drawGun(A, weapon);
    if (who >= 0 && !down && crewDrawScale == 1) drawDuffels(who); if (p.prop && !down) drawInHand(p.prop, p.poseT);
    glPopMatrix();
}
// one of the sisters standing on a set, holding a pose. Face: -1 leaves it to the clip
void drawActress(int who, float x, float y, float z, float yaw, const char *clip, float ct, const int *face, RGB tint, int slot, bool fresh) {
    static Animator S[6]; Animator &A = S[slot % 6]; if (fresh) A = Animator(); selectModel(who); Outfit dressed(who);
    float s = 1.09f * (1 + (MODEL_SCALE[curModel] - 1) * 0.8f); AnimIn an; an.unit = s; an.x = 3.f + who; an.idleT = 1.3f + who; if (clip) { an.extra = neato.find(clip); an.extraT = ct; } if (fresh) { A.update(neato, an, 0.4f); A.update(neato, an, 0.4f); } else A.update(neato, an, 0.0001f);
    if (face) { static const int R_[3] = {0, 2, 3}; for (int k = 0; k < 3; k++) if (face[k] >= 0) neato.cell[R_[k]] = face[k]; }
    M4 m = m4trans(x, y, z) * m4roty(yaw) * m4scale(s); glPushMatrix(); glMultMatrixf(m.m);
    { M4 o = m4trans(0, -0.006f, 0) * m4scale3(1.045f, 1.008f, 1.045f); glPushMatrix(); glMultMatrixf(o.m); glDepthMask(GL_FALSE); neato.render(false, rgb(14, 8, 16), 255); glDepthMask(GL_TRUE); glPopMatrix(); }
    glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.5f); neato.render(true, tint); glDisable(GL_ALPHA_TEST);
    if (neato.headBone >= 0) { M4 hm = neato.boneMatrix(neato.headBone); glPushMatrix(); glMultMatrixf(hm.m); biz::drawAccessories(who, headLo, headLo, headHi); glPopMatrix(); } drawFurs(who);
    glPopMatrix(); dressed.off(); selectModel(econ::who); glDisable(GL_TEXTURE_2D);
}
// whoever paid for it, twelve feet tall, in what the invoice calls gold
void drawGilded(float x, float y, float z, float yaw, float size) {
    static Animator A; static int was = -1; const int who = 0; selectModel(who); Outfit dressed(who); AnimIn an; an.unit = size; an.x = 9; an.idleT = 1.3f; an.extra = neato.find("Power"); an.extraT = 0.62f; if (was != who) { was = who; A = Animator(); A.update(neato, an, 0.4f); A.update(neato, an, 0.4f); } else A.update(neato, an, 0.0001f);
    M4 m = m4trans(x, y, z) * m4roty(yaw) * m4scale(size); glPushMatrix(); glMultMatrixf(m.m); { M4 o = m4trans(0, -0.006f, 0) * m4scale3(1.05f, 1.012f, 1.05f); glPushMatrix(); glMultMatrixf(o.m); glDepthMask(GL_FALSE); neato.render(false, rgb(14, 8, 16), 255); glDepthMask(GL_TRUE); glPopMatrix(); }
    neato.render(false, rgb(172, 112, 22), 255); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); glDepthMask(GL_FALSE); glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.5f); neato.render(true, rgb(96, 104, 60)); glDisable(GL_ALPHA_TEST); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPopMatrix(); dressed.off(); selectModel(econ::who); glDisable(GL_TEXTURE_2D);
}
// trying things on: her, in a tall mirror. Close up for hair, hats and glasses, all of her for the rest
void drawMirror(int who, float x, float y, float w, float h, float face, float t) {
    static Animator A; static int was = -1; static float close = 0; static float last = 0; const float dt = clampf(t - last, 0, 0.1f); last = t; selectModel(who); if (was != who) { was = who; A = Animator(); act::mirrorYaw = 0; } Outfit dressed(who); close = lerpf(close, face, 1 - expf(-dt * 9));
    begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(18, 14, 13), 170); rect2D(x + 8, y + 10, w, h, rgb(0, 0, 0), 120); rect2D(x - 5, y - 5, w + 10, h + 10, hud::INK, 255); rect2D(x, y, w, h, hud::ORANGE, 255); rect2D(x + 5, y + 5, w - 10, h - 10, hud::INK, 255);
    rect2D(x + 8, y + 8, w - 16, h - 16, rgb(96, 60, 104)); { const RGB a = rgb(255, 176, 110), b = rgb(86, 48, 104); grad2D(x + 8, y + 8, w - 16, h - 16, b, 255, 255, 0, 0); grad2D(x + 8, y + 8 + (h - 16) * 0.35f, w - 16, (h - 16) * 0.65f, a, 0, 0, 190, 190); }
    for (int i = 0; i < 2; i++) hud::quad2D(x + 40 + i * 60, y + 8, x + 74 + i * 78, y + 8, x + 8 + i * 60, y + 150 + i * 60, x + 8, y + 96 + i * 70, rgb(255, 255, 255), 16);   // glass
    circle2D(x + w / 2, y + h - 34, 1, hud::INK, 0, 6); hud::quad2D(x + 8, y + h - 46, x + w - 8, y + h - 46, x + w - 8, y + h - 8, x + 8, y + h - 8, rgb(70, 40, 74), 255); end2D(); sfSync();
    const int X = (int)x + 8, Y = (int)y + 8, W = (int)w - 16, H = (int)h - 16; glViewport(X, SCREEN_H - Y - H, W, H); glClear(GL_DEPTH_BUFFER_BIT); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); cull::off();
    const float s = 1 + (MODEL_SCALE[curModel] - 1) * 0.6f, tall = headHi.y * s, cy = lerpf(tall * 0.505f, tall * 0.885f, sqrtf(close)), far_ = lerpf(tall * 3.45f, tall * 1.32f, close);
    glMatrixMode(GL_PROJECTION); M4 pr = m4persp(20.f * PI / 180.f, W / (float)H, 0.2f, 30.f); glLoadMatrixf(pr.m); glMatrixMode(GL_MODELVIEW); M4 v = m4lookat({0, cy + 0.12f * far_ * 0.35f, far_}, {0, cy, 0}, {0, 1, 0}); glLoadMatrixf(v.m);
    AnimIn an; an.unit = s; an.x = 9.f + who; an.idleT = 0.6f + fmodf(t, 40.f); static int cheer = 0; static bool cheering = false; const bool c = act::mirrorCheerT < 1.5f; if (c && !cheering) cheer = (cheer + 1) % 3; cheering = c; if (c) { static const char *C[3] = {"Power", "Laugh", "Wave"}; an.extra = neato.find(C[cheer]); an.extraT = act::mirrorCheerT; } A.update(neato, an, dt);
    M4 m = m4roty(0.30f + act::mirrorYaw) * m4scale(s); glPushMatrix(); glMultMatrixf(m.m);
    { M4 o = m4trans(0, -0.006f, 0) * m4scale3(1.045f, 1.008f, 1.045f); glPushMatrix(); glMultMatrixf(o.m); glDepthMask(GL_FALSE); neato.render(false, rgb(14, 8, 16), 255); glDepthMask(GL_TRUE); glPopMatrix(); }
    glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.5f); neato.render(true, rgb(255, 255, 255)); glDisable(GL_ALPHA_TEST);
    if (neato.headBone >= 0) { M4 hm = neato.boneMatrix(neato.headBone); glPushMatrix(); glMultMatrixf(hm.m); biz::drawAccessories(who, headLo, headLo, headHi); glPopMatrix(); }
    glPopMatrix(); dressed.off(); selectModel(econ::who); glDisable(GL_TEXTURE_2D); glDisable(GL_DEPTH_TEST); glViewport(0, 0, SCREEN_W, SCREEN_H);
    begin2D(); rect2D(x + 8, y + h - 42, w - 16, 34, hud::INK, 200); hud::drawPrompt(x + w / 2, y + h - 31, "RIGHT STICK TURNS HER ROUND", 1.5f, 220, 1, rgb(255, 226, 196), false); end2D();
}
// one car, turning, in a window: for people who buy them off the internet
void drawCarCard(int type, int color, float x, float y, float w, float h, float yaw) {
    begin2D(); rect2D(x - 3, y - 3, w + 6, h + 6, hud::INK, 255); grad2D(x, y, w, h * 0.62f, rgb(120, 206, 240), 255, 255, 255, 255); grad2D(x, y, w, h * 0.62f, rgb(255, 250, 226), 0, 0, 210, 210); rect2D(x, y + h * 0.62f, w, h * 0.38f, rgb(122, 116, 118), 255); for (int i = 0; i < 6 && 24 + i * 100 + 66 < w; i++) hud::slant2D(x + 24 + i * 100, y + h - 16, 54, 6, 10, rgb(250, 226, 110), 255); const int nf = std::max(3, (int)(w / 52)); for (int i = 0; i < nf; i++) { const float q = x + 4 + i * (w - 42) / (nf - 1); hud::quad2D(q, y + 6, q + 34, y + 6, q + 17, y + 30, q + 17, y + 30, i % 3 == 0 ? rgb(230, 60, 50) : i % 3 == 1 ? rgb(255, 255, 255) : rgb(60, 110, 210), 255); } rect2D(x, y + 4, w, 3, hud::INK, 255);   // bunting. There's always bunting
    end2D(); sfSync(); const int X = (int)x, Y = (int)y, W = (int)w, H = (int)h; glViewport(X, SCREEN_H - Y - H, W, H); glClear(GL_DEPTH_BUFFER_BIT); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); cull::off();
    const float L = std::max(5.2f, CAR_TYPES[type].len), d = L * 1.95f; glMatrixMode(GL_PROJECTION); M4 pr = m4persp(22.f * PI / 180.f, W / (float)H, 0.5f, 80.f); glLoadMatrixf(pr.m); glMatrixMode(GL_MODELVIEW); M4 v = m4lookat({0, d * 0.42f, d}, {0, 0.75f, 0}, {0, 1, 0}); glLoadMatrixf(v.m);
    Car c; c.type = type; c.color = color; c.h = yaw; { const CarType &t = CAR_TYPES[type]; VtxVec s; const float a = t.len / 2 + 0.25f, b = t.wid / 2 + 0.25f, sn = sinf(yaw), cs = cosf(yaw); const float C[4][2] = {{a, b}, {a, -b}, {-a, -b}, {-a, b}}; Vtx q[4]; for (int i = 0; i < 4; i++) q[i] = {C[i][0] * sn + C[i][1] * cs + 0.25f, 0.01f, C[i][0] * cs - C[i][1] * sn + 0.2f, 0, 0, 10, 8, 30, 110}; const int O[6] = {0, 1, 2, 0, 2, 3}; for (int i : O) s.push_back(q[i]); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); drawArrays(s.data(), 6); glDepthMask(GL_TRUE); glDisable(GL_BLEND); }
    drawCar(c); glDisable(GL_DEPTH_TEST); glViewport(0, 0, SCREEN_W, SCREEN_H);
}
// her face in a small circle, for texts. A ring drawn first at the front of the depth buffer cuts the square picture to a disc
void drawFace(int who, float cx, float cy, float r, RGB bg) {
    int S = (int)(r * 2 + 0.5f), X = (int)(cx - r), Y = (int)(cy - r); sfSync(); glViewport(X, SCREEN_H - Y - S, S, S);
    glClear(GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); cull::off(); glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION); M4 o = m4ortho(-1, 1, -1, 1, -1, 1); glLoadMatrixf(o.m); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    static VtxVec v; v.clear(); auto P2 = [&](float a, float q, float z, RGB c, uint8_t al) { v.push_back({cosf(a) * q, sinf(a) * q, z, 0, 0, c.r, c.g, c.b, al}); };
    for (int i = 0; i < 24; i++) { float a = i * PI / 12, b = (i + 1) * PI / 12; P2(a, 0.97f, 0.99f, bg, 0); P2(a, 2, 0.99f, bg, 0); P2(b, 2, 0.99f, bg, 0); P2(a, 0.97f, 0.99f, bg, 0); P2(b, 2, 0.99f, bg, 0); P2(b, 0.97f, 0.99f, bg, 0); }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); drawArrays(v.data(), (int)v.size()); v.clear();
    for (int i = 0; i < 24; i++) { float a = i * PI / 12, b = (i + 1) * PI / 12; P2(0, 0, -0.99f, mix(bg, rgb(255, 255, 255), 0.25f), 255); P2(a, 1, -0.99f, bg, 255); P2(b, 1, -0.99f, bg, 255); }
    drawArrays(v.data(), (int)v.size()); glDisable(GL_BLEND);
    selectModel(who); Outfit dressed(who);
    struct Bust { bool made = false; Mesh m, ink; std::vector<Model::Piece> p; M4 head; int cell[4]; }; static Bust bust_[NMODELS]; Bust &B = bust_[curModel];   // posed once and kept: a face the size of a coin isn't worth moving a whole body for, sixty times a second
    if (!B.made) { B.made = true; Animator A; AnimIn an; an.unit = 1; an.idleT = 0.4f; for (int i = 0; i < 20; i++) A.update(neato, an, 1 / 30.f); std::vector<Vtx> v; neato.bust(neato.eyes.y - 0.75f, v, B.p); B.m.upload(v.data(), (int)v.size());
        std::vector<LeanVtx> k(v.size()); for (size_t i = 0; i < v.size(); i++) k[i] = {v[i].x, v[i].y, v[i].z, 14, 8, 24, 255}; B.ink.uploadLean(k.data(), (int)k.size()); B.head = neato.headBone >= 0 ? neato.boneMatrix(neato.headBone) : m4trans(0, 0, 0); for (int i = 0; i < 4; i++) B.cell[i] = neato.restCell[i]; }
    int cellWas[4]; for (int i = 0; i < 4; i++) { cellWas[i] = neato.cell[i]; neato.cell[i] = B.cell[i]; }
    V3 e = neato.eyes;
    glMatrixMode(GL_PROJECTION); M4 pr = m4persp(20.f * PI / 180.f, 1, 0.3f, 12.f); glLoadMatrixf(pr.m); glMatrixMode(GL_MODELVIEW);
    M4 vw = m4lookat({e.x + 0.35f, e.y + 0.02f, e.z + 1.75f}, {e.x, e.y - 0.05f, 0}, {0, 1, 0}); glLoadMatrixf(vw.m);
    { M4 q = m4trans(0, -0.004f, 0) * m4scale3(1.05f, 1.006f, 1.05f); glPushMatrix(); glMultMatrixf(q.m); glDepthMask(GL_FALSE); glDisable(GL_TEXTURE_2D); B.ink.draw(); glDepthMask(GL_TRUE); glPopMatrix(); }
    glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.5f); B.m.bind(); for (auto &p : B.p) { bool hide = false; const GLuint tx = neato.subTex(p.sub, hide); if (hide) continue; if (tx) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tx); } else glDisable(GL_TEXTURE_2D); B.m.drawRange(p.first, p.count); } Mesh::unbind(); glDisable(GL_TEXTURE_2D); glDisable(GL_ALPHA_TEST);
    if (neato.headBone >= 0) { glPushMatrix(); glMultMatrixf(B.head.m); biz::drawAccessories(who, headLo, headLo, headHi); glPopMatrix(); }
    for (int i = 0; i < 4; i++) neato.cell[i] = cellWas[i]; dressed.off(); selectModel(econ::who); glDisable(GL_TEXTURE_2D); glViewport(0, 0, SCREEN_W, SCREEN_H);
}
static V3 s_xrayEye = {0, 0, 0};
static float boardScale = 1, boardIn = 0; static V3 boardOff = {0, 0, 0};
static float ramp(float t, float a, float b) { return smooth((t - a) / (b - a)); }
// What she's looking at. Mostly where she's going; now and then somebody walking by; a copper on her tail gets a look over the shoulder; whoever's standing there with something to say gets her full attention
static inline float dist2(float ax, float az, float bx, float bz) { return (ax - bx) * (ax - bx) + (az - bz) * (az - bz); }
void gaze(Player &p, Gaze &g, bool you, float dt) {
    if ((g.t -= dt) <= 0) {   // somebody new
        const bool was = g.on; g.on = false; g.t = 0.7f + (rand() & 255) / 255.f * 1.6f; float best = 1e9f, cx, cz;
        if (you && police::stars() > 0 && p.speed > 6 && peds::nearestCop(p.x, p.z, 26, cx, cz)) { g.on = !was; g.x = cx; g.z = cz; g.up = 0; g.t = g.on ? 0.42f : 1.6f; best = 0; }
        else if (!was || (rand() & 3) == 0) for (auto &q : peds::list) {
            if (q.state == PED_DOWN || q.state == PED_DEAD) continue; const float dx = q.x - p.x, dz = q.z - p.z, d2 = dx * dx + dz * dz; if (d2 > 95 || d2 < 1) continue;
            const float off = fabsf(wrapAngle(atan2f(dx, dz) - p.h)); if (off > 1.5f) continue; const float sc = d2 * (0.6f + off) + (rand() & 31); if (sc < best) { best = sc; g.on = true; g.x = q.x; g.z = q.z; g.up = 0.12f; }
        }
        if (!you && p.speed < 1 && dist2(p.x, p.z, P.x, P.z) < 110 && (rand() & 1)) { g.on = true; g.x = P.x; g.z = P.z; g.up = 0; }
    }
    float want = 0; if (g.on && !p.hold) { const float off = wrapAngle(atan2f(g.x - p.x, g.z - p.z) - p.h); p.look = clampf(off, -1.25f, 1.25f); p.nod = -g.up; want = p.speed > 6 ? (you && police::stars() > 0 ? 1.f : 0.f) : 0.85f; if (fabsf(off) > 2.4f) want = 0; }
    p.lookW = approach(p.lookW, want, 5 * dt);
}
static Gaze myGaze;
// ---- on two wheels: whoever's driving, and whoever's holding on behind
static float rideK[NMODELS] = {0, 0, 0};
static const Car *bikeUnder() { return P.car >= 0 && P.car < (int)cars.size() && (isBike(cars[P.car].type) || isBoat(cars[P.car].type)) ? &cars[P.car] : 0; }   // or a boat: anything you can see her on
static const Car *herBike(int i) { if (i == econ::who || !crew::partner(i)) return 0; const uint32_t id = crew::ridingIn(i); const Car *c = id ? carById(id) : 0; return c && (isBike(c->type) || isBoat(c->type)) ? c : 0; }   // one of the others
static int seatOf(int i) { int n = 1; const uint32_t id = crew::ridingIn(i); for (int k = 0; k < i; k++) n += k != econ::who && crew::partner(k) && crew::ridingIn(k) == id; return n; }
static float riderSize(int who) { return PLAYER_SCALE * 1.15f * MODEL_SCALE[curModel] * lerpf(1, saddle::SMALL, rideK[who]); }
static void poseRider(int who, const Player &p, const Car &c, int behind) {   // once a frame, before she's drawn
    selectModel(who); rideK[who] = approach(rideK[who], 1, 4 * animDt); const float s = riderSize(who); saddle::Want w = saddle::seat(c, behind, clock_); AnimIn an; an.x = c.x; an.z = c.z; an.h = c.h; an.speed = fabsf(carSpeed(c)); an.idleT = p.idleT; an.unit = s; an.cool = weapons::inv.cool;
    const bool me = who == econ::who; if (me) { an.aiming = carAim && weapons::armed(weapons::inv.cur); an.weapon = weapons::inv.cur; const float a = wrapAngle((rideLock ? atan2f(rideX - c.x, rideZ - c.z) : carAimH) - c.h); if (an.aiming) rideAim = {sinf(a), 0, cosf(a)}; rideGun = animr[curModel].aimW > 0.02f; saddle::aim(w, rideAim, animr[curModel].aimW); }
    static BonePose q; saddle::pose(neato, q, w, carScale(c.type) / s); an.ride = &q; { const float dx = p.stepX, dz = p.stepZ, k = cosf(c.h), n = sinf(c.h); an.step = {(dx * k - dz * n) / s, p.stepY / s, (dx * n + dz * k) / s}; } animr[curModel].update(neato, an, animDt);
}
static void drawRider(int who, const Car &c) {
    if (!cull::sphere(c.x, c.y + 1.5f, c.z, isBoat(c.type) ? 5.f : 3.f)) return; selectModel(who); Outfit dressed(who); const M4 m = saddle::frame(c) * m4scale(riderSize(who)); neato.stood = m; neato.stoodAt = {c.x, 0, c.z}; neato.stoodN = shownN;
    glPushMatrix(); glMultMatrixf(m.m); { const M4 o = m4trans(0, -0.01f, 0) * m4scale3(1.09f, 1.015f, 1.09f); glPushMatrix(); glMultMatrixf(o.m); glDepthMask(GL_FALSE); neato.render(false, rgb(14, 8, 24), 255); glDepthMask(GL_TRUE); glPopMatrix(); }
    glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.5f); neato.render(); glDisable(GL_ALPHA_TEST);
    if (neato.headBone >= 0) { M4 hm = neato.boneMatrix(neato.headBone); glPushMatrix(); glMultMatrixf(hm.m); if (rob::maskT > 0.4f) rob::drawMask(who, headLo, headHi, neato.fit, rob::maskT); else biz::drawAccessories(who, headLo, headLo, headHi); glPopMatrix(); drawFurs(who); }
    const Animator &A = animr[curModel]; if (who == econ::who && A.gunShow > 0) drawGun(A, weapons::inv.cur); drawDuffels(who); glPopMatrix();
}
static void animatePlayer() {   // once a frame, before she's drawn
    if (const Car *b = bikeUnder()) { poseRider(econ::who, P, *b, P.passenger); return; } rideK[econ::who] = 0;
    if (P.car >= 0) return;
    selectModel(econ::who);
    gaze(P, myGaze, true, animDt); AnimIn an; an.x = P.x; an.z = P.z; an.h = P.h; an.speed = P.speed; an.idleT = P.idleT; an.unit = PLAYER_SCALE * 1.15f * MODEL_SCALE[curModel];
    poseOf(an, P); an.weapon = weapons::inv.cur; an.aiming = P.aimT > 0 && weapons::armed(weapons::inv.cur) && P.downT <= 0 && !board.kind && !P.hold; { const int w = weapons::inv.cur; an.blade = weapons::kind(w) != weapons::K_BLADE || board.kind || P.downT > 0 ? 0 : w == weapons::W_SAW ? 3 : w == weapons::W_BAT || w == weapons::W_BREAD || w == weapons::W_GOLF ? 2 : 1; an.guard = an.blade && arms::ready(); an.working = arms::sawing(); } an.cool = weapons::inv.cool;
    an.dead = gameState == ST_WASTED; an.down = P.downT > 0; an.downLeft = P.downT; an.stagger = P.stagger;
    an.busted = gameState == ST_BUSTED || P.bustT > 0.2f;
    an.crouch = P.crouch || P.dip; { float ct = 0, k; an.reW = P.car < 0 ? weapons::reloading(ct, k) : 0; an.reT = ct; } an.rollN = P.rollN; an.punchN = P.punchN; an.punchKind = std::min(P.punchKind, 2); an.hitN = P.hitN; an.hitDir = P.hitDir;
    if (emote >= 0) { an.extra = emA[emote]; an.extraT = emoteT; } if (P.pose >= 0 && !act::riding()) P.pose = -1; if (P.pose >= 0) { an.extra = P.pose; an.extraT = P.poseT; an.easy = true; }
    { const float dx = P.stepX, dz = P.stepZ, k = cosf(P.h), n = sinf(P.h); an.step = {(dx * k - dz * n) / an.unit, P.stepY / an.unit, (dx * n + dz * k) / an.unit}; }
    { float ct; const char *cl = sneak::clip(ct); if (!cl) cl = rob::clip(ct); if (!cl && wires::on()) { cl = "Jim"; ct = wires::busyFor(); } if (cl) { an.extra = neato.find(cl); an.extraT = ct; } if (smashT > 0) { an.extra = clip::id[clip::SMASH]; an.extraT = smashT; } }
    boardScale = 1; boardIn = 0; boardOff = {0, 0, 0};
    if (board.kind && (board.t > 0 || board.kind == BD_OUT) && !(carById(board.car) && isBike(carById(board.car)->type))) {   // people are drawn larger than cars: she shrinks to fit as she ducks in
        using namespace clip; bool R = board.side < 0; float t = board.t;
        an.extra = id[board.kind == BD_JACK ? (R ? CARJACKR : CARJACK) : board.kind == BD_OUT ? (R ? CAROUTR : CAROUT) : (R ? CARINR : CARIN)]; an.extraT = t;
        float in = board.kind == BD_IN ? ramp(t, 0.27f, 0.60f) : board.kind == BD_JACK ? ramp(t, 0.92f, 1.28f) : 1 - ramp(t, 0.08f, 0.42f);
        boardScale = 1 - 0.6f * in; boardIn = in;
        if (Car *c = carById(board.car)) { const float o = -board.side * 0.50f * in, f = 0.42f * in; boardOff = {cosf(c->h) * o + sinf(c->h) * f, 0, -sinf(c->h) * o + cosf(c->h) * f}; }
    }
    animr[curModel].update(neato, an, animDt);
}
static void drawPlayer(bool xray) {
    if (story::asCat()) return;
    if (const Car *b = bikeUnder()) { if (!xray) drawRider(econ::who, *b); return; }
    if (P.car >= 0 || (xray && board.kind && (board.t > 0.1f || board.kind == BD_OUT))) return;   // no see-through silhouette while she's half inside a car
    selectModel(econ::who);
    Outfit dressed(econ::who);
    V3 xs = {0, 0, 0};
    if (xray) {   // nudged toward the camera so the ground under her shoes doesn't count as cover
        V3 d = s_xrayEye - V3{P.x, P.y + 1.f, P.z}; float l = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        if (l > 1) xs = d * (0.35f / l);
    }
    M4 m = m4trans(P.x + xs.x + boardOff.x, P.y + xs.y, P.z + xs.z + boardOff.z) * m4roty(P.h) * m4scale(PLAYER_SCALE * 1.15f * MODEL_SCALE[curModel] * boardScale);   // the hero reads a touch bigger than the crowd
    if (!xray) { neato.stood = m; neato.stoodAt = {P.x + boardOff.x, 0, P.z + boardOff.z}; neato.stoodN = shownN; }
    glPushMatrix(); glMultMatrixf(m.m);
    const Animator &A = animr[curModel];
    if (!xray) {
        {   // ink outline (CTW): a dark, slightly fattened copy behind the character
            M4 o = m4trans(0, -0.01f, 0) * m4scale3(1.09f, 1.015f, 1.09f);
            glPushMatrix(); glMultMatrixf(o.m); glDepthMask(GL_FALSE);
            neato.render(false, rgb(14, 8, 24), 255);
            glDepthMask(GL_TRUE); glPopMatrix();
        }
        glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.5f);
        neato.render();
        glDisable(GL_ALPHA_TEST);
        if (neato.headBone >= 0) {   // hat, glasses and mask ride on the head bone, whichever way it tips
            M4 hm = neato.boneMatrix(neato.headBone); glPushMatrix(); glMultMatrixf(hm.m);
            if (rob::maskT > 0) rob::drawMask(econ::who, headLo, headHi, neato.fit, rob::maskT); if (rob::maskT < 0.4f) biz::drawAccessories(econ::who, headLo, headLo, headHi);
            glPopMatrix(); drawFurs(econ::who);
        }
        if (A.gunShow > 0) drawGun(A, weapons::inv.cur == weapons::W_FISTS ? A.gun : weapons::inv.cur);
        if (P.downT <= 0 && gameState == ST_PLAY) drawDuffels(econ::who);
    } else {
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthFunc(GL_GREATER); glDepthMask(GL_FALSE);
        if (curModel > 0) { glEnable(GL_CULL_FACE); glCullFace(GL_BACK); }   // her closed, layered mesh would otherwise x-ray its own back faces
        neato.render(false, rgb(170, 120, 255), 120);
        if (curModel > 0) glDisable(GL_CULL_FACE);
        glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    }
    glPopMatrix();
}
static void blob(float x, float z, float r, uint8_t a) {
    float y = world::height(x, z) + 0.17f, gx = clampf(world::height(x + r, z) + 0.17f - y, -0.8f, 0.8f), gz = clampf(world::height(x, z + r) + 0.17f - y, -0.8f, 0.8f); static Vtx v[48]; int n = 0;   // on a hill it lies along the hill
    for (int i = 0; i < 16; i++) {
        float a0 = i * PI / 8, a1 = (i + 1) * PI / 8;
        v[n++] = {x, y, z, 0, 0, 10, 8, 30, a}; v[n++] = {x + cosf(a0) * r, y + cosf(a0) * gx + sinf(a0) * gz, z + sinf(a0) * r, 0, 0, 10, 8, 30, a};
        v[n++] = {x + cosf(a1) * r, y + cosf(a1) * gx + sinf(a1) * gz, z + sinf(a1) * r, 0, 0, 10, 8, 30, a};
        if (n >= 48) break;
    }
    drawArrays(v, n);
}
// light glows: brake lights day and night, head/tail lamps after dark
static void drawCarLights(float night) {
    static VtxVec v; v.clear();
    auto glow = [&](float x, float y, float z, float r, RGB c, uint8_t a) {
        Vtx q[6] = {{x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z-r,1,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},
                    {x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},{x-r,y,z+r,0,1,c.r,c.g,c.b,a}};
        v.insert(v.end(), q, q + 6);
    };
    night = std::max(night, weather::gloom());   // wipers and lamps on in the murk
    float wet = weather::wetness(), tx = -sinf(camYaw), tz = -cosf(camYaw);   // wet roads mirror the lamps toward the camera
    auto streak = [&](float x, float z, float r, RGB c, uint8_t a) {
        if (wet < 0.05f) return;
        float L = 3.2f, y = world::height(x, z) + 0.3f, ex = x + tx * L, ez = z + tz * L, rx = -tz * r, rz = tx * r;
        a = (uint8_t)(a * clampf(wet, 0, 1) * 0.7f);
        Vtx q[6] = {{x-rx,y,z-rz,0,0,c.r,c.g,c.b,a},{x+rx,y,z+rz,1,0,c.r,c.g,c.b,a},{ex+rx,y,ez+rz,1,1,c.r,c.g,c.b,a},
                    {x-rx,y,z-rz,0,0,c.r,c.g,c.b,a},{ex+rx,y,ez+rz,1,1,c.r,c.g,c.b,a},{ex-rx,y,ez-rz,0,1,c.r,c.g,c.b,a}};
        v.insert(v.end(), q, q + 6);
    };
    for (auto &c : cars) {
        if (c.wrecked) continue;
        float dx = c.x - P.x, dz = c.z - P.z; if (dx * dx + dz * dz > 160 * 160) continue;
        if (P.hide && P.car >= 0 && &c == &cars[P.car]) continue;
        if (isPedal(c.type) || isBoat(c.type) || c.tipped) continue; const bool one = isBike(c.type);
        bool lit = night > 0.08f + 0.3f * ((c.id * 37u) & 31) / 31.f && (c.lights || c.driven || c.hasDriver), flash = c.blink && fmodf(c.blinkT, 0.74f) < 0.4f;
        if (!c.braking && !lit && !flash) continue;
        const CarType &t = CAR_TYPES[c.type];
        float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h), L = t.len / 2 + 0.1f, Wd = one ? 0.f : t.wid / 2 - 0.35f, y = c.y + (one ? 1.15f : 0.75f);
        if (flash) for (int s = -1; s <= 1; s += 2) if (c.blink == 2 || c.blink == s) for (int e = -1; e <= 1; e += 2) { float q = (one ? 0.42f : Wd + 0.28f) * s, bx = c.x + fx * (L - 0.12f) * e + rx * q, bz = c.z + fz * (L - 0.12f) * e + rz * q; glow(bx, y + 0.12f, bz, one ? 0.55f : 0.95f, rgb(255, 150, 20), 255); glow(bx, y + 0.13f, bz, one ? 0.26f : 0.42f, rgb(255, 220, 120), 255); streak(bx, bz, 0.4f, rgb(255, 140, 20), (uint8_t)(120 + night * 120)); }
        for (int s = one ? 1 : -1; s <= 1; s += 2) {
            float ox = rx * Wd * s, oz = rz * Wd * s;
            if (c.braking) { glow(c.x - fx * L + ox, y, c.z - fz * L + oz, 0.9f, rgb(255, 40, 30), 230); streak(c.x - fx * L + ox, c.z - fz * L + oz, 0.35f, rgb(255, 40, 30), 230); }
            else if (lit) { glow(c.x - fx * L + ox, y, c.z - fz * L + oz, 0.6f, rgb(255, 30, 20), (uint8_t)(night * 170)); streak(c.x - fx * L + ox, c.z - fz * L + oz, 0.3f, rgb(255, 30, 20), (uint8_t)(night * 170)); }
            if (lit) { glow(c.x + fx * L + ox, y, c.z + fz * L + oz, 0.8f, rgb(255, 245, 210), (uint8_t)(night * 220)); streak(c.x + fx * (L + 0.4f) + ox, c.z + fz * (L + 0.4f) + oz, 0.4f, rgb(255, 245, 210), (uint8_t)(night * 220)); }
        }
    }
    if (v.empty()) return;
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    drawArrays(v.data(), (int)v.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
static void castLights(float night) {   // headlamps, and a soft pool under you so you never lose yourself in the dark. World draws them with the street lamps
    if (P.car < 0) world::lightPool(P.x, P.y, P.z, 7.5f, rgb(255, 236, 226), clampf(night * 1.3f - 0.2f, 0, 1) * 0.32f);
    night = std::max(night, weather::gloom() * 0.6f); if (night < 0.05f) return;
    static std::vector<V3> p; static std::vector<RGB> k; p.clear(); k.clear();
    for (auto &c : cars) {
        if (!c.lights || c.wrecked || isPedal(c.type) || night < 0.08f + 0.3f * ((c.id * 37u) & 31) / 31.f) continue;   // some drivers remember sooner than others
        float dx = c.x - P.x, dz = c.z - P.z; if (dx * dx + dz * dz > 130 * 130 || !cull::sphere(c.x + sinf(c.h) * 10, c.y, c.z + cosf(c.h) * 10, 14)) continue;
        const CarType &t = CAR_TYPES[c.type]; const float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h), L = t.len / 2 - 0.1f, ox = c.x + fx * L, oz = c.z + fz * L;
        static const float NX[7] = {-1.25f, -0.85f, -0.4f, 0, 0.4f, 0.85f, 1.25f}, FX[7] = {-7.6f, -5.2f, -2.5f, 0, 2.5f, 5.2f, 7.6f}, K[7] = {0, 0.62f, 1, 0.80f, 1, 0.62f, 0}, D[5] = {0, 3, 8, 14, 22}, F[5] = {0.55f, 1, 0.8f, 0.36f, 0};   // two beams, brightest a few metres out, gone at the edges and the far end
        V3 q[5][7]; RGB w[5][7]; for (int j = 0; j < 5; j++) { const float d0 = D[j], s0 = lerpf(NX[0], FX[0], d0 / 22), mx = ox + fx * d0, mz = oz + fz * d0, y0 = world::height(mx + rx * s0, mz + rz * s0), y1 = world::height(mx, mz), y2 = world::height(mx - rx * s0, mz - rz * s0); for (int i = 0; i < 7; i++) { const float d = D[j], s = lerpf(NX[i], FX[i], d / 22), x = ox + fx * d + rx * s, z = oz + fz * d + rz * s, v = night * K[i] * F[j]; q[j][i] = {x, (i < 3 ? lerpf(y0, y1, i / 3.f) : lerpf(y1, y2, (i - 3) / 3.f)) + 0.28f, z}; w[j][i] = rgb((int)(196 * v), (int)(178 * v), (int)(104 * v)); } }
        for (int j = 0; j < 4; j++) for (int i = 0; i < 6; i++) { const int J[6] = {j, j, j + 1, j, j + 1, j + 1}, I[6] = {i, i + 1, i + 1, i, i + 1, i}; for (int e = 0; e < 6; e++) { p.push_back(q[J[e]][I[e]]); k.push_back(w[J[e]][I[e]]); } }
    }
    world::lightFan(p.data(), k.data(), (int)p.size());
}
// GTA 6 minimap: a rounded rectangle bottom-left, pink GPS line + distance, the search perimeter in red.
// CTW touches: ink rim that flashes red/blue while the cops have eyes on you, chunky blips with letters.
static float hudDt;
static const float MM_X = 18, MM_W = 214, MM_H = 150, MM_RAD = 24;
static void rrPoly(float cx, float cy, float hw, float hh, float r, std::vector<float> &out) {   // rounded-rect outline, clockwise
    out.clear();
    const float cxs[4] = {hw - r, -(hw - r), -(hw - r), hw - r}, cys[4] = {hh - r, hh - r, -(hh - r), -(hh - r)};
    for (int c = 0; c < 4; c++) for (int i = 0; i <= 5; i++) {
        float a = (c * 90 + i * 18) * PI / 180;
        out.push_back(cx + cxs[c] + cosf(a) * r); out.push_back(cy + cys[c] + sinf(a) * r);
    }
}
static void fillPoly(VtxVec &B, float cx, float cy, const std::vector<float> &pts, RGB c, uint8_t a) {
    int n = (int)pts.size() / 2;
    for (int i = 0; i < n; i++) { int j = (i + 1) % n;
        B.push_back({cx, cy, 0, 0, 0, c.r, c.g, c.b, a}); B.push_back({pts[i * 2], pts[i * 2 + 1], 0, 0, 0, c.r, c.g, c.b, a}); B.push_back({pts[j * 2], pts[j * 2 + 1], 0, 0, 0, c.r, c.g, c.b, a}); }
}
// ---- the way to the pin, worked out once a frame for everybody who draws it: the map, the tab over the map, and the arrows on the ground
static struct Way { std::vector<V3> p; bool on = false, foot = false, turning = false; float turnD = 0, left = 0; V2 turn = {0, 0}; char road[64] = ""; } way;
static void wayTick() {
    way.on = ui::waypoint && !home::active(); if (!way.on) { way.p.clear(); return; } way.foot = P.car < 0 && !P.passenger;
    if (way.foot) gps::walk(P.x, P.z, ui::wpX, ui::wpZ, way.p); else if (P.car >= 0 && isBoat(cars[P.car].type)) gps::sail(P.x, P.z, ui::wpX, ui::wpZ, way.p); else gps::line(P.x, P.z, ui::wpX, ui::wpZ, way.p);
    way.left = 0; for (size_t i = 1; i < way.p.size(); i++) way.left += sqrtf((way.p[i].x - way.p[i - 1].x) * (way.p[i].x - way.p[i - 1].x) + (way.p[i].z - way.p[i - 1].z) * (way.p[i].z - way.p[i - 1].z));
    V2 at; way.turning = gps::corner(way.p, way.turnD, way.turn, at); way.road[0] = 0; if (!way.turning) return;
    static const float O[5] = {0, 9, -9, 14, -14}; for (float o : O) { const bool ew = fabsf(way.turn.x) > fabsf(way.turn.z); const char *n = city::roadName(at.x + (ew ? 0 : o), at.z + (ew ? o : 0)); if (*n) { snprintf(way.road, sizeof way.road, "%s", n); break; } }   // from the pavement, it's the road you're walking along
}
static V3 wayAt(float s, V2 &dir) {   // so far along it, and which way it's going there
    size_t i = 1; const auto &p = way.p; for (; i < p.size(); i++) { const float dx = p[i].x - p[i - 1].x, dz = p[i].z - p[i - 1].z, l = sqrtf(dx * dx + dz * dz); if (l < 0.05f && i + 1 < p.size()) continue; dir = {dx / std::max(l, 0.05f), dz / std::max(l, 0.05f)}; if (s <= l || i + 1 == p.size()) return {p[i - 1].x + dir.x * std::min(s, l), 0, p[i - 1].z + dir.z * std::min(s, l)}; s -= l; } return p.back();
}
bool wayArrows = false; static VtxVec wayGlow;
static void drawWayGlow() { if (wayGlow.empty()) return; glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE); drawArrays(wayGlow.data(), (int)wayGlow.size()); glDepthMask(GL_TRUE); glDisable(GL_BLEND); }   // after dark they light up: the grade would have them brown
static void drawWay(float night) {   // chevrons on the ground, flowing the way you ought to go. On foot they lead off from your feet; at the wheel, only round the next corner
    wayGlow.clear(); if (!wayArrows || !way.on || way.p.size() < 2 || gameState != ST_PLAY) return; static VtxVec v; v.clear(); const float gap = way.foot ? 3.0f : 6.0f, wide = way.foot ? 0.74f : 1.6f, len = way.foot ? 0.66f : 1.5f;
    float s0 = way.foot ? 2.4f : way.turning ? std::max(8.f, way.turnD - 20) : 1e9f, s1 = way.foot ? 23.f : way.turnD + 26; if (!way.foot && way.turnD > 75) return; s1 = std::min(s1, way.left - 2);
    for (float s = s0 + fmodf(clock_ * (way.foot ? 2.6f : 9.f), gap); s < s1; s += gap) {
        V2 d; const V3 c = wayAt(s, d); if (!cull::sphere(c.x, world::height(c.x, c.z), c.z, 3)) continue; const float k = std::min(clampf((s - s0) / gap, 0, 1), clampf((s1 - s) / (way.foot ? 8.f : gap), 0, 1)); if (k <= 0.02f) continue;
        for (int pass = 0; pass < 2; pass++) {   // two strokes meeting in a point: ink, then paint
            const float e = pass ? 0 : way.foot ? 0.09f : 0.2f, w = wide + e, l = len, t = (way.foot ? 0.42f : 0.85f); const RGB q = pass ? rgb(255, 122, 34) : hud::INK; const uint8_t a = (uint8_t)((pass ? 245 : 200) * k);
            auto at = [&](float f, float r) { Vtx o = {}; o.x = c.x + d.x * f + d.z * r; o.z = c.z + d.z * f - d.x * r; o.y = world::height(o.x, o.z) + (pass ? 0.26f : 0.24f); o.r = q.r; o.g = q.g; o.b = q.b; o.a = a; return o; };
            for (float m : {-1.f, 1.f}) { const Vtx A = at(l / 2 + e * 1.5f, 0), B = at(-l / 2 - e * 0.4f, m * w), C = at(-l / 2 - t - e * 0.9f, m * w), D = at(l / 2 - t - e * 0.7f, 0); const Vtx T[6] = {A, B, C, A, C, D}; v.insert(v.end(), T, T + 6); if (pass && night > 0.12f) for (Vtx g : T) { g.a = (uint8_t)(190 * k * clampf(night * 1.2f, 0, 1)); wayGlow.push_back(g); } }
        }
    }
    if (!v.empty()) drawArrays(v.data(), (int)v.size());
}
static void followArrows(Input &in, float dt) {
    static float t = 0, stuck = 0, sx = 0, sz = 0; static int worst = 0; static float len = 0, go = 0; if (P.car >= 0) return;
    if (!way.on || way.p.size() < 2) { if (t > 0) { printf("FOOTWAY there %.1f s, %.0f m by the arrows, stood still %.1f s\n", t, len, go); t = 0; } return; }
    if (t == 0) { len = way.left; stuck = go = 0; worst = 0; sx = P.x; sz = P.z; } t += dt; V2 d; const V3 c = wayAt(3.2f, d); const float dx = c.x - P.x, dz = c.z - P.z, l = std::max(0.1f, sqrtf(dx * dx + dz * dz));
    in.lx = (-dx * cosf(camYaw) + dz * sinf(camYaw)) / l; in.ly = -(dx * sinf(camYaw) + dz * cosf(camYaw)) / l; if (footWay > 1) in.held |= B_CROSS;
    stuck += dt; if (stuck > 1) { if (hypotf(P.x - sx, P.z - sz) < 1.2f) { go += stuck; if (worst++ < 6) printf("FOOTWAY held up at %.1f %.1f, %.0f m to go\n", P.x, P.z, way.left); } sx = P.x; sz = P.z; stuck = 0; }
}
static void drawRadar() {
    const float hw = MM_W / 2, hh = MM_H / 2, cx = MM_X + hw, cy = SCREEN_H - 18 - hh, R = hh;
    const bool afoot = P.car < 0 && !P.passenger; static float range = 200; { float want = afoot ? police::stars() > 0 ? 122.f : ui::waypoint ? 92.f : 110.f : 280 + fabsf(carSpeed(cars[std::max(0, P.car)])) * 4;   // on foot it's close enough in to match up with what you can see
      if (afoot && ui::waypoint) { const float d = sqrtf((ui::wpX - P.x) * (ui::wpX - P.x) + (ui::wpZ - P.z) * (ui::wpZ - P.z)); if (d > 74 && d < 100) want = std::max(want, std::min(122.f, d * 1.24f)); }   // nearly there: back a bit, so the pin's on it
      if (P.passenger && P.car < 0) want = 280; range += (want - range) * clampf(hudDt * 4, 0, 1); }
    bool seen = police::stars() > 0 && police::copSees(P.x, P.z, 70);
    RGB rim = seen ? (fmodf(clock_, 0.5f) < 0.25f ? rgb(230, 40, 40) : rgb(40, 80, 240)) : rgb(32, 26, 23);
    static VtxVec B; B.clear();
    static std::vector<float> poly;
    rrPoly(cx + 5, cy + 6, hw + 6, hh + 6, MM_RAD + 6, poly); fillPoly(B, cx + 5, cy + 6, poly, rgb(0, 0, 0), 110);   // drop shadow
    rrPoly(cx, cy, hw + 7, hh + 7, MM_RAD + 7, poly); fillPoly(B, cx, cy, poly, hud::INK, 240);
    rrPoly(cx, cy, hw + 4.5f, hh + 4.5f, MM_RAD + 4.5f, poly); fillPoly(B, cx, cy, poly, rim, 255);
    rrPoly(cx, cy, hw + 1.5f, hh + 1.5f, MM_RAD + 1.5f, poly); fillPoly(B, cx, cy, poly, hud::INK, 255);
    drawArrays(B.data(), (int)B.size()); B.clear();
    glEnable(GL_TEXTURE_2D);
    float fx = sinf(camYaw), fz = cosf(camYaw), rx = -cosf(camYaw), rz = sinf(camYaw);
    rrPoly(cx, cy, hw, hh, MM_RAD, poly); static float nearK = 0; float mx0 = 0, mz0 = 0; const GLuint nearT = world::streetMap(P.x, P.z, range * sqrtf(1 + (hw / hh) * (hw / hh)), afoot || fabsf(P.speed) < 3, mx0, mz0); nearK = nearT ? clampf(nearK + hudDt * 4, 0, 1) : 0;
    glBindTexture(GL_TEXTURE_2D, world::minimap()); for (int pass = nearK >= 1 ? 1 : 0; pass < (nearK > 0 ? 2 : 1); pass++) {   // the big one, and the one with the buildings on it over the top once that's ready
        if (pass) { glBindTexture(GL_TEXTURE_2D, nearT); } const uint8_t na = pass ? (uint8_t)(255 * nearK) : 255; auto uvAt = [&](float sx, float sy, Vtx &v) { const float wx = P.x + (rx * sx - fx * sy) * range / R, wz = P.z + (rz * sx - fz * sy) * range / R; v.u = pass ? (wx - mx0) / 512 : wx / world::SIZE; v.v = pass ? (wz - mz0) / 512 : wz / world::SIZE; v.a = na; };
        static VtxVec v; v.clear(); int n = (int)poly.size() / 2;
        for (int i = 0; i < n; i++) { int j = (i + 1) % n;
            Vtx c0 = {cx, cy, 0, 0, 0, 255, 255, 255, 255}; uvAt(0, 0, c0);
            Vtx c1 = {poly[i * 2], poly[i * 2 + 1], 0, 0, 0, 255, 255, 255, 255}; uvAt(poly[i * 2] - cx, poly[i * 2 + 1] - cy, c1);
            Vtx c2 = {poly[j * 2], poly[j * 2 + 1], 0, 0, 0, 255, 255, 255, 255}; uvAt(poly[j * 2] - cx, poly[j * 2 + 1] - cy, c2);
            v.push_back(c0); v.push_back(c1); v.push_back(c2); }
        drawArrays(v.data(), (int)v.size());
    }
    glDisable(GL_TEXTURE_2D);
    // world -> minimap offset, and the scale that pulls an outside point back onto the map's edge (inset by m)
    auto toMap = [&](float wx, float wz, float &bx, float &by) { float dx = wx - P.x, dz = wz - P.z; bx = (dx * rx + dz * rz) * R / range; by = -(dx * fx + dz * fz) * R / range; };
    auto edgeK = [&](float bx, float by, float m) { float k = 1; if (fabsf(bx) > hw - m) k = std::min(k, (hw - m) / fabsf(bx)); if (fabsf(by) > hh - m) k = std::min(k, (hh - m) / fabsf(by)); return k; };
    auto zoneDisc = [&](float zx, float zz, float zr, RGB c, uint8_t a) {   // a world circle, squashed to stay inside the map
        float ccx, ccy; toMap(zx, zz, ccx, ccy); float k0 = edgeK(ccx, ccy, 3); ccx = cx + ccx * k0; ccy = cy + ccy * k0;
        for (int i = 0; i < 32; i++) {
            float a0 = i * PI / 16, a1 = (i + 1) * PI / 16, x0, y0, x1, y1;
            toMap(zx + cosf(a0) * zr, zz + sinf(a0) * zr, x0, y0); float k = edgeK(x0, y0, 3); x0 = cx + x0 * k; y0 = cy + y0 * k;
            toMap(zx + cosf(a1) * zr, zz + sinf(a1) * zr, x1, y1); k = edgeK(x1, y1, 3); x1 = cx + x1 * k; y1 = cy + y1 * k;
            B.push_back({ccx, ccy, 0, 0, 0, c.r, c.g, c.b, a}); B.push_back({x0, y0, 0, 0, 0, c.r, c.g, c.b, a}); B.push_back({x1, y1, 0, 0, 0, c.r, c.g, c.b, a});
        }
    };
    { float zx, zz, zr, zl; if (police::heatZone(zx, zz, zr, zl)) zoneDisc(zx, zz, zr, rgb(230, 40, 40), (uint8_t)(70 + 30 * sinf(clock_ * 3))); }
    { float zx, zz, zr; if (police::searchArea(zx, zz, zr)) zoneDisc(zx, zz, zr, rgb(255, 60, 40), (uint8_t)(80 + 40 * sinf(clock_ * 5))); }
    if (ui::waypoint) {   // the pink GPS line, along the streets
        const std::vector<V3> &path = way.p; float gone = 0; const float flow = fmodf(clock_ * 26, 26);
        for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i + 1 < path.size(); i++) {
            float x0, y0, x1, y1; toMap(path[i].x, path[i].z, x0, y0); toMap(path[i + 1].x, path[i + 1].z, x1, y1);
            float dx = x1 - x0, dy = y1 - y0, t0 = 0, t1 = 1, lx = hw - 4, ly = hh - 4; bool ok = true;   // clip to the map
            auto clip = [&](float p, float q) { if (fabsf(p) < 1e-5f) { if (q < 0) ok = false; return; } float r = q / p; if (p < 0) t0 = std::max(t0, r); else t1 = std::min(t1, r); };
            clip(-dx, x0 + lx); clip(dx, lx - x0); clip(-dy, y0 + ly); clip(dy, ly - y0); if (!ok || t0 >= t1) continue;
            float ax = x0 + dx * t0, ay = y0 + dy * t0, bx = x0 + dx * t1, by = y0 + dy * t1, l = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)); if (l < 0.5f) continue;
            float w = pass ? 3.4f : 5.4f, nx = -(by - ay) / l * w, ny = (bx - ax) / l * w; RGB c = pass ? hud::ORANGE : hud::INK;
            hud::bQuad(B, cx + ax + nx, cy + ay + ny, cx + bx + nx, cy + by + ny, cx + bx - nx, cy + by - ny, cx + ax - nx, cy + ay - ny, c, 255);
            hud::bCircle(B, cx + bx, cy + by, w, c, 255, 10); if (!pass) continue;
            const float ux = (bx - ax) / l, uy = (by - ay) / l; for (float s = fmodf(flow - gone + 26 * 99, 26); s < l; s += 26) { const float qx = cx + ax + ux * s, qy = cy + ay + uy * s; for (float m : {-1.f, 1.f}) hud::bQuad(B, qx + ux * 2.6f, qy + uy * 2.6f, qx - ux * 1.4f - uy * m * 3.2f, qy - uy * 1.4f + ux * m * 3.2f, qx - ux * 3.4f - uy * m * 3.2f, qy - uy * 3.4f + ux * m * 3.2f, qx + ux * 0.6f, qy + uy * 0.6f, rgb(255, 255, 255), 255); } gone = fmodf(gone + l, 26);   // which way along it, moving
        }
    }
    if (!B.empty()) { drawArrays(B.data(), (int)B.size()); B.clear(); }
    // player: a small arrow inside a black disc (GTA 6)
    float dx = sinf(P.h), dz = cosf(P.h);
    float sx = dx * rx + dz * rz, sy = -(dx * fx + dz * fz);
    float px = -sy, py = sx;
    // blips
    struct Bl { float x, y, ux, uy, d; RGB c; const char *ch; int pri; bool edge; }; static std::vector<Bl> bl; bl.clear();   // gathered first, then drawn with what matters most on top
    auto put = [&](float wx, float wz, RGB c, const char *ch, bool clampEdge, int pri) {
        if (pri == 0 && range > 330) return; if (pri < 2 && !story::onMap(miOf(ch))) return; float bx, by; toMap(wx, wz, bx, by); float k = edgeK(bx, by, 11); if (k < 1 && !clampEdge) return; if (k < 1) k = edgeK(bx, by, 16); const float l = sqrtf(bx * bx + by * by) + 1e-3f;
        bl.push_back({floorf(cx + bx * k + 0.5f), floorf(cy + by * k + 0.5f), bx / l, by / l, l, c, ch, pri, k < 1});
    };
    auto blip = [&](float wx, float wz, RGB c, const char *ch, bool clampEdge) { put(wx, wz, c, ch, clampEdge, clampEdge ? 2 : 1); };
    if (story::open(story::U_DEAL)) for (auto &d : econ::dealers) if (d.found) blip(d.x, d.z, mk(MK_DEAL), mi(MI_PILL), false);
    for (auto &s : prop::sprays) blip(s.x, s.z, mk(MK_SPEND), mi(MI_SPRAY), false);
    blip(prop::dealershipX, prop::dealershipZ, mk(MK_SPEND), mi(MI_KEY), false);
    for (auto &h : prop::houses) put(h.x, h.z, mk(h.owned ? MK_YOURS : MK_SPEND), mi(MI_HOUSE), h.owned, h.owned ? 2 : 0);
    for (auto &v : prop::pvs) if (v.out) if (Car *c = carById(v.carId)) if (P.car < 0 || c != &cars[P.car]) blip(c->x, c->z, mk(MK_YOURS), mi(MI_CAR), false);
    { float x, z; RGB c; const char *ch; for (int i = 0; rob::blip(i, x, z, c, ch); i++) if ((story::open(story::U_ROB) || miOf(ch) == MI_FENCE) && (miOf(ch) != MI_BANK || story::open(story::U_BANK))) blip(x, z, c, ch, false); }
    { float x, z; RGB c; const char *ch; for (int i = 0; jobs::depot(i, x, z, c, ch); i++) blip(x, z, c, ch, false); }
    { float x, z; RGB c; for (int i = 0; i < econ::CREW; i++) if (crew::blip(i, x, z, c)) { float bx, by; toMap(x, z, bx, by); const float k0 = edgeK(bx, by, 11), k = k0 < 1 ? edgeK(bx, by, 16) : 1, pu = 11 + 1.5f * sinf(clock_ * 5); hud::bCircle(B, floorf(cx + bx * k + 0.5f), floorf(cy + by * k + 0.5f), pu, rgb(255, 255, 255), 255, 16); put(x, z, c, crew::initial(i), true, 4); } }
    { float xz[16]; RGB col[8]; int n = jobs::markers(xz, col, 8); for (int i = 0; i < n; i++) put(xz[i * 2], xz[i * 2 + 1], col[i], mi(MI_DROP), true, 5); }
    { radarBlip = blip; act::blips([](float x, float z, RGB c, const char *ch) { radarBlip(x, z, c, ch, false); }); }
    { float x, z; const char *ch, *a, *b; for (int i = 0; story::letter(i, x, z, ch, a, b); i++) if (x > 0) put(x, z, mk(MK_STORY), ch, true, 5); }
    { float xz[16]; RGB col[8]; int n = act::markers(xz, col, 8); for (int i = 0; i < n; i++) put(xz[i * 2], xz[i * 2 + 1], col[i], mi(MI_ALERT), true, 5); }
    { float hx, hz; if (police::heliBlip(hx, hz)) put(hx, hz, fmodf(clock_, 0.6f) < 0.3f ? rgb(255, 60, 60) : rgb(80, 120, 255), mi(MI_HELI), true, 4); }
    { float x, z; if (taxi::blip(x, z)) put(x, z, fmodf(clock_, 0.6f) < 0.42f ? mk(MK_YOURS) : mkOff(MK_YOURS), mi(MI_TAXI), true, 4); }
    if (ui::waypoint) put(ui::wpX, ui::wpZ, hud::ORANGE, mi(MI_PIN), true, 6);
    for (auto &q : peds::list) if (q.state == PED_CALL) put(q.x, q.z, fmodf(clock_, 0.4f) < 0.2f ? rgb(255, 60, 60) : rgb(255, 230, 230), mi(MI_PHONE), false, 3);   // witnesses on the phone
    std::stable_sort(bl.begin(), bl.end(), [](const Bl &a, const Bl &b) { return a.pri != b.pri ? a.pri < b.pri : a.d > b.d; });
    if (!B.empty()) drawArrays(B.data(), (int)B.size()); B.clear(); static VtxVec IV; const char *lt[4]; float lx_[4], ly_[4]; int nl = 0;   // discs and pictures share a texture: the whole lot is one draw, in order
    for (size_t i = 0; i < bl.size(); i++) {   // each on top of the last
        const Bl &q = bl[i]; const bool pin = q.pri == 6, quiet = ui::waypoint && q.edge && q.pri != 4 && !pin; const float gs = pin ? 1.24f : quiet ? 0.68f : 1;   // with somewhere to be, the pin's the big one and whatever else is off the edge keeps its voice down
        if (pin) { const float pu = fmodf(clock_, 1.1f) / 1.1f, pr = 11.8f + 9 * pu; for (int k = 0; k < 18; k++) { const float a = k * PI / 9, b = (k + 1) * PI / 9; hud::bQuad(B, q.x + cosf(a) * pr, q.y + sinf(a) * pr, q.x + cosf(b) * pr, q.y + sinf(b) * pr, q.x + cosf(b) * (pr - 2.4f), q.y + sinf(b) * (pr - 2.4f), q.x + cosf(a) * (pr - 2.4f), q.y + sinf(a) * (pr - 2.4f), hud::ORANGE, (uint8_t)(230 * (1 - pu))); } }
        if (q.edge && !quiet) { const float ux = q.ux, uy = q.uy; hud::bQuad(B, q.x + ux * 16, q.y + uy * 16, q.x + ux * 4 - uy * 9, q.y + uy * 4 + ux * 9, q.x, q.y, q.x + ux * 4 + uy * 9, q.y + uy * 4 - ux * 9, hud::INK, 255); hud::bQuad(B, q.x + ux * 12.5f, q.y + uy * 12.5f, q.x + ux * 4 - uy * 6, q.y + uy * 4 + ux * 6, q.x, q.y, q.x + ux * 4 + uy * 6, q.y + uy * 4 - ux * 6, q.c, 255); }
        const float sz = lerpf(1, 0.76f, clampf((range - 230) / 190, 0, 1)), r = (q.pri >= 4 ? 9.5f : q.pri == 0 ? 7.5f * sz : 9.5f * sz) * gs; /* pulled out at speed, they shrink with the streets */ if (!q.edge) hud::bCircle(B, q.x + 1.5f, q.y + 2, r, rgb(0, 0, 0), 110, 14); hud::bCircle(B, q.x, q.y, r, pin ? rgb(255, 255, 255) : hud::INK, 255, 16); if (pin) hud::bCircle(B, q.x, q.y, r - 1.4f, hud::INK, 255, 16); hud::bCircle(B, q.x, q.y, r - (pin ? 2.8f : 1.7f), quiet ? mix(q.c, hud::INK, 0.25f) : q.c, 255, 16);
        const int ic = miOf(q.ch); if (ic >= 0) miSolid(B, 0), IV.insert(IV.end(), B.begin(), B.end()), B.clear(), miAdd(IV, ic, q.x, q.y, floorf(r * 1.48f + 0.5f), miInk(q.c), 255); else { miSolid(B, 0); IV.insert(IV.end(), B.begin(), B.end()); B.clear(); if (q.ch && nl < 4) { lt[nl] = q.ch; lx_[nl] = q.x; ly_[nl++] = q.y; } }
    }
    miDraw(IV); for (int i = 0; i < nl; i++) text2D(lx_[i] - textWidth(lt[i], 1.35f) / 2 + 0.5f, ly_[i] - 4.8f, lt[i], 1.35f, hud::INK, 255, 0, false);
    {   // you: a big arrowhead, and a fan of light out in front of it the way you're facing
        const float a0 = atan2f(sy, sx); for (int i = 0; i < 6; i++) { const float a = a0 + (i / 6.f - 0.5f) * 1.25f, b = a0 + ((i + 1) / 6.f - 0.5f) * 1.25f; const RGB q = rgb(40, 120, 235); B.push_back({cx, cy, 0, 0, 0, q.r, q.g, q.b, 185}); B.push_back({cx + cosf(a) * 40, cy + sinf(a) * 40, 0, 0, 0, q.r, q.g, q.b, 0}); B.push_back({cx + cosf(b) * 40, cy + sinf(b) * 40, 0, 0, 0, q.r, q.g, q.b, 0}); }
        for (int pass = 0; pass < 2; pass++) { const float f = pass ? 11.5f : 16, b = pass ? 7.5f : 11, w = pass ? 8 : 12, n = pass ? 3.5f : 5.5f; const RGB q = pass ? rgb(255, 255, 255) : hud::INK; hud::bQuad(B, cx + sx * f, cy + sy * f, cx - sx * b + px * w, cy - sy * b + py * w, cx - sx * n, cy - sy * n, cx - sx * b - px * w, cy - sy * b - py * w, q, 255); }
    }
    // north: a white tab riding the frame (red N is Neato)
    float nx = -rz, ny = fz;   // world north (-z) on the map
    float nk = std::min(fabsf(nx) > 1e-3f ? (hw + 5) / fabsf(nx) : 1e9f, fabsf(ny) > 1e-3f ? (hh + 5) / fabsf(ny) : 1e9f);
    float mx = cx + nx * nk, my = cy + ny * nk;
    hud::bCircle(B, mx, my, 11, hud::INK, 255, 16);
    hud::bCircle(B, mx, my, 9, rgb(250, 246, 234), 255, 16);
    drawArrays(B.data(), (int)B.size()); B.clear();
    text2D(mx - 4, my - 5, "N", 1.6f, hud::INK, 255, 0, false);
    if (way.on) {   // over the map: which way at the next corner, how far off that is and what the road's called; and how far there is to go
        auto far_ = [](float d, char *b, int n) { hud::away(b, n, d); };
        const float x = MM_X - 7, y = cy - hh - 51, w = MM_W + 14, h = 32; hud::panel2D(x, y, w, h, 6, rgb(35, 29, 25), 240); rect2D(x + 3, y + 3, 30, h - 6, hud::ORANGE);
        V2 d = {0, 1}; if (way.turning) d = way.turn; else wayAt(3, d); const float ax = d.x * rx + d.z * rz, ay = -(d.x * fx + d.z * fz), ox = x + 18, oy = y + h / 2;   // the way it'll look on the screen, not left and right
        for (int pass = 0; pass < 2; pass++) { const float e = pass ? 0 : 1.8f, t = 2.6f + e; const RGB q = pass ? rgb(255, 255, 255) : hud::INK; auto P2 = [&](float f, float r, float &X, float &Y) { X = ox + ax * f - ay * r; Y = oy + ay * f + ax * r; }; float a, b, c, d2, e2, f2, g, h2; P2(-9 - e, -t, a, b); P2(-9 - e, t, c, d2); P2(3, t, e2, f2); P2(3, -t, g, h2); hud::bQuad(B, a, b, c, d2, e2, f2, g, h2, q, 255); P2(11 + e * 1.6f, 0, a, b); P2(0 - e, 8 + e * 1.3f, c, d2); P2(0 - e, 0, e2, f2); P2(0 - e, -8 - e * 1.3f, g, h2); hud::bQuad(B, a, b, c, d2, e2, f2, g, h2, q, 255); }
        drawArrays(B.data(), (int)B.size()); B.clear(); char b[24], total[24]; far_(way.left, total, sizeof total); const float tw = textWidth(total, 1.6f); text2D(x + w - 9 - tw, y + 5, total, 1.6f, rgb(255, 214, 170), 255, 0, false);
        if (way.turning) far_(way.turnD, b, sizeof b); else snprintf(b, sizeof b, "STRAIGHT AHEAD"); text2D(x + 40, y + 4, b, std::min(1.9f, 1.9f * (w - 56 - tw) / textWidth(b, 1.9f)), rgb(255, 255, 255), 255, 0, false); const char *n = way.turning && way.road[0] ? way.road : way.turning ? "THEN THAT WAY" : "NO MORE TURNS"; text2D(x + 40, y + 20, n, std::min(1.35f, 1.35f * (w - 48) / textWidth(n, 1.35f)), rgb(222, 203, 176), 255, 0, false);
    }
}
void star2D(float cx, float cy, float r, RGB c, uint8_t a) {
    Vtx v[30]; int n = 0;
    for (int i = 0; i < 10; i++) {
        float a0 = -PI / 2 + i * PI / 5, a1 = -PI / 2 + (i + 1) * PI / 5;
        float r0 = (i & 1) ? r * 0.45f : r, r1 = (i & 1) ? r : r * 0.45f;
        v[n++] = {cx, cy, 0, 0, 0, c.r, c.g, c.b, a};
        v[n++] = {cx + cosf(a0) * r0, cy + sinf(a0) * r0, 0, 0, 0, c.r, c.g, c.b, a};
        v[n++] = {cx + cosf(a1) * r1, cy + sinf(a1) * r1, 0, 0, 0, c.r, c.g, c.b, a};
    }
    drawArrays(v, n);
}
 static bool hudClear = false;   // a menu's up: nothing of the HUD behind it
// right column, top to bottom (GTA 6 order): clock, cash, bank, stars, what they know + takedowns, weapon, bags
static float HUD_STAR_Y = 118, HUD_ID_Y = 146, HUD_WPN_Y = 176;   // these slide up when the cash is off screen
static void drawWanted() {
    int s = police::stars();
    float x0 = SCREEN_W - 18 - 6 * 30, y = HUD_STAR_Y;
    bool flash = s > 0 && fmodf(clock_, 0.6f) < 0.3f && police::copSees(P.x, P.z, 60);
    static float starFade = 0;
    float zx, zz, zr, zl; bool zone = police::heatZone(zx, zz, zr, zl);
    float sfa = hud::fadeTo(starFade, s > 0 || zone || police::probation(), hudDt, 6, 0.7f);   // GTA 6: no stars on screen until you've earned some
    static VtxVec B; B.clear();
    auto star = [&](float cx, float cy, float r, RGB c, uint8_t a) {
        static float T[11][2]; if (T[0][1] == 0) for (int i = 0; i < 11; i++) { T[i][0] = cosf(-PI / 2 + i * PI / 5); T[i][1] = sinf(-PI / 2 + i * PI / 5); }
        for (int i = 0; i < 10; i++) {
            float r0 = (i & 1) ? r * 0.45f : r, r1 = (i & 1) ? r : r * 0.45f;
            B.push_back({cx, cy, 0, 0, 0, c.r, c.g, c.b, a}); B.push_back({cx + T[i][0] * r0, cy + T[i][1] * r0, 0, 0, 0, c.r, c.g, c.b, a});
            B.push_back({cx + T[i + 1][0] * r1, cy + T[i + 1][1] * r1, 0, 0, 0, c.r, c.g, c.b, a});
        }
    };
    if (sfa > 0.01f) {
        uint8_t fa = (uint8_t)(255 * sfa);
        // GTA 6: red stars while they can still pick you out by something; white-gold once you match nothing
        bool known = police::idMatch(police::ID_LOOK) || police::idMatch(police::ID_CAR) || police::idMatch(police::ID_PARTNER) || police::idMatch(police::ID_FACE);
        RGB lit = known ? rgb(255, 70, 80) : rgb(255, 210, 40);
        for (int i = 0; i < 6; i++) {
            float cx = x0 + i * 30 + 15, pu = hud::updateStars(s, i, hudDt), sc = 1 + 0.8f * pu * pu;
            y = HUD_STAR_Y + (i < s ? sinf(clock_ * 5 - i * 0.7f) * 1.5f : 0);   // lit stars ride a little wave (CTW)
            star(cx + 2, y + 3, 14 * sc, rgb(0, 0, 0), (uint8_t)(90 * sfa));
            star(cx, y, 14 * sc, rgb(20, 16, 14), (uint8_t)(220 * sfa));
            bool dim = police::searching() && fmodf(clock_, 0.8f) < 0.4f;   // out of sight, the stars blink while they search
            if (i < s) { star(cx, y, 11 * sc, dim ? rgb(134, 123, 105) : flash || pu > 0.6f ? rgb(255, 255, 255) : mix(lit, rgb(255, 255, 255), pu), fa);
                         if (!dim) star(cx - 2 * sc, y - 3 * sc, 3.5f * sc, rgb(255, 255, 230), (uint8_t)(200 * sfa)); }
            else star(cx, y, 9, rgb(88, 72, 63), (uint8_t)(200 * sfa));
        }
        drawArrays(B.data(), (int)B.size()); B.clear();
    }
    // GTA 6: red circles under the stars - what they've got on you. Struck through = you've shaken it
    float ix = SCREEN_W - 18 - 13;
    if (s > 0 || zone) {
        for (int k = police::NIDS - 1; k >= 0; k--) {
            if (!police::idKnown(k)) continue;
            bool lit = police::idMatch(k);
            RGB g = lit ? rgb(255, 255, 255) : rgb(163, 150, 128);
            float cy = HUD_ID_Y;
            circle2D(ix, cy, 13, hud::INK, 255, 18); circle2D(ix, cy, 11, lit ? rgb(215, 40, 55) : rgb(67, 55, 48), 255, 18);
            switch (k) {
            case police::ID_LOOK: rect2D(ix - 4, cy - 7, 8, 4, g); rect2D(ix - 7, cy - 4, 14, 2, g); rect2D(ix - 5, cy - 1, 10, 7, g); break;   // a hanger-ish outfit
            case police::ID_CAR: rect2D(ix - 7, cy - 1, 14, 5, g); rect2D(ix - 4, cy - 5, 8, 4, g); circle2D(ix - 4, cy + 5, 2, g, 255, 8); circle2D(ix + 4, cy + 5, 2, g, 255, 8); break;
            case police::ID_PARTNER: circle2D(ix - 3.5f, cy - 3, 2.8f, g, 255, 8); circle2D(ix + 3.5f, cy - 3, 2.8f, g, 255, 8); rect2D(ix - 7, cy + 1, 6, 6, g); rect2D(ix + 1, cy + 1, 6, 6, g); break;
            default: circle2D(ix, cy - 3, 3.5f, g, 255, 10); rect2D(ix - 5, cy + 2, 10, 5, g); break;   // a person: they know your face
            }
            if (!lit) hud::quad2D(ix - 9, cy - 7, ix - 6, cy - 9, ix + 9, cy + 7, ix + 6, cy + 9, rgb(240, 70, 70), 255);
            ix -= 30;
        }
    }
    int need = police::takedownsNeeded(), done = police::takedownsDone();
    for (int i = need - 1; i >= 0; i--) {   // CTW takedown counter: wreck this many cruisers to drop a star
        const float x = ix - 22, yy = HUD_ID_Y - 8; const bool got = i < done; const RGB body = got ? rgb(250, 250, 252) : rgb(96, 84, 80), glass = got ? rgb(84, 150, 220) : rgb(56, 48, 46), I = hud::INK;   // a cruiser from the side, blank until you've wrecked it
        rect2D(x - 1, yy + 4, 30, 10, I, 235); hud::quad2D(x + 5, yy - 2, x + 21, yy - 2, x + 25, yy + 6, x + 2, yy + 6, I, 235); circle2D(x + 7, yy + 13, 4.6f, I, 235, 10); circle2D(x + 22, yy + 13, 4.6f, I, 235, 10);
        rect2D(x + 1, yy + 6, 26, 6, body); hud::quad2D(x + 7.5f, yy, x + 19, yy, x + 22, yy + 6, x + 5, yy + 6, glass); rect2D(x + 12.5f, yy, 1.6f, 6, body); rect2D(x + 9, yy - 4, 5, 3, got ? rgb(240, 50, 50) : rgb(110, 62, 58)); rect2D(x + 14, yy - 4, 5, 3, got ? rgb(60, 110, 250) : rgb(64, 70, 104)); circle2D(x + 7, yy + 13, 2.2f, body, 255, 8); circle2D(x + 22, yy + 13, 2.2f, body, 255, 8);
        if (got) { hud::quad2D(x + 3, yy - 3, x + 6, yy - 5, x + 26, yy + 15, x + 23, yy + 17, rgb(240, 50, 50), 255); hud::quad2D(x + 23, yy - 5, x + 26, yy - 3, x + 6, yy + 17, x + 3, yy + 15, rgb(240, 50, 50), 255); }
        ix -= 36;
    }
    float su = police::suspicion();
    if (su > 0.02f) {   // awareness: a cop is taking a long look - get out of sight or it's back on
        float pu = 1 + 0.15f * sinf(clock_ * 10);
        text2D(ix - 4 - textWidth("?", 3.2f * pu) / 2, HUD_ID_Y - 12, "?", 3.2f * pu, rgb(255, 220, 60), 255, 0.1f);
        rect2D(SCREEN_W - 22 - 150, HUD_ID_Y + 17, 150 * su, 4, rgb(255, 200, 60));
    } else if (zone && s == 0 && !police::probation()) {
        char t[40]; snprintf(t, sizeof t, "AREA HOT %ds", (int)zl);
        text2D(ix - textWidth(t, 1.7f) - 4, HUD_ID_Y - 6, t, 1.7f, rgb(255, 120, 100));
    }
    if (police::probation() && fmodf(clock_, 0.6f) < 0.4f) text2D(SCREEN_W - textWidth("PROBATION", 1.8f) - 22, HUD_ID_Y + 16, "PROBATION", 1.8f, rgb(255, 255, 255));
}
static void drawSaved() {   // a little disk for a couple of seconds: next to the minimap, or in the corner of the PDA
    if (prop::savedT <= 0) return; const float t = prop::savedT, k = std::min(clampf((2.2f - t) * 6, 0, 1), clampf(t * 4, 0, 1)), e = hud::easeOut(k), x = home::active() ? SCREEN_W - 142 + 160 * (1 - e) : ui::active() ? SCREEN_W - 118 + 130 * (1 - e) : 250, y = home::active() ? 58.f : ui::active() ? SCREEN_H - 31 : SCREEN_H - 68 + 14 * (1 - e); const uint8_t a = (uint8_t)(255 * k);
    hud::slant2D(x - 3, y - 3, 126, 28, 6, hud::INK, a); rect2D(x + 8, y + 2, 17, 17, hud::ORANGE, a); rect2D(x + 12, y + 2, 9, 6, rgb(250, 244, 230), a); rect2D(x + 17, y + 3, 2, 4, hud::INK, a); rect2D(x + 11, y + 11, 11, 8, rgb(250, 244, 230), a); text2D(x + 33, y + 5, "SAVED", 1.8f, rgb(255, 255, 255), a, 0, false);
}
static const float L_TAB_Y = 78;
static float weaponUp = 0;   // how much of it is on the screen: what's below moves up when it's gone
static void drawWeapon() {
    // GTA 6: a bare count over a white silhouette. Gone a few seconds after you stop using it
    static int lastW = -1, lastA = 0; static float show = 0, wf = 0, bump = 0; static int lastM = 0; int w = weapons::inv.cur, am = weapons::inv.ammo[w]; const int mg = std::max(0, std::min(weapons::inv.mag[w], am)), cap = weapons::magSize(w); float ct, rk = 0; const bool rel = weapons::reloading(ct, rk) != 0;
    if (rel || hud::ammoT > 0) show = std::max(show, 2.5f); if (mg > lastM && w == lastW) bump = 1; lastM = mg; bump = std::max(0.f, bump - hudDt * 4); hud::ammoT = std::max(0.f, hud::ammoT - hudDt * 3);
    if (w != lastW || am != lastA) { if (lastW >= 0) show = 5; lastW = w; lastA = am; }
    if (P.aimT > 0) show = std::max(show, 2.5f);
    show -= hudDt;
    {   // something to swing: what it is, and the gun a tap would bring back
        static float bf = 0; const bool edge = w == weapons::W_FISTS || weapons::kind(w) == weapons::K_BLADE; if (hud::fadeTo(bf, edge && w && (show > 0 || arms::ready()), hudDt, 7, 1.6f) > 0.01f && edge && w) {
            const uint8_t a = (uint8_t)(255 * bf); const float y = HUD_WPN_Y, x = SCREEN_W - 58; wheels::weaponIcon(w, x, y + 22, 1.35f, a); const int o = wheels::other(); if (o > 0) { hud::buttonGlyph(x - 34, y + 60, hud::BG_SQ, 1.7f, a); wheels::weaponIcon(o, x + 8, y + 60, 0.75f, a); } }
    }
    float a01 = hud::fadeTo(wf, w != weapons::W_FISTS && weapons::kind(w) != weapons::K_BLADE && (show > 0 || police::stars() > 0 || hud::hitT > 0), hudDt, 7, 1.6f); { const bool up = a01 > 0.05f || ((w == weapons::W_FISTS || weapons::kind(w) == weapons::K_BLADE) && w != weapons::W_FISTS && (show > 0 || arms::ready())); weaponUp += ((up ? 1.f : 0.f) - weaponUp) * clampf(9 * hudDt, 0, 1); }
    if (a01 < 0.01f || w == weapons::W_FISTS || weapons::kind(w) == weapons::K_BLADE) return;
    uint8_t a = (uint8_t)(255 * a01); char b[16]; const float R = SCREEN_W - 20 + sinf(hud::ammoT * 30) * 5 * hud::ammoT, y = HUD_WPN_Y;   // what's in it, big; what's left in your pockets, small
    if (!cap) {   // a belt, a tank or a pocketful: one number does it
        snprintf(b, sizeof b, "%d", am); text2D(R - 66 - textWidth(b, 3.2f), y + 6, b, 3.2f, am < 4 ? rgb(255, 200, 70) : rgb(255, 255, 255), a); wheels::weaponIcon(w, R - 32, y + 20, 1.15f, a); return;
    }
    snprintf(b, sizeof b, "%d", am - mg); const float rw = textWidth(b, 1.9f); text2D(R - rw, y + 7, b, 1.9f, am - mg == 0 ? rgb(255, 120, 100) : rgb(206, 189, 161), a);
    snprintf(b, sizeof b, "%d", mg); const float ms = 3 + 0.7f * bump, mw = textWidth(b, ms); const bool low = mg * 4 <= cap; RGB c = mg == 0 ? rgb(255, 90, 80) : low ? rgb(255, 200, 70) : rgb(255, 255, 255);
    text2D(R - rw - 12 - mw, y - (ms - 3) * 4, b, ms, c, mg == 0 && !rel && fmodf(clock_, 0.4f) < 0.2f ? (uint8_t)(a / 3) : a); rect2D(R - rw - 8, y + 4, 2, 17, hud::INK, a);
    if (w && cap) {   // the magazine itself: a pip for every round (two for an SMG), filling back up while she's at it
        const int n = cap > 15 ? 15 : cap; const float W = 96, g = 2, pw = (W - g * (n - 1)) / n, x0 = R - W, y0 = y + 62; rect2D(x0 - 2, y0 - 2, W + 4, 9, hud::INK, a); const float full = rel && w != weapons::W_SHOTGUN && mg == 0 ? rk * n : mg * n / (float)cap;
        for (int i = 0; i < n; i++) rect2D(x0 + i * (pw + g), y0, pw, 5, i < full ? (rel ? hud::ORANGE : c) : rgb(70, 58, 50), a);
    }
    wheels::weaponIcon(w, R - 32, y + 40, 1.25f, a);
}
// what L is for, this second: a tab hanging off the top left, under the trigger itself. It kicks when you use it and dims while she gets her breath back
static void drawL(float dt) {
    static float in_ = 0; static char txt[32] = ""; static int job = 0; const bool want = lSays[0] && !wheels::active() && !ui::active(); if (lHit > 0) lHit -= dt;
    if (want) { snprintf(txt, sizeof txt, "%s", lSays); if (job != lJobNow) { job = lJobNow; if (in_ > 0.9f) in_ = 0.55f; } } in_ = clampf(in_ + (want ? dt * 7 : -dt * 5), 0, 1); lTabW = 0; if (in_ < 0.01f) return;
    const char *key = controls::label(B_L, false); const float k = hud::easeOut(in_), hit = std::max(0.f, lHit / 0.35f), s = 1.9f, tw = textWidth(txt, s), kw = textWidth(key, 2.4f) + 24, w = tw + kw + 28, h = 30, x = -w * (1 - k) + 5 * hit, y = L_TAB_Y; lTabW = x + w; const bool live = lLive || lHit > 0; const uint8_t a = live ? 255 : 130;
    const RGB c = lJobNow == LJ_SHOUT || job == LJ_SHOUT ? rgb(255, 98, 74) : job == LJ_WHISTLE ? rgb(120, 214, 255) : rgb(255, 206, 64);
    hud::slant2D(x - 14, y - 3, w + 20, h + 6, 10, hud::INK, a); hud::slant2D(x - 14, y, w + 14, h, 9, hit > 0 ? rgb(255, 255, 255) : rgb(43, 35, 31), a); rect2D(x, y, kw, h, c, a); text2D(x + 13, y + 6, key, 2.4f, rgb(29, 23, 21), a, 0, false);
    text2D(x + kw + 10, y + 8, txt, s, hit > 0 ? rgb(29, 23, 21) : rgb(255, 255, 255), a, 0, false);
}
// L held with somebody at your side: what D-PAD RIGHT would tell them
static void drawSend(float dt) {   // on the end of L's own tab
    static float in_ = 0; bool any = false; for (int i = 0; i < econ::CREW; i++) if (crew::partner(i) && !crew::ridingIn(i) && crew::healthOf(i) > 0) any = true; const bool want = any && lHeldT > 0.12f && P.car < 0 && !wheels::active() && !ui::active(); in_ = clampf(in_ + (want ? dt * 8 : -dt * 6), 0, 1); if (in_ < 0.01f) return;
    const bool him = crew::sendAt() >= 0; const char *t = him ? "GO GET THEM" : "GO OVER THERE"; const float k = hud::easeOut(in_), s = 1.7f, w = textWidth(t, s) + 56, x = lTabW + 12 - 40 * (1 - k), y = L_TAB_Y; const uint8_t A = (uint8_t)(255 * k); hud::slant2D(x - 3, y - 3, w + 6, 36, 10, hud::INK, A); hud::slant2D(x, y, w, 30, 9, rgb(62, 51, 44), A); hud::buttonGlyph(x + 12, y + 15, hud::BG_DPAD, 2.0f, A); hud::quad2D(x + 34, y + 10, x + 41, y + 15, x + 41, y + 15, x + 34, y + 20, rgb(255, 206, 64), A); text2D(x + 48, y + 9, t, s, rgb(255, 255, 255), A, 0, false);
}
// words over somebody's head. The game doesn't do voices, so this is the shouting
static void bubble(const char *t, float age, float life, bool loud) {
    if (age > life) return; V3 w = {P.x, P.y + 2.9f, P.z}; float sx, sy; if (!toScreen(w, sx, sy)) return; sy -= 26; const float k = hud::easeBack(clampf(age / 0.16f, 0, 1)), out = clampf((life - age) / 0.25f, 0, 1), s = (loud ? 2.3f : 1.8f) * (0.6f + 0.4f * k), tw = textWidth(t, s); const uint8_t a = (uint8_t)(255 * out);
    const float W = tw + 26, H = 12 + 9 * s, x = clampf(sx - W / 2, 8, SCREEN_W - W - 8), y = std::max(60.f, sy - H - 16) + (loud ? sinf(age * 55) * 3 * clampf(1 - age * 3, 0, 1) : 0);
    if (loud) for (int i = 0; i < 14; i++) { const float a0 = i / 14.f * 2 * PI, cx = x + W / 2, cy = y + H / 2, r = 1.18f + 0.13f * (i & 1); hud::quad2D(cx, cy, cx + cosf(a0 - 0.2f) * W * 0.55f, cy + sinf(a0 - 0.2f) * H * 0.62f, cx + cosf(a0) * W * 0.55f * r, cy + sinf(a0) * H * 0.75f * r, cx + cosf(a0 + 0.2f) * W * 0.55f, cy + sinf(a0 + 0.2f) * H * 0.62f, hud::INK, a); }
    hud::quad2D(sx - 9, y + H - 1, sx + 9, y + H - 1, sx + 1, y + H + 15, sx - 1, y + H + 15, hud::INK, a); hud::slant2D(x - 3, y - 3, W + 6, H + 6, 6, hud::INK, a); hud::slant2D(x, y, W, H, 5, rgb(255, 250, 238), a); hud::quad2D(sx - 5, y + H - 1, sx + 5, y + H - 1, sx + 1, y + H + 9, sx - 1, y + H + 9, rgb(255, 250, 238), a);
    text2D(x + 14, y + 6 + s, t, s, loud ? rgb(214, 44, 30) : rgb(29, 23, 21), a, 0, false);
}
static const char *prompt() {
    static char b[64];
    if (P.car >= 0) {
        Car &c = cars[P.car];
        if (prop::atSpray(c.x, c.z) >= 0) return "TRIANGLE: SPRAY & PRAY";
        if (prop::atGarage(c.x, c.z) >= 0) return c.personal >= 0 ? "TRIANGLE: STORE CAR" : "NOT REGISTERED - USE A SPRAY & PRAY";
        if (const char *j = jobs::prompt()) return j;
        if (const char *a = act::prompt()) return a;
        if (P.hide) return 0; if (police::stars() > 0 && !P.passenger && fabsf(carSpeed(c)) < 1.8f && !isBoat(c.type) && !isBike(c.type)) return "HOLD CIRCLE: ENGINE OFF, GET DOWN";
        if (isBoat(c.type)) return "TRIANGLE NEAR A PIER OR BEACH: GET OUT";
        if (c.type == CAR_ENGINE) return c.color == 11 ? "RIGHT STICK: LET THEM HAVE IT" : "RIGHT STICK: WATER CANNON";
        if (P.passenger && c.ai == AI_CREW) return rideLock ? "R: SHOOT   R-STICK: NEXT TARGET" : "R: SHOOT"; if (carAim) return !weapons::armed(weapons::inv.cur) ? "NO GUN TO SHOOT WITH" : weapons::isGun(weapons::inv.cur) ? "L: SHOOT" : "L: THROW";
        return fabsf(carSpeed(c)) < 3 ? look::prompt() : 0;
    }
    if (econ::nearDealer(P.x, P.z, 3.f) >= 0) return "TRIANGLE: TRADE";
    if (const char *r = rob::prompt()) return r;
    if (const char *a = act::prompt()) return a;
    if (const char *c = crew::prompt()) return c;
    if (trunkAt(P.x, P.z) >= 0) return "TRIANGLE: TRUNK";
    int h = prop::atHouse(P.x, P.z);
    if (h >= 0) {
        if (prop::houses[h].owned) { for (int q = 0; q < econ::CREW; q++) if (crew::handy(q)) for (auto &bg : econ::carry[q]) if (bg.cash > 0) return "TRIANGLE: SAFEHOUSE + LAUNDER CASH"; return "TRIANGLE: SAFEHOUSE"; } snprintf(b, sizeof b, "TRIANGLE: BUY FOR $%d", prop::houses[h].price); return b;
    }
    int g = prop::atGarage(P.x, P.z);
    if (g >= 0) for (auto &v : prop::pvs) if (v.house == g && !v.out) return "TRIANGLE: GARAGE";
    if (prop::atDealership(P.x, P.z)) return "TRIANGLE: FERRO MOTORS";
    return look::prompt();
}
static double hph[10]; static double hpt; static bool hpOn() { static int e = -1; if (e < 0) e = getenv("SF_GPROF") ? 1 : 0; return e; }
static void HP(int i) { if (!hpOn()) return; glFinish(); double t = plat_time(); if (i >= 0) hph[i] += t - hpt; hpt = t; }
bool bannerUp() { return districtT > 0; }
static void drawHUD(float dt) {
    begin2D();
    hudDt = dt;
    HP(-1);
    hud::drawHurtEdges(SCREEN_W, SCREEN_H, gameState == ST_PLAY ? P.health / jobs::maxHealth() : 1, clock_);
    HP(0);
    const char *pr = prompt(); static float prA = 0, prUp = 0; static char prT[96] = "";   // GTA 6: prompts live bottom-right, white words with the real button
    if (pr) snprintf(prT, sizeof prT, "%s", pr);
    if (hud::fadeTo(prA, pr != 0, dt, 8, 6) > 0.01f) hud::drawPrompt(SCREEN_W - 24, SCREEN_H - (crew::stripUp ? 74 : 42), prT, 2.5f, (uint8_t)(255 * (pr && texts::showing() ? std::min(prA, clampf(prUp / 17 - 1, 0, 1)) : prA)), 2);   // (once the messages have moved up out of its way)
    prUp += ((pr ? crew::stripUp ? 66 : 34 : 0) - prUp) * clampf(12 * dt, 0, 1); texts::floor(SCREEN_H - prUp - 12);
    // cash only shows when it matters: it changed, you can spend it, or you've just started
    static float cashF = 1, cashT = 7; static int lastBank = -1; if (hud::moneyT > 0 || wallet::bank != lastBank || pr) { cashT = std::max(cashT, 4.f); lastBank = wallet::bank; } cashT -= dt;
    hud::fadeTo(cashF, cashT > 0, dt, 6, 1.5f); { float k = hud::easeOut(cashF); HUD_STAR_Y = 54 + 58 * k; HUD_ID_Y = HUD_STAR_Y + 28; }
    { static float wy = 0; float want = police::stars() > 0 || police::suspicion() > 0.02f ? HUD_ID_Y + 26 : HUD_STAR_Y - 6; wy = wy ? wy + (want - wy) * clampf(8 * dt, 0, 1) : want; HUD_WPN_Y = wy; }
    drawWeapon();
    {   // what's in your bags: comes up when that changes, when somebody might take it off you or buy it, and goes away again. She's wearing them, you can see them
        static int had = -1, hadN = 0; static float baT = 0, baF = 0; static char hb[32] = ""; const int n = (int)econ::mine().size(), v = econ::valueCarried(); if (n && (v != had || n != hadN)) baT = 6; had = v; hadN = n;
        if (n && (police::stars() > 0 || (pr && cashT > 0))) baT = std::max(baT, 1.5f); baT -= dt;
        if (n) hud::dollars(hb, sizeof hb, v);
        if (hud::fadeTo(baF, n > 0 && baT > 0, dt, 6, 2.5f) > 0.01f) {
            static int sn = 1; if (n) sn = n; const uint8_t a = (uint8_t)(255 * baF); const float by = HUD_WPN_Y + 8 + 74 * weaponUp, x1 = SCREEN_W - 20 + 30 * (1 - hud::easeOut(baF)), tw = textWidth(hb, 2.2f); const char *cap = sn > 1 ? "IN YOUR BAGS" : "IN YOUR BAG"; const float cw = textWidth(cap, 1.35f);
            text2D(x1 - cw, by - 4, cap, 1.35f, rgb(255, 255, 255), a); text2D(x1 - tw, by + 12, hb, 2.2f, rgb(255, 210, 120), a);
            for (int k = 0; k < std::min(sn, 3); k++) kit::wheelsBag(x1 - std::max(cw, tw) - 26 - k * 34, by + 13, 0.92f, k ? rgb(96, 140, 96) : rgb(214, 128, 60), a);
        }
    }
    HP(1);
    drawRadar();
    HP(2);
    // health
    {   // GTA 6 vitals, top-left: health, stamina when you're using it, the car when you're in one
        bool alert = police::stars() > 0 || P.aimT > 0 || rob::active() || gameState != ST_PLAY;
        hud::drawVitals(dt, P.health, jobs::maxHealth(), act::stam(), P.car >= 0 ? clampf(cars[P.car].health / 100.f, 0, 1) : -1.f, alert, clock_, 16, 14);
    }
    HP(3);
    drawWanted();
    HP(4);
    char b[64];
    int mins = (int)minutes;
    snprintf(b, sizeof b, "%s %02d:%02d", DAYS[day % 7], mins / 60, mins % 60);
    text2D(SCREEN_W - textWidth(b, 2.5f) - 20, 16, b, 2.5f, rgb(255, 255, 255));
    weather::drawIcon(SCREEN_W - textWidth(b, 2.5f) - 26, 14);
    if (hud::fromT <= 0 && money > hud::moneyLast) { float sx, sy; if (toScreen({P.x, P.y + 2, P.z}, sx, sy)) hud::moneyFrom(clampf(sx, 60, SCREEN_W - 60.f), clampf(sy, 80, SCREEN_H - 40.f)); }
    hud::drawMoney(dt, money, SCREEN_W - 20, 44, (uint8_t)(255 * cashF));
    if (cashF > 0.01f) {   // the bank under the cash - VENMOO's blue V (GTA 6 does a B here; safe if you go down)
        char bb[32]; hud::dollars(bb, sizeof bb, wallet::bank);
        uint8_t ca = (uint8_t)(255 * cashF); float bw = textWidth(bb, 2.3f), bx = SCREEN_W - 20 - bw, by = 78;
        text2D(bx, by, bb, 2.3f, rgb(170, 215, 255), ca, 0.12f);
        circle2D(bx - 16, by + 8, 11, hud::INK, ca, 16); circle2D(bx - 16, by + 8, 9, rgb(61, 149, 206), ca, 16);   // VENMOO blue
        text2D(bx - 20, by + 2, "V", 1.7f, rgb(255, 255, 255), ca, 0, false);
        if (money >= wallet::CAP) text2D(bx - 34 - textWidth("POCKETS FULL", 1.6f), by + 3, "POCKETS FULL", 1.6f, rgb(255, 180, 60));
    }
    if (districtT > 0) {
        if ((story::speaking() || spot::talking()) && districtT > 0) districtT = 3.5f;   // one at a time
        else if (!story::titled()) hud::drawDistrict(popup, districtT, SCREEN_W, std::min(SCREEN_H - prUp, texts::showing() ? texts::top() + 4 : 1e9f));
        districtT -= dt;
    }
    hud::drawPopups(dt, ui::waypoint ? 318 : 362, 18, true); ledger::card(dt);
    if (popupT > 0) popupT -= dt;
    HP(5);
    jobs::drawHUD();
    act::drawHUD();
    if (gameState == ST_PLAY) { drawL(dt); drawSend(dt); const char *say; const float age = rob::shoutAge(say); if (P.car < 0) { bubble(say, age, 2.0f, true); static const char *PS[] = {"PSST. OVER HERE", "HEY. YOU. YEAH.", "PSST. FREE SAMPLES", "OI, HANDSOME"}; static int pk = 0; static float was = 9; const float w = sneak::whistleAge(); if (w < was) pk = (pk + 1) & 3; was = w; bubble(PS[pk], w, 1.6f, false); } }
    rob::drawHUD(); sneak::drawHUD(); if (P.car < 0 && gameState == ST_PLAY) moves::drawHUD();
    if (!wheels::active() && trMode == 0 && !handsFull() && !story::active()) tutorial::draw(); if (!wheels::active() && trMode == 0) { guide::draw(); story::card(); if (!handsFull()) spot::hud(); }
    if (P.hide) {   // lying low
        bool ok = police::hidden() || police::stars() == 0; RGB k = rgb(6, 4, 8); float n = clampf((P.hideT - 0.2f) * 4, 0, 1); uint8_t a = (uint8_t)(215 * n); grad2D(0, 0, SCREEN_W, 150, k, a, a, 0, 0); grad2D(0, SCREEN_H - 170, SCREEN_W, 170, k, 0, 0, a, a); grad2D(0, 0, 230, SCREEN_H, k, a, 0, 0, a); grad2D(SCREEN_W - 230, 0, 230, SCREEN_H, k, 0, a, a, 0);
        const char *t = ok ? "ENGINE OFF. NOBODY'S HERE." : "THEY CAN SEE YOU"; float w = textWidth(t, 2.6f); text2D(SCREEN_W / 2 - w / 2, SCREEN_H - 118, t, 2.6f, ok ? hud::CREAM : rgb(255, 110, 80));
    }
    HP(6); if (!wheels::active() && trMode == 0) radio::draw(dt);
    wires::draw();
    if (hintT > 0 && !pit::on() && !ledger::slip() && !jobs::active() && !rob::active() && !rob::sneaking() && !sneak::busy() && !wires::on() && !events::active() && !story::active() && !farm::raiding()) {
        const char *h1 = P.car < 0 ? "O: ROLL (HOLD: CROUCH)   SQUARE: RELOAD (HOLD: WEAPONS)" : "R: GAS   L: BRAKE   X: DRIFT   O: NITRO   DOWN: RADIO";
        uint8_t a = (uint8_t)(255 * clampf(hintT, 0, 1));
        hud::drawPrompt(SCREEN_W / 2, 22, h1, 2.f, a);
        hintT -= dt;
    }
    hud::drawStateScreen(gameState == ST_BUSTED ? 1 : gameState == ST_WASTED ? 2 : 0, stateT, dt, SCREEN_W, SCREEN_H);
    if (showDebug) {
        snprintf(b, sizeof b, "VTX %dk FPS %d CARS %d PEDS %d *%.1f HP%.0f %.0f,%.0f,%.1f V%.1f CAM%.0f", world::vertexCount() / 1000, (int)fps, (int)cars.size(), (int)peds::list.size(), police::heat(), P.health, P.x, P.z, P.y, P.car >= 0 ? carSpeed(cars[P.car]) : P.speed, camH);
        if (getenv("SF_LOG")) {
            int k[16] = {0}, drv = 0, wr = 0; for (auto &c : cars) { k[c.ai]++; drv += c.hasDriver; wr += c.wrecked; }
            float nc = 1e9f; int nst = 0; Car *dbgc = 0; for (auto &c : cars) if (c.cop && c.ai == AI_PURSUIT) { float dx = c.x - P.x, dz = c.z - P.z; float d = sqrtf(dx * dx + dz * dz); if (d < nc) { nc = d; nst = (int)(fabsf(carSpeed(c)) * 10) + c.reverseT * 1000; dbgc = &c; } }
            int cp = 0; for (auto &q : peds::list) cp += q.cop;
            printf("%s | traf %d pur %d idle %d | nearest cop %.0fm sp%d copPeds %d", b, k[1], k[2], k[3], nc, nst, cp);
            if (dbgc) printf(" cop@%.1f,%.1f h%.2f dir%d nd%d cell%d", dbgc->x, dbgc->z, dbgc->h, dbgc->dir, dbgc->nextDir, world::cellAt(dbgc->x, dbgc->z));
            printf("\n"); fflush(stdout);
        }
        text2D(12, 12, b, 2, rgb(200, 255, 200));
    }
    end2D();
}
int main() {
    if (!plat_init()) return 1;
    par::init();
    glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_TEXTURE_COORD_ARRAY); glEnableClientState(GL_COLOR_ARRAY);
    glViewport(0, 0, SCREEN_W, SCREEN_H);
    fetch::begin(); fetch::ahead("font.bin"); fetch::ahead("boot.bin"); fetch::ahead("plan.bin"); world::wantSigns(); world::wants(); for (const char *f : {"wear.bin", "cast.bin", "neato.mdl", "nyx.mdl", "val.mdl"}) fetch::ahead(f); fetch::ahead("snd.bin");   // in the order they'll be missed
    initFont(); boot::begin();
    double tb0 = plat_time();
    plat_log("boot: world");
    world::init();
    double tb1 = plat_time(); boot::step(0.34f);
    econ::init();
    prop::init();
    rob::init();
    crew::init();
    double tb5 = plat_time(); boot::step(0.40f);
    act::init(); world::minimap(); gps::warm();   // and the map, now it's settled where the alleys are
    double tb6 = plat_time(); boot::step(0.46f); bool loaded = false;
    int slot = prop::newest(); const bool titled = !getenv("SF_SCRIPT") || getenv("SF_TITLE"); if (const char *fs = getenv("SF_SLOT")) slot = atoi(fs);   // test: that one
    auto wake = [&](int h, bool pop) { auto &q = prop::houses[h]; P.x = q.x; P.z = q.z + 1.2f; P.y = world::height(P.x, P.z); camX = P.x; camZ = P.z; camY = P.y; if (pop || !fetch::meanwhile) world::stream(P.x, P.z, true); if (pop) showPopup(loaded ? "WELCOME BACK" : "WELCOME TO SAN FERRO"); };
    int near_ = 0; { prop::Peek q; if (slot >= 0 && prop::peek(slot, q)) near_ = q.house; }
    // From here till somebody presses a button there's a builder on another core putting up the streets round the last bed they slept in. It wants feeding: whenever we've a moment
    static float hx_, hz_; static double most_; { auto &q = prop::houses[near_ >= 0 && near_ < (int)prop::houses.size() ? near_ : 0]; hx_ = q.x; hz_ = q.z; } most_ = 1; if (!plat_fixed_step() || getenv("SF_FREE")) { fetch::meanwhile = [] { world::ahead(hx_, hz_, most_); }; fetch::meanwhile(); }
    world::paint(); boot::step(0.50f);
    plat_log("boot: neato.mdl"); wear::init();
    cast::load(); if (getenv("SF_LOG")) printf("CAST %d kinds\n", cast::ready() ? cast::recipes() : 0); models[0].load("neato.mdl");
    boot::step(0.58f); plat_log("boot: nyx.mdl"); models[1].load("nyx.mdl");
    boot::step(0.68f); plat_log("boot: val.mdl"); models[2].load("val.mdl"); boot::step(0.80f); plat_log("boot: models done");
    double tb2 = plat_time();
    A_IDLE = neato.find("Idle"); A_WALK = neato.find("Walk"); A_PUNCH = neato.find("Punch"); A_DOWN = neato.find("Down");
    A_AIM = neato.find("Aim"); A_SURPRISED = neato.find("Surprised");
#ifndef __vita__
    if (getenv("SF_BARE")) { models[2].anims.resize(4); std::swap(models[2].anims[0], models[2].anims[3]); }   // test harness: a body that turned up with hardly any clips, in the wrong order
#endif
    for (int m = 1; m < NMODELS; m++) { int n = models[m].adopt(models[0]); if (n) plat_log("model %d: %d movements borrowed", m, n); if (n && getenv("SF_LOG")) printf("ADOPT %d lent %d\n", m, n); }   // whoever is in the slot, she can do everything
    { static const float HEAD[NMODELS] = {1.4907f, 1.5081f, 1.3719f}; for (int m = 0; m < NMODELS; m++) if (models[m].headBone >= 0) { const float y = models[m].bones[models[m].headBone].head.y; if (y > 0.5f) MODEL_SCALE[m] *= HEAD[m] / y; } }   // a different body in the slot comes out the same height
    clip::init(neato);
    for (int e = 0; e < NEMOTES; e++) emA[e] = neato.find(EMOTE_ANIM[e]); for (int e = 0; e < NHA; e++) homeA[e] = neato.find(HOME_ANIM[e]);
    for (int mi = 0; mi < NMODELS; mi++) {
        if (mi > 0 && models[mi].anims.empty()) continue;
        selectModel(mi);
    {
        V3 e = neato.eyes;   // the skull, measured from the eyes: hair, spikes and crowns don't count
        headV = 0; headLo = {e.x - 0.17f, e.y - 0.15f, e.z - 0.27f}; headHi = {e.x + 0.17f, e.y + 0.155f, e.z + 0.03f};
    }
        minfo[mi] = {headV, headLo, headHi};
    }
    selectModel(0); headV = minfo[0].headV; headLo = minfo[0].headLo; headHi = minfo[0].headHi;
    plat_log("boot: fx"); fx::init();
    double tb3 = plat_time();
    boot::step(0.84f); plat_log("boot: audio"); audio::init(); boot::step(0.90f); plat_log("boot: audio done");
    double tb4 = plat_time();
    if (getenv("SF_SCRIPT")) { comic::autoStart(false); walkin::autoStart(false); spot::autoStart(false); }   // test runs start in the street
    if (const char *fq = getenv("SF_FORCEQ")) g_quality = atoi(fq);   // test: pin the quality level
    sets::wants(); for (const char *f : {"kirby.bin", "pix.bin", "save.bin"}) fetch::ahead(f);   // and the odds and ends the first few minutes will want
    if (titled) { wake(near_, false); boot::step(1.f); most_ = 0.003; plat_log("boot: title after %.0fms", (plat_time() - tb0) * 1000); if (prof::on()) printf("TITLE after %.0fms\n", (plat_time() - tb0) * 1000); const double at_ = plat_time(); slot = boot::title(slot); plat_log("boot: %.0fms on the title", (plat_time() - at_) * 1000); }   // the last of the block round your bed goes up while you're looking at the title, a few milliseconds a frame, so CONTINUE is straight in
    fetch::meanwhile = 0; world::hold();
    if (slot >= 0) loaded = prop::load(slot);
    { const int h = loaded ? prop::lastHouse() : 0; wake(h >= 0 && h < (int)prop::houses.size() ? h : 0, true); }
    spawnCars();
    double last = plat_time();
    plat_log("San Ferro boot: world %.0fms models %.0fms fx %.0fms audio %.0fms econ..crew %.0fms act %.0fms stream %.0fms total %.0fms", (tb1 - tb0) * 1000, (tb2 - tb6) * 1000, (tb3 - tb2) * 1000, (tb4 - tb3) * 1000, (tb5 - tb1) * 1000, (tb6 - tb5) * 1000, (last - tb4) * 1000, (last - tb0) * 1000);
    for (int mi = 0; mi < NMODELS; mi++) { plat_log("model %d: %d verts %d anims", mi, models[mi].vertexCount(), (int)models[mi].anims.size()); if (models[mi].anims.empty()) plat_log("WARNING: model %d failed to load - that crew member wears Neato's mesh", mi); }
    double lgT = last; int lgN = 0; double lgSum = 0, lgMax = 0; long lgDraws = 0, lgTris = 0;
    if (prof::on()) printf("BOOT world %.0fms model %.0fms fx %.0fms audio %.0fms econ..crew %.0fms act %.0fms stream %.0fms total %.0fms\n", (tb1 - tb0) * 1000, (tb2 - tb6) * 1000, (tb3 - tb2) * 1000, (tb4 - tb3) * 1000, (tb5 - tb1) * 1000, (tb6 - tb5) * 1000, (last - tb4) * 1000, (last - tb0) * 1000);
    double lgStream = 0, lgSpawn = 0, lgPart[3] = {0, 0, 0}, lgAt[5] = {0, 0, 0, 0, 0}; int lgLate = 0;   // where the last frame went: the game, the drawing, waiting for the screen
    while (!plat_quit()) {
        Input in; memset(&in, 0, sizeof in);
        plat_poll(in);
        double now = plat_time();
        static double perfU = 0, perfR = 0, perfMax = 0; static long perfD = 0, perfT = 0; static int perfN = 0; double tFrame0 = now;
        lgDraws += perfDraws; lgTris += perfTris;   // last frame's counters, for the log
        dbgTris = perfTris; dbgDraws = perfDraws; perfDraws = perfTris = 0;
        float dt = plat_fixed_step() ? FIXED : (float)clampf((float)(now - last), 0.001f, 0.05f);
        FRAME = dt; frameNo++; wham::update(dt); hitStopWait -= dt; if (hitStop > 0) { hitStop -= dt; dt *= 0.06f; } dt *= wham::rate();
        animDt = dt;
        fps = lerpf(fps, 1.f / std::max(0.001f, (float)(now - last)), 0.05f);
        double lgFrame = now - last;
        { double fd = now - last; if (fd > 0.2 && now - tb0 > 8) plat_log("HITCH %.0fms at %.0f %.0f, %.1fs in (game %.0f, drawing %.0f, waiting %.0f, streets %.0f, traffic %.0f)", fd * 1000, P.x, P.z, now - tb0, lgPart[0] * 1000, lgPart[1] * 1000, lgPart[2] * 1000, lgStream, lgSpawn); lgN++; lgSum += fd; if (fd > 0.0205) lgLate++; if (fd > lgMax) { lgMax = fd; memcpy(lgAt, lgPart, sizeof lgAt); lgAt[3] = lgStream; lgAt[4] = lgSpawn; } memset(lgPart, 0, sizeof lgPart);
          { static double qLow = 0, qHigh = 0; static int qN = 0; static double qSum = 0;   // quality governor: judge the average over 4 s windows
            qN++; qSum += fd;
            if (qSum >= 4.0) { double f = qN / qSum; qN = 0; qSum = 0;
                if (f < 25 && g_quality < 2 && now - tb0 > 20) { g_quality++; qHigh = 0; plat_log("quality -> %d (fps %.1f)", g_quality, f); }
                else if (f > 40 && g_quality > 0) { if (++qHigh >= 4) { g_quality--; qHigh = 0; plat_log("quality -> %d (fps %.1f)", g_quality, f); } }
                else if (f <= 40) qHigh = 0; (void)qLow; } }
          if (now - lgT >= 10.0 && lgN > 0) {   // a line every 10 s: average fps, worst frame, load
              plat_log("t+%.0fs fps %.1f worst %.0fms draws %ld tris %ld peds %d cars %d heat %d pos %.0f %.0f late %d (the worst: game %.0f, drawing %.0f, waiting %.0f, streets %.0f, traffic %.0f)", now - tb0, lgN / lgSum, lgMax * 1000, lgDraws / lgN, lgTris / lgN, (int)peds::list.size(), (int)cars.size(), police::stars(), P.x, P.z, lgLate, lgAt[0] * 1000, lgAt[1] * 1000, lgAt[2] * 1000, lgAt[3], lgAt[4]);
              lgLate = 0; lgT = now; lgN = 0; lgSum = 0; lgMax = 0; lgDraws = lgTris = 0; } }
        last = now;
        {   // what was going on, written the moment it changes: the last line before a crash says where to look
            static int wCar = -2, wWho = -1, wState = -1, wStars = -1, wGun = -1, wUi = -1, wHome = -1; int car = P.car >= 0 ? cars[P.car].type : -1, u = ui::active() ? 1 : act::modal() ? 2 : wheels::active() ? 3 : 0;
            if (car != wCar) { wCar = car; plat_log("[%.1f] %s %s", now - tb0, car >= 0 ? "driving" : "on foot", car >= 0 ? CAR_TYPES[car].name : ""); }
            if (econ::who != wWho) { wWho = econ::who; plat_log("[%.1f] playing sister %d", now - tb0, wWho); }
            if (gameState != wState) { wState = gameState; plat_log("[%.1f] state %d (0 play, else wasted/busted)", now - tb0, wState); }
            if (police::stars() != wStars) { wStars = police::stars(); plat_log("[%.1f] heat %d", now - tb0, wStars); }
            if (weapons::inv.cur != wGun) { wGun = weapons::inv.cur; plat_log("[%.1f] weapon %d", now - tb0, wGun); }
            if (u != wUi) { wUi = u; plat_log("[%.1f] menu %d", now - tb0, u); }
            if ((int)home::active() != wHome) { wHome = home::active(); plat_log("[%.1f] safehouse %d", now - tb0, wHome); }
        }
#ifndef __vita__
        { static const float slow_ = getenv("SF_SLOW") ? (float)atof(getenv("SF_SLOW")) : 0; if (slow_ > 0) {   // every frame that took the game's own thread longer than this many milliseconds, and who in it
            static double was = 0, ws[prof::NSLOT]; static int n = 0; timespec q; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &q); const double now_ = q.tv_sec + q.tv_nsec * 1e-9, ms = (now_ - was) * 1000; n++; static const char *N_[prof::NSLOT] = {"player", "rob", "crew", "act", "peds", "police", "fx", "weapons", "econ", "stream", "traffic", "carcol", "carfx", "peddraw", "pedbuild", "update"};
            if (was > 0 && ms > slow_) { printf("SLOW frame %d %.2fms update %.2f state %d menu %d stars %d pos %.0f %.0f", n, ms, (prof::slots()[prof::P_UPDATE].sum - ws[prof::P_UPDATE]) * 1000, gameState, home::active(), police::stars(), P.x, P.z); for (int i = 0; i < prof::NSLOT; i++) { const double d = (prof::slots()[i].sum - ws[i]) * 1000; if (d > slow_ * 0.15f) printf(" %s %.2f", N_[i], d); } printf(" [%s %d ago]", lastCmd, cmdAge); act::whichModal(); } cmdAge++;
            for (int i = 0; i < prof::NSLOT; i++) ws[i] = prof::slots()[i].sum; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &q); was = q.tv_sec + q.tv_nsec * 1e-9; } }
#endif
        if (in.debug[0]) debugCmd(in.debug);
        if (aimX != 0 || aimY != 0) { in.rx = aimX; in.ry = aimY; } if (footWay) followArrows(in, FRAME);
        guide::watch();
        if (home::active()) {   // inside a safehouse: its own little scene; the city waits
            if (ui::active()) ui::update(in); else if (act::modal()) act::updateModal(in, dt); else { home::update(in, dt); story::homeTick(dt); }
            prop::tick(plat_fixed_step() ? FIXED : clampf((float)lgFrame, 0.001f, 0.05f)); audio::update(); home::draw(); if (prop::savedT > 0 && !ui::active() && !act::modal()) { begin2D(); drawSaved(); end2D(); } if (!ui::active() && !act::modal()) story::homeHud(); ui::draw(); act::drawModal(); plat_swap();
            clock_ += dt;
            continue;
        }
        if (!ui::active() && !act::modal() && !wheels::active()) controls::apply(in, dt);   // from here on 'cross' means 'the button for the job cross does'
        if (story::asCat()) { if (in.pressed & B_TRIANGLE) audio::cat(3, P.x, P.z); in.held &= B_CROSS | B_START; in.pressed &= B_CROSS | B_START; in.rx = in.ry = 0; }   // she hasn't got thumbs
        if (trMode == 1 || trMode == 2) memset(&in, 0, sizeof in); else if (trMode == 3) { in.pressed &= ~(B_START | B_SQUARE | B_RIGHT); in.held &= ~B_UP; }   // no menus under the wipe
        bool menu = ui::active() || act::modal() || wheels::active(); float realDt = plat_fixed_step() ? FIXED : clampf((float)lgFrame, 0.001f, 0.05f);
        prop::tick(realDt);
        if (menu) { if (ui::active()) ui::update(in); else if (act::modal()) act::updateModal(in, dt); else wheels::update(in, realDt); memset(&in, 0, sizeof in); dt = 0; animDt = 0; }
        else {
            bool selUsed = gameState == ST_PLAY && jobs::update(in, dt, camYaw);
            guide::update(in, dt); tutorial::update(in, dt);
            if ((in.pressed & B_SELECT) && !selUsed && (showDebug || (!guide::on() && tutorial::finished()))) showDebug = !showDebug;   // not while SELECT's putting a lesson away
            if ((in.pressed & B_START) && gameState == ST_PLAY) { ui::openPDA(); in.pressed = 0; }
            if (!handsFull() && gameState == ST_PLAY) {   // D-PAD UP held: the mask. DOWN in a car: the radio (on foot, held, it drops a bag: bags.cpp)
                static TapHold up; const int u = up.step((in.pressed & B_UP) != 0, (in.held & B_UP) != 0, dt, 0.38f);
                if (P.car >= 0) {} else if (u == 2) rob::toggleMask(); else if (u == 1) showPopup(!rob::maskOwned ? "NO MASK YET. 25/8 SELLS THEM" : rob::maskOn ? "HOLD UP TO TAKE YOUR MASK OFF" : "HOLD UP TO PUT YOUR MASK ON");
                if ((in.pressed & B_DOWN) && radio::riding() && !wheels::active()) { wheels::openRadio(); in.pressed = 0; }
                radio::update(in, dt);
            }
        }
        if (menu) { if (trMode != 0) transit(realDt); }   // a card can come up halfway through a wipe. It used to wait for the wipe, and the wipe for it
        else if (transit(realDt)) { menu = true; memset(&in, 0, sizeof in); dt = 0; animDt = 0; }
        if (!menu && walkin::on()) { const float k = walkin::step(in, realDt); memset(&in, 0, sizeof in); dt *= k; animDt *= k; }
        clock_ += dt;
        if (gameState != ST_PLAY) { memset(&in, 0, sizeof in); stateT += dt; if (stateT > 4) respawn(gameState == ST_BUSTED); }
        {   // D-PAD LEFT: a tap puts the camera behind you; held, near something worth a look, it shows you the thing
            static float held = 0; const bool l = (in.held & B_LEFT) && !handsFull() && gameState == ST_PLAY; if ((in.pressed & B_LEFT) && l) centreCamera(); held = l ? held + dt : 0; look::want(held > 0.28f);
        }
        minutes += dt * 1.0f;
        if (minutes >= 24 * 60) { minutes -= 24 * 60; day++; }
        weather::update(dt, P.x, P.z);
        const Input raw = in; const bool hands = handsFull(); if (hands) memset(&in, 0, sizeof in);   // both hands on a lock: only the lock gets the buttons
        if (!menu && gameState == ST_PLAY) {
            aimPush = in.rx * in.rx + in.ry * in.ry; lHeldT = (in.held & B_L) && P.car < 0 ? lHeldT + dt : 0; lJob(dt); if ((in.pressed & B_L) && lJobNow && lLive) lHit = 0.35f;
            bool wasLocked = rob::controlsLocked();
            { PROF_SCOPE(P_ROB); rob::update(dt, in); }
            if (wasLocked) in.pressed &= ~B_CIRCLE;   // that press gave up on the safe: don't roll as well
            if (rob::controlsLocked()) { in.lx = in.ly = in.rx = in.ry = 0; in.pressed &= B_CIRCLE; in.held = 0; }
            if (!rob::consumedTriangle() && !hands && board.kind == BD_NONE && !wires::on() && smashT <= 0) moves::control(in, dt); else if (moves::holding()) moves::cancel();
            if (rob::hostageHeld()) { in.lx *= 0.45f; in.ly *= 0.45f; in.held &= ~B_CROSS; }
            if (rob::consumedTriangle()) { in.pressed &= ~(B_TRIANGLE | B_SQUARE); in.held &= ~B_TRIANGLE; }
            { PROF_SCOPE(P_CREW); crew::update(dt, in, !rob::consumedTriangle()); }
            if (crew::downedNear(P.x, P.z)) { in.pressed &= ~B_TRIANGLE; in.held &= ~B_TRIANGLE; }
            if (!hands && !wheels::active() && (board.kind == BD_NONE || board.kind == BD_OUT) && !rob::controlsLocked() && !act::frozen() && !act::modal() && !ui::active() && !act::riding()) {   // stop time
                static TapHold sq; const int q = sq.step((in.pressed & B_SQUARE) != 0, (in.held & B_SQUARE) != 0, dt, 0.24f);   // SQUARE: a tap reloads, holding it stops time for the weapons
                if ((in.pressed & B_RIGHT) && (in.held & B_L) && P.car < 0) { const float f = cameraYaw(), m = in.rx * in.rx + in.ry * in.ry; if (crew::sendAt() < 0) { hard.on = false; P.aimT = 0; } crew::point(m > 0.12f ? atan2f(cosf(f) * -in.rx - sinf(f) * in.ry, sinf(f) * in.rx - cosf(f) * in.ry) : P.h); in.pressed = 0; }
                else if (in.pressed & B_RIGHT) { if (!spot::accept()) wheels::openCrew(); in.pressed = 0; } else if (q == 2) { wheels::openWeapons(); in.pressed = 0; }
                else if (q == 1) {   // a tap: reload. Twice, or with a sword out: swap to the other one
                    static float tapAt = -9; const int w = weapons::inv.cur, o = wheels::other(); const bool gun = weapons::isGun(w) || weapons::kind(w) == weapons::K_THROW, twice = clock_ - tapAt < 0.42f; tapAt = clock_;
                    if (P.car < 0 && o >= 0 && (!gun || twice) && P.downT <= 0) { tapAt = -9; wheels::takeOut(o); hud::ammoPoke(); }
                    else if (!weapons::reload()) { hud::ammoPoke(); if (weapons::isGun(w) && !weapons::inv.reW) audio::ui(4); }
                }
            }
            bool actUsed; { PROF_SCOPE(P_ACT); actUsed = act::update(dt, in); town::update(dt); }
            if (actUsed) { in.pressed &= ~B_TRIANGLE; in.held &= ~B_TRIANGLE; }
            if (act::frozen()) { in.lx = in.ly = in.rx = in.ry = 0; in.pressed &= ~(B_R | B_L); in.held &= ~(B_R | B_L); }
        }
        if (hands) in = raw;
        { PROF_SCOPE(P_PLAYER); updatePlayer(in, dt); } walkin::place(dt); if (!menu) spot::update(dt);
        { PROF_SCOPE(P_PEDS); peds::update(dt); }
        { PROF_SCOPE(P_POLICE); police::update(dt); }
        { PROF_SCOPE(P_FX); fx::update(dt); gas::update(dt); }
        weapons::hands(P.downT <= 0 && P.rollT <= 0 && !board.kind && !P.hold && !wires::on() && smashT <= 0 && !sneak::busy() && gameState == ST_PLAY && !P.hide);
        { PROF_SCOPE(P_WEAPONS); weapons::update(dt); arms::update(dt); }
        if (!menu) { texts::update(dt); PROF_SCOPE(P_ECON); econ::update(dt); prop::update(dt); police::updateAir(dt); }
        if (ui::waypoint && fabsf(P.x - ui::wpX) < 18 && fabsf(P.z - ui::wpZ) < 18) { ui::waypoint = false; showPopup("ARRIVED"); audio::waypoint(2); }
        if (gameState == ST_PLAY) {
            if (P.health <= 0 && kirby::nineLives()) { if (P.car >= 0 && cars[P.car].wrecked) exitCar(); }
            if (P.health <= 0) { gameState = ST_WASTED; stateT = 0; P.health = 0; if (P.car >= 0) exitCar(); P.downT = 5; }
            else if (P.bustT > 1.3f) { gameState = ST_BUSTED; stateT = 0; if (P.car >= 0) { bustCarId = cars[P.car].id; exitCar(); } }
        }
        { static int sndState = ST_PLAY; if (gameState != sndState) { if (gameState == ST_WASTED) audio::wasted(); else if (gameState == ST_BUSTED) audio::busted(); sndState = gameState; } }
        cine::update(dt, in, menu || P.aimT > 0 || rob::active()); if (P.car < 0) P.hide = false; else P.crouch = P.dip = false;
        updateCamera(dt);
        audio::update();
        { PROF_SCOPE(P_STREAM); double ts0 = plat_time(); if (gameState != ST_PLAY) { const V2 to = takenTo(gameState == ST_BUSTED); world::expect(to.x, to.z); } if (trMode == 1) world::ahead(P.x, P.z, 0.003); else world::stream(camX, camZ, false); double ts1 = plat_time(); spawnCars(); double ts2 = plat_time(); lgStream = (ts1 - ts0) * 1000; lgSpawn = (ts2 - ts1) * 1000; }
        prof::frame();
        int d = world::districtAt(P.x, P.z);
        if (d != lastDistrict && d >= 0) { lastDistrict = d; snprintf(popup, sizeof popup, "%s", world::districtName(d)); districtT = 3.5f; }

        if (prof::on()) prof::add(prof::P_UPDATE, plat_time() - tFrame0);   // whole sim step, before any GL
        float night = nightFactor();
        glClearColor(0.1f, 0.12f, 0.2f, 1);
        weather::clearColor();
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        double tRender0 = plat_time();
        if (stage::active() || club::active() || ((comic::active() || farm::active() || mart::full() || ui::covers()) && trMode == 0)) {   // these fill the screen: the city behind them needn't be drawn
            cull::off(); hudClear = true; ledger::update(); ui::draw(); act::drawModal(); if (getenv("SF_PERF")) { glFinish(); perfR += plat_time() - tRender0; perfD += perfDraws; perfT += perfTris; if (++perfN == 150) { printf("PERF full-screen %.2fms draws %ld tris %ld\n", perfR / perfN * 1000, perfD / perfN, perfT / perfN); perfU = perfR = perfMax = 0; perfD = perfT = 0; perfN = 0; } }
            plat_swap(); continue;
        }
        wayTick(); static const bool gprof = getenv("SF_GPROF") != nullptr; static double gph[12]; static int gpn = 0; double gpt = tRender0;
        static const bool gtris = getenv("SF_GTRIS") != nullptr; static long gt0 = 0, gd0 = 0; auto GP = [&](int i) { if (gtris) { endBatch(); beginBatch(); if (frameNo % 60 == 0) printf("GTRIS %d: %ld tris %ld draws\n", i, perfTris - gt0, perfDraws - gd0); gt0 = perfTris; gd0 = perfDraws; } if (!gprof) return; glFinish(); double t = plat_time(); gph[i] += t - gpt; gpt = t; };
        V3 eye; M4 view = viewMatrix(eye); hudEye = eye;
        setup3D(view);
        weather::fogBegin(eye, P.x, P.y, P.z);
        umbra::frame(); world::setView(camX, camZ, cine::on() || walkin::on() ? 190.f : camH * 1.9f + 40);
        if (P.car < 0 || bikeUnder()) { selectModel(econ::who); models[curModel].later = true; animatePlayer(); models[curModel].later = false; } crewPass = 1; crew::draw(true); for (int i = 0; i < econ::CREW; i++) if (const Car *b = herBike(i)) { selectModel(i); models[curModel].later = true; poseRider(i, P, *b, b == bikeUnder() ? seatOf(i) : 0); models[curModel].later = false; } else if (i != econ::who) rideK[i] = 0; crewPass = 2; selectModel(econ::who); peds::build(); if (P.car < 0) { static float was = 0; const Animator &A = animr[curModel]; const float ph = A.phase; if (P.speed > 1.2f && A.stillT <= 0.05f && ((was < 0.5f) != (ph < 0.5f))) audio::step(P.speed, P.crouch); was = ph; }   // a footfall each half of the cycle
        world::draw(eye, night);
        GP(0);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
        hudView = view; rob::maskT = approach(rob::maskT, rob::maskOn ? 1.f : 0.f, animDt * 3.2f); updateDoors(animDt); if (P.dialT > 0) P.dialT -= animDt; if (P.car >= 0) { float ct, k; armPose((carAim || (P.passenger && rideAimT > 0)) && weapons::armed(weapons::inv.cur), rideLock ? atan2f(rideX - cars[P.car].x, rideZ - cars[P.car].z) : carAimH, weapons::inv.cur, weapons::reloading(ct, k) != 0, carShot, animDt); radioPose(audio::stationNow() >= 0 && radio::riding(), P.dialT, animDt); } else armPose(false, 0, 0, false, false, 1); carShot = false; { int beside = -1; if (P.car >= 0) for (int i = 0; i < econ::CREW; i++) if (i != econ::who && crew::partner(i) && crew::ridingIn(i) == cars[P.car].id) { beside = i; break; } if (P.passenger) setRiders(beside, econ::who); else setRiders(P.car >= 0 ? econ::who : -1, beside); } updateWheels(animDt, camX, camZ); world::shadowMark(1); beginBatch();   // every car's and everybody's shadow in one draw. Where the city already casts one, nothing's added
        for (auto &c : cars) { float dx = c.x - camX, dz = c.z - camZ; if (dx * dx + dz * dz < 260 * 260 && cull::sphere(c.x - 1.5f, c.y, c.z - 1.3f, 6.5f)) drawCarShadow(c); }
        for (auto &m : models) if (m.stoodN == shownN && m.headBone >= 0) { const bool me = &m == &models[econ::who]; if (me && ((P.car >= 0 && !bikeUnder()) || story::asCat())) continue; M4 q = m.stood; if (me) { q.m[12] += P.x + boardOff.x - m.stoodAt.x; q.m[14] += P.z + boardOff.z - m.stoodAt.z; } const umbra::Ground g = umbra::under(q.m[12], q.m[14], me ? 1.06f * (1 - boardIn) : 1); m.shade(q, g); umbra::touch(g, q.m[12], q.m[14], 0, 0.98f, 0.98f, 122 * clampf(1 - (q.m[13] - g.y) * 0.8f, 0, 1) * (me ? 1 - boardIn : 1)); }   // the girls, as they stood a moment ago
        if (const float wa = sneak::whistleAge(); wa < 0.75f && P.car < 0) {   // how far that carried
            VtxVec rv; const float k = hud::easeOut(wa / 0.75f), r = 1 + 10 * k, r2 = r + 0.45f; const uint8_t a = (uint8_t)(190 * (1 - k)); auto pt = [&](float ang, float q) { const float x = P.x + sinf(ang) * q, z = P.z + cosf(ang) * q; return Vtx{x, world::height(x, z) + 0.14f, z, 0, 0, 120, 214, 255, a}; };
            for (int n = 0; n < 40; n++) { const float a0 = n * PI / 20, a1 = (n + 0.7f) * PI / 20; Vtx A = pt(a0, r), B = pt(a1, r), C = pt(a1, r2), E = pt(a0, r2); for (const Vtx &v : {A, B, C, A, C, E}) rv.push_back(v); }
            drawArrays(rv.data(), (int)rv.size());
        }
        peds::drawShadows(); umbra::flush(); shownN++;
        endBatch(); world::shadowMark(-1); beginBatch();
        gas::draw(); fx::drawSkids(); fx::drawScorches(); drawWay(night);
        endBatch();
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        GP(1);
        for (auto &c : cars) { float dx = c.x - camX, dz = c.z - camZ; if (dx * dx + dz * dz < 260 * 260 && cull::sphere(c.x, c.y + 1, c.z, 6.5f)) drawCar(c); }
        drawWheels();
        s_xrayEye = eye; { static const bool hid = getenv("SF_HID") != 0; if (hid && P.car < 0 && footWay) {   // test harness: how often is there a building between you and yourself?
            static int n = 0, h = 0, run = 0, worst = 0; static float wx = 0, wz = 0; bool b = false; for (float t = 0.5f; t < 0.995f && !b; t += t > 0.9f ? 0.006f : 0.02f) b = world::blocksShot(lerpf(eye.x, P.x, t), lerpf(eye.z, P.z, t), lerpf(eye.y, P.y + 1.3f, t)); n++; h += b; run = b ? run + 1 : 0; if (run > worst) { worst = run; wx = P.x; wz = P.z; } if (n % 300 == 0) printf("HID %d of %d frames, longest %.1f s to %.1f %.1f pitch %.2f\n", h, n, worst / 30.f, wx, wz, look::pitch()); } }
        if (!cine::on() && !walkin::on()) drawPlayer(true);   // see-through silhouette first: tested against the city only, never against her own body
        peds::draw();        // people come after it: standing behind somebody isn't being behind a building
        econ::drawWorld(clock_);
        prop::drawWorld(clock_);
        weapons::drawPickups(clock_);
        jobs::drawWorld(clock_);
        act::drawWorld(clock_);
        police::drawAir(clock_, night);
        rob::drawWorld(clock_); town::draw(clock_);
        GP(2);
        bool lockOn = lockPed >= 0 && lockPed < (int)peds::list.size(), rideOn = (P.passenger || carAim) && P.car >= 0 && rideLock;
        if (carAim && P.car >= 0) {   // where the gun's pointing: a dashed line out of the car
            const Car &c = cars[P.car]; const float h = rideOn ? atan2f(rideX - c.x, rideZ - c.z) : carAimH, far_ = rideOn ? sqrtf((rideX - c.x) * (rideX - c.x) + (rideZ - c.z) * (rideZ - c.z)) - rideR : 26, sx = sinf(h), sz = cosf(h), y = c.y + 0.9f; static VtxVec L; L.clear();
            for (float d = 2.6f + fmodf(clock_ * 5, 2.f); d < far_; d += 2) { const float e = std::min(d + 1.1f, far_), w = 0.13f; const uint8_t a = (uint8_t)(rideOn ? 230 : 230 * (1 - d / 28)), g = rideOn ? 60 : 255; V3 p[4] = {{c.x + sx * d + sz * w, y, c.z + sz * d - sx * w}, {c.x + sx * e + sz * w, y, c.z + sz * e - sx * w}, {c.x + sx * e - sz * w, y, c.z + sz * e + sx * w}, {c.x + sx * d - sz * w, y, c.z + sz * d + sx * w}}; for (int k : {0, 1, 2, 0, 2, 3}) L.push_back({p[k].x, p[k].y, p[k].z, 0, 0, 255, g, g, a}); }
            if (!L.empty()) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); drawArrays(L.data(), (int)L.size()); glDepthMask(GL_TRUE); glDisable(GL_BLEND); }
        }
        if (lockOn || rideOn) {   // lock-on ring (on foot, or riding shotgun): closes and turns gold as you settle on them
            struct { float x, z; } t = {rideOn ? rideX : peds::list[lockPed].x, rideOn ? rideZ : peds::list[lockPed].z};
            float y = world::height(t.x, t.z) + 0.3f, f = rideOn ? 0 : weapons::focus, sc = rideOn ? rideR / 1.5f : 1.35f - 0.55f * f; const bool sharp = f > 0.95f && weapons::inv.cur == weapons::W_PISTOL;
            VtxVec ring;
            for (int i = 0; i < 20; i++) {
                float a0 = i * PI / 10, a1 = (i + 1) * PI / 10, r0 = 1.4f * sc, r1 = 1.75f * sc;
                V3 p[4] = {{t.x + cosf(a0) * r0, y, t.z + sinf(a0) * r0}, {t.x + cosf(a0) * r1, y, t.z + sinf(a0) * r1},
                           {t.x + cosf(a1) * r1, y, t.z + sinf(a1) * r1}, {t.x + cosf(a1) * r0, y, t.z + sinf(a1) * r0}};
                int o[6] = {0, 1, 2, 0, 2, 3};
                for (int k : o) ring.push_back({p[k].x, p[k].y, p[k].z, 0, 0, 255, (uint8_t)(sharp ? 205 : 60), (uint8_t)(sharp ? 50 : 60), 220});
            }
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
            drawArrays(ring.data(), (int)ring.size());
            glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        }
        drawPlayer(false);
        for (int i = 0; i < econ::CREW; i++) if (const Car *b = herBike(i)) drawRider(i, *b);
        crew::draw(); crewPass = 0; selectModel(econ::who);
        GP(3);
        world::shadowMark(0); weather::drawWorld(view);
        GP(4);
        // time-of-day grade: multiply the whole frame
        RGB amb = ambient();
        amb = weather::grade(amb); weather::afterGrade();
        if (weather::drawGrade(view, minutes / 60.f)) setup3D(view);   // sun, shade, gradient + vignette multiply
        castLights(night); world::drawNight(night); drawWayGlow();
        drawCarLights(night);
        GP(5);
        {
            V3 r = {view.m[0], view.m[4], view.m[8]}, u = {view.m[1], view.m[5], view.m[9]};
            fx::dark = clampf(night, 0, 1); fx::draw(r, u); wham::draw(r, u);
            weapons::draw(); arms::drawWorld(); wham::drawWorld(); tread::drawWorld();
            fx::drawSirens(clock_);
            traffic::drawSignals(camX, camZ); town::drawNight(night, clock_);
        }
        GP(6);
        weather::drawHaze(view, amb);
        GP(7);
        cull::off();
        hudClear = ui::active() || wheels::active() || act::modal(); ledger::update();
        if (story::upHigh()) { begin2D(); story::backdrop(); end2D(); }
        if (walkin::on()) { drawWords(dt); begin2D(); walkin::hud(); end2D(); } else if (cine::letterbox() > 0.01f && !hudClear && !hideHUD) { begin2D(); cine::hud(); spot::hud(); end2D(); texts::draw(dt); rideme::hud(dt); } else if (!hideHUD && !hudClear) { drawWords(dt); controls::glyphs(true); drawHUD(dt); town::hud(dt); HP(7); if (playing()) { crew::drawHUD(); texts::draw(dt); rideme::hud(dt); } HP(8);   // (nothing over WASTED and BUSTED: messages wait)
        controls::glyphs(false); }
        ui::draw(); wheels::draw(realDt); drawTransit(); if (prop::savedT > 0) { begin2D(); drawSaved(); end2D(); }
        HP(9);
        act::drawModal();
        GP(8);
        if (getenv("SF_PERF")) {   // frame profile: update vs render (render waits for the GPU so it's honest)
            glFinish(); double tEnd = plat_time();
            perfU += tRender0 - tFrame0; perfR += tEnd - tRender0; perfMax = std::max(perfMax, tEnd - tFrame0); perfD += perfDraws; perfT += perfTris;
            if (++perfN == 150) {
                printf("PERF update %.2fms render %.2fms worst %.1fms draws %ld tris %ld peds %d cars %d vbo %.1fMB\n", perfU / perfN * 1000, perfR / perfN * 1000, perfMax * 1000, perfD / perfN, perfT / perfN, (int)peds::list.size(), (int)cars.size(), vboBytes / 1048576.f);
                perfU = perfR = perfMax = 0; perfD = perfT = 0; perfN = 0;
            }
        }
        if (gprof && gpn == 149) { const char *hn[10] = {"edges","weapon+bags","radar","vitals","wanted","clock+money+popups","jobs/act/rob","rest","crewhud","ui"}; printf("HPROF"); for (int i = 0; i < 10; i++) { printf(" %s %.2f", hn[i], hph[i] / 150 * 1000); hph[i] = 0; } printf("\n"); }
        if (gprof && ++gpn == 150) { const char *nm[9] = {"world","shadows","peds+props","cars+player","weather","grade+night","fx","haze","hud"}; printf("GPROF"); for (int i = 0; i < 9; i++) { printf(" %s %.2f", nm[i], gph[i] / gpn * 1000); gph[i] = 0; } printf("\n"); gpn = 0; }
#ifndef __vita__
        {   // test harness: things that ought never to be so, if they go on for two seconds
            static const bool chk = getenv("SF_CHECK") != 0; static int n[8]; static const char *W[8] = {"in a wall", "in the water", "off the ground", "health", "money", "car in a wall", "car off the map", "nobody home"}; if (chk && gameState == ST_PLAY && !menu) {
                const bool foot = P.car < 0 && !P.passenger && !act::riding(); const Car *c = P.car >= 0 ? &cars[P.car] : 0; const float g = world::height(P.x, P.z);
                const bool bad[8] = {foot && world::blocksShot(P.x, P.z, P.y + 1.f), foot && world::isWater(P.x, P.z), foot && fabsf(P.y - g) > 3.5f, P.health > jobs::maxHealth() + 0.5f || !(P.health > -1e6f), money < 0 || wallet::bank < 0, c && world::blocksShot(c->x, c->z, c->y + 1.f), c && (c->x < 5 || c->z < 5 || c->x > world::SIZE - 5 || c->z > world::SIZE - 5 || fabsf(c->y - world::height(c->x, c->z)) > 40), false};
                for (int i = 0; i < 8; i++) { n[i] = bad[i] ? n[i] + 1 : 0; if (n[i] == 60) printf("CHECK %s at %.1f %.1f %.1f (ground %.1f) car %d health %.0f money %d bank %d\n", W[i], P.x, P.y, P.z, g, c ? c->type : -1, P.health, money, wallet::bank); }
            } }
        { static const bool fl = getenv("SF_FRAMELOG") != 0; if (fl) { static double was = 0; static int n = 0; timespec q; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &q); const double now_ = q.tv_sec + q.tv_nsec * 1e-9; if (++n % 30 == 0) { if (was > 0) printf("FRAME %d %.3f pos %.0f %.0f cars %d stars %d gps %d\n", n, (now_ - was) / 30 * 1000, P.x, P.z, (int)cars.size(), police::stars(), gpsRuns); was = now_; } } }
#endif
        {   // test harness: how even the frames are
            static const bool spike = getenv("SF_SPIKE") != 0; static std::vector<float> ft; static double slow[4]; static int fn = 0;
            if (spike) { double a = plat_time(); ft.push_back((float)(a - tFrame0) * 1000); if (++fn == 560) world::spikeReset(); if (fn > 560 && fn < 1440) { static float worst = 0; if (ft.back() > worst) { worst = ft.back(); slow[0] = fn; slow[1] = lgStream; slow[2] = lgSpawn; } }
                if (fn == 1440) { std::vector<float> v(ft.begin() + 560, ft.end()); std::sort(v.begin(), v.end()); printf("SPIKE frames median %.2f p95 %.2f p99 %.2f max %.2f (frame %.0f, streaming %.2f, traffic %.2f)\n", v[v.size() / 2], v[v.size() * 95 / 100], v[v.size() * 99 / 100], v.back(), slow[0], slow[1], slow[2]); world::spikeReport(); } }
        }
        { const double a = plat_time(); plat_swap(); lgPart[0] = tRender0 - tFrame0; lgPart[1] = a - tRender0; lgPart[2] = plat_time() - a; }
    }
    world::halt(); fetch::halt();   // desktop only: let the other threads put their tools down before the shop's taken apart
    return 0;
}

namespace econ { void forceMail(); }
void forceMailHook() { econ::forceMail(); }
