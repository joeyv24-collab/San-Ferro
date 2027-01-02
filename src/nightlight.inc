// After dark. Light that falls on something multiplies it, so a lamp brings the pavement's own colours back instead of painting over them;
// only the lamps, windows and signs themselves are added on top. Included by world.cpp.
static VtxVec poolV, haloV;
static V3 lifted(V3 p) {   // slid up the line of sight till it's over people's heads: same place on screen, but now whoever's standing there is lit too
    const float d = eyeP.y - p.y; const float t = d > 6 ? std::min(3.5f / d, 0.3f) : 0; return p + (eyeP - p) * t;
}
static RGB cast(RGB c, float k) {   // what a coloured light adds: warm lamps have next to no blue in them, which is what makes the night look blue
    const float b = std::max(c.b * 0.24f, (c.b - 0.55f * c.r) * 1.05f); return {(uint8_t)std::min(255.f, c.r * k), (uint8_t)std::min(255.f, c.g * k * 0.94f), (uint8_t)std::min(255.f, b * k)};
}
static void lightQuad(VtxVec &v, V3 a, V3 b, V3 c, V3 d, RGB k) {
    const Vtx q[4] = {{a.x, a.y, a.z, 0, 0, k.r, k.g, k.b, 255}, {b.x, b.y, b.z, 1, 0, k.r, k.g, k.b, 255}, {c.x, c.y, c.z, 1, 1, k.r, k.g, k.b, 255}, {d.x, d.y, d.z, 0, 1, k.r, k.g, k.b, 255}}; const int o[6] = {0, 1, 2, 0, 2, 3}; for (int i : o) v.push_back(q[i]);
}
void lightPool(float x, float y, float z, float r, RGB c, float k) {   // for main.cpp: a pool of light under something that moves
    if (k <= 0.01f) return; const RGB q = cast(c, k); auto P = [&](float X, float Z) { return lifted({X, height(X, Z) + 0.3f, Z}); }; (void)y;
    lightQuad(poolV, P(x - r, z - r), P(x + r, z - r), P(x + r, z + r), P(x - r, z + r), q);
}
void lightFan(const V3 *p, const RGB *c, int n) { for (int i = 0; i < n; i++) { V3 q = lifted(p[i]); poolV.push_back({q.x, q.y, q.z, 0.5f, 0.5f, c[i].r, c[i].g, c[i].b, 255}); } }   // triangles, coloured by hand (headlights)
static float lampOn(uint32_t h, float night) {   // they don't all come on together, and the old ones stutter
    const float th = 0.16f + 0.30f * ((h >> 4) & 255) / 255.f, k = clampf((night - th) / 0.05f, 0, 1); if (k <= 0 || k >= 1) return k; return (h & 3) && sinf(waterT * 37 + (h & 63)) > 0.1f ? 1.f : k * 0.4f;
}
static void glitter(float night) {   // the low sun and the moon break up on the water
    const float h = minutes / 60.f, low = clampf(1 - std::min(fabsf(h - 6.9f), fabsf(h - 18.3f)) / 1.3f, 0, 1), sky = 1 - clampf(weather::gloom() * 1.6f + weather::amount(weather::OVERCAST), 0, 1), k = std::max(low, std::max(0.35f * (1 - night), 0.75f * night)) * sky; if (k < 0.05f || !weather::nearWater()) return;
    float x0, z0, x1, z1; if (!cull::groundRect(-0.5f, 0.5f, x0, z0, x1, z1)) return; x0 = std::max(x0, eyeP.x - 70); x1 = std::min(x1, eyeP.x + 70); z0 = std::max(z0, eyeP.z - 70); z1 = std::min(z1, eyeP.z + 70);
    const RGB c = night > 0.6f ? rgb(196, 214, 255) : mix(rgb(255, 246, 214), rgb(255, 190, 104), low); static VtxVec v; v.clear(); const float C = 3.1f;
    for (int j = (int)floorf(z0 / C); j <= (int)floorf(z1 / C); j++) for (int i = (int)floorf(x0 / C); i <= (int)floorf(x1 / C); i++) {
        const uint32_t q = hash2(i, j, 4099); const float p = waterT * (0.5f + 0.5f * (q & 127) / 127.f) + (q >> 7 & 255) * 0.13f, s = sinf(p * 2.2f); if (s < 0.80f) continue; const float x = (i + (q >> 15 & 63) / 63.f) * C, z = (j + (q >> 21 & 63) / 63.f) * C; if (cellAt(x, z) != C_WATER || height(x, z) > 0.4f) continue;
        const float f = (s - 0.80f) * 5, r = (0.16f + 0.26f * ((q >> 27) / 31.f)) * (0.5f + 0.5f * f); const uint8_t a = (uint8_t)(255 * f * k); const Vtx m = {x, 0.10f, z, 0, 0, c.r, c.g, c.b, a};
        for (int e = 0; e < 4; e++) { static const float X[4] = {1, 0, -1, 0}, Z[4] = {0, 1, 0, -1}; const float dx = X[e] * r * (e & 1 ? 1 : 1.7f), dz = Z[e] * r * (e & 1 ? 1 : 1.7f), sx = -Z[e] * r * 0.16f, sz = X[e] * r * 0.16f; Vtx t0 = m, t1 = m, t2 = m; t0.x += sx; t0.z += sz; t1.x -= sx; t1.z -= sz; t2.x += dx; t2.z += dz; t2.a = 0; v.push_back(t0); v.push_back(t1); v.push_back(t2); }
    }
    if (v.empty()) return; glDisable(GL_TEXTURE_2D); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE); drawArrays(v.data(), (int)v.size()); glDepthMask(GL_TRUE); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_BLEND);
}
void drawNight(float night) {
    glitter(night);
    const float murk = weather::gloom(), wet = weather::wetness(), fog = weather::fog(), lampK = std::max(night, murk * 0.85f), dim = 1 - 0.85f * weather::flash();
    static VtxVec gv; gv.clear();
    if (lampK > 0.02f || !poolV.empty()) {
        const float cy = cameraYaw(), fx = -sinf(cy), fz = -cosf(cy), rx = -fz, rz = fx; float ax0 = -1e9f, az0 = -1e9f, ax1 = 1e9f, az1 = 1e9f;
        const float strong = clampf(night * 1.25f, 0.25f, 1) * dim;   // in the gloom of a storm they only take the edge off
        for (int v = 0; v < nVis; v++) {
            const Chunk &c = chunks[visList[v]];
            for (auto &g : c.glows) {
                const float r0 = g.r, y = g.p.y + 0.3f, g0 = gridH(g.p.x, g.p.z); const bool ground = fabsf(g.p.y - g0) < 0.6f, lamp = fabsf(r0 - 7.5f) < 0.01f; const float r = lamp ? 10.5f : std::min(r0 * 1.15f, 30.f);
                if (!cull::box(g.p.x - r, y - 0.1f, g.p.z - r, g.p.x + r, y + 7.f, g.p.z + r)) continue;
                const float on = lampOn(hash2((int)(g.p.x * 2), (int)(g.p.z * 2), 31), lampK); if (on <= 0) continue; if (lamp) umbra::lamp(g.p.x, g.p.z, on * lampK); const float big = clampf(9.f / r, 0.45f, 1);
                auto H = [&](float X, float Z) { return V3{X, ground ? clampf(gridH(X, Z), g0 - r * 0.5f, g0 + r * 0.5f) + 0.35f : y, Z}; };   // pools of light lie on the hill, they don't cut into it
                if (ground) lightQuad(poolV, lifted(H(g.p.x - r, g.p.z - r)), lifted(H(g.p.x + r, g.p.z - r)), lifted(H(g.p.x + r, g.p.z + r)), lifted(H(g.p.x - r, g.p.z + r)), cast(g.c, on * strong * (lamp ? 0.72f : r0 > 20 ? 0.60f : 0.50f * big)));
                const float s = ground ? r * 0.62f : r; const uint8_t a = (uint8_t)(255 * on * dim * clampf(night, 0.2f, 1) * (ground ? 0.20f * big : 0.8f)); V3 q[4] = {H(g.p.x - s, g.p.z - s), H(g.p.x + s, g.p.z - s), H(g.p.x + s, g.p.z + s), H(g.p.x - s, g.p.z + s)};
                const int o[6] = {0, 1, 2, 0, 2, 3}; static const float U[4] = {0, 1, 1, 0}, W[4] = {0, 0, 1, 1}; for (int k : o) gv.push_back({q[k].x, q[k].y, q[k].z, U[k], W[k], g.c.r, g.c.g, g.c.b, a});
                if (lamp && (fog > 0.12f || weather::rain() > 0.1f)) { const float R = 2.0f + 3.4f * fog, Y = g.p.y + 6.3f; const uint8_t h = (uint8_t)(on * dim * (44 + 84 * clampf(fog, 0, 1))); const V3 z[4] = {{g.p.x - R, Y, g.p.z - R}, {g.p.x + R, Y, g.p.z - R}, {g.p.x + R, Y, g.p.z + R}, {g.p.x - R, Y, g.p.z + R}}; for (int k : o) gv.push_back({z[k].x, z[k].y, z[k].z, U[k], W[k], g.c.r, g.c.g, g.c.b, h}); }   // a ball of lit-up drizzle round the head
                if (wet > 0.05f && ground) {   // wet streets: each lamp smears into a long shimmering streak toward the camera
                    const float rr = std::min(r0, 9.f), w = rr * 0.17f, L = rr * 1.25f, Y = y + 0.05f, sh = 0.8f + 0.2f * sinf(waterT * 3 + g.p.x); const uint8_t ra = (uint8_t)(150 * on * dim * clampf(wet, 0, 1) * clampf(night, 0.25f, 1) * sh);
                    const V3 c0 = {g.p.x - fx * L * 0.15f, Y, g.p.z - fz * L * 0.15f}, c1 = {g.p.x + fx * L, Y, g.p.z + fz * L}; const V3 z[4] = {{c0.x - rx * w, Y, c0.z - rz * w}, {c0.x + rx * w, Y, c0.z + rz * w}, {c1.x + rx * w, Y, c1.z + rz * w}, {c1.x - rx * w, Y, c1.z - rz * w}}; for (int k : o) gv.push_back({z[k].x, z[k].y, z[k].z, U[k], W[k], g.c.r, g.c.g, g.c.b, ra});
                }
            }
            if (lampK > 0.2f) for (auto &s : c.spills) {   // shop windows: bright at the glass, gone by the kerb. In the wet it reaches the road
                const float len_ = 6.2f + 2.5f * wet, mx = (s.a.x + s.b.x) / 2 + s.n.x * 3, mz = (s.a.z + s.b.z) / 2 + s.n.z * 3, hw = 8; if (!cull::box(mx - hw, s.a.y - 1, mz - hw, mx + hw, s.a.y + 4, mz + hw)) continue;
                const float k = clampf((lampK - 0.2f - 0.2f * ((hash2((int)s.a.x, (int)s.a.z, 5) & 63) / 63.f)) * 6, 0, 1) * strong * 0.62f; if (k <= 0) continue; const RGB c0 = cast(s.c, k), c1 = cast(s.c, k * 0.42f), z = {0, 0, 0}; const float ux = s.b.x - s.a.x, uz = s.b.z - s.a.z;
                auto P = [&](float t, float d) { const float X = s.a.x + ux * t + s.n.x * d, Z = s.a.z + uz * t + s.n.z * d, y0 = s.a.y + (s.b.y - s.a.y) * t, y1 = s.ya + (s.yb - s.ya) * t; return lifted({X, y0 + (y1 - y0) * d * (1 / 7.f) + 0.32f, Z}); };
                const V3 p[4][3] = {{P(-0.10f, 0.1f), P(-0.17f, len_ * 0.42f), P(-0.24f, len_)}, {P(0.06f, 0.1f), P(0.03f, len_ * 0.42f), P(0, len_)}, {P(0.94f, 0.1f), P(0.97f, len_ * 0.42f), P(1, len_)}, {P(1.10f, 0.1f), P(1.17f, len_ * 0.42f), P(1.24f, len_)}};
                for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) { const RGB q0 = j ? c1 : c0, q1 = j ? z : c1, l0 = i == 0 ? z : q0, l1 = i == 0 ? z : q1, r1 = i == 2 ? z : q0, r2 = i == 2 ? z : q1; const Vtx q[4] = {{p[i][j].x, p[i][j].y, p[i][j].z, .5f, .5f, l0.r, l0.g, l0.b, 255}, {p[i + 1][j].x, p[i + 1][j].y, p[i + 1][j].z, .5f, .5f, r1.r, r1.g, r1.b, 255}, {p[i + 1][j + 1].x, p[i + 1][j + 1].y, p[i + 1][j + 1].z, .5f, .5f, r2.r, r2.g, r2.b, 255}, {p[i][j + 1].x, p[i][j + 1].y, p[i][j + 1].z, .5f, .5f, l1.r, l1.g, l1.b, 255}}; const int o[6] = {0, 1, 2, 0, 2, 3}; for (int k2 : o) poolV.push_back(q[k2]); }
            }
        }
        (void)ax0; (void)az0; (void)ax1; (void)az1;
    }
    glEnable(GL_BLEND); glDepthMask(GL_FALSE); glEnable(GL_TEXTURE_2D);
    if (!poolV.empty()) { glBindTexture(GL_TEXTURE_2D, poolTex); glBlendFunc(GL_DST_COLOR, GL_ONE); for (int k = 0; k < 2; k++) drawArrays(poolV.data(), (int)poolV.size()); poolV.clear(); }   // twice over: from moonlit back to nearly daylight
    if (lampK >= 0.02f) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        if (const float up = weather::evening() * dim; up > 0.02f && lampK > 0.05f) {   // windows go on and off one by one, all evening
            glEnable(GL_ALPHA_TEST); glAlphaFunc(GL_GREATER, 1 - up); glBlendFunc(GL_ONE, GL_ONE);
            for (int st = 0; st < NFAC; st++) { glBindTexture(GL_TEXTURE_2D, litTex[st]); for (int v = 0; v < nVis; v++) if (chunks[visList[v]].lit[st].n) drawSlot(chunks[visList[v]], st < 3 ? 4 + st : SGN + 2 + st); }
            glDisable(GL_ALPHA_TEST); glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        }
        if (lampK > 0.3f && dim > 0.5f) drawSigns();
        glDisable(GL_TEXTURE_2D); if (lampK > 0.22f && dim > 0.5f) for (int v = 0; v < nVis; v++) drawSlot(chunks[visList[v]], 8);
        glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, glowTex); drawArrays(gv.data(), (int)gv.size());
    }
    glDisable(GL_TEXTURE_2D); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}
