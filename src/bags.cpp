// Bags, GTA 6 style. Loot fills the duffel you're carrying; two is the most anyone can carry, and the second one
// takes a hand - pistol or fists only until you put it down. Bags go in a trunk only once you've lost the cops.
// Drop one (hold D-pad down) and pick it up later; die with bags on you and they stay where you fell - go back
// for them before someone else does. Busted = the cops keep them.
#include "act.h"
#include "mapicons.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>

namespace bags {
using act::dist;
struct Ground { float x, z, expires; Bag b; bool fromDeath; uint32_t id = 0; float lain = 0; int who = -1; };   // lain: seconds on the ground; who: whose it was
static std::vector<Ground> ground; static uint32_t lastId = 0;
static void put(float x, float z, float until, const Bag &b, bool death, int who) { Ground g; g.x = x; g.z = z; g.expires = until; g.b = b; g.fromDeath = death; g.id = ++lastId; g.who = who; ground.push_back(g); }
static float downT = 0; static bool dropped = false;
static float gm() { return day * 1440.f + minutes; }
static bool twoHanded(int w) { return weapons::heavy(w); }
void dropAll(float x, float z, std::vector<Bag> &from, int whose) {
    for (size_t i = 0; i < from.size(); i++) {
        float a = i * 2.1f;
        put(x + cosf(a) * 0.9f, z + sinf(a) * 0.9f, gm() + 1440, from[i], true, whose < 0 ? econ::who : whose);
    }
    from.clear();
}
uint32_t nearest(float x, float z, float r, float lain) { uint32_t b = 0; for (auto &g : ground) { if (g.lain < lain || crew::fetching(g.id) >= 0) continue; const float d = dist(x, z, g.x, g.z); if (d < r) { r = d; b = g.id; } } return b; }
bool spot(uint32_t id, float &x, float &z) { for (auto &g : ground) if (g.id == id) { x = g.x; z = g.z; return true; } return false; }
int whose(uint32_t id) { for (auto &g : ground) if (g.id == id) return g.who; return -1; }
bool take(uint32_t id, std::vector<Bag> &to) { if ((int)to.size() >= econ::MAX_CARRY) return false; for (size_t i = 0; i < ground.size(); i++) if (ground[i].id == id) { to.push_back(ground[i].b); ground.erase(ground.begin() + i); return true; } return false; }
static int nearBag() { for (size_t i = 0; i < ground.size(); i++) if (act::near(ground[i].x, ground[i].z, 1.8f)) return (int)i; return -1; }
void update(float dt, const Input &in, bool &used) {
    auto &mine = econ::mine();
    // the second bag takes a hand
    if (mine.size() >= 2 && twoHanded(weapons::inv.cur)) {
        weapons::inv.cur = weapons::inv.ammo[weapons::W_PISTOL] > 0 ? weapons::W_PISTOL : weapons::W_FISTS;
        showPopup("TWO BAGS: ONE HAND FREE - PISTOL ONLY");
    }
    // expire old drops (somebody found them)
    for (size_t i = 0; i < ground.size(); i++) if (gm() > ground[i].expires) { ground.erase(ground.begin() + i); i--; }
    for (auto &g : ground) g.lain += dt;
    if (P.car >= 0 || P.downT > 0) { downT = 0; return; }
    // hold D-pad down: drop the bag in your hand
    if (in.held & B_DOWN) {
        downT += dt;
        if (downT > 0.6f && !dropped && !mine.empty()) {
            put(P.x + sinf(P.h) * 0.9f, P.z + cosf(P.h) * 0.9f, gm() + 3 * 1440, mine.back(), false, econ::who);
            mine.pop_back(); dropped = true; bodyClip(P, "DropBag"); showPopup("BAG DROPPED"); audio::bag(false);
        }
    } else { downT = 0; dropped = false; }
    // pick one up
    if ((in.pressed & B_TRIANGLE) && !used) {
        int i = nearBag();
        if (i >= 0) {
            used = true;
            if ((int)mine.size() >= econ::MAX_CARRY) showPopup("HANDS FULL - 2 BAGS MAX");
            else {
                mine.push_back(ground[i].b);
                audio::bag(true); bodyClip(P, "Pickup"); char b[48]; if (ground[i].fromDeath && ground[i].who >= 0 && ground[i].who != econ::who) snprintf(b, sizeof b, "GOT %s'S BAG BACK ($%d)", crew::name(ground[i].who), econ::value(ground[i].b)); else snprintf(b, sizeof b, ground[i].fromDeath ? "GOT YOUR BAG BACK ($%d)" : "PICKED UP BAG ($%d)", econ::value(ground[i].b)); showPopup(b);
                ground.erase(ground.begin() + i);
            }
        }
    }
}
// one duffel, lying along its length: a fat middle, two ends, a zip and handles
void duffel(MeshBuilder &m, V3 c, float l, float h, float d, float yaw, int kind) {
    static const RGB C[2] = {rgb(52, 56, 74), rgb(64, 98, 70)}; const RGB b = C[kind & 1], lit = shade(b, 1.45f), hot = kind & 1 ? rgb(230, 196, 90) : rgb(255, 98, 36); const float s = sinf(yaw), k = cosf(yaw); auto at = [&](float x, float y, float z) { return V3{c.x + k * x + s * z, c.y + y, c.z - s * x + k * z}; };
    m.obox(at(0, 0, 0), l, h * 0.80f, d, yaw, b); m.obox(at(0, h * 0.10f, 0), l * 0.94f, h * 0.90f, d * 0.72f, yaw, lit); m.obox(at(l * 0.96f, 0, 0), l * 0.10f, h * 0.62f, d * 0.72f, yaw, shade(b, 0.7f)); m.obox(at(-l * 0.96f, 0, 0), l * 0.10f, h * 0.62f, d * 0.72f, yaw, shade(b, 0.7f));
    m.obox(at(0, h * 1.02f, 0), l * 0.86f, h * 0.05f, d * 0.08f, yaw, rgb(236, 226, 204)); for (int e = -1; e <= 1; e += 2) m.obox(at(e * l * 0.46f, h * 0.10f, 0), l * 0.075f, h * 0.96f, d * 1.05f, yaw, hot);
}
bool downHeldLong() { return downT > 0.35f; }
const char *prompt() {
    static char b[48];
    int i = nearBag();
    if (i >= 0) { snprintf(b, sizeof b, "TRIANGLE: PICK UP BAG ($%d)", econ::value(ground[i].b)); return b; }
    return 0;
}
void drawWorld(float t) {
    MeshBuilder &m = act::mesh();
    for (auto &g : ground) {
        if (!act::visible(g.x, g.z, 160)) continue;
        const float y = world::height(g.x, g.z), a = g.x * 0.3f, k = g.lain < 0.25f ? 1 + 0.35f * sinf(g.lain / 0.25f * PI) : 1; duffel(m, {g.x, y + 0.24f * k, g.z}, 0.52f, 0.24f * k, 0.28f, a, g.fromDeath ? 1 : 0);
        const int f = crew::fetching(g.id); act::ring(g.x, g.z, 1.0f + 0.1f * sinf(t * 4), f >= 0 ? crew::color(f) : rgb(120, 255, 140), 160);   // her colour: she's got it
    }
}
void blips(BlipFn f) { for (auto &g : ground) act::blipName = "DROPPED BAG", f(g.x, g.z, mk(MK_YOURS), mi(MI_BAG)); }
void hud() {
    if (downT > 0.05f && !dropped && !econ::mine().empty() && P.car < 0) {
        float w = 160, x = SCREEN_W / 2 - w / 2, y = SCREEN_H - 150;
        rect2D(x - 3, y - 3, w + 6, 20, rgb(14, 8, 24)); rect2D(x, y, w * clampf(downT / 0.6f, 0, 1), 14, rgb(255, 200, 80));
    }
}
bool debug(const char *s) {
    if (!strcmp(s, "dropbag")) { auto &m = econ::mine(); if (!m.empty()) { put(P.x + 1.5f, P.z, gm() + 1440, m.back(), false, econ::who); m.pop_back(); } return true; }
    { int i, n; if (sscanf(s, "crewbag %d %d", &i, &n) == 2 && i >= 0 && i < econ::CREW) { for (int k = 0; k < n; k++) econ::addTo(econ::carry[i], 0); return true; } if (sscanf(s, "bagat %d %d", &i, &n) == 2) { Bag b; b.goods[1] = 3; put(P.x + i, P.z + n, gm() + 1440, b, false, econ::who); return true; } }
    if (!strcmp(s, "baginfo")) { printf("BAGS carry %d ground %d weapon %d  crew %d %d %d\n", (int)econ::mine().size(), (int)ground.size(), weapons::inv.cur, (int)econ::carry[0].size(), (int)econ::carry[1].size(), (int)econ::carry[2].size()); return true; }
    return false;
}
}
