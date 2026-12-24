// Paint on the ground: what the city writes on its own roads and pavements. The camera looks down, so this is the biggest canvas there is.
// Included by world.cpp. Lane words face whoever is driving at them; everything hugs the slope.
static bool allCells(float x0, float z0, float x1, float z1, uint8_t want) { for (int cz = (int)(z0 / CELL); cz <= (int)(z1 / CELL); cz++) for (int cx = (int)(x0 / CELL); cx <= (int)(x1 / CELL); cx++) if (cx < 0 || cz < 0 || cx >= NC || cz >= NC || C(cx, cz) != want || over[cz * NC + cx]) return false; return true; }
static void groundText(Gen &g, const char *s, float x, float z, V2 u, float size, RGB col, float lift, float th) {   // centred on x, z; u: up the page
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
// what the city paints: tall plain letters, laid out for somebody driving at them, scuffed by everybody who did
static void roadWords(Gen &g, const char *const *s, int n, float x, float z, V2 u, float wide, float size, RGB col, uint32_t h) {
    typedef ::town::Art T; V2 r = {-u.z, u.x}; const float STR = 1.7f; float sz[2] = {size, size}, tot = 0; for (int i = 0; i < n; i++) { sz[i] = std::min(size, wide / T::textW(s[i], 1)); tot += sz[i] * STR + (i ? 0.7f : 0); } float top = tot / 2;
    for (int i = 0; i < n; i++) { const float k = sz[i] / 6, kv = k * STR; float at = -T::textW(s[i], sz[i]) / 2, base = top - sz[i] * STR; top = base - 0.7f;
        for (const char *c = s[i]; *c; c++) { const char *q = T::glyph(*c);
            while (*q) { float px = -1, py = 0; for (; *q && *q != ' ' && q[1]; q += 2) { float qx = q[0] - '0', qy = q[1] - '0'; if (px >= 0) { float ax = px * k, ay = py * kv, bx = qx * k, by = qy * kv, dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy); if (l > 0.01f) { dx /= l; dy /= l; const float t = 0.115f * size / 2.1f * (1 + 0.35f * fabsf(dy)), e = t * 0.75f; ax -= dx * e; ay -= dy * e; bx += dx * e; by += dy * e; auto W = [&](float a, float b) { float X = x + r.x * (at + a) + u.x * (base + b), Z = z + r.z * (at + a) + u.z * (base + b); return V3{X, height(X, Z) + 0.085f, Z}; };
                        float nx = -dy * t, ny = dx * t; int cut_ = (h >> ((c - s[i]) * 3 & 15)) % 9; h = h * 1664525u + 101390422u; float g0 = 0, g1 = 1; if (cut_ == 0 && l > 0.8f) { g0 = 0.55f; g1 = 0.68f; }   // a tyre took a bite out of this one
                        auto seg = [&](float f0, float f1) { float sx = lerpf(ax, bx, f0), sy = lerpf(ay, by, f0), ex = lerpf(ax, bx, f1), ey = lerpf(ay, by, f1); g.op.quad(W(sx - nx, sy - ny), W(ex - nx, ey - ny), W(ex + nx, ey + ny), W(sx + nx, sy + ny), col, 254); }; if (g0 > 0) { seg(0, g0); seg(g1, 1); } else seg(0, 1); } } px = qx; py = qy; } while (*q == ' ') q++; }
            at += T::adv(*c) * k; } }
}
// what everybody else paints. ^ heart, ~ smiley, * crown, > arrow, # star, | bolt
static const char *sprayGlyph(char c) { switch (c) { case '^': return "3003051626354656656330"; case '~': return "204062644626040220 2425 4445 12214152"; case '*': return "0005233643656000"; case '>': return "0363 4164 4563"; case '#': return "103650046410"; case '|': return "46134320"; } return ::town::Art::glyph(c); }
static float sprayAdv(char c) { return strchr("^~*>#|", c) ? 7.8f : ::town::Art::adv(c) * 0.94f; }
static float sprayW(const char *s) { float w = 0; for (; *s; s++) w += sprayAdv(*s); return w / 6; }
static void spray(Gen &g, const char *s, float x, float z, V2 u, float size, RGB col, uint32_t h, bool fat) {   // centred, crooked, with a haze round it and spots where the can spat
    V2 r = {-u.z, u.x}; const float k = size / 6; float at = -sprayW(s) * size / 2; Rng q(h | 1); auto P = [&](float a, float b, float o) { float X = x + r.x * a + u.x * b, Z = z + r.z * a + u.z * b; return V3{X, height(X, Z) + o, Z}; };
    struct S { float ax, ay, bx, by; }; static std::vector<S> st; st.clear(); float lowX = 0, lowY = 1e9f;
    for (; *s; s++) { float ro = q.r(-0.13f, 0.13f), sc = q.r(0.92f, 1.16f), up = q.r(-0.5f, 0.5f), cr = cosf(ro) * sc, sr = sinf(ro) * sc; const char *p = sprayGlyph(*s); auto M = [&](float a, float b, float &X, float &Y) { a -= 2; b -= 3; X = at + (2 + a * cr - b * sr) * k; Y = (a * sr + b * cr + up) * k; };
        while (*p) { float px = -1, py = 0; for (; *p && *p != ' ' && p[1]; p += 2) { float X, Y; M(p[0] - '0' + q.r(-0.12f, 0.12f), p[1] - '0' + q.r(-0.12f, 0.12f), X, Y); if (px > -1e5f && py > -1e5f && px != -1) st.push_back({px, py, X, Y}); px = X; py = Y; if (Y < lowY) { lowY = Y; lowX = X; } } while (*p == ' ') p++; }
        at += sprayAdv(*s) * k; }
    auto line = [&](MeshBuilder &m, const S &e, float t, float o, RGB c, uint8_t al, bool round) { float dx = e.bx - e.ax, dy = e.by - e.ay, l = sqrtf(dx * dx + dy * dy); if (l < 0.01f) { dx = 1; dy = 0; } else { dx /= l; dy /= l; } float nx = -dy * t, ny = dx * t, i = t * 0.55f, w = t * 0.95f; if (!round) { w = t * 0.8f; m.quad(P(e.ax - dx * w - nx, e.ay - dy * w - ny, o), P(e.bx + dx * w - nx, e.by + dy * w - ny, o), P(e.bx + dx * w + nx, e.by + dy * w + ny, o), P(e.ax - dx * w + nx, e.ay - dy * w + ny, o), c, al); return; }   // a sausage: blunt points, not square ends
        V3 A = P(e.ax - dx * w - nx * 0.45f, e.ay - dy * w - ny * 0.45f, o), A2 = P(e.ax - dx * w + nx * 0.45f, e.ay - dy * w + ny * 0.45f, o), B = P(e.ax - dx * i * 0.3f - nx, e.ay - dy * i * 0.3f - ny, o), B2 = P(e.ax - dx * i * 0.3f + nx, e.ay - dy * i * 0.3f + ny, o), C = P(e.bx + dx * i * 0.3f - nx, e.by + dy * i * 0.3f - ny, o), C2 = P(e.bx + dx * i * 0.3f + nx, e.by + dy * i * 0.3f + ny, o), D = P(e.bx + dx * w - nx * 0.45f, e.by + dy * w - ny * 0.45f, o), D2 = P(e.bx + dx * w + nx * 0.45f, e.by + dy * w + ny * 0.45f, o);
        m.quad(A, B, B2, A2, c, al); m.quad(B, C, C2, B2, c, al); m.quad(C, D, D2, C2, c, al); };
    const float t = k * (fat ? 0.74f : 0.56f); for (auto &e : st) line(g.sh, e, t * 2.4f, 0.10f, col, 46, false); if (fat) for (auto &e : st) line(g.op, e, t * 1.55f, 0.095f, INK, 254, false); for (auto &e : st) line(g.op, e, t, 0.11f, col, 254, true);
    for (int i = 0; i < 7; i++) { float a = q.r(-0.55f, 0.55f) * sprayW(s - 1) * size + q.r(-1, 1) * size * 1.2f, b = q.r(-0.85f, 0.85f) * size, d = q.r(0.04f, 0.13f); g.op.quad(P(a - d, b, 0.1f), P(a, b - d, 0.1f), P(a + d, b, 0.1f), P(a, b + d, 0.1f), col); }
    if (lowY < 1e8f) line(g.op, {lowX, lowY, lowX + q.r(-0.1f, 0.1f), lowY - size * q.r(0.25f, 0.5f)}, t * 0.42f, 0.105f, col, 254, false);   // one run
}
static const RGB SPRAY[7] = {rgb(255, 84, 160), rgb(120, 236, 90), rgb(70, 214, 250), rgb(255, 214, 50), rgb(255, 132, 50), rgb(250, 248, 240), rgb(186, 116, 255)};
// the official word, then what somebody thought of it. how: 0 sprayed underneath, 1 straight across it, 2 the last line's crossed out and corrected
static const struct { const char *a, *b, *tag; int how; } LANE[] = {
    {"STOP", 0, "ISH", 0}, {"SLOW", 0, "HOTSTUFF", 0}, {"BUS", "LANE", "WHAT_BUS ?", 1}, {"BIKE", "LANE", "GOOD_LUCK ~", 1}, {"YIELD", 0, "TO_NOBODY", 0}, {"MERGE", 0, "OR DON'T", 0}, {"LANE", "ENDS", "LIKE US", 1}, {"KEEP", "RIGHT", "-ISH", 0},
    {"NO", "U TURN", "COWARD", 1}, {"BUMP", 0, "+ GRIND", 0}, {"EXIT", "ONLY", "THAT'S WHAT_SHE SAID", 0}, {"NO", "PARKING", "WATCH ME", 1}, {"PED", "XING", "PROBABLY", 1}, {"LIMIT", "25", "69 ~", 2}, {"HILL", 0, "SORRY", 0}, {"NO", "PASSING", "GAS", 0}, {"CARPOOL", 0, "W/ YOUR_EX", 0},
    {"DO NOT", "ENTER", "BUY ME_DINNER", 0}, {"LEFT", "ONLY", "HE LEFT_ME", 0}, {"KEEP", "CLEAR", "OF_MY EX", 0}, {"WRONG", "WAY", "AS USUAL", 1}, {"SIGNAL", "AHEAD", "GO_ANYWAY", 1}, {"ROAD", "WORK", "DOESN'T", 0}, {"SPEED", "HUMP", "YES_PLEASE", 0}, {"DEAD", "END", "LIKE_MY JOB", 1},
    {"TAXI", 0, "$90 LOL", 0}, {"SCHOOL", 0, "I DROPPED_OUT", 0}, {"TRUCK", "ROUTE", "HONK_4 ME", 1}, {"RAMP", 0, "SEND IT", 0}, {"TOLL", "$4", "$400", 2}};
static const char *const PLAIN[][2] = {{"STOP", 0}, {"SLOW", 0}, {"BUS", "LANE"}, {"BIKE", "LANE"}, {"YIELD", 0}, {"KEEP", "CLEAR"}, {"PED", "XING"}, {"BUMP", 0}, {"SIGNAL", "AHEAD"}, {"LIMIT", "25"}};
static const char *const TAGS[] = {"KEVIN ~", "* QUEEN", "RENT = $$$", "^ NEATO", "EAT ME", "~ ~ ~", "SF 4EVER", "BONK", "YUM ^", "| ZAP |", "CALL MOM", "# NYX #", "NO GODS NO RENT", "TINY + LOUD", "* * *", "MOIST ~"};
static const char *const CHALK[][3] = {   // the pavement crowd: stencils and tags, small
    {"NOT A", "TOILET", 0}, {"SLOW WALKERS", "KEEP LEFT", 0}, {"TIP YOUR", "DEALER", 0}, {"YOU ARE", "HERE >", 0}, {"FREE HUGS", "$5", 0}, {"SMILE ~", "9 CAMERAS", 0}, {"SPIT", "ZONE", 0}, {"LOST:", "MY 401K", 0},
    {"KISS HERE ^", 0, 0}, {"PSST", "LOOK UP", 0}, {"GUM", "MUSEUM", 0}, {"MIND", "THE POOP", 0}, {"KEVIN", "WUZ HERE", 0}, {"* BRAT *", 0, 0}, {"I ^", "PARKING", 0}, {"EVICT", "MY EX", 0}};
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
static V2 askew(V2 u, float a) { float c = cosf(a), s = sinf(a); return {u.x * c - u.z * s, u.x * s + u.z * c}; }
static void streetPaint(Gen &g, int bx, int bz) {
    const float X = bx * (float)BLOCK, Z = bz * (float)BLOCK; const RGB wh = rgb(232, 227, 212); const int NL = sizeof LANE / sizeof LANE[0], NCK = sizeof CHALK / sizeof CHALK[0], NP = sizeof PLAIN / sizeof PLAIN[0], NT_ = sizeof TAGS / sizeof TAGS[0];
    for (int vert = 0; vert < 2; vert++) for (int way = 0; way < 2; way++) {   // both lanes of the street to the west of this block, and of the one to its north
        uint32_t h = hash2(bx * 4 + vert * 2 + way, bz, 7331), h2 = hash2(bx * 4 + vert * 2 + way, bz, 7332); V2 u = vert ? V2{0, way ? -1.f : 1.f} : V2{way ? 1.f : -1.f, 0}; float lane = way ? 12.1f : 3.9f, at = 36 + ((h >> 6) & 3) * 11.f; const RGB c = SPRAY[(h2 >> 4) % 7]; const float lean = (((h2 >> 8) & 15) / 15.f - 0.5f) * 0.5f;
        auto fits = [&](float x, float z, float m) { return allCells(x - 3.5f, z - m, x + 3.5f, z + m, C_ROAD) && !(vert && bx == 29 && z > 890 && z < 1510); };
        int what = h % 100; float x = vert ? X + lane : X + at, z = vert ? Z + at : Z + lane;
        if (what < 30) {
            const auto &L = LANE[(h >> 9) % NL]; const char *w[2] = {L.a, L.b}; int n = L.b ? 2 : 1; if (vert ? fits(x, z, 6) : allCells(x - 6, z - 3.5f, x + 6, z + 3.5f, C_ROAD)) {
                roadWords(g, w, n, x, z, u, 5.6f, 2.1f, wh, h2); float half = n == 2 ? 3.9f : 1.8f; auto put = [&](const char *t, float b, float sz, float a, bool mid) { char l[2][20] = {{0}, {0}}; int m = 0, k = 0; for (; *t; t++) if (*t == '_') { m = 1; k = 0; } else if (k < 19) l[m][k++] = *t; V2 v = askew(u, a); for (int i = 0; i <= m; i++) sz = std::min(sz, 6.9f / sprayW(l[i])); if (m && mid) b += sz * 0.62f; for (int i = 0; i <= m; i++) { float e = i * sz * 1.25f; spray(g, l[i], x + u.x * b - v.x * e, z + u.z * b - v.z * e, v, sz, c, h2 + i * 7, true); } };
                if (L.how == 0) put(L.tag, -half - 0.8f, 2.2f, lean * 0.8f, false); else if (L.how == 1) put(L.tag, 0.1f, 2.4f, lean > 0 ? 0.26f : -0.26f, true); else { float b = -2.1f; V2 v = {-u.z, u.x}; for (int i = 0; i < 2; i++) { float d = i ? 1.f : -1.f; auto Q = [&](float a, float e) { float px = x + v.x * a + u.x * (b + e), pz = z + v.z * a + u.z * (b + e); return V3{px, height(px, pz) + 0.1f, pz}; }; g.op.quad(Q(-1.7f, -0.9f * d - 0.14f), Q(1.7f, 0.9f * d - 0.14f), Q(1.7f, 0.9f * d + 0.14f), Q(-1.7f, -0.9f * d + 0.14f), c, 254); } put(L.tag, -half - 1.1f, 2.4f, lean, false); } }
        } else if (what < 46) { const char *const *w = PLAIN[(h >> 9) % NP]; if (vert ? fits(x, z, 4) : allCells(x - 4, z - 3.5f, x + 4, z + 3.5f, C_ROAD)) roadWords(g, w, w[1] ? 2 : 1, x, z, u, 5.6f, 2.1f, wh, h2);
        } else if (what < 56) { const char *t = TAGS[(h >> 9) % NT_]; if (fits(x, z, 3.5f)) spray(g, t, x, z, askew(u, lean * 1.6f), std::min(2.6f, 6.4f / sprayW(t)), c, h2, true); }
        h = h * 2654435761u + 77; if ((h >> 8) % 100 < 26) {   // and on the pavement alongside
            float side = way ? 20 : -4, a2 = 30 + ((h >> 16) & 7) * 7.f, x = vert ? X + side : X + a2, z = vert ? Z + a2 : Z + side; const char *const *s = CHALK[(h >> 20) % NCK]; int n = s[1] ? 2 : 1; if ((h >> 25) & 1) { u.x = -u.x; u.z = -u.z; }
            if (x > 8 && z > 8 && allCells(x - 2.8f, z - 2.8f, x + 2.8f, z + 2.8f, C_WALK) && !city::reserved(x, z) && !town::blocks(x - 3, z - 3, x + 3, z + 3)) { V2 v = askew(u, lean * 0.7f); for (int i = 0; i < n; i++) { float b = ((n - 1) / 2.f - i) * 1.55f; spray(g, s[i], x + v.x * b, z + v.z * b, v, std::min(1.25f, 4.6f / sprayW(s[i])), SPRAY[(h >> 27) % 7], h2 + i, false); } }
        }
    }
    uint32_t h = hash2(bx, bz, 5119); if (h % 100 < 17 && allCells(X + 0.5f, Z + 0.5f, X + 15.5f, Z + 15.5f, C_ROAD) && city::driveDist(X + 8, Z + 8, 0, 0, 30, false) > 24 && bx != 29) mural(g, X + 8, Z + 8, (h >> 8) & 7, h);
}
static RGB zebra(int bx, int bz, int leg, int s, RGB wh) {   // most crossings are white; some neighbourhoods had a grant
    uint32_t h = hash2(bx * 2 + (leg & 1), bz, 3307) % 100; static const RGB RB[] = {rgb(224, 64, 60), rgb(244, 146, 50), rgb(250, 212, 70), rgb(86, 178, 90), rgb(60, 130, 210), rgb(150, 90, 190)};
    return h < 9 ? RB[s % 6] : h < 15 ? (s & 1 ? rgb(244, 120, 170) : rgb(90, 206, 206)) : h < 20 ? rgb(250, 206, 70) : wh;
}
