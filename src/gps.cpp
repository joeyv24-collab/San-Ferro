// The pink line on the radar. It follows the roads: a shortest path over the street junctions and the off-grid drives,
// worked out when you or the pin move to a different place, not every frame.
#include "game.h"
#include "world.h"
#include "town.h"
#include "citymap.h"
#include "gps.h"
#include <vector>
#include <math.h>
#include <string.h>
#include <algorithm>
int gpsRuns = 0;   // test harness: how often the whole city's been searched
namespace gps {
static const int N = 48; static const float S = 96, O = 8;
struct Link { int to; float w; };
static std::vector<V2> pt; static std::vector<std::vector<Link>> links; struct Way { int to; float w; }; static std::vector<Way> ways; static std::vector<int> wayAt;   // the same links in one piece, for the big search: node i's are wayAt[i] to wayAt[i + 1]
 static std::vector<int> path; static int from = -1; static float lx, lz; static int lastNear = -1;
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
    ways.clear(); wayAt.assign(1, 0); for (auto &l : links) { for (auto &q : l) ways.push_back({q.to, q.w}); wayAt.push_back((int)ways.size()); }
}
static int nearest(float x, float z) {
    int best = -1; float bd = 260 * 260; for (size_t i = 0; i < pt.size(); i++) { float dx = pt[i].x - x, dz = pt[i].z - z, d = dx * dx + dz * dz; if (d < bd && !links[i].empty()) { bd = d; best = (int)i; } } return best;
}
// the points you can reach from a spot without leaving the road it's on: both ends of the block for a street, else whatever's nearest
static int ends(float x, float z, std::pair<int, float> *o) {
    int n = 0; const int bx = (int)(x / S), bz = (int)(z / S); auto put = [&](int cx, int cz) { if (cx < 0 || cz < 0 || cx >= N || cz >= N) return; const int i = cz * N + cx; if (!links[i].empty()) o[n++] = {i, fabsf(pt[i].x - x) + fabsf(pt[i].z - z)}; };
    if (world::cellAt(x, z) == world::C_ROAD) { const bool vr = fmodf(x, S) < 16, hr = fmodf(z, S) < 16; if (vr || hr) { put(bx, bz); if (vr && !hr) put(bx, bz + 1); if (hr && !vr) put(bx + 1, bz); }
        if (n == 2) { bool ok = false; for (auto &l : links[o[0].first]) if (l.to == o[1].first) ok = true; if (!ok) { if (o[1].second < o[0].second) o[0] = o[1]; n = 1; } } }   // the street doesn't run right through
    int k; float s; if (city::driveDist(x, z, &k, &s, 14, false) < 14) { int f = N * N; for (int i = 0; i < k; i++) f += (int)city::drives[i].p.size(); float bd = 1e9f; int b = -1; for (size_t i = 0; i < city::drives[k].p.size(); i++) { const V2 &p = city::drives[k].p[i]; const float d = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z); if (d < bd) { bd = d; b = f + (int)i; } } if (b >= 0 && !links[b].empty()) o[n++] = {b, sqrtf(bd)}; }
    if (!n) { const int i = nearest(x, z); if (i >= 0) o[n++] = {i, sqrtf((pt[i].x - x) * (pt[i].x - x) + (pt[i].z - z) * (pt[i].z - z))}; } return n;
}
// how far everywhere is from one corner, and which way to go. Kept for the last few corners asked about: a pin (or a girl walking about) keeps
// using the same two ends of its block, so the city only gets searched when that changes
struct Field { int node = -1; unsigned used = 0; std::vector<float> far; std::vector<int> prev; };
static const Field &fieldFrom(int node) {
    static Field F[10]; static unsigned clock_ = 0; Field *o = &F[0]; for (auto &q : F) { if (q.node == node) { q.used = ++clock_; return q; } if (q.used < o->used) o = &q; }
    o->node = node; o->used = ++clock_; auto &far = o->far; auto &prev = o->prev; far.assign(pt.size(), 1e9f); prev.assign(pt.size(), -1); static std::vector<std::pair<float, int>> h; h.clear(); auto cmp = [](const std::pair<float, int> &p, const std::pair<float, int> &q) { return p.first > q.first; }; far[node] = 0; h.push_back({0.f, node});
    while (!h.empty()) { std::pop_heap(h.begin(), h.end(), cmp); auto t = h.back(); h.pop_back(); if (t.first > far[t.second]) continue;
        const V2 v = pt[t.second]; const int was = prev[t.second]; const float ix = was >= 0 ? v.x - pt[was].x : 0, iz = was >= 0 ? v.z - pt[was].z : 0, il = 0.64f * (ix * ix + iz * iz);   // the way we came in
        for (int i = wayAt[t.second], e = wayAt[t.second + 1]; i < e; i++) { const Way &l = ways[i]; float w = t.first + l.w; if (w >= far[l.to]) continue; if (was >= 0) { const V2 q = pt[l.to]; const float ox = q.x - v.x, oz = q.z - v.z, c = ix * ox + iz * oz; if (c < 0 || c * c < il * (ox * ox + oz * oz)) w += 6; }   // corners cost a little
            if (w < far[l.to]) { far[l.to] = w; prev[l.to] = t.second; h.push_back({w, l.to}); std::push_heap(h.begin(), h.end(), cmp); } } }
    gpsRuns++; return *o;
}
// world points from you to the pin. h: which way you're pointing, if turning round would be a nuisance
// On the water there's no such thing as a street. A coarse chart of the bay, filled in from wherever you're headed, and then corners cut wherever there's open water
static bool open_(float x, float z) { return world::isWater(x, z); }
void sail(float px, float pz, float gx, float gz, std::vector<V3> &out) {
    enum { G = 32, N = world::SIZE / G }; static std::vector<uint8_t> wet; static std::vector<float> far_; static float ax = 1e9f, az = 1e9f;
    if (wet.empty()) { wet.resize(N * N); for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { const float x = i * G + 16.f, z = j * G + 16.f; wet[j * N + i] = open_(x, z) && open_(x - 12, z) && open_(x + 12, z) && open_(x, z - 12) && open_(x, z + 12); } }
    auto near_ = [&](float x, float z) { int b = -1; float bd = 1e18f; const int ci = (int)(x / G), cj = (int)(z / G); for (int j = cj - 4; j <= cj + 4; j++) for (int i = ci - 4; i <= ci + 4; i++) { if (i < 0 || j < 0 || i >= N || j >= N || !wet[j * N + i]) continue; const float d = (i * G + 16.f - x) * (i * G + 16.f - x) + (j * G + 16.f - z) * (j * G + 16.f - z); if (d < bd) { bd = d; b = j * N + i; } } return b; };
    static std::vector<V3> kept; static float kx = 1e9f, kz = 1e9f, kgx = 0, kgz = 0; if (kept.size() > 1 && fabsf(kx - px) + fabsf(kz - pz) < 14 && fabsf(kgx - gx) + fabsf(kgz - gz) < 4) { out = kept; out[0] = {px, 0, pz}; return; } struct Keep { std::vector<V3> &o; ~Keep() { kept = o; } } keep{out}; kx = px; kz = pz; kgx = gx; kgz = gz;   // worked out every fourteen metres, not every frame
    out.clear(); out.push_back({px, 0, pz}); const int g = near_(gx, gz); int s = near_(px, pz); if (g < 0 || s < 0) { out.push_back({gx, 0, gz}); return; }
    if (fabsf(ax - gx) + fabsf(az - gz) > 30) { ax = gx; az = gz; far_.assign(N * N, 1e9f); std::vector<int> q, w; far_[g] = 0; q.push_back(g); while (!q.empty()) { w.clear(); for (int c : q) for (int k = 0; k < 9; k++) { const int di = k % 3 - 1, dj = k / 3 - 1, i = c % N + di, j = c / N + dj; if ((!di && !dj) || i < 0 || j < 0 || i >= N || j >= N || !wet[j * N + i]) continue; const float d = far_[c] + (di && dj ? 1.414f : 1.f); if (d < far_[j * N + i] - 0.01f) { far_[j * N + i] = d; w.push_back(j * N + i); } } q.swap(w); } }
    // round here it's all piers, other people's boats and sea lions: a finer chart of what's right next to you, to find the way out to the big one
    std::vector<V3> p; enum { F = 4, M = 64 }; static std::vector<float> fd; static std::vector<int> fp; fd.assign(M * M, 1e9f); fp.assign(M * M, -1); const float ox = floorf(px / F) * F - F * M / 2, oz = floorf(pz / F) * F - F * M / 2; auto X = [&](int c) { return ox + (c % M) * F + F / 2; }; auto Z = [&](int c) { return oz + (c / M) * F + F / 2; };
    auto sea = [&](int c) { float a, b; const float x = X(c), z = Z(c); return open_(x - 1.6f, z) && open_(x + 1.6f, z) && open_(x, z - 1.6f) && open_(x, z + 1.6f) && !town::rafts(x, z, 1.6f, a, b); }; static std::vector<int8_t> ok_; ok_.assign(M * M, -1); auto fine = [&](int c) { if (ok_[c] < 0) ok_[c] = sea(c); return ok_[c] > 0; };
    { const int c0 = (M / 2) * M + M / 2; std::vector<int> q = {c0}, w; fd[c0] = 0; while (!q.empty()) { w.clear(); for (int c : q) for (int k = 0; k < 9; k++) { const int i = c % M + k % 3 - 1, j = c / M + k / 3 - 1; if (k == 4 || i < 0 || j < 0 || i >= M || j >= M) continue; const int e = j * M + i; const float d = fd[c] + (k & 1 ? 1.f : 1.414f); if (d < fd[e] - 0.01f && fine(e)) { fd[e] = d; fp[e] = c; w.push_back(e); } } q.swap(w); }
      int b = -1; float bd = 1e9f; for (int j = 0; j < M; j++) for (int i = 0; i < M; i++) { const int e = j * M + i; if (fd[e] > 1e8f) continue; const int ci = (int)(X(e) / G), cj = (int)(Z(e) / G); if (ci < 0 || cj < 0 || ci >= N || cj >= N || fabsf(X(e) - ci * G - 16) > 2.1f || fabsf(Z(e) - cj * G - 16) > 2.1f || !wet[cj * N + ci] || far_[cj * N + ci] > 1e8f) continue; const float t = fd[e] * F + far_[cj * N + ci] * G; if (t < bd) { bd = t; b = e; s = cj * N + ci; } }
      for (int c = b; c >= 0 && c != c0; c = fp[c]) p.push_back({X(c), 0, Z(c)}); std::reverse(p.begin(), p.end()); }
    const size_t near2 = p.size(); int c = s; for (int n = 0; n < 600 && c != g; n++) { int b = -1; float bd = far_[c]; for (int k = 0; k < 9; k++) { const int i = c % N + k % 3 - 1, j = c / N + k / 3 - 1; if (i < 0 || j < 0 || i >= N || j >= N) continue; if (far_[j * N + i] < bd) { bd = far_[j * N + i]; b = j * N + i; } } if (b < 0) break; c = b; p.push_back({(c % N) * G + 16.f, 0, (c / N) * G + 16.f}); } p.push_back({gx, 0, gz});
    V3 at = out[0]; for (size_t i = 0; i < p.size();) { size_t j = i; const bool tight = i < near2; const float W_ = tight ? 2.2f : 9.f, Q_ = tight ? 3.f : 10.f; for (size_t k = i + 1; k < p.size() && k < i + 60; k++) { const float dx = p[k].x - at.x, dz = p[k].z - at.z, l = sqrtf(dx * dx + dz * dz); float a, b; bool ok = true; for (float q = Q_; q < l && ok; q += Q_) { const float x = at.x + dx * q / l, z = at.z + dz * q / l; ok = open_(x + dz / l * W_, z - dx / l * W_) && open_(x - dz / l * W_, z + dx / l * W_) && !(tight && town::rafts(x, z, 2, a, b)); } if (ok) j = k; } at = p[j]; out.push_back(at); i = j + 1; }
}
void line(float px, float pz, float gx, float gz, std::vector<V3> &out, float h) {
    if (pt.empty()) build();
    out.clear(); out.push_back({px, 0, pz});
    const float d2 = (px - gx) * (px - gx) + (pz - gz) * (pz - gz); bool direct = d2 < 70 * 70;
    if (direct && h > -90 && d2 > 20 * 20) {   // somebody's driving it: only straight there if it's the same bit of road
        const int bx = (int)(px / S), bz = (int)(pz / S); direct = world::cellAt(px, pz) == world::C_ROAD && world::cellAt(gx, gz) == world::C_ROAD && bx == (int)(gx / S) && bz == (int)(gz / S) && ((fmodf(px, S) < 16 && fmodf(gx, S) < 16) || (fmodf(pz, S) < 16 && fmodf(gz, S) < 16));
        int k0, k1; if (!direct && city::driveDist(px, pz, &k0, 0, 10, false) < 10 && city::driveDist(gx, gz, &k1, 0, 10, false) < 10 && k0 == k1) direct = true;
    }
    if (!direct) {
        static float ax = 1e9f, az, bx, bz; static int b = -1, via = -1; std::pair<int, float> e4[4]; static std::pair<int, float> goal[4]; static int ng = 0; const Field *f[4];
        {
            if (fabsf(gx - ax) + fabsf(gz - az) > 1) { ax = gx; az = gz; ng = ends(gx, gz, goal); from = b = -1; }
            for (int i = 0; i < ng; i++) f[i] = &fieldFrom(goal[i].first);
            auto cost = [&](int n, int *w) { float best = 1e9f; for (int i = 0; i < ng; i++) if (f[i]->far[n] + goal[i].second < best) { best = f[i]->far[n] + goal[i].second; *w = i; } return best; };
            if (b < 0 || h > -90 || fabsf(px - bx) + fabsf(pz - bz) > 6) { bx = px; bz = pz; b = -1; float best = 1e8f; const int n = ends(px, pz, e4); int v = 0; for (int i = 0; i < n; i++) { float w = cost(e4[i].first, &v) + e4[i].second; if (h > -90) { const V2 &q = pt[e4[i].first]; if ((q.x - px) * sinf(h) + (q.z - pz) * cosf(h) < -8) w += 130; } if (w < best) { best = w; b = e4[i].first; if (via != v) { via = v; from = -1; } } } }
            if (b != from) { from = b; path.clear(); if (b >= 0 && f[via]->far[b] < 1e8f) for (int i = b, n = 0; i >= 0 && n < 4000; i = f[via]->prev[i], n++) path.push_back(i); }
            auto P = [&](size_t i) { return pt[path[i]]; }; size_t k = 0, e = path.size();
            auto on = [&](float x, float z, V2 u, V2 v) { float dx = v.x - u.x, dz = v.z - u.z, s = ((x - u.x) * dx + (z - u.z) * dz) / (dx * dx + dz * dz + 1e-3f), ox = u.x + dx * s - x, oz = u.z + dz * s - z; return s > 0 && s < 1 && ox * ox + oz * oz < 12 * 12; };   // really on that stretch, not just level with it
            if (e >= 2 && on(px, pz, P(0), P(1))) k++;                     // already past the first corner
            if (e - k >= 2 && on(gx, gz, P(e - 1), P(e - 2))) e--;       // and no overshooting the last
            for (; k < e; k++) { V2 q = P(k); if (out.size() > 1 && k + 1 < e) { V2 n = P(k + 1); V3 l = out.back(); float ux = q.x - l.x, uz = q.z - l.z, vx = n.x - q.x, vz = n.z - q.z; if (ux * vx + uz * vz > 0.9995f * sqrtf((ux * ux + uz * uz) * (vx * vx + vz * vz))) continue; } out.push_back({q.x, 0, q.z}); }   // straight on: no point needed
        }
    }
    out.push_back({gx, 0, gz});
}
// ---------------------------------------------------------------- on foot
// Pavements, crossings, alleys and straight over the grass, not down the middle of the road. The next hundred-odd metres are worked out on a 4 m grid, a bit each frame; past that it's
// the roads' way. It's kept until you wander off it, move the pin or get near the end of the piece that's been worked out.
namespace {
enum { WN = 72 }; const float WC = 4;
struct Walk { bool busy = false, all = false; float ox, oz, tx, tz, sx, sz; int best, start, seen; } W;
uint8_t st[WN * WN]; float gg[WN * WN], cost_[WN * WN]; short from_[WN * WN]; std::vector<std::pair<float, int>> heap_;
std::vector<V2> way_; bool wayAll = false; float wayX = 1e9f, wayZ = 0; int retry = 0;
float X(int i) { return W.ox + (i % WN + 0.5f) * WC; } float Z(int i) { return W.oz + (i / WN + 0.5f) * WC; } float H(int i) { const float dx = fabsf(X(i) - W.tx), dz = fabsf(Z(i) - W.tz); return std::max(dx, dz) + 0.414f * std::min(dx, dz); }
void begin(float px, float pz, float tx, float tz, bool all) {
    const float d = sqrtf((tx - px) * (tx - px) + (tz - pz) * (tz - pz)), lim = WN * WC * 0.42f; if (d > lim) { tx = px + (tx - px) / d * lim; tz = pz + (tz - pz) / d * lim; all = false; }
    W.ox = floorf(((px + tx) / 2 - WN * WC / 2) / WC) * WC; W.oz = floorf(((pz + tz) / 2 - WN * WC / 2) / WC) * WC; W.tx = tx; W.tz = tz; W.sx = px; W.sz = pz; W.all = all; W.busy = true; W.seen = 0; memset(st, 0, sizeof st); heap_.clear();
    const int s = std::min(WN - 1, std::max(0, (int)((pz - W.oz) / WC))) * WN + std::min(WN - 1, std::max(0, (int)((px - W.ox) / WC))); gg[s] = 0; from_[s] = -1; st[s] = 1; cost_[s] = 1; W.best = W.start = s; heap_.push_back({-H(s), s});
}
float along(V2 a, V2 b) {   // what a straight line costs. Less than nothing: it can't be walked
    const float d = sqrtf((b.x - a.x) * (b.x - a.x) + (b.z - a.z) * (b.z - a.z)); const int n = (int)(d / 1.1f) + 1; float t = 0; for (int i = 0; i < n; i++) { const float u = (i + 0.5f) / n, k = world::footing(a.x + (b.x - a.x) * u, a.z + (b.z - a.z) * u); if (k <= 0) return -1; t += k; } return t / n * d;
}
bool work(int budget) {   // true: it's finished
    while (budget-- > 0 && !heap_.empty() && W.seen++ < 3200) {
        std::pop_heap(heap_.begin(), heap_.end()); const int c = heap_.back().second; heap_.pop_back(); if (st[c] == 2) continue; st[c] = 2; if (H(c) < H(W.best)) W.best = c; if (H(c) < WC) { heap_.clear(); break; }
        const int cx = c % WN, cz = c / WN; static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DZ[8] = {0, 0, 1, -1, 1, -1, 1, -1};
        for (int k = 0; k < 8; k++) {
            const int nx = cx + DX[k], nz = cz + DZ[k]; if (nx < 0 || nz < 0 || nx >= WN || nz >= WN) continue; const int n = nz * WN + nx; if (st[n] >= 2) continue;
            if (st[n] == 0) { cost_[n] = world::footing(X(n), Z(n)); if (cost_[n] <= 0) { st[n] = 3; continue; } } if (k > 3 && (st[cz * WN + nx] == 3 || st[nz * WN + cx] == 3)) continue;
            if (st[n] == 1 && gg[c] + WC * 1.0f >= gg[n]) continue; const float mid = world::footing((X(c) + X(n)) / 2, (Z(c) + Z(n)) / 2); if (mid <= 0) continue; const float g = gg[c] + (k > 3 ? 1.414f : 1.f) * WC * (cost_[c] + cost_[n] + mid * 2) / 4; if (st[n] == 1 && g >= gg[n]) continue; gg[n] = g; from_[n] = (short)c; st[n] = 1; heap_.push_back({-(g + H(n)), n}); std::push_heap(heap_.begin(), heap_.end());
        }
    }
    if (!heap_.empty() && W.seen < 3200) return false;
    std::vector<V2> raw; for (int c = W.best; c >= 0; c = from_[c]) raw.push_back({X(c), Z(c)}); std::reverse(raw.begin(), raw.end()); raw[0] = {W.sx, W.sz}; W.all = W.all && H(W.best) < 34; if (W.all) raw.push_back({W.tx, W.tz});
    way_.clear(); way_.push_back(raw[0]); size_t i = 0;   // the grid only knows eight directions: pull the string tight wherever that's no worse underfoot
    while (i + 1 < raw.size()) { size_t j = i + 1; float leg = 0; { const float a = along(raw[i], raw[j]); leg = a < 0 ? 8 : a; } while (j + 1 < raw.size()) { const float a = along(raw[j], raw[j + 1]), l = along(raw[i], raw[j + 1]); if (a < 0 || l < 0 || l > leg + a + 0.8f) break; leg += a; j++; } way_.push_back(raw[j]); i = j; }
    wayAll = W.all; W.busy = false; return true;
}
}
void walk(float px, float pz, float gx, float gz, std::vector<V3> &out) {
    static std::vector<V3> road; const bool moved = fabsf(gx - wayX) + fabsf(gz - wayZ) > 3; if (moved) { wayX = gx; wayZ = gz; way_.clear(); W.busy = false; retry = 0; }
    float off = 1e9f, left = 0; size_t at = 0; V2 on = {px, pz}; for (size_t i = 0; i + 1 < way_.size(); i++) { const V2 a = way_[i], b = way_[i + 1]; const float dx = b.x - a.x, dz = b.z - a.z, u = clampf(((px - a.x) * dx + (pz - a.z) * dz) / (dx * dx + dz * dz + 1e-3f), 0, 1), ex = a.x + dx * u - px, ez = a.z + dz * u - pz, d = sqrtf(ex * ex + ez * ez); if (d < off - 0.5f) { off = d; at = i; on = {a.x + dx * u, a.z + dz * u}; } }
    if (!way_.empty()) { V2 l = on; for (size_t i = at + 1; i < way_.size(); i++) { left += sqrtf((way_[i].x - l.x) * (way_[i].x - l.x) + (way_[i].z - l.z) * (way_[i].z - l.z)); l = way_[i]; } }
    if (retry > 0) retry--;
    if (!W.busy && retry <= 0 && (way_.empty() || off > 5.5f || (!wayAll && left < 50))) {
        line(px, pz, gx, gz, road); float s = 0; V2 t = {gx, gz}; bool all = true; for (size_t i = 0; i + 1 < road.size(); i++) { const float dx = road[i + 1].x - road[i].x, dz = road[i + 1].z - road[i].z, l = sqrtf(dx * dx + dz * dz); if (s + l > 115 && sqrtf((gx - px) * (gx - px) + (gz - pz) * (gz - pz)) > 100) { const float u = (115 - s) / l; t = {road[i].x + dx * u, road[i].z + dz * u}; all = false; break; } s += l; }
        begin(px, pz, t.x, t.z, all); retry = 45;
    }
    if (W.busy && work(60)) { at = 0; off = 0; }
    out.clear(); out.push_back({px, 0, pz}); if (way_.empty()) { line(px, pz, gx, gz, out); return; }
    if (off > 0.8f && off < 20 && at + 1 < way_.size()) {   // a step or two to the side of it: get back on it, don't cut across to the next corner
        float s = 1.5f + off * 0.8f; V2 q = on; for (size_t i = at + 1; i < way_.size(); i++) { const float dx = way_[i].x - q.x, dz = way_[i].z - q.z, l = sqrtf(dx * dx + dz * dz); if (l >= s) { out.push_back({q.x + dx / l * s, 0, q.z + dz / l * s}); break; } s -= l; q = way_[i]; at = i; }
    }
    for (size_t i = at + 1; i < way_.size(); i++) { const V3 &l = out.back(); if ((way_[i].x - l.x) * (way_[i].x - l.x) + (way_[i].z - l.z) * (way_[i].z - l.z) > 1) out.push_back({way_[i].x, 0, way_[i].z}); }
    if (!wayAll) { const V2 e = way_.back(); line(e.x, e.z, gx, gz, road); for (size_t i = 1; i < road.size(); i++) out.push_back(road[i]); }
}
// the next proper corner: how far off it is and which way you'll be going after it. False: there isn't one before you get there
bool corner(const std::vector<V3> &p, float &dist, V2 &turn, V2 &where) {
    if (p.size() < 3) return false; std::vector<float> s(p.size(), 0.f); for (size_t i = 1; i < p.size(); i++) s[i] = s[i - 1] + sqrtf((p[i].x - p[i - 1].x) * (p[i].x - p[i - 1].x) + (p[i].z - p[i - 1].z) * (p[i].z - p[i - 1].z));
    auto P = [&](float q) -> V2 { q = clampf(q, 0, s.back()); size_t i = 1; while (i + 1 < p.size() && s[i] < q) i++; const float u = (q - s[i - 1]) / std::max(1e-3f, s[i] - s[i - 1]); return {p[i - 1].x + (p[i].x - p[i - 1].x) * u, p[i - 1].z + (p[i].z - p[i - 1].z) * u}; };
    for (size_t i = 1; i + 1 < p.size() && s[i] < 600; i++) { if (s[i] < 2.5f) continue; const V2 a = P(s[i] - 16), b = {p[i].x, p[i].z}, c = P(s[i] + 16); const float ux = b.x - a.x, uz = b.z - a.z, vx = c.x - b.x, vz = c.z - b.z, m = sqrtf((ux * ux + uz * uz) * (vx * vx + vz * vz)); if (m < 1 || (ux * vx + uz * vz) > 0.72f * m) continue; const float l = sqrtf(vx * vx + vz * vz); dist = s[i]; turn = {vx / l, vz / l}; where = c; return true; }
    return false;
}
void warm() { if (pt.empty()) build(); }   // while the bar's filling, not the first time you drop a pin
}
