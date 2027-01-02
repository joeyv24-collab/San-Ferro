// Two companies of players, the law and the ambulance, put on something up the street whenever you aren't the story yourself.
// Each play is staged against a stretch of kerb: along (f) runs the way the traffic goes, across (r) is measured from the middle of the road
// (6.2 is parked at the kerb, 8 is the kerb, 9 to 14 is pavement). peds.cpp does the walking (PED_SCENE), this says where to and what for.
// The moment you're wanted, everybody drops what they're doing and goes back to being police.
#include "act.h"
#include "hud.h"
#include "audio.h"
#include "beat.h"
bool toScreen(V3 p, float &sx, float &sy);   // main.cpp

namespace beat {
using act::rnd; using act::dist; using namespace cast;
enum Kind { NONE, BREAK, TICKET, LINE, CHASE, NAP, DANCE, SELFIE, STROLL, CALLOUT, LUNCH, RUNAWAY, NKIND };
static const char *NAME[NKIND] = {"none", "break", "ticket", "line", "chase", "nap", "dance", "selfie", "stroll", "callout", "lunch", "runaway"};
struct Site { float x = 0, z = 0, h = 0, ux = 0, uz = 1, rx = 1, rz = 0; int d = 0; float back = 0, fore = 0, lane = 11.4f; };   // how far it's clear behind and in front, and where along the pavement you can run without meeting a postbox
struct Scene {
    int kind = NONE, step = 0, line = 0, v = 0, tries = 0; uint16_t sn = 0; Site s; uint32_t car[2] = {0, 0}; float t = 0, T = 0, dt = 0, lineT = 0, near_ = 0, seen = 0; bool met = false, paper = false, real = false;
    bool bed = false, load = false; float hx[2] = {0, 0}, hz[2] = {0, 0}, stuck = 0; float bx = 0, bz = 0, bh = 0, bv = 0, gx = 0, gz = 0, roll = 0;   // the stretcher; somebody's on it; what there is to gawp at
    int f0 = 0; const char *const (*talk)[2] = 0; int nTalk = 0;
};
static Scene sc[2]; static uint16_t serial = 0; static bool autoOn = !getenv("SF_SCRIPT"); static float coolLaw = 5, coolMed = 14, gawkT = 0; static int lastKind[2] = {0, 0}, bag_[2] = {0, 0}; static float realT = 0; static int force = 0;

// ---------------------------------------------------------------- what people say
struct Say { uint16_t id; char t[64]; float age, life; }; static Say says[8];
static void sayId(uint16_t id, const char *t, float life) { Say *b = &says[0]; for (auto &s : says) { if (s.life > 0 && s.id == id) { b = &s; break; } if (s.age - s.life > b->age - b->life || s.life <= 0) b = &s; } b->id = id; b->age = 0; b->life = life; snprintf(b->t, sizeof b->t, "%s", t); }
static void say(Scene &s, int slot, const char *t, float life = 0) { sayId((uint16_t)(s.sn * 8 + slot), t, life > 0 ? life : 1.5f + 0.055f * strlen(t)); }

// ---------------------------------------------------------------- the company
static Ped *who(Scene &s, int slot) { const uint16_t id = (uint16_t)(s.sn * 8 + slot); for (auto &p : peds::list) if (p.sc == id) return &p; return 0; }
static Ped *up_(Scene &s, int slot) { Ped *p = who(s, slot); return p && p->state == PED_SCENE ? p : 0; }   // there, and still playing along
static void spot(const Site &s, float f, float r, float &x, float &z) { x = s.x + s.ux * f + s.rx * r; z = s.z + s.uz * f + s.rz * r; }
static float along(const Site &s, float x, float z) { return (x - s.x) * s.ux + (z - s.z) * s.uz; }
static float yaw(const Site &s, int q) { return wrapAngle(s.h - q * PI / 2); }   // 0 with the traffic, 1 at the shops, 2 against it, 3 at the road
enum { AT_FORE, AT_SHOPS, AT_BACK, AT_ROAD };
enum { A, B, C, D, E };
static Ped &hire(Scene &s, int slot, int kind, float x, float z, float h) {
    Ped &p = peds::extra(x, z); p.sc = (uint16_t)(s.sn * 8 + slot); p.h = p.hs = p.wantH = h; p.goSp = 0; if (kind == COP) { p.cop = true; p.hp = p.lastHp = 70; p.copCar = s.car[0]; } else if (kind == MEDIC) p.medic = true; return p;
}
static Ped &hireAt(Scene &s, int slot, int kind, float f, float r, float h) { float x, z; spot(s.s, f, r, x, z); return hire(s, slot, kind, x, z, h); }
static void pose(Ped &p, int full, int up = -1, int hands = -1) { if (p.full != full || p.upc != up) p.clipT = 0; p.full = (int8_t)full; p.upc = (int8_t)up; if (hands >= 0) p.hands = (uint8_t)hands; }
static void face(Ped &p, float x, float z) { if (fabsf(x - p.x) + fabsf(z - p.z) > 0.1f) p.wantH = atan2f(x - p.x, z - p.z); }
static void face(Ped &p, const Ped &q) { face(p, q.x, q.z); }
static void send(Ped &p, float x, float z, float sp) { p.goX = x; p.goZ = z; p.goSp = sp; p.jamT = p.sideT = 0; p.jamX = p.jamZ = 1e6f; }
static void send(Scene &s, Ped &p, float f, float r, float sp) { float x, z; spot(s.s, f, r, x, z); send(p, x, z, sp); }
static bool there(const Ped &p) { return p.goSp <= 0; }
// to the door, in, gone. True once they are
static bool board(Scene &s, int slot, Car *c, float side, float sp = 3.2f) {
    Ped *p = who(s, slot); if (!p) return true; if (!c || c->wrecked || p->state != PED_SCENE) return false; if (p->inT > 0) { if (p->inT > 0.12f && p->inT < 0.62f) swingDoor(*c, side, 0.05f); return false; }
    const CarType &ct = CAR_TYPES[c->type]; const float W = side * (ct.wid / 2 + 0.95f), f = carTall(c->type) ? ct.len * 0.5f - 2.4f : -0.60f, k = cosf(c->h), n = sinf(c->h), x = c->x + k * W + n * f, z = c->z - n * W + k * f; pose(*p, -1, -1, 0);
    if (dist(p->x, p->z, x, z) < 1.1f || (there(*p) && dist(p->x, p->z, x, z) < 2.6f) || s.t > 13) { p->x = x; p->z = z; p->h = p->hs = c->h; p->inT = 0.01f; p->outS = side; p->goSp = 0; return false; }
    if (there(*p) || fabsf(p->goX - x) + fabsf(p->goZ - z) > 0.6f) { float gx = x, gz = z; const float fwd = (p->x - c->x) * n + (p->z - c->z) * k, lat = (p->x - c->x) * k - (p->z - c->z) * n; if (lat * side < 0 && fabsf(fwd) < ct.len * 0.5f + 0.9f) { const float e = ct.len * 0.5f + 1.5f, q = fwd > f ? e : -e; gx = c->x + n * q + k * lat; gz = c->z + k * q - n * lat; if (fabsf(lat) < ct.wid) { gx += k * side * 1.6f; gz -= n * side * 1.6f; } } send(*p, gx, gz, sp); }   // round the end of it
    return false;
}
// ---------------------------------------------------------------- cars
static Car *car(Scene &s, int i) { return s.car[i] ? carById(s.car[i]) : 0; }
static bool park(Scene &s, int i, int type, float f, int crew) {
    Car c; c.type = type; float x, z; spot(s.s, f, 6.2f, x, z); c.x = x; c.z = z; c.y = world::height(x, z); c.h = s.s.h; c.color = rand() % 10; c.lights = true; c.cop = type == CAR_CRUISER; if (c.cop) { c.ai = AI_IDLE; c.hasDriver = true; c.crewOut = crew; } else c.ai = AI_NONE;
    if (cars.size() >= 84) return false; s.car[i] = cars[addCar(c)].id; s.hx[i] = x; s.hz[i] = z; return true;
}
static void driveOff(Car &c) { c.flash = c.siren = false; c.crewOut = 0; c.hasDriver = true; c.ai = AI_TRAFFIC; c.rib = -1; traffic::initLane(c); c.waitT = 0; }

// ---------------------------------------------------------------- a stretch of kerb with nobody on it
static bool clearRun(Site &s, float f0, float f1, float rad) {
    for (float r : {11.0f, 12.0f, 10.0f, 13.0f, 9.3f, 14.0f}) { bool ok = true; for (float f = f0; f <= f1 && ok; f += rad * 1.4f) { float x, z, qx, qz; spot(s, f, r, x, z); if (world::collide(x, z, rad, 0.6f, world::height(x, z), qx, qz)) ok = false; } if (ok) { s.lane = r; return true; } }
    return false;
}
static bool site(Site &s, float r0, float r1, float back, float fore, float room, bool hidden) {
    float bias = 1e9f; if (P.car >= 0 && fabsf(carSpeed(cars[P.car])) > 7) bias = atan2f(cars[P.car].vx, cars[P.car].vz);   // up ahead, if you're going somewhere
    for (int k = 0; k < (room > 0 ? 14 : 40); k++) {
        const float a = bias < 1e8f ? bias + (rnd() - 0.5f) * 1.5f : rnd() * 2 * PI, q = r0 + rnd() * (r1 - r0), px = P.x + sinf(a) * q, pz = P.z + cosf(a) * q; static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        const int d = rand() & 3, ix = (int)floorf((px - 8) / 96.f + 0.5f), iz = (int)floorf((pz - 8) / 96.f + 0.5f); const float lo = 15 + back, hi = 81 - fore; if (lo > hi) return false; const float al = lo + rnd() * (hi - lo);
        s.d = d; s.ux = (float)DX[d]; s.uz = (float)DZ[d]; s.rx = -s.uz; s.rz = s.ux; s.h = atan2f(s.ux, s.uz); s.x = ix * 96 + 8 + s.ux * al; s.z = iz * 96 + 8 + s.uz * al; s.back = back; s.fore = fore;
        float mx, mz; spot(s, 0, 10, mx, mz); const float dd = dist(mx, mz, P.x, P.z); if (dd < r0 * 0.75f || dd > r1 * 1.15f || world::districtAt(s.x, s.z) < 0) continue; bool ok = true;
        for (float f = -back; f <= fore && ok; f += 4) { float x, z; spot(s, f, 4, x, z); if (world::cellAt(x, z) != world::C_ROAD) ok = false; spot(s, f, 12, x, z); const uint8_t c = world::cellAt(x, z); if (c != world::C_WALK && c != world::C_PLAZA) ok = false; }
        for (float f = -room; f <= room && ok; f += 1.5f) for (float r = 9.3f; r < 11.6f && ok; r += 1.1f) { float x, z, qx, qz; spot(s, f, r, x, z); if (world::collide(x, z, 0.6f, 0.6f, world::height(x, z), qx, qz)) ok = false; }   // lamp posts, benches, somebody's stall
        if (!ok) continue; if (room > 0) for (auto &c : cars) { const float f = along(s, c.x, c.z), r = (c.x - s.x) * s.rx + (c.z - s.z) * s.rz; if (f > -room - 5.5f && f < room + 5.5f && r > 2.2f && r < 14 && (r > 5 || fabsf(carSpeed(c)) < 1)) { ok = false; break; } } if (!ok) continue;
        if (jobs::depotSpot(mx, mz, 16)) continue; for (auto &h : prop::houses) if (dist(h.x, h.z, mx, mz) < 11) ok = false; if (!ok) continue; if (rob::inActiveRoom(mx, mz)) continue;
        if (hidden) { float sx, sy; for (float f = -room; f <= room && ok; f += std::max(4.f, room)) { spot(s, f, 9, mx, mz); if (screenAt({mx, world::height(mx, mz) + 1, mz}, sx, sy)) ok = false; } if (!ok) continue; }
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- curtain
static void strike(Scene &s, bool hot) {   // everybody back to ordinary life. hot: you've done something, and they saw
    if (!s.kind) return;
    for (auto &p : peds::list) if (p.sc && p.sc / 8 == s.sn) {
        const bool lying = p.full == C_LIE || p.full == C_LIETHUMB || p.full == C_JOLT || p.full == C_DAZE; p.sc = 0; p.hands = 0; p.full = p.upc = -1; p.goSp = 0; p.ev = p.ev == 2 ? 0 : p.ev; if (p.lift > 0) { p.lift = 0; p.y = world::height(p.x, p.z); }
        if (p.state != PED_SCENE) continue; if (p.inT > 0) { p.gone = true; continue; }
        if (p.cop) { p.state = hot ? PED_COP_CHASE : p.copCar && carById(p.copCar) ? PED_COP_RETURN : PED_WALK; p.shootT = 0.9f; p.stateT = 0; }
        else if (hot || lying) { p.state = PED_FLEE; p.stateT = 5; p.fleeX = P.x; p.fleeZ = P.z; } else { p.state = PED_WALK; p.dir = s.s.d; }
    }
    for (int i = 0; i < 2; i++) if (Car *c = car(s, i)) { c->flash = false; if (c->driven) continue; if (c->cop) { int out = 0; for (auto &p : peds::list) out += p.cop && p.copCar == c->id && p.stateT > -900 && p.state != PED_DEAD; c->crewOut = out; if (c->crewOut <= 0 && c->ai == AI_IDLE) driveOff(*c); } else if (c->type == CAR_AMBULANCE) { const bool empty = !c->hasDriver; c->siren = false; if (empty) c->ai = AI_NONE; else driveOff(*c); } }
    s.kind = NONE; s.bed = s.load = false;
}
static void vanish(Scene &s) {   // nobody's looking: take the set away
    for (auto &p : peds::list) if (p.sc && p.sc / 8 == s.sn) { p.sc = 0; if (p.state == PED_SCENE) p.gone = true; }
    for (int i = 0; i < 2; i++) if (Car *c = car(s, i)) if (!c->driven && c->trunk.empty() && !c->job && c != (P.car >= 0 ? &cars[P.car] : 0)) removeCar((int)(c - &cars[0]));
    s.kind = NONE; s.bed = s.load = false;
}
static void next(Scene &s, int step = -1) { s.step = step < 0 ? s.step + 1 : step; s.t = 0; s.line = 0; s.lineT = 0; }
static bool at(const Scene &s, float x) { return s.t >= x && s.t - s.dt < x; }
// a back-and-forth: who | words, one line after the other. True when it's all been said
static bool chat(Scene &s, const char *const (*L)[2], int n, float gap = 0.35f) {
    if (s.line >= n && s.lineT <= 0) return true; if ((s.lineT -= s.dt) > 0) return false; if (s.line >= n) return true;
    const char *t = L[s.line][1]; say(s, L[s.line][0][0] - 'A', t); s.lineT = 1.35f + 0.052f * strlen(t) + gap; s.line++; return false;
}
#define TALK(T) T, (int)(sizeof T / sizeof T[0])

// ---------------------------------------------------------------- the law
static const char *const BREAK0[][2] = {{"A", "THAT'S MY FOURTH."}, {"B", "FOURTH TODAY?"}, {"A", "FOURTH SINCE YOU ASKED."}};
static const char *const BREAK1[][2] = {{"B", "WE'RE UNDERCOVER, RIGHT?"}, {"A", "WE'RE UNDER SUGAR."}};
static const char *const BREAK2[][2] = {{"A", "RADIO SAYS THERE'S A ROBBERY."}, {"B", "NOT IT."}, {"A", "NOT IT."}, {"B", "...SOMEBODY SHOULD GO."}};
static const char *const BREAK3[][2] = {{"B", "WHAT DO YOU WANT ON YOUR GRAVE?"}, {"A", "SPRINKLES."}};
static const char *const BREAK4[][2] = {{"A", "MY WIFE THINKS I CHASE CRIMINALS."}, {"B", "MINE THINKS I'M A DENTIST."}};
static const char *const TICK0[][2] = {{"C", "I WAS GONE TWO MINUTES!"}, {"A", "METER SAYS NINE DAYS."}, {"C", "THERE'S NO SIGN!"}, {"A", "YOU HIT THE SIGN. IT'S UNDER THE CAR."}};
static const char *const TICK1[][2] = {{"C", "DO YOU KNOW WHO I AM?"}, {"A", "'WHITE HATCHBACK, NO SHAME.'"}, {"C", "THAT'S NOT EVEN MY COLOR!"}, {"A", "I'LL ADD THAT."}};
static const char *const TICK2[][2] = {{"C", "PLEASE. IT'S MY MOTHER'S CAR."}, {"A", "SHE PARKS WORSE. SAY HI."}, {"C", "I'LL SEE YOU IN COURT!"}, {"A", "PARKING THERE'S SIXTY AN HOUR."}};
static const char *const LINE0[][2] = {{"A", "WALK THE LINE, PLEASE."}, {"C", "WHICH ONE?"}, {"A", "ALPHABET. BACKWARDS."}, {"C", "I CAN'T DO THAT SOBER."}};
static const char *const LINE1[][2] = {{"A", "HAD ANYTHING TO DRINK?"}, {"C", "JUST THE ONE."}, {"A", "ONE WHAT?"}, {"C", "BAR."}};
static const char *const LINE2[][2] = {{"A", "ARMS OUT. HEEL TO TOE."}, {"C", "I TEACH YOGA, OFFICER."}, {"B", "OH NO. SHE'S GOOD."}, {"A", "WRITE DOWN 'SHOWING OFF'."}};
static const char *const NAP0[][2] = {{"B", "THAT'S HIS THIRD MUSTACHE."}, {"B", "HE THINKS IT'S A TAN."}};
static const char *const NAP1[][2] = {{"B", "SHH. NIGHT SHIFT."}, {"B", "...IT STARTED AT NOON."}};
static const char *const SELF0[][2] = {{"C", "DO THE ARMS AGAIN!"}, {"A", "THIS ONE'S CALLED 'DUE PROCESS'."}, {"D", "IS THE GUN REAL?"}, {"A", "THE TAN ISN'T."}};
static const char *const SELF1[][2] = {{"A", "GET MY GOOD SIDE."}, {"C", "WHICH ONE IS IT?"}, {"A", "THE ONE WITH THE BADGE."}, {"D", "CAN YOU ARREST HIM? FOR THE PHOTO?"}};
static const char *const STR0[][2] = {{"A", "QUIET TONIGHT."}, {"B", "DON'T SAY THAT."}, {"A", "WHAT, 'QUIET'?"}, {"B", "NOW LOOK WHAT YOU'VE DONE."}};
static const char *const STR1[][2] = {{"B", "MY FEET HURT."}, {"A", "WE'VE GONE FORTY FEET."}, {"B", "THAT'S A LOT OF FEET."}};
static const char *const STR2[][2] = {{"A", "YOU EVER FIRE YOUR GUN?"}, {"B", "ONCE. AT A KITE."}, {"A", "DID YOU HIT IT?"}, {"B", "I HIT A CHURCH."}};
static const char *const MEET[] = {"MOVE ALONG. WE'RE WORKING.", "HI. YOU DIDN'T SEE US. WE DIDN'T SEE YOU.", "I DON'T SEE ANYTHING. DO YOU?", "WHATEVER IT IS, AFTER LUNCH.", "IS THAT HAIR REGISTERED?", "KEEP WALKING. YOU'RE DOING GREAT.", "WE'RE ONE SHORT FOR CARDS."};

// they notice you standing there; once each time you come up
static bool meet(Scene &s, int slot, float r, const char *line) {
    Ped *p = up_(s, slot); if (!p) return false; const float d = dist(p->x, p->z, P.x, P.z); if (s.met) { if (d > r * 1.8f) s.met = false; return false; }
    if (P.car >= 0 || d > r || s.near_ < 0.4f || s.lineT > 0.8f) return false; s.met = true; face(*p, P.x, P.z); pose(*p, -1, C_SALUTE, p->hands); say(s, slot, line); return true;
}
static bool law(Scene &s) {   // false: it's come apart
    Ped *a = up_(s, A), *b = up_(s, B), *c = up_(s, C); Car *k = car(s, 0); const float pd = dist(P.x, P.z, s.gx, s.gz); const bool close = pd < 40; if (s.kind != STROLL && s.kind != CHASE && s.kind != TICKET && s.kind != SELFIE && !k) return false;
    switch (s.kind) {
    case BREAK: {
        if (s.step == 0) { if (!a || !b) return false; if (close) { static const int N[] = {3, 2, 4, 2, 2}; static const char *const (*L[])[2] = {BREAK0, BREAK1, BREAK2, BREAK3, BREAK4}; if (chat(s, L[s.v % 5], N[s.v % 5]) && s.t > 9 && !s.met) { s.v++; next(s, 0); } }
            if (meet(s, B, 6, MEET[(s.v + serial) % 7])) s.lineT = 3; else if (!s.met && b->upc != C_SIP) { pose(*b, -1, C_SIP, 2); face(*b, *a); }
            if (s.T > 70 && s.lineT <= 0 && !s.met) { say(s, B, "RIGHT. ONE LAP, THEN LUNCH."); next(s, 1); } break; }
        if (s.t > 1.4f) { const bool x = board(s, A, k, 1), y = board(s, B, k, -1); if (x && y) { driveOff(*k); s.kind = NONE; } } break; }
    case TICKET: {
        Car *m = car(s, 1); if (!m || m->driven) return false; if (s.step < 3 && !a) return false; if (s.step != 0 && s.step != 5 && !c) return false;
        if (s.step == 0) { if (!c) return false; if ((close && s.t > 1.5f) || s.t > 40) { say(s, C, "NO NO NO NO NO!"); pose(*c, -1, C_WAVE, 0); send(s, *c, 2.5f, 9.6f, 5.2f); next(s); } }
        else if (s.step == 1) { if (there(*c)) { pose(*c, -1, C_TALKB); face(*c, *a); face(*a, *c); pose(*a, -1, C_WRITE, 1); next(s); } }
        else if (s.step == 2) { static const char *const (*L[])[2] = {TICK0, TICK1, TICK2}; if (chat(s, L[s.v % 3], 4)) { send(s, *a, 2.4f, 7.9f, 2.2f); pose(*a, -1, -1, 1); next(s); } }
        else if (s.step == 3) { if (a && there(*a) && !s.paper) { s.paper = true; audio::ui(1); face(*a, *c); pose(*a, -1, C_SALUTE, 0); say(s, A, "HAVE A MAGICAL DAY."); s.t = 0; } else if (s.paper && at(s, 1.6f) && a) { a->state = PED_WALK; a->dir = s.s.d; a->sc = 0; a->upc = -1; a->copCar = 0; send(s, *c, 0.2f, 8.0f, 2.6f); pose(*c, -1); next(s); } }
        else if (s.step == 4) { if (there(*c) && c->full != C_KICK) { c->wantH = yaw(s.s, AT_ROAD); s.t = 0; pose(*c, C_KICK); } else if (c->full == C_KICK) { if (at(s, 0.28f)) { m->alarmT = 4.5f; m->bump = 0.2f; audio::lock(2, m->x, m->z); } if (at(s, 0.45f)) say(s, C, "OW! MY TOE!", 1.6f); if (s.t > 2.6f) { say(s, C, "I'M SORRY, BABY. I'M SORRY."); next(s); } } }
        else if (s.t > 2.2f && board(s, C, m, 1)) { m->alarmT = 0; driveOff(*m); s.kind = NONE; s.car[1] = 0; }
        break; }
    case LINE: {
        Car *m = car(s, 1); if (!m) return false; if (s.step < 5 && (!a || !b || !c)) return false;
        if (s.step < 3) {   // up and down, nearly
            if (there(*c)) { const bool right = along(s.s, c->x, c->z) > 0; send(s, *c, right ? -4.4f : 4.4f, 10.9f, s.v == 2 ? 1.5f : 1.1f); pose(*c, -1, C_BALANCE); } if (s.v != 2) { const float w = sinf(s.T * 2.1f) * 0.9f * s.dt; c->x += s.s.rx * w; c->z += s.s.rz * w; } face(*a, *c); }
        if (s.step == 0) { if ((close && s.t > 1.2f) || s.t > 45) next(s); }
        else if (s.step == 1) { static const char *const (*L[])[2] = {LINE0, LINE1, LINE2}; if (chat(s, L[s.v % 3], 4)) next(s); }
        else if (s.step == 2) { if (s.t < 0.5f) break; c->goSp = 0; if (s.v == 2) { pose(*c, C_FLEX); face(*c, *a); say(s, C, "NAMASTE."); pose(*a, -1, C_LAUGH); pose(*b, -1, C_LAUGH, 0); face(*b, *c); } else { pose(*c, C_FALLF); audio::bodyFall(c->x, c->z); say(s, A, "NAILED IT."); pose(*b, -1, C_LAUGH, 0); face(*b, *c); } next(s); }
        else if (s.step == 3) { if (s.v == 2) { if (s.t > 3 && board(s, C, m, 1)) { driveOff(*m); s.car[1] = 0; say(s, B, "...SHE LEFT HER LICENSE."); next(s, 6); } } else if (at(s, 1.6f)) { send(*b, c->x - s.s.ux * 1.5f, c->z - s.s.uz * 1.5f, 2.4f); } else if (s.t > 2 && there(*b)) { pose(*b, C_KNEEL); face(*b, *c); if (s.t > 4.4f) { pose(*c, C_GETUPF); say(s, C, "IS THIS MY RIDE?"); next(s); } } }
        else if (s.step == 4) { if (s.t > 1.5f) { pose(*c, -1, C_CUFFED); pose(*b, -1, C_PUSH); const bool in = board(s, C, k, -1, 2.0f); if (c) pose(*c, -1, C_CUFFED); if (!in && c) send(*b, c->x - sinf(c->h) * 1.5f, c->z - cosf(c->h) * 1.5f, 2.2f); if (c && c->inT > 0.05f) next(s, 5); } }
        else if (s.step == 5) { if (s.t > 1 && !who(s, C)) next(s, 6); }
        else if (s.t > 2.2f) { const bool x = board(s, A, k, 1), y = board(s, B, k, -1); if (x && y) { driveOff(*k); s.kind = NONE; s.car[1] = 0; } }
        break; }
    case CHASE: {
        Ped *r = who(s, C); if (!r) return s.step >= 6; if (s.step < 2 && (r->state == PED_DOWN || r->state == PED_HANDSUP)) { next(s, 8); }   // you got him
        s.gx = r->x; s.gz = r->z; if (s.step < 6 && !a) return false; const float fr = along(s.s, r->x, r->z), end = s.s.fore;
        if (s.step == 0) { if (r->state != PED_SCENE) return false; if (pd < 62 || s.t > 25) { say(s, A, "STOP! POLICE!"); send(s, *r, end, s.s.lane, 6.1f); r->hands = 9; send(s, *a, end, s.s.lane, 6.35f); if (b) send(s, *b, end, s.s.lane + 0.3f, 5.5f); next(s); } }
        else if (s.step == 1) {
            if (r->state != PED_SCENE) return false; if (at(s, 1.4f)) say(s, C, s.f0 ? "I'M AN ARTIST!" : "IT WAS LIKE THAT WHEN I GOT HERE!"); if (at(s, 3.0f)) say(s, A, "I JUST HAD THESE PANTS CLEANED!");
            if (b && s.t > 4.2f && b->full != C_HUFF) { b->goSp = 0; pose(*b, C_HUFF); say(s, B, "GO ON... WITHOUT ME..."); }
            const float gap = dist(a->x, a->z, r->x, r->z); if (s.v == 0 && (gap < 2.4f || fr > end - 10)) { send(*a, r->x, r->z, 9); r->goSp = 0; r->hands = 0; pose(*r, C_FALLF); pose(*a, C_FALLF); a->goSp = 0; a->x += (r->x - a->x) * 0.5f; a->z += (r->z - a->z) * 0.5f; audio::punch(true, r->x, r->z); audio::bodyFall(r->x, r->z); fx::dust({r->x, r->y + 0.4f, r->z}); next(s, 2); }
            else if (s.v == 1 && s.t > 5.2f) { a->goSp = 0; pose(*a, C_FALLF); audio::bodyFall(a->x, a->z); say(s, A, "MY KNEE! MY OTHER KNEE!"); r->goSp = 0; next(s, 5); }
        }
        else if (s.step == 2) { if (at(s, 1.2f)) { pose(*a, C_GETUPF); } if (at(s, 2.2f)) { a->x += s.s.rx * 0.4f; a->z += s.s.rz * 0.4f; face(*a, *r); pose(*a, C_KNEEL); say(s, A, s.f0 ? "YOU HAVE THE RIGHT TO REMAIN NAKED." : "YOU HAVE THE RIGHT TO REMAIN SEATED."); if (b) { pose(*b, -1); send(*b, r->x - s.s.ux * 2, r->z - s.s.uz * 2, 2.6f); } } if (s.t > 4 && b && there(*b) && b->full != C_HUFF) { say(s, B, "WE GOT HIM."); pose(*b, C_HUFF); s.t = 6; } if (at(s, 8) || s.t > 14) { say(s, A, "'WE'?"); pose(*r, C_GETUPF); pose(*a, -1); next(s); } }
        else if (s.step == 3) { if (s.t > 1.4f) { pose(*r, -1, C_CUFFED); send(s, *r, end + 4, s.s.lane, 1.7f); send(s, *a, end + 2, s.s.lane, 1.7f); pose(*a, -1, C_PUSH); if (b) { pose(*b, -1, C_LAUGH); send(s, *b, end, s.s.lane + 1.2f, 1.6f); } next(s); } }
        else if (s.step == 4) { if (there(*r) || s.t > 20) { r->state = PED_WALK; for (int q : {A, B}) if (Ped *o = up_(s, q)) { o->state = PED_WALK; o->dir = s.s.d; o->upc = o->full = -1; o->sc = 0; } r->sc = 0; r->dir = s.s.d; r->ev = 0; s.kind = NONE; } }   // off round the corner together
        else if (s.step == 5) { if (r->state != PED_SCENE) return false; if (at(s, 0.5f)) { r->hands = 0; r->wantH = yaw(s.s, AT_BACK); pose(*r, C_DANCE); say(s, C, "TOO SLOW! TOO MANY DONUTS!"); } if (at(s, 2.0f)) pose(*a, C_GETUPF); if (at(s, 3.6f)) { pose(*a, C_HUFF); say(s, A, "...LET'S SAY IT WAS TWO GUYS."); r->state = PED_FLEE; r->stateT = 7; r->fleeX = a->x; r->fleeZ = a->z; r->sc = 0; r->ev = 0; r->full = -1; s.step = 6; s.t = 0; } }
        else if (s.step == 8) {   // you put him on the floor
            r->stateT = std::max(r->stateT, 3.f); if (s.t < 0.6f) break; if (!s.paper) { s.paper = true; send(*a, r->x + s.s.ux * 1.4f, r->z + s.s.uz * 1.4f, 6); if (b) { pose(*b, -1); send(*b, r->x - s.s.ux * 1.6f, r->z - s.s.uz * 1.6f, 3); } s.t = 0.6f; }
            if (there(*a) && a->full != C_KNEEL) { pose(*a, C_KNEEL); face(*a, *r); say(s, A, "NICE HIT. WE SAW NOTHING."); wallet::earn(60); showPopup("GOOD CITIZEN +$60"); audio::ui(3); } if (a->full == C_KNEEL && a->clipT > 4) { r->state = PED_SCENE; r->lie = 0; r->hands = 0; pose(*r, C_GETUPF); pose(*a, -1); next(s, 3); } if (s.t > 16) return false; }
        break; }
    case NAP: {
        if (!b && s.step == 0) return false; if (!b) { if (s.t > 3.2f && board(s, B, k, -1)) { driveOff(*k); s.kind = NONE; } break; } static const char *const (*L[])[2] = {NAP0, NAP1}; if (at(s, 0.5f) || (s.met == false && b->upc == C_SALUTE)) { face(*b, k->x, k->z); pose(*b, -1, C_WRITE, 6); }
        if (s.step == 0) { if (close && chat(s, L[s.v & 1], 2) && s.t > 10) { s.v++; pose(*b, -1, C_LAUGH, 6); next(s, 0); } if (fmodf(s.T, 2.2f) < s.dt) sayId(0xFFF0 + 1, "Z Z Z", 1.7f); if (meet(s, B, 6, "YOU SAW NOTHING. THAT'S AN ORDER.")) s.lineT = 3; if (s.T > 60 && !s.met) { sayId(0xFFF0 + 1, "WHO'S-- WHY ARE YOU LAUGHING?", 3); pose(*b, -1, C_LAUGH, 0); next(s); } }
        else if (s.t > 3.2f && board(s, B, k, -1)) { driveOff(*k); s.kind = NONE; }
        break; }
    case DANCE: {
        if (s.step == 2) { if (board(s, A, k, 1)) { driveOff(*k); s.kind = NONE; } break; }
        if (!a) return false; const float d = dist(a->x, a->z, P.x, P.z); if (s.step == 0) { if (a->full != C_DANCE) { pose(*a, C_DANCE, -1, 0); if (s.T > 5) say(s, A, "...OKAY. FROM THE TOP."); } if (fmodf(s.T, 2.8f) < s.dt && close) { static const char *N[] = {"HUH! YEAH!", "WORK IT, OFFICER", "AND TURN!", "BADGE BADGE BADGE"}; say(s, A, N[(int)(s.T / 2.8f) & 3], 1.6f); }
            if (P.car < 0 && d < 9 && s.near_ > 0.3f) { face(*a, P.x, P.z); pose(*a, -1, C_LISTEN); static const char *N[] = {"NOTHING TO SEE HERE.", "I WAS STRETCHING.", "THAT WAS A BEE.", "YOU CAN'T PROVE THAT."}; say(s, A, N[s.v++ & 3]); next(s); } }
        else { if (d < 9) face(*a, P.x, P.z); if (d > 14 && s.t > 2.5f) next(s, 0); }
        if (s.T > 80 && s.step == 0 && d > 14) { say(s, A, "THANK YOU. I'M HERE ALL SHIFT."); next(s, 2); }
        break; }
    case SELFIE: {
        Ped *d = up_(s, D); if (!a || !c || !d) return false; if (s.step == 0) { if (close) { static const char *const (*L[])[2] = {SELF0, SELF1}; if (chat(s, L[s.v & 1], 4) && s.t > 11) { s.v++; next(s, 0); } if (at(s, 5)) { pose(*d, C_IDLEPHOTO); pose(*c, -1, C_LAUGH); } } if (meet(s, A, 5, "BACK OF THE LINE, MISS.")) s.lineT = 3; else if (!s.met && a->full != C_FLEX) { pose(*a, C_FLEX); a->wantH = yaw(s.s, AT_SHOPS); } if (s.T > 60 && !s.met) { say(s, A, "FAN CLUB MEETS TUESDAYS."); next(s); } }
        else if (s.t > 2) { a->copCar = 0; strike(s, false); }
        break; }
    case STROLL: {
        if (!a || !b) return false; s.gx = a->x; s.gz = a->z; if (s.step == 0) { const float e = s.s.fore; if (there(*a)) { if (s.t > 1 && fabsf(along(s.s, a->x, a->z) - e) < 1.2f) { a->copCar = b->copCar = 0; strike(s, false); break; } send(s, *a, e, 10.6f, 1.55f); send(s, *b, e - 0.2f, 12.3f, 1.55f); }
            if (close && !s.met) { static const char *const (*L[])[2] = {STR0, STR1, STR2}; static const int N[] = {4, 3, 4}; chat(s, L[s.v % 3], N[s.v % 3]); }
            const float hr = minutes / 60; const char *hi = s.v % 3 == 0 ? (hr < 5 ? "BIT LATE FOR A WALK, MISS." : hr < 12 ? "MORNING, MISS. STAY LEGAL." : hr < 18 ? "AFTERNOON. NICE DAY FOR A CRIME." : "EVENING. MIND HOW YOU GO.") : MEET[(s.v + 4) % 7];
            if (meet(s, A, 5.5f, hi)) { a->goSp = b->goSp = 0; face(*b, P.x, P.z); next(s, 1); } }
        else if (s.t > 2.6f) { pose(*a, -1); next(s, 0); }
        break; }
    }
    return true;
}

// ---------------------------------------------------------------- the ambulance
static const char *const WHY0[][2] = {{"D", "HE JUST WENT DOWN!"}, {"D", "NO, I DON'T KNOW HIM."}, {"D", "...IS HE USING THOSE SHOES?"}};
static const char *const WHY1[][2] = {{"D", "HE OPENED HIS RENT RENEWAL."}, {"D", "IT WAS SO QUICK."}};
static const char *const WHY2[][2] = {{"D", "HE SAID 'WATCH THIS'."}, {"D", "SO WE WATCHED THIS."}};
static const char *const WHY3[][2] = {{"D", "HE ATE THE SAMPLE."}, {"D", "IT WAS A CANDLE."}};
static const char *const LUN0[][2] = {{"C", "HELLO?"}, {"A", "WE'RE ON LUNCH, SIR."}, {"C", "IT'S BEEN AN HOUR."}, {"B", "IT'S A BIG BURRITO."}};
static const char *const LUN1[][2] = {{"C", "IS IT BAD?"}, {"A", "IT'S AMAZING. IT'S THE SALSA."}, {"C", "I MEANT MY LEG."}, {"B", "OH. YEAH. THAT'S BAD."}};
static const char *const LUN2[][2] = {{"C", "I CAN SEE A LIGHT."}, {"B", "THAT'S THE BURRITO TRUCK."}, {"C", "IT'S BEAUTIFUL."}};
static void bedAt(Scene &s, float x, float z, float h) { s.bx = x; s.bz = z; s.bh = h; s.gx = x; s.gz = z; }
static void onBed(Scene &s, Ped &c, int full) {   // the clips lie people with their feet where they stood: hips over the middle of it
    s.load = true; c.lift = 1.02f; c.h = c.hs = c.wantH = wrapAngle(s.bh); c.goSp = 0; c.x = s.bx + sinf(s.bh) * 1.05f; c.z = s.bz + cosf(s.bh) * 1.05f; c.y = world::height(s.bx, s.bz) + c.lift; if (c.full != full) pose(c, full, -1, 0); }
static void rear(const Car &k, float back, float &x, float &z) { const float L = CAR_TYPES[k.type].len * 0.5f + back; x = k.x - sinf(k.h) * L; z = k.z - cosf(k.h) * L; }
static bool medic(Scene &s) {
    Ped *a = up_(s, A), *b = up_(s, B), *c = up_(s, C); Car *k = car(s, 0); const float pd = dist(P.x, P.z, s.gx, s.gz); const bool close = pd < 40;
    switch (s.kind) {
    case CALLOUT: {
        if (s.step > 0 && (!k || k->wrecked || k->driven)) return false; if (!c && s.step < 6) return false; const float hx = c ? c->x - sinf(c->h) * 1.35f : s.gx, hz = c ? c->z - cosf(c->h) * 1.35f : s.gz, cx = c ? cosf(c->h) : 1, cz = c ? -sinf(c->h) : 0;   // where their chest is, and which way is beside it
        if (s.step <= 1) if (Ped *d = up_(s, D)) { if (close && !s.real) { static const char *const (*L[])[2] = {WHY0, WHY1, WHY2, WHY3}; static const int N[] = {3, 2, 2, 2}; if (s.tries == 0 && chat(s, L[s.v % 4], N[s.v % 4])) s.tries = 1; } face(*d, hx, hz); }
        if (s.step == 0) {   // somebody's rung for it
            if (!s.real && !close && s.t < 14) break; if (s.t < 1.5f || cars.size() >= 84) break; Car m; bool ok = false; float x, z;
            for (float back : {92.f, 112.f, 74.f}) { spot(s.s, -back, 3.6f, x, z); float sx, sy; if (world::cellAt(x, z) != world::C_ROAD || screenAt({x, world::height(x, z) + 1, z}, sx, sy)) continue; bool clear = true; for (auto &o : cars) if (fabsf(o.x - x) < 9 && fabsf(o.z - z) < 9) clear = false; if (!clear) continue; m = Car(); m.x = x; m.z = z; m.h = s.s.h; ok = true; break; }
            if (!ok) ok = traffic::laneSpawn(80, 150, m, false); if (!ok) break; m.type = CAR_AMBULANCE; m.color = 0; m.y = world::height(m.x, m.z); m.hasDriver = true; m.lights = true; m.siren = true; m.vx = sinf(m.h) * 12; m.vz = cosf(m.h) * 12; m.ai = AI_CREW; m.goMode = 0; m.goFast = true; traffic::initLane(m);
            spot(s.s, along(s.s, hx, hz) + 5.5f, 4.6f, x, z); if (s.real && world::cellAt(x, z) != world::C_ROAD && !world::nearestCell(hx, hz, world::C_ROAD, 60, x, z)) return false; m.goX = x; m.goZ = z; s.car[0] = cars[addCar(m)].id; s.tries = 0; next(s); }
        else if (s.step == 1) {
            const float d = dist(k->x, k->z, hx, hz); if (k->ai != AI_CREW) return false; k->pullOver = k->goMode == 1 && s.t > 0.3f && k->pullOver; s.stuck = fabsf(carSpeed(*k)) < 1.2f ? s.stuck + s.dt : 0; if (k->goMode == 0 && d < 34 && s.stuck > 3.5f) k->goMode = 1; if (k->goMode == 0 && d < 8.5f) { k->goMode = 1; k->pullOver = true; }
            if (s.t > 24 && d > 26) { float sx, sy, x, z; spot(s.s, along(s.s, hx, hz) - 5, 5.6f, x, z); if (world::cellAt(x, z) == world::C_ROAD && !screenAt({x, world::height(x, z), z}, sx, sy) && !screenAt({k->x, k->y, k->z}, sx, sy)) { k->x = x; k->z = z; k->h = s.s.h; k->y = world::height(x, z); k->vx = k->vz = 0; k->goMode = 1; } else if (s.t > 50) return false; }
            if (k->goMode == 1 && fabsf(carSpeed(*k)) < 0.6f && d < 40) { k->siren = false; k->flash = true; k->hasDriver = false; k->vx = k->vz = 0; const float W = CAR_TYPES[k->type].wid / 2 + 1.2f; for (int q = 0; q < 2; q++) { const float sd = q ? -1.f : 1.f; Ped &m = hire(s, q, MEDIC, k->x + cosf(k->h) * W * sd, k->z - sinf(k->h) * W * sd, k->h); m.look = (m.look & 0x3FFFFFFF) * 2 + q; if (q) m.hands = 4; peds::outOf(m, *k, sd); } next(s); } }
        else if (s.step == 2) { if (!a || !b) return false; if (at(s, 0.6f)) { send(*a, hx + cx * 1.5f, hz + cz * 1.5f, 5.4f); send(*b, hx - cx * 1.5f, hz - cz * 1.5f, 5.0f); say(s, A, "STAND BACK! WE'VE SEEN THE SHOW!"); }
            if (s.t > 0.8f && there(*a) && there(*b)) { face(*a, hx, hz); face(*b, hx, hz); pose(*a, C_CPR); pose(*b, C_KNEEL, -1, 0); next(s); } else if (s.t > 14) { a->x = hx + cx * 1.5f; a->z = hz + cz * 1.5f; b->x = hx - cx * 1.5f; b->z = hz - cz * 1.5f; a->goSp = b->goSp = 0; } }
        else if (s.step == 3) { if (!a || !b) return false; if (c->state != PED_SCENE) return false; if (at(s, 2.4f)) { pose(*b, C_ZAP, -1, 3); say(s, B, s.tries ? "CLEAR! AGAIN!" : "CLEAR!", 1.1f); } if (at(s, 3.22f)) { pose(*c, C_JOLT); fx::sparks({hx, c->y + 0.7f, hz}); audio::punch(true, hx, hz); pose(*a, C_KNEEL); if (Ped *d = up_(s, D)) pose(*d, -1, C_LISTEN); }
            if (at(s, 4.1f)) { pose(*c, C_LIE); pose(*b, C_KNEEL, -1, 0); } if (s.t > 4.6f) { if (++s.tries < 2 + (s.v & 1)) { pose(*a, C_CPR); s.t = 0.6f; if (s.tries == 1) say(s, A, "DID YOU PLUG IT IN?"); } else { pose(*c, C_DAZE); next(s); } } }
        else if (s.step == 4) { if (!a || !b) return false; if (at(s, 0.4f)) { static const char *N[] = {"DID ANYONE MOVE MY SCOOTER?", "DID I WIN?", "TELL MY BOSS I'M STILL DEAD.", "WHO ARE YOU? WHO AM I? IS THERE SOUP?"}; say(s, C, s.real && pd < 22 ? "IT WAS HER! SHE DID IT!" : N[s.v % 4]); } if (at(s, 1.2f)) { pose(*a, C_KNEEL); }
            if (at(s, 2.8f)) say(s, A, s.real && pd < 22 ? "DELIRIOUS. MORNING, MISS." : "ALIVE. WELL. BACK, ANYWAY."); if (at(s, 5.0f)) { if (s.v % 2 == 0) { say(s, C, "HOW MUCH IS THE AMBULANCE?"); next(s, 5); } else { say(s, A, "GET THE BED."); float x, z; rear(*k, 1.6f, x, z); pose(*b, -1); pose(*a, -1); face(*a, hx, hz); send(*b, x, z, 4.2f); next(s, 8); } } }
        else if (s.step == 5) { if (!a || !b) return false; if (at(s, 1.9f)) { static const char *N[] = {"$4,812. PLUS THE SIREN.", "WHAT DO YOU HAVE?", "$3,900. IT'S $90 WITHOUT US."}; pose(*a, -1); say(s, A, N[s.v / 2 % 3]); } if (at(s, 3.8f)) { pose(*c, C_GETUPB); say(s, C, "I'M CURED!"); } if (s.t > 4.7f) { c->sc = 0; c->state = PED_FLEE; c->stateT = 9; c->fleeX = k->x; c->fleeZ = k->z; c->full = -1; c->hp = c->lastHp = 40; pose(*b, -1); next(s, 6); } }
        else if (s.step == 6) { if (!a || !b) return false; if (at(s, 1.2f)) { face(*a, *b); face(*b, *a); say(s, B, "THAT'S THREE TODAY."); } if (at(s, 3.2f)) say(s, A, "WE SHOULD PUT IT ON THE VAN."); if (s.t > 5.2f) next(s, 7); }
        else if (s.step == 7) { const bool x = board(s, A, k, 1), y = board(s, B, k, -1); if (x && y) { if (Ped *d = up_(s, D)) { d->state = PED_WALK; d->sc = 0; d->upc = d->full = -1; } k->hasDriver = true; k->flash = false; if (s.load) { k->ai = AI_CREW; k->siren = true; k->goFast = true; k->goMode = 0; k->goX = 2640; k->goZ = 1720; next(s, 12); } else { driveOff(*k); s.kind = NONE; } } }
        else if (s.step == 8) { if (!a || !b) return false; if (there(*b) || s.t > 9) { float x, z; rear(*k, 1.2f, x, z); s.bed = true; s.load = false; bedAt(s, x, z, k->h); audio::door(false, x, z); pose(*b, -1, C_PUSH); next(s); } }
        else if (s.step == 9 || s.step == 11) {   // B pushes, the bed's a yard and a half in front
            if (!a || !b) return false; float tx = hx + cx * 1.7f, tz = hz + cz * 1.7f; if (s.step == 11) rear(*k, 0.6f, tx, tz); const float dx = tx - s.bx, dz = tz - s.bz, l = sqrtf(dx * dx + dz * dz); if (l > 0.35f && s.t < 14) { const float v = std::min(2.7f, 0.5f + l), h = atan2f(dx, dz); s.bh = wrapAngle(s.bh + clampf(wrapAngle(h - s.bh), -2.6f * s.dt, 2.6f * s.dt)); bedAt(s, s.bx + dx / l * v * s.dt, s.bz + dz / l * v * s.dt, s.bh); s.roll += v * s.dt; }
            send(*b, s.bx - sinf(s.bh) * 2.1f, s.bz - cosf(s.bh) * 2.1f, 3.6f); if (l <= 0.4f || s.t >= 14) { b->goSp = 0; b->wantH = s.bh; } if (s.step == 11) { onBed(s, *c, C_LIETHUMB); send(*a, s.bx + cosf(s.bh) * 1.6f, s.bz - sinf(s.bh) * 1.6f, 3.4f); if (at(s, 1.6f)) say(s, C, "DO I GET THE SIREN?"); if (at(s, 3.4f)) say(s, A, "SIREN'S EXTRA."); }
            if (l <= 0.4f || s.t >= 14) { if (s.step == 9) { next(s); pose(*c, C_GETUPB); } else { c->gone = true; c->sc = 0; s.bed = false; audio::door(true, k->x, k->z); pose(*a, -1); pose(*b, -1); next(s, 7); } } }
        else if (s.step == 10) { if (!a || !b) return false; if (at(s, 0.7f)) { onBed(s, *c, C_LIETHUMB); say(s, C, "THIS IS NICER THAN MY APARTMENT."); } if (s.t > 2.6f) next(s); }
        else if (s.step == 12) { s.gx = k->x; s.gz = k->z; if (dist(k->x, k->z, P.x, P.z) > 125 || s.t > 60) { driveOff(*k); s.kind = NONE; } }
        break; }
    case LUNCH: {
        if (!a || !b || !c || !k || k->driven) return false; onBed(s, *c, C_LIETHUMB); if (s.step == 0) { if (close) { static const char *const (*L[])[2] = {LUN0, LUN1, LUN2}; static const int N[] = {4, 4, 3}; if (chat(s, L[s.v % 3], N[s.v % 3], 0.6f) && s.t > 12) { s.v++; next(s, 0); } } if (P.car < 0 && dist(P.x, P.z, a->x, a->z) < 5.5f && !s.met && s.lineT < 0.8f && s.near_ > 0.4f) { s.met = true; say(s, A, "TAKE A NUMBER."); s.lineT = 2.5f; } else if (s.met && dist(P.x, P.z, a->x, a->z) > 9) s.met = false;
            if (s.T > 75) { say(s, B, "OKAY. WHERE DID WE LEAVE HIM?"); next(s); } }
        else if (s.t > 2.4f) { pose(*a, -1, -1, 0); pose(*b, -1, C_PUSH, 0); float x, z; rear(*k, 1.2f, x, z); s.kind = CALLOUT; s.step = 11; s.t = 0; s.v = 1; a->x += s.s.rx * 0.6f; }
        break; }
    case RUNAWAY: {
        if ((s.step < 2 && !c) || (s.step < 3 && (!a || !b))) return false; const float f = along(s.s, s.bx, s.bz);
        if (s.step == 0) { onBed(s, *c, C_LIE); if (pd < 58 || s.t > 25) { say(s, B, "DID YOU PUT THE BRAKE ON?"); next(s); } }
        else if (s.step == 1) { onBed(s, *c, C_LIE); if (at(s, 1.4f)) say(s, A, "WHAT BRAKE?"); if (s.t > 1.9f) {
                s.bv = std::min(8.8f, s.bv + 3.0f * s.dt); if (at(s, 3.0f)) say(s, C, "WHEEEEEEE!"); if (at(s, 5.4f)) say(s, A, "STOP THAT MAN!"); bedAt(s, s.bx + s.s.ux * s.bv * s.dt, s.bz + s.s.uz * s.bv * s.dt, s.s.h); s.roll += s.bv * s.dt; onBed(s, *c, C_LIE); if (fmodf(s.t, 0.5f) < s.dt) peds::scare(s.bx + s.s.ux * 5, s.bz + s.s.uz * 5, 2.6f);
                if (at(s, 2.3f)) { send(s, *a, s.s.fore - 3, s.s.lane + 0.6f, 6.4f); a->upc = C_WAVE; send(s, *b, s.s.fore - 5, s.s.lane - 0.6f, 5.7f); } const float px = P.x - s.bx, pz = P.z - s.bz, ahead = px * s.s.ux + pz * s.s.uz, side = px * s.s.rx + pz * s.s.rz;
                if (P.car < 0 && P.downT <= 0 && ahead > 0.4f && ahead < 2.5f && fabsf(side) < 1.2f) { s.bv = 0; say(s, C, "MY HERO!"); wallet::earn(75); showPopup("CAUGHT A RUNAWAY PATIENT +$75"); audio::ui(3); playerEmote(EM_CHEER); next(s, 4); }
                else if (f > s.s.fore - 2.2f) { fx::dust({s.bx, world::height(s.bx, s.bz) + 0.4f, s.bz}); audio::punch(true, s.bx, s.bz); c->lift = 0; c->y = world::height(c->x, c->z); c->full = -1; s.load = false; peds::flingPed(*c, s.s.ux * 9, s.s.uz * 9, 6.0f, false); c->stateT = 1.6f; next(s); } } }
        else if (s.step == 2) { Ped *q = who(s, C); if (!q || q->state == PED_DEAD) return false; if (s.t > 2.2f && q->state != PED_DOWN) { q->state = PED_SCENE; q->goSp = 0; q->lie = 0; q->wantH = yaw(s.s, AT_BACK); pose(*q, C_DANCE); say(s, C, "AGAIN! AGAIN!"); next(s); } }
        else if (s.step == 3 || s.step == 4) { if (a && there(*a) && a->full != C_HUFF) { a->upc = -1; pose(*a, C_HUFF); say(s, A, s.step == 4 ? "OH THANK GOD. PAPERWORK." : "I THINK... I NEED... AN AMBULANCE."); } if (b && there(*b) && b->full != C_HUFF) pose(*b, C_HUFF); if (s.step == 4 && c) { if (a && dist(a->x, a->z, s.bx, s.bz) < 4.f) a->goSp = 0; if (b && dist(b->x, b->z, s.bx, s.bz) < 5.f) b->goSp = 0; onBed(s, *c, C_LIETHUMB); } if (s.t > 14) { if (c && s.step == 4) { next(s, 5); break; } strike(s, false); } }
        else if (s.step == 5) { if (!a || !b || !c) return false; onBed(s, *c, C_LIETHUMB); pose(*b, -1, C_PUSH); pose(*a, -1, -1); s.bv = std::min(1.6f, s.bv + s.dt); const float e = s.s.fore - 0.5f; if (f < e) bedAt(s, s.bx + s.s.ux * s.bv * s.dt, s.bz + s.s.uz * s.bv * s.dt, s.s.h); onBed(s, *c, C_LIETHUMB); send(*b, s.bx - s.s.ux * 2.1f, s.bz - s.s.uz * 2.1f, 2.6f); send(*a, s.bx + s.s.rx * 1.6f, s.bz + s.s.rz * 1.6f, 2.4f); }
        break; }
    }
    return true;
}

// ---------------------------------------------------------------- setting one up
static int nakedLook() { static int L = -1; if (L < 0) { L = 1; for (int i = 1; i < 4000; i++) if (!strncmp(cast::recipeName(cast::who((uint32_t)i, CIV).recipe), "naked", 5)) { L = i; break; } } return L; }
static int lookOf(bool fem) { int L = rand(); for (int i = 0; i < 20 && cast::who((uint32_t)L, CIV).fem != fem; i++) L = rand(); return L; }
static bool raise(Scene &s, int kind, bool near_) {
    static const float ROOM[NKIND] = {0, 6, 7, 14, 0, 5, 6, 5, 5, 6, 9, 0}; const float r0 = near_ ? 13.f : 60.f, r1 = near_ ? 34.f : 112.f; Scene n; n.kind = kind; n.sn = (uint16_t)(1 + serial % 8000); n.v = rand() % 6; Site &q = n.s; const bool hide = !near_;
    if (kind == CHASE || kind == RUNAWAY) {   // it goes past you: a whole block of pavement, starting out of sight
        bool ok = false; for (int k = 0; k < 10 && !ok; k++) { if (!site(q, 5, 52, 30, 32, 0, false) || !clearRun(q, -29, 31, kind == RUNAWAY ? 0.95f : 0.6f)) continue; float x, z, sx, sy; spot(q, -30, 10, x, z); if (!near_ && (screenAt({x, world::height(x, z) + 1, z}, sx, sy) || dist(x, z, P.x, P.z) < 34)) continue; if (kind == RUNAWAY) { float ex, ez; spot(q, 30, 10, ex, ez); if (world::height(x, z) - world::height(ex, ez) < 2.6f) continue; } ok = true; } if (!ok) return false;
    } else if (!site(q, r0, r1, kind == STROLL ? 24.f : kind == TICKET ? 22.f : ROOM[kind] + 2, kind == STROLL ? 28.f : ROOM[kind] + 2, ROOM[kind], hide)) return false;
    s = n; serial++; spot(q, 0, 10, s.gx, s.gz);
    switch (kind) {
    case BREAK: { if (!park(s, 0, CAR_CRUISER, 0, 2)) { s.kind = NONE; return false; } pose(hireAt(s, A, COP, 0.9f, 7.95f, yaw(q, AT_SHOPS)), C_LEAN); Ped &b = hireAt(s, B, COP, 1.7f, 10.5f, yaw(q, AT_ROAD)); pose(b, -1, C_SIP, 2); s.f0 = rand() % 3; break; }
    case TICKET: { static const int T[] = {CAR_PICO, CAR_FEROCE, CAR_CROUTON, CAR_VELA, CAR_BISON}; if (!park(s, 1, T[rand() % 5], 0, 0)) { s.kind = NONE; return false; } if (Car *m = car(s, 1)) m->locked = true; pose(hireAt(s, A, COP, 0.2f, 8.6f, yaw(q, AT_ROAD)), -1, C_WRITE, 1); pose(hireAt(s, C, CIV, -19, 12.2f, yaw(q, AT_SHOPS)), -1, C_PHONE); break; }
    case LINE: { static const int T[] = {CAR_FEROCE, CAR_VELA, CAR_PICO, CAR_THUNDER}; s.v %= 3; if (!park(s, 0, CAR_CRUISER, -11.6f, 2) || !park(s, 1, T[rand() % 4], 1.0f, 0)) { vanish(s); return false; } if (Car *k = car(s, 0)) k->flash = true; pose(hireAt(s, A, COP, 0, 8.5f, yaw(q, AT_SHOPS)), -1, C_LISTEN); pose(hireAt(s, B, COP, -4.6f, 8.7f, yaw(q, AT_SHOPS)), -1, C_WRITE, 1); { Ped &c = hireAt(s, C, CIV, -4.2f, 10.9f, yaw(q, AT_FORE)); c.look = lookOf(s.v == 2); pose(c, -1, C_BALANCE); } break; }
    case CHASE: { s.v = rnd() < 0.68f ? 0 : 1; s.f0 = rnd() < 0.55f; Ped &r = hireAt(s, C, CIV, -24, q.lane, q.h); r.ev = 2; r.look = s.f0 ? nakedLook() : lookOf(false); Ped &a = hireAt(s, A, COP, -28.5f, q.lane, q.h); a.copCar = 0; Ped &b = hireAt(s, B, COP, -30.5f, q.lane, q.h); b.copCar = 0; spot(q, -24, q.lane, s.gx, s.gz); break; }
    case NAP: { if (!park(s, 0, CAR_CRUISER, 0, 1)) { s.kind = NONE; return false; } pose(hireAt(s, B, COP, 0.1f, 8.1f, yaw(q, AT_ROAD)), -1, C_WRITE, 6); break; }
    case DANCE: { if (!park(s, 0, CAR_CRUISER, 0, 1)) { s.kind = NONE; return false; } if (Car *k = car(s, 0)) { swingDoor(*k, -1, 99); } pose(hireAt(s, A, COP, 0.6f, 10.6f, yaw(q, AT_SHOPS)), C_DANCE); break; }
    case SELFIE: { Ped &a = hireAt(s, A, COP, 0, 9.4f, yaw(q, AT_SHOPS)); a.copCar = 0; pose(a, C_FLEX); pose(hireAt(s, C, CIV, -0.9f, 12.2f, yaw(q, AT_ROAD)), C_IDLEPHOTO); pose(hireAt(s, D, CIV, 1.1f, 12.0f, yaw(q, AT_ROAD)), -1, C_LAUGH); break; }
    case STROLL: { for (int i = 0; i < 2; i++) { Ped &a = hireAt(s, i, COP, -22.f - i * 0.2f, i ? 12.3f : 10.6f, q.h); a.copCar = 0; if (i) pose(a, -1, C_SIP, 2); } break; }
    case CALLOUT: { { Ped &c = hireAt(s, C, CIV, 0, 10.4f, q.h); c.look = lookOf(false); pose(c, C_LIE); } pose(hireAt(s, D, CIV, -4.0f, 11.6f, yaw(q, AT_FORE)), -1, C_PHONE); break; }
    case LUNCH: { if (!park(s, 0, CAR_AMBULANCE, 1.5f, 0)) { s.kind = NONE; return false; } Car *k = car(s, 0); k->hasDriver = false; const float L = CAR_TYPES[CAR_AMBULANCE].len * 0.5f; for (int i = 0; i < 2; i++) { Ped &a = hireAt(s, i, MEDIC, 1.5f - L - 0.35f, i ? 5.95f : 7.15f, yaw(q, AT_BACK)); a.look = (int)(((uint32_t)a.look * 2u + (uint32_t)i) & 0x7fffffffu); pose(a, C_SIT, C_SIP, 5); } float x, z; spot(q, 1.5f - L - 4.2f, 9.6f, x, z); s.bed = true; bedAt(s, x, z, wrapAngle(q.h + PI)); hire(s, C, CIV, x, z, s.bh).look = lookOf(false); break; }
    case RUNAWAY: { float x, z; spot(q, -26, q.lane, x, z); s.bed = true; bedAt(s, x, z, q.h); hire(s, C, CIV, x, z, q.h).look = lookOf(false); pose(hireAt(s, A, MEDIC, -28.6f, q.lane + 0.7f, yaw(q, AT_FORE)), -1, C_TALKA); Ped &b = hireAt(s, B, MEDIC, -30, q.lane - 0.8f, yaw(q, AT_FORE)); pose(b, -1, C_TEXT); break; }
    }
    if (getenv("SF_LOG")) printf("BEAT %s at %.0f,%.0f heading %.2f\n", NAME[kind], s.gx, s.gz, q.h); return true;
}
// somebody really is lying in the road: that comes before anything we've made up
static bool forReal() {
    Ped *v = 0; float bd = 85 * 85; for (auto &p : peds::list) if (p.state == PED_DEAD && !p.cop && p.gang < 0 && !p.sc && !p.medic && p.fireT <= 0 && p.downT > 5 && p.ev == 0 && p.lie >= 1) { const float d = (p.x - P.x) * (p.x - P.x) + (p.z - P.z) * (p.z - P.z); if (d < bd) { bd = d; v = &p; } }
    if (!v) return false; float rx, rz; if (!world::nearestCell(v->x, v->z, world::C_ROAD, 34, rx, rz)) return false; Scene n; n.kind = CALLOUT; n.real = true; n.sn = (uint16_t)(1 + serial % 8000); n.v = rand() % 6; Site &q = n.s; const float ax = fabsf(fmodf(rx, 96.f) - 8), az = fabsf(fmodf(rz, 96.f) - 8); const bool ns = ax < az;   // whichever street it's on, coming up the near side
    q.x = ns ? floorf(rx / 96) * 96 + 8 : v->x; q.z = ns ? v->z : floorf(rz / 96) * 96 + 8; if (ns) { q.uz = v->x < q.x ? 1.f : -1.f; q.ux = 0; } else { q.ux = v->z > q.z ? 1.f : -1.f; q.uz = 0; } q.rx = -q.uz; q.rz = q.ux; q.h = atan2f(q.ux, q.uz); q.d = q.ux > 0 ? 1 : q.ux < 0 ? 3 : q.uz > 0 ? 2 : 0; q.back = q.fore = 20;
    Scene &s = sc[1]; if (s.kind) { const uint16_t keep = (uint16_t)(1 + (serial + 1) % 8000); vanish(s); serial++; n.sn = keep; } s = n; serial++; v->sc = (uint16_t)(s.sn * 8 + C); v->state = PED_SCENE; v->goSp = 0; v->wantH = v->h; v->stateT = 0; v->lie = 0; v->hp = v->lastHp = 40; if (v->fall) { v->h = v->hs = v->wantH = wrapAngle(v->h + PI); } v->fall = 0; pose(*v, C_LIE, -1, 0); s.gx = v->x; s.gz = v->z; s.t = -2; if (getenv("SF_LOG")) printf("BEAT real at %.0f,%.0f\n", v->x, v->z); return true;
}
void shout(Ped &p, const char *t) { if (p.sc && p.sc < 0xFF00) return; int n = 0; for (auto &w : says) n += w.life > 0 && w.id >= 0xFF00; if (n > 1) return; static uint16_t g = 0; g = (uint16_t)(g + 1) & 7; for (auto &o : peds::list) if (o.sc == 0xFF00 + g) o.sc = 0; p.sc = (uint16_t)(0xFF00 + g); sayId(p.sc, t, 2.6f); }
static void crowd(Scene &s, float dt) {   // whoever's passing stops to watch, and one of them films it
    (void)dt; if (s.kind == NAP || s.kind == LUNCH || s.kind == STROLL || s.kind == CHASE || s.kind == RUNAWAY || s.kind == BREAK) return; int n = 0; for (auto &p : peds::list) if (p.state == PED_IDLE && p.act == 3 && fabsf(p.gx - s.gx) + fabsf(p.gz - s.gz) < 4) n++;
    if (n >= (s.kind == CALLOUT ? 4 : 2)) return; for (auto &p : peds::list) { if (p.state != PED_WALK || p.cop || p.dog || p.medic || p.sc || p.gang >= 0 || p.ev) continue; const float d = dist(p.x, p.z, s.gx, s.gz); if (d > 8.5f || d < 3.2f || world::cellAt(p.x, p.z) == world::C_ROAD) continue; bool tight = false; for (auto &o : peds::list) if (&o != &p && fabsf(o.x - p.x) + fabsf(o.z - p.z) < 1.8f) tight = true; if (tight) continue;
        p.state = PED_IDLE; p.act = 3; p.gx = s.gx; p.gz = s.gz; p.stateT = 9 + rnd() * 9; p.speed = 0; if (rnd() < 0.5f) { static const char *N[] = {"ARE YOU FILMING? FILM IT.", "IS THIS A SHOW?", "I PAY $4,000 A MONTH FOR THIS.", "SHOULD WE HELP? ...NO.", "THIS CITY.", "I CAME HERE FOR A SANDWICH."}; shout(p, N[rand() % 6]); } return; }
}
// ---------------------------------------------------------------- joining in
static int left_(const Scene &s) { return std::max(0, 6 - s.f0 % 3 - s.tries); }   // doughnuts
static int offer() {   // 1: the box on the bonnet's in reach. 2: a paramedic with a hand free, and you could do with one
    if (P.car >= 0 || P.downT > 0 || police::stars() > 0) return 0; Scene &s = sc[0]; if (s.kind == BREAK && s.step == 0 && left_(s) > 0) if (Car *c = car(s, 0)) { const float f = CAR_TYPES[c->type].len * 0.31f, ox = P.x - c->x, oz = P.z - c->z, fwd = ox * sinf(c->h) + oz * cosf(c->h); if (fwd > f * 0.62f && hypotf(fwd - f, ox * cosf(c->h) - oz * sinf(c->h)) < 2.7f) return 1; }   // up by the hood. Back by the door the button's for the door
    if (P.health < jobs::maxHealth() - 6) for (auto &p : peds::list) if (p.medic && p.state == PED_SCENE && there(p) && p.inT <= 0 && p.full != C_CPR && p.full != C_ZAP && dist(p.x, p.z, P.x, P.z) < 2.6f) return 2;
    return 0;
}
const char *prompt() { static float tick = 0; static int o = 0; if ((tick -= FRAME) <= 0) { tick = 0.15f; o = offer(); } return o == 1 ? "TRIANGLE: TAKE A DONUT" : o == 2 ? "TRIANGLE: GET PATCHED UP ($40)" : 0; }
bool tri() {
    const int o = offer(); if (!o) return false;
    if (o == 1) {
        Scene &s = sc[0]; s.tries++; P.health = std::min(jobs::maxHealth(), P.health + 12); bodyClip(P, "Pickup"); audio::pickup(); static const char *N[] = {"HEY! THAT WAS THE MAPLE ONE!", "PUT IT BACK. PUT IT... SHE ATE IT.", "THAT'S EVIDENCE!"}; Ped *b = up_(s, s.tries & 1 ? B : A); if (b) face(*b, P.x, P.z); say(s, s.tries & 1 ? B : A, N[std::min(2, s.tries - 1)]); s.lineT = 3;
        showPopup(s.tries == 1 ? "DONUT. STILL WARM" : s.tries == 2 ? "ANOTHER DONUT. THEY'RE COUNTING NOW" : "WANTED FOR GRAND THEFT DONUT"); if (s.tries >= 3) police::crime(1, 0, P.x, P.z, false); return true;
    }
    static const char *N[] = {"HOLD STILL. WE'VE GOT A COUPON.", "YOU'LL LIVE. ASK ABOUT OUR LOYALTY CARD.", "WHO DID THESE STITCHES? ME? NICE."}; static int n = 0; wallet::charge(40); P.health = jobs::maxHealth(); bodyClip(P, "Pickup"); audio::ui(3); showPopup("PATCHED UP -$40");
    for (auto &p : peds::list) if (p.medic && p.sc && dist(p.x, p.z, P.x, P.z) < 3) { sayId(p.sc, N[n++ % 3], 2.8f); face(p, P.x, P.z); break; } return true;
}
void reset() { for (auto &s : sc) if (s.kind) strike(s, false); for (auto &s : says) s.life = 0; coolLaw = 6; coolMed = 12; }
void update(float dt) {
    for (auto &w : says) if (w.life > 0 && (w.age += dt) > w.life) w.life = 0;
    const bool hot = police::stars() > 0, quiet = playing() && !hot && !rob::active() && !rob::inActiveRoom(P.x, P.z) && !story::lawless() && !pit::on() && !act::riding();
    for (int i = 0; i < 2; i++) {
        Scene &s = sc[i]; if (!s.kind) continue; s.dt = dt; s.t += dt; s.T += dt; const float pd = dist(P.x, P.z, s.gx, s.gz); if (hot || (P.car >= 0 && (cars[P.car].id == s.car[0] || cars[P.car].id == s.car[1]) && !P.passenger)) { strike(s, hot); continue; }
        for (int q = 0; q < 2; q++) if (Car *c = car(s, q)) if ((c->ai == AI_IDLE || c->ai == AI_NONE) && !c->driven && fabsf(c->vx) + fabsf(c->vz) < 0.8f) { c->vx = c->vz = 0; if (s.hx[q] > 0) { if (dist(c->x, c->z, s.hx[q], s.hz[q]) < 0.6f) { c->x = s.hx[q]; c->z = s.hz[q]; } else { s.hx[q] = c->x; s.hz[q] = c->z; } } }   // handbrake on, wheels to the kerb: these are hills
        s.near_ = pd < 14 ? s.near_ + dt : 0; float sx, sy; const bool seen = pd < 60 && screenAt({s.gx, world::height(s.gx, s.gz) + 1, s.gz}, sx, sy); s.seen = seen ? 0 : s.seen + dt; if (pd > 150 || (s.T > 120 && s.seen > 2 && pd > 55) || (s.T > 45 && s.seen > 25 && pd > 70)) { vanish(s); continue; }
        if (!(i ? medic(s) : law(s)) && s.kind) { if (getenv("SF_LOG")) { printf("BEAT %s came apart at step %d:", NAME[s.kind], s.step); for (auto &p : peds::list) if (p.sc && p.sc / 8 == s.sn) printf(" %c state %d act %d stateT %.1f", 'A' + p.sc % 8, p.state, p.act, p.stateT); printf("\n"); } strike(s, false); }
    }
    if ((gawkT -= dt) <= 0) { gawkT = 0.7f; for (auto &s : sc) if (s.kind && dist(P.x, P.z, s.gx, s.gz) < 45) crowd(s, dt); }
    static float shoutT = 0; if ((shoutT -= dt) <= 0 && !hot && P.car >= 0 && fabsf(carSpeed(cars[P.car])) > 21) { shoutT = 0.25f; for (auto &p : peds::list) if ((p.cop || p.medic) && (p.state == PED_SCENE || p.state == PED_WALK) && dist(p.x, p.z, P.x, P.z) < 15) { static const char *N[] = {"HEY! SLOW DOWN!", "MY HAT!", "I GOT THE PLATE! ...PART OF THE PLATE!", "THAT'S A SCHOOL ZONE! PROBABLY!"}; const char *t = N[rand() & 3]; if (p.sc) sayId(p.sc, t, 2.4f); else shout(p, t); shoutT = 9; break; } }
    static float gunT = 0; if (!hot && P.car < 0 && P.aimT > 0 && weapons::isGun(weapons::inv.cur) && !rob::active() && !pit::on() && !story::lawless()) {   // you can carry it. Pointing it at people in front of a policeman's another matter
        Ped *c = 0; for (auto &p : peds::list) if (p.cop && (p.state == PED_SCENE || p.state == PED_WALK) && p.full != C_HUFF && dist(p.x, p.z, P.x, P.z) < 13 && weapons::clearShot(p.x, p.z, P.x, P.z, p.y + 2)) { c = &p; break; }
        if (c) { const float was = gunT; gunT += dt; auto tell = [&](const char *t) { if (c->sc) sayId(c->sc, t, 1.8f); else shout(*c, t); face(*c, P.x, P.z); }; if (was <= 0.35f && gunT > 0.35f) tell("IS THAT THING REAL?"); if (was < 2.2f && gunT >= 2.2f) tell("DROP IT! DROP IT NOW!"); if (gunT > 3.6f) { gunT = 0; police::crime(1, 0, P.x, P.z, false); } } else gunT = std::max(0.f, gunT - dt); } else gunT = std::max(0.f, gunT - dt * 0.7f);
    if (!autoOn || !quiet) { coolLaw = std::max(coolLaw, 4.f); return; }
    const bool room = cars.size() < 80 && g_quality < 2;
    if ((!sc[1].kind || (!sc[1].real && sc[1].seen > 1 && !(sc[1].kind == CALLOUT && sc[1].step > 0))) && (realT -= dt) <= 0) { realT = 1; if (forReal()) coolMed = 40; }
    float zx, zz, zr, zl; const bool looking = police::known() > 0 || police::heatZone(zx, zz, zr, zl);   // cops on a doughnut break aren't fair when they're after your face
    if (!sc[0].kind && !looking && room && !story::active() && (coolLaw -= dt) <= 0) { static const uint8_t DECK[] = {BREAK, STROLL, TICKET, CHASE, LINE, DANCE, STROLL, SELFIE, NAP, TICKET, CHASE}; int k = DECK[bag_[0]++ % 11]; if (k == lastKind[0]) k = DECK[bag_[0]++ % 11]; coolLaw = 1.2f; if (raise(sc[0], k, false)) { lastKind[0] = k; coolLaw = 7 + rnd() * 9; } }
    if (!sc[1].kind && room && !story::active() && (coolMed -= dt) <= 0) { static const uint8_t DECK[] = {CALLOUT, LUNCH, RUNAWAY, CALLOUT, RUNAWAY}; const int k = DECK[bag_[1]++ % 5]; coolMed = 1.5f; if (raise(sc[1], k, false)) { lastKind[1] = k; coolMed = 26 + rnd() * 24; } }
}

// ---------------------------------------------------------------- what they brought with them
static MeshBuilder m;
void drawWorld(float t) {
    m.clear(); (void)t;
    for (auto &s : sc) {
        if (!s.kind) continue;
        if (s.bed && cull::sphere(s.bx, world::height(s.bx, s.bz) + 1, s.bz, 2.6f)) {   // an orange pad, a white sheet turned down, rails and four little wheels
            const float n = sinf(s.bh), k = cosf(s.bh), y = world::height(s.bx, s.bz); auto P3 = [&](float a, float u, float b) { return V3{s.bx + k * a + n * b, y + u, s.bz - n * a + k * b}; };
            const RGB INKC = rgb(14, 8, 24); m.obox(P3(0, 0.80f, 0), 0.82f, 0.13f, 1.92f, s.bh, INKC); m.obox(P3(0, 0.90f, 0), 0.72f, 0.12f, 1.82f, s.bh, rgb(246, 140, 48)); m.obox(P3(0, 0.945f, 0.42f), 0.735f, 0.085f, 1.36f, s.bh, rgb(250, 250, 246)); m.obox(P3(0, 0.96f, -0.90f), 0.735f, 0.08f, 0.14f, s.bh, rgb(140, 200, 236)); m.obox(P3(0, 1.0f, -1.50f), 0.52f, 0.09f, 0.26f, s.bh, rgb(236, 242, 250));
            for (int a = -1; a <= 1; a += 2) { m.obox(P3(a * 0.80f, 1.14f, -0.1f), 0.05f, 0.04f, 1.2f, s.bh, rgb(206, 212, 222)); for (int b = -1; b <= 1; b += 2) { m.obox(P3(a * 0.62f, 0.44f, b * 1.4f), 0.045f, 0.36f, 0.045f, s.bh, rgb(190, 196, 208)); m.cylinder(P3(a * 0.62f, 0.0f, b * 1.4f + 0.08f * sinf(s.roll * 5)), 0.13f, 0.13f, 0.16f, 6, rgb(40, 38, 46)); } }
        }
        Car *c = car(s, 0); if (s.kind == BREAK && s.step == 0 && c && cull::sphere(c->x, c->y + 1, c->z, 3)) {   // the box, open on the bonnet
            const CarType &ct = CAR_TYPES[c->type]; const float n = sinf(c->h), k = cosf(c->h), f = ct.len * 0.31f, x = c->x + n * f, z = c->z + k * f, y = c->y + ct.hgt * 0.62f + 0.05f; m.obox({x, y + 0.09f, z}, 0.52f, 0.09f, 0.38f, c->h, rgb(255, 170, 206)); m.obox({x, y + 0.19f, z}, 0.46f, 0.012f, 0.32f, c->h, rgb(255, 238, 244)); m.obox({x - n * 0.46f, y + 0.42f, z - k * 0.46f}, 0.52f, 0.30f, 0.04f, c->h, rgb(255, 150, 194));
            static const RGB G[6] = {rgb(246, 128, 180), rgb(120, 70, 44), rgb(250, 206, 96), rgb(240, 236, 226), rgb(150, 210, 240), rgb(120, 70, 44)}; for (int i = 0; i < left_(s); i++) { const float a = (i % 3 - 1) * 0.29f, b = (i / 3 - 0.5f) * 0.32f; m.cylinder({x + k * a + n * b, y + 0.2f, z - n * a + k * b}, 0.135f, 0.115f, 0.07f, 7, G[i]); m.cylinder({x + k * a + n * b, y + 0.272f, z - n * a + k * b}, 0.045f, 0.045f, 0.004f, 5, rgb(90, 50, 60)); } }
        if (s.kind == TICKET && s.paper) if (Car *q = car(s, 1)) { const CarType &ct = CAR_TYPES[q->type]; const float n = sinf(q->h), k = cosf(q->h), f = ct.len * 0.17f; m.obox({q->x + n * f - k * 0.35f, q->y + ct.hgt * 0.86f, q->z + k * f + n * 0.35f}, 0.20f, 0.03f, 0.28f, q->h + 0.2f, rgb(255, 250, 214)); }
    }
    if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size());
}
// ---------------------------------------------------------------- the talking
static void balloon(float sx, float sy, const Say &w, float far_, float (*used)[4], int &nu) {
    char b[2][48]; int lines = 1; const int L = (int)strlen(w.t); snprintf(b[0], 48, "%s", w.t); if (L > 24) { int cut = -1; for (int i = 0; i < L; i++) if (w.t[i] == ' ' && (cut < 0 || abs(i * 2 - L) < abs(cut * 2 - L))) cut = i; if (cut > 0) { snprintf(b[0], 48, "%.*s", std::min(cut, 47), w.t); snprintf(b[1], 48, "%s", w.t + cut + 1); lines = 2; } }
    const float k = hud::easeBack(clampf(w.age / 0.15f, 0, 1)), out = clampf((w.life - w.age) / 0.22f, 0, 1), s = 1.72f * (0.6f + 0.4f * k); const uint8_t a = (uint8_t)(255 * out * far_); float tw = textWidth(b[0], s); if (lines == 2) tw = std::max(tw, textWidth(b[1], s));
    const float W = tw + 20, lh = 8.6f * s, H = lh * lines + 9, x = clampf(sx - W / 2, 6, SCREEN_W - W - 6); float y = sy - H - 14; for (int g = 0; g < 4; g++) for (int i = 0; i < nu; i++) if (x < used[i][0] + used[i][2] + 6 && x + W + 6 > used[i][0] && y < used[i][1] + used[i][3] + 6 && y + H + 6 > used[i][1]) y = used[i][1] - H - 8; if (y < 58) return; used[nu][0] = x; used[nu][1] = y; used[nu][2] = W; used[nu][3] = H; nu++;
    const float tx = clampf(sx, x + 16, x + W - 16); hud::quad2D(tx - 8, y + H - 1, tx + 8, y + H - 1, tx + 1, y + H + 13, tx - 1, y + H + 13, hud::INK, a); hud::slant2D(x - 3, y - 3, W + 6, H + 6, 5, hud::INK, a); hud::slant2D(x, y, W, H, 4, rgb(255, 250, 238), a); hud::quad2D(tx - 4, y + H - 1, tx + 4, y + H - 1, tx + 1, y + H + 8, tx - 1, y + H + 8, rgb(255, 250, 238), a);
    for (int i = 0; i < lines; i++) text2D(x + 10, y + 5 + i * lh, b[i], s, rgb(29, 23, 21), a, 0, false);
}
void hud(float) {
    float used[8][4]; int nu = 0; for (auto &w : says) {
        if (w.life <= 0) continue; V3 p; bool ok = false; if (w.id == 0xFFF1) { if (Car *c = car(sc[0], 0)) { p = {c->x, c->y + 2.1f, c->z}; ok = true; } } else for (auto &q : peds::list) if (q.sc == w.id) { const bool low = q.full == C_LIE || q.full == C_LIETHUMB || q.full == C_KNEEL || q.full == C_CPR || q.full == C_DAZE || q.state == PED_DOWN; p = {q.x, q.y + (q.lift > 0 ? 1.0f : low ? 1.9f : 3.3f), q.z}; if (q.full == C_LIE || q.full == C_LIETHUMB) { p.x -= sinf(q.h) * 1.6f; p.z -= cosf(q.h) * 1.6f; } ok = true; break; }
        if (!ok) { w.life = 0; continue; } const float d = dist(p.x, p.z, P.x, P.z); float sx, sy; if (d > 38 || nu >= 4 || !toScreen(p, sx, sy) || sx < -20 || sx > SCREEN_W + 20 || sy < 40 || sy > SCREEN_H + 20) continue; balloon(sx, sy, w, clampf((38 - d) / 6, 0, 1), used, nu); }
}
bool debug(const char *q) {
    int n; char b[24]; if (!strncmp(q, "beaton", 6)) { autoOn = true; coolLaw = 0.5f; coolMed = 3; return true; } if (!strncmp(q, "beatoff", 7)) { autoOn = false; reset(); return true; }
    if (sscanf(q, "beat %23s %d", b, &n) >= 1 && !strncmp(q, "beat ", 5)) { for (int k = 1; k < NKIND; k++) if (!strcmp(b, NAME[k])) { Scene &s = sc[k >= CALLOUT]; if (s.kind) vanish(s); bool ok = false; for (int i = 0; i < 60 && !ok; i++) ok = raise(s, k, true); if (ok && sscanf(q, "beat %23s %d", b, &n) == 2) s.v = n; printf("BEAT raise %s %s\n", b, ok ? "ok" : "no room"); } return true; }
    if (!strncmp(q, "beatstat", 8)) { for (int i = 0; i < 2; i++) { Scene &s = sc[i]; int cast_ = 0; for (auto &p : peds::list) cast_ += p.sc && s.kind && p.sc / 8 == s.sn; Car *c = s.kind ? car(s, 0) : 0; printf("BEAT %d %s step %d t %.1f T %.1f cast %d car %d ai %d d %.0f at %.0f,%.0f v %d tries %d real %d car at %.1f,%.1f f %.1f mode %d v %.1f\n", i, NAME[s.kind], s.step, s.t, s.T, cast_, c ? 1 : 0, c ? c->ai : -1, dist(P.x, P.z, s.gx, s.gz), s.gx, s.gz, s.v, s.tries, s.real, c ? c->x : 0, c ? c->z : 0, c ? along(s.s, c->x, c->z) : 0, c ? c->goMode : -1, c ? carSpeed(*c) : 0); } int sceneP = 0, cops = 0, dead = 0, med = 0; for (auto &p : peds::list) { sceneP += p.state == PED_SCENE; cops += p.cop; dead += p.state == PED_DEAD; med += p.medic; } printf("BEAT all scene %d cops %d dead %d medics %d cars %d peds %d\n", sceneP, cops, dead, med, (int)cars.size(), (int)peds::list.size()); return true; }
    if (!strncmp(q, "flowstat", 8)) { struct W { uint32_t id; float x, z; }; static std::vector<W> was; int n = 0, still = 0; float v = 0; std::vector<W> now; for (auto &c : cars) if (c.ai == AI_TRAFFIC && !c.wrecked) { n++; v += fabsf(carSpeed(c)); now.push_back({c.id, c.x, c.z}); for (auto &w : was) if (w.id == c.id && fabsf(w.x - c.x) + fabsf(w.z - c.z) < 1.5f) { still++; if (getenv("SF_LOG")) printf("STILL type %d at %.0f,%.0f cell %d dir %d next %d rib %d wait %.1f stuck %.1f yield %.1f\n", c.type, c.x, c.z, world::cellAt(c.x, c.z), c.dir, c.nextDir, c.rib, c.waitT, c.stuckT, c.yieldT); } } was.swap(now); int over = 0; for (auto &c : cars) over += c.ai == AI_TRAFFIC && c.yieldT > 0; printf("FLOW cars %d still %d avg %.1f over %d\n", n, still, n ? v / n : 0, over); return true; }
    if (!strncmp(q, "beatgo", 6)) { for (auto &s : sc) if (s.kind) { const float f = s.kind == CHASE || s.kind == RUNAWAY ? 38.f : 0; debugTeleport(s.gx - s.s.rx * 9 + s.s.ux * f, s.gz - s.s.rz * 9 + s.s.uz * f); break; } return true; }
    if (!strncmp(q, "beatdonut", 9)) { if (Car *c = car(sc[0], 0)) { const float f = CAR_TYPES[c->type].len * 0.31f, w = CAR_TYPES[c->type].wid * 0.5f + 0.9f; debugTeleport(c->x + sinf(c->h) * f + cosf(c->h) * w, c->z + cosf(c->h) * f - sinf(c->h) * w); if (dist(P.x, P.z, sc[0].gx, sc[0].gz) > 40) return true; printf("OFFER %d left %d\n", offer(), left_(sc[0])); } return true; }
    if (!strncmp(q, "beatdoor", 8)) { if (Car *c = car(sc[0], 0)) { const float w = CAR_TYPES[c->type].wid * 0.5f + 0.8f; debugTeleport(c->x + cosf(c->h) * w + sinf(c->h) * 0.2f, c->z - sinf(c->h) * w + cosf(c->h) * 0.2f); printf("OFFER %d\n", offer()); } return true; }
    if (!strncmp(q, "beatmedic", 9)) { for (auto &p : peds::list) if (p.medic && p.state == PED_SCENE && there(p) && p.inT <= 0) { debugTeleport(p.x + 1.3f, p.z + 0.4f); printf("OFFER %d health %.0f\n", offer(), P.health); break; } return true; }
    if (!strncmp(q, "beatface", 8)) { if (Ped *r = who(sc[0], C)) { debugTeleport(r->x + sinf(r->h) * 1.5f, r->z + cosf(r->h) * 1.5f); P.h = atan2f(r->x - P.x, r->z - P.z); } return true; }   // in his way, looking at him
    if (!strncmp(q, "beatfloor", 9)) { if (Ped *r = who(sc[0], C)) peds::flingPed(*r, 3, 1, 3, false); return true; }
    if (!strncmp(q, "beatblock", 9)) { float x, z; spot(sc[1].s, 8, sc[1].s.lane, x, z); debugTeleport(x, z); return true; }
    if (!strncmp(q, "beatkill", 8)) { Ped *v = 0; float bd = 1e9f; for (auto &p : peds::list) if (p.state == PED_WALK && !p.cop && !p.medic && p.gang < 0) { const float d = dist(p.x, p.z, P.x, P.z); if (d < bd) { bd = d; v = &p; } } if (v) peds::flingPed(*v, 2, 1, 2, true); return true; }
    return false;
}
}
