#pragma once
// The modelling kit for town.cpp / townart.cpp: boxes, lathed shapes, blobs and bent tubes in a movable frame, with a
// comic ink outline (an inflated copy, drawn inside out) and painted lettering made of strokes, so no textures are needed.
#include "town.h"
#include <string.h>
#include <algorithm>
namespace town {
static const RGB INKC = rgb(14, 8, 24);
struct Art {
    static inline const void *city0 = 0, *city1 = 0; bool above;   // the city is only ever looked down on: when it's the city being built (into these meshes), the little undersides nobody can see are left out
    bool under(V3 n, V3 a, V3 c) const { const V3 d = c - a; return above && n.y < 0 && n.y * n.y > 0.72f * dot(n, n) && dot(d, d) < 9; }
    MeshBuilder *op, *ink; M4 S, X; float iw = 0.07f;      // S: the site's frame (x = along the front, y up, z = towards the front)
    Art(MeshBuilder *o, MeshBuilder *i, const M4 &s) : above((const void *)o >= city0 && (const void *)o < city1), op(o), ink(i), S(s), X(s) {}
    static M4 frame(const Site &s, float y) { static const float A[4] = {0, PI, PI / 2, -PI / 2}; return m4trans(s.x, y, s.z) * m4roty(A[s.dir]); }
    void at(const M4 &m) { X = S * m; }
    void home() { X = S; }
    V3 w(V3 p) const { return m4xform(X, p); }
    static bool faces(V3 a, V3 b, V3 c, V3 from) { V3 n = cross(b - a, c - a), m = (a + b + c) * (1 / 3.f); return dot(n, m - from) >= 0; }
    void raw(MeshBuilder *m, V3 a, V3 b, V3 c, RGB col, bool lit) { if (lit) { V3 n = cross(b - a, c - a); if (dot(n, n) < 1e-10f) return; col = shade(col, faceLight(n)); } m->tri(a, b, c, col); }
    void out(V3 a, V3 b, V3 c, RGB col) { if (above && under(cross(b - a, c - a), a, c)) return; raw(op, a, b, c, col, true); }   // known to face away from the middle of whatever it's part of
    void face(V3 a, V3 b, V3 c, V3 d, V3 from, RGB col) {   // world points; wound to look away from `from`
        if (faces(a, b, c, from)) { V3 n = cross(c - a, d - b); if (dot(n, n) < 1e-10f || under(n, a, c)) return; op->quad(a, b, c, d, shade(col, faceLight(n))); }
        else { V3 n = cross(d - b, c - a); if (dot(n, n) < 1e-10f || under(n, a, c)) return; op->quad(d, c, b, a, shade(col, faceLight(n))); }
    }
    void inkq(V3 a, V3 b, V3 c, V3 d, V3 from) { if (!ink) return; if (faces(a, b, c, from)) ink->quad(a, b, c, d, INKC); else ink->quad(d, c, b, a, INKC); }
    void quad(V3 a, V3 b, V3 c, V3 d, RGB col, bool lit = false) { a = w(a); b = w(b); c = w(c); d = w(d); if (lit) { V3 n = cross(b - a, c - a); if (n.y < 0) n = n * -1.f; col = shade(col, faceLight(n)); } op->quad(a, b, c, d, col); }
    void tri(V3 a, V3 b, V3 c, RGB col, bool lit = true) { raw(op, w(a), w(b), w(c), col, lit); }
    void box(float x0, float y0, float z0, float x1, float y1, float z1, RGB col, bool inked = false) {
        V3 p[8] = {{x0,y0,z0},{x1,y0,z0},{x1,y0,z1},{x0,y0,z1},{x0,y1,z0},{x1,y1,z0},{x1,y1,z1},{x0,y1,z1}};
        static const int F[6][4] = {{3,2,6,7},{1,0,4,5},{2,1,5,6},{0,3,7,4},{7,6,5,4},{0,1,2,3}};
        V3 q[8]; for (int i = 0; i < 8; i++) q[i] = w(p[i]);
        for (int f = 0; f < 6; f++) { if (f == 5 && X.m[5] > 0.99f) continue; V3 a = q[F[f][0]], b = q[F[f][1]], c = q[F[f][2]], d = q[F[f][3]]; if (above && f > 3 && under(cross(b - a, c - a), a, c)) continue; op->quad(a, b, c, d, shade(col, faceLight(cross(b - a, c - a)))); }
        if (inked && ink) { float e = iw; V3 r[8] = {{x0-e,y0-e,z0-e},{x1+e,y0-e,z0-e},{x1+e,y0-e,z1+e},{x0-e,y0-e,z1+e},{x0-e,y1+e,z0-e},{x1+e,y1+e,z0-e},{x1+e,y1+e,z1+e},{x0-e,y1+e,z1+e}};
            for (int i = 0; i < 8; i++) r[i] = w(r[i]); for (int f = 0; f < 6; f++) ink->quad(r[F[f][0]], r[F[f][1]], r[F[f][2]], r[F[f][3]], INKC); }
    }
    // a turned shape: rings (radius, height) going up; colour by ring and side
    template <class C> void lathe(V3 c, const float (*rh)[2], int n, int sides, C col, bool inked = true, bool capped = true) {
        for (int k = 0; k + 1 < n; k++) for (int i = 0; i < sides; i++) {
            float a0 = i * 2 * PI / sides, a1 = (i + 1) * 2 * PI / sides; auto P = [&](float a, int j, float e) { float r = rh[j][0] + (rh[j][0] > 0.01f ? e : 0); return w({c.x + cosf(a) * r, c.y + rh[j][1], c.z + sinf(a) * r}); };
            float e2 = 0.02f + 0.6f * std::min(rh[k][0], rh[k + 1][0]); V3 m = w({c.x + cosf((a0 + a1) / 2) * e2 * 0.5f, c.y + (rh[k][1] + rh[k + 1][1]) / 2, c.z + sinf((a0 + a1) / 2) * e2 * 0.5f});
            face(P(a0, k, 0), P(a1, k, 0), P(a1, k + 1, 0), P(a0, k + 1, 0), m, col(k, i));
            if (inked) inkq(P(a0, k, iw), P(a1, k, iw), P(a1, k + 1, iw), P(a0, k + 1, iw), m);
        }
        if (capped && rh[n - 1][0] > 0.01f) for (int i = 0; i < sides; i++) { float a0 = i * 2 * PI / sides, a1 = (i + 1) * 2 * PI / sides, r = rh[n - 1][0], y = c.y + rh[n - 1][1];
            V3 a = w({c.x, y, c.z}), b = w({c.x + cosf(a1) * r, y, c.z + sinf(a1) * r}), d = w({c.x + cosf(a0) * r, y, c.z + sinf(a0) * r}); raw(op, a, b, d, col(n - 1, i), true); if (inked && ink) { r += iw; y += iw; ink->tri(w({c.x, y, c.z}), w({c.x + cosf(a1) * r, y, c.z + sinf(a1) * r}), w({c.x + cosf(a0) * r, y, c.z + sinf(a0) * r}), INKC); } }
    }
    void cyl(V3 c, float r0, float r1, float h, int sides, RGB col, bool inked = false) { float rh[2][2] = {{r0, 0}, {r1, h}}; lathe(c, rh, 2, sides, [&](int, int) { return col; }, inked, true); }
    // a squashed ball; colour by direction from its middle
    template <class C> void ball(V3 c, V3 r, int nu, int nv, C col, bool inked = true) {
        V3 m = w(c); auto dir = [&](int i, int j) { float th = i * 2 * PI / nu, ph = -PI / 2 + j * PI / nv; return V3{cosf(ph) * cosf(th), sinf(ph), cosf(ph) * sinf(th)}; };
        for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) {
            V3 d[4] = {dir(i, j), dir(i + 1, j), dir(i + 1, j + 1), dir(i, j + 1)}, p[4], q[4]; for (int k = 0; k < 4; k++) { p[k] = w({c.x + d[k].x * r.x, c.y + d[k].y * r.y, c.z + d[k].z * r.z}); if (inked) q[k] = w({c.x + d[k].x * (r.x + iw), c.y + d[k].y * (r.y + iw), c.z + d[k].z * (r.z + iw)}); }
            V3 md = norm(d[0] + d[1] + d[2] + d[3]); RGB cc = col(md);
            if (j == 0) { if (faces(p[1], p[2], p[3], m)) out(p[1], p[2], p[3], cc); else out(p[3], p[2], p[1], cc); }
            else if (j == nv - 1) { if (faces(p[0], p[1], p[2], m)) out(p[0], p[1], p[2], cc); else out(p[2], p[1], p[0], cc); }
            else face(p[0], p[1], p[2], p[3], m, cc);
            if (inked && ink) { if (j == 0) { bool f = faces(q[1], q[2], q[3], m); ink->tri(f ? q[1] : q[3], q[2], f ? q[3] : q[1], INKC); } else { bool f = faces(q[0], q[1], q[2], m); if (j == nv - 1) ink->tri(f ? q[0] : q[2], q[1], f ? q[2] : q[0], INKC); else if (f) ink->quad(q[0], q[1], q[2], q[3], INKC); else ink->quad(q[3], q[2], q[1], q[0], INKC); } }
        }
    }
    void blob(V3 c, V3 r, int nu, int nv, RGB col, bool inked = true) { ball(c, r, nu, nv, [&](V3) { return col; }, inked); }
    // a bent tube through points, each with its own radius; flat < 1 squashes it front to back. colour by (ring, side)
    template <class C> void tube(const V3 *p, const float *r, int n, int sides, C col, float flat = 1, bool inked = true) {
        std::vector<V3> pr, prI; V3 prevN = {0, 0, 0}; if (!ink) inked = false;
        for (int k = 0; k < n; k++) {
            V3 t = norm(p[k + 1 < n ? k + 1 : k] - p[k ? k - 1 : 0]), nn = k == 0 ? (fabsf(t.z) < 0.9f ? V3{0, 0, 1} : V3{0, 1, 0}) : prevN; nn = norm(nn - t * dot(nn, t)); prevN = nn; V3 b = cross(t, nn);
            std::vector<V3> cr, ci; for (int i = 0; i < sides; i++) { float a = i * 2 * PI / sides, ca = cosf(a), sa = sinf(a); cr.push_back(w(p[k] + nn * (ca * r[k] * flat) + b * (sa * r[k]))); if (inked) ci.push_back(w(p[k] + nn * (ca * (r[k] * flat + iw)) + b * (sa * (r[k] + iw)))); }
            V3 c0 = w(p[k]);
            auto cap = [&](V3 fr, V3 ce, int ck) { for (int i = 0; i < sides; i++) { int j = (i + 1) % sides; bool f = faces(c0, cr[i], cr[j], fr); out(c0, f ? cr[i] : cr[j], f ? cr[j] : cr[i], col(ck, i)); if (inked) { f = faces(ce, ci[i], ci[j], fr); ink->tri(ce, f ? ci[i] : ci[j], f ? ci[j] : ci[i], INKC); } } };
            if (k == 0) cap(w(p[1]), w(p[0] - t * iw), 0);
            else { V3 m = (c0 + w(p[k - 1])) * 0.5f; for (int i = 0; i < sides; i++) { int j = (i + 1) % sides; face(pr[i], pr[j], cr[j], cr[i], m, col(k - 1, i)); if (inked) inkq(prI[i], prI[j], ci[j], ci[i], m); } }
            if (k == n - 1) cap(w(p[n - 2]), w(p[k] + t * iw), n - 2);
            pr.swap(cr); prI.swap(ci);
        }
    }
    void pipe(V3 a, V3 b, float r, RGB col, int sides = 5, bool inked = false) { V3 p[2] = {a, b}; float rr[2] = {r, r}; tube(p, rr, 2, sides, [&](int, int) { return col; }, 1, inked); }
    // ---- lettering: straight brush strokes on a 4 x 6 grid
    static const char *glyph(char c) {
        static const char *L[26] = {"0004264440 0242", "00063645443303 3342413000", "4536160501103041", "00062644422000", "46060040 0333", "460600 0333", "45361605011030414323", "0006 4046 0343", "0006", "4641301001", "0006 460340", "060040", "0006234640",
                                    "00064046", "160501103041453616", "00063645443303", "160501103041453616 2240", "00063645443303 2340", "453616050413334241301001", "0646 2620", "060110304146", "062046", "0610243046", "0046 0640", "062346 2320", "06460040"};
        static const char *D[10] = {"160501103041453616", "152620 1030", "05163645440040", "051636454433424130 1001 1030 1333", "30360242", "4606043443413000", "36160501103041423303", "064610", "13040516364544334241301001021333", "10304145361605041343"};
        if (c >= 'A' && c <= 'Z') return L[c - 'A'];
        if (c >= '0' && c <= '9') return D[c - '0'];
        switch (c) { case '.': return "0000"; case '!': return "0602 0000"; case '?': return "05163645442322 2020"; case '-': return "1333"; case '\'': return "0605"; case '&': return "4014152635340201102042"; case '(': return "36252130"; case ')': return "16252110"; case ',': return "0100"; case '/': return "0046"; case '$': return "453616050413334241301001 2720"; case '%': return "0046 0605 4140"; case '+': return "1333 2422"; case ':': return "0404 0101"; }
        return "";
    }
    static float adv(char c) { return c == ' ' ? 3.2f : c == 'I' || c == '!' || c == '.' || c == '\'' || c == ',' || c == ':' ? 1.7f : 5.6f; }
    static float textW(const char *s, float h) { float x = 0; for (; *s; s++) x += adv(*s); return (x - 1.6f) * h / 6; }
    // o = middle of the baseline, u = reading direction, v = up the letter (both unit), lifted a touch off the board
    void text(const char *s, V3 o, V3 u, V3 v, float h, RGB col, float th = 0.95f, MeshBuilder *to = 0) {
        float k = h / 6, x = -textW(s, h) / 2; V3 n = norm(cross(u, v)) * 0.03f; MeshBuilder *m = to ? to : op;
        for (; *s; s++) {
            const char *g = glyph(*s);
            while (*g) {
                float px = -1, py = 0;
                for (; *g && *g != ' ' && g[1]; g += 2) {
                    float qx = g[0] - '0', qy = g[1] - '0';
                    if (px >= 0) { float dx = qx - px, dy = qy - py, l = sqrtf(dx * dx + dy * dy); if (l < 0.01f) { dx = 1; dy = 0; l = 1; } dx /= l; dy /= l; float e = th * 0.42f, nx = -dy * th / 2, ny = dx * th / 2, ax = px - dx * e, ay = py - dy * e, bx = qx + dx * e, by = qy + dy * e;
                        auto P2 = [&](float a, float b) { return w(o + n + u * (x + a * k) + v * (b * k)); }; m->quad(P2(ax - nx, ay - ny), P2(bx - nx, by - ny), P2(bx + nx, by + ny), P2(ax + nx, ay + ny), col, 254); }
                    px = qx; py = qy;
                }
                while (*g == ' ') g++;
            }
            x += adv(*s) * k;
        }
    }
    // a painted board on two legs, tipped back so the high camera can read it. (x, z) = its middle, wd wide, facing the front
    void sign(float x, float z, float y, float wd, float ht, const char *l1, const char *l2, RGB board, RGB lt, float size, float lean = 0.5f) {
        float c = cosf(lean), s2 = sinf(lean); V3 o = {x, y, z}, u = {1, 0, 0}, v = {0, c, -s2}, n = {0, s2, c};
        auto P2 = [&](float a, float b, float d) { return o + u * a + v * b + n * d; };
        for (int k = -1; k <= 1; k += 2) box(x + k * wd * 0.36f - 0.07f, y - 2.2f, z - ht * s2 * 0.5f - 0.22f, x + k * wd * 0.36f + 0.07f, y + ht * c * 0.6f, z - ht * s2 * 0.5f - 0.08f, rgb(70, 56, 48));
        V3 q[8]; for (int i = 0; i < 8; i++) q[i] = P2((i & 1) ? wd / 2 : -wd / 2, (i & 2) ? ht : 0, (i & 4) ? 0.06f : -0.06f);
        float e = 0.09f; V3 b[4] = {P2(-wd / 2 - e, -e, -0.02f), P2(wd / 2 + e, -e, -0.02f), P2(wd / 2 + e, ht + e, -0.02f), P2(-wd / 2 - e, ht + e, -0.02f)};
        quad(b[0], b[1], b[2], b[3], INKC); quad(q[4], q[5], q[7], q[6], board, true); quad(q[1], q[0], q[2], q[3], shade(board, 0.7f), true); quad(q[6], q[7], q[3], q[2], shade(board, 0.9f), true);
        size = std::min(size, (wd - 0.6f) / textW(l1, 1)); float size2 = l2 ? std::min(size * 0.74f, (wd - 0.6f) / textW(l2, 1)) : 0;
        float y1 = l2 ? ht * 0.54f : (ht - size) / 2; text(l1, P2(0, y1, 0.07f), u, v, size, lt); if (l2) text(l2, P2(0, ht * 0.14f, 0.07f), u, v, size2, lt);
    }
};
// an e-scooter, shared by the heaps (town.cpp) and the ones nobody will ever get down again (townart.cpp)
inline void scooter(Art &a, bool detail = true) {   // standing on the ground at the frame's origin, pointing +z
    RGB lime = rgb(196, 240, 40), dk = rgb(44, 42, 52);
    a.box(-0.2f, 0.24f, -0.85f, 0.2f, 0.36f, 0.55f, dk); a.quad({-0.14f, 0.37f, 0.45f}, {0.14f, 0.37f, 0.45f}, {0.14f, 0.37f, -0.75f}, {-0.14f, 0.37f, -0.75f}, lime, true);
    V3 st[2] = {{0, 0.3f, 0.62f}, {0, 2.0f, 0.36f}}; float r[2] = {0.12f, 0.1f}; a.tube(st, r, 2, 4, [&](int, int) { return lime; }, 1, false);
    a.box(-0.55f, 1.94f, 0.28f, 0.55f, 2.07f, 0.41f, dk); if (detail) a.box(-0.17f, 1.55f, 0.42f, 0.17f, 1.9f, 0.52f, rgb(250, 250, 245));
    for (float z : {-0.82f, 0.68f}) { V3 p[2] = {{-0.09f, 0.26f, z}, {0.09f, 0.26f, z}}; float q[2] = {0.28f, 0.28f}; a.tube(p, q, 2, detail ? 6 : 5, [&](int, int) { return rgb(26, 24, 30); }, 1, false); }
}
}
