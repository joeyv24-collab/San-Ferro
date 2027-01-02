// After half nine at night, somewhere in the south, somebody decides that a junction belongs to them. Cars across every way in with their lights on,
// a couple of scrapers going round and round in the middle, and everybody you've ever met filming it. Drive in and it's your turn.
// Spin it till they've all lost their minds, and then the police turn up and it's everybody for themselves.
#include "act.h"
#include "hud.h"
#include "audio.h"
#include "texts.h"
#include "sideshow.h"
#include "citymap.h"
#include "mapicons.h"
#include "cast.h"
namespace sideshow {
using act::rnd; using act::dist; using act::hashi;
enum { OFF, SET, ON, RUN }; enum { NSPOT = 3, NRING = 6, NSPIN = 2, NCROWD = 15, ID0 = 65000 };
struct Spot { float x = 0, z = 0; int d = -1; bool done = false; }; static Spot spots[NSPOT]; static int night = -999, cur = -1, st = OFF; static bool autoOn = !getenv("SF_SCRIPT"), told = false;
static uint32_t ring[NRING] = {0}, spin[NSPIN] = {0}, gold = 0; static float cx = 0, cz = 0, t = 0, ang = 0, hype = 0, shown = 0, out_ = 0, copsT = 0, runT = 0, mark = 0, sore = 0, hopT = 0, roarT = 0; static bool came = false, yours = false, full = false, joined = false; static int cheers = 0, won = 0;
bool on() { return st == ON; }
float hold(const Car &c) { const float dx = cx - c.x, dz = cz - c.z, sn = sinf(c.h), cs = cosf(c.h), f = dx * sn + dz * cs; return f > 0 && f < 80 && fabsf(dx * cs - dz * sn) < 10 ? std::max(0.f, (f - 33) * 0.6f) : 1e9f; }
static int nightNow() { const float h = minutes / 60; return h >= 21.5f ? day : h < 4.5f ? day - 1 : -1; }   // which night it is, or -1: it isn't

// ---------------------------------------------------------------- where
static bool good(int ix, int iz) {   // four ways in, lights, and flat enough to spin on
    if (ix < 3 || iz < 3 || ix > world::SIZE / 96 - 3 || iz > world::SIZE / 96 - 3 || !world::signalized(ix, iz)) return false; const float x = ix * 96 + 8.f, z = iz * 96 + 8.f, y = world::height(x, z); if (act::clearZone(x, z)) return false;
    for (int k = 0; k < 4; k++) { const float a = k * PI / 2; for (float r : {12.f, 20.f, 28.f}) { const float px = x + sinf(a) * r, pz = z + cosf(a) * r; if (world::cellAt(px, pz) != world::C_ROAD || fabsf(world::height(px, pz) - y) > 1.1f) return false; } const float b = a + PI / 4; if (fabsf(world::height(x + sinf(b) * 15, z + cosf(b) * 15) - y) > 1.1f) return false; }
    return true;
}
static void choose(int n) {
    static const int D[NSPOT][3] = {{7, 18, 7}, {17, 16, 17}, {6, 8, 15}}; night = n;   // Bayview and round there, the far south, and somewhere in the middle
    int want[NSPOT]; float best[NSPOT]; for (int s = 0; s < NSPOT; s++) { spots[s] = Spot(); want[s] = D[s][hashi(n, s, 7) % 3]; best[s] = 1e9f; }
    for (int iz = 3; iz < world::SIZE / 96 - 3; iz++) for (int ix = 3; ix < world::SIZE / 96 - 3; ix++) { if (!world::signalized(ix, iz)) continue; const float x = ix * 96 + 8.f, z = iz * 96 + 8.f; const int d = world::districtAt(x, z); for (int s = 0; s < NSPOT; s++) { if (d != want[s]) continue; const float k = (float)(hashi(ix, iz, n * 31 + s) & 0xFFFF); if (k < best[s] && good(ix, iz)) { best[s] = k; spots[s].x = x; spots[s].z = z; spots[s].d = d; } } }
}
static const char *corner(const Spot &s) { static char b[64]; const char *a = city::roadName(s.x, s.z + 40), *c = city::roadName(s.x + 40, s.z); if (*a && *c && strcmp(a, c)) snprintf(b, sizeof b, "%s and %s", a, c); else snprintf(b, sizeof b, "%s", world::districtName(s.d)); return b; }

// ---------------------------------------------------------------- setting it up, while nobody's looking
static Car *car(uint32_t id) { Car *c = id ? carById(id) : 0; return c && !c->wrecked ? c : 0; }
static uint32_t put(int type, int color, float x, float z, float h) { Car c; c.type = type; c.color = color; c.x = x; c.z = z; c.y = world::height(x, z); c.h = c.lastH = h; c.lights = true; c.ai = AI_NONE; warmCar(c); return cars[addCar(c)].id; }
static int setN = 0, turn4 = 0; static float setT = 0;   // one of them at a time turns up, so it never costs you a frame
static bool begin(int i) {
    if (cars.size() > 72) return false; cur = i; cx = spots[i].x; cz = spots[i].z; for (int k = (int)cars.size() - 1; k >= 0; k--) { Car &c = cars[k]; if (k != P.car && dist(c.x, c.z, cx, cz) < 34 && (c.ai == AI_TRAFFIC || (c.ai == AI_NONE && c.personal < 0 && c.trunk.empty() && !c.driven && !c.hasDriver && dist(c.x, c.z, cx, cz) < 27))) removeCar(k); }
    st = SET; setN = 0; setT = 0; turn4 = rand() % 4; t = ang = hype = shown = copsT = runT = sore = 0; out_ = 1; came = yours = full = joined = false; cheers = 0; gold = 0; for (auto &r : ring) r = 0; for (auto &r : spin) r = 0; if (getenv("SF_LOG")) printf("SIDESHOW at %.0f,%.0f (%s)\n", cx, cz, corner(spots[i])); return true;
}
static void arrive() {
    const int n = setN++; static const int R[NRING] = {CAR_SOFA, CAR_THUNDER, CAR_SUAVE, CAR_SOFA, CAR_SUAVE, CAR_BISON}; static const float A[NRING] = {0, 0, 1, 2, 2, 3}, S[NRING] = {-3.7f, 3.7f, 1.2f, -3.7f, 3.7f, -1.2f};
    if (n < NRING) { const bool one = n == 2 || n == 5; const float a = (A[n] + turn4) * PI / 2, r = one ? 22.f : 20.5f, x = cx + sinf(a) * r + cosf(a) * S[n], z = cz + cosf(a) * r - sinf(a) * S[n]; ring[n] = put(R[n], rand() % 10, x, z, wrapAngle(a + PI + (one ? 1.05f : S[n] * 0.10f))); return; }
    if (n < NRING + NSPIN) { const int k = n - NRING; spin[k] = put(k ? CAR_THUNDER : CAR_SOFA, rand() % 10, cx + (k ? -13.4f : 13.4f), cz, k ? PI / 2 : -PI / 2); Car &c = *carById(spin[k]); c.hasDriver = true; c.ai = AI_STORY; c.health = 140; return; }
    for (int k = (n - NRING - NSPIN) * 3; k < NCROWD && k < (n - NRING - NSPIN + 1) * 3; k++) { const float a = k % 4 * PI / 2 + PI / 4 + ((k / 4) - 1.4f) * 0.155f + (rnd() - 0.5f) * 0.05f, r = 14.6f + (k / 4 % 2) * 1.7f + rnd() * 0.5f, x = cx + sinf(a) * r, z = cz + cosf(a) * r; Ped &p = peds::extra(x, z); p.sc = (uint16_t)(ID0 + k); p.h = p.hs = p.wantH = atan2f(cx - x, cz - z); p.goSp = 0; if (k % 3 != 2) p.full = cast::C_IDLEPHOTO; else p.upc = cast::C_LAUGH; p.clipT = rnd() * 3; }
    if (n - NRING - NSPIN >= (NCROWD + 2) / 3 - 1) st = ON;
}
static void leave(uint32_t id, float panic) { if (Car *c = car(id)) { if (c->driven || id == gold) return; c->hasDriver = true; c->hoon = false; c->skid = 0; c->ai = AI_FLEE; c->panicT = panic; c->rib = -1; traffic::initLane(*c); } }
static void over(bool cops) {   // everybody out
    for (uint32_t id : spin) leave(id, 14); for (uint32_t id : ring) leave(id, 9 + rnd() * 6); for (auto &p : peds::list) if (p.sc >= ID0) { p.sc = 0; p.full = p.upc = -1; p.hands = 0; p.lift = 0; if (p.state == PED_SCENE) { p.state = PED_FLEE; p.stateT = 9; p.fleeX = cx; p.fleeZ = cz; } }
    if (cur >= 0) spots[cur].done = true; st = cops ? RUN : OFF; runT = 0; if (cops) return; cur = -1;
}
static void vanish() { for (uint32_t id : spin) for (int k = (int)cars.size() - 1; k >= 0; k--) if (cars[k].id == id && cars[k].ai == AI_STORY) removeCar(k); for (uint32_t id : ring) if (id != gold) for (int k = (int)cars.size() - 1; k >= 0; k--) if (cars[k].id == id && !cars[k].driven && cars[k].trunk.empty()) removeCar(k); for (auto &p : peds::list) if (p.sc >= ID0) { p.sc = 0; if (p.state == PED_SCENE) p.gone = true; } st = OFF; cur = -1; }
static void raid() {
    showPopup("COPS! EVERYBODY OUT!"); audio::critter(5, cx, cz, 1); const bool in = P.car >= 0 && !P.passenger && joined && dist(P.x, P.z, cx, cz) < 50; over(true);
    for (int k = 0; k < 2; k++) { Car c; if (cars.size() < 84 && traffic::laneSpawn(55, 120, c)) { c.type = CAR_CRUISER; c.cop = true; c.ai = AI_TRAFFIC; c.siren = true; c.color = 0; addCar(c); } } if (in) police::crime(2.f, 0.6f, P.x, P.z, false);
}

// ---------------------------------------------------------------- the middle of it
static void spinners(float dt) {
    out_ += ((yours ? 1.f : 0.f) - out_) * clampf((yours ? 2.2f : 1.1f) * dt, 0, 1); if (sore > 0) sore -= dt; const float w = 1.95f * (1 - out_); ang = fmodf(ang + w * dt, 2 * PI); mark += dt; if (mark > 10) mark = 0;
    for (int k = 0; k < NSPIN; k++) { Car *c = car(spin[k]); if (!c || c->ai != AI_STORY) continue; const float a = ang + k * PI, e = smooth(clampf(out_, 0, 1)), R = 5.1f, sn = sinf(a), cs = cosf(a); const float wa = k * PI, wx = cx + cosf(wa) * 13.4f, wz = cz + sinf(wa) * 13.4f;   // where they wait while you have your go
        const float x = lerpf(cx + cs * R, wx, e), z = lerpf(cz + sn * R, wz, e), vx = (x - c->x) / std::max(dt, 1e-3f), vz = (z - c->z) / std::max(dt, 1e-3f); const float in = 0.95f, hx = -sn * cosf(in) - cs * sinf(in), hz = cs * cosf(in) - sn * sinf(in); float h = atan2f(hx, hz); if (e > 0.5f) h = atan2f(cx - c->x, cz - c->z);
        c->h = wrapAngle(c->h + wrapAngle(h - c->h) * clampf((t < 0.2f ? 1e3f : 9.f) * dt, 0, 1)); c->x = x; c->z = z; c->y = world::height(x, z); const float cap = 14; c->vx = clampf(vx, -cap, cap); c->vz = clampf(vz, -cap, cap); c->roll += ((1 - e) * 0.07f - c->roll) * clampf(5 * dt, 0, 1); c->pitch = -0.02f * (1 - e); c->wheelRot = fmodf(c->wheelRot + 26 * (1 - e) * dt, 2 * PI); c->braking = e > 0.5f;
        const bool near_ = dist(P.x, P.z, cx, cz) < 62; c->skid = e < 0.2f ? (near_ && k == 0 && mark < 3.4f ? 1.f : 0.35f) : 0; c->donut = c->skid; static float puff[NSPIN]; static int side_ = 0; puff[k] += dt; if (near_ && e < 0.25f && weather::wetness() < 0.4f && puff[k] > 0.035f) { puff[k] = 0; side_++; const float L = CAR_TYPES[c->type].len * 0.34f, W = CAR_TYPES[c->type].wid * (side_ & 1 ? 0.45f : -0.45f), fx = sinf(c->h), fz = cosf(c->h); fx::tyre({x - fx * L + fz * W, c->y + 0.35f, z - fz * L - fx * W}, {-fx * 2.4f, 0, -fz * 2.4f}, 1, false); }
        if (c->bump > 5 && sore <= 0) { sore = 3; audio::arena(1); if (!yours) showPopup("\"WATCH THE PAINT!\""); }
        audio::slide(c->x, c->z, (1 - e) * 0.9f);
    }
}
static void crowd(float dt) {
    int left = 0, gone = 0; for (auto &p : peds::list) if (p.sc >= ID0) { if (p.state != PED_SCENE) { gone++; continue; } left++; const int k = p.sc - ID0; const Car *me = yours && P.car >= 0 ? &cars[P.car] : car(spin[0]); if (me) p.wantH = atan2f(me->x - p.x, me->z - p.z);
        const float keen = clampf(hype * 1.4f - (k % 5) * 0.16f, 0, 1); p.lift = keen > 0.05f ? fabsf(sinf(t * (6.5f + k % 3) + k * 1.7f)) * 0.55f * keen : 0; if (keen > 0.5f && k % 3 == 1) { if (p.upc != cast::C_LAUGH) { p.full = -1; p.upc = cast::C_LAUGH; p.clipT = 0; } }
        if (me && me->driven && dist(me->x, me->z, p.x, p.z) < 4.2f && p.goSp <= 0) { const float a = atan2f(p.x - cx, p.z - cz); p.goX = cx + sinf(a) * 18.5f; p.goZ = cz + cosf(a) * 18.5f; p.goSp = 4.5f; p.full = -1; } }   // not that close
    if (gone > 2 || (left < NCROWD / 2 && t > 2)) { over(false); return; }   // somebody's spoiled it
    hopT -= dt; if (hopT <= 0) { hopT = 0.50f; static int beat = 0; beat++; for (int k : {2, 4}) if (Car *c = car(ring[k])) if (c->type == CAR_SUAVE && !c->driven && (beat / 6 + k) % 3 != 0) hop(*c, beat & 1 ? 1.f : 0.f, beat & 1 ? 0.f : 1.f); }   // the lowriders join in
}
static void yourGo(float dt) {
    const float d = dist(P.x, P.z, cx, cz); const bool drive = P.car >= 0 && !P.passenger && !isBoat(cars[P.car].type); yours = drive && d < (yours ? 15.f : 11.5f); if (!yours) { hype = std::max(0.f, hype - dt * 0.035f); return; }
    Car &c = cars[P.car]; static float h0 = 0; const float w = fabsf(wrapAngle(c.h - h0)) / std::max(dt, 1e-3f), v = sqrtf(c.vx * c.vx + c.vz * c.vz); h0 = c.h; const bool spin_ = w > 1.15f && w < 12 && v > 0.8f && v < 20 && (c.skid > 0.3f || c.donut > 0.2f || c.drift > 0); if (c.bump > 8 && !full) hype = std::max(0.f, hype - 0.12f);
    if (spin_) { joined = true; hype = std::min(1.f, hype + dt * 0.048f * clampf(w / 2.2f, 0.7f, 1.5f) * (c.type == CAR_SOFA || c.type == CAR_THUNDER ? 1.25f : 1)); } else hype = std::max(0.f, hype - dt * 0.05f);
    const int k = (int)(hype * 3.02f); if (k > cheers) { cheers = k; audio::arena(0); roarT = 1; static const char *S[3] = {"THEY'RE ALL FILMING YOU", "THE WHOLE BLOCK'S LOSING IT", "LEGENDARY. NOBODY'S EVER GOING TO SHUT UP ABOUT THIS"}; showPopup(S[std::min(k, 3) - 1]); }
    if (hype >= 0.995f && !full) { full = true; won++; shakeCamera(0.25f); copsT = std::max(copsT, 1.f); for (uint32_t id : ring) if (!gold) if (Car *g = car(id)) if (g->type == CAR_SOFA && !g->driven) { g->color = 10; g->wired = true; g->locked = false; g->dentVer++; gold = id; showPopup("SOMEBODY'S LEFT YOU THE GOLD ONE. THE KEYS ARE IN IT"); } }
}
void update(float dt, bool busy) {
    const int n = nightNow(); if (n >= -1 && n != -1 && n != night && world::SIZE) choose(n); if (sore < -1) sore = 0; if (roarT > 0) roarT -= dt;
    if (st == RUN) { runT += dt; if (runT > 6) { st = OFF; cur = -1; } return; }
    if (st == OFF) {
        if (n == -1 || busy || !autoOn) { if (n == -1) told = false; return; } if (!told && P.downT <= 0 && playing() && police::stars() == 0 && minutes / 60 > 21.7f) for (auto &s : spots) if (s.d >= 0 && !s.done && dist(s.x, s.z, P.x, P.z) < 1500) { told = true; char b[96]; snprintf(b, sizeof b, econ::who == 1 ? "There's a sideshow at %s. Be careful. Film it." : "SIDESHOW at %s!! bring a car", corner(s)); texts::send(econ::who == 1 ? 0 : 1, b); break; }
        if (police::stars() > 0) return; for (int i = 0; i < NSPOT; i++) if (spots[i].d >= 0 && !spots[i].done) { const float d = dist(spots[i].x, spots[i].z, P.x, P.z); if (d < 140 && d > 70) { begin(i); break; } } return;
    }
    const float d = dist(P.x, P.z, cx, cz); if (st == SET) { if (d > 210) { vanish(); return; } setT += dt; if (setT > 0.055f) { setT = 0; arrive(); } return; } t += dt; if (d > 210 || (n == -1 && autoOn && d > 80)) { vanish(); return; } if (police::stars() > 0 && d < 60) { raid(); return; }
    if (!came && d < 36) { came = true; showPopup(P.car >= 0 ? "SIDESHOW! GET IN THE MIDDLE, STICK RIGHT OVER, HOLD R AND X" : "SIDESHOW! BRING A CAR AND IT'S YOUR TURN"); audio::arena(0); }
    audio::gathering(cx, cz, 0.5f + 0.5f * hype); spinners(dt); yourGo(dt); crowd(dt); if (st != ON) return; shown += ((yours || hype > 0.02f ? 1.f : 0.f) - shown) * clampf(7 * dt, 0, 1);
    if (came) { copsT += dt * (full ? 1.f : 0.f); if (copsT > 14 || t > 240) raid(); }
}
void blips(BlipFn f) { if (nightNow() == -1 || !autoOn) return; for (auto &s : spots) if (s.d >= 0 && !s.done) act::blipName = "SIDESHOW", f(s.x, s.z, mk(MK_FUN), mi(MI_CAR)); }
void hud() {
    if (st != ON || shown < 0.05f) return; const float y = 16 - 90 * (1 - hud::easeOut(shown)); const hud::Card k = hud::task2D("SIDESHOW", rgb(255, 108, 190), full ? "LEGENDARY" : yours ? "YOUR TURN" : "", 340, 26, y); const float b = roarT > 0 ? 1 + 0.06f * sinf(t * 30) * roarT : 1; (void)b; hud::meter2D(k.x + 20, k.y + 9, k.w - 40, 9, hype, mix(rgb(255, 108, 190), rgb(255, 226, 90), hype));
}
bool debug(const char *s) {
    float a; if (!strcmp(s, "sideauto")) { autoOn = true; return true; } if (sscanf(s, "sideshow %f", &a) == 1) { autoOn = true; minutes = 22 * 60; choose(day); Spot &q = spots[(int)a % NSPOT]; if (q.d < 0) { printf("SIDESHOW nowhere\n"); return true; } debugTeleport(q.x + 1, q.z + 26); if (st != OFF) vanish(); begin((int)a % NSPOT); return true; }
    if (!strcmp(s, "sidein")) { if (P.car >= 0) { Car &c = cars[P.car]; c.x = cx; c.z = cz; c.y = world::height(cx, cz); c.vx = c.vz = 0; } return true; } if (!strcmp(s, "sidehype")) { hype = 0.97f; joined = true; return true; }
    if (!strcmp(s, "sidestat")) { int c = 0; for (auto &p : peds::list) c += p.sc >= ID0 && p.state == PED_SCENE; printf("SIDE st %d crowd %d hype %.2f yours %d won %d t %.0f d %.0f stars %d gold %d spots", st, c, hype, yours, won, t, dist(P.x, P.z, cx, cz), police::stars(), gold != 0); for (auto &q : spots) printf(" %.0f,%.0f/%d/%d", q.x, q.z, q.d, q.done); printf("\n"); return true; }
    return false;
}
void reset() { st = OFF; cur = -1; night = -999; told = false; won = 0; for (auto &p : peds::list) if (p.sc >= ID0) p.sc = 0; }
}
