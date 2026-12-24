// The bay. Colour is depth: turquoise over the shallows, deep blue out in the middle. The surface heaves a few centimetres, and that is
// all the surf needs: foam is a set of shallow ramps round the shore, and the water climbs up and down them. Included by world.cpp.
static uint8_t *seaD;   // metres to the nearest shore / 4, per cell (0 = land)
static void seaInit() {
    seaD = (uint8_t *)calloc(NC * NC, 1); std::vector<int> q; q.reserve(NC * NC / 2); auto wet = [](uint8_t t) { return t == C_WATER || t == C_BRIDGE; };
    for (int i = 0; i < NC * NC; i++) if (wet(cells[i])) seaD[i] = 255; else q.push_back(i);
    for (size_t h = 0; h < q.size(); h++) { int i = q[h], x = i % NC, z = i / NC, d = seaD[i]; if (d >= 60) continue; for (int k = 0; k < 8; k++) { static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DZ[8] = {0, 0, 1, -1, 1, -1, 1, -1}; int X = x + DX[k], Z = z + DZ[k]; if (X < 0 || Z < 0 || X >= NC || Z >= NC) continue; int j = Z * NC + X, nd = d + (k < 4 ? 2 : 3); if (nd < seaD[j]) { seaD[j] = nd; q.push_back(j); } } }
}
static float seaDepth(float x, float z) {   // metres to shore at a cell corner
    int cx = (int)floorf(x / CELL + 0.5f), cz = (int)floorf(z / CELL + 0.5f); float s = 0; for (int k = 0; k < 4; k++) { int X = cx - (k & 1), Z = cz - (k >> 1); s += X < 0 || Z < 0 || X >= NC || Z >= NC ? 64 : std::min<int>(seaD[Z * NC + X], 64); } return s;   // the mean of four, times four metres
}
static float soft(float x, float z, int seed) { auto n = [&](int i, int j) { return (hash2(i, j, seed) & 255) / 255.f; }; int ix = (int)floorf(x), iz = (int)floorf(z); float tx = smooth(x - ix), tz = smooth(z - iz); return lerpf(lerpf(n(ix, iz), n(ix + 1, iz), tx), lerpf(n(ix, iz + 1), n(ix + 1, iz + 1), tx), tz); }
static RGB seaColor(float d, float patch) {
    static const RGB C[4] = {rgb(98, 226, 214), rgb(50, 178, 222), rgb(34, 132, 208), rgb(26, 94, 176)}; static const float D[4] = {3, 18, 52, 130}; RGB c = C[3]; if (d <= D[0]) c = C[0]; else for (int i = 0; i < 3; i++) if (d < D[i + 1]) { c = mix(C[i], C[i + 1], (d - D[i]) / (D[i + 1] - D[i])); break; }
    return shade(c, 0.93f + 0.14f * patch);
}
static float heave(float x, float z) { return 0.034f * sinf(waterT * 1.15f + x * 0.043f + z * 0.031f) + 0.016f * sinf(waterT * 1.9f - x * 0.11f + z * 0.13f); }
static void drawWater() {
    if (!seaD) seaInit();
    float rx0 = viewX - viewR - 40, rz0 = viewZ - viewR - 40, rx1 = viewX + viewR + 40, rz1 = viewZ + viewR + 40, a0, b0, a1, b1; if (cull::groundRect(-0.5f, 0.5f, a0, b0, a1, b1)) { rx0 = std::max(rx0, a0 - 1); rz0 = std::max(rz0, b0 - 1); rx1 = std::min(rx1, a1 + 1); rz1 = std::min(rz1, b1 + 1); }
    if (rx1 <= rx0 || rz1 <= rz0) return; const float area = (rx1 - rx0) * (rz1 - rz0); const int step = area < 14000 ? 1 : area < 60000 ? 2 : area < 240000 ? 4 : 8; const float T = CELL * step;
    const int i0 = (int)floorf(rx0 / T), i1 = (int)floorf(rx1 / T), j0 = (int)floorf(rz0 / T), j1 = (int)floorf(rz1 / T), W = i1 - i0 + 2, Hn = j1 - j0 + 2;
    static std::vector<Vtx> node; static std::vector<uint8_t> live, need; static VtxVec wv; live.assign(W * Hn, 0); need.assign(W * Hn, 0); bool any = false;
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
        bool w = false; for (int cz = j * step; cz < (j + 1) * step && !w; cz++) for (int cx = i * step; cx < (i + 1) * step; cx++) if (cx < 0 || cz < 0 || cx >= NC || cz >= NC || C(cx, cz) == C_WATER || C(cx, cz) == C_BRIDGE || C(cx, cz) == C_PIER) { w = true; break; }
        if (!w) continue; int k = (j - j0) * W + i - i0; live[k] = 1; any = true; need[k] = need[k + 1] = need[k + W] = need[k + W + 1] = 1;
    }
    if (!any) return;
    node.resize(W * Hn); const float K = 1 / 21.f, G = 1 / 29.f, u0 = waterT * 0.018f, v0 = waterT * 0.011f, gu = waterT * 0.012f, gv = -waterT * 0.034f; static std::vector<uint8_t> glow; glow.resize(W * Hn); RGB sky; float skyK; weather::seaTint(sky, skyK);
    for (int j = 0; j < Hn; j++) for (int i = 0; i < W; i++) { int k = j * W + i; if (!need[k]) continue; float x = (i + i0) * T, z = (j + j0) * T; RGB c = mix(seaColor(seaDepth(x, z), soft(x / 46, z / 46, 881)), sky, skyK); node[k] = {x, step < 4 ? heave(x, z) : 0, z, x * K + u0, z * K + v0, c.r, c.g, c.b, 255}; glow[k] = (uint8_t)(235 * smooth(clampf((soft(x / 34 + waterT * 0.05f, z / 34 - waterT * 0.03f, 882) - 0.34f) * 3.2f, 0, 1))); }
    glEnable(GL_TEXTURE_2D); glDepthFunc(GL_LESS);   // drawn after the land: ties keep the ground
    for (int pass = 0; pass < 2; pass++) {
        if (pass && (!glintTex || step > 4)) break; wv.clear();
        for (int j = 0; j + 1 < Hn; j++) for (int i = 0; i + 1 < W; i++) { int k = j * W + i; if (!live[k]) continue; const int q[6] = {k, k + 1, k + W + 1, k, k + W + 1, k + W}; if (pass && !(glow[k] | glow[k + 1] | glow[k + W] | glow[k + W + 1])) continue; for (int e = 0; e < 6; e++) { Vtx v = node[q[e]]; if (pass) { v.u = v.x * G + gu; v.v = v.z * G + gv; v.r = v.g = v.b = 255; v.a = glow[q[e]]; } wv.push_back(v); } }
        if (wv.empty()) break;
        if (pass) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthFunc(GL_LEQUAL); glDepthMask(GL_FALSE); glBindTexture(GL_TEXTURE_2D, glintTex); } else glBindTexture(GL_TEXTURE_2D, waterTex);
        drawArrays(wv.data(), (int)wv.size());
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDepthFunc(GL_LEQUAL); glDisable(GL_TEXTURE_2D);
}
// one stretch of shore, p to q, with the water on the n side. capP/capQ: the coast turns away there, so the surf goes round the corner
static void surf(Gen &g, V2 p, V2 q, V2 n, bool sand, bool calm, bool capP, bool capQ, V2 np, V2 nq, float yp, float yq) {
    auto J = [](V2 a, int s) { return (hash2((int)lroundf(a.x * 2), (int)lroundf(a.z * 2), s) & 63) / 63.f; }; const RGB white = rgb(244, 252, 255), pale = calm ? rgb(150, 224, 226) : rgb(186, 238, 244);
    struct Row { V3 p[6]; }; auto row = [&](V2 a, V2 d) { float j = J(a, 71), k = J(a, 72), s = sand ? 2.3f : 0; Row r; float w = (calm ? 0.45f : 0.8f) + 0.7f * j; r.p[0] = {a.x, 0.075f, a.z}; r.p[1] = {a.x + d.x * (s + w), 0.03f, a.z + d.z * (s + w)}; r.p[2] = {a.x + d.x * (s + w + 1.5f), -0.075f, a.z + d.z * (s + w + 1.5f)}; float c = s + w + 2.5f + 1.5f * k; r.p[3] = {a.x + d.x * c, -0.07f, a.z + d.z * c}; r.p[4] = {a.x + d.x * (c + 0.45f), 0.012f - 0.05f * j, a.z + d.z * (c + 0.45f)}; r.p[5] = {a.x + d.x * (c + 1.1f), -0.08f, a.z + d.z * (c + 1.1f)}; return r; };
    auto strip = [&](const Row &a, const Row &b) { g.op.quad(a.p[0], b.p[0], b.p[1], a.p[1], white); g.op.quad(a.p[1], b.p[1], b.p[2], a.p[2], white); if (!calm) { g.op.quad(a.p[3], b.p[3], b.p[4], a.p[4], pale); g.op.quad(a.p[4], b.p[4], b.p[5], a.p[5], pale); } };
    V2 m = {(p.x + q.x) / 2, (p.z + q.z) / 2}; Row a = row(p, n), b = row(m, n), c = row(q, n); strip(a, b); strip(b, c); auto cap = [&](V2 at, V2 d0, V2 d1) { V2 h = {d0.x + d1.x, d0.z + d1.z}; float l = sqrtf(h.x * h.x + h.z * h.z); if (l < 0.1f) return; h = {h.x / l, h.z / l}; Row r0 = row(at, d0), r1 = row(at, h), r2 = row(at, d1); strip(r0, r1); strip(r1, r2); }; if (capP) cap(p, np, n); if (capQ) cap(q, n, nq);
    if (sand) {   // wet sand running down under the water
        MeshBuilder &s = g.gr[G_SAND]; const float S = 1.f / GROUND_SCALE[G_SAND]; auto lip = [&](V2 a0, V2 d0, float y0, V2 a1, V2 d1, float y1) { V3 A = {a0.x, y0, a0.z}, B = {a1.x, y1, a1.z}, A2 = {a0.x + d0.x * 2.2f, 0.16f, a0.z + d0.z * 2.2f}, B2 = {a1.x + d1.x * 2.2f, 0.16f, a1.z + d1.z * 2.2f}, A3 = {a0.x + d0.x * 4.6f, -0.2f, a0.z + d0.z * 4.6f}, B3 = {a1.x + d1.x * 4.6f, -0.2f, a1.z + d1.z * 4.6f}; size_t v0 = s.v.size(); s.quad(A, B, B2, A2, rgb(206, 180, 124)); s.quad(A2, B2, B3, A3, rgb(168, 146, 104)); for (size_t v = v0; v < s.v.size(); v++) { s.v[v].u = s.v[v].x * S; s.v[v].v = s.v[v].z * S; } };
        lip(p, n, yp, q, n, yq); auto turn = [&](V2 at, V2 d0, V2 d1, float y) { V2 h = {d0.x + d1.x, d0.z + d1.z}; float l = sqrtf(h.x * h.x + h.z * h.z); if (l < 0.1f) return; h = {h.x / l, h.z / l}; lip(at, d0, y, at, h, y); lip(at, h, y, at, d1, y); }; if (capP) turn(p, np, n, yp); if (capQ) turn(q, n, nq, yq);
    }
}
