// Things that happen to you. While you're roaming free the city throws something your way every minute or so: a purse snatcher,
// a street racer who fancies his chances, robbers with the take still in the car, a collector after one exact motor, a stranger
// who needs to be somewhere else right now. Ignore any of them and they're gone.
#include "act.h"
#include "hud.h"
#include "audio.h"
void leaveCar();   // main.cpp

namespace events {
using act::dist; using act::rnd;
enum { E_NONE, E_PURSE, E_RACE, E_ROBBERS, E_HOTCAR, E_RIDE, NE };
enum { JT_EVENT = 9 };
static int ev = E_NONE, phase = 0, done = 0, last = 0, stake = 0, type = 0; static char want[20]; static float t = 0, timer = 0, x = 0, z = 0, bx = 0, bz = 0, near_ = 0, cool = 60, shoot = 0; static uint32_t car = 0, look = 0; static std::vector<uint32_t> heavies;
static char line[80] = ""; static bool gps = false, autoOn = true; static float far0 = 0, close_ = 0;   // how far off it began, and the nearest you ever got
bool active() { return ev != E_NONE; }

static bool pavement(float r0, float r1, float &ox, float &oz) {
    for (int k = 0; k < 30; k++) { float a = rnd() * 2 * PI, r = r0 + rnd() * (r1 - r0), px = P.x + cosf(a) * r, pz = P.z + sinf(a) * r;
        if (!world::nearestCell(px, pz, world::C_WALK, 24, ox, oz) || world::districtAt(ox, oz) < 0) continue; float d = dist(ox, oz, P.x, P.z); if (d > r0 * 0.8f && d < r1 * 1.2f) return true; }
    return false;
}
static bool road(float cx, float cz, float r0, float r1, float &ox, float &oz) {
    for (int k = 0; k < 40; k++) { float a = rnd() * 2 * PI, r = r0 + rnd() * (r1 - r0), px = cx + cosf(a) * r, pz = cz + sinf(a) * r; if (px < 150 || pz < 150 || px > world::SIZE - 150 || pz > world::SIZE - 150) continue;
        if (!world::nearestCell(px, pz, world::C_ROAD, 40, ox, oz) || world::districtAt(ox, oz) < 0) continue; float d = dist(ox, oz, cx, cz); if (d > r0 * 0.8f && d < r1 * 1.2f) return true; }
    return false;
}
static void route(float gx, float gz) { if (!ui::waypoint || gps) { ui::waypoint = true; ui::wpX = gx; ui::wpZ = gz; gps = true; } }   // never tramples a waypoint you set yourself
static void finish(const char *why) {
    if (gps) { ui::waypoint = false; gps = false; }
    if (Car *c = carById(car)) { c->job = 0; if (c->ai == AI_FLEE || c->ai == AI_RACE) { c->ai = AI_TRAFFIC; traffic::initLane(*c); } }
    for (uint32_t id : heavies) if (Car *c = carById(id)) { c->job = 0; if (c->ai == AI_GANG) { c->ai = AI_TRAFFIC; traffic::initLane(*c); } } heavies.clear();
    for (auto &p : peds::list) p.ev = 0;
    if (why) showPopup(why); last = ev; ev = E_NONE; car = 0; cool = 45 + rnd() * 35;
}
static void win(int cash, const char *what) { char b[72]; wallet::earn(cash); snprintf(b, sizeof b, "%s +$%d", what, cash); done++; finish(b); if (P.car < 0) playerEmote(EM_CHEER); }
static void seen(float d) { if (far0 <= 0) far0 = close_ = d; close_ = std::min(close_, d); } static const char *ifCared(const char *why) { return far0 > 0 && close_ < far0 * 0.62f ? why : 0; }   // you only hear about it going wrong if you were after it
static void begin(int e, const char *shout) { far0 = close_ = 0; ev = e; phase = 0; t = 0; near_ = 0; showPopup(shout); audio::ui(1); plat_log("event %d: %s", e, shout); }

static Ped *thief() { for (auto &p : peds::list) if (p.ev == 1) return &p; return 0; }
static bool start(int e) {
    float ox, oz; Car c;
    switch (e) {
    case E_PURSE:
        if (!pavement(16, 34, bx, bz)) return false; look = rand() | 1; { Ped &p = peds::spawnThief(bx + (rnd() - .5f) * 3, bz + (rnd() - .5f) * 3); (void)p; }
        timer = 60; begin(e, "\"STOP! THIEF! HE'S GOT MY PURSE!\""); return true;
    case E_RACE: {
        if (P.car < 0 || P.passenger || isBoat(cars[P.car].type) || cars[P.car].type == CAR_TRAM || !traffic::laneSpawn(35, 90, c)) return false;
        c.type = rand() & 1 ? CAR_VELA : CAR_FEROCE; c.color = rand() % 10; c.ai = AI_TRAFFIC; c.job = JT_EVENT; c.health = 140; car = cars[addCar(c)].id; stake = 100 + rand() % 5 * 50;
        timer = 45; begin(e, "RACER NEARBY - PULL UP ALONGSIDE TO TAKE THE BET"); return true; }
    case E_ROBBERS:
        if (!traffic::laneSpawn(60, 130, c)) return false;
        c.type = rand() & 1 ? CAR_FEROCE : CAR_BISON; c.color = 3; c.ai = AI_FLEE; c.job = JT_EVENT; c.health = 85; car = cars[addCar(c)].id; stake = 600 + rand() % 9 * 100; shoot = 3;
        timer = 100; begin(e, "ROBBERS ON THE RUN - THE CASH IS STILL IN THE CAR"); return true;
    case E_HOTCAR: {
        static const int T[] = {CAR_VELA, CAR_FEROCE, CAR_BISON, CAR_PICO, CAR_CABBIE, CAR_MULE}, PAY[] = {1500, 900, 1100, 700, 600, 800}; int k = rand() % 6; type = T[k]; stake = PAY[k]; { int i = 0; for (const char *n = CAR_TYPES[type].name; n[i] && i < 19; i++) want[i] = n[i] >= 'a' && n[i] <= 'z' ? n[i] - 32 : n[i]; want[i] = 0; }
        if (P.car >= 0 && cars[P.car].type == type) return false;
        if (!road(P.x, P.z, 260, 520, ox, oz)) return false; x = ox; z = oz; bool any = false; for (auto &q : cars) if (q.type == type && !q.wrecked && dist(q.x, q.z, P.x, P.z) < 200) any = true;
        if (!any && traffic::laneSpawn(90, 190, c)) { c.type = type; c.color = rand() % 10; c.ai = AI_TRAFFIC; addCar(c); }
        timer = 170; char b[72]; snprintf(b, sizeof b, "A COLLECTOR WANTS A %s: $%d, MINUS EVERY DENT", want, stake); begin(e, b); return true; }
    case E_RIDE:
        if (P.car < 0 || P.passenger || isBoat(cars[P.car].type) || cars[P.car].type == CAR_TRAM || !pavement(45, 110, bx, bz) || !world::nearestCell(bx, bz, world::C_ROAD, 14, ox, oz)) return false;
        look = rand() | 1; timer = 60; begin(e, "\"HEY! I NEED A RIDE! NOW!\""); return true;
    }
    return false;
}
static void ram(Car &g) {   // passengers with SMGs
    static float cl[64]; float &c = cl[g.id & 63]; c -= FRAME; float d = dist(g.x, g.z, P.x, P.z);
    if (d < 34 && c <= 0 && g.hasDriver && !g.wrecked && weapons::clearShot(g.x, g.z, P.x, P.z, g.y + 1.5f)) { weapons::fire(weapons::W_PISTOL, g.x, g.z, g.y + 1.8f, atan2f(P.x - g.x, P.z - g.z), weapons::BY_COP, g.id, 0.16f); c = 1.3f; }
}
void update(float dt, bool busy) {
    if (ev == E_NONE) {
        if (busy || !playing() || police::stars() > 0 || !autoOn || (tutorial::mask & 1) == 0) return;
        if ((cool -= dt) > 0) return; cool = 6;
        int e = 1 + rand() % (NE - 1); if (e == last) e = 1 + e % (NE - 1);
        start(e); return;
    }
    t += dt; timer -= dt;
    if (!playing()) { finish(0); return; }
    if (busy && phase == 0) { finish(0); return; }                     // started a job or a hold-up instead: fair enough
    Car *c = carById(car); Car *me = P.car >= 0 ? &cars[P.car] : 0; float mySp = me ? fabsf(carSpeed(*me)) : 0;
    switch (ev) {
    case E_PURSE: {
        Ped *p = thief();
        if (phase == 0) {
            if (!p) { finish(ifCared("THE THIEF GOT AWAY")); break; } seen(dist(p->x, p->z, P.x, P.z));
            x = p->x; z = p->z; snprintf(line, sizeof line, "CATCH THE THIEF");
            if (p->state == PED_DOWN || p->state == PED_DEAD || p->state == PED_HANDSUP) { phase = 1; timer = 45; p->ev = 0; showPopup("HE DROPPED THE PURSE"); break; }
            if (dist(x, z, P.x, P.z) > 105 || timer <= 0) finish(ifCared("THE THIEF GOT AWAY"));
        } else if (phase == 1) {
            snprintf(line, sizeof line, "GRAB THE PURSE"); if (P.car < 0 && dist(x, z, P.x, P.z) < 2.4f) { phase = 2; timer = 60; audio::pickup(); bodyClip(P, "Pickup"); stake = 80 + rand() % 200; showPopup("TAKE IT BACK TO HER... OR DON'T"); } else if (timer <= 0) finish("SOMEONE ELSE PICKED IT UP");
        } else {
            snprintf(line, sizeof line, "RETURN IT, OR WALK AWAY WITH $%d", stake);
            if (P.car < 0 && dist(bx, bz, P.x, P.z) < 3) win(150 + stake, "\"YOU'RE AN ANGEL!\""); else if (dist(bx, bz, P.x, P.z) > 120 || timer <= 0) win(stake, "FINDERS KEEPERS");
        }
        break; }
    case E_RACE: {
        if (!c) { finish("THE RACER LOST INTEREST"); break; }
        float d = dist(c->x, c->z, P.x, P.z);
        if (phase == 0) {
            snprintf(line, sizeof line, "PULL ALONGSIDE TO RACE FOR $%d", stake); if (timer <= 0 || d > 260) { finish(near_ > 0 ? "THE RACER DROVE OFF" : 0); break; }
            near_ = me && !P.passenger && d < 13 ? near_ + dt : std::max(0.f, near_ - dt);
            if (near_ > 1.1f) { if (wallet::total() < stake) { finish("\"COME BACK WITH SOME MONEY\""); break; } if (!road(P.x, P.z, 420, 700, x, z)) { finish(0); break; } phase = 1; timer = 3; c->ai = AI_RACE; c->hasDriver = false; c->goX = x; c->goZ = z; route(x, z); showPopup("FIRST TO THE FLAG TAKES THE POT"); }
        } else if (phase == 1) {
            snprintf(line, sizeof line, "READY... %d", (int)ceilf(std::max(0.f, timer))); const float hold = powf(0.85f, dt * 60); c->vx *= hold; c->vz *= hold; if (me) { me->vx *= hold; me->vz *= hold; }
            if (timer <= 0) { phase = 2; timer = 110; c->hasDriver = true; showPopup("GO!"); audio::ui(1); }
        } else {
            float a = dist(P.x, P.z, x, z), b = dist(c->x, c->z, x, z); char far_[16]; hud::away(far_, sizeof far_, a); snprintf(line, sizeof line, "%s   %s TO THE FLAG", a < b ? "YOU'RE AHEAD" : "HE'S AHEAD", far_);
            if (c->wrecked || c->health <= 0) { win(stake, "HE'S WRECKED - YOU WIN BY DEFAULT"); break; }
            if (a < 16 && me) { win(stake * 2, "YOU WIN!"); break; }
            if (b < 16) { wallet::pay(stake); finish("HE BEAT YOU - THAT'S HIS MONEY NOW"); break; }
            if (!me || timer <= 0) { wallet::pay(stake); finish("YOU QUIT - HE KEEPS THE POT"); }
        }
        break; }
    case E_ROBBERS: {
        if (!c) { finish(ifCared("THE ROBBERS GOT AWAY")); break; }
        x = c->x; z = c->z; float d = dist(x, z, P.x, P.z); snprintf(line, sizeof line, "STOP THE GETAWAY CAR   $%d INSIDE", stake); seen(d);
        if (c->wrecked || c->health < 30) {
            c->job = 0; c->hasDriver = false; c->ai = AI_NONE; for (int i = 0; i < 4; i++) wallet::dropCash(c->x + cosf(i * 1.57f) * 3.4f, c->z + sinf(i * 1.57f) * 3.4f, stake / 4);
            done++; car = 0; finish("GOT 'EM - THE CASH IS ALL OVER THE ROAD"); break;
        }
        if (d < 60) { if ((shoot -= dt) <= 0) { ram(*c); } }
        if (d > 440 || timer <= 0) finish(ifCared("THE ROBBERS GOT AWAY"));
        break; }
    case E_HOTCAR: {
        bool in = me && !P.passenger && me->type == type; int pay = 0;
        if (in) { pay = (int)(stake * std::max(0.2f, 1 - 0.13f * me->nDent - (100 - me->health) / 160.f)) / 10 * 10; route(x, z); snprintf(line, sizeof line, "DELIVER THE %s   WORTH $%d", want, pay); }
        else { if (gps) { ui::waypoint = false; gps = false; } snprintf(line, sizeof line, "FIND A %s   %d:%02d", want, (int)timer / 60, (int)timer % 60); }
        if (in && dist(P.x, P.z, x, z) < 11 && mySp < 3) {
            if (police::stars() > 0) { snprintf(line, sizeof line, "LOSE THE COPS FIRST"); break; }
            uint32_t id = me->id; int dents = me->nDent; leaveCar(); if (Car *q = carById(id)) { q->hasDriver = true; q->ai = AI_TRAFFIC; q->personal = -1; traffic::initLane(*q); }   // his driver takes it from here
            win(pay, dents == 0 ? "\"FLAWLESS!\"" : dents < 3 ? "\"IT'LL BUFF OUT.\"" : "\"WHAT DID YOU DO TO IT?!\"");
        } else if (timer <= 0) finish("THE COLLECTOR FOUND ANOTHER ONE");
        break; }
    case E_RIDE: {
        if (phase == 0) {
            snprintf(line, sizeof line, "STOP NEXT TO THEM"); if (timer <= 0 || dist(bx, bz, P.x, P.z) > 240) { finish("THEY FLAGGED DOWN SOMEONE ELSE"); break; }
            if (me && !P.passenger && dist(bx, bz, P.x, P.z) < 9 && mySp < 3) { if (!road(P.x, P.z, 420, 700, x, z)) { finish(0); break; } phase = 1; t = 0; timer = 40 + dist(P.x, P.z, x, z) / 11; route(x, z); static const char *W[] = {"\"DRIVE! DON'T ASK, JUST DRIVE!\"", "\"GO GO GO! I'LL EXPLAIN LATER!\"", "\"I'M LATE FOR MY OWN WEDDING!\"", "\"FOLLOW THAT... ACTUALLY, JUST GO!\""}; stake = rand() % 4; showPopup(W[stake]); }
        } else {
            snprintf(line, sizeof line, "GET THEM THERE   %ds", (int)std::max(0.f, timer)); near_ = me ? 0 : near_ + dt;
            if (heavies.empty() && t > 5 && phase == 1 && stake != 2) {
                phase = 2; int n = 0; for (int i = 0; i < 2; i++) { Car g; if (!traffic::laneSpawn(70, 130, g)) continue; g.type = CAR_BISON; g.color = 3; g.ai = AI_GANG; g.job = JT_EVENT; g.health = 70; heavies.push_back(cars[addCar(g)].id); n++; }
                if (n) showPopup("\"DON'T LOOK NOW, BUT THEY FOUND ME\"");
            }
            for (size_t i = 0; i < heavies.size(); i++) if (Car *g = carById(heavies[i])) { if (g->wrecked || g->health <= 0) { g->job = 0; g->ai = AI_NONE; wallet::earn(60); showPopup("ONE LESS CHASER +$60"); heavies.erase(heavies.begin() + i--); } else ram(*g); } else heavies.erase(heavies.begin() + i--);
            if (near_ > 8) finish("THEY FOUND ANOTHER RIDE"); else if (timer <= 0) finish("TOO SLOW - THEY JUMPED OUT");
            else if (me && dist(P.x, P.z, x, z) < 14 && mySp < 4) win(250 + (int)timer * 4 + (phase == 2 ? 200 : 0), "\"YOU'RE A LIFESAVER!\"");
        }
        break; }
    }
}
static RGB colour() { static const RGB C[] = {{255, 255, 255}, {255, 120, 200}, {255, 140, 40}, {255, 70, 70}, {90, 220, 255}, {130, 255, 120}}; return C[ev]; }
// where to look right now; false = nothing to point at
static bool target(float &tx, float &tz) {
    if (ev == E_NONE) return false; tx = x; tz = z;
    if (ev == E_PURSE && phase == 2) { tx = bx; tz = bz; } else if (ev == E_RIDE && phase == 0) { tx = bx; tz = bz; }
    else if (ev == E_RACE && phase == 0) { Car *c = carById(car); if (!c) return false; tx = c->x; tz = c->z; }
    else if (ev == E_HOTCAR && !(P.car >= 0 && cars[P.car].type == type)) { float b = 1e9f; bool ok = false; for (auto &q : cars) if (q.type == type && !q.wrecked && q.type != CAR_TRAM) { float d = dist(q.x, q.z, P.x, P.z); if (d < b) { b = d; tx = q.x; tz = q.z; ok = true; } } return ok; }
    return true;
}
int markers(float *xz, RGB *col, int max) { if (max < 1 || !target(xz[0], xz[1])) return 0; col[0] = colour(); return 1; }
void drawWorld(float clock) {
    if (ev == E_NONE) return; float tx, tz; float pulse = 0.85f + 0.15f * sinf(clock * 5);
    if (target(tx, tz)) { act::ring(tx, tz, (ev == E_PURSE ? 2.6f : 5.5f) * pulse, colour()); act::column(tx, tz, 1.6f, 20, colour(), 130); }
    if ((ev == E_PURSE || (ev == E_RIDE && phase == 0)) && act::visible(bx, bz, 90)) peds::drawFixture(bx, bz, atan2f(P.x - bx, P.z - bz), look, 0, false, cast::CIV, cast::C_WAVE);   // waving both arms
    if (ev == E_PURSE && phase == 1) { MeshBuilder &m = act::mesh(); float y = world::height(x, z) + 0.45f + 0.12f * sinf(clock * 4); m.box(x - .45f, y, z - .2f, x + .45f, y + .6f, z + .2f, rgb(230, 60, 130)); m.box(x - .2f, y + .6f, z - .05f, x + .2f, y + .8f, z + .05f, rgb(120, 20, 60)); }
}
void hud() {
    if (ev == E_NONE || !line[0]) return;
    static const char *NM[] = {"", "STOP, THIEF", "STREET RACE", "GETAWAY CAR", "WANTED: ONE CAR", "SOMEBODY NEEDS A LIFT"}; static const float FULL[] = {1, 60, 110, 100, 170, 100}; const RGB c = mix(colour(), rgb(255, 255, 255), 0.15f); const float in = phase ? 1.f : hud::easeOut(t / 0.35f); char ti[72], bo[72]; const char *g = strstr(line, ": "); if (g && g - line < 26) { snprintf(ti, sizeof ti, "%.*s", (int)(g - line), line); snprintf(bo, sizeof bo, "%s", g + 2); } else { snprintf(ti, sizeof ti, "%s", NM[ev % 6]); snprintf(bo, sizeof bo, "%s", line); }
    const hud::Card k = hud::task2D(ti, c, 0, std::max(300.f, textWidth(bo, 1.9f) + 76), 32, 16 - 80 * (1 - in)); text2D(k.x + 20, k.y + 9, bo, 1.9f, rgb(255, 255, 255), 255, 0, false); hud::clock2D(k.x + k.w + 6, k.y + 6, 26, timer, FULL[ev], c);
}
void save(ByteW &w) { w.put(done); }
void load(ByteR &r) { int d = r.get<int>(); if (r.ok) done = d; }
int count() { return done; }
void autoStart(bool on) { autoOn = on; }
bool debug(const char *s) {
    int n; if (sscanf(s, "event %d", &n) == 1 && n > 0 && n < NE) { if (ev) finish(0); bool ok = false; for (int i = 0; i < 40 && !ok; i++) ok = start(n); printf("EVENT %d %s\n", n, ok ? "ok" : "FAILED"); fflush(stdout); return true; }
    if (!strcmp(s, "evstat")) { float a = 0, b = 0; bool g = target(a, b); printf("EVSTAT ev %d phase %d timer %.0f line [%s] tgt %d %.0f,%.0f d %.0f done %d money %d\n", ev, phase, timer, line, g, a, b, dist(a, b, P.x, P.z), done, money); fflush(stdout); return true; }
    if (!strcmp(s, "evgo")) { float a, b; if (target(a, b)) { if (ev == E_RACE && phase == 0) if (Car *q = carById(car)) { a -= sinf(q->h) * 9; b -= cosf(q->h) * 9; if (P.car >= 0) cars[P.car].h = q->h; } if (P.car >= 0) { Car &c = cars[P.car]; c.x = a; c.z = b; c.y = world::height(a, b); c.vx = c.vz = 0; } P.x = a; P.z = b; P.y = world::height(a, b); } return true; }
    if (!strcmp(s, "evcar")) { for (size_t i = 0; i < cars.size(); i++) if (cars[i].type == type && !cars[i].wrecked) { cars[i].ai = AI_NONE; cars[i].hasDriver = false; debugEnterCar((int)i); break; } return true; }
    if (!strcmp(s, "evhit")) { for (auto &p : peds::list) if (p.ev == 1) { p.state = PED_DOWN; p.stateT = 3; } if (ev == E_ROBBERS) if (Car *c = carById(car)) c->health = 20; return true; }
    if (!strcmp(s, "events on")) { autoOn = true; cool = 1; tutorial::mask |= 1; return true; }
    return false;
}
}
