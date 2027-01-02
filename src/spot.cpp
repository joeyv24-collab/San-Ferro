// The girls notice things. Whoever's with you sees the safe, the camera, the note with the code on it, the door with no sign, and says so in her own way;
// there's an arrow on it for a few seconds and she points at it. The first few times the button's there too, in small: it's the friendliest way to be taught anything.
// Some of it's an idea: D-PAD RIGHT and you're on your way there. And when nothing's happening they talk, like people in a car do. The words are in spotlines.inc.
#include "act.h"
#include "hud.h"
#include "audio.h"
#include "cast.h"
#include "taxi.h"
#include "town.h"
#include "texts.h"
#include "walkin.h"
#include "spot.h"
namespace spot {
#include "spotlines.inc"
bool tips = true, chats = true;
static uint8_t heard[64] = {}; static uint64_t sights = 0; static uint32_t talked = 0; static float wait_[NK] = {};   // how often she's said each; which sights and talks are used up; how long till she'd say it again
static const char *line = 0, *how_ = 0; static int who_ = -1; static float lt = 0, dur = 0, quiet = 30, calm = 0, seenT = 0, arrowT = 0; static V3 at_; static const Talk *talk = 0; static int ti = 0;
static float offerT = 0; static V3 offer_; static int key_ = -1, asked = -1; static struct { int k; float x, z, t; } done_[16] = {}; static int dn = 0;
static bool live = true, force = false;
static const RGB FUR = rgb(226, 196, 150);
static float readTime(const char *s) { return 1.5f + strlen(s) * 0.042f; }
static const char *nameOf(int w) { return w == 9 ? "KIRBY" : crew::name(w); } static RGB colorOf(int w) { return w == 9 ? FUR : crew::color(w); }
static void speak(int who, const char *text, const char *how) { who_ = who; line = text; how_ = how; lt = 0; dur = readTime(text) + (how && *how ? 1.3f : 0); quiet = 0; if (getenv("SF_LOG")) printf("SPOT %.0f %s: %s [%s]\n", day * 1440.0 + minutes, nameOf(who), text, how ? how : ""); }
static bool had(int k, V3 p) { for (auto &d : done_) if (d.t > 0 && d.k == k && act::dist(d.x, d.z, p.x, p.z) < 4) return true; return false; }
static int speaker(bool cat) { const int i = crew::nearestTo(P.x, P.z, P.car >= 0 ? 6.f : 20.f); return i >= 0 ? i : cat && kirby::out() && P.car < 0 ? 9 : -1; }

// ---------------------------------------------------------------- what there is to notice, right now. True: and here's where it is
static rob::Look L; static int carIdx = -1;
static bool nearCar(float r, V3 &p, bool (*want)(const Car &)) { bool any = false; for (size_t i = 0; i < cars.size(); i++) { const Car &c = cars[i]; if (c.wrecked || c.driven || c.hasDriver || c.ai || c.personal >= 0 || c.burnT > 0 || !want(c)) continue; const float d = act::dist(c.x, c.z, P.x, P.z); if (d < r) { r = d; p = {c.x, c.y + 3, c.z}; carIdx = (int)i; any = true; } } return any; }
static bool notice(int k, V3 &p) {
    const bool foot = P.car < 0, drive = !foot && !P.passenger, hot = police::stars() > 0, in = L.near && L.inside; p = {P.x, P.y + 3, P.z}; if (k <= K_LEFT && k != K_BACK && !in) return false;
    switch (k) {
    case K_CAM: return L.cam && !rob::maskOn && !L.filmed && rob::point(rob::PT_CAM, 0, p);
    case K_SAFE: return !L.cracking && !L.atSafe && L.arm < 0 && story::open(story::U_ROB) && rob::point(rob::PT_SAFE, 0, p);
    case K_NOTE: return rob::point(rob::PT_NOTE, 0, p) && act::dist(p.x, p.z, P.x, P.z) < 15 && act::dist(p.x, p.z, P.x, P.z) > 1.6f;
    case K_TAPE: return L.filmed && !L.tapes && rob::point(rob::PT_DESK, 0, p) && rob::layout(L.store).back && (L.eta < 0 || L.eta > 14);
    case K_ALARM: return L.arm > 0 && rob::point(rob::PT_ALARM, 0, p);
    case K_BACK: return foot && L.near && !L.inside && !L.robbing && !hot && L.eta < 0 && story::open(story::U_SNEAK) && rob::point(rob::PT_BACK, 0, p) && act::dist(p.x, p.z, P.x, P.z) < 34;
    case K_GUARD: return !L.robbing && rob::point(rob::PT_GUARD, 0, p);
    case K_VAULT: return rob::point(rob::PT_VAULT, 0, p) && p.y > 0;
    case K_HOSTAGE: return L.robbing && !L.hostage && (hot || (L.eta > 0 && L.eta < 16)) && rob::point(rob::PT_HOSTAGE, 0, p);
    case K_LATE: return L.eta > 0 && L.eta < 10 && rob::point(rob::PT_DOOR, 0, p);
    case K_LEFT: return L.till == 1 && seenT > 5 && rob::point(rob::PT_TILL, 0, p) && act::dist(p.x, p.z, P.x, P.z) > 3.5f;
    case K_DEN: return !hot && gangs::den(P.x, P.z, foot ? 38.f : 55.f, p);
    case K_DENSAFE: return foot && !gangs::drilling() && gangs::safeAt(p) && act::dist(p.x, p.z, P.x, P.z) > 2;
    case K_DUMP: return foot && !hot && !in && extras::find(0, 11, p);
    case K_PKG: return !hot && extras::find(1, foot ? 26.f : 32.f, p);
    case K_RAMP: { if (!drive || hot || !extras::find(2, 75, p)) return false; const Car &c = cars[P.car]; return carSpeed(c) > 9 && (p.x - c.x) * sinf(c.h) + (p.z - c.z) * cosf(c.h) > 14; }
    case K_VAN: return !hot && !heists::jacked() && heists::loaded(60, p);
    case K_DEALER: { if (hot || !story::open(story::U_DEAL)) return false; const int d = econ::nearDealer(P.x, P.z, foot ? 24.f : 34.f); if (d < 0 || econ::dealers[d].found) return false; p = {econ::dealers[d].x, world::height(econ::dealers[d].x, econ::dealers[d].z) + 3.4f, econ::dealers[d].z}; return true; }
    case K_SELL: { if (hot || econ::mine().empty() || !story::open(story::U_DEAL)) return false; const int d = econ::nearDealer(P.x, P.z, 30); if (d < 0 || !econ::dealers[d].found) return false; p = {econ::dealers[d].x, world::height(econ::dealers[d].x, econ::dealers[d].z) + 3.4f, econ::dealers[d].z}; for (int r = 0; r < 6; r++) { const int g = econ::tradeGood(r); if (econ::have(g) > 2 && econ::buyPrice(d, g) > econ::GOODS[g].base * 1.35f) return true; } return false; }
    case K_ATM: { float x, z; if (!foot || hot || money < 2500 || !wallet::nearestATM(P.x, P.z, x, z) || act::dist(x, z, P.x, P.z) > 17) return false; p = {x, world::height(x, z) + 3, z}; return true; }
    case K_CAR: return foot && !hot && !in && nearCar(17, p, [](const Car &c) { return c.type == CAR_FEROCE || c.type == CAR_RAGAZZA || c.type == CAR_THUNDER || c.type == CAR_SUAVE || c.type == CAR_DAYDREAM || c.type == CAR_SOFA; });
    case K_COPCAR: return foot && !hot && !in && story::open(story::U_COP) && nearCar(19, p, [](const Car &c) { return c.type == CAR_CRUISER; });
    case K_SPRAY: { if (!drive || !hot || police::seen() || !police::idMatch(police::ID_CAR)) return false; float b = 520; bool any = false; for (auto &s : prop::sprays) { const float d = act::dist(s.x, s.z, P.x, P.z); if (d < b) { b = d; p = {s.x, world::height(s.x, s.z) + 4, s.z}; any = true; } } return any; }
    case K_HAT: return foot && hot && !police::seen() && police::idMatch(police::ID_LOOK) && !rob::maskOn && biz::hatsOwned() > 0;
    case K_MASK: return foot && rob::maskOn && !L.robbing && !hot && !in && calm > 9;
    case K_STARE: return !hot && !rob::active() && police::suspicion() > 0.12f;
    case K_SMOKE: return drive && !cars[P.car].wrecked && cars[P.car].health < 32;
    case K_HURT: return P.health > 0 && P.health < 32 && !hot && calm > 3;
    case K_AMMO: { const int w = weapons::inv.cur; return foot && weapons::isGun(w) && weapons::inv.ammo[w] > 0 && weapons::inv.ammo[w] < (w == weapons::W_SHOTGUN ? 5 : w == weapons::W_MAGNUM ? 6 : 13); }
    case K_LOOT: return !hot && !rob::active() && calm > 25 && econ::valueCarried() > 3000;
    case K_MARKED: { if (hot || rob::active() || calm < 12) return false; for (auto &b : econ::mine()) if (b.marked > 0) return true; return false; }
    case K_BAG: { float x, z; if (const uint32_t b = foot ? bags::nearest(P.x, P.z, 24, 1.5f) : 0) if (bags::spot(b, x, z) && act::dist(x, z, P.x, P.z) > 2.5f) { p = {x, world::height(x, z) + 2.4f, z}; return true; } return false; }
    case K_SALE: { int c; return !hot && biz::forSale(foot ? 20.f : 26.f, p, c) && wallet::total() >= c; }
    case K_RACE: return drive && !hot && story::open(story::U_RACE) && extras::find(3, 48, p);
    case K_RAMPAGE: return foot && !hot && extras::find(4, 22, p);
    case K_STORE: case K_JEWEL: case K_BANK: {
        if (foot || hot || (drive && ui::waypoint) || L.near || !story::open(story::U_ROB) || calm < 14 || !econ::mine().empty()) return false; const int i = rob::passing(P.x, P.z, 74); if (i < 0) return false; const int t = rob::layout(i).type; if (k != (t == rob::JEWEL ? K_JEWEL : t == rob::BANK ? K_BANK : t == rob::PAWN ? NK : K_STORE)) return false; if (t == rob::BANK && !story::open(story::U_BANK)) return false; float h; rob::frontRoad(i, p.x, p.z, h); p.y = world::height(p.x, p.z) + 4; return true; }
    }
    return false;
}
// most pressing first
static const int ORDER[NK] = {K_ALARM, K_LATE, K_LEFT, K_VAULT, K_HOSTAGE, K_CAM, K_NOTE, K_DENSAFE, K_SAFE, K_TAPE, K_GUARD, K_SPRAY, K_HAT, K_SMOKE, K_STARE, K_BAG, K_BACK, K_PKG, K_DEN, K_SELL, K_VAN, K_RAMP, K_COPCAR, K_CAR, K_DUMP, K_ATM, K_DEALER, K_RACE, K_RAMPAGE, K_HURT, K_AMMO, K_MASK, K_MARKED, K_LOOT, K_SALE, K_BANK, K_JEWEL, K_STORE};
static bool say(int k, V3 p, int who) {
    const Tip &t = TIPS_[k]; const int n = heard[k]; if (who == 9) { audio::cat(3, P.x, P.z); } speak(who, who == 9 ? "Mrrp." : t.say[who][n == 0 ? 0 : n == 1 ? 1 : rand() & 1], n < 3 ? t.how : 0); if (heard[k] < 250) heard[k]++;
    wait_[k] = t.gap * (1 + 0.35f * std::min(n, 8)); key_ = k; at_ = p; arrowT = fabsf(p.x - P.x) + fabsf(p.z - P.z) > 1 ? dur + 1.6f : 0; done_[dn++ & 15] = {k, p.x, p.z, k <= K_LEFT || k == K_DENSAFE ? 240.f : 900.f}; if (t.flags & PITCH) { offer_ = p; offerT = dur + 2.5f; } if (arrowT > 0 && who < 9) crew::pointAt(who, p.x, p.z); return true;
}
static bool look(int who) {
    const bool job = story::active(); for (int k : ORDER) {
        const Tip &t = TIPS_[k]; if (wait_[k] > 0 || (job && !(t.flags & JOB)) || (who == 9 && !(t.flags & CAT))) continue; if (!(t.flags & NOW) && quiet < (rob::active() || L.inside ? 4.5f : k >= K_STORE ? 40.f : heard[k] < 2 ? 9.f : 16.f)) continue;
        V3 p; if (!notice(k, p) || had(k, p)) continue; return say(k, p, who);
    }
    return false;
}
static int stage() { return story::apart() ? 4 : story::howFar(); }
static bool sight() {
    if (quiet < 16 || police::stars() > 0 || story::active()) return false; for (auto &s : town::sites()) { if (s.kind >= 64 || (sights >> s.kind & 1)) continue; const float r = std::max(s.hw, s.hd) + (P.car >= 0 ? 34.f : 20.f); if (fabsf(s.x - P.x) > r || fabsf(s.z - P.z) > r) continue;
        int n = 0; const Sight *pick = 0; for (auto &q : SIGHTS) if (q.kind == s.kind && crew::partner(q.who) && (crew::inYourCar(q.who) || (P.car < 0 && crew::nearestTo(P.x, P.z, 20) >= 0 && act::dist(crew::where(q.who).x, crew::where(q.who).z, P.x, P.z) < 20)) && rand() % ++n == 0) pick = &q; if (!pick) continue;
        sights |= 1ull << s.kind; speak(pick->who, pick->text, 0); key_ = -1; if (P.car < 0) crew::pointAt(pick->who, s.x, s.z); return true; }
    return false;
}
static bool natter() {   // on the way somewhere, and nobody's shooting
    if (!chats || quiet < 48 || calm < 20 || police::stars() > 0 || story::active() || rob::active() || L.inside || (P.car >= 0 && fabsf(carSpeed(cars[P.car])) < 4) || (P.car < 0 && P.speed < 1)) return false; int here = 1 << econ::who; for (int i = 0; i < econ::CREW; i++) if (crew::inYourCar(i) || (P.car < 0 && crew::partner(i) && act::dist(crew::where(i).x, crew::where(i).z, P.x, P.z) < 9)) here |= 1 << i; if (here == 1 << econ::who) return false;
    const int ch = stage(); int n = 0, pick = -1; for (int pass = 0; pass < 2 && pick < 0; pass++) for (int i = 0; i < NTALK; i++) { const Talk &t = TALKS[i]; if ((talked >> i & 1) || (t.need & here) != t.need || (pass == 0 ? t.from < 1 : t.from > 0) || (ch == 4 ? t.from != 4 && (t.need & 3) == 3 : t.from == 4) || ch < t.from || ch > t.to) continue; if (rand() % ++n == 0) pick = i; }   // the ones about now come before the ones about nothing
    if (pick < 0) { int left = 0; for (int i = 0; i < NTALK; i++) left += !(talked >> i & 1) && TALKS[i].from != 4 && TALKS[i].to > 3; if (left < 3) talked = 0; quiet = 20; return false; }
    talked |= 1u << pick; talk = &TALKS[pick]; ti = 0; speak(talk->l[0].who, talk->l[0].text, 0); key_ = -1; return true;
}
static void hush() { line = 0; talk = 0; arrowT = 0; offerT = 0; }
bool talking() { return line || talk; }
void update(float dt) {
    for (float &w : wait_) if (w > 0) w -= dt; for (auto &d : done_) if (d.t > 0) d.t -= dt; if (arrowT > 0) arrowT -= dt; if (offerT > 0) offerT -= dt; if (!line) quiet += dt;
    static float hp = 100; const bool trouble = police::stars() > 0 || P.health < hp - 0.5f || P.aimT > 0 || rob::active(); hp = P.health; calm = trouble ? 0 : calm + dt;
    const bool shut = !playing() || walkin::on() || story::speaking() || story::talking() || comic::active() || taxi::riding() || P.downT > 0 || story::asCat() || story::upHigh() || pit::on() || extras::busy() || act::modal() || ui::active();
    if (shut) { if (line) hush(); quiet = std::min(quiet, story::active() ? 5.f : 12.f); return; }
    if (line) { lt += dt; if (lt > dur) { line = 0; if (talk) { if (++ti >= 6 || !talk->l[ti].text || talk->l[ti].who < 0) talk = 0; else speak(talk->l[ti].who, talk->l[ti].text, 0); } } else if (talk && calm < 0.01f) hush(); }
    static float tick = 0; if ((tick -= dt) > 0) return; tick = 0.2f; if (!live && !force) return; rob::look(L); static int st = -1; if (L.store != st || !L.inside) { st = L.store; seenT = 0; } seenT += 0.2f;
    if (line && !(key_ >= 0 ? L.arm > 0 && key_ != K_ALARM && lt > 1 : talk != 0 || lt > 1)) return;   // something worth interrupting for
    const int who = speaker(true); if (who < 0) return; if (tips && !guide::on() && (!tutorial::cardUp() || L.inside) && look(who)) { talk = 0; return; } if (line || tutorial::cardUp()) return; if (who < 9 && chats && sight()) return; if (who < 9) natter();
}
bool offering() { return offerT > 0; }
bool accept() {   // D-PAD RIGHT, while it's still a good idea
    if (offerT <= 0) return false; offerT = 0; ui::waypoint = true; ui::wpX = offer_.x; ui::wpZ = offer_.z; audio::waypoint(0); static const char *YES[3][2] = {{"Right. Okay. Bags.", "That was supposed to be a joke."}, {"YES! Yes yes yes!", "I'll get my WHISPERING SHOES!"}, {"That's my girl.", "I'll fix my face."}}; const int w = who_ >= 0 && who_ < 3 ? who_ : crew::nearestTo(P.x, P.z, 20); arrowT = 0; if (w >= 0 && w < 3) speak(w, YES[w][rand() & 1], 0); return true;
}
void drawWorld(float t) { if (arrowT <= 0 || !playing() || !act::visible(at_.x, at_.z, 160)) return; const RGB c = colorOf(who_ >= 0 ? who_ : 0); act::ring(at_.x, at_.z, 1.5f + 0.2f * sinf(t * 5), c, (uint8_t)(200 * clampf(arrowT, 0, 1))); }
void hud() { if (arrowT > 0 && playing() && !walkin::on() && act::visible(at_.x, at_.z, 120)) guide::arrow(at_, colorOf(who_ >= 0 ? who_ : 0), arrowT * 1.3f); if (!line || story::speaking()) return; const float in = clampf(lt / 0.14f, 0, 1) * clampf((dur - lt) / 0.12f + 0.2f, 0, 1); story::strip(nameOf(who_), colorOf(who_), line, how_, in); }
void autoStart(bool on) { live = on; }
void reset() { memset(heard, 0, sizeof heard); sights = 0; talked = 0; hush(); quiet = 20; for (float &w : wait_) w = 0; for (auto &d : done_) d.t = 0; }
void save(ByteW &w) { w.put((uint8_t)((tips ? 0 : 1) | (chats ? 0 : 2))); w.put(sights); w.put(talked); w.put((uint8_t)NK); for (int i = 0; i < NK; i++) w.put(heard[i]); }
void load(ByteR &r) { reset(); const uint8_t f = r.get<uint8_t>(); const uint64_t s = r.get<uint64_t>(); const uint32_t t = r.get<uint32_t>(); const int n = r.get<uint8_t>(); if (!r.ok) return; tips = !(f & 1); chats = !(f & 2); sights = s; talked = t; for (int i = 0; i < n; i++) { const uint8_t v = r.get<uint8_t>(); if (r.ok && i < NK) heard[i] = v; } }
bool debug(const char *s) {
    int a, b; if (sscanf(s, "spots %d", &a) == 1) { force = a; return true; } if (!strcmp(s, "spotstat")) { printf("SPOT key %d quiet %.1f calm %.1f line %s offer %.1f heard", key_, quiet, calm, line ? line : "-", offerT); for (int i = 0; i < NK; i++) printf(" %d", heard[i]); printf(" talked %x sights %llx\n", talked, (unsigned long long)sights); return true; }
    if (sscanf(s, "spotsay %d %d", &a, &b) == 2 && a >= 0 && a < NK) { heard[a] = 0; say(a, {P.x + 4, P.y + 3, P.z}, b); return true; } if (sscanf(s, "spottalk %d", &a) == 1) { talk = &TALKS[a % NTALK]; ti = 0; speak(talk->l[0].who, talk->l[0].text, 0); return true; } if (!strcmp(s, "spotnow")) { quiet = 99; calm = 99; for (float &w : wait_) w = 0; for (auto &d : done_) d.t = 0; return true; } if (!strcmp(s, "spotyes")) { printf("ACCEPT %d\n", accept()); return true; } return false;
}
}
