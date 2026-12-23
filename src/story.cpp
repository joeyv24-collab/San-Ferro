// The story. One mission so far: WELCOME BACK. Talking happens in full-screen scenes with the sisters' real models; on the move
// they bicker in subtitles. Everything they say is in the tables below, so rewriting the script never touches the code.
#include "act.h"
#include "citymap.h"
#include "hud.h"
#include "audio.h"
void leaveCar();   // main.cpp
void drawTalkers(int left, int right, int speaking, const char *clip, float t, float dt);   // main.cpp: two sisters, waist up

namespace story {
using act::dist; using act::rnd;
enum { NEATO, NYX, NEXA };
struct Line { int who; const char *clip, *text; };
static const Line CALL[] = {
    {NYX, "Talk", "NEATO! TELL ME YOU'RE OFF THE BUS."},
    {NEATO, "Talk", "TEN MINUTES AGO. I HAVEN'T EVEN FOUND COFFEE YET. WHAT DID YOU DO?"},
    {NYX, "Shrug", "WHY DO YOU ALWAYS THINK I DID SOMETHING?"},
    {NEATO, "Cross", "TWO YEARS OF NOTHING. THEN ONE TEXT, AND IT JUST SAYS HELP."},
    {NYX, "Think", "...OKAY, I DID SOMETHING. COME AND MEET ME."},
    {NYX, "Wave", "AND BRING A CAR! ANY CAR. IT DOESN'T HAVE TO BE YOURS."}, {-1, 0, 0}};
static const Line MEET[] = {
    {NYX, "Wave", "YOU CAME! YOU LOOK TERRIBLE!"},
    {NEATO, "Cross", "MISSED YOU TOO. TALK."},
    {NYX, "Shrug", "THE MISSION SAINTS HAVE THE LEMON."},
    {NEATO, "Surprised", "OUR LEMON? THE CAR THE THREE OF US BUILT OUT OF SCRAP?"},
    {NYX, "Think", "I MIGHT HAVE BET IT ON A RACE. AND I MIGHT HAVE LOST."},
    {NEATO, "Talk", "DOES NEXA KNOW?"},
    {NYX, "Cross", "NEXA CAN NEVER KNOW. IT'S SITTING RIGHT THERE ON SAINTS TURF. WE WALK IN, WE DRIVE OUT. EASY."}, {-1, 0, 0}};
static const Line HOME[] = {
    {NEXA, "Cross", "SO. THE LEMON WENT FOR A DRIVE."},
    {NYX, "Surprised", "NEXA! HI! OKAY, SO, FUNNY STORY..."},
    {NEXA, "Talk", "I WATCHED YOU LOSE THAT RACE, NYX. I WANTED TO SEE WHICH ONE OF YOU WOULD FIX IT."},
    {NEATO, "Shrug", "GOOD TO SEE YOU TOO, SIS."},
    {NYX, "Think", "GUYS? THERE'S AN ENVELOPE IN THE GLOVEBOX. IT'S PHOTOS. OF US. MINE'S FROM THIS MORNING."},
    {NEATO, "Surprised", "WHO TOOK THEM?"},
    {NYX, "Shrug", "THERE'S NO NAME. JUST A LETTER ON THE BACK. A V."},
    {NEXA, "Cross", "...GET INSIDE. BOTH OF YOU. NOW."}, {-1, 0, 0}};
// said on the road, one after another with a breath between
static const Line DRIVE[] = {
    {NYX, 0, "YOU COULD'VE CALLED, YOU KNOW. TWO YEARS."}, {NEATO, 0, "YOU COULD'VE NOT GAMBLED OUR CAR."}, {NYX, 0, "SO WE'RE EVEN."}, {NEATO, 0, "WE ARE NOT EVEN."},
    {NYX, 0, "THEY'VE GOT GUYS WATCHING IT. FOUR. MAYBE. ONE MIGHT HAVE A SHOTGUN."}, {NEATO, 0, "YOU SAID EASY."}, {NYX, 0, "I SAID EASY-ISH."}, {-1, 0, 0}};
static const Line RUN[] = {
    {NYX, 0, "THEY'RE COMING! GO GO GO!"}, {NEATO, 0, "I'M GOING! DON'T SCRATCH THE PAINT, THEY SAID..."}, {NYX, 0, "HUH. THERE'S SOMETHING IN THE GLOVEBOX."}, {NEATO, 0, "LATER!"}, {-1, 0, 0}};
static const char *NAME[] = {"NEATO", "NYX", "NEXA"};

enum { IDLE, WAITING, GOMEET, GOLOT, STEAL, RUNHOME, DONE };   // WAITING: failed once, she's still standing there
static int phase = IDLE; static bool autoOn = false;   // prototype mission: off until the real script goes in (debug: "story")
static float delay = 14, cardT = 0, passT = 0, failT = 0; static char why[48] = ""; static int passed = 0;
static float mx, mz, lx, lz, hx, hz, lh = 0; static uint32_t lemon = 0; static std::vector<uint32_t> heavies; static bool guards = false, gps = false, spotted = false;
bool active() { return phase >= GOLOT && phase < DONE; }

// ---------------------------------------------------------------- talking
static const Line *talk = 0; static int li = 0; static float lt = 0, tt = 0; static int leftWho = NYX; static void (*after)() = 0;
bool talking() { return talk != 0; }
static void say(const Line *l, void (*fn)()) { talk = l; li = 0; lt = tt = 0; after = fn; leftWho = l[0].who == NEATO ? NYX : l[0].who; audio::ui(1); }
static void endTalk() { talk = 0; void (*f)() = after; after = 0; if (f) f(); }
void updateTalk(const Input &in) {
    const float dt = 1 / 30.f; lt += dt; tt += dt; int n = (int)strlen(talk[li].text); bool all = lt * 42 >= n;
    if (in.pressed & (B_START | B_CIRCLE)) { audio::ui(2); endTalk(); return; }
    if (in.pressed & (B_CROSS | B_TRIANGLE | B_SQUARE)) {
        if (!all) { lt = 99; return; }
        li++; lt = 0; audio::ui(0); if (talk[li].who < 0) { endTalk(); return; } if (talk[li].who != NEATO) leftWho = talk[li].who;
    }
}
static int wrap(const char *s, float size, float w, char out[][72], int max) {   // greedy word wrap
    int n = 0, len = 0; out[0][0] = 0; float cw = textWidth("M", size); int fit = std::min(70, (int)(w / cw));
    for (const char *p = s; *p && n < max;) { int k = 0; while (p[k] && p[k] != ' ') k++; if (len && len + 1 + k > fit) { if (++n >= max) break; len = 0; out[n][0] = 0; } if (len) out[n][len++] = ' '; memcpy(out[n] + len, p, k); len += k; out[n][len] = 0; p += k; while (*p == ' ') p++; }
    return std::min(max, n + 1);
}
void drawTalk(float dt) {
    if (!talk || talk[li].who < 0) return; const Line &l = talk[li]; float in = hud::easeOut(tt / 0.4f);
    begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(24, 20, 17), (uint8_t)(150 * in)); rect2D(0, 0, SCREEN_W, 46 * in, rgb(0, 0, 0)); end2D();
    drawTalkers(leftWho, NEATO, l.who, l.clip, lt, dt);
    begin2D(); RGB c = crew::color(l.who); float y = 372 + 60 * (1 - in); bool right = l.who == NEATO;
    hud::panel2D(26, y, 908, 140, 0, rgb(37, 30, 26), 245); rect2D(26, y, 908, 5, c);
    float nw = textWidth(NAME[l.who], 3) + 44, nx = right ? 904 - nw : 48; hud::slant2D(nx - 4, y - 28, nw + 8, 42, 12, hud::INK, 255); hud::slant2D(nx, y - 24, nw, 34, 12, c, 255); text2D(nx + 24, y - 17, NAME[l.who], 3, hud::INK, 255, 0.12f, false);
    char row[4][72]; int nr = wrap(l.text, 2.9f, 850, row, 4), shown = (int)(lt * 42);
    for (int i = 0; i < nr; i++) { int k = (int)strlen(row[i]); if (shown < k) row[i][std::max(0, shown)] = 0; shown -= k; if (row[i][0]) text2D(52, y + 26 + i * 29, row[i], 2.9f, rgb(255, 255, 255), 255, 0, false); if (shown <= 0) break; }
    hud::drawPrompt(914, y + 116, "X: NEXT   O: SKIP", 1.8f, 255, 2, rgb(197, 180, 154), false); end2D();
}
// ---------------------------------------------------------------- subtitles
static const Line *sub = 0; static int si = 0; static float st = 0;
static void chat(const Line *l) { sub = l; si = 0; st = -1.5f; }
static float readTime(const char *s) { return 1.6f + strlen(s) * 0.045f; }
static void updateChat(float dt) { if (!sub) return; st += dt; if (st > readTime(sub[si].text) + 0.7f) { st = 0; if (sub[++si].who < 0) sub = 0; } }

// ---------------------------------------------------------------- the mission
static void route(float x, float z) { if (!ui::waypoint || gps) { ui::waypoint = true; ui::wpX = x; ui::wpZ = z; gps = true; } }
static void unroute() { if (gps) ui::waypoint = false; gps = false; }
static Car *lem() { return lemon ? carById(lemon) : 0; }
static void places() {
    { float x = 3150, z = 1730; city::remap(x, z); if (!world::nearestCell(x, z, world::C_WALK, 200, mx, mz)) { mx = x; mz = z; } }
    // the Saints' corner: the closest street on their turf with room to park
    float best = 1e18f; lx = 2696; lz = 2700; for (float x = 200; x < world::SIZE - 200; x += 96) for (float z = 200; z < world::SIZE - 200; z += 96) {
        float gx = floorf(x / 96) * 96 + 8, gz = floorf(z / 96) * 96 + 56; int d = world::districtAt(gx, gz); if (d < 0 || gangs::owner(d) != 1 || world::cellAt(gx, gz) != world::C_ROAD || world::cellAt(gx + 10, gz) != world::C_WALK) continue;
        float q = dist(gx, gz, mx, mz); if (q > 350 && q < best) { best = q; lx = gx + 5; lz = gz; } }
    { float x = 3300, z = 2300; city::remap(x, z); if (!world::nearestCell(x, z, world::C_ROAD, 200, hx, hz)) { hx = x; hz = z; } }
}
static void clean() {
    unroute(); sub = 0; for (uint32_t id : heavies) if (Car *g = carById(id)) { g->job = 0; if (g->ai == AI_GANG) { g->ai = AI_TRAFFIC; traffic::initLane(*g); } } heavies.clear();
    for (auto &p : peds::list) if (p.ev == 2) { p.ev = 0; if (p.state != PED_DEAD) { p.alert = false; p.stateT = -1000; } }   // the ones still standing go home
    if (Car *c = lem()) c->job = 0; lemon = 0; guards = spotted = false;
}
static void fail(const char *s) { clean(); snprintf(why, sizeof why, "%s", s); failT = 4; phase = WAITING; plat_log("mission failed: %s", s); audio::ui(2); }
static void toMeet() { places(); phase = GOMEET; cardT = 5; route(mx, mz); plat_log("mission: welcome back"); }
static void toLot() { if (!crew::partner(NYX) && econ::who != NYX) crew::joinFromHome(NYX, mx, mz); phase = GOLOT; route(lx, lz); chat(DRIVE); }
static void finish() {
    if (P.car >= 0 && cars[P.car].id == lemon) leaveCar(); if (Car *c = lem()) { c->health = 100; fixDents(*c); }   // she's yours to drive off in
    clean(); phase = DONE; passT = 7; passed |= 1; wallet::earn(2000); playerEmote(EM_CHEER); audio::pickup(); plat_log("mission passed");
}
static void park() {
    Car c; c.type = CAR_VELA; c.color = 9; c.x = lx; c.z = lz; c.y = world::height(lx, lz); c.h = lh; c.ai = AI_NONE; c.job = 10; c.health = 100; lemon = cars[addCar(c)].id; guards = true;
    static const int W[4] = {weapons::W_PISTOL, weapons::W_FISTS, weapons::W_SHOTGUN, weapons::W_PISTOL};
    for (int i = 0; i < 4; i++) { float gx = lx + 4.5f + (i & 1) * 2.4f, gz = lz + (i - 1.5f) * 4.2f; float px, pz; if (world::collide(gx, gz, 0.8f, 0.6f, world::height(gx, gz), px, pz)) { gx += px; gz += pz; } Ped &p = peds::spawnGang(gx, gz, 1, W[i]); p.ev = 2; p.h = PI / 2 + i; p.hp = 55; }
}
void update(float dt, const Input &in, bool busy) {
    (void)in; if (cardT > 0) cardT -= dt; if (passT > 0) passT -= dt; if (failT > 0) failT -= dt; updateChat(dt);
    if (phase == DONE || talk) return;
    if (phase == IDLE) {
        if (!autoOn || busy || !playing() || econ::who != NEATO || police::stars() > 0 || (delay -= dt) > 0) return;
        say(CALL, toMeet); return;
    }
    if (phase >= GOLOT && !playing()) { fail(P.health <= 0 ? "YOU GOT WASTED" : "YOU GOT BUSTED"); return; }
    if (busy || !playing()) return;
    Car *me = P.car >= 0 && !P.passenger ? &cars[P.car] : 0; float sp = me ? fabsf(carSpeed(*me)) : 0;
    if (phase == GOMEET || phase == WAITING) {
        float d = dist(P.x, P.z, mx, mz); if (phase == GOMEET && gps && d < 40) unroute();
        if (police::stars() > 0 || econ::who != NEATO) return;
        if ((P.car < 0 && d < 4.5f) || (me && d < 13 && sp < 3)) { unroute(); if (phase == WAITING) { cardT = 5; toLot(); } else say(MEET, toLot); }
        return;
    }
    Car *c = lem(); float dl = dist(P.x, P.z, lx, lz);
    if (guards && !c) { fail("THE LEMON IS GONE"); return; } if (c && (c->wrecked || c->health <= 0)) { fail("THE LEMON GOT WRECKED"); return; }
    if (phase == GOLOT) { if (dl < 130 && !guards) park(); if (dl < 62 && guards) { phase = STEAL; unroute(); sub = 0; showPopup("NYX: THERE SHE IS! THE YELLOW ONE!"); } return; }
    if (phase == STEAL) {
        int up = 0; for (auto &p : peds::list) if (p.ev == 2 && p.state != PED_DEAD) { up++; if (p.hitT > 0 || (dist(p.x, p.z, P.x, P.z) < 15 && P.car < 0) || (me && me->id == lemon)) spotted = true; }
        if (spotted) for (auto &p : peds::list) if (p.ev == 2) p.alert = true;
        if (me && me->id == lemon) {
            phase = RUNHOME; route(hx, hz); chat(RUN); for (int i = 0; i < 2; i++) { Car g; if (!traffic::laneSpawn(60, 120, g)) continue; g.type = i ? CAR_BISON : CAR_FEROCE; g.color = 5; g.ai = AI_GANG; g.job = 10; g.health = 75; heavies.push_back(cars[addCar(g)].id); }
        } else if (dl > 330) fail("YOU LEFT THE LEMON BEHIND");
        return;
    }
    // RUNHOME
    int near_ = 0; for (size_t i = 0; i < heavies.size(); i++) { Car *g = carById(heavies[i]); if (!g || g->wrecked || g->health <= 0) { if (g) { g->job = 0; g->ai = AI_NONE; } heavies.erase(heavies.begin() + i--); continue; }
        float d = dist(g->x, g->z, P.x, P.z); if (d < 110) near_++; if (d > 380) { g->job = 0; g->ai = AI_TRAFFIC; traffic::initLane(*g); heavies.erase(heavies.begin() + i--); continue; }
        static float cl[64]; float &k = cl[g->id & 63]; k -= dt; if (d < 32 && k <= 0 && g->hasDriver && weapons::clearShot(g->x, g->z, P.x, P.z, g->y + 1.5f)) { weapons::fire(weapons::W_PISTOL, g->x, g->z, g->y + 1.8f, atan2f(P.x - g->x, P.z - g->z), weapons::BY_COP, g->id, 0.17f); k = 1.5f; } }
    if (c && dist(c->x, c->z, P.x, P.z) > 300) { fail("YOU LEFT THE LEMON BEHIND"); return; }
    if (me && me->id == lemon && dist(P.x, P.z, hx, hz) < 13 && sp < 3 && !near_ && police::stars() == 0) { unroute(); say(HOME, finish); }
}
static const char *objective(char *b, int n) {
    int near_ = 0; for (uint32_t id : heavies) if (Car *g = carById(id)) if (dist(g->x, g->z, P.x, P.z) < 110) near_++;
    bool in = P.car >= 0 && cars[P.car].id == lemon;
    switch (phase) {
    case GOMEET: case WAITING: if (econ::who != NEATO) return "SWITCH BACK TO NEATO"; if (police::stars() > 0) return "LOSE THE COPS, THEN MEET NYX"; if (phase == WAITING && dist(P.x, P.z, mx, mz) > 150) return 0; return phase == WAITING ? "TALK TO NYX TO TRY AGAIN" : "MEET NYX";
    case GOLOT: return P.car < 0 ? "GET A CAR AND HEAD FOR SAINTS TURF" : "DRIVE TO SAINTS TURF";
    case STEAL: return "TAKE BACK THE LEMON";
    case RUNHOME: if (!in) return "GET BACK IN THE LEMON"; if (near_) { snprintf(b, n, "SHAKE THE SAINTS   %d ON YOU", near_); return b; } if (police::stars() > 0) return "LOSE THE COPS"; return "DRIVE THE LEMON HOME";
    }
    return 0;
}
static bool target(float &x, float &z) {
    if (phase == GOMEET || phase == WAITING) { x = mx; z = mz; return true; } if (phase == GOLOT) { x = lx; z = lz; return true; }
    Car *c = lem(); if (!c) return false; if (phase == STEAL || (phase == RUNHOME && !(P.car >= 0 && cars[P.car].id == lemon))) { x = c->x; z = c->z; return true; } if (phase == RUNHOME) { x = hx; z = hz; return true; } return false;
}
int markers(float *xz, RGB *col, int max) { if (max < 1 || !target(xz[0], xz[1])) return 0; col[0] = rgb(255, 214, 40); return 1; }
void drawWorld(float t) {
    float x, z; if (!target(x, z)) return; float k = 0.85f + 0.15f * sinf(t * 4); RGB c = rgb(255, 214, 40);
    if (phase != RUNHOME || P.car < 0 || dist(P.x, P.z, x, z) < 200) { act::ring(x, z, (phase <= GOMEET ? 3 : 6) * k, c); act::column(x, z, 2, 24, c, 140); }
    if ((phase == GOMEET || phase == WAITING) && !crew::partner(NYX) && econ::who != NYX && act::visible(mx, mz, 90)) { Player s; s.x = mx; s.z = mz; s.y = world::height(mx, mz); s.h = atan2f(P.x - mx, P.z - mz); s.idleT = t; drawCrewBody(s, rgb(255, 255, 255), false, 0, false, NYX); }
}
void hud() {
    char b[80]; const char *o = cardT > 3.4f ? 0 : objective(b, sizeof b); RGB c = rgb(255, 214, 40);
    if (o && passT <= 0) { float w = std::max(240.f, textWidth(o, 2.2f) + 44), x = SCREEN_W / 2 - w / 2; hud::panel2D(x, 14, w, 38, 8, rgb(35, 29, 25), 225); hud::slant2D(x, 14, 8, 38, 8, c, 255); text2D(x + 24, 23, o, 2.2f, rgb(255, 255, 255), 255, 0.08f); }
    if (sub && st > 0 && st < readTime(sub[si].text)) {
        char row[2][72]; int n = wrap(sub[si].text, 2.2f, 560, row, 2); const char *nm = NAME[sub[si].who]; float w = 0; for (int i = 0; i < n; i++) w = std::max(w, textWidth(row[i], 2.2f)); float nw = textWidth(nm, 1.8f) + 14, y = SCREEN_H - 196 - (n - 1) * 20, x = SCREEN_W / 2 - w / 2;
        rect2D(x - 14, y - 6, w + 28, 26 + (n - 1) * 20, rgb(21, 17, 15), 190); rect2D(x - 14, y - 24, nw, 18, crew::color(sub[si].who)); text2D(x - 7, y - 21, nm, 1.8f, hud::INK, 255, 0, false);
        for (int i = 0; i < n; i++) text2D(x, y + i * 20, row[i], 2.2f, rgb(255, 255, 255), 255, 0, false);
    }
    auto banner = [&](const char *big, const char *small, RGB col, float t, float life) { float in = hud::easeBack((life - t) / 0.4f), out = clampf(t / 0.5f, 0, 1), s = 7 * (0.6f + 0.4f * in), w = textWidth(big, s), y = 190; hud::quad2D(0, y - 24, SCREEN_W, y - 40, SCREEN_W, y + 84, 0, y + 100, hud::INK, (uint8_t)(215 * out)); hud::comicText(SCREEN_W / 2 - w / 2, y, big, s, col, (uint8_t)(255 * out), 0.2f); text2D(SCREEN_W / 2 - textWidth(small, 2.4f) / 2, y + 60, small, 2.4f, rgb(255, 255, 255), (uint8_t)(255 * out), 0.1f); };
    if (passT > 0) banner("MISSION PASSED!", "+$2000   THE LEMON'S YOURS TO KEEP DRIVING", rgb(120, 240, 130), passT, 7);
    else if (failT > 0) banner("MISSION FAILED", why, rgb(255, 90, 80), failT, 4); else if (cardT > 0) banner("WELCOME BACK", "GET THE LEMON BACK FROM THE MISSION SAINTS", c, cardT, 5);
}
void save(ByteW &w) { w.put(passed); w.put((uint8_t)(phase == IDLE ? 0 : phase == DONE ? 2 : 1)); }
void load(ByteR &r) { int p = r.get<int>(); uint8_t s = r.get<uint8_t>(); if (!r.ok) return; clean(); passed = p; if (s == 2) phase = DONE; else if (s == 1) { places(); phase = GOMEET; } }
const char *status() { return passed & 1 ? "STORY: WELCOME BACK - DONE" : phase == IDLE ? "STORY: WAIT FOR A CALL" : "STORY: WELCOME BACK"; }
void autoStart(bool on) { autoOn = on; }
bool debug(const char *s) {
    if (!strcmp(s, "story")) { clean(); phase = IDLE; delay = 0; autoOn = true; return true; }
    if (!strcmp(s, "storyend")) { places(); say(HOME, finish); return true; }
    if (!strcmp(s, "storystat")) { float x = 0, z = 0; bool t = target(x, z); int g = 0; for (auto &p : peds::list) if (p.ev == 2 && p.state != PED_DEAD) g++; char b[80]; const char *o = objective(b, sizeof b); printf("STORY phase %d talk %d line %d obj [%s] tgt %d %.0f,%.0f d %.0f guards %d heavies %d lemon %d hp %.0f stars %d money %d nyx %d\n", phase, talk != 0, li, o ? o : "", t, x, z, dist(x, z, P.x, P.z), g, (int)heavies.size(), lem() != 0, lem() ? lem()->health : -1, police::stars(), money, crew::partner(NYX)); fflush(stdout); return true; }
    if (!strcmp(s, "storygo")) { float x, z; if (target(x, z)) { if (phase == STEAL) x += 3; if (P.car >= 0) { Car &c = cars[P.car]; c.x = x; c.z = z; c.y = world::height(x, z); c.vx = c.vz = 0; } debugTeleport(x, z); } return true; }
    if (!strcmp(s, "storykill")) { for (auto &p : peds::list) if (p.ev == 2) { p.state = PED_DEAD; p.stateT = 20; } for (uint32_t id : heavies) if (Car *g = carById(id)) g->health = 0; return true; }
    if (!strcmp(s, "storycar")) { for (size_t i = 0; i < cars.size(); i++) if (cars[i].id == lemon) { debugEnterCar((int)i); break; } return true; }
    return false;
}
}
