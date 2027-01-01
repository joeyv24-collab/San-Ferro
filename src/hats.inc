// Hats and glasses, included by biz.cpp. Turned on a lathe and fitted to the hair: E is the middle of the eyes, at the front of the face. Seen from the sky they
// have to read as one shape and two colours; in the mirror they have to look like something you'd pay for. Built once each and kept.
static RGB cloth(RGB c, V3 n) { const float d = n.x * 0.38f + n.y * 0.72f + n.z * 0.46f; return shade(c, d > 0.66f ? 1.14f : d > 0.20f ? 1.0f : d > -0.22f ? 0.80f : 0.62f); }
struct Turn {   // a profile spun round the head
    MeshBuilder &m; V3 C; float sx, sz, tilt; int N;
    V3 at(float u, float r, float y) const { V3 p = {sinf(u) * r * sx, y, cosf(u) * r * sz}; const float c = cosf(tilt), s = sinf(tilt); return {C.x + p.x, C.y + p.y * c - p.z * s, C.z + p.y * s + p.z * c}; }
    template <class Y, class K> void ring(float r0, float y0, float r1, float y1, Y &&bend, K &&col, float u0 = 0, float u1 = 2 * PI) const {
        const int n = std::max(2, (int)(N * (u1 - u0) / (2 * PI) + 0.5f)); for (int i = 0; i < n; i++) { const float a = u0 + (u1 - u0) * i / n, b = u0 + (u1 - u0) * (i + 1) / n; const V3 p = at(a, r0, y0 + bend(a, r0)), q = at(b, r0, y0 + bend(b, r0)), s = at(b, r1, y1 + bend(b, r1)), t = at(a, r1, y1 + bend(a, r1));
            V3 nn = cross(q - p, t - p); if (nn.x * nn.x + nn.y * nn.y + nn.z * nn.z < 1e-12f) nn = cross(s - q, p - q); nn = norm(nn); const RGB k = cloth(col((a + b) / 2, i), nn); m.tri(p, q, s, k); if (r1 > 1e-4f) m.tri(p, s, t, k); }
    }
    void ring(float r0, float y0, float r1, float y1, RGB c) const { ring(r0, y0, r1, y1, [](float, float) { return 0.f; }, [&](float, int) { return c; }); }
};
static void ball(MeshBuilder &m, V3 c, float r, RGB k) { for (int j = 0; j < 4; j++) for (int i = 0; i < 7; i++) { auto P_ = [&](int a, int b) { const float v = -PI / 2 + PI * b / 4, u = 2 * PI * a / 7; return V3{sinf(u) * cosf(v), sinf(v), cosf(u) * cosf(v)}; }; const V3 a = P_(i, j), b = P_(i + 1, j), d = P_(i + 1, j + 1), e = P_(i, j + 1); const RGB q = cloth(k, norm(a + b + d + e)); m.tri(c + a * r, c + b * r, c + d * r, q); m.tri(c + a * r, c + d * r, c + e * r, q); } }
static void buildHat(MeshBuilder &m, const Acc &h, V3 E) {
    const RGB A = h.c, B = h.c2; const V3 top = {E.x, E.y + 0.082f, E.z - 0.112f};
    if (h.shape == H_CAP) {
        Turn T{m, top, 0.158f, 0.162f, -0.10f, 16}; auto flat = [](float, float) { return 0.f; }; const bool mesh = B.g > B.r;   // a trucker's: foam in front, net behind
        auto panel = [&](float u, int) { const float f = fabsf(wrapAngle(u)); return mesh && f > 1.15f ? B : A; };
        T.ring(1.00f, -0.012f, 1.00f, 0.030f, flat, panel); T.ring(1.00f, 0.030f, 0.90f, 0.074f, flat, panel); T.ring(0.90f, 0.074f, 0.62f, 0.108f, flat, panel); T.ring(0.62f, 0.108f, 0, 0.124f, flat, panel);
        ball(m, T.at(0, 0, 0.126f), 0.014f, B);
        const int n = 10; const float U = 0.98f; for (int i = 0; i < n; i++) {   // the bill: curved down at the corners, longest in the middle
            auto P_ = [&](int k, float t, float lift) { const float u = -U + 2 * U * k / n, q = u / U; V3 p = T.at(u, 0.99f, -0.006f); const float len = 0.125f * sqrtf(std::max(0.f, 1 - q * q)); return V3{p.x + sinf(u) * len * t * 0.40f, p.y - 0.020f * t - 0.030f * q * q * (0.4f + 0.6f * t) + lift, p.z + len * t}; };
            const V3 a = P_(i, 0, 0), b = P_(i + 1, 0, 0), c = P_(i + 1, 1, 0), d = P_(i, 1, 0), a2 = P_(i, 0, -0.010f), b2 = P_(i + 1, 0, -0.010f), c2 = P_(i + 1, 1, -0.010f), d2 = P_(i, 1, -0.010f);
            m.quad(d, c, b, a, cloth(B, {0, 1, 0.1f})); m.quad(a2, b2, c2, d2, shade(B, 0.55f)); m.quad(d2, c2, c, d, shade(B, 0.78f));
        }
        { const V3 c = T.at(0, 1.02f, 0.052f); for (int i = 0; i < 8; i++) { const float a = i * PI / 4, b = (i + 1) * PI / 4; auto Q = [&](float t) { return V3{c.x + cosf(t) * 0.034f, c.y + sinf(t) * 0.027f, c.z - (sinf(t) * 0.027f) * 0.55f}; }; m.tri(c, Q(a), Q(b), mesh ? B : rgb(252, 248, 240)); } }   // a badge
    } else if (h.shape == H_BEANIE) {
        Turn T{m, {top.x, top.y + 0.004f, top.z}, 0.160f, 0.166f, -0.22f, 16}; auto rib = [&](RGB c) { return [=](float, int i) { return i & 1 ? shade(c, 0.88f) : c; }; }; auto flat = [](float, float) { return 0.f; };
        T.ring(1.05f, -0.022f, 1.11f, 0.004f, flat, rib(B)); T.ring(1.11f, 0.004f, 1.06f, 0.036f, flat, rib(B)); T.ring(1.02f, 0.034f, 1.00f, 0.076f, flat, rib(A)); T.ring(1.00f, 0.076f, 0.80f, 0.122f, flat, rib(A)); T.ring(0.80f, 0.122f, 0.40f, 0.148f, flat, rib(A)); T.ring(0.40f, 0.148f, 0, 0.154f, flat, rib(A)); ball(m, T.at(0, 0, 0.178f), 0.038f, B);
    } else if (h.shape == H_BUCKET) {
        Turn T{m, top, 0.160f, 0.164f, -0.06f, 16}; auto flop = [](float u, float r) { return r > 1.1f ? -0.012f * sinf(u * 3 + 0.8f) : 0.f; }; auto k = [&](RGB c) { return [=](float, int) { return c; }; };
        T.ring(1.02f, 0.006f, 1.62f, -0.062f, flop, k(A)); T.ring(1.62f, -0.062f, 1.62f, -0.070f, flop, k(B)); T.ring(1.62f, -0.070f, 1.00f, -0.004f, flop, k(shade(A, 0.62f))); T.ring(1.02f, 0.006f, 1.01f, 0.026f, k(B)(0, 0)); T.ring(1.01f, 0.026f, 0.90f, 0.106f, A); T.ring(0.90f, 0.106f, 0.78f, 0.120f, A); T.ring(0.78f, 0.120f, 0, 0.124f, A);
    } else if (h.shape == H_COWBOY) {
        Turn T{m, {top.x, top.y + 0.018f, top.z}, 0.156f, 0.164f, -0.05f, 20}; auto roll = [](float u, float r) { const float s = sinf(u); return (r - 1) * (r - 1) * 0.135f * s * s - (r - 1) * 0.035f * cosf(u) * cosf(u); }; auto k = [&](RGB c) { return [=](float, int) { return c; }; };   // sides up, front and back down
        T.ring(1.00f, 0, 1.45f, 0, roll, k(A)); T.ring(1.45f, 0, 1.90f, 0, roll, k(A)); T.ring(1.90f, 0, 1.90f, -0.008f, roll, k(shade(A, 0.7f))); T.ring(1.90f, -0.008f, 1.00f, -0.010f, roll, k(shade(A, 0.58f)));
        T.ring(1.03f, 0.000f, 1.02f, 0.026f, B); auto pinch = [](float u, float r) { return r < 0.93f ? 0.018f * fabsf(sinf(u)) * (r / 0.8f) : 0.f; }; T.ring(1.00f, 0.024f, 0.92f, 0.100f, pinch, k(A)); T.ring(0.92f, 0.100f, 0.74f, 0.142f, pinch, k(A)); T.ring(0.74f, 0.142f, 0.30f, 0.122f, pinch, k(shade(A, 0.92f))); T.ring(0.30f, 0.122f, 0, 0.112f, pinch, k(shade(A, 0.86f)));
        ball(m, T.at(0.5f, 1.05f, 0.013f), 0.012f, rgb(240, 200, 90));
    } else if (h.shape == H_TOP) {
        Turn T{m, {top.x + 0.012f, top.y + 0.024f, top.z}, 0.150f, 0.156f, -0.09f, 18}; auto roll = [](float u, float r) { const float s = sinf(u); return r > 1.2f ? 0.022f * s * s : 0.f; }; auto gloss = [&](float u, int) { const float f = fabsf(wrapAngle(u - 0.7f)); return f < 0.22f ? rgb(92, 88, 108) : A; };
        T.ring(1.00f, 0, 1.60f, 0, roll, [&](float, int) { return A; }); T.ring(1.60f, 0, 1.60f, -0.008f, roll, [&](float, int) { return shade(A, 1.6f); }); T.ring(1.60f, -0.008f, 1.00f, -0.010f, roll, [&](float, int) { return shade(A, 0.6f); });
        T.ring(1.03f, 0.000f, 1.00f, 0.040f, B); auto flat = [](float, float) { return 0.f; }; T.ring(0.97f, 0.040f, 0.92f, 0.130f, flat, gloss); T.ring(0.92f, 0.130f, 1.02f, 0.214f, flat, gloss); T.ring(1.02f, 0.214f, 0, 0.216f, shade(A, 1.35f));
    } else if (h.shape == H_CROWN) {
        Turn T{m, {top.x - 0.016f, top.y + 0.046f, top.z + 0.004f}, 0.122f, 0.126f, -0.14f, 14}; auto flat = [](float, float) { return 0.f; }; auto k = [&](RGB c) { return [=](float, int) { return c; }; }; T.ring(1.02f, -0.008f, 1.06f, 0.012f, shade(A, 1.12f)); T.ring(1.02f, 0.012f, 1.04f, 0.044f, A); T.ring(0.94f, 0.044f, 0.92f, -0.004f, flat, k(shade(A, 0.6f)));
        for (int i = 0; i < 7; i++) { const float u = i * 2 * PI / 7, w = PI / 7; const V3 a = T.at(u - w, 1.04f, 0.044f), b = T.at(u + w, 1.04f, 0.044f), t = T.at(u, 1.20f, i ? 0.110f : 0.126f), ai = T.at(u - w, 0.94f, 0.044f), bi = T.at(u + w, 0.94f, 0.044f); m.tri(a, b, t, cloth(A, {sinf(u), 0.2f, cosf(u)})); m.tri(bi, ai, t, shade(A, 0.66f)); ball(m, t, 0.013f, i ? shade(A, 1.15f) : B); ball(m, T.at(u, 1.08f, 0.026f), 0.012f, i & 1 ? rgb(60, 150, 235) : B); }
        m.tri(T.at(0, 0.0f, 0.01f), T.at(0, 0.0f, 0.01f), T.at(0, 0.0f, 0.01f), A);
    } else if (h.shape == H_BOSS) {   // Big Teddy Fontaine's: a brim you could land on, a leopard band and one very long feather
        Turn T{m, {top.x, top.y + 0.020f, top.z}, 0.156f, 0.162f, -0.07f, 22}; auto roll = [](float u, float r) { const float s = sinf(u), c = cosf(u); return (r - 1) * (r - 1) * 0.055f * s * s - (r - 1) * 0.030f * std::max(0.f, c); }; auto k = [&](RGB c) { return [=](float, int) { return c; }; };
        T.ring(1.00f, 0, 1.50f, 0.002f, roll, k(A)); T.ring(1.50f, 0.002f, 1.98f, 0.004f, roll, k(shade(A, 1.14f))); T.ring(1.98f, 0.004f, 1.98f, -0.008f, roll, k(B)); T.ring(1.98f, -0.008f, 1.00f, -0.010f, roll, k(shade(A, 0.5f)));
        T.ring(1.04f, 0.000f, 1.02f, 0.046f, [](float, float) { return 0.f; }, [&](float, int i) { return i % 3 == 1 ? rgb(70, 36, 22) : i % 3 ? B : shade(B, 0.86f); });
        auto pinch = [](float u, float r) { return r < 0.90f && r > 0.1f ? 0.030f * fabsf(sinf(u)) * (r / 0.8f) - 0.014f * std::max(0.f, cosf(u)) : 0.f; }; T.ring(1.00f, 0.046f, 0.94f, 0.104f, pinch, k(A)); T.ring(0.94f, 0.104f, 0.74f, 0.142f, pinch, k(A)); T.ring(0.74f, 0.142f, 0, 0.116f, pinch, k(shade(A, 0.86f)));
        const V3 r0 = T.at(1.9f, 1.06f, 0.026f), dir = norm(v3(0.55f, 0.62f, -0.62f)); const V3 side = norm(cross(dir, v3(0, 1, 0)));   // the feather
        for (int i = 0; i < 7; i++) { const float a = i / 7.f, b = (i + 1) / 7.f; auto at = [&](float t) { V3 p = r0 + dir * (0.30f * t); p.y -= 0.10f * t * t; return p; }; auto w = [](float t) { return 0.034f * sinf(PI * std::min(1.f, 0.16f + t * 0.86f)) + 0.004f; }; const RGB c = i & 1 ? rgb(255, 120, 168) : rgb(236, 76, 136); const V3 p = at(a), q = at(b); m.quad(p - side * w(a), q - side * w(b), q + side * w(b), p + side * w(a), c); m.quad(p + side * w(a), q + side * w(b), q - side * w(b), p - side * w(a), shade(c, 0.8f)); }
        ball(m, r0, 0.018f, rgb(255, 226, 120));
    }
}
static void buildSpecs(MeshBuilder &m, const Acc &g, V3 E, float push) {   // push: how far in front of her eyes the fringe comes
    const RGB F = g.c, L = g.c2, ink = rgb(14, 8, 24); const float zf = E.z + push, ey = E.y - 0.002f; auto on = [&](float x, float y, float out) { return V3{E.x + x, ey + y, zf - 3.6f * x * x + out}; };   // wrapped round the face
    auto arm = [&](int sd, float x, float y, RGB c) { const V3 a = on(sd * x, y, 0.004f), b = {E.x + sd * 0.150f, ey + 0.012f, E.z - 0.105f}, up = {0, 0.007f, 0}; m.quad(a - up, a + up, b + up, b - up, shade(c, 0.85f)); };
    if (g.shape == G_VISOR) {
        for (int i = 0; i < 12; i++) { const float a = -0.118f + 0.236f * i / 12, b = -0.118f + 0.236f * (i + 1) / 12; auto lo_ = [](float x) { return -0.044f + 0.016f * expf(-x * x * 1800); }; const RGB k = i == 3 || i == 4 ? mix(L, rgb(255, 255, 255), 0.6f) : mix(L, rgb(150, 70, 230), i / 14.f);
            m.quad(on(a, lo_(a), 0.012f), on(b, lo_(b), 0.012f), on(b, 0.040f, 0.012f), on(a, 0.040f, 0.012f), k); m.quad(on(a, 0.040f, 0.014f), on(b, 0.040f, 0.014f), on(b, 0.054f, 0.010f), on(a, 0.054f, 0.010f), F); m.quad(on(a, 0.054f, 0.010f), on(b, 0.054f, 0.010f), on(b, 0.052f, -0.012f), on(a, 0.052f, -0.012f), shade(F, 1.1f)); m.quad(on(a, lo_(a) - 0.010f, 0.010f), on(b, lo_(b) - 0.010f, 0.010f), on(b, lo_(b), 0.014f), on(a, lo_(a), 0.014f), shade(F, 0.8f)); }
        for (int s = -1; s <= 1; s += 2) arm(s, 0.116f, 0.010f, F); return;
    }
    for (int sd = -1; sd <= 1; sd += 2) {
        float X[12], Y[12]; int n = 0; auto add = [&](float x, float y) { X[n] = x; Y[n++] = y; }; float cx = 0.058f, thick = 0.010f;   // round the lens from the nose, as if it were the one on the right
        if (g.shape == G_SHADES) { add(-0.040f, 0.026f); add(-0.012f, 0.031f); add(0.030f, 0.034f); add(0.050f, 0.034f); add(0.046f, 0.006f); add(0.034f, -0.024f); add(0.010f, -0.034f); add(-0.016f, -0.031f); add(-0.034f, -0.014f); }
        else if (g.shape == G_AVIATOR) { thick = 0.006f; add(-0.038f, 0.024f); add(-0.010f, 0.030f); add(0.026f, 0.030f); add(0.046f, 0.020f); add(0.048f, -0.006f); add(0.036f, -0.034f); add(0.014f, -0.046f); add(-0.012f, -0.040f); add(-0.032f, -0.014f); }
        else if (g.shape == G_NERD) { thick = 0.013f; add(-0.038f, 0.028f); add(0.036f, 0.030f); add(0.046f, 0.022f); add(0.045f, -0.022f); add(0.034f, -0.033f); add(-0.024f, -0.033f); add(-0.037f, -0.022f); add(-0.040f, 0.018f); }
        else if (g.shape == G_STAR) { cx = 0.060f; thick = 0.011f; for (int i = 0; i < 10; i++) { const float a = PI / 2 - i * PI / 5, r = i & 1 ? 0.026f : 0.052f; add(cosf(a) * r, sinf(a) * r - 0.002f); } }
        else { thick = 0.012f; add(-0.040f, 0.026f); add(0.042f, 0.026f); add(0.042f, -0.024f); add(-0.026f, -0.024f); add(-0.040f, -0.010f); }
        const RGB lens = g.shape == G_3D ? (sd < 0 ? rgb(232, 48, 48) : rgb(56, 190, 250)) : L, fr = g.shape == G_NERD ? ink : F; float mx = 0, my = 0; for (int i = 0; i < n; i++) { mx += X[i] / n; my += Y[i] / n; } auto P_ = [&](int i, float grow, float out) { const float dx = X[i % n] - mx, dy = Y[i % n] - my, l = sqrtf(dx * dx + dy * dy) + 1e-4f; return on(sd * (cx + X[i % n] + dx / l * grow), Y[i % n] + dy / l * grow, out); };
        for (int i = 0; i < n; i++) {
            const V3 a = P_(i, 0, 0.012f), b = P_(i + 1, 0, 0.012f), c = P_(i + 1, thick, 0.012f), d = P_(i, thick, 0.012f), c2 = P_(i + 1, thick, -0.004f), d2 = P_(i, thick, -0.004f); const float up = (Y[i] + Y[(i + 1) % n]) / 2 > my ? 1.12f : 0.84f; m.quad(a, b, c, d, shade(fr, up)); m.quad(d, c, c2, d2, shade(fr, up * 0.8f));
            if (g.shape != G_NERD) m.tri(on(sd * (cx + mx), my, 0.009f), P_(i, 0, 0.009f), P_(i + 1, 0, 0.009f), (Y[i] + Y[(i + 1) % n]) / 2 > my ? mix(lens, rgb(255, 255, 255), 0.16f) : lens);
        }
        if (g.shape != G_3D) { const float gx = cx + mx - 0.012f * sd; const RGB w = mix(lens, rgb(255, 255, 255), g.shape == G_NERD ? 1.f : 0.55f); m.quad(on(sd * gx - 0.012f, my - 0.014f, 0.0125f), on(sd * gx - 0.005f, my - 0.014f, 0.0125f), on(sd * gx + 0.009f, my + 0.014f, 0.0125f), on(sd * gx + 0.002f, my + 0.014f, 0.0125f), w); }   // the light on the glass
        arm(sd, cx + X[g.shape == G_STAR ? 2 : 3] + (g.shape == G_STAR ? 0.f : -0.002f), g.shape == G_STAR ? 0.012f : 0.018f, fr);
    }
    const RGB fr = g.shape == G_NERD ? ink : F; const float by = g.shape == G_AVIATOR ? 0.022f : 0.012f; m.quad(on(-0.022f, by - 0.006f, 0.013f), on(0.022f, by - 0.006f, 0.013f), on(0.022f, by + 0.006f, 0.013f), on(-0.022f, by + 0.006f, 0.013f), fr); if (g.shape == G_AVIATOR) m.quad(on(-0.026f, 0.034f, 0.012f), on(0.026f, 0.034f, 0.012f), on(0.026f, 0.040f, 0.012f), on(-0.026f, 0.040f, 0.012f), fr);
}
void drawAccessories(int who, V3, V3 lo, V3 hi) {
    if (who < 0 || who >= econ::CREW || (!acc[who][0] && !acc[who][1])) return;
    struct Kept { int hat = -1, specs = -1; float y = 0, z = 0; VtxVec ink, v; }; static Kept K[econ::CREW][2]; const int h = acc[who][0] % NHT, g = acc[who][1] % NGL; Kept &k = K[who][wear::trying];
    if (k.hat != h || k.specs != g || k.y != hi.y || k.z != hi.z) {
        k.hat = h; k.specs = g; k.y = hi.y; k.z = hi.z; const V3 E = {(lo.x + hi.x) / 2, hi.y - 0.155f, hi.z - 0.03f}; static MeshBuilder m; m.clear(); if (g) buildSpecs(m, SPECS[g], E, who == 1 ? 0.043f : 0.020f); const size_t n = m.v.size(); if (h) buildHat(m, HATS[h], E); k.v = m.v;
        k.ink.assign(m.v.begin() + n, m.v.end()); const V3 C = {E.x, E.y + 0.125f, E.z - 0.10f}; for (auto &q : k.ink) { const float dx = q.x - C.x, dy = q.y - C.y, dz = q.z - C.z, l = sqrtf(dx * dx + dy * dy + dz * dz) + 1e-4f, o = 0.011f / l; q.x += dx * o; q.y += dy * o; q.z += dz * o; q.r = 14; q.g = 8; q.b = 24; }   // the pen line round it
    }
    if (!k.ink.empty()) { glDepthMask(GL_FALSE); drawArrays(k.ink.data(), (int)k.ink.size()); glDepthMask(GL_TRUE); } if (!k.v.empty()) drawArrays(k.v.data(), (int)k.v.size());
}
