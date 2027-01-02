// The browser. LEMONLOT sells you a car without you having to talk to Gary; PEW & SONS will fly a gun to wherever you're standing; SKIPLIST has everything else,
// most of it useless and some of it alive. Money's only worth having if there's something stupid to do with it.
#include "web.h"
#include "rideme.h"
#include "hud.h"
#include "audio.h"
#include "mapicons.h"
#include "citymap.h"
#include "town.h"

namespace web {
int bays = 0; bool goldBlade = false, statue = false; 
enum { HOME, CARS, GUNS, SKIP, NSITE }; static int site = HOME, cur[NSITE] = {0, 0, 0, 0}, color = 0, first = 0; static bool atCounter = false; static float t_ = 0, shake = 0, noteT = 0, yaw = 0.7f; static char note[64] = ""; static bool noteBad = false;
static float rnd() { return (rand() & 1023) / 1023.f; }
static void say(const char *s, bool bad) { snprintf(note, sizeof note, "%s", s); noteT = 2.6f; noteBad = bad; if (bad) { shake = 0.3f; audio::ui(4); } else audio::item(); }
static const char *cash(int n) { static char o[6][20]; static int k = 0; char *b = o[k = (k + 1) % 6]; if (n >= 1000000) snprintf(b, 20, "$%d,%03d,%03d", n / 1000000, n / 1000 % 1000, n % 1000); else if (n >= 1000) snprintf(b, 20, "$%d,%03d", n / 1000, n % 1000); else snprintf(b, 20, "$%d", n); return b; }
// ---------------------------------------------------------------- the stock
struct Whip { int type, price; const char *line, *line2; };
static const Whip WHIPS[] = {{CAR_CROUTON, 1800, "PARKS WHERE A BICYCLE WON'T.", "TOP SPEED: DOWNHILL."}, {CAR_PICO, 2500, "ONE OWNER. SHE CRIED.", "THE SMELL IS PERMANENT."}, {CAR_DAYDREAM, 3800, "SLEEPS FOUR. HAS SLEPT MANY MORE.", "DO NOT LIFT THE CARPET."}, {CAR_FEROCE, 4000, "THE CAR EVERYBODY'S COUSIN CRASHED.", "THIS ISN'T HIS. PROBABLY."}, {CAR_CABBIE, 5000, "USED ONLY ON DAYS ENDING IN Y.", "SEATS WIPE CLEAN."},
    {CAR_MULE, 6000, "NO WINDOWS. NO QUESTIONS.", "SIX BAGS IN THE BACK."}, {CAR_BISON, 7000, "HAS NEVER CARRIED ANYTHING.", "THE OWNER WANTS YOU TO ASK."}, {CAR_SUAVE, 9500, "FOUR DOORS DOWN TO THE FLOOR.", "RESPECT NOT INCLUDED BUT LIKELY."}, {CAR_THUNDER, 12000, "THE ENGINE WOULDN'T FIT.", "THAT DIDN'T STOP THEM."}, {CAR_VELA, 18000, "FOR THE MIDLIFE OF YOUR LIFE.", "DOORS GO UP. SO DOES THE INSURANCE."},
    {CAR_TOASTR, 26000, "FORTY MILLION IN FUNDING.", "BROWNS EVENLY ON BOTH SIDES."}, {CAR_RAGAZZA, 85000, "FASTER THAN YOUR DECISIONS.", "THE CUPHOLDER IS EXTRA. THERE IS NO CUPHOLDER."}};
static const int NW_ = sizeof WHIPS / sizeof WHIPS[0];
struct Piece { int w, n, price; const char *line; };
static const Piece GUNS_[] = {{weapons::W_PISTOL, 48, 60, "THE ONE YOU START ON."}, {weapons::W_MAGNUM, 24, 450, "SIX TIMES. YOU WON'T NEED SEVEN."}, {weapons::W_SMG, 90, 300, "FOR PEOPLE WHO DON'T AIM."}, {weapons::W_SHOTGUN, 24, 350, "GOES THROUGH DOORS. ALSO DAVE."}, {weapons::W_RIFLE, 90, 900, "POLITE UP TO 74 METRES."}, {weapons::W_MINIGUN, 300, 6000, "THE NAME IS A JOKE."}, {weapons::W_ROCKET, 4, 8000, "SHIPS IN TWO BOXES. DON'T ASK WHY."}, {weapons::W_FLAME, 150, 3500, "FOR WEEDS. IT SAYS WEEDS."},
    {weapons::W_GRENADE, 5, 400, "FIVE FOR FOUR HUNDRED. LIKE EGGS."}, {weapons::W_MOLOTOV, 5, 200, "ARTISANAL. SMALL BATCH."}, {weapons::W_BAT, 1, 80, "BALL SOLD SEPARATELY."}, {weapons::W_MACHETE, 1, 120, "CLEARS JUNGLE, QUEUES."}, {weapons::W_SAW, 1, 950, "THERE ARE NO TREES DOWNTOWN."}, {weapons::W_GOLF, 1, 240, "IT'S A LOVELY DAY FOR IT."}, {weapons::W_BREAD, 1, 14, "THREE DAYS OLD. LEGALLY A CLUB."}};
static const int NG = sizeof GUNS_ / sizeof GUNS_[0];
enum { S_TREAT, S_BAY, S_BLADE, S_PAINT, S_BRIBE, S_STATUE, NS }; static const struct { const char *name, *line, *line2; int price; } SKIPS[NS] = {
    {"TREATS FOR KIRBY", "ONE TUBE. ZOOMIES, AND SHE'LL LEND YOU A LIFE AGAIN.", "SHE'LL KNOW IF YOU GET THE CHEAP ONES.", 750}, {"TWO MORE GARAGE BAYS", "SAME GARAGE, BUT DEEPER. DON'T TELL THE CITY.", "BUY IT AS OFTEN AS YOU LIKE.", 15000}, {"GOLD SWORD", "24 CARAT. BLUNTER, STATISTICALLY. NOBODY'S CHECKED.", "THEY'LL SEE IT COMING. THAT'S THE POINT.", 30000},
    {"GOLD PAINT, FOUR GALLONS", "FOR THE LAST CAR OF YOURS YOU DROVE.", "GARY FROM SPRAY & PRAY WILL COME TO YOU.", 25000}, {"CAMPAIGN DONATION", "THE POLICE CHIEF'S BROTHER IS RUNNING FOR SOMETHING.", "WHATEVER THEY WANT YOU FOR, THEY DON'T NOW.", 6000}, {"STATUE OF YOU", "TWELVE FEET OF YOU, IN GOLD, OUTSIDE THE MOO PALACE.", "PIGEONS ARE A SEPARATE LISTING.", 120000}};
// ---------------------------------------------------------------- things on their way
struct Drop { int w, n; float t; int st; float x, z, y, tx, tz, h; }; static std::vector<Drop> drops;   // st 0 packing, 1 coming, 2 going home empty
static uint32_t lastMine = 0;
static int nearestGarage() { int b = -1; float bd = 1e18f; for (size_t i = 0; i < prop::houses.size(); i++) { auto &h = prop::houses[i]; if (!h.owned || !h.garage) continue; const float d = (h.x - P.x) * (h.x - P.x) + (h.z - P.z) * (h.z - P.z); if (d < bd) { bd = d; b = (int)i; } } return b; }
static bool pay(int tag, int price) { if (wallet::total() < price) { say("CARD DECLINED. IT LAUGHED", true); return false; } ledger::tag(tag); wallet::pay(price); return true; }
static void buyCar(int i) {
    const Whip &w = WHIPS[i]; const int home = nearestGarage(); if (home < 0) { say("YOU NEED A SAFEHOUSE WITH A GARAGE", true); return; } if (prop::freeSlots() <= 0) { say("NO GARAGE SPACE. SKIPLIST SELLS THAT", true); return; } if (police::stars() > 0) { say("WE DON'T DELIVER TO CRIME SCENES", true); return; }
    float bx = 0, bz = 0; bool ok = false; for (int t = 0; t < 40 && !ok; t++) { const float a = rnd() * 2 * PI, r = 24 + rnd() * 26; float x, z; if (!world::nearestCell(P.x + cosf(a) * r, P.z + sinf(a) * r, world::C_ROAD, 20, x, z)) continue; if (hypotf(x - P.x, z - P.z) < 14) continue; bool clear = true; for (auto &c : cars) if (hypotf(c.x - x, c.z - z) < 7) clear = false; if (clear) { bx = x; bz = z; ok = true; } } if (!ok) { say("NO ROAD ANYWHERE NEAR YOU", true); return; }
    if (!pay(ledger::CARS, w.price)) return; prop::pvs.push_back({w.type, color, home, false, true, 0, {}}); const bool ns = world::cellAt(bx, bz - 22) == world::C_ROAD && world::cellAt(bx, bz + 22) == world::C_ROAD; if (ns) bx = floorf(bx / 16) * 16 + (rnd() < 0.5f ? 1.7f : 14.3f); else bz = floorf(bz / 16) * 16 + (rnd() < 0.5f ? 1.7f : 14.3f); if (world::cellAt(bx, bz) != world::C_ROAD) world::nearestCell(bx, bz, world::C_ROAD, 24, bx, bz); prop::spawnPV((int)prop::pvs.size() - 1, bx, bz, ns ? 0.f : PI / 2);
    ui::waypoint = true; ui::wpX = bx; ui::wpZ = bz; char b[64]; snprintf(b, sizeof b, "%s: ROUND THE CORNER. KEYS ARE IN IT", CAR_TYPES[w.type].name); showPopup(b); say("SOLD! IT'S ROUND THE CORNER", false);
}
static int gunPrice(const Piece &p) { return atCounter ? p.price : (p.price * 11 / 10 + 4) / 5 * 5; }
static void buyGun(int i) {
    const Piece &p = GUNS_[i]; const bool one = weapons::kind(p.w) == weapons::K_BLADE; if (one && weapons::inv.ammo[p.w] > 0) { say("YOU'VE GOT ONE. ONE IS PLENTY", true); return; } if (one) for (auto &d : drops) if (d.w == p.w) { say("IT'S ON ITS WAY", true); return; } if (drops.size() >= 6) { say("THE DRONE ONLY HAS SO MANY ARMS", true); return; } if (!pay(ledger::SUPPLIES, gunPrice(p))) return;
    if (atCounter) { weapons::inv.ammo[p.w] = one ? 1 : weapons::inv.ammo[p.w] + p.n; if (one || weapons::kind(weapons::inv.cur) == weapons::K_FIST) weapons::inv.cur = p.w; say("PLEASURE DOING BUSINESS", false); }
    else { drops.push_back({p.w, p.n, 7.f + drops.size() * 1.6f, 0, 0, 0, 0, 0, 0, 0}); say("THE DRONE'S ON ITS WAY", false); }
}
static int skipPrice(int i) { return i == S_BRIBE ? SKIPS[i].price * std::max(1, police::stars()) : SKIPS[i].price; }
static bool skipHave(int i) { return i == S_BLADE ? goldBlade : i == S_STATUE ? statue : false; }
static void buySkip(int i) {
    if (skipHave(i)) { say("ONE IS ALREADY A LOT", true); return; } if (i == S_BRIBE && police::stars() == 0) { say("YOU'RE NOT WANTED. BY ANYONE", true); return; } if (i == S_BAY && bays >= 6) { say("THAT'S THE BAY. YOU'RE IN THE BAY", true); return; }
    Car *c = lastMine ? carById(lastMine) : 0; if (i == S_PAINT && (!c || c->personal < 0 || c->type == CAR_CABBIE)) { say("DRIVE ONE OF YOUR OWN CARS FIRST", true); return; } if (!pay(i == S_BRIBE ? ledger::TROUBLE : ledger::STYLE, skipPrice(i))) return;
    if (i == S_TREAT) kirby::treat(); else if (i == S_BAY) bays++; else if (i == S_BLADE) { goldBlade = true; weapons::inv.ammo[weapons::W_KATANA] = 1; } else if (i == S_PAINT) { c->color = 10; prop::pvs[c->personal].color = 10; fixDents(*c); } else if (i == S_BRIBE) { police::reset(); } else if (i == S_STATUE) statue = true;
    static const char *DONE[NS] = {"SHE HEARD THE DRAWER OPEN", "TWO MORE SPACES IN THE GARAGE", "HEAVIER THAN IT LOOKS. LOUDER, TOO", "SHINY. SO SHINY", "A CASE OF MISTAKEN IDENTITY, IT TURNS OUT", "UNVEILED THIS MORNING. NOBODY CAME"}; showPopup(DONE[i]); say(DONE[i], false);
}
// ---------------------------------------------------------------- buttons
void open(int s, bool counter) { site = s; atCounter = counter; noteT = 0; t_ = 0; first = 0; }
bool menu(const Input &in) {
    const uint32_t p = in.pressed; static float rep = 0; int mv = p & B_UP ? -1 : p & B_DOWN ? 1 : 0, sd = p & B_LEFT ? -1 : p & B_RIGHT ? 1 : 0; const float dt = FRAME; { const bool ud = fabsf(in.ly) >= fabsf(in.lx); if (const int q = stickRep(ud ? in.ly : in.lx, rep)) (ud ? mv : sd) = q; }
    yaw += dt * 0.7f + in.rx * dt * 3; if (shake > 0) shake -= dt; if (noteT > 0) noteT -= dt; t_ += dt;
    if (atCounter && (p & (B_L | B_R))) atCounter = false, site = HOME;   // wandered off round the phone
    if (site == HOME) { const int n = NSITE - 1; if (mv || sd) { cur[HOME] = (cur[HOME] + mv + sd + n) % n; audio::ui(0); } if (p & B_CROSS) { if (CARS + cur[HOME] == GUNS && !story::open(story::U_GUNS)) { audio::ui(4); say("THEY'VE NEVER HEARD OF YOU. SONNY COULD FIX THAT", true); return false; } site = CARS + cur[HOME]; t_ = 0; first = 0; audio::ui(1); } return false; }
    const int n = site == CARS ? NW_ : site == GUNS ? NG : (int)NS; int &c = cur[site]; if (mv) { c = (c + mv + n) % n; audio::ui(0); } if (site == CARS && sd) { color = (color + sd + 10) % 10; audio::ui(5); }
    if (p & B_CROSS) { if (site == CARS) buyCar(c); else if (site == GUNS) buyGun(c); else buySkip(c); } if (p & B_CIRCLE) { audio::ui(2); if (atCounter) return false; site = HOME; t_ = 0; return true; } return false;
}
// ---------------------------------------------------------------- pages
static void fit(float x, float y, const char *t, float size, float w, RGB c, float skew = 0) { const float s = std::min(size, w / std::max(1.f, textWidth(t, 1))); text2D(x, y + (size - s) * 3.5f, t, s, c, 255, skew, false); }
static void mid(float cx, float y, const char *t, float size, float w, RGB c, float skew = 0) { const float s = std::min(size, w / std::max(1.f, textWidth(t, 1))); text2D(cx - textWidth(t, s) / 2, y + (size - s) * 3.5f, t, s, c, 255, skew, false); }
static const float X = 28, Y = 82, W = 904, H = 414;
static void chrome(const char *url, RGB page) {   // a window: three dots, an address, and whatever colour they thought was a good idea
    hud::panel2D(X, Y, W, H, 0, page, 255); rect2D(X, Y, W, 30, rgb(222, 214, 200)); rect2D(X, Y + 30, W, 2, hud::INK); static const RGB D[3] = {{235, 90, 80}, {245, 190, 70}, {110, 200, 100}}; for (int i = 0; i < 3; i++) circle2D(X + 18 + i * 18, Y + 15, 6, D[i], 255, 14);
    hud::round2D(X + 80, Y + 5, W - 330, 20, 9, rgb(255, 252, 244), 255); text2D(X + 94, Y + 9, url, 1.6f, rgb(90, 78, 70), 255, 0, false); char b[40]; snprintf(b, sizeof b, "YOU HAVE %s", cash(wallet::total())); text2D(X + W - 16 - textWidth(b, 1.7f), Y + 9, b, 1.7f, rgb(40, 110, 50), 255, 0, false);
}
static void button(float x, float y, float w, float h, const char *t, bool ok) { const float sx = shake > 0 ? sinf(shake * 60) * 6 * shake / 0.3f : 0; rect2D(x + sx - 3, y - 3, w + 6, h + 6, hud::INK); rect2D(x + sx, y, w, h, ok ? hud::ORANGE : rgb(150, 138, 124)); rect2D(x + sx, y, w, h * 0.45f, rgb(255, 255, 255), 34); mid(x + sx + w / 2, y + h / 2 - 9, t, 2.4f, w - 16, rgb(255, 255, 255)); }
static void lemon(float x, float y, float s) { circle2D(x, y, 20 * s, hud::INK, 255, 24); circle2D(x, y, 17.5f * s, rgb(255, 226, 60), 255, 24); circle2D(x, y, 13 * s, rgb(255, 244, 170), 255, 20); for (int i = 0; i < 8; i++) { const float a = i * PI / 4 + 0.2f, b = a + 0.62f; hud::quad2D(x + cosf((a + b) / 2) * 2.4f * s, y + sinf((a + b) / 2) * 2.4f * s, x + cosf(a) * 11 * s, y + sinf(a) * 11 * s, x + cosf(b) * 11 * s, y + sinf(b) * 11 * s, x + cosf((a + b) / 2) * 2.4f * s, y + sinf((a + b) / 2) * 2.4f * s, rgb(255, 214, 40), 255); } }
static void bar(float x, float y, float w, const char *t, float v, RGB c) { text2D(x, y, t, 1.6f, rgb(80, 66, 56), 255, 0, false); rect2D(x + 92, y, w - 92, 12, hud::INK); rect2D(x + 94, y + 2, (w - 96) * clampf(v, 0.03f, 1), 8, c); }
static void drawHome() {
    chrome("SF://BOOKMARKS   (3 SAVED, 0 REGRETTED SO FAR)", rgb(236, 228, 212)); mid(X + W / 2, Y + 48, "WHAT DO YOU WANT TO SPEND IT ON?", 2.8f, 700, hud::INK, 0.12f); static const struct { const char *n, *u, *l; RGB c; } C[3] = {{"LEMONLOT", "LEMONLOT.BIZ", "CARS, TO YOUR KERB, NO TALKING", {255, 214, 40}}, {"PEW & SONS", "PEWANDSONS.BANG", "GUNS BY DRONE. SINCE 1974 OR SO", {206, 60, 50}}, {"SKIPLIST", "SKIPLIST.ORG", "THINGS PEOPLE LEFT OUTSIDE", {96, 70, 160}}};
    for (int i = 0; i < 3; i++) {
        const bool s = cur[HOME] == i; const float w = 270, x = X + 26 + i * (w + 21), y = Y + 92 - (s ? 6 : 0), h = 250; rect2D(x + 6, y + 8, w, h, rgb(0, 0, 0), 60); rect2D(x - 4, y - 4, w + 8, h + 8, s ? hud::ORANGE : hud::INK); if (s) rect2D(x - 1, y - 1, w + 2, h + 2, hud::INK); rect2D(x, y, w, h, C[i].c); for (int k = 0; k < 6; k++) hud::quad2D(x + k * 52 - 20, y, x + k * 52 + 4, y, x + std::max(0.f, k * 52 - 60.f), y + h - 62, x + std::max(0.f, k * 52 - 84.f), y + h - 62, rgb(255, 255, 255), 18);
        if (i == 0) lemon(x + w / 2, y + 92, 3.0f + (s ? 0.12f * sinf(t_ * 5) : 0)); else if (i == 1) wheels::weaponIcon(weapons::W_SHOTGUN, x + w / 2, y + 74, 3.0f, 255), wheels::weaponIcon(weapons::W_GRENADE, x + w / 2 + 52, y + 132, 1.7f, 255); else { rect2D(x + 60, y + 60, 150, 84, hud::INK); rect2D(x + 64, y + 64, 142, 76, rgb(196, 150, 96)); rect2D(x + 126, y + 64, 18, 76, rgb(226, 190, 140)); text2D(x + 74, y + 84, "FREE", 3.f, rgb(110, 70, 40), 255, 0, false); text2D(x + 152, y + 112, "ISH", 2.f, rgb(110, 70, 40), 255, 0, false); circle2D(x + 188, y + 58, 14, hud::INK, 255, 16); circle2D(x + 188, y + 58, 11.5f, rgb(230, 170, 110), 255, 16); circle2D(x + 184, y + 56, 2, hud::INK, 255, 8); circle2D(x + 192, y + 56, 2, hud::INK, 255, 8); }
        rect2D(x, y + h - 66, w, 66, rgb(255, 252, 244)); rect2D(x, y + h - 68, w, 3, hud::INK); fit(x + 14, y + h - 56, C[i].n, 3.0f, w - 28, hud::INK, 0.1f); fit(x + 14, y + h - 26, C[i].l, 1.5f, w - 28, rgb(110, 94, 82));
    }
    mid(X + W / 2, Y + 366, "SINGLE RACCOONS IN YOUR AREA WANT TO MEET YOUR BINS", 1.8f, 700, rgb(150, 60, 120)); mid(X + W / 2, Y + 388, "ADVERTISEMENT", 1.1f, 200, rgb(150, 138, 124)); hud::drawPrompt(936, 512, "X: OPEN IT", 1.8f, 255, 2);
}
static void drawCars() {
    chrome("LEMONLOT.BIZ/CARS   WHEN LIFE GIVES YOU LEMONS, FINANCE THEM", rgb(255, 222, 74)); const int c = cur[CARS]; const Whip &w = WHIPS[c]; const CarType &ct = CAR_TYPES[w.type]; if (c < first) first = c; if (c > first + 7) first = c - 7;
    rect2D(X, Y + 32, 262, H - 32, rgb(255, 246, 206)); rect2D(X + 262, Y + 32, 3, H - 32, hud::INK); lemon(X + 30, Y + 60, 0.95f); text2D(X + 58, Y + 48, "LEMONLOT", 3.0f, hud::INK, 255, 0.14f, false);
    for (int i = first; i < NW_ && i < first + 8; i++) { const float y = Y + 86 + (i - first) * 39; const bool s = i == c; if (s) { rect2D(X + 6, y - 2, 250, 37, hud::INK); rect2D(X + 8, y, 246, 33, hud::ORANGE); } fit(X + 18, y + 4, CAR_TYPES[WHIPS[i].type].name, 2.1f, 150, s ? rgb(255, 255, 255) : hud::INK); const char *pr = cash(WHIPS[i].price); text2D(X + 248 - textWidth(pr, 1.8f), y + 6, pr, 1.8f, s ? rgb(255, 240, 200) : wallet::total() >= WHIPS[i].price ? rgb(40, 120, 50) : rgb(190, 70, 50), 255, 0, false); if (!s) rect2D(X + 16, y + 34, 230, 1, rgb(220, 200, 140)); }
    const float x = X + 284, cw = W - 304; fit(x, Y + 44, ct.name, 4.6f, 330, hud::INK, 0.14f); { const char *pr = cash(w.price); const float s = 3.6f; const float pw = textWidth(pr, s); hud::slant2D(x + cw - pw - 26, Y + 44, pw + 26, 38, 8, hud::INK); hud::slant2D(x + cw - pw - 22, Y + 47, pw + 18, 32, 7, rgb(210, 40, 40)); text2D(x + cw - pw - 10, Y + 51, pr, s, rgb(255, 255, 255), 255, 0, false); }
    end2D(); drawCarCard(w.type, color, x, Y + 86, cw, 178, yaw); begin2D();
    fit(x, Y + 272, w.line, 2.0f, cw, hud::INK); fit(x, Y + 294, w.line2, 1.7f, cw, rgb(120, 84, 20));
    bar(x, Y + 322, 270, "SPEED", ct.top / 66, rgb(210, 40, 40)); bar(x, Y + 341, 270, "GO", ct.accel / 22, rgb(210, 40, 40)); bar(x, Y + 360, 270, "CORNERS", (ct.grip - 6) / 5.4f, rgb(210, 40, 40)); bar(x, Y + 379, 270, "BOOT", trunkCap(w.type) / 6.f, rgb(210, 40, 40));
    Car q; q.type = w.type; for (int i = 0; i < 10; i++) { q.color = i; const float bx = x + 300 + i * 23, by = Y + 334; if (i == color) rect2D(bx - 4, by - 8, 25, 31, hud::INK); rect2D(bx, by - 4, 17, 23, carColor(q)); } text2D(x + 300, Y + 313, "LEFT / RIGHT: PAINT", 1.2f, rgb(120, 84, 20), 255, 0, false); button(x + 300, Y + 366, 226, 34, "X   PUT IT ON MY KERB", wallet::total() >= w.price);
}
static void drawGuns() {
    const int c = cur[GUNS]; const Piece &g = GUNS_[c]; chrome(atCounter ? "PEW & SONS   PLEASE KEEP YOUR FINGER WHERE WE CAN SEE IT" : "PEWANDSONS.BANG   FREE RETURNS (WE'LL COME AND GET IT)", rgb(44, 36, 34)); const float y0 = Y + 40; hud::slant2D(X + 16, y0, 226, 40, 10, rgb(206, 60, 50)); text2D(X + 36, y0 + 8, "PEW & SONS", 3.2f, rgb(255, 255, 255), 255, 0.12f, false); fit(X + 262, y0 + 14, atCounter ? "BACK COUNTER. CASH OR VENMOO." : "SAME-MINUTE DRONE DELIVERY. +10% FOR THE DRONE.", 1.8f, W - 290, rgb(214, 190, 160));
    for (int i = 0; i < NG; i++) { const bool s = i == c, ok = wallet::total() >= gunPrice(GUNS_[i]), one = weapons::kind(GUNS_[i].w) == weapons::K_BLADE, have = one && weapons::inv.ammo[GUNS_[i].w] > 0; const float w = 104, h = 96, x = X + 16 + (i % 5) * (w + 8), y = y0 + 52 + (i / 5) * (h + 8); rect2D(x - 3, y - 3, w + 6, h + 6, s ? rgb(255, 255, 255) : hud::INK); rect2D(x, y, w, h, s ? hud::ORANGE : have ? rgb(58, 74, 50) : ok ? rgb(84, 66, 58) : rgb(58, 47, 42)); wheels::weaponIcon(GUNS_[i].w, x + w / 2, y + 40, 1.45f, ok || have || s ? 255 : 110, s); const char *t = have ? "GOT IT" : cash(gunPrice(GUNS_[i])); mid(x + w / 2, y + h - 18, t, 1.6f, w - 8, s ? hud::INK : have ? rgb(170, 230, 130) : ok ? rgb(255, 226, 170) : rgb(200, 110, 90)); }
    const float x = X + 596, w = W - 616; rect2D(x - 3, y0 + 49, w + 6, 306, hud::INK); rect2D(x, y0 + 52, w, 300, rgb(238, 226, 204)); wheels::weaponIcon(g.w, x + w / 2, y0 + 112, 3.2f, 255, false); const weapons::Def &d = weapons::DEFS[g.w]; fit(x + 14, y0 + 164, d.name, 3.0f, w - 28, hud::INK, 0.1f); fit(x + 14, y0 + 194, g.line, 1.7f, w - 28, rgb(150, 50, 40));
    bar(x + 14, y0 + 218, w - 28, "POWER", sqrtf(d.dmg * d.pellets / 170.f), rgb(206, 60, 50)); bar(x + 14, y0 + 236, w - 28, "SPEED", sqrtf(d.rate / 20.f), rgb(206, 60, 50)); bar(x + 14, y0 + 254, w - 28, "RANGE", sqrtf(d.range / 90.f), rgb(206, 60, 50)); char b[48]; const bool one = weapons::kind(g.w) == weapons::K_BLADE; if (one) snprintf(b, sizeof b, weapons::inv.ammo[g.w] ? "YOURS ALREADY" : "YOU HAVEN'T GOT ONE"); else snprintf(b, sizeof b, "COMES WITH %d. YOU HAVE %d", g.n, weapons::inv.ammo[g.w]); fit(x + 14, y0 + 278, b, 1.6f, w - 28, rgb(90, 78, 70)); button(x + 14, y0 + 304, w - 28, 36, atCounter ? "X   I'LL TAKE IT" : "X   SEND IT", wallet::total() >= gunPrice(g));
}
static void drawSkip() {
    chrome("SKIPLIST.ORG/STUFF   IT'S OUTSIDE. COME AND GET IT.", rgb(244, 242, 250)); text2D(X + 20, Y + 44, "SKIPLIST", 3.6f, rgb(96, 70, 160), 255, 0, false); text2D(X + 230, Y + 54, "SAN FERRO > MISCELLANEOUS > DON'T ASK", 1.6f, rgb(60, 60, 200), 255, 0, false); rect2D(X + 20, Y + 76, W - 40, 2, rgb(96, 70, 160)); const int c = cur[SKIP];
    for (int i = 0; i < NS; i++) { const float y = Y + 88 + i * 52; const bool s = i == c, have = skipHave(i); const int pr = skipPrice(i); if (s) { rect2D(X + 14, y - 5, W - 28, 50, hud::INK); rect2D(X + 17, y - 2, W - 34, 44, rgb(255, 236, 160)); } fit(X + 30, y + 2, SKIPS[i].name, 2.3f, 520, s ? hud::INK : rgb(60, 60, 200)); fit(X + 30, y + 24, SKIPS[i].line, 1.5f, 600, rgb(110, 100, 110)); char b[32]; if (i == S_BAY && bays) snprintf(b, sizeof b, "%s  (HAVE %d)", cash(pr), bays * 2); else snprintf(b, sizeof b, "%s", have ? "YOURS" : cash(pr)); text2D(X + W - 34 - textWidth(b, 2.3f), y + 8, b, 2.3f, have ? rgb(60, 130, 60) : wallet::total() >= pr ? rgb(40, 120, 50) : rgb(190, 70, 50), 255, 0, false); }
    mid(X + W / 2, Y + H - 18, SKIPS[c].line2, 1.6f, W - 60, rgb(150, 60, 120));
}
void drawPage() {
    if (site == HOME) drawHome(); else if (site == CARS) drawCars(); else if (site == GUNS) drawGuns(); else drawSkip();
    if (site != HOME) hud::drawPrompt(936, 512, atCounter ? "X: BUY   O: LEAVE" : "X: BUY   O: BOOKMARKS", 1.8f, 255, 2);
    if (noteT > 0) { const float k = hud::easeBack(std::min(1.f, (2.6f - noteT) * 5)), w = textWidth(note, 2.3f) + 50, y = Y + H - 60 * k; hud::panel2D(X + W / 2 - w / 2, y, w, 36, 8, noteBad ? rgb(170, 40, 36) : rgb(46, 120, 60), 255); mid(X + W / 2, y + 9, note, 2.3f, w - 30, rgb(255, 255, 255)); }
}
void update(float dt) {
    if (P.car >= 0 && cars[P.car].personal >= 0) lastMine = cars[P.car].id;
    for (size_t i = 0; i < drops.size();) {
        Drop &d = drops[i]; bool done = false; if (d.st == 0) { if ((d.t -= dt) <= 0 && P.car < 0 && playing()) { d.st = 1; d.h = rnd() * 2 * PI; d.x = P.x + cosf(d.h) * 46; d.z = P.z + sinf(d.h) * 46; d.y = 15; } }
        else if (d.st == 1) { if (P.car >= 0 && hypotf(d.x - P.x, d.z - P.z) > 60) { d.st = 0; d.t = 2; } else { const float tx = P.x + sinf(P.h) * 2.6f + (float)((int)i % 3 - 1) * 1.6f, tz = P.z + cosf(P.h) * 2.6f, dx = tx - d.x, dz = tz - d.z, r = sqrtf(dx * dx + dz * dz) + 1e-3f, v = std::min(17.f, 3 + r * 2.2f); d.x += dx / r * std::min(r, v * dt); d.z += dz / r * std::min(r, v * dt); d.y = lerpf(d.y, r < 7 ? 5.2f : 11.f, clampf(2.5f * dt, 0, 1)); if (r < 0.7f && d.y < 6.4f) { weapons::spawnPickup(d.x, d.z, d.w, d.n, 0); audio::bag(false); d.st = 2; d.t = 4; } } }
        else { d.y += dt * 6; d.x += cosf(d.h) * 14 * dt; d.z += sinf(d.h) * 14 * dt; if ((d.t -= dt) <= 0) done = true; } if (done) drops.erase(drops.begin() + i); else i++;
    }
}
void drawWorld(float t) {
    if (statue) { static float px = 0, py = 0, pz = 0; static bool have = false; if (!have) for (auto &s : town::sites()) if (s.kind == town::MOOPALACE) { have = true; px = s.x - 13; pz = s.z + 20.6f; py = world::height(px, pz); for (int i = 0; i < 4; i++) py = std::max(py, world::height(px + (i & 1 ? 1.7f : -1.7f), pz + (i & 2 ? 1.7f : -1.7f))); py += 1.3f; } if (have && act::visible(px, pz, 80)) { drawGilded(px, py, pz, 0.25f, 2.5f); act::ring(px, pz, 3.4f, rgb(255, 200, 80), 70); } }
    MeshBuilder &m = act::mesh(); for (auto &d : drops) if (d.st) {   // four arms, a red light, and somebody's shopping
        const float y = world::height(d.x, d.z) + d.y, s = sinf(t * 7) * 0.08f; const RGB k = rgb(40, 42, 52); m.obox({d.x, y + s, d.z}, 0.42f, 0.14f, 0.42f, t * 0.6f, rgb(214, 60, 50)); for (int i = 0; i < 4; i++) { const float a = t * 0.6f + PI / 4 + i * PI / 2, ax = d.x + cosf(a) * 0.95f, az = d.z + sinf(a) * 0.95f; m.obox({d.x + cosf(a) * 0.55f, y + s, d.z + sinf(a) * 0.55f}, 0.40f, 0.05f, 0.06f, -a, k); m.obox({ax, y + s + 0.12f, az}, 0.46f, 0.02f, 0.06f, t * 40 + i, rgb(200, 206, 216)); } if (d.st == 1) { m.obox({d.x, y - 0.62f + s, d.z}, 0.40f, 0.32f, 0.40f, t * 0.6f, rgb(196, 150, 96)); m.obox({d.x, y - 0.62f + s, d.z}, 0.42f, 0.33f, 0.08f, t * 0.6f, rgb(226, 190, 140)); } act::ring(d.x, d.z, 1.1f, rgb(20, 16, 24), 120); }
}
void blips(BlipFn f) { for (auto &d : drops) if (d.st == 1) { act::blipName = "YOUR DELIVERY"; f(d.x, d.z, mk(MK_YOURS), mi(MI_BAG)); } }
// ---------------------------------------------------------------- the save
void save(std::vector<uint8_t> &d) { auto put = [&](int v) { const uint8_t *p = (const uint8_t *)&v; d.insert(d.end(), p, p + 4); }; uint32_t kits = 0; for (size_t i = 0; i < prop::pvs.size() && i < 24; i++) if (prop::pvs[i].sideways) kits |= 1u << i;   /* with every garage and every bay there's room for more than twenty */ put(0x31424557); put(bays); put((int)((goldBlade ? 1u : 0u) | (statue ? 2u : 0u) | (uint32_t)kirby::lives() << 4 | kits << 8)); put(pit::best()); put((int)drops.size()); for (auto &q : drops) { put(q.w); put(q.n); } rideme::save(d); }
void load(const uint8_t *&p, const uint8_t *e) {
    { const uint8_t *z = e; rideme::load(z, e); } bays = 0; goldBlade = statue = false; kirby::setLives(1); drops.clear(); lastMine = 0; auto get = [&](const uint8_t *&q, int &v) { if (q + 4 > e) return false; memcpy(&v, q, 4); q += 4; return true; }; const uint8_t *q = p; int m, a, b, n, f; pit::setBest(0); if (!get(q, m) || m != 0x31424557 || !get(q, a) || !get(q, b) || !get(q, f) || !get(q, n) || n < 0 || n > 16) return; bays = std::max(0, std::min(6, a)); goldBlade = b & 1; statue = (b & 2) != 0; kirby::setLives(b >> 4 & 15); for (size_t i = 0; i < prop::pvs.size() && i < 24; i++) prop::pvs[i].sideways = (uint32_t)b >> (8 + i) & 1; pit::setBest(std::max(0, std::min(999, f)));
    for (int i = 0; i < n; i++) { int w, k; if (!get(q, w) || !get(q, k)) return; if (w > 0 && w < weapons::NW) drops.push_back({w, k, 4.f + i, 0, 0, 0, 0, 0, 0, 0}); } p = q; rideme::load(p, e);   /* paid for is paid for */
}
bool debug(const char *s) {
    float a, b; if (sscanf(s, "web %f %f", &a, &b) == 2) { ui::openWeb((int)a, false); if (a > 0) cur[(int)a % NSITE] = (int)b; else cur[HOME] = (int)b; return true; } if (sscanf(s, "counter %f", &a) == 1) { ui::openWeb(GUNS, true); cur[GUNS] = (int)a; return true; }
    if (!strcmp(s, "webstat")) { printf("WEB cars %d slots %d drops %d bays %d gold %d statue %d lives %d cash %d ammo", (int)prop::pvs.size(), prop::slots(), (int)drops.size(), bays, goldBlade, statue, kirby::lives(), wallet::total()); for (int i = 1; i < weapons::NW; i++) printf(" %d", weapons::inv.ammo[i]); printf(" stars %d\n", police::stars()); fflush(stdout); return true; } if (!strcmp(s, "getstatue")) { statue = true; return true; } return false;
}
}
