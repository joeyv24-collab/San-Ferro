// Kirby's own model and her own bones: the rig she was made with, worked out here as she goes, so she can move from any of her movements into any other.
// Everything's in (her left, forward, up), the way she was drawn, and only turned round to suit the game at the very end.
enum Bn { B_ROOT, B_HIPS, B_SPINE, B_CHEST, B_NECK, B_HEAD, B_BELL, B_EARL, B_EARR, B_TAIL1, B_FU = 15, B_FL, B_FP, B_HT, B_HS, B_HM, B_HP, NB_ = 29 };   // the legs: seven bones for the left side, then seven for the right
struct Af { float r[9]; V3 t; };
static V3 lin(const Af &a, V3 v) { return {a.r[0] * v.x + a.r[1] * v.y + a.r[2] * v.z, a.r[3] * v.x + a.r[4] * v.y + a.r[5] * v.z, a.r[6] * v.x + a.r[7] * v.y + a.r[8] * v.z}; }
static V3 app(const Af &a, V3 v) { return lin(a, v) + a.t; }
static Af operator*(const Af &a, const Af &b) { Af c; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) c.r[i * 3 + j] = a.r[i * 3] * b.r[j] + a.r[i * 3 + 1] * b.r[3 + j] + a.r[i * 3 + 2] * b.r[6 + j]; c.t = app(a, b.t); return c; }
static Af shift(V3 t) { return {{1, 0, 0, 0, 1, 0, 0, 0, 1}, t}; }
static Af turn(char axis, float deg, V3 p) {   // x: nose up; z: round to her left; f: roll to her left. All about p
    const float a = deg * PI / 180, c = cosf(a), s = sinf(a); Af m = shift({0, 0, 0}); if (axis == 'x') { m.r[4] = c; m.r[5] = -s; m.r[7] = s; m.r[8] = c; } else if (axis == 'z') { m.r[0] = c; m.r[1] = s; m.r[3] = -s; m.r[4] = c; } else { m.r[0] = c; m.r[2] = s; m.r[6] = -s; m.r[8] = c; } m.t = p - lin(m, p); return m;
}
static const V3 TP_[7] = {{0, -.455f, .565f}, {0, -.555f, .575f}, {0, -.650f, .625f}, {0, -.712f, .710f}, {0, -.735f, .812f}, {0, -.722f, .915f}, {0, -.655f, 1.050f}};
static const V3 LEGH[7] = {{.092f, .190f, .425f}, {.090f, .148f, .250f}, {.086f, .188f, .100f}, {.112f, -.310f, .455f}, {.114f, -.225f, .265f}, {.100f, -.358f, .135f}, {.098f, -.338f, .045f}}, LEGT[7] = {{.090f, .148f, .250f}, {.086f, .188f, .100f}, {.086f, .262f, .020f}, {.114f, -.225f, .265f}, {.100f, -.358f, .135f}, {.098f, -.338f, .045f}, {.098f, -.255f, .020f}};
static Af frame_(V3 d, V3 n) { d = norm(d); n = norm(n - d * dot(n, d)); const V3 b = cross(d, n); return {{d.x, n.x, b.x, d.y, n.y, b.y, d.z, n.z, b.z}, {0, 0, 0}}; }
static Af aim_(V3 h0, V3 t0, V3 h, V3 t, V3 n, V3 rn) { Af a = frame_(t0 - h0, rn), b = frame_(t - h, n), at = a; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) at.r[i * 3 + j] = a.r[j * 3 + i]; Af m = b * at; m.t = h - lin(m, h0); return m; }   // carry a bone so it runs from h to t, and still bends the way it did
static Af swing_(V3 a, V3 b) { a = norm(a); b = norm(b); const float c = dot(a, b); if (c < -0.999f) return {{-1, 0, 0, 0, -1, 0, 0, 0, 1}, {0, 0, 0}}; const V3 v = cross(a, b); const float k = 1 / (1 + c); return {{c + v.x * v.x * k, v.x * v.y * k - v.z, v.x * v.z * k + v.y, v.x * v.y * k + v.z, c + v.y * v.y * k, v.y * v.z * k - v.x, v.x * v.z * k - v.y, v.y * v.z * k + v.x, c + v.z * v.z * k}, {0, 0, 0}}; }
static V3 bend_(V3 H, V3 &A, float a, float b, V3 pole, V3 &pl) { const V3 d = A - H; const float dl = sqrtf(dot(d, d)); float l = std::min(dl, (a + b) * .9995f); l = std::max(l, fabsf(a - b) * 1.02f + 1e-4f); const V3 e = d * (1 / std::max(dl, 1e-5f)); const float c = (a * a + l * l - b * b) / (2 * l), h = sqrtf(std::max(a * a - c * c, 0.f)); pl = norm(pole - e * dot(pole, e)); A = H + e * l; return H + e * c + pl * h; }
// how she's standing: all plain numbers, so any two of these can be mixed
struct Pz {
    float hf = 0, hu = 0, hipyaw = 0, hiproll = 0, hips = 0, spine = 0, spineyaw = 0, chest = 0, chestyaw = 0, breath = 0, neck = 0, neckyaw = 0, yaw = 0, head = 0, roll = 0, bell = 0, ears = 0, earL = 0, earR = 0, elbow = .08f, elbowup = 0, knee = .12f, kneeup = 0, lift = 0, over = 0, rear = 0, down = 0;   // over: rolled on her back; rear: the whole of her, nose up; down: rest her on the ground whatever she's doing
    float leg[4][5] = {{.086f, .188f, .100f, 0, 0}, {.086f, .188f, .100f, 0, 0}, {.098f, -.338f, .045f, 0, 0}, {.098f, -.338f, .045f, 0, 0}}, tail[6][3] = {}; float eyes = 0;   // legs: front left, front right, back left, back right: where the paw is (out, forward, up), and how it's tipped
};
static Pz mix_(const Pz &a, const Pz &b, float w) { Pz o; const float *p = (const float *)&a, *q = (const float *)&b; float *r = (float *)&o; for (size_t i = 0; i < sizeof(Pz) / 4; i++) r[i] = lerpf(p[i], q[i], w); o.eyes = w > .4f ? b.eyes : a.eyes; return o; }
static void rig_(const Pz &p, Af *W) {
    const V3 hH = {0, -.32f, .50f}, hS = {0, -.12f, .50f}, hC = {0, .06f, .50f}, hN = {0, .30f, .56f}, hD = {0, .405f, .735f}, hB = {.018f, .47f, .60f}, X = {1, 0, 0}; for (int i = 0; i < NB_; i++) W[i] = shift({0, 0, 0});
    W[B_HIPS] = shift({0, p.hf, p.hu}) * turn('z', p.hipyaw, hH) * turn('f', p.hiproll, hH) * turn('x', p.hips, hH); W[B_SPINE] = W[B_HIPS] * turn('x', p.spine, hS) * turn('z', p.spineyaw, hS); const Af ch = W[B_SPINE] * turn('x', p.chest, hC) * turn('z', p.chestyaw, hC);
    { Af br = shift({0, 0, 0}); br.r[0] = br.r[8] = 1 + p.breath; br.t = hC - lin(br, hC); W[B_CHEST] = ch * br; } W[B_NECK] = ch * turn('x', p.neck, hN) * turn('z', p.neckyaw, hN); W[B_HEAD] = W[B_NECK] * turn('z', p.yaw, hD) * turn('x', p.head, hD) * turn('f', p.roll, hD); W[B_BELL] = W[B_NECK] * turn('x', p.bell, hB);
    for (int s = 0; s < 2; s++) {
        const float x = s ? -1.f : 1.f; auto S = [&](V3 v) { return V3{v.x * x, v.y, v.z}; }; const V3 he = {x * .13f, .42f, .95f}; const float e = p.ears + (s ? p.earR : p.earL); W[B_EARL + s] = W[B_HEAD] * turn('x', e * 38, he) * turn('f', x * e * 30, he); Af *L = W + B_FU + s * 7;
        for (int hind = 0; hind < 2; hind++) {
            const int k = hind * 3; const float *q = p.leg[hind * 2 + s]; const V3 h1 = S(LEGH[k]), t1 = S(LEGT[k]), h2 = S(LEGH[k + 1]), t2 = S(LEGT[k + 1]), H = app(hind ? W[B_HIPS] : ch, h1); const float a = sqrtf(dot(t1 - h1, t1 - h1)), b = sqrtf(dot(t2 - h2, t2 - h2)); V3 A = {x * q[0], q[1], q[2]}, pl, kn;
            const V3 T0 = S(LEGH[6]), F0 = S(LEGH[5]); V3 fd = {0, 0, 0}; if (hind) { fd = lin(turn('x', q[3], {0, 0, 0}), F0 - T0); A = A + fd; } kn = bend_(H, A, a, b, hind ? V3{x * p.knee, 1, p.kneeup} : V3{x * p.elbow, -1, p.elbowup}, pl); V3 nn = norm(cross(pl, A - H)); if (nn.x < 0) nn = nn * -1.f;
            L[k] = aim_(h1, t1, H, kn, nn, X); L[k + 1] = aim_(h2, t2, kn, A, nn, X); if (!hind) { const V3 w0 = S(LEGH[2]); L[2] = shift(A - w0) * turn('x', q[3], w0); } else { L[5] = aim_(F0, S(LEGT[5]), A, A - fd, X, X); L[6] = shift(A - fd - T0) * turn('x', q[4], T0); }
        }
    }
    V3 at = app(W[B_HIPS], TP_[0]); for (int i = 0; i < 6; i++) { const V3 r = TP_[i + 1] - TP_[i], d = norm({p.tail[i][0], p.tail[i][1], p.tail[i][2]}) * sqrtf(dot(r, r)); Af m = swing_(r, d); m.t = at - lin(m, TP_[i]); W[B_TAIL1 + i] = m; at = at + d; }
    if (p.over != 0 || p.lift != 0 || p.rear != 0) { const V3 mid = {0, 0, .50f}; const Af R = shift({0, 0, p.lift}) * turn('x', p.rear, {0, -.05f, .42f}) * turn('f', p.over, mid); for (int i = 0; i < NB_; i++) W[i] = R * W[i]; }
}
// ---------------------------------------------------------------- her movements. t runs 0 to 1 and round again
static void tail_(Pz &p, float up, float curl, float sway, float ph) { for (int i = 0; i < 6; i++) { const float a = (up + curl * i) * PI / 180; p.tail[i][0] = sway * sinf(ph - i * .75f) * (.35f + i * .16f); p.tail[i][1] = -cosf(a); p.tail[i][2] = sinf(a); } }
static void tail_(Pz &p, const float (*d)[3]) { for (int i = 0; i < 6; i++) for (int k = 0; k < 3; k++) p.tail[i][k] = d[i][k]; }
static void leg_(Pz &p, int i, float a, float b, float c, float d = 0, float e = 0) { float *q = p.leg[i]; q[0] = a; q[1] = b; q[2] = c; q[3] = d; q[4] = e; }
static float sm_(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static float twitch_(float t, float at, float w) { return t > at && t < at + w ? std::max(0.f, sinf((t - at) * PI / w)) : 0; }
static bool blink_(float t, float a, float b = 9, float c = 9) { return fabsf(t - a) < .018f || fabsf(t - b) < .018f || fabsf(t - c) < .018f; }
static float foot_(float ph, float st, float up, float rest, float &u, float &k, float duty) { ph -= floorf(ph); if (ph < duty) { k = 0; return rest + st * (.5f - ph / duty); } const float q = (ph - duty) / (1 - duty); k = sinf(PI * q); u += up * k; return rest + st * (-.5f + sm_(q)); }   // one paw's trip: planted and sliding back, then up and forward
static const float TAU_ = 2 * PI;
static Pz idle_(float t) { Pz p; const float b = sinf(TAU_ * t * 2), l = sm_((t - .35f) * 8) * (1 - sm_((t - .72f) * 8)); p.hu = -.012f - .003f * b; p.breath = .018f * b; p.neck = 1.2f * b; p.head = -b; p.yaw = 10 * l; p.roll = 4 * l; p.earL = .55f * twitch_(t, .2f, .078f); p.earR = .55f * twitch_(t, .6f, .078f); p.bell = 2 * b; p.eyes = blink_(t, .30f, .80f) ? 4 : 0; tail_(p, 22, 17, .55f, TAU_ * t * 2); return p; }
static Pz walk_(float t) {
    Pz p; static const float O[4] = {.25f, .75f, 0, .5f}; for (int i = 0; i < 4; i++) { const bool fr = i < 2; float u = fr ? .100f : .045f, k; const float f = foot_(t + O[i], .23f, fr ? .065f : .055f, fr ? .205f : -.315f, u, k, .62f); if (fr) leg_(p, i, .070f, f, u, -38 * k); else leg_(p, i, .080f, f, u, -26 * k, -18 * k); }
    const float b = sinf(TAU_ * t * 2); p.hu = -.024f + .006f * b; p.hipyaw = 3 * sinf(TAU_ * t); p.chestyaw = -4 * sinf(TAU_ * t); p.hiproll = 2.5f * sinf(TAU_ * t + .6f); p.neck = 2 * b; p.head = -2.5f * b + 2; p.bell = 10 * b; tail_(p, 48, 13, .35f, TAU_ * t); return p;
}
static Pz run_(float t, float k_) {   // k_: how flat out
    Pz p; static const float O[4] = {.52f, .60f, 0, .07f}; for (int i = 0; i < 4; i++) { const bool fr = i < 2; float u = fr ? .100f : .045f, k; const float f = foot_(t + O[i], .52f * k_, (fr ? .16f : .13f) * k_, fr ? .235f : -.27f, u, k, .42f); if (fr) leg_(p, i, .062f, f, u, -60 * k); else leg_(p, i, .074f, f, u, -34 * k, -30 * k); }
    const float g = sinf(TAU_ * t + .4f) * k_; p.hu = -.035f + .035f * sinf(TAU_ * t * 2 + .9f) * k_; p.hips = 7 * g; p.spine = -9 * g; p.chest = -5 * g; p.neck = -14 + 5 * g; p.head = 14 - 2 * g; p.ears = .45f * k_; p.bell = 18 * g; tail_(p, 16 + 8 * g, 7, .16f, TAU_ * t); return p;
}
static Pz sit_(float t, float look) {
    Pz p; const float b = sinf(TAU_ * t * 2), w = .28f * std::max(0.f, sinf(TAU_ * t * 3)); const float tl[6][3] = {{.90f, -.40f, -.34f}, {1, .32f, -.10f}, {.78f, .70f, 0}, {.30f, 1, 0}, {0, 1, 0}, {-.12f, 1, .03f + w}}; tail_(p, tl);
    p.hf = .075f; p.hu = -.300f; p.hips = 34; p.spine = 9; p.chest = 6; p.neck = -16; p.head = -29 - 1.2f * b; p.breath = .02f * b; p.yaw = look; p.roll = look * .2f; p.knee = .34f; p.kneeup = .55f; p.elbow = .05f; p.bell = -20; p.earL = .4f * twitch_(t, .48f, .075f); p.eyes = blink_(t, .08f, .52f, .92f) ? 4 : 0; for (int i = 0; i < 2; i++) { leg_(p, i, .055f, .168f, .100f); leg_(p, 2 + i, .158f, -.035f, .045f, 72, 8); } return p;
}
static Pz loaf_(float t) {
    Pz p; const float b = sinf(TAU_ * t * 2); const float tl[6][3] = {{.80f, -.60f, -.50f}, {1, .20f, -.16f}, {.85f, .65f, 0}, {.35f, 1, 0}, {0, 1, 0}, {-.18f, 1, .02f + .12f * std::max(0.f, b)}}; tail_(p, tl);
    p.hu = -.362f - .002f * b; p.spine = 3; p.chest = -3; p.neck = 2 + 1.5f * b; p.head = -3; p.breath = .03f * b; p.yaw = 5 * sinf(TAU_ * t); p.knee = .42f; p.kneeup = .10f; p.elbow = .35f; p.elbowup = .25f; p.ears = .05f; p.eyes = t < .45f || t > .8f ? 3 : 4; for (int i = 0; i < 2; i++) { leg_(p, i, .058f, .318f, .100f); leg_(p, 2 + i, .140f, -.195f, .045f, 74, 6); } return p;
}
static Pz belly_(float t) {
    Pz p; const float a = sinf(TAU_ * t), b = sinf(TAU_ * t * 2 + .7f); const float tl[6][3] = {{.12f * a, -1, .12f}, {.3f * a, -1, .18f}, {.5f * a, -1, .2f}, {.7f * a, -.9f, .2f}, {.8f * a, -.7f, .15f}, {.8f * a, -.6f, .1f}}; tail_(p, tl);
    p.over = 158 + 9 * a; p.down = 1; p.spineyaw = 10 * a; p.chestyaw = 8 * a; p.neck = -52; p.head = -30 + 4 * b; p.yaw = 10 * a; p.roll = 18 + 8 * b; p.elbow = .3f; p.bell = 60; p.eyes = t < .7f ? 5 : 0; leg_(p, 0, .075f, .265f + .012f * b, .235f, -62 + 8 * b); leg_(p, 1, .075f, .245f - .015f * b, .215f, -62 - 8 * b); leg_(p, 2, .120f, -.20f + .02f * a, .185f, -20, -20); leg_(p, 3, .120f, -.215f - .02f * a, .200f, -20, -20); return p;
}
static Pz leap_(float u, float pitch) {   // in the air: reaching, then gathering to land
    Pz p; const float in = sm_((u - .72f) / .28f), pit = lerpf(12, -12, clampf(u, 0, 1)); p.rear = pitch * 57.3f * .85f; p.hips = pit; p.spine = -6; p.neck = -12; p.head = 12 - pit * .6f - p.rear * .35f; p.ears = .9f; p.elbow = .15f; p.eyes = 2; tail_(p, 8, 5, .10f, u * 9);
    for (int s = 0; s < 2; s++) { const float dx = s ? -.02f : .02f; leg_(p, s, .075f, lerpf(.46f + dx, .36f, in), lerpf(.42f, .20f, in), 18); leg_(p, 2 + s, .090f, lerpf(-.60f - dx, -.22f, in), lerpf(.22f, .16f, in), -50, -50); } return p;
}
static Pz swipe_(float k, bool left) {
    Pz p; k = sm_(k); const float a = lerpf(-1.1f, 1.15f, k); p.hu = -.07f; p.hf = -.02f; p.hips = 16; p.spine = 8; p.chest = 6; p.chestyaw = -14 + 26 * k; p.neck = -10; p.head = -14; p.yaw = 6 - 12 * k; p.ears = 1; p.elbow = .1f; p.eyes = 2; tail_(p, 30, 14, .8f, k * 6); leg_(p, 0, .075f - .30f * sinf(a), .46f + .13f * cosf(a), .56f + .14f * cosf(a) - .12f * k, 55 - 70 * k); leg_(p, 1, .075f, .215f, .100f); leg_(p, 2, .110f, -.30f, .045f); leg_(p, 3, .110f, -.34f, .045f);
    if (!left) { std::swap(p.leg[0], p.leg[1]); std::swap(p.leg[2], p.leg[3]); p.chestyaw = -p.chestyaw; p.yaw = -p.yaw; for (auto &d : p.tail) d[0] = -d[0]; } return p;
}
// ---------------------------------------------------------------- what she's made of
struct Pt_ { V3 p, n; uint8_t b0, b1, w0, w1; }; struct Cr_ { uint16_t i; float u, v; }; static std::vector<Pt_> mP; static std::vector<Cr_> mC; static std::vector<uint16_t> mBase, mEye, mInk; static GLuint mTex[3][2]; static bool mTried = false;   // the picture full size, half and a quarter
static GLuint small_(int w, int h, const uint8_t *px, int D) {   // the same picture smaller, properly averaged: from up here the full one only sparkles. A touch more colour, to stand off the pavement
    const int W = w / D, H = h / D; std::vector<uint8_t> o(W * H * 4); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int s[4] = {0, 0, 0, 0}; for (int j = 0; j < D; j++) for (int i = 0; i < D; i++) { const uint8_t *q = px + ((y * D + j) * w + x * D + i) * 4; for (int c = 0; c < 3; c++) s[c] += q[c] * q[3]; s[3] += q[3]; } uint8_t *d = &o[(y * W + x) * 4]; float f[3]; for (int c = 0; c < 3; c++) f[c] = s[3] ? s[c] / (float)s[3] : 0; const float L = f[0] * .3f + f[1] * .59f + f[2] * .11f; for (int c = 0; c < 3; c++) d[c] = (uint8_t)clampf((L + (f[c] - L) * (D > 2 ? 1.32f : 1.12f)) * (D > 2 ? 1.10f : 1.04f), 0, 255); d[3] = s[3] / (D * D); } return makeTexture(W, H, o.data(), true, false);
}
static bool model() {
    if (mTried) return !mP.empty(); mTried = true; long nb = 0; uint8_t *d = (uint8_t *)plat_load("kirby.bin", &nb); struct Fr { uint8_t *p; ~Fr() { free(p); } } fr{d}; if (!d || nb < 16 || memcmp(d, "KIR1", 4)) return false; const uint8_t *p = d + 4, *e = d + nb; uint16_t h[6]; memcpy(h, p, 12); p += 12; if ((size_t)(e - p) < h[0] * 28u + h[1] * 10u + (h[2] + h[3] + h[4]) * 6u) return false;
    mP.resize(h[0]); for (auto &q : mP) { float f[6]; memcpy(f, p, 24); q.p = {f[0], f[1], f[2]}; q.n = {f[3], f[4], f[5]}; q.b0 = std::min<int>(p[24], NB_ - 1); q.b1 = std::min<int>(p[25], NB_ - 1); q.w0 = p[26]; q.w1 = p[27]; p += 28; } mC.resize(h[1]); for (auto &c : mC) { memcpy(&c.i, p, 2); memcpy(&c.u, p + 2, 4); memcpy(&c.v, p + 6, 4); p += 10; if (c.i >= h[0]) c.i = 0; }
    std::vector<uint16_t> *T[3] = {&mBase, &mEye, &mInk}; for (int k = 0; k < 3; k++) { T[k]->resize(h[2 + k] * 3); memcpy(T[k]->data(), p, h[2 + k] * 6); p += h[2 + k] * 6; for (auto &i : *T[k]) if (i >= h[k == 2 ? 0 : 1]) i = 0; }
    for (int k = 0; k < 2 && e - p >= 4; k++) { uint16_t w[2]; memcpy(w, p, 4); p += 4; if (e - p < w[0] * w[1] * 4) break; mTex[0][k] = makeTexture(w[0], w[1], p, false, false); mTex[1][k] = small_(w[0], w[1], p, 2); mTex[2][k] = small_(w[0], w[1], p, 4); p += w[0] * w[1] * 4; } return true;
}
static bool crowned = false;
static void show(const M4 &M, const Pz &z, int far_, bool wild) {   // far_: 0 right up close, 1 across a room, 2 from the sky
    if (!model()) return; Af W[NB_]; rig_(z, W); static std::vector<V3> P_, N_; const size_t n = mP.size(); P_.resize(n); N_.resize(n); float low = 9;
    for (size_t i = 0; i < n; i++) { const Pt_ &q = mP[i]; V3 a = app(W[q.b0], q.p), m = lin(W[q.b0], q.n); if (q.w1) { const float w = q.w1 / 255.f; a = a * (1 - w) + app(W[q.b1], q.p) * w; m = m * (1 - w) + lin(W[q.b1], q.n) * w; } P_[i] = {a.x, a.z, a.y}; N_[i] = {m.x, m.z, m.y}; if (z.down > 0 && q.b0 != B_HEAD && q.b0 < B_TAIL1) low = std::min(low, a.z); }
    if (z.down > 0) for (auto &v : P_) v.y -= low * z.down;
    static std::vector<LeanVtx> hull; static std::vector<Vtx> v; hull.resize(n); const float fat = far_ == 0 ? 0.012f : far_ == 1 ? 0.018f : 0.030f; for (size_t i = 0; i < n; i++) { const V3 q = P_[i] + N_[i] * fat; hull[i].x = q.x; hull[i].y = q.y; hull[i].z = q.z; hull[i].r = 14; hull[i].g = 8; hull[i].b = 24; hull[i].a = 255; }
    v.resize(mC.size()); for (size_t i = 0; i < v.size(); i++) { const Cr_ &c = mC[i]; const V3 &p = P_[c.i]; const float l = clampf(0.86f + 0.20f * N_[c.i].y, 0.66f, 1.f); const uint8_t k = (uint8_t)(255 * l); v[i] = {p.x, p.y, p.z, c.u, c.v, k, k, k, 255}; }
    { static std::vector<uint8_t> eye; if (eye.size() != mC.size()) { eye.assign(mC.size(), 0); for (auto i : mEye) eye[i] = 1; } const float o = (wild && z.eyes < 3.5f ? 1.f : floorf(z.eyes + .5f)) / 6; for (size_t i = 0; i < v.size(); i++) if (eye[i]) { v[i].u += o; v[i].r = v[i].g = v[i].b = 255; } }
    glPushMatrix(); glMultMatrixf(M.m); glDisable(GL_TEXTURE_2D); glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); drawIndexed(hull.data(), (int)n, mInk.data(), (int)mInk.size()); glCullFace(GL_BACK); glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D); glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 0.5f); glBindTexture(GL_TEXTURE_2D, mTex[far_][0]); drawIndexedTex(v.data(), mBase.data(), (int)mBase.size()); glBindTexture(GL_TEXTURE_2D, mTex[far_][1]); drawIndexedTex(v.data(), mEye.data(), (int)mEye.size()); glDisable(GL_ALPHA_TEST); glDisable(GL_TEXTURE_2D);
    if (story::harness()) {   // what Lionel gave her: a band round the middle, a strap up to the collar and a brass ring for a rope she's never needed
        static VtxVec c; c.clear(); auto P = [&](float a, float f, float k) { const V3 p = app(W[B_CHEST], {cosf(a) * 0.142f * k, f, 0.498f + sinf(a) * 0.146f * k}); return V3{p.x, p.z, p.y}; }; auto S_ = [&](float x, float f, float h) { const V3 p = app(W[B_CHEST], {x, f, h}); return V3{p.x, p.z, p.y}; }; auto quad = [&](V3 a, V3 b, V3 d, V3 e, RGB q) { for (const V3 &p : {a, b, d, a, d, e}) c.push_back({p.x, p.y, p.z, 0, 0, q.r, q.g, q.b, 255}); };
        for (int pass = 0; pass < 2; pass++) { const float f0 = pass ? 0.075f : 0.057f, f1 = pass ? 0.150f : 0.168f, k = pass ? 1.10f : 1.06f; const RGB q = pass ? rgb(255, 98, 36) : rgb(24, 14, 30); for (int i = 0; i < 14; i++) { const float a0 = i * PI / 7, a1 = a0 + PI / 7; quad(P(a0, f0, k), P(a1, f0, k), P(a1, f1, k), P(a0, f1, k), pass && (i & 1) ? rgb(236, 78, 24) : q); } const float w = pass ? 0.024f : 0.042f, u = pass ? 0.018f : 0.010f; quad(S_(-w, 0.12f, 0.650f + u), S_(w, 0.12f, 0.650f + u), S_(w, 0.36f, 0.790f + u), S_(-w, 0.36f, 0.790f + u), q); }
        for (int i = 0; i < 8; i++) { const float a0 = i * PI / 4, a1 = a0 + PI / 4; auto R_ = [&](float a, float r) { return S_(cosf(a) * r, 0.112f + sinf(a) * r, 0.694f); }; quad(R_(a0, 0.018f), R_(a1, 0.018f), R_(a1, 0.040f), R_(a0, 0.040f), rgb(255, 220, 90)); } drawArrays(c.data(), (int)c.size());
    }
    if (crowned) {   // you've done the lot, so she's had herself made queen. Five points between the ears, on whatever her head's doing
        static VtxVec c; c.clear(); const float r = 0.15f, z0 = 0.945f, z1 = 1.035f, z2 = 1.17f, cy = 0.40f; auto P = [&](float a, float h, float k) { const V3 p = app(W[B_HEAD], {cosf(a) * r * k, cy + sinf(a) * r * k * 0.92f, h}); return V3{p.x, p.z, p.y}; }; auto tri = [&](V3 a, V3 b, V3 d, RGB q) { for (const V3 &p : {a, b, d}) c.push_back({p.x, p.y, p.z, 0, 0, q.r, q.g, q.b, 255}); };
        for (int pass = 0; pass < 2; pass++) { const float k = pass ? 1.f : 1.24f, d = pass ? 0 : 0.022f; for (int i = 0; i < 10; i++) { const float a0 = i * PI / 5, a1 = a0 + PI / 5, am = a0 + PI / 10; const RGB q = pass ? (i & 1 ? rgb(255, 214, 70) : rgb(240, 178, 40)) : rgb(24, 14, 30); tri(P(a0, z0 - d, k), P(a1, z0 - d, k), P(a1, z1 + d, k * 1.06f), q); tri(P(a0, z0 - d, k), P(a1, z1 + d, k * 1.06f), P(a0, z1 + d, k * 1.06f), q); if (!(i & 1)) { tri(P(a0, z1 - d, k * 1.06f), P(a1, z1 - d, k * 1.06f), P(am, z2 + d * 2, k * 1.16f), q); if (pass) tri(P(am - 0.10f, z0 + 0.022f, 1.05f), P(am + 0.10f, z0 + 0.022f, 1.05f), P(am, z0 + 0.075f, 1.06f), rgb(226, 50, 84)); } } if (!pass) { glEnable(GL_CULL_FACE); glCullFace(GL_BACK); drawArrays(c.data(), (int)c.size()); glDisable(GL_CULL_FACE); c.clear(); } }
        drawArrays(c.data(), (int)c.size());
    }
    glPopMatrix();
}
