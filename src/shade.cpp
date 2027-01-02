#include "shade.h"
#include "game.h"
#include "world.h"
#include <unordered_map>
#include <algorithm>
#include <string.h>


namespace umbra {
struct Lamp { float x, z, on; }; static Lamp now_[96], next_[96]; static int nNow = 0, nNext = 0;
static std::vector<LeanVtx, RawAlloc<LeanVtx>> V_; static std::vector<uint16_t, RawAlloc<uint16_t>> I_; static std::vector<LeanVtx, RawAlloc<LeanVtx>> TV; static std::vector<uint16_t, RawAlloc<uint16_t>> TI;
void lamp(float x, float z, float on) { if (nNext < 96) next_[nNext++] = {x, z, on}; }
void frame() { memcpy(now_, next_, sizeof(Lamp) * nNext); nNow = nNext; nNext = 0; }
Ground under(float x, float z, float alpha, bool wide) {
    Ground g; g.x = x; g.z = z; g.y = world::height(x, z); float kx, kz; weather::shadowDir(kx, kz); const float s = clampf(weather::sun(), 0, 1); float a = 60 + 12 * s;
    if (nNow) {   // after dark: away from the lamps, the near ones most. Right underneath one there's hardly any
        float wx = 0, wz = 0, sum = 0, best = 0; for (int i = 0; i < nNow; i++) { const float dx = x - now_[i].x, dz = z - now_[i].z, d2 = dx * dx + dz * dz; if (d2 > 144) continue; const float d = sqrtf(d2), w = (1 - d / 12) * (1 - d / 12) * now_[i].on, l = std::min(1.7f, d / 4.6f) / std::max(0.05f, d); wx += dx * l * w; wz += dz * l * w; sum += w; best = std::max(best, w); }
        const float moon = 0.10f + 0.9f * clampf((s - 0.42f) * 3, 0, 1), t = sum / (sum + moon); if (sum > 0) { kx = lerpf(kx, wx / sum, t); kz = lerpf(kz, wz / sum, t); } a += 46 * std::min(1.f, best * 1.6f) * t;
    }
    const float K = sqrtf(kx * kx + kz * kz); if (K > 1.7f) { kx *= 1.7f / K; kz *= 1.7f / K; } g.kx = kx; g.kz = kz; g.a = (uint8_t)clampf(a * alpha, 0, 130);
    if (wide) { g.gx = clampf((world::height(x + 1.4f, z) - world::height(x - 1.4f, z)) / 2.8f, -0.6f, 0.6f); g.gz = clampf((world::height(x, z + 1.4f) - world::height(x, z - 1.4f)) / 2.8f, -0.6f, 0.6f); }
    else { const float q = K > 0.05f ? 1 / K : 0, ux = kx * q, uz = kz * q; float sl = (world::height(x + ux * 1.6f, z + uz * 1.6f) - g.y) / 1.6f; if (fabsf(sl) < 0.11f) sl = 0; sl = clampf(sl, -0.6f, 0.6f); g.gx = ux * sl; g.gz = uz * sl; }   // a kerb isn't a hill
    return g;
}
static bool room(int n) { if ((int)V_.size() + n > 65000) flush(); return true; }
void solid(const Ground &g, const V3 *v, int n, const uint16_t *ix, int ni) {
    if (!g.a || n <= 0) return; room(n); const size_t o = V_.size(), q = I_.size(); V_.resize(o + n); I_.resize(q + ni); for (int i = 0; i < n; i++) { LeanVtx &w = V_[o + i]; lay(g, v[i].x, v[i].y, v[i].z, &w.x); w.r = 10; w.g = 8; w.b = 30; w.a = g.a; } for (int i = 0; i < ni; i++) I_[q + i] = (uint16_t)(ix[i] + o);
}
void prism(const Ground &g, const V3 *lo, const V3 *hi, int n) {   // thrown sideways, a slab's the smallest outline round its bottom and its top
    if (!g.a) return; struct P2 { float x, z; } p[32], h[66]; int m = 0; n = std::min(n, 16); float o[3]; for (int i = 0; i < n; i++) { lay(g, lo[i].x, lo[i].y, lo[i].z, o); p[m++] = {o[0], o[2]}; lay(g, hi[i].x, hi[i].y, hi[i].z, o); p[m++] = {o[0], o[2]}; }
    std::sort(p, p + m, [](const P2 &a, const P2 &b) { return a.x < b.x || (a.x == b.x && a.z < b.z); }); auto side = [](const P2 &a, const P2 &b, const P2 &c) { return (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x); }; int k = 0;
    for (int i = 0; i < m; i++) { while (k >= 2 && side(h[k - 2], h[k - 1], p[i]) <= 0) k--; h[k++] = p[i]; } const int t = k + 1; for (int i = m - 2; i >= 0; i--) { while (k >= t && side(h[k - 2], h[k - 1], p[i]) <= 0) k--; h[k++] = p[i]; } k--; if (k < 3) return;
    room(k); const size_t b = V_.size(); for (int i = 0; i < k; i++) V_.push_back({h[i].x, g.y + (h[i].x - g.x) * g.gx + (h[i].z - g.z) * g.gz + 0.17f, h[i].z, 10, 8, 30, g.a}); for (int i = 1; i + 1 < k; i++) { I_.push_back((uint16_t)b); I_.push_back((uint16_t)(b + i)); I_.push_back((uint16_t)(b + i + 1)); }
}
void touch(const Ground &g, float x, float z, float h, float rx, float rz, float alpha, float core) {
    if (alpha <= 0 || TV.size() > 60000) return; static const float C[8] = {1, 0.7071f, 0, -0.7071f, -1, -0.7071f, 0, 0.7071f}, S[8] = {0, 0.7071f, 1, 0.7071f, 0, -0.7071f, -1, -0.7071f}; const float s = sinf(h), c = cosf(h); const size_t o = TV.size(); const uint8_t a = (uint8_t)(alpha > 255 ? 255 : alpha); const bool car = core > 0;
    auto put = [&](float u, float v, uint8_t al) { const float X = x + c * u + s * v, Z = z - s * u + c * v; TV.push_back({X, g.y + (X - g.x) * g.gx + (Z - g.z) * g.gz + 0.16f, Z, 8, 6, 20, al}); };
    if (!car) {
        for (int k = 0; k < 2; k++) for (int i = 0; i < 8; i++) put(C[i] * rx * (k ? 1 : 0.46f), S[i] * rz * (k ? 1 : 0.46f), k ? 0 : a);
    } else
    for (int k = 0; k < 2; k++) for (int i = 0; i < 8; i++) { const float q = k ? 0 : core, sx = C[i] > 0.1f ? 1.f : C[i] < -0.1f ? -1.f : 0, sz = S[i] > 0.1f ? 1.f : S[i] < -0.1f ? -1.f : 0; const bool corner = i & 1; put(sx * (rx - q) * (corner ? 0.90f : 1), sz * (rz - q) * (corner ? 0.95f : 1), k ? 0 : a); }   // a box with its corners off, and a soft edge
    for (int i = 1; i < 7; i++) { TI.push_back((uint16_t)o); TI.push_back((uint16_t)(o + i + 1)); TI.push_back((uint16_t)(o + i)); } for (int i = 0; i < 8; i++) { const int j = (i + 1) % 8; for (int q : {i, 8 + j, 8 + i, i, j, 8 + j}) TI.push_back((uint16_t)(o + q)); }
}
void flush() { if (!TI.empty()) { endBatch(); glDisable(GL_STENCIL_TEST); drawIndexed(TV.data(), (int)TV.size(), TI.data(), (int)TI.size()); sfSync(); glEnable(GL_STENCIL_TEST); beginBatch(); TV.clear(); TI.clear(); }
    if (!I_.empty()) drawIndexed(V_.data(), (int)V_.size(), I_.data(), (int)I_.size()); V_.clear(); I_.clear(); }
void thin(const float *xyz, int stride, int n, const uint16_t *idx, int ni, float cell, std::vector<uint16_t> &ids, std::vector<uint16_t> &ix) {
    std::unordered_map<uint64_t, uint16_t> at; std::vector<uint16_t> to(n); ids.clear(); ix.clear(); const float q = 1 / cell;
    for (int i = 0; i < n; i++) { const float *p = xyz + (size_t)i * stride; const uint64_t k = (uint64_t)((int)floorf(p[0] * q) & 0xFFFFF) | (uint64_t)((int)floorf(p[1] * q) & 0xFFFFF) << 20 | (uint64_t)((int)floorf(p[2] * q) & 0xFFFFF) << 40; auto it = at.find(k); if (it == at.end()) { it = at.emplace(k, (uint16_t)ids.size()).first; ids.push_back((uint16_t)i); } to[i] = it->second; }
    std::unordered_map<uint64_t, int> had; for (int i = 0; i + 2 < ni; i += 3) { uint16_t a = to[idx[i]], b = to[idx[i + 1]], c = to[idx[i + 2]]; if (a == b || b == c || a == c) continue; uint16_t s[3] = {a, b, c}; std::sort(s, s + 3); const uint64_t k = (uint64_t)s[0] | (uint64_t)s[1] << 16 | (uint64_t)s[2] << 32; if (had.count(k)) continue; had[k] = 1; ix.push_back(a); ix.push_back(b); ix.push_back(c); }
}
}
