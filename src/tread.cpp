#include "tread.h"
#include "wham.h"
#include "audio.h"
#include "world.h"
#include "render.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>
namespace tread {
static float rnd() { static uint32_t s = 0x7EAD; s = s * 1664525u + 1013904223u; return (s >> 8) * (1.f / 16777216.f); }
enum { ROAD, WALK, GRASS, SAND, WOOD, OTHER };
static int under(float x, float z) {   // (a drive's edge wanders through its cells, so there's no telling road from pavement along one)
    switch (world::cellAt(x, z)) { case world::C_ROAD: return ROAD; case world::C_WALK: case world::C_PLAZA: return WALK; case world::C_PARK: return GRASS; case world::C_BEACH: return SAND; case world::C_PIER: return WOOD; } return OTHER;
}
struct Cap { V3 p; float h, v, spin, lean, turn, t, fall; RGB c; bool down; }; static std::vector<Cap> caps; static int nKerb = 0, nCap = 0, nBang = 0, nClod = 0;
static bool hasCaps(int t) { return t == CAR_FEROCE || t == CAR_CABBIE || t == CAR_CRUISER || t == CAR_SUAVE || t == CAR_THUNDER || t == CAR_PICO || t == CAR_DAYDREAM || t == CAR_LANDLORD; }
void cap(Car &c, float nx, float nz, float v) {
    if (v < 9 || !hasCaps(c.type) || c.caps == 15 || caps.size() > 11 || rnd() > clampf((v - 7) * 0.045f, 0.12f, 0.6f)) return;
    const float s = sinf(c.h), k = cosf(c.h), f = nx * s + nz * k, r = nx * k - nz * s; int w = (f > 0 ? 2 : 0) | (r > 0 ? 1 : 0); if (c.caps >> w & 1) w ^= 1; if (c.caps >> w & 1) return; c.caps |= 1 << w;   // off the corner that got hit
    const CarType &t = CAR_TYPES[c.type]; const float lx = (w & 1 ? -1 : 1) * (t.wid * 0.5f + 0.1f), lz = (w & 2 ? -1 : 1) * t.len * 0.34f, sp = sqrtf(c.vx * c.vx + c.vz * c.vz);
    Cap q = {}; q.p = {c.x + k * lx + s * lz, c.y + 0.5f, c.z - s * lx + k * lz}; q.h = atan2f(c.vx + k * (w & 1 ? -2.f : 2.f), c.vz - s * (w & 1 ? -2.f : 2.f)) + (rnd() - 0.5f) * 0.7f; q.v = std::max(5.f, sp * (0.7f + 0.5f * rnd())); q.turn = (rnd() < 0.5f ? -1 : 1) * (0.25f + 0.5f * rnd()); q.c = c.type == CAR_SUAVE ? rgb(255, 214, 110) : rgb(224, 228, 238); caps.push_back(q); nCap++; audio::bullet(1, q.p.x, q.p.z);
}
static void rolling(float dt) {
    for (auto &q : caps) {
        q.t += dt; if (q.down) { q.fall = std::max(0.f, q.fall - dt); continue; }
        q.v -= (1.6f + q.v * 0.22f) * dt; q.h += q.turn * (1 + 9 / std::max(2.f, q.v)) * dt; q.spin += q.v / 0.34f * dt; q.lean += (clampf(3.2f / std::max(1.5f, q.v), 0, 1) * 0.6f * (q.turn > 0 ? 1 : -1) - q.lean) * std::min(1.f, 5 * dt);
        const float nx = q.p.x + sinf(q.h) * q.v * dt, nz = q.p.z + cosf(q.h) * q.v * dt; if (world::isWater(nx, nz)) { q.t = 99; fx::water({nx, 0.2f, nz}, {0, 3, 0}); continue; }
        if (world::blocksShot(nx, nz, q.p.y)) { q.h += PI * 0.7f; q.v *= 0.5f; audio::bullet(1, q.p.x, q.p.z); } else { q.p.x = nx; q.p.z = nz; }
        const float g = world::height(q.p.x, q.p.z) + 0.36f; q.p.y = q.p.y > g + 0.05f ? std::max(g, q.p.y - 5 * dt) : g;
        if (q.v < 1.5f) { q.down = true; q.fall = 0.9f; audio::coinsDown(q.p.x, q.p.z); }
    }
    caps.erase(std::remove_if(caps.begin(), caps.end(), [](const Cap &q) { return q.t > 24 || (q.t > 6 && (q.p.x - P.x) * (q.p.x - P.x) + (q.p.z - P.z) * (q.p.z - P.z) > 70 * 70); }), caps.end());
}
static void wheelsOn(Car &c, bool mine, float d2, float dt) {
    const CarType &t = CAR_TYPES[c.type]; const float s = sinf(c.h), k = cosf(c.h), L = t.len * 0.34f, W = t.wid * 0.42f, sp = sqrtf(c.vx * c.vx + c.vz * c.vz); if (c.air) { c.gnd[0] = c.gnd[1] = 255; return; }
    const float way = c.vx * s + c.vz * k >= 0 ? 1.f : -1.f;
    for (int e = 0; e < 2; e++) {   // front wheels, then back: up the kerb or down it, one end at a time
        const float lz = e ? -L : L, x = c.x + s * lz, z = c.z + k * lz; const int g = under(x, z), was = c.gnd[e]; c.gnd[e] = (uint8_t)g; if (was > OTHER || g == was || sp < 4) continue; const bool up = was == ROAD && (g == WALK || g == GRASS), dn = (was == WALK || was == GRASS) && g == ROAD; if (!up && !dn) continue;
        const float q = clampf(sp / 16, 0.3f, 1.1f) * (up ? 1 : 0.7f); nKerb++; c.noseV += (up == !e ? -1.f : 1.f) * q * 1.15f; c.leanV += (rnd() < 0.5f ? -1 : 1) * q * 0.7f; if (!c.driven && !c.hoon) c.roll = clampf(c.roll + (rnd() - 0.5f) * 0.10f * q, -0.2f, 0.2f);
        if (d2 < 45 * 45) { audio::kerb(x, z, q, mine); fx::puff({x, c.y + 0.25f, z}, {-c.vx * 0.05f, 0.5f, -c.vz * 0.05f}, 0.35f, 0.35f); } if (mine) shakeCamera(0.035f * q);
    }
    const int b = c.gnd[1]; if ((b == GRASS || b == SAND) && sp > 5) {   // off the road: she shakes, and it flies
        const float q = clampf((sp - 4) / 18, 0, 1); c.rough += sp * dt; if (c.driven || c.hoon) { c.noseV += sinf(c.rough * 1.9f) * 2.4f * q * dt * 2; c.leanV += sinf(c.rough * 1.31f + 1) * 4.2f * q * dt * 2; }
        if (d2 < 60 * 60 && (c.clod -= dt * (0.4f + q)) <= 0) { c.clod = 0.045f; const float e = rnd() < 0.5f ? 1.f : -1.f; const V3 p = {c.x - s * L * way + k * W * e, c.y + 0.25f, c.z - k * L * way - s * W * e}; nClod++;
            if (weather::wetness() < 0.5f) fx::tyre(p, {c.vx * 0.30f, 0, c.vz * 0.30f}, 0.25f + 0.5f * q, true);
            if (rnd() < 0.4f + 0.4f * q) { const float w = (rnd() - 0.5f) * 3; fx::bit(p, {-s * way * (2 + rnd() * 4) + k * w + c.vx * 0.2f, 2.5f + rnd() * 3.5f * (0.5f + q), -k * way * (2 + rnd() * 4) - s * w + c.vz * 0.2f}, b == SAND ? rgb(244, 222, 166) : rnd() < 0.6f ? rgb(138, 178, 84) : rgb(150, 112, 76), 0.10f + rnd() * 0.07f, 0.8f + rnd() * 0.4f); } }
    }
}
// where the exhausts come out
static V3 pipe(const Car &c, int e) { const CarType &t = CAR_TYPES[c.type]; const float s = sinf(c.h), k = cosf(c.h), lz = -t.len * 0.5f - 0.05f, lx = (e ? -1 : 1) * t.wid * 0.28f; return {c.x + s * lz + k * lx, c.y + 0.42f, c.z + k * lz - s * lx}; }
static void bang(const Car &c, float k) { const float s = sinf(c.h), q = cosf(c.h); for (int e = 0; e < 2; e++) fx::jet(pipe(c, e), {c.vx - s * (3 + 3 * k), 0.4f, c.vz - q * (3 + 3 * k)}, 0.08f + 0.05f * k); nBang++; }
static void engine(Car &c, float dt) {   // yours
    static uint32_t id = 0; static float gas = 0, idle = 0, rest = 0; static int shifts = 0; if (c.id != id) { id = c.id; gas = 0; rest = 1; shifts = audio::shifts(); } const CarType &t = CAR_TYPES[c.type]; const float sp = sqrtf(c.vx * c.vx + c.vz * c.vz), load = audio::pedal(); rest -= dt;
    const bool loud = c.type == CAR_THUNDER || c.type == CAR_VELA || c.type == CAR_RAGAZZA || c.type == CAR_FEROCE, old = c.type == CAR_SUAVE || c.type == CAR_SOFA || c.type == CAR_LANDLORD || c.type == CAR_DAYDREAM || c.type == CAR_THUNDER || c.type == CAR_MULE || c.type == CAR_BISON || c.type == CAR_CABBIE, electric = c.type == CAR_TOASTR || c.type == CAR_WAYNO || c.type == CAR_VIRTUE;
    if (shifts != audio::shifts()) { shifts = audio::shifts(); if (!electric && load > 0.5f) { c.noseV += 0.35f; if (loud && rest <= 0) { bang(c, 0.5f); rest = 0.3f; } } }   // a nod as the next one goes in
    if (loud && gas > 0.6f && load < 0.1f && sp > t.top * 0.62f && rest <= 0) { bang(c, 1); audio::overrun(c.x, c.z); rest = 1.1f; } gas = load;
    if (old && !c.wrecked && !P.hide && (idle -= dt * (sp < 2 ? 1 : load > 0.5f && sp < 14 ? 2.6f : 0.25f)) <= 0) { idle = 0.42f; fx::gas(pipe(c, 0), c.type == CAR_DAYDREAM ? rgb(206, 196, 222) : rgb(158, 156, 164), 0.30f + 0.12f * load); }   // (the camper's is a funny colour)
}
void update(float dt) {
    if (dt <= 0) return; rolling(dt); static float beep = 0; beep -= dt;
    for (auto &c : cars) {
        if (isBoat(c.type) || c.type == CAR_TRAM) continue; const float dx = c.x - P.x, dz = c.z - P.z, d2 = dx * dx + dz * dz; if (d2 > 80 * 80) { c.gnd[0] = c.gnd[1] = 255; continue; } const bool mine = P.car >= 0 && &cars[P.car] == &c; wheelsOn(c, mine, d2, dt); if (mine && !c.wrecked) engine(c, dt);
        if (beep <= 0 && !c.wrecked && (c.type == CAR_MULE || c.type == CAR_SHUTTLE || c.type == CAR_ENGINE || c.type == CAR_AMBULANCE) && d2 < 45 * 45 && (c.hasDriver || c.driven) && c.vx * sinf(c.h) + c.vz * cosf(c.h) < -0.7f) { beep = 0.95f; audio::backing(c.x, c.z); }   // everybody knows you're reversing
    }
}
void reset() { caps.clear(); }
void drawWorld() {
    if (caps.empty()) return; static MeshBuilder m; m.clear(); const int N = 10; const RGB K = rgb(16, 10, 22);
    for (auto &q : caps) { if (!cull::sphere(q.p.x, q.p.y, q.p.z, 1)) continue; const float gone = q.t > 22 ? std::max(0.05f, (24 - q.t) / 2) : 1;
        V3 n, u, r; V3 p = q.p; if (!q.down) { const V3 f = {sinf(q.h), 0, cosf(q.h)}; r = {cosf(q.h) * cosf(q.lean), -sinf(q.lean), -sinf(q.h) * cosf(q.lean)}; n = r; u = cross(f, r); r = f; if (u.y < 0) u = u * -1.f; }
        else { const float w = q.fall > 0 ? 0.55f * q.fall / 0.9f : 0, a = q.t * (18 + 20 * (1 - q.fall)); n = norm(v3(sinf(a) * w, 1, cosf(a) * w)); r = norm(cross(v3(0, 0, 1), n)); u = cross(n, r); p.y = world::height(p.x, p.z) + 0.10f + 0.26f * w; }   // round and round on its rim, faster and flatter
        auto disc = [&](float R, float o, RGB c) { for (int i = 0; i < N; i++) { const float a = q.spin + i * 2 * PI / N, b = a + 2 * PI / N; const V3 c0 = p + n * o, A = c0 + r * (cosf(a) * R) + u * (sinf(a) * R), B = c0 + r * (cosf(b) * R) + u * (sinf(b) * R); m.tri(c0, A, B, c); m.tri(c0, B, A, c); } };
        disc(0.43f * gone, 0, K); for (int e = -1; e <= 1; e += 2) { disc(0.34f * gone, 0.03f * e, q.c); disc(0.20f * gone, 0.045f * e, shade(q.c, 0.72f)); disc(0.09f * gone, 0.06f * e, rgb(250, 250, 255)); for (int i = 0; i < 2; i++) { const float a = q.spin + i * PI; const V3 c0 = p + n * (0.05f * e); m.tri(c0, c0 + (r * cosf(a - 0.3f) + u * sinf(a - 0.3f)) * (0.33f * gone), c0 + (r * cosf(a + 0.3f) + u * sinf(a + 0.3f)) * (0.33f * gone), shade(q.c, 0.55f)); m.tri(c0, c0 + (r * cosf(a + 0.3f) + u * sinf(a + 0.3f)) * (0.33f * gone), c0 + (r * cosf(a - 0.3f) + u * sinf(a - 0.3f)) * (0.33f * gone), shade(q.c, 0.55f)); } }
    }
    if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size());
}
bool debug(const char *s) {
    if (!strcmp(s, "treadstat")) { printf("TREAD kerbs %d caps %d bangs %d clods %d rolling %d\n", nKerb, nCap, nBang, nClod, (int)caps.size()); return true; }
    if (!strcmp(s, "popcap")) { for (auto &c : cars) { const float d = (c.x - P.x) * (c.x - P.x) + (c.z - P.z) * (c.z - P.z); if (d < 400 && hasCaps(c.type)) { for (int i = 0; i < 30 && c.caps != 15; i++) cap(c, sinf(c.h + i), cosf(c.h + i), 20); break; } } return true; }
    return false;
}
}
