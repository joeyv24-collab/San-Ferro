// Paint on the ground: what the city writes on its own roads and pavements. The camera looks down, so this is the biggest canvas there is.
// Included by world.cpp. Lane words face whoever is driving at them; everything hugs the slope.
static bool allCells(float x0, float z0, float x1, float z1, uint8_t want) { for (int cz = (int)(z0 / CELL); cz <= (int)(z1 / CELL); cz++) for (int cx = (int)(x0 / CELL); cx <= (int)(x1 / CELL); cx++) if (cx < 0 || cz < 0 || cx >= NC || cz >= NC || C(cx, cz) != want || over[cz * NC + cx]) return false; return true; }
static void groundText(Gen &g, const char *s, float x, float z, V2 u, float size, RGB col, float lift = 0.09f, float th = 1.05f) {   // centred on x, z; u: up the page
    typedef ::town::Art T; V2 r = {-u.z, u.x}; float k = size / 6, at = -T::textW(s, size) / 2;
    auto P = [&](float a, float b) { float px = x + r.x * a + u.x * b, pz = z + r.z * a + u.z * b; return V3{px, height(px, pz) + lift, pz}; };
    for (; *s; s++) {
        const char *q = T::glyph(*s);
        while (*q) { float px = -1, py = 0;
            for (; *q && *q != ' ' && q[1]; q += 2) { float qx = q[0] - '0', qy = q[1] - '0';
                if (px >= 0) { float dx = qx - px, dy = qy - py, l = sqrtf(dx * dx + dy * dy); if (l < 0.01f) { dx = 1; dy = 0; l = 1; } dx /= l; dy /= l; float e = th * 0.42f, nx = -dy * th / 2, ny = dx * th / 2, ax = px - dx * e, ay = py - dy * e, bx = qx + dx * e, by = qy + dy * e;
                    auto W = [&](float a, float b) { return P(at + a * k, (b - 3) * k); }; g.op.quad(W(ax - nx, ay - ny), W(bx - nx, by - ny), W(bx + nx, by + ny), W(ax + nx, ay + ny), col, 254); }
                px = qx; py = qy; }
            while (*q == ' ') q++; }
        at += T::adv(*s) * k;
    }
}
static void groundLines(Gen &g, const char *const *s, int n, float x, float z, V2 u, float wide, float size, RGB col) {
    float gap = 0; for (int i = 0; i < n; i++) gap = std::max(gap, std::min(size, wide / ::town::Art::textW(s[i], 1))); gap = std::min(gap, size) * 1.45f;
    for (int i = 0; i < n; i++) { float b = ((n - 1) / 2.f - i) * gap; groundText(g, s[i], x + u.x * b, z + u.z * b, u, std::min(size, wide / ::town::Art::textW(s[i], 1)), col); }
}
static const char *const LANE[][3] = {
    {"STOP", "ISH", 0}, {"SLOW DOWN", "HOTSTUFF", 0}, {"BUS LANE", "NO BUS", 0}, {"BIKE LANE", "GOOD LUCK", 0}, {"POTHOLE", "HISTORIC", 0}, {"YIELD", "TO TECH", 0}, {"MERGE", "OR DON'T", 0}, {"LANE ENDS", "LIKE WE DID", 0}, {"KEEP", "RIGHT-ISH", 0},
    {"NO U TURNS", "YOU COWARD", 0}, {"HONK", "IF SINGLE", 0}, {"TOW ZONE", "ALWAYS", 0}, {"SPEED HUMP", "HEHE", 0}, {"BUMP", "AND GRIND", 0}, {"EXIT ONLY", "THAT'S WHAT", "SHE SAID"}, {"LOADING...", 0, 0}, {"FAST LANE", "$14", 0}, {"NO PARKING", "EVER AGAIN", 0},
    {"WET PAINT", "STILL WET", 0}, {"PED XING", "PROBABLY", 0}, {"SIGNAL", "YOU ANIMAL", 0}, {"PHONE", "DOWN", "KEVIN"}, {"SPEED LIMIT", "69", "NICE"}, {"NO PANTS", "ZONE", 0}, {"HILL", "SORRY", 0}, {"CAMERA", "SUCK IT IN", 0}, {"BACK IT UP", 0, 0}, {"SLIPPERY", "WHEN", "FLIRTING"},
    {"CARPOOL", "2 OR MORE", "EXES"}, {"THIS LANE", "FOR SALE", 0}, {"SCOOTERS", "YIELD", "NEVER"}, {"PULL OUT", "SLOWLY", 0}, {"DEAD END", "LIKE MY JOB", 0}, {"TURN ONS:", "SIGNALS", 0}};
static const char *const CHALK[][3] = {
    {"NOT A", "TOILET", 0}, {"SLOW WALKERS", "KEEP LEFT", 0}, {"TIP YOUR", "DEALER", 0}, {"YOU ARE", "HERE", "SOMEHOW"}, {"FREE HUGS", "$5", 0}, {"SMILE", "9 CAMERAS", 0}, {"WATCH", "YOUR STEP", "EW"}, {"SPIT", "ZONE", 0}, {"CURB YOUR", "DOG", "AND KEVIN"},
    {"KISS", "HERE", "AT OWN RISK"}, {"STAND HERE", "IF BROKE", 0}, {"LOST:", "MY 401K", 0}, {"PSST", "LOOK UP", 0}, {"GUM", "MUSEUM", 0}, {"DANCE", "LIKE HR IS", "WATCHING"}, {"BRUNCH", "2 HR WAIT", 0}, {"LEMONADE", "$14", 0}, {"MIND", "THE POOP", 0}};
// big round paintings in the middle of a crossing
static void mural(Gen &g, float cx, float cz, int kind, uint32_t h) {
    auto V = [&](float a, float r, float o) { float x = cx + cosf(a) * r, z = cz + sinf(a) * r; return V3{x, height(x, z) + 0.055f + o, z}; };
    auto arc = [&](float r0, float r1, float a0, float a1, int n, RGB c, float o = 0) { for (int i = 0; i < n; i++) { float t0 = lerpf(a0, a1, i / (float)n), t1 = lerpf(a0, a1, (i + 1) / (float)n); g.op.quad(V(t1, r0, o), V(t0, r0, o), V(t0, r1, o), V(t1, r1, o), c); } };
    auto dot = [&](float a, float r, float s, RGB c, float o, int n = 6) { float x = cx + cosf(a) * r, z = cz + sinf(a) * r; auto q = [&](float t) { float X = x + cosf(t) * s, Z = z + sinf(t) * s; return V3{X, height(X, Z) + 0.055f + o, Z}; }; V3 m = {x, height(x, z) + 0.055f + o, z}; for (int i = 0; i < n; i++) g.op.tri(m, q((i + 1) * 2 * PI / n), q(i * 2 * PI / n), c); };
    const float T = 2 * PI, R = 7; const RGB wh = rgb(240, 236, 222), blk = rgb(40, 36, 46);
    switch (kind) {
    case 0: {   // doughnut
        arc(2.0f, R, 0, T, 18, rgb(206, 146, 88)); arc(2.5f, R - 0.6f, 0, T, 18, rgb(242, 128, 172), 0.012f); static const RGB S[] = {rgb(255, 240, 120), rgb(120, 220, 240), rgb(255, 255, 255), rgb(150, 230, 130)}; Rng r(h | 1); for (int i = 0; i < 26; i++) { float a = r.r(0, T), d = r.r(3.1f, 5.9f), b = r.r(0, PI), x = cx + cosf(a) * d, z = cz + sinf(a) * d, ux = cosf(b) * 0.42f, uz = sinf(b) * 0.42f, vx = -sinf(b) * 0.12f, vz = cosf(b) * 0.12f; auto q = [&](float i2, float j) { float X = x + ux * i2 + vx * j, Z = z + uz * i2 + vz * j; return V3{X, height(X, Z) + 0.09f, Z}; }; g.op.quad(q(-1, 1), q(1, 1), q(1, -1), q(-1, -1), S[i & 3]); } } break;
    case 1: {   // pizza, one slice gone
        arc(0, R, 0.4f, T - 0.4f, 16, rgb(246, 200, 92)); arc(R - 0.9f, R, 0.4f, T - 0.4f, 16, rgb(196, 130, 66), 0.012f); for (int i = 0; i < 9; i++) dot(0.75f + i * 0.62f, i & 1 ? 2.6f : 4.8f, 0.72f, rgb(206, 62, 48), 0.02f, 7); for (int i = 1; i < 7; i++) arc(0.4f, R, 0.4f + i * 0.783f - 0.012f, 0.4f + i * 0.783f + 0.012f, 1, rgb(170, 110, 50), 0.016f); } break;
    case 2: {   // an eye, which follows you home
        for (int i = 0; i < 16; i++) { float a0 = i * T / 16, a1 = (i + 1) * T / 16; auto q = [&](float a) { float X = cx + cosf(a) * R, Z = cz + sinf(a) * R * 0.55f; return V3{X, height(X, Z) + 0.06f, Z}; }; g.op.tri({cx, height(cx, cz) + 0.06f, cz}, q(a1), q(a0), wh); } arc(0, 3.3f, 0, T, 14, rgb(70, 170, 150), 0.015f); arc(0, 1.7f, 0, T, 10, blk, 0.03f); dot(-0.9f, 1.3f, 0.6f, wh, 0.045f); } break;
    case 3: {   // sunflower
        for (int i = 0; i < 14; i++) { float a = i * T / 14; g.op.quad(V(a + 0.2f, 3, 0), V(a - 0.2f, 3, 0), V(a - 0.13f, 5.6f, 0), V(a + 0.13f, 5.6f, 0), i & 1 ? rgb(250, 190, 40) : rgb(244, 164, 36)); g.op.tri(V(a + 0.13f, 5.6f, 0), V(a - 0.13f, 5.6f, 0), V(a, R, 0), i & 1 ? rgb(250, 190, 40) : rgb(244, 164, 36)); } arc(0, 3.2f, 0, T, 12, rgb(110, 68, 40), 0.012f); for (int i = 0; i < 8; i++) dot(i * T / 8, 1.9f, 0.3f, rgb(180, 120, 60), 0.03f, 5); } break;
    case 4: {   // a face that has seen the rent
        arc(0, R, 0, T, 18, rgb(250, 212, 60)); arc(R - 0.45f, R, 0, T, 18, blk, 0.012f); for (int e = -1; e <= 1; e += 2) for (int k = -1; k <= 1; k += 2) { float x = cx + e * 2.4f, z = cz - 1.7f; auto q = [&](float a, float b) { float X = x + a * 0.8f - b * 0.2f * k, Z = z + a * 0.8f * k + b * 0.2f; return V3{X, height(X, Z) + 0.08f, Z}; }; g.op.quad(q(-1, 1), q(1, 1), q(1, -1), q(-1, -1), blk); } arc(3.4f, 4.0f, 0.5f, PI - 0.5f, 8, blk, 0.02f); arc(1.2f, 3.4f, 1.0f, 1.45f, 2, rgb(240, 110, 130), 0.022f); } break;
    case 5: {   // a record, slightly warped
        arc(1.8f, R, 0, T, 20, rgb(48, 44, 56)); for (float r : {3.f, 4.2f, 5.4f, 6.4f}) arc(r, r + 0.12f, 0, T, 16, rgb(96, 92, 108), 0.012f); arc(0.4f, 2.2f, 0, T, 12, rgb(236, 96, 60), 0.012f); arc(1.3f, 1.5f, 0, T, 10, wh, 0.024f); arc(3, 6.6f, 0.5f, 0.72f, 1, rgb(110, 106, 124), 0.024f); arc(3, 6.6f, 3.64f, 3.86f, 1, rgb(110, 106, 124), 0.024f); } break;
    case 6: {   // a wheel of fortune, for deciding whose turn it is
        for (int i = 0; i < 16; i++) arc(2.2f, R - 0.7f, i * T / 16, (i + 1) * T / 16, 1, i == 0 ? rgb(60, 160, 90) : i & 1 ? rgb(200, 52, 48) : blk); arc(R - 0.7f, R, 0, T, 16, rgb(176, 122, 60)); arc(0, 2.2f, 0, T, 10, rgb(226, 184, 90)); dot(0.6f, 3.4f, 0.4f, wh, 0.02f); } break;
    default: {   // a peach. it's a peach.
        for (int e = -1; e <= 1; e += 2) dot(e < 0 ? PI : 0, 2.3f, 4.1f, rgb(250, 156, 110), e < 0 ? 0 : 0.008f, 14); arc(0, 5.2f, PI / 2 - 0.05f, PI / 2 + 0.05f, 3, rgb(206, 96, 70), 0.025f); dot(-PI / 2, 0.8f, 2.4f, rgb(252, 176, 124), 0.016f, 10); arc(0, 2.4f, -PI / 2 - 0.05f, -PI / 2 + 0.05f, 2, rgb(206, 96, 70), 0.03f); for (int e = -1; e <= 1; e += 2) g.op.tri(V(-PI / 2, 2.9f, 0.03f), V(-PI / 2 + e * 0.55f + 0.18f, 5.4f, 0.03f), V(-PI / 2 + e * 0.55f - 0.18f, 5.6f, 0.03f), rgb(90, 170, 80)); } }
}
static void streetPaint(Gen &g, int bx, int bz) {
    const float X = bx * (float)BLOCK, Z = bz * (float)BLOCK; const RGB wh = rgb(232, 227, 212); const int NL = sizeof LANE / sizeof LANE[0], NCK = sizeof CHALK / sizeof CHALK[0];
    static const RGB CH[] = {rgb(250, 240, 220), rgb(255, 190, 210), rgb(180, 230, 250), rgb(255, 236, 150)};
    for (int vert = 0; vert < 2; vert++) for (int way = 0; way < 2; way++) {   // both lanes of the street to the west of this block, and of the one to its north
        uint32_t h = hash2(bx * 4 + vert * 2 + way, bz, 7331); V2 u = vert ? V2{0, way ? -1.f : 1.f} : V2{way ? 1.f : -1.f, 0}; float lane = way ? 12.1f : 3.9f, at = 36 + ((h >> 6) & 3) * 11.f;
        if (h % 100 < 44) {
            float x = vert ? X + lane : X + at, z = vert ? Z + at : Z + lane; const char *const *s = LANE[(h >> 9) % NL]; int n = s[2] ? 3 : s[1] ? 2 : 1;
            if (allCells(x - 3.5f, z - 3.5f, x + 3.5f, z + 3.5f, C_ROAD) && !(vert && bx == 29 && z > 890 && z < 1510)) groundLines(g, s, n, x, z, u, 6.2f, 2.1f, wh);
        }
        h = h * 2654435761u + 77; if ((h >> 8) % 100 < 30) {   // chalk on the pavement alongside
            float side = way ? 20 : -4, a2 = 30 + ((h >> 16) & 7) * 7.f, x = vert ? X + side : X + a2, z = vert ? Z + a2 : Z + side; const char *const *s = CHALK[(h >> 20) % NCK]; int n = s[2] ? 3 : 2; if ((h >> 25) & 1) { u.x = -u.x; u.z = -u.z; }
            if (x > 8 && z > 8 && allCells(x - 2.8f, z - 2.8f, x + 2.8f, z + 2.8f, C_WALK) && !city::reserved(x, z) && !town::blocks(x - 3, z - 3, x + 3, z + 3)) groundLines(g, s, n, x, z, u, 4.8f, 1.35f, CH[(h >> 27) & 3]);
        }
    }
    uint32_t h = hash2(bx, bz, 5119); if (h % 100 < 17 && allCells(X + 0.5f, Z + 0.5f, X + 15.5f, Z + 15.5f, C_ROAD) && city::driveDist(X + 8, Z + 8, 0, 0, 30, false) > 24 && bx != 29) mural(g, X + 8, Z + 8, (h >> 8) & 7, h);
}
static RGB zebra(int bx, int bz, int leg, int s, RGB wh) {   // most crossings are white; some neighbourhoods had a grant
    uint32_t h = hash2(bx * 2 + (leg & 1), bz, 3307) % 100; static const RGB RB[] = {rgb(224, 64, 60), rgb(244, 146, 50), rgb(250, 212, 70), rgb(86, 178, 90), rgb(60, 130, 210), rgb(150, 90, 190)};
    return h < 9 ? RB[s % 6] : h < 15 ? (s & 1 ? rgb(244, 120, 170) : rgb(90, 206, 206)) : h < 20 ? rgb(250, 206, 70) : wh;
}
