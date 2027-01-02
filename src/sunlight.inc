// Shadows that follow the sun. Every building, tree and bench only remembers its footprint and its height; what that throws on the ground
// is worked out from where the sun (or the moon) is, a block of city at a time, so the whole town's shadows swing round once a day.
// Included by world.cpp. The shapes also mark the picture (stencil 2), so weather.cpp can light the sunny side and the shade differently.
static std::vector<LeanVtx, RawAlloc<LeanVtx>> sunV; static float sbox[6];
static float landH(float x, float z) { const uint8_t c = cellAt(x, z); return c == C_PIER ? 2.5f : c == C_BRIDGE ? deckH(x, z) : gridH(x, z); }
static inline void sunVert(float x, float y, float z, uint8_t a) {
    sunV.push_back({x, y, z, 10, 8, 30, a}); sbox[0] = std::min(sbox[0], x); sbox[1] = std::min(sbox[1], y); sbox[2] = std::min(sbox[2], z); sbox[3] = std::max(sbox[3], x); sbox[4] = std::max(sbox[4], y); sbox[5] = std::max(sbox[5], z);
}
static bool sunBent(V3 a, V3 b, float &l) {   // does the ground leave this edge? Asked of the edge alone, so both triangles that share it cut it in the same place
    l = (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z); if (l < 26) return false; const int n = l < 90 ? 2 : l < 600 ? 4 : 8;
    for (int k = 1; k < n; k++) { const float t = k / (float)n; if (fabsf(landH(lerpf(a.x, b.x, t), lerpf(a.z, b.z, t)) + 0.15f - lerpf(a.y, b.y, t)) > 0.08f) return true; } return false;
}
static void sunTri(V3 a, V3 b, V3 c, uint8_t al, int depth) {   // on a hill: cut up until it lies along the ground
    if (depth < 9) {
        float lab, lbc, lca; const bool ab = sunBent(a, b, lab), bc = sunBent(b, c, lbc), ca = sunBent(c, a, lca); if (!ab) lab = 0; if (!bc) lbc = 0; if (!ca) lca = 0;
        if (ab || bc || ca) {
            if (lbc > lab && lbc >= lca) { V3 t = a; a = b; b = c; c = t; } else if (lca > lab && lca > lbc) { V3 t = c; c = b; b = a; a = t; }   // the longest bent side is now a-b
            V3 m = {(a.x + b.x) / 2, 0, (a.z + b.z) / 2}; m.y = landH(m.x, m.z) + 0.15f; sunTri(a, m, c, al, depth + 1); sunTri(m, b, c, al, depth + 1); return;
        }
    }
    sunVert(a.x, a.y, a.z, al); sunVert(b.x, b.y, b.z, al); sunVert(c.x, c.y, c.z, al);
}
static void sunPoly(V2 *p, int n, float y, const Rect4 *clip, bool flat, uint8_t al) {
    V2 q[24]; if (clip) for (int side = 0; side < 4 && n > 2; side++) {   // stays on its roof
        int m = 0; auto d = [&](V2 v) { return side == 0 ? v.x - clip->x0 : side == 1 ? clip->x1 - v.x : side == 2 ? v.z - clip->z0 : clip->z1 - v.z; };
        for (int i = 0; i < n && m < 22; i++) { V2 a = p[i], b = p[(i + 1) % n]; float u = d(a), v = d(b); if (u >= 0) q[m++] = a; if ((u >= 0) != (v >= 0)) { float t = u / (u - v); q[m++] = {a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}; } }
        memcpy(p, q, m * sizeof(V2)); n = m;
    }
    if (n < 3) return;
    if (y > GROUND) { for (int i = 1; i + 1 < n; i++) { sunVert(p[0].x, y, p[0].z, al); sunVert(p[i].x, y, p[i].z, al); sunVert(p[i + 1].x, y, p[i + 1].z, al); } return; }
    V3 w[24]; for (int i = 0; i < n; i++) w[i] = {p[i].x, landH(p[i].x, p[i].z) + 0.15f, p[i].z};
    for (int i = 1; i + 1 < n; i++) sunTri(w[0], w[i], w[i + 1], al, flat ? 99 : 0);
}
static void sunBuildRun(Chunk &c);
static void sunBuild(Chunk &c) { if (!stepLog) { sunBuildRun(c); return; } const double t = plat_time(); sunBuildRun(c); sunMax = std::max(sunMax, (float)(plat_time() - t) * 1000); }
struct SunAt { float kx, kz, K, str; uint8_t al; };
static SunAt sunAt() { SunAt s; weather::shadowDir(s.kx, s.kz); s.K = sqrtf(s.kx * s.kx + s.kz * s.kz); s.str = weather::sun(); s.al = (uint8_t)(62 * s.str + 0.5f); return s; }
static void sunTile(Chunk &c, int t, const SunAt &s, int *off, float (*box)[6]) {   // one tile's worth, onto the end of sunV
        const float kx = s.kx, kz = s.kz, K = s.K; const uint8_t al = s.al;
        off[t] = (int)sunV.size(); sbox[0] = sbox[1] = sbox[2] = 1e30f; sbox[3] = sbox[4] = sbox[5] = -1e30f;
        if (al > 1) for (int i = c.castOff[t]; i < c.castOff[t + 1]; i++) {
            const Caster &q = c.cast[i]; const Rect4 *clip = q.clip >= 0 ? &c.clips[q.clip] : nullptr; float h = q.h; if (K * h > 52) h = 52 / K; V2 p[24];
            if (q.kind == K_BOX) {   // a box thrown sideways is a six-sided shape
                const float ox = kx * h, oz = kz * h, xa = ox < 0 ? q.x1 : q.x0, xb = ox < 0 ? q.x0 : q.x1, za = oz < 0 ? q.z1 : q.z0, zb = oz < 0 ? q.z0 : q.z1;
                p[0] = {xa, za}; p[1] = {xa, zb}; p[2] = {xa + ox, zb + oz}; p[3] = {xb + ox, zb + oz}; p[4] = {xb + ox, za + oz}; p[5] = {xb, za}; sunPoly(p, 6, q.y, clip, c.flat, al);
            } else if (q.kind == K_LEAF) {   // a trunk, and a crown with some shape to it
                const float r = q.x1, ux = kx / K, uz = kz / K, a = r * (0.60f + 0.34f * K), b = r * 0.80f, cx = q.x0 + kx * h * 0.72f, cz = q.z0 + kz * h * 0.72f, w = 0.16f + r * 0.05f; static const float E[8][2] = {{1, 0.1f}, {0.74f, 0.72f}, {0.08f, 1}, {-0.66f, 0.76f}, {-1, 0.06f}, {-0.78f, -0.64f}, {-0.04f, -1}, {0.7f, -0.7f}};
                for (int k = 0; k < 8; k++) { const float e = 0.9f + 0.16f * ((hash2((int)(q.x0 * 4), k, (int)(q.z0 * 4)) & 63) / 63.f), u = E[k][0] * a * e, v = E[k][1] * b * e; p[k] = {cx + ux * u - uz * v, cz + uz * u + ux * v}; } sunPoly(p, 8, q.y, clip, c.flat, al);
                p[0] = {q.x0 - uz * w, q.z0 + ux * w}; p[1] = {q.x0 + uz * w, q.z0 - ux * w}; p[2] = {cx + uz * w, cz - ux * w}; p[3] = {cx - uz * w, cz + ux * w}; sunPoly(p, 4, q.y, clip, c.flat, al);
            } else if (q.kind == K_MAN) {   // somebody built into the scenery: feet, shoulders, neck, head
                static const float T[7] = {0, 0.38f, 0.72f, 0.80f, 0.85f, 0.94f, 1.02f}, W_[7] = {0.08f, 0.10f, 0.14f, 0.055f, 0.095f, 0.10f, 0.045f}; const float ux = kx / K * h, uz = kz / K * h;
                for (int k = 0; k < 6; k++) { for (int e = 0; e < 2; e++) { const float cx = q.x0 + kx * h * T[k + e], cz = q.z0 + kz * h * T[k + e], w = W_[k + e]; V2 l = {cx - uz * w, cz + ux * w}, r = {cx + uz * w, cz - ux * w}; if (e) { p[2] = r; p[3] = l; } else { p[0] = l; p[1] = r; } } sunPoly(p, 4, q.y, clip, true, al); }
            } else {   // the wall round a flat roof: a strip along each sunny side
                const float dx = clampf(fabsf(kx) * h, 0, (q.x1 - q.x0) * 0.4f), dz = clampf(fabsf(kz) * h, 0, (q.z1 - q.z0) * 0.4f), xa = kx < 0 ? q.x1 - dx : q.x0, za = kz < 0 ? q.z1 - dz : q.z0;
                p[0] = {xa, q.z0}; p[1] = {xa + dx, q.z0}; p[2] = {xa + dx, q.z1}; p[3] = {xa, q.z1}; sunPoly(p, 4, q.y, nullptr, true, al); p[0] = {q.x0, za}; p[1] = {q.x1, za}; p[2] = {q.x1, za + dz}; p[3] = {q.x0, za + dz}; sunPoly(p, 4, q.y, nullptr, true, al);
            }
        }
        memcpy(box[t], sbox, sizeof sbox);
}
static void sunSet(Chunk &c, const SunAt &s) { c.sunKX = s.kx; c.sunKZ = s.kz; c.sunA = s.str; c.sunAge = frameNo; c.sunOff[NT] = (int)sunV.size(); c.sun.uploadLean(sunV.data(), (int)sunV.size()); }
static void sunBuildRun(Chunk &c) { const SunAt s = sunAt(); sunV.clear(); for (int t = 0; t < NT; t++) sunTile(c, t, s, c.sunOff, c.sunBox); sunSet(c, s); }   // the whole block, now
// the everyday way: a tile or two a frame off to one side, and the block changes over when they're all done, so no frame ever feels it
static int sunJob = -1, sunJobT = 0; static SunAt sunJobAt; static std::vector<LeanVtx, RawAlloc<LeanVtx>> sunJobV; static int sunJobOff[NT + 1]; static float sunJobBox[NT][6];
static void sunSlice() {
    Chunk &c = chunks[sunJob]; const double t0 = plat_time(); sunV.swap(sunJobV);
    if (sunJobT < NT) { const size_t from = sunV.size(); do sunTile(c, sunJobT, sunJobAt, sunJobOff, sunJobBox); while (++sunJobT < NT && sunV.size() - from < 900 && plat_time() - t0 < 0.0008); }
    else { memcpy(c.sunOff, sunJobOff, sizeof sunJobOff); memcpy(c.sunBox, sunJobBox, sizeof sunJobBox); sunSet(c, sunJobAt); sunJob = -1; }
    sunV.swap(sunJobV); if (stepLog) sunMax = std::max(sunMax, (float)(plat_time() - t0) * 1000);
}
static void sunStart(Chunk &c) { sunJob = (int)(&c - chunks); sunJobT = 0; sunJobAt = sunAt(); sunJobV.clear(); }
static void sunAdopt(Gen &g, Chunk &c, int ci, int cj) {   // the chunk's just been built: file its casters by tile
    {   // tall ones throw theirs over the roofs next door as well as the street
        std::vector<int> big; for (size_t i = 0; i < c.boxes.size(); i++) { const Box &b = c.boxes[i]; if ((b.x1 - b.x0) * (b.z1 - b.z0) > 45 && b.top - gridH((b.x0 + b.x1) / 2, (b.z0 + b.z1) / 2) > 4) big.push_back((int)i); }
        for (int i : big) {
            if (std::find(g.noRoof.begin(), g.noRoof.end(), (size_t)i) != g.noRoof.end()) continue; const Box &lo = c.boxes[i]; if (lo.x1 - lo.x0 < 4 || lo.z1 - lo.z0 < 4) continue; int clip = -1;
            for (int j : big) { if (i == j) continue; const Box &hi = c.boxes[j]; const float d = hi.top - lo.top; if (d < 1.5f) continue; const float gx = std::max(0.f, std::max(hi.x0 - lo.x1, lo.x0 - hi.x1)), gz = std::max(0.f, std::max(hi.z0 - lo.z1, lo.z0 - hi.z1)); if (gx * gx + gz * gz > std::min(1600.f, 3.2f * d * d)) continue;
                if (clip < 0) { g.clips.push_back({lo.x0 + 0.6f, lo.z0 + 0.6f, lo.x1 - 0.6f, lo.z1 - 0.6f}); clip = (int)g.clips.size() - 1; } g.cast.push_back({hi.x0, hi.z0, hi.x1, hi.z1, d, lo.top + 0.06f, (int16_t)clip, K_BOX}); }
        }
    }
    static std::vector<int> key; const float T = CHUNK / TG; int cnt[NT + 1] = {0}; key.resize(g.cast.size());
    for (size_t i = 0; i < g.cast.size(); i++) { const Caster &q = g.cast[i]; float x = q.kind == K_LEAF || q.kind == K_MAN ? q.x0 : (q.x0 + q.x1) / 2, z = q.kind == K_LEAF || q.kind == K_MAN ? q.z0 : (q.z0 + q.z1) / 2; int tx = (int)clampf((x - ci * CHUNK) / T, 0, TG - 1), tz = (int)clampf((z - cj * CHUNK) / T, 0, TG - 1); key[i] = tz * TG + tx; cnt[key[i] + 1]++; }
    for (int t = 0; t < NT; t++) cnt[t + 1] += cnt[t]; memcpy(c.castOff, cnt, sizeof cnt); c.cast.resize(g.cast.size()); for (size_t i = 0; i < g.cast.size(); i++) c.cast[cnt[key[i]]++] = g.cast[i]; c.clips = g.clips;
    float lo = 1e9f, hi = -1e9f; for (float z = cj * CHUNK - 48; z <= (cj + 1) * CHUNK + 48; z += 16) for (float x = ci * CHUNK - 48; x <= (ci + 1) * CHUNK + 48; x += 16) { float y = height(x, z); lo = std::min(lo, y); hi = std::max(hi, y); } c.flat = hi - lo < 0.2f;
    memset(c.sunOff, 0, sizeof c.sunOff); c.sunKX = 1e9f;   // it's still well out of sight: its shadows can wait their turn
}
static float sunStale(const Chunk &c, float kx, float kz, float str) { float dx = kx - c.sunKX, dz = kz - c.sunKZ; return 30 * sqrtf(dx * dx + dz * dz) + fabsf(str - c.sunA) * 6; }   // how far the tip of a 30 m tower's shadow has moved
static void sunTick() {   // called once a frame: the city in view keeps up with the sun, one block at a time
    float kx, kz; weather::shadowDir(kx, kz); const float str = weather::sun(); int done = 0; static int wait = 0; wait--; if (sunJob >= 0) { sunSlice(); return; }
    for (int v = 0; v < nVis && done < 2; v++) { Chunk &c = chunks[visList[v]]; if (sunStale(c, kx, kz, str) > 1.2f) { sunBuild(c); done++; } }   // the clock jumped
    if (done || wait > 0) return; float worst = 0.075f; Chunk *w = nullptr; for (int v = 0; v < nVis; v++) { Chunk &c = chunks[visList[v]]; float s = sunStale(c, kx, kz, str); if (s > worst) { worst = s; w = &c; } }
    if (w) { sunStart(*w); wait = 3; } else for (int k = 0; k < 4; k++) { static int i = 0; i = (i + 1) % (NCH * NCH); Chunk &c = chunks[i]; if (c.loaded && sunStale(c, kx, kz, str) > 0.5f) { sunStart(c); wait = 3; break; } }   // then whatever's out of sight
}
void shadowMark(int what) {   // 2: the city's own, 1: cars and people (never darken what's dark already), -1: solid things, which wipe off a 1 they stand in front of (so nobody's coloured by their own shadow), 0: done
    if (!what) { glStencilMask(0xFF); glDisable(GL_STENCIL_TEST); return; } glEnable(GL_STENCIL_TEST); glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    if (what < 0) { glStencilMask(1); glStencilFunc(GL_ALWAYS, 0, 0xFF); } else { glStencilMask(0xFF); glStencilFunc(GL_GREATER, what, 3); }
}
static void sunDraw() {
    if (weather::sun() < 0.04f) return; shadowMark(2);
    for (int j = 0; j < NCH; j++) for (int i = 0; i < NCH; i++) {
        Chunk &c = chunks[j * NCH + i]; if (!c.loaded || !c.sun.n) continue; { float x0 = i * CHUNK - 52, z0 = j * CHUNK - 52, qx = clampf(viewX, x0, x0 + CHUNK + 104), qz = clampf(viewZ, z0, z0 + CHUNK + 104); if ((qx - viewX) * (qx - viewX) + (qz - viewZ) * (qz - viewZ) > viewR * viewR) continue; }
        int rs = -1, re = -1; bool bound = false; auto out = [&]() { if (rs < 0) return; if (!bound) { c.sun.bind(); bound = true; } c.sun.drawRange(rs, re - rs); rs = -1; };
        for (int t = 0; t < NT; t++) { const float *b = c.sunBox[t]; if (c.sunOff[t + 1] == c.sunOff[t] || (cull::on && !cull::box(b[0], b[1], b[2], b[3], b[4], b[5]))) continue; if (rs >= 0 && c.sunOff[t] - re <= 240) { re = c.sunOff[t + 1]; continue; } out(); rs = c.sunOff[t]; re = c.sunOff[t + 1]; }
        out(); if (bound) Mesh::unbind();
    }
    shadowMark(0);
}
void sunStat() { int n = 0, c = 0, old = 0; long v = 0; float kx, kz; weather::shadowDir(kx, kz); for (int i = 0; i < nVis; i++) { const Chunk &q = chunks[visList[i]]; n++; c += (int)q.cast.size(); v += q.sun.n; old += sunStale(q, kx, kz, weather::sun()) > 1.2f; } printf("SUN chunks %d casters %d verts %ld stale %d\n", n, c, v, old); }
