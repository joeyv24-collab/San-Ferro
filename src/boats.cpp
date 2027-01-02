// Boats + jet skis: marinas along the waterfront keep a couple moored at the pier edge. Drive them like cars
// (they slide), leave a wake, and get out only where there's somewhere to stand.
#include "act.h"
#include "mapicons.h"
#include <stdlib.h>
#include <algorithm>

namespace boats {
using act::dist;
struct Marina { float x, z, h; bool ok; const char *name; };
static std::vector<Marina> marinas;
static float spawnT = 0;
// a water cell right next to walkable ground (pier, beach, sidewalk...): somewhere a boat can tie up
static bool berth(float sx, float sz, float &ox, float &oz, float &oh) {
    static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {1, 0, -1, 0};
    for (float r = 0; r < 600; r += 8) for (int k = 0; k < 24; k++) {
        float a = k * PI / 12, x = sx + cosf(a) * r, z = sz + sinf(a) * r;
        if (!world::isWater(x, z)) continue;
        for (int d = 0; d < 4; d++) {
            uint8_t c = world::cellAt(x + DX[d] * 8, z + DZ[d] * 8);
            if (c == world::C_WATER || c == world::C_BRIDGE) continue;
            // need open water on the far side so the boat can leave
            bool open = true; for (int j = 1; j <= 4; j++) if (!world::isWater(x - DX[d] * 8 * j, z - DZ[d] * 8 * j)) open = false;
            if (!open) continue;
            ox = floorf(x / 8) * 8 + 4 + DX[d] * 1.5f; oz = floorf(z / 8) * 8 + 4 + DZ[d] * 1.5f; oh = atan2f((float)DZ[d], (float)-DX[d]);   // side-on to the pier
            return true;
        }
        if (r == 0) break;
    }
    return false;
}
void init() {
    static const struct { float x, z; const char *n; } SEEDS[] = {{2790, 700, "PIER 45 MARINA"}, {3480, 1390, "FERRY DOCK"}, {2120, 820, "YACHT HARBOR"}, {2660, 300, "ALCATRASH LANDING"}, {4040, 1240, "PLEASURE ISLAND DOCK"}, {3640, 2700, "CATPATCH SLIP"}};
    for (auto &s : SEEDS) { Marina m{}; m.name = s.n; m.ok = berth(s.x, s.z, m.x, m.z, m.h); if (m.ok) marinas.push_back(m); }
}
void update(float dt) {
    // wakes
    static float acc = 0; acc += dt; bool emit = acc > 0.05f; if (emit) acc = 0;
    for (auto &c : cars) if (isBoat(c.type) && emit) {
        float sp = sqrtf(c.vx * c.vx + c.vz * c.vz); if (sp < 3 || dist(c.x, c.z, P.x, P.z) > 120) continue;
        float L = CAR_TYPES[c.type].len / 2;
        V3 p = {c.x - sinf(c.h) * L, 0.1f, c.z - cosf(c.h) * L};
        for (int k = 0; k < 2; k++) fx::water(p, {-c.vx * 0.2f + (act::rnd() - 0.5f) * 3, 1.5f + act::rnd() * 2, -c.vz * 0.2f + (act::rnd() - 0.5f) * 3});
    }
    if ((spawnT -= dt) > 0) return;
    spawnT = 1;
    for (auto &m : marinas) {
        float d = dist(P.x, P.z, m.x, m.z);
        int have = 0;
        for (auto &c : cars) if (isBoat(c.type) && dist(c.x, c.z, m.x, m.z) < 40) have++;
        if (d < 260 && have == 0) {   // moored and waiting when you walk up, not only when you arrive from afar
            for (int k = 0; k < 2; k++) {
                Car c; c.type = k ? CAR_JETSKI : CAR_SPEEDER; c.color = rand() % 10;
                float fx = sinf(m.h), fz = cosf(m.h);
                c.x = m.x + fx * (k ? -5.f : 4.f); c.z = m.z + fz * (k ? -5.f : 4.f); c.h = m.h; c.y = -0.25f;
                if (!world::isWater(c.x, c.z)) { c.x = m.x; c.z = m.z; }
                addCar(c);
            }
        }
    }
    // tidy: unattended boats far from everything go home
    for (int i = (int)cars.size() - 1; i >= 0; i--) {
        Car &c = cars[i];
        if (!isBoat(c.type) || i == P.car || c.personal >= 0) continue;
        if (dist(c.x, c.z, P.x, P.z) > 450) removeCar(i);
    }
}
bool dock(int i, float &x, float &z, float &h, float &lx, float &lz) {
    if (i < 0 || i >= (int)marinas.size()) return false; const Marina &m = marinas[i]; x = m.x; z = m.z; h = m.h; lx = x; lz = z; const float rx = cosf(h), rz = -sinf(h);
    for (int k = 1; k < 5; k++) for (int s = -1; s <= 1; s += 2) { const float a = x + rx * s * 3.5f * k, b = z + rz * s * 3.5f * k; if (!world::isWater(a, b)) { lx = a + rx * s * 1.5f; lz = b + rz * s * 1.5f; return true; } } return true;
}
void blips(BlipFn f) { if (story::open(story::U_BOAT)) for (auto &m : marinas) act::blipName = m.name, f(m.x, m.z, mk(MK_FUN), mi(MI_ANCHOR)); }
bool debug(const char *s) {
    if (!strcmp(s, "goto marina")) { if (!marinas.empty()) { Marina &m = marinas[0]; float lx = m.x, lz = m.z; float rx = cosf(m.h), rz = -sinf(m.h);
        for (int k = 1; k < 4; k++) { float x = m.x - rx * 4.f * k, z = m.z - rz * 4.f * k; if (!world::isWater(x, z)) { lx = x; lz = z; break; } x = m.x + rx * 4.f * k; z = m.z + rz * 4.f * k; if (!world::isWater(x, z)) { lx = x; lz = z; break; } }
        debugTeleport(lx, lz); spawnT = 0; } return true; }
    if (!strcmp(s, "boat") || !strcmp(s, "ski")) {   // test: put a speedboat right here (on the nearest water) and get in
        float x, z, h; if (berth(P.x, P.z, x, z, h)) { Car c; c.type = *s == 's' ? CAR_JETSKI : CAR_SPEEDER; c.color = 1; c.x = x; c.z = z; c.h = h; c.y = -0.25f; int idx = addCar(c); debugEnterCar(idx); }
        return true;
    }
    if (!strcmp(s, "marinainfo")) { for (auto &m : marinas) printf("MARINA %s %.0f %.0f\n", m.name, m.x, m.z); return true; }
    return false;
}
}
