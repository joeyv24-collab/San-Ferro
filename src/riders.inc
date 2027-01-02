// Who's in it. Each window gets whoever's behind it, drawn the way you'd see them through the glass: shoulders, a pale face, and hair you'd know anywhere.
// Everything's measured in metres along the glass itself, so a head's the same head in a van, a wedge and a toaster. Included by vehicle.cpp.
struct Look { RGB hair, mark, top; int cut; };   // mark: the second colour in it. cut: see hairdo()
enum { CUT_SHORT, CUT_NEATO, CUT_NYX, CUT_VAL, CUT_COP, CUT_LONG, CUT_ROUND, CUT_BUN, CUT_CAP };
static const Look GIRL0[3] = {{rgb(206, 26, 62), rgb(44, 38, 50), rgb(246, 206, 48), CUT_NEATO}, {rgb(250, 212, 46), rgb(30, 26, 36), rgb(70, 62, 78), CUT_NYX}, {rgb(196, 160, 236), rgb(120, 88, 176), rgb(206, 178, 236), CUT_VAL}};
static Look girl[3] = {GIRL0[0], GIRL0[1], GIRL0[2]}; static int8_t riders[2] = {-1, -1};
void riderLook(int who, const RGB *top, const RGB *hair) { if (who < 0 || who > 2) return; girl[who] = GIRL0[who]; if (top) girl[who].top = *top; if (hair) girl[who].hair = *hair; }   // dyed: the black bit stays black
struct Glass {   // one window, and a way of drawing on it
    MeshBuilder &m; V3 o, r, u; float len, in; bool ok;   // bottom middle, across, up it; how tall; how much narrower the top is
    Glass(MeshBuilder &mb, V3 bottom, V3 top, V3 right, float narrow) : m(mb), o(bottom), r(right), in(narrow) { const V3 d = top - bottom; len = sqrtf(dot(d, d)); u = d * (1 / std::max(len, 1e-3f)); ok = len > 0.15f; }
    V3 at(float x0, float x, float s, int layer) const { const V3 n = cross(r, u); return o + r * (x0 * (1 - in * clampf(s / len, 0, 1)) + x) + u * std::min(s, len * 0.985f) + n * (0.016f + 0.0035f * layer); }
};
// somebody, standing on the bottom edge of the glass at x0. k, t: how wide and how tall they come out
struct Body_ { const Glass &g; float x0, k, t, way = 1;   // way: -1 and they're the other way round
    void fan(const float (*p)[2], int n, RGB c, int layer) const { V3 a = g.at(x0, p[0][0] * k * way, p[0][1] * t, layer), b = g.at(x0, p[1][0] * k * way, p[1][1] * t, layer); for (int i = 2; i < n; i++) { const V3 d = g.at(x0, p[i][0] * k * way, p[i][1] * t, layer); if (way > 0) g.m.tri(a, b, d, c); else g.m.tri(b, a, d, c); b = d; } }
    void disc(float cx, float cy, float rx, float ry, RGB c, int layer, int n = 10) const { float p[12][2]; for (int i = 0; i < n; i++) { const float a = i * 2 * PI / n + PI / n; p[i][0] = cx + cosf(a) * rx; p[i][1] = cy + sinf(a) * ry; } fan(p, n, c, layer); }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, RGB c, int layer) const { const float p[3][2] = {{ax, ay}, {bx, by}, {cx, cy}}; if ((bx - ax) * (cy - ay) - (by - ay) * (cx - ax) < 0) { const float q[3][2] = {{ax, ay}, {cx, cy}, {bx, by}}; fan(q, 3, c, layer); } else fan(p, 3, c, layer); }
};
static const RGB BEHIND = rgb(58, 76, 108), RIM = rgb(22, 26, 42), SKIN = rgb(250, 226, 208); static float seen_ = 1; static RGB through(RGB c, float k = 0.24f) { return mix(c, BEHIND, 1 - (1 - k) * seen_); }   // seen_: how much of them there is to see in this window
#define RIM_ through(RIM, 0)
// way: 1 you're looking at their face, 0 the back of their head, 2 side on, facing +x
static void hairdo(const Body_ &b, const Look &l, int way, float y) {
    const RGB h = through(l.hair), d = through(shade(l.hair, 0.80f)), mk = through(l.mark, 0.16f); const float sx = way == 2 ? -0.045f : 0; const int L = 2;
    auto both = [&](float ax, float ay, float bx, float by, float cx, float cy, RGB c, int layer) { b.tri(ax + sx, y + ay, bx + sx, y + by, cx + sx, y + cy, c, layer); b.tri(-ax + sx, y + ay, -bx + sx, y + by, -cx + sx, y + cy, c, layer); };
    if (l.cut == CUT_NEATO) { b.disc(sx, y + 0.02f, 0.232f, 0.232f, RIM_, 0); both(0.10f, 0.15f, 0.25f, 0.10f, 0.245f, 0.335f, RIM_, 0); both(0.10f, -0.05f, 0.25f, 0.06f, 0.255f, -0.265f, RIM_, 0);   // a bob that ends in points, and two dark tufts that look like ears from up here
        b.disc(sx, y + 0.02f, 0.205f, 0.205f, h, L); both(0.10f, -0.05f, 0.205f, 0.06f, 0.215f, -0.215f, d, L); both(0.105f, 0.155f, 0.205f, 0.08f, 0.215f, 0.275f, mk, L); }
    else if (l.cut == CUT_NYX) { b.disc(sx, y + 0.02f, 0.225f, 0.225f, RIM_, 0); both(0.12f, 0.06f, 0.15f, -0.14f, 0.355f, -0.165f, RIM_, 0); both(0.06f, 0.18f, 0.20f, 0.08f, 0.235f, 0.275f, RIM_, 0);   // spikes, out to the sides
        both(0.10f, 0.05f, 0.14f, -0.105f, 0.305f, -0.135f, d, 1); both(0.08f, 0.16f, 0.185f, 0.07f, 0.20f, 0.225f, h, L); b.disc(sx, y + 0.02f, 0.198f, 0.198f, h, L); if (way != 2) b.tri(-0.09f, y + 0.215f, -0.005f, y + 0.215f, -0.075f, y - 0.01f, mk, 5); }
    else if (l.cut == CUT_VAL) { b.disc(sx, y + 0.03f, 0.235f, 0.245f, RIM_, 0); both(0.05f, 0.02f, 0.25f, 0.05f, 0.285f, -0.38f, RIM_, 0);   // and a lot of it, all the way down
        both(0.06f, 0.02f, 0.215f, 0.05f, 0.245f, -0.335f, d, 1); b.disc(sx, y + 0.03f, 0.208f, 0.218f, h, L); if (way != 2) b.tri(-0.11f, y + 0.20f, 0.03f, y + 0.235f, 0.06f, y + 0.07f, mk, 5); }
    else if (l.cut == CUT_LONG) { b.disc(sx, y + 0.01f, 0.215f, 0.225f, RIM_, 0); both(0.05f, 0.00f, 0.215f, 0.02f, 0.20f, -0.27f, RIM_, 0); both(0.06f, 0.00f, 0.185f, 0.02f, 0.172f, -0.235f, d, 1); b.disc(sx, y + 0.01f, 0.188f, 0.198f, h, L); }
    else if (l.cut == CUT_ROUND) { b.disc(sx, y + 0.05f, 0.262f, 0.262f, RIM_, 0); b.disc(sx, y + 0.05f, 0.234f, 0.234f, h, L); }
    else if (l.cut == CUT_BUN) { b.disc(sx, y + 0.245f, 0.115f, 0.105f, RIM_, 0); b.disc(sx, y, 0.205f, 0.215f, RIM_, 0); b.disc(sx, y + 0.245f, 0.088f, 0.078f, d, 1); b.disc(sx, y, 0.178f, 0.188f, h, L); }
    else { b.disc(sx, y, 0.205f, 0.215f, RIM_, 0); b.disc(sx, y, 0.178f, 0.188f, h, L); }
}
static void cap(const Body_ &b, const Look &l, float y) { const RGB c = through(l.mark), p = through(shade(l.mark, 0.6f)); const float a[6][2] = {{-0.19f, y + 0.05f}, {0.19f, y + 0.05f}, {0.225f, y + 0.16f}, {0.10f, y + 0.235f}, {-0.10f, y + 0.235f}, {-0.225f, y + 0.16f}}; b.fan(a, 6, c, 5); const float q[4][2] = {{-0.17f, y + 0.015f}, {0.17f, y + 0.015f}, {0.19f, y + 0.07f}, {-0.19f, y + 0.07f}}; b.fan(q, 4, p, 6); if (l.cut == CUT_COP) b.disc(0, y + 0.135f, 0.035f, 0.04f, rgb(255, 214, 96), 7, 6); }
static void seated(const Glass &g, float x0, const Look &l, int way, bool drives, float nod) {
    if (!g.ok) return; const float t = clampf(g.len * 0.97f / 0.80f, 0.62f, 1.30f), k = clampf(t * 1.12f, 0.80f, 1.08f); const Body_ b = {g, x0, k, t}; const float y = 0.52f + nod; const RGB top = through(l.top, 0.34f);
    if (way == 0) {   // from behind, which is where you mostly are: shoulders over the top of a low seat, and as much hair as there's room for
        const Body_ c = {g, x0, k * 1.10f, t * 1.06f}; const float z = 0.47f + nod; if (seen_ > 0.04f) { const float q0[6][2] = {{-0.275f, 0.10f}, {0.275f, 0.10f}, {0.26f, 0.22f}, {0.13f, 0.32f}, {-0.13f, 0.32f}, {-0.26f, 0.22f}}, q1[6][2] = {{-0.245f, 0.10f}, {0.245f, 0.10f}, {0.23f, 0.205f}, {0.11f, 0.295f}, {-0.11f, 0.295f}, {-0.23f, 0.205f}}; c.fan(q0, 6, RIM_, 0); c.fan(q1, 6, top, 1); hairdo(c, l, 0, z); }
        const float s0[6][2] = {{-0.225f, 0}, {0.225f, 0}, {0.215f, 0.12f}, {0.15f, 0.185f}, {-0.15f, 0.185f}, {-0.215f, 0.12f}}; b.fan(s0, 6, rgb(36, 40, 58), 6); return;
    }
    const float r0[6][2] = {{-0.285f, 0}, {0.285f, 0}, {0.265f, 0.17f}, {0.14f, 0.30f}, {-0.14f, 0.30f}, {-0.265f, 0.17f}}, r1[6][2] = {{-0.255f, 0}, {0.255f, 0}, {0.235f, 0.155f}, {0.12f, 0.27f}, {-0.12f, 0.27f}, {-0.235f, 0.155f}}; b.fan(r0, 6, RIM_, 0); b.fan(r1, 6, top, 1); hairdo(b, l, way, y);
    const RGB skin = through(SKIN, 0.16f); b.disc(0, y - 0.055f, 0.128f, 0.135f, skin, 3, 8); const RGB fr = through(l.cut == CUT_COP || l.cut == CUT_CAP ? l.mark : l.hair); const float f0[5][2] = {{-0.145f, y + 0.005f}, {-0.03f, y + 0.035f}, {0.145f, y - 0.005f}, {0.13f, y + 0.13f}, {-0.13f, y + 0.13f}}; b.fan(f0, 5, fr, 4);   // face, then a fringe over the top of it
    if (l.cut == CUT_COP || l.cut == CUT_CAP) cap(b, l, y);
    if (drives) {   // the wheel, and two hands on it
        const RGB w = through(rgb(20, 20, 30), 0); for (int i = 0; i < 6; i++) { const float a = i * PI / 6, c = a + PI / 6, R = 0.150f, q = 0.112f; const float p[4][2] = {{cosf(a) * q, sinf(a) * q}, {cosf(a) * R, sinf(a) * R}, {cosf(c) * R, sinf(c) * R}, {cosf(c) * q, sinf(c) * q}}; b.fan(p, 4, w, 5); } b.disc(0.122f, 0.075f, 0.042f, 0.042f, skin, 6, 6); b.disc(-0.122f, 0.075f, 0.042f, 0.042f, skin, 6, 6); }
}
// through their own window. s: which side of the car, so that they're facing the way it's going
static void side2(const Glass &g, const Look &l, float s, float nod) {
    if (!g.ok) return; const float t = clampf(g.len * 0.97f / 0.78f, 0.50f, 1.15f), k = clampf(t * 1.15f, 0.66f, 1.05f); const Body_ b = {g, 0, k, t, s > 0 ? -1.f : 1.f}; const float y = 0.50f + nod; const RGB skin = through(SKIN, 0.16f);
    const float r0[5][2] = {{-0.255f, 0}, {0.225f, 0}, {0.185f, 0.18f}, {0.03f, 0.30f}, {-0.19f, 0.25f}}, r1[5][2] = {{-0.225f, 0}, {0.195f, 0}, {0.16f, 0.16f}, {0.02f, 0.27f}, {-0.165f, 0.225f}}; b.fan(r0, 5, RIM_, 0); b.fan(r1, 5, through(l.top, 0.34f), 1); hairdo(b, l, 2, y);
    b.disc(0.075f, y - 0.05f, 0.110f, 0.130f, skin, 3, 8); const float f0[4][2] = {{-0.07f, y - 0.02f}, {0.165f, y + 0.02f}, {0.13f, y + 0.15f}, {-0.07f, y + 0.17f}}; b.fan(f0, 4, through(l.cut == CUT_COP || l.cut == CUT_CAP ? l.mark : l.hair), 4); if (l.cut == CUT_COP || l.cut == CUT_CAP) cap(b, l, y);
}
// Kirby, watching where you've been: two ears and two eyes, low down between the seats. No back window, and she's between you on the dash
static bool s_cat = false; static float s_catT = 0; void setCat(bool in) { s_cat = in; s_catT += FRAME; }
static void seatedCat(const Glass &g, float x0) {
    if (!g.ok) return; const float t = clampf(g.len * 0.97f / 0.80f, 0.62f, 1.05f); const Body_ b = {g, x0 + 0.03f * sinf(s_catT * 0.9f), t * 1.20f, t * 1.20f}; const float y = 0.175f + 0.008f * sinf(s_catT * 1.7f); const RGB fur = through(rgb(168, 126, 84), 0.24f), ear = through(rgb(132, 94, 66), 0.26f);
    for (int s = -1; s <= 1; s += 2) { b.tri(s * 0.02f, y + 0.07f, s * 0.145f, y + 0.02f, s * 0.140f, y + 0.245f, RIM_, 7); b.tri(s * 0.045f, y + 0.075f, s * 0.118f, y + 0.045f, s * 0.118f, y + 0.190f, ear, 8); }
    const float r0[4][2] = {{-0.15f, 0}, {0.15f, 0}, {0.12f, 0.12f}, {-0.12f, 0.12f}}; b.fan(r0, 4, RIM_, 7); b.disc(0, y, 0.150f, 0.130f, RIM_, 7); b.disc(0, y, 0.124f, 0.104f, fur, 8);
    if (fmodf(s_catT, 4.3f) >= 0.16f) for (int s = -1; s <= 1; s += 2) b.disc(s * 0.056f, y + 0.012f, 0.026f, 0.032f, through(rgb(178, 222, 96), 0.22f), 9, 6);
}
