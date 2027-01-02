// Side jobs (CTW / classic GTA style): taxi, vigilante, firefighter, paramedic.
// Get in the right vehicle and press SELECT to start or quit. Each job levels up;
// hitting the gold mark unlocks a permanent perk.
#include "game.h"
#include "act.h"
#include "hud.h"
#include "mapicons.h"
#include "world.h"
#include "audio.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>

namespace jobs {
static const char *NAMES[NJOBS] = {"TAXI", "VIGILANTE", "FIREFIGHTER", "PARAMEDIC", "NOODLE RUN", "PEW & SONS RUN"};
static const int VEH[NJOBS] = {CAR_CABBIE, CAR_CRUISER, CAR_ENGINE, CAR_AMBULANCE, CAR_PICO, CAR_BISON};
static const int GOLD[NJOBS] = {25, 12, 12, 12, 8, 8};
static const char *PERKS[NJOBS] = {"FARES PAY DOUBLE", "MAX HEALTH 150", "FIREPROOF", "HEALTH REGENERATES", "STAMINA LASTS TWICE AS LONG", "100 FREE ROUNDS EVERY DAY"};
static const float HOSP_X = 2690, HOSP_Z = 1500;
int best[NJOBS];

static int kind = -1, level = 0, count = 0, phase = 0;
static float timer = 0, phaseT = 0, graceT = 0, nextT = 0;
static float pX, pZ, dX, dZ, tripDist, startHP;
static uint32_t look_ = 1, vehId = 0;
static std::vector<uint32_t> targets;
static char objective[64];

static float rnd() { return (rand() & 1023) / 1023.f; }
static float dist(float ax, float az, float bx, float bz) { return sqrtf((ax - bx) * (ax - bx) + (az - bz) * (az - bz)); }
bool gold(int j) { return best[j] >= GOLD[j]; }
int goldMark(int j) { return GOLD[j]; }
const char *name(int j) { return NAMES[j]; }
const char *perk(int j) { return PERKS[j]; }
bool active() { return kind >= 0; }
float maxHealth() { return gold(J_VIG) ? 150.f : 100.f; }
static int jobFor(const Car &c) {
    if (c.jobVeh == J_NOODLE || c.jobVeh == J_AMMU) return c.jobVeh;   // delivery vans: only the depot's own
    for (int j = 0; j < J_NOODLE; j++) if (VEH[j] == c.type) return j;
    return -1;
}

static bool sidewalkNear(float cx, float cz, float minR, float maxR, float &ox, float &oz) {
    for (int t = 0; t < 24; t++) {
        float a = rnd() * 2 * PI, r = minR + rnd() * (maxR - minR);
        float x = cx + cosf(a) * r, z = cz + sinf(a) * r;
        if (x < 200 || z < 200 || x > world::SIZE - 200 || z > world::SIZE - 200) continue;
        if (!world::nearestCell(x, z, world::C_WALK, 48, ox, oz)) continue;
        if (world::districtAt(ox, oz) < 0) continue;
        float d = dist(ox, oz, cx, cz); if (d < minR * 0.8f || d > maxR * 1.2f) continue;
        return true;
    }
    return false;
}
static bool roadNear(float cx, float cz, float minR, float maxR, float &ox, float &oz) {
    for (int t = 0; t < 24; t++) {
        float a = rnd() * 2 * PI, r = minR + rnd() * (maxR - minR);
        float x = cx + cosf(a) * r, z = cz + sinf(a) * r;
        if (!world::nearestCell(x, z, world::C_ROAD, 48, ox, oz)) continue;
        bool clear = true; for (auto &c : cars) if (fabsf(c.x - ox) < 10 && fabsf(c.z - oz) < 10) clear = false;
        if (clear) return true;
    }
    return false;
}
static void resetDelivery();
static void end(const char *why) {
    if (kind < 0) return;
    for (uint32_t id : targets) if (Car *c = carById(id)) { c->job = 0; if (c->ai == AI_FLEE || c->ai == AI_GANG) c->ai = AI_TRAFFIC; c->fireHP = 0; }
    resetDelivery();
    targets.clear();
    if (Car *v = carById(vehId)) v->siren = false;
    char b[72]; snprintf(b, sizeof b, "%s OVER - %s", NAMES[kind], why); showPopup(b);
    kind = -1; objective[0] = 0;
}
void cancel() { if (kind >= 0) end("YOU'RE OUT"); }
static void record(int j, int v) {
    bool was = gold(j);
    if (v > best[j]) best[j] = v;
    if (!was && gold(j)) {
        char b[72]; snprintf(b, sizeof b, "%s GOLD! PERK: %s", NAMES[j], PERKS[j]); showPopup(b); playerEmote(EM_CHEER);
        if (j == J_VIG) P.health = 150;
    }
}
static void pay(int amount, const char *what) {
    ledger::tag(ledger::JOBS); wallet::earn(amount);
    char b[72]; snprintf(b, sizeof b, "%s +$%d", what, amount); showPopup(b);
}

// ---------------------------------------------------------------- taxi + paramedic: pick up, drop off
static const char *FARES[] = {"TO THE PIER - AND STEP ON IT", "I'M LATE FOR A DATE", "FOLLOW THAT... NEVER MIND",
    "DON'T TALK, JUST DRIVE", "MY STARTUP JUST FOLDED. ANYWHERE.", "IS THIS CAB HAUNTED?", "AVOID THE HILLS, I GET SICK",
    "EXTRA TIP IF YOU HIT A MIME", "CAN YOU SMELL THAT TOO?", "AIRPORT. KIDDING. DOWNTOWN."};
// fare types (CTW/GTA): a plain ride, a rush job, a nervous tourist (every bump costs the tip), a thrill-seeker
// (catch air!), and a group with two stops
enum { F_PLAIN, F_RUSH, F_SMOOTH, F_THRILL, F_GROUP };
static const char *FTYPE[] = {"", "RUSH JOB", "NERVOUS TOURIST", "THRILL SEEKER", "GROUP - 2 STOPS"};
static int fare = F_PLAIN, stops = 1, airs = 0; static bool secondLeg = false; static float meter = 0, chatT = 0, lastHP = 100, airT = 0;
static void chat(const char *s) { if (chatT <= 0) { showPopup(s); chatT = 3.5f; } }
static void newPickup() {
    float minR = 60, maxR = 240;
    if (!sidewalkNear(P.x, P.z, minR, maxR, pX, pZ)) { pX = P.x + 80; pZ = P.z; }
    look_ = (uint32_t)rand();
    phase = 0; secondLeg = false; stops = 1;
    snprintf(objective, sizeof objective, kind == J_TAXI ? "PICK UP THE FARE" : "PICK UP THE PATIENT");
}
static void startDelivery() {
    if (kind == J_TAXI) {
        if (!secondLeg) {   // fresh fare (a group's second stop keeps the same fare)
            int k = rand() % 10; fare = k < 4 ? F_PLAIN : k < 6 ? F_RUSH : k < 8 ? F_SMOOTH : k < 9 ? F_THRILL : F_GROUP;
            if (count < 2) fare = F_PLAIN;
            stops = fare == F_GROUP ? 2 : 1; meter = 0; airs = 0;
        }
        float lo = stops == 2 && !secondLeg ? 200 : 300, hi = stops == 2 && !secondLeg ? 500 : 900;
        if (!sidewalkNear(P.x, P.z, lo, hi, dX, dZ)) { dX = P.x + 400; dZ = P.z; }
        if (fare == F_PLAIN) showPopup(FARES[rand() % 10]);
        else if (fare == F_RUSH) showPopup("RUSH JOB: I'M LATE - BIG TIP IF YOU FLY");
        else if (fare == F_SMOOTH) showPopup("TOURIST: PLEASE... GENTLY. EVERY BUMP COSTS YOU");
        else if (fare == F_THRILL) showPopup("THRILL SEEKER: GET SOME AIR AND I'LL PAY");
        else if (!secondLeg) showPopup("GROUP: TWO STOPS, TWO FARES");
    } else {
        if (!world::nearestCell(HOSP_X, HOSP_Z, world::C_ROAD, 160, dX, dZ)) { dX = HOSP_X; dZ = HOSP_Z; }
        showPopup(rand() & 1 ? "HANG IN THERE, BUDDY" : "PATIENT ON BOARD - GO!");
    }
    tripDist = dist(P.x, P.z, dX, dZ);
    float pace = kind == J_TAXI ? (fare == F_RUSH ? 15.f : fare == F_SMOOTH ? 9.f : 11.f) : 9.f + level * 0.35f;   // m/s you need to average
    timer = tripDist / pace + (kind == J_TAXI ? 20 : 25 - std::min(level, 10));
    startHP = cars[P.car].health; lastHP = startHP;
    phase = 2;
    int d = world::districtAt(dX, dZ);
    if (kind == J_TAXI) snprintf(objective, sizeof objective, "DROP OFF IN %s", d >= 0 ? world::districtName(d) : "TOWN");
    else snprintf(objective, sizeof objective, "GET TO SAN FERRO GENERAL");
}
static void updateRide(Car &c, float dt) {
    float sp = fabsf(carSpeed(c));
    if (phase == 0) {
        if (dist(c.x, c.z, pX, pZ) < 9 && sp < 3) { phase = 1; phaseT = kind == J_TAXI ? 1.2f : 2.0f; snprintf(objective, sizeof objective, "HOLD STILL..."); }
    } else if (phase == 1) {
        if (sp > 3) { phase = 0; snprintf(objective, sizeof objective, kind == J_TAXI ? "STOP NEXT TO THE FARE" : "STOP NEXT TO THE PATIENT"); }
        else if ((phaseT -= dt) <= 0) startDelivery();
    } else {
        timer -= dt;
        if (kind == J_TAXI) {   // the meter runs, the passenger reacts
            chatT -= dt;
            meter += sp * dt * 0.06f;
            if (c.health < lastHP - 1.5f) {
                if (fare == F_SMOOTH) { chat(rand() & 1 ? "AAH! MY NECK!" : "I'M LEAVING A REVIEW."); timer -= 4; }
                else chat(rand() & 1 ? "HEY! EYES ON THE ROAD!" : "WHOA!");
            }
            lastHP = c.health;
            if (c.air) airT += dt; else { if (airT > 0.6f) { airs++; if (fare == F_THRILL) { chat("WOOOO! AGAIN!"); meter += 25; } else if (fare == F_SMOOTH) { chat("I THINK I'M GOING TO BE SICK"); timer -= 6; } else chat("WHEEE!"); } airT = 0; }
            if (fare == F_RUSH && sp > 30) chat("YES! FASTER!");
        }
        if (dist(c.x, c.z, dX, dZ) < 11 && sp < 4) {
            if (kind == J_TAXI) {
                float dmg = std::max(0.f, startHP - c.health);
                int base = 15 + (int)(tripDist * 0.06f) + (int)meter, tip = std::max(0, (int)(timer * 1.0f - dmg * 2));
                if (fare == F_RUSH) tip = (int)(tip * 2.2f);
                if (fare == F_SMOOTH) tip = dmg < 2 ? tip * 3 : 0;
                if (fare == F_THRILL) tip = airs > 0 ? tip + airs * 40 : 0;
                int total = (base + tip) * (gold(J_TAXI) ? 2 : 1);
                count++; record(J_TAXI, count);
                pay(total, tip > 0 ? (fare == F_SMOOTH ? "SMOOTH RIDE TIP" : fare == F_THRILL ? "THRILL TIP" : "FARE + TIP") : "FARE");
                if (count % 5 == 0) pay(count * 20, "STREAK BONUS");
                if (stops == 2 && !secondLeg) { secondLeg = true; meter = 0; startDelivery(); snprintf(objective, sizeof objective, "SECOND STOP"); return; }
                stops = 1; secondLeg = false;
            } else {
                count++; level = count + 1; record(J_MED, count);
                pay(80 * count, "PATIENT SAVED");
                if (count % 4 == 0) { c.health = std::min(100.f, c.health + 40); }
            }
            newPickup();
        } else if (timer <= 0) {
            if (kind == J_TAXI) { showPopup("THE FARE JUMPED OUT - STREAK LOST"); count = 0; newPickup(); }
            else end("THE PATIENT DIDN'T MAKE IT");
        }
    }
}

// ---------------------------------------------------------------- vigilante (police car missions)
// each call is a different crime: stolen cars (run them down, or box them in for an ARREST bonus), armed
// robbers (they shoot back), street racers (fast, in pairs) and gang hits (they come for YOU)
enum { V_STOLEN, V_ARMED, V_RACERS, V_GANG };
static const char *VCALL[] = {"STOLEN VEHICLE", "ARMED ROBBERY SUSPECTS", "STREET RACERS", "GANG HIT SQUAD"};
static int vcall = 0; static float arrestT = 0; static uint32_t arresting = 0;
static void spawnTargets() {
    targets.clear();
    vcall = level <= 2 ? V_STOLEN : level == 3 ? V_ARMED : rand() % 4;
    int n = vcall == V_RACERS ? 2 : std::min(1 + level / 3, 4);
    for (int i = 0; i < n; i++) {
        Car c;
        if (!traffic::laneSpawn(vcall == V_GANG ? 140 : 110, 230, c)) continue;
        c.type = vcall == V_RACERS ? CAR_VELA : vcall == V_GANG ? CAR_BISON : level >= 6 && (rand() & 1) ? CAR_VELA : CAR_FEROCE;
        c.color = vcall == V_GANG ? 3 : rand() % 10;
        c.ai = vcall == V_GANG ? AI_GANG : AI_FLEE; c.job = JT_TARGET; c.health = 100 + level * 8;
        targets.push_back(cars[addCar(c)].id);
    }
    count = (int)targets.size();
    timer = 50 + 30 * count + level * 4;
    char b[72]; snprintf(b, sizeof b, "DISPATCH: %s", VCALL[vcall]); showPopup(b);
    snprintf(objective, sizeof objective, "LEVEL %d: %s", level, VCALL[vcall]);
}
static void updateVigilante(float dt) {
    if (nextT > 0) { if ((nextT -= dt) <= 0) spawnTargets(); return; }
    timer -= dt;
    int left = 0; bool giving = false;
    Car *me = P.car >= 0 ? &cars[P.car] : 0;
    for (size_t i = 0; i < targets.size(); i++) {
        Car *t = carById(targets[i]);
        if (!t) { targets.erase(targets.begin() + i); i--; end("A SUSPECT GOT AWAY"); return; }
        if (t->health <= 0 || t->wrecked) {
            t->job = 0; t->ai = AI_NONE; t->hasDriver = false;
            targets.erase(targets.begin() + i); i--;
            pay(60 * level, "SUSPECT DOWN");
            continue;
        }
        // beaten up and boxed in: they give up. pull alongside and stop to cuff them (double pay)
        if (vcall != V_GANG && t->health < 45 && t->hasDriver) {
            if (t->ai != AI_NONE) { t->ai = AI_NONE; showPopup("SUSPECT GIVING UP - PULL UP TO ARREST"); }
            giving = true;
            if (me && dist(me->x, me->z, t->x, t->z) < 10 && fabsf(carSpeed(*me)) < 3) {
                if (arresting != t->id) { arresting = t->id; arrestT = 0; }
                arrestT += dt;
                if (arrestT > 1.5f) {
                    t->job = 0; t->hasDriver = false; t->ai = AI_NONE;
                    targets.erase(targets.begin() + i); i--;
                    pay(120 * level, "ARRESTED - BONUS");
                    arresting = 0;
                    continue;
                }
            } else if (arresting == t->id) arrestT = 0;
            if (t->health > 60) { t->ai = AI_FLEE; }   // (repaired? no - but keep them honest)
        }
        bool shooter = (level >= 3 && vcall != V_STOLEN) || vcall == V_GANG;
        if (shooter && t->hasDriver && t->ai != AI_NONE) {   // armed suspects lean out and shoot back
            float d = dist(t->x, t->z, P.x, P.z);
            static float coolT[64]; float &cl = coolT[t->id & 63];
            cl -= dt;
            if (d < 40 && cl <= 0 && weapons::clearShot(t->x, t->z, P.x, P.z, t->y + 1.5f)) {
                float h = atan2f(P.x - t->x, P.z - t->z);
                weapons::fire(vcall == V_GANG ? weapons::W_SMG : weapons::W_PISTOL, t->x, t->z, t->y + 1.8f, h, weapons::BY_COP, t->id, 0.12f);
                cl = vcall == V_GANG ? 0.5f : level >= 7 ? 0.9f : 1.6f;
            }
        }
        if (dist(t->x, t->z, P.x, P.z) > 650) { removeCar((int)(t - &cars[0])); targets.erase(targets.begin() + i); i--; end("A SUSPECT GOT AWAY"); return; }
        left++;
    }
    if (left == 0) {
        record(J_VIG, level);
        pay(150 * level, "LEVEL COMPLETE");
        level++; nextT = 3; snprintf(objective, sizeof objective, "STAND BY FOR THE NEXT CALL");
    } else {
        if (giving) snprintf(objective, sizeof objective, arresting ? "HOLD STILL - CUFFING..." : "STOP NEXT TO THEM TO ARREST");
        else snprintf(objective, sizeof objective, "%s: %d LEFT", VCALL[vcall], left);
        if (timer <= 0) end("OUT OF TIME");
    }
}

// ---------------------------------------------------------------- deliveries: noodles + Ammu-Nation
// noodles: load up at Lucky Bowl, toss orders to customers as you roll past (slow down!), each one going cold
// on its own clock. Ammu-Nation: haul crates to drop points; rival crews try to take the truck.
struct Order { float x, z, t; bool done; };
static std::vector<Order> orders;
static float shopX, shopZ, ambushT; static bool loaded = false;
static void resetDelivery() { orders.clear(); loaded = false; secondLeg = false; stops = 1; }
static void loadOrders() {
    orders.clear();
    int n = kind == J_NOODLE ? std::min(3 + level, 8) : std::min(2 + level / 2, 5);
    float cx = P.x, cz = P.z;
    for (int i = 0; i < n; i++) {
        Order o{}; float x, z;
        bool ok = kind == J_NOODLE ? sidewalkNear(cx, cz, 70, 260, x, z) : roadNear(cx, cz, 260, 600, x, z);
        if (!ok) continue;
        o.x = x; o.z = z; o.done = false;
        o.t = kind == J_NOODLE ? 45 + dist(P.x, P.z, x, z) / 9.f - std::min(level, 6) * 2.f : 0;
        orders.push_back(o);
        if (kind == J_NOODLE) { cx = x; cz = z; }   // chain them through the neighbourhood
    }
    loaded = true; ambushT = 20;
    timer = kind == J_AMMU ? 140 + 40.f * orders.size() - level * 5 : 0;
    snprintf(objective, sizeof objective, kind == J_NOODLE ? "DELIVER %d ORDERS - DRIVE PAST SLOW" : "DROP %d CRATES - STOP AT EACH", (int)orders.size());
    showPopup(kind == J_NOODLE ? "ORDERS UP! KEEP THEM HOT" : "CRATES LOADED - WATCH YOUR MIRRORS");
}
static void updateDelivery(Car &c, float dt) {
    if (!loaded) {   // back at the shop: stop to reload
        snprintf(objective, sizeof objective, "RETURN TO THE SHOP TO RELOAD");
        if (dist(c.x, c.z, shopX, shopZ) < 14 && fabsf(carSpeed(c)) < 3) { level++; loadOrders(); }
        return;
    }
    int left = 0; float sp = fabsf(carSpeed(c));
    for (auto &o : orders) {
        if (o.done) continue;
        if (kind == J_NOODLE) {
            o.t -= dt;
            if (o.t <= 0) { o.done = true; showPopup("ORDER WENT COLD - NO TIP, ANGRY REVIEW"); count = std::max(0, count - 1); continue; }
            if (dist(c.x, c.z, o.x, o.z) < 8 && sp < 16) {
                o.done = true; count++;
                fx::dust({o.x, world::height(o.x, o.z) + 1, o.z});
                int tip = (int)(o.t * 1.5f);
                pay(25 + level * 5 + tip, tip > 30 ? "HOT NOODLES + TIP" : "DELIVERED");
                continue;
            }
        } else {
            if (dist(c.x, c.z, o.x, o.z) < 10 && sp < 3) {
                static float unload = 0; unload += dt;
                snprintf(objective, sizeof objective, "UNLOADING...");
                if (unload > 2) { unload = 0; o.done = true; count++; pay(140 + level * 30, "CRATE DELIVERED"); }
                left++; continue;
            }
        }
        left++;
    }
    if (kind == J_AMMU) {   // ambushes
        timer -= dt;
        if (timer <= 0) { end("OUT OF TIME"); return; }
        if ((ambushT -= dt) <= 0 && left > 0) {
            ambushT = std::max(12.f, 32.f - level * 3);
            int n = 1 + (level >= 3) + (level >= 6);
            for (int i = 0; i < n; i++) {
                Car g; if (!traffic::laneSpawn(110, 200, g)) continue;
                g.type = rand() & 1 ? CAR_BISON : CAR_FEROCE; g.color = 3; g.ai = AI_GANG; g.job = JT_AMBUSH; g.health = 90 + level * 6;
                targets.push_back(cars[addCar(g)].id);
            }
            showPopup("AMBUSH! THEY WANT THE GUNS");
        }
        for (size_t i = 0; i < targets.size(); i++) {
            Car *t = carById(targets[i]);
            if (!t || t->wrecked || t->health <= 0 || dist(t->x, t->z, P.x, P.z) > 400) {
                if (t && (t->wrecked || t->health <= 0)) pay(40, "AMBUSHER DOWN");
                if (t) { t->job = 0; if (t->ai == AI_GANG) t->ai = AI_NONE; }
                targets.erase(targets.begin() + i); i--; continue;
            }
            static float cool[64]; float &cl = cool[t->id & 63]; cl -= dt;
            float d = dist(t->x, t->z, P.x, P.z);
            if (d < 35 && cl <= 0 && weapons::clearShot(t->x, t->z, P.x, P.z, t->y + 1.5f)) {
                weapons::fire(weapons::W_SMG, t->x, t->z, t->y + 1.8f, atan2f(P.x - t->x, P.z - t->z), weapons::BY_COP, t->id, 0.14f);
                cl = 0.45f + rnd() * 0.4f;
            }
        }
    }
    if (left == 0) {
        record(kind, level);
        pay((kind == J_NOODLE ? 60 : 200) * level, "ROUND COMPLETE");
        loaded = false;
        for (uint32_t id : targets) if (Car *t = carById(id)) { t->job = 0; if (t->ai == AI_GANG) t->ai = AI_TRAFFIC; }
        targets.clear();
    } else if (kind == J_NOODLE || objective[0] != 'U') {
        snprintf(objective, sizeof objective, kind == J_NOODLE ? "%d ORDER%s TO GO" : "%d CRATE%s TO DROP", left, left > 1 ? "S" : "");
    }
}

// ---------------------------------------------------------------- firefighter
static void spawnFires() {
    targets.clear();
    int n = std::min(1 + level / 2, 4);
    float cx = P.x, cz = P.z;
    for (int i = 0; i < n; i++) {
        float x, z;
        if (!roadNear(cx, cz, i == 0 ? 160 : 10, i == 0 ? 380 : 40, x, z)) continue;
        if (i == 0) { cx = x; cz = z; }          // the rest cluster around the first: a pile-up
        Car c; { static const int T[] = {CAR_FEROCE, CAR_CABBIE, CAR_VELA, CAR_MULE, CAR_PICO, CAR_BISON}; c.type = T[rand() % 6]; } c.color = rand() % 10; c.x = x; c.z = z; c.h = rnd() * 2 * PI;
        c.y = world::height(x, z); c.health = 35; c.job = JT_FIRE; c.fireHP = 100;
        targets.push_back(cars[addCar(c)].id);
    }
    count = (int)targets.size();
    timer = 60 + 40 * count - std::min(level, 10) * 2;
    snprintf(objective, sizeof objective, "LEVEL %d: PUT OUT %d FIRE%s", level, count, count > 1 ? "S" : "");
}
static void updateFire(float dt) {
    if (nextT > 0) { if ((nextT -= dt) <= 0) spawnFires(); return; }
    timer -= dt;
    // leave a fire too long and it jumps to the next car over
    static float spreadT = 25; spreadT -= dt;
    if (spreadT <= 0 && targets.size() < 6) {
        spreadT = 25 - std::min(level, 8) * 1.5f;
        for (uint32_t id : std::vector<uint32_t>(targets)) {
            Car *t = carById(id); if (!t || t->fireHP <= 0) continue;
            for (auto &o : cars) {
                if (&o == t || o.fireHP > 0 || o.wrecked || o.driven || o.cop || o.type == CAR_ENGINE || dist(o.x, o.z, t->x, t->z) > 11) continue;
                o.fireHP = 100; o.job = JT_FIRE; o.health = std::min(o.health, 35.f); o.ai = AI_NONE; o.hasDriver = false;
                targets.push_back(o.id); timer += 25; showPopup("IT'S SPREADING!");
                break;
            }
            break;
        }
    }
    int left = 0;
    for (size_t i = 0; i < targets.size(); i++) {
        Car *t = carById(targets[i]);
        if (!t || t->wrecked) { targets.erase(targets.begin() + i); i--; showPopup("IT BURNED OUT"); continue; }
        if (t->fireHP <= 0) { t->job = 0; targets.erase(targets.begin() + i); i--; pay(50 * level, "FIRE OUT"); continue; }
        left++;
    }
    if (left == 0) {
        record(J_FIRE, level);
        pay(140 * level, "LEVEL COMPLETE");
        level++; nextT = 3; snprintf(objective, sizeof objective, "STAND BY FOR THE NEXT CALL");
    } else {
        snprintf(objective, sizeof objective, "LEVEL %d: %d FIRE%s LEFT", level, left, left > 1 ? "S" : "");
        if (timer <= 0) end("OUT OF TIME");
    }
}

// water cannon: the fire engine's right stick, job or not
void hose(Car &c, float aimH, float dt) {
    audio::hose();
    static float acc; acc += dt;
    float fx = sinf(aimH), fz = cosf(aimH);
    V3 nz = {c.x + sinf(c.h) * 1.8f, c.y + CAR_TYPES[c.type].hgt + 0.3f, c.z + cosf(c.h) * 1.8f};
    while (acc > 0.02f) {
        acc -= 0.02f;
        float s = (rnd() - 0.5f) * 0.12f, sp = 22 + rnd() * 4;
        fx::water(nz, {sinf(aimH + s) * sp + c.vx, 3.5f + rnd() * 1.5f, cosf(aimH + s) * sp + c.vz});
    }
    for (auto &o : cars) {
        if (&o == &c || o.wrecked) continue;
        float dx = o.x - nz.x, dz = o.z - nz.z;
        float along = dx * fx + dz * fz, side = fabsf(dx * fz - dz * fx);   // distance along / off the jet
        if (along < -1 || along > 24 || side > CAR_TYPES[o.type].wid * 0.5f + 1.2f + along * 0.06f) continue;
        if (o.fireHP > 0) {
            o.fireHP -= 55 * dt;
            if (rand() % 3 == 0) fx::steam({o.x, o.y + 1.5f, o.z});
            if (o.fireHP <= 0) { o.fireHP = 0; for (int k = 0; k < 6; k++) fx::steam({o.x, o.y + 1.5f, o.z}); }
        }
        if (o.burnT > 0) { o.burnT = 0; o.health = std::max(o.health, 5.f); for (int k = 0; k < 6; k++) fx::steam({o.x, o.y + 1.5f, o.z}); showPopup("FIRE OUT"); }
        if (!o.hasDriver || o.cop) { o.vx += fx * 4 * dt; o.vz += fz * 4 * dt; }   // the jet shoves things
    }
    peds::hose(nz.x, nz.z, aimH, 22);
}

static void initDepots();
static void updateDepots(float dt);
// ---------------------------------------------------------------- start / update
static void begin(int j, Car &c) {
    kind = j; level = 1; count = 0; vehId = c.id; graceT = 0; nextT = 0; targets.clear();
    c.siren = j != J_TAXI;
    char b[72]; snprintf(b, sizeof b, "%s JOB - GOLD AT %d%s", NAMES[j], GOLD[j], j == J_TAXI ? " FARES" : "");
    showPopup(b);
    if (j == J_TAXI || j == J_MED) newPickup();
    else if (j == J_VIG) spawnTargets();
    else if (j == J_NOODLE || j == J_AMMU) { shopX = c.x; shopZ = c.z; loadOrders(); }
    else spawnFires();
}
const char *prompt() {
    static char b[64];
    if (P.car < 0 || P.passenger || story::active()) return 0;
    int j = jobFor(cars[P.car]);
    if (j < 0 || kind >= 0) return 0;
    if (j == J_VIG && !cars[P.car].cop) return 0;
    snprintf(b, sizeof b, "SELECT: START %s JOB", NAMES[j]); return b;
}
bool update(const Input &in, float dt, float camYaw) {
    bool used = false;
    static bool inited; if (!inited) { initDepots(); inited = true; }
    updateDepots(dt);
    if (P.car >= 0) {
        Car &c = cars[P.car];
        int j = jobFor(c);
        if ((in.pressed & B_SELECT) && story::active()) { story::horn(); return true; }
        if ((in.pressed & B_SELECT) && j >= 0 && !P.passenger && !story::open(story::U_JOBS)) { showPopup("NOBODY'S HIRING. AUNTIE MO MIGHT BE"); return true; }
        if ((in.pressed & B_SELECT) && j == J_VIG && !P.passenger && !story::open(story::U_COP)) { showPopup("THE RADIO WANTS A BADGE NUMBER. DETECTIVE ORTIZ HAS ONE"); return true; }
        if ((in.pressed & B_SELECT) && j >= 0 && !P.passenger) {
            used = true;
            if (kind >= 0) end("QUIT");
            else if (j == J_VIG && police::stars() > 1) showPopup("LOSE THE HEAT FIRST");
            else if (j == J_VIG && !c.cop) showPopup("NOT A REAL COP CAR");
            else { if (j == J_VIG && police::stars() == 1) police::reset(); begin(j, c); }   // deputized: one star forgiven
        }
        if (P.car >= 0 && cars[P.car].type == CAR_ENGINE) {   // (not c: starting a job can put more cars in the list, and move this one)
            float fx = sinf(camYaw), fz = cosf(camYaw), rx = -cosf(camYaw), rz = sinf(camYaw);
            float m = sqrtf(in.rx * in.rx + in.ry * in.ry);
            if (m > 0.4f) hose(cars[P.car], atan2f(rx * in.rx - fx * in.ry, rz * in.rx - fz * in.ry), dt);
        }
    }
    // perks
    { static int lastDay = -1; if (gold(J_AMMU) && day != lastDay) { if (lastDay >= 0) { weapons::inv.ammo[weapons::W_PISTOL] += 60; weapons::inv.ammo[weapons::W_SMG] += 40; showPopup("PEW & SONS: 100 ROUNDS ON THE HOUSE"); } lastDay = day; } }
    if (gold(J_MED) && P.health > 0 && P.health < maxHealth()) P.health = std::min(maxHealth(), P.health + 1.5f * dt);
    if (kind < 0) return used;
    Car *v = carById(vehId);
    if (!v || v->wrecked || v->health <= 0) { end("VEHICLE DESTROYED"); return used; }
    if (P.car < 0 || &cars[P.car] != v) {
        graceT += dt;
        snprintf(objective, sizeof objective, "GET BACK IN THE %s (%d)", CAR_TYPES[v->type].name, (int)(10 - graceT) + 1);
        if (graceT > 10) end("YOU LEFT THE VEHICLE");
        return used;
    }
    if (graceT > 0) { graceT = 0; if (kind == J_TAXI || kind == J_MED) snprintf(objective, sizeof objective, phase == 2 ? "KEEP GOING" : "PICK UP"); }
    if (kind == J_TAXI || kind == J_MED) updateRide(*v, dt);
    else if (kind == J_VIG) updateVigilante(dt);
    else if (kind == J_NOODLE || kind == J_AMMU) updateDelivery(*v, dt);
    else updateFire(dt);
    return used;
}

// ---------------------------------------------------------------- depots: a job vehicle always waiting
struct Depot { int type; float sx, sz, x, z, h; RGB col; bool ok; };
static Depot depots[] = {
    {CAR_AMBULANCE, 2640, 1720, 0, 0, 0, rgb(255, 255, 255), false},   // San Ferro General
    {CAR_CRUISER, 3290, 1400, 0, 0, 0, rgb(80, 120, 255), false},      // SFPD HQ
    {CAR_ENGINE, 2290, 2210, 0, 0, 0, rgb(255, 80, 50), false},        // Station 7
    {CAR_CABBIE, 3150, 1180, 0, 0, 0, rgb(242, 196, 36), false},       // Lantern cab rank
    {CAR_CABBIE, 1650, 2700, 0, 0, 0, rgb(242, 196, 36), false},
    {CAR_ENGINE, 3500, 3150, 0, 0, 0, rgb(255, 80, 50), false},
    {CAR_PICO, 3230, 1320, 0, 0, 0, rgb(255, 160, 60), false},         // Lucky Bowl Noodles (Lantern)
    {CAR_BISON, 2450, 1900, 0, 0, 0, rgb(120, 200, 90), false},       // Ammu-Nation
};
static const int NDEPOT = sizeof depots / sizeof depots[0];
// the curb of the road cell nearest to (x,z), parked with the flow of traffic
static bool curb(float x, float z, float &ox, float &oz, float &h) {
    float rx, rz;
    if (!world::nearestCell(x, z, world::C_ROAD, 120, rx, rz)) return false;
    float bx = fmodf(rx, 96.f), bz = fmodf(rz, 96.f);
    if (bx < 16 && bz >= 16) { ox = floorf(rx / 96) * 96 + 14.2f; oz = rz; h = 0; }           // north-south road: east curb, heading +z
    else if (bz < 16 && bx >= 16) { oz = floorf(rz / 96) * 96 + 1.8f; ox = rx; h = PI / 2; }  // east-west road: north curb, heading +x
    else return false;                                                                       // intersection: try elsewhere
    return world::cellAt(ox, oz) == world::C_ROAD;
}
static void initDepots() {
    for (auto &d : depots) {
        for (int k = 0; k < 8 && !d.ok; k++) d.ok = curb(d.sx + k * 23.f, d.sz + k * 11.f, d.x, d.z, d.h);
    }
}
bool depot(int i, float &x, float &z, RGB &c, const char *&ch) {
    if (i < 0 || i >= NDEPOT) return false;
    x = depots[i].x; z = depots[i].z; c = mk(MK_EARN); { const int t = depots[i].type; ch = mi(t == CAR_AMBULANCE ? MI_CROSS : t == CAR_CRUISER ? MI_BADGE : t == CAR_ENGINE ? MI_FLAME : t == CAR_CABBIE ? MI_TAXI : t == CAR_PICO ? MI_BOWL : MI_GUN); }
    if (!depots[i].ok) { x = z = -99999; }
    return true;
}
bool depotSpot(float x, float z, float r) { for (auto &d : depots) if (d.ok && fabsf(d.x - x) < r && fabsf(d.z - z) < r) return true; return false; }
static void updateDepots(float dt) {
    static float t; if ((t -= dt) > 0) return; t = 1.0f;
    for (auto &d : depots) {
        if (!d.ok) continue;
        float dd = dist(P.x, P.z, d.x, d.z); if (dd > 230 || dd < 40) continue;   // appears off-screen, never pops in
        bool have = false;
        int jv = d.type == CAR_PICO ? J_NOODLE : d.type == CAR_BISON ? J_AMMU : -1;
        for (auto &c : cars) if (c.type == d.type && !c.wrecked && dist(c.x, c.z, d.x, d.z) < 30 && (jv < 0 || c.jobVeh == jv)) have = true;
        if (have) continue;
        Car c; c.type = d.type; c.cop = d.type == CAR_CRUISER; c.x = d.x; c.z = d.z; c.h = d.h; c.y = world::height(d.x, d.z);
        c.color = jv == J_NOODLE ? 0 : jv == J_AMMU ? 4 : rand() % 10; c.jobVeh = jv;
        addCar(c);
    }
}

// ---------------------------------------------------------------- drawing
int markers(float *xz, RGB *col, int max) {
    int n = 0;
    auto add = [&](float x, float z, RGB c) { if (n < max) { xz[n * 2] = x; xz[n * 2 + 1] = z; col[n] = c; n++; } };
    if (kind == J_TAXI || kind == J_MED) {
        if (phase < 2) add(pX, pZ, rgb(255, 230, 60)); else add(dX, dZ, rgb(255, 230, 60));
    } else if (kind == J_NOODLE || kind == J_AMMU) {
        if (!loaded) add(shopX, shopZ, rgb(255, 230, 60));
        for (auto &o : orders) if (!o.done) add(o.x, o.z, kind == J_NOODLE ? rgb(255, 160, 60) : rgb(255, 230, 60));
        for (uint32_t id : targets) if (Car *t = carById(id)) add(t->x, t->z, rgb(255, 60, 60));
    } else if (kind >= 0) for (uint32_t id : targets) if (Car *t = carById(id)) add(t->x, t->z, rgb(255, 60, 60));
    return n;
}
void drawWorld(float t) {
    // fires burn every frame, job or not (a job fire can outlive its job)
    static float acc; acc += FRAME; bool emit = acc > 0.05f; if (emit) acc = 0;
    for (auto &c : cars) if (c.fireHP > 0 && emit) {
        float dx = c.x - P.x, dz = c.z - P.z; if (dx * dx + dz * dz > 200 * 200) continue;
        float s = 1.2f + c.fireHP / 50.f;
        fx::fire({c.x, c.y + CAR_TYPES[c.type].hgt, c.z}, s); fx::smoke({c.x, c.y + 2.5f, c.z}, 2.5f);
        if (P.car < 0 && dx * dx + dz * dz < 12 && !gold(J_FIRE)) P.health -= 18 * 0.05f;
    }
    if (kind < 0) return;
    MeshBuilder m;
    VtxVec glow;
    float pulse = 0.85f + 0.15f * sinf(t * 4);
    auto ring = [&](float x, float z, float r, RGB c) {
        float y = world::height(x, z) + 0.3f; uint8_t a = 210;
        Vtx q[6] = {{x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z-r,1,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},
                    {x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},{x-r,y,z+r,0,1,c.r,c.g,c.b,a}};
        glow.insert(glow.end(), q, q + 6);
    };
    auto arrow = [&](float x, float y, float z, RGB c) {
        float b = sinf(t * 5) * 0.4f;
        m.cylinder({x, y + 1.2f + b, z}, 0, 0.9f, 1.2f, 4, c);
        m.box(x - 0.25f, y + 2.4f + b, z - 0.25f, x + 0.25f, y + 3.6f + b, z + 0.25f, c);
    };
    if (kind == J_TAXI || kind == J_MED) {
        if (phase < 2) {
            ring(pX, pZ, 4.5f * pulse, rgb(255, 230, 60));
            glPushMatrix();
            if (kind == J_TAXI) peds::drawFixture(pX, pZ, atan2f(P.x - pX, P.z - pZ), look_, 0);
            else peds::drawFixture(pX, pZ, 0.6f, look_, 1);
            glPopMatrix();
            arrow(pX, world::height(pX, pZ) + 3, pZ, rgb(255, 230, 60));
        } else {
            ring(dX, dZ, 6 * pulse, rgb(255, 230, 60));
            arrow(dX, world::height(dX, dZ) + 2, dZ, rgb(255, 230, 60));
        }
    } else if (kind == J_NOODLE || kind == J_AMMU) {
        if (!loaded) { ring(shopX, shopZ, 7 * pulse, rgb(255, 230, 60)); arrow(shopX, world::height(shopX, shopZ) + 2, shopZ, rgb(255, 230, 60)); }
        for (auto &o : orders) if (!o.done) {
            RGB col = kind == J_NOODLE ? (o.t < 10 && fmodf(t, 0.4f) < 0.2f ? rgb(255, 60, 60) : rgb(255, 160, 60)) : rgb(255, 230, 60);
            ring(o.x, o.z, (kind == J_NOODLE ? 4 : 7) * pulse, col);
            arrow(o.x, world::height(o.x, o.z) + 2, o.z, col);
            if (kind == J_NOODLE) { glPushMatrix(); peds::drawFixture(o.x, o.z, atan2f(P.x - o.x, P.z - o.z), (uint32_t)(o.x * 7 + o.z), 0); glPopMatrix(); }
        }
        for (uint32_t id : targets) if (Car *c = carById(id)) arrow(c->x, c->y + CAR_TYPES[c->type].hgt + 1, c->z, rgb(255, 60, 60));
    } else for (uint32_t id : targets) if (Car *c = carById(id))
        arrow(c->x, c->y + CAR_TYPES[c->type].hgt + 1, c->z, kind == J_FIRE ? rgb(255, 150, 40) : rgb(255, 60, 60));
    drawArrays(m.v.data(), (int)m.v.size());
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    drawArrays(glow.data(), (int)glow.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
void drawHUD() {
    if (kind < 0) return;
    char b[96];
    float tm = (kind == J_TAXI || kind == J_MED) && phase < 2 ? -1 : timer;
    if (kind == J_NOODLE) { tm = -1; for (auto &o : orders) if (!o.done && (tm < 0 || o.t < tm)) tm = o.t; }
    if ((kind == J_NOODLE || kind == J_AMMU) && !loaded) tm = -1;
    if (nextT > 0) tm = -1;
    if (kind == J_TAXI) { if (phase == 2 && fare != F_PLAIN) snprintf(b, sizeof b, "TAXI  %s  $%d", FTYPE[fare], 15 + (int)(tripDist * 0.06f) + (int)meter); else snprintf(b, sizeof b, "TAXI  FARES %d", count); }
    else if (kind == J_NOODLE) snprintf(b, sizeof b, "NOODLE RUN  ROUND %d", level);
    else if (kind == J_AMMU) snprintf(b, sizeof b, "PEW & SONS  ROUND %d", level);
    else if (kind == J_MED) snprintf(b, sizeof b, "PARAMEDIC  SAVED %d", count);
    else snprintf(b, sizeof b, "%s  LEVEL %d", NAMES[kind], level);
    const RGB jc = kind == J_TAXI ? rgb(248, 204, 50) : kind == J_VIG ? rgb(96, 150, 255) : kind == J_FIRE ? rgb(250, 96, 70) : kind == J_NOODLE ? rgb(255, 170, 74) : kind == J_AMMU ? rgb(140, 214, 110) : rgb(236, 236, 240);
    char ti[48], ri[48] = ""; { const char *g = strstr(b, "  "); if (g) { snprintf(ti, sizeof ti, "%.*s", (int)(g - b), b); snprintf(ri, sizeof ri, "%s", g + 2); } else snprintf(ti, sizeof ti, "%s", b); } static float full = 1, last = -1; if (tm > last + 2 || tm < 0) full = std::max(1.f, tm); last = tm;
    const float w = std::max(330.f, textWidth(objective, 2.f) + (tm >= 0 ? 92 : 44)); const hud::Card c = hud::task2D(ti, jc, *ri ? ri : 0, w, 36, 16, tm >= 0 ? 24.f : 0.f); text2D(c.x + 20, c.y + 11, objective, 2.f, rgb(255, 255, 255), 255, 0, false); if (tm >= 0) hud::clock2D(c.x + c.w + 6, c.y + 10, 27, tm, full, jc);
}
void addTimeForTest(float s) { timer += s; }
}
