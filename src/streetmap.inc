// The map up close, for finding your way on foot: 512 m of the city round you at a metre to the pixel, with the buildings on it. The big one's 4.5 m to the pixel, which is plenty
// from a car and mush at walking pace. It's drawn a strip a frame on the side and swapped in whole, and again whenever you've walked off the middle or more of the city's turned up.
struct Near { GLuint t = 0; float x0 = 0, z0 = 0; }; static Near nearMap[2]; static int nearOn = -1, nearStep = -1; static std::vector<uint32_t> nearPx; static const int NM = 512, NR = 8, NU = 32;
unsigned nearDone = 0;   // test harness
static void nearDot(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < NM && y < NM) nearPx[y * NM + x] = c; }
static void nearRect(const Near &n, float x0, float z0, float x1, float z1, uint32_t c) {
    const int a = std::max(0, (int)floorf(x0 - n.x0 + 0.5f)), b = std::min(NM, (int)floorf(x1 - n.x0 + 0.5f)), d = std::max(0, (int)floorf(z0 - n.z0 + 0.5f)), e = std::min(NM, (int)floorf(z1 - n.z0 + 0.5f)); for (int y = d; y < e; y++) for (int x = a; x < b; x++) nearPx[y * NM + x] = c;
}
static uint32_t dot(RGB c) { const uint8_t q[4] = {c.r, c.g, c.b, 255}; uint32_t o; memcpy(&o, q, 4); return o; }
static void nearRow(const Near &n, int y) {
    static const RGB K[10] = {rgb(122, 196, 226), rgb(255, 255, 255), rgb(229, 220, 205), rgb(213, 203, 188), rgb(158, 206, 134), rgb(246, 226, 168), rgb(206, 178, 142), rgb(240, 128, 116), rgb(222, 213, 199), rgb(229, 220, 205)}; static uint32_t C[10]; if (!C[0]) for (int i = 0; i < 10; i++) C[i] = dot(K[i]);
    const float wz = (n.z0 + y + 0.5f) / CELL - 0.5f; const int iz = (int)floorf(wz); const float fz = wz - iz; uint32_t *o = &nearPx[y * NM];
    auto at = [&](int cx, int cz) -> uint8_t { if (cx < 0 || cz < 0 || cx >= NC || cz >= NC) return C_WATER; const uint8_t k = cells[cz * NC + cx]; return k != C_DRIVE ? k : DISTRICTS[dists[cz * NC + cx]].style == S_FOREST ? C_PARK : C_WALK; };
    // whichever of the four nearest cells has the most of it: straight edges stay straight and corners come out round. Who wins only depends on which of the four
    // are the same and how far across we are, so along a row it's worked out once for each way round that comes up
    static uint8_t won[64][CELL]; bool got[64] = {false};
    for (int x = 0; x < NM;) {
        const float wx = (n.x0 + x + 0.5f) / CELL - 0.5f; const int ix = (int)floorf(wx), p0 = (int)((wx - ix) * CELL), run = std::min(CELL - p0, NM - x); const uint8_t k[4] = {at(ix, iz), at(ix + 1, iz), at(ix, iz + 1), at(ix + 1, iz + 1)}; const int e = (k[0] == k[1]) | (k[0] == k[2]) << 1 | (k[0] == k[3]) << 2 | (k[1] == k[2]) << 3 | (k[1] == k[3]) << 4 | (k[2] == k[3]) << 5;
        if (e == 63) { const uint32_t c = C[k[0]]; for (int i = 0; i < run; i++) o[x + i] = c; x += run; continue; }
        if (!got[e]) { got[e] = true; const float f0 = (wx - ix) - p0 * (1.f / CELL); for (int q = 0; q < CELL; q++) { const float fx = f0 + q * (1.f / CELL), w[4] = {(1 - fx) * (1 - fz), fx * (1 - fz), (1 - fx) * fz, fx * fz}; int b = 0; float bw = 0; for (int i = 0; i < 4; i++) { float s = 0; for (int j = 0; j < 4; j++) if (k[j] == k[i]) s += w[j]; if (s > bw + 1e-4f) { bw = s; b = i; } } won[e][q] = (uint8_t)b; } }
        for (int i = 0; i < run; i++) o[x + i] = C[k[won[e][p0 + i]]]; x += run;
    }
}
static size_t roadAt = 0, bitAt = 0;
static bool nearRoads(const Near &n) {   // the ones off the grid, a few bends at a time, and then the alleys. True: that's the lot
    const uint32_t W = dot(rgb(255, 255, 255)), A = dot(rgb(247, 243, 234));
    for (int todo = 7; roadAt < city::drives.size(); roadAt++, bitAt = 0) { auto &d = city::drives[roadAt]; if (d.x1 < n.x0 - 16 || d.z1 < n.z0 - 16 || d.x0 > n.x0 + NM + 16 || d.z0 > n.z0 + NM + 16) continue; for (size_t &i = bitAt; i + 1 < d.p.size(); i++) {
        if (std::max(d.p[i].x, d.p[i + 1].x) < n.x0 - 16 || std::max(d.p[i].z, d.p[i + 1].z) < n.z0 - 16 || std::min(d.p[i].x, d.p[i + 1].x) > n.x0 + NM + 16 || std::min(d.p[i].z, d.p[i + 1].z) > n.z0 + NM + 16) continue; if (!todo--) return false;
        const float ax = d.p[i].x - n.x0, az = d.p[i].z - n.z0, bx = d.p[i + 1].x - n.x0 - ax, bz = d.p[i + 1].z - n.z0 - az, l2 = std::max(1e-5f, bx * bx + bz * bz), R = d.half + 0.3f;
        for (int y = std::max(0, (int)(std::min(az, az + bz) - R - 1)); y <= std::min(NM - 1, (int)(std::max(az, az + bz) + R + 1)); y++) for (int x = std::max(0, (int)(std::min(ax, ax + bx) - R - 1)); x <= std::min(NM - 1, (int)(std::max(ax, ax + bx) + R + 1)); x++) {
            const float px = x + 0.5f - ax, pz = y + 0.5f - az, t = clampf((px * bx + pz * bz) / l2, 0, 1), ex = px - bx * t, ez = pz - bz * t; if (ex * ex + ez * ez < R * R) nearPx[y * NM + x] = W; } } }
    for (int bz = (int)(n.z0 / BLOCK) - 1; bz <= (int)((n.z0 + NM) / BLOCK); bz++) for (int bx = (int)(n.x0 / BLOCK) - 1; bx <= (int)((n.x0 + NM) / BLOCK); bx++) { const Alley &a = alleyOf(bx, bz); if (!a.on) continue; const float q = a.w / 2; if (a.ns) nearRect(n, a.c - q, a.a0, a.c + q, a.a1, A); else nearRect(n, a.a0, a.c - q, a.a1, a.c + q, A); }
    return true;
}
static void nearHouses(const Near &n, int i, int j, bool line) {   // the outlines of the whole lot first, then the insides, so that a building made of six boxes is still one building
    if (i < 0 || j < 0 || i >= NCH || j >= NCH) return; const Chunk &c = chunks[j * NCH + i]; if (!c.loaded) return; const uint32_t E = dot(rgb(140, 127, 114)), F = dot(rgb(188, 175, 160));
    for (const Box &b : c.boxes) { const float w = b.x1 - b.x0, d = b.z1 - b.z0; if (w < 3 || d < 3 || w * d < 22 || w > 150 || d > 150) continue; const float mx = (b.x0 + b.x1) / 2, mz = (b.z0 + b.z1) / 2; if (b.top - height(mx, mz) < 3 || cellAt(mx, mz) == C_WATER) continue; if (line) nearRect(n, b.x0 - 1, b.z0 - 1, b.x1 + 1, b.z1 + 1, E); else nearRect(n, b.x0, b.z0, b.x1, b.z1, F); }
}
GLuint streetMap(float x, float z, float reach, bool work, float &x0, float &z0) {   // reach: how far off the middle it has to go. 0: not this time
    static unsigned lastLoads = 0; static double lastAt = -9; const float half = NM / 2.f;
    if (work && nearStep < 0 && cells) {
        const Near *q = nearOn >= 0 ? &nearMap[nearOn] : 0; const float off = q ? std::max(fabsf(q->x0 + half - x), fabsf(q->z0 + half - z)) : 1e9f; const bool more = nearLoads != lastLoads && plat_time() - lastAt > 1.5;
        if (off > 26 || more) { Near &n = nearMap[nearOn == 0 ? 1 : 0]; n.x0 = floorf(x - half); n.z0 = floorf(z - half); if (nearPx.empty()) nearPx.resize(NM * NM); if (!n.t) n.t = makeTexture(NM, NM, nearPx.data(), true, false); nearStep = 0; roadAt = bitAt = 0; lastLoads = nearLoads; }
    }
    if (nearStep >= 0) {
        Near &n = nearMap[nearOn == 0 ? 1 : 0]; const int B = NM / NR; const int ci = (int)floorf(n.x0 / CHUNK), cj = (int)floorf(n.z0 / CHUNK), W = 4; int s = nearStep++;
        if (s < B) for (int y = s * NR; y < (s + 1) * NR; y++) nearRow(n, y); else if (s == B) { if (!nearRoads(n)) nearStep--; } else if ((s -= B + 1) < W * 2) for (int k = 0; k < W; k++) nearHouses(n, ci + k, cj + s % W, s < W);
        else if ((s -= W * 2) < NM / NU) { sfSync(); glBindTexture(GL_TEXTURE_2D, n.t); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, s * NU, NM, NU, GL_RGBA, GL_UNSIGNED_BYTE, &nearPx[s * NU * NM]); }
        else { nearOn = nearOn == 0 ? 1 : 0; nearStep = -1; lastAt = plat_time(); nearDone++; }
    }
    if (nearOn < 0) return 0; const Near &q = nearMap[nearOn]; if (std::max(fabsf(q.x0 + half - x), fabsf(q.z0 + half - z)) + reach > half - 1) return 0; x0 = q.x0; z0 = q.z0; return q.t;
}
// what it costs to walk over: a pavement's one. 0: there's no way through there. Roads get crossed at the corner, where the stripes are, not out between two parked cars
float footing(float x, float z) {
    const int c = cellAt(x, z); float k = 1; switch (c) { case C_WATER: return 0; case C_ROAD: { const float mx = fmodf(x, BLOCK), mz = fmodf(z, BLOCK); const bool ns = mx < 16, ew = mz < 16; const float t = ns ? mz : mx; k = ns && ew ? 2.4f : t < 24 || t > 88 ? 1.2f : 3.4f; break; } case C_DRIVE: k = 1.8f; break; case C_BRIDGE: k = 1.4f; break; case C_PARK: k = 1.15f; break; case C_BEACH: k = 1.3f; break; case C_LOT: if (!alleyIn(x - 0.4f, z - 0.4f, x + 0.4f, z + 0.4f)) return 0; return 1.05f; default: break; }
    if (c == C_ROAD || c == C_DRIVE) return k; const float r = 0.75f, w = 1.9f, y = height(x, z) + 0.7f; bool in = false, by = false;   // things standing in the way: round a bench on the pavement, and not through the middle of a bandstand. Best not right along a wall either: that's where people stand about
    for (int j = std::max(0, (int)((z - 12) / CHUNK)); j <= std::min(NCH - 1, (int)((z + 12) / CHUNK)) && !in; j++) for (int i = std::max(0, (int)((x - 12) / CHUNK)); i <= std::min(NCH - 1, (int)((x + 12) / CHUNK)) && !in; i++) if (chunks[j * NCH + i].loaded)   // a lamp post on the corner can belong to next door
        forBoxes(chunks[j * NCH + i], x - w, z - w, x + w, z + w, [&](const Box &b) { if (b.top <= y || b.x1 < x - w || b.x0 > x + w || b.z1 < z - w || b.z0 > z + w) return false; by = true; in = b.x1 > x - r && b.x0 < x + r && b.z1 > z - r && b.z0 < z + r; return in; });
    if (in) return c == C_WALK ? 6 : 0; if (by && c != C_LOT) k += 0.7f;
    return k;
}
