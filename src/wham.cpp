// The moment a punch, a bat or a bumper connects. Everything here runs on the real clock, not the game's: the flash stays up while the world holds still.
#include "tread.h"
#include "wham.h"
#include "vehicle.h"
#include "world.h"
#include "audio.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>

namespace wham {
struct Burst { V3 p; float dx, dz, size, t; int kind; uint32_t s; };
struct Soon { float x, z, k, t; };
struct Star { V3 p; float s, a; };
static std::vector<Burst> bursts; static std::vector<Soon> soons; static std::vector<Star> stars;
static float kx = 0, kz = 0, slowT = 0, slowL = 1, zoom = 0, streakT = 0, rest = 0; static int streak = 0, nHits = 0, nSlow = 0, nLand = 0, nCrash = 0; static uint32_t seed = 1;
static const float LIFE = 0.17f; static float lasts(int k) { return k == BIG ? LIFE * 1.35f : LIFE; }
static float rnd() { return (rand() & 1023) / 1023.f; }
static float R(uint32_t s, int i) { return (hash32(s * 31u + (uint32_t)i) & 1023) / 1023.f; }

void hit(V3 p, float dx, float dz, float size, int kind) {
    if (bursts.size() >= 10) bursts.erase(bursts.begin()); bursts.push_back({p, dx, dz, size, 0, kind, ++seed}); nHits++;
}
void land(V3 p, float k) {
    nLand++; const float g = world::height(p.x, p.z) + 0.22f; const int n = 5 + (int)(4 * k); const float o = rnd() * 6;
    for (int i = 0; i < n; i++) { const float a = o + i * 2 * PI / n, s = (2.6f + rnd() * 1.8f) * (0.6f + 0.5f * k); fx::puff({p.x + sinf(a) * 0.5f, g, p.z + cosf(a) * 0.5f}, {sinf(a) * s, 0.35f + rnd() * 0.5f, cosf(a) * s}, 0.34f + 0.20f * k, 0.55f + rnd() * 0.25f); }
}
void landSoon(float x, float z, float k, float in) { if (soons.size() < 12) soons.push_back({x, z, k, in}); }
void kick(float dx, float dz, float k) { kx += dx * k; kz += dz * k; const float l = sqrtf(kx * kx + kz * kz); if (l > 1.1f) { kx *= 1.1f / l; kz *= 1.1f / l; } }
// metal: sparks for a knock, glass and paint for a proper one, and the body rocks on its springs
static float crashCool = 0;
void crash(Car &c, V3 p, float nx, float nz, float v) {
    if (isBike(c.type) && v > c.thrown) { c.thrown = v; c.thX = -nx; c.thZ = -nz; }   // whoever's on it: main.cpp sees to them
    if (v < 3.5f) return; const float s = sinf(c.h), k = cosf(c.h), f = nx * s + nz * k, r = nx * k - nz * s, q = std::min(v, 24.f) / 24;   // thrown back, and sideways
    c.noseV += f * q * 2.6f; c.leanV -= r * q * 3.0f; if (!c.driven) c.roll = clampf(c.roll - r * q * 0.30f, -0.3f, 0.3f);
    const float d2 = (p.x - P.x) * (p.x - P.x) + (p.z - P.z) * (p.z - P.z); if (d2 > 90 * 90) return; const bool yours = P.car >= 0 && &cars[P.car] == &c; if (crashCool > 0) return; crashCool = yours ? 0.16f : 0.07f;
    const V3 at = {p.x + nx * 0.2f, p.y + 1.1f, p.z + nz * 0.2f}; fx::sparks(at); if (v > 7) fx::sparks(at); nCrash++;
    if (yours) kick(-nx, -nz, std::min(1.1f, 0.10f + v * 0.045f));
    tread::cap(c, nx, nz, v); if (v < 8) return; hit(at, nx, nz, clampf(0.55f + v * 0.040f, 0.8f, 1.6f), v > 13 ? (int)BIG : (int)METAL); const RGB paint = carColor(c); const int n = (int)clampf(v * 0.55f, 4, 13);
    for (int i = 0; i < n; i++) { const float a = (rnd() - 0.5f) * 2.6f, ca = cosf(a), sa = sinf(a), sp = 3 + rnd() * v * 0.5f; fx::bit(at, {(nx * ca - nz * sa) * sp, 2.5f + rnd() * 5, (nx * sa + nz * ca) * sp}, i % 3 == 0 ? rgb(206, 232, 246) : i % 3 == 1 ? paint : rgb(64, 60, 72), 0.09f + rnd() * 0.08f, 1.3f + rnd()); }
    for (int i = 0; i < 3 + (v > 13) * 3; i++) fx::puff({p.x, p.y + 0.5f, p.z}, {nx * (1 + rnd() * 4) + (rnd() - 0.5f) * 5, 0.8f + rnd(), nz * (1 + rnd() * 4) + (rnd() - 0.5f) * 5}, 0.55f + 0.02f * v, 0.7f + rnd() * 0.4f);
}
void mown(const Car &c, V3 p, float v, bool yours) {
    const float l = sqrtf(c.vx * c.vx + c.vz * c.vz) + 0.01f, dx = c.vx / l, dz = c.vz / l; if ((p.x - P.x) * (p.x - P.x) + (p.z - P.z) * (p.z - P.z) > 80 * 80) return;
    hit({p.x - dx * 0.4f, p.y + 1.7f, p.z - dz * 0.4f}, dx, dz, clampf(0.5f + v * 0.030f, 0.6f, 1.25f), v > 11 ? (int)BIG : (int)YOURS); if (v > 11) bits({p.x, p.y + 2, p.z}, dx, dz, 2, 0); if (yours) { kick(dx, dz, clampf(v * 0.028f, 0.15f, 0.7f)); if (v > 13) hitPause(0.045f); }
}
// ---- explosions. A handful of balls of it, drawn a layer at a time so they run into one shape with one line round the outside
struct Puff { V3 p, v; float r, t, len, wait; }; struct Lump { V3 p, v; float a, spin, pitch, pv, t; int kind; RGB c; bool still; };
static std::vector<Puff> puffs; static std::vector<Lump> lumps;
void blast(V3 p, float size) {
    if (puffs.size() > 60) return; const int n = puffs.size() > 24 ? 7 : 13; const float o = rnd() * 6;
    puffs.push_back({{p.x, p.y + 0.6f, p.z}, {0, 2.2f, 0}, 2.7f * size, 0, 0.62f, 0});
    for (int i = 0; i < n; i++) { const float a = o + i * 2.4f, k = 0.45f + 0.55f * ((i * 7 % n) / (float)n), s = 9.5f * size * k; puffs.push_back({{p.x + sinf(a) * 0.5f, p.y + 0.4f + rnd() * 0.8f, p.z + cosf(a) * 0.5f}, {sinf(a) * s, 1.5f + rnd() * 5, cosf(a) * s}, (1.0f + rnd() * 0.9f) * size * (1.25f - 0.5f * k), 0, 0.55f + rnd() * 0.40f, rnd() * 0.05f}); }
    bursts.push_back({{p.x, p.y + 1, p.z}, 0, 1, 2.7f * size, 0, BIG, ++seed});
}
void scrap(const Car &c) {
    if (lumps.size() > 24) return; const float W = CAR_TYPES[c.type].wid / 2, L = CAR_TYPES[c.type].len * 0.34f, s = sinf(c.h), k = cosf(c.h); const RGB paint = shade(carColor(c), 0.72f); const float o = rnd() * 6;
    for (int i = 0; i < 6; i++) { const float a = o + i * 1.05f + rnd() * 0.5f, v = 6 + rnd() * 8, lx = (i & 1 ? W : -W), lz = (i & 2 ? L : -L); lumps.push_back({{c.x + k * lx + s * lz, c.y + 1, c.z - s * lx + k * lz}, {sinf(a) * v, 10 + rnd() * 8, cosf(a) * v}, a, (rnd() - 0.5f) * 14, 0, 5 + rnd() * 8, 0, i < 3 ? 0 : i < 5 ? 1 : 2, i < 3 ? rgb(38, 36, 44) : paint, false}); }
}
void bits(V3 p, float dx, float dz, int teeth, int bills) {
    for (int i = 0; i < teeth; i++) { const float s = 2.5f + rnd() * 5, w = (rnd() - 0.5f) * 7; fx::bit(p, {dx * s + dz * w, 2.5f + rnd() * 2.5f, dz * s - dx * w}, rgb(255, 255, 246), 0.07f, 1.5f); }
    for (int i = 0; i < bills; i++) { const float a = rnd() * 2 * PI, s = 1.2f + rnd() * 2.4f; fx::bit({p.x + sinf(a) * 0.45f, p.y, p.z + cosf(a) * 0.45f}, {dx * 2 + sinf(a) * s, 4.5f + rnd() * 3, dz * 2 + cosf(a) * s}, i % 3 ? rgb(112, 214, 112) : rgb(178, 240, 160), 0.17f, 1.9f, true); }
}
void dizzy(V3 h, float t, float w) { if (stars.size() > 40) return; for (int i = 0; i < 3; i++) { const float a = t * 4.6f + i * 2.0944f; stars.push_back({{h.x + sinf(a) * 0.66f, h.y + 0.42f + 0.07f * sinf(t * 7 + i * 2), h.z + cosf(a) * 0.66f}, 0.25f * w, t * 3 + i}); } }
void slow(float secs) { slowT = slowL = secs; nSlow++; }
float rate() { return slowT <= 0 ? 1.f : slowT < 0.16f ? lerpf(1.f, 0.24f, slowT / 0.16f) : 0.24f; }
float closer() { return 1 - 0.13f * smooth(zoom); }
void floored(int n, int need) {
    if (n <= 0) return; streak += n; streakT = 9;
    if (streak < need || rest > 0 || P.car >= 0 || P.health <= 0 || peds::standing(P.x, P.z, 30)) return;
    slow(0.62f); rest = 7; streak = 0;
}
void update(float dt) {
    for (auto &b : bursts) b.t += dt; bursts.erase(std::remove_if(bursts.begin(), bursts.end(), [](const Burst &b) { return b.t > lasts(b.kind); }), bursts.end());
    for (auto &s : soons) if ((s.t -= dt) <= 0) { land({s.x, 0, s.z}, s.k); shakeCamera(0.10f * s.k); } soons.erase(std::remove_if(soons.begin(), soons.end(), [](const Soon &s) { return s.t <= 0; }), soons.end());
    const float g = dt * rate() * (heldStill() ? 0.06f : 1);   // these belong to the world, so they slow down with it
    for (auto &q : puffs) { q.t += g; if (q.t < q.wait) continue; q.p = q.p + q.v * g; const float d = expf(-4.2f * g); q.v.x *= d; q.v.z *= d; q.v.y *= 1 - 0.9f * g; } puffs.erase(std::remove_if(puffs.begin(), puffs.end(), [](const Puff &q) { return q.t > q.wait + q.len; }), puffs.end());
    for (auto &q : lumps) { q.t += g; if (q.still) continue; q.v.y -= 25 * g; q.p = q.p + q.v * g; q.a += q.spin * g; q.pitch += q.pv * g; const float y = world::height(q.p.x, q.p.z) + (q.kind == 0 ? 0.28f : 0.10f); if (((int)(q.t * 16) != (int)((q.t - g) * 16)) && q.t < 1.3f) fx::smoke({q.p.x, q.p.y, q.p.z}, 0.5f);
        if (q.p.y < y) { q.p.y = y; if (q.v.y < -5) { land({q.p.x, y, q.p.z}, 0.3f); audio::bullet(1, q.p.x, q.p.z); } q.v.y = -q.v.y * 0.38f; q.v.x *= 0.62f; q.v.z *= 0.62f; q.spin *= 0.6f; q.pv *= 0.4f; if (fabsf(q.v.y) < 1.2f) { q.still = true; q.pitch = 0; } } }
    lumps.erase(std::remove_if(lumps.begin(), lumps.end(), [](const Lump &q) { return q.t > 9; }), lumps.end());
    if (crashCool > 0) crashCool -= dt; const float k = expf(-13 * dt); kx *= k; kz *= k; if (slowT > 0) slowT -= dt; zoom = approach(zoom, slowT > 0.12f ? 1.f : 0.f, (slowT > 0.12f ? 7.f : 2.6f) * dt); if (rest > 0) rest -= dt; if (streakT > 0 && (streakT -= dt) <= 0) streak = 0;
}
void nudge(V3 &eye, V3 &at) { eye.x += kx; eye.z += kz; at.x += kx; at.z += kz; }
void reset() { bursts.clear(); puffs.clear(); lumps.clear(); soons.clear(); stars.clear(); slowT = zoom = kx = kz = 0; streak = 0; }

// ---------------------------------------------------------------- drawn flat, with an ink line round it, like everything else that matters
static VtxVec v;
static void tri(V3 a, V3 b, V3 c, RGB k, uint8_t al) { v.push_back({a.x, a.y, a.z, 0, 0, k.r, k.g, k.b, al}); v.push_back({b.x, b.y, b.z, 0, 0, k.r, k.g, k.b, al}); v.push_back({c.x, c.y, c.z, 0, 0, k.r, k.g, k.b, al}); }
static void spiky(V3 c, V3 r, V3 u, int n, float out, float in, float spin, uint32_t s, float fat, RGB k, uint8_t al) {
    V3 last = c, first = c; for (int i = 0; i <= n * 2; i++) { const int j = i % (n * 2); const bool tip = j & 1; const float a = spin + j * PI / n, q = (tip ? out * (0.74f + 0.40f * R(s, j)) : in * (0.9f + 0.2f * R(s, j))) + fat * (tip ? 1.9f : 1); const V3 p = c + r * (cosf(a) * q) + u * (sinf(a) * q); if (i) tri(c, last, p, k, al); else first = p; last = p; } (void)first;
}
static void ball(V3 c, V3 r, V3 u, float R_, RGB k) { const int N = 12; V3 last = c + r * R_; for (int i = 1; i <= N; i++) { const float a = i * 2 * PI / N; const V3 p = c + r * (cosf(a) * R_) + u * (sinf(a) * R_); tri(c, last, p, k, 255); last = p; } }
void drawWorld() {
    if (lumps.empty()) return; static MeshBuilder m; m.clear();
    for (auto &q : lumps) { if (!cull::sphere(q.p.x, q.p.y, q.p.z, 1.2f)) continue; const float k = q.t > 8 ? std::max(0.05f, 9 - q.t) : 1, ca = cosf(q.a), sa = sinf(q.a), cp = cosf(q.pitch), sp = sinf(q.pitch);
        const V3 X = {ca, 0, -sa}, Z = {sa * cp, sp, ca * cp}, Y = cross(Z, X); M4 M = {{X.x * k, X.y * k, X.z * k, 0, Y.x * k, Y.y * k, Y.z * k, 0, Z.x * k, Z.y * k, Z.z * k, 0, q.p.x, q.p.y, q.p.z, 1}};
        auto at = [&](float x, float y, float z, float drop) { return V3{M.m[0] * x + M.m[4] * y + M.m[8] * z + M.m[12], M.m[1] * x + M.m[5] * y + M.m[9] * z + M.m[13] - drop, M.m[2] * x + M.m[6] * y + M.m[10] * z + M.m[14]}; };
        if (q.kind == 0) {   // a wheel
            const int N = 10; auto disc = [&](float R_, float y, float drop, RGB c) { const V3 o = at(0, y, 0, drop); for (int i = 0; i < N; i++) { const float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N; m.tri(o, at(cosf(a0) * R_, y, sinf(a0) * R_, drop), at(cosf(a1) * R_, y, sinf(a1) * R_, drop), c); } };
            const RGB K = rgb(16, 10, 22); disc(0.62f, 0, 0.30f, K); for (int i = 0; i < N; i++) { const float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N, c0 = cosf(a0) * 0.54f, s0 = sinf(a0) * 0.54f, c1 = cosf(a1) * 0.54f, s1 = sinf(a1) * 0.54f; m.quad(at(c0, -0.2f, s0, 0), at(c1, -0.2f, s1, 0), at(c1, 0.2f, s1, 0), at(c0, 0.2f, s0, 0), shade(q.c, 0.75f + 0.25f * cosf(a0 - 1))); }
            for (int e = -1; e <= 1; e += 2) { disc(0.54f, 0.2f * e, 0, q.c); disc(0.30f, 0.215f * e, 0, rgb(168, 172, 186)); disc(0.11f, 0.23f * e, 0, rgb(70, 72, 84)); } continue;
        }
        const float hx = q.kind == 1 ? 0.78f : 1.05f, hy = 0.07f, hz = q.kind == 1 ? 0.60f : 0.20f;
        for (int pass = 0; pass < 2; pass++) { const float e = pass ? 0 : 0.085f, drop = pass ? 0 : 0.16f; V3 P_[8]; for (int i = 0; i < 8; i++) P_[i] = at((i & 1 ? 1 : -1) * (hx + e), (i & 2 ? 1 : -1) * hy, (i & 4 ? 1 : -1) * (hz + e), drop);
            static const int F[6][4] = {{2, 6, 7, 3}, {0, 1, 5, 4}, {0, 4, 6, 2}, {1, 3, 7, 5}, {4, 5, 7, 6}, {0, 2, 3, 1}}; static const float SH[6] = {1.0f, 0.62f, 0.72f, 0.80f, 0.86f, 0.66f}; for (int i = 0; i < 6; i++) m.quad(P_[F[i][0]], P_[F[i][1]], P_[F[i][2]], P_[F[i][3]], pass ? shade(q.c, SH[i]) : rgb(16, 10, 22)); }
    }
    if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size());
}
static void cloud(V3 r, V3 u) {   // back to front by layer: the line, the smoke, the fire, the heart of it
    struct Ball { V3 c; float R, k; }; static std::vector<Ball> b; b.clear();
    for (auto &q : puffs) { if (q.t < q.wait) continue; const float k = (q.t - q.wait) / q.len, grow = 1 - (1 - std::min(1.f, k * 3.2f)) * (1 - std::min(1.f, k * 3.2f)), gone = k > 0.62f ? 1 - smooth((k - 0.62f) / 0.38f) : 1; const float R_ = q.r * (0.35f + 0.65f * grow) * gone; if (R_ > 0.05f) b.push_back({q.p, R_, k}); }
    for (auto &q : b) ball(q.c, r, u, q.R + 0.13f, rgb(20, 12, 28));
    for (auto &q : b) ball(q.c, r, u, q.R, q.k < 0.34f ? mix(rgb(255, 176, 40), rgb(244, 96, 28), q.k / 0.34f) : q.k < 0.60f ? mix(rgb(244, 96, 28), rgb(96, 62, 70), (q.k - 0.34f) / 0.26f) : rgb(96, 62, 70));
    for (auto &q : b) if (q.k < 0.72f) ball(q.c + u * (q.R * 0.16f) - r * (q.R * 0.12f), r, u, q.R * 0.72f, q.k < 0.30f ? mix(rgb(255, 236, 130), rgb(255, 160, 40), q.k / 0.30f) : q.k < 0.55f ? mix(rgb(255, 160, 40), rgb(128, 84, 84), (q.k - 0.30f) / 0.25f) : rgb(128, 84, 84));
    for (auto &q : b) if (q.k < 0.34f) ball(q.c + u * (q.R * 0.20f) - r * (q.R * 0.16f), r, u, q.R * 0.44f * (1 - q.k / 0.34f * 0.7f), rgb(255, 253, 232));
}
void draw(V3 r, V3 u) {
    v.clear(); const V3 f = cross(r, u); cloud(r, u);
    for (auto &b : bursts) {
        const float L = lasts(b.kind), t = b.t / L, pop = t < 0.16f ? 0.72f + 1.75f * t : 1, go = t > 0.5f ? 1 - smooth((t - 0.5f) / 0.5f) : 1, S = b.size * pop * (0.25f + 0.75f * go), ink = 0.085f + 0.02f * b.size;
        const RGB hot = b.kind == THEIRS ? rgb(255, 66, 52) : b.kind == METAL ? rgb(255, 170, 60) : rgb(255, 196, 40), core = b.kind == THEIRS ? rgb(255, 214, 190) : rgb(255, 252, 232), K = rgb(20, 12, 28); const V3 c = b.p - f * 0.0f;
        const float ya = atan2f(b.dx, b.dz); const int n = b.kind == BIG ? 9 : b.size > 1.1f ? 7 : 5;   // what flies off it, the way it was going
        for (int i = 0; i < n; i++) { const float a = ya + (n > 1 ? (i / (n - 1.f) - 0.5f) : 0) * (b.kind == BIG ? 4.4f : 2.3f) + (R(b.s, 40 + i) - 0.5f) * 0.3f, far = b.size * (1.5f + 1.2f * R(b.s, 60 + i)), h0 = far * (0.45f + 0.55f * smooth(std::min(1.f, t * 2.2f))), ln = b.size * (0.95f - 0.8f * t); if (ln < 0.08f) continue;
            const V3 d = {sinf(a), 0.10f, cosf(a)}, A = c + d * std::max(0.f, h0 - ln), B = c + d * h0; V3 s = norm(cross(d, f)); const float w = 0.085f * b.size * (1 - 0.6f * t) + 0.03f; const V3 e = d * (ink * 2.2f); tri(A - e, B + s * (w + ink) + e * 0.4f, B - s * (w + ink) + e * 0.4f, K, 255); tri(B + s * (w + ink) + e * 0.4f, B + e * 1.3f, B - s * (w + ink) + e * 0.4f, K, 255); tri(A, B + s * w, B - s * w, t < 0.4f ? core : hot, 255); tri(B + s * w, B + e * 0.5f, B - s * w, t < 0.4f ? core : hot, 255); }
        if (go < 0.06f) continue; const int N = b.kind == BIG ? 11 : 8; const float sp = R(b.s, 9) * 3;
        spiky(c, r, u, N, S, S * 0.52f, sp, b.s, ink, K, 255); spiky(c, r, u, N, S, S * 0.52f, sp, b.s, 0, hot, 255); spiky(c, r, u, N, S * 0.66f, S * 0.36f, sp, b.s, 0, core, 255);
    }
    for (auto &s : stars) { spiky(s.p, r, u, 5, s.s, s.s * 0.42f, s.a, 7, 0.055f, rgb(20, 12, 28), 255); spiky(s.p, r, u, 5, s.s, s.s * 0.42f, s.a, 7, 0, rgb(255, 224, 70), 255); }
    stars.clear(); if (v.empty()) return; glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); drawArrays(v.data(), (int)v.size()); glDepthMask(GL_TRUE); glEnable(GL_DEPTH_TEST);
}
bool debug(const char *s) {
    if (!strcmp(s, "whamstat")) { printf("WHAM hits %d lands %d slow %d crashes %d rate %.2f streak %d\n", nHits, nLand, nSlow, nCrash, rate(), streak); return true; }
    int h; if (sscanf(s, "fallas %d", &h) == 1) { peds::forceFall(h); return true; }
    float a, b; if (sscanf(s, "wham %f %f", &a, &b) == 2) { hit({P.x + sinf(P.h) * 2, P.y + 2, P.z + cosf(P.h) * 2}, sinf(P.h), cosf(P.h), b, (int)a); return true; }
    return false;
}
}
