// Cabs. A yellow Cabbie with its roof light on is free; dark means somebody's in it. On foot, hold TRIANGLE: the nearest free one that can
// see you pulls over, and if there isn't one you phone for it. Then get in the back, say where, and either watch the city go by or skip it.
#include "act.h"
#include "hud.h"
#include "audio.h"
#include "taxi.h"
#include "rideme.h"
namespace taxi {
enum { NONE, COMING, WAITING, RIDING };
static int st = NONE; static uint32_t id = 0; static float T = 0, holdT = 0, hintT = 0, gx = 0, gz = 0, metre = 0, lx = 0, lz = 0; static bool phoned = false, asked = false; static int told = 0; static bool app = false, brave = false; static float ax_ = 0, az_ = 0; uint32_t slowId = 0;   // app: somebody off RIDE ME, who already knows where you're going
static float d2p(float x, float z) { return sqrtf((x - P.x) * (x - P.x) + (z - P.z) * (z - P.z)); }
bool vacant(const Car &c) { return c.type == CAR_CABBIE && c.hasDriver && !c.wrecked && !c.driven && c.jobVeh < 0 && !c.job && ((c.ai == AI_TRAFFIC && (c.id * 2654435761u >> 16) % 100 < 62) || (c.id == id && st != RIDING)); }
bool mine(uint32_t car) { return st != NONE && car == id; }
bool riding() { return st == RIDING; }
static int fare(float d) { return 6 + (int)(d / 45); }
static void letGo(Car *c) { if (c && c->ai == AI_CREW) { c->ai = AI_FLEE; c->panicT = 0; c->goMode = 0; c->goFast = false; } st = NONE; id = 0; app = brave = false; slowId = 0; }   // back to work (traffic.cpp finds it a lane)
static void come(Car &c) { c.ai = AI_CREW; c.goMode = 0; c.goFast = false; c.lights = true; float x, z; if (!world::nearestCell(P.x, P.z, world::C_ROAD, 60, x, z)) { x = P.x; z = P.z; } c.goX = x; c.goZ = z; id = c.id; st = COMING; T = 0; }
static Car *freeCab(float r) { Car *b = 0; for (auto &c : cars) if (vacant(c)) { float d = d2p(c.x, c.z); if (d < r) { r = d; b = &c; } } return b; }
static bool phone(int type = CAR_CABBIE, int color = 0) {
    float x, z; bool ok = false; for (int i = 0; i < 12 && !ok; i++) { float a = P.h + PI + (act::rnd() - 0.5f) * 3.f, r = 75 + act::rnd() * 35; ok = world::nearestCell(P.x + sinf(a) * r, P.z + cosf(a) * r, world::C_ROAD, 30, x, z) && d2p(x, z) > 50; }
    if (!ok && !world::nearestCell(P.x, P.z, world::C_ROAD, 200, x, z)) return false;
    Car c; c.type = type; c.color = color; c.x = x; c.z = z; c.y = world::height(x, z); c.h = floorf(atan2f(P.x - x, P.z - z) / (PI / 2) + 0.5f) * (PI / 2); c.hasDriver = true; traffic::initLane(c); int k = addCar(c); come(cars[k]); return true;
}
static void hail() {
    static const char *NO[] = {"THE CABBIE SAW THE POLICE LIGHTS AND KEPT DRIVING", "NO CAB STOPS FOR SOMEBODY THE COPS ARE CHASING"}; static int n = 0;
    if (police::stars() > 0) { showPopup(NO[n++ & 1]); return; }
    if (app && st) { if (Car *c = carById(id)) if (st == COMING) { static int k = 0; if (k++ < 2 || d2p(c->x, c->z) > 60) showPopup("YOU'VE GOT A RIDE ME COMING"); } return; } if (st == COMING || st == WAITING) { letGo(carById(id)); showPopup("NEVER MIND THE CAB"); return; }
    if (Car *c = freeCab(70)) { come(*c); phoned = false; audio::ui(1); bodyClip(P, "Hail"); showPopup("TAXI!"); }
    else if (phone()) { phoned = true; audio::ui(1); showPopup("CAB CALLED - IT'S ON THE MAP"); } else showPopup("NO ROAD FOR A CAB TO COME DOWN");
}
// ---------------------------------------------------------------- where to?
static std::vector<V3> spots;
static void setOff(float x, float z) { Car *c = carById(id); if (!c) return; float rx, rz; if (world::nearestCell(x, z, world::C_ROAD, 120, rx, rz)) { x = rx; z = rz; } gx = x; gz = z; c->goX = x; c->goZ = z; c->goMode = 3; c->goFast = false; hintT = 9; }
static void chosen(int i) {
    if (i < 0 || i >= (int)spots.size()) { leaveCar(); return; }
    setOff(spots[i].x, spots[i].z); static const char *S[] = {"\"SURE. YOU MIND IF I TALK THE WHOLE WAY?\"", "\"THAT SIDE OF TOWN? YOUR FUNERAL.\"", "\"NO EATING, NO CRYING.\"", "\"I USED TO BE A START-UP.\"", "\"MIND THE STAIN. WE ALL MIND THE STAIN.\""}; showPopup(S[told++ % 5]);
}
static void ask() {
    std::vector<act::Item> it; spots.clear(); auto add = [&](const char *n, float x, float z) { if (spots.size() >= 7) return; float d = d2p(x, z); if (d < 60) return; act::Item a; snprintf(a.label, sizeof a.label, "%s", n); snprintf(a.right, sizeof a.right, "ABOUT $%d", fare(d * 1.25f)); a.enabled = true; it.push_back(a); spots.push_back({x, 0, z}); };
    if (ui::waypoint) add("YOUR WAYPOINT", ui::wpX, ui::wpZ);
    { std::vector<std::pair<float, int>> h; for (int i = 0; i < (int)prop::houses.size(); i++) if (prop::houses[i].owned) h.push_back({d2p(prop::houses[i].x, prop::houses[i].z), i}); std::sort(h.begin(), h.end()); for (size_t i = 0; i < h.size() && i < 3; i++) add(prop::houses[h[i].second].name, prop::houses[h[i].second].x, prop::houses[h[i].second].z); }
    { int b = -1; float bd = 1e9f; for (int i = 0; i < (int)prop::sprays.size(); i++) { float d = d2p(prop::sprays[i].x, prop::sprays[i].z); if (d > 60 && d < bd) { bd = d; b = i; } } if (b >= 0) add("NEAREST SPRAY & PRAY", prop::sprays[b].x, prop::sprays[b].z); }
    add("FERRO MOTORS", prop::dealershipX, prop::dealershipZ);
    for (int i = 0; i < city::NSIGHTS && spots.size() < 7; i += 2) add(city::sights[i].name, city::sights[i].x, city::sights[i].z);
    act::openMenu("WHERE TO?", it, chosen, ui::waypoint ? "X SELECT   O GET OUT" : "SET A WAYPOINT ON THE MAP TO GO ANYWHERE   O GET OUT");
}
void boarded() { Car *c = carById(id); if (!c) return; st = RIDING; T = 0; metre = 0; lx = c->x; lz = c->z; c->goMode = 1; asked = false; if (app) { asked = true; setOff(ax_, az_); c->goFast = brave; rideme::on(rideme::ABOARD); } }
bool order(int type, int color, float x, float z, bool fast, bool slow) { if (st == RIDING) return false; if (st) letGo(carById(id)); if (!phone(type, color)) return false; app = true; brave = fast; ax_ = x; az_ = z; slowId = slow ? id : 0; return true; }
Car *ordered() { return app && st ? carById(id) : 0; }
void cancel() { if (app && st && st != RIDING) letGo(carById(id)); }
static void payUp() { if (app) { const int f = rideme::price(); wallet::charge(f); rideme::said(f); return; } int f = fare(metre); if (metre < 15) return; char b[64]; snprintf(b, sizeof b, wallet::total() >= f ? "CAB FARE -$%d" : "YOU GAVE HIM WHAT YOU HAD. HE KNOWS YOUR FACE NOW", f); wallet::charge(f); showPopup(b); }
bool update(float dt, const Input &in) {   // true: TRIANGLE was ours
    bool used = false; Car *c = st ? carById(id) : 0; T += dt; if (hintT > 0) hintT -= dt;
    if (st && (!c || c->wrecked || !c->hasDriver || (st != RIDING && c->ai != AI_CREW))) { const bool a = app; st = NONE; id = 0; c = 0; app = brave = false; slowId = 0; if (a) rideme::on(rideme::LOST); }
    if (st == COMING && c) {
        const float d = d2p(c->x, c->z); if (police::stars() > 1 && !brave) { const bool a = app; letGo(c); if (a) rideme::on(rideme::SCARED); else showPopup("YOUR CAB THOUGHT BETTER OF IT"); }
        else if (c->goMode == 1) { st = WAITING; T = 0; audio::lock(5, c->x, c->z); if (app) rideme::on(rideme::HERE); else showPopup("YOUR CAB'S HERE"); }
        else { if (d2p(c->goX, c->goZ) > 30 && P.car < 0) come(*c); if (T > 22 && d > 45) { float x, z; if (world::nearestCell(P.x, P.z, world::C_ROAD, 60, x, z)) { c->x = x; c->z = z; c->y = world::height(x, z); c->vx = c->vz = 0; c->goMode = 1; } } }   // stuck in traffic somewhere: that'll do
    } else if (st == WAITING && c) { if (d2p(c->x, c->z) > 40) come(*c); if (T > (app ? 55 : 40) || (police::stars() > 1 && !brave)) { const bool a = app, cop = police::stars() > 1; letGo(c); if (a) rideme::on(cop ? rideme::SCARED : rideme::BORED); else showPopup("YOUR CAB GOT BORED AND LEFT"); } }
    else if (st == RIDING && c) {
        if (P.car < 0 || &cars[P.car] != c) { const bool a = app, there = d2p(ax_, az_) < 75 || d2p(gx, gz) < 60; payUp(); letGo(c); if (a) rideme::on(there ? rideme::DONE : rideme::BAILED); return false; }
        metre += sqrtf((c->x - lx) * (c->x - lx) + (c->z - lz) * (c->z - lz)); lx = c->x; lz = c->z;
        if (police::stars() > 0 && brave) { rideme::on(rideme::RUNFORIT); if (c->goMode == 1) c->goMode = 2; c->goFast = true; } else if (police::stars() > 0) { if (app) rideme::on(rideme::COPS); else showPopup("\"COPS? OUT. GET OUT OF MY CAB.\""); c->goMode = 1; if (fabsf(carSpeed(*c)) < 4) leaveCar(); return false; }
        if (app && police::stars() == 0 && c->goMode == 3 && (fabsf(c->goX - gx) > 30 || fabsf(c->goZ - gz) > 30)) { c->goX = gx; c->goZ = gz; c->goFast = brave; }   // lost them: back to where you were going
        if (!asked && T > 0.5f) { asked = true; ask(); return false; }
        if (asked && c->goMode == 3 && T > 1 && (in.pressed & B_CROSS)) {   // skip the ride: same fare, and the clock moves on
            float d = d2p(gx, gz) * 1.25f; metre += d; minutes += d / 13; if (minutes >= 24 * 60) { minutes -= 24 * 60; day++; } c->x = gx; c->z = gz; c->y = world::height(gx, gz); c->vx = c->vz = 0; traffic::initLane(*c); lx = gx; lz = gz; P.x = gx; P.z = gz; P.y = c->y; c->goMode = 1; wipe();
        }
        if (asked && c->goMode == 1 && T > 2 && fabsf(carSpeed(*c)) < 2 && d2p(gx, gz) < 40) leaveCar();
        return false;
    }
    // hold TRIANGLE, with nothing else for it to do
    const bool can = P.car < 0 && P.downT <= 0 && !act::riding() && !rob::active() && !rob::inActiveRoom(P.x, P.z);
    if (can && (in.held & B_TRIANGLE) && holdT >= 0) { if ((holdT += dt) > 0.55f) { holdT = -1; hail(); used = true; } } else if (!(in.held & B_TRIANGLE)) holdT = 0; else if (!can) holdT = -1;
    return used;
}
void busyButton() { holdT = -1; }
const char *prompt() {
    if (st == RIDING) return hintT > 0 && police::stars() == 0 ? "X: SKIP THE RIDE   TRIANGLE: GET OUT" : 0; if (P.car >= 0) return 0; Car *c = st ? carById(id) : 0;
    if (c && d2p(c->x, c->z) < 10.5f && carSpeed(*c) < 3) { if (!app) return "TRIANGLE: GET IN THE CAB"; static char b[64]; snprintf(b, sizeof b, "TRIANGLE: GET IN WITH %s", rideme::who()); for (char *q = b + 9; *q; q++) *q = (char)toupper(*q); return b; } if (st) return 0;
    static float seen = 0, tick = 0; static bool near_ = false; tick -= 1 / 30.f; if (tick <= 0) { tick = 0.3f; Car *f = police::stars() ? 0 : freeCab(26); near_ = f != 0; } if (!near_) { seen = 0; return 0; } seen += 1 / 30.f;
    return seen < 4 ? "HOLD TRIANGLE: HAIL THE CAB" : 0;
}
bool blip(float &x, float &z) { Car *c = st && st != RIDING ? carById(id) : 0; if (!c) return false; x = c->x; z = c->z; return true; }
void drawWorld() {   // the light on the roof
    static MeshBuilder m; static VtxVec g; m.v.clear(); g.clear(); const CarType &t = CAR_TYPES[CAR_CABBIE]; const float night = 1 - weather::sun();
    for (auto &c : cars) if (c.type == CAR_CABBIE && !c.wrecked && cull::sphere(c.x, c.y + 1, c.z, 3)) {
        const bool on = vacant(c); const float s = sinf(c.h), k = cosf(c.h), y = c.y + t.hgt + 0.02f, w = 0.56f, d = 0.24f; const RGB col = on ? rgb(255, 246, 170) : rgb(58, 52, 60);
        auto at = [&](float a, float h, float b) { return V3{c.x + k * a + s * b, y + h, c.z - s * a + k * b}; };
        m.quad(at(-w, 0.34f, -d), at(-w, 0.34f, d), at(w, 0.34f, d), at(w, 0.34f, -d), col); for (int e = -1; e <= 1; e += 2) m.quad(at(-w, 0, d * e), at(w, 0, d * e), at(w, 0.34f, d * e), at(-w, 0.34f, d * e), on ? rgb(255, 214, 80) : rgb(40, 36, 44));
        if (on) { const float r = 1.5f; for (int i = 0; i < 12; i++) { const float a0 = i * PI / 6, a1 = (i + 1) * PI / 6; V3 o = at(0, 0.42f, 0); const uint8_t A = (uint8_t)(70 + 120 * night); g.push_back({o.x, o.y, o.z, 0, 0, 255, 214, 96, A}); g.push_back({o.x + cosf(a0) * r, o.y, o.z + sinf(a0) * r, 0, 0, 255, 190, 60, 0}); g.push_back({o.x + cosf(a1) * r, o.y, o.z + sinf(a1) * r, 0, 0, 255, 190, 60, 0}); } }
    }
    if (Car *q = ordered()) if (cull::sphere(q->x, q->y + 1, q->z, 3)) {   // and a pink one, stuck on with a sucker, so you know which stranger is yours
        const CarType &k_ = CAR_TYPES[q->type]; const float s = sinf(q->h), k = cosf(q->h), y = q->y + k_.hgt + 0.02f, w = 0.62f, d = 0.26f; auto at = [&](float a, float h, float b) { return V3{q->x + k * a + s * b, y + h, q->z - s * a + k * b}; }; const RGB col = rgb(255, 120, 178);
        m.quad(at(-w, 0.42f, -d), at(-w, 0.42f, d), at(w, 0.42f, d), at(w, 0.42f, -d), col); m.quad(at(-w * 0.62f, 0.44f, -d * 0.36f), at(-w * 0.62f, 0.44f, d * 0.36f), at(w * 0.62f, 0.44f, d * 0.36f), at(w * 0.62f, 0.44f, -d * 0.36f), rgb(255, 246, 250)); for (int e = -1; e <= 1; e += 2) { m.quad(at(-w, 0, d * e), at(w, 0, d * e), at(w, 0.42f, d * e), at(-w, 0.42f, d * e), rgb(255, 74, 146)); m.quad(at(w * e, 0, -d), at(w * e, 0, d), at(w * e, 0.42f, d), at(w * e, 0.42f, -d), rgb(206, 36, 104)); }
        const float r = st == WAITING ? 2.3f : 1.7f; for (int i = 0; i < 12; i++) { const float a0 = i * PI / 6, a1 = (i + 1) * PI / 6; V3 o = at(0, 0.5f, 0); const uint8_t A = (uint8_t)(90 + 120 * night); g.push_back({o.x, o.y, o.z, 0, 0, 255, 74, 146, A}); g.push_back({o.x + cosf(a0) * r, o.y, o.z + sinf(a0) * r, 0, 0, 255, 60, 140, 0}); g.push_back({o.x + cosf(a1) * r, o.y, o.z + sinf(a1) * r, 0, 0, 255, 60, 140, 0}); }
    }
    if (m.v.empty()) return; glDisable(GL_CULL_FACE); drawArrays(m.v.data(), (int)m.v.size());
    if (!g.empty()) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE); drawArrays(g.data(), (int)g.size()); glDepthMask(GL_TRUE); glDisable(GL_BLEND); }
}
void debugRide(float x, float z) { Car c; float rx = P.x, rz = P.z; world::nearestCell(P.x, P.z, world::C_ROAD, 90, rx, rz); c.type = CAR_CABBIE; c.x = rx; c.z = rz; c.y = world::height(rx, rz); c.hasDriver = true; int k = addCar(c); come(cars[k]); P.car = k; P.passenger = true; boarded(); asked = true; T = 3; setOff(x, z); }
void debug() { Car *c = id ? carById(id) : 0; int v = 0, all = 0; for (auto &q : cars) if (q.type == CAR_CABBIE) { all++; v += vacant(q); } printf("TAXI state %d d %.0f mode %d metre %.0f cabs %d free %d car %d money %d\n", st, c ? d2p(c->x, c->z) : -1.f, c ? c->goMode : -1, metre, all, v, P.car, money + wallet::bank); }
}
