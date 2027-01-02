// Things she can do with her body that aren't walking, shooting or hitting: take hold of somebody from behind, go over a bonnet, put a shoulder
// through a crowd, leave a car that hasn't stopped.
//
// The grab. Get down (CIRCLE), come up behind somebody who hasn't noticed, TRIANGLE. Now they're yours for as long as your grip holds:
//   TRIANGLE  squeeze: they go to sleep, quietly, and stay asleep a good while
//   SQUARE    go through their pockets
//   R         shove them (or shoot past their ear, if there's a gun in your hand; L shoves then)
//   CIRCLE    let go
// Nobody shoots at you through a person, for a while. Office workers hold still; coppers, gangsters and hard nuts are working at your arm the whole time.
#include "game.h"
#include "hud.h"
#include "audio.h"
#include "world.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

namespace moves {
enum { NONE, REACH, HOLD, SLEEP, FRISK }; static int st = NONE; static float T = 0, grip = 1, waitT = 0, lineCool = 0; static int who_ = 0; static bool shot_ = false, seen_ = false;
static float rnd01() { return (rand() & 4095) / 4095.f; }
static Ped *mark() { for (auto &p : peds::list) if (p.look == who_ && p.state == PED_HELD) return &p; return 0; }
bool holding() { return st != NONE; }
bool standoff() { return st != NONE && waitT > 0; }
static const char *pick(const char *const *l, int n) { static int last = -1; int k; do k = rand() % n; while (k == last && n > 1); last = k; return l[k]; }
static void say(const Ped &p) {
    static const char *CIV[] = {"\"TAKE THE VEST! IT'S NOT EVEN VESTED!\"", "\"IS THIS THE WALKING TOUR?\"", "\"I HAVE A STAND-UP IN FIVE MINUTES!\"", "\"MY CHIROPRACTOR CHARGES FOR THIS!\"", "\"I'M A HUGGER, BUT WOW.\"", "\"THIS IS WHY I WORK FROM HOME!\"", "\"IS THAT LAVENDER?\"", "\"YOU'LL HEAR FROM MY LANDLORD!\"", "\"I DON'T CARRY CASH. NOBODY DOES!\""};
    static const char *GANG[] = {"\"DO YOU KNOW WHO MY COUSIN IS?\"", "\"NOT THE JACKET. NOT THE JACKET!\"", "\"MY MOM'S GONNA BE SO MAD.\"", "\"OKAY. OKAY. GOOD ARM.\""}, *COP[] = {"\"THIS IS GOING IN THE REPORT.\"", "\"I'M TWO DAYS FROM A DESK!\"", "\"BACKUP! ALSO, OW!\""};
    if (lineCool > 0) return; lineCool = 5; showPopup(p.cop ? pick(COP, 3) : p.gang >= 0 ? pick(GANG, 4) : pick(CIV, 9));
}
// ---- who's near enough, and looking the other way
static int target() {
    if (P.car >= 0 || P.downT > 0 || P.rollT > 0 || P.punchT > 0 || !playing() || rob::active() || rob::inActiveRoom(P.x, P.z) || sneak::busy() || act::frozen() || act::riding()) return -1;
    int best = -1; float bs = 1e9f;
    for (size_t i = 0; i < peds::list.size(); i++) {
        const Ped &p = peds::list[i]; const float dx = P.x - p.x, dz = P.z - p.z, d = sqrtf(dx * dx + dz * dz) + 1e-3f; if (d > 2.7f || fabsf(P.y - p.y) > 1.5f || p.stunT > 0) continue;
        const bool up = p.state == PED_HANDSUP; if (!up && !P.crouch) continue;
        const bool calm = p.state == PED_WALK || p.state == PED_IDLE || p.state == PED_CROSS || p.state == PED_CALL || p.state == PED_WANDER_OFF || p.state == PED_COP_RETURN || (p.state == PED_GANG && !p.alert) || (p.state == PED_FLEE && p.cowerT > 0); if (!calm && !up) continue;
        if (!up && (dx * sinf(p.h) + dz * cosf(p.h)) / d > 0.15f) continue;                      // they can see you coming
        const float off = fabsf(wrapAngle(atan2f(-dx, -dz) - P.h)); if (off > 1.5f) continue; const float s = d + off * 0.6f; if (s < bs) { bs = s; best = (int)i; }
    }
    return best;
}
static bool strong(const Ped &p) { return p.cop || p.gang >= 0 || p.tough; }
static void letGo(Ped *p, int how) {   // 0 let go, 1 got loose, 2 shoved
    P.hold = 0; st = NONE; if (!p) return; p->back = false; p->speed = 0; p->act = 0; const bool faceless = rob::maskOn;
    if (how == 2) { P.oneN += 0; peds::shove(*p, sinf(P.h), cosf(P.h)); return; }
    if (how == 1) { hurtPlayer(6, p->x, p->z, 1.6f); audio::punch(true, P.x, P.z); shakeCamera(0.2f); showPopup(p->cop ? "HE'S LOOSE!" : "THEY GOT LOOSE!"); }
    if (p->cop) { p->state = PED_COP_CHASE; p->shootT = 0.8f; police::crime(2, 0.5f, P.x, P.z, false); }
    else if (p->gang >= 0) { p->state = PED_GANG; p->alert = true; gangs::provoke(p->gang); }
    else if (how == 1 && p->tough) { p->state = PED_FIGHT; p->stateT = 10; p->shootT = 0.5f; }
    else { p->state = PED_FLEE; p->stateT = 7; p->fleeX = P.x; p->fleeZ = P.z; if (!faceless && rnd01() < 0.6f) { police::crime(1, 0.2f, P.x, P.z, false); showPopup("THEY SAW YOUR FACE"); } }
}
static void grabIt(Ped &p) {
    who_ = p.look; st = REACH; T = 0; grip = 1; waitT = 16; shot_ = seen_ = false; p.was = p.state; p.state = PED_HELD; p.heldT = 0; p.act = 0; p.speed = 0; p.cowerT = p.hitT = 0; p.tac = 0; p.duck = 0; p.back = false; if (p.cop) p.copCar = 0;
    P.crouch = false; P.speed = 0; P.aimT = 0; bodyClip(P, "Grab", true); audio::punch(false, P.x, P.z);
}
// ---------------------------------------------------------------- over a bonnet
static struct Slide { bool on = false; float t = 0, len = 0, x = 0, z = 0, h = 0, v = 0, top = 0; } sl;
static bool trySlide() {
    if (P.speed < 8.2f || P.crouch) return false; const float fx = sinf(P.h), fz = cosf(P.h);
    for (auto &c : cars) {
        const CarType &t = CAR_TYPES[c.type]; if (c.wrecked || t.hgt > 1.62f * carScale(c.type) || isBoat(c.type) || isBike(c.type) || c.type == CAR_TRAM || c.vx * c.vx + c.vz * c.vz > 9) continue; const float ex = P.x - c.x, ez = P.z - c.z; if (ex * ex + ez * ez > 40) continue;
        const float s = sinf(c.h), k = cosf(c.h), lx = ex * k - ez * s, lz = ex * s + ez * k, dx = fx * k - fz * s, dz = fx * s + fz * k, W = t.wid / 2, L = t.len / 2; if (fabsf(dx) < 0.72f || lx * dx > 0) continue;   // across it, not along it
        const float gap = fabsf(lx) - W; if (gap > 1.75f || gap < 0.2f) continue; float at = lz + dz / fabsf(dx) * fabsf(lx);   // where along the car she'd cross
        const float f0 = L * 0.44f, f1 = L * 0.98f, r0 = -L * 0.98f, r1 = -L * 0.62f; const bool front = at > f0 - 0.7f && at < f1 + 0.3f, rear = c.type != CAR_PICO && at > r0 - 0.3f && at < r1 + 0.7f; if (!front && !rear) continue;
        at = front ? clampf(at, f0 + 0.15f, f1 - 0.35f) : clampf(at, r0 + 0.25f, r1 - 0.1f); const float side = lx > 0 ? -1.f : 1.f, ox = side * (W + 1.25f), wx = c.x + ox * k + at * s, wz = c.z - ox * s + at * k; float px, pz;
        if (world::collide(wx, wz, 0.45f, 0.6f, c.y, px, pz) || fabsf(world::height(wx, wz) - c.y) > 0.9f) continue; bool clear = true;
        for (auto &o : cars) if (&o != &c) { float cc[2][2], r; carCircles(o, cc, r); for (auto &q : cc) clear &= (q[0] - wx) * (q[0] - wx) + (q[1] - wz) * (q[1] - wz) > (r + 0.7f) * (r + 0.7f); } if (!clear) continue;
        sl.on = true; sl.t = 0; sl.x = P.x; sl.z = P.z; const float gx = wx - P.x, gz = wz - P.z; sl.len = sqrtf(gx * gx + gz * gz); sl.h = atan2f(gx, gz); sl.v = P.speed; sl.top = c.y + (front ? 0.90f : 0.95f) * t.hgt / 1.45f; P.h = sl.h; bodyClip(P, "Slide", true); audio::punch(false, P.x, P.z); c.leanV += side * 0.55f; c.noseV += front ? 0.35f : -0.3f; return true;
    }
    return false;
}
bool sliding(float dt) {   // true while she's in the air: nothing else moves her
    if (!sl.on) return false; sl.t += dt; const float D = 0.56f, u = clampf(sl.t / D, 0, 1), e = u * 0.8f + smooth(u) * 0.2f; P.x = sl.x + sinf(sl.h) * sl.len * e; P.z = sl.z + cosf(sl.h) * sl.len * e; P.h = sl.h; P.speed = sl.v; P.idleT += dt;
    const float g = world::height(P.x, P.z), up = std::max(0.f, sl.top - 1.02f - g); P.y = g + up * smooth(clampf(u / 0.3f, 0, 1)) * smooth(clampf((1 - u) / 0.3f, 0, 1)); if (u >= 1) { sl.on = false; P.y = g; audio::step(9, false); }
    return true;
}
// ---------------------------------------------------------------- shoulder first
static void barge() {
    if (P.speed < 8.4f || P.punchT > 0 || P.aimT > 0) return; const float fx = sinf(P.h), fz = cosf(P.h);
    for (auto &p : peds::list) {
        if (p.state == PED_DOWN || p.state == PED_DEAD || p.state == PED_HELD || p.bargeT > 0 || p.stunT > 0) continue; const float dx = p.x - P.x, dz = p.z - P.z, d2 = dx * dx + dz * dz; if (d2 > 2.7f || (dx * fx + dz * fz) < 0.35f * sqrtf(d2)) continue;
        const float side = dx * fz - dz * fx > 0 ? 1.f : -1.f; bodyClip(P, "Barge"); audio::strike(1, 0, p.x, p.z); shakeCamera(0.06f); P.speed *= 0.86f; p.windT = 0; p.act = 0;
        if (!p.cop && p.gang < 0 && !p.tough && rnd01() < 0.3f) { peds::shove(p, fx * 0.6f + fz * side * 0.7f, fz * 0.6f - fx * side * 0.7f); }
        else { p.bargeT = 0.62f; p.h = p.hs = wrapAngle(P.h + PI); p.kx = (fz * side + fx * 0.6f) * 5; p.kz = (-fx * side + fz * 0.6f) * 5; if (p.cop) police::crime(1, 0.3f, p.x, p.z, false); else if (p.gang >= 0) { if (p.miffT > 0) p.alert = true; else { p.miffT = 12; lineCool = 6; static const char *G[] = {"\"DO THAT AGAIN. GO ON.\"", "\"YOU LOST, SWEETHEART?\"", "\"THESE ARE NEW SHOES!\""}; showPopup(pick(G, 3)); } } }   // one's an accident
        if (lineCool <= 0 && !p.cop) { static const char *L[] = {"\"WALKING HERE!\"", "\"MY OAT MILK!\"", "\"RUDE!\"", "\"I'M ON A CALL!\"", "\"GOOD ENERGY, BAD EXECUTION!\""}; lineCool = 6; showPopup(pick(L, 5)); }
        return;
    }
}
// ---------------------------------------------------------------- out of a moving car
void bail(Car &c) {
    const float v = sqrtf(c.vx * c.vx + c.vz * c.vz), W = CAR_TYPES[c.type].wid / 2 + 1.1f, k = cosf(c.h), s = sinf(c.h), h = atan2f(c.vx, c.vz); float x = c.x + k * W, z = c.z - s * W, px, pz; float side = 1;
    if (world::collide(x, z, 0.5f, 0.6f, c.y, px, pz)) { x = c.x - k * W; z = c.z + s * W; side = -1; if (world::collide(x, z, 0.5f, 0.6f, c.y, px, pz)) { x += px; z += pz; } }
    if (isBike(c.type)) { c.tipped = v > 4; P.stepX = P.stepY = P.stepZ = 0; }
    c.driven = false; c.ghostT = v > 9 && !isBike(c.type) ? 2.6f : 0; swingDoor(c, side, 1.6f); P.car = -1; P.x = x; P.z = z; P.y = world::height(x, z); P.crouch = false; P.punchT = 0; P.rollN++; P.h = P.rollH = wrapAngle(h + side * 0.35f); P.rollT = 0.52f; P.speed = 9; emoteOff();
    if (v > 17) { P.vx = c.vx * 0.42f; P.vz = c.vz * 0.42f; P.downT = 1.15f; P.stagger = false; P.hitDir = PI; P.rollT = 0; P.speed = 0; audio::bodyFall(P.x, P.z); }
    if (v > 12) P.health = std::max(1.f, P.health - (v - 12) * 1.15f); for (int i = 0; i < 4; i++) fx::dust({P.x + (rnd01() - 0.5f), P.y + 0.4f, P.z + (rnd01() - 0.5f)});
    shakeCamera(0.15f); if (v > 11 && !c.wrecked) showPopup(isBike(c.type) ? "YOU LET GO. IT DIDN'T" : "GHOST RIDING THE WHIP");
    crew::onExitCar();
}
// ---------------------------------------------------------------- every frame, before she moves
void control(Input &in, float dt) {
    lineCool = std::max(0.f, lineCool - dt);
    if (P.car >= 0 || P.downT > 0 || !playing()) { if (st) { if (Ped *p = mark()) { if (P.car >= 0 || !playing()) letGo(p, 0); else letGo(p, 1); } st = NONE; P.hold = 0; } return; }
    if (st == NONE) {
        if (!sl.on && P.rollT <= 0 && (in.held & B_CROSS) && P.speed > 8 && !trySlide()) barge();
        if (in.pressed & B_TRIANGLE) { const int i = target(); if (i >= 0) { grabIt(peds::list[i]); in.pressed &= ~B_TRIANGLE; } }
        if (st == NONE) return;
    }
    Ped *p = mark(); T += dt; if (!p) { st = NONE; P.hold = 0; return; }   // hit by a car, shot, or gone
    const float fx = sinf(P.h), fz = cosf(P.h); waitT -= dt; p->heldT += dt; const bool gun = weapons::isGun(weapons::inv.cur); const uint32_t pr = in.pressed;
    in.pressed &= ~(B_TRIANGLE | B_SQUARE | B_CIRCLE | B_L | B_RIGHT); in.held &= ~(B_CROSS | B_L); if (!gun) { in.pressed &= ~B_R; in.held &= ~B_R; }
    if (st == REACH) {   // the spring: she closes the gap, then pulls them back onto her
        in.lx = in.ly = 0; in.held = 0; in.pressed = 0; const float ax = p->x - P.x, az = p->z - P.z, d = sqrtf(ax * ax + az * az) + 1e-3f; P.h = wrapAngle(P.h + wrapAngle(atan2f(ax, az) - P.h) * clampf(22 * dt, 0, 1));
        if (T < 0.17f) { const float go = std::min(d - 0.96f, 11 * dt); if (go > 0) { P.x += ax / d * go; P.z += az / d * go; } p->h = wrapAngle(p->h + wrapAngle(P.h - p->h) * clampf(16 * dt, 0, 1)); p->speed = 0; if (T > 0.12f && !seen_) { seen_ = true; audio::lock(8); say(*p); police::crime(p->cop ? 2.f : 1.f, 0.25f, P.x, P.z, true); } return; }
        if (T > 0.44f) { st = HOLD; T = 0; } P.hold = gun ? 2 : 1;
    }
    P.hold = gun && st != FRISK ? 2 : 1; const float gap = 0.98f;
    if (st == HOLD) {
        grip -= dt / (p->cop ? 8.f : p->gang >= 0 ? 9.f : p->tough ? 10.f : 26.f) * (P.speed > 0.5f ? 1.25f : 1.f);
        if (police::stars() > 0 && waitT < 4 && waitT + dt >= 4) showPopup("THEY'RE RUNNING OUT OF PATIENCE");
        if (gun && weapons::inv.cool > 0.05f && !shot_) { shot_ = true; waitT = std::min(waitT, 1.5f); }
        if (grip <= 0) { letGo(p, 1); return; }
        if (pr & B_TRIANGLE) { st = SLEEP; T = 0; bodyClip(P, "Sleeper", true); audio::lock(8); p->heldT = 0; p->sleepy = true; }
        else if ((pr & B_CIRCLE)) { letGo(p, 0); return; }
        else if (pr & (gun ? B_L : B_R)) { bodyClip(P, "Shove", true); st = NONE; P.hold = 0; p->x = P.x + fx * 1.05f; p->z = P.z + fz * 1.05f; letGo(p, 2); police::crime(p->cop ? 2.f : 1.f, 0.2f, P.x, P.z, true); audio::strike(1, 1, P.x, P.z); return; }
        else if (pr & B_SQUARE) { if (p->mugged) showPopup("NOTHING LEFT BUT LINT"); else { st = FRISK; T = 0; bodyClip(P, "Frisk", true); audio::bag(true); } }
    } else if (st == FRISK) {
        in.lx = in.ly = 0; if (T > 0.36f && !p->mugged) {
            p->mugged = true; char b[64]; const uint32_t k = hash32((uint32_t)p->look * 31u); int n = p->cop ? 20 + k % 40 : p->gang >= 0 ? 60 + k % 240 : 20 + k % 160; n = wallet::earn(n); audio::item();
            if (p->cop) { P.health = std::min(jobs::maxHealth(), P.health + 10); weapons::inv.ammo[weapons::W_PISTOL] += 12; snprintf(b, sizeof b, "$%d, 12 ROUNDS AND HALF A DONUT", n); } else if (p->gang >= 0) { weapons::inv.ammo[weapons::W_PISTOL] += 8; snprintf(b, sizeof b, "$%d AND 8 ROUNDS", n); } else snprintf(b, sizeof b, k >> 9 & 1 ? "$%d AND A COUPON" : k >> 10 & 1 ? "$%d AND SOMEBODY'S RETAINER" : "$%d AND A LOYALTY CARD", n); showPopup(b);
        }
        if (T > 0.66f) { st = HOLD; T = 0; }
    } else if (st == SLEEP) {
        in.lx = in.ly = 0; in.pressed = 0; in.held = 0; if (T > 0.80f && T < 1.30f) { const float b = 4.3f * dt; P.x -= fx * b; P.z -= fz * b; }   // back up as they come down
        if (T > 1.55f) { peds::toSleep(*p); st = NONE; P.hold = 0; P.crouch = true; audio::bodyFall(p->x, p->z); showPopup(p->cop ? "SLEEP TIGHT, OFFICER" : "SWEET DREAMS"); }
        if (T > 0.80f) return;   // from here they stay where they're laid
    }
    in.lx *= 0.62f; in.ly *= 0.62f; p->x = P.x + fx * gap; p->z = P.z + fz * gap; p->y = P.y; p->h = p->hs = P.h;
    { static float ox = 0, oz = 0; const float mx = P.x - ox, mz = P.z - oz; ox = P.x; oz = P.z; p->speed = P.speed > 0.3f ? P.speed : 0; if (fabsf(mx) + fabsf(mz) > 1e-4f) p->back = mx * fx + mz * fz < 0; }
}
bool soak(Ped &p, float dmg) { (void)dmg; return p.state == PED_HELD; }
float gripLeft() { return st == NONE ? 1.f : grip; }
void drawHUD() {
    if (st == NONE) { static float a = 0; const int i = target(); a = approach(a, i >= 0 ? 1.f : 0.f, 0.12f); if (i >= 0 && a > 0.05f) hud::drawPrompt(SCREEN_W / 2, SCREEN_H - 118, "TRIANGLE: GRAB", 2.2f, (uint8_t)(255 * a)); return; }
    if (st == SLEEP) return; const bool gun = weapons::isGun(weapons::inv.cur); const float w = 210, x = SCREEN_W / 2 + 36 - w / 2, y = SCREEN_H - 142; const RGB c = grip > 0.5f ? rgb(120, 220, 120) : grip > 0.25f ? rgb(255, 200, 70) : rgb(255, 84, 70);
    const float sh = grip < 0.3f ? sinf(T * 60) * 2.5f : 0; rect2D(x - 3 + sh, y - 3, w + 6, 15, hud::INK); rect2D(x + sh, y, w * clampf(grip, 0, 1), 9, c);
    hud::drawPrompt(SCREEN_W / 2 + 36, y + 22, gun ? "TRIANGLE: SLEEP   SQUARE: POCKETS   L: SHOVE   R: SHOOT   O: LET GO" : "TRIANGLE: SLEEP   SQUARE: POCKETS   R: SHOVE   O: LET GO", 1.62f, 255);
}
void cancel() { if (st) if (Ped *p = mark()) { p->state = PED_FLEE; p->stateT = 5; p->fleeX = P.x; p->fleeZ = P.z; } st = NONE; P.hold = 0; sl.on = false; }
bool debug(const char *s) {   // test harness: put somebody in front of her with their back turned; say how it's going
    int k; if (sscanf(s, "victim %d", &k) == 1) { peds::list.clear(); Ped p; if (k == 2) p = peds::spawnGang(P.x, P.z, 0, 1); else { p.look = 4242 + k; p.state = PED_IDLE; p.stateT = 60; } if (k == 2) peds::list.pop_back(); p.x = P.x + sinf(P.h) * 1.9f; p.z = P.z + cosf(P.h) * 1.9f; p.y = world::height(p.x, p.z); p.h = P.h; p.postX = p.x; p.postZ = p.z; if (k == 1) { p.cop = true; p.state = PED_WANDER_OFF; } if (k == 3) p.tough = true; peds::list.push_back(p); return true; }
    if (!strcmp(s, "doorsopen")) { for (auto &c : cars) { swingDoor(c, 1, 99); swingDoor(c, -1, 99); } return true; }
    if (!strcmp(s, "grabstat")) { int held = 0, asleep = 0, down = 0; for (auto &p : peds::list) { held += p.state == PED_HELD; asleep += p.state == PED_DOWN && p.sleepy; down += p.state == PED_DOWN; } printf("GRAB st %d grip %.2f held %d asleep %d down %d stars %d money %d slide %d car %d hp %.0f x %.1f doors %d\n", st, grip, held, asleep, down, police::stars(), money, sl.on, P.car, P.health, P.x, [] { int n = 0; for (auto &c : cars) n += c.doorA[0] > 0.3f || c.doorA[1] > 0.3f; return n; }()); return true; }
    return false;
}
}
