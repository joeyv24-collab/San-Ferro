// Running the Pink Pelican. One poster a night goes up outside, and in the morning there's a till and somebody's opinion of it. The regulars are the thing:
// they come back for a full glass and a night nobody'd planned, and everything else is worth whatever they make it worth. Halfway's where the profit is. All
// the way up's where the people are. Also in here: how anybody talks to you on the street once you've got the hat on.
#include "club.h"
#include "hud.h"
#include "kit.h"
#include "audio.h"
#include "texts.h"
#include "town.h"
#include "walkin.h"
#include "mapicons.h"
namespace club {
enum { DJ, VALS, MOTHER, SOUP, ROBBED, LULLABY, NACT };
struct Act_ { const char *name, *who, *pic, *line, *small; RGB c; };
static const Act_ ACT[NACT] = {
    {"DJ NYX", "NYX", "nyx_a", "EVERYBODY'S SONGS, ALL AT THE SAME TIME", "STEADY. BRINGS PEOPLE BACK", {250, 200, 40}},
    {"VAL", "VAL", "val", "WHEN SHE FEELS LIKE IT", "SELLS OUT. HALF'S HERS. NEVER TWO NIGHTS RUNNING", {196, 150, 250}},
    {"DEACON: \"MOTHER\"", "DEACON", "deacon_b", "ONE TRACK. 74 MINUTES. NO INTERVAL", "THEY DRINK TO GET THROUGH IT. SOME DON'T COME BACK", {255, 140, 70}},
    {"SOUP NIGHT", "AUNTIE MO", "mo_a", "NOBODY'S EVER LEFT", "HARDLY ANY MONEY. ALL THE REGULARS", {120, 200, 110}},
    {"GET ROBBED BY DOUG", "DOUG", "doug", "AUDIENCE PARTICIPATION", "A FORTUNE, OR HE GIVES IT ALL BACK", {70, 190, 190}},
    {"AN EVENING WITH BARRY", "BARRY", "barry", "HE'S ASLEEP. YOU'RE WELCOME TO WATCH", "COSTS NOTHING. NEITHER DOES HE", {220, 96, 84}}};
static int tonight = DJ, last = -1, lastN = 9, lastTake = 0, nights = 0, seenDay = -1; static bool top = true; static float fans = 9; static int till = 0;   // fans: how many would turn up for nothing
static bool on = false; static int sel = 0; static float T = 0, slide = 0, till_ = 0, tillT = 0;
bool yours() { return story::howFar() == 3 || story::open(story::U_BANK); }
static bool spot(float &x, float &z) { for (auto &s : town::sites()) if (s.kind == town::PINKPELICAN) { x = s.x + 10.2f; z = s.z + s.hd + 1.5f; return true; } return false; }
static bool able(int a) { return a != VALS || last != VALS; }   // she's off tonight
static int crowd(int a) { const float f = fans; return std::max(1, (int)(a == DJ ? f : a == VALS ? f * 1.9f + 16 : a == MOTHER ? f * 0.6f + 2 : a == SOUP ? f + 9 : a == ROBBED ? f * 1.2f + 5 : f * 0.7f)); }
static int head(int a) { return (int)((a == DJ ? 30 : a == VALS ? 27 : a == MOTHER ? 52 : a == SOUP ? 15 : a == ROBBED ? 48 : 26) * (top ? 0.9f : 1.35f)); }   // what each of them's worth
static void morning() {   // last night, added up
    const int a = able(tonight) ? tonight : DJ; const float luck = 0.82f + 0.36f * act::rnd(); int n = std::max(1, (int)(crowd(a) * luck + 0.5f)), take = (int)(n * head(a) * (0.85f + 0.3f * act::rnd())); const bool gave = a == ROBBED && act::rnd() < 0.42f; if (gave) take = -60 - rand() % 90; if (a == VALS) take = take * 2 / 3;
    fans += (a == DJ ? 1.4f : a == VALS ? 1.0f : a == MOTHER ? -2.2f : a == SOUP ? 3.2f : a == ROBBED ? 1.8f : 0.3f) + (top ? 1.3f : -2.0f); fans = clampf(fans, 4, 64); last = a; lastN = n; lastTake = take; till = std::max(0, std::min(till + take, 9000)); nights++;
    char b[96]; const int from = a == VALS && econ::who != 2 ? 2 : a == DJ && econ::who != 1 ? 1 : econ::who == 1 ? 2 : 1; static const char *const Q[3] = {"%d in. ", "%d people!! ", "%d of them. "};
    static const char *const S[NACT][3] = {{"Nyx played. They stayed.", "i did the quiet bit and NOBODY LEFT", "nyx played. somebody clapped. i found them"}, {"Val sold out. Again.", "val did the good set!! EFFORT", "i felt like it"}, {"Deacon played all of it.", "deacon played MOTHER. my ears are ringing in HIS voice", "deacon. 74 minutes. one man proposed just to leave"}, {"Soup night. Nobody left. They're still there.", "SOUP NIGHT. they wont go HOME. mo gave one of them a job", "soup night. i watched a grown man lick a bowl"}, {"Doug robbed them. They tipped him.", "doug ROBBED everybody and they gave him FIVE STARS", "doug robbed the room. politely"}, {"Barry slept. They clapped when he rolled over.", "barry did a SNORE and everybody cheered", "barry slept through his own show"}};
    static const char *const G[3] = {"Doug gave it all back. And some of ours.", "doug gave it BACK. and then he gave them OURS", "doug returned the money. with interest. ours"}; char h[24]; snprintf(h, sizeof h, Q[from], n); snprintf(b, sizeof b, "%s%s", h, gave ? G[from] : S[a][from]); if (nights > 1 || story::howFar() == 3) texts::send(from, b, 1.5f);
}
// ---------------------------------------------------------------- how people talk to a hat
static void street(float dt) {
    static float w8 = 6; static uint32_t lastOne = 0; if ((w8 -= dt) > 0) return; w8 = 0.5f; if (!playing() || walkin::on() || P.car >= 0 || police::stars() > 0 || rob::maskOn || !biz::furs(econ::who) || P.aimT > 0) return;
    for (auto &p : peds::list) { if (p.cop || p.state != PED_WALK || p.ev || p.look == (int)lastOne) continue; const float dx = p.x - P.x, dz = p.z - P.z, d2 = dx * dx + dz * dz; if (d2 > 26 || d2 < 1.5f) continue;
        static const char *const W[] = {"EVENING, BOSS", "BOSS", "MORNING, BOSS", "NICE HAT", "THAT'S HER", "MA'AM", "LOVE THE CLUB", "BOSS", "IS THE SOUP BACK?", "WE PAID ALREADY"}; int k = rand() % 10; const bool am = minutes > 5 * 60 && minutes < 12 * 60; if (k == 0 && am) k = 2; if (k == 2 && !am) k = 0; word({p.x, p.y + 2.7f, p.z}, W[k], rgb(255, 255, 255), 2.3f); lastOne = (uint32_t)p.look; w8 = 9 + act::rnd() * 9; return; }
}
void update(float dt) {
    const int d = day + (minutes >= 5 * 60); if (seenDay < 0 || d < seenDay) seenDay = d; if (d > seenDay) { const int miss = std::min(3, d - seenDay); seenDay = d; if (yours()) for (int i = 0; i < miss; i++) morning(); } street(dt);
}
bool active() { return on; }
bool tri() { float x, z; if (on || !playing() || story::active() || P.car >= 0 || police::stars() > 0 || !yours() || !spot(x, z) || !act::near(x, z, 2.4f)) return false; on = true; T = 0; sel = tonight; slide = 0; till_ = (float)till; tillT = 0; P.speed = 0; audio::ui(1); audio::club(3); return true; }
const char *prompt() { float x, z; if (on || !yours() || story::active() || !spot(x, z) || !act::near(x, z, 2.4f)) return 0; static char b[64]; if (till > 0) snprintf(b, sizeof b, "TRIANGLE: THE OFFICE   $%d IN THE TILL", till); else snprintf(b, sizeof b, "TRIANGLE: THE OFFICE. THE PELICAN'S YOURS"); return b; }
static void shut() { on = false; audio::club(0); audio::ui(2); }
void updateModal(const Input &in, float dt) {
    T += dt; slide *= expf(-14 * dt); if (tillT > 0) { tillT -= dt; till_ = approach(till_, (float)till, std::max(400.f, till_ * 3) * dt); } const uint32_t p = in.pressed;
    static float rep = 0; int d = p & B_LEFT ? -1 : p & B_RIGHT ? 1 : 0; if (fabsf(in.lx) > 0.6f) { if ((rep -= dt) <= 0) { d = in.lx > 0 ? 1 : -1; rep = 0.24f; } } else rep = 0; if (d) { sel = (sel + d + NACT) % NACT; slide = (float)d; audio::ui(0); }
    if (p & (B_UP | B_DOWN)) { top = !top; audio::ui(5); } if (p & B_SQUARE) { if (till > 0) { ledger::tag(ledger::TAKINGS); wallet::earn(till); till = 0; tillT = 1.5f; audio::pickup(); audio::win(1); } else audio::ui(4); }
    if (p & B_CROSS) { if (!able(sel)) { audio::ui(4); } else if (tonight != sel) { tonight = sel; audio::item(); } else shut(); } else if (p & (B_CIRCLE | B_START | B_TRIANGLE)) shut();
}
static void poster(int a, float cx, float y, float w, float h, float dim) {   // paper, a face, a name in big letters
    const Act_ &A = ACT[a]; const float x = cx - w / 2, k = w / 236; const bool off = !able(a); rect2D(x + 8, y + 9, w, h, rgb(0, 0, 0), 90); rect2D(x - 3, y - 3, w + 6, h + 6, hud::INK, 255); rect2D(x, y, w, h, mix(A.c, rgb(20, 12, 24), dim), 255);
    for (int i = 0; i < 7; i++) { const float q = i * w / 7; hud::quad2D(x + q, y, x + q + w / 14, y, x + w / 2 + (q + w / 14 - w / 2) * 0.2f, y + h * 0.72f, x + w / 2 + (q - w / 2) * 0.2f, y + h * 0.72f, mix(mix(A.c, rgb(255, 255, 255), 0.22f), rgb(20, 12, 24), dim), 255); }
    comic::portrait(A.pic, x, y + 8 * k, w, h - 84 * k, 2 * k); if (dim > 0) rect2D(x, y, w, h - 76 * k, rgb(20, 12, 24), (uint8_t)(200 * dim));
    rect2D(x, y + h - 76 * k, w, 76 * k, mix(rgb(250, 240, 220), rgb(20, 12, 24), dim), 255); rect2D(x, y + h - 76 * k, w, 4 * k, hud::INK, 255); kit::putC(cx, y + h - 64 * k, A.name, 3.3f * k, w - 18 * k, hud::INK, 0.1f); kit::putC(cx, y + h - 32 * k, A.line, 1.5f * k, w - 18 * k, rgb(120, 60, 50));
    if (a == tonight && !off) { hud::slant2D(x - 12 * k, y + 10 * k, 104 * k, 24 * k, 6 * k, hud::INK, 255); hud::slant2D(x - 9 * k, y + 13 * k, 98 * k, 18 * k, 5 * k, rgb(214, 40, 50), 255); text2D(x + 1 * k, y + 16 * k, "TONIGHT", 1.7f * k, rgb(255, 255, 255), 255, 0, false); }
    if (off) { hud::quad2D(x - 8, y + h * 0.36f, x + w + 8, y + h * 0.28f, x + w + 8, y + h * 0.28f + 34 * k, x - 8, y + h * 0.36f + 34 * k, rgb(214, 40, 50), 255); kit::putC(cx, y + h * 0.32f + 8 * k, "NIGHT OFF", 3.0f * k, w, rgb(255, 255, 255), 0.1f); }
}
static void glass(float x, float y, float k) {   // halfway, or not
    hud::quad2D(x, y, x + 34, y, x + 30, y + 46, x + 4, y + 46, hud::INK, 255); hud::quad2D(x + 3, y + 3, x + 31, y + 3, x + 27.6f, y + 43, x + 6.4f, y + 43, rgb(70, 52, 60), 255); const float h = 40 * k, t = y + 43 - h; hud::quad2D(x + 3 + (1 - k) * 3.4f, t, x + 31 - (1 - k) * 3.4f, t, x + 27.6f, y + 43, x + 6.4f, y + 43, rgb(246, 176, 46), 255); rect2D(x + 3 + (1 - k) * 3.4f, t - 1, 28 - (1 - k) * 6.8f, 6, rgb(255, 250, 236), 255); hud::quad2D(x + 33, y + 10, x + 44, y + 10, x + 43, y + 32, x + 31.6f, y + 32, hud::INK, 255); hud::quad2D(x + 33.4f, y + 15, x + 39.6f, y + 15, x + 38.8f, y + 27, x + 32, y + 27, rgb(43, 32, 40), 255);
}
void draw() {
    if (!on) return; const float in = hud::easeOut(clampf(T / 0.28f, 0, 1)); begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(14, 8, 14), 255); end2D(); comic::picture(story::howFar() == 3 ? "office_b" : "office", 0, 0, SCREEN_W, 392); begin2D(); rect2D(0, 0, SCREEN_W, 392, rgb(22, 8, 20), 130); rect2D(0, 388, SCREEN_W, 156, rgb(29, 21, 24), 255); rect2D(0, 386, SCREEN_W, 4, hud::ORANGE, 255);
    for (int o : {-2, 2, -1, 1, 0}) { const float q = o + slide, ad = fabsf(q), s = 1 - 0.27f * std::min(ad, 1.f) - 0.13f * std::max(0.f, std::min(ad - 1, 1.f)), x = SCREEN_W / 2 + (q > 0 ? 1 : -1) * (std::min(ad, 1.f) * 212 + std::max(0.f, ad - 1) * 160), w = 236 * s, h = 300 * s; poster((sel + o + NACT * 2) % NACT, x, 62 + (300 - h) / 2 + (1 - in) * (60 + 30 * ad), w, h, std::min(0.62f, ad * 0.45f)); }
    hud::slant2D(-10, 14, 330, 36, 9, hud::INK, 255); hud::slant2D(-10, 17, 324, 30, 8, hud::ORANGE, 255); text2D(22, 22, "THE PINK PELICAN", 2.6f, hud::INK, 255, 0.08f, false); { const char *q = "WHO'S ON TONIGHT?"; text2D(SCREEN_W - 22 - textWidth(q, 2.0f), 24, q, 2.0f, rgb(255, 236, 210), 255, 0, true); }
    // what it comes to
    const Act_ &A = ACT[sel]; kit::put(28, 402, A.small, 2.0f, 560, rgb(255, 230, 196)); char b[96]; { const float x = 28, y = 432; snprintf(b, sizeof b, "%d", crowd(sel)); const char *k[3] = {"PEOPLE", "EACH", "REGULARS"}; char v[3][16]; snprintf(v[0], 16, "ABOUT %d", crowd(sel)); snprintf(v[1], 16, "$%d", head(sel)); snprintf(v[2], 16, "%d", (int)fans); for (int i = 0; i < 3; i++) { text2D(x + i * 150, y, k[i], 1.3f, rgb(186, 160, 150), 255, 0, false); text2D(x + i * 150, y + 14, v[i], 2.7f, i == 1 ? rgb(140, 230, 130) : rgb(255, 255, 255), 255, 0.06f, false); } }
    if (last >= 0) { snprintf(b, sizeof b, "LAST NIGHT: %s. %d IN. %s$%d", ACT[last].who, lastN, lastTake < 0 ? "-" : "+", abs(lastTake)); kit::put(28, 482, b, 1.5f, 560, rgb(206, 180, 166)); } else kit::put(28, 482, "YOUR FIRST NIGHT. RICHIE'S LEFT A NOTE. IT SAYS \"HALFWAY\"", 1.5f, 560, rgb(206, 180, 166));
    glass(626, 404, top ? 1 : 0.5f); kit::put(680, 404, top ? "TO THE TOP" : "HALFWAY", 2.3f, 250, rgb(255, 255, 255), 0.06f); kit::put(680, 426, top ? "LESS IN THE TILL. THEY COME BACK" : "MORE IN THE TILL. THEY NOTICE", 1.35f, 250, rgb(206, 180, 166));
    text2D(626, 462, "IN THE TILL", 1.3f, rgb(186, 160, 150), 255, 0, false); snprintf(b, sizeof b, "$%d", tillT > 0 ? (int)till_ : till); text2D(626, 476, kit::commas(b), 3.4f, till > 0 || tillT > 0 ? rgb(140, 230, 130) : rgb(120, 104, 100), 255, 0.08f, false);
    hud::drawPrompt(28, 514, !able(sel) ? "SHE DANCED LAST NIGHT. SHE'S SITTING DOWN" : sel == tonight ? "X: THAT'LL DO" : "X: PUT THE POSTER UP", 1.8f, 255, 0, rgb(255, 255, 255), false); hud::drawPrompt(SCREEN_W - 28, 514, "DPAD UP: THE GLASS   SQUARE: EMPTY THE TILL   O: LEAVE", 1.6f, 230, 2, rgb(230, 214, 200), false);
    if (T < 0.2f) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(0, 0, 0), (uint8_t)(255 * (1 - T / 0.2f))); end2D();
}
void drawWorld(float t) { float x, z; if (!yours() || !spot(x, z) || !act::visible(x, z)) return; const float k = 0.88f + 0.12f * sinf(t * 4); act::ring(x, z, 2.1f * k, mk(MK_YOURS)); if (till > 0) act::column(x, z, 0.8f, 7, rgb(120, 240, 130), 130); }
void blips(BlipFn f) { float x, z; if (yours() && spot(x, z)) act::blipName = "THE PELICAN: YOUR OFFICE", f(x, z, mk(MK_YOURS), mi(MI_CASH)); }
void reset() { tonight = DJ; last = -1; lastN = 9; lastTake = 0; nights = 0; seenDay = -1; top = true; fans = 9; till = 0; on = false; }
void save(ByteW &w) { w.put((uint8_t)tonight); w.put((int8_t)last); w.put((uint8_t)top); w.put(fans); w.put(till); w.put(lastN); w.put(lastTake); w.put(nights); w.put(seenDay); }
void load(ByteR &r) { reset(); const int a = r.get<uint8_t>(), l = r.get<int8_t>(), p = r.get<uint8_t>(); const float f = r.get<float>(); const int q = r.get<int>(), n = r.get<int>(), k = r.get<int>(), g = r.get<int>(), d = r.get<int>(); if (!r.ok || a >= NACT || l >= NACT || !(f >= 4 && f <= 64)) return; tonight = a; last = l; top = p; fans = f; till = q; lastN = n; lastTake = k; nights = g; seenDay = d; }
bool debug(const char *s) {
    int a; if (!strcmp(s, "goto office")) { float x, z; if (spot(x, z)) debugTeleport(x, z + 0.4f); return true; } if (sscanf(s, "clubact %d", &a) == 1) { tonight = sel = a % NACT; return true; } if (sscanf(s, "clubnight %d", &a) == 1) { for (int i = 0; i < a; i++) morning(); return true; } if (sscanf(s, "clubpour %d", &a) == 1) { top = a; return true; }
    if (!strcmp(s, "clubstat")) { printf("CLUB act %d last %d people %d take %d till %d fans %.1f nights %d\n", tonight, last, lastN, lastTake, till, fans, nights); return true; } return false;
}
}
