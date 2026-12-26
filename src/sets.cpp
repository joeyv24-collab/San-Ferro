#include "sets.h"
#include "hud.h"
#include <math.h>
#include <algorithm>
namespace sets {
static GLuint T[NMT], neonTex; static bool loaded = false;
static const char *N[NMT] = {0, "brick", "tile", "plaster", "concrete", "wood", "metal", "cloth", "posters"};
void wants() { for (const char *n : N) if (n) wantTexture(n); wantTexture("neon"); wantTextures(); }   // fetched while you're looking at the title, so the first room you walk into is just there
static void load() {
    if (loaded) return; loaded = true; uint8_t w[4] = {255, 255, 255, 255};
    for (int i = 0; i < NMT; i++) { T[i] = N[i] ? paintedTexture(N[i]) : 0; if (!T[i]) T[i] = makeTexture(1, 1, w, false, true); } neonTex = paintedTexture("neon");
}
GLuint tex(int mt) { load(); return T[mt]; }
// ---------------------------------------------------------------- the kit
static void face(MeshBuilder &b, V3 p, V3 q, V3 r, V3 s, RGB c, float su, float sv, float u0, float v0) { V3 n = cross(q - p, r - p); (void)n; b.quad(p, q, r, s, c, 255, u0, v0, u0 + su, v0 + sv); }
void Kit::box(int mt, float x0, float y0, float z0, float x1, float y1, float z1, RGB c, float e, float s) {
    if (x0 > x1) std::swap(x0, x1); if (y0 > y1) std::swap(y0, y1); if (z0 > z1) std::swap(z0, z1); float w = (x1 - x0) * s, h = (y1 - y0) * s, d = (z1 - z0) * s, o = x0 * 0.37f + z0 * 0.73f + y0 * 0.51f; MeshBuilder &b = m[mt];
    face(b, {x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, c, w, h, o, o); face(b, {x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, c, w, h, o, o);
    face(b, {x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, c, d, h, o, o); face(b, {x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, c, d, h, o, o);
    face(b, {x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}, c, w, d, o, o); face(b, {x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}, shade(c, 0.6f), w, d, o, o);
    if (e > 0) { MeshBuilder t; x0 -= e; y0 -= e; z0 -= e; x1 += e; y1 += e; z1 += e; RGB k = {0, 0, 0}; auto Q = [&](V3 p, V3 q, V3 r, V3 s2) { ink.quad(p, q, r, s2, k); };
        Q({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}); Q({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}); Q({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}); Q({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}); Q({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}); Q({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}); }
}
void Kit::beam(int mt, V3 a, V3 b, float w, RGB c, float e) {   // a square bar between two points
    V3 f = norm(b - a), r = norm(cross(fabsf(f.y) > 0.9f ? V3{1, 0, 0} : V3{0, 1, 0}, f)), u = cross(f, r); float L = sqrtf(dot(b - a, b - a));
    for (int pass = 0; pass < (e > 0 ? 2 : 1); pass++) {
        float h = w / 2 + (pass ? e : 0); V3 A = pass ? a - f * e : a, B = pass ? b + f * e : b; MeshBuilder &o = pass ? ink : m[mt]; RGB k = pass ? RGB{0, 0, 0} : c;
        V3 p[4] = {A - r * h - u * h, A + r * h - u * h, A + r * h + u * h, A - r * h + u * h}, q[4] = {B - r * h - u * h, B + r * h - u * h, B + r * h + u * h, B - r * h + u * h};
        for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; o.quad(q[i], q[j], p[j], p[i], k, 255, 0, 0, w * 0.5f, L * 0.5f); V3 n = cross(q[j] - q[i], p[j] - q[i]), mid = (p[i] + p[j]) * 0.5f - (p[0] + p[2]) * 0.5f; if (dot(n, mid) < 0) { size_t s = o.v.size(); std::swap(o.v[s - 5], o.v[s - 4]); std::swap(o.v[s - 2], o.v[s - 1]); } }
        o.quad(q[0], q[1], q[2], q[3], k); o.quad(p[3], p[2], p[1], p[0], k);
    }
}
void Kit::cyl(int mt, V3 b, float r0, float r1, float h, int n, RGB c, float e) {
    for (int pass = 0; pass < (e > 0 ? 2 : 1); pass++) {
        float g = pass ? e : 0; MeshBuilder &o = pass ? ink : m[mt]; RGB k = pass ? RGB{0, 0, 0} : c; float y0 = b.y - g, y1 = b.y + h + g, R0 = r0 + g, R1 = r1 + g;
        for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; V3 p0 = {b.x + cosf(a0) * R0, y0, b.z + sinf(a0) * R0}, p1 = {b.x + cosf(a1) * R0, y0, b.z + sinf(a1) * R0}, q0 = {b.x + cosf(a0) * R1, y1, b.z + sinf(a0) * R1}, q1 = {b.x + cosf(a1) * R1, y1, b.z + sinf(a1) * R1};
            o.quad(p1, p0, q0, q1, k, 255, i * 0.12f, 0, i * 0.12f + 0.12f, h * 0.5f); if (R1 > 0.002f) o.tri({b.x, y1, b.z}, q1, q0, k); if (R0 > 0.002f) o.tri({b.x, y0, b.z}, p0, p1, k); }
    }
}
void Kit::ball(V3 c, float r, float sy, RGB col, float e, int n) {
    for (int pass = 0; pass < (e > 0 ? 2 : 1); pass++) { float R = r + (pass ? e : 0); MeshBuilder &o = pass ? ink : m[MT_PLAIN]; RGB k = pass ? RGB{0, 0, 0} : col; int v = std::max(3, n / 2);
        for (int j = 0; j < v; j++) { float b0 = -PI / 2 + PI * j / v, b1 = -PI / 2 + PI * (j + 1) / v; for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; auto P = [&](float a, float b) { return V3{c.x + cosf(a) * cosf(b) * R, c.y + sinf(b) * R * sy, c.z + sinf(a) * cosf(b) * R}; };
            if (j == 0) o.tri(P(0, b0), P(a0, b1), P(a1, b1), k); else if (j == v - 1) o.tri(P(a1, b0), P(a0, b0), P(0, b1), k); else o.quad(P(a1, b0), P(a0, b0), P(a0, b1), P(a1, b1), k); } } }
}
struct Light { V3 p; float r, g, b, reach; };
static void bake(MeshBuilder &m, const std::vector<Light> &L, V3 amb, float ao) {   // paint each corner with the light it gets. Flat faces keep the low-poly look; big ones were cut small beforehand
    for (size_t i = 0; i + 2 < m.v.size(); i += 3) { Vtx *v = &m.v[i]; V3 a = {v[0].x, v[0].y, v[0].z}, b = {v[1].x, v[1].y, v[1].z}, c = {v[2].x, v[2].y, v[2].z}, n = norm(cross(b - a, c - a));
        for (int k = 0; k < 3; k++) { V3 p = {v[k].x, v[k].y, v[k].z}; float R = amb.x * (0.8f + 0.2f * n.y), G = amb.y * (0.8f + 0.2f * n.y), B = amb.z * (0.82f + 0.18f * n.y);
            for (auto &l : L) { V3 d = l.p - p; float q = sqrtf(dot(d, d)) + 1e-3f, w = std::max(0.f, dot(n, d) / q) * 0.85f + 0.15f, f = 1 / (1 + (q / l.reach) * (q / l.reach) * 2.2f); w *= f; R += l.r * w; G += l.g * w; B += l.b * w; }
            float o = ao > 0 ? 1 - ao * expf(-std::max(0.f, p.y) * 5.f) * (n.y > 0.5f ? 0.f : 1.f) : 1; v[k].r = (uint8_t)clampf(v[k].r * R * o, 0, 255); v[k].g = (uint8_t)clampf(v[k].g * G * o, 0, 255); v[k].b = (uint8_t)clampf(v[k].b * B * o, 0, 255); } }
}
void Built::make(Kit &k) { for (int i = 0; i < NMT; i++) { m[i].free(); m[i].upload(k.m[i]); } for (auto &v : k.ink.v) { v.r = 20; v.g = 14; v.b = 20; } ink.free(); ink.upload(k.ink); }
void Built::free() { for (auto &q : m) q.free(); ink.free(); }
void Built::draw() const {
    load(); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glEnable(GL_TEXTURE_2D);
    for (int i = 0; i < NMT; i++) if (m[i].n) { glBindTexture(GL_TEXTURE_2D, T[i]); m[i].draw(); }
    glDisable(GL_TEXTURE_2D); if (ink.n) { glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); ink.draw(); glCullFace(GL_BACK); glDisable(GL_CULL_FACE); }
}
void ortho() { glDisable(GL_TEXTURE_2D); glDisable(GL_CULL_FACE); glDisable(GL_BLEND); glDepthMask(GL_TRUE); }

// ---------------------------------------------------------------- shells
static void slab(Kit &k, int mt, V3 o, V3 u, V3 v, int nu, int nv, RGB c, float s) {   // a big flat surface cut into pieces, so light can pool on it. Faces cross(u, v)
    float lu = sqrtf(dot(u, u)), lv = sqrtf(dot(v, v)); for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { V3 a = o + u * ((float)i / nu) + v * ((float)j / nv), b = o + u * ((i + 1.f) / nu) + v * ((float)j / nv), d = o + u * ((i + 1.f) / nu) + v * ((j + 1.f) / nv), e = o + u * ((float)i / nu) + v * ((j + 1.f) / nv);
        k.m[mt].quad(a, b, d, e, c, 255, i * lu / nu * s, -(j + 1) * lv / nv * s, (i + 1) * lu / nu * s, -j * lv / nv * s); }
}
static void poster(Kit &k, int i, V3 o, V3 u, V3 v) { float x = (i & 1) * 0.5f, y = (i >> 1) * 0.5f; V3 n = norm(cross(u, v)) * 0.012f; k.m[MT_POSTER].quad(o + n, o + u + n, o + u + v + n, o + v + n, rgb(255, 255, 255), 255, x + 0.002f, y + 0.002f, x + 0.498f, y + 0.498f); V3 a = norm(u) * 0.02f, b = norm(v) * 0.02f, h = n * 0.5f; k.m[MT_PLAIN].quad(o - a - b + h, o + u + a - b + h, o + u + v + a + b + h, o + v - a + b + h, rgb(20, 14, 20)); }
static void shell(Kit &k, float X, float Z0, float Z1, float H, int floorM, RGB fc, int backM, RGB bc, int sideM, RGB sc) {
    slab(k, floorM, {-X, 0, Z1}, {2 * X, 0, 0}, {0, 0, Z0 - Z1}, 22, 14, fc, 0.36f); slab(k, backM, {-X, 0, Z0}, {2 * X, 0, 0}, {0, H, 0}, 22, 8, bc, 0.42f);
    slab(k, sideM, {-X, 0, Z1}, {0, 0, Z0 - Z1}, {0, H, 0}, 14, 8, sc, 0.42f); slab(k, sideM, {X, 0, Z0}, {0, 0, Z1 - Z0}, {0, H, 0}, 14, 8, sc, 0.42f); RGB in = rgb(20, 14, 20);
    k.box(MT_PLAIN, -X - 0.25f, H, Z0 - 0.25f, X + 0.25f, H + 0.08f, Z0, in, 0); k.box(MT_PLAIN, -X - 0.25f, H, Z0, -X, H + 0.08f, Z1, in, 0); k.box(MT_PLAIN, X, H, Z0, X + 0.25f, H + 0.08f, Z1, in, 0);
    k.box(MT_PLAIN, -X, 0, Z0, X, 0.02f, Z0 + 0.02f, in, 0); k.box(MT_PLAIN, -X, 0, Z0, -X + 0.02f, 0.02f, Z1, in, 0); k.box(MT_PLAIN, X - 0.02f, 0, Z0, X, 0.02f, Z1, in, 0); k.box(MT_PLAIN, -X, 0, Z0, -X + 0.025f, H, Z0 + 0.025f, in, 0); k.box(MT_PLAIN, X - 0.025f, 0, Z0, X, H, Z0 + 0.025f, in, 0);
}
static void shadowPuddle(MeshBuilder &m, float x, float z, float rx, float rz, uint8_t a) { for (int i = 0; i < 14; i++) { float p = i * 2 * PI / 14, q = (i + 1) * 2 * PI / 14; size_t s = m.v.size(); m.tri({x, 0.012f, z}, {x + cosf(q) * rx, 0.012f, z + sinf(q) * rz}, {x + cosf(p) * rx, 0.012f, z + sinf(p) * rz}, rgb(12, 8, 12), a); m.v[s + 1].a = m.v[s + 2].a = 0; } }
static Built B[NSET]; static Mesh shadowM[NSET]; static bool made[NSET];
static void table(Kit &k, float x0, float z0, float x1, float z1, float h, RGB c, int mt = MT_WOOD) { k.box(mt, x0, h - 0.07f, z0, x1, h, z1, c); for (int i = 0; i < 4; i++) { float x = i & 1 ? x1 - 0.12f : x0 + 0.04f, z = i & 2 ? z1 - 0.12f : z0 + 0.04f; k.box(mt, x, 0, z, x + 0.08f, h - 0.07f, z + 0.08f, shade(c, 0.8f)); } k.box(mt, x0 + 0.08f, 0.24f, z0 + 0.06f, x1 - 0.08f, 0.28f, z1 - 0.06f, shade(c, 0.75f)); }
static void bucket(Kit &k, float x, float y, float z, float r, float h, RGB c) { k.cyl(MT_PLAIN, {x, y, z}, r * 0.8f, r, h, 12, c); k.cyl(MT_PLAIN, {x, y + h - 0.045f, z}, r * 1.1f, r * 1.1f, 0.05f, 12, shade(c, 1.15f)); k.cyl(MT_CONC, {x, y + h - 0.01f, z}, r * 0.9f, r * 0.9f, 0.022f, 12, rgb(74, 52, 38), 0); }
static void lampHood(Kit &k, float x, float y, float z, float l, RGB bulb) { k.beam(MT_METAL, {x - l * 0.4f, y + 0.18f, z}, {x - l * 0.4f, 3.2f, z}, 0.02f, rgb(60, 56, 54), 0.004f); k.beam(MT_METAL, {x + l * 0.4f, y + 0.18f, z}, {x + l * 0.4f, 3.2f, z}, 0.02f, rgb(60, 56, 54), 0.004f); k.box(MT_METAL, x - l / 2, y + 0.08f, z - 0.2f, x + l / 2, y + 0.18f, z + 0.2f, rgb(178, 176, 166)); k.box(MT_METAL, x - l / 2 - 0.05f, y, z - 0.29f, x + l / 2 + 0.05f, y + 0.08f, z + 0.29f, rgb(196, 192, 180)); (void)bulb; }
static void wire(Kit &k, std::vector<V3> p, float w = 0.028f) { for (size_t i = 0; i + 1 < p.size(); i++) k.beam(MT_PLAIN, p[i], p[i + 1], w, rgb(26, 22, 26), 0); }

static void buildGrow() {
    Kit k; MeshBuilder sh; shell(k, 4.6f, -3.0f, 3.2f, 3.1f, MT_CONC, rgb(168, 156, 140), MT_PLASTER, rgb(186, 176, 152), MT_BRICK, rgb(158, 92, 70));
    // the window, boarded up, daylight leaking round the edges
    k.box(MT_WOOD, -4.52f, 1.15f, -1.9f, -4.46f, 2.45f, -0.5f, rgb(92, 74, 60)); for (int i = 0; i < 4; i++) k.box(MT_WOOD, -4.5f, 1.2f + i * 0.33f, -2.0f - (i & 1) * 0.08f, -4.4f, 1.44f + i * 0.33f, -0.4f + (i & 1) * 0.06f, rgb(176 - i * 8, 134 - i * 7, 92));
    // back row: a long bench of plants, a second shelf under it with jars and sacks
    table(k, -4.1f, -2.75f, 0.9f, -1.95f, 0.78f, rgb(176, 132, 86)); for (int i = 0; i < 5; i++) { float x = -3.65f + i * 1.02f; bucket(k, x, 0.78f, -2.35f, 0.22f, 0.3f, i % 2 ? rgb(52, 50, 52) : rgb(186, 96, 62)); }
    for (int i = 0; i < 9; i++) { float x = -3.8f + i * 0.34f; if (i == 5) continue; k.cyl(MT_PLAIN, {x, 0.28f, -2.2f}, 0.085f, 0.085f, 0.2f, 8, rgb(150, 176, 132)); k.cyl(MT_METAL, {x, 0.48f, -2.2f}, 0.09f, 0.09f, 0.04f, 8, rgb(196, 176, 110)); }
    // shelves on the right of the back wall
    for (int i = 0; i < 3; i++) { k.box(MT_WOOD, 1.5f, 0.9f + i * 0.62f, -2.98f, 4.3f, 0.96f + i * 0.62f, -2.55f, rgb(150, 112, 74)); for (float x : {1.7f, 4.0f}) k.box(MT_METAL, x, 0.72f + i * 0.62f, -2.98f, x + 0.04f, 0.9f + i * 0.62f, -2.65f, rgb(90, 86, 84)); }
    { static const RGB PC[] = {rgb(196, 70, 44), rgb(74, 112, 120), rgb(222, 178, 74), rgb(110, 128, 78), rgb(212, 200, 176)}; for (int r = 0; r < 3; r++) for (int i = 0; i < 6; i++) { uint32_t h = (r * 7 + i * 13) * 2654435761u >> 20; float x = 1.72f + i * 0.42f, y = 0.96f + r * 0.62f; if (h % 5 == 0) continue; RGB c = PC[h % 5]; if (h & 8) k.cyl(MT_PLAIN, {x, y, -2.76f}, 0.1f, 0.1f, 0.16f + (h & 3) * 0.05f, 9, c); else k.box(MT_CLOTH, x - 0.12f, y, -2.9f, x + 0.12f, y + 0.18f + (h & 3) * 0.05f, -2.64f, c); } }
    // front table: scissors, scales, a radio, trimmings
    table(k, -1.5f, 0.35f, 1.5f, 1.25f, 0.86f, rgb(196, 150, 100)); k.box(MT_PLAIN, 0.75f, 0.86f, 0.55f, 1.25f, 0.92f, 0.95f, rgb(72, 70, 74)); k.box(MT_METAL, 0.8f, 0.92f, 0.6f, 1.2f, 0.945f, 0.9f, rgb(206, 204, 196)); k.box(MT_PLAIN, 0.86f, 0.862f, 0.95f, 1.1f, 0.91f, 0.965f, rgb(140, 220, 120), 0);
    k.box(MT_PLAIN, -1.32f, 0.86f, 0.5f, -0.82f, 1.16f, 0.72f, rgb(194, 68, 40)); k.cyl(MT_PLAIN, {-1.18f, 0.93f, 0.721f}, 0.001f, 0.001f, 0.001f, 3, rgb(0, 0, 0), 0); k.box(MT_PLAIN, -1.27f, 0.92f, 0.72f, -1.09f, 1.1f, 0.735f, rgb(40, 34, 36)); k.box(MT_PLAIN, -1.05f, 0.92f, 0.72f, -0.87f, 1.1f, 0.735f, rgb(40, 34, 36)); k.beam(MT_METAL, {-0.86f, 1.16f, 0.6f}, {-0.62f, 1.62f, 0.5f}, 0.012f, rgb(190, 188, 180), 0.004f);
    for (int i = 0; i < 26; i++) { float x = -0.6f + (i * 37 % 100) / 90.f, z = 0.5f + (i * 61 % 100) / 160.f; k.m[MT_PLAIN].tri({x, 0.868f, z}, {x + 0.07f, 0.868f, z + 0.02f}, {x + 0.02f, 0.868f, z - 0.05f}, i & 1 ? rgb(104, 136, 62) : rgb(72, 100, 48)); }
    bucket(k, 0.35f, 0.86f, 0.6f, 0.2f, 0.12f, rgb(212, 204, 184));
    // floor: sacks of soil, a drum, crates, the can, the hose, a gnome who has seen everything
    for (int i = 0; i < 5; i++) { float x = 2.6f + (i % 3) * 0.72f - (i / 3) * -0.34f, y = i < 3 ? 0 : 0.24f; k.box(MT_CLOTH, x - 0.34f, y, -2.35f, x + 0.34f, y + 0.24f, -1.75f, i & 1 ? rgb(206, 190, 152) : rgb(186, 170, 134)); k.box(MT_PLAIN, x - 0.2f, y + 0.07f, -1.748f, x + 0.2f, y + 0.18f, -1.74f, rgb(92, 128, 70), 0); }
    k.cyl(MT_PLAIN, {3.85f, 0, 0.1f}, 0.36f, 0.36f, 0.98f, 14, rgb(52, 98, 126)); for (float y : {0.3f, 0.64f}) k.cyl(MT_PLAIN, {3.85f, y, 0.1f}, 0.385f, 0.385f, 0.05f, 14, rgb(44, 84, 108), 0.01f); shadowPuddle(sh, 3.85f, 0.1f, 0.6f, 0.6f, 170);
    k.box(MT_WOOD, -4.3f, 0, 0.3f, -3.5f, 0.6f, 1.1f, rgb(190, 142, 90)); k.box(MT_WOOD, -4.22f, 0.6f, 0.42f, -3.62f, 1.05f, 1.0f, rgb(172, 126, 82)); poster(k, 0, {-3.496f, 0.08f, 0.92f}, {0, 0, -0.44f}, {0, 0.44f, 0});
    k.cyl(MT_PLAIN, {2.35f, 0, 1.75f}, 0.2f, 0.18f, 0.32f, 12, rgb(196, 72, 44)); k.beam(MT_PLAIN, {2.5f, 0.14f, 1.75f}, {2.86f, 0.36f, 1.75f}, 0.05f, rgb(196, 72, 44)); k.beam(MT_PLAIN, {2.18f, 0.3f, 1.75f}, {2.35f, 0.52f, 1.75f}, 0.03f, rgb(170, 60, 38)); k.beam(MT_PLAIN, {2.35f, 0.52f, 1.75f}, {2.52f, 0.3f, 1.75f}, 0.03f, rgb(170, 60, 38));
    { std::vector<V3> h; for (int i = 0; i <= 30; i++) { float a = i * 0.62f, r = 0.36f - i * 0.002f; h.push_back({3.1f + cosf(a) * r, 0.03f + i * 0.003f, 1.2f + sinf(a) * r * 0.85f}); } h.push_back({3.7f, 0.04f, 0.8f}); h.push_back({3.85f, 0.3f, 0.45f}); for (size_t i = 0; i + 1 < h.size(); i++) k.beam(MT_PLAIN, h[i], h[i + 1], 0.045f, rgb(92, 132, 72), 0.008f); }
    { float x = -2.55f, z = 1.75f; k.cyl(MT_PLAIN, {x, 0, z}, 0.15f, 0.11f, 0.26f, 10, rgb(66, 100, 130)); k.ball({x, 0.33f, z}, 0.1f, 1, rgb(232, 184, 150), 0.015f); k.cyl(MT_PLAIN, {x, 0.38f, z}, 0.115f, 0.004f, 0.26f, 10, rgb(204, 62, 38)); k.ball({x, 0.27f, z + 0.07f}, 0.075f, 1.25f, rgb(238, 232, 220), 0.012f); shadowPuddle(sh, x, z, 0.28f, 0.24f, 150); }
    // the ceiling: silver duct, fan box, lamps on chains, cables, branches drying on a line
    k.cyl(MT_PLAIN, {0, 0, 0}, 0.001f, 0.001f, 0.001f, 3, rgb(0, 0, 0), 0); for (int i = 0; i < 17; i++) { float x = -4.5f + i * 0.33f; k.beam(MT_PLAIN, {x, 2.86f, -2.62f}, {x + 0.33f, 2.86f, -2.62f}, i & 1 ? 0.34f : 0.3f, i & 1 ? rgb(172, 172, 168) : rgb(142, 142, 142), 0.012f); } k.box(MT_METAL, 1.1f, 2.6f, -2.9f, 1.75f, 3.1f, -2.3f, rgb(170, 164, 150));
    for (float x : {-3.0f, -0.6f}) lampHood(k, x, 2.12f, -2.3f, 1.5f, rgb(255, 230, 160)); lampHood(k, 0.0f, 2.35f, 0.75f, 1.7f, rgb(255, 230, 160)); wire(k, {{-3.0f, 2.3f, -2.3f}, {-1.8f, 2.62f, -2.4f}, {-0.6f, 2.3f, -2.3f}, {0.9f, 2.75f, -2.5f}, {1.4f, 2.6f, -2.5f}}); wire(k, {{1.45f, 2.6f, -2.9f}, {1.45f, 0.3f, -2.96f}, {1.6f, 0.03f, -2.5f}, {0.9f, 0.03f, -0.4f}, {0.2f, 0.03f, 0.9f}});
    k.beam(MT_PLAIN, {2.0f, 2.62f, -1.5f}, {4.55f, 2.7f, -1.5f}, 0.018f, rgb(196, 180, 140), 0.004f); for (int i = 0; i < 7; i++) { float x = 2.2f + i * 0.34f; k.beam(MT_PLAIN, {x, 2.64f, -1.5f}, {x, 2.44f, -1.5f}, 0.016f, rgb(110, 100, 60), 0.003f); for (int j = 0; j < 3; j++) k.ball({x, 2.38f - j * 0.12f, -1.5f}, 0.085f - j * 0.014f, 1.2f, j & 1 ? rgb(118, 124, 62) : rgb(134, 138, 72), 0.013f, 7); }
    poster(k, 3, {-3.0f + 3.2f, 1.45f, -2.996f}, {0.62f, 0, 0}, {0, 0.78f, 0}); poster(k, 0, {4.596f, 1.3f, 1.4f}, {0, 0, 0.9f}, {0, 0.95f, 0});
    shadowPuddle(sh, -1.6f, -2.3f, 2.9f, 0.8f, 150); shadowPuddle(sh, 0, 0.8f, 1.9f, 0.75f, 150); shadowPuddle(sh, 3.3f, -2, 1.3f, 0.6f, 160); shadowPuddle(sh, -3.9f, 0.7f, 0.7f, 0.65f, 160); shadowPuddle(sh, 2.45f, 1.75f, 0.4f, 0.28f, 140);
    std::vector<Light> L = {{{-3.0f, 2.02f, -2.2f}, 1.25f, 0.96f, 0.52f, 1.5f}, {{-0.6f, 2.02f, -2.2f}, 1.25f, 0.96f, 0.52f, 1.5f}, {{0, 2.2f, 0.8f}, 1.15f, 0.92f, 0.56f, 1.7f}, {{-4.2f, 1.9f, -1.2f}, 0.3f, 0.36f, 0.4f, 1.4f}};
    for (int i = 0; i < NMT; i++) bake(k.m[i], L, {0.46f, 0.42f, 0.40f}, 0.28f); B[GROW].make(k); shadowM[GROW].upload(sh);
}
static void hazardBarrel(Kit &k, MeshBuilder &sh, float x, float z, RGB c) { k.cyl(MT_PLAIN, {x, 0, z}, 0.3f, 0.3f, 0.86f, 14, c); for (float y : {0.27f, 0.56f}) k.cyl(MT_PLAIN, {x, y, z}, 0.322f, 0.322f, 0.045f, 14, shade(c, 0.86f), 0.008f); k.cyl(MT_PLAIN, {x, 0.86f, z}, 0.26f, 0.26f, 0.012f, 14, shade(c, 0.72f), 0); shadowPuddle(sh, x, z, 0.52f, 0.46f, 170); }
static void buildLab() {
    Kit k; MeshBuilder sh; shell(k, 4.6f, -3.0f, 3.2f, 3.1f, MT_CONC, rgb(150, 152, 144), MT_TILE, rgb(186, 198, 180), MT_TILE, rgb(166, 180, 164));
    // the big vessel in the middle of the back wall: steel, riveted, a round window, pipes off both sides
    k.cyl(MT_METAL, {-1.2f, 0.3f, -2.2f}, 0.72f, 0.72f, 1.55f, 18, rgb(186, 184, 172)); k.cyl(MT_METAL, {-1.2f, 1.85f, -2.2f}, 0.72f, 0.3f, 0.34f, 18, rgb(176, 174, 164)); k.cyl(MT_METAL, {-1.2f, 2.19f, -2.2f}, 0.14f, 0.14f, 0.95f, 10, rgb(150, 146, 138)); for (float y : {0.42f, 1.02f, 1.7f}) k.cyl(MT_METAL, {-1.2f, y, -2.2f}, 0.75f, 0.75f, 0.06f, 18, rgb(140, 136, 128), 0.01f);
    for (int i = 0; i < 3; i++) { float a = 0.6f + i * 2.1f; k.box(MT_METAL, -1.2f + cosf(a) * 0.55f - 0.05f, 0, -2.2f + sinf(a) * 0.55f - 0.05f, -1.2f + cosf(a) * 0.55f + 0.05f, 0.34f, -2.2f + sinf(a) * 0.55f + 0.05f, rgb(110, 106, 102)); }
    k.beam(MT_METAL, {-0.5f, 1.4f, -2.35f}, {1.1f, 1.4f, -2.35f}, 0.12f, rgb(168, 118, 74)); k.beam(MT_METAL, {1.1f, 1.4f, -2.35f}, {1.1f, 2.7f, -2.35f}, 0.12f, rgb(168, 118, 74)); k.beam(MT_METAL, {1.1f, 2.7f, -2.35f}, {4.5f, 2.7f, -2.35f}, 0.12f, rgb(168, 118, 74)); k.beam(MT_METAL, {-1.9f, 0.7f, -2.3f}, {-3.4f, 0.7f, -2.3f}, 0.12f, rgb(150, 146, 138)); k.beam(MT_METAL, {-3.4f, 0.7f, -2.3f}, {-3.4f, 3.0f, -2.3f}, 0.12f, rgb(150, 146, 138));
    for (float x : {-0.1f, 0.6f}) { k.cyl(MT_PLAIN, {x, 1.44f, -2.35f}, 0.02f, 0.02f, 0.14f, 6, rgb(90, 86, 84), 0.008f); k.cyl(MT_PLAIN, {x, 1.56f, -2.35f}, 0.12f, 0.12f, 0.03f, 10, rgb(198, 60, 40), 0.012f); }
    k.cyl(MT_PLAIN, {-1.9f, 0, -2.3f}, 0.001f, 0.001f, 0.001f, 3, rgb(0, 0, 0), 0);
    // steel bench with glassware (liquids are drawn live)
    table(k, 1.4f, -2.7f, 4.3f, -1.9f, 0.88f, rgb(170, 172, 168), MT_METAL); for (int i = 0; i < 3; i++) { float x = 1.85f + i * 0.85f; k.box(MT_PLAIN, x - 0.2f, 0.88f, -2.5f, x + 0.2f, 0.98f, -2.1f, rgb(58, 56, 60)); k.box(MT_PLAIN, x - 0.12f, 0.9f, -2.1f, x - 0.04f, 0.95f, -2.09f, rgb(255, 120, 50), 0); }
    k.box(MT_CLOTH, 3.95f, 0.88f, -2.6f, 4.2f, 1.2f, -2.3f, rgb(214, 206, 186)); k.box(MT_WOOD, 1.7f, 0.28f, -2.55f, 2.4f, 0.6f, -2.05f, rgb(160, 120, 78)); k.box(MT_PLAIN, 2.7f, 0.28f, -2.5f, 3.2f, 0.62f, -2.05f, rgb(70, 116, 134));
    // front table: trays
    table(k, -1.6f, 0.35f, 1.6f, 1.3f, 0.86f, rgb(176, 178, 172), MT_METAL); for (int i = 0; i < 2; i++) { float x = -0.85f + i * 1.15f; k.box(MT_METAL, x - 0.46f, 0.86f, 0.5f, x + 0.46f, 0.93f, 1.14f, rgb(150, 150, 146)); k.box(MT_PLAIN, x - 0.41f, 0.9f, 0.55f, x + 0.41f, 0.945f, 1.09f, rgb(112, 178, 190), 0); for (int j = 0; j < 22; j++) { float a = x - 0.38f + (j * 37 % 100) / 100.f * 0.76f, b = 0.58f + (j * 61 % 100) / 100.f * 0.48f, s = 0.03f + (j % 4) * 0.012f; k.m[MT_PLAIN].tri({a - s, 0.947f, b}, {a + s, 0.95f, b + s}, {a + s * 0.4f, 0.948f, b - s}, j % 3 ? rgb(164, 220, 226) : rgb(226, 246, 244)); } }
    k.box(MT_WOOD, 1.2f, 0.86f, 0.6f, 1.26f, 0.9f, 1.05f, rgb(190, 136, 84)); k.box(MT_PLAIN, 1.12f, 0.86f, 0.52f, 1.34f, 0.96f, 0.62f, rgb(84, 84, 92));
    // barrels, tubs, the flamingo from the shop out front
    hazardBarrel(k, sh, -4.0f, -0.6f, rgb(222, 172, 50)); hazardBarrel(k, sh, -3.35f, -0.95f, rgb(222, 172, 50)); hazardBarrel(k, sh, -4.05f, 0.25f, rgb(70, 118, 132)); poster(k, 2, {-4.02f + 0.02f - 0.15f, 0.32f, -0.29f}, {0.3f, 0, 0}, {0, 0.26f, 0});
    for (int i = 0; i < 5; i++) { float x = 3.3f + (i % 3) * 0.42f + (i / 3) * 0.2f, y = (i / 3) * 0.36f; k.cyl(MT_PLAIN, {x, y, 1.0f}, 0.18f, 0.19f, 0.3f, 12, rgb(226, 222, 206)); k.cyl(MT_PLAIN, {x, y + 0.3f, 1.0f}, 0.2f, 0.2f, 0.05f, 12, rgb(58, 112, 150)); k.box(MT_PLAIN, x - 0.1f, y + 0.08f, 1.185f, x + 0.1f, y + 0.22f, 1.195f, rgb(58, 112, 150), 0); } shadowPuddle(sh, 3.75f, 1.0f, 0.9f, 0.4f, 160);
    { float x = 3.6f, z = 1.9f; for (int i = 0; i < 12; i++) { float a = i * PI / 6, b = (i + 1) * PI / 6; k.beam(MT_PLAIN, {x + cosf(a) * 0.42f, 0.13f, z + sinf(a) * 0.36f}, {x + cosf(b) * 0.42f, 0.13f, z + sinf(b) * 0.36f}, 0.22f, i & 1 ? rgb(232, 128, 118) : rgb(238, 146, 134), 0.012f); } k.beam(MT_PLAIN, {x - 0.42f, 0.2f, z}, {x - 0.56f, 0.6f, z}, 0.13f, rgb(238, 146, 134), 0.014f); k.beam(MT_PLAIN, {x - 0.56f, 0.6f, z}, {x - 0.44f, 0.84f, z}, 0.12f, rgb(238, 146, 134), 0.014f); k.ball({x - 0.46f, 0.9f, z}, 0.1f, 1, rgb(238, 146, 134), 0.014f); k.cyl(MT_PLAIN, {x - 0.62f, 0.84f, z}, 0.04f, 0.05f, 0.05f, 6, rgb(40, 34, 36)); shadowPuddle(sh, x, z, 0.75f, 0.6f, 150); }
    // plastic sheeting, tube lights, vent, posters, floor drain
    for (int i = 0; i < 3; i++) { float z = -2.2f + i * 1.5f; k.box(MT_PLAIN, -1.0f + i * 1.2f - 0.75f, 2.92f, z - 0.09f, -1.0f + i * 1.2f + 0.75f, 2.99f, z + 0.09f, rgb(206, 204, 192)); k.box(MT_PLAIN, -1.0f + i * 1.2f - 0.7f, 2.88f, z - 0.03f, -1.0f + i * 1.2f + 0.7f, 2.92f, z + 0.03f, rgb(255, 255, 255), 0); }
    k.box(MT_METAL, 2.0f, 2.05f, -2.98f, 3.7f, 2.55f, -2.2f, rgb(172, 170, 160)); k.box(MT_METAL, 2.6f, 2.55f, -2.9f, 3.1f, 3.1f, -2.4f, rgb(158, 154, 146)); poster(k, 1, {-3.1f, 1.35f, -2.996f}, {0.72f, 0, 0}, {0, 0.72f, 0}); poster(k, 2, {4.596f, 1.4f, -1.2f}, {0, 0, 0.8f}, {0, 0.8f, 0}); poster(k, 1, {-4.596f, 1.4f, 2.2f}, {0, 0, -0.8f}, {0, 0.8f, 0});
    k.box(MT_METAL, -0.35f, 0.002f, 2.0f, 0.35f, 0.012f, 2.5f, rgb(60, 60, 62)); for (int i = 0; i < 5; i++) k.box(MT_PLAIN, -0.28f + i * 0.13f, 0.012f, 2.05f, -0.22f + i * 0.13f, 0.016f, 2.45f, rgb(16, 14, 18), 0);
    wire(k, {{2.0f, 0.9f, -2.7f}, {1.35f, 0.6f, -2.9f}, {1.25f, 0.03f, -2.6f}, {0.2f, 0.03f, -1.4f}, {-0.6f, 0.03f, -1.6f}, {-0.8f, 0.4f, -1.6f}});
    shadowPuddle(sh, -1.2f, -2.1f, 1.2f, 0.95f, 175); shadowPuddle(sh, 2.85f, -2.3f, 1.8f, 0.65f, 150); shadowPuddle(sh, 0, 0.85f, 2.0f, 0.75f, 150);
    std::vector<Light> L = {{{-1.0f, 2.8f, -1.9f}, 0.62f, 0.72f, 0.66f, 2.2f}, {{0.2f, 2.8f, -0.7f}, 0.62f, 0.72f, 0.66f, 2.2f}, {{1.4f, 2.8f, 0.8f}, 0.62f, 0.72f, 0.66f, 2.2f}, {{2.7f, 1.2f, -2.0f}, 0.24f, 0.42f, 0.5f, 0.9f}, {{3.0f, 2.1f, 2.7f}, 0.75f, 0.70f, 0.62f, 1.3f}, {{-1.2f, 1.2f, -1.3f}, 0.14f, 0.4f, 0.5f, 0.9f}};
    for (int i = 0; i < NMT; i++) bake(k.m[i], L, {0.42f, 0.45f, 0.44f}, 0.26f); B[LAB].make(k); shadowM[LAB].upload(sh);
}
static void buildClub() {   // the Pink Pelican, twenty minutes before closing
    Kit k; MeshBuilder sh; shell(k, 4.6f, -3.0f, 3.2f, 3.1f, MT_WOOD, rgb(128, 84, 62), MT_BRICK, rgb(120, 66, 60), MT_PLASTER, rgb(118, 78, 84));
    k.box(MT_WOOD, -4.2f, 0, -1.9f, 0.6f, 1.0f, -1.3f, rgb(150, 92, 58)); k.box(MT_WOOD, -4.3f, 1.0f, -2.0f, 0.7f, 1.08f, -1.2f, rgb(92, 54, 40)); for (int i = 0; i < 6; i++) k.box(MT_WOOD, -4.0f + i * 0.78f, 0.12f, -1.3f, -3.4f + i * 0.78f, 0.88f, -1.28f, rgb(128, 76, 50)); k.beam(MT_PLAIN, {-4.2f, 0.18f, -1.12f}, {0.6f, 0.18f, -1.12f}, 0.05f, rgb(206, 160, 80), 0.01f);
    for (int r = 0; r < 3; r++) { k.box(MT_WOOD, -4.0f, 1.2f + r * 0.5f, -2.98f, 0.2f, 1.25f + r * 0.5f, -2.7f, rgb(110, 68, 48)); for (int i = 0; i < 15; i++) { uint32_t h = (r * 31 + i * 17) * 2654435761u >> 18; if (h % 7 == 0) continue; static const RGB BC[] = {rgb(74, 116, 70), rgb(176, 112, 48), rgb(200, 188, 160), rgb(150, 50, 40), rgb(60, 92, 124), rgb(214, 160, 64)}; float x = -3.85f + i * 0.28f, hh = 0.2f + (h & 3) * 0.035f; k.cyl(MT_PLAIN, {x, 1.25f + r * 0.5f, -2.84f}, 0.055f, 0.055f, hh, 8, BC[h % 6], 0.012f); k.cyl(MT_PLAIN, {x, 1.25f + r * 0.5f + hh, -2.84f}, 0.05f, 0.02f, 0.1f, 8, BC[h % 6], 0.01f); } }
    for (int i = 0; i < 4; i++) { float x = -3.5f + i * 1.15f; k.cyl(MT_PLAIN, {x, 0, -0.75f}, 0.17f, 0.17f, 0.03f, 12, rgb(90, 84, 84)); k.cyl(MT_PLAIN, {x, 0.03f, -0.75f}, 0.025f, 0.025f, 0.68f, 6, rgb(170, 164, 156)); k.cyl(MT_CLOTH, {x, 0.7f, -0.75f}, 0.2f, 0.21f, 0.1f, 12, rgb(186, 48, 42)); shadowPuddle(sh, x, -0.75f, 0.3f, 0.26f, 150); }
    // the stage: a drum riser, a pole, tired curtains; the DJ booth beside it
    k.cyl(MT_WOOD, {2.7f, 0, -1.3f}, 1.35f, 1.35f, 0.34f, 22, rgb(140, 88, 62)); k.cyl(MT_PLAIN, {2.7f, 0.34f, -1.3f}, 1.2f, 1.2f, 0.012f, 22, rgb(70, 40, 48), 0); k.cyl(MT_PLAIN, {2.7f, 0.34f, -1.3f}, 0.03f, 0.03f, 2.8f, 8, rgb(226, 214, 186)); for (int i = 0; i < 15; i++) { float x = 1.1f + i * 0.235f; k.cyl(MT_CLOTH, {x, 0, -2.8f}, 0.13f, 0.12f, 3.0f, 7, i & 1 ? rgb(150, 40, 48) : rgb(122, 30, 42), 0.008f); }
    for (int i = 0; i < 11; i++) { float a = 0.35f + i * 0.245f; k.ball({2.7f + cosf(a) * 1.36f, 0.2f, -1.3f + sinf(a) * 1.36f}, 0.045f, 1, rgb(255, 226, 150), 0.008f, 6); }
    k.box(MT_WOOD, 3.1f, 0, 0.7f, 4.5f, 1.05f, 1.35f, rgb(84, 56, 62)); k.box(MT_PLAIN, 3.2f, 1.05f, 0.75f, 4.4f, 1.13f, 1.25f, rgb(48, 44, 52)); for (float x : {3.5f, 4.1f}) { k.cyl(MT_PLAIN, {x, 1.13f, 1.0f}, 0.2f, 0.2f, 0.02f, 14, rgb(24, 20, 26)); k.cyl(MT_PLAIN, {x, 1.15f, 1.0f}, 0.06f, 0.06f, 0.012f, 10, rgb(232, 98, 40), 0); } k.box(MT_PLAIN, 4.1f, 0, -0.2f, 4.55f, 1.5f, 0.4f, rgb(44, 40, 46)); k.cyl(MT_PLAIN, {4.3f, 0.4f, 0.41f}, 0.001f, 0.001f, 0.001f, 3, rgb(0, 0, 0), 0);
    for (int i = 0; i < 2; i++) { float x = -2.6f + i * 2.5f, z = 1.3f; k.cyl(MT_PLAIN, {x, 0, z}, 0.24f, 0.22f, 0.04f, 12, rgb(70, 64, 66)); k.cyl(MT_PLAIN, {x, 0.04f, z}, 0.04f, 0.04f, 0.66f, 8, rgb(110, 104, 100)); k.cyl(MT_WOOD, {x, 0.7f, z}, 0.46f, 0.46f, 0.05f, 16, rgb(140, 84, 54)); k.cyl(MT_PLAIN, {x + 0.12f, 0.75f, z}, 0.05f, 0.06f, 0.15f, 8, rgb(230, 170, 70)); k.cyl(MT_PLAIN, {x - 0.14f, 0.75f, z + 0.1f}, 0.035f, 0.05f, 0.2f, 8, rgb(190, 214, 206)); shadowPuddle(sh, x, z, 0.62f, 0.5f, 150); for (int s = -1; s <= 1; s += 2) { k.box(MT_CLOTH, x + s * 0.78f - 0.2f, 0.4f, z - 0.2f, x + s * 0.78f + 0.2f, 0.48f, z + 0.2f, rgb(150, 46, 42)); for (int q = 0; q < 4; q++) k.box(MT_PLAIN, x + s * 0.78f + (q & 1 ? 0.15f : -0.18f), 0, z + (q & 2 ? 0.15f : -0.18f), x + s * 0.78f + (q & 1 ? 0.18f : -0.15f), 0.4f, z + (q & 2 ? 0.18f : -0.15f), rgb(50, 40, 40), 0.008f); } }
    poster(k, 3, {-4.596f, 1.5f, 1.9f}, {0, 0, -0.7f}, {0, 0.8f, 0});
    std::vector<Light> L = {{{-2.0f, 2.3f, -2.3f}, 0.95f, 0.42f, 0.34f, 1.6f}, {{-3.4f, 2.4f, -1.4f}, 0.7f, 0.46f, 0.26f, 1.5f}, {{0.2f, 2.4f, -1.4f}, 0.7f, 0.46f, 0.26f, 1.5f}, {{2.7f, 2.9f, -0.6f}, 1.0f, 0.5f, 0.38f, 1.9f}, {{3.8f, 1.8f, 1.6f}, 0.3f, 0.42f, 0.6f, 1.2f}, {{-0.6f, 2.8f, 2.4f}, 0.42f, 0.32f, 0.3f, 2.2f}};
    for (int i = 0; i < NMT; i++) bake(k.m[i], L, {0.28f, 0.22f, 0.27f}, 0.3f); B[CLUB].make(k); shadowM[CLUB].upload(sh);
}
static void buildStreet() {   // Pier Row, out the front: brick, a door with a light over it, the sign, bins, a wet kerb
    Kit k; MeshBuilder sh; const float X = 12, Z0 = -2.4f; slab(k, MT_CONC, {-X, 0.14f, 0.7f}, {2 * X, 0, 0}, {0, 0, Z0 - 0.7f}, 44, 7, rgb(150, 140, 128), 0.34f); slab(k, MT_CONC, {-X, 0, 5.2f}, {2 * X, 0, 0}, {0, 0, 0.75f - 5.2f}, 44, 9, rgb(84, 82, 84), 0.22f);
    slab(k, MT_BRICK, {-5.4f, 0.14f, Z0}, {10.8f, 0, 0}, {0, 5.4f, 0}, 30, 14, rgb(172, 88, 64), 0.42f); slab(k, MT_PLASTER, {-X, 0.14f, Z0 - 0.3f}, {X - 5.4f, 0, 0}, {0, 7.5f, 0}, 14, 14, rgb(150, 142, 120), 0.42f); slab(k, MT_CONC, {5.4f, 0.14f, Z0 - 0.3f}, {X - 5.4f, 0, 0}, {0, 7.5f, 0}, 14, 14, rgb(120, 134, 132), 0.42f); k.box(MT_CONC, -5.5f, 0.14f, Z0 - 0.3f, -5.2f, 5.7f, Z0 + 0.12f, rgb(170, 150, 122)); k.box(MT_CONC, 5.2f, 0.14f, Z0 - 0.3f, 5.5f, 5.7f, Z0 + 0.12f, rgb(170, 150, 122)); k.box(MT_CONC, -5.6f, 5.4f, Z0 - 0.3f, 5.6f, 5.75f, Z0 + 0.3f, rgb(186, 166, 134));
    for (int s = -1; s <= 1; s += 2) for (int r = 0; r < 2; r++) for (int i = 0; i < 2; i++) { float x = s * (7.3f + i * 2.4f), y = 1.2f + r * 2.7f; bool on = (r + i + (s > 0)) % 3 == 0; k.box(MT_WOOD, x - 0.6f, y, Z0 - 0.3f, x + 0.6f, y + 1.5f, Z0 - 0.2f, rgb(70, 60, 58)); k.box(MT_PLAIN, x - 0.5f, y + 0.1f, Z0 - 0.21f, x + 0.5f, y + 1.4f, Z0 - 0.185f, on ? rgb(255, 214, 120) : rgb(52, 60, 88), 0); k.box(MT_WOOD, x - 0.02f, y, Z0 - 0.2f, x + 0.02f, y + 1.5f, Z0 - 0.17f, rgb(70, 60, 58)); } k.box(MT_CONC, -X, 0, 0.7f, X, 0.142f, 0.86f, rgb(186, 176, 158), 0.02f); for (int i = 0; i < 9; i++) k.box(MT_PLAIN, -X + i * 1.6f, 0.141f, Z0, -X + i * 1.6f + 0.02f, 0.145f, 0.7f, rgb(60, 54, 52), 0);
    k.box(MT_CONC, -X, 0.14f, Z0, X, 0.42f, Z0 + 0.06f, rgb(120, 108, 98)); k.box(MT_CONC, -5.2f, 3.0f, Z0, 5.2f, 3.14f, Z0 + 0.14f, rgb(186, 166, 134)); k.box(MT_METAL, -1.35f, 3.3f, Z0, 1.35f, 5.3f, Z0 + 0.06f, rgb(48, 34, 40)); k.box(MT_METAL, -1.42f, 3.22f, Z0, 1.42f, 3.3f, Z0 + 0.1f, rgb(120, 96, 84));
    // the way in
    k.box(MT_WOOD, -0.72f, 0.14f, Z0, 0.72f, 2.5f, Z0 + 0.16f, rgb(70, 42, 36)); for (int s = 0; s < 2; s++) { float x = s ? 0.04f : -0.62f; k.box(MT_WOOD, x, 0.18f, Z0 + 0.13f, x + 0.58f, 2.36f, Z0 + 0.2f, rgb(168, 50, 36)); k.cyl(MT_PLAIN, {x + 0.29f, 1.68f, Z0 + 0.19f}, 0.001f, 0.001f, 0.001f, 3, rgb(0, 0, 0), 0); k.box(MT_PLAIN, x + 0.14f, 1.45f, Z0 + 0.19f, x + 0.44f, 1.92f, Z0 + 0.215f, rgb(255, 196, 96), 0.02f); k.box(MT_PLAIN, s ? x + 0.05f : x + 0.47f, 1.0f, Z0 + 0.2f, s ? x + 0.11f : x + 0.53f, 1.35f, Z0 + 0.25f, rgb(226, 184, 84), 0.012f); }
    k.box(MT_CLOTH, -1.15f, 2.62f, Z0, 1.15f, 2.72f, Z0 + 1.0f, rgb(206, 84, 34)); for (int i = 0; i < 8; i++) k.box(MT_CLOTH, -1.15f + i * 0.2875f, 2.44f, Z0 + 0.98f, -1.15f + (i + 1) * 0.2875f, 2.64f, Z0 + 1.01f, i & 1 ? rgb(238, 226, 200) : rgb(206, 84, 34), 0.012f);
    // windows, papered over
    for (int s = -1; s <= 1; s += 2) { float x = s * 3.3f; k.box(MT_WOOD, x - 1.25f, 0.9f, Z0, x + 1.25f, 2.5f, Z0 + 0.1f, rgb(60, 40, 38)); k.box(MT_PLAIN, x - 1.15f, 1.0f, Z0 + 0.09f, x + 1.15f, 2.4f, Z0 + 0.115f, s < 0 ? rgb(116, 58, 48) : rgb(150, 82, 50), 0); k.box(MT_WOOD, x - 0.03f, 1.0f, Z0 + 0.1f, x + 0.03f, 2.4f, Z0 + 0.14f, rgb(60, 40, 38)); k.box(MT_CONC, x - 1.35f, 0.78f, Z0, x + 1.35f, 0.9f, Z0 + 0.22f, rgb(170, 154, 130)); poster(k, s < 0 ? 3 : 1, {x + 0.16f, 1.15f, Z0 + 0.116f}, {0.75f, 0, 0}, {0, 0.95f, 0}); }
    // bins, bags, a hydrant, a pipe down the wall
    hazardBarrel(k, sh, -1.9f, -1.75f, rgb(92, 104, 98)); for (int i = 0; i < 4; i++) { V3 c = {-2.55f - (i % 2) * 0.42f, 0.36f + (i / 3) * 0.36f, -1.75f + (i & 1) * 0.2f}; k.ball(c, 0.28f, 0.85f, rgb(44, 42, 48), 0.02f, 9); } k.beam(MT_METAL, {1.65f, 0.14f, Z0 + 0.12f}, {1.65f, 5.4f, Z0 + 0.12f}, 0.12f, rgb(120, 78, 60)); for (float y : {1.1f, 2.9f}) k.box(MT_METAL, 1.55f, y, Z0, 1.75f, y + 0.07f, Z0 + 0.2f, rgb(90, 62, 50));
    k.cyl(MT_PLAIN, {2.6f, 0.14f, 0.2f}, 0.17f, 0.14f, 0.52f, 10, rgb(214, 62, 34)); k.ball({2.6f, 0.68f, 0.2f}, 0.15f, 0.9f, rgb(214, 62, 34), 0.02f, 10); for (int s = -1; s <= 1; s += 2) k.beam(MT_PLAIN, {2.6f + s * 0.1f, 0.46f, 0.2f}, {2.6f + s * 0.26f, 0.46f, 0.2f}, 0.13f, rgb(232, 190, 80)); shadowPuddle(sh, 2.6f, 0.2f, 0.4f, 0.4f, 0);
    k.box(MT_WOOD, -4.9f, 0.14f, -1.6f, -4.2f, 0.7f, -0.95f, rgb(170, 126, 82)); k.box(MT_WOOD, -4.8f, 0.7f, -1.5f, -4.3f, 1.1f, -1.0f, rgb(188, 142, 92));
    std::vector<Light> L = {{{0, 2.3f, -1.2f}, 1.25f, 0.86f, 0.44f, 1.3f}, {{0, 4.2f, -1.2f}, 1.35f, 0.50f, 0.42f, 1.9f}, {{-4.6f, 4.4f, 1.4f}, 1.15f, 0.88f, 0.52f, 2.6f}, {{5.6f, 4.4f, 1.8f}, 0.95f, 0.74f, 0.46f, 2.4f}, {{-3.3f, 1.7f, -2.0f}, 0.5f, 0.2f, 0.14f, 0.7f}, {{3.3f, 1.7f, -2.0f}, 0.62f, 0.32f, 0.14f, 0.7f}};
    for (int i = 0; i < NMT; i++) bake(k.m[i], L, {0.30f, 0.30f, 0.44f}, 0.2f); B[STREET].make(k); shadowM[STREET].upload(sh);
}
void draw(int s) {
    load(); if (!made[s]) { made[s] = true; if (s == GROW) buildGrow(); else if (s == LAB) buildLab(); else if (s == CLUB) buildClub(); else buildStreet(); }
    B[s].draw(); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); shadowM[s].draw(); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}

// ---------------------------------------------------------------- blended bits
static void beamOf(MeshBuilder &m, float x, float y, float z, float w, float d, float W, float D, float y1, RGB c, uint8_t a) {   // light falling out of a lamp
    V3 p[4] = {{x - w, y, z + d}, {x + w, y, z + d}, {x + w, y, z - d}, {x - w, y, z - d}}, q[4] = {{x - W, y1, z + D}, {x + W, y1, z + D}, {x + W, y1, z - D}, {x - W, y1, z - D}};
    for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; size_t s = m.v.size(); m.quad(q[i], q[j], p[j], p[i], c, a); m.v[s].a = m.v[s + 1].a = m.v[s + 3].a = 0; }
}
static void puff(MeshBuilder &m, V3 c, float r, RGB col, uint8_t a) { for (int i = 0; i < 10; i++) { float p = i * PI / 5, q = (i + 1) * PI / 5; size_t s = m.v.size(); m.tri(c, {c.x + cosf(p) * r, c.y + sinf(p) * r, c.z}, {c.x + cosf(q) * r, c.y + sinf(q) * r, c.z}, col, a); m.v[s + 1].a = m.v[s + 2].a = 0; } }
static void flask(MeshBuilder &m, float x, float y, float z, float r, RGB liq, float lv, float t) {
    int n = 14; auto ring = [&](float yy, float rr, int i) { float a = i * 2 * PI / n; return V3{x + cosf(a) * rr, yy, z + sinf(a) * rr}; };
    for (int j = 0; j < 6; j++) { float b0 = -PI / 2 + PI * j / 6, b1 = -PI / 2 + PI * (j + 1) / 6; if (sinf(b1) > lv * 2 - 1 + 0.2f) break; for (int i = 0; i < n; i++) m.quad(ring(y + r + sinf(b0) * r * 0.9f, cosf(b0) * r * 0.9f, i + 1), ring(y + r + sinf(b0) * r * 0.9f, cosf(b0) * r * 0.9f, i), ring(y + r + sinf(b1) * r * 0.9f, cosf(b1) * r * 0.9f, i), ring(y + r + sinf(b1) * r * 0.9f, cosf(b1) * r * 0.9f, i + 1), mix(liq, rgb(255, 255, 255), j * 0.07f), 215); }
    for (int j = 0; j < 6; j++) { float b0 = -PI / 2 + PI * j / 6, b1 = -PI / 2 + PI * (j + 1) / 6; for (int i = 0; i < n; i++) m.quad(ring(y + r + sinf(b0) * r, cosf(b0) * r, i + 1), ring(y + r + sinf(b0) * r, cosf(b0) * r, i), ring(y + r + sinf(b1) * r, cosf(b1) * r, i), ring(y + r + sinf(b1) * r, cosf(b1) * r, i + 1), rgb(206, 232, 228), 40); }
    for (int i = 0; i < n; i++) m.quad(ring(y + 1.9f * r, r * 0.3f, i + 1), ring(y + 1.9f * r, r * 0.3f, i), ring(y + 2.6f * r, r * 0.3f, i), ring(y + 2.6f * r, r * 0.3f, i + 1), rgb(206, 232, 228), 90);
    m.quad({x - r * 0.6f, y + r * 1.1f, z + r * 0.72f}, {x - r * 0.42f, y + r * 0.9f, z + r * 0.82f}, {x - r * 0.3f, y + r * 1.5f, z + r * 0.72f}, {x - r * 0.48f, y + r * 1.6f, z + r * 0.62f}, rgb(255, 255, 255), 190);
    for (int i = 0; i < 4; i++) { float q = fmodf(t * 0.7f + i * 0.27f, 1); puff(m, {x + sinf(i * 9.f + t) * r * 0.4f, y + r * (0.3f + q * 1.0f), z + r * 0.9f}, r * 0.09f, rgb(240, 255, 255), (uint8_t)(230 * (1 - q))); }
}
void glow(int s, float t, float k) {
    static MeshBuilder m; m.clear(); glEnable(GL_BLEND); glDepthMask(GL_FALSE); glDisable(GL_TEXTURE_2D);
    if (s == GROW) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE); float f = 1 + 0.03f * sinf(t * 23) + 0.02f * sinf(t * 61); RGB w = rgb(255, 196, 104);
        for (float x : {-3.0f, -0.6f}) { m.box(x - 0.7f, 2.09f, -2.38f, x + 0.7f, 2.125f, -2.22f, rgb(255, 236, 190)); beamOf(m, x, 2.1f, -2.3f, 0.78f, 0.26f, 1.35f, 0.75f, 0.8f, w, (uint8_t)(64 * f)); puff(m, {x, 2.1f, -2.0f}, 1.25f, w, 60); }
        m.box(-0.8f, 2.32f, 0.68f, 0.8f, 2.355f, 0.82f, rgb(255, 236, 190)); beamOf(m, 0, 2.33f, 0.75f, 0.88f, 0.26f, 1.5f, 0.8f, 0.88f, w, (uint8_t)(50 * f)); puff(m, {0, 2.3f, 1.05f}, 1.2f, w, 46);
        for (int i = 0; i < 5; i++) { size_t q = m.v.size(); float y = 1.44f + i * 0.31f; m.quad({-4.4f, y, -0.5f}, {-4.4f, y, -1.9f}, {-2.6f, y - 1.15f, -1.6f}, {-2.6f, y - 1.15f, -0.2f}, rgb(196, 220, 226), 26); m.v[q + 2].a = m.v[q + 4].a = m.v[q + 5].a = 0; }
        for (int i = 0; i < 26; i++) { float a = i * 2.4f, y = 0.9f + fmodf(i * 0.37f + t * 0.03f, 1.0f) * 1.2f; puff(m, {sinf(a + t * 0.11f) * 2.6f - 1, y, cosf(a * 1.7f) * 1.4f - 0.9f}, 0.014f, rgb(255, 230, 170), 200); }
    } else if (s == LAB) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); static const RGB LQ[] = {rgb(74, 186, 206), rgb(214, 150, 54), rgb(96, 170, 108)}; for (int i = 0; i < 3; i++) flask(m, 1.85f + i * 0.85f, 0.98f, -2.3f, i == 1 ? 0.19f : 0.23f, LQ[i], 0.55f + 0.1f * k, t + i);
        for (int i = 0; i < 16; i++) { float a = i * PI / 8, b = (i + 1) * PI / 8; V3 c = {-1.2f, 1.3f, -1.462f}; m.tri(c, {c.x + cosf(b) * 0.27f, c.y + sinf(b) * 0.27f, c.z}, {c.x + cosf(a) * 0.27f, c.y + sinf(a) * 0.27f, c.z}, rgb(20, 14, 20)); m.tri({c.x, c.y, c.z + 0.006f}, {c.x + cosf(b) * 0.23f, c.y + sinf(b) * 0.23f, c.z + 0.006f}, {c.x + cosf(a) * 0.23f, c.y + sinf(a) * 0.23f, c.z + 0.006f}, sinf(a) > 0.35f ? rgb(150, 214, 220) : rgb(64, 168, 192)); } for (int i = 0; i < 6; i++) { float q = fmodf(t * (0.35f + 0.3f * k) + i * 0.17f, 1); puff(m, {-1.2f + sinf(i * 7.f) * 0.15f, 1.12f + q * 0.26f, -1.45f}, 0.03f, rgb(240, 255, 255), 230); }
        drawArrays(m.v.data(), (int)m.v.size()); m.clear(); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        for (int i = 0; i < 3; i++) { float z = -2.2f + i * 1.5f, x = -1.0f + i * 1.2f, f = i == 1 && fmodf(t, 4.3f) < 0.35f && fmodf(t, 0.09f) < 0.045f ? 0.25f : 1; puff(m, {x, 2.86f, z + 0.1f}, 1.1f, rgb(206, 232, 214), (uint8_t)(60 * f)); beamOf(m, x, 2.88f, z, 0.7f, 0.06f, 1.5f, 0.8f, 1.0f, rgb(206, 232, 214), (uint8_t)(22 * f)); }
        for (int i = 0; i < 5; i++) { float q = fmodf(t * 0.16f + i * 0.2f, 1); puff(m, {-1.2f + sinf(t * 0.6f + i) * 0.12f, 2.2f + q * 0.9f, -2.1f}, 0.12f + q * 0.35f, rgb(170, 200, 196), (uint8_t)(70 * (1 - q) * k)); }
    } else if (s == STREET) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE); puff(m, {0, 2.35f, -1.6f}, 1.2f, rgb(255, 190, 90), 90); puff(m, {0, 4.3f, -2.1f}, 2.3f, rgb(255, 70, 80), 90); beamOf(m, -4.6f, 5.2f, 1.2f, 0.12f, 0.12f, 1.9f, 1.3f, 0.2f, rgb(255, 204, 120), 60);
        for (int i = 0; i < 2; i++) { float x = i ? 3.0f : -0.4f, z = 2.2f + i * 0.6f; for (int j = 0; j < 12; j++) { float a = j * PI / 6, b = (j + 1) * PI / 6; size_t q = m.v.size(); m.tri({x, 0.02f, z}, {x + cosf(b) * 1.5f, 0.02f, z + sinf(b) * 0.55f}, {x + cosf(a) * 1.5f, 0.02f, z + sinf(a) * 0.55f}, i ? rgb(255, 90, 80) : rgb(255, 180, 90), 90); m.v[q + 1].a = m.v[q + 2].a = 0; } }   // the sign, again, in the wet road
    } else {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE); puff(m, {-1.9f, 2.45f, -2.5f}, 1.7f, rgb(255, 96, 110), 80); beamOf(m, 2.7f, 3.05f, -1.0f, 0.12f, 0.12f, 1.2f, 1.1f, 0.35f, rgb(255, 170, 110), 74); beamOf(m, 1.2f, 3.05f, 1.0f, 0.1f, 0.1f, 0.9f, 0.7f, 0.1f, rgb(110, 170, 255), 26); for (float x : {-3.4f, 0.2f}) puff(m, {x, 2.3f, -1.3f}, 0.8f, rgb(255, 180, 90), 70);
        for (int i = 0; i < 6; i++) puff(m, {sinf(i * 3.1f + t * 0.07f) * 3.4f, 1.6f + sinf(i * 1.7f) * 0.7f, -0.6f + i * 0.3f}, 1.1f, rgb(200, 130, 140), 12);
    }
    drawArrays(m.v.data(), (int)m.v.size()); m.clear();
    if (s == STREET && neonTex) { m.quad({-1.05f, 3.28f, -2.3f}, {1.05f, 3.28f, -2.3f}, {1.05f, 5.3f, -2.3f}, {-1.05f, 5.3f, -2.3f}, rgb(255, 255, 255), 255, 0, 0, 1, 1); glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, neonTex); glBlendFunc(GL_ONE, GL_ONE); drawArrays(m.v.data(), (int)m.v.size()); drawArrays(m.v.data(), (int)m.v.size()); glDisable(GL_TEXTURE_2D); }
    if (s == CLUB && neonTex) { float f = fmodf(t, 5.f) < 0.5f && fmodf(t, 0.13f) < 0.05f ? 0.35f : 1; RGB c = shade(rgb(255, 255, 255), f); m.quad({-2.75f, 1.55f, -2.6f}, {-1.05f, 1.55f, -2.6f}, {-1.05f, 3.15f, -2.6f}, {-2.75f, 3.15f, -2.6f}, c, 255, 0, 0, 1, 1); glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, neonTex); glBlendFunc(GL_ONE, GL_ONE); drawArrays(m.v.data(), (int)m.v.size()); glDisable(GL_TEXTURE_2D); }
    glDepthMask(GL_TRUE); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_BLEND);
}

// ---------------------------------------------------------------- the plants: real leaves, folded down the middle, seven fingers to a hand
static const RGB LF[4] = {rgb(74, 104, 48), rgb(96, 130, 58), rgb(122, 154, 70), rgb(150, 176, 84)};
static void blade(MeshBuilder &m, MeshBuilder &ink, V3 o, V3 dir, V3 up, float L, float W, float droop, RGB c, float e) {
    V3 s = norm(cross(dir, up)); V3 mid = o + dir * (L * 0.5f) + up * (L * 0.08f), tip = o + dir * L - up * (L * droop); V3 a = mid + s * W + up * (W * 0.35f), b = mid - s * W + up * (W * 0.35f);
    auto T3 = [&](V3 p, V3 q, V3 r, RGB k) { m.tri(p, q, r, k); }; T3(o, mid, a, shade(c, 0.82f)); T3(mid, tip, a, shade(c, 0.9f)); T3(o, b, mid, c); T3(mid, b, tip, shade(c, 1.1f));
    if (e > 0) { V3 d = up * (-e * 0.55f); V3 O = o - dir * e + d, A = a + s * e * 1.5f + d, B2 = b - s * e * 1.5f + d, P = tip + dir * e * 2.2f + d; ink.tri(O, A, P, rgb(22, 24, 18)); ink.tri(O, P, B2, rgb(22, 24, 18)); }
}
static void hand(MeshBuilder &m, MeshBuilder &ink, V3 o, float yaw, float pitch, float L, uint32_t h, int fingers) {
    V3 f = {sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)}, s = {cosf(yaw), 0, -sinf(yaw)}, u = cross(f, s); if (u.y < 0) u = u * -1.f; static const float A[] = {0, 0.5f, -0.5f, 0.98f, -0.98f, 1.5f, -1.5f}, K[] = {1, 0.88f, 0.88f, 0.66f, 0.66f, 0.42f, 0.42f};
    for (int i = fingers - 1; i >= 0; i--) { float a = A[i]; V3 d = norm(f * cosf(a) + s * sinf(a)); blade(m, ink, o, d, u, L * K[i], L * 0.085f, 0.16f + 0.1f * ((h >> i) & 3) * 0.33f, LF[(h >> (i * 2)) & 3], L * 0.028f); }
}
static void flower(Kit &k, V3 c, float r, uint32_t h) {   // a fat, sticky-looking cone: stacked lumps, a few orange hairs
    static const RGB FL[] = {rgb(150, 162, 84), rgb(168, 180, 96), rgb(132, 148, 74)}; for (int j = 0; j < 4; j++) { float q = j / 3.f, rr = r * (1 - 0.6f * q * q) * (j ? 1 : 0.86f), a = j * 2.2f + (h & 7); k.ball({c.x + cosf(a) * r * 0.14f, c.y + r * (0.2f + j * 0.62f), c.z + sinf(a) * r * 0.14f}, rr * 0.86f, 0.86f, FL[(h + j) % 3], r * 0.1f, 7); }
    for (int j = 0; j < 7; j++) { float a = j * 1.9f + (h & 15), y = c.y + r * (0.3f + (j * 0.31f)); V3 p = {c.x + cosf(a) * r * 0.8f, y, c.z + sinf(a) * r * 0.8f}, q = {c.x + cosf(a + 0.25f) * r * 1.12f, y + r * 0.22f, c.z + sinf(a + 0.25f) * r * 1.12f}; V3 w = {0, r * 0.05f, 0}; k.m[MT_PLAIN].quad(p - w, q - w, q + w, p + w, rgb(206, 112, 48)); }
}
static Built PL[4], BUD; static bool plantsMade = false;
static void buildPlants() {
    plantsMade = true; std::vector<Light> L = {{{0, 3.0f, 0.5f}, 0.95f, 0.8f, 0.5f, 2.6f}, {{0.6f, 1.2f, 2.0f}, 0.4f, 0.36f, 0.3f, 2.6f}}; V3 amb = {0.52f, 0.52f, 0.5f};
    for (int s = 0; s < 4; s++) {   // seedling, young, bushy, in flower. Unit height 1
        Kit k; float g = (s + 1) / 4.f; int tiers = 2 + s * 2; float H = 0.24f + 0.76f * g; k.beam(MT_PLAIN, {0, 0, 0}, {0.02f, H * 0.92f, 0}, 0.022f + 0.016f * g, rgb(96, 110, 58), 0.008f);
        for (int t = 0; t < tiers; t++) { float q = (t + 0.6f) / tiers, y = H * (0.16f + 0.78f * q), R = (0.10f + 0.27f * g) * (1.08f - 0.72f * q); int n = t & 1 ? 4 : 5; for (int i = 0; i < n; i++) { uint32_t h = (t * 97 + i * 31 + s * 7 + 5) * 2654435761u >> 9; float a = i * 2 * PI / n + t * 0.9f + (h & 7) * 0.05f; V3 o = {cosf(a) * R * 0.35f, y + R * 0.12f, sinf(a) * R * 0.35f}; k.beam(MT_PLAIN, {0, y, 0}, o, 0.014f, rgb(110, 124, 62), 0); hand(k.m[MT_PLAIN], k.ink, o, atan2f(cosf(a), sinf(a)), 0.32f - 0.5f * (1 - q), R * 0.95f, h, s ? 7 : 5); } }
        for (int i = 0; i < 5; i++) hand(k.m[MT_PLAIN], k.ink, {0, H * 0.93f, 0}, i * 1.257f, 0.75f, 0.08f + 0.09f * g, 1234567u * (i + 3) >> 5, 5);
        if (s == 3) { flower(k, {0.01f, H * 0.9f, 0}, 0.07f, 3); for (int i = 0; i < 6; i++) { float a = i * 1.05f + 0.4f, y = H * (0.42f + 0.07f * i), r = 0.2f - 0.02f * i; flower(k, {cosf(a) * r, y, sinf(a) * r}, 0.046f, i * 5 + 1); } }
        for (int i = 0; i < NMT; i++) bake(k.m[i], L, amb, 0); B[0].ink.n += 0; Mesh keep; (void)keep; for (auto &v : k.ink.v) { v.r = 22; v.g = 22; v.b = 18; } for (int i = 0; i < NMT; i++) PL[s].m[i].upload(k.m[i]); PL[s].ink.upload(k.ink);
    }
    Kit k; flower(k, {0, -0.9f, 0}, 1, 9); for (int i = 0; i < 6; i++) hand(k.m[MT_PLAIN], k.ink, {0, -0.7f, 0}, i * 1.05f, 0.15f, 1.9f, 77777u * (i + 2), 3); for (int i = 0; i < NMT; i++) bake(k.m[i], {{{1, 5, 4}, 0.8f, 0.7f, 0.5f, 6}}, {0.62f, 0.62f, 0.58f}, 0); BUD.make(k);
}
static void drawFoliage(const Built &b) {   // leaves are single sheets, so their ink is a second, larger leaf just behind: no culling tricks except for the round bits
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(GL_TEXTURE_2D); b.m[MT_PLAIN].draw(); glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); b.ink.draw(); glCullFace(GL_BACK); glDisable(GL_CULL_FACE);
}
bool distant = false;
void plant(float x, float y, float z, float yaw, float size, float grown, float sway) {
    if (!plantsMade) buildPlants(); if (distant) grown = std::min(grown, 0.97f); int s = grown < 0.22f ? 0 : grown < 0.5f ? 1 : grown < 0.98f ? 2 : 3; float in = s == 0 ? grown / 0.22f : s == 1 ? (grown - 0.22f) / 0.28f : s == 2 ? (grown - 0.5f) / 0.48f : 1; float k = size * (0.82f + 0.18f * in);
    M4 m = m4trans(x, y, z) * m4rotz(sway) * m4rotx(sway * 0.6f) * m4roty(yaw) * m4scale(k); glPushMatrix(); glMultMatrixf(m.m); if (distant) { glEnable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D); glDisable(GL_BLEND); PL[s].m[MT_PLAIN].draw(); } else drawFoliage(PL[s]); glPopMatrix();
}
void bud(const M4 &m, float g) { if (!plantsMade) buildPlants(); glPushMatrix(); glMultMatrixf(m.m); drawFoliage(BUD); glPopMatrix(); (void)g; }

// ---------------------------------------------------------------- hired help
void figure(float x, float z, float yaw, int kind, int who, float t) {
    static Built F[3]; static bool have = false; (void)kind;
    if (!have) { have = true; for (int w = 0; w < 3; w++) { Kit k; RGB su = w == 1 ? rgb(214, 206, 190) : rgb(226, 178, 56), dk = shade(su, 0.72f), bk = rgb(44, 40, 46); float fat = w == 0 ? 0.92f : w == 1 ? 1.12f : 0.84f, tall = w == 2 ? 0.86f : 1;
        for (int s = -1; s <= 1; s += 2) { k.cyl(MT_CLOTH, {s * 0.105f * fat, 0.1f, 0}, 0.085f, 0.105f, 0.62f * tall, 9, su); k.box(MT_PLAIN, s * 0.105f * fat - 0.07f, 0, -0.08f, s * 0.105f * fat + 0.07f, 0.11f, 0.17f, bk); k.beam(MT_CLOTH, {s * 0.25f * fat, 1.2f * tall, 0}, {s * 0.32f * fat, 0.92f * tall, 0.12f}, 0.13f, su); k.beam(MT_CLOTH, {s * 0.32f * fat, 0.92f * tall, 0.12f}, {s * 0.2f * fat, 0.94f * tall, 0.36f}, 0.11f, su); k.ball({s * 0.19f * fat, 0.94f * tall, 0.42f}, 0.065f, 1, rgb(72, 118, 128), 0.014f); }
        k.cyl(MT_CLOTH, {0, 0.68f * tall, 0}, 0.23f * fat, 0.27f * fat, 0.38f * tall, 12, su); k.cyl(MT_CLOTH, {0, 1.06f * tall, 0}, 0.27f * fat, 0.13f, 0.24f * tall, 12, su); k.beam(MT_PLAIN, {0.02f, 0.72f * tall, 0.245f * fat}, {0.02f, 1.2f * tall, 0.2f * fat}, 0.02f, dk, 0);
        k.ball({0, 1.45f * tall, 0}, 0.185f, 1.12f, su, 0.02f, 12); k.box(MT_PLAIN, -0.13f, 1.4f * tall, 0.1f, 0.13f, 1.53f * tall, 0.195f, bk, 0.012f); k.box(MT_PLAIN, -0.11f, 1.42f * tall, 0.196f, 0.11f, 1.51f * tall, 0.2f, rgb(126, 190, 200), 0); k.box(MT_PLAIN, -0.09f, 1.47f * tall, 0.201f, -0.03f, 1.5f * tall, 0.203f, rgb(255, 255, 255), 0); for (int s = -1; s <= 1; s += 2) k.ball({s * 0.075f, 1.32f * tall, 0.17f}, 0.05f, 1, rgb(196, 70, 44), 0.012f);
        if (w == 2) { k.ball({0, 1.72f * tall, -0.05f}, 0.09f, 0.9f, rgb(206, 200, 196), 0.015f); } if (w == 0) { k.box(MT_PLAIN, -0.1f, 1.1f, 0.262f, 0.0f, 1.17f, 0.275f, rgb(238, 232, 214), 0.006f); }
        for (int i = 0; i < NMT; i++) bake(k.m[i], {{{0.4f, 3.0f, 1.6f}, 0.72f, 0.78f, 0.7f, 2.4f}}, {0.42f, 0.43f, 0.42f}, 0.2f); F[w].make(k); } }
    float b = fabsf(sinf(t * 2.2f + who * 2)) * 0.012f; M4 m = m4trans(x, b, z) * m4roty(yaw + sinf(t * 0.7f + who) * 0.12f) * m4rotx(0.05f + 0.03f * sinf(t * 1.6f + who)); glPushMatrix(); glMultMatrixf(m.m); F[who % 3].draw(); glPopMatrix();
}
}
