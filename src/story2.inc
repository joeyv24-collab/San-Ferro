// Chapter two: PAID. Eight jobs, one table each, and whatever moving parts that one job needs. Included by story.cpp.
// A job is: start (set it up), tick (a frame of it; true if that ended it), goal (when the plain line won't do), and then what's stood about, what's
// drawn in the street, what's on the screen, and putting everything back.
struct Job { void (*start)(); bool (*tick)(float, const Input &); const char *(*goal)(char *, int); void (*people)(); void (*world)(float); void (*hud)(); void (*over)(); };
#include "lines2.inc"
// ---------------------------------------------------------------- things more than one of them needs
static Ped &foe(float x, float z, int gang, int w, float hp, uint32_t look = 0, float big = 1) { Ped &p = peds::spawnGang(x, z, gang, w); p.ev = 2; p.hp = p.lastHp = hp; if (look) p.look = (int)look; p.big = big; p.post = -5; p.alert = true; return p; }
static Spot kerb(float x, float z, float r0, float r1) {   // a bit of pavement with a road beside it, that far away
    for (int k = 0; k < 90; k++) { const float a = rnd() * 2 * PI, r = r0 + rnd() * (r1 - r0); float ox, oz, rx, rz; if (!world::nearestCell(x + cosf(a) * r, z + sinf(a) * r, world::C_WALK, 30, ox, oz) || !world::nearestCell(ox, oz, world::C_ROAD, 9, rx, rz)) continue; if (dist(ox, oz, x, z) < r0 * 0.8f || world::height(ox + 3, oz) - world::height(ox - 3, oz) > 1.2f) continue; return {ox, oz, atan2f(rx - ox, rz - oz), true}; }
    float ox = x, oz = z; world::nearestCell(x, z, world::C_WALK, 200, ox, oz); return {ox, oz, 0, true};
}
static Spot lane(float x, float z) {   // the road by there, and which way it runs
    float rx, rz; if (!world::nearestCell(x, z, world::C_ROAD, 80, rx, rz)) return {x, z, 0, true}; const bool ew = world::drivable(world::cellAt(rx + 24, rz)) && world::drivable(world::cellAt(rx - 24, rz)); return {rx, rz, ew ? PI / 2 : 0.f, true};
}
static uint32_t park(int type, int color, float x, float z, float h, float armor = 2.4f) {   // a car of ours, and nobody else's in the way
    makeRoom(x, z, 7.5f);
    Car c; c.type = type; c.color = color; c.x = x; c.z = z; c.h = h; c.y = isBoat(type) ? -0.25f : world::height(x, z); c.ai = AI_NONE; c.job = 10; c.health = 100; c.armor = armor; c.wired = true; return cars[addCar(c)].id;
}
static bool auto_ = false; static float gunT[8] = {0}; static bool armed_ = false;
static void after(int n, int t0, int t1, int color, bool guns, float hp = 75) { armed_ = guns; for (int i = 0; i < n; i++) { Car g; if (!traffic::laneSpawn(60, 125, g)) continue; g.type = i & 1 ? t1 : t0; g.color = color; g.ai = AI_GANG; g.job = 10; g.health = hp; heavies.push_back(cars[addCar(g)].id); gunT[heavies.size() & 7] = 2 + rnd() * 2; } awayT = 0; }
static void gunners(float dt, float every = 1.1f) {   // somebody's leaning out of the window
    if (!armed_) return; for (size_t i = 0; i < heavies.size(); i++) { Car *g = carById(heavies[i]); if (!g || g->wrecked || g->health <= 0) continue; const float d = dist(g->x, g->z, P.x, P.z); float &t = gunT[i & 7]; t -= dt; if (t > 0 || d > 30 || d < 3 || !weapons::clearShot(g->x, g->z, P.x, P.z, g->y + 1.9f)) continue; t = every * (0.7f + rnd() * 0.8f); weapons::fire(weapons::W_PISTOL, g->x, g->z, g->y + 1.9f, atan2f(P.x - g->x, P.z - g->z), weapons::BY_COP, g->id, 0.15f); }
}
static bool lostRide(const char *wrecked, const char *left, float far_ = 260) { Car *c = car(); if (!c || c->wrecked || c->health <= 0) { lose(wrecked); return true; } if (!inRide() && dist(c->x, c->z, P.x, P.z) > far_) { lose(left); return true; } return false; }
static bool onFoot(const Spot &s, float r) { return P.car < 0 && s.ok && dist(P.x, P.z, s.x, s.z) < r; }
static bool pulledUp(const Spot &s, float r) { return s.ok && dist(P.x, P.z, s.x, s.z) < r && (P.car < 0 || stopped()); }
static void actor(float x, float z, uint32_t who, int clip, float h = -99, int kind = cast::CIV) { if (act::visible(x, z, 90)) { const float d = dist(P.x, P.z, x, z); if (P.car < 0 && d < 1.1f && d > 0.01f) { P.x += (P.x - x) / d * (1.1f - d) * 0.5f; P.z += (P.z - z) / d * (1.1f - d) * 0.5f; } peds::drawFixture(x, z, h < -9 ? atan2f(P.x - x, P.z - z) : h, who, 0, false, kind, clip); } }
static bool talks(int who) { return sub && st > 0 && sub[si].who == who; }   // it's their line
static int yap(int who, int idle = cast::C_LISTEN) { return talks(who) ? cast::C_TALKA : idle; }
static void bar(const char *s, float k, RGB c, float y = 58, float w = 260) { const float x = SCREEN_W / 2 - w / 2, t = textWidth(s, 1.6f); hud::panel2D(x, y, w, 24, 6, rgb(35, 29, 25), 220); text2D(x + 12, y + 6, s, 1.6f, rgb(255, 255, 255), 255, 0, false); const float bx = x + t + 24, bw = w - t - 38; rect2D(bx, y + 8, bw, 8, rgb(80, 66, 58)); rect2D(bx, y + 8, bw * clampf(k, 0, 1), 8, c); }
static void speaker(MeshBuilder &m, float x, float z, float h, float k, bool dead, float s = 1) {   // one of the Mark Threes. k: how hard it's working
    const float y = world::height(x, z), sx = sinf(h), cx = cosf(h); const V3 o = {x, y, z}; auto at3 = [&](float a, float b, float c) { return V3{o.x + (cx * a + sx * c) * s, o.y + b * s, o.z + (-sx * a + cx * c) * s}; }; if (dead) { m.obox(at3(0, 0.6f, 0), 1.2f * s, 0.6f * s, 1.5f * s, h + 0.3f, rgb(38, 32, 42)); m.obox(at3(0.3f, 1.3f, 0.2f), 0.5f * s, 0.1f * s, 0.7f * s, h + 0.9f, rgb(70, 60, 74)); return; }
    m.obox(at3(0, 1.75f, 0), 1.15f * s, 1.75f * s, 0.85f * s, h, rgb(44, 38, 52)); m.obox(at3(0, 3.54f, 0), 1.2f * s, 0.06f * s, 0.9f * s, h, rgb(96, 84, 104));
    for (int i = 0; i < 2; i++) { const float r = (0.78f + 0.10f * k) * s; const V3 c = at3(0, 0.95f + i * 1.55f, 0.87f + 0.05f * k); for (int j = 0; j < 12; j++) { const float a = j * PI / 6, b = a + PI / 6; auto R = [&](float t, float q) { return V3{c.x + cx * cosf(t) * q, c.y + sinf(t) * q, c.z - sx * cosf(t) * q}; }; m.tri(c, R(a, r), R(b, r), rgb(24, 20, 28)); const V3 f = {c.x + sx * 0.02f, c.y, c.z + cx * 0.02f}; auto Q = [&](float t, float q) { return V3{f.x + cx * cosf(t) * q, f.y + sinf(t) * q, f.z - sx * cosf(t) * q}; }; m.tri(f, Q(a, r * 0.45f), Q(b, r * 0.45f), mix(rgb(238, 106, 28), rgb(255, 226, 120), k)); } }
}
static float thump(float t) { const float b = fmodf(t * 2.1f, 1.f); return b < 0.22f ? 1 - b / 0.22f : 0; }   // on the beat, more or less

// ---------------------------------------------------------------- 9, FAMILY BUSINESS: a truck, a driver nobody told, and two cars of people nobody told either
static Spot lockup_; static bool dougIn = false; static float callT = 0;
static void famStart() { dougIn = false; callT = 0; ride = heists::orderTruck(); if (Car *c = car()) { c->job = 10; c->armor = 2.2f; } lockup_.ok = false; chat(C_GUN0, 4.6f); if (weapons::inv.ammo[weapons::W_PISTOL] < 48) weapons::inv.ammo[weapons::W_PISTOL] = 48; if (!weapons::isGun(weapons::inv.cur)) weapons::inv.cur = weapons::W_PISTOL; }
static bool tLock(float &x, float &z) { return inRide() ? at(lockup_, x, z) : tCar(x, z); }
static bool famTick(float dt, const Input &) {
    if (!ride) { if ((callT -= dt) <= 0) { callT = 1; ride = heists::orderTruck(); if (Car *c = car()) { c->job = 10; c->armor = 2.2f; } } return false; }
    Car *c = car(); if (step < 2) { if (!c || c->wrecked || c->health <= 0) { lose("THAT WAS ALL OF SONNY'S FIREWORKS"); return true; } if (inRide() && !dougIn) dougIn = true; return false; }
    if (step < 5 && lostRide("THAT WAS ALL OF SONNY'S FIREWORKS", "YOU LEFT DOUG IN IT")) return true; if (step == 2) { chase(dt); gunners(dt); } return false;
}
static void famPeople() { setGuest(dougIn && step < 5 && inRide() ? 1 : 0, rgb(142, 80, 40), rgb(54, 160, 154)); if (step >= 5 && lockup_.ok) { const float x = lockup_.x - 3.6f, z = lockup_.z + 5.2f; actor(x, z, cast::SONNY, yap(SONNY)); actor(x + 2.2f, z + 0.8f, cast::DOUG, yap(DOUG)); } }
static const char *famGoal(char *b, int n) { if (step == 2 && inRide()) { const int k = onYou(); if (k) { snprintf(b, n, "LOSE THE GUARDS   %d ON YOU", k); return b; } } return step >= 2 && step < 5 && !inRide() ? "GET BACK IN THE TRUCK" : 0; }
static const Step S_FAM[] = {
    {"FIND SONNY'S TRUCK", "THE WHITE ONE WITH A BLUE STAR ON THE ROOF. IT'S ON ITS ROUNDS, SO BRING A CAR", BDOT, [] { Car *c = car(); return c && dist(c->x, c->z, P.x, P.z) < 30; }, tCar, -3, 0, false},
    {"TAKE THE TRUCK", "STOP ACROSS THE FRONT OF IT, OR CATCH IT AT A RED LIGHT. THEN GET OUT AND PRESS THIS AT THE DOOR", hud::BG_TRI, inRide, tCar, -3, 0, false},
    {"LOSE THE GUARDS", "POINT THE RIGHT STICK AT THEM AND L SHOOTS. OR JUST CORNER HARD: NOBODY TOLD THEM THE TRUCK COULD DO THAT", BRS, [] { return awayT > 1.6f && stepT > 6; }, shut, -1, [] { chat(C_GUN1, 0.2f); after(2, CAR_BISON, CAR_CROUTON, 2, true, 70); if (Car *c = car()) { float x, z; if (heists::lockup(c->x, c->z, x, z)) lockup_ = {x, z, 0, true}; } }, false},
    {"TAKE IT TO A LOCKUP", "PURPLE ON THE MAP. IT'S WHERE YOU OPEN THINGS THAT DON'T WANT TO BE OPENED", BDOT, [] { Car *c = car(); return c && police::stars() == 0 && dist(c->x, c->z, lockup_.x, lockup_.z) < 7.5f && fabsf(carSpeed(*c)) < 3; }, tLock, -1, [] { letGo(); chat(C_GUN3, 0.4f); }, false},
    {"CRACK IT OPEN", "PRESS IT, THEN HOLD R AND KEEP THE RIGHT STICK ON THE SPARK, ALL THE WAY ROUND", hud::BG_TRI, [] { return heists::truckState(ride) != 1; }, tLock, -1, [] { chat(C_GUN4, 0.3f); }, false},
    {"", "", BDOT, said, shut, -1, [] { dougIn = false; chat(C_GUN5, 0.8f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};

// ---------------------------------------------------------------- 10, NOISE COMPLAINT: three speakers, three songs, and it's the same song
static Spot decks; static float spk[3]; static float crowd_ = 0; static int wave_ = 0; static bool playing_ = false;
static float spkX(int i) { return decks.x + (i - 1) * 8.5f; } static float spkZ(int i) { return decks.z - (i == 1 ? 2.2f : 0.6f); }
static int spkUp() { return (spk[0] > 0) + (spk[1] > 0) + (spk[2] > 0); }
static int aim_(int k) { for (int q = 0; q < 3; q++) { const int i = (k + q) % 3; if (spk[i] > 0) return i; } return -1; }
static void booers(int n, int guns) {   // from both ends of the block
    for (int k = 0; k < n; k++) { float x, z; const float a = (k & 1 ? 0.f : PI) + (rnd() - 0.5f) * 1.2f, r = 34 + rnd() * 12; if (!world::nearestCell(decks.x + cosf(a) * r, decks.z + 6 + sinf(a) * r * 0.5f, world::C_WALK, 30, x, z)) { x = decks.x + cosf(a) * r; z = decks.z + 8; } Ped &p = foe(x + (rnd() - 0.5f) * 4, z + (rnd() - 0.5f) * 3, 2, k < guns ? weapons::W_PISTOL : weapons::W_BAT, k < guns ? 50 : 60); if (k >= guns) { p.alert = false; p.goSp = 4.4f; p.hurlT = (float)k; } }
}
static void musStart() { spk[0] = spk[1] = spk[2] = 100; wave_ = 0; playing_ = true; if (weapons::inv.ammo[weapons::W_PISTOL] < 60) weapons::inv.ammo[weapons::W_PISTOL] = 60; }
static bool musTick(float dt, const Input &) {
    const bool near_ = dist(P.x, P.z, decks.x, decks.z) < 70; audio::club(playing_ && near_ && step < 4 ? 1 : 0); if (step < 1 || step > 3) return false; if (dist(P.x, P.z, decks.x, decks.z) > 130) { lose("YOU WALKED OUT OF HIS SET. NOBODY'S DONE THAT TWICE"); return true; }
    for (auto &p : peds::list) {
        if (p.ev != 2 || p.goSp <= 0 || p.state == PED_DEAD || p.state == PED_DOWN || p.sleepy) continue; const int i = aim_((int)p.hurlT); if (i < 0) continue; p.postX = spkX(i); p.postZ = spkZ(i) + 1.2f; const float d = dist(p.x, p.z, p.postX, p.postZ);
        if (!p.alert && dist(p.x, p.z, P.x, P.z) < 4.5f && P.car < 0) p.alert = true; else if (p.alert && dist(p.x, p.z, P.x, P.z) > 13) p.alert = false;
        if (!p.alert && d < 2.6f && p.hitT <= 0) { spk[i] = std::max(0.f, spk[i] - 7.5f * dt); if ((p.shootT -= dt) <= 0) { p.shootT = 0.85f; p.punchT = 0; audio::blade(3, p.x, p.z, 0.7f); fx::sparks({spkX(i), world::height(spkX(i), spkZ(i)) + 1.8f, spkZ(i) + 0.9f}); if (spk[i] <= 0) { fx::explosion({spkX(i), world::height(spkX(i), spkZ(i)) + 1, spkZ(i)}); showPopup(spkUp() ? "THAT'S ONE SPEAKER GONE" : "THAT WAS THE LAST ONE"); } } }
    }
    if (!spkUp()) { playing_ = false; lose("THEY UNPLUGGED HIM IN THE MIDDLE OF A BAR"); return true; } return false;
}
static void musWorld(float t) {
    if (!decks.ok || !act::visible(decks.x, decks.z, 90)) return; MeshBuilder &m = act::mesh(); const bool live = playing_ && cur >= 0; const float k = live ? thump(t) : 0; for (int i = 0; i < 3; i++) speaker(m, spkX(i), spkZ(i), 0, live && spk[i] > 0 ? k : 0, cur >= 0 && spk[i] <= 0 && (cur == NOISE));
    const float y = world::height(decks.x, decks.z), x = decks.x, z = decks.z; m.obox({x, y + 0.55f, z + 0.9f}, 2.1f, 0.55f, 0.55f, 0, rgb(40, 34, 48)); m.obox({x, y + 1.13f, z + 0.9f}, 2.2f, 0.04f, 0.65f, 0, rgb(120, 110, 130)); for (int e = -1; e <= 1; e += 2) { m.cylinder({x + e * 1.2f, y + 1.17f, z + 0.9f}, 0.52f, 0.52f, 0.07f, 14, rgb(24, 20, 28)); m.cylinder({x + e * 1.2f, y + 1.24f, z + 0.9f}, 0.16f, 0.16f, 0.02f, 8, rgb(255, 130, 40)); m.obox({x + e * 1.2f + cosf(t * 4) * 0.34f, y + 1.26f, z + 0.9f + sinf(t * 4) * 0.34f}, 0.05f, 0.01f, 0.05f, 0, rgb(250, 240, 220)); } m.obox({x, y + 1.24f, z + 0.9f}, 0.4f, 0.07f, 0.4f, 0, rgb(70, 62, 80));
    if (live) for (int i = 0; i < 3; i++) if (spk[i] > 0 || cur != NOISE) act::ring(spkX(i), spkZ(i) + 1.4f, 1.5f + (1 - k) * 3.4f, i == 1 ? rgb(255, 120, 50) : rgb(180, 110, 255), (uint8_t)(40 + 150 * k));
}
static void musPeople() {
    if (!act::visible(decks.x, decks.z, 90)) return; const bool live = playing_ && step < 4; actor(decks.x, decks.z - 0.1f, cast::DEACON, live && !talks(DEACON) ? cast::C_DANCE : yap(DEACON), step >= 4 ? -99 : 0); const bool scared = bouncers() > 0;   // the front row. They wouldn't dare leave
    for (int i = 0; i < 9; i++) { const float a = -1.15f + i * 0.29f, r = 5.2f + (i % 2) * 1.5f, x = decks.x + sinf(a) * r * 1.3f, z = decks.z + 1.2f + cosf(a) * r * 0.62f; peds::drawFixture(x, z, PI + (rnd() * 0), 0xDA2CE0u + i * 131, 0, false, cast::CIV, scared ? (i % 3 ? cast::C_COWER : cast::C_DUCK) : live ? cast::C_DANCE : cast::C_LISTEN); }
}
static void musHud() { if (step < 1 || step > 3) return; const float x = SCREEN_W / 2 - 150; hud::panel2D(x, 58, 300, 26, 6, rgb(35, 29, 25), 220); for (int i = 0; i < 3; i++) { const float q = x + 12 + i * 96, k = spk[i] / 100; rect2D(q, 64, 10, 14, k > 0 ? rgb(70, 62, 80) : rgb(60, 30, 30)); circle2D(q + 5, 68, 2, rgb(255, 140, 50), 255, 8); circle2D(q + 5, 74, 2.6f, rgb(255, 140, 50), 255, 8); rect2D(q + 15, 67, 68, 8, rgb(80, 66, 58)); rect2D(q + 15, 67, 68 * k, 8, k > 0.5f ? rgb(130, 226, 130) : k > 0.25f ? rgb(255, 206, 72) : rgb(255, 80, 60)); } }
static const char *musGoal(char *b, int n) { const int k = bouncers(); if (step >= 1 && step <= 3 && k) { snprintf(b, n, "GUARD THE SPEAKERS   %d TO GO", k); return b; } return 0; }
static void musOver() { playing_ = false; audio::club(0); }
static bool tDecks(float &x, float &z) { return at(decks, x, z); }
static const Step S_MUS[] = {
    {"STAND BY THE SPEAKERS", "THREE OF THEM. IF THEY ALL GO, SO DOES THE SONG", BDOT, [] { return stepT > 5 && !sub; }, tDecks, -1, 0, false},
    {"GUARD THE SPEAKERS", "THE ONES WITH BATS WANT THE SPEAKERS. GET CLOSE AND THEY'LL WANT YOU INSTEAD", hud::BG_R, [] { return stepT > 2 && bouncers() < 1; }, shut, -2, [] { chat(C_MUS0, 0.1f); booers(5, 1); }, false},
    {"GUARD THE SPEAKERS", "THE ONES WITH BATS WANT THE SPEAKERS. GET CLOSE AND THEY'LL WANT YOU INSTEAD", hud::BG_R, [] { return stepT > 2 && bouncers() < 1; }, shut, -2, [] { chat(C_MUS1, 0.4f); booers(7, 2); }, false},
    {"LAST SONG", "SO HE SAYS", hud::BG_R, [] { return stepT > 2 && bouncers() < 1; }, shut, -2, [] { chat(C_MUS2, 0.4f); booers(9, 3); }, false},
    {"", "", BDOT, said, tDecks, -1, [] { chat(C_MUS4, 1.0f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};

// ---------------------------------------------------------------- 11, ONE STAR: somebody's got to hear it all the way through
static int den = -1; static Spot denDoor, box_, table_; static bool boxDown = false, pickedUp = false, critics = false; static float lureT = 0, kickT = 0; static int restarts = 0;
static void starStart() {
    den = -1; float bd = 1e18f; boxDown = pickedUp = false; lureT = 3; kickT = 0; restarts = 0; const Spot &s = at_[ONESTAR]; for (int i = 0; i < gangs::hideoutCount(); i++) { const rob::Layout &q = gangs::hideout(i); if (gangs::hideoutGang(i) == 1) continue; const float d = fabsf(dist(q.x, q.z, s.x, s.z) - 420); if (d < bd) { bd = d; den = i; } } if (den < 0) return;
    const rob::Layout &q = gangs::hideout(den); gangs::staged(den); gangs::calm(); V3 a = q.at(0, 2.2f), b = q.at(0, 6.6f), c = q.at(0.4f, -q.d * 0.5f); denDoor = {a.x, a.z, q.h, true}; box_ = {b.x, b.z, q.h, true}; table_ = {c.x, c.z, q.floorY, true}; chat(C_STAR0, 4.6f); if (weapons::inv.ammo[weapons::W_PISTOL] < 60) weapons::inv.ammo[weapons::W_PISTOL] = 60; critics = false;
}
static void critics_() {   // they turn up at home once you're nearly there
    critics = true; const rob::Layout &q = gangs::hideout(den); static const float POS[6][2] = {{-4, -3}, {3, -4}, {-5, -9}, {5, -8}, {0, -10}, {-1.5f, -6.6f}};
    for (int k = 0; k < 6; k++) { V3 p = q.at(POS[k][0], POS[k][1]); Ped &f = foe(p.x, p.z, gangs::hideoutGang(den), k == 4 ? weapons::W_SHOTGUN : k % 2 ? weapons::W_PISTOL : weapons::W_BAT, 65); f.alert = false; f.post = 100 + den; f.y = q.floorY; f.h = q.h; }
}
static bool tDen(float &x, float &z) { return at(denDoor, x, z); }
static bool tTable(float &x, float &z) { return at(table_, x, z); }
static bool tDeacon(float &x, float &z) { return at(at_[ONESTAR], x, z); }
static bool starTick(float dt, const Input &in) {
    if (den < 0) { lose("DEACON'S LOST THE ADDRESS"); return true; } if (!critics && dist(P.x, P.z, denDoor.x, denDoor.z) < 80) critics_(); const float d = dist(P.x, P.z, box_.x, box_.z); audio::club(boxDown && step < 5 && d < 60 ? d < 22 ? 2 : 3 : 0); if (kickT > 0) kickT -= dt;
    if (step == 1 && (in.pressed & B_TRIANGLE) && P.car < 0 && d < 6) { boxDown = true; box_.x = P.x + sinf(P.h) * 1.2f; box_.z = P.z + cosf(P.h) * 1.2f; audio::item(); audio::ui(1); }
    if (step == 3 && (in.pressed & B_TRIANGLE) && P.car < 0 && dist(P.x, P.z, table_.x, table_.z) < 2.2f) { pickedUp = true; audio::item(); }
    if (step == 2) {   // two at a time, they come out to make it stop
        int out = 0; for (auto &p : peds::list) if (p.ev == 2 && p.state != PED_DEAD && !p.sleepy && p.goSp > 0) out++; if (out < 2 && (lureT -= dt) <= 0) { lureT = 2.2f; for (auto &p : peds::list) if (p.ev == 2 && p.state == PED_GANG && !p.sleepy && p.goSp <= 0 && !p.alert) { p.goSp = 3.6f; p.postX = box_.x; p.postZ = box_.z; break; } }
        for (auto &p : peds::list) if (p.ev == 2 && p.goSp > 0 && !p.alert && p.state == PED_GANG && stepT > 2.5f) { const float k = dist(p.x, p.z, box_.x, box_.z); if (k < 2.6f && kickT <= 0) { kickT = 3.2f; p.punchT = 0; audio::blade(3, box_.x, box_.z); fx::sparks({box_.x, world::height(box_.x, box_.z) + 0.6f, box_.z}); if (restarts++ == 1) chat(C_STAR2, 0.6f); } if (dist(p.x, p.z, P.x, P.z) < 9 && P.car < 0 && !P.crouch && weapons::clearShot(p.x, p.z, P.x, P.z, p.y + 2)) p.alert = true; }
    }
    return false;
}
static void starPeople() { if (step < 1 || step > 4) actor(at_[ONESTAR].x + 2.3f, at_[ONESTAR].z - 1.1f, cast::DEACON, step == 6 ? yap(DEACON) : step ? cast::C_LISTEN : cast::C_WAVE); }
static void starWorld(float t) {
    musWorld(t);     MeshBuilder &m = act::mesh(); if (boxDown && act::visible(box_.x, box_.z)) { const float y = world::height(box_.x, box_.z), h = box_.h, k = thump(t), hop = kickT > 2.6f ? sinf((3.2f - kickT) / 0.6f * PI) * 0.9f : 0; const V3 o = {box_.x, y + 0.42f + hop + 0.03f * k, box_.z}; m.obox(o, 0.95f, 0.40f, 0.26f, h + hop, rgb(206, 60, 50)); m.obox({o.x, o.y + 0.5f, o.z}, 0.7f, 0.05f, 0.07f, h + hop, rgb(210, 210, 220)); for (int e = -1; e <= 1; e += 2) { const float c = cosf(h + hop), s = sinf(h + hop); m.obox({o.x + c * e * 0.55f + s * 0.27f, o.y, o.z - s * e * 0.55f + c * 0.27f}, 0.27f + 0.05f * k, 0.27f + 0.05f * k, 0.03f, h + hop, rgb(30, 26, 34)); m.obox({o.x + c * e * 0.55f + s * 0.30f, o.y, o.z - s * e * 0.55f + c * 0.30f}, 0.11f, 0.11f, 0.02f, h + hop, rgb(255, 170, 60)); } act::ring(box_.x, box_.z, 1.2f + (1 - k) * 4, rgb(180, 110, 255), (uint8_t)(50 + 140 * k)); }
    if (step == 3 && act::visible(table_.x, table_.z)) { m.obox({table_.x, table_.h + 1.16f + 0.05f * sinf(t * 3), table_.z}, 0.16f, 0.03f, 0.3f, t, rgb(40, 36, 46)); m.obox({table_.x, table_.h + 1.20f + 0.05f * sinf(t * 3), table_.z}, 0.13f, 0.01f, 0.26f, t, rgb(255, 120, 164)); }
}
static const char *starGoal(char *b, int n) { const int k = bouncers(); if (step == 2 && k) { snprintf(b, n, k == 1 ? "ONE CRITIC LEFT" : "%d CRITICS LEFT", k); return b; } return 0; }
static const Step S_STAR[] = {
    {"TAKE THE STEREO TO THEIR PLACE", "FOLLOW THE LINE. LEAVE THE CAR ROUND THE CORNER", BDOT, [] { return P.car < 0 && dist(P.x, P.z, denDoor.x, denDoor.z) < 16; }, tDen, -1, 0, false},
    {"PUT IT OUTSIDE THE DOOR", "PRESS IT OUT FRONT. THEN TURN IT ALL THE WAY UP", hud::BG_TRI, [] { return boxDown; }, tDen, -1, 0, false},
    {"SIX CRITICS", "THEY'LL COME OUT TO SWITCH IT OFF. BE ROUND THE CORNER, BE CROUCHING, OR BE QUICK", hud::BG_CIRC, [] { return bouncers() < 1; }, tDen, -2, [] { chat(C_STAR1, 1.2f); }, false},
    {"FIND THE PHONE", "ON THE TABLE, IN THE MIDDLE OF THE ROOM", hud::BG_TRI, [] { return pickedUp; }, tTable, -1, 0, false},
    {"READ IT", "TAKE ANYTHING ELSE YOU LIKE WHILE YOU'RE IN HERE", BDOT, said, shut, -1, [] { chat(C_STAR3, 0.3f); }, false},
    {"BACK TO DEACON", "HE'LL WANT TO KNOW IF THEY WERE SORRY", BDOT, [] { return onFoot(at_[ONESTAR], 5) && police::stars() == 0; }, tDeacon, -1, 0, false},
    {"", "", BDOT, said, tDeacon, -1, [] { chat(C_STAR4, 0.3f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};

// ---------------------------------------------------------------- 12, OFFICER MATERIAL: three calls, and nine across
static Spot fete, corner_; static uint32_t robbers = 0; static float sirenT = 0, flat_ = 0; static int letters = 0; static bool raided = false;
static void copStart() { letters = 0; raided = false; sirenT = flat_ = 0; robbers = 0; const Spot l = lane(station.x, station.z + 6); ride = park(CAR_CRUISER, 0, l.x, l.z, l.h, 3); if (Car *c = car()) c->cop = true; fete = kerb(station.x, station.z, 190, 300); corner_ = kerb(fete.x, fete.z, 150, 260); if (minutes < 20 * 60 && minutes > 5 * 60) minutes = 22 * 60 + 50; }
static bool tFete(float &x, float &z) { return inRide() ? at(fete, x, z) : tCar(x, z); }
static bool tCorner(float &x, float &z) { return at(corner_, x, z); }
static bool tRob(float &x, float &z) { if (!inRide()) return tCar(x, z); Car *c = carById(robbers); if (!c) return false; x = c->x; z = c->z; return true; }
static bool copTick(float dt, const Input &) {
    if (police::stars() > 0) police::reset(); if (peds::calling()) peds::hangUp(); if (step > 0 && step < 8 && lostRide("ORTIZ WAS IN THAT CAR", "YOU LEFT A DETECTIVE IN THE ROAD")) return true; Car *c = car();
    if (step == 1 && c && c->siren && dist(c->x, c->z, fete.x, fete.z) < 26) { if (!raided) { raided = true; for (int i = 0; i < 7; i++) { const float a = i * 0.9f; Ped &p = peds::extra(fete.x + cosf(a) * 3, fete.z + sinf(a) * 2.4f); p.look = 0xFE7E00 + i * 97; p.state = PED_FLEE; p.stateT = 9; p.fleeX = c->x; p.fleeZ = c->z; } chat(C_COP1, 0.1f); } }
    if (step == 6) { Car *r = carById(robbers); if (!r) { Car g; if (traffic::laneSpawn(70, 150, g)) { g.type = CAR_TOASTR; g.color = 9; g.ai = AI_FLEE; g.job = 10; g.health = 100; g.panicT = 9999; robbers = cars[addCar(g)].id; } } else { if (r->ai == AI_FLEE) r->panicT = 9999; if (dist(r->x, r->z, P.x, P.z) > 460) { r->job = 0; r->ai = AI_TRAFFIC; robbers = 0; return false; } if (fabsf(carSpeed(*r)) < 2 && dist(r->x, r->z, P.x, P.z) < 14) flat_ += dt; else flat_ = std::max(0.f, flat_ - dt); } }
    return false;
}
static bool caught() { Car *r = carById(robbers); return r && (r->wrecked || r->health < 42 || flat_ > 1.6f); }
static void copPeople() {
    setGuest(step > 0 && step < 8 && inRide() ? 3 : 0, rgb(142, 134, 146), rgb(180, 138, 80)); if (step == 0 || step >= 8) actor(at_[OFFICER].x + 2.3f, at_[OFFICER].z - 1.1f, cast::ORTIZ, step >= 8 ? yap(ORTIZ) : cast::C_WRITE);
    if (step <= 1 && !raided && act::visible(fete.x, fete.z, 90)) for (int i = 0; i < 9; i++) { const float a = i * 0.7f, r = i % 3 ? 3.4f : 2.1f; peds::drawFixture(fete.x + cosf(a) * r, fete.z + sinf(a) * r * 0.8f, atan2f(-cosf(a), -sinf(a)), 0xFE7E00u + i * 97, 0, false, cast::CIV, i % 4 == 0 ? cast::C_LAUGH : cast::C_DANCE); }
    if (step >= 2 && step <= 4 && act::visible(corner_.x, corner_.z, 90) && !(step == 4)) actor(corner_.x, corner_.z, cast::GROOM, step == 2 ? cast::C_WAVE : yap(GROOM));
}
static void copWorld(float t) { MeshBuilder &m = act::mesh(); if (step <= 1 && act::visible(fete.x, fete.z, 90)) { const float y = world::height(fete.x, fete.z); m.obox({fete.x, y + 0.9f, fete.z}, 1.1f, 0.06f, 0.6f, 0, rgb(250, 246, 236)); m.obox({fete.x, y + 0.45f, fete.z}, 0.9f, 0.42f, 0.45f, 0, rgb(190, 214, 240)); m.cylinder({fete.x, y + 0.96f, fete.z}, 0.34f, 0.30f, 0.3f, 10, rgb(255, 200, 214)); m.cylinder({fete.x, y + 1.26f, fete.z}, 0.2f, 0.18f, 0.22f, 10, rgb(250, 246, 236)); static const RGB B[4] = {rgb(150, 200, 250), rgb(250, 246, 236), rgb(255, 200, 214), rgb(255, 224, 130)}; for (int i = 0; i < 8; i++) { const float a = i * 0.785f, x = fete.x + cosf(a) * 2.6f, z = fete.z - 1 + sinf(a) * 0.8f, q = y + 3.0f + 0.3f * sinf(t * 1.7f + i); m.cylinder({x, q, z}, 0.12f, 0.36f, 0.25f, 7, B[i % 4]); m.cylinder({x, q + 0.25f, z}, 0.36f, 0.12f, 0.4f, 7, B[i % 4]); m.obox({x, (q + y) / 2, z}, 0.015f, (q - y) / 2, 0.015f, 0, rgb(230, 230, 230)); } } }
static void copHud() {   // nine across
    if (step < 1 || step > 8) return; static const char *W = "NOBODY"; const float x = SCREEN_W - 258, y = 128; hud::panel2D(x, y, 236, 58, 8, rgb(35, 29, 25), 225); text2D(x + 12, y + 7, "9 ACROSS. PERSON WITH NOTHING TO HIDE", 1.15f, rgb(226, 196, 120), 255, 0, false); for (int i = 0; i < 6; i++) { const float q = x + 12 + i * 35; rect2D(q, y + 21, 31, 30, rgb(20, 16, 14)); rect2D(q + 2, y + 23, 27, 26, rgb(250, 244, 226)); if (i < letters) { const char c[2] = {W[i], 0}; text2D(q + 15.5f - textWidth(c, 2.6f) / 2, y + 28, c, 2.6f, rgb(40, 34, 60), 255, 0.1f, false); } }
}
static const Step S_COP[] = {
    {"GET IN THE CRUISER", "OUT FRONT. IF ANYBODY ASKS, YOU WERE NEVER GIVEN THE KEYS", hud::BG_TRI, inRide, tCar, -3, 0, false},
    {"CALL ONE: NOISE", "PRESS IT FOR THE LIGHTS AND THE SIREN. THEN DRIVE UP TO THE PARTY AND RUIN IT", hud::BG_SELECT, [] { return raided && !sub; }, tFete, -1, [] { chat(C_COP0, 0.8f); }, false},
    {"CALL TWO: STOLEN CAR", "THERE'S A MAN WAVING. PULL UP, GET OUT, TAKE HIS STATEMENT", hud::BG_TRI, [] { return onFoot(corner_, 4.2f); }, tCorner, -1, [] { letters = 2; }, false},
    {"TAKE HIS STATEMENT", "LISTEN. NOD. TRY TO LOOK LIKE YOU'VE NEVER MET", BDOT, said, tCorner, -1, [] { chat(C_COP2, 0.2f); }, false},
    {"CALM HIM DOWN", "THERE'S A FORM FOR THIS. IT'S NOT A LONG FORM", hud::BG_R, [] { return stepT > 0.5f && bouncers() < 1; }, shut, -2, [] { foe(corner_.x, corner_.z, 4, weapons::W_FISTS, 36, cast::GROOM, 1.1f).h = atan2f(P.x - corner_.x, P.z - corner_.z); }, false},
    {"BACK IN THE CRUISER", "ONE MORE CALL", hud::BG_TRI, inRide, tCar, -3, [] { letters = 4; chat(C_COP3, 0.4f); }, false},
    {"CALL THREE: STOP THAT CAR", "RAM IT TILL IT GIVES UP, OR GET IN FRONT AND HOLD IT THERE", hud::BG_R, caught, tRob, -1, [] { robbers = 0; flat_ = 0; chat(C_COP4, 1.2f); }, false},
    {"TAKE ORTIZ BACK", "TO THE STATION. YOU CAN LEAVE THE SIREN ON. SHE LIKES IT", BDOT, [] { return inRide() && dist(P.x, P.z, station.x, station.z) < 24 && stopped(); }, tStation, -1, [] { if (Car *r = carById(robbers)) { r->ai = AI_NONE; r->hasDriver = false; r->job = 0; } chat(C_COP5, 0.5f); letters = 6; }, false},
    {"", "", BDOT, said, shut, -1, [] { if (Car *c = car()) c->siren = false; chat(C_COP6, 0.3f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};

// ---------------------------------------------------------------- 13, GOOD ENERGY: she breathed in
static Spot lab_; static float trip = 0, tripTo = 0; static int said_ = 0; static float way = 1; static bool cooking = false;
static void engStart() { lab_.ok = false; trip = tripTo = 0; said_ = 0; cooking = false; float x, z; if (farm::labNear(at_[ENERGY].x, at_[ENERGY].z, x, z)) lab_ = {x, z, 0, true}; chat(C_ENG0, 4.6f); const Spot l = lane(at_[ENERGY].x - 8, at_[ENERGY].z + 8); ride = park(CAR_TOASTR, 8, l.x, l.z, l.h, 2); }
static bool tLab(float &x, float &z) { return at(lab_, x, z); }
static bool tSage(float &x, float &z) { return at(at_[ENERGY], x, z); }
static bool engTick(float dt, const Input &in) {
    trip += (tripTo - trip) * clampf(dt * 0.5f, 0, 1); if (!lab_.ok) { lose("SAGE'S LOST THE LAB. IT WAS HERE A MINUTE AGO"); return true; }
    if (step == 1) { if (!cooking && (in.pressed & B_TRIANGLE) && onFoot(lab_, 5)) { cooking = true; farm::cook(lab_.x, lab_.z); } else if (cooking && !farm::active()) { cooking = false; if (farm::cooked() < 0.34f) showPopup("SAGE CAN'T SELL THAT. HAVE ANOTHER GO"); } }
    if (step == 2) { const float d = dist(P.x, P.z, at_[ENERGY].x, at_[ENERGY].z), k = 1 - d / std::max(1.f, way); if (!sub) { if (said_ == 0 && stepT > 5) { said_ = 1; chat(C_ENG2); } else if (said_ == 1 && (k > 0.22f || stepT > 26)) { said_ = 2; chat(C_ENG3); } else if (said_ == 2 && (k > 0.5f || stepT > 52)) { said_ = 3; chat(C_ENG4); police::crime(2, 0.3f, P.x, P.z, false); } else if (said_ == 3 && k > 0.78f) { said_ = 4; tripTo = 0.55f; chat(C_ENG5); } } } return false;
}
static void engPeople() { if (step >= 2) actor(at_[ENERGY].x + 2.3f, at_[ENERGY].z - 1.1f, cast::SAGE, step == 3 ? yap(SAGE) : cast::C_WAVE); }
static void engWorld(float t) {   // none of this is there
    if (trip < 0.05f) return; MeshBuilder &m = act::mesh(); static const RGB C[6] = {rgb(255, 120, 180), rgb(255, 180, 90), rgb(255, 236, 120), rgb(140, 236, 170), rgb(120, 200, 255), rgb(200, 150, 255)};
    for (int i = 0; i < 24; i++) { const float cx_ = floorf(P.x / 90) * 90, cz_ = floorf(P.z / 72) * 72, gx = P.x + fmodf(cx_ + (i % 6) * 15 + sinf(i * 7.1f) * 6 + 9000 - P.x, 90.f) - 45, gz = P.z + fmodf(cz_ + (i / 6) * 18 + cosf(i * 3.7f) * 6 + 9000 - P.z, 72.f) - 36, y = world::height(gx, gz) + (i % 3 ? 7.5f + 1.6f * sinf(t * 0.9f + i) : 0), a = t * 0.5f + i; const RGB c = C[(i + (int)(t * 1.5f)) % 6]; const float k = trip; 
        if (i % 3 == 0) { const float s = (1.3f + 0.25f * sinf(t * 2 + i)) * k; m.cylinder({gx, y, gz}, 0.5f * s, 0.34f * s, 1.9f * s, 8, rgb(255, 244, 226)); m.cylinder({gx, y + 1.8f * s, gz}, 1.7f * s, 1.1f * s, 0.5f * s, 12, c); m.cylinder({gx, y + 2.3f * s, gz}, 1.1f * s, 0.3f * s, 0.45f * s, 12, c); for (int q = 0; q < 4; q++) m.cylinder({gx + cosf(a + q * 1.57f) * 0.95f * s, y + 2.28f * s, gz + sinf(a + q * 1.57f) * 0.95f * s}, 0.2f * s, 0.16f * s, 0.1f * s, 6, rgb(255, 255, 255)); }   // a mushroom. It's breathing
        else { const float s = 1.2f * k, sx = sinf(a * 0.6f), cx = cosf(a * 0.6f); m.obox({gx, y, gz}, 0.45f * s, 0.6f * s, 1.3f * s, a * 0.6f, c); m.obox({gx + sx * 1.1f * s, y + 0.1f * s, gz + cx * 1.1f * s}, 0.34f * s, 0.42f * s, 0.5f * s, a * 0.6f, mix(c, rgb(255, 255, 255), 0.3f)); m.obox({gx - sx * 1.7f * s, y + 0.2f * s, gz - cx * 1.7f * s}, 0.08f * s, 0.7f * s, 0.5f * s, a * 0.6f + 0.5f * sinf(t * 6 + i), C[(i + 2) % 6]); for (int e = -1; e <= 1; e += 2) m.obox({gx + sx * 1.3f * s + cx * e * 0.36f * s, y + 0.3f * s, gz + cx * 1.3f * s - sx * e * 0.36f * s}, 0.06f * s, 0.12f * s, 0.12f * s, a * 0.6f, rgb(20, 14, 24)); }   // a fish. It's fine
    }
    if (Car *c = car()) if (inRide() && fabsf(carSpeed(*c)) > 6) for (int i = 0; i < 6; i++) { const float o = (i - 2.5f) * 0.28f, sx = sinf(c->h), cx = cosf(c->h), L = 2.6f + fmodf(t * 3 + i * 0.1f, 1.f) * 0.3f; m.obox({c->x - sx * (L + 3) + cx * o, c->y + 0.25f, c->z - cx * (L + 3) - sx * o}, 0.13f, 0.02f, 3.0f * trip, c->h, C[i]); }
}
static void engHud() { if (trip < 0.03f) return; const float t = t_; static const RGB C[5] = {rgb(255, 90, 190), rgb(255, 190, 60), rgb(90, 240, 190), rgb(100, 150, 255), rgb(210, 110, 255)}; for (int i = 0; i < 7; i++) { const float x = SCREEN_W * (0.5f + 0.55f * sinf(t * 0.31f + i * 0.9f)), y = SCREEN_H * (0.5f + 0.5f * cosf(t * 0.27f + i * 1.7f)); circle2D(x, y, 190 + 50 * sinf(t + i), C[i % 5], (uint8_t)(34 * trip), 28); } rect2D(0, 0, SCREEN_W, SCREEN_H, mix(C[(int)(t * 0.4f) % 5], C[((int)(t * 0.4f) + 1) % 5], fmodf(t * 0.4f, 1.f)), (uint8_t)(30 * trip)); }
static const Step S_ENG[] = {
    {"GET TO THE LAB", "SAGE'S CAR'S OUT FRONT. IT SMELLS OF CANDLES", BDOT, [] { return onFoot(lab_, 7); }, tLab, -1, 0, false},
    {"COOK THE BATCH", "KEEP THE NEEDLE IN THE BAND WITH THE LEFT STICK. THEN COPY THE VALVES", hud::BG_TRI, [] { return !cooking && !farm::active() && farm::cooked() >= 0.34f && stepT > 1; }, tLab, -1, 0, false},
    {"TAKE IT BACK TO SAGE", "JUST ACT NORMAL. NOTHING'S TALKING", BDOT, [] { return said_ >= 1 && !(sub == C_ENG3) && pulledUp(at_[ENERGY], 13) && police::stars() == 0; }, tSage, -1, [] { tripTo = 1; way = dist(P.x, P.z, at_[ENERGY].x, at_[ENERGY].z); chat(C_ENG1, 0.3f); }, false},
    {"", "", BDOT, said, tSage, -1, [] { tripTo = 0; chat(C_ENG6, 0.4f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};
static const char *engGoal(char *, int) { return step == 2 && police::stars() > 0 ? "ACT NORMAL. AND LOSE THE COPS" : 0; }

// ---------------------------------------------------------------- 14, SILENT RETREAT: five people on an inflatable, and they've signed something
static struct Raft { float x, z, vx, vz, h, whip, cool; } raft; struct Guest { int st; float x, z, vx, vz, t; }; static Guest guest[5]; static Spot quay, slip; static uint32_t gunboat[2] = {0, 0}; static bool sentBoats = false, docked = false; static int fell = 0;   // st: 0 aboard, 1 overboard
static const float ROPE = 8.5f;
static int aboard() { int n = 0; for (auto &g : guest) n += g.st == 0; return n; }
static void boatStart() {
    sentBoats = docked = false; fell = 0; gunboat[0] = gunboat[1] = 0; raft = Raft(); for (auto &g : guest) g = Guest(); quay.ok = slip.ok = false; float x, z, h, lx, lz; if (minutes < 20 * 60 && minutes > 4 * 60) minutes = 21 * 60 + 20;
    if (boats::dock(0, x, z, h, lx, lz)) { for (int i = (int)cars.size() - 1; i >= 0; i--) if (isBoat(cars[i].type) && i != P.car && dist(cars[i].x, cars[i].z, x, z) < 30) removeCar(i); { int a = 0, b = 0; for (float q = 10; q < 130; q += 8) { a += world::isWater(x + sinf(h) * q, z + cosf(h) * q); b += world::isWater(x - sinf(h) * q, z - cosf(h) * q); } if (b > a) h = wrapAngle(h + PI); } quay = {x, z, h, true}; ride = park(CAR_SPEEDER, 2, x + sinf(h) * 4, z + cosf(h) * 4, h, 3.4f); raft.x = x - sinf(h) * (ROPE - 1); raft.z = z - cosf(h) * (ROPE - 1); raft.h = h; } if (boats::dock(4, x, z, h, lx, lz)) slip = {x, z, h, true};
}
static bool tSlip(float &x, float &z) { if (!inRide()) return tCar(x, z); for (auto &g : guest) if (g.st == 1) { x = g.x; z = g.z; return true; } return at(slip, x, z); }
static CarInput steerBoat(const Car &c, float tx, float tz, float sp) { const float off = wrapAngle(atan2f(tx - c.x, tz - c.z) - c.h); CarInput in = {0, 0, 0, false}; in.steer = clampf(-off * 1.8f, -1, 1); const float v = carSpeed(c); in.throttle = v < sp ? clampf((sp - v) * 0.3f, 0, 1) : 0; if (v > sp + 3) in.brake = 0.5f; float l = 0, r = 0; for (float d = 8; d < 36; d += 7) { if (!world::isWater(c.x + sinf(c.h + 0.45f) * d, c.z + cosf(c.h + 0.45f) * d)) l += 1 / d; if (!world::isWater(c.x + sinf(c.h - 0.45f) * d, c.z + cosf(c.h - 0.45f) * d)) r += 1 / d; } if (l + r > 0) in.steer = clampf(in.steer + (l - r) * 14, -1, 1); return in; }
static bool boatTick(float dt, const Input &) {
    if (!quay.ok || !slip.ok) { lose("SAGE'S BOAT'S ON A JOURNEY"); return true; } if (lostRide("THAT'S FIVE LAWSUITS", "YOU LEFT THEM OUT THERE. THEY WON'T COMPLAIN", 200)) return true; Car *c = car(); const float L = CAR_TYPES[c->type].len / 2, hx = c->x - sinf(c->h) * L, hz = c->z - cosf(c->h) * L;
    // the inflatable: a weight on a rope. It keeps going the way it was going
    raft.vx *= expf(-0.55f * dt); raft.vz *= expf(-0.55f * dt); raft.x += raft.vx * dt; raft.z += raft.vz * dt; float dx = hx - raft.x, dz = hz - raft.z, d = sqrtf(dx * dx + dz * dz) + 1e-3f; const float ux = dx / d, uz = dz / d;
    if (d > ROPE) { raft.x = hx - ux * ROPE; raft.z = hz - uz * ROPE; const float out = (raft.vx - c->vx) * ux + (raft.vz - c->vz) * uz; if (out < 0) { raft.vx -= out * ux; raft.vz -= out * uz; } } if (!world::isWater(raft.x, raft.z)) { raft.x += ux * 6 * dt; raft.z += uz * 6 * dt; raft.vx *= 0.9f; raft.vz *= 0.9f; }
    const float want = atan2f(ux, uz); raft.h = wrapAngle(raft.h + wrapAngle(want - raft.h) * clampf(5 * dt, 0, 1)); const float side = fabsf(raft.vx * uz - raft.vz * ux), sp = sqrtf(raft.vx * raft.vx + raft.vz * raft.vz); raft.whip += ((side > 11.5f ? 1.f : side > 8.5f ? 0.45f : -0.8f) + (c->bump > 0.5f ? 9.f : 0)) * dt * 1.6f; raft.whip = clampf(raft.whip, 0, 1); raft.cool -= dt; if (sp > 5) { const V3 w = {raft.x, 0.1f, raft.z}; if (rnd() < dt * 26) fx::water(w, {-raft.vx * 0.2f + (rnd() - 0.5f) * 4, 2 + rnd() * 2, -raft.vz * 0.2f + (rnd() - 0.5f) * 4}); }
    if (step == 1 && raft.whip >= 1 && raft.cool <= 0 && aboard() > 2) {   // somebody's gone in. Nobody's going to mention it
        static const int ORDER[4] = {4, 0, 3, 1}; for (int i : ORDER) if (guest[i].st == 0) { Guest &g = guest[i]; g.st = 1; g.x = raft.x; g.z = raft.z; g.vx = raft.vx * 0.6f; g.vz = raft.vz * 0.6f; g.t = 0; fx::water({g.x, 0.2f, g.z}, {0, 6, 0}); fx::water({g.x, 0.2f, g.z}, {2, 5, 1}); fx::water({g.x, 0.2f, g.z}, {-2, 5, -1}); raft.whip = 0; raft.cool = 3.4f; if (fell++ == 0) chat(C_BOAT1, 1.6f); break; }
    }
    if (auto_) { float tx, tz; if (tSlip(tx, tz)) { std::vector<V3> w; gps::sail(c->x, c->z, tx, tz, w); const V3 q = w.size() > 1 ? w[1] : V3{tx, 0, tz}; const float s = dist(c->x, c->z, tx, tz) < 40 ? 6.f : 17.f; c->h = wrapAngle(c->h + clampf(wrapAngle(atan2f(q.x - c->x, q.z - c->z) - c->h), -0.9f * dt, 0.9f * dt)); c->vx = sinf(c->h) * s; c->vz = cosf(c->h) * s; } }   // the test harness has the wheel
    for (auto &g : guest) if (g.st == 1) { g.t += dt; g.x += g.vx * dt; g.z += g.vz * dt; g.vx *= expf(-1.6f * dt); g.vz *= expf(-1.6f * dt); if (!world::isWater(g.x, g.z)) { g.x += (c->x - g.x) * 0.5f * dt; g.z += (c->z - g.z) * 0.5f * dt; g.vx = g.vz = 0; } if (g.t > 1.4f && (dist(g.x, g.z, c->x, c->z) < 7.5f || dist(g.x, g.z, raft.x, raft.z) < 6) && fabsf(carSpeed(*c)) < 13) { g.st = 0; audio::pickup(); raft.cool = 3; raft.whip = 0; if (fell == 1) { chat(C_BOAT2, 0.1f); } } }
    if (step == 1 && !sentBoats && stepT > 9 && dist(c->x, c->z, slip.x, slip.z) < 0.62f * dist(quay.x, quay.z, slip.x, slip.z)) { sentBoats = true; for (int i = 0; i < 2; i++) for (int k = 0; k < 30; k++) { const float a = c->h + (i ? 1 : -1) * (0.35f + 0.7f * rnd()), r = 75 + rnd() * 30, x = c->x + sinf(a) * r, z = c->z + cosf(a) * r; bool ok = true; for (int q = 0; q < 6; q++) ok &= world::isWater(x + cosf(q * 1.05f) * 12, z + sinf(q * 1.05f) * 12); if (!ok) continue; gunboat[i] = park(CAR_SPEEDER, 3, x, z, atan2f(c->x - x, c->z - z), 1); c = car();   /* the list's just grown: everybody in it has moved */ if (Car *g = carById(gunboat[i])) { g->ai = AI_STORY; g->hasDriver = true; g->health = 62; } heavies.push_back(gunboat[i]); break; } armed_ = true; gunT[0] = 2; gunT[1] = 3; chat(C_BOAT3, 0.6f); }
    for (int i = 0; i < 2; i++) if (Car *g = carById(gunboat[i])) { if (g->wrecked || g->health <= 0) continue; const float e = i ? 1.f : -1.f, f = 4 + 7 * sinf(t_ * 0.7f + i * 2), s = 11 + 3 * sinf(t_ * 0.9f + i), tx = c->x + sinf(c->h) * f + cosf(c->h) * e * s, tz = c->z + cosf(c->h) * f - sinf(c->h) * e * s, dd = dist(g->x, g->z, tx, tz); CarInput in = steerBoat(*g, tx, tz, step > 1 ? 4.f : std::min(CAR_TYPES[CAR_SPEEDER].top * 0.96f, 9 + dd * 0.6f)); updateCar(*g, in, dt); const float v = carSpeed(*g); if (step == 1 && dd > 9 && v > 1 && v < 21) { const float k = 1 + 9 * dt / v; g->vx *= k; g->vz *= k; } }   // theirs goes better than yours. Theirs isn't towing a flamingo
    gunners(dt, 1.25f); if (sentBoats && said_ == 0 && stepT > 24 && !sub) { said_ = 1; chat(C_BOAT4, 2); } return false;
}
static void boatPeople() {
    if (step == 0) actor(at_[RETREAT].x + 2.3f, at_[RETREAT].z - 1.1f, cast::SAGE, cast::C_WAVE); static const uint32_t W[5] = {0x0A5E01u, 0x0A5E27u, cast::CLAY, 0x0A5E59u, 0x0A5E73u}; if (!act::visible(raft.x, raft.z, 90)) return; const float y = 0.34f + 0.10f * sinf(t_ * 2.4f); int k = 0;
    for (int i = 0; i < 5; i++) { const Guest &g = guest[i]; if (g.st == 1) { peds::drawFixture(g.x, g.z, t_ * 0.5f + i, W[i], 0, false, cast::CIV, cast::C_SIT, -1.15f + 0.12f * sinf(t_ * 2 + i)); continue; } const float o = (2 - i) * 1.35f, s = sinf(raft.h), c = cosf(raft.h); peds::drawFixture(raft.x + s * o, raft.z + c * o, raft.h + (i == 2 ? 0.f : 0.15f * sinf(t_ + i)), W[i], 0, false, cast::CIV, cast::C_SIT, y - 0.35f); k++; } (void)k;
}
static void boatWorld(float t) {
    Car *c = car(); if (!c || !quay.ok || !act::visible(raft.x, raft.z, 100)) return; MeshBuilder &m = act::mesh(); const float y = 0.20f + 0.10f * sinf(t * 2.4f), s = sinf(raft.h), k = cosf(raft.h); auto at3 = [&](float a, float b, float q) { return V3{raft.x + k * a + s * q, y + b, raft.z - s * a + k * q}; };
    m.obox(at3(0, 0.12f, 0), 0.95f, 0.22f, 3.9f, raft.h, rgb(255, 206, 60)); for (int e = -1; e <= 1; e += 2) { m.obox(at3(e * 1.05f, 0.10f, 0), 0.30f, 0.34f, 4.1f, raft.h, rgb(255, 120, 164)); m.obox(at3(e * 1.05f, 0.45f, 0), 0.14f, 0.05f, 3.9f, raft.h, rgb(255, 190, 214)); } m.obox(at3(0, 0.14f, 4.2f), 1.1f, 0.36f, 0.34f, raft.h, rgb(255, 120, 164)); m.obox(at3(0, 0.14f, -4.2f), 1.1f, 0.36f, 0.34f, raft.h, rgb(255, 120, 164)); m.cylinder(at3(0, 0.45f, 4.3f), 0.2f, 0.14f, 1.1f, 7, rgb(255, 150, 190)); m.obox(at3(0, 1.62f, 4.5f), 0.2f, 0.18f, 0.34f, raft.h, rgb(255, 150, 190)); m.obox(at3(0, 1.56f, 4.92f), 0.08f, 0.08f, 0.16f, raft.h, rgb(255, 180, 60));   // it's a flamingo. Of course it is
    const float L = CAR_TYPES[c->type].len / 2; const V3 a = {c->x - sinf(c->h) * L, c->y + 0.6f, c->z - cosf(c->h) * L}, b = at3(0, 0.3f, 4.2f); const float rl = dist(a.x, a.z, b.x, b.z); m.obox({(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2}, 0.05f, 0.05f, rl / 2, atan2f(b.x - a.x, b.z - a.z), rgb(240, 236, 226));
    for (auto &g : guest) if (g.st == 1) { act::ring(g.x, g.z, 2.2f + 0.3f * sinf(t * 5), HOT_, 220); act::column(g.x, g.z, 0.9f, 9, HOT_, 130); }
}
static void boatHud() { if (step != 1) return; const float x = SCREEN_W / 2 - 110; hud::panel2D(x, 58, 220, 30, 6, rgb(35, 29, 25), 220); text2D(x + 12, 67, "ABOARD", 1.6f, rgb(255, 255, 255), 255, 0, false); for (int i = 0; i < 5; i++) { const float q = x + 96 + i * 24; const bool on = guest[i].st == 0; circle2D(q, 69, 5, on ? rgb(255, 206, 72) : rgb(90, 74, 66), 255, 14); rect2D(q - 6, 75, 12, 7, on ? rgb(255, 206, 72) : rgb(90, 74, 66)); } if (raft.whip > 0.15f && aboard() > 2) bar("GOING A BIT FAST", raft.whip, raft.whip > 0.6f ? rgb(255, 80, 60) : rgb(255, 206, 72), 92, 260); }
static const char *boatGoal(char *b, int n) { if (step == 1 && inRide()) { const int k = 5 - aboard(); if (k) { snprintf(b, n, k == 1 ? "SOMEBODY'S FALLEN IN. GO BACK" : "%d OF THEM HAVE FALLEN IN. GO BACK", k); return b; } } return step == 1 && !inRide() ? "GET BACK IN THE BOAT" : 0; }
static const Step S_BOAT[] = {
    {"GET IN THE BOAT", "THE GUESTS ARE ALREADY ON THE FLAMINGO. THEY'VE BEEN ON IT SINCE SIX", hud::BG_TRI, inRide, tCar, -3, 0, false},
    {"TAKE THEM TO THE ASHRAM", "EASY ON THE TURNS. IT SWINGS WIDE, AND IF ONE OF THEM GOES IN NOBODY WILL SAY SO. COUNT THEM", hud::BG_R, [] { return inRide() && aboard() == 5 && dist(P.x, P.z, slip.x, slip.z) < 22 && fabsf(carSpeed(cars[P.car])) < 9; }, tSlip, -1, [] { said_ = 0; chat(C_BOAT0, 0.8f); }, false},
    {"", "", BDOT, [] { return sceneOver; }, shut, -1, [] { letGo(); comic::play(32, [] { sceneOver = true; }); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};

// ---------------------------------------------------------------- 15, PRIME CUT: some housewife
static Spot ring_; static int linT = 0; static float sat = 0;
static void pitStart() { float x, z; ring_.ok = pit::where(x, z); if (ring_.ok) ring_ = {x, z, 0, true}; linT = 0; sat = 0; pit::reset(); }
static bool tPit(float &x, float &z) { return at(ring_, x, z); }
static bool pitTick(float dt, const Input &) {
    if (!ring_.ok) { lose("THE PALACE IS SHUT. HEALTH REASONS"); return true; } if (step == 1) { const float h = pit::lindaHp(); if (linT == 0 && h >= 0) { linT = 1; chat(C_PIT1, 1.4f); } if (linT == 1 && h >= 0 && h < 0.55f && !sub) { linT = 2; chat(C_PIT2, 0.1f); } if (!pit::on() && pit::grudgeResult() != 1 && stepT > 2) { lose("YOU LEFT. LINDA'S STILL LOOKING FOR HIM"); return true; } } if (step >= 2) sat += dt; return false;
}
static void pitPeople() { if (!act::visible(ring_.x, ring_.z, 90)) return; if (step >= 2) actor(ring_.x + 2.6f, ring_.z - 1.4f, cast::LINDA, talks(LINDA) ? cast::C_TALKA : cast::C_SIT); actor(ring_.x - 4.6f, ring_.z + 9.6f, cast::RICHIE, step >= 3 ? yap(RICHIE) : step == 1 ? cast::C_COWER : cast::C_WAVE, step < 2 ? PI : -99); }
static const Step S_PIT[] = {
    {"GET TO THE MOO PALACE", "IT'S A STEAKHOUSE. ROUND THE BACK IT'S SOMETHING ELSE. NO GUNS", BDOT, [] { return onFoot(ring_, 3.4f) && police::stars() == 0; }, tPit, -1, [] {}, false},
    {"WIN", "HIT, HIT, HIT, THEN ROLL. WHEN SHE WINDS UP, BE SOMEWHERE ELSE", hud::BG_CIRC, [] { return pit::grudgeResult() == 1; }, shut, -1, [] { chat(C_PIT0, 2.6f); pit::grudge(); }, false},
    {"", "", BDOT, said, shut, -1, [] { P.health = std::max(P.health, 60.f); chat(C_PIT3, 1.0f); }, false},
    {"", "", BDOT, said, shut, -1, [] { chat(C_PIT4, 0.3f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};

// ---------------------------------------------------------------- 16, CLOSING COSTS: Val talks, Neato robs, Nyx drives
static std::vector<Bag> inCar;   /* whatever she was already carrying. It's under the back seat */
static int bank_ = -1; static Spot bankDoor, suit, pelly; static uint32_t getaway = 0; static bool asNeato = false, asNyx = false, metDoug = false; static int whoWas = 0;
static Spot inBank(float a, float b) { const rob::Layout &q = rob::layout(bank_); const V3 p = q.at(a, b); return {p.x, p.z, q.h, true}; }
static void bnkStart() {
    bank_ = -1; getaway = 0; asNeato = asNyx = metDoug = false; whoWas = econ::who; const Spot &s = at_[CLOSING]; pelly = s; float bd = 1e18f; for (int i = 0; i < rob::layoutCount(); i++) { const rob::Layout &q = rob::layout(i); if (q.type != rob::BANK) continue; const float d = dist(q.x, q.z, s.x, s.z); if (d < bd) { bd = d; bank_ = i; } } if (bank_ < 0) return;
    rob::stageBank(bank_); bankDoor = inBank(0, 3.2f); suit = inBank(6.2f, -10.6f); if (minutes < 9 * 60 || minutes > 17 * 60) { if (minutes > 17 * 60) day++; minutes = 10 * 60 + 30; }   // banker's hours
    for (int i = 0; i < econ::CREW; i++) if (i != econ::who && !crew::partner(i)) crew::joinFromHome(i, s.x + (i - 1) * 1.6f, s.z + 2.4f); const Spot l = lane(s.x, s.z + 5); ride = park(CAR_SUAVE, 3, l.x, l.z, l.h, 3.4f); chat(C_BNK0, 4.6f);
}
static bool tBank(float &x, float &z) { return at(bankDoor, x, z); }
static bool tSuit(float &x, float &z) { return at(suit, x, z); }
static bool tPelly(float &x, float &z) { return inRide() || step > 7 ? at(pelly, x, z) : tCar(x, z); }
static void become(int w) { if (econ::who == w) return; for (int i = 0; i < econ::CREW; i++) if (i != econ::who && !crew::partner(i)) crew::joinFromHome(i, P.x + 1.5f, P.z + 1); crew::debugSwap(w); hud::npops = 0; }
static void placeMe(float x, float z, float h) { P.x = x; P.z = z; P.y = world::height(x, z); P.h = h; P.speed = 0; }
static bool bnkTick(float dt, const Input &) {
    (void)dt; if (bank_ < 0) { lose("FIRST FAULT'S CLOSED. FOR GOOD, THIS TIME"); return true; } rob::look(L); if (step < 7 && car() && (car()->wrecked || car()->health <= 0)) { lose("THAT WAS THE GETAWAY CAR"); return true; }
    if ((step == 2 || step == 3) && L.robbing) { lose("VAL WAS ONLY SUPPOSED TO TALK"); return true; } if (step == 2 && L.inside && !metDoug) { metDoug = true; chat(C_BNK1, 0.2f); } if (step == 7 && lostRide("THAT'S THE MONEY ON FIRE", "YOU LEFT THE MONEY IN THE CAR")) return true; return false;
}
static void bnkPeople() {
    if (bank_ >= 0 && step >= 1 && step <= 5 && act::visible(suit.x, suit.z, 60)) { const rob::Layout &q = rob::layout(bank_); const float y = q.floorY; peds::drawFixture(suit.x, suit.z, step >= 4 ? q.h + PI : atan2f(P.x - suit.x, P.z - suit.z), 0xB0A7u, 0, false, cast::BANKER, step >= 4 ? cast::C_WRITE : talks(BANKER) ? cast::C_TALKA : cast::C_LISTEN, y); }
    if (step >= 7) actor(pelly.x + 2.3f, pelly.z - 1.1f, cast::RICHIE, step >= 8 ? yap(RICHIE) : cast::C_WAVE);
}
static const char *bnkGoal(char *b, int n) { if (step == 4) { snprintf(b, n, "EMPTY THE VAULT   %d OF 2", L.trolleys); return b; } if (step == 7 && police::stars() > 0) return "LOSE THE COPS"; if (step == 7 && !inRide()) return "GET BACK IN THE CAR"; return 0; }
static const Step S_BNK[] = {
    {"GET TO FIRST FAULT", "ALL THREE OF YOU. PARK NEAR THE DOOR, NYX WILL WANT IT", BDOT, [] { return bankDoor.ok && dist(P.x, P.z, bankDoor.x, bankDoor.z) < 34 && (P.car < 0 || stopped()); }, tBank, -1, 0, false},
    {"GET OUT OF THE CAR", "VAL GOES FIRST", hud::BG_TRI, [] { return P.car < 0; }, shut, -1, 0, false},
    {"VAL: TALK TO THE MANAGER", "WALK IN AND WALK UP TO HIM. NO GUNS. THE WALK'S ENOUGH", BLS, [] { return L.inside && dist(P.x, P.z, suit.x, suit.z) < 3.2f; }, tSuit, -1, [] { become(THIRD); crew::hold(true); weapons::inv.cur = weapons::W_FISTS; walkin::start({"THIS IS A WITHDRAWAL", {"DOES THE COUNTING. TWICE", "DOES THE DRIVING. ALSO THE TALKING", "DOES THE WALK"}}, bankDoor.x, bankDoor.z, [] { cut(); crew::hold(true); }); }, false},
    {"VAL: TALK TO THE MANAGER", "", BDOT, said, tSuit, -1, [] { sub = 0; chat(C_BNK2, 0.2f); }, false},
    {"EMPTY THE VAULT", "YOU'RE NEATO. GUN OUT, PAST THE COUNTER, THROUGH THE ROUND DOOR. TWO BAGS, TWO HANDS. HOLD IT AT A TROLLEY", hud::BG_TRI, [] { return L.trolleys >= 2; }, [](float &x, float &z) { const Spot s = L.inside ? inBank(7.0f, -17.0f) : bankDoor; x = s.x; z = s.z; return true; }, -1, [] { chat(C_BNK3, 0.1f); cut(); become(NEATO); inCar = econ::carry[NEATO]; econ::carry[NEATO].clear(); placeMe(bankDoor.x, bankDoor.z, rob::layout(bank_).h + PI); crew::hold(true); if (weapons::inv.ammo[weapons::W_PISTOL] < 48) weapons::inv.ammo[weapons::W_PISTOL] = 48; weapons::inv.cur = weapons::W_PISTOL; rob::vaultKey = true; }, false},
    {"GET OUT", "THE WAY YOU CAME. DON'T STOP FOR A PEN", BLS, [] { return !L.inside && stepT > 0.5f && !rob::inActiveRoom(P.x, P.z); }, tBank, -1, [] { chat(C_BNK4, 0.2f); }, false},
    {"GET IN THE CAR", "NYX HAS GOT IT RUNNING", hud::BG_TRI, [] { return stepT > 0.15f; }, shut, -1, [] { cut(); Car *c = car(); const Spot l = lane(bankDoor.x, bankDoor.z); rob::wrap(); makeRoom(l.x, l.z, 9); if ((c = car())) { c->x = l.x; c->z = l.z; c->h = l.h; c->y = world::height(l.x, l.z); c->vx = c->vz = 0; c->health = 100; } become(NYX); crew::hold(false); if ((c = car())) { placeMe(c->x + 2, c->z + 1, 0); crew::gather(P.x, P.z); debugEnterCar((int)(c - &cars[0])); } }, false},
    {"LOSE THE COPS", "YOU'RE NYX. GO", hud::BG_R, [] { return police::stars() == 0 && stepT > 3 && inRide() && dist(P.x, P.z, pelly.x, pelly.z) < 26 && stopped(); }, tPelly, -1, [] { rob::vaultKey = false; police::crime(3, 0.8f, P.x, P.z, false); chat(C_BNK6, 0.1f); said_ = 0; }, false},
    {"", "", BDOT, said, tPelly, -1, [] { for (int i = 0; i < econ::CREW; i++) for (auto &b : econ::carry[i]) b.marked = 0; for (int i = 0; i < econ::CREW; i++) econ::tidy(econ::carry[i]); audio::bag(false); chat(C_BNK8, 0.3f); }, false}, {0, 0, 0, 0, 0, 0, 0, false}};
void unpack(bool on) {   // saved halfway through the bank: what's under the back seat goes in the save as if she still had it
    static size_t had = 0; auto &c = econ::carry[NEATO]; if (on) { had = c.size(); for (auto &b : inCar) if ((int)c.size() < econ::MAX_CARRY) c.push_back(b); } else c.resize(std::min(had, c.size()));
}
static void bnkOver() { if (step >= 4) for (auto &b : econ::carry[NEATO]) b.marked = 0; econ::tidy(econ::carry[NEATO]); for (auto &b : inCar) if ((int)econ::carry[NEATO].size() < econ::MAX_CARRY) econ::carry[NEATO].push_back(b); inCar.clear(); rob::vaultKey = rob::doug = false; rob::lulled = false; crew::hold(false); }

bool camera(float &x, float &z, float &h) { if (cur == RETREAT && step == 1 && inRide()) { x = lerpf(x, raft.x, 0.42f); z = lerpf(z, raft.z, 0.42f); h = std::max(h, 31.f); return true; } return camera3(x, z, h); }
static void horn2() { if (cur == OFFICER && inRide()) if (Car *c = car()) { c->siren = !c->siren; audio::ui(1); } }
// ---------------------------------------------------------------- where the new people are
static Spot lot_, tower_;
static void places2() {
    float lx = 0, lz = 0, px = 0, pz = 0, gx = 0, gz = 0, tx = 0, tz = 0; for (auto &s : town::sites()) { if (s.kind == town::GUNSHOP && s.var == 0) { gx = s.x; gz = s.z; at_[FAMILY] = {s.x, s.z + s.hd + 1.8f, PI, true}; } if (s.kind == town::LUCKYBOWL) { lx = s.x; lz = s.z; } if (s.kind == town::PALACE) { px = s.x; pz = s.z + s.hd; } if (s.kind == town::POINTY) { tx = s.x; tz = s.z + s.hd; } }
    { float a, b; if (gx && world::nearestCell(gx - 8, gz - 88, world::C_WALK, 60, a, b)) { decks = {a, b - 1.6f, 0, true}; at_[NOISE] = at_[ONESTAR] = at_[ENCORE] = {a - 5.6f, b + 0.4f, PI, true}; } }
    if (desk_.ok) at_[OFFICER] = at_[RECOG] = {desk_.x - 2.3f, desk_.z + 1.1f, PI, true}; if (px) at_[ENERGY] = {px, pz + 3, PI, true};
    { float x, z, h, a, b; if (boats::dock(0, x, z, h, a, b)) at_[RETREAT] = {a, b, atan2f(x - a, z - b), true}; } at_[PRIME] = at_[CLOSING] = at_[PAST]; at_[COUCH] = at_[HOT]; at_[OPENH] = at_[HOUSECAT]; at_[WATER] = at_[SUNDAY];
    if (lx) { const float a = lx + 11, b = lz + 198; lot_ = {a, b, 0, true}; at_[TIPS] = at_[GRADU] = {a + 4.4f, b + 4.6f, PI, true}; } if (tx) { tower_ = {tx, tz + 2, 0, true}; at_[LASTC] = {tx, tz + 5, PI, true}; }
}
