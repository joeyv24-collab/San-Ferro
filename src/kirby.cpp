// Kirby. A cat. Goes where you go, and takes it personally when somebody has a go at you.
// She's worth more than the rest of the crew put together: a pounce is a kill, a shield's a scratching post, a roof's a small hop, a helicopter's a bird.
// Somebody holds the car door for her. If there isn't time she bolts, does whatever she does, and finds you later. She's never in a car that's about to stop being one.
// NOTHING HURTS HER. There's no health, no hit box, nothing to add one to. Nine lives, and she only ever lends them out.
#include "taxi.h"
#include "act.h"
#include "web.h"
#include "town_art.h"
#include "audio.h"
#include "hud.h"

namespace kirby {
static bool cellIsWater() { return P.car < 0 && world::cellAt(P.x, P.z) == world::C_WATER; }
using town::Art; static float rnd() { return (rand() & 1023) / 1023.f; }
enum { HEEL, LEAP, COMING, INSIDE, BOLT, AWAY }; enum { AT_PED, AT_SEAT, AT_HELI, AT_CAR, AT_HOME, AT_ROAD }; enum { PO_AUTO, PO_SIT, PO_LOAF, PO_BELLY, PO_RUN, PO_WALK, PO_LEAP, PO_SWIPE, PO_IDLE };
static struct { bool out = false; float x = 0, y = 0, z = 0, h = 0, sp = 0, ph = 0, turn = 0; int st = HEEL, mode = 0; uint32_t key = 0; float t = 0, dur = 1, sx = 0, sy = 0, sz = 0, arc = 1, pitch = 0; int chain = 0; float cd = 0, carCd = 0, zoom = 0, still = 0, petT = 0, petOk = 0, swipeT = 9, side = 1, heliT = 0, heliCd = 0, swatCd = 0, guard = 0, jing = 0, gift = 200, blink = 0, look = 0, lookT = 0, stuck = 0, door = 1, wait = 0, awayT = 0, helpT = 0, outAt = 0; uint32_t car = 0, left = 0; bool small = false; float gx = 0, gz = 0; } K;
static int lives_ = 9; static float lifeCd = 0, lostT = 0; static int forced = PO_AUTO; static bool frozen = false; static const float SIZE = 1.62f;
struct Claw { V3 p; float t, tilt, s; }; static std::vector<Claw> claws; struct Pt { V3 p; float t; }; static std::vector<Pt> trail; struct Heart { V3 p; float t; }; static std::vector<Heart> hearts;
int lives() { return lives_; } void setLives(int n) { lives_ = std::max(0, std::min(9, n)); K = {}; claws.clear(); trail.clear(); hearts.clear(); lifeCd = 0; } bool out() { return K.out; }
void rested() { if (lives_ < 9) showPopup("KIRBY HAD A SNACK AND A NAP. NINE LIVES TO LEND"); lives_ = 9; K.out = false; }
void treat() { K.zoom = 25; lives_ = 9; K.cd = 0; audio::cat(1, P.x, P.z); showPopup("SHE'S HAD A TREAT. STAND BACK"); }
// ---------------------------------------------------------------- how she's put together, and how she moves
#include "kirbyrig.inc"
struct Fade { Pz from, cur; int kind = -1; float t0 = 0, len = 0.18f; };
static float gait(float sp) { return sp < 0.1f ? 0 : sp < 2.6f ? sp / (0.55f * (1 + 0.35f * sp)) : sp / (1.8f * (1 + 0.09f * (sp - 2.6f))); }   // strides a second, so her paws stay where she put them
static Pz posed(Fade &f, int kind, float t) {
    const float r = t - floorf(t / 12) * 12; auto cyc = [&](float s) { return r / s - floorf(r / s); }; Pz p;
    switch (kind) {
    case PO_SIT: p = sit_(cyc(4), K.look * 48); break; case PO_LOAF: p = loaf_(cyc(3)); break; case PO_BELLY: p = belly_(cyc(3)); break; case PO_LEAP: p = leap_(K.st == LEAP ? K.t / std::max(K.dur, 0.05f) : 0.4f, K.pitch); break; case PO_SWIPE: p = swipe_(K.swipeT / 0.16f, K.side > 0); break;
    case PO_WALK: p = walk_(K.ph); break; case PO_RUN: p = run_(K.ph, clampf(K.sp / 9, 0.5f, 1.12f)); break; default: p = idle_(cyc(4)); p.yaw += K.look * 38; }
    if (kind != f.kind) { f.len = f.kind < 0 || kind == PO_SWIPE ? 0.05f : kind == PO_LEAP || f.kind == PO_LEAP ? 0.09f : kind == PO_BELLY || f.kind == PO_BELLY ? 0.42f : kind == PO_SIT || kind == PO_LOAF || f.kind == PO_LOAF ? 0.34f : 0.16f; f.from = f.kind < 0 ? p : f.cur; f.t0 = t; f.kind = kind; }
    const float w = t < f.t0 ? 1 : clampf((t - f.t0) / f.len, 0, 1); return f.cur = w >= 1 ? p : mix_(f.from, p, sm_(w));
}
// ---------------------------------------------------------------- who she's after
static bool foul(const Ped &p) { if (p.state == PED_DOWN || p.state == PED_DEAD || p.state == PED_HELD) return false; return (p.state == PED_FIGHT && !p.sleepy) || (p.gang >= 0 && p.alert && p.state == PED_GANG) || (p.cop && p.state == PED_COP_CHASE && police::stars() >= 2); }
static Ped *who(uint32_t key) { for (auto &p : peds::list) if ((uint32_t)p.look == key && p.state != PED_DEAD) return &p; return 0; }
static Ped *pick(float r) {
    Ped *b = 0; float bs = 1e9f; for (auto &p : peds::list) { if (!foul(p)) continue; const bool roof = p.foe == 3 && p.roofY > 0; const float d = hypotf(p.x - P.x, p.z - P.z); if (d > (roof ? 34.f : r) || fabsf(p.y - P.y) > (roof ? 22.f : 6.f)) continue; const float s = hypotf(p.x - K.x, p.z - K.z) * 0.5f + d - (p.windT > 0 ? 6 : 0) - (roof ? 9 : 0) - (p.foe == 2 ? 3 : 0); if (s < bs) { bs = s; b = &p; } } return b;
}
static bool fits(const Car &c) { return !c.wrecked && !isBoat(c.type) && c.type != CAR_TRAM && c.health > 25 && c.burnT <= 0; }
static void bySide(const Car &c, float s, float &x, float &z) { const float o = s * (CAR_TYPES[c.type].wid / 2 + 1.0f); x = c.x + cosf(c.h) * o - sinf(c.h) * 0.4f; z = c.z - sinf(c.h) * o - cosf(c.h) * 0.4f; }
static bool calm() { if (police::stars() > 0 || pit::on()) return false; for (auto &p : peds::list) if (foul(p) && hypotf(p.x - P.x, p.z - P.z) < 24) return false; return true; }
static bool bolted = false; static void bolt() { K.st = BOLT; K.t = 0; K.sp = 14; K.h = atan2f(K.x - P.x, K.z - P.z); if (!bolted || rnd() < 0.3f) showPopup("KIRBY'LL CATCH YOU UP"); bolted = true; audio::cat(1, K.x, K.z); }
static void heelSpot(float &x, float &z) { x = P.x - sinf(P.h) * 1.7f + cosf(P.h) * 1.5f; z = P.z - cosf(P.h) * 1.7f - sinf(P.h) * 1.5f; }
static bool aim(float &x, float &y, float &z) {
    if (K.mode == AT_PED) { Ped *p = who(K.key); if (!p) return false; x = p->x; z = p->z; y = p->y + 1.0f; return true; } if (K.mode == AT_SEAT) { Car *c = carById(K.car); if (!c || c->wrecked) return false; x = c->x; z = c->z; y = c->y + 0.55f; return true; }
    if (K.mode == AT_ROAD) { x = K.gx; z = K.gz; y = world::height(x, z); return true; } if (K.mode == AT_HELI) return police::heliAt(x, y, z); if (K.mode == AT_CAR) { Car *c = carById(K.key); if (!c || c->wrecked) return false; x = c->x + sinf(c->h) * 1.2f; z = c->z + cosf(c->h) * 1.2f; y = c->y + 1.2f; return true; } heelSpot(x, z); y = world::height(x, z); return true;
}
static void leap(int mode, uint32_t key) {
    K.mode = mode; K.key = key; float x, y, z; if (!aim(x, y, z)) return; K.st = LEAP; K.t = 0; K.sx = K.x; K.sy = K.y; K.sz = K.z; const float d = sqrtf((x - K.x) * (x - K.x) + (z - K.z) * (z - K.z) + (y - K.y) * (y - K.y)); K.dur = mode == AT_HELI ? 0.75f : clampf(d / 36, 0.13f, 0.60f); K.arc = 0.7f + d * 0.10f + (mode == AT_HELI ? 3 : 0); if (mode == AT_PED || mode >= AT_HELI) audio::cat(mode >= AT_HOME ? 3 : rnd() < 0.5f ? 1 : 2, K.x, K.z);
}
static void slash(V3 p, float s = 1) { claws.push_back({p, 0, (rnd() - 0.5f) * 1.2f + (K.side > 0 ? 0.7f : -0.7f), s}); K.side = -K.side; K.swipeT = 0; audio::blade(1, p.x, p.z, 1.25f); }
static void maul(Ped &p) {
    const float dx = p.x - K.sx, dz = p.z - K.sz, l = sqrtf(dx * dx + dz * dz) + 0.1f; slash({p.x, p.y + 1.7f, p.z}, p.big > 1.1f ? 1.5f : 1); fx::gore({p.x, p.y + 1.7f, p.z}, dx / l, dz / l); shakeCamera(0.10f);
    if (p.foe == 2 && p.shieldT <= 0) { p.shieldT = 4; peds::flingPed(p, dx / l * 4, dz / l * 4, 2.2f, false); fx::sparks({p.x, p.y + 1.8f, p.z}); audio::blade(2, p.x, p.z); arms::onDown(p.x, p.z); return; }
    if (p.big > 1.1f) { p.hp -= 75; p.lastHp = p.hp; p.stunT = 0.9f; p.hitT = 0.4f; if (p.hp > 0) return; }
    p.hp = p.lastHp = 0; p.roofY = 0; if (rnd() < 0.4f) wallet::dropCash(p.x, p.z, 8 + rand() % 40); fx::splat(p.x, p.z, 1.3f); peds::flingPed(p, dx / l * 6, dz / l * 6, 3.2f, true); arms::onDown(p.x, p.z);
}
static void lands() {
    if (K.mode == AT_PED) { if (Ped *p = who(K.key)) maul(*p); const int most = K.zoom > 0 ? 99 : 3; if (++K.chain < most) if (Ped *n = pick(K.zoom > 0 ? 19.f : 13.f)) { leap(AT_PED, (uint32_t)n->look); return; } K.chain = 0; K.cd = K.zoom > 0 ? 0.15f : P.health < 35 ? 1.2f : 3.2f; if (P.car >= 0) bolt(); else if (K.y > world::height(K.x, K.z) + 2.5f || hypotf(K.x - P.x, K.z - P.z) > 9) leap(AT_HOME, 0); else K.st = HEEL; return; }
    if (K.mode == AT_HELI) { slash({K.x, K.y, K.z}, 3.2f); police::clawHeli(); showPopup("KIRBY GOT THE HELICOPTER"); hitPause(0.25f); if (P.car < 0) leap(AT_HOME, 0); else { K.gx = K.x + (rnd() - 0.5f) * 20; K.gz = K.z + (rnd() - 0.5f) * 20; leap(AT_ROAD, 0); } K.dur = 0.8f; return; }
    if (K.mode == AT_CAR) { if (Car *c = carById(K.key)) { slash({c->x + sinf(c->h) * 1.4f, c->y + 1.5f, c->z + cosf(c->h) * 1.4f}, 1.7f); damageCar(*c, K.zoom > 0 ? 70.f : 48.f); addDent(*c, c->x + sinf(c->h) * 2.6f, c->z + cosf(c->h) * 2.6f, 18); c->gunT = 6; const float s = rnd() < 0.5f ? 1 : -1, cs = cosf(c->h), sn = sinf(c->h); c->vx = c->vx * 0.45f + cs * 9 * s; c->vz = c->vz * 0.45f - sn * 9 * s; c->h = wrapAngle(c->h + 0.55f * s); for (int i = 0; i < 4; i++) fx::sparks({c->x, c->y + 1.2f, c->z}); audio::blade(2, c->x, c->z, 0.9f); shakeCamera(0.2f); K.gx = c->x + cosf(c->h) * 11; K.gz = c->z - sinf(c->h) * 11; } leap(AT_ROAD, 0); return; }
    if (K.mode == AT_SEAT) { K.st = INSIDE; K.outAt = 2.5f; audio::cat(3, K.x, K.z); return; } if (K.mode == AT_ROAD && P.car >= 0) { bolt(); return; } K.small = false; K.st = HEEL; K.sp = 3;
}
bool nineLives() {   // the last bullet turns out to have been one of hers
    if (lives_ <= 0 || lifeCd > 0 || frozen || !playing() || cellIsWater()) return false; lives_--; lifeCd = 50; lostT = 3.2f; P.health = 60; P.downT = 0; P.bustT = 0; P.stagger = 0; char b[64]; if (lives_) snprintf(b, sizeof b, "KIRBY LENT YOU A LIFE. %d LEFT TO LEND", lives_); else snprintf(b, sizeof b, "NO MORE LOANS TILL SHE'S HAD A SNACK AND A NAP"); showPopup(b); audio::cat(1, P.x, P.z); hitPause(0.35f); shakeCamera(0.7f); K.zoom = std::max(K.zoom, 6.f); K.cd = 0;
    for (auto &p : peds::list) if (foul(p) && !(p.foe == 3 && p.roofY > 0)) { const float dx = p.x - P.x, dz = p.z - P.z, d = hypotf(dx, dz); if (d < 10) { slash({p.x, p.y + 1.7f, p.z}); peds::flingPed(p, dx / (d + 0.2f) * 8, dz / (d + 0.2f) * 8, 4, false); } } for (int i = 0; i < 5; i++) hearts.push_back({{P.x + (rnd() - 0.5f) * 1.6f, P.y + 2.2f + rnd(), P.z + (rnd() - 0.5f) * 1.6f}, -i * 0.08f}); return true;
}
// ---------------------------------------------------------------- her day
static bool quiet() { if (P.car >= 0 || P.speed > 0.4f || police::stars() > 0 || pit::on() || !playing() || act::modal()) return false; for (auto &c : cars) if (!c.wrecked && hypotf(c.x - P.x, c.z - P.z) < 5.5f) return false; return prop::atHouse(P.x, P.z) < 0 && prop::atGarage(P.x, P.z) < 0 && !prop::atDealership(P.x, P.z) && econ::nearDealer(P.x, P.z, 4) < 0; }
static void presents(float dt) {
    if (P.car >= 0 || police::stars() > 0 || pit::on() || rob::active()) return; if ((K.gift -= dt) > 0) return; K.gift = 260 + rnd() * 200; const float x = K.x + sinf(K.h) * 0.8f, z = K.z + cosf(K.h) * 0.8f; const int k = rand() % 4;
    if (k == 0) { wallet::dropCash(x, z, 40 + rand() % 90); showPopup("KIRBY BROUGHT YOU A PIGEON. IT HAD MONEY ON IT"); } else if (k == 1) { weapons::spawnPickup(x, z, weapons::W_PISTOL, 24, 0); showPopup("KIRBY FOUND THIS. DON'T ASK WHO SHE FOUND IT ON"); } else if (k == 2) { weapons::spawnPickup(x, z, weapons::PICK_HEALTH, 1, 0); showPopup("KIRBY THINKS YOU LOOK TIRED"); } else { weapons::spawnPickup(x, z, weapons::W_GRENADE, 2, 0); showPopup("KIRBY'S BROUGHT YOU SOMETHING. DON'T PULL ON IT"); } audio::cat(3, x, z);
}
void update(float dt) {
    if (dt <= 0) return; if (lifeCd > 0) lifeCd -= dt; if (lostT > 0) lostT -= dt; for (size_t i = 0; i < claws.size();) if ((claws[i].t += dt) > 0.26f) claws.erase(claws.begin() + i); else i++; for (size_t i = 0; i < hearts.size();) if ((hearts[i].t += dt) > 1.3f) hearts.erase(hearts.begin() + i); else i++; for (size_t i = 0; i < trail.size();) if ((trail[i].t += dt) > 0.30f) trail.erase(trail.begin() + i); else i++;
    setCat(false); if (frozen) return; if (!playing() || rob::inActiveRoom(P.x, P.z) || home::active() || cellIsWater()) { K.out = false; return; }
    const bool car = P.car >= 0; if (!K.out) { K.out = true; K.small = false; trail.clear(); K.chain = 0; if (car) { K.car = cars[P.car].id; K.st = fits(cars[P.car]) ? INSIDE : AWAY; K.awayT = 0; } else { K.st = HEEL; heelSpot(K.x, K.z); K.y = world::height(K.x, K.z); K.h = P.h; K.sp = 0; } }
    if ((K.st == HEEL || K.st == COMING) && hypotf(K.x - P.x, K.z - P.z) > 60) { K.st = AWAY; K.awayT = 0; }
    for (float *q : {&K.cd, &K.carCd, &K.heliCd, &K.swatCd, &K.guard, &K.jing}) if (*q > 0) *q -= dt; if (K.zoom > 0) K.zoom -= dt; K.swipeT += dt; K.blink = 0; if ((K.lookT -= dt) <= 0) { K.lookT = 1 + rnd() * 2.6f; K.turn = (rnd() - 0.5f) * 1.6f; } K.look = lerpf(K.look, K.turn, clampf(5 * dt, 0, 1));
    { static int was = 0; const int s = arms::spree(); if (s >= 15 && s / 15 > was / 15) { K.zoom = 7; showPopup("KIRBY'S GOT THE ZOOMIES"); audio::cat(1, K.x, K.z); } was = s; }
    if (arms::swat(P.x, P.z, 6.5f, K.swatCd <= 0)) { K.swatCd = 0.5f; slash({P.x, P.y + 3.4f, P.z}, 0.9f); }   // bottles, grenades: she's got somewhere better for them to be
    K.heliT = police::heliOn() ? K.heliT + dt : 0; float hx, hy, hz; if (K.heliT > 9 && K.heliCd <= 0 && (K.st == HEEL || K.st == AWAY) && police::heliAt(hx, hy, hz) && hypotf(hx - P.x, hz - P.z) < 34) {   // it's a bird. It's a big, loud bird
        K.heliCd = 40; if (K.st == AWAY) { const float a = rnd() * 2 * PI; K.x = hx + cosf(a) * 15; K.z = hz + sinf(a) * 15; K.y = std::max(world::height(K.x, K.z), world::tallestNear(K.x, K.z, 3)); } leap(AT_HELI, 0); }
    if (K.st == LEAP) {
        float x, y, z; if (!aim(x, y, z)) { K.mode = AT_HOME; aim(x, y, z); } K.t += dt; const float u = clampf(K.t / K.dur, 0, 1), px = K.x, py = K.y, pz = K.z; K.x = lerpf(K.sx, x, u); K.z = lerpf(K.sz, z, u); K.y = lerpf(K.sy, y, u) + sinf(u * PI) * K.arc; const float dx = K.x - px, dz = K.z - pz, dy = K.y - py, h = sqrtf(dx * dx + dz * dz); if (h > 0.01f) K.h = atan2f(dx, dz); K.pitch = clampf(atan2f(dy, h + 0.05f), -1.0f, 1.1f); trail.push_back({{K.x, K.y + 0.7f, K.z}, 0}); if (u >= 1) { K.pitch = 0; lands(); } return;
    }
    if (K.st == COMING) {   // to the door, and in
        Car *c = carById(K.car); if (!c || !fits(*c) || !calm() || (K.wait += dt) > 3.2f || (!car && P.speed > 7.5f && K.wait > 1.4f)) { if (car || (c && !calm())) bolt(); else K.st = HEEL; return; }
        float dx, dz; bySide(*c, K.door, dx, dz); dx -= K.x; dz -= K.z; const float d = sqrtf(dx * dx + dz * dz); K.sp = approach(K.sp, d > 1 ? 16.f : 5.f, 60 * dt); K.h = wrapAngle(K.h + wrapAngle(atan2f(dx, dz) - K.h) * clampf(16 * dt, 0, 1)); if (d > 0.1f) { K.x += dx / d * std::min(d, K.sp * dt); K.z += dz / d * std::min(d, K.sp * dt); } float px, pz; if (d > 2 && world::collide(K.x, K.z, 0.3f, 0.6f, P.y, px, pz)) { K.x += px; K.z += pz; } K.y = world::height(K.x, K.z); K.ph += dt * gait(K.sp);
        if (d < 5) swingDoor(*c, K.door, 0.05f); if (d < 0.9f && K.wait > 0.18f) { leap(AT_SEAT, 0); K.dur = 0.24f; K.arc = 0.55f; } return;
    }
    if (K.st == BOLT) {   // no time for doors
        K.t += dt; K.sp = 19; K.x += sinf(K.h) * K.sp * dt; K.z += cosf(K.h) * K.sp * dt; float px, pz; if (world::collide(K.x, K.z, 0.35f, 0.6f, P.y, px, pz)) { K.x += px * 2; K.z += pz * 2; K.h = atan2f(px, pz) + 0.7f; } K.y = world::height(K.x, K.z); K.ph += dt * gait(K.sp); if (K.t > 2.6f || hypotf(K.x - P.x, K.z - P.z) > 42) { K.st = AWAY; K.awayT = 0; } return;
    }
    if (K.st == AWAY) {   // off somewhere. She'll turn up, usually on somebody's face
        K.awayT += dt; if (police::stars() >= 2 && K.awayT > 3) { if ((K.helpT -= dt) <= 0) { K.helpT = K.zoom > 0 ? 2.5f : 8.f; Car *b = 0; float bd = 38; for (auto &o : cars) if (o.cop && !o.wrecked && o.ai == AI_PURSUIT && o.hasDriver) { const float d = hypotf(o.x - P.x, o.z - P.z); if (d < bd) { bd = d; b = &o; } } if (b) { const float s = rnd() < 0.5f ? 1 : -1; K.x = b->x + cosf(b->h) * 13 * s + sinf(b->h) * 6; K.z = b->z - sinf(b->h) * 13 * s + cosf(b->h) * 6; K.y = world::height(K.x, K.z); leap(AT_CAR, b->id); return; } } }
        const bool stopped = !car || (fabsf(carSpeed(cars[P.car])) < 1.2f && calm() && fits(cars[P.car])); K.still = stopped ? K.still + dt : 0; if (K.still > (car ? 1.6f : 0.7f) && K.awayT > 2.2f) { const float cy = cameraYaw(), a = cy + PI + (rnd() - 0.5f) * 1.4f; float x, z; if (!world::nearestCell(P.x + sinf(a) * 21, P.z + cosf(a) * 21, world::C_WALK, 14, x, z)) { x = P.x + sinf(a) * 18; z = P.z + cosf(a) * 18; } K.x = x; K.z = z; K.y = world::height(x, z); K.h = atan2f(P.x - x, P.z - z); K.sp = 14; K.still = 0; K.small = false; audio::cat(3, P.x, P.z); if (car) { K.st = COMING; K.car = cars[P.car].id; K.door = -1; K.wait = 0; } else K.st = HEEL; } return;
    }
    if (K.st == INSIDE) {
        Car *c = carById(K.car); if (!c || c->wrecked) { K.st = AWAY; K.awayT = 0; return; } K.x = c->x; K.z = c->z; K.y = c->y + 0.5f; const bool mine = car && cars[P.car].id == K.car;
        if (!fits(*c) || fabsf(c->roll) > 0.7f || fabsf(c->pitch) > 0.9f) { if (K.left != c->id) { K.left = c->id; showPopup("KIRBY'S OUT. TAKE THE HINT"); } K.small = true; bySide(*c, -1, K.gx, K.gz); K.gx += -cosf(c->h) * 5; K.gz += sinf(c->h) * 5; leap(AT_ROAD, 0); return; }   // she always knows first
        if (mine) K.outAt = 0; else if (!car && (K.outAt -= dt) > 0) { setCat(true); return; }   // you're still doing the door
        if (!mine && !car) { K.small = true; swingDoor(*c, -1, 0.3f); K.x = c->x; K.z = c->z; leap(AT_HOME, 0); K.dur = std::max(K.dur, 0.25f); return; } if (car && !mine) { K.st = AWAY; K.awayT = 0; return; }
        if (c->bump > 9 && K.swatCd <= 0) { K.swatCd = 2; audio::cat(2, K.x, K.z); } setCat(true); return;
    }
    if (car) { K.car = cars[P.car].id; if (fits(cars[P.car]) && calm() && hypotf(K.x - P.x, K.z - P.z) < 16) { K.st = COMING; K.door = -1; K.wait = 0; } else bolt(); return; }
    if (K.guard <= 0) for (auto &p : peds::list) if (p.windT > 0 && foul(p) && hypotf(p.x - P.x, p.z - P.z) < 4.5f) { K.guard = 1.8f; K.chain = 2; leap(AT_PED, (uint32_t)p.look); return; }   // somebody's winding one up at you. Not any more
    if (K.cd <= 0) if (Ped *p = pick(K.zoom > 0 ? 19.f : 12.f)) { leap(AT_PED, (uint32_t)p->look); return; }
    float tx, tz; heelSpot(tx, tz); if (K.petT > 0) { const float l = std::max(0.1f, hypotf(K.x - P.x, K.z - P.z)); tx = P.x + (K.x - P.x) / l * 2.15f; tz = P.z + (K.z - P.z) / l * 2.15f; } else if (K.zoom > 0) { const float a = K.zoom * 5.2f, r = 3.2f + 1.3f * sinf(K.zoom * 2.3f); tx = P.x + cosf(a) * r; tz = P.z + sinf(a) * r; } const float dx = tx - K.x, dz = tz - K.z, d = sqrtf(dx * dx + dz * dz); const bool settled = P.speed < 0.4f && K.zoom <= 0 && d < 1.6f; const float want = settled ? 0 : d > 0.4f ? std::min(K.zoom > 0 ? 19.f : 15.f, d * 3.4f) : 0; K.sp += (want - K.sp) * clampf((K.zoom > 0 ? 14 : 9) * dt, 0, 1); if (K.sp < 0.15f) K.sp = 0;
    if (K.sp > 0.1f && d > 0.05f) { K.h = wrapAngle(K.h + wrapAngle(atan2f(dx, dz) - K.h) * clampf(12 * dt, 0, 1)); K.x += dx / d * K.sp * dt; K.z += dz / d * K.sp * dt; } else if (K.petT > 0 || K.still > 1.2f) K.h = wrapAngle(K.h + wrapAngle(atan2f(P.x - K.x, P.z - K.z) + (K.petT > 0 ? 0 : 0.5f) - K.h) * clampf(3 * dt, 0, 1));
    float px, pz; if (world::collide(K.x, K.z, 0.35f, 0.6f, P.y, px, pz)) { K.x += px; K.z += pz; K.stuck += dt; if (K.stuck > 1.2f && d > 4) { leap(AT_HOME, 0); K.stuck = 0; } } else K.stuck = 0; const float g = std::max(world::height(K.x, K.z), extras::rampH(K.x, K.z)); K.y = g; K.ph += dt * gait(K.sp); if (K.zoom > 0) trail.push_back({{K.x, K.y + 0.6f, K.z}, 0}); if (K.sp > 3 && K.jing <= 0) { K.jing = 1.6f + rnd() * 2.5f; audio::cat(4, K.x, K.z); }
    K.still = K.sp < 0.1f ? K.still + dt : 0; if (K.petT > 0) { if ((K.petT -= dt) <= 0) K.still = 0; if (rnd() < dt * 5) hearts.push_back({{K.x + (rnd() - 0.5f), K.y + 1.4f, K.z + (rnd() - 0.5f) * 0.6f}, 0}); if (P.speed > 1) K.petT = 0; } presents(dt);
}
void invite(uint32_t car, float side, bool taking) {   // you've gone for a car door. Is there time?
    if (!K.out || (K.st != HEEL && K.st != LEAP)) return; Car *c = carById(car); if (!c) return; if (K.st == LEAP) { if (taking || !calm()) return; K.y = world::height(K.x, K.z); } if (taking || !fits(*c) || !calm() || hypotf(K.x - c->x, K.z - c->z) > 16) { bolt(); return; } K.st = COMING; K.small = false; K.car = car; K.door = side; K.wait = 0;
}
bool coming() { return K.st == COMING || (K.st == LEAP && K.mode == AT_SEAT); } bool inside() { return K.st == INSIDE; }
static bool wanted_() {   // is there something else here TRIANGLE's more likely to be for? She'll keep
    for (auto &c : cars) { if (c.wrecked || c.type == CAR_TRAM) continue; const float d = hypotf(c.x - P.x, c.z - P.z); if (d < 5.6f || (d < 11.5f && (taxi::mine(c.id) || crew::waitingFor(c.id) >= 0))) return true; }
    return crew::partnerAt(P.x, P.z, 1.5f) >= 0 || crew::downedNear(P.x, P.z) || econ::nearDealer(P.x, P.z, 3.2f) >= 0 || prop::atHouse(P.x, P.z) >= 0 || prop::atGarage(P.x, P.z) >= 0 || prop::atDealership(P.x, P.z);
}
bool pet(const Input &in) { K.petOk = K.out && K.st == HEEL && K.still > 1.0f && K.petT <= 0 && hypotf(K.x - P.x, K.z - P.z) < 3.4f && quiet() && !wanted_() ? 1 : 0; if (!K.petOk || !(in.pressed & B_TRIANGLE)) return false; K.petT = 2.6f; K.still = 8; P.h = atan2f(K.x - P.x, K.z - P.z); audio::cat(0, K.x, K.z); if (P.health < jobs::maxHealth()) P.health = std::min(jobs::maxHealth(), P.health + 15); static int n = 0; if (++n == 1) showPopup("THIS IS THE BEST THING YOU'VE DONE ALL DAY"); return true; }
const char *prompt() { return K.petOk > 0 && K.still < 9 ? "TRIANGLE: PET KIRBY" : 0; }
// ---------------------------------------------------------------- on the screen
static void sheet(VtxVec &v, V3 a, V3 b, V3 c, V3 d, RGB k, uint8_t a0, uint8_t a1) { const Vtx q[4] = {{a.x, a.y, a.z, 0, 0, k.r, k.g, k.b, a0}, {b.x, b.y, b.z, 0, 0, k.r, k.g, k.b, a0}, {c.x, c.y, c.z, 0, 0, k.r, k.g, k.b, a1}, {d.x, d.y, d.z, 0, 0, k.r, k.g, k.b, a1}}; for (int i : {0, 1, 2, 0, 2, 3}) v.push_back(q[i]); }
void drawWorld(float t) {
    const float cy = cameraYaw(); const V3 R = {cosf(cy), 0, -sinf(cy)}, U = {-sinf(cy) * 0.72f, 0.70f, -cosf(cy) * 0.72f};
    if ((K.out && K.st != INSIDE && K.st != AWAY) || frozen) {
        int kind = K.st == LEAP ? PO_LEAP : K.petT > 0 ? PO_BELLY : K.sp > 2.6f ? PO_RUN : K.sp > 0.1f ? PO_WALK : K.still > 15 ? PO_LOAF : K.still > 0.9f ? PO_SIT : PO_IDLE; if (K.swipeT < 0.16f && K.st != LEAP) kind = PO_SWIPE; if (forced != PO_AUTO) kind = forced; static Fade fade; const Pz p = posed(fade, kind, t);
        const float u = K.st == LEAP ? clampf(K.t / K.dur, 0, 1) : 1, fit = K.st == LEAP && K.mode == AT_SEAT ? lerpf(1, 0.5f, smooth(clampf((u - 0.3f) / 0.7f, 0, 1))) : K.st == LEAP && K.small ? lerpf(0.5f, 1, smooth(clampf(u * 1.6f, 0, 1))) : 1.f; const M4 M = m4trans(K.x, K.y, K.z) * m4roty(K.h) * m4scale(SIZE * fit);
        { act::flushMarkers(); static VtxVec sh; sh.clear(); const float gy = world::height(K.x, K.z) + 0.07f, up = clampf(K.y - gy, 0, 9), k = SIZE * (1 + up * 0.05f); for (int i = 0; i < 12; i++) { const float a0 = i * PI / 6, a1 = a0 + PI / 6; auto Q = [&](float a, float m) { const float x = cosf(a) * 0.30f * k * m, z = sinf(a) * 0.62f * k * m; return V3{K.x + 0.25f + x * cosf(K.h) + z * sinf(K.h), gy, K.z + 0.2f - x * sinf(K.h) + z * cosf(K.h)}; }; sheet(sh, Q(a0, 0), Q(a1, 0), Q(a1, 1), Q(a0, 1), rgb(16, 10, 26), (uint8_t)(120 / (1 + up * 0.3f)), (uint8_t)(70 / (1 + up * 0.3f))); } glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); drawArrays(sh.data(), (int)sh.size()); glDepthMask(GL_TRUE); glDisable(GL_BLEND); }
        { const float up = cameraHeight() - K.y; show(M, p, up < 9 ? 0 : up < 19 ? 1 : 2, K.zoom > 0); }
    }
    static VtxVec v; v.clear();
    for (size_t i = 0; i + 1 < trail.size(); i++) { const V3 a = trail[i].p, b = trail[i + 1].p; const V3 d = b - a; const float l = sqrtf(dot(d, d)); if (l > 9 || l < 0.02f || trail[i].t < 0.05f) continue; V3 n = norm(cross(d, cross(R, U))); const float w0 = 0.42f * (1 - trail[i].t / 0.30f), w1 = 0.42f * (1 - trail[i + 1].t / 0.30f); sheet(v, a - n * w0, a + n * w0, b + n * w1, b - n * w1, K.zoom > 0 ? rgb(140, 255, 170) : rgb(255, 246, 226), (uint8_t)(150 * (1 - trail[i].t / 0.30f)), (uint8_t)(150 * (1 - trail[i + 1].t / 0.30f))); }
    for (auto &c : claws) for (int pass = 0; pass < 2; pass++) for (int j = -1; j <= 1; j++) {   // three lines, always three
        const float u = clampf(c.t / 0.09f, 0, 1), fade = 1 - clampf((c.t - 0.12f) / 0.14f, 0, 1), L = 1.7f * c.s, ct = cosf(c.tilt), st = sinf(c.tilt); const V3 X = R * ct + U * st, Y = U * ct - R * st; const int N = 5; for (int k = 0; k < N; k++) { const float a0 = k / (float)N * u, a1 = (k + 1) / (float)N * u; auto Q = [&](float a, float e) { const float w = (pass ? 0.085f : 0.16f) * c.s * sinf(clampf(a, 0.02f, 0.98f) * PI) + (pass ? 0 : 0.03f); return c.p + X * ((a - 0.5f) * 2 * L) + Y * (j * 0.44f * c.s + sinf(a * PI) * 0.30f * c.s + e * w); }; sheet(v, Q(a0, -1), Q(a0, 1), Q(a1, 1), Q(a1, -1), pass ? rgb(255, 255, 255) : rgb(20, 12, 28), (uint8_t)(255 * fade), (uint8_t)(255 * fade)); } }
    for (auto &h : hearts) if (h.t > 0) { const float k = std::min(1.f, h.t * 6), f = 1 - clampf((h.t - 0.8f) / 0.5f, 0, 1), s = 0.30f * k; const V3 c = h.p + V3{0, h.t * 1.3f, 0}; for (int pass = 0; pass < 2; pass++) { const float q = s * (pass ? 1 : 1.35f); const RGB col = pass ? rgb(255, 96, 140) : rgb(24, 12, 28); const uint8_t a = (uint8_t)(255 * f); const int N = 10; for (int i = 0; i < N; i++) { auto H = [&](int j) { const float t0 = j * 2 * PI / N, x = 0.95f * powf(fabsf(sinf(t0)), 3) * (sinf(t0) > 0 ? 1 : -1), y = 0.80f * cosf(t0) - 0.32f * cosf(2 * t0) - 0.12f * cosf(3 * t0); return c + R * (x * q) + U * (y * q); }; sheet(v, c, H(i), H(i + 1), c, col, a, a); } } }
    if (!v.empty()) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glDisable(GL_DEPTH_TEST); drawArrays(v.data(), (int)v.size()); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDisable(GL_BLEND); }
}
void hud() {   // only while it matters
    if (lostT <= 0) return; const float k = hud::easeOut(clampf(std::min((3.2f - lostT) * 4, lostT * 2), 0, 1)); const float w = 9 * 24 + 26, x = SCREEN_W / 2 - w / 2, y = SCREEN_H - 96 + (1 - k) * 60; hud::slant2D(x - 3, y - 3, w + 6, 40, 9, hud::INK, (uint8_t)(235 * k)); hud::slant2D(x, y, w, 34, 8, rgb(43, 35, 31), (uint8_t)(245 * k));
    for (int i = 0; i < 9; i++) { const bool on = i < lives_; const float cx = x + 25 + i * 24, cy = y + 19; const RGB c = on ? rgb(126, 224, 160) : rgb(92, 78, 70); const uint8_t a = (uint8_t)(255 * k); circle2D(cx, cy + 3, 6.2f, c, a, 12); for (int j = 0; j < 4; j++) circle2D(cx - 7.2f + j * 4.8f, cy - 4 - (j == 1 || j == 2 ? 3 : 0), 2.5f, c, a, 8); }
}
void drawAt(const M4 &M, int kind, float t, float k) { static Fade fade; show(M * m4scale(SIZE * k), posed(fade, kind, t), 1, false); }   // at home, asleep on the good chair
bool debug(const char *s) {
    float a, b; if (sscanf(s, "kpose %f %f", &a, &b) == 2) { forced = (int)a; frozen = forced != 0; if (frozen) { K.out = true; K.st = HEEL; K.x = P.x + 2.6f; K.z = P.z - 2.6f; K.y = world::height(K.x, K.z); K.h = b; K.sp = 12; K.ph = 1.0f; K.pitch = 0.35f; K.swipeT = 0.08f; } return true; } if (sscanf(s, "kphase %f", &a) == 1) { K.ph = a; return true; }
    if (sscanf(s, "zoom %f", &a) == 1) { K.zoom = a; return true; } if (sscanf(s, "lives %f", &a) == 1) { lives_ = (int)a; lifeCd = 0; return true; } if (!strcmp(s, "nokirby")) { frozen = true; K.out = false; return true; }
    if (!strcmp(s, "kstat")) { printf("KIRBY out %d st %d at %.1f y %.1f cd %.1f zoom %.1f lives %d still %.1f pet %d heli %.1f model %d\n", K.out, K.st, hypotf(K.x - P.x, K.z - P.z), K.y - P.y, K.cd, K.zoom, lives_, K.still, (int)K.petOk, K.heliT, model() ? (int)(mBase.size() + mEye.size()) / 3 : 0); fflush(stdout); return true; } return false;
}
}
