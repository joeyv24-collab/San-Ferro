// Everything you swing, throw or set light to. The sword is the point of it: at a sprint it's one long run through a crowd, left, right, left, right,
// without ever breaking step; standing still it's two cuts and a full turn that clears a circle. Get somebody every few seconds and the count climbs,
// your breath comes back, and past ten you're faster than they are. Also here: bottles, grenades, rockets, fire, and who's caught in it.
#include "wham.h"
#include "act.h"
#include "web.h"
#include "hud.h"
#include "audio.h"

namespace arms {
using namespace weapons;
static float rnd() { return (rand() & 1023) / 1023.f; }
// ---------------------------------------------------------------- the things themselves
struct Swing { const char *clip; float len, from, to, t0, t1; };          // degrees off straight ahead (+ is her left): where the edge starts, where it ends, and when
struct Blade { float reach, dmg, fling, up, car, stop; bool sharp, heavy; int n, air, hit; Swing s[3]; RGB c; };   // stop: how long the world holds its breath
static const Blade KAT = {4.1f, 95, 5.0f, 2.4f, 9, 0.045f, true, false, 3, 0, 1, {{"KatA", 0.25f, -112, 118, 0.055f, 0.165f}, {"KatB", 0.25f, 112, -108, 0.050f, 0.155f}, {"KatC", 0.48f, -40, 392, 0.100f, 0.360f}}, {206, 232, 255}},
    BAT = {3.7f, 46, 9.5f, 4.6f, 26, 0.075f, false, true, 3, 6, 3, {{"BatA", 0.42f, -118, 124, 0.120f, 0.260f}, {"BatB", 0.40f, 118, -112, 0.090f, 0.230f}, {"BatC", 0.60f, -100, 110, 0.170f, 0.340f}}, {255, 226, 178}},
    MACH = {3.4f, 62, 4.2f, 2.2f, 10, 0.045f, true, false, 2, 0, 1, {{"ChopA", 0.27f, -62, 74, 0.070f, 0.170f}, {"ChopB", 0.27f, 74, -78, 0.050f, 0.160f}}, {226, 240, 236}},
    GOLF = {3.8f, 58, 8.5f, 12.5f, 22, 0.085f, false, true, 1, 6, 5, {{"Golf", 0.78f, -96, 104, 0.200f, 0.360f}}, {236, 240, 255}},
    BREAD = {3.3f, 9, 6.0f, 3.6f, 1, 0.040f, false, false, 2, 6, 4, {{"ChopA", 0.27f, -62, 74, 0.070f, 0.170f}, {"ChopB", 0.27f, 74, -78, 0.050f, 0.160f}}, {255, 226, 170}};
static const Blade *blade(int w) { return w == W_KATANA ? &KAT : w == W_BAT ? &BAT : w == W_MACHETE ? &MACH : w == W_GOLF ? &GOLF : w == W_BREAD ? &BREAD : 0; }
static const float DEG = PI / 180;

struct Arc { float t, len, from, to, t0, t1, reach, h; RGB c; bool fierce; const Player *who = 0; }; static std::vector<Arc> arcs;   // the sweep of it, drawn in the air
static float swingT = 0, sinceT = 0, chainT = 0, guard = 0, sawT = 0, sawHit = 0, spreeT = 0, flash = 0, paidT = 0, lobT = -1, lobRel = -1, frenzy = 0, best_ = 0; static int step = 0, swingId = 0, count = 0, paid = 0, best = 0, paidN = 0, lastSide = 1, rank_ = 0; static bool queued = false, struck = false, biting = false, first = false; static const Blade *cur = 0; static const Swing *sw = 0;
static float lobX = 0, lobZ = 0; static int lobW = 0; static bool aiming = false;
bool ready() { return guard > 0; } bool sawing() { return sawT > 0 && biting; } int side() { return lastSide; } int spree() { return count; } int bestSpree() { return best; }
void reset() { arcs.clear(); swingT = chainT = guard = sawT = spreeT = 0; count = 0; frenzy = 0; lobT = lobRel = -1; aiming = false; cur = 0; sw = 0; }

// ---------------------------------------------------------------- the count
static const struct { int n; const char *s; } RANKS[] = {{3, "WARMING UP"}, {6, "LUNCH RUSH"}, {10, "DELI COUNTER"}, {15, "SUSHI GRADE"}, {22, "HEALTH CODE VIOLATION"}, {30, "NOW SERVING EVERYBODY"}, {42, "SOMEBODY STOP HER"}, {60, "SEEK HELP"}, {85, "THE CITY WILL WRITE SONGS"}};
static const int NR = sizeof RANKS / sizeof RANKS[0]; static const float HOLD = 5.0f;
static void add(int n) {
    if (n <= 0) return; count += n; spreeT = HOLD; flash = 1; act::breath(0.10f * n); for (int i = rank_; i < NR; i++) if (count >= RANKS[i].n) { rank_ = i + 1; audio::ui(i > 2 ? 1 : 0); }
    if (count >= 10) frenzy = HOLD;
}
void onDown(float, float) { add(1); }
static void cashIn() {
    paidN = count; paid = count >= 5 ? count * 10 + count * count : 0; if (paid > 6000) paid = 6000; if (paid) { ledger::tag(ledger::OTHER); wallet::earn(paid); audio::ui(1); } paidT = count >= 5 ? 3.0f : 0; if (count > best) { if (best >= 5 && count >= 8) { char b[48]; snprintf(b, sizeof b, "BEST SPREE YET: %d", count); showPopup(b); } best = count; } count = rank_ = 0;
}
float topSpeed(float want) {   // heavier things slow you down while they're working; a long enough run speeds you up
    const int w = inv.cur; if (w == W_SAW && sawT > 0) want = std::min(want, biting ? 6.4f : 9.4f); if (w == W_MINIGUN && P.aimT > 0) want = std::min(want, 3.6f); if (w == W_ROCKET && P.aimT > 0) want = std::min(want, 5.0f);
    if (sw && !P.car && 0) want = 0; if (frenzy > 0 && want > 9) want *= 1.12f; return want;
}

// ---------------------------------------------------------------- a swing
static void things(float reach, float dmg, float carDmg, const Blade *b) {   // cars, shop counters and whatever else is in the way
    for (auto &c : cars) {
        if (c.wrecked || c.type == CAR_TRAM) continue; const float dx = c.x - P.x, dz = c.z - P.z; if (dx * dx + dz * dz > 60) continue; float cc[2][2], r; carCircles(c, cc, r);
        for (auto &k : cc) { const float ex = k[0] - P.x, ez = k[1] - P.z, d = sqrtf(ex * ex + ez * ez) + 1e-3f; if (d - r > reach - 0.9f || fabsf(wrapAngle(atan2f(ex, ez) - P.h)) > 0.9f) continue; const float q = std::max(0.5f, d - r), wx = P.x + ex / d * q, wz = P.z + ez / d * q; const V3 at = {wx, c.y + 0.9f, wz}; damageCar(c, carDmg); addDent(c, wx, wz, b && b->heavy ? 9.f : 4.f); c.gunT = 4; fx::sparks(at); if (b) wham::hit(at, -ex / d, -ez / d, b->heavy ? 0.85f : 0.5f, wham::METAL); rockCar(c, ex, ez, b && b->heavy ? 0.09f : 0.03f); audio::blade(2, wx, wz, b && b->heavy ? 0.72f : 1); if (c.cop) police::crime(1, 0.3f, c.x, c.z, false); else if (!c.hasDriver && !c.driven && c.alarmT <= 0 && c.personal < 0) c.alarmT = 6; shakeCamera(0.05f); break; }
    }
    if (b && b->sharp) rob::shotAt(P.x, P.z, P.y + 1.8f, P.h, reach + 0.4f, dmg); else rob::punchAt(P.x, P.z, P.h);
}
static void land(bool run) {   // every frame the edge is moving: whoever's come into it since
    const Blade &b = *cur; const bool whole = fabsf(sw->to - sw->from) > 300, big = step == 2 && b.n == 3; peds::Blow q; q.reach = b.reach + (run ? 0.35f : 0); q.arc = whole ? 7.f : (fabsf(sw->to - sw->from) * 0.5f + 8) * DEG; q.dmg = b.dmg * (big ? 1.5f : 1) * (frenzy > 0 && b.sharp ? 1.6f : 1); q.fling = b.fling * (big ? 1.35f : 1); q.up = b.up * (big ? 1.6f : 1); q.side = (float)lastSide; q.sharp = b.sharp; q.heavy = b.heavy || big; q.id = swingId;
    const peds::Hurt h = peds::hack(P.x, P.z, P.h, q); if (!struck) { struck = true; things(b.reach, b.dmg, b.car, &b); }
    if (h.blocked) { audio::blade(2, P.x, P.z); shakeCamera(0.10f); } if (h.n <= h.blocked) return; audio::blade(b.hit, P.x, P.z, big ? 0.88f : 1); add(h.dead + h.floored); wham::floored(h.dead + h.floored); wham::kick(sinf(P.h), cosf(P.h), (run ? 0.15f : 0.28f) + (b.heavy || big ? 0.30f : 0)); if (!first) { first = true; hitPause(run ? b.stop * 0.6f : big ? b.stop * 1.7f : b.stop); } shakeCamera(std::min(0.30f, (run ? 0.05f : 0.09f) + 0.05f * (h.dead + h.floored)));
}
void melee(const Input &in, float dt, bool down, bool rolling, float mag, float want, bool steer) {
    const int w = inv.cur; if (w == W_SAW) {   // held, not swung
        const bool go = (in.held & B_R) && !down && !rolling; sawT = 0.2f; biting = go; guard = go ? 1.f : guard; audio::saw(go); if (!go) return; if (P.speed > 6) guard = 1;
        if ((sawHit -= dt) <= 0) { sawHit = 0.11f; peds::Blow q = {3.4f, 0.62f, 26, 2.6f, 1.6f, 0, true, true, ++swingId}; const peds::Hurt h = peds::hack(P.x, P.z, P.h, q); add(h.dead); if (h.n) { audio::blade(1, P.x, P.z, 0.7f); shakeCamera(0.07f); } static int k = 0; if (++k % 3 == 0) things(3.2f, 26, 7, 0); if (k & 1) fx::dust({P.x - sinf(P.h) * 0.3f + cosf(P.h) * -0.6f, P.y + 1.9f, P.z - cosf(P.h) * 0.3f}); shakeCamera(0.03f); }
        return;
    }
    const Blade *b = blade(w); if (!b) return; if ((in.pressed & B_R) && !down && !rolling) queued = true; if (down || rolling) { queued = false; sw = 0; swingT = 0; } const bool run = mag > 0.72f;
    if (sw && cur == b) { sinceT += dt; if (sinceT >= sw->t0 && sinceT - dt <= sw->t1) land(run); if (sinceT > sw->t1 + 0.02f) sw = 0; }
    if (swingT > 0) { swingT -= dt; if (!run && sinceT < 0.2f) P.speed = std::min(P.speed, 2.2f); } chainT -= dt;
    if (swingT > 0 || down || rolling || !(queued || (in.held & B_R))) return;
    // running: over and back, over and back. On her feet: the whole combination
    queued = false; cur = b; step = chainT > 0 ? step + 1 : 0; if (run && b->n == 3) step &= 1; else step %= b->n; if (b->n == 3 && run && w == W_KATANA && step == 0 && chainT <= 0) step = 0;
    sw = &b->s[step]; swingT = sw->len; sinceT = 0; chainT = sw->len + 0.42f; guard = 1.7f; struck = first = false; swingId++; lastSide = sw->to > sw->from ? 1 : -1; bodyClip(P, sw->clip, !run); audio::blade(b->air, P.x, P.z, step == 2 ? 0.84f : 1);
    const int t = peds::punchTarget(P.x, P.z, steer ? want : P.h, steer, run ? 7.5f : 5.2f);   // lean the run towards whoever's nearest, or step up to them
    if (t >= 0) { const Ped &q = peds::list[t]; const float dx = q.x - P.x, dz = q.z - P.z, d = sqrtf(dx * dx + dz * dz) + 1e-4f, reach = b->reach - 1.6f, tt = std::max(0.08f, sw->t0 + 0.03f); const float v = clampf((d - reach) / tt - (run ? P.speed * 0.8f : 0), 0, run ? 9.f : 13.f); if (!run || fabsf(wrapAngle(atan2f(dx, dz) - P.h)) < 1.1f) P.h = atan2f(dx, dz); P.lungeX = dx / d * v; P.lungeZ = dz / d * v; P.lungeT = tt; }
    else if (!run) { const float v = step == 2 ? 3.4f : 2.2f; P.lungeX = sinf(P.h) * v; P.lungeZ = cosf(P.h) * v; P.lungeT = sw->t0 + 0.04f; }
    if (w == W_BREAD && rand() % 40 == 0) showPopup("BAKED TUESDAY. STILL SOLID");
    arcs.push_back({0, sw->t1 + 0.13f, sw->from * DEG, sw->to * DEG, sw->t0, sw->t1, b->reach, P.h, frenzy > 0 && b->sharp ? RGB{255, 120, 120} : w == W_KATANA && web::goldBlade ? RGB{255, 214, 90} : b->c, step == 2});
}
// a sister's swing: the same blades, the same clips, none of your score
float bladeReach(int w) { const Blade *b = blade(w); return b ? b->reach : 0; }
bool mate(Player &p, int w, Mate &m, float dt, bool go) {
    const Blade *b = blade(w); if (!b) return false; m.chain -= dt; bool hit = false;
    if (m.on) {
        m.t += dt; const Swing &q = b->s[m.step % b->n]; if (!m.hit && m.t >= q.t0 + (q.t1 - q.t0) * 0.45f) {
            m.hit = true; const bool whole = fabsf(q.to - q.from) > 300, big = m.step == 2; peds::Blow k; k.reach = b->reach + 0.3f; k.arc = whole ? 7.f : (fabsf(q.to - q.from) * 0.5f + 12) * DEG; k.dmg = b->dmg * (story::upHigh() ? 0.24f : 0.8f); /* it's your big finish, not theirs */ k.fling = b->fling; k.up = b->up; k.side = q.to > q.from ? 1.f : -1.f; k.sharp = b->sharp; k.heavy = b->heavy || big; k.id = ++swingId;
            const peds::Hurt h = peds::hack(p.x, p.z, p.h, k); if (h.n) { audio::blade(h.blocked ? 2 : b->hit, p.x, p.z, 1.05f); hit = true; }
        }
        if (m.t >= q.len) m.on = false;
    }
    if (go && !m.on) {
        m.step = m.chain > 0 ? (m.step + 1) % b->n : 0; const Swing &q = b->s[m.step]; m.on = true; m.hit = false; m.t = 0; m.chain = q.len + 0.6f; bodyClip(p, q.clip, p.speed < 3); audio::blade(b->air, p.x, p.z, 1.06f);
        arcs.push_back({0, q.t1 + 0.13f, q.from * DEG, q.to * DEG, q.t0, q.t1, b->reach, p.h, b->c, m.step == 2, &p});
    }
    return hit;
}
// A gun going off at you with the sword on the move: it goes back
bool parry(float x, float z) { if (inv.cur != W_KATANA || swingT <= 0 || P.downT > 0 || fabsf(wrapAngle(atan2f(x - P.x, z - P.z) - P.h)) > 1.35f) return false; static int told = 0; if (told < 2) { told++; showPopup("SENT IT BACK"); } return true; }

// ---------------------------------------------------------------- in the air
struct Shot { V3 p, v; int w, by; float t, fuse, spin; uint32_t own; bool rest; float tx, tz; }; static std::vector<Shot> shots;
struct Fire { float x, z, r, t, max, acc; int by; }; static std::vector<Fire> fires;
bool burning(float x, float z, float r) { for (auto &f : fires) if ((f.x - x) * (f.x - x) + (f.z - z) * (f.z - z) < (f.r + r) * (f.r + r)) return true; return false; }
void ignite(float x, float z, float r, float secs, int by) { if (fires.size() >= 10) fires.erase(fires.begin()); fires.push_back({x, z, r, secs, secs, 0, by}); fx::scorch(x, z, r * 0.8f); peds::scare(x, z, 24); }
void toss(int w, V3 a, float tx, float tz, int by, float t) {
    const float dx = tx - a.x, dz = tz - a.z, d = sqrtf(dx * dx + dz * dz); if (t <= 0) t = 0.34f + d * 0.030f; const float g = 24, y1 = world::height(tx, tz) + 0.2f; Shot s; s.p = a; s.v = {dx / t, (y1 - a.y) / t + g * t * 0.5f, dz / t}; s.w = w; s.by = by; s.t = 0; s.fuse = w == W_GRENADE ? t + 0.75f : 9; s.spin = rnd() * 6; s.own = 0; s.rest = false; s.tx = tx; s.tz = tz; shots.push_back(s);
}
bool swat(float x, float z, float r, bool go) {
    if (!go) return false; bool any = false; for (auto &s : shots) { if (s.by == BY_PLAYER || s.rest || s.t < 0.1f || s.w == W_ROCKET) continue; if (hypotf(s.p.x - x, s.p.z - z) > r) continue; const float ox = s.p.x - s.v.x * s.t, oz = s.p.z - s.v.z * s.t; const V3 at = s.p; const int w = s.w; s = Shot(); { const float dx = ox - at.x, dz = oz - at.z, d = sqrtf(dx * dx + dz * dz), t = 0.34f + d * 0.030f, g = 24, y1 = world::height(ox, oz) + 0.2f; s.p = at; s.v = {dx / t, (y1 - at.y) / t + g * t * 0.5f, dz / t}; s.w = w; s.by = BY_PLAYER; s.t = 0; s.fuse = w == W_GRENADE ? t + 0.3f : 9; s.spin = 1; s.own = 0; s.rest = false; s.tx = ox; s.tz = oz; } fx::sparks(at); any = true; } return any;
}
void blast(V3 p, float r, float dmg, int by) {
    fx::explosion(p); shakeCamera(clampf(1.1f - hypotf(p.x - P.x, p.z - P.z) / 60, 0.1f, 0.8f)); int n = 0;
    for (auto &o : cars) { const float dx = o.x - p.x, dz = o.z - p.z, d = sqrtf(dx * dx + dz * dz); if (d < r) { damageCar(o, dmg * 0.75f * (1 - d / r) * CAR_TYPES[o.type].mass); addDent(o, p.x, p.z, 10); o.vx += dx / (d + 0.3f) * 5 / CAR_TYPES[o.type].mass; o.vz += dz / (d + 0.3f) * 5 / CAR_TYPES[o.type].mass; if (by == BY_PLAYER) { o.gunT = 4; if (o.cop) police::crime(2, 0.4f, o.x, o.z, false); } } }
    for (auto &q : peds::list) { if (q.state == PED_DEAD) continue; const float dx = q.x - p.x, dz = q.z - p.z, d = sqrtf(dx * dx + dz * dz); if (d > r) continue; const float k = 1 - d / r; q.roofY = 0; q.hp -= dmg * (0.35f + k); q.lastHp = q.hp; const float v = 5 + 8 * k; const bool dead = q.hp <= 0; peds::flingPed(q, dx / (d + 0.2f) * v, dz / (d + 0.2f) * v, 4 + 5 * k, dead); if (dead && by == BY_PLAYER) { n++; if (q.cop) police::crime(3, 1, q.x, q.z, false); else police::crime(1, 0.4f, q.x, q.z, true); } }
    if (by == BY_PLAYER) { add(n); gas::shot(p.x, p.z, dmg); police::crime(2, 0.5f, p.x, p.z, true); police::shotAt(p.x, p.z, 0, r, dmg); } peds::scare(p.x, p.z, 46); traffic::panic(p.x, p.z, 50);
    const float d = hypotf(P.x - p.x, P.z - p.z); if (P.car < 0) { if (d < r) hurtPlayer(std::min(80.f, dmg * 0.5f) * (1 - d / r), p.x, p.z, 8 * (1 - d / r)); } else if (d < r) shakeCamera(0.6f);
}
static void burst(const Shot &s) { audio::broke(s.p.x, s.p.z, 1); for (int i = 0; i < 5; i++) fx::fire({s.p.x + (rnd() - .5f) * 2, s.p.y + 0.3f, s.p.z + (rnd() - .5f) * 2}, 1.4f); ignite(s.p.x, s.p.z, s.by == BY_PLAYER ? 3.4f : 2.6f, s.by == BY_PLAYER ? 7.f : 4.5f, s.by); if (s.by == BY_PLAYER) police::crime(1, 0.3f, s.p.x, s.p.z, true); }
void special(int w, float x, float z, float y, float h, int by, uint32_t own) {
    const float dx = sinf(h), dz = cosf(h); if (w == W_ROCKET) { Shot s; s.p = {x + dx * 1.6f, y + 0.1f, z + dz * 1.6f}; s.v = {dx * 46, 0, dz * 46}; s.w = w; s.by = by; s.t = 0; s.fuse = 2.4f; s.spin = 0; s.own = own; s.rest = false; s.tx = s.tz = 0; shots.push_back(s); audio::shot(w, x, z); for (int i = 0; i < 4; i++) fx::smoke({x - dx * (1 + i * 0.5f), y, z - dz * (1 + i * 0.5f)}, 1.2f); fx::muzzle(s.p); peds::scare(x, z, 35); traffic::panic(x, z, 40); shakeCamera(0.35f); return; }
    audio::flame(); const float len = 10.5f; float reach = len; for (float t = 1; t < len; t += 0.8f) if (world::blocksShot(x + dx * t, z + dz * t, y - 0.4f)) { reach = t; break; }
    for (int i = 0; i < 2; i++) { const float a = h + (rnd() - .5f) * 0.30f, v = 17 + rnd() * 5; fx::jet({x + dx * 1.7f, y - 0.1f, z + dz * 1.7f}, {sinf(a) * v, 0.6f + rnd(), cosf(a) * v}, 0.42f * reach / len); }
    for (auto &p : peds::list) { if (p.state == PED_DEAD || p.state == PED_HELD || (p.foe == 3 && p.roofY > 0)) continue; const float ex = p.x - x, ez = p.z - z, d = sqrtf(ex * ex + ez * ez); if (d > reach || d < 0.2f || (ex * dx + ez * dz) / d < 0.93f || peds::blocks(p, ex / d, ez / d)) continue; if (p.fireT <= 0) p.cowerT = 0; p.fireT = 3.2f; p.burnBy = (uint8_t)by; p.hp -= 3; p.lastHp = p.hp; if (p.gang >= 0) { p.alert = true; gangs::provoke(p.gang); } }
    for (auto &c : cars) if (c.id != own && !c.wrecked) { const float ex = c.x - x, ez = c.z - z, d = sqrtf(ex * ex + ez * ez); if (d < reach + 1 && d > 0.5f && (ex * dx + ez * dz) / d > 0.88f) { damageCar(c, 2.6f * CAR_TYPES[c.type].mass); if (by == BY_PLAYER) c.gunT = 4; } }
    static float drip = 0; if ((drip += 1 / 16.f) > 0.5f) { drip = 0; if (!burning(x + dx * reach * 0.8f, z + dz * reach * 0.8f, -1)) ignite(x + dx * reach * 0.8f, z + dz * reach * 0.8f, 1.7f, 2.6f, by); }
    if (by == BY_PLAYER) { gas::shot(x + dx * reach, z + dz * reach, 8); rob::shotAt(x, z, y, h, reach, 6); } peds::scare(x, z, 24);
}

// ---------------------------------------------------------------- winding up. Hold R and a ring shows where it'll come down; the right stick moves it; let go
void lob(const Input &in, float dt, bool down, bool stick, float aimH, float aimMag) {
    const int w = inv.cur; aiming = false; if (lobRel >= 0) {   // it leaves her hand when her hand gets there
        if (down) { lobRel = -1; return; } lobRel += dt; P.aimT = 0; if (lobRel > 0.15f) { lobRel = -1; const float hx = sinf(P.h), hz = cosf(P.h); toss(lobW, {P.x + hx * 0.8f - hz * 0.4f, P.y + 3.0f, P.z + hz * 0.8f + hx * 0.4f}, lobX, lobZ, BY_PLAYER); inv.cool = 0.42f; inv.ammo[lobW]--; if (inv.ammo[lobW] <= 0) { showPopup("THAT WAS THE LAST ONE"); if (inv.cur == lobW) cycle(-1); } } return; }
    if (down) { lobT = -1; return; } if (lobT < 0) { if (!(in.pressed & B_R) || inv.cool > 0 || inv.ammo[w] <= 0) { if (stick) { P.aimT = 0.3f; aiming = true; lobT = -1; } else return; } else { lobT = 0; if (w == W_GRENADE) audio::pin(); } }
    float d; int t = -1; if (stick) d = 5 + 18 * clampf((aimMag - 0.3f) / 0.68f, 0, 1); else { t = autoTarget(P.x, P.z, aimH, 23); d = t >= 0 ? 0 : 9 + std::min(14.f, std::max(0.f, lobT - 0.25f) * 16); }
    float x, z; if (t >= 0) { const Ped &q = peds::list[t]; x = q.x + q.vx * 0.4f; z = q.z + q.vz * 0.4f; aimH = atan2f(x - P.x, z - P.z); } else { x = P.x + sinf(aimH) * d; z = P.z + cosf(aimH) * d; }
    for (float k = 2; k < hypotf(x - P.x, z - P.z); k += 1.5f) if (world::blocksShot(P.x + sinf(aimH) * k, P.z + cosf(aimH) * k, P.y + 4.6f)) { x = P.x + sinf(aimH) * (k - 1.5f); z = P.z + cosf(aimH) * (k - 1.5f); break; }   // not through a wall
    lobX = lobX && hypotf(lobX - x, lobZ - z) < 12 ? lerpf(lobX, x, clampf(16 * dt, 0, 1)) : x; lobZ = lobZ && hypotf(lobX - x, lobZ - z) < 12 ? lerpf(lobZ, z, clampf(16 * dt, 0, 1)) : z; aiming = true; P.aimT = 0.3f; P.h = wrapAngle(P.h + wrapAngle(aimH - P.h) * clampf(18 * dt, 0, 1)); if (lobT < 0) return;
    lobT += dt; if (!(in.held & B_R)) { lobT = -1; lobRel = 0; lobW = w; lobX = x; lobZ = z; P.h = aimH; P.aimT = 0; bodyClip(P, "Throw", P.speed < 1.5f); }
}

void update(float dt) {
    if (guard > 0) guard -= dt; if (sawT > 0) { sawT -= dt; if (inv.cur != W_SAW || P.car >= 0) sawT = 0; } if (sawT <= 0) biting = false; if (flash > 0) flash -= dt * 3.5f; if (paidT > 0) paidT -= dt; if (frenzy > 0) frenzy -= dt; if (P.car >= 0 || inv.cur != W_GRENADE + (inv.cur == W_MOLOTOV)) { aiming = false; if (lobRel < 0) lobT = -1; }
    if (count > 0) { if (P.health <= 0 || !playing()) { if (count > best) best = count; count = rank_ = 0; spreeT = frenzy = 0; } else if ((spreeT -= dt) <= 0) cashIn(); }
    for (auto &a : arcs) a.t += dt; arcs.erase(std::remove_if(arcs.begin(), arcs.end(), [](const Arc &a) { return a.t > a.len; }), arcs.end());
    for (size_t i = 0; i < shots.size();) {
        Shot &s = shots[i]; s.t += dt; s.spin += dt * 11; bool gone = false; const V3 was = s.p;
        if (s.w == W_ROCKET) {
            s.p = s.p + s.v * dt; static float acc = 0; if ((acc += dt) > 0.028f) { acc = 0; fx::smoke(was, 0.8f); fx::fire(was, 0.5f); } const float g = world::height(s.p.x, s.p.z); if (s.p.y < g + 1.2f) s.p.y = g + 1.2f;
            bool hit = s.t > s.fuse || world::blocksShot(s.p.x, s.p.z, s.p.y); for (auto &p : peds::list) if (!hit && p.state != PED_DEAD && p.state != PED_DOWN && (p.x - s.p.x) * (p.x - s.p.x) + (p.z - s.p.z) * (p.z - s.p.z) < 2.0f) hit = true;
            for (auto &c : cars) if (!hit && c.id != s.own) { float cc[2][2], r; carCircles(c, cc, r); for (auto &k : cc) if ((k[0] - s.p.x) * (k[0] - s.p.x) + (k[1] - s.p.z) * (k[1] - s.p.z) < r * r) hit = true; } if (hit) { blast(s.p, 9.5f, 190, s.by); gone = true; }
        } else {
            if (!s.rest) { s.v.y -= 24 * dt; s.p = s.p + s.v * dt; } const float g = world::height(s.p.x, s.p.z) + 0.2f; const bool wall = !s.rest && world::blocksShot(s.p.x, s.p.z, s.p.y);
            if (s.w == W_MOLOTOV) { if (rand() % 3 == 0) fx::fire({s.p.x, s.p.y + 0.2f, s.p.z}, 0.35f); if (wall || s.p.y <= g || s.t > 6) { s.p = wall ? was : s.p; s.p.y = std::max(s.p.y, g); burst(s); gone = true; } }
            else { if (wall) { s.p = was; s.v.x *= -0.35f; s.v.z *= -0.35f; } if (s.p.y < g) { s.p.y = g; if (s.v.y < -3) { s.v.y *= -0.36f; s.v.x *= 0.45f; s.v.z *= 0.45f; audio::casing(s.p.x, s.p.z); } else { s.rest = true; s.v = {0, 0, 0}; } } if (s.t > s.fuse) { blast(s.p, 8.5f, 170, s.by); gone = true; } }
        }
        if (gone) shots.erase(shots.begin() + i); else i++;
    }
    static float hurt = 0; if (hurt > 0) hurt -= dt;
    for (size_t i = 0; i < fires.size();) {
        Fire &f = fires[i]; f.t -= dt; const float k = clampf(std::min(f.t / 1.2f, (f.max - f.t) / 0.25f), 0.15f, 1), r = f.r * k, d2 = (f.x - P.x) * (f.x - P.x) + (f.z - P.z) * (f.z - P.z);
        if (d2 < 90 * 90) { f.acc += dt * 7.5f * f.r * k; while (f.acc > 1) { f.acc -= 1; const float a = rnd() * 6.283f, q = sqrtf(rnd()) * r; fx::fire({f.x + cosf(a) * q, world::height(f.x, f.z) + 0.5f, f.z + sinf(a) * q}, 1.15f); if (rand() % 12 == 0) fx::smoke({f.x + cosf(a) * q, world::height(f.x, f.z) + 1.6f, f.z + sinf(a) * q}, 0.9f); } }
        peds::burn(f.x, f.z, r + 0.3f, 2.4f, f.by); for (auto &c : cars) if (!c.wrecked && (c.x - f.x) * (c.x - f.x) + (c.z - f.z) * (c.z - f.z) < (r + 1.4f) * (r + 1.4f)) { damageCar(c, 13 * dt * CAR_TYPES[c.type].mass); if (f.by == BY_PLAYER) c.gunT = 4; }
        if (P.car < 0 && P.downT <= 0 && d2 < (r + 0.2f) * (r + 0.2f) && hurt <= 0) { hurt = 0.55f; hurtPlayer(7, f.x, f.z, 0); }
        if (f.t <= 0) fires.erase(fires.begin() + i); else i++;
    }
}

// ---------------------------------------------------------------- drawing
static void disc(VtxVec &v, float x, float z, float r, RGB c, uint8_t a) { const float y = world::height(x, z) + 0.24f; const Vtx q[6] = {{x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z-r,1,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},{x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},{x-r,y,z+r,0,1,c.r,c.g,c.b,a}}; v.insert(v.end(), q, q + 6); }
static void hoop(VtxVec &v, float x, float z, float r, float w, RGB c, uint8_t a) { const int N = 28; for (int i = 0; i < N; i++) { const float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N; const float P0[4][2] = {{cosf(a0) * r, sinf(a0) * r}, {cosf(a1) * r, sinf(a1) * r}, {cosf(a1) * (r - w), sinf(a1) * (r - w)}, {cosf(a0) * (r - w), sinf(a0) * (r - w)}}; static const int O[6] = {0, 1, 2, 0, 2, 3}; for (int k : O) { const float px = x + P0[k][0], pz = z + P0[k][1]; v.push_back({px, world::height(px, pz) + 0.26f, pz, 0, 0, c.r, c.g, c.b, a}); } } }
void drawWorld() {
    static VtxVec v, s; static MeshBuilder m; v.clear(); s.clear(); m.clear();
    for (auto &a : arcs) {   // a crescent: thin at the back, bright at the edge that's doing the work
        const float u = clampf((a.t - a.t0 * 0.9f - 0.012f) / (a.t1 - a.t0 * 0.9f + 0.012f), 0, 1), e = u * u * (3 - 2 * u), fade = 1 - clampf((a.t - a.t1) / 0.13f, 0, 1), head = lerpf(a.from, a.to, e), dir = a.to > a.from ? 1.f : -1.f, len = std::min(fabsf(head - a.from), (a.fierce && a.to - a.from > 5 ? 3.6f : 1.9f)) * (0.35f + 0.65f * fade); if (len < 0.05f) continue; const int N = 18; const Player &W = a.who ? *a.who : P; const float base = W.y + 1.75f;
        for (int i = 0; i < N; i++) { const float k0 = i / (float)N, k1 = (i + 1) / (float)N; Vtx q[4]; for (int j = 0; j < 4; j++) { const float k = j == 0 || j == 3 ? k0 : k1, an = a.h + head - dir * len * k, th = (1 - k) * (1 - k * 0.3f), ro = a.reach * (0.98f - 0.05f * k), r = j < 2 ? ro : ro - 1.7f * th; const float al = 235 * fade * (1 - k) * (j < 2 ? 1 : 0.12f); q[j] = {W.x + sinf(an) * r, base + 0.45f * sinf(an - a.h) * dir * (a.fierce ? 0.2f : 1), W.z + cosf(an) * r, 0, 0, a.c.r, a.c.g, a.c.b, (uint8_t)al}; } const Vtx t[6] = {q[0], q[1], q[2], q[0], q[2], q[3]}; v.insert(v.end(), t, t + 6); }
    }
    for (auto &q : shots) {
        if (q.w == W_ROCKET) { const float h = atan2f(q.v.x, q.v.z); m.obox(q.p, 0.13f, 0.13f, 0.42f, h, rgb(214, 60, 44)); m.obox({q.p.x + sinf(h) * 0.5f, q.p.y, q.p.z + cosf(h) * 0.5f}, 0.07f, 0.07f, 0.14f, h, rgb(244, 196, 70)); }
        else if (q.w == W_GRENADE) { m.obox(q.p, 0.17f, 0.17f, 0.20f, q.spin, rgb(92, 126, 62)); if (fmodf(q.t * (q.t > q.fuse - 0.7f ? 12 : 5), 1) < 0.5f) disc(s, q.p.x, q.p.z, 1.3f, rgb(255, 70, 50), 200); } else { m.obox(q.p, 0.13f, 0.24f, 0.13f, q.spin, rgb(104, 172, 90)); m.obox({q.p.x, q.p.y + 0.34f, q.p.z}, 0.06f, 0.10f, 0.06f, q.spin, rgb(255, 170, 60)); }
        if (q.by == BY_COP && q.w != W_ROCKET) { const float r = 2.7f; hoop(v, q.tx, q.tz, r, 0.32f, rgb(255, 70, 50), 235); disc(s, q.tx, q.tz, r * 0.9f, rgb(255, 60, 40), 110); }   // that's coming here
    }
    for (auto &f : fires) disc(s, f.x, f.z, f.r * 1.7f, rgb(255, 120, 40), (uint8_t)(110 * clampf(f.t, 0, 1)));
    if (aiming || lobRel >= 0) { const RGB c = inv.cur == W_GRENADE ? rgb(190, 255, 120) : rgb(255, 170, 80); const float r = inv.cur == W_GRENADE ? 3.6f : 3.0f; hoop(v, lobX, lobZ, r, 0.30f, c, 240); disc(s, lobX, lobZ, r * 0.8f, c, 90);
        const float d = hypotf(lobX - P.x, lobZ - P.z), t = 0.34f + d * 0.030f; const V3 a = {P.x, P.y + 3.0f, P.z}; const float vy = (world::height(lobX, lobZ) + 0.2f - a.y) / t + 12 * t; for (int i = 1; i < 12; i++) { const float q = t * i / 12.f; const V3 p = {lerpf(a.x, lobX, i / 12.f), a.y + vy * q - 12 * q * q, lerpf(a.z, lobZ, i / 12.f)}; m.obox(p, 0.10f, 0.10f, 0.10f, 0, c); } }
    if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size()); if (v.empty() && s.empty()) return; glEnable(GL_BLEND); glDepthMask(GL_FALSE); glBlendFunc(GL_SRC_ALPHA, GL_ONE); if (!v.empty()) drawArrays(v.data(), (int)v.size());
    if (!s.empty()) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture()); drawArrays(s.data(), (int)s.size()); glDisable(GL_TEXTURE_2D); } glDepthMask(GL_TRUE); glDisable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
void hud() {
    const float cx = SCREEN_W / 2; char b[64]; if (count >= 2) {
        const float k = clampf(flash, 0, 1), s = 4.6f + k * 1.5f; const RGB c = count >= 22 ? rgb(255, 90, 90) : count >= 10 ? rgb(255, 160, 60) : count >= 6 ? rgb(255, 226, 90) : rgb(255, 255, 255); snprintf(b, sizeof b, "X%d", count); hud::comicText(cx - textWidth(b, s) / 2, 74 - k * 6, b, s, c, 255, 0.15f, true);
        const char *r = rank_ > 0 ? RANKS[rank_ - 1].s : ""; if (*r) text2D(cx - textWidth(r, 1.9f) / 2, 122, r, 1.9f, rgb(255, 255, 255), 255, 0.12f); rect2D(cx - 70, 144, 140, 7, hud::INK, 220); rect2D(cx - 68, 146, 136 * clampf(spreeT / HOLD, 0, 1), 3, c);
    } else if (paidT > 0) { const float a = clampf(paidT / 0.5f, 0, 1); snprintf(b, sizeof b, "SPREE OF %d   +$%d", paidN, paid); text2D(cx - textWidth(b, 2.7f) / 2, 92 - (3 - paidT) * 6, b, 2.7f, rgb(130, 255, 140), (uint8_t)(255 * a), 0.15f); snprintf(b, sizeof b, "YOUR BEST: %d", best); text2D(cx - textWidth(b, 1.7f) / 2, 120 - (3 - paidT) * 6, b, 1.7f, rgb(255, 255, 255), (uint8_t)(255 * a), 0.1f); }
}
// ---------------------------------------------------------------- the save: what else you're carrying, and your best run
void save(std::vector<uint8_t> &d) { auto put = [&](int v) { const uint8_t *p = (const uint8_t *)&v; d.insert(d.end(), p, p + 4); }; put(0x314d5241); put(NW - 4); for (int i = 4; i < NW; i++) put(inv.ammo[i]); put(best); }
void load(const uint8_t *&p, const uint8_t *e) {   // older games haven't got this: she has the sword anyway
    { const Inventory fresh; for (int i = 4; i < NW; i++) inv.ammo[i] = fresh.ammo[i]; best = 0; } auto get = [&](const uint8_t *&q, int &v) { if (q + 4 > e) return false; memcpy(&v, q, 4); q += 4; return true; };
    const uint8_t *q = p; int m, n, v; if (!get(q, m) || m != 0x314d5241 || !get(q, n) || n < 0 || n > 64) return; for (int i = 0; i < n; i++) { if (!get(q, v)) return; if (4 + i < NW) inv.ammo[4 + i] = kind(4 + i) == K_BLADE ? v != 0 : std::max(0, v); } if (get(q, v)) best = std::max(0, v); p = q;
}
bool debug(const char *s) {
    float a, b, c; char w[32]; if (!strcmp(s, "arms")) { for (int i = 1; i < NW; i++) inv.ammo[i] = kind(i) == K_BLADE ? 1 : kind(i) == K_THROW ? 20 : 400; return true; }
    if (sscanf(s, "hold %31s", w) == 1) for (int i = 0; i < NW; i++) if (!strcasecmp(DEFS[i].name, w)) { inv.cur = i; return true; } if (sscanf(s, "wield %f", &a) == 1) { inv.cur = (int)a % NW; if (inv.ammo[inv.cur] <= 0) inv.ammo[inv.cur] = kind(inv.cur) == K_BLADE ? 1 : 100; return true; }
    if (sscanf(s, "bottle %f %f", &a, &b) == 2) { toss(W_MOLOTOV, {P.x + a, P.y + 6, P.z + b}, P.x, P.z, BY_COP, 1.1f); return true; } if (sscanf(s, "blast %f %f", &a, &b) == 2) { blast({P.x + a, P.y + 0.5f, P.z + b}, 8.5f, 170, BY_PLAYER); return true; } if (sscanf(s, "torch %f %f", &a, &b) == 2) { ignite(P.x + a, P.z + b, 3.4f, 7, BY_PLAYER); return true; }
    if (sscanf(s, "crowd %f %f", &a, &b) == 2) { (void)c; for (int i = 0; i < (int)a; i++) { const float d = b + i * 2.6f, w = ((i * 7) % 5 - 2) * 0.9f; Ped &p = peds::spawnThief(P.x + sinf(P.h) * d + cosf(P.h) * w, P.z + cosf(P.h) * d - sinf(P.h) * w); p.ev = 0; p.state = PED_IDLE; p.stateT = 60; p.h = P.h + PI; } return true; }
    if (sscanf(s, "foe %f %f", &a, &b) == 2) { const float x = P.x + sinf(P.h) * b, z = P.z + cosf(P.h) * b; bool ok = true; if (a == 1) peds::spawnGang(x, z, 0, W_BAT).alert = true; else if (a == 3) { ok = peds::spawnThrower(P.x, P.z, 0, 24); if (ok) { Ped &q = peds::list.back(); q.alert = true; printf("THROWER at %.0f %.0f roof %.1f, %.0f away\n", q.x, q.z, q.y - world::height(P.x, P.z), hypotf(q.x - P.x, q.z - P.z)); } } else { Ped &p = peds::spawnThief(x, z); p.ev = 0; p.cop = true; p.unit = 1; p.swat = true; p.foe = 2; p.hp = p.lastHp = 130; p.punchT = 9; p.shootT = 1; p.h = P.h + PI; p.state = PED_COP_CHASE; } if (!ok) printf("NO ROOF\n"); fflush(stdout); return true; }
    if (!strcmp(s, "foestat")) { for (auto &p : peds::list) if (p.foe) printf("FOE %d state %d hp %.0f at %.1f from you, wind %.2f open %.2f stun %.2f y %.1f\n", p.foe, p.state, p.hp, hypotf(p.x - P.x, p.z - P.z), p.windT, p.shieldT, p.stunT, p.y); fflush(stdout); return true; }
    if (!strcmp(s, "armstat")) { int fire = 0, dead = 0; for (auto &p : peds::list) { fire += p.fireT > 0; dead += p.state == PED_DEAD; } printf("ARMS cur %d ammo %d spree %d best %d shots %d fires %d burning %d dead %d hp %.0f\n", inv.cur, inv.ammo[inv.cur], count, best, (int)shots.size(), (int)fires.size(), fire, dead, P.health); fflush(stdout); return true; }
    return false;
}
}
