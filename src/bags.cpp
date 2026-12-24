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
struct Ground { float x, z, expires; Bag b; bool fromDeath; };
static std::vector<Ground> ground;
static float downT = 0; static bool dropped = false;
static float gm() { return day * 1440.f + minutes; }
static bool twoHanded(int w) { return w == weapons::W_SMG || w == weapons::W_SHOTGUN; }
void dropAll(float x, float z, std::vector<Bag> &from) {
    for (size_t i = 0; i < from.size(); i++) {
        float a = i * 2.1f;
        ground.push_back({x + cosf(a) * 0.9f, z + sinf(a) * 0.9f, gm() + 1440, from[i], true});
    }
    from.clear();
}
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
    if (P.car >= 0 || P.downT > 0) { downT = 0; return; }
    // hold D-pad down: drop the bag in your hand
    if (in.held & B_DOWN) {
        downT += dt;
        if (downT > 0.6f && !dropped && !mine.empty()) {
            ground.push_back({P.x + sinf(P.h) * 0.9f, P.z + cosf(P.h) * 0.9f, gm() + 3 * 1440, mine.back(), false});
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
                audio::bag(true); bodyClip(P, "Pickup"); char b[48]; snprintf(b, sizeof b, ground[i].fromDeath ? "GOT YOUR BAG BACK ($%d)" : "PICKED UP BAG ($%d)", econ::value(ground[i].b)); showPopup(b);
                ground.erase(ground.begin() + i);
            }
        }
    }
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
        float y = world::height(g.x, g.z);
        m.obox({g.x, y + 0.18f, g.z}, 0.42f, 0.18f, 0.24f, g.x * 0.3f, g.fromDeath ? rgb(40, 70, 50) : rgb(30, 32, 36));
        m.obox({g.x, y + 0.4f, g.z}, 0.12f, 0.06f, 0.05f, g.x * 0.3f, rgb(20, 20, 20));
        act::ring(g.x, g.z, 1.0f + 0.1f * sinf(t * 4), rgb(120, 255, 140), 160);
    }
}
void blips(BlipFn f) { for (auto &g : ground) act::blipName = "DROPPED BAG", f(g.x, g.z, rgb(120, 255, 140), mi(MI_BAG)); }
void hud() {
    if (downT > 0.05f && !dropped && !econ::mine().empty() && P.car < 0) {
        float w = 160, x = SCREEN_W / 2 - w / 2, y = SCREEN_H - 150;
        rect2D(x - 3, y - 3, w + 6, 20, rgb(14, 8, 24)); rect2D(x, y, w * clampf(downT / 0.6f, 0, 1), 14, rgb(255, 200, 80));
    }
}
bool debug(const char *s) {
    if (!strcmp(s, "dropbag")) { auto &m = econ::mine(); if (!m.empty()) { ground.push_back({P.x + 1.5f, P.z, gm() + 1440, m.back(), false}); m.pop_back(); } return true; }
    if (!strcmp(s, "baginfo")) { printf("BAGS carry %d ground %d weapon %d  crew %d %d %d\n", (int)econ::mine().size(), (int)ground.size(), weapons::inv.cur, (int)econ::carry[0].size(), (int)econ::carry[1].size(), (int)econ::carry[2].size()); return true; }
    return false;
}
}
