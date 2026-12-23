// Petrol pumps go up when they're shot or rammed. The stations themselves are built by signs.inc; this only keeps the few pumps
// that are hurt, burning or burnt out, so a quiet city costs nothing.
#include "game.h"
#include "vehicle.h"
#include "world.h"
#include <math.h>
#include <algorithm>
namespace gas {
struct Pump { int id; V3 p; float hp = 60, fuse = -1, t = 0; bool dead = false; };
static std::vector<Pump> pumps;
static Pump &get(int id, V3 p) { for (auto &q : pumps) if (q.id == id) return q; if (pumps.size() > 24) pumps.erase(pumps.begin()); Pump n; n.id = id; n.p = p; pumps.push_back(n); return pumps.back(); }
static void hurt(float x, float z, float r, float dmg, bool mine) {
    int id; V3 p; if (!world::pumpAt(x, z, r, id, p)) return; Pump &q = get(id, p); if (q.dead) return;
    q.hp -= dmg; fx::sparks({p.x, p.y + 1.4f, p.z}); if (q.hp > 0) { fx::steam({p.x, p.y + 1.5f, p.z}); return; }
    if (q.fuse < 0) { q.fuse = mine ? 0.12f : 0.5f; if (mine) police::crime(1, 0.8f, p.x, p.z, false); }
}
void shot(float x, float z, float dmg) { hurt(x, z, 1.7f, dmg, true); }
void rammed(float x, float z, float speed) { if (speed > 9) hurt(x, z, 3.4f, speed * 5, true); }
static void blow(Pump &q) {
    q.dead = true; q.t = 0; V3 p = {q.p.x, q.p.y + 1, q.p.z}; fx::explosion(p); shakeCamera(1.1f);
    for (auto &o : cars) { float dx = o.x - p.x, dz = o.z - p.z, d = sqrtf(dx * dx + dz * dz); if (d < 8) { damageCar(o, 75 * (1 - d / 8) * CAR_TYPES[o.type].mass); o.vx += dx / (d + 0.1f) * 6; o.vz += dz / (d + 0.1f) * 6; } }
    for (auto &o : peds::list) { float dx = o.x - p.x, dz = o.z - p.z, d = sqrtf(dx * dx + dz * dz); if (d < 7 && o.state != PED_DEAD) { o.state = PED_DEAD; o.stateT = 25; o.vx = dx / (d + .1f) * 9; o.vz = dz / (d + .1f) * 9; o.vy = 7; } }
    peds::scare(p.x, p.z, 45);
    if (P.car < 0) { float dx = P.x - p.x, dz = P.z - p.z, d = sqrtf(dx * dx + dz * dz); if (d < 8) hurtPlayer(70 * (1 - d / 8) * (jobs::gold(J_FIRE) ? 0.35f : 1.f), p.x, p.z, 9); }
}
void update(float dt) {
    if (pumps.empty()) return; static float acc; acc += dt; bool emit = acc > 0.09f; if (emit) acc = 0;
    for (size_t i = 0; i < pumps.size(); i++) {
        Pump &q = pumps[i];
        if (!q.dead) { if (q.fuse >= 0 && (q.fuse -= dt) < 0) { blow(q); V3 c = q.p; for (int k = 0; k < 4; k++) { float a = k * 1.5708f; hurt(c.x + sinf(a) * 4.6f, c.z + cosf(a) * 4.6f, 2.2f, 99, false); } return; } continue; }   // and its neighbours follow
        q.t += dt; float d2 = (P.x - q.p.x) * (P.x - q.p.x) + (P.z - q.p.z) * (P.z - q.p.z);
        if (emit && q.t < 22 && d2 < 90 * 90) { V3 v = {q.p.x + (rand() % 100 - 50) * 0.008f, q.p.y + 0.9f, q.p.z + (rand() % 100 - 50) * 0.008f}; fx::fire(v, 1.1f + (q.t < 6 ? 0.9f : 0)); if (rand() % 3 == 0) fx::smoke({v.x, v.y + 1.2f, v.z}, 1.6f); }
        if (q.t > 180 && d2 > 140 * 140) { pumps.erase(pumps.begin() + i); return; }   // rebuilt while you were away
    }
}
void draw() {   // a burnt-out shell over the pump
    static MeshBuilder m; m.clear();
    for (auto &q : pumps) if (q.dead && fabsf(P.x - q.p.x) < 90 && fabsf(P.z - q.p.z) < 90) { float y = q.p.y; RGB k = rgb(34, 28, 34); m.box(q.p.x - 0.78f, y, q.p.z - 0.78f, q.p.x + 0.78f, y + 1.5f, q.p.z + 0.78f, k); m.box(q.p.x - 0.5f, y + 1.5f, q.p.z - 0.5f, q.p.x + 0.35f, y + 2.35f, q.p.z + 0.3f, rgb(58, 44, 40)); m.box(q.p.x - 0.2f, y + 2.3f, q.p.z - 0.6f, q.p.x + 0.72f, y + 2.85f, q.p.z + 0.5f, k); }
    if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size());
}
}
