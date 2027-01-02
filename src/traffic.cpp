#include "taxi.h"
#include "sideshow.h"
#include <cstdio>
#include <cstdlib>
// Traffic: right-hand lane driving on San Ferro's road grid, plus the grid
// navigation police cruisers use to chase the player.
#include "game.h"
#include "world.h"
#include "audio.h"
#include "citymap.h"
#include <stdlib.h>
#include <algorithm>
#include "texts.h"
#include <string.h>

#include "gps.h"
namespace traffic {
static const float DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0}; // N E S W  (north = -z)
static float rnd() { return (rand() & 1023) / 1023.f; }
static float tclock;
// 20 s cycle per intersection: N-S green 8 s, yellow 2 s, then E-W the same
int signal(int ix, int iz, int axis) {
    float t = fmodf(tclock + (hash2(ix, iz, 77) % 200) / 10.f, 20.f);
    int ns = t < 8 ? 1 : t < 10 ? 2 : 0, ew = (t >= 10 && t < 18) ? 1 : t >= 18 ? 2 : 0;
    return axis == 0 ? ns : ew;
}
static float dirHeading(int d) { return atan2f(DX[d], DZ[d]); }
static int headingDir(float h) {
    float fx = sinf(h), fz = cosf(h);
    if (fabsf(fx) > fabsf(fz)) return fx > 0 ? 1 : 3;
    return fz > 0 ? 2 : 0;
}
static bool roadAt(float x, float z) { return world::cellAt(x, z) == world::C_ROAD; }
static bool validDir(int ix, int iz, int d) {
    float cx = ix * 96 + 8.f, cz = iz * 96 + 8.f;
    for (float s : {20.f, 50.f, 80.f}) if (!roadAt(cx + DX[d] * s, cz + DZ[d] * s)) return false;
    return true;
}
// lane centre offset inside the 16 m road, right-hand traffic
static float laneOff(int d, bool centre) {
    if (centre) return 8;
    return d == 2 ? 4.5f : d == 0 ? 11.5f : d == 1 ? 11.5f : 4.5f;
}
// distance to the next intersection centre ahead, and its grid index
static float ahead(const Car &c, int d, int &ix, int &iz) {
    bool vert = d == 0 || d == 2; float a = vert ? c.z : c.x;
    float k = (a - 8) / 96.f, cen; int idx;
    if (d == 1 || d == 2) { idx = (int)ceilf(k - 0.0001f); cen = idx * 96 + 8.f; }
    else { idx = (int)floorf(k + 0.0001f); cen = idx * 96 + 8.f; }
    float dist = fabsf(cen - a);
    if (vert) { iz = idx; ix = (int)floorf((c.x - 8) / 96.f + 0.5f); }
    else { ix = idx; iz = (int)floorf((c.z - 8) / 96.f + 0.5f); }
    return dist;
}
static float obstacle(const Car &c, float look) {
    float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h), best = 1e9f;
    auto test = [&](float x, float z, float w) {
        float dx = x - c.x, dz = z - c.z, f = dx * fx + dz * fz;
        if (f < 1.5f || f > look) return;
        float l = dx * rx + dz * rz;
        if (fabsf(l) < w) best = std::min(best, f);
    };
    const float sp = std::max(3.f, fabsf(carSpeed(c))), mine = CAR_TYPES[c.type].len / 2;
    for (auto &o : cars) if (&o != &c) {
        const float dx = o.x - c.x, dz = o.z - c.z, d2 = dx * dx + dz * dz; if (d2 > look * look + 60) continue; const float f = dx * fx + dz * fz; if (f < 0.5f) continue;
        const float l = dx * rx + dz * rz, al = fabsf(sinf(o.h) * fx + cosf(o.h) * fz), half = al * CAR_TYPES[o.type].len / 2 + (1 - al) * CAR_TYPES[o.type].wid / 2, wide = 2.3f + (1 - al) * (CAR_TYPES[o.type].len - CAR_TYPES[o.type].wid) * 0.35f;
        if (fabsf(l) < wide && f < look + 4) best = std::min(best, std::max(1.5f, f - (half + mine - 5.3f)));   // bumper to bumper, not middle to middle: a fire engine's nine metres long
        const float ov = o.vx * rx + o.vz * rz; if (al > 0.6f || fabsf(ov) < 2 || l * ov > 0) continue;   // coming across: who gets to the crossing point first?
        const float there = fabsf(l) - 2.2f, to = std::max(0.f, there) / fabsf(ov), gone = (fabsf(l) + 2.2f + CAR_TYPES[o.type].len / 2) / fabsf(ov), tm = std::max(0.f, f - mine - 1.6f) / sp, clear = (f + mine + 1.6f) / sp;
        if (tm < gone && clear > to && (to < tm - 0.05f || (fabsf(to - tm) < 0.05f && o.id < c.id) || tm > 1.4f)) best = std::min(best, std::max(1.6f, f - 4.f));
    }
    const bool turning = c.lockT > 0.2f || (c.nextDir >= 0 && c.nextDir != c.dir);
    auto walker = [&](float x, float z, float vx, float vz, float w) {   // where they are, and where they'll be by the time we get there
        test(x, z, w); const float dx = x - c.x, dz = z - c.z, f = dx * fx + dz * fz; if (f < 1.5f || vx * vx + vz * vz < 0.5f) return; const float tt = std::min(f / sp, 1.5f), l = dx * rx + dz * rz, l2 = l + (vx * rx + vz * rz) * tt; if (f < look && l * l2 < 0) best = std::min(best, f); test(x + vx * tt * 0.5f, z + vz * tt * 0.5f, w); test(x + vx * tt, z + vz * tt, w); };
    if (P.car < 0) { const float v = P.speed; walker(P.x, P.z, sinf(P.h) * v, cosf(P.h) * v, 2.0f); }
    for (auto &p : peds::list) if (fabsf(p.x - c.x) < look + 4 && fabsf(p.z - c.z) < look + 4 && p.state != PED_DEAD && p.state != PED_DOWN) { const bool on = p.state == PED_CROSS || p.state == PED_FLEE; walker(p.x, p.z, on ? sinf(p.h) * p.speed : 0, on ? cosf(p.h) * p.speed : 0, on && turning ? 3.0f : 1.8f); }
    return best;
}
extern bool s_wheelman, s_hot;
static CarInput steerTo(Car &c, float tx, float tz, float want, float dt) {
    CarInput in = {0, 0, 0, false};
    float sp = carSpeed(c);
    float d = wrapAngle(atan2f(tx - c.x, tz - c.z) - c.h);
    if (c.reverseT > 0) { c.reverseT -= dt; in.brake = 1; in.steer = d > 0 ? 1.f : -1.f; return in; }
    in.steer = clampf(-d * 2.4f, -1, 1);
    if (fabsf(d) > 1.0f) want = std::min(want, 7.f);
    if (sp < want) in.throttle = clampf((want - sp) / 4.f, 0.25f, 1);
    else if (sp > want + (s_hot ? 1 : 2)) in.brake = clampf((sp - want) / (s_hot ? 3.f : 6.f), 0, 1);
    if (in.throttle > 0 && fabsf(sp) < 0.6f) {
        c.stuckT += dt;
        if (c.stuckT > 1.8f) { c.reverseT = 1.1f; c.stuckT = 0; }
    } else c.stuckT = 0;
    return in;
}
static struct Loud { float x, z, vx, vz; uint32_t id; } loud[6]; static int nLoud = 0;   // whoever's got a siren going
// ---------------------------------------------------------------- roads off the grid (city::drives)
static std::vector<std::vector<float>> s_cross;   // per drive: where a street crosses it
static const std::vector<float> &crossings(int k) {
    if (s_cross.empty()) { s_cross.resize(city::drives.size()); for (size_t i = 0; i < city::drives.size(); i++) { auto &d = city::drives[i]; float in = -1; for (size_t j = 0; j < d.p.size(); j++) { bool r = roadAt(d.p[j].x, d.p[j].z); if (r && in < 0) in = d.s[j]; if (!r && in >= 0) { s_cross[i].push_back((in + d.s[j]) / 2); in = -1; } } } }
    return s_cross[k];
}
static bool joinDrive(Car &c, float maxR) {   // hop onto the nearest one, going the way we're pointing
    int k; float s; if (city::driveDist(c.x, c.z, &k, &s, maxR, false) > 1e8f || !city::drives[k].traffic) return false;
    float x, z, hx, hz; city::at(city::drives[k], s, x, z, hx, hz); c.rib = (int16_t)k; c.ribS = s; c.ribDir = hx * sinf(c.h) + hz * cosf(c.h) >= 0 ? 1 : -1; return true;
}
static void leaveDrive(Car &c) {   // end of the road: into the junction, or onto whatever drive it meets, or round again
    int ix = (int)floorf((c.x - 8) / 96.f + 0.5f), iz = (int)floorf((c.z - 8) / 96.f + 0.5f); float jx = ix * 96 + 8.f, jz = iz * 96 + 8.f;
    if (fabsf(c.x - jx) + fabsf(c.z - jz) < 26) {
        int opts[4], n = 0, best = -1; float bd = -2; for (int d = 0; d < 4; d++) if (validDir(ix, iz, d)) { float k = DX[d] * sinf(c.h) + DZ[d] * cosf(c.h); if (k > -0.5f) opts[n++] = d; if (k > bd) { bd = k; best = d; } }
        if (best >= 0) { c.rib = -1; c.dir = n ? opts[rand() % n] : best; c.nextDir = -1; c.lockT = 1.6f; return; }
    }
    int k = -1; float s = 0; for (size_t i = 0; i < city::drives.size(); i++) { if ((int)i == c.rib || !city::drives[i].traffic) continue; auto &d = city::drives[i]; if (c.x < d.x0 - 16 || c.x > d.x1 + 16 || c.z < d.z0 - 16 || c.z > d.z1 + 16) continue; for (size_t j = 0; j < d.p.size(); j++) { float dx = d.p[j].x - c.x, dz = d.p[j].z - c.z; if (dx * dx + dz * dz < 15 * 15) { k = (int)i; s = d.s[j]; } } }
    if (k >= 0) { auto &d = city::drives[k]; c.rib = (int16_t)k; c.ribS = s; c.ribDir = s < 30 ? 1 : s > d.len() - 30 ? -1 : (rand() & 1 ? 1 : -1); return; }
    c.ribDir = -c.ribDir;
}
static CarInput ribDrive(Car &c, float dt, float speed, bool rude) {
    const city::Drive &d = city::drives[c.rib]; float x, z, hx, hz, L = d.len(); city::at(d, c.ribS, x, z, hx, hz);
    c.ribS += clampf((c.x - x) * hx + (c.z - z) * hz, -12, 12); if (d.loop) c.ribS = fmodf(c.ribS + L, L); else c.ribS = clampf(c.ribS, 0, L);
    city::at(d, c.ribS, x, z, hx, hz); float off = sqrtf((c.x - x) * (c.x - x) + (c.z - z) * (c.z - z));
    if (off > 30) { c.rib = -1; return CarInput{0, 1, 0, false}; }
    float sp = fabsf(carSpeed(c)), left = d.loop ? 1e9f : c.ribDir > 0 ? L - c.ribS : c.ribS;
    if (left < 9) { leaveDrive(c); if (c.rib < 0) { int ix = (int)floorf((c.x - 8) / 96.f + 0.5f), iz = (int)floorf((c.z - 8) / 96.f + 0.5f); return steerTo(c, ix * 96 + 8 + DX[c.dir] * 16, iz * 96 + 8 + DZ[c.dir] * 16, 6, dt); } return CarInput{0, 0.4f, 0, false}; }
    auto wrap = [&](float s) { return d.loop ? fmodf(s + L * 2, L) : clampf(s, 0, L); };
    float look = 7 + sp * 0.55f, tx, tz, ux, uz, vx, vz, q0, q1; city::at(d, wrap(c.ribS + c.ribDir * look), tx, tz, ux, uz); city::at(d, wrap(c.ribS + c.ribDir * (look + 14)), q0, q1, vx, vz);
    float bend = 1 - (hx * vx + hz * vz); speed = std::min(speed, rude ? 34 - bend * 40 : 15.f - bend * 26); speed = std::max(speed, 5.f); if (left < 40) speed = std::min(speed, 6 + left * 0.2f);
    float fx = ux * c.ribDir, fz = uz * c.ribDir, lane = d.half * 0.45f + (c.passT > 0 ? -d.half * 0.9f : 0); if (c.passT > 0) c.passT -= dt;
    if (!rude) for (float s : crossings(c.rib)) {   // somebody coming across? let them
        float a = (s - c.ribS) * c.ribDir; if (d.loop && a < -L / 2) a += L; if (a < 9 || a > 26) continue; float cx, cz, ax, az; city::at(d, s, cx, cz, ax, az);
        bool busy = false; for (auto &o : cars) { if (&o == &c || o.rib == c.rib || o.wrecked) continue; float ox = o.x - cx, oz = o.z - cz, v = -(ox * o.vx + oz * o.vz); if (ox * ox + oz * oz < 26 * 26 && (o.vx * o.vx + o.vz * o.vz > 4) && (v > 0 || ox * ox + oz * oz < 64)) { busy = true; break; } }
        if (busy && c.waitT < 5) { speed = std::min(speed, std::max(0.f, (a - 14) * 0.9f)); c.waitT += dt; }
        break;
    }
    CarInput in = steerTo(c, tx - fz * lane, tz + fx * lane, speed, dt);
    if (!rude) { float ob = obstacle(c, 6 + sp * 1.1f); if (c.waitT < 0) c.waitT += dt; else if (ob < 3.5f + sp * 0.7f) { in.throttle = 0; in.brake = 1; if (sp < 0.5f) { c.waitT += dt; if (c.waitT > 2.6f && c.passT <= 0) { c.passT = 3; c.waitT = -1.4f; } } } else if (speed > 1) c.waitT = std::max(0.f, c.waitT - dt); }
    if (in.brake > 0 && in.throttle <= 0 && c.reverseT <= 0 && carSpeed(c) < 0.8f) { in.brake = 0; in.handbrake = true; c.stuckT = 0; }
    return in;
}
// ---- across open ground: a small distance field over the cells round the goal, for anyone who has to leave the streets
// (a chase through the park, over a bridge, along the beach) or find the way back to them
enum { FN = 96 };
struct Ground { int cx = -999, cz = -999, tx = -1, tz = -1; float t = -99; bool toGoal = false; uint16_t d[FN * FN]; };
static Ground grounds[3]; static int groundNext = 0;
static int groundCost(int t) { return t == world::C_ROAD || t == world::C_DRIVE || t == world::C_BRIDGE ? 8 : t == world::C_WALK ? 28 : t == world::C_PLAZA || t == world::C_PIER ? 14 : t == world::C_PARK || t == world::C_BEACH ? 15 : 0; }
static const Ground &groundTo(const Car &c, float tx, float tz) {
    int gx = (int)(tx / 8), gz = (int)(tz / 8); float ddx = tx - c.x, ddz = tz - c.z; bool goal = ddx * ddx + ddz * ddz < 330 * 330; int cx = goal ? gx : (int)(c.x / 8), cz = goal ? gz : (int)(c.z / 8);
    for (auto &g : grounds) if (g.toGoal == goal && abs(g.cx - cx) < (goal ? 3 : 12) && abs(g.cz - cz) < (goal ? 3 : 12) && abs(g.tx - gx) + abs(g.tz - gz) < (goal ? 3 : 60) && tclock - g.t < (goal ? 0.8f : 2.5f)) return g;
    Ground &g = grounds[groundNext]; groundNext = (groundNext + 1) % 3; g.cx = cx; g.cz = cz; g.tx = gx; g.tz = gz; g.t = tclock; g.toGoal = goal; memset(g.d, 0xff, sizeof g.d);
    static uint8_t cost[FN * FN]; int x0 = cx - FN / 2, z0 = cz - FN / 2; for (int z = 0; z < FN; z++) for (int x = 0; x < FN; x++) cost[z * FN + x] = (uint8_t)groundCost(world::cellAt((x0 + x) * 8 + 4.f, (z0 + z) * 8 + 4.f));
    static uint16_t q[65536]; uint16_t h = 0, t = 0; static uint8_t inq[FN * FN]; memset(inq, 0, sizeof inq);
    auto push = [&](int i, int d) { if (d < g.d[i]) { g.d[i] = (uint16_t)d; if (!inq[i]) { inq[i] = 1; q[t++] = (uint16_t)i; } } };
    if (goal) { for (int r = 0; r < 6 && h == t; r++) for (int b = -r; b <= r; b++) for (int a = -r; a <= r; a++) { int x = gx - x0 + a, z = gz - z0 + b; if (x >= 0 && z >= 0 && x < FN && z < FN && cost[z * FN + x]) push(z * FN + x, 0); } }
    else for (int i = 0; i < FN * FN; i++) { float wx = (x0 + i % FN) * 8 + 4.f, wz = (z0 + i / FN) * 8 + 4.f; if (cost[i] == 8 && roadAt(wx, wz)) push(i, (int)(sqrtf((wx - tx) * (wx - tx) + (wz - tz) * (wz - tz)))); }   // any street will do, the nearer the goal the better
    while (h != t) { int i = q[h++], x = i % FN, z = i / FN; inq[i] = 0; static const int AX[4] = {1, -1, 0, 0}, AZ[4] = {0, 0, 1, -1}; for (int k = 0; k < 4; k++) { int nx = x + AX[k], nz = z + AZ[k]; if (nx < 0 || nz < 0 || nx >= FN || nz >= FN) continue; int j = nz * FN + nx; if (cost[j]) push(j, g.d[i] + cost[i]); } }
    return g;
}
static bool groundDrive(Car &c, float dt, float tx, float tz, float speed, CarInput &out) {
    const Ground &g = groundTo(c, tx, tz); int x = (int)(c.x / 8) - g.cx + FN / 2, z = (int)(c.z / 8) - g.cz + FN / 2; if (x < 1 || z < 1 || x >= FN - 1 || z >= FN - 1) return false;
    int steps = world::drivable(world::cellAt(c.x, c.z)) ? 3 + (int)(fabsf(carSpeed(c)) * 0.12f) : 2;   // up on the kerb: straight back down to the road, not along it
    if (g.d[z * FN + x] == 0xffff) { int b = -1; for (int k = 0; k < 9; k++) { int nx = x + k % 3 - 1, nz = z + k / 3 - 1; if (g.d[nz * FN + nx] != 0xffff && (b < 0 || g.d[nz * FN + nx] < g.d[b])) b = nz * FN + nx; } if (b < 0) return false; x = b % FN; z = b / FN; }
    // looked at eight times a second, not sixty: it's a lot of asking what's solid
    struct Look { uint32_t id = 0; float t = -9, x = 0, z = 0, v = 0; bool goal = false; }; static Look looks[12]; static int lookNext = 0; Look *lk = 0; for (auto &q : looks) if (q.id == c.id) lk = &q; if (lk && tclock - lk->t < 0.12f && tclock >= lk->t && g.toGoal == lk->goal) { out = steerTo(c, lk->x, lk->z, std::min(speed, lk->v), dt); return true; } if (!lk) { lk = &looks[lookNext]; lookNext = (lookNext + 1) % 12; lk->id = c.id; }
    const float ox = (g.cx - FN / 2) * 8.f, oz = (g.cz - FN / 2) * 8.f; auto straight = [&](int tx_, int tz_) {   // nothing solid on the way there, for either side of the car
        const float ex = ox + tx_ * 8 + 4 - c.x, ez = oz + tz_ * 8 + 4 - c.z, l = sqrtf(ex * ex + ez * ez) + 1e-3f; for (float s = 3; s < l; s += 2.5f) for (int k = -1; k <= 1; k += 2) { const int qx = (int)((c.x + ex / l * s - ez / l * 1.5f * k - ox) / 8), qz = (int)((c.z + ez / l * s + ex / l * 1.5f * k - oz) / 8); if (qx < 0 || qz < 0 || qx >= FN || qz >= FN || g.d[qz * FN + qx] == 0xffff) return false; if (k < 0 && s < 20) { float px, pz; const float ux = c.x + ex / l * s, uz = c.z + ez / l * s; if (world::collide(ux, uz, 1.5f, 0.6f, world::height(ux, uz), px, pz)) return false; } } return true; };
    int kx = x, kz = z; for (int s = 0; s < steps + 2; s++) { int bx = x, bz = z; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) { int nx = x + a, nz = z + b; if (nx < 0 || nz < 0 || nx >= FN || nz >= FN || g.d[nz * FN + nx] >= g.d[bz * FN + bx]) continue; if (a && b && (g.d[z * FN + nx] == 0xffff || g.d[nz * FN + x] == 0xffff)) continue; bx = nx; bz = nz; } if (bx == x && bz == z) break; x = bx; z = bz; if (s > 0 && !straight(x, z)) { speed = std::min(speed, 11.f); break; } kx = x; kz = z; }
    if (!world::drivable(world::cellAt(c.x, c.z))) speed = std::min(speed, 16.f);   // it's a pavement, or somebody's flower bed
    x = kx; z = kz; { const float dx = ox + x * 8 + 4 - c.x, dz = oz + z * 8 + 4 - c.z, a = fabsf(wrapAngle(atan2f(dx, dz) - c.h)); if (a > 0.35f && dx * dx + dz * dz < 26 * 26) speed = std::min(speed, 13.f); }   // it doubles back round a corner: not flat out
    const bool near = g.d[z * FN + x] < 8 && g.toGoal; *lk = {c.id, tclock, near ? tx : ox + x * 8 + 4.f, near ? tz : oz + z * 8 + 4.f, near ? speed : std::min(speed, 24.f), g.toGoal};
    out = steerTo(c, lk->x, lk->z, lk->v, dt);
    return true;
}
static int routeDir(int dir, int ix, int iz, float tx, float tz, bool avoidCops);
// pick the exit from intersection (ix,iz): random for traffic, toward target for pursuit
static int choose(const Car &c, int ix, int iz, bool pursue, float tx, float tz) {
    int opts[4], n = 0, back = (c.dir + 2) & 3;
    for (int d = 0; d < 4; d++) if (d != back && validDir(ix, iz, d)) opts[n++] = d;
    if (!n) return validDir(ix, iz, back) ? back : back;
    if (pursue || s_wheelman) { int d = routeDir(c.dir, ix, iz, tx, tz, s_wheelman && s_hot && c.ai == AI_CREW); if (d >= 0) return d; }
    if (pursue) {
        float cx = ix * 96 + 8.f, cz = iz * 96 + 8.f, best = 1e18f; int bd = opts[0];
        for (int i = 0; i < n; i++) {
            float nx = cx + DX[opts[i]] * 96, nz = cz + DZ[opts[i]] * 96;
            float s = (nx - tx) * (nx - tx) + (nz - tz) * (nz - tz) - (opts[i] == c.dir ? 400.f : 0.f);
            if (s < best) { best = s; bd = opts[i]; }
        }
        return bd;
    }
    for (int i = 0; i < n; i++) if (opts[i] == c.dir && rnd() < 0.55f) return opts[i];
    return opts[rand() % n];
}
static bool routeGuide = false;
bool s_hot = false;        // ...and in a hurry: a getaway, or a cruiser on its way to you
bool s_wheelman = false;   // a sister at the wheel: right lane, planned route, overtakes, rolls lights when it's clear
// ---- route planner: distance-to-goal over the street grid. Junctions are nodes; the goal sits somewhere along an edge
enum { GN = world::SIZE / 96 + 1 };
static uint8_t edgeMask[GN][GN]; static bool edgesReady = false;
struct Field { int ax = -1, az = -1, bx = -1, bz = -1, off = -1; float t = -99; bool avoid = false; uint16_t d[GN][GN]; };
static Field fields[6]; static int fieldNext = 0;
static void goalEdge(float tx, float tz, int &ax, int &az, int &bx, int &bz, float &da, float &db) {
    float u = (tx - 8) / 96.f, v = (tz - 8) / 96.f, ru = floorf(u + 0.5f), rv = floorf(v + 0.5f);
    if (fabsf(u - ru) < fabsf(v - rv)) { ax = bx = (int)ru; az = (int)floorf(v); bz = az + 1; da = (v - az) * 96; }
    else { az = bz = (int)rv; ax = (int)floorf(u); bx = ax + 1; da = (u - ax) * 96; }
    db = 96 - da; int m = GN - 1;
    ax = std::max(0, std::min(m, ax)); bx = std::max(0, std::min(m, bx)); az = std::max(0, std::min(m, az)); bz = std::max(0, std::min(m, bz));
    if (edgesReady && !((edgeMask[ax][az] >> (bx > ax ? 1 : 2)) & 1)) {   // no street there (a hill, a park, a double block): make for the nearest corner that has one
        int best = -1; float bd = 1e18f; for (int r = 0; r < 14 && (best < 0 || r * 96.f * r * 96.f < bd); r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { if (std::max(abs(i), abs(j)) != r) continue; int x = (int)(u + 0.5f) + i, z = (int)(v + 0.5f) + j; if (x < 0 || z < 0 || x > m || z > m || !edgeMask[x][z]) continue; float ex = (x - u) * 96, ez = (z - v) * 96, d = ex * ex + ez * ez; if (d < bd) { bd = d; best = x * GN + z; } }
        if (best >= 0) { ax = bx = best / GN; az = bz = best % GN; da = db = sqrtf(bd); }
    }
}
static const Field &fieldTo(float tx, float tz, bool avoidCops) {
    if (!edgesReady) { edgesReady = true; for (int x = 0; x < GN; x++) for (int z = 0; z < GN; z++) { edgeMask[x][z] = 0; for (int d = 0; d < 4; d++) if (validDir(x, z, d)) edgeMask[x][z] |= 1 << d; } }
    int ax, az, bx, bz; float da, db; goalEdge(tx, tz, ax, az, bx, bz, da, db); int off = (int)(da / 12);
    for (auto &f : fields) if (f.ax == ax && f.az == az && f.bx == bx && f.bz == bz && f.off == off && f.avoid == avoidCops && (!avoidCops || tclock - f.t < 1.5f)) return f;
    Field &f = fields[fieldNext]; fieldNext = (fieldNext + 1) % 6;
    f.ax = ax; f.az = az; f.bx = bx; f.bz = bz; f.off = off; f.avoid = avoidCops; f.t = tclock;
    memset(f.d, 0xff, sizeof f.d);
    static uint8_t heat[GN][GN];
    if (avoidCops) { memset(heat, 0, sizeof heat); for (auto &o : cars) if (o.cop && !o.wrecked) { int x = (int)floorf((o.x - 8) / 96 + 0.5f), z = (int)floorf((o.z - 8) / 96 + 0.5f); if (x >= 0 && z >= 0 && x < GN && z < GN) heat[x][z] = 1; } }
    static uint16_t q[8192]; int h = 0, t = 0; static uint8_t inq[GN][GN]; memset(inq, 0, sizeof inq);
    auto push = [&](int x, int z, int d) { if (d < f.d[x][z]) { f.d[x][z] = (uint16_t)d; if (!inq[x][z]) { inq[x][z] = 1; q[t] = (uint16_t)(x * GN + z); t = (t + 1) & 8191; } } };
    push(ax, az, (int)da); push(bx, bz, (int)db);
    while (h != t) {
        int n = q[h]; h = (h + 1) & 8191; int x = n / GN, z = n % GN; inq[x][z] = 0;
        for (int d = 0; d < 4; d++) {   // from the neighbour that can drive here
            int nx = x - (int)DX[d], nz = z - (int)DZ[d]; if (nx < 0 || nz < 0 || nx >= GN || nz >= GN || !((edgeMask[nx][nz] >> d) & 1)) continue;
            push(nx, nz, f.d[x][z] + 96 + (avoidCops && heat[x][z] ? 340 : 0));
        }
    }
    return f;
}
// best way out of junction (ix,iz) for (tx,tz); -1 if the goal can't be reached from here
static int routeDir(int dir, int ix, int iz, float tx, float tz, bool avoidCops) {
    if (ix < 0 || iz < 0 || ix >= GN || iz >= GN) return -1;
    const Field &f = fieldTo(tx, tz, avoidCops); int best = -1, back = (dir + 2) & 3; float bc = 1e9f;
    int ax, az, bx, bz; float da, db; goalEdge(tx, tz, ax, az, bx, bz, da, db);
    for (int d = 0; d < 4; d++) {
        if (!((edgeMask[ix][iz] >> d) & 1)) continue;
        int nx = ix + (int)DX[d], nz = iz + (int)DZ[d]; if (nx < 0 || nz < 0 || nx >= GN || nz >= GN) continue;
        float k = f.d[nx][nz] == 0xffff ? 1e8f : f.d[nx][nz] + 96.f;
        if (ix == ax && iz == az && nx == bx && nz == bz) k = da; else if (ix == bx && iz == bz && nx == ax && nz == az) k = db;   // the goal's on this very block
        if (d == back) k += 220; else if (d != dir) k += avoidCops ? -22 : 14;   // with somebody on her tail every corner's one he's got to come round before he can see her again
          // turning costs a little, turning round a lot
        if (k < bc) { bc = k; best = d; }
    }
    return bc < 1e7f ? best : -1;
}
static void getawayHome(float &x, float &z) { crew::getawayTarget(x, z); }   // laneDrive picks turns toward (tx,tz) but still drives by the rules
static bool laneClear(const Car &c, int d) {   // nobody coming the other way, nobody alongside
    float dx = DX[d], dz = DZ[d], lx = dz, lz = -dx;
    for (auto &o : cars) { if (&o == &c) continue; float ox = o.x - c.x, oz = o.z - c.z, f = ox * dx + oz * dz, l = ox * lx + oz * lz; if (fabsf(l - 7) < 3 && f > -8 && f < 42) return false; }
    return true;
}
int lightsMet = 0, lightsRun = 0;
static bool s_polite = false;   // one of the girls with no reason to hurry: lights, queues, the lot
// not yet. Somebody's coming the other way and she's turning across him, or there's a lunatic about to go through this junction whichever way he's pointing
static bool holdOn(const Car &c, float dist, int ix, int iz) {
    const float jx = ix * 96 + 8.f, jz = iz * 96 + 8.f, fx = DX[c.dir], fz = DZ[c.dir]; const bool left = c.nextDir == ((c.dir + 3) & 3);
    for (auto &o : cars) { if (&o == &c || o.wrecked) continue; const float ox = jx - o.x, oz = jz - o.z, v = sqrtf(o.vx * o.vx + o.vz * o.vz); if (v < 4 || ox * ox + oz * oz > 75 * 75) continue; const float to = (ox * o.vx + oz * o.vz) / v, off = fabsf(ox * o.vz - oz * o.vx) / v; if (off > 9 || to < -3) continue;   // is he going through it, and when
        const float along = (o.vx * fx + o.vz * fz) / v, t = to / v; if (along > 0.7f) continue; if (left && along < -0.7f && !(o.nextDir >= 0 && o.nextDir != o.dir) && t < 2.3f) return true; if (v > 19 && t < 1.7f) return true; }
    (void)dist; return false;
}
static CarInput laneDrive(Car &c, float dt, bool pursue, float tx, float tz, float speed) {
    if (c.lockT > 0) c.lockT -= dt;
    // off the road grid (pushed onto a sidewalk, spawned oddly): head for the nearest intersection
    if (c.rib >= 0) { if (c.ai == AI_TRAFFIC || c.ai == AI_FLEE) return ribDrive(c, dt, speed, c.ai == AI_FLEE); c.rib = -1; }
    if (!roadAt(c.x, c.z)) {
        if (c.ai == AI_TRAFFIC && joinDrive(c, 13)) return ribDrive(c, dt, speed, false);
        if (c.ai != AI_TRAFFIC && (tx != 0 || tz != 0)) { CarInput in; if (groundDrive(c, dt, tx, tz, speed, in)) return in; }
        float ix = floorf((c.x - 8) / 96.f + 0.5f) * 96 + 8, iz = floorf((c.z - 8) / 96.f + 0.5f) * 96 + 8;
        if (fabsf(c.x - ix) < 12 && fabsf(c.z - iz) < 12) c.dir = headingDir(c.h);
        return steerTo(c, ix, iz, 6, dt);
    }
    {   // is this the street she thinks it is? Coming out of a chase or back off the pavement she might be on the one that crosses it
        const float mx = c.x - floorf(c.x / 96.f) * 96, mz = c.z - floorf(c.z / 96.f) * 96; const bool ns = mx < 16, ew = mz < 16, up = c.dir == 0 || c.dir == 2;
        if (ns != ew && up != ns) { c.dir = ns ? (cosf(c.h) > 0 ? 2 : 0) : (sinf(c.h) > 0 ? 1 : 3); c.nextDir = -1; c.lockT = 0; c.passT = 0; }
    }
    int ix, iz;
    float dist = ahead(c, c.dir, ix, iz);
    if (c.nextDir < 0 && dist < 36 && c.lockT <= 0) c.nextDir = choose(c, ix, iz, pursue || routeGuide, tx, tz);
    if (c.ai == AI_TRAFFIC && dist < 7 && c.lockT <= 0) {   // a drive leaves from this junction: some take it, and all do if it's the only way on
        bool end; int k = city::driveAt(ix, iz, end); if (k >= 0 && (rnd() < 0.5f || !validDir(ix, iz, c.nextDir >= 0 ? c.nextDir : c.dir) || c.nextDir == ((c.dir + 2) & 3))) { c.rib = (int16_t)k; c.ribS = end ? city::drives[k].len() : 0; c.ribDir = end ? -1 : 1; c.nextDir = -1; return ribDrive(c, dt, speed, false); }
    }
    if (c.nextDir >= 0 && dist < (s_hot && c.nextDir == ((c.dir + 1) & 3) ? 10.5f : 7.f) && c.lockT <= 0) {   // a right-hander's tight: turn in early
        c.dir = c.nextDir; c.nextDir = -1; c.lockT = 1.5f; }
    int d = c.dir;
    float sp = fabsf(carSpeed(c)), look = 7 + sp * 0.55f;
    bool vert = d == 0 || d == 2;
    float cx = floorf((c.x - 8) / 96.f + 0.5f) * 96, cz = floorf((c.z - 8) / 96.f + 0.5f) * 96;
    float off = laneOff(d, pursue);
    if (s_wheelman && !pursue) {
        // who's in front, and can we get round them?
        float dx = DX[d], dz = DZ[d], lx = dz, lz = -dx, lead = 1e9f, leadV = 0, reach = 14 + sp * 1.7f; bool leftClear = true, heavy = false;   // (lx,lz) = her left
        for (auto &o : cars) {
            if (&o == &c) continue; float ox = o.x - c.x, oz = o.z - c.z, f = ox * dx + oz * dz, l = ox * lx + oz * lz, v = o.vx * dx + o.vz * dz;
            float lane = l;
            if (f > 1.f && f < reach && fabsf(lane) < 2.5f + (CAR_TYPES[o.type].wid - 1.9f) * 0.5f && f < lead) { lead = f; leadV = v; heavy = CAR_TYPES[o.type].mass > 2.2f; }
            float ol = l - (c.passT > 0 ? 0 : 7.f);
            if (fabsf(ol) < 2.9f && f > -7 && f < (v < -2 ? reach * 2.3f : reach * 1.1f)) leftClear = false;
        }
        bool junction = dist < 26 + sp * 0.6f;
        if (c.passT > 0) c.passT -= dt;
        else if (lead < reach && leadV < speed - (s_hot ? 1.5f : 4.f) && leftClear && (!junction || s_hot) && c.lockT <= 0 && !s_polite) c.passT = 1.1f + 12.f / std::max(6.f, sp);
        if (c.passT > 0) off = 16 - off;
        if (lead < reach) {   // match their speed with a gap, unless we're already pulling out round them
            float gap = lead - 5.5f, v = std::max(0.f, leadV) + std::max(0.f, gap) * 0.75f;
            if (gap < 0.3f && leadV < 1) v = 0;
            if (s_hot) {   // no queueing in a getaway: squeeze by on whichever side has room, or put a shoulder into it
                float whole = speed; speed = std::min(speed, std::max(v, 17.f)); if (c.passT <= 0 && leadV < whole - 6 && lead < 16) off += off > 8 ? 1.0f : -1.0f;   // up on the kerb side
            } else speed = std::min(speed, c.passT > 0 && lead > 7 ? std::max(v, 7.f) : v);
            if (s_hot && heavy) speed = std::min(speed, std::max(v, c.passT > 0 ? 9.f : 3.f));   // a cable car doesn't move over for anybody
            if (sp < 0.6f && leadV < 0.6f) { c.waitT += dt; if (c.waitT > (s_polite ? 12.f : 1.6f)) { c.waitT = 0; if (leftClear) c.passT = 2.2f; else if (lead < 7) c.reverseT = 0.9f; } } else c.waitT = 0;   // stuck behind something parked: go round it
        }
        for (auto &p : peds::list) if (p.state != PED_DEAD && p.state != PED_DOWN && !s_hot) {   // she doesn't mow people down on the way to the shops
            float ox = p.x - c.x, oz = p.z - c.z, f = ox * dx + oz * dz, l = ox * lx + oz * lz; if (f > 1 && f < 5 + sp * 0.9f && fabsf(l) < 1.9f) speed = std::min(speed, std::max(2.2f, (f - 4.f) * 0.9f)); }
        if (P.car < 0 && !s_hot) { const float ox = P.x - c.x, oz = P.z - c.z, f = ox * dx + oz * dz, l = ox * lx + oz * lz; if (f > 1 && f < 6 + sp * 1.1f && fabsf(l) < 2.1f) speed = std::min(speed, std::max(0.f, (f - 5.f) * 0.9f)); }   // nor you
    }
    if (!s_wheelman && c.passT > 0) { c.passT -= dt; if (dist > 16) off = pursue ? off : 16 - off; else c.passT = 0; }   // going round something parked in the lane
    float tgx = vert ? cx + off : c.x + DX[d] * look;
    float tgz = vert ? c.z + DZ[d] * look : cz + off;
    if (s_wheelman && c.nextDir < 0 && dist < 55 && c.lockT <= 0) c.nextDir = choose(c, ix, iz, true, tx, tz);   // decide early, brake early
    if (s_wheelman && c.nextDir >= 0 && c.nextDir != d) speed = std::min(speed, (c.nextDir == ((d + 2) & 3) ? 5.f : s_hot ? (c.nextDir == ((d + 1) & 3) ? 9.f : 13.f) : 9.5f) + std::max(0.f, dist - 10) * (s_hot ? 0.7f : 0.55f));
    else if (c.nextDir >= 0 && c.nextDir != d && dist < 34) speed = std::min(speed, (pursue ? 13.f : 6.5f) + std::max(0.f, dist - 11) * 0.45f);   // ease off into the turn
    // red light: stop at the line (pursuing cops blow straight through)
    bool atRed = false;
    if (!pursue && dist > 9.5f && dist < 30 && world::signalized(ix, iz)) {
        int st = signal(ix, iz, vert ? 0 : 1);
        bool stop = st == 0 || (st == 2 && dist > 16);
        if (stop && s_wheelman && !s_polite) {   // anyone coming across? if not she slows, looks and goes
            bool cross = false; float jx = ix * 96 + 8.f, jz = iz * 96 + 8.f;
            for (auto &o : cars) { if (&o == &c) continue; float ox = o.x - jx, oz = o.z - jz, cv = vert ? o.vx : o.vz, cp = vert ? ox : oz, al = vert ? oz : ox; if (fabsf(al) < 9 && fabsf(cp) < 30 && fabsf(cv) > 3 && cp * cv < 20) { cross = true; break; } }
            stop = cross && !s_hot;
            if (!s_hot) speed = std::min(speed, 10.f + std::max(0.f, dist - 10) * 0.4f); else if (cross) speed = std::min(speed, 14.f + std::max(0.f, dist - 10) * 0.5f);
        }
        if (stop) { speed = std::min(speed, std::max(0.f, (dist - 13.5f) * 0.9f)); atRed = true; }
    }
    if (c.ai == AI_TRAFFIC && !pursue && !atRed && dist > 8.5f && dist < 15 && c.lockT <= 0) { if (c.holdT < 4.5f && holdOn(c, dist, ix, iz)) { c.holdT += dt; speed = std::min(speed, std::max(0.f, (dist - 11.5f) * 0.9f)); atRed = dist < 13; } } else c.holdT = 0;
    if (!pursue && world::signalized(ix, iz) && dist < 9.5f && dist + sp * dt >= 9.5f) { lightsMet++; if (signal(ix, iz, vert ? 0 : 1) == 0) lightsRun++; }   // test harness: who runs reds
    if (c.ai == AI_TRAFFIC && !pursue) {   // a siren behind: over to the kerb and let it by. One coming the other way: ease off and give it room
        const float fx = DX[d], fz = DZ[d]; for (int i = 0; i < nLoud; i++) { const Loud &q = loud[i]; if (q.id == c.id) continue; const float ox = c.x - q.x, oz = c.z - q.z, f = ox * fx + oz * fz, l = fabsf(ox * fz - oz * fx), v = q.vx * fx + q.vz * fz; if (v > 3 ? f > -4 && f < 52 && l < 8 : v < -3 && f < 0 && f > -34 && l < 12) c.yieldT = std::max(c.yieldT, v > 0 ? 1.0f : 0.4f); }
        if (c.yieldT > 0) { c.yieldT -= dt; if (dist > 15) { const float e = off > 8 ? 1.9f : -1.9f; if (vert) tgx += e; else tgz += e; speed = std::min(speed, sp > 6 ? 5.f : 2.0f); if (sp < 2.4f && fabsf((vert ? c.x - cx : c.z - cz) - off - e) < 0.7f) speed = 0; } }
    }
    static const bool lg = getenv("SF_LANELOG") != 0; if (lg && c.ai == AI_PURSUIT) printf("LANE %u %.2f pos %.1f %.1f h %.2f sp %.1f want %.1f dir %d next %d dist %.1f lock %.1f pass %.1f to %.1f %.1f rev %.1f\n", c.id, tclock, c.x, c.z, c.h, carSpeed(c), speed, c.dir, c.nextDir, dist, c.lockT, c.passT, tgx, tgz, c.reverseT);
    CarInput in = steerTo(c, tgx, tgz, speed, dt); if (speed <= 0 && c.yieldT > 0) { in.throttle = 0; in.brake = 1; c.stuckT = c.waitT = 0; }
    if (atRed && dist < 15) { in.throttle = 0; in.brake = 1; c.stuckT = 0; }
    // brake for things in our lane (pursuers only care when slow)
    if (!pursue && !s_wheelman) {   // pursuing cops shove through traffic instead of queueing
        float ob = obstacle(c, 6 + sp * 1.1f);
        if (c.waitT < 0) c.waitT += dt; // impatience window: ignore and nudge through
        else if (ob < 3.5f + sp * 0.7f) {
            in.throttle = 0; in.brake = 1;
            if (sp < 0.5f) { c.waitT += dt; if (c.waitT > 2.4f && c.passT <= 0 && dist > 34 && laneClear(c, d)) { c.passT = 3.f; c.waitT = -0.6f; } if (c.waitT > 5) c.waitT = -1.5f; }
        } else c.waitT = 0;
    }
    if (in.brake > 0 && in.throttle <= 0 && c.reverseT <= 0 && carSpeed(c) < 0.8f) { in.brake = 0; in.handbrake = true; c.stuckT = 0; }   // stopped means stopped: brake alone would select reverse
    return in;
}
static bool exitDrive(Car &c, float dt, float tx, float tz, CarInput &out, bool quick, bool wedged);
// going straight at somebody: no faster than she'll go round to them, round whatever's in between, and not on top of each other
static CarInput hunt(Car &c, float tx, float tz, float want, float dt) {
    const float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h), sp = fabsf(carSpeed(c)), dx = tx - c.x, dz = tz - c.z, d = sqrtf(dx * dx + dz * dz) + 1e-3f, a = wrapAngle(atan2f(dx, dz) - c.h);
    const float bend = fabsf(sinf(clampf(a, -PI / 2, PI / 2))); if (bend > 0.08f && d > 5) want = std::min(want, std::max(9.f, sqrtf(11.f * d / bend)));
    float best = 1e9f, side = 0, push = 0; for (auto &o : cars) {
        if (&o == &c || o.wrecked || (P.car >= 0 && &o == &cars[P.car])) continue; float ox = o.x - c.x, oz = o.z - c.z; if (ox * ox + oz * oz > 45 * 45) continue; const bool pal = o.ai == c.ai; const float f0 = ox * fx + oz * fz, l0 = ox * rx + oz * rz;
        if (pal) { if (fabsf(f0) < 6.5f && fabsf(l0) < 3.6f) push += l0 > 0 ? -0.35f : 0.35f; else if (f0 > 0 && f0 < 7 + sp * 0.35f && fabsf(l0) < 2.0f) { want = std::min(want, std::max(8.f, o.vx * fx + o.vz * fz + (f0 - 7) * 0.8f)); push += (c.id & 1 ? 0.18f : -0.18f); } continue; }   // a car's length, and one each side
        const float tt = clampf(f0 / (sp + 1), 0, 1.2f); ox += o.vx * tt; oz += o.vz * tt; const float f = ox * fx + oz * fz, l = ox * rx + oz * rz; if (f < 2 || f > 8 + sp * 1.1f || f > d - 4 || f > best) continue; const float w = 2.2f + CAR_TYPES[o.type].wid / 2; if (fabsf(l) > w) continue; best = f; side = l; }
    CarInput in = steerTo(c, tx, tz, want, dt); if (c.reverseT > 0) return in;
    if (best < 1e8f) { in.steer = clampf(in.steer + (side > 0 ? 1.f : -1.f) * (0.35f + 0.65f * (1 - best / (8 + sp * 1.1f))) , -1, 1); if (best < 5 + sp * 0.3f && sp > 12) { in.throttle = 0; in.brake = 0.5f; } }
    in.steer = clampf(in.steer - push, -1, 1); return in;
}
static CarInput pursuit(Car &c, float dt) {
    float tx, tz, pvx = 0, pvz = 0; bool live;
    police::chaseTarget(c, tx, tz, live);   // you if they can see you, else the search round your last known spot
    if (!live) { s_wheelman = true; CarInput in = laneDrive(c, dt, false, tx, tz, 20.f); s_wheelman = false; return in; }   // searching: cruise the area, don't wreck it
    if (P.car >= 0) { pvx = cars[P.car].vx; pvz = cars[P.car].vz; }
    tx += pvx * 0.6f; tz += pvz * 0.6f;
    float dx = tx - c.x, dz = tz - c.z, dist = sqrtf(dx * dx + dz * dz);
    float top = CAR_TYPES[c.type].top;
    bool playerSlow = P.car < 0 || fabsf(carSpeed(cars[P.car])) < 2.f;
    c.why = 5; { CarInput in; if (exitDrive(c, dt, tx, tz, in, true, true)) return in; }   // wedged between a tree and a wall: sort that out first
    // close enough to bail out and arrest
    if (playerSlow && dist < 16 && c.crewOut == 0 && fabsf(carSpeed(c)) < 9) {
        peds::spawnCops(c, police::stars() >= 3 ? 2 : 1);
        c.ai = AI_IDLE;
        return CarInput{0, 1, 0, true};
    }
    // open road all the way to them: go straight at them (ramming), otherwise navigate the grid
    bool direct = dist < 120;
    if (direct) {
        int n = (int)(dist / 3.f);
        for (int i = 1; i < n && direct; i++) {
            float t = i / (float)n, x = c.x + dx * t, z = c.z + dz * t;
            uint8_t cell = world::cellAt(x, z);
            bool open = world::drivable(cell) || cell == world::C_PLAZA;
            if (!open && (dist * (1 - t) > 14 || world::blocksShot(x, z, c.y + 1))) direct = false;
        }
    }
    if (direct && police::stars() == 1 && P.car >= 0 && !playerSlow) {   // CTW one star: they tail you at a distance, no ramming
        Car &pc = cars[P.car];
        float psp = fabsf(carSpeed(pc)), bx = pc.x - sinf(pc.h) * 11, bz = pc.z - cosf(pc.h) * 11;
        float ex = bx - c.x, ez = bz - c.z, ed = sqrtf(ex * ex + ez * ez);
        c.why = 4; return hunt(c, bx, bz, std::min(top * 0.7f, psp + std::min(ed * 0.4f, 8.f)), dt);
    }
    if (direct) {
        if (police::stars() >= 3 && P.car >= 0 && !playerSlow && dist < 24) {   // line up on your back wheel, then cut in (PIT)
            Car &pc = cars[P.car];
            float fx = sinf(pc.h), fz = cosf(pc.h), rx = cosf(pc.h), rz = -sinf(pc.h);
            float ox = c.x - pc.x, oz = c.z - pc.z, lat = ox * rx + oz * rz, lon = ox * fx + oz * fz, side = lat > 0 ? 1.f : -1.f;
            if (lon < 1.5f) { float off = lon < -4.5f ? 2.6f : 0.4f; tx = pc.x + pc.vx * 0.3f - fx * 1.4f + rx * side * off; tz = pc.z + pc.vz * 0.3f - fz * 1.4f + rz * side * off; }
        }
        float want = top; if (P.car >= 0 && (police::stars() == 2 || P.passenger)) want = std::min(top, fabsf(carSpeed(cars[P.car])) + 5 + std::max(0.f, dist - 12) * 0.5f);   // two stars: they lean on you, they don't launch themselves at you
        c.why = 1; return hunt(c, tx, tz, playerSlow ? std::min(top, dist * 0.8f + 4) : want, dt);
    }
    c.why = 2; if (dist < 330 && !roadAt(tx, tz)) { CarInput in; c.rib = -1; if (groundDrive(c, dt, tx, tz, std::min(top, playerSlow ? 16.f : 32.f), in)) return in; }   // you've left the streets: so do they
    c.why = 3; s_wheelman = s_hot = true; CarInput in = laneDrive(c, dt, false, tx, tz, std::min(top, 34.f)); s_wheelman = s_hot = false;   // planned route, weaving through traffic
    return in;
}
// gunfire nearby: civilian drivers floor it
void panic(float x, float z, float r) {
    for (auto &c : cars) {
        if (c.ai != AI_TRAFFIC || !c.hasDriver || c.cop || c.driven || c.siren) continue;
        float dx = c.x - x, dz = c.z - z;
        if (dx * dx + dz * dz < r * r) { c.ai = AI_FLEE; c.panicT = 6 + (rand() % 100) / 25.f; }
    }
}
// vigilante targets: run away from the player, blowing every light
static CarInput flee(Car &c, float dt) {
    float dx = c.x - P.x, dz = c.z - P.z, l = sqrtf(dx * dx + dz * dz) + 1e-3f;
    float tx = c.x + dx / l * 600, tz = c.z + dz / l * 600;
    float sp = l < 60 ? 34.f : l < 140 ? 26.f : 18.f;
    return laneDrive(c, dt, true, tx, tz, std::min(sp, CAR_TYPES[c.type].top * 0.92f));
}
// gang cars (ambushes): like a pursuit, but they never get out - they ram and their passenger shoots (jobs/extras)
static CarInput gangChase(Car &c, float dt) {
    float tx = P.x, tz = P.z;
    if (P.car >= 0) { tx += cars[P.car].vx * 0.5f; tz += cars[P.car].vz * 0.5f; }
    float dx = tx - c.x, dz = tz - c.z, d = sqrtf(dx * dx + dz * dz), top = CAR_TYPES[c.type].top;
    { CarInput in; if (exitDrive(c, dt, tx, tz, in, true, true)) return in; }
    if (d < 70 && !world::blocksShot(c.x + (tx - c.x) * 0.5f, c.z + (tz - c.z) * 0.5f, c.y + 1)) return hunt(c, tx, tz, std::min(top, d * 0.7f + 8), dt);
    return laneDrive(c, dt, true, tx, tz, std::min(top, 34.f));
}
// ---- following the line on the map. Anyone driving you somewhere (one of the girls, a cabbie) takes the very route the GPS draws, diagonals,
// waterfront and park roads included, in the right-hand lane, stopping at lights and going round whoever's parked in the way
struct Route { uint32_t id = 0; float gx = 0, gz = 0, at = 0, len = 0, t = 0, jamT = 0; std::vector<V3> p; };   // p.y: how far along each corner is
static Route routes[4]; static int routeNext = 0;
static void routeAt(const Route &r, float s, float &x, float &z, float &hx, float &hz) {
    size_t i = 1; while (i + 1 < r.p.size() && r.p[i].y < s) i++; const V3 &a = r.p[i - 1], &b = r.p[i]; const float l = std::max(0.01f, b.y - a.y), k = clampf((s - a.y) / l, 0, 1); x = a.x + (b.x - a.x) * k; z = a.z + (b.z - a.z) * k; hx = (b.x - a.x) / l; hz = (b.z - a.z) / l;
}
static bool pathDrive(Car &c, float dt, float tx, float tz, float speed, bool hot, CarInput &out) {
    Route *r = 0; for (auto &q : routes) if (q.id == c.id) r = &q; if (!r) { r = &routes[routeNext]; routeNext = (routeNext + 1) & 3; r->id = c.id; r->p.clear(); }
    r->t += dt; const float sp = fabsf(carSpeed(c)); float x, z, hx, hz;
    auto plan = [&] { std::vector<V3> q; gps::line(c.x, c.z, tx, tz, q, c.h); r->p.clear(); float s = 0; for (size_t i = 0; i < q.size(); i++) { if (i) { const float l = sqrtf((q[i].x - q[i - 1].x) * (q[i].x - q[i - 1].x) + (q[i].z - q[i - 1].z) * (q[i].z - q[i - 1].z)); if (l < 0.5f) continue; s += l; } r->p.push_back({q[i].x, s, q[i].z}); } r->gx = tx; r->gz = tz; r->at = 0; r->len = s; r->t = 0; };
    if (r->p.size() < 2 || fabsf(r->gx - tx) + fabsf(r->gz - tz) > 6) plan();
    if (r->p.size() < 2 || (r->p.size() == 2 && r->len > 130)) return false;   // the map doesn't know a way either
    float bd = 1e9f, bs = r->at; for (float s = std::max(0.f, r->at - 6); s <= std::min(r->len, r->at + 30); s += 2) { routeAt(*r, s, x, z, hx, hz); const float q = (c.x - x) * (c.x - x) + (c.z - z) * (c.z - z); if (q < bd) { bd = q; bs = s; } }
    r->at = bs; if (bd > 24 * 24 && r->t > 2) { plan(); if (r->p.size() < 2) return false; }
    float ux, uz; routeAt(*r, r->at, x, z, ux, uz); float bend = 0, turnAt = 99; int turnDir = -1;
    for (float q = 6; q < 50; q += 6) { routeAt(*r, std::min(r->len, r->at + q), x, z, hx, hz); const float a = acosf(clampf(hx * ux + hz * uz, -1, 1)); speed = std::min(speed, lerpf(30.f, hot ? 11.f : 7.5f, clampf(a / 1.35f, 0, 1)) + std::max(0.f, q - 8) * (hot ? 0.7f : 0.5f)); if (a > 0.6f && q < turnAt) { turnAt = q; bend = a; turnDir = headingDir(atan2f(hx, hz)); } } (void)bend;
    c.dir = headingDir(atan2f(ux, uz)); c.nextDir = turnAt < 40 && turnDir != c.dir ? turnDir : -1;   // for the indicators
    // red light?
    bool red = false; if (!hot) for (float q = 8; q < 32 && !red; q += 6) { routeAt(*r, std::min(r->len, r->at + q), x, z, hx, hz); const int ix = (int)floorf((x - 8) / 96.f + 0.5f), iz = (int)floorf((z - 8) / 96.f + 0.5f); const float jx = ix * 96 + 8.f, jz = iz * 96 + 8.f; if (fabsf(x - jx) + fabsf(z - jz) > 6 || ix < 0 || iz < 0 || !world::signalized(ix, iz)) continue;
        const float away = (jx - c.x) * ux + (jz - c.z) * uz; const int st = signal(ix, iz, fabsf(uz) > fabsf(ux) ? 0 : 1); if (away > 9.5f && (st == 0 || (st == 2 && away > 16))) { speed = std::min(speed, std::max(0.f, (away - 13.5f) * 0.9f)); red = true; } }
    // whoever's in front. Boxed in for long enough she leans on the horn and squeezes through
    if (red) r->jamT = 0; else if (r->jamT < 0) r->jamT = std::min(0.f, r->jamT + dt); else if (sp < 1.5f) { if ((r->jamT += dt) > (hot ? 2.5f : 6.f)) { r->jamT = -4.5f; c.reverseT = 0; audio::lock(5, c.x, c.z); } } else r->jamT = std::max(0.f, r->jamT - dt * sp * 0.4f);
    const float fx = sinf(c.h), fz = cosf(c.h), reach = 9 + sp * 1.5f; float lead = 1e9f, leadV = 0; bool other = true;
    for (auto &o : cars) { if (&o == &c) continue; const float ox = o.x - c.x, oz = o.z - c.z, f = ox * fx + oz * fz, l = -ox * fz + oz * fx, v = o.vx * fx + o.vz * fz; if (f > 1 && f < reach && fabsf(l) < 2.1f + CAR_TYPES[o.type].wid * 0.3f && f < lead) { lead = f; leadV = v; } if (fabsf(l + 7) < 3 && f > -7 && f < 34) other = false; }   // l < 0: her left, the oncoming lane
    if (r->jamT < 0) { speed = 6.5f; c.waitT = 0; if (c.passT <= 0 && other) c.passT = 0.6f; }
    else if (lead < 1e8f) { const float gap = lead - 6; speed = std::min(speed, gap < 0.4f && leadV < 1 ? 0.f : std::max(0.f, leadV) + std::max(0.f, gap) * 0.7f); }
    if (r->jamT >= 0 && sp < 0.7f && lead < 12 && leadV < 0.7f && !red) { if ((c.waitT += dt) > (hot ? 1.f : 3.f)) { c.waitT = 0; if (other) c.passT = 2.6f; else if (lead < 7) c.reverseT = 0.8f; } } else c.waitT = 0;
    if (c.passT > 0) { c.passT -= dt; speed = std::max(speed, 6.f); }
    bool foot = false; if (!hot) for (auto &p : peds::list) if (p.state != PED_DEAD && p.state != PED_DOWN) { const float ox = p.x - c.x, oz = p.z - c.z, f = ox * fx + oz * fz; if (f > 1 && f < 5 + sp * 0.9f && fabsf(ox * fz - oz * fx) < 1.9f) { speed = std::min(speed, f < 5.2f && r->jamT >= 0 ? 0.f : std::max(1.6f, (f - 4.6f) * 0.9f)); foot = true; } }
    if (foot && speed < 1 && !red) r->jamT = std::max(r->jamT, 0.f);   // she waits for them; if they won't shift she gets on the horn like everybody else
    routeAt(*r, std::min(r->len, r->at + 6 + sp * 0.5f), x, z, hx, hz); float lane = roadAt(x, z) ? 3.5f : 2.4f; if (r->len - r->at < 12) lane *= 0.6f; if (c.passT > 0) lane = -lane;
    static int dbgN; if (getenv("SF_PATHLOG") && ++dbgN % 30 == 0) printf("PATH at %.0f/%.0f bd %.1f sp %.1f want %.1f red %d lead %.1f v %.1f wait %.1f pass %.1f rev %.1f other %d pos %.1f %.1f h %.2f\n", r->at, r->len, sqrtf(bd), sp, speed, red, lead < 1e8f ? lead : -1.f, leadV, c.waitT, c.passT, c.reverseT, other, c.x, c.z, c.h);
    out = steerTo(c, x - hz * lane, z + hx * lane, speed, dt); if (speed < 0.5f) { out.throttle = 0; out.brake = 1; c.stuckT = 0; }
    if (out.brake > 0 && out.throttle <= 0 && c.reverseT <= 0 && carSpeed(c) < 0.8f) { out.brake = 0; out.handbrake = true; }
    return true;
}
// ---- out of a tight spot. Up an alley, on somebody's lawn, nose against a wall: works out how something this wide gets back to a road from here, forwards or in reverse
struct Exit { uint32_t id = 0; float still = 0, flip = 0, t = 0; size_t i = 0; bool back = false, on = false, was = false; int tries = 0, bumps = 0; float ax = 0, az = 0; std::vector<V2> p; }; static Exit exits[10]; static int exitNext = 0;
static bool exitPlan(const Car &c, Exit &e, float tx, float tz, float slim = 0) {
    enum { N = 44 }; const float S = 2.5f, ox = c.x - N * S / 2, oz = c.z - N * S / 2, wide = CAR_TYPES[c.type].wid / 2 + 0.15f - slim; static uint8_t st[N * N], snug[N * N]; static float g[N * N]; static short from[N * N]; static std::vector<std::pair<float, int>> h; memset(st, 0, sizeof st); h.clear(); e.p.clear(); e.i = 0; e.t = 0;
    const int s0 = N / 2 * N + N / 2; g[s0] = 0; from[s0] = -1; h.push_back({0, s0}); int end = -1; auto X = [&](int i) { return ox + (i % N + 0.5f) * S; }; auto Z = [&](int i) { return oz + (i / N + 0.5f) * S; };
    auto stands = [&](float x, float z, float r) { float px, pz; if (world::cellAt(x, z) == world::C_WATER || world::collide(x, z, r, 0.6f, world::height(x, z), px, pz)) return false; for (auto &o : cars) if (&o != &c && fabsf(o.x - x) < 8 && fabsf(o.z - z) < 8 && o.vx * o.vx + o.vz * o.vz < 1) { const float dx = x - o.x, dz = z - o.z, f = fabsf(dx * sinf(o.h) + dz * cosf(o.h)), l = fabsf(dx * cosf(o.h) - dz * sinf(o.h)); if (f < CAR_TYPES[o.type].len / 2 + r && l < CAR_TYPES[o.type].wid / 2 + r) return false; } return true; };
    while (!h.empty()) {
        std::pop_heap(h.begin(), h.end()); const int q = h.back().second; h.pop_back(); if (st[q] == 2) continue; st[q] = 2; const float x = X(q), z = Z(q);
        if (q != s0 && world::drivable(world::cellAt(x, z)) && (roadAt(x, z) || city::driveDist(x, z, 0, 0, 12, false) < 3.5f)) { end = q; break; }
        const int cx = q % N, cz = q / N; for (int k = 0; k < 8; k++) { static const int AX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, AZ[8] = {0, 0, 1, -1, 1, -1, 1, -1}; const int nx = cx + AX[k], nz = cz + AZ[k]; if (nx < 0 || nz < 0 || nx >= N || nz >= N) continue; const int n = nz * N + nx; if (st[n] >= 2) continue;
            if (st[n] == 0) { if (!stands(X(n), Z(n), wide)) { st[n] = 3; continue; } st[n] = 1; g[n] = 1e9f; snug[n] = !stands(X(n), Z(n), wide + 0.9f); }
            const float w = g[q] + (k > 3 ? 1.414f : 1.f) * S * (snug[n] ? 1.8f : 1.f) + (q == s0 ? 0.8f * (1 - ((X(n) - c.x) * sinf(c.h) + (Z(n) - c.z) * cosf(c.h)) / S) : 0); if (w < g[n]) { g[n] = w; from[n] = (short)q; h.push_back({-w, n}); std::push_heap(h.begin(), h.end()); } }
    }
    if (end < 0) {   // no road this close (the middle of a park): the far edge of what she can see, whichever part of it's nearest a street
        const Ground &gr = groundTo(c, tx, tz); auto far_ = [&](int i) { const int x = (int)(X(i) / 8) - gr.cx + FN / 2, z = (int)(Z(i) / 8) - gr.cz + FN / 2; return x < 0 || z < 0 || x >= FN || z >= FN || gr.d[z * FN + x] == 0xffff ? 1e9f : (float)gr.d[z * FN + x]; };
        float bd = far_(s0) - 24; for (int i = 0; i < N * N; i++) if (st[i] == 2) { const float d = far_(i) + g[i] * 0.3f; if (d < bd) { bd = d; end = i; } }
    }
    if (end < 0) return slim > 0 ? false : exitPlan(c, e, tx, tz, 0.5f);   // no? then with a bit of paint left behind
    for (int i = end; i >= 0; i = from[i]) e.p.push_back({X(i), Z(i)}); std::reverse(e.p.begin(), e.p.end());
    if (e.p.size() > 1) { const V2 a = e.p[e.p.size() - 2], b = e.p.back(); const float dx = b.x - a.x, dz = b.z - a.z, l = sqrtf(dx * dx + dz * dz) + 1e-3f; e.p.push_back({b.x + dx / l * 3, b.z + dz / l * 3}); }   // and right out onto it
    const V2 a = e.p[std::min(e.p.size() - 1, (size_t)3)]; e.back = fabsf(wrapAngle(atan2f(a.x - c.x, a.z - c.z) - c.h)) > 1.9f; return true;
}
static bool exitDrive(Car &c, float dt, float tx, float tz, CarInput &out, bool quick, bool wedged) {   // wedged: only if it's going nowhere
    Exit *e = 0; for (auto &q : exits) if (q.id == c.id) e = &q; const float hx = sinf(c.h), hz = cosf(c.h), hl = CAR_TYPES[c.type].len * 0.4f; auto street = [&](float f) { return world::drivable(world::cellAt(c.x + hx * f, c.z + hz * f)); };
    if (e && !e->on) {   // backing up over and over in the same place is lost too, wherever it is
        if ((c.x - e->ax) * (c.x - e->ax) + (c.z - e->az) * (c.z - e->az) > 100) { e->ax = c.x; e->az = c.z; e->bumps = 0; } if (c.reverseT > 0 && !e->was) e->bumps++; e->was = c.reverseT > 0;
        if (e->bumps >= 2 && c.reverseT <= 0) { const bool all = street(0) && street(hl) && street(-hl); *e = Exit(); e->id = c.id; e->ax = c.x; e->az = c.z; if (!all) e->on = true; }
    }
    if (!e) { e = &exits[exitNext]; exitNext = (exitNext + 1) % 10; *e = Exit(); e->id = c.id; e->ax = c.x; e->az = c.z; }
    if (!e->on) { if (wedged || street(0) || carSpeed(c) > 11 || c.air) return false; if ((quick || carSpeed(c) > 4) && (world::drivable(world::cellAt(c.x + 5, c.z)) || world::drivable(world::cellAt(c.x - 5, c.z)) || world::drivable(world::cellAt(c.x, c.z + 5)) || world::drivable(world::cellAt(c.x, c.z - 5)))) return false; /* two wheels on the pavement isn't lost */ *e = Exit(); e->id = c.id; e->ax = c.x; e->az = c.z; e->on = true; }
    if (street(0) && street(hl) && street(-hl)) { e->on = false; c.reverseT = 0; return false; } c.reverseT = 0;   // all of her's on the road, not just the driver
    if ((e->t += dt) > 7 || e->p.empty()) { if (e->t < 1.5f && e->t > dt) return false; if (!exitPlan(c, *e, tx, tz)) return false; }
    if (e->i + 1 >= e->p.size() && e->t > 1 && (e->p.back().x - c.x) * (e->p.back().x - c.x) + (e->p.back().z - c.z) * (e->p.back().z - c.z) < 16) { e->t = 9; if (!exitPlan(c, *e, tx, tz)) return false; }
    if (e->tries >= 4) c.squeeze = e->tries >= 7 ? 1.3f : 0.4f;
    while (e->i + 1 < e->p.size() && (e->p[e->i].x - c.x) * (e->p[e->i].x - c.x) + (e->p[e->i].z - c.z) * (e->p[e->i].z - c.z) < 4.2f * 4.2f) e->i++; const V2 q = e->p[e->i];
    const float sp = fabsf(carSpeed(c)); bool back = e->back; if (e->flip > 0) { e->flip -= dt; back = !back; if (e->flip <= 0) { e->p.clear(); e->t = 9; } }
    const float a = wrapAngle(atan2f(q.x - c.x, q.z - c.z) - c.h - (e->back ? PI : 0)); float want = fabsf(a) > 0.7f ? 3.6f : quick && e->p.size() > 6 ? 14.f : e->p.size() > 14 ? 10.f : 7.f; out = CarInput{0, 0, 0, false};
    for (auto &p : peds::list) if (p.state != PED_DEAD && p.state != PED_DOWN && !p.cop) { const float ox = p.x - c.x, oz = p.z - c.z, sg = back ? -1.f : 1.f, f = (ox * hx + oz * hz) * sg; if (f > 0.5f && f < 5 + sp * 1.1f && fabsf(ox * hz - oz * hx) < 2.1f) { want = std::min(want, std::max(2.4f, (f - 4.2f) * 1.1f)); if (want < 2.5f) { static float beep = 0; if (tclock - beep > 2.5f || tclock < beep) { beep = tclock; audio::lock(5, c.x, c.z); peds::scare(p.x, p.z, 5); } } } }   // it's their pavement
      // which end's pointing the wrong way, and by how much
    out.steer = clampf(a * (back ? 2.2f : -2.2f), -1, 1); if (sp < want || (carSpeed(c) > 0) == back) { if (want > 0.4f) (back ? out.brake : out.throttle) = clampf((want - sp) / 3.f, 0.3f, 1); else out.handbrake = true; } else if (sp > want + 1.5f) (back ? out.throttle : out.brake) = clampf((sp - want) / 4.f, 0.2f, 1);
    if (want < 0.4f) e->still = 0;
    static const bool lg = getenv("SF_EXITLOG") != 0; if (lg) printf("EXIT %.2f pos %.1f %.1f h %.2f sp %.1f i %d/%d to %.1f %.1f back %d flip %.1f a %.2f still %.2f\n", tclock, c.x, c.z, c.h, carSpeed(c), (int)e->i, (int)e->p.size(), q.x, q.z, back, e->flip, a, e->still);
    if (sp < 0.5f) { if ((e->still += dt) > 0.6f) { e->still = 0; if (e->flip > 0) { e->flip = 0; e->p.clear(); e->t = 9; } else { e->flip = 0.7f + 0.25f * (e->tries % 4); e->tries++; } } } else e->still = 0;
    return true;
}
#include "cutup.inc"
// a crew member at the wheel: drive to (goX,goZ) and wait. On a getaway they're a wheelman: they read where the
// cops are, pick a line away from them, re-pick when it closes up, flat out, and swerve off anyone trying to PIT them
static CarInput crewDrive(Car &c, float dt) {
    c.hoon = false; c.nos = 0; if (P.passenger && P.car >= 0 && &cars[P.car] == &c && crew::stillComing(c.id)) return {0, 1, 0, true};   // not without her
    float dx = c.goX - c.x, dz = c.goZ - c.z, d = sqrtf(dx * dx + dz * dz);
    if (d > 1 && !world::drivable(world::cellAt(c.goX, c.goZ))) {   // told to go somewhere off the street: aim for the kerb nearest it
        float rx, rz; bool got = world::nearestCell(c.goX, c.goZ, world::C_ROAD, 90, rx, rz); { float qx, qz; if (world::nearestCell(c.goX, c.goZ, world::C_DRIVE, 60, qx, qz) && (!got || (qx - c.goX) * (qx - c.goX) + (qz - c.goZ) * (qz - c.goZ) < (rx - c.goX) * (rx - c.goX) + (rz - c.goZ) * (rz - c.goZ))) { rx = qx; rz = qz; got = true; } }   // a park road will do
        if (!got) { static float kx = -1, kz = -1, vx = 0, vz = 0; static bool ok = false; if (kx != c.goX || kz != c.goZ) { kx = c.goX; kz = c.goZ; ok = world::nearestCell(kx, kz, world::C_ROAD, 900, vx, vz); } rx = vx; rz = vz; got = ok; }   // out in the bay: the nearest street will do
        if (got) { c.goX = rx; c.goZ = rz; dx = rx - c.x; dz = rz - c.z; d = sqrtf(dx * dx + dz * dz); }
    }
    if (c.goMode == 1 && c.pullOver) {   // PULL OVER: in to the kerb, not dead in the middle of the road
        const float q = floorf(c.h / (PI / 2) + 0.5f) * (PI / 2), ux = roundf(sinf(q)), uz = roundf(cosf(q)); const float cx = floorf((c.x - 8) / 96.f + 0.5f) * 96 + 8, cz = floorf((c.z - 8) / 96.f + 0.5f) * 96 + 8;
        const float lat = ux != 0 ? (c.z - cz) * ux : -(c.x - cx) * uz;   // how far right of the middle
        if (roadAt(c.x, c.z) && fabsf(lat) < 8.5f && lat < 5.4f && d < 26 && fabsf(wrapAngle(c.h - q)) < 0.9f) return steerTo(c, ux != 0 ? c.x + ux * 11 : cx - uz * 6.0f, ux != 0 ? cz + ux * 6.0f : c.z + uz * 11, 6.5f, dt);
        c.pullOver = false;
    }
    if (c.goMode == 1 || (c.goMode == 0 && d < 11)) {   // parked up, engine running
        c.goMode = c.goMode == 0 ? 1 : c.goMode;
        CarInput in = {0, 1, 0, true}; const float sp = fabsf(carSpeed(c)); if (c.evadeT > 0) { c.evadeT -= dt; if (sp > 5 && canSideways(c.type)) { c.hoon = true; in = {0.f, 0.25f, c.id & 1 ? 1.f : -1.f, true}; } }   // and she parks it like she drove it
        return in;
    }
    { CarInput in; if (exitDrive(c, dt, c.goX, c.goZ, in, c.goFast || c.goMode == 2, false)) return in; }   // first things first: back to a road
    static bool wasHot = false; bool run = c.goMode == 2, wanted = police::stars() > 0; if (wanted) wasHot = true;
    if (run && wanted) {
        c.evadeT -= dt;
        // where are they? weight the cop cars by how close they are
        float cx = 0, cz = 0, wsum = 0, nearAhead = 1e9f;
        float fx = sinf(c.h), fz = cosf(c.h);
        for (auto &o : cars) {
            if (!o.cop || o.wrecked || &o == &c) continue;
            float ox = o.x - c.x, oz = o.z - c.z, od2 = ox * ox + oz * oz;
            if (od2 > 220 * 220) continue;
            float w = 1.f / (20 + sqrtf(od2)); cx += o.x * w; cz += o.z * w; wsum += w;
            float od = sqrtf(od2); if ((ox * fx + oz * fz) / (od + 1e-3f) > 0.7f && od < nearAhead) nearAhead = od;   // one in front of us
        }
        float sx, sz, sr; bool haveSearch = police::searchArea(sx, sz, sr);
        if (wsum <= 0 && haveSearch) { cx = sx; cz = sz; wsum = 1; }
        bool closed = d < 110 || nearAhead < 60;
        if (c.drift <= 0 && (c.evadeT <= 0 || (closed && c.evadeT < 3.5f))) {   // commit to a line for a beat - no dithering. Twelve ways out: whichever's got the fewest of them down it, without turning round in the road if it can be helped
            fieldTo(c.goX, c.goZ, false); const float sp = sqrtf(c.vx * c.vx + c.vz * c.vz), hv = sp > 4 ? atan2f(c.vx, c.vz) : c.h, turn0 = (rand() & 255) / 255.f * 0.5f; float best = -1e9f, bx = 0, bz = 0;
            for (int k = 0; k < 12; k++) for (float far_ : {440.f, 290.f}) {
                const float a = turn0 + k * PI / 6, ax = sinf(a), az = cosf(a); const int ix = (int)floorf((c.x + ax * far_ - 8) / 96.f + 0.5f), iz = (int)floorf((c.z + az * far_ - 8) / 96.f + 0.5f); if (ix < 1 || iz < 1 || ix >= GN - 1 || iz >= GN - 1 || !edgeMask[ix][iz]) continue;
                const float gx = ix * 96 + 8.f, gz = iz * 96 + 8.f; float s = cosf(a - hv) * (nearAhead < 60 ? 0.35f : 0.8f) * clampf(sp / 12, 0.3f, 1) + ((rand() & 255) / 255.f) * 0.25f + (far_ > 300 ? 0.15f : 0) + 0.45f * fabsf(sinf(2 * a));
                for (auto &o : cars) { if (!o.cop || o.wrecked || &o == &c) continue; const float ox = o.x - c.x, oz = o.z - c.z, od = sqrtf(ox * ox + oz * oz) + 1; if (od > 260) continue; const float dd = (ox * ax + oz * az) / od; if (dd > 0.2f) s -= dd * 60 / (30 + od); if ((o.x - gx) * (o.x - gx) + (o.z - gz) * (o.z - gz) < 110 * 110) s -= 0.5f; }
                if (haveSearch && wsum <= 0) { const float ox = sx - gx, oz = sz - gz; if (ox * ox + oz * oz < (sr + 90) * (sr + 90)) s -= 0.8f; }
                if (s > best) { best = s; bx = gx; bz = gz; }
            }
            if (best > -1e8f) { c.goX = bx; c.goZ = bz; } c.evadeT = 6 + (rand() % 30) / 10.f;
        }
        { CarInput in; if (cutDrive(c, dt, c.goX, c.goZ, in, true)) return in; }
        // pinned (a tram, a wall of cruisers): a getaway driver doesn't sit there - back out hard and find a new line
        if (c.reverseT <= 0 && carSpeed(c) < 1.5f) { if ((c.stuckT += dt) > 0.7f) { c.stuckT = 0; c.reverseT = 1.3f; c.evadeT = 0; } }
        s_wheelman = s_hot = true; CarInput in = laneDrive(c, dt, false, c.goX, c.goZ, std::min(CAR_TYPES[c.type].top * 0.92f, 31.f)); s_wheelman = s_hot = false;   // fast, in lane, weaving through gaps: a clean line beats top speed into a bus
        if (c.reverseT > 0) return in;
        {   // eyes up: thread through anything in our lane ahead - roadblocks, cop cars coming head-on, traffic
            float sp = sqrtf(c.vx * c.vx + c.vz * c.vz), look = 10 + sp * 1.5f, rx = cosf(c.h), rz = -sinf(c.h);
            float best = 1e9f, bside = 0; bool stopped = false;
            for (auto &o : cars) {
                if (&o == &c || o.wrecked) continue;
                float ox = o.x - c.x, oz = o.z - c.z, ahead = ox * fx + oz * fz;
                if (ahead < 2 || ahead > look + 15) continue;
                float tt = clampf(ahead / (sp + 1), 0, 1.2f);        // where it'll be when we get there (cross traffic, trams)
                ox += o.vx * tt; oz += o.vz * tt; ahead = ox * fx + oz * fz;
                if (ahead < 2 || ahead > look) continue;
                float side = ox * rx + oz * rz;
                // a car coming at us needs a wider berth than one going our way, a cable car the widest
                float close = -((o.vx - c.vx) * fx + (o.vz - c.vz) * fz), lane = 2.6f + (close > 8 ? 1.2f : 0) + CAR_TYPES[o.type].wid * 0.5f - 0.95f + (o.ai == AI_CABLE ? 2.5f : 0);
                if (fabsf(side) > lane || ahead >= best) continue;
                best = ahead; bside = side; stopped = o.vx * o.vx + o.vz * o.vz < 4 || o.ai == AI_CABLE || CAR_TYPES[o.type].mass > 2.5f;
            }
            if (best < 1e8f && (best < 7 + sp * 0.55f || stopped)) {
                float urgency = 1 - best / look;
                in.steer = clampf(in.steer + (bside > 0 ? -1.f : 1.f) * (0.5f + urgency), -1, 1);   // go round the side it isn't on
                if (stopped && best < 6 + sp * 0.5f) { in.throttle = 0; in.brake = 1; }   // wall of cars: scrub speed, then swerve
                if (stopped && best < 12 && sp < 4) {   // dead end (tram, roadblock): back out and turn round
                    c.reverseT = 1.4f; c.stuckT = 0;
                    float tx = clampf(c.x - fx * 320, 120, world::SIZE - 120), tz = clampf(c.z - fz * 320, 120, world::SIZE - 120), rx2, rz2;
                    if (world::nearestCell(tx, tz, world::C_ROAD, 90, rx2, rz2)) { c.goX = rx2; c.goZ = rz2; }
                    c.evadeT = 6;
                }
                else if (stopped && best < 40 && c.evadeT > 1.5f && c.evadeT < 4.f) c.evadeT = 1.5f;   // and find another way round soon
            }
        }
        for (auto &o : cars) {   // someone alongside trying to PIT us: flick away from them
            if (!o.cop || o.wrecked || &o == &c) continue;
            float ox = o.x - c.x, oz = o.z - c.z, od2 = ox * ox + oz * oz;
            if (od2 > 8 * 8) continue;
            float side = ox * cosf(c.h) - oz * sinf(c.h);
            in.steer = clampf(in.steer + (side > 0 ? -0.45f : 0.45f), -1, 1);
            break;
        }
        return in;
    }
    if (run && !wanted) { c.goMode = 3; getawayHome(c.goX, c.goZ); if (ui::waypoint) { c.goX = ui::wpX; c.goZ = ui::wpZ; } int w = crew::driverOf(c.id); if (w >= 0 && wasHot) texts::say(w, "LOST THEM"); wasHot = false; }
    if (c.goMode == 3 && d < (c.goFast && fabsf(carSpeed(c)) > 11 ? 19.f : 14.f)) { const bool flat = c.goFast; c.goMode = 1; c.goFast = false; if (flat) { c.evadeT = 1.6f; if (getenv("SF_LOG")) printf("CUTSTAT close %d swaps %d\n", cut.close, cut.swaps); } { int w = crew::driverOf(c.id); if (w >= 0) texts::say(w, flat ? "HERE ALREADY" : "WE'RE HERE"); } CarInput in = {0, 1, 0, true}; return in; }
    if (c.goMode == 3 && wanted) { c.goMode = 2; c.evadeT = 0; }          // cops showed up: it's a getaway now
    // normal speed, stopping at lights, until you say otherwise or somebody opens fire
    bool aboard = P.passenger && P.car >= 0 && &cars[P.car] == &c; static float scare = 0, hp = 0; static uint32_t sc = 0; float now = P.health + c.health; if (sc != c.id) { sc = c.id; hp = now; scare = 0; } if (aboard && now < hp - 1.5f && c.bump < 2) { if (scare <= 0 && !c.goFast) { int w = crew::driverOf(c.id); if (w >= 0) texts::say(w, "GET DOWN"); } scare = 9; } hp = now; if (scare > 0) scare -= dt;
    bool hurry = c.goFast || (aboard && scare > 0); float sp = hurry ? 30.f : aboard || c.goMode == 3 ? 20.f : 22.f;
    if (c.id == taxi::slowId && !hurry) sp = 8.5f; if (d < 45) sp = std::min(sp, 5 + d * 0.38f);
    { CarInput in; if (hurry && cutDrive(c, dt, c.goX, c.goZ, in)) return in; }
    { CarInput in; if (pathDrive(c, dt, c.goX, c.goZ, std::min(sp, CAR_TYPES[c.type].top * 0.9f), hurry, in)) return in; }
    s_wheelman = true; s_polite = !hurry; s_hot = aboard && scare > 0; CarInput in = laneDrive(c, dt, false, c.goX, c.goZ, std::min(sp, CAR_TYPES[c.type].top * 0.9f)); s_wheelman = s_polite = s_hot = false;
    return in;
}
// delivery runs (heists.cpp): drive to (goX,goZ) obeying lights and queues, then pull up and park (goMode 1).
// goMode 2: they've made you - floor it toward goX/goZ (set to an escape point), lights be damned
static CarInput routeDrive(Car &c, float dt) {
    float dx = c.goX - c.x, dz = c.goZ - c.z, d = sqrtf(dx * dx + dz * dz);
    if (c.goMode == 1) { CarInput in = {0, 1, 0, true}; return in; }
    if (c.goMode == 2) return laneDrive(c, dt, true, c.goX, c.goZ, std::min(CAR_TYPES[c.type].top * 0.9f, 32.f));
    if (d < 7) { c.goMode = 1; CarInput in = {0, 1, 0, true}; return in; }
    if (d < 30) return steerTo(c, c.goX, c.goZ, std::max(3.f, d * 0.35f), dt);
    routeGuide = true;
    CarInput in = laneDrive(c, dt, false, c.goX, c.goZ, c.goFast ? 14.f : 11.f);
    routeGuide = false;
    return in;
}
CarInput racer(Car &c, float dt, float k) { const float dx = c.goX - c.x, dz = c.goZ - c.z, sp = std::min(CAR_TYPES[c.type].top * k, 46.f); return dx * dx + dz * dz < 40 * 40 ? steerTo(c, c.goX, c.goZ, sp, dt) : laneDrive(c, dt, true, c.goX, c.goZ, sp); }
CarInput autopilot(Car &c, float dt) { return laneDrive(c, dt, false, 0, 0, 24); }
void initLane(Car &c) { c.dir = headingDir(c.h); c.nextDir = -1; c.rib = -1; }
bool laneSpawn(float minR, float maxR, Car &out, bool drives) {
    for (int t = 0; t < 14; t++) {
        float a = rnd() * 2 * PI, r = minR + rnd() * (maxR - minR);
        float px = P.x + cosf(a) * r, pz = P.z + sinf(a) * r;
        int ix = (int)floorf((px - 8) / 96.f + 0.5f), iz = (int)floorf((pz - 8) / 96.f + 0.5f);
        int d = rand() & 3;
        if (drives && (t % 3 == 0 || !validDir(ix, iz, d))) {   // somewhere along a drive instead
            int k; float s; if (city::driveDist(px, pz, &k, &s, 60, false) > 1e8f || !city::drives[k].traffic) continue; auto &dv = city::drives[k]; if (!dv.loop && (s < 30 || s > dv.len() - 30)) continue;
            float x, z, hx, hz; city::at(dv, s, x, z, hx, hz); int w = rand() & 1 ? 1 : -1; hx *= w; hz *= w; x -= hz * dv.half * 0.45f; z += hx * dv.half * 0.45f; float dd = sqrtf((x - P.x) * (x - P.x) + (z - P.z) * (z - P.z)); if (dd < minR || dd > maxR) continue;
            bool clear = true; for (auto &o : cars) if (fabsf(o.x - x) < 12 && fabsf(o.z - z) < 12) { clear = false; break; } if (!clear) continue;
            out = Car(); out.x = x; out.z = z; out.h = atan2f(hx, hz); out.dir = headingDir(out.h); out.y = world::height(x, z); out.vx = hx * 8; out.vz = hz * 8; out.lights = true; out.hasDriver = true; out.rib = (int16_t)k; out.ribS = s; out.ribDir = (int8_t)w; return true;
        }
        if (!validDir(ix, iz, d)) continue;
        bool vert = d == 0 || d == 2;
        float along = 24 + rnd() * 50;
        float x = vert ? ix * 96 + laneOff(d, false) : ix * 96 + 8 + DX[d] * along;
        float z = vert ? iz * 96 + 8 + DZ[d] * along : iz * 96 + laneOff(d, false);
        float ddx = x - P.x, ddz = z - P.z, dd = sqrtf(ddx * ddx + ddz * ddz);
        if (dd < minR || dd > maxR || !roadAt(x, z)) continue;
        bool clear = true;
        for (auto &o : cars) if (fabsf(o.x - x) < 12 && fabsf(o.z - z) < 12) { clear = false; break; }
        if (!clear) continue;
        out = Car(); out.x = x; out.z = z; out.h = dirHeading(d); out.dir = d; out.y = world::height(x, z);
        out.vx = sinf(out.h) * 8; out.vz = cosf(out.h) * 8; out.lights = true; out.hasDriver = true;
        return true;
    }
    return false;
}
static float spawnT;
// a WAYNO now and then stops dead with its hazards on to have a think. Nobody has ever found out what about
static bool thinking(const Car &c) { if (c.type != CAR_WAYNO || c.ai != AI_TRAFFIC || c.rib >= 0 || fmodf(tclock + c.id % 97 * 7.3f, 27.f) > 4.5f) return false; const float mx = c.x - floorf(c.x / 96) * 96, mz = c.z - floorf(c.z / 96) * 96; return !((mx < 34 || mx > 78) && (mz < 34 || mz > 78)); }
void drawSignals(float cx, float cz) {
    static VtxVec v; v.clear();
    int i0 = (int)floorf((cx - 130) / 96.f), i1 = (int)floorf((cx + 130) / 96.f), j0 = (int)floorf((cz - 130) / 96.f), j1 = (int)floorf((cz + 130) / 96.f);
    for (int iz = j0; iz <= j1; iz++) for (int ix = i0; ix <= i1; ix++) {
        if (!world::signalized(ix, iz)) continue;
        float icx = ix * 96 + 8.f, icz = iz * 96 + 8.f;
        for (int k = 0; k < 4; k++) {
            float x = icx + ((k & 1) ? 10.5f : -10.5f), z = icz + ((k & 2) ? 10.5f : -10.5f);
            if (!cull::sphere(x, world::height(x, z) + 5, z, 3.2f) || world::cellAt(x, z) != world::C_WALK) continue;
            int st = signal(ix, iz, (k == 0 || k == 3) ? 0 : 1);
            RGB c = st == 1 ? rgb(60, 255, 100) : st == 2 ? rgb(255, 200, 40) : rgb(255, 45, 35);
            float g = world::height(x, z), y = g + 6.34f; bool ns = k == 0 || k == 3; int l = st == 1 ? 2 : st == 2 ? 1 : 0; float ly = g + 5.86f - l * 0.56f; RGB hot = mix(c, rgb(255, 255, 255), 0.35f);
            for (int layer = 0; layer < 2; layer++) {   // the pool you read from above
                float r = layer ? 0.55f : 1.9f; uint8_t a = layer ? 255 : 110;
                Vtx q[6] = {{x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z-r,1,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},
                            {x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},{x-r,y,z+r,0,1,c.r,c.g,c.b,a}};
                v.insert(v.end(), q, q + 6);
            }
            for (int sd = -1; sd <= 1; sd += 2) for (int layer = 0; layer < 3; layer++) {   // the lamp itself, on both faces
                float r = layer == 0 ? 0.24f : layer == 1 ? 0.24f : 0.85f, d = (0.30f + layer * 0.01f) * sd; RGB q = layer < 2 ? hot : c; uint8_t a = layer < 2 ? 255 : 150, r8 = q.r, g8 = q.g, b8 = q.b; float dx = ns ? r : 0, dz = ns ? 0 : r, px = x + (ns ? 0 : d), pz = z + (ns ? d : 0);
                Vtx f[6] = {{px-dx,ly-r,pz-dz,0,0,r8,g8,b8,a},{px+dx,ly-r,pz+dz,1,0,r8,g8,b8,a},{px+dx,ly+r,pz+dz,1,1,r8,g8,b8,a},{px-dx,ly-r,pz-dz,0,0,r8,g8,b8,a},{px+dx,ly+r,pz+dz,1,1,r8,g8,b8,a},{px-dx,ly+r,pz-dz,0,1,r8,g8,b8,a}}; v.insert(v.end(), f, f + 6);
            }
        }
    }
    if (v.empty()) return;
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    drawArrays(v.data(), (int)v.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
void update(float dt) {
    tclock += dt;
    // spawn / despawn civilian traffic and a couple of patrolling cruisers
    spawnT -= dt;
    if (spawnT <= 0) {
        const Car *hot = P.passenger && P.car >= 0 && cars[P.car].hoon && cars[P.car].id == cut.id && police::stars() == 0 ? &cars[P.car] : 0; spawnT = hot ? 0.18f : 0.35f;
        int civ = 0, patrol = 0, onDrives = 0;
        for (auto &c : cars) if (c.ai == AI_TRAFFIC) { if (c.cop) patrol++; else civ++; onDrives += c.rib >= 0; }
        Car c;
        if (hot ? civ < 17 && cutTraffic(c) : civ < 18 && laneSpawn(140, 230, c, onDrives < 9)) {
            float k = rnd();
            c.type = k < 0.3f ? CAR_FEROCE : k < 0.42f ? CAR_PICO : k < 0.52f ? CAR_BISON : k < 0.65f ? CAR_CABBIE : k < 0.8f ? CAR_MULE : k < 0.95f ? CAR_VELA : k < 0.975f ? CAR_ENGINE : CAR_AMBULANCE; if (const int l = world::localCar(world::districtAt(c.x, c.z), rnd())) c.type = l;
            float two = 0.13f;
#ifndef __vita__
            { static const char *e = getenv("SF_BIKES"); if (e) two = atof(e); }   // test harness: a city of nothing else
#endif
            if (rnd() < two && c.rib < 0) c.type = world::localBike(world::districtAt(c.x, c.z), rnd()); c.color = rand() % 10; c.ai = AI_TRAFFIC; if (isBike(c.type)) c.prop = 0;
            addCar(c);
            if (c.type == CAR_KNEECAP && rnd() < (minutes > 1080 || minutes < 300 ? 0.7f : 0.35f)) for (int k = 1, n = 2 + rand() % 3; k < n; k++) {   // where there's one there's usually the rest of them
                Car f = c; f.type = rnd() < 0.75f ? CAR_KNEECAP : CAR_DONOR; f.color = rand() % 10; f.x -= sinf(c.h) * 6.5f * k; f.z -= cosf(c.h) * 6.5f * k; f.y = world::height(f.x, f.z); if (world::cellAt(f.x, f.z) == world::C_ROAD && cars.size() < 90) addCar(f); }
        } else if (patrol < 2 && police::stars() == 0 && laneSpawn(150, 230, c, onDrives < 10)) {
            c.type = CAR_CRUISER; c.cop = true; c.ai = AI_TRAFFIC;
            addCar(c);
        }
    }
    for (int i = (int)cars.size() - 1; i >= 0; i--) {
        Car &c = cars[i];
        if (i == P.car || c.ai == AI_CREW || c.ai == AI_CABLE || c.ai == AI_RACE || isBoat(c.type)) continue;
        float dx = c.x - P.x, dz = c.z - P.z, d2 = dx * dx + dz * dz;
        bool transient = c.ai == AI_TRAFFIC || c.wrecked || (c.ai == AI_PURSUIT && police::stars() == 0);
        const bool behind = P.passenger && P.car >= 0 && cars[P.car].hoon && police::stars() == 0 && c.ai == AI_TRAFFIC && !c.cop && d2 > 120.f * 120.f && dx * cars[P.car].vx + dz * cars[P.car].vz < -30 * sqrtf(d2);   // she's left it standing: it can go and be in the way further on
        if (transient && c.trunk.empty() && (behind || d2 > 290.f * 290.f)) removeCar(i);
        // a cruiser left far behind mid-chase still counted as one of the chasers: retire it so
        // police.cpp sends a fresh unit in close (the chase stays full, the far car stops costing)
        else if (c.ai == AI_PURSUIT && c.cop && !c.job && c.trunk.empty() && d2 > 420.f * 420.f) removeCar(i);
    }
    for (auto &c : cars) {   // indicators: on before the junction, off once she's round; hazards while a lift waits at the kerb
        if ((P.car >= 0 && &c == &cars[P.car] && !P.passenger) || !c.hasDriver || c.wrecked) continue; int8_t b = 0; c.blinkT += dt; if (c.hoon) { c.blink = 0; continue; }   // she's not telling anybody where she's going
        if ((c.ai == AI_CREW && c.goMode == 1) || thinking(c)) b = 2; else if ((c.ai == AI_TRAFFIC || c.ai == AI_CREW || c.ai == AI_ROUTE) && police::stars() * (c.ai == AI_CREW) == 0) {
            if (c.nextDir >= 0 && c.nextDir != c.dir) { float q = DX[c.nextDir] * cosf(c.h) - DZ[c.nextDir] * sinf(c.h); b = q < -0.35f ? -1 : 1; } else if (c.lockT > 0.35f && fabsf(wrapAngle(dirHeading(c.dir) - c.h)) > 0.2f) b = c.blink; else if (c.passT > 0.8f) b = 1; }
        if (b != c.blink) { if (!c.blink) c.blinkT = 0; c.blink = b; }
    }
    nLoud = 0; for (auto &c : cars) if (nLoud < 6 && !c.wrecked && (c.siren || (c.cop && c.ai == AI_PURSUIT)) && c.vx * c.vx + c.vz * c.vz > 16) loud[nLoud++] = {c.x, c.z, c.vx, c.vz, c.id};
    if (cut.horn > 0 && nLoud < 6) if (const Car *c = carById(cut.id)) if (c->hoon) loud[nLoud++] = {c->x, c->z, sinf(c->h) * 8, cosf(c->h) * 8, c->id};   // a siren, or one of yours leaning on the horn
    // think + drive
    for (size_t i = 0; i < cars.size(); i++) {
        if ((int)i == P.car && !P.passenger) continue;
        Car &c = cars[i];
        CarInput in = {0, 0, 0, true}; if (c.ghostT > 0 && !c.hasDriver) { c.ghostT -= dt; in = {0.35f, 0, 0.05f * sinf(c.ghostT * 3), false}; }
        bool moving = c.vx * c.vx + c.vz * c.vz > 0.01f || c.air;
        if (!c.wrecked && c.health > 0 && c.hasDriver) {
            if (c.ai == AI_TRAFFIC) { float v = c.cop ? 13.f : c.type == CAR_WAYNO ? thinking(c) ? 0.f : 8.5f : c.type == CAR_LANDLORD || c.type == CAR_SHUTTLE ? 9.5f : isPedal(c.type) ? 8.0f : c.type == CAR_DONOR || c.type == CAR_KNEECAP ? 13.f : 11.5f; if (sideshow::on()) v = std::min(v, sideshow::hold(c)); in = laneDrive(c, dt, false, 0, 0, v); }
            else if (c.ai == AI_PURSUIT) { in = pursuit(c, dt); static const bool lg = getenv("SF_LANELOG") != 0; if (lg) printf("CHASE %u %.2f pos %.1f %.1f h %.2f v %.1f why %d dir %d next %d thr %.1f br %.1f st %.2f rev %.1f you %.1f %.1f\n", c.id, tclock, c.x, c.z, c.h, carSpeed(c), c.why, c.dir, c.nextDir, in.throttle, in.brake, in.steer, c.reverseT, P.x, P.z); }
            else if (c.ai == AI_FLEE) {
                in = flee(c, dt);
                if (!c.job && (c.panicT -= dt) <= 0) { c.ai = AI_TRAFFIC; initLane(c); }
            }
            else if (c.ai == AI_IDLE && c.crewOut <= 0) { c.ai = AI_PURSUIT; initLane(c); }
            else if (c.ai == AI_CREW) in = crewDrive(c, dt);
            else if (c.ai == AI_GANG) in = gangChase(c, dt);
            else if (c.ai == AI_RACE) {   // racers: flat out between checkpoints (extras.cpp sets goX/goZ), lights be damned
                float dx = c.goX - c.x, dz = c.goZ - c.z;
                float sp = std::min(CAR_TYPES[c.type].top * (0.86f + 0.1f * (c.id % 3) / 2.f), 44.f) * c.easy;
                in = dx * dx + dz * dz < 40 * 40 ? steerTo(c, c.goX, c.goZ, sp, dt) : laneDrive(c, dt, true, c.goX, c.goZ, sp);
            }
            else if (c.ai == AI_ROUTE) in = routeDrive(c, dt);
            else if (c.ai == AI_CABLE || c.ai == AI_STORY) continue;
            updateCar(c, in, dt);
        } else if (moving) updateCar(c, in, dt);
    }
}
}
