#include "wham.h"
#include "game.h"
#include "world.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>

namespace fx {
enum { SMOKE, FIRE, FLASH, DEBRIS, BLOOD, SPARK, DUST, WATER, STEAM, CASING, SHOCK, JET, TYRE, DIRT, SLOP, GAS, BIT, BILL };
struct Part { V3 p, v; float life, max, size; int type; RGB c = {255, 255, 255}; };
static std::vector<Part> parts;
static GLuint tex; float dark = 0;   // how much of the daylight's gone: smoke is only as bright as the street
void init() {
    static uint8_t px[32 * 32 * 4];
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        float d = sqrtf((x - 15.5f) * (x - 15.5f) + (y - 15.5f) * (y - 15.5f)) / 16.f;
        float n = ((hash2(x / 3, y / 3, 1) & 255) / 255.f) * 0.25f;
        uint8_t *p = &px[(y * 32 + x) * 4];
        p[0] = p[1] = p[2] = 255; p[3] = (uint8_t)(255 * clampf(1 - d - n * d, 0, 1));
    }
    tex = makeTexture(32, 32, px, true, false);
}
static float rnd() { return (rand() & 1023) / 1023.f; }
void smoke(V3 p, float s) {
    if (parts.size() > 600) return;
    parts.push_back({p, {rnd() - 0.5f, 2.5f + rnd(), rnd() - 0.5f}, 1.8f, 1.8f, s * (0.8f + rnd() * 0.5f), SMOKE});
}
void fire(V3 p, float s) {
    if (parts.size() > 600) return;
    parts.push_back({{p.x + (rnd() - 0.5f) * s, p.y, p.z + (rnd() - 0.5f) * s}, {0, 3 + rnd() * 2, 0}, 0.5f, 0.5f, s * (0.6f + rnd() * 0.5f), FIRE});
}
void jet(V3 p, V3 v, float life) { if (parts.size() > 620) return; parts.push_back({p, v, life, life, 0.45f, JET}); }
void explosion(V3 p) {
    audio::explosion(p.x, p.z); wham::blast(p, 1);
    parts.push_back({p, {0, 0, 0}, 0.20f, 0.20f, 13, FLASH});
    // chain reactions shouldn't snowball: fewer sprites while the pool is busy (big alpha sprites are the Vita's fill-rate cost)
    float q = parts.size() > 400 ? 0.4f : parts.size() > 250 ? 0.65f : 1.f;
    for (int i = 0; i < (int)(6 * q); i++) {
        float a = rnd() * 2 * PI, s = 4 + rnd() * 10;
        parts.push_back({{p.x, p.y + 1, p.z}, {cosf(a) * s, 2 + rnd() * 6, sinf(a) * s}, 0.7f, 0.7f, 2.5f + rnd() * 2, FIRE});
    }
    for (int i = 0; i < (int)(7 * q); i++) {
        float a = rnd() * 2 * PI, s = 2 + rnd() * 4;
        parts.push_back({{p.x, p.y + 1, p.z}, {cosf(a) * s, 4 + rnd() * 4, sinf(a) * s}, 2.5f, 2.5f, 3 + rnd() * 3, SMOKE});
    }
    for (int i = 0; i < (int)(10 * q); i++) {
        float a = rnd() * 2 * PI, s = 6 + rnd() * 10;
        parts.push_back({{p.x, p.y + 1, p.z}, {cosf(a) * s, 8 + rnd() * 8, sinf(a) * s}, 1.6f, 1.6f, 0.5f, DEBRIS});
    }
    parts.push_back({{p.x, world::height(p.x, p.z) + 0.4f, p.z}, {0, 0, 0}, 0.45f, 0.45f, 2, SHOCK});   // ground shockwave
    scorch(p.x, p.z, 3.5f);
}
// ---- scorch marks: dark blotches left by explosions, fading over two minutes
struct Scorch { float x, z, r, t; bool red; };
static Scorch scorches[40]; static int scorchHead;
void scorch(float x, float z, float r) { scorches[scorchHead] = {x, z, r, 120, false}; scorchHead = (scorchHead + 1) % 40; }
void splat(float x, float z, float r) { scorches[scorchHead] = {x, z, r, 45, true}; scorchHead = (scorchHead + 1) % 40; }
void drawScorches() {
    static VtxVec v; v.clear();
    for (auto &s : scorches) {
        if (s.t <= 0) continue;
        float dx = s.x - P.x, dz = s.z - P.z; if (dx * dx + dz * dz > 150 * 150) continue;
        uint8_t a = (uint8_t)((s.red ? 225 : 200) * clampf(s.t / (s.red ? 12.f : 30.f), 0, 1)); const uint8_t c0 = s.red ? 128 : 15, c1 = s.red ? 10 : 12, c2 = s.red ? 18 : 10;
        float y = world::height(s.x, s.z) + 0.16f, r = s.r * (s.red ? 0.55f + 0.45f * clampf((45 - s.t) * 2.5f, 0, 1) : 1);
        Vtx q[6] = {{s.x-r,y,s.z-r,0,0,c0,c1,c2,a},{s.x+r,y,s.z-r,1,0,c0,c1,c2,a},{s.x+r,y,s.z+r,1,1,c0,c1,c2,a},
                    {s.x-r,y,s.z-r,0,0,c0,c1,c2,a},{s.x+r,y,s.z+r,1,1,c0,c1,c2,a},{s.x-r,y,s.z+r,0,1,c0,c1,c2,a}};
        v.insert(v.end(), q, q + 6);
    }
    if (v.empty()) return;
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tex);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    drawArrays(v.data(), (int)v.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
// ---- spent brass flicked out of the player's gun
void casing(V3 p, float h, bool mag) {
    if (parts.size() > 650) return;
    float rx = cosf(h), rz = -sinf(h);
    if (mag) { parts.push_back({p, {rx * 0.8f + (rnd() - .5f), 0.4f, rz * 0.8f + (rnd() - .5f)}, 2.4f, 2.4f, 0.20f, CASING}); return; }   // an empty magazine
    parts.push_back({p, {rx * (3 + rnd() * 2), 3 + rnd() * 2, rz * (3 + rnd() * 2)}, 1.2f, 1.2f, 0.09f, CASING});
}
GLuint texture() { return tex; }
void blood(V3 p) { for (int i = 0; i < 5; i++) parts.push_back({p, {(rnd() - .5f) * 4, rnd() * 3, (rnd() - .5f) * 4}, 0.45f, 0.45f, 0.5f + rnd() * 0.4f, BLOOD}); }
void gore(V3 p, float dx, float dz) {
    if (parts.size() > 620) return; for (int i = 0; i < 9; i++) { const float s = 3 + rnd() * 7, w = (rnd() - .5f) * 3.4f; parts.push_back({p, {dx * s + dz * w, 1.2f + rnd() * 3.4f, dz * s - dx * w}, 0.5f, 0.5f, 0.28f + rnd() * 0.42f, BLOOD}); }
}
void sparks(V3 p) { for (int i = 0; i < 4; i++) parts.push_back({p, {(rnd() - .5f) * 8, rnd() * 5, (rnd() - .5f) * 8}, 0.2f, 0.2f, 0.25f, SPARK}); }
void dust(V3 p) { if (parts.size() < 600) parts.push_back({p, {(rnd() - .5f), 1.2f + rnd(), (rnd() - .5f)}, 1.1f, 1.1f, 0.9f + rnd() * 0.5f, DUST}); }
// tyre smoke: rolls off the wheel low and thick, then opens out and hangs over the road. dirt: the same off grass and sand
void tyre(V3 p, V3 v, float k, bool dirt) { if (parts.size() < 540) { const float l = (dirt ? 0.8f : 1.25f) * (0.75f + rnd() * 0.5f); parts.push_back({p, {v.x + (rnd() - .5f) * 1.6f, 0.5f + rnd() * 0.9f, v.z + (rnd() - .5f) * 1.6f}, l, l, (0.42f + rnd() * 0.25f) * (0.6f + 0.4f * k), dirt ? DIRT : TYRE}); } }
void water(V3 p, V3 v) { if (parts.size() < 700) parts.push_back({p, v, 0.9f, 0.9f, 0.55f + rnd() * 0.35f, WATER}); }
void puff(V3 p, V3 v, float size, float life) { if (parts.size() < 640) parts.push_back({p, v, life, life, size, DUST}); }
void bit(V3 p, V3 v, RGB c, float size, float life, bool flat) { if (parts.size() < 680) { parts.push_back({p, v, life, life, size, flat ? BILL : BIT}); parts.back().c = c; } }
void slop(V3 p, V3 v) { if (parts.size() < 700) parts.push_back({p, v, 0.9f, 0.9f, 0.6f + rnd() * 0.4f, SLOP}); }
void gas(V3 p, RGB c, float size) { if (parts.size() < 560) { parts.push_back({p, {(rnd() - .5f) * 1.6f, 0.5f + rnd() * 0.7f, (rnd() - .5f) * 1.6f}, 2.4f, 2.4f, size, GAS}); parts.back().c = c; } }
void steam(V3 p) { if (parts.size() < 650) parts.push_back({p, {(rnd() - .5f) * 2, 3 + rnd() * 2, (rnd() - .5f) * 2}, 1.4f, 1.4f, 1.6f + rnd(), STEAM}); }
void muzzle(V3 p) { parts.push_back({p, {0, 0, 0}, 0.06f, 0.06f, 1.1f, FLASH}); }
struct Skid { V3 p[4]; float t; };
static Skid skids[700]; static int skidN, skidHead;
void skid(V3 a0, V3 a1, V3 b0, V3 b1) {
    Skid &s = skids[skidHead]; s.p[0] = a0; s.p[1] = a1; s.p[2] = b1; s.p[3] = b0; s.t = 30;
    skidHead = (skidHead + 1) % 700; if (skidN < 700) skidN++;
}
void drawSkids() {
    static VtxVec v; v.clear();
    for (int i = 0; i < skidN; i++) {
        Skid &s = skids[i]; if (s.t <= 0) continue;
        float dx = s.p[0].x - P.x, dz = s.p[0].z - P.z; if (dx * dx + dz * dz > 150 * 150 || !cull::sphere(s.p[0].x, s.p[0].y, s.p[0].z, 2)) continue;
        uint8_t a = (uint8_t)(120 * clampf(s.t / 10.f, 0, 1));
        int o[6] = {0, 1, 2, 0, 2, 3};
        for (int k : o) v.push_back({s.p[k].x, s.p[k].y, s.p[k].z, 0, 0, 20, 18, 22, a});
    }
    drawArrays(v.data(), (int)v.size());
}
void update(float dt) {
    for (int i = 0; i < skidN; i++) skids[i].t -= dt;
    for (auto &s : scorches) s.t -= dt;
    for (auto &p : parts) {
        p.life -= dt;
        p.p = p.p + p.v * dt;
        if (p.type == SMOKE || p.type == DUST) { p.v = p.v * (1 - 0.8f * dt); p.size += dt * 1.6f; }
        if (p.type == TYRE || p.type == DIRT) { const float q = 1 - 2.2f * dt; p.v.x *= q; p.v.z *= q; p.size += dt * (p.life > p.max * 0.6f ? 3.4f : 1.1f); }
        if (p.type == BLOOD || p.type == SPARK) p.v.y -= 12 * dt;
        if (p.type == FIRE) p.v.y += 2 * dt;
        if (p.type == JET) { p.size += dt * 4.4f; p.v = p.v * (1 - 1.1f * dt); p.v.y += 3 * dt; const float g = world::height(p.p.x, p.p.z) + 0.3f; if (p.p.y < g) { p.p.y = g; p.v.y = 0; } }
        if (p.type == STEAM) { p.v = p.v * (1 - 0.6f * dt); p.size += dt * 2.2f; }
        if (p.type == GAS) { p.v = p.v * (1 - 0.5f * dt); p.size += dt * 1.5f; }
        if (p.type == WATER || p.type == SLOP) {
            p.v.y -= 16 * dt; p.size += dt * 0.8f;
            float g = world::height(p.p.x, p.p.z);
            if (p.p.y < g) { p.p.y = g + 0.05f; p.v = p.v * 0.25f; p.v.y = 0; p.life = std::min(p.life, 0.3f); }
        }
        if (p.type == SHOCK) p.size += dt * 26;
        if (p.type == CASING) {
            p.v.y -= 22 * dt;
            float g = world::height(p.p.x, p.p.z);
            if (p.p.y < g + 0.05f) { p.p.y = g + 0.05f; p.v = p.v * 0.35f; p.v.y = -p.v.y * 0.5f; }
        }
        if (p.type == BIT || p.type == BILL) {   // teeth go like gravel; money takes its time
            p.v.y -= (p.type == BIT ? 20 : p.v.y > 0 ? 13 : 5) * dt; if (p.type == BILL) { const float q = 1 - 1.5f * dt; p.v.x = p.v.x * q + sinf(p.life * 9 + p.size * 90) * 5 * dt; p.v.z *= q; p.v.y = std::max(p.v.y, -2.2f); }
            const float g = world::height(p.p.x, p.p.z) + 0.07f; if (p.p.y < g) { p.p.y = g; p.v = p.v * (p.type == BIT ? 0.45f : 0.f); p.v.y = -p.v.y * 0.6f; }
        }
        if (p.type == DEBRIS) {
            p.v.y -= 25 * dt;
            float g = world::height(p.p.x, p.p.z);
            if (p.p.y < g) { p.p.y = g; p.v = p.v * 0.3f; p.v.y = -p.v.y; }
        }
    }
    size_t w = 0;
    for (size_t i = 0; i < parts.size(); i++) if (parts[i].life > 0) parts[w++] = parts[i];
    parts.resize(w);
}
static void quad(VtxVec &v, V3 c, float s, V3 r, V3 u, RGB col, uint8_t a) {
    V3 p0 = c - r * s - u * s, p1 = c + r * s - u * s, p2 = c + r * s + u * s, p3 = c - r * s + u * s;
    Vtx A = {p0.x, p0.y, p0.z, 0, 1, col.r, col.g, col.b, a}, B = {p1.x, p1.y, p1.z, 1, 1, col.r, col.g, col.b, a};
    Vtx C = {p2.x, p2.y, p2.z, 1, 0, col.r, col.g, col.b, a}, D = {p3.x, p3.y, p3.z, 0, 0, col.r, col.g, col.b, a};
    v.push_back(A); v.push_back(B); v.push_back(C); v.push_back(A); v.push_back(C); v.push_back(D);
}
static void solid(VtxVec &v, V3 c, float s, V3 r, V3 u, RGB k) { const V3 q[4] = {c - r * s - u * s, c + r * s - u * s, c + r * s + u * s, c - r * s + u * s}; static const int O[6] = {0, 1, 2, 0, 2, 3}; for (int i : O) v.push_back({q[i].x, q[i].y, q[i].z, 0.5f, 0.5f, k.r, k.g, k.b, 255}); }
void draw(V3 r, V3 u) {
    if (parts.empty()) return;
    static VtxVec sm, fi;
    sm.clear(); fi.clear();
    for (auto &p : parts) {
        float k = p.life / p.max;
        if (p.type == SMOKE) quad(sm, p.p, p.size, r, u, rgb(70, 66, 72), (uint8_t)(150 * k));
        else if (p.type == DEBRIS) quad(sm, p.p, p.size, r, u, rgb(30, 25, 25), 255);
        else if (p.type == CASING) quad(sm, p.p, p.size, r, u, rgb(230, 180, 60), 255);
        else if (p.type == BIT) { solid(sm, p.p, p.size + 0.06f, r, u, rgb(24, 16, 30)); solid(sm, p.p, p.size, r, u, p.c); }
        else if (p.type == BILL) { const float a = p.life * 7 + p.size * 40, c = cosf(a), s = sinf(a), w = p.size * (0.45f + 0.55f * fabsf(cosf(p.life * 11))); const V3 X = r * c + u * s, Y = u * c - r * s; V3 P_[4] = {p.p - X * p.size * 1.6f - Y * w, p.p + X * p.size * 1.6f - Y * w, p.p + X * p.size * 1.6f + Y * w, p.p - X * p.size * 1.6f + Y * w}; static const int O[6] = {0, 1, 2, 0, 2, 3}; const uint8_t al = (uint8_t)(255 * std::min(1.f, k * 4)); for (int i : O) sm.push_back({P_[i].x, P_[i].y, P_[i].z, 0.5f, 0.5f, p.c.r, p.c.g, p.c.b, al}); }
        else if (p.type == SHOCK) quad(fi, p.p, p.size, {1, 0, 0}, {0, 0, 1}, rgb(255, 200, 140), (uint8_t)(160 * k));
        else if (p.type == BLOOD) quad(sm, p.p, p.size, r, u, rgb(150, 15, 20), (uint8_t)(230 * k));
        else if (p.type == DUST) quad(sm, p.p, p.size, r, u, rgb(205, 200, 195), (uint8_t)(110 * k));
        else if (p.type == TYRE) quad(sm, p.p, p.size, r, u, mix(rgb(240, 240, 244), rgb(122, 122, 150), dark), (uint8_t)(205 * std::min(1.f, (1 - k) * 9 + 0.35f) * std::min(1.f, k * 1.5f)));
        else if (p.type == DIRT) quad(sm, p.p, p.size, r, u, mix(rgb(150, 122, 86), rgb(70, 60, 62), dark), (uint8_t)(170 * std::min(1.f, k * 1.6f)));
        else if (p.type == WATER) quad(sm, p.p, p.size, r, u, rgb(190, 225, 255), (uint8_t)(200 * k));
        else if (p.type == SLOP) quad(sm, p.p, p.size, r, u, mix(rgb(122, 84, 36), rgb(74, 56, 46), dark), (uint8_t)(225 * k));
        else if (p.type == GAS) quad(sm, p.p, p.size, r, u, p.c, (uint8_t)(74 * std::min(1.f, k * 2) * std::min(1.f, (1 - k) * 4)));
        else if (p.type == STEAM) quad(sm, p.p, p.size, r, u, rgb(235, 235, 240), (uint8_t)(120 * k));
        else if (p.type == SPARK) quad(fi, p.p, p.size, r, u, rgb(255, 230, 140), 255);
        else if (p.type == JET) quad(fi, p.p, p.size, r, u, k > 0.6f ? mix(rgb(255, 190, 80), rgb(190, 220, 255), (k - 0.6f) * 2.5f) : mix(rgb(220, 60, 16), rgb(255, 190, 80), k / 0.6f), (uint8_t)(210 * std::min(1.f, k * 2.2f)));
        else if (p.type == FIRE) {
            quad(fi, p.p, p.size, r, u, mix(rgb(255, 90, 20), rgb(255, 220, 120), k), (uint8_t)(230 * k));
            if (((size_t)&p / sizeof(Part)) % 3 == 0) { V3 g = {p.p.x, world::height(p.p.x, p.p.z) + 0.2f, p.p.z}; quad(fi, g, 3.5f, {1, 0, 0}, {0, 0, 1}, rgb(255, 110, 30), (uint8_t)(60 * k)); }   // firelight on the ground
        } else {
            quad(fi, p.p, p.size * (1.5f - k), r, u, rgb(255, 230, 170), (uint8_t)(255 * k));
            V3 g = {p.p.x, world::height(p.p.x, p.p.z) + 0.2f, p.p.z};   // muzzle flash lights up the street for a frame
            quad(fi, g, 2.6f, {1, 0, 0}, {0, 0, 1}, rgb(255, 200, 110), (uint8_t)(140 * k));
        }
    }
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tex);
    glEnable(GL_BLEND); glDepthMask(GL_FALSE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); drawArrays(sm.data(), (int)sm.size());
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); drawArrays(fi.data(), (int)fi.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
void drawSirens(float t) {
    static VtxVec v; v.clear();
    bool phase = fmodf(t, 0.5f) < 0.25f;
    for (auto &c : cars) {
        if (c.wrecked || !((c.cop && c.ai == AI_PURSUIT) || c.siren || c.flash)) continue;
        float dx = c.x - P.x, dz = c.z - P.z; if (dx * dx + dz * dz > 220 * 220) continue;
        const CarType &ct = CAR_TYPES[c.type];
        float rx = cosf(c.h), rz = -sinf(c.h), y = c.y + ct.hgt + 0.4f;
        V3 a = {c.x + rx * 0.5f, y, c.z + rz * 0.5f}, b = {c.x - rx * 0.5f, y, c.z - rz * 0.5f};
        quad(v, phase ? a : b, 3.2f, {1, 0, 0}, {0, 0, 1}, phase ? rgb(255, 40, 40) : rgb(40, 90, 255), 200);
        V3 gp = phase ? a : b; gp.y = c.y + 0.3f;   // the lightbar washes the street red / blue
        quad(v, gp, 5.5f, {1, 0, 0}, {0, 0, 1}, phase ? rgb(255, 40, 40) : rgb(40, 90, 255), 80);
    }
    if (v.empty()) return;
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tex);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    drawArrays(v.data(), (int)v.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
}
