// Van jobs, two games' worth.
//  - Chinatown Wars: Ammu-Nation trucks (blue star on the roof) and gang product vans roam the streets. Jack one,
//    get it to a secluded lockup, and crack it open on the stick: blowtorch the doors (or the security truck's
//    case), or crowbar the van's panels to find the cubby. Sometimes it's empty.
//  - GTA 6: a gang's supply van drives its load to one of their stash houses; tail it without being made and
//    you know where the fresh load is (double score). The armoured truck runs its cash to a bank - follow it in
//    and the vault's open while it unloads (and the trolleys are fatter if you tailed it).
#include "act.h"
#include "mapicons.h"
#include "citymap.h"
#include "hud.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>

extern float debugCamH;
namespace heists {
using act::dist; using act::rnd;
enum { K_AMMU, K_GANG, K_MONEY };
enum { S_DRIVE, S_PARKED, S_SPOOKED, S_JACKED, S_DONE };
struct Run {
    uint32_t car = 0; int kind = 0, gang = -1, dest = -1, state = S_DRIVE;
    float age = 0, parkT = 0, sus = 0, lastHp = 100, spookT = 0, tailT = 0;
    bool tailing = false, seenMsg = false, lostMsg = false, cargo = true, success = false;
};
static std::vector<Run> runs;
struct Lockup { const char *name; float sx, sz, x, z; bool ok; };
static Lockup locks[] = {{"PIER ROW LOCKUP", 2950, 700, 0, 0, false}, {"MARKET SOUTH LOCKUP", 3420, 2420, 0, 0, false},
                         {"BAYVIEW LOCKUP", 3650, 3850, 0, 0, false}, {"FOG ROW LOCKUP", 850, 1900, 0, 0, false},
                         {"TWIN CROWNS LOCKUP", 2100, 3350, 0, 0, false}};
static const int NL = sizeof locks / sizeof locks[0];
static int cracked = 0, tails = 0;
static float gangT = 25, ammuT = 12, moneyT = 0;
static const char *KIND_NAME[3] = {"PEW & SONS TRUCK", "PRODUCT VAN", "SECURITY TRUCK"};

static int paletteFor(RGB c) {   // nearest body paint (vehicle.cpp's palette) to a gang's colour
    static const RGB PAL[] = {rgb(200,40,40), rgb(40,80,170), rgb(235,235,230), rgb(30,30,35), rgb(70,140,80),
                              rgb(230,150,40), rgb(120,120,130), rgb(150,40,120), rgb(60,170,190), rgb(190,170,120)};
    int best = 0, bd = 1 << 30;
    for (int i = 0; i < 10; i++) { int dr = PAL[i].r - c.r, dg = PAL[i].g - c.g, db = PAL[i].b - c.b, d = dr * dr + dg * dg + db * db; if (d < bd) { bd = d; best = i; } }
    return best;
}
static Run *runFor(uint32_t id) { for (auto &r : runs) if (r.car == id) return &r; return 0; }
static int carIndex(uint32_t id) { for (size_t i = 0; i < cars.size(); i++) if (cars[i].id == id) return (int)i; return -1; }
static int nearestLock(float x, float z) {
    int b = -1; float bd = 1e18f;
    for (int i = 0; i < NL; i++) if (locks[i].ok) { float d = dist(x, z, locks[i].x, locks[i].z); if (d < bd) { bd = d; b = i; } }
    return b;
}
static RGB runColor(const Run &r) { return r.kind == K_AMMU ? rgb(60, 130, 255) : r.kind == K_MONEY ? rgb(255, 210, 60) : gangs::color(r.gang); }
static const char *runName(const Run &r) {
    static char b[48];
    if (r.kind == K_GANG) { snprintf(b, sizeof b, "%s VAN", gangs::name(r.gang)); return b; }
    return KIND_NAME[r.kind];
}

void init() {
    for (auto &l : locks) { city::remap(l.sx, l.sz); l.ok = world::nearestCell(l.sx, l.sz, world::C_ROAD, 260, l.x, l.z); }
}

// ---------------------------------------------------------------- spawning
static bool spawnVan(int kind, int gang, int dest, float dx, float dz) {
    Car c;
    for (int t = 0; t < 4; t++) {
        if (!traffic::laneSpawn(150, 250, c)) return false;
        if (dest < 0 || dist(c.x, c.z, dx, dz) > 220) break;   // a run worth following
        if (t == 3) return false;
    }
    c.type = CAR_MULE; c.hasDriver = true; c.lights = true;
    if (kind == K_AMMU) { c.color = 2; c.ai = AI_TRAFFIC; }
    else {
        c.color = kind == K_MONEY ? 3 : paletteFor(gangs::color(gang));
        c.ai = AI_ROUTE; c.goX = dx; c.goZ = dz; c.goMode = 0; c.goFast = false;
        if (kind == K_MONEY) { c.armor = 3; }
    }
    int idx = addCar(c);
    Run r; r.car = cars[idx].id; r.kind = kind; r.gang = gang; r.dest = dest; r.lastHp = cars[idx].health;
    runs.push_back(r);
    return true;
}
static int countKind(int k) { int n = 0; for (auto &r : runs) if (r.kind == k && r.state != S_JACKED) n++; return n; }
static void spawning(float dt) {
    if (P.car >= 0 && cars[P.car].type == CAR_TRAM) return;
    // the armoured truck: sent for real when you're near a bank that's due a delivery (rob.cpp owns the schedule)
    if ((moneyT -= dt) <= 0) {
        moneyT = 2;
        if (countKind(K_MONEY) == 0 && !story::active() && story::open(story::U_BANK)) {
            Car probe;
            if (traffic::laneSpawn(150, 250, probe)) {
                int b = rob::deliveryDue(P.x, P.z, 650, 14);
                if (b >= 0) {
                    float x, z, h; rob::frontRoad(b, x, z, h);
                    if (spawnVan(K_MONEY, -1, b, x, z)) {
                        char m[80]; snprintf(m, sizeof m, "AN ARMORED TRUCK IS HEADING FOR THE %s", rob::storeName(b)); showPopup(m);
                    } else rob::cancelDelivery(b);
                }
            }
        }
    }
    // a gang's supply van making a drop at one of their stash houses near you
    if ((gangT -= dt) <= 0) {
        gangT = 70 + rnd() * 60;
        if (countKind(K_GANG) == 0 && !story::active() && story::open(story::U_GUNS)) {   // not while somebody's got you on a job
            int pick = -1, seen = 0;
            for (int i = 0; i < gangs::hideoutCount(); i++) {
                const rob::Layout &L = gangs::hideout(i);
                if (dist(L.x, L.z, P.x, P.z) > 750) continue;
                if (rand() % (++seen) == 0) pick = i;   // reservoir pick among the nearby ones
            }
            if (pick >= 0) { float x, z; gangs::hideoutRoad(pick, x, z); spawnVan(K_GANG, gangs::hideoutGang(pick), pick, x, z); }
        }
    }
    // Ammu-Nation's delivery truck just does its rounds
    if ((ammuT -= dt) <= 0) {
        ammuT = 45 + rnd() * 50;
        if (countKind(K_AMMU) == 0) spawnVan(K_AMMU, -1, -1, 0, 0);
    }
}

uint32_t orderTruck() { for (auto &r : runs) if (r.kind == K_AMMU && r.state == S_DRIVE) if (Car *c = carById(r.car)) { c->job = 0; r.cargo = false; r.state = S_DONE; } return spawnVan(K_AMMU, -1, -1, 0, 0) ? runs.back().car : 0; }   // the story wants one now
int truckState(uint32_t id) { Run *r = runFor(id); return !r ? -1 : r->state == S_JACKED ? 1 : r->state == S_DONE ? 2 : 0; }   // out there, yours, emptied
bool lockup(float x, float z, float &ox, float &oz) { const int l = nearestLock(x, z); if (l < 0) return false; ox = locks[l].x; oz = locks[l].z; return true; }
// ---------------------------------------------------------------- the crack-it-open minigame (modal)
static struct { bool on = false; uint32_t car = 0; int kind = 0, phase = 0, pick = 1, tries = 0, stash = -1; float prog = 0, seam = 0, cursor = 0, torch = 0, msgT = 0, swing = 0; bool lit = false, missed = false; char msg[48] = ""; } mg;
bool active() { return mg.on; }
bool loaded(float r, V3 &p) { bool any = false; for (auto &q : runs) if (q.cargo && q.state != S_DONE && q.state != S_JACKED) if (Car *c = carById(q.car)) if (!c->wrecked) { const float d = dist(P.x, P.z, c->x, c->z); if (d < r) { r = d; p = {c->x, c->y + 3.6f, c->z}; any = true; } } return any; }
bool jacked() { if (P.car < 0) return false; Run *r = runFor(cars[P.car].id); return r && r->state == S_JACKED && r->cargo; }
static void startCrack(Run &r) {
    mg.on = true; mg.car = r.car; mg.kind = r.kind; mg.phase = 0; mg.prog = 0; mg.seam = 0; mg.cursor = 0; mg.pick = 1; mg.tries = 0;
    mg.swing = 0; mg.msgT = 0; mg.lit = false; mg.missed = false;
    mg.stash = rnd() < (r.kind == K_GANG ? 0.2f : 0.f) ? -1 : rand() % 3;   // CTW: sometimes the cubby's empty
    audio::ui(1);
}
static void finishCrack(bool ok) {
    mg.on = false;
    Run *r = runFor(mg.car);
    if (!r) return;
    if (!ok) { showPopup("LEFT IT FOR NOW"); return; }
    r->cargo = false; r->state = S_DONE; cracked++;
    char b[80];
    if (r->kind == K_AMMU) {
        if (rnd() < 0.15f) snprintf(b, sizeof b, "JUST INVOICES AND PACKING FOAM. EMPTY");
        else {
            weapons::inv.ammo[weapons::W_PISTOL] += 72; weapons::inv.ammo[weapons::W_SMG] += 120; weapons::inv.ammo[weapons::W_SHOTGUN] += 24;
            int cash = rnd() < 0.3f ? 400 + rand() % 600 : 0; ledger::tag(ledger::HEISTS); wallet::earn(cash);
            if (cash) snprintf(b, sizeof b, "GUN CRATES: SMG, SHOTGUN + PISTOL AMMO, $%d IN THE GLOVEBOX", cash);
            else snprintf(b, sizeof b, "GUN CRATES: SMG, SHOTGUN + PISTOL AMMO");
        }
    } else if (r->kind == K_GANG) {
        if (mg.missed) snprintf(b, sizeof b, "WRONG PANELS - NO TIME FOR A THIRD. THE VAN'S BURNED");
        else if (mg.stash < 0) snprintf(b, sizeof b, "NOTHING IN ANY PANEL. THEY RAN IT EMPTY");
        else {
            int g = gangs::product(r->gang), n = 12 + rand() % 13;
            econ::stash[g] += n;
            snprintf(b, sizeof b, "%d %s STASHED - IT'S IN EVERY SAFEHOUSE", n, econ::GOODS[g].name);
        }
    } else {
        int m = 9000 + rand() % 7000;
        econ::stashMarked += m;
        snprintf(b, sizeof b, "SECURITY CASE: $%d MARKED - IN YOUR STASH (FENCE IT)", m);
    }
    showPopup(b); playerEmote(EM_CHEER);
}
void updateModal(const Input &in, float dt) {
    if (mg.msgT > 0) mg.msgT -= dt;
    if (in.pressed & B_CIRCLE) { finishCrack(false); return; }
    if (mg.kind == K_GANG) {
        if (mg.phase == 0) {   // crowbar: pump the stick up and down to lever the panel off
            float y = in.ly;
            if ((mg.swing <= 0 && y > 0.7f) || (mg.swing >= 0 && y < -0.7f)) { mg.swing = y > 0 ? 1.f : -1.f; mg.prog += 0.085f; shakeCamera(0.06f); }
            mg.prog = std::max(0.f, mg.prog - 0.05f * dt);
            if (mg.prog >= 1) { mg.phase = 1; mg.prog = 0; snprintf(mg.msg, sizeof mg.msg, "DOOR'S OFF - WHICH PANEL?"); mg.msgT = 2; }
        } else {               // the cubby: pick a panel (two goes)
            static float rep = 0;
            int mv = (in.pressed & B_LEFT) ? -1 : (in.pressed & B_RIGHT) ? 1 : 0;
            if (fabsf(in.lx) > 0.6f) { if ((rep -= dt) <= 0) { mv = in.lx > 0 ? 1 : -1; rep = 0.25f; } } else rep = 0;
            mg.pick = std::max(0, std::min(2, mg.pick + mv));
            if (in.pressed & (B_CROSS | B_TRIANGLE)) {
                mg.tries++;
                if (mg.stash < 0 || mg.pick == mg.stash) { finishCrack(true); return; }
                if (mg.tries >= 2) { mg.missed = true; finishCrack(true); return; }
                snprintf(mg.msg, sizeof mg.msg, "NOTHING BEHIND THAT ONE - ONE MORE GO"); mg.msgT = 1.5f;
            }
        }
        return;
    }
    // blowtorch: hold R (or X) to light it, keep the right stick on the seam as it creeps round the door
    float m = sqrtf(in.rx * in.rx + in.ry * in.ry);
    mg.lit = (in.held & (B_R | B_CROSS)) != 0;
    if (m > 0.5f) mg.cursor = atan2f(in.rx, -in.ry);
    float off = fabsf(wrapAngle(mg.cursor - mg.seam));
    float need = mg.kind == K_MONEY ? 3 * PI : 2 * PI;
    if (mg.lit && m > 0.5f) {
        if (off < 0.45f) { mg.seam += (mg.kind == K_MONEY ? 0.9f : 1.25f) * dt; mg.torch += dt; }
        else if (off > 0.9f) { mg.seam = std::max(0.f, mg.seam - 0.25f * dt); if (mg.msgT <= 0) { snprintf(mg.msg, sizeof mg.msg, "OFF THE SEAM!"); mg.msgT = 0.8f; } }
    }
    mg.prog = clampf(mg.seam / need, 0, 1);
    if (mg.prog >= 1) finishCrack(true);
}
void draw() {
    if (!mg.on) return;
    begin2D();
    rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(18, 14, 13), 235);
    for (int i = 0; i < 9; i++) hud::slant2D(-200 + i * 150, 0, 60, SCREEN_H, 180, rgb(45, 36, 32), 80);
    float cx = SCREEN_W / 2, cy = SCREEN_H / 2 + 10;
    const char *title = mg.kind == K_GANG ? "CROWBAR THE VAN" : mg.kind == K_MONEY ? "TORCH THE SECURITY CASE" : "TORCH THE TRUCK DOORS";
    hud::slant2D(40, 26, 520, 48, 12, hud::INK, 255); hud::slant2D(44, 30, 512, 40, 12, hud::ORANGE, 255);
    hud::comicText(60, 36, title, 3, rgb(255, 255, 255), 255, 0.2f, false);
    if (mg.kind == K_GANG) {
        // the van's back doors and three wall panels
        hud::panel2D(cx - 300, cy - 170, 600, 340, 0, rgb(70, 76, 92), 255);
        if (mg.phase == 0) {
            float k = mg.prog;
            hud::panel2D(cx - 140 + k * 30, cy - 150, 280, 300, 0, rgb(120, 126, 140), 255);   // the door, levering off
            rect2D(cx + 120 + k * 30, cy - 10, 16, 40, rgb(40, 40, 46));
            float bar = sinf(mg.swing * 0.7f) * 30;
            hud::quad2D(cx + 150, cy + bar - 6, cx + 260, cy - 60 + bar, cx + 266, cy - 52 + bar, cx + 156, cy + bar + 2, rgb(200, 60, 50), 255);   // the crowbar
            text2D(cx - 250, cy + 186, "PUMP THE LEFT STICK UP + DOWN", 2.4f, rgb(255, 230, 90), 255, 0, false);
        } else {
            for (int i = 0; i < 3; i++) {
                float x = cx - 270 + i * 190;
                bool sel = i == mg.pick;
                if (sel) hud::panel2D(x - 6, cy - 136, 172, 292, 0, rgb(255, 210, 60), 255);
                hud::panel2D(x, cy - 130, 160, 280, 0, rgb(96, 100, 116), 255);
                for (int k = 0; k < 4; k++) circle2D(x + (k & 1 ? 146 : 14), cy - 116 + (k & 2 ? 252 : 0), 5, rgb(40, 40, 46), 255, 8);
            }
            text2D(cx - 250, cy + 186, "LEFT/RIGHT PICK A PANEL   X RIP IT OFF", 2.4f, rgb(255, 230, 90), 255, 0, false);
        }
    } else {
        // a door (or the case) with a circular seam; the cut part glows; the torch spark rides the seam
        float R = 130;
        hud::panel2D(cx - 200, cy - 180, 400, 360, 0, mg.kind == K_MONEY ? rgb(60, 64, 72) : rgb(210, 214, 222), 255);
        if (mg.kind == K_AMMU) { star2D(cx, cy - 150, 18, rgb(40, 90, 230), 255); }
        static VtxVec v; v.clear();
        int segs = 64; float need = mg.kind == K_MONEY ? 3 * PI : 2 * PI;
        for (int i = 0; i < segs; i++) {
            float a0 = i * 2 * PI / segs, a1 = (i + 1) * 2 * PI / segs;
            float done = mg.seam >= need ? 1 : 0; float cut = fmodf(mg.seam, 2 * PI), laps = floorf(mg.seam / (2 * PI));
            bool hot = done || laps >= 1 || a1 <= cut + 0.01f;
            RGB c = hot ? (laps >= 1 && a1 > cut ? rgb(255, 150, 40) : rgb(255, 210, 80)) : rgb(30, 30, 36);
            float w = hot ? 7 : 4;
            auto P2 = [&](float a, float r, float &x, float &y) { x = cx + sinf(a) * r; y = cy - cosf(a) * r; };
            float x0, y0, x1, y1, x2, y2, x3, y3; P2(a0, R - w, x0, y0); P2(a0, R + w, x1, y1); P2(a1, R + w, x2, y2); P2(a1, R - w, x3, y3);
            Vtx q[6] = {{x0,y0,0,0,0,c.r,c.g,c.b,255},{x1,y1,0,0,0,c.r,c.g,c.b,255},{x2,y2,0,0,0,c.r,c.g,c.b,255},{x0,y0,0,0,0,c.r,c.g,c.b,255},{x2,y2,0,0,0,c.r,c.g,c.b,255},{x3,y3,0,0,0,c.r,c.g,c.b,255}};
            v.insert(v.end(), q, q + 6);
        }
        drawArrays(v.data(), (int)v.size());
        float sa = fmodf(mg.seam, 2 * PI), sx = cx + sinf(sa) * R, sy = cy - cosf(sa) * R;
        circle2D(sx, sy, 14, rgb(255, 255, 255), 90, 14); circle2D(sx, sy, 8, rgb(255, 240, 150), 255, 12);   // where the seam's at
        float tx = cx + sinf(mg.cursor) * R, ty = cy - cosf(mg.cursor) * R;   // your torch
        circle2D(tx, ty, 11, hud::INK, 255, 12);
        circle2D(tx, ty, 8, mg.lit ? rgb(120, 200, 255) : rgb(134, 123, 105), 255, 12);
        if (mg.lit) for (int k = 0; k < 4; k++) { float a = (rand() % 628) / 100.f, l = 8 + rand() % 14; rect2D(tx + sinf(a) * l, ty - cosf(a) * l, 3, 3, rgb(255, 220, 120)); }
        text2D(cx - 300, cy + 186, "HOLD R + KEEP THE RIGHT STICK ON THE SPARK", 2.4f, rgb(255, 230, 90), 255, 0, false);
    }
    float w = 400, x = cx - w / 2, y = SCREEN_H - 50;   // progress
    rect2D(x - 3, y - 3, w + 6, 20, hud::INK);
    rect2D(x, y, w * mg.prog, 14, rgb(255, 170, 50));
    text2D(40, SCREEN_H - 30, "O: LEAVE IT", 1.8f, rgb(192, 176, 150));
    if (mg.msgT > 0) { float mw = textWidth(mg.msg, 2.6f); hud::panel2D(cx - mw / 2 - 16, 96, mw + 32, 36, 8, hud::ORANGE, 245); text2D(cx - mw / 2, 104, mg.msg, 2.6f, rgb(255, 255, 255), 255, 0.1f, true); }
    end2D();
}

// ---------------------------------------------------------------- you took one
void onCarjack(Car &c) {
    Run *r = runFor(c.id);
    if (!r || !r->cargo || r->state == S_JACKED) return;
    if (r->kind == K_MONEY) {
        if (r->state == S_PARKED) rob::truckParked(r->dest, false, false);
        rob::cancelDelivery(r->dest);
        police::crime(3, 0.5f, c.x, c.z, false);
        police::setTracker(40);
        showPopup("SECURITY TRUCK! TRACKER LIVE FOR 40s - SHAKE THEM, THEN A LOCKUP");
    } else if (r->kind == K_GANG) {
        gangs::provoke(r->gang);
        char b[72]; snprintf(b, sizeof b, "%s - GET IT TO A LOCKUP", runName(*r)); showPopup(b);
    } else showPopup("PEW & SONS TRUCK - GET IT TO A LOCKUP");
    r->state = S_JACKED; c.ai = AI_NONE; c.armor = std::min(c.armor, 2.f);
    int l = nearestLock(c.x, c.z);
    if (l >= 0) { ui::waypoint = true; ui::wpX = locks[l].x; ui::wpZ = locks[l].z; }
}

// ---------------------------------------------------------------- per frame
static int atLockWith(Run *&out) {   // a jacked van at a lockup, with you in it or right beside it
    for (auto &r : runs) {
        if (r.state != S_JACKED || !r.cargo) continue;
        Car *c = carById(r.car); if (!c || c->wrecked) continue;
        for (int i = 0; i < NL; i++) {
            if (!locks[i].ok || dist(c->x, c->z, locks[i].x, locks[i].z) > 8) continue;
            bool inIt = P.car >= 0 && &cars[P.car] == c, beside = P.car < 0 && dist(P.x, P.z, c->x, c->z) < 5;
            if ((inIt || beside) && fabsf(carSpeed(*c)) < 4) { out = &r; return i; }
        }
    }
    return -1;
}
static void spook(Run &r, Car &c, const char *why) {
    r.state = S_SPOOKED; r.spookT = 0; r.tailing = false;
    c.goMode = 2; c.goFast = true;
    float dx = c.x - P.x, dz = c.z - P.z, l = sqrtf(dx * dx + dz * dz) + 1e-3f;
    c.goX = c.x + dx / l * 700; c.goZ = c.z + dz / l * 700;
    if (r.kind == K_MONEY) rob::cancelDelivery(r.dest);
    showPopup(why);
}
bool update(float dt, const Input &in) {
    spawning(dt);
    for (size_t i = 0; i < runs.size(); i++) {
        Run &r = runs[i];
        int ci = carIndex(r.car);
        Car *c = ci >= 0 ? &cars[ci] : 0;
        bool mine = c && P.car == ci;
        if (!c || c->wrecked) {
            if (r.kind == K_MONEY && (r.state == S_DRIVE || r.state == S_PARKED)) { rob::truckParked(r.dest, false, false); rob::cancelDelivery(r.dest); }
            if (c && r.cargo && r.state == S_JACKED) showPopup("THE CARGO WENT UP WITH IT");
            runs.erase(runs.begin() + i); i--; continue;
        }
        r.age += dt;
        float d = dist(P.x, P.z, c->x, c->z);
        // anyone who takes it (you) - enterCar calls onCarjack; a van you jacked and left stays put
        if (r.state == S_DRIVE && r.kind != K_AMMU) {
            if (!r.seenMsg && d < 120 && !story::active()) {
                r.seenMsg = true;
                char b[112];
                if (r.kind == K_GANG) snprintf(b, sizeof b, "%s ON A DROP - TAIL IT, DON'T GET CLOSE", runName(r));
                else snprintf(b, sizeof b, "ARMORED TRUCK - TAIL IT TO THE BANK, KEEP BACK");
                showPopup(b);
            }
            if (d < 110) { if (!r.tailing) r.lostMsg = false; r.tailing = true; if (d > 14) r.tailT += dt; }
            // they notice: riding their bumper, a knock, a shot
            bool hit = c->health < r.lastHp - 0.5f;
            if (d < 16) r.sus += dt * (0.25f + (16 - d) / 16 * 1.1f);
            else if (d < 110) r.sus = std::max(0.f, r.sus - dt * 0.1f);
            if (police::stars() > 0 && d < 90) r.sus += dt * 0.35f;   // sirens behind you: they get twitchy
            if (hit) r.sus = 1;
            if (r.sus >= 1) { spook(r, *c, r.kind == K_GANG ? "THEY MADE YOU! THE VAN'S BOLTING" : "THEY MADE YOU! THE TRUCK'S CALLING IT OFF"); }
            else if (r.tailing && d > 175 && !r.lostMsg) { r.lostMsg = true; r.tailing = false; if (r.tailT > 9) showPopup(r.kind == K_GANG ? "YOU LOST THE VAN" : "YOU LOST THE TRUCK"); }
            else if (c->goMode == 1) {   // arrived
                r.state = S_PARKED; r.parkT = 0;
                r.success = r.tailing && d < 140 && r.tailT > 12;   // you actually followed it in
                char b[96];
                if (r.kind == K_MONEY) {
                    rob::truckParked(r.dest, true, r.success);
                    if (r.success) { tails++; snprintf(b, sizeof b, "IT'S UNLOADING AT THE %s - THE VAULT'S OPEN!", rob::storeName(r.dest)); showPopup(b); }
                } else if (r.success) {
                    tails++; gangs::shipment(r.dest);
                    snprintf(b, sizeof b, "FRESH LOAD AT THE %s - DOUBLE THE SCORE", gangs::hideoutName(r.dest)); showPopup(b);
                    const rob::Layout &L = gangs::hideout(r.dest); ui::waypoint = true; ui::wpX = L.x; ui::wpZ = L.z;
                }
            }
            else if (r.age > 420 && d > 300) { removeCar(ci); runs.erase(runs.begin() + i); i--; continue; }
        } else if (r.state == S_PARKED) {
            r.parkT += dt;
            if (c->health < r.lastHp - 0.5f && r.kind == K_GANG) gangs::provoke(r.gang);
            float stay = r.kind == K_MONEY ? 110.f : 60.f;
            if (r.parkT > stay) {
                if (r.kind == K_MONEY) { rob::truckParked(r.dest, false, false); if (d < 160) showPopup("THE TRUCK'S PULLING OUT - VAULT'S SHUT"); }
                r.cargo = false; r.state = S_DONE; c->ai = AI_TRAFFIC; traffic::initLane(*c);
            }
        } else if (r.state == S_SPOOKED) {
            r.spookT += dt;
            if (r.spookT > 25) { r.state = S_DONE; r.cargo = r.kind == K_GANG; c->ai = AI_TRAFFIC; traffic::initLane(*c); }
        }
        if ((r.state == S_DONE || (r.kind == K_AMMU && r.state == S_DRIVE)) && !mine && d > 330) { removeCar(ci); runs.erase(runs.begin() + i); i--; continue; }
        // the Ammu truck and a done gang van can still be jacked: they're just traffic with cargo
        r.lastHp = c->health;
    }
    // crack it open at a lockup
    Run *r = 0;
    if ((in.pressed & B_TRIANGLE) && atLockWith(r) >= 0 && r) {
        if (police::stars() > 0) { showPopup("LOSE THE COPS FIRST"); return true; }
        startCrack(*r);
        return true;
    }
    return false;
}
const char *prompt() {
    Run *r = 0;
    if (atLockWith(r) >= 0 && r) return police::stars() > 0 ? "LOSE THE COPS, THEN CRACK IT OPEN" : (r->kind == K_GANG ? "TRIANGLE: CROWBAR IT OPEN" : "TRIANGLE: TORCH IT OPEN");
    return 0;
}
void hud() {
    if (story::active()) return;   // one job at a time
    // tail meter: the nearest run you're following
    Run *best = 0; float bd = 1e9f;
    for (auto &r : runs) if (r.state == S_DRIVE && r.kind != K_AMMU && r.tailing) if (Car *c = carById(r.car)) { float d = dist(P.x, P.z, c->x, c->z); if (d < bd) { bd = d; best = &r; } }
    if (!best) return;
    char b[64]; snprintf(b, sizeof b, "%s", runName(*best)); const RGB rc = mix(runColor(*best), rgb(255, 255, 255), 0.2f); const hud::Card q = hud::task2D("TAIL IT", rc, b, 330, 40); const float x = q.x, y = q.y - 22, w = q.w;
    // distance strip: too close (red) | sweet spot (green) | losing them (amber)
    const float sx = x + 20, sw = w - 150, sy = y + 32; rect2D(sx - 2, sy - 2, sw + 4, 21, hud::INK);
    rect2D(sx, sy, sw * 0.12f, 10, rgb(200, 50, 50)); rect2D(sx + sw * 0.12f, sy, sw * 0.55f, 10, rgb(70, 190, 90)); rect2D(sx + sw * 0.67f, sy, sw * 0.33f, 10, rgb(230, 160, 40));
    float k = clampf(bd / 175.f, 0, 1);
    rect2D(sx + sw * k - 2, sy - 4, 4, 18, rgb(255, 255, 255));
    rect2D(sx, sy + 14, sw * clampf(best->sus, 0, 1), 5, rgb(255, 80, 60));   // how suspicious they are
    text2D(x + w - 12 - textWidth(bd < 16 ? "TOO CLOSE!" : bd > 120 ? "LOSING THEM" : "GOOD", 1.6f), y + 36, bd < 16 ? "TOO CLOSE!" : bd > 120 ? "LOSING THEM" : "GOOD", 1.6f, bd < 16 ? rgb(255, 90, 80) : rgb(211, 194, 165), 255, 0, false);
}
void drawWorld(float t) {
    MeshBuilder &m = act::mesh();
    for (auto &l : locks) {
        if (!l.ok || !act::visible(l.x, l.z, 220)) continue;
        bool want = false; for (auto &r : runs) if (r.state == S_JACKED && r.cargo) want = true;
        RGB c = rgb(180, 100, 255);
        act::ring(l.x, l.z, 4.5f * (0.9f + 0.1f * sinf(t * 3)), c, want ? 230 : 120);
        if (want) act::column(l.x, l.z, 1.0f, 9, c, 150);
        float y = world::height(l.x, l.z) + 3.2f + sinf(t * 2) * 0.25f;   // a padlock
        m.obox({l.x, y, l.z}, 0.45f, 0.35f, 0.15f, t, c);
        m.obox({l.x, y + 0.5f, l.z}, 0.3f, 0.2f, 0.06f, t, rgb(211, 194, 165));
    }
    for (auto &r : runs) {
        if (!r.cargo || r.state == S_DONE) continue;
        Car *c = carById(r.car); if (!c || c->wrecked || !act::visible(c->x, c->z, 170)) continue;
        float y = c->y + CAR_TYPES[c->type].hgt + 0.05f, fx = sinf(c->h), fz = cosf(c->h);
        RGB col = runColor(r);
        if (r.kind == K_AMMU) {   // CTW: the blue star on the roof
            for (int k = 0; k < 5; k++) {
                float a0 = c->h + k * 2 * PI / 5, a1 = a0 + PI / 5, a2 = a0 - PI / 5;
                V3 tip = {c->x + sinf(a0) * 1.0f, y, c->z + cosf(a0) * 1.0f}, l1 = {c->x + sinf(a1) * 0.42f, y, c->z + cosf(a1) * 0.42f}, l2 = {c->x + sinf(a2) * 0.42f, y, c->z + cosf(a2) * 0.42f};
                V3 ce = {c->x, y, c->z};
                m.tri(tip, l1, l2, col); m.tri(l2, l1, ce, col);
            }
        } else if (r.kind == K_MONEY) {   // armoured plates + a gold bar on top
            m.obox({c->x, y + 0.08f, c->z}, 0.5f, 0.08f, 1.1f, c->h, rgb(255, 205, 60));
            m.obox({c->x + fz * 1.1f, y - 0.9f, c->z - fx * 1.1f}, 0.04f, 0.35f, 1.6f, c->h, rgb(154, 141, 120));
            m.obox({c->x - fz * 1.1f, y - 0.9f, c->z + fx * 1.1f}, 0.04f, 0.35f, 1.6f, c->h, rgb(154, 141, 120));
        } else {                          // a gang van: their colour striped down the roof
            m.obox({c->x, y + 0.03f, c->z}, 0.25f, 0.04f, 2.2f, c->h, col);
        }
    }
}
void blips(BlipFn f) {
    for (auto &r : runs) {
        if (!r.cargo || r.state == S_DONE) continue;
        Car *c = carById(r.car); if (!c || c->wrecked) continue;
        if (P.car >= 0 && &cars[P.car] == c) continue;
        if (dist(P.x, P.z, c->x, c->z) > (r.tailing ? 400.f : 220.f)) continue;
        act::blipName = "VAN WORTH ROBBING"; f(c->x, c->z, mk(MK_EARN), mi(r.kind == K_MONEY ? MI_CASH : r.kind == K_AMMU ? MI_GUN : MI_VAN));
    }
    bool want = false; for (auto &r : runs) if (r.state == S_JACKED && r.cargo) want = true;
    for (auto &l : locks) if (l.ok && want) act::blipName = "DROP THE VAN HERE", f(l.x, l.z, mk(MK_SELL), mi(MI_DROP));
}
void stats(char out[][48], int &n) { snprintf(out[n++], 48, "VANS CRACKED: %d", cracked); snprintf(out[n++], 48, "TAILS PULLED OFF: %d", tails); }
bool debug(const char *s) {
    { int n; float h; if (sscanf(s, "lineup %d %f", &n, &h) == 2) { peds::debugLineup = n; peds::debugLineupH = h; return true; } if (sscanf(s, "lineup %d", &n) == 1) { peds::debugLineup = n; return true; } }
    { float h; if (sscanf(s, "camh %f", &h) == 1) { ::debugCamH = h; return true; } }
    int a;
    if (sscanf(s, "vanspawn %d", &a) == 1) {
        if (a == K_MONEY) {   // the next bank delivery, right now
            int best = -1; float bd = 1e9f;
            for (int i = 0; i < rob::count(); i++) if (rob::layout(i).type == rob::BANK) { float d = dist(rob::layout(i).x, rob::layout(i).z, P.x, P.z); if (d < bd) { bd = d; best = i; } }
            if (best >= 0) { float x, z, h; rob::frontRoad(best, x, z, h); spawnVan(K_MONEY, -1, best, x, z); }
        } else if (a == K_GANG) {
            int best = -1; float bd = 1e9f;
            for (int i = 0; i < gangs::hideoutCount(); i++) { float d = dist(gangs::hideout(i).x, gangs::hideout(i).z, P.x, P.z); if (d < bd) { bd = d; best = i; } }
            if (best >= 0) { float x, z; gangs::hideoutRoad(best, x, z); spawnVan(K_GANG, gangs::hideoutGang(best), best, x, z); }
        } else spawnVan(K_AMMU, -1, -1, 0, 0);
        return true;
    }
    if (!strcmp(s, "vancrack")) { for (auto &r : runs) if (r.state == S_JACKED && r.cargo) { mg.on = true; mg.car = r.car; mg.kind = r.kind; finishCrack(true); } return true; }
    if (!strcmp(s, "vaninfo")) {
        for (auto &r : runs) { Car *c = carById(r.car); printf("VAN kind %d state %d d %.0f goal %.0f sus %.2f tail %d cargo %d mode %d age %.0f\n", r.kind, r.state, c ? dist(P.x, P.z, c->x, c->z) : -1.f, c ? dist(c->x, c->z, c->goX, c->goZ) : -1.f, r.sus, r.tailing, r.cargo, c ? c->goMode : -1, r.age); }
        return true;
    }
    if (!strcmp(s, "vantp")) {   // drop in behind the newest run, 45 m back, in a car
        if (runs.empty()) return true;
        Car *c = carById(runs.back().car); if (!c) return true;
        float x = c->x - sinf(c->h) * 45, z = c->z - cosf(c->h) * 45;
        debugTeleport(x, z);
        return true;
    }
    if (!strcmp(s, "vanarrive")) {   // fast-forward the newest run to just short of its drop
        if (runs.empty()) return true;
        Run &r = runs.back(); Car *c = carById(r.car); if (!c || r.state != S_DRIVE) return true;
        float dx = c->goX - c->x, dz = c->goZ - c->z, l = sqrtf(dx * dx + dz * dz) + 1e-3f;
        for (int k = 0; k < 4 && r.kind != K_AMMU; k++) { float a = k * PI / 2, ux = sinf(a), uz = cosf(a); if (world::cellAt(c->goX - ux * 20, c->goZ - uz * 20) == world::C_ROAD && world::cellAt(c->goX - ux * 70, c->goZ - uz * 70) == world::C_ROAD) { dx = ux; dz = uz; l = 1; break; } }   // up the street it's on
        r.tailT = 30; c->x = c->goX - dx / l * 20; c->z = c->goZ - dz / l * 20; c->y = world::height(c->x, c->z); c->h = atan2f(dx, dz); c->vx = c->vz = 0;
        if (P.car >= 0) { Car &pc = cars[P.car]; pc.x = c->x - dx / l * 50; pc.z = c->z - dz / l * 50; pc.y = world::height(pc.x, pc.z); pc.vx = pc.vz = 0; P.x = pc.x; P.z = pc.z; }
        else { P.x = c->x - dx / l * 50; P.z = c->z - dz / l * 50; P.y = world::height(P.x, P.z); }
        return true;
    }
    if (!strcmp(s, "vandrop")) {    // stand at the newest run's drop-off door
        if (runs.empty() || runs.back().dest < 0) return true;
        const rob::Layout &L = runs.back().kind == K_MONEY ? rob::layout(runs.back().dest) : gangs::hideout(runs.back().dest);
        V3 p = L.at(0, 3); debugTeleport(p.x, p.z);
        return true;
    }
    if (!strcmp(s, "vanjack")) {    // carjack the newest run
        if (runs.empty()) return true;
        int ci = carIndex(runs.back().car); if (ci < 0) return true;
        P.x = cars[ci].x; P.z = cars[ci].z; debugEnterCar(ci);
        return true;
    }
    if (!strcmp(s, "goto lockup")) {
        int l = nearestLock(P.x, P.z); if (l < 0) return true;
        debugTeleport(locks[l].x, locks[l].z);
        return true;
    }
    if (!strcmp(s, "heatinfo")) {
        float x, z, r, l; bool hz = police::heatZone(x, z, r, l);
        printf("HEAT stars %d look %d/%d car %d/%d partner %d/%d face %d zone %d r %.0f left %.0f in %d susp %.2f\n", police::stars(), police::idMatch(police::ID_LOOK), police::idKnown(police::ID_LOOK),
               police::idMatch(police::ID_CAR), police::idKnown(police::ID_CAR), police::idMatch(police::ID_PARTNER), police::idKnown(police::ID_PARTNER), police::idMatch(police::ID_FACE), hz, r, l, hz && dist(P.x, P.z, x, z) < r, police::suspicion());
        return true;
    }
    if (!strcmp(s, "takedown")) { police::copCarWrecked(); return true; }
    if (!strcmp(s, "witnesscrime")) { police::crime(1, 0.3f, P.x, P.z, true); return true; }
    if (!strcmp(s, "mugtest")) {   // a civilian in front of you, unarmed, and a gun on them for 3 s
        Ped *b = 0; float bd = 1e9f;
        for (auto &q : peds::list) if (!q.cop && q.gang < 0 && q.state != PED_DEAD && q.state != PED_DOWN) { float d = dist(q.x, q.z, P.x, P.z); if (d < bd) { bd = d; b = &q; } }
        if (b) { b->x = P.x + sinf(P.h) * 4; b->z = P.z + cosf(P.h) * 4; b->armed = false; b->tough = false; b->state = PED_IDLE; b->stateT = 10; }
        peds::debugMugT = 3;
        return true;
    }
    if (!strcmp(s, "angrynear")) {
        Ped *b = 0; float bd = 1e9f;
        for (auto &q : peds::list) if (!q.cop && q.gang < 0 && q.state != PED_DEAD && q.state != PED_DOWN) { float d = dist(q.x, q.z, P.x, P.z); if (d < bd) { bd = d; b = &q; } }
        if (b) { b->x = P.x + 3; b->z = P.z; b->tough = true; b->armed = false; b->state = PED_FIGHT; b->stateT = 9; b->shootT = 0.5f; }
        return true;
    }
    if (!strcmp(s, "aiinfo")) {
        int u[4] = {0}, calls = 0, fights = 0, hands = 0, footcops = 0;
        for (auto &c : cars) if (c.cop && !c.wrecked) u[c.unit & 3]++;
        for (auto &q : peds::list) { calls += q.state == PED_CALL; fights += q.state == PED_FIGHT; hands += q.state == PED_HANDSUP; footcops += q.cop && q.state == PED_COP_CHASE; }
        printf("AI stars %d cops lcpd %d noose %d fib %d army %d heli %d foot %d | calls %d fights %d handsup %d hp %.0f\n", police::stars(), u[0], u[1], u[2], u[3], police::heliOn(), footcops, calls, fights, hands, P.health);
        return true;
    }
    if (!strcmp(s, "nocops")) { police::reset(); return true; }
    if (!strcmp(s, "crackauto")) { if (mg.on) { if (mg.kind == K_GANG) mg.pick = mg.stash < 0 ? 0 : mg.stash; finishCrack(true); } return true; }
    return false;
}
}
