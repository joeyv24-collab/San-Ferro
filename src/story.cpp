// The story. Four people have work for you; their letters are on the map, in orange. Walk up, watch the scene, do the job, and whatever the job
// taught you is open all over town from then on. A mission is a table of steps (what the goal line says, what the card in the corner says to
// press, how we know it's done) plus a little setting up, so writing the next one is mostly writing. The scenes themselves are in comic.cpp.
// Playtest builds have the whole city open from the start; the switch on the phone's STORY page turns the real thing on.
#include "act.h"
#include "citymap.h"
#include "hud.h"
#include "audio.h"
#include "mapicons.h"
#include "town.h"
#include "texts.h"
void leaveCar(); void cut();   // main.cpp: out of whatever you're in; and straight to the wipe, for being somewhere else
bool toScreen(V3 p, float &sx, float &sy);

namespace story {
using act::dist; using act::rnd;
enum { NEATO, NYX, NEXA, RICHIE, VAL, MO, DOUG };   // who's talking
enum { LASTCALL, STARTER, BLEND, NM };              // the ones you can play
enum { BLS = 20, BRS = 21, BDOT = 22 };             // the card's own pictures: a stick, the other stick, an orange dot
static const RGB HOT = rgb(255, 98, 36);

// ---------------------------------------------------------------- chapter one, for the phone and the cards
struct Row { const char *name, *boss, *letter, *pic, *line; struct { int icon, key; const char *what, *how; } opens[2]; };
static const Row CH[8] = {
    {"LAST CALL", "THE PINK PELICAN", "", "richie_a", "You've been fired. Leave before it gets worse, and take his car.", {{MI_HOUSE, MK_YOURS, "HOME", "SAVE, SLEEP, HIDE THINGS"}, {MI_CAR, MK_YOURS, "RICHIE'S CAR", "IT'S OUTSIDE. HE'S NOT COMING FOR IT"}}},
    {"STARTER STORE", "VAL", "V", "newgirl", "One store, one clerk, no guard. What's the worst he can do? Talk.", {{MI_BASKET, MK_EARN, "HOLD-UPS", "ANY STORE, ANY TIME. GOLD ON THE MAP"}, {MI_CARD, MK_SPEND, "SCRATCHERS", "OVER THE COUNTER AT ANY 25/8"}}},
    {"SPECIAL BLEND", "AUNTIE MO", "M", "mo_a", "She ordered oregano. This isn't oregano. Find it a good home.", {{MI_PILL, MK_DEAL, "DEALERS", "BUY LOW, SELL HIGH. GREEN ON THE MAP"}, {MI_PHONE, MK_DEAL, "THE TRADE PAGE", "ON YOUR PHONE: WHO'S PAYING WHAT"}}},
    {"SURGE PRICING", "AUNTIE MO", "M", "mo_b", "Nyx does the noodle run. Half of it isn't noodles.", {{MI_TAXI, MK_EARN, "SIDE JOBS", ""}, {MI_SPRAY, MK_SPEND, "SPRAY & PRAY", ""}}},
    {"SIDE A", "DEACON", "D", 0, "Race him for a garage. Win or lose, you have to hear his set.", {{MI_FLAG, MK_FUN, "RACES", ""}, {MI_KEY, MK_SPEND, "BUYING CARS", ""}}},
    {"STAFF ONLY", "VAL", "V", "newgirl", "In the back door, into the safe, and nobody any the wiser.", {{MI_GEM, MK_EARN, "SAFES AND JEWELERS", ""}, {MI_FENCE, MK_SELL, "THE FENCE", ""}}},
    {"GREEN THUMB", "AUNTIE MO", "M", "mo_a", "The \"oregano\" man has retired. Take over his plants.", {{MI_LEAF, MK_DEAL, "FARMS", ""}, {MI_FLASK, MK_DEAL, "LABS", ""}}},
    {"MOVING DAY", "VAL", "V", "newgirl", "Homeli's van is coming to empty Lucky Bowl. Take the van.", {{MI_VAN, MK_EARN, "VANS", ""}, {MI_CASH, MK_EARN, "MONEY TRUCKS", ""}}}};
static const int PAY[NM] = {212, 400, 300}, SCENE[NM] = {0, 4, 6}; static const char *PAYS[NM] = {"RICHIE'S TIP JAR", "VAL'S HALF OF HER HALF", "FROM MO, IN AN ENVELOPE, WITH SOUP ON IT"};
static const int PRICE[NM + 1] = {1100000, 1300000, 1550000, 1900000};   // the building, by how many jobs you've done. It only goes one way

// ---------------------------------------------------------------- where we're up to
static uint32_t passed = 0; static bool byStory = false; static int cur = -1, step = 0, again = -1, launching = -1;   // again: one you've done, picked off the phone to play over
static float stepT = 0, t_ = 0, titleT = 0, okT = 0, slide = 0; static int okStep = 0; enum { S_NONE, S_PASS, S_FAIL }; static int screen_ = S_NONE, shown = 0, failed = -1; static float scrT = 0; static char why[64] = "";
bool active() { return cur >= 0; }
static int count() { int n = 0; for (int i = 0; i < NM; i++) n += passed >> i & 1; return n; }
bool open(int what) { if (!byStory) return true; const int m = what == U_ROB ? STARTER : BLEND; return (passed >> m & 1) || cur == m; }
static bool offered(int i) { return again == i || (!(passed >> i & 1) && (i == LASTCALL || !byStory || (passed & 1))); }

// ---------------------------------------------------------------- places. They come from the city, not from a list of numbers
struct Spot { float x = 0, z = 0, h = 0; bool ok = false; }; static Spot at_[NM], home_, ride_, doorway; static bool placed = false;
static void places() {
    if (placed) return; placed = true;
    for (auto &s : town::sites()) {   // both of these face the camera, so across is x and out is +z
        if (s.kind == town::PINKPELICAN) { at_[LASTCALL] = {s.x, s.z + s.hd + 1.6f, PI, true}; doorway = {s.x, s.z + s.hd - 4.4f, 0, true}; ride_ = {s.x + s.hw - 5.6f, s.z + s.hd - 4.2f, 0, true}; }
        if (s.kind == town::LUCKYBOWL) at_[BLEND] = {s.x + s.hw - 3.2f, s.z + s.hd - 5.2f, PI, true};
    }
    { float x = 2950, z = 740; city::remap(x, z); float a, b; if (world::nearestCell(x, z, world::C_PIER, 400, a, b) || world::nearestCell(x, z, world::C_WALK, 300, a, b)) at_[STARTER] = {a, b, PI, true}; }
    if (!prop::houses.empty()) home_ = {prop::houses[0].x, prop::houses[0].z, 0, true};
}
static int kid() { return econ::who == NYX ? NEATO : NYX; }   // whichever of them you're not

// ---------------------------------------------------------------- things people say on the way: a strip along the bottom, one line after another
struct Line { int who; const char *text; }; static const Line *sub = 0; static int si = 0; static float st = 0;
static const char *nameOf(int w) { static const char *N[] = {"RICHIE", "VAL", "AUNTIE MO", "DOUG"}; return w < RICHIE ? crew::name(w) : N[w - RICHIE]; }
static RGB colorOf(int w) { static const RGB C[] = {rgb(96, 206, 180), rgb(214, 206, 214), rgb(196, 140, 226), rgb(255, 170, 70)}; return w < RICHIE ? crew::color(w) : C[w - RICHIE]; }
static void chat(const Line *l, float wait = 0.6f) { sub = l; si = 0; st = -wait; }
static float readTime(const char *s) { return 1.5f + strlen(s) * 0.042f; }
static void updateChat(float dt) { if (!sub) return; st += dt; if (st > readTime(sub[si].text) + 0.45f) { st = 0; if (sub[++si].who < 0) sub = 0; } }
static const Line C_OUT[] = {{RICHIE, "They've killed my pelican! No, it's fine. It's a lamp."}, {-1, 0}};
static const Line C_PAL[] = {{NYX, "Wait for me! I went back for the tip jar!"}, {NEATO, "Is there anything in it?"}, {NYX, "Mostly buttons."}, {-1, 0}};
static const Line C_RUN[] = {{NYX, "They've got a car! Why have THEY got a car?"}, {NEATO, "They had a parking space, Nyx. We had a bus."}, {-1, 0}};
static const Line C_SHOOK[] = {{NYX, "We lost them! We're geniuses!"}, {NEATO, "We're unemployed."}, {NYX, "We're unemployed GENIUSES."}, {-1, 0}};
static const Line C_DOUG0[] = {{DOUG, "Oh wow. Okay. Is this one of those? It is! It's one of those!"}, {DOUG, "I did the training. It was a poster."}, {-1, 0}};
static const Line C_DOUG1[] = {{DOUG, "Do you want a bag? It's ten cents. No. Sorry. You keep that."}, {-1, 0}};
static const Line C_DOUG2[] = {{DOUG, "Have a great night! Tell your friends!"}, {-1, 0}};
static const Line C_MO0[] = {{NYX, "So who buys four pounds of oregano?"}, {NEATO, "Somebody who's never made pizza."}, {-1, 0}};

// ---------------------------------------------------------------- the moving parts
static uint32_t ride = 0; static std::vector<uint32_t> heavies; static float awayT = 0, sx0 = 0, sz0 = 0; static bool gps = false; static int store = -1, saves0 = 0, d1 = -1, d2 = -1, base = 0, soldN = 0; static bool scenePlayed = false; static rob::Look L;
static const int BOX = 8;   // units of not-oregano
static Car *car() { return ride ? carById(ride) : 0; }
static bool inRide() { return P.car >= 0 && cars[P.car].id == ride; }
static int bouncers() { int n = 0; for (auto &p : peds::list) if (p.ev == 2 && p.state != PED_DEAD && !p.sleepy) n++; return n; }
static int onYou() { int n = 0; for (uint32_t id : heavies) if (Car *g = carById(id)) if (!g->wrecked && dist(g->x, g->z, P.x, P.z) < 105) n++; return n; }
static bool atDealer(int d) { return d >= 0 && P.car < 0 && dist(P.x, P.z, econ::dealers[d].x, econ::dealers[d].z) < 4.5f; }
static bool shut(float &, float &) { return false; }
static bool tHome(float &x, float &z) { x = home_.x; z = home_.z; return true; }
static bool tCar(float &x, float &z) { Car *c = car(); if (!c) return false; x = c->x; z = c->z; return true; }
static bool tDrive(float &x, float &z) { return inRide() ? tHome(x, z) : tCar(x, z); }
static bool tStore(float &x, float &z) { if (store < 0) return false; x = rob::layout(store).x; z = rob::layout(store).z; return true; }
static bool tD1(float &x, float &z) { if (d1 < 0) return false; x = econ::dealers[d1].x; z = econ::dealers[d1].z; return true; }
static bool tD2(float &x, float &z) { if (d2 < 0) return false; x = econ::dealers[d2].x; z = econ::dealers[d2].z; return true; }
static void spawnHeavies() { for (int i = 0; i < 2; i++) { Car g; if (!traffic::laneSpawn(55, 110, g)) continue; g.type = i ? CAR_BISON : CAR_CROUTON; g.color = 5; g.ai = AI_GANG; g.job = 10; g.health = 75; heavies.push_back(cars[addCar(g)].id); } awayT = 0; chat(C_RUN); }
static void letGo() { for (uint32_t id : heavies) if (Car *g = carById(id)) { g->job = 0; if (g->ai == AI_GANG) { g->ai = AI_TRAFFIC; traffic::initLane(*g); } } heavies.clear(); }
static void pal() { if (!crew::partner(kid())) crew::joinFromHome(kid(), doorway.x, doorway.z + 1.5f); chat(C_PAL); }
static void second() {   // who pays best, that isn't him, and isn't the far side of the bay
    sub = 0; d2 = -1; int best = 0; for (int pass = 0; pass < 2 && d2 < 0; pass++) for (int i = 0; i < (int)econ::dealers.size() && i < econ::NDEALERS; i++) { if (i == d1) continue; auto &q = econ::dealers[i]; const float d = dist(q.x, q.z, P.x, P.z); if (d < 120 || d > (pass ? 1600 : 620)) continue; const int v = econ::buyPrice(i, econ::G_WEED); if (v > best) { best = v; d2 = i; } }
    if (d2 < 0) return; econ::dealers[d2].found = true; char b[96]; snprintf(b, sizeof b, "my guy in %s pays way more. he puts it in actual pasta", world::districtName(econ::dealers[d2].district)); texts::send(kid(), b, 0.8f);
}

struct Step { const char *goal, *card; int key; bool (*ok)(); bool (*at)(float &, float &); int arrow; void (*enter)(); bool house; };   // house: this one happens indoors
static const Step S_LAST[] = {
    {"GET PAST RICHIE'S BOUNCERS", "MOVE WITH THIS. HOLD X TO RUN", BLS, [] { return dist(P.x, P.z, sx0, sz0) > 2.5f || bouncers() < 2; }, shut, -1, 0, false},
    {"GET PAST RICHIE'S BOUNCERS", "GET CLOSE AND TAP IT. THE THIRD HIT IN A ROW'S THE BIG ONE", hud::BG_R, [] { return bouncers() < 2; }, shut, -2, 0, false},
    {"ONE DOWN, ONE TO GO", "HE'S SWINGING? TAP IT TO ROLL CLEAR, THEN GO BACK IN", hud::BG_CIRC, [] { return bouncers() < 1; }, shut, -2, 0, false},
    {"TAKE RICHIE'S CAR", "THE YELLOW ONE. HE LEFT THE KEYS IN IT. STAND NEXT TO IT AND PRESS THIS", hud::BG_TRI, [] { return P.car >= 0 && !P.passenger; }, tCar, -3, pal, false},
    {"GO!", "HOLD IT TO GO. L IS THE BRAKE", hud::BG_R, [] { return P.car >= 0 && fabsf(carSpeed(cars[P.car])) > 11 && stepT > 2.5f; }, tDrive, -1, [] { if (P.car >= 0) ride = cars[P.car].id; spawnHeavies(); }, false},
    {"SHAKE THEM OFF", "TURN IN AND HOLD IT TO SWING THE BACK ROUND. THEY CAN'T CORNER LIKE YOU", hud::BG_CROSS, [] { return awayT > 1.6f && stepT > 5; }, tDrive, -1, 0, false},
    {"DRIVE HOME", "FOLLOW THE LINE. HOME'S THE WHITE HOUSE ON YOUR MAP, OVER LUCKY BOWL", BDOT, [] { return dist(P.x, P.z, home_.x, home_.z) < 17 && police::stars() == 0; }, tDrive, -1, [] { letGo(); chat(C_SHOOK); }, false},
    {"GO INSIDE", "THE BLUE DOOR, NEXT TO LUCKY BOWL", hud::BG_TRI, [] { return home::active() && scenePlayed; }, tHome, -1, 0, false},
    {"SAVE YOUR GAME", "OPENS THE SAVE SCREEN. INDOORS IS THE ONLY PLACE YOU CAN DO IT", hud::BG_SQ, [] { return prop::written != saves0 || !home::active(); }, shut, -1, [] { saves0 = prop::written; }, true}, {0, 0, 0, 0, 0, 0, 0, false}};
static const Step S_START[] = {
    {"GET TO THE 25/8", "ANY CAR WILL DO. FOLLOW THE LINE ON THE ROAD", BDOT, [] { float x, z; return tStore(x, z) && dist(P.x, P.z, x, z) < 24; }, tStore, -1, 0, false},
    {"HOLD UP THE 25/8", "HOLD IT AND PICK A GUN, THEN WALK IN", hud::BG_SQ, [] { return L.inside && L.armed; }, tStore, rob::PT_DOOR, 0, false},
    {"HOLD UP THE 25/8", "POINT IT AT DOUG. IT'S HOW YOU SAY HELLO", BRS, [] { return L.robbing; }, shut, rob::PT_CLERK, 0, false},
    {"HOLD UP THE 25/8", "KEEP IT ON HIM WHILE HE FILLS THE BAG. L SHOUTS, AND HE HURRIES UP", hud::BG_L, [] { return L.till >= 1; }, shut, rob::PT_CLERK, [] { chat(C_DOUG0, 0.2f); }, false},
    {"HOLD UP THE 25/8", "GRAB THE CASH OFF THE COUNTER", hud::BG_TRI, [] { return L.till == 2; }, shut, rob::PT_TILL, [] { chat(C_DOUG1, 0.2f); }, false},
    {"GET OUT", "OUT THE DOOR, BEFORE THE CLOCK UP TOP HITS ZERO", BLS, [] { return !L.inside; }, shut, rob::PT_DOOR, [] { chat(C_DOUG2, 0.2f); }, false},
    {"LOSE THE COPS", "TURN CORNERS, USE ALLEYS. ONCE THEY CAN'T SEE YOU, STAY OUT OF THE RED RING", BDOT, [] { return police::stars() == 0 && stepT > 2; }, shut, -1, 0, false},
    {"TAKE IT HOME", "THAT CASH IS DIRTY. ANY SAFEHOUSE OF YOURS TURNS IT INTO MONEY", hud::BG_TRI, [] { return home::active() && scenePlayed; }, tHome, -1, 0, false}, {0, 0, 0, 0, 0, 0, 0, false}};
static const Step S_BLEND[] = {
    {"TAKE THE OREGANO TO A DEALER", "GREEN ON THE MAP IS A DEALER. THIS ONE'S THE CLOSEST", BDOT, [] { return atDealer(d1) || soldN > 0; }, tD1, -1, 0, false},
    {"SELL HIM HALF", "SAY HELLO. THEN LEFT SELLS IT, ONE AT A TIME. SELL FOUR AND KEEP FOUR", hud::BG_TRI, [] { return soldN >= BOX / 2 && !ui::active(); }, tD1, -4, 0, false},
    {"SOMEBODY PAYS MORE", "EVERY DEALER PAYS A DIFFERENT PRICE. NYX KNOWS A BETTER ONE", BDOT, [] { return atDealer(d2) || d2 < 0 || soldN >= BOX; }, tD2, -1, second, false},
    {"SELL THE REST", "HOLD R AND PRESS LEFT TO SELL THE LOT", hud::BG_TRI, [] { return soldN >= BOX && !ui::active(); }, tD2, -4, 0, false}, {0, 0, 0, 0, 0, 0, 0, false}};
static const Step *const ST[NM] = {S_LAST, S_START, S_BLEND};
static int steps(int m) { int n = 0; while (ST[m][n].goal) n++; return n; }

// ---------------------------------------------------------------- starting, stopping
static void unroute() { if (gps) ui::waypoint = false; gps = false; }
static void route() { float x, z; if (cur >= 0 && ST[cur][step].at(x, z)) { if (dist(x, z, P.x, P.z) < 45) { unroute(); return; } if (!ui::waypoint || gps) { ui::waypoint = true; ui::wpX = x; ui::wpZ = z; gps = true; } } else unroute(); }
static void clean() {
    unroute(); sub = 0; letGo(); rob::doug = false;
    for (auto &p : peds::list) if (p.ev == 2) { p.ev = 0; if (p.state != PED_DEAD) { p.alert = false; p.stateT = -1000; } }   // the ones still standing go home
    if (Car *c = car()) c->job = 0; ride = 0; if (cur == LASTCALL) gangs::calm();
}
static void begin(int m) {
    places(); clean(); cur = m; step = 0; stepT = t_ = okT = slide = 0; titleT = 4.2f; scenePlayed = false; soldN = 0; awayT = 0; again = -1; police::reset(); P.health = jobs::maxHealth();
    const Spot &s = at_[m]; if (dist(P.x, P.z, s.x, s.z) > 9 || P.car >= 0) { if (P.car >= 0) leaveCar(); P.x = s.x; P.z = s.z; P.y = world::height(P.x, P.z); P.h = s.h; P.speed = 0; cut(); } sx0 = P.x; sz0 = P.z;
    if (m == LASTCALL) {
        weapons::inv.cur = weapons::W_FISTS; if (minutes > 360) day++; minutes = 170; for (int i = (int)cars.size() - 1; i >= 0; i--) if (i != P.car && dist(cars[i].x, cars[i].z, ride_.x, ride_.z) < 7) { cars[i].x += 400; cars[i].wrecked = true; }   // somebody's in his space
        Car c; c.type = CAR_VELA; c.color = 9; c.x = ride_.x; c.z = ride_.z; c.y = world::height(c.x, c.z); c.h = 0; c.ai = AI_NONE; c.job = 10; c.health = 100; c.armor = 1.5f; c.wired = true; ride = cars[addCar(c)].id;   // he had it done in case of fans
        for (int i = 0; i < 2; i++) { const float x = doorway.x + (i ? 3.4f : -3.4f), z = doorway.z + 1.2f; Ped &p = peds::spawnGang(x, z, 0, weapons::W_FISTS); p.ev = 2; p.big = 1.16f; p.hp = p.lastHp = i ? 60 : 30; p.h = atan2f(P.x - x, P.z - z); p.post = -5; }
        for (int i = 0; i < econ::CREW; i++) if (crew::partner(i)) crew::sendOut(i); chat(C_OUT, 4.6f);
    } else if (m == STARTER) {
        if (weapons::inv.ammo[weapons::W_PISTOL] < 24) weapons::inv.ammo[weapons::W_PISTOL] = 24; rob::doug = true; float bd = 1e18f; store = -1;
        for (int k = 0; k < rob::layoutCount(); k++) { const rob::Layout &q = rob::layout(k); if (q.type != rob::MART) continue; const float d = dist(q.x, q.z, s.x, s.z); if (d < bd) { bd = d; store = k; } } rob::fresh(store);
    } else if (m == BLEND) {
        base = econ::have(econ::G_WEED); int n = 0; for (; n < BOX && econ::addGoods(econ::G_WEED); n++) {} soldN = BOX - n; chat(C_MO0, 4.6f);
        float bd = 1e18f; d1 = d2 = -1; for (int i = 0; i < (int)econ::dealers.size() && i < econ::NDEALERS; i++) { const float d = dist(econ::dealers[i].x, econ::dealers[i].z, s.x, s.z); if (d > 45 && d < bd) { bd = d; d1 = i; } } if (d1 >= 0) econ::dealers[d1].found = true;
    }
    failed = -1; plat_log("mission %d begins", m); route();
}
static void go() { const int m = launching; launching = -1; begin(m); }
static void launch(int m, bool scene) { launching = m; if (scene) comic::play(SCENE[m], go); else go(); }
void opening() { launch(LASTCALL, true); }   // a new game
static void done() {
    const int m = cur; const bool first = !(passed >> m & 1); clean(); cur = -1; passed |= 1u << m; const int n = first ? PAY[m] : PAY[m] / 2; wallet::earn(n); shown = m; screen_ = S_PASS; scrT = 0; guide::offered |= m == STARTER ? 1u << 0 : m == BLEND ? 1u << 7 : 0u;   // that's HOLD UP A STORE and BUY LOW, SELL HIGH taught
    audio::pass(); plat_log("mission %d passed", m);
}
static void lose(const char *s) { failed = cur; if (cur == BLEND) while (econ::have(econ::G_WEED) > base && econ::takeGoods(econ::G_WEED)) {} clean(); cur = -1; snprintf(why, sizeof why, "%s", s); plat_log("mission %d failed: %s", failed, s); }   // the screen comes up once you're back on your feet

bool down(bool busted) { if (cur < 0) return false; lose(busted ? "YOU GOT BUSTED" : "YOU GOT WASTED"); return true; }   // main.cpp, as you come round
// ---------------------------------------------------------------- a frame of it
static void next() { okStep = step; step++; stepT = 0; okT = 0.7f; audio::ui(1); if (step >= steps(cur)) { okT = 0; done(); return; } if (ST[cur][step].enter) ST[cur][step].enter(); route(); }
static void chase(float dt) {
    for (size_t i = 0; i < heavies.size(); i++) { Car *g = carById(heavies[i]); if (g && !g->wrecked && g->health > 0 && dist(g->x, g->z, P.x, P.z) < 360) continue; if (g) { g->job = 0; g->ai = g->wrecked || g->health <= 0 ? AI_NONE : AI_TRAFFIC; if (g->ai == AI_TRAFFIC) traffic::initLane(*g); } heavies.erase(heavies.begin() + i--); }
    awayT = onYou() ? 0 : awayT + dt;
}
static bool run(float dt) {   // true: something just ended
    stepT += dt; t_ += dt; if (titleT > 0) titleT -= dt; if (okT > 0) okT -= dt; slide = std::min(1.f, slide + dt * 4); updateChat(dt); const Step &s = ST[cur][step];
    if (s.ok()) { next(); return cur < 0; } return false;
}
void homeTick(float dt) {   // indoors the city's asleep, but the job isn't
    if (cur < 0) return; const Step &s = ST[cur][step]; const bool last = cur == LASTCALL ? step == 7 : cur == STARTER ? step == 7 : false;
    if (last && !scenePlayed) { scenePlayed = true; comic::play(cur == LASTCALL ? 3 : 5); return; } if (last || s.house) run(dt);
}
bool update(float dt, const Input &in, bool busy) {
    if (screen_) return false; if (failed >= 0) { if (playing()) { screen_ = S_FAIL; scrT = 0; audio::ui(2); } return false; }
    if (cur < 0) {
        if (busy || !playing() || P.car >= 0 || P.downT > 0 || police::stars() > 0 || !(in.pressed & B_TRIANGLE)) return false; places();
        for (int i = 0; i < NM; i++) if (at_[i].ok && offered(i) && act::near(at_[i].x, at_[i].z, 3)) { audio::ui(1); launch(i, true); return true; } return false;
    }
    if (cur == STARTER) { rob::look(L); if (rob::clerkDead()) { lose("DOUG WAS BEING SO NICE ABOUT IT"); return false; } if (step >= 3 && step <= 4 && !L.robbing && !L.inside && stepT > 2) { lose("YOU LEFT WITHOUT THE MONEY"); return false; } }
    if (cur == LASTCALL) {
        if (step < 3 && P.health < 28) P.health = 28;   // nobody loses the first fight
        if (step < 4) { if (police::stars() > 0) police::reset(); if (peds::calling()) peds::hangUp(); gangs::calm();
            for (auto &p : peds::list) if (p.ev == 2 && !p.sleepy && p.state != PED_DEAD) { p.alert = step > 0 || t_ > 6; const bool dn = p.state == PED_DOWN; if (dn && !p.mugged) p.hp -= 30; p.mugged = dn; if (dn && p.hp <= 0 && p.air <= 0) peds::toSleep(p); } }
        if (step >= 3) { Car *c = car(); if (!c || c->wrecked || c->health <= 0) { lose("RICHIE'S CAR GOT WRECKED"); return false; } if (step >= 4 && step < 7 && dist(c->x, c->z, P.x, P.z) > 160) { lose("YOU LEFT RICHIE'S CAR BEHIND"); return false; } }
        if (step >= 3 && P.car >= 0 && !P.passenger && !inRide()) { if (Car *c = car()) c->job = 0; ride = cars[P.car].id; }   // or any car. We're not precious
        if (step == 4 || step == 5) chase(dt); if (step == 7 && dist(P.x, P.z, home_.x, home_.z) > 90) { step = 6; stepT = 0; route(); }
    }
    { static float re = 0; if ((re -= dt) <= 0) { re = 1; if (gps || !ui::waypoint) route(); } }   // things move
    run(dt); return false;
}
static const char *goal(char *b, int n) {
    const Step &s = ST[cur][step];
    if (cur == LASTCALL && step == 5) { const int k = onYou(); if (k) { snprintf(b, n, "SHAKE THEM OFF   %d ON YOU", k); return b; } }
    if (cur == LASTCALL && step >= 4 && step < 7 && !inRide()) return "GET BACK IN THE CAR";
    if (police::stars() > 0 && ((cur == LASTCALL && step == 6) || (cur == STARTER && step == 7))) return "LOSE THE COPS FIRST";
    if (cur == BLEND && soldN < BOX && econ::have(econ::G_WEED) <= base - 0 && econ::have(econ::G_WEED) + soldN < BOX) return "GO BACK FOR THE OREGANO";
    return s.goal;
}
bool lawless() { return cur == LASTCALL && step < 6; }   // it's three in the morning on Pier Row: nobody calls it in
void sold(int n) { if (cur == BLEND) soldN += n; }
int tradeRow() { return cur == BLEND ? 4 : -1; }   // the trade screen opens on it
const char *tradeTip() { if (cur != BLEND) return 0; const int left = (step <= 1 ? BOX / 2 : BOX) - soldN; static char b[64]; if (left <= 0) return step <= 1 ? "THAT'S HALF. O TO SAY GOODBYE" : "THAT'S ALL OF IT. O TO SAY GOODBYE"; snprintf(b, sizeof b, "PRESS LEFT TO SELL IT. %d MORE TO GO", left); return b; }

// ---------------------------------------------------------------- the maps, and what's standing in the street
bool letter(int i, float &x, float &z, const char *&ch, const char *&name, const char *&sub_) {
    if (i >= NM) return false; places(); x = z = -1; if (cur >= 0 || !offered(i) || !at_[i].ok) return true; x = at_[i].x; z = at_[i].z; ch = *CH[i].letter ? CH[i].letter : mi(MI_ALERT); name = i == LASTCALL ? CH[i].name : CH[i].boss; sub_ = i == LASTCALL ? "THE FIRST NIGHT" : CH[i].name; return true;
}
bool target(float &x, float &z, const char *&g) { static char b[64]; if (cur < 0 || !ST[cur][step].at(x, z)) return false; g = goal(b, sizeof b); return true; }
int markers(float *xz, RGB *col, int max) { const char *g; if (max < 1 || !target(xz[0], xz[1], g)) return 0; col[0] = mk(MK_STORY); return 1; }
void drawWorld(float t) {
    float x, z; const char *a, *b, *c; const float k = 0.88f + 0.12f * sinf(t * 4);
    for (int i = 0; letter(i, x, z, a, b, c); i++) if (x > 0 && act::visible(x, z)) { act::ring(x, z, 2.6f * k, HOT); act::column(x, z, 1.5f, 13, HOT, 120); }
    if (cur < 0 || !target(x, z, a) || !act::visible(x, z)) return; const bool walk = ST[cur][step].arrow != -3 && (cur == BLEND || (cur == LASTCALL && step == 7)); act::ring(x, z, (walk ? 2.4f : 5) * k, HOT); act::column(x, z, walk ? 1.4f : 2.2f, walk ? 12 : 22, HOT, 130);
}
static void badge(float x, float y, const char *ch, float s) {   // a boss's letter, on a slanted orange tile
    hud::slant2D(x - 19 * s, y - 17 * s, 40 * s, 36 * s, 6 * s, hud::INK, 255); hud::slant2D(x - 16 * s, y - 14 * s, 34 * s, 30 * s, 5 * s, HOT, 255); const int ic = miOf(ch);
    if (ic >= 0) { VtxVec v; miAdd(v, ic, x, y, 24 * s, rgb(255, 255, 255), 255); miDraw(v); } else hud::comicText(x - textWidth(ch, 4 * s) / 2, y - 14 * s, ch, 4 * s, rgb(255, 255, 255), 255, 0.12f, false);
}
static int wrap(const char *s, float size, float w, char out[][72], int max) { return chatWrap(s, size, w, out, max); }
static void goalBar() { char b[80]; const char *o = goal(b, sizeof b); const float w = std::max(240.f, textWidth(o, 2.2f) + 44), x = SCREEN_W / 2 - w / 2; hud::panel2D(x, 14, w, 38, 8, rgb(35, 29, 25), 225); hud::slant2D(x, 14, 8, 38, 8, HOT, 255); text2D(x + 24, 23, o, 2.2f, rgb(255, 255, 255), 255, 0.08f); }
static void speech() {   // whoever's talking, along the bottom
    if (sub && st > 0 && st < readTime(sub[si].text)) {
        char row[2][72]; const int n = wrap(sub[si].text, 2.5f, 600, row, 2); const char *nm = nameOf(sub[si].who); float w = 0; for (int i = 0; i < n; i++) w = std::max(w, chatWidth(row[i], 2.5f)); const float nw = textWidth(nm, 1.8f) + 14, y = SCREEN_H - 118 - (n - 1) * 23, x = 598 - w / 2;   // clear of the minimap
        rect2D(x - 14, y - 6, w + 28, 32 + (n - 1) * 23, rgb(21, 17, 15), 215); rect2D(x - 14, y - 24, nw, 18, colorOf(sub[si].who)); text2D(x - 7, y - 21, nm, 1.8f, hud::INK, 255, 0, false); for (int i = 0; i < n; i++) chat2D(x, y + i * 23, row[i], 2.5f, rgb(255, 255, 255));
    }
}
void card() {   // what to press, in the corner
    if (cur < 0 || (!playing() && !home::active())) return; speech(); const bool ok = okT > 0; const int k = ok ? okStep : step; const Step &s = ST[cur][k]; guide::card(CH[cur].name, HOT, s.key, s.card, k, steps(cur), ok ? 1 : 0, titleT > 3 ? 0 : slide * clampf((3 - titleT) * 3, 0, 1), 0, 0); if (ok || home::active()) return;
    if (s.arrow >= 0) { V3 p; for (int i = 0; i < 4 && rob::point(s.arrow, i, p); i++) guide::arrow(p, HOT, t_); }
    else if (s.arrow == -2) { for (auto &p : peds::list) if (p.ev == 2 && p.state != PED_DEAD && !p.sleepy && p.state != PED_DOWN) guide::arrow({p.x, p.y + 3.6f, p.z}, HOT, t_); }
    else if (s.arrow == -3) { if (Car *c = car()) if (P.car < 0) guide::arrow({c->x, c->y + 2.8f, c->z}, HOT, t_); }
    else if (s.arrow == -4) { const int d = step <= 1 ? d1 : d2; if (d >= 0) guide::arrow({econ::dealers[d].x, world::height(econ::dealers[d].x, econ::dealers[d].z) + 3.4f, econ::dealers[d].z}, HOT, t_); }
}
bool titled() { return cur >= 0 && titleT > 0; } const char *title() { return cur < 0 ? "" : CH[cur].name; }
void hud() {
    if (cur < 0) { float x, z; const char *a, *b, *c; if (playing()) for (int i = 0; letter(i, x, z, a, b, c); i++) if (x > 0 && dist(P.x, P.z, x, z) < 70) { float sx, sy; if (toScreen({x, world::height(x, z) + 5.2f, z}, sx, sy) && sx > -30 && sx < SCREEN_W + 30 && sy > -30 && sy < SCREEN_H + 30) badge(sx, sy + 3 * sinf(plat_time() * 3), a, 1); } return; }
    if (titleT <= 2.6f && !rob::active()) goalBar();
    if (titleT > 0) {   // LAST CALL, down in the corner the way they do it
        const float in = hud::easeBack((4.2f - titleT) / 0.4f), out = clampf(titleT / 0.4f, 0, 1), s = 6.4f, w = textWidth(CH[cur].name, s), x = SCREEN_W - 40 - w * in, y = SCREEN_H - 196; const uint8_t a = (uint8_t)(255 * out); hud::slant2D(x - 34, y - 14, w + 120, 72, 14, hud::INK, (uint8_t)(225 * out)); hud::slant2D(x - 34, y + 54, w + 120, 5, 1, HOT, a); hud::comicText(x, y, CH[cur].name, s, HOT, a, 0.2f); text2D(x + 4, y + 66, CH[cur].boss, 2.f, rgb(255, 255, 255), a, 0.1f);
    }
}
void homeHud() { if (cur < 0) return; begin2D(); goalBar(); card(); end2D(); }
const char *prompt() { if (cur >= 0 || !playing() || P.car >= 0 || police::stars() > 0 || jobs::active() || rob::active()) return 0; for (int i = 0; i < NM; i++) if (at_[i].ok && offered(i) && act::near(at_[i].x, at_[i].z, 3)) { static char b[48]; if (i == LASTCALL) return "TRIANGLE: PLAY THE FIRST NIGHT"; snprintf(b, sizeof b, "TRIANGLE: TALK TO %s", CH[i].boss); return b; } return 0; }

// ---------------------------------------------------------------- how it went
bool talking() { return screen_ != S_NONE; }
static const char *bucks(int v) { static char b[4][24]; static int k = 0; char *o = b[k = (k + 1) & 3]; if (v >= 1000000) snprintf(o, 24, "$%d,%03d,%03d", v / 1000000, v / 1000 % 1000, v % 1000); else if (v >= 1000) snprintf(o, 24, "$%d,%03d", v / 1000, v % 1000); else snprintf(o, 24, "$%d", v); return o; }
void updateTalk(const Input &in) {
    scrT += 1 / 30.f; if (scrT < 0.5f) return;
    if (screen_ == S_PASS) { if (in.pressed & (B_CROSS | B_CIRCLE | B_START | B_TRIANGLE)) { if (scrT < 2.6f) { scrT = 2.6f; return; } audio::ui(1); screen_ = S_NONE; if (count() == NM && !(shown < 0)) showPopup("THAT'S THE STORY SO FAR. THE CITY'S ALL YOURS"); } return; }
    if (in.pressed & (B_CROSS | B_TRIANGLE)) { audio::ui(1); screen_ = S_NONE; launching = failed; go(); } else if (in.pressed & (B_CIRCLE | B_START)) { audio::ui(2); screen_ = S_NONE; failed = -1; }
}
static void homeli(float x, float y, float w, float k) {   // the app. Somebody's looked at it again
    const int n = count(), to = PRICE[n], from = PRICE[std::max(0, n - 1)], v = from + (int)((to - from) * hud::easeOut(clampf(k, 0, 1)) / 1000) * 1000; hud::panel2D(x, y, w, 74, 6, rgb(255, 244, 222), 255); hud::slant2D(x + 2, y, w + 2, 22, 2, HOT, 255); { VtxVec q; miAdd(q, MI_HOUSE, x + 18, y + 11, 16, rgb(255, 255, 255), 255); miDraw(q); } text2D(x + 32, y + 4, "HOMELI", 1.9f, rgb(255, 255, 255), 255, 0.1f, false); { const char *s = "YOUR HOME IS OUR HOME"; text2D(x + w - 10 - textWidth(s, 1.2f), y + 7, s, 1.2f, rgb(255, 236, 214), 255, 0, false); }
    text2D(x + 14, y + 30, "THE LUCKY BOWL BUILDING", 1.35f, rgb(120, 100, 84), 255, 0, false); text2D(x + 14, y + 44, bucks(v), 3.6f, k < 1 && fmodf(scrT, 0.16f) < 0.08f ? HOT : rgb(150, 30, 34), 255, 0, false);
    if (k >= 1) { char b[40]; snprintf(b, sizeof b, "+%s", bucks(to - from)); const float bw = textWidth(b, 1.7f); hud::quad2D(x + w - bw - 38, y + 60, x + w - bw - 24, y + 60, x + w - bw - 31, y + 48, x + w - bw - 31, y + 48, rgb(206, 40, 40), 255); text2D(x + w - bw - 18, y + 46, b, 1.7f, rgb(206, 40, 40), 255, 0, false); text2D(x + w - 18 - textWidth("SOMEBODY LOOKED", 1.2f), y + 33, "SOMEBODY LOOKED", 1.2f, rgb(120, 100, 84), 255, 0, false); }
}
void drawTalk(float) {
    if (!screen_) return; const float in = hud::easeOut(clampf(scrT / 0.35f, 0, 1)); begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(18, 13, 14), (uint8_t)(190 * in));
    if (screen_ == S_FAIL) {
        const float y = 190; hud::quad2D(0, y - 34, SCREEN_W, y - 54, SCREEN_W, y + 118, 0, y + 138, hud::INK, (uint8_t)(235 * in)); const float s = 7.4f * (0.6f + 0.4f * hud::easeBack(scrT / 0.4f)), w = textWidth("MISSION FAILED", s); hud::comicText(SCREEN_W / 2 - w / 2, y, "MISSION FAILED", s, rgb(255, 90, 80), 255, 0.2f); text2D(SCREEN_W / 2 - textWidth(why, 2.6f) / 2, y + 72, why, 2.6f, rgb(255, 255, 255), 255, 0.1f);
        hud::drawPrompt(SCREEN_W / 2, y + 166, "X: TRY AGAIN   O: LEAVE IT", 2.6f, (uint8_t)(255 * in), 1); end2D(); return;
    }
    const Row &r = CH[shown]; const float X = 150, W = 660, off = (1 - in) * -60; { const float s = 6.6f * (0.7f + 0.3f * hud::easeBack(scrT / 0.4f)); hud::slant2D(X - 60, 54, W + 120, 74, 18, hud::INK, 255); hud::slant2D(X - 54, 58, W + 108, 66, 16, HOT, 255); hud::comicText(SCREEN_W / 2 - textWidth("MISSION PASSED", s) / 2, 70, "MISSION PASSED", s, rgb(255, 255, 255), 255, 0.18f); }
    { char b[96]; const int n = PAY[shown]; snprintf(b, sizeof b, "%s", PAYS[shown]); text2D(X, 146 + off, r.name, 3.0f, rgb(255, 214, 90), 255, 0.1f); text2D(X, 176 + off, b, 1.6f, rgb(214, 196, 166), 255, 0, false); snprintf(b, sizeof b, "+$%d", (int)(n * clampf((scrT - 0.4f) / 0.6f, 0, 1))); text2D(X + W - textWidth(b, 4.2f), 146 + off, b, 4.2f, rgb(120, 240, 130), 255, 0.1f); }
    rect2D(X, 204, W, 2, rgb(120, 96, 66)); if (scrT > 0.9f) text2D(X, 214, "NOW OPEN", 1.8f, HOT, 255, 0.1f, false);
    for (int i = 0; i < 2; i++) { const float k = hud::easeBack((scrT - 1.0f - i * 0.28f) / 0.35f); if (scrT < 1.0f + i * 0.28f) continue; const float y = 262 + i * 52, x = X + 26; const RGB c = mk(r.opens[i].key); circle2D(x, y, 23 * k, hud::INK, 255, 28); circle2D(x, y, 20 * k, c, 255, 28); VtxVec v; miAdd(v, r.opens[i].icon, x, y, 30 * k, miInk(c), 255); miDraw(v); text2D(x + 38, y - 16, r.opens[i].what, 2.6f, rgb(255, 255, 255), 255, 0.1f, false); text2D(x + 38, y + 6, r.opens[i].how, 1.5f, rgb(214, 196, 166), 255, 0, false); }
    if (scrT > 1.7f) homeli(X, 364, W, (scrT - 1.9f) / 0.7f);
    if (scrT > 2.6f) { hud::drawPrompt(SCREEN_W / 2, 466, "X: CARRY ON", 2.4f, 255, 1); if (shown == LASTCALL && !(passed & ~1u)) { const char *s = "V AND M ARE ON YOUR MAP. THEY'VE GOT WORK FOR YOU"; text2D(SCREEN_W / 2 - textWidth(s, 1.7f) / 2, 502, s, 1.7f, rgb(255, 214, 90), 255, 0, false); } }
    end2D();
}
// ---------------------------------------------------------------- the STORY page of the phone
static int sel = 0;
bool menu(const Input &in) {   // true: off you go, shut the phone
    const uint32_t p = in.pressed; if (p & B_UP) sel = (sel + 7) % 8; if (p & B_DOWN) sel = (sel + 1) % 8; static bool was = false; const bool t = in.touches > 0; bool goNow = (p & B_CROSS) != 0; if (t && !was) { if (in.tx < 400 && in.ty > 118 && in.ty < 118 + 8 * 42) { sel = (int)((in.ty - 118) / 42); audio::ui(0); } } was = t;
    if (p & B_SQUARE) { byStory = !byStory; audio::ui(1); } if (!goNow || sel >= NM) return false; places(); if (cur >= 0) return true; if (!offered(sel)) { if (!(passed >> sel & 1)) return false; again = sel; } if (!at_[sel].ok) return false; ui::waypoint = true; ui::wpX = at_[sel].x; ui::wpZ = at_[sel].z; audio::waypoint(0); return true;
}
void drawPage() {
    const RGB W = rgb(240, 226, 200), D = rgb(160, 146, 124), G = rgb(130, 226, 130); hud::frame2D(34, 84, 372, 396, 255); text2D(88, 97, "CHAPTER 1: RENT", 2.0f, HOT, 255, 0, false); { char a[24]; snprintf(a, sizeof a, "%d of 8", count()); chat2D(372 - chatWidth(a, 1.9f), 98, a, 1.9f, W); }
    for (int i = 0; i < 8; i++) {
        const float y = 124 + i * 42; const bool s = i == sel, dn = passed >> i & 1, on = i < NM && offered(i); if (s) { hud::slant2D(46, y - 2, 346, 40, 6, hud::INK, 255); hud::slant2D(48, y, 342, 36, 6, HOT, 255); } const RGB c = dn ? G : on || i == cur ? HOT : rgb(96, 82, 72); circle2D(70, y + 18, 14, hud::INK, 255, 22); circle2D(70, y + 18, 12, s && !dn ? rgb(255, 255, 255) : c, 255, 22); const RGB ink = s && !dn ? HOT : dn ? hud::INK : rgb(255, 255, 255);
        if (*CH[i].letter) text2D(70 - textWidth(CH[i].letter, 2.1f) / 2 + 1, y + 11, CH[i].letter, 2.1f, ink, 255, 0, false); else { VtxVec v; miAdd(v, MI_ALERT, 70, y + 18, 17, ink, 255); miDraw(v); } text2D(94, y + 6, CH[i].name, 2.2f, s ? rgb(255, 255, 255) : i < NM ? W : D, 255, 0, false); text2D(94, y + 23, CH[i].boss, 1.25f, s ? rgb(255, 226, 200) : D, 255, 0, false); const char *q = i == cur ? "NOW" : dn ? "DONE" : on ? "READY" : i < NM ? "LATER" : "SOON"; text2D(376 - textWidth(q, 1.6f), y + 12, q, 1.6f, s ? rgb(255, 255, 255) : dn ? G : on ? HOT : D, 255, 0, false);
    }
    const Row &r = CH[sel]; hud::panel2D(428, 84, 500, 294, 8, rgb(43, 35, 31), 255); if (r.pic) { rect2D(700, 124, 228, 254, rgb(66, 44, 58)); comic::portrait(r.pic, 700, 124, 228, 254, 2); } hud::slant2D(432, 84, 500, 40, 4, HOT, 255); text2D(450, 93, r.name, 3.2f, hud::INK, 255, 0.1f, false); { const float w = textWidth(r.boss, 1.8f); text2D(914 - w, 100, r.boss, 1.8f, hud::INK, 255, 0, false); }
    { char row[5][72]; const int n = chatWrap(r.line, 2.3f, 236, row, 5); for (int i = 0; i < n; i++) chat2D(450, 138 + i * 23, row[i], 2.3f, rgb(255, 255, 255)); } text2D(450, 240, "OPENS", 1.5f, HOT, 255, 0, false); for (int i = 0; i < 2; i++) { const float y = 272 + i * 35; const RGB c = mk(r.opens[i].key); circle2D(466, y, 15, hud::INK, 255, 22); circle2D(466, y, 13, c, 255, 22); VtxVec v; miAdd(v, r.opens[i].icon, 466, y, 20, miInk(c), 255); miDraw(v); text2D(490, y - 7, r.opens[i].what, 1.8f, W, 255, 0, false); }
    if (sel < NM) hud::drawPrompt(450, 343, cur >= 0 ? "" : offered(sel) ? "X: TAKE ME THERE" : passed >> sel & 1 ? "X: PLAY IT AGAIN" : "", 2.0f, 255, 0, rgb(255, 255, 255)); else { const char *s = "NOT MADE YET"; hud::slant2D(450, 340, 150, 28, 6, hud::INK, 255); text2D(525 - textWidth(s, 1.7f) / 2, 347, s, 1.7f, D, 255, 0, false); }
    // the city: all of it now, or a bit at a time
    hud::panel2D(428, 392, 500, 88, 8, rgb(43, 35, 31), 255); text2D(446, 402, "THE CITY", 1.7f, HOT, 255, 0, false); for (int k = 0; k < 2; k++) { const bool on = (k == 1) == byStory; const float x = 446 + k * 170; hud::slant2D(x, 420, 164, 28, 6, hud::INK, 255); hud::slant2D(x + 2, 422, 160, 24, 6, on ? HOT : rgb(78, 66, 58), 255); const char *s = k ? "STORY OPENS IT" : "ALL OPEN"; text2D(x + 82 - textWidth(s, 1.7f) / 2, 428, s, 1.7f, on ? rgb(255, 255, 255) : D, 255, 0, false); } hud::drawPrompt(802, 428, "SQUARE: SWITCH", 1.7f, 255, 0, W, false); text2D(446, 456, byStory ? "HOLD-UPS AND DEALING START ONCE SOMEBODY'S SHOWN YOU HOW" : "NOTHING'S LOCKED. THE MISSIONS ARE THERE WHEN YOU WANT THEM", 1.35f, D, 255, 0, false);
}
const char *status() { static char b[44]; for (int i = 0; i < NM; i++) if (!(passed >> i & 1)) { snprintf(b, sizeof b, "NEXT JOB: %s", CH[i].name); return b; } return "STORY: THAT'S ALL SO FAR"; }

// ---------------------------------------------------------------- save, and the test harness
static const uint32_t V2 = 0x32595453;   // the old prototype's saves don't have it, and start the story from the top
void save(ByteW &w) { w.put(V2); w.put(passed); w.put((uint8_t)byStory); w.put(base); }
void load(ByteR &r) { if (cur >= 0) { clean(); cur = -1; } screen_ = S_NONE; failed = again = launching = -1; passed = 0; byStory = false; if (r.get<uint32_t>() != V2 || !r.ok) return; const uint32_t p = r.get<uint32_t>(); const uint8_t b = r.get<uint8_t>(); const int c = r.get<int>(); if (r.ok) { passed = p; byStory = b; base = c; } }
void autoStart(bool) {}
bool debug(const char *s) {
    int a; if (sscanf(s, "mission %d", &a) == 1 && a >= 0 && a < NM) { launch(a, false); return true; } if (sscanf(s, "missionscene %d", &a) == 1 && a >= 0 && a < NM) { launch(a, true); return true; }
    if (sscanf(s, "storydone %x", &a) == 1) { passed = (uint32_t)a; return true; } if (sscanf(s, "storymode %d", &a) == 1) { byStory = a; return true; } if (sscanf(s, "storypage %d", &a) == 1) { sel = a & 7; ui::openPDA(); ui::setTab(9); return true; }
    if (!strcmp(s, "storygo")) { float x, z; const char *g; if (target(x, z, g)) { if (P.car >= 0) { Car &c = cars[P.car]; c.x = x; c.z = z; c.y = world::height(x, z); c.vx = c.vz = 0; } debugTeleport(x, z); } return true; }
    if (sscanf(s, "storymeet %d", &a) == 1) { places(); debugTeleport(at_[a % NM].x, at_[a % NM].z); return true; }
    if (!strcmp(s, "storykill")) { for (auto &p : peds::list) if (p.ev == 2) { p.state = PED_DEAD; p.stateT = 20; } for (uint32_t id : heavies) if (Car *g = carById(id)) g->health = 0; return true; }
    if (!strcmp(s, "storyone")) { for (auto &p : peds::list) if (p.ev == 2 && p.state != PED_DEAD) { p.state = PED_DEAD; p.stateT = 20; break; } return true; }
    if (!strcmp(s, "storydie")) { P.health = 0; return true; } if (!strcmp(s, "storybust")) { P.bustT = 9; return true; }
    if (!strcmp(s, "storycar")) { for (size_t i = 0; i < cars.size(); i++) if (cars[i].id == ride) { debugEnterCar((int)i); break; } return true; }
    if (!strcmp(s, "storysell")) { const int d = step <= 1 ? d1 : d2; const int n = step <= 1 ? BOX / 2 : BOX - soldN; for (int i = 0; i < n; i++) if (econ::takeGoods(econ::G_WEED)) econ::soldHome(d, 1); return true; }
    if (!strcmp(s, "storystat")) { float x = 0, z = 0; const char *g = ""; const bool t = target(x, z, g); printf("STORY cur %d step %d passed %x open %d%d scr %d fail %d [%s] tgt %d %.0f,%.0f d %.0f bouncers %d heavies %d on %d sold %d d1 %d d2 %d store %d stars %d money %d bank %d pal %d who %d pos %.1f %.1f\n", cur, step, passed, open(U_ROB), open(U_DEAL), screen_, failed, t ? g : cur >= 0 ? ST[cur][step].goal : "", t, x, z, t ? dist(x, z, P.x, P.z) : 0, bouncers(), (int)heavies.size(), onYou(), soldN, d1, d2, store, police::stars(), money, wallet::bank, crew::partner(kid()), econ::who, P.x, P.z); fflush(stdout); return true; }
    return false;
}
}
