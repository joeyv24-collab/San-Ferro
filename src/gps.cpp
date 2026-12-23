// The pink line on the radar. It follows the streets: a shortest path over the junction grid, worked out when you or the pin
// move to a different block, not every frame.
#include "game.h"
#include "world.h"
#include <vector>
#include <string.h>
#include <math.h>
#include <algorithm>
namespace gps {
static const int N = 48; static const float S = 96, O = 8;
static bool built = false; static uint8_t link[N * N];   // bit 0: a street runs east from here, bit 1: south
static std::vector<int> nodes; static int from = -1, to = -1;
static bool street(float x, float z) { int c = world::cellAt(x, z); return c == world::C_ROAD || c == world::C_BRIDGE; }
static void build() {
    built = true;
    for (int z = 0; z < N; z++) for (int x = 0; x < N; x++) {
        float wx = x * S + O, wz = z * S + O; uint8_t b = 0; bool e = x + 1 < N && street(wx, wz), s = z + 1 < N && street(wx, wz);
        for (float d = 8; d <= S && (e || s); d += 8) { if (e && !street(wx + d, wz)) e = false; if (s && !street(wx, wz + d)) s = false; }
        if (e) b |= 1; if (s) b |= 2; link[z * N + x] = b;
    }
}
static int nearest(float x, float z) {
    int bx = (int)floorf((x - O) / S + 0.5f), bz = (int)floorf((z - O) / S + 0.5f), best = -1; float bd = 1e18f;
    for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) {
        int nx = bx + dx, nz = bz + dz; if (nx < 0 || nz < 0 || nx >= N || nz >= N) continue; int i = nz * N + nx;
        if (!link[i] && !(nx && (link[i - 1] & 1)) && !(nz && (link[i - N] & 2))) continue;
        float ex = nx * S + O - x, ez = nz * S + O - z, d = ex * ex + ez * ez; if (d < bd) { bd = d; best = i; }
    }
    return best;
}
// world points from you to the pin
void line(float px, float pz, float gx, float gz, std::vector<V3> &out) {
    if (!built) build();
    out.clear(); out.push_back({px, 0, pz});
    int a = nearest(gx, gz), b = nearest(px, pz);   // searched backwards, so the path reads from you
    if (a >= 0 && b >= 0 && (px - gx) * (px - gx) + (pz - gz) * (pz - gz) > 70 * 70) {
        if (a != to || b != from) {
            static int far[N * N], q[N * N]; memset(far, -1, sizeof far); int h = 0, t = 0; q[t++] = a; far[a] = 0;
            auto step = [&](int i, int d) { int x = i % N, z = i / N; return d == 0 ? (link[i] & 1 ? i + 1 : -1) : d == 1 ? (link[i] & 2 ? i + N : -1) : d == 2 ? (x && (link[i - 1] & 1) ? i - 1 : -1) : (z && (link[i - N] & 2) ? i - N : -1); };
            while (h < t && far[b] < 0) { int i = q[h++]; for (int d = 0; d < 4; d++) { int k = step(i, d); if (k >= 0 && far[k] < 0) { far[k] = far[i] + 1; q[t++] = k; } } }
            nodes.clear(); if (far[b] >= 0) { int i = b, dir = fabsf(gx - px) > fabsf(gz - pz) ? (gx > px ? 0 : 2) : (gz > pz ? 1 : 3); nodes.push_back(i);   // of all the shortest ways, the one with the fewest corners: carry straight on while that still gets closer
                while (i != a) { int k = step(i, dir); if (k < 0 || far[k] != far[i] - 1) for (int d = 0; d < 4; d++) { k = step(i, d); if (k >= 0 && far[k] == far[i] - 1) { dir = d; break; } k = -1; } if (k < 0) break; i = k; nodes.push_back(i); } }
            from = b; to = a;
        }
        size_t k = 0, e = nodes.size(); auto P = [&](int i) { return V3{(i % N) * S + O, 0, (i / N) * S + O}; };
        auto on = [&](float x, float z, V3 u, V3 v) { float dx = v.x - u.x, dz = v.z - u.z, s = ((x - u.x) * dx + (z - u.z) * dz) / (dx * dx + dz * dz); return s > 0 && s < 1; };
        if (e >= 2 && on(px, pz, P(nodes[0]), P(nodes[1]))) k++;              // already past the first corner
        if (e - k >= 2 && on(gx, gz, P(nodes[e - 1]), P(nodes[e - 2]))) e--;  // and no overshooting the last
        for (; k < e; k++) out.push_back(P(nodes[k]));
    }
    out.push_back({gx, 0, gz});
}
}
