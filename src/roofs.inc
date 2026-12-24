// Life on the rooftops. The camera hangs above the city, so roofs are most of what a player sees: this is where the jokes go.
// Included by world.cpp. Everything reads along the street the building stands on, so it's the right way up as you drive past.
static bool lifeAt(float x0, float z0, float x1, float z1) { return x1 - x0 > 6.4f && z1 - z0 > 7.4f && !paintedRoof(x0, z0, x1, z1) && hash2((int)(x0 * 4), (int)(z0 * 4), 6143) % 100 < (x1 - x0 > 16 && z1 - z0 > 16 ? 100u : 84u); }
// which way traffic runs past a building
static V2 streetWay(const Box &b, uint32_t h) {
    int n = 0; V2 c[4]; for (int k = 0; k < 4; k++) { Face f = boxFace(b, k); if (onStreet(f, f.len / 2)) c[n++] = f.u; }
    V2 u = n ? c[(h >> 3) % n] : (h & 8) ? V2{1, 0} : V2{0, 1}; if (h & 4) { u.x = -u.x; u.z = -u.z; } return u;
}
struct Roof {
    Gen &g; float cx, cz, y; V2 u, r; float W, L; Rng rn;   // a: along r (reading direction), b: along u (up the page); W and L are half sizes
    V3 p(float a, float b, float h) const { return {cx + r.x * a + u.x * b, y + h, cz + r.z * a + u.z * b}; }
    void flat(float a0, float b0, float a1, float b1, float h, RGB c, bool neon = false) { (neon ? g.neon : g.op).quad(p(a0, b0, h), p(a1, b0, h), p(a1, b1, h), p(a0, b1, h), c); }
    void box(float a0, float b0, float h0, float a1, float b1, float h1, RGB c, bool neon = false) { V3 q = p(a0, b0, h0), s = p(a1, b1, h1); (neon ? g.neon : g.op).box(std::min(q.x, s.x), q.y, std::min(q.z, s.z), std::max(q.x, s.x), s.y, std::max(q.z, s.z), c); }
    void cyl(float a, float b, float h, float r0, float r1, float hh, int n, RGB c, bool cap = true) { g.op.cylinder(p(a, b, h), r0, r1, hh, n, c, cap); }
    void disc(float a, float b, float rad, float h, RGB c, int n = 10, bool neon = false) { MeshBuilder &m = neon ? g.neon : g.op; V3 o = p(a, b, h); for (int i = 0; i < n; i++) { float t0 = i * 2 * PI / n, t1 = (i + 1) * 2 * PI / n; m.tri(o, o + V3{cosf(t1) * rad, 0, sinf(t1) * rad}, o + V3{cosf(t0) * rad, 0, sinf(t0) * rad}, c); } }
    void ring(float a, float b, float r0, float r1, float h, RGB c, int n = 12) { V3 o = p(a, b, h); for (int i = 0; i < n; i++) { float t0 = i * 2 * PI / n, t1 = (i + 1) * 2 * PI / n; auto q = [&](float t, float d) { return o + V3{cosf(t) * d, 0, sinf(t) * d}; }; g.op.quad(q(t0, r0), q(t1, r0), q(t1, r1), q(t0, r1), c); } }
    void shade_(float a, float b, float hw, float hl, float h) { V3 o = p(a, b, 0); float w = fabsf(r.x) > 0.5f ? hw : hl, d = fabsf(r.x) > 0.5f ? hl : hw, ox = -h * 0.62f, oz = -h * 0.52f, yy = y + 0.075f; g.op.quad({o.x - w + ox, yy, o.z + d}, {o.x + w, yy, o.z + d}, {o.x + w, yy, o.z - d + oz}, {o.x - w + ox, yy, o.z - d + oz}, rgb(46, 38, 66)); }
    void text(const char *s, float b, float size, RGB c, float most = 0.92f, float h = 0.1f) { ::town::Art A(&g.op, 0, m4id()); size = std::min(size, 2 * W * most / std::max(1.f, ::town::Art::textW(s, 1))); A.text(s, p(0, b - size / 2, h), {r.x, 0, r.z}, {u.x, 0, u.z}, size, c, 1.15f); }
    RGB skin() { static const RGB S[] = {rgb(240, 200, 168), rgb(212, 158, 118), rgb(150, 100, 70), rgb(108, 70, 50), rgb(250, 176, 150)}; return S[rn.i(0, 4)]; }
    RGB hair() { static const RGB S[] = {rgb(40, 30, 34), rgb(110, 66, 40), rgb(232, 196, 110), rgb(196, 70, 50), rgb(236, 120, 180), rgb(210, 208, 214)}; return S[rn.i(0, 5)]; }
    void lying(float a, float b, float h, RGB sk, RGB top, RGB bot) {
        box(a - 0.34f, b - 1.35f, h, a - 0.05f, b - 0.35f, h + 0.24f, sk); box(a + 0.05f, b - 1.35f, h, a + 0.34f, b - 0.35f, h + 0.24f, sk); box(a - 0.38f, b - 0.4f, h, a + 0.38f, b, h + 0.3f, bot); box(a - 0.4f, b, h, a + 0.4f, b + 0.72f, h + 0.32f, top);
        box(a - 0.68f, b - 0.1f, h, a - 0.44f, b + 0.7f, h + 0.2f, sk); box(a + 0.44f, b - 0.1f, h, a + 0.68f, b + 0.7f, h + 0.2f, sk); box(a - 0.24f, b + 0.8f, h, a + 0.24f, b + 1.25f, h + 0.42f, sk); box(a - 0.27f, b + 1.12f, h, a + 0.27f, b + 1.36f, h + 0.46f, hair());
    }
    void standing(float a, float b, float h, RGB top, RGB bot) { shade_(a, b, 0.3f, 0.25f, 1.9f); RGB sk = skin(), hr = hair(); box(a - 0.26f, b - 0.17f, h, a + 0.26f, b + 0.17f, h + 0.85f, bot); box(a - 0.42f, b - 0.22f, h + 0.85f, a + 0.42f, b + 0.22f, h + 1.55f, top); box(a - 0.23f, b - 0.23f, h + 1.6f, a + 0.23f, b + 0.23f, h + 2.02f, sk); box(a - 0.26f, b - 0.26f, h + 1.95f, a + 0.26f, b + 0.26f, h + 2.14f, hr); }
    // the censor: a patch of big soft squares, hovering just above the evidence
    void mosaic(float a, float b, float hw, float hl, float h, RGB sk) { for (int i = 0; i < 4; i++) for (int j = 0; j < 2; j++) { float a0 = a - hw + i * hw / 2, b0 = b - hl + j * hl; flat(a0, b0, a0 + hw / 2, b0 + hl, h, shade(sk, 0.72f + 0.09f * ((i * 5 + j * 3) % 5))); } }
    void umbrella(float a, float b, RGB c0, RGB c1, float rad = 1.7f) { shade_(a, b, rad * 0.8f, rad * 0.8f, 2.2f); cyl(a, b, 0, 0.07f, 0.07f, 2.3f, 4, rgb(230, 226, 216), false); V3 o = p(a, b, 2.9f); for (int i = 0; i < 8; i++) { float t0 = i * PI / 4, t1 = t0 + PI / 4; g.op.tri(o, o + V3{cosf(t1) * rad, -0.8f, sinf(t1) * rad}, o + V3{cosf(t0) * rad, -0.8f, sinf(t0) * rad}, i & 1 ? c0 : c1); } }
    void towel(float a, float b, RGB c0, RGB c1) { flat(a - 0.85f, b - 1.55f, a + 0.85f, b + 1.55f, 0.09f, c0); for (int i = 0; i < 3; i++) flat(a - 0.85f, b - 1.15f + i * 0.95f, a + 0.85f, b - 0.8f + i * 0.95f, 0.11f, c1); }
    void lights(float a0, float b0, float a1, float b1, float h) { for (int k = 0; k < 2; k++) box((k ? a1 : a0) - 0.06f, (k ? b1 : b0) - 0.06f, 0, (k ? a1 : a0) + 0.06f, (k ? b1 : b0) + 0.06f, h, rgb(60, 56, 66)); for (int i = 1; i < 7; i++) { float t = i / 7.f, s = h - sinf(t * PI) * 0.7f, a = lerpf(a0, a1, t), b = lerpf(b0, b1, t); RGB c = NEON[i % 6]; box(a - 0.11f, b - 0.11f, s - 0.2f, a + 0.11f, b + 0.11f, s, c); box(a - 0.16f, b - 0.16f, s - 0.25f, a + 0.16f, b + 0.16f, s + 0.05f, c, true); } }
};
static const char *pickOf(uint32_t h, const char *a, const char *b, const char *c, const char *d) { const char *q[4] = {a, b, c, d}; return q[(h >> 23) & 3]; }
static const char *const SHOUTS[][3] = {   // up to three lines, painted by a tenant with a roller and a grudge
    {"HI,", "SATELLITE", 0}, {"SEND", "NOODLES", 0}, {"NICE ROOF,", "NOSY", 0}, {"THIS ROOF", "$3,100/MO", 0}, {"MARRY ME", "STACY", 0}, {"STACY", "SAID NO", 0}, {"YOU'RE", "ADOPTED", "KEVIN"}, {"WIFI:", "MOIST69", 0},
    {"DO NOT LAND", "HERE AGAIN", 0}, {"PIGEONS", "PAY RENT", "TOO"}, {"LANDLORD", "SMELLS", 0}, {"UR MOM", "WAS HERE", 0}, {"STILL", "CHEAPER", "THAN PARKING"}, {"EAT THE RICH", "GLUTEN FREE", 0}, {"DRONES", "WILL BE", "SPANKED"}, {"HONK IF", "YOU'RE A", "HELICOPTER"},
    {"HELP", "IT'S BOOK CLUB", 0}, {"EYES", "ON THE ROAD", 0}, {"GOD SAW", "THAT", 0}, {"SKY LOUNGE", "NO POORS", 0}, {"CTRL Z", "2020", 0}, {"BIG", "ROOF", "ENERGY"}, {"TOP", "SHELF", 0}, {"CALL ME", "MAYBE NOT", 0}, {"IF LOST", "RETURN TO", "BRUNCH"}, {"NAMASTE", "IN BED", 0}};
#include "roofs2.inc"
static void roofScene(Gen &g, float x0, float z0, float x1, float z1, float top, V2 u, uint32_t h, int k) {
    float hx = (x1 - x0) / 2, hz = (z1 - z0) / 2;
    Roof R = {g, (x0 + x1) / 2, (z0 + z1) / 2, top, u, {-u.z, u.x}, 0, 0, Rng(h | 1)}; bool side = fabsf(u.x) > 0.5f; R.W = side ? hz : hx; R.L = side ? hx : hz; if (k == 31) { tarPatches(R, 4); for (int i = 0; i < 3; i++) pigeon(R, R.rn.r(-R.W * 0.7f, R.W * 0.7f), R.rn.r(-R.L * 0.7f, R.L * 0.7f), 0, h >> i); if (R.W > 2.6f && R.L > 2.6f) { duct(R, -R.W * 0.6f, R.L * 0.4f, R.W * 0.5f, R.L * 0.4f, 0.3f); R.cyl(R.W * 0.5f, R.L * 0.4f, 1.0f, 0.36f, 0.36f, 0.7f, 7, rgb(188, 196, 206), false); R.cyl(R.W * 0.5f, R.L * 0.4f, 1.7f, 0.62f, 0.1f, 0.36f, 7, rgb(224, 116, 60)); } return; } if (k > 3) { R.W = std::min(R.W, 5.6f); R.L = std::min(R.L, 6.4f); } const float W = R.W, L = R.L; Rng &r = R.rn;
    const RGB wood = rgb(176, 122, 74), wh = rgb(246, 244, 236), red = rgb(222, 62, 54), blue = rgb(58, 128, 200), pink = rgb(244, 120, 170), yel = rgb(250, 204, 70), dark = rgb(52, 48, 60); const float sq = std::min(W, L);
    if (sq < 2.6f && k > 3 && k != 6 && k != 8 && k != 16) k = (h & 1) ? 6 : 8;
    if (k >= 20) { if (sq < 2.4f) k = 8; else { roofScene2(R, k, h); return; } }
    switch (k) {
    case 0: case 1: case 2: case 3: {   // a message for whoever's up there
        const char *const *s = SHOUTS[(h >> 14) % (sizeof SHOUTS / sizeof SHOUTS[0])]; int n = s[2] ? 3 : 2; static const RGB INKS[] = {rgb(250, 246, 234), rgb(255, 214, 74), rgb(250, 246, 234), rgb(255, 128, 176), rgb(150, 236, 226)}; RGB c = INKS[(h >> 20) % 5]; float line = std::min(2 * L * 0.84f / n, 4.6f);
        for (int i = 0; i < n; i++) R.text(s[i], (n - 1) * line / 2 - i * line, line * 0.72f, c);
        for (int i = 0; i < 2; i++) { float a = W * (i ? 0.86f : 0.7f), q = -L + 0.5f + i * 0.3f; R.cyl(a, q, 0, 0.24f, 0.24f, 0.4f, 6, wh); R.disc(a, q, 0.2f, 0.42f, c, 6); } R.flat(W * 0.5f, -L + 0.2f, W * 0.62f, -L + 0.9f, 0.09f, c);   // the paint pots
    } break;
    case 4: case 5: {   // the hot tub: a deck, steam, three people and no trunks in sight
        R.flat(-W, -L, W, L, 0.09f, wood); for (float q = -L + 0.7f; q < L; q += 0.9f) R.flat(-W, q, W, q + 0.07f, 0.1f, shade(wood, 0.72f)); float t = std::min(2.5f, sq * 0.62f); R.shade_(0, 0, t, t, 1.1f); R.cyl(0, 0, 0, t, t, 1.05f, 10, shade(wood, 0.8f), false); R.ring(0, 0, t * 0.84f, t * 1.04f, 1.08f, shade(wood, 1.25f), 10); R.disc(0, 0, t * 0.86f, 0.92f, rgb(92, 206, 226)); R.disc(0, 0, t * 0.8f, 0.96f, rgb(40, 120, 150), 10, true);
        for (int i = 0; i < 3; i++) { float a = i * 2.1f + 0.4f, x = cosf(a) * t * 0.55f, z = sinf(a) * t * 0.55f; RGB sk = R.skin(), hr = R.hair(); R.box(x - 0.4f, z - 0.24f, 0.8f, x + 0.4f, z + 0.24f, 1.25f, sk); R.box(x - 0.24f, z - 0.24f, 1.25f, x + 0.24f, z + 0.24f, 1.68f, sk); R.box(x - 0.27f, z - 0.27f, 1.6f, x + 0.27f, z + 0.27f, 1.8f, hr); }
        R.box(-0.22f, -0.16f, 0.94f, 0.22f, 0.24f, 1.2f, yel); R.box(-0.12f, 0.1f, 1.2f, 0.12f, 0.36f, 1.45f, yel);   // the duck has seen things
        for (int i = 0; i < 4; i++) { float a = -W * 0.8f + i * 0.75f, q = -L + 0.7f; R.flat(a, q, a + 0.5f, q + 0.55f, 0.13f, i & 1 ? pink : i ? blue : red); }   // swimwear, not in use
        if (L - t > 1.6f) R.text(pickOf(h, "CLOTHING IS A CHOICE", "NO SPLASHING KEVIN", "PEOPLE SOUP", "ADULT SWIM"), L - 0.75f, 0.8f, wh); R.lights(-W + 0.2f, L - 0.2f, W - 0.2f, L - 0.2f, 2.6f);
    } break;
    case 6: case 7: {   // sunbathers, tastefully censored
        int n = std::min(3, std::max(1, (int)(W * 2 / 2.5f))); for (int i = 0; i < n; i++) { float a = (i - (n - 1) / 2.f) * 2.35f, q = r.r(-0.3f, 0.5f); RGB sk = i == 1 ? rgb(240, 110, 92) : R.skin(); R.towel(a, q, i & 1 ? yel : blue, i & 1 ? pink : wh); R.lying(a, q, 0.12f, sk, sk, sk); R.mosaic(a, q - 0.2f, 0.5f, 0.34f, 0.62f, sk); if (i == 0) R.mosaic(a, q + 0.42f, 0.5f, 0.24f, 0.62f, sk); }
        R.umbrella(std::min(W - 0.9f, n * 1.2f + 0.6f), std::min(L - 1.f, 2.2f), pink, wh, 1.5f); if (L > 3.4f) R.text(pickOf(h, "NUDE TUESDAY", "TAN LINES ARE THEFT", "HOA HATES THIS", "SUNS OUT"), -L + 0.9f, 1.1f, wh); R.box(-W + 0.2f, -1.2f, 0, -W + 1.0f, -0.4f, 0.55f, red); R.box(-W + 0.16f, -1.24f, 0.55f, -W + 1.04f, -0.36f, 0.68f, wh);   // cool box
    } break;
    case 8: {   // washing day
        int n = L > 4 ? 3 : 2; static const RGB C[] = {rgb(246, 244, 236), rgb(222, 62, 54), rgb(58, 128, 200), rgb(250, 204, 70), rgb(140, 200, 120), rgb(244, 120, 170)};
        for (int i = 0; i < n; i++) { float q = (i - (n - 1) / 2.f) * std::min(3.f, 2 * L / n); for (int e = -1; e <= 1; e += 2) R.box(e * (W - 0.3f) - 0.08f, q - 0.08f, 0, e * (W - 0.3f) + 0.08f, q + 0.08f, 2.3f, rgb(90, 84, 92)); R.box(-W + 0.3f, q - 0.03f, 2.2f, W - 0.3f, q + 0.03f, 2.26f, wh); R.flat(-W + 0.4f, q + 0.9f, W - 0.4f, q + 1.4f, 0.08f, rgb(60, 52, 70));
            for (float a = -W + 0.7f; a < W - 1.5f;) { RGB c = C[r.i(0, 5)]; int t = r.i(0, 3); float w = t == 0 ? 1.7f : 0.9f, dr = 0.95f; auto hang = [&](float a0, float a1, float v0, float v1, RGB cc, float o = 0) { V3 A = R.p(a0, q - v1 * dr - o, 2.22f - v1 * 0.8f + o), B = R.p(a1, q - v1 * dr - o, 2.22f - v1 * 0.8f + o), D = R.p(a0, q - v0 * dr - o, 2.22f - v0 * 0.8f + o), E = R.p(a1, q - v0 * dr - o, 2.22f - v0 * 0.8f + o); g.op.quad(A, B, E, D, cc); g.op.quad(B, A, D, E, shade(cc, 0.6f)); };
                if (t == 0) { hang(a, a + w, 0, 1.0f, wh); for (int s = 0; s < 3; s++) hang(a + 0.2f + s * 0.5f, a + 0.45f + s * 0.5f, 0.25f + (s & 1) * 0.35f, 0.5f + (s & 1) * 0.35f, red, 0.04f); hang(a + 0.72f, a + 0.98f, 0.72f, 1.02f, shade(wh, 0.72f), 0.05f); }   // heart boxers, enormous
                else if (t == 1) { hang(a, a + 0.36f, 0, 0.5f, c); hang(a + 0.5f, a + 0.86f, 0, 0.5f, c); hang(a + 0.3f, a + 0.56f, 0, 0.14f, c); }   // somebody's top half
                else { hang(a, a + w, 0, 0.34f, c); hang(a + 0.18f, a + w - 0.18f, 0.3f, 0.95f, c); } a += w + 0.35f; } }
    } break;
    case 9: case 10: {   // a rave at any hour: a lit floor, a booth, two people who won't go home
        float s = std::min(sq * 0.62f, 3.f); static const RGB F[] = {rgb(238, 74, 160), rgb(70, 210, 232), rgb(250, 206, 70), rgb(130, 96, 232)}; R.box(-s - 0.15f, -s - 0.15f, 0, s + 0.15f, s + 0.15f, 0.16f, dark);
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) { float a = -s + i * s / 2, q = -s + j * s / 2; RGB c = F[(i * 3 + j * 2 + (h >> 25)) & 3]; R.flat(a + 0.06f, q + 0.06f, a + s / 2 - 0.06f, q + s / 2 - 0.06f, 0.18f, c); R.flat(a + 0.06f, q + 0.06f, a + s / 2 - 0.06f, q + s / 2 - 0.06f, 0.2f, shade(c, 0.8f), true); }
        R.standing(-s * 0.4f, 0.2f, 0.18f, pink, dark); R.standing(s * 0.45f, -s * 0.3f, 0.18f, wh, blue); if (L - s > 1.3f) { float q = s + 0.75f; R.shade_(0, q, 1.3f, 0.4f, 1.1f); R.box(-1.3f, q - 0.35f, 0, 1.3f, q + 0.35f, 1.1f, dark); R.disc(-0.7f, q, 0.3f, 1.13f, rgb(26, 24, 30), 8); R.disc(0.7f, q, 0.3f, 1.13f, rgb(26, 24, 30), 8); for (int e = -1; e <= 1; e += 2) R.box(e * 1.9f - 0.35f, q - 0.35f, 0, e * 1.9f + 0.35f, q + 0.35f, 1.7f, rgb(34, 32, 40)); }
        R.lights(-W + 0.2f, -L + 0.2f, W - 0.2f, -L + 0.2f, 2.8f);
    } break;
    case 11: {   // the pool, and the flamingo that owns it
        float a = W * 0.74f, q = std::min(L * 0.62f, 4.f); R.flat(-W, -L, W, L, 0.09f, rgb(226, 212, 186)); R.flat(-a - 0.25f, -q - 0.25f, a + 0.25f, q + 0.25f, 0.12f, wh); R.flat(-a, -q, a, q, 0.15f, rgb(48, 178, 214)); R.flat(-a + 0.4f, -q + 0.4f, a - 0.4f, q - 0.4f, 0.17f, rgb(84, 208, 232)); R.flat(-a, -q, a, q, 0.19f, rgb(26, 84, 104), true);
        R.ring(0.2f, 0.3f, 0.5f, 1.05f, 0.34f, pink, 10); R.box(0.1f, 1.2f, 0.3f, 0.36f, 1.46f, 1.5f, pink); R.box(0.04f, 1.2f, 1.4f, 0.42f, 1.9f, 1.72f, pink); R.box(0.1f, 1.9f, 1.42f, 0.36f, 2.2f, 1.62f, yel); RGB sk = R.skin(); R.lying(-a * 0.5f, -0.5f, 0.2f, sk, sk, red);
        if (L - q > 1.2f) for (int e = -1; e <= 1; e += 2) { R.box(e * W * 0.55f - 0.4f, -L + 0.3f, 0.1f, e * W * 0.55f + 0.4f, -q - 0.45f, 0.4f, e < 0 ? red : blue); }
    } break;
    case 12: case 13: {   // "tomatoes"
        float a = W * 0.86f, q = L * 0.72f; RGB gl = rgb(196, 226, 214); R.shade_(0, 0, a, q, 1.8f); int n = std::max(2, (int)(q * 2 / 1.6f)); for (int i = 0; i < n; i++) for (int j = -1; j <= 1; j++) { float x = j * a * 0.58f, z = -q + (i + 0.5f) * 2 * q / n; R.cyl(x, z, 0.1f, 0.62f, 0.05f, 1.25f, 5, (i + j) & 1 ? rgb(70, 170, 70) : rgb(50, 142, 60), false); }
        for (int e = -1; e <= 1; e += 2) { R.box(e * a - 0.08f, -q, 0, e * a + 0.08f, q, 1.7f, gl); R.box(-a, e * q - 0.08f, 0, a, e * q + 0.08f, 1.7f, gl); } for (int i = 0; i <= 3; i++) { float z = -q + i * 2 * q / 3; R.box(-a, z - 0.06f, 1.7f, a, z + 0.06f, 1.8f, wh); } for (int j = -1; j <= 1; j++) R.box(j * a * 0.58f - 0.12f, -q + 0.2f, 1.72f, j * a * 0.58f + 0.12f, q - 0.2f, 1.86f, rgb(214, 130, 250));
        R.flat(-a, -q, a, q, 1.75f, rgb(120, 40, 170), true); g.glows.push_back({R.p(0, 0, 0.3f), rgb(190, 80, 255), 7}); if (L - q > 0.9f) R.text(pickOf(h, "TOMATOES", "OREGANO", "SALAD STUFF", "MEDICINAL BASIL"), -L + (L - q) / 2, 1.0f, wh);
    } break;
    case 14: {   // half a court
        RGB court = rgb(196, 98, 62); R.flat(-W, -L, W, L, 0.09f, court); auto ln = [&](float a0, float b0, float a1, float b1) { R.flat(a0, b0, a1, b1, 0.11f, wh); }; float t = 0.12f; ln(-W, -L, W, -L + t); ln(-W, L - t, W, L); ln(-W, -L, -W + t, L); ln(W - t, -L, W, L); float kw = W * 0.36f; R.flat(-kw, L - std::min(4.6f, L), kw, L - t, 0.105f, rgb(66, 104, 160)); R.ring(0, L - std::min(4.6f, L), kw - 0.12f, kw, 0.115f, wh); R.ring(0, -L * 0.1f, W * 0.8f, W * 0.8f + 0.12f, 0.112f, wh, 14);
        R.shade_(0, L - 0.4f, 0.9f, 0.1f, 2.8f); R.box(-0.08f, L - 0.3f, 0, 0.08f, L - 0.14f, 2.6f, rgb(70, 66, 76)); R.box(-0.95f, L - 0.42f, 2.1f, 0.95f, L - 0.3f, 3.2f, wh); R.ring(0, L - 0.85f, 0.32f, 0.42f, 2.4f, rgb(255, 110, 40), 8); R.cyl(W * 0.4f, -L * 0.3f, 0.05f, 0.2f, 0.26f, 0.4f, 6, rgb(230, 120, 40)); R.standing(-W * 0.3f, -L * 0.2f, 0.1f, yel, dark);
    } break;
    case 15: {   // a studio apartment
        for (int i = 0; i < (W > 4 ? 2 : 1); i++) { float a = (W > 4 ? (i * 2 - 1) * W * 0.45f : 0), q = L * 0.2f; RGB c = i ? rgb(70, 150, 90) : rgb(240, 130, 50); R.shade_(a, q, 1.3f, 1.5f, 1.5f); V3 A = R.p(a - 1.4f, q - 1.6f, 0.06f), B = R.p(a + 1.4f, q - 1.6f, 0.06f), C = R.p(a + 1.4f, q + 1.6f, 0.06f), D = R.p(a - 1.4f, q + 1.6f, 0.06f), E = R.p(a, q - 1.6f, 1.8f), F = R.p(a, q + 1.6f, 1.8f); g.op.quad(A, E, F, D, shade(c, 0.86f)); g.op.quad(E, B, C, F, shade(c, 1.12f)); g.op.quad(D, F, E, A, shade(c, 0.8f)); g.op.quad(F, C, B, E, c); g.op.tri(A, B, E, dark); g.op.tri(C, D, F, c); }
        R.text("STUDIO", -L * 0.42f, 1.5f, wh); R.text("$2,900 NO PETS", -L * 0.42f - 1.7f, 1.0f, yel); R.box(W - 1.3f, L - 1.2f, 0, W - 0.5f, L - 0.4f, 0.7f, rgb(120, 116, 126)); R.disc(W - 0.9f, L - 0.8f, 0.3f, 0.73f, rgb(255, 130, 50), 6, true);
    } break;
    case 16: {   // pigeon head office
        R.shade_(0, L * 0.45f, 1.7f, 0.9f, 1.6f); R.box(-1.7f, L * 0.45f - 0.8f, 0.3f, 1.7f, L * 0.45f + 0.8f, 1.7f, rgb(110, 150, 170)); R.box(-1.9f, L * 0.45f - 1.0f, 1.7f, 1.9f, L * 0.45f + 1.0f, 1.86f, rgb(200, 84, 60)); for (int i = 0; i < 4; i++) R.box(-1.45f + i * 0.8f, L * 0.45f - 0.86f, 0.7f, -0.95f + i * 0.8f, L * 0.45f - 0.8f, 1.2f, dark);
        for (int i = 0; i < 11; i++) { float a = r.r(-W + 0.6f, W - 0.6f), q = r.r(-L + 0.6f, L * 0.2f); R.cyl(a, q, 0.08f, 0.3f, 0.08f, 0.34f, 4, i % 4 ? rgb(142, 146, 164) : wh, false); R.cyl(a + 0.2f, q, 0.3f, 0.13f, 0.1f, 0.2f, 4, rgb(80, 96, 110)); if (i < 7) R.disc(r.r(-W + 0.5f, W - 0.5f), r.r(-L + 0.5f, L - 0.5f), r.r(0.14f, 0.34f), 0.09f, wh, 5); }
        if (W > 3.4f) R.text(pickOf(h, "COO WORKING", "BIRDS OF A FEATHER", "PIGEON CO-OP", "RENT CONTROLLED"), -L + 1.1f, 1.2f, dark);
    } break;
    case 17: {   // downward dog, upward rent
        static const RGB M[] = {rgb(150, 110, 210), rgb(80, 190, 170), rgb(240, 140, 90), rgb(90, 150, 220)}; int na = std::max(1, std::min(3, (int)(W / 1.15f))), nb = std::max(1, std::min(3, (int)(L / 1.6f))); for (int i = 0; i < na; i++) for (int j = 0; j < nb; j++) { float a = (i - (na - 1) / 2.f) * 2.2f, q = (j - (nb - 1) / 2.f) * 3.1f; R.flat(a - 0.6f, q - 1.3f, a + 0.6f, q + 1.3f, 0.1f, M[(i + j * 2) & 3]); if ((i * 2 + j) % 3 == 2) continue;
            RGB sk = R.skin(), t = M[(i * 3 + j + 1) & 3]; auto limb = [&](float q0, float h0, float q1, float h1, float w, RGB c) { V3 A = R.p(a - w, q0, h0), B = R.p(a + w, q0, h0), C = R.p(a + w, q1, h1), D = R.p(a - w, q1, h1); g.op.quad(A, B, C, D, c); g.op.quad(B, A, D, C, shade(c, 0.7f)); }; limb(-0.95f, 0.12f, -0.1f, 1.35f, 0.3f, dark); limb(-0.1f, 1.35f, 0.75f, 0.4f, 0.34f, t); limb(0.75f, 0.45f, 1.1f, 0.12f, 0.36f, sk); R.box(a - 0.34f, q - 0.28f, 1.05f, a + 0.34f, q + 0.12f, 1.45f, dark); R.box(a - 0.2f, q + 0.55f, 0.16f, a + 0.2f, q + 0.9f, 0.5f, R.hair()); }
        (void)0;
    } break;
    case 18: {   // date night: rose petals, candles, an answer
        float t = std::min(sq * 0.8f, 3.6f); for (int i = 0; i < 26; i++) { float a = i * 2 * PI / 26, x = 16 * powf(sinf(a), 3) / 17 * t, z = (13 * cosf(a) - 5 * cosf(2 * a) - 2 * cosf(3 * a) - cosf(4 * a)) / 17 * t; R.disc(x, z, 0.26f, 0.1f, i & 1 ? red : pink, 5); if (i % 4 == 0) { R.box(x - 0.09f, z - 0.09f, 0.1f, x + 0.09f, z + 0.09f, 0.45f, wh); R.box(x - 0.14f, z - 0.14f, 0.45f, x + 0.14f, z + 0.14f, 0.75f, rgb(255, 170, 60), true); } }
        R.shade_(0, 0, 0.5f, 0.5f, 0.9f); R.cyl(0, 0, 0, 0.12f, 0.12f, 0.85f, 5, dark, false); R.disc(0, 0, 0.62f, 0.9f, wh, 8); R.box(-0.08f, -0.08f, 0.9f, 0.08f, 0.08f, 1.4f, rgb(60, 110, 70)); for (int e = -1; e <= 1; e += 2) R.box(e * 1.1f - 0.26f, -0.26f, 0, e * 1.1f + 0.26f, 0.26f, 0.55f, wood); R.text((h >> 21) & 1 ? "SHE SAID MAYBE" : "IT'S NOT YOU", -L + 0.9f, 1.2f, wh);
    } break;
    default: {   // detectives were here, then lunch happened
        auto out = [&](float a0, float b0, float a1, float b1) { float dx = a1 - a0, dz = b1 - b0, l = sqrtf(dx * dx + dz * dz), nx = -dz / l * 0.07f, nz = dx / l * 0.07f; g.op.quad(R.p(a0 - nx, b0 - nz, 0.1f), R.p(a1 - nx, b1 - nz, 0.1f), R.p(a1 + nx, b1 + nz, 0.1f), R.p(a0 + nx, b0 + nz, 0.1f), wh); };
        static const float O[][2] = {{-0.2f, 1.0f}, {-0.5f, 0.9f}, {-1.3f, 1.3f}, {-1.4f, 1.0f}, {-0.55f, 0.4f}, {-0.5f, -0.4f}, {-0.9f, -1.5f}, {-0.5f, -1.6f}, {0, -0.6f}, {0.5f, -1.6f}, {0.9f, -1.4f}, {0.5f, -0.3f}, {0.55f, 0.4f}, {1.4f, -0.1f}, {1.5f, 0.2f}, {0.5f, 0.95f}, {0.2f, 1.0f}, {0.32f, 1.5f}, {0, 1.75f}, {-0.32f, 1.5f}}; const int n = 20; float s = std::min(1.35f, sq / 2.1f); for (int i = 0; i < n; i++) out(O[i][0] * s, O[i][1] * s, O[(i + 1) % n][0] * s, O[(i + 1) % n][1] * s);
        for (int e = 0; e < 4; e++) { float a0 = e == 1 || e == 2 ? W - 0.4f : -W + 0.4f, b0 = e > 1 ? L - 0.4f : -L + 0.4f, a1 = e == 0 || e == 1 ? W - 0.4f : -W + 0.4f, b1 = e == 1 || e == 2 ? L - 0.4f : -L + 0.4f; R.box(a0 - 0.08f, b0 - 0.08f, 0, a0 + 0.08f, b0 + 0.08f, 1.2f, dark); R.box(std::min(a0, a1) - 0.09f, std::min(b0, b1) - 0.09f, 0.9f, std::max(a0, a1) + 0.09f, std::max(b0, b1) + 0.09f, 1.08f, yel); }
        for (int i = 0; i < 3; i++) { float a = (i - 1) * W * 0.5f, q = -L * 0.55f + (i & 1) * 0.6f; R.box(a - 0.22f, q - 0.16f, 0.06f, a + 0.22f, q + 0.16f, 0.55f, yel); } R.disc(W * 0.5f, L * 0.45f, 0.42f, 0.12f, wh, 8); R.disc(W * 0.5f, L * 0.45f, 0.26f, 0.14f, rgb(236, 170, 60), 6);   // evidence, or a doughnut
    } }
}
// a roof gets one scene; a big one is shared out between the neighbours, who don't get on
static void roofFill(Gen &g, float x0, float z0, float x1, float z1, float top, V2 u, uint32_t h) {
    float w = x1 - x0, d = z1 - z0; const float CS = w * d > 700 ? 12.5f : 11.f; int k = (h >> 9) % 31, nx = std::max(1, std::min(5, (int)(w / CS + 0.35f))), nz = std::max(1, std::min(5, (int)(d / CS + 0.35f))); if (k < 4 && nx * nz <= 4) nx = nz = 1;   // a message likes the whole roof
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) {
        int q = j * nx + i; uint32_t hh = q ? h * 2654435761u + q * 40503u : h; float a0 = x0 + w * i / nx, c0 = z0 + d * j / nz, a1 = x0 + w * (i + 1) / nx, c1 = z0 + d * (j + 1) / nz, m = 0.35f; int kk = (k + q * (7 + (int)((h >> 25) & 3) * 2)) % 31; if (nx * nz > 6 && (hh >> 13) % 5 < 2) kk = 31;   // the odd plot nobody's claimed
        roofScene(g, a0 + (i ? m : 0), c0 + (j ? m : 0), a1 - (i + 1 < nx ? m : 0), c1 - (j + 1 < nz ? m : 0), top, u, hh, kk);
        if (i) g.op.box(a0 - 0.09f, top, c0, a0 + 0.09f, top + 0.5f, c1, rgb(120, 104, 96)); if (j) g.op.box(a0, top, c0 - 0.09f, a1, top + 0.5f, c0 + 0.09f, rgb(120, 104, 96)); }
}
static bool roofLife(Gen &g, const Box &b) {
    if (!lifeAt(b.x0, b.z0, b.x1, b.z1)) return false; uint32_t h = hash2((int)(b.x0 * 4), (int)(b.z0 * 4), 9973);
    roofFill(g, b.x0 + 1.1f, b.z0 + 1.1f, b.x1 - 1.1f, b.z1 - 1.1f, b.top, streetWay(b, h), h); return true;
}
// a billboard takes the middle of the roof; the ends are still for rent
static void roofEnds(Gen &g, const Box &b, const Box &sign) {
    uint32_t h = hash2((int)(b.x0 * 4), (int)(b.z0 * 4), 9974); V2 u = streetWay(b, h); float x0 = b.x0 + 1.1f, z0 = b.z0 + 1.1f, x1 = b.x1 - 1.1f, z1 = b.z1 - 1.1f, ex = std::min(sign.x0 - x0, x1 - sign.x1), ez = std::min(sign.z0 - z0, z1 - sign.z1);
    if (ex >= ez) { if (sign.x0 - x0 > 5.5f) roofFill(g, x0, z0, sign.x0 - 0.4f, z1, b.top, u, h); if (x1 - sign.x1 > 5.5f) roofFill(g, sign.x1 + 0.4f, z0, x1, z1, b.top, u, h * 31 + 7); if (ez > 7) { roofFill(g, sign.x0, z0, sign.x1, sign.z0 - 0.4f, b.top, u, h * 17 + 3); roofFill(g, sign.x0, sign.z1 + 0.4f, sign.x1, z1, b.top, u, h * 13 + 5); } }
    else { if (sign.z0 - z0 > 5.5f) roofFill(g, x0, z0, x1, sign.z0 - 0.4f, b.top, u, h); if (z1 - sign.z1 > 5.5f) roofFill(g, x0, sign.z1 + 0.4f, x1, z1, b.top, u, h * 31 + 7); if (ex > 7) { roofFill(g, x0, sign.z0, sign.x0 - 0.4f, sign.z1, b.top, u, h * 17 + 3); roofFill(g, sign.x1 + 0.4f, sign.z0, x1, sign.z1, b.top, u, h * 13 + 5); } }
}
