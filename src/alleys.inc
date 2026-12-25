// Which blocks have a way through the middle. Asked by the buildings (leave a gap), by everything that fills gaps (don't), by the bins and by the camera.
// Nothing here is stored: the same question about the same block always gets the same answer.
struct Alley { bool on; bool ns; float c, w, a0, a1; };   // ns: runs north-south at x = c, from z = a0 to a1. Otherwise east-west at z = c
static const float SOUTH = 2540;   // the half of town that used to be houses, houses and houses
// ---- the high streets down there: shops on both sides, a gate at each end
struct Strip { bool vert; int line, from, to; const char *name; RGB paint; };
static const Strip STRIPS[] = {{true, 26, 28, 38, "LOWER MESS", rgb(236, 118, 60)}, {true, 35, 27, 34, "TURD STREET", rgb(70, 160, 170)}, {false, 32, 3, 12, "TARAVALUE VILLAGE", rgb(66, 150, 190)}, {false, 40, 13, 24, "OCEANISH", rgb(60, 150, 130)},
    {false, 36, 21, 32, "SLOTH HEIGHTS", rgb(150, 96, 176)}, {false, 46, 11, 24, "THE END OF THE LINE", rgb(214, 74, 84)}, {true, 9, 30, 38, "SUNSET-ISH STRIP", rgb(240, 160, 50)}, {true, 20, 40, 46, "THE EXCELSI-OR-ELSE", rgb(90, 130, 210)}};
static bool stripEdge(const Strip &s, int k) { return s.vert ? city::v(s.line, k) : city::h(k, s.line); }
static int stripOn(bool vert, int bx, int bz) { for (size_t i = 0; i < sizeof STRIPS / sizeof STRIPS[0]; i++) { const Strip &s = STRIPS[i]; if (s.vert == vert && (vert ? bx : bz) == s.line && (vert ? bz : bx) >= s.from && (vert ? bz : bx) < s.to && stripEdge(s, vert ? bz : bx)) return (int)i; } return -1; }
static int stripBy(int bx, int bz, int *side = 0) {   // a block that backs onto one. side: 0 west 1 north 2 east 3 south, as sideFace has it
    int r = stripOn(true, bx, bz); if (r >= 0) { if (side) *side = 0; return r; } r = stripOn(true, bx + 1, bz); if (r >= 0) { if (side) *side = 2; return r; }
    r = stripOn(false, bx, bz); if (r >= 0) { if (side) *side = 1; return r; } r = stripOn(false, bx, bz + 1); if (r >= 0 && side) *side = 3; return r;
}
static bool rowsAlongX(int bx, int bz, int di) {   // fronts go on the sides that have a street, and on the high street first
    int sd = 0; if (stripBy(bx, bz, &sd) >= 0) return sd & 1; const int ew = city::h(bx, bz) + city::h(bx, bz + 1), ns = city::v(bx, bz) + city::v(bx + 1, bz);
    return ew != ns ? ew > ns : di == 1 || di == 2 ? false : (hash2(bx, bz, 7) & 1) != 0;
}
static bool lotFree(float x0, float z0, float x1, float z1);
static Alley alleyPlan(int bx, int bz) {
    Alley a = {}; const int di = districtAt(bx * BLOCK + 56.f, bz * BLOCK + 56.f); if (di < 0) return a; const Style st = DISTRICTS[di].style; if (st != S_ROW && st != S_MID && st != S_WARE) return a;
    const uint32_t h = hash2(bx, bz, 20261); const bool south = bz * BLOCK > SOUTH; if ((int)(h % 100) >= (south ? 72 : st == S_ROW ? 40 : 60)) return a;
    float X0, Z0, X1, Z1; blockRect(bx, bz, X0, Z0, X1, Z1); const float W = X1 - X0; a.w = 5.8f; a.ns = true; a.c = (X0 + X1) / 2;
    if (st == S_ROW) { a.ns = rowsAlongX(bx, bz, di); const float o = ((h >> 8 & 63) / 63.f - 0.5f) * 22; a.c = (a.ns ? X0 + X1 : Z0 + Z1) / 2 + o; }
    else { Rng t(hash2(bx, bz, 1234)); if (st == S_MID) { const int nx = W > 80 ? 4 : t.i(2, 3); a.c = X0 + (nx / 2) * W / nx; } else { if (t.i(1, 2) != 2) return a; if (di == 7) for (int k = 0; k < 4; k++) { const float dx = k == 0 ? 1.f : k == 1 ? -1.f : 0.f, dz = k == 2 ? 1.f : k == 3 ? -1.f : 0.f; if (isWater(X0 + 32 + dx * 64, Z0 + 32 + dz * 64) || isWater(X0 + 32 + dx * 90, Z0 + 32 + dz * 90)) return a; } } }
    a.a0 = a.ns ? Z0 : X0; a.a1 = a.ns ? Z1 : X1; if (a.a1 - a.a0 < 40) return a;
    for (int e = 0; e < 2; e++) { const float t = e ? a.a1 + 4 : a.a0 - 4; if (cellAt(a.ns ? a.c : t, a.ns ? t : a.c) != C_WALK) return a; }   // comes out on a pavement at both ends
    const float q = a.w / 2 + 0.2f; for (float t = a.a0; t < a.a1 - 0.5f; t += 8) { const float e = std::min(t + 8, a.a1); if (a.ns ? !lotFree(a.c - q, t, a.c + q, e) : !lotFree(t, a.c - q, e, a.c + q)) return a; }
    a.on = true; return a;
}
static const Alley &alleyOf(int bx, int bz) {
    static Alley all[NC / 12][NC / 12]; static uint8_t known[NC / 12][NC / 12]; static int seen = -1; const int at = rob::layoutCount() * 64 + gangs::hideoutCount(); static const Alley none = {};
    if (bx < 0 || bz < 0 || bx >= NC / 12 || bz >= NC / 12) return none; if (at != seen) { seen = at; memset(known, 0, sizeof known); }
    if (!known[bz][bx]) { known[bz][bx] = 1; all[bz][bx] = Alley{}; all[bz][bx] = alleyPlan(bx, bz); } return all[bz][bx];
}
static bool alleyBin(int bx, int bz, float &x, float &z, float &h) {   // the big bin worth looking in: x, z, and which way it's pushed (extras.cpp puts it there)
    const Alley &a = alleyOf(bx, bz); if (!a.on) return false; const uint32_t q = hash2(bx, bz, 515); const float t = lerpf(a.a0, a.a1, (q >> 4 & 1) ? 0.30f : 0.70f), e = q & 1 ? 1.f : -1.f, o = a.c + e * (a.w / 2 - 1.1f);
    if (a.ns) { x = o; z = t; h = e > 0 ? PI / 2 : -PI / 2; } else { x = t; z = o; h = e > 0 ? 0 : PI; } return true;
}
static bool alleyIn(float x0, float z0, float x1, float z1) {   // does this rectangle stand in one?
    const int bx = (int)((x0 + x1) / 2 / BLOCK), bz = (int)((z0 + z1) / 2 / BLOCK); const Alley &a = alleyOf(bx, bz); if (!a.on) return false;
    const float q = a.w / 2 - 0.05f; return a.ns ? x1 > a.c - q && x0 < a.c + q && z1 > a.a0 && z0 < a.a1 : z1 > a.c - q && z0 < a.c + q && x1 > a.a0 && x0 < a.a1;
}
static bool alleyMouth(int bx, int bz, float x0, float z0, float x1, float z1) {   // the pavement in front of either end: nobody parks a bus shelter there
    const Alley &a = alleyOf(bx, bz); if (!a.on) return false; const float q = a.w / 2 + 0.4f; return a.ns ? x1 > a.c - q && x0 < a.c + q : z1 > a.c - q && z0 < a.c + q;
}
