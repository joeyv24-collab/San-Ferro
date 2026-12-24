// The masks. One each, off the same shelf at the 25/8: rubber, whole head, forty years of moulding experience and none of it on show.
// Neato's a raccoon, Nyx is a pigeon, Nexa's the sea lion from the end of the pier. Built to be read from straight above: ears, beak, whiskers.
static RGB rubber(RGB c, V3 n) { const float d = n.x * 0.42f + n.y * 0.80f + n.z * 0.42f; return shade(c, d > 0.62f ? 1.12f : d > 0.18f ? 1.0f : d > -0.25f ? 0.82f : 0.66f); }
static void hoodTri(MeshBuilder &m, V3 a, V3 b, V3 c, RGB k) { m.tri(a, b, c, k); }
template <class F> static void hood(MeshBuilder &m, V3 C, V3 R, F &&col) {   // the head: a lumpy ball, open at the neck, coloured in by where you are on it
    const int N = 14, L = 9; auto dir = [&](int i, int j) { const float v = lerpf(-0.92f, PI / 2, j / (float)L), u = i * 2 * PI / N; const float c = cosf(v); return V3{sinf(u) * c, sinf(v), cosf(u) * c}; };
    auto at = [&](V3 d) { const float jaw = d.y < 0 ? 1 - 0.16f * d.y * d.y : 1; return V3{C.x + d.x * R.x * jaw, C.y + d.y * R.y, C.z + d.z * R.z * jaw}; };
    for (int j = 0; j < L; j++) for (int i = 0; i < N; i++) { const V3 a = dir(i, j), b = dir(i + 1, j), c = dir(i + 1, j + 1), d = dir(i, j + 1), n = norm(a + b + c + d); const RGB k = rubber(col(n, i, j), n); hoodTri(m, at(a), at(b), at(c), k); if (j < L - 1) hoodTri(m, at(a), at(c), at(d), k); }
}
static void blob(MeshBuilder &m, V3 c, V3 r, RGB k, int N = 8) {   // an egg
    for (int j = 0; j < 4; j++) for (int i = 0; i < N; i++) { auto P_ = [&](int a, int b) { const float v = -PI / 2 + PI * b / 4, u = 2 * PI * a / N; return V3{sinf(u) * cosf(v), sinf(v), cosf(u) * cosf(v)}; }; const V3 a = P_(i, j), b = P_(i + 1, j), e = P_(i + 1, j + 1), d = P_(i, j + 1), n = norm(a + b + e + d); const RGB q = rubber(k, n);
        auto W = [&](V3 p) { return V3{c.x + p.x * r.x, c.y + p.y * r.y, c.z + p.z * r.z}; }; m.tri(W(a), W(b), W(e), q); m.tri(W(a), W(e), W(d), q); }
}
static void spike(MeshBuilder &m, V3 c, V3 tip, float rx, float ry, RGB k, RGB under, int N = 8) {   // a cone lying on its side, or standing up
    const V3 f = norm(tip - c), s = norm(cross(fabsf(f.y) > 0.9f ? V3{0, 0, 1} : V3{0, 1, 0}, f)), u = cross(f, s); for (int i = 0; i < N; i++) { const float a = 2 * PI * i / N, b = 2 * PI * (i + 1) / N; const V3 p = c + s * (cosf(a) * rx) + u * (sinf(a) * ry), q = c + s * (cosf(b) * rx) + u * (sinf(b) * ry), n = norm(cross(q - p, tip - p)); m.tri(p, q, tip, rubber(sinf((a + b) / 2) < -0.2f ? under : k, n)); m.tri(q, p, c, shade(k, 0.6f)); }
}
static void disc(MeshBuilder &m, V3 c, V3 n, float r, RGB k, float squash = 1) { n = norm(n); const V3 s = norm(cross({0, 1, 0}, n)), u = cross(n, s); for (int i = 0; i < 9; i++) { const float a = 2 * PI * i / 9, b = 2 * PI * (i + 1) / 9; m.tri(c, c + s * (cosf(a) * r) + u * (sinf(a) * r * squash), c + s * (cosf(b) * r) + u * (sinf(b) * r * squash), k); } }
static void buildMask(MeshBuilder &m, int who, V3 C, V3 R) {
    const RGB black = rgb(24, 20, 28), white = rgb(250, 248, 240); auto on = [&](float x, float y, float z, float out = 1.02f) { const V3 d = norm({x, y, z}); return V3{C.x + d.x * R.x * out, C.y + d.y * R.y * out, C.z + d.z * R.z * out}; };
    if (who % 3 == 0) {   // ---- raccoon
        const RGB grey = rgb(142, 146, 164), dark = rgb(48, 44, 58), light = rgb(222, 224, 232);
        hood(m, C, R, [&](V3 n, int, int j) { if (n.z > 0.30f && n.y > -0.30f && n.y < 0.20f && fabsf(n.x) > 0.10f) return dark; if (n.z > 0.35f && n.y >= 0.20f && n.y < 0.52f && fabsf(n.x) > 0.12f) return light; if (n.z > 0.10f && n.y <= -0.30f) return light; if (fabsf(n.x) < 0.24f && n.y > 0.15f) return dark; if (n.z < -0.35f && j % 2 == 0 && n.y < 0.5f) return dark; return grey; });
        for (int s = -1; s <= 1; s += 2) { const V3 b = on(s * 0.74f, 0.80f, -0.10f, 0.90f), t = {b.x + s * 0.045f, b.y + 0.150f, b.z - 0.01f}; spike(m, b, t, 0.078f, 0.046f, dark, dark, 6); spike(m, {b.x, b.y + 0.006f, b.z + 0.026f}, {t.x - s * 0.004f, t.y - 0.030f, t.z + 0.020f}, 0.050f, 0.026f, light, light, 6); }
        const V3 sn = {C.x, C.y - R.y * 0.34f, C.z + R.z * 0.72f}; spike(m, sn, {sn.x, sn.y - 0.012f, sn.z + 0.200f}, 0.086f, 0.068f, light, white, 8); m.box(sn.x - 0.016f, sn.y + 0.012f, sn.z + 0.02f, sn.x + 0.016f, sn.y + 0.050f, sn.z + 0.10f, dark); blob(m, {sn.x, sn.y + 0.012f, sn.z + 0.168f}, {0.034f, 0.026f, 0.028f}, black, 6);
        for (int s = -1; s <= 1; s += 2) { const V3 d = {s * 0.40f, 0.0f, 0.90f}; disc(m, on(d.x, d.y, d.z, 1.03f), d, 0.044f, white); disc(m, on(d.x - s * 0.04f, d.y - 0.03f * s, d.z, 1.05f), d, 0.022f, black); }   // looking in two directions at once
    } else if (who % 3 == 1) {   // ---- pigeon
        const RGB slate = rgb(112, 128, 160), deep = rgb(74, 86, 116), green = rgb(66, 176, 128), purple = rgb(168, 92, 190);
        hood(m, C, R, [&](V3 n, int i, int j) { if (n.y < -0.28f) return (i + j) % 2 ? green : purple; if (n.y > 0.55f || (fabsf(n.x) < 0.3f && n.y > 0.2f)) return deep; return slate; });
        const V3 bk = {C.x, C.y - R.y * 0.14f, C.z + R.z * 0.86f}; spike(m, bk, {bk.x, bk.y - 0.050f, bk.z + 0.210f}, 0.048f, 0.046f, rgb(236, 160, 96), rgb(190, 110, 70), 8); blob(m, {bk.x, bk.y + 0.030f, bk.z + 0.030f}, {0.050f, 0.026f, 0.040f}, white, 7);   // the lumpy white bit nobody can name
        for (int s = -1; s <= 1; s += 2) { const V3 d = {s * 0.78f, 0.22f, 0.50f}; disc(m, on(d.x, d.y, d.z, 1.03f), d, 0.076f, white); disc(m, on(d.x, d.y, d.z, 1.045f), d, 0.060f, rgb(255, 118, 34)); disc(m, on(d.x, d.y + 0.03f, d.z + 0.02f, 1.06f), d, 0.024f, black); }
        for (int k = 0; k < 3; k++) spike(m, on((k - 1) * 0.22f, 1, -0.25f, 0.96f), on((k - 1) * 0.50f, 1.0f, -0.80f, 1.30f), 0.022f, 0.012f, slate, slate, 4);   // bedhead
    } else {   // ---- sea lion
        const RGB fur = rgb(122, 86, 66), wet = rgb(158, 118, 92), pale = rgb(206, 170, 136);
        hood(m, C, R, [&](V3 n, int, int) { if (n.y > 0.62f && n.z > -0.2f) return wet; if (n.z > 0.45f && n.y < -0.12f) return pale; return fur; });
        for (int s = -1; s <= 1; s += 2) blob(m, {C.x + s * 0.045f, C.y - R.y * 0.30f, C.z + R.z * 1.02f}, {0.068f, 0.054f, 0.094f}, pale, 8); blob(m, {C.x, C.y - R.y * 0.10f, C.z + R.z * 1.34f}, {0.044f, 0.028f, 0.032f}, black, 7); blob(m, {C.x, C.y - R.y * 0.60f, C.z + R.z * 0.90f}, {0.050f, 0.030f, 0.050f}, rgb(232, 116, 120), 6);
        for (int s = -1; s <= 1; s += 2) {
            const V3 d = {s * 0.52f, 0.12f, 0.84f}; disc(m, on(d.x, d.y, d.z, 1.03f), d, 0.056f, black); disc(m, on(d.x + 0.05f, d.y + 0.10f, d.z, 1.05f), d, 0.015f, white); spike(m, on(s * 1, 0.06f, -0.12f, 0.96f), on(s * 1, -0.10f, -0.50f, 1.22f), 0.022f, 0.016f, fur, fur, 5);
            for (int k = 0; k < 3; k++) { const V3 a = {C.x + s * 0.085f, C.y - R.y * (0.26f + 0.05f * k), C.z + R.z * 1.10f}, b = {a.x + s * 0.165f, a.y + 0.035f - 0.045f * k, a.z + 0.03f - 0.045f * k}; const V3 w = {0, 0.006f, 0.006f}; m.quad(a - w, b - w, b + w, a + w, white); m.quad(b - w, a - w, a + w, b + w, white); }
        }
    }
}
float maskT = 1;   // how far on it is: it comes down over her head
void drawMask(int who, V3 lo, V3 hi, V3 fit, float on) {   // lo, hi: round her eyes (main.cpp); fit: how much hair has to go in
    if (on <= 0) return; static MeshBuilder made[3]; static V3 was[3]; const int w = who < 0 ? 0 : who % 3; const float cx = (lo.x + hi.x) / 2, ey = hi.y - 0.155f, fz = hi.z - 0.03f;
    const V3 R = {clampf(fit.x, 0.17f, 0.245f), clampf(fit.y, 0.18f, 0.27f), clampf(fit.z, 0.17f, 0.25f)}, C = {cx, ey + R.y * 0.16f, fz - R.z + 0.055f}; if (made[w].v.empty() || was[w].x != R.x || was[w].y != C.y) { made[w].v.clear(); buildMask(made[w], w, C, R); was[w] = {R.x, C.y, 0}; }
    const float up = (1 - smooth(on)) * 0.34f; glPushMatrix(); M4 t = m4trans(0, up, 0); glMultMatrixf(t.m);
    static VtxVec ink; ink.assign(made[w].v.begin(), made[w].v.end()); for (auto &v : ink) { v.x = C.x + (v.x - C.x) * 1.10f; v.y = C.y + (v.y - C.y) * 1.08f - 0.004f; v.z = C.z + (v.z - C.z) * 1.09f; v.r = 14; v.g = 8; v.b = 24; }
    glDepthMask(GL_FALSE); drawArrays(ink.data(), (int)ink.size()); glDepthMask(GL_TRUE); drawArrays(made[w].v.data(), (int)made[w].v.size()); glPopMatrix();
}
