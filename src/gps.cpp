// The pink line on the radar. It follows the roads: a shortest path over the street junctions and the off-grid drives,
// worked out when you or the pin move to a different place, not every frame.
#include "game.h"
#include "world.h"
#include "citymap.h"
#include <vector>
#include <math.h>
#include <algorithm>
namespace gps {
static const int N = 48; static const float S = 96, O = 8;
struct Link { int to; float w; };
static std::vector<V2> pt; static std::vector<std::vector<Link>> links; static std::vector<int> path; static int from = -1, to = -1; static float lx, lz; static int lastNear = -1;
static bool street(float x, float z) { return world::drivable(world::cellAt(x, z)); }
static void join(int a, int b) { float dx = pt[a].x - pt[b].x, dz = pt[a].z - pt[b].z, w = sqrtf(dx * dx + dz * dz); links[a].push_back({b, w}); links[b].push_back({a, w}); }
static void build() {
    pt.resize(N * N); for (int z = 0; z < N; z++) for (int x = 0; x < N; x++) pt[z * N + x] = {x * S + O, z * S + O};
    std::vector<int> first; for (auto &d : city::drives) { first.push_back((int)pt.size()); pt.insert(pt.end(), d.p.begin(), d.p.end()); }
    links.assign(pt.size(), {});
    for (int z = 0; z < N; z++) for (int x = 0; x < N; x++) {
        float wx = x * S + O, wz = z * S + O; bool e = x + 1 < N && street(wx, wz), s = z + 1 < N && street(wx, wz);
        for (float d = 8; d <= S && (e || s); d += 8) { if (e && !street(wx + d, wz)) e = false; if (s && !street(wx, wz + d)) s = false; }
        if (e) join(z * N + x, z * N + x + 1); if (s) join(z * N + x, (z + 1) * N + x);
    }
    for (size_t k = 0; k < city::drives.size(); k++) {
        auto &d = city::drives[k]; int n = (int)d.p.size(), f = first[k]; bool in = false; if (d.loop) join(f, f + n - 1);
        for (int i = 0; i < n; i++) {
            V2 p = d.p[i]; if (i) join(f + i - 1, f + i);
            bool on = world::cellAt(p.x, p.z) == world::C_ROAD; if (on && !in) {   // meets a street: join it to both ends of that block
                int bx = (int)(p.x / S), bz = (int)(p.z / S); bool vr = fmodf(p.x, S) < 16, hr = fmodf(p.z, S) < 16; int a = bz * N + bx, b = vr && hr ? a : vr ? a + N : a + 1; for (int q : {a, b}) if (!links[q].empty()) { join(f + i, q); if (a == b) break; } }
            in = on;
            if (i && i < n - 1) continue; int bk = -1; float bd = 16 * 16; for (size_t j = 0; j < city::drives.size(); j++) if (j != k) { auto &o = city::drives[j]; if (p.x < o.x0 - 16 || p.x > o.x1 + 16 || p.z < o.z0 - 16 || p.z > o.z1 + 16) continue; for (size_t m = 0; m < o.p.size(); m++) { float dx = o.p[m].x - p.x, dz = o.p[m].z - p.z, q = dx * dx + dz * dz; if (q < bd) { bd = q; bk = first[j] + (int)m; } } }
            if (bk >= 0) join(f + i, bk);   // an end that runs into another drive
        }
    }
}
static int nearest(float x, float z) {
    int best = -1; float bd = 260 * 260; for (size_t i = 0; i < pt.size(); i++) { float dx = pt[i].x - x, dz = pt[i].z - z, d = dx * dx + dz * dz; if (d < bd && !links[i].empty()) { bd = d; best = (int)i; } } return best;
}
// world points from you to the pin
void line(float px, float pz, float gx, float gz, std::vector<V3> &out) {
    if (pt.empty()) build();
    out.clear(); out.push_back({px, 0, pz});
    if ((px - gx) * (px - gx) + (pz - gz) * (pz - gz) > 70 * 70) {
        static float ax = 1e9f, az, bx, bz; static int a = -1, b = -1;
        if (fabsf(gx - ax) + fabsf(gz - az) > 4) { ax = gx; az = gz; a = nearest(gx, gz); }
        if (b < 0 || fabsf(px - bx) + fabsf(pz - bz) > 6) { bx = px; bz = pz; b = nearest(px, pz); }
        if (a >= 0 && b >= 0) {
            static std::vector<float> far; static std::vector<int> prev;
            if (a != to) {   // searched outward from the pin once; walking the answer back from wherever you are is then free
                far.assign(pt.size(), 1e9f); prev.assign(pt.size(), -1); std::vector<std::pair<float, int>> h; h.push_back({0.f, a}); far[a] = 0; auto cmp = [](const std::pair<float, int> &p, const std::pair<float, int> &q) { return p.first > q.first; };
                while (!h.empty()) { std::pop_heap(h.begin(), h.end(), cmp); auto t = h.back(); h.pop_back(); if (t.first > far[t.second]) continue;
                    for (auto &l : links[t.second]) { float w = t.first + l.w; if (prev[t.second] >= 0) { V2 u = pt[prev[t.second]], v = pt[t.second], q = pt[l.to]; float c = (v.x - u.x) * (q.x - v.x) + (v.z - u.z) * (q.z - v.z), m = sqrtf(((v.x - u.x) * (v.x - u.x) + (v.z - u.z) * (v.z - u.z)) * ((q.x - v.x) * (q.x - v.x) + (q.z - v.z) * (q.z - v.z))); if (c < m * 0.8f) w += 6; }   // corners cost a little
                        if (w < far[l.to]) { far[l.to] = w; prev[l.to] = t.second; h.push_back({w, l.to}); std::push_heap(h.begin(), h.end(), cmp); } } }
                to = a; from = -1;
            }
            if (b != from) { from = b; path.clear(); if (far[b] < 1e8f) for (int i = b, n = 0; i >= 0 && n < 4000; i = prev[i], n++) path.push_back(i); }
            auto P = [&](size_t i) { return pt[path[i]]; }; size_t k = 0, e = path.size();
            auto on = [&](float x, float z, V2 u, V2 v) { float dx = v.x - u.x, dz = v.z - u.z, s = ((x - u.x) * dx + (z - u.z) * dz) / (dx * dx + dz * dz + 1e-3f); return s > 0 && s < 1; };
            if (e >= 2 && on(px, pz, P(0), P(1))) k++;                     // already past the first corner
            if (e - k >= 2 && on(gx, gz, P(e - 1), P(e - 2))) e--;       // and no overshooting the last
            for (; k < e; k++) { V2 q = P(k); if (out.size() > 1 && k + 1 < e) { V2 n = P(k + 1); V3 l = out.back(); float ux = q.x - l.x, uz = q.z - l.z, vx = n.x - q.x, vz = n.z - q.z; if (ux * vx + uz * vz > 0.9995f * sqrtf((ux * ux + uz * uz) * (vx * vx + vz * vz))) continue; } out.push_back({q.x, 0, q.z}); }   // straight on: no point needed
        }
    }
    out.push_back({gx, 0, gz});
}
}
