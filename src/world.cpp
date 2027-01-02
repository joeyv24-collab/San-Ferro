#include "par.h"
#include <atomic>
#include "fetch.h"
#include "town.h"
#include "world.h"
#include "shade.h"
#include "citymap.h"
#include "town_art.h"
#include "game.h"
#include "platform.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <functional>

namespace world {

const District DISTRICTS[] = {
    {"Fort Vista",      1440, 1130, S_FOREST, rgb(150,140,120), rgb(170,160,140), rgb(120,100, 80), 0},
    {"Fog Row",          900, 1740, S_ROW,    rgb(160,175,190), rgb(190,190,175), rgb(140,160,170), 0},
    {"Sunset Shelf",     860, 2860, S_ROW,    rgb(235,215,175), rgb(215,230,205), rgb(240,200,190), 0},
    {"Golden Fields",    990, 2160, S_FOREST, rgb(120,150, 90), rgb(120,150, 90), rgb(120,150, 90), 0},
    {"Hashbury",        2010, 2100, S_ROW,    rgb(220,160,200), rgb(150,200,210), rgb(240,210,120), 2},
    {"Twin Crowns",     1850, 2720, S_SPARSE, rgb(200,190,170), rgb(180,170,160), rgb(210,200,185), 0},
    {"Mission Flats",   2690, 2620, S_ROW,    rgb(240,140, 60), rgb( 90,180,170), rgb(190,110,200), 3},
    {"Bayview Docks",   3660, 3380, S_WARE,   rgb(130,140,150), rgb(170,120, 90), rgb(110,120,110), 3},
    {"Market South",    3130, 1860, S_WARE,   rgb(160, 90, 70), rgb(140,130,120), rgb(180,150,110), 3},
    {"Ferro Financial", 3260, 1400, S_TOWER,  rgb(120,140,165), rgb(170,180,190), rgb( 90,110,130), 2},
    {"Lantern District",3000, 1300, S_MID,    rgb(200, 50, 45), rgb( 60,140,100), rgb(235,215,170), 1},
    {"Nob Knoll",       2700, 1360, S_MID,    rgb(225,210,180), rgb(200,190,170), rgb(180,170,150), 2},
    {"Pier Row",        2760,  900, S_WARE,   rgb(120,150,160), rgb(170,160,140), rgb(140, 90, 70), 1},
    {"Signal Hill",     3060, 1010, S_ROW,    rgb(230,220,200), rgb(200,210,220), rgb(220,200,170), 0},
    {"Harbor Lights",   2230, 1010, S_ROW,    rgb(240,235,220), rgb(220,225,235), rgb(235,220,200), 2},
    {"Fillmore Rise",   2310, 1600, S_MID,    rgb(170,120,100), rgb(200,180,150), rgb(150,140,160), 0},
    {"Lakeview",        1180, 3800, S_ROW,    rgb(200,200,180), rgb(180,200,190), rgb(220,190,170), 3},
    {"Outer Nowhere",   2560, 3560, S_ROW,    rgb(225,190,150), rgb(170,195,205), rgb(210,205,150), 3},
    {"Catpatch",        3440, 2440, S_WARE,   rgb(178,104, 78), rgb(120,140,150), rgb(200,170,120), 2},
    {"Pleasure Island", 4160, 1300, S_FOREST, rgb(170,170,160), rgb(170,170,160), rgb(170,170,160), 3},
    {"Alcatrash",       2590,  210, S_FOREST, rgb(170,170,160), rgb(170,170,160), rgb(170,170,160), 3},
    {"Vista Point",     1240,   60, S_FOREST, rgb(170,170,160), rgb(170,170,160), rgb(170,170,160), 0},
};
const int NDIST = sizeof(DISTRICTS) / sizeof(DISTRICTS[0]);
// what people round here drive: vans with flowers on up in Hashbury, long low things in the Mission, candy paint and big rims in the south, whatever a start-up
// bought itself downtown, and somebody's whole flat parked by the beach. Percent of everything on the road. 0: same as anybody
// and what they ride. Fixies where there's coffee, scooters where there's money, a divorce outside every bar on the waterfront, and dirt bikes where nobody's going to stop you
int localBike(int d, float k) {
    const char *n = d >= 0 && d < NDIST ? DISTRICTS[d].name : ""; auto is = [&](const char *t) { return strstr(n, t) != 0; }; static const float W[5][5] = {{46, 24, 12, 8, 10}, {30, 44, 16, 6, 4}, {14, 12, 12, 52, 10}, {10, 12, 26, 14, 38}, {28, 26, 20, 14, 12}};
    const int r = is("Hashbury") || is("Mission") || is("Fillmore") || is("Twin") ? 0 : is("Financial") || is("Market") || is("Nob") || is("Harbor") || is("Signal") ? 1 : is("Pier") || is("Catpatch") || is("Lantern") ? 2 : is("Bayview") || is("Outer") || is("Lakeview") || is("Sunset") ? 3 : 4;
    k *= 100; for (int i = 0; i < 5; i++) if ((k -= W[r][i]) < 0) return CAR_NOBRAKES + i; return CAR_MOPEY;
}
int localCar(int d, float k, bool parked) {
    struct W { uint8_t type, pc; }; static const W T[19][5] = {
        {{CAR_VIRTUE, 12}, {CAR_WAYNO, 9}, {CAR_TOASTR, 8}, {CAR_RAGAZZA, 4}}, {{CAR_VIRTUE, 14}, {CAR_LANDLORD, 8}, {CAR_DAYDREAM, 8}, {CAR_CROUTON, 8}}, {{CAR_DAYDREAM, 14}, {CAR_LANDLORD, 12}, {CAR_VIRTUE, 10}, {CAR_CROUTON, 6}}, {{CAR_DAYDREAM, 14}, {CAR_VIRTUE, 10}, {CAR_LANDLORD, 8}, {CAR_CROUTON, 6}},
        {{CAR_DAYDREAM, 20}, {CAR_VIRTUE, 12}, {CAR_LANDLORD, 6}, {CAR_CROUTON, 5}}, {{CAR_VIRTUE, 16}, {CAR_CROUTON, 12}, {CAR_TOASTR, 8}, {CAR_WAYNO, 6}}, {{CAR_SUAVE, 20}, {CAR_SOFA, 10}, {CAR_VIRTUE, 8}, {CAR_SHUTTLE, 5}, {CAR_THUNDER, 4}}, {{CAR_SOFA, 26}, {CAR_THUNDER, 10}, {CAR_SUAVE, 8}, {CAR_LANDLORD, 8}},
        {{CAR_WAYNO, 16}, {CAR_TOASTR, 10}, {CAR_VIRTUE, 8}, {CAR_SHUTTLE, 7}, {CAR_THUNDER, 3}}, {{CAR_WAYNO, 16}, {CAR_TOASTR, 10}, {CAR_SHUTTLE, 6}, {CAR_RAGAZZA, 4}}, {{CAR_CROUTON, 18}, {CAR_VIRTUE, 6}, {CAR_WAYNO, 6}, {CAR_SUAVE, 4}}, {{CAR_WAYNO, 14}, {CAR_TOASTR, 12}, {CAR_VIRTUE, 6}, {CAR_RAGAZZA, 5}},
        {{CAR_CROUTON, 10}, {CAR_WAYNO, 10}, {CAR_DAYDREAM, 8}, {CAR_SHUTTLE, 4}}, {{CAR_CROUTON, 16}, {CAR_VIRTUE, 10}, {CAR_TOASTR, 8}, {CAR_WAYNO, 6}}, {{CAR_TOASTR, 14}, {CAR_WAYNO, 10}, {CAR_VIRTUE, 8}, {CAR_RAGAZZA, 6}}, {{CAR_SOFA, 12}, {CAR_VIRTUE, 10}, {CAR_THUNDER, 8}, {CAR_SUAVE, 5}},
        {{CAR_SOFA, 14}, {CAR_THUNDER, 10}, {CAR_VIRTUE, 6}, {CAR_CROUTON, 4}}, {{CAR_SOFA, 20}, {CAR_SUAVE, 12}, {CAR_THUNDER, 8}, {CAR_LANDLORD, 5}}, {{CAR_LANDLORD, 12}, {CAR_THUNDER, 8}, {CAR_WAYNO, 8}, {CAR_VIRTUE, 8}, {CAR_SHUTTLE, 5}}};
    if (d < 0 || d > 18) return k < 0.04f ? (int)CAR_CROUTON : k < 0.10f ? (int)CAR_VIRTUE : 0; float at = 0; for (const W &w : T[d]) { at += w.pc * 0.01f; if (w.pc && k < at) return parked && w.type == CAR_SHUTTLE ? 0 : w.type; } return 0;   // (they don't park. They idle)
}
const char *districtName(int d) { return d >= 0 && d < NDIST ? DISTRICTS[d].name : ""; }

static uint8_t *cells, *dists;
static float *H;          // (NC+1)^2 vertex heights
static float gateZ0 = 150, gateZ1 = 752, bayX0 = 3500, bayX1 = 4050, bayX2 = 4296;   // shores of the two bridges
static uint8_t *cut;      // a water cell with land on two sides gets its inner corner filled, so the coast runs at an angle instead of in steps (1 NW 2 NE 3 SE 4 SW)
static uint8_t *seaD;     // metres to the nearest shore / 4, per cell (0 = land): sea.inc
static uint8_t *over;     // a drive's asphalt covers (part of) this cell
using city::reserved;
const int NFAC = 5;   // flats, brick, works, glass, stucco
static uint64_t mapSum = 0; static uint64_t fnv(const void *d, size_t n, uint64_t h = 1469598103934665603ull);
static const int MM = 1024; static std::vector<uint8_t> mapPx;   // the map, till it goes on the card
static GLuint miniTex, facadeTex[NFAC][2], litTex[NFAC], waterTex, glintTex, glowTex, poolTex;
// ground materials: each a tiling detail texture multiplied by the vertex colour
enum { G_ASPHALT, G_PAVING, G_GRASS, G_GRAVEL, G_PLANKS, G_SAND, G_ROOF, NGT };
static GLuint groundTex[NGT];
static const float GROUND_SCALE[NGT] = {16.f, 8.f, 12.f, 8.f, 4.f, 12.f, 12.f};   // metres per texture repeat
static std::vector<Spawn> spawns, pickupSpawns;

struct Hill { float x, z, r, h; };
static const Hill HILLS[] = {
    {2816,1330,230,46},{2684,1060,150,34},{3040,1010,150,46},{2262,1400,300,42},{2104,2230,140,34},{1905,2600,250,92},{1735,2550,200,62},{1742,3138,200,58},
    {1338,2610,190,44},{3190,2430,200,40},{2816,2984,180,50},{3850,3480,230,36},{2684,3783,280,40},{2500,4700,700,66},{1443,1319,280,38},{520,1580,210,36},
    {1240,10,200,60},{4170,1470,110,44},{2590,215,90,60}};
static const float SIGX = 3040, SIGZ = 1010;   // where the Signal Hill steps start if town.cpp found no room for its tower
static inline uint8_t &C(int cx, int cz) { return cells[cz * NC + cx]; }
// Ferro Creek (block row 28, lz 48..64), from the lots of block column 32 out to the bay
static const float CRK_X0 = 32 * 96 + 24, CRK_Z0 = 28 * 96 + 48, CRK_Z1 = 28 * 96 + 64;
static const int CRK_GAP_A = 34, CRK_GAP_B = 36;     // dead-end streets (ramp southbound / northbound)
static bool creekWater(float x, float z) { return x > CRK_X0 && x < 3700 && z >= CRK_Z0 && z < CRK_Z1; }
static bool creekBank(float x, float z) { return x > CRK_X0 && x < 3700 && z >= CRK_Z0 - 24 && z < CRK_Z1 + 24; }
uint8_t cellAt(float x, float z) {
    if (x < 0 || z < 0) return C_WATER; const int cx = (int)(x * (1.f / CELL)), cz = (int)(z * (1.f / CELL));
    return (unsigned)cx >= (unsigned)NC || (unsigned)cz >= (unsigned)NC ? (uint8_t)C_WATER : C(cx, cz);   // wherever anybody thinks they are
}
int districtAt(float x, float z) {
    int cx = (int)(x / CELL), cz = (int)(z / CELL);
    if (cx < 0 || cz < 0 || cx >= NC || cz >= NC) return -1;
    return dists[cz * NC + cx];
}
static float deckH(float x, float z) {
    if (z < 900 && x < 1700) return lerpf(4.f, 38.f, smooth(std::min(gateZ1 - z, z - gateZ0) / 160.f));   // the Golden one, up and over
    if (x < bayX1 + 20) return lerpf(4.f, 32.f, smooth(std::min(x - bayX0, bayX1 - x) / 150.f));               // the bay one, out to the island
    return lerpf(4.f, 32.f, smooth((x - bayX2) / 150.f));                                                  // and the half nobody finished
}
void creekJumps(float &xa, float &xb, float &z0, float &z1) { xa = CRK_GAP_A * 96 + 8.f; xb = CRK_GAP_B * 96 + 8.f; z0 = CRK_Z0; z1 = CRK_Z1; }
static float gridH(float x, float z) {
    float fx = clampf(x / CELL, 0, NC - 0.001f), fz = clampf(z / CELL, 0, NC - 0.001f);
    int ix = (int)fx, iz = (int)fz; float tx = fx - ix, tz = fz - iz;
    float a = H[iz * (NC + 1) + ix], b = H[iz * (NC + 1) + ix + 1], c = H[(iz + 1) * (NC + 1) + ix], d = H[(iz + 1) * (NC + 1) + ix + 1];
    return tx + tz > 1 ? d + (c - d) * (1 - tx) + (b - d) * (1 - tz) : a + (b - a) * tx + (c - a) * tz;   // the same two triangles the ground is drawn with, so paint and feet sit on it exactly
}
}
namespace act { float rampH(float x, float z); }
namespace world {
// how far (x,z) is inside a cut cell's land triangle, in metres (negative: out over the water)
static float cutDepth(int cx, int cz, float x, float z) {
    float u = x / CELL - cx, v = z / CELL - cz; int k = cut[cz * NC + cx]; if (k == 2 || k == 3) u = 1 - u; if (k == 3 || k == 4) v = 1 - v;
    return (1 - u - v) * CELL * 0.7071f;
}
static float cutH(int cx, int cz, float x, float z) {   // the triangle's own plane: the fourth corner is out at sea and would drag it down
    float u = x / CELL - cx, v = z / CELL - cz; int k = cut[cz * NC + cx], ox = k == 2 || k == 3, oz = k == 3 || k == 4; if (ox) u = 1 - u; if (oz) v = 1 - v;
    auto h = [&](int a, int b) { return H[(cz + (oz ? 1 - b : b)) * (NC + 1) + cx + (ox ? 1 - a : a)]; }; float o = h(0, 0); return o + (h(1, 0) - o) * u + (h(0, 1) - o) * v;
}
float height(float x, float z) {
    uint8_t c = cellAt(x, z);
    if (c == C_WATER && cut) { int cx = (int)floorf(x / CELL), cz = (int)floorf(z / CELL); if (cx >= 0 && cz >= 0 && cx < NC && cz < NC && cut[cz * NC + cx]) return cutH(cx, cz, x, z); }
    if (c == C_PIER) return 2.5f + act::rampH(x, z);
    if (c == C_BRIDGE) return deckH(x, z);
    return gridH(x, z) + act::rampH(x, z);
}
bool isWater(float x, float z) { return cellAt(x, z) == C_WATER; }
struct Chunk;

// every painted sheet genTextures() is going to ask for, so the reader can be fetching them meanwhile
void wants() {
    wantTexture("water"); wantTexture("glint"); for (int s = 0; s < NFAC; s++) { char n[24]; snprintf(n, sizeof n, "front%d", s); wantTexture(n, 1, 2); wantTexture(n, 2, 4); snprintf(n, sizeof n, "glow%d", s); wantTexture(n); }
    for (const char *n : {"asphalt", "paving", "grass", "gravel", "planks", "sand", "roof"}) wantTexture(n); wantTextures();
}
void paint() {   // the textures: nothing that's laid out or built needs them, only drawing does
    static uint8_t px[64 * 64 * 4];

    // ---- ground detail textures (values near white: they tint, not replace)
    auto noise = [](int x, int y, int s, int per) {   // tileable value noise, 0..1
        auto h = [&](int i, int j) { return (hash2((i % per + per) % per, (j % per + per) % per, s) & 255) / 255.f; };
        float fx = x * per / 64.f, fy = y * per / 64.f; int ix = (int)fx, iy = (int)fy; float tx = fx - ix, ty = fy - iy;
        tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty);
        return (h(ix, iy) * (1 - tx) + h(ix + 1, iy) * tx) * (1 - ty) + (h(ix, iy + 1) * (1 - tx) + h(ix + 1, iy + 1) * tx) * ty;
    };
    static const char *GN[NGT] = {"asphalt", "paving", "grass", "gravel", "planks", "sand", "roof"};
    for (int m = 0; m < NGT; m++) {
        if ((groundTex[m] = paintedTexture(GN[m]))) continue;   // the hand-painted set: worn asphalt, cracked slabs, stained brick. What follows is for when it's gone missing
        for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
            uint8_t *p = &px[(y * 64 + x) * 4];
            float n1 = noise(x, y, m * 7 + 1, 8), n2 = noise(x, y, m * 7 + 2, 32), spk = (hash2(x, y, m + 50) & 255) / 255.f;
            float v = 1, r = 1, g = 1, b = 1;
            switch (m) {
            case G_ASPHALT: {
                v = n1 > 0.62f ? 0.965f : n1 < 0.2f ? 0.885f : 0.925f;        // three flat tones, like a painted backdrop
                float crack = fabsf(sinf(x * 0.21f + n1 * 6) * 9 - (y - 32) * 0.4f);
                if (crack < 0.5f && n2 > 0.72f) v -= 0.13f;                // the odd crack
            } break;
            case G_PAVING: {
                int tx = x % 16, ty = y % 16;
                float tile = 0.92f + ((hash2(x / 16, y / 16, 7) & 15) / 15.f) * 0.08f;
                v = (tx == 0 || ty == 0) ? 0.84f : (tx == 1 || ty == 1) ? 1.f : tile * 0.985f;   // clean slabs: dark joint, bright edge
            } break;
            case G_GRASS: {
                v = (n1 > 0.58f ? 0.98f : n1 < 0.3f ? 0.84f : 0.91f) + (spk > 0.93f ? 0.06f : 0);
                g = 1.02f; r = 0.97f + n1 * 0.06f; b = 0.94f;
                if (spk > 0.985f) { r = 1.25f; g = 1.15f; b = 0.85f; }      // the odd flower / dry tuft
            } break;
            case G_GRAVEL: v = (n1 > 0.6f ? 0.97f : n1 < 0.28f ? 0.85f : 0.91f) - (spk > 0.95f ? 0.1f : 0); break;
            case G_PLANKS: {
                int py = y % 16; float grain = noise(x, y / 16 * 16 + 1, 77 + y / 16, 16);
                v = py == 0 ? 0.55f : 0.84f + grain * 0.16f - (((x + (y / 16) * 23) % 64) == 0 ? 0.25f : 0);
            } break;
            case G_SAND: v = 0.9f + sinf(x * 0.3f + n1 * 5) * 0.03f + spk * 0.07f; break;
            case G_ROOF: {
                v = n1 > 0.6f ? 0.98f : 0.93f;
                if (y % 32 == 0 || x % 32 == 0) v -= 0.12f;                  // membrane seams
            } break;
            }
            auto c8 = [](float f) { return (uint8_t)clampf(f * 255, 0, 255); };
            p[0] = c8(v * r); p[1] = c8(v * g); p[2] = c8(v * b); p[3] = 255;
        }
        groundTex[m] = makeTexture(64, 64, px, true, true);
    }
    if (!(waterTex = paintedTexture("water"))) { memset(px, 235, sizeof px); waterTex = makeTexture(64, 64, px, true, true); } glintTex = paintedTexture("glint");
    for (int s = 0; s < NFAC; s++) {   // the fronts, and what glows in them after dark (tools/mktex.py)
        char n[24]; snprintf(n, sizeof n, "front%d", s); for (int k = 0; k < 2; k++) if (!(facadeTex[s][k] = paintedTexture(n, k ? 2 : 1, k ? 4 : 2))) { memset(px, 235, sizeof px); facadeTex[s][k] = makeTexture(64, 64, px, true, true); } snprintf(n, sizeof n, "glow%d", s); if (!(litTex[s] = paintedTexture(n))) { memset(px, 0, sizeof px); litTex[s] = makeTexture(64, 64, px, true, true); }
    }
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        float d = sqrtf((x - 15.5f) * (x - 15.5f) + (y - 15.5f) * (y - 15.5f)) / 16.f;
        uint8_t *p = &px[(y * 32 + x) * 4];
        p[0] = p[1] = p[2] = 255; p[3] = (uint8_t)(255 * clampf(1 - d, 0, 1) * clampf(1 - d, 0, 1));
    }
    glowTex = makeTexture(32, 32, px, true, false);
    for (int i = 0; i < 32 * 32; i++) { float a = px[i * 4 + 3] / 255.f; px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = (uint8_t)(255 * std::min(1.f, a * 1.9f)); px[i * 4 + 3] = 255; }   // the same, as brightness: for light that multiplies what it falls on
    poolTex = makeTexture(32, 32, px, true, false);
}

#include "plan.inc"
static void seaInit();
static void lay() {   // everything from scratch: see plan.inc for when
    // 1. land / water, from the traced outline (citymap.cpp)
    { uint8_t row[NC]; for (int cz = 0; cz < NC; cz++) { city::landRow(cz * CELL + 4.f, row, NC, CELL); for (int cx = 0; cx < NC; cx++) C(cx, cz) = row[cx] ? C_LOT : C_WATER; } }
    // 1b. Ferro Creek: a narrow channel cut in from the east shore. Cross streets bridge it, except two dead-end
    // streets with stunt ramps for jumping the gap.
    for (int cz = (int)CRK_Z0 / CELL; cz * CELL < CRK_Z1; cz++) for (int cx = 0; cx < NC; cx++) {
        float x = cx * CELL + 4, z = cz * CELL + 4;
        if (!creekWater(x, z) || C(cx, cz) == C_WATER) continue;
        int bx = (int)x / BLOCK; bool road = (int)x % BLOCK < 16 && bx != CRK_GAP_A && bx != CRK_GAP_B;
        if (!road) C(cx, cz) = C_WATER;
    }
    // 2. distance to water, and to a lake (cells, manhattan)
    std::vector<uint16_t> dw(NC * NC, 0xFFFF), dl(NC * NC, 0xFFFF);
    auto flood = [&](std::vector<uint16_t> &d) {   // two sweeps, down and back up: with nothing in the way it comes to the same as walking it
        for (int cz = 0; cz < NC; cz++) { uint16_t *q = &d[cz * NC]; for (int cx = 0; cx < NC; cx++) { int v = q[cx]; if (cx) v = std::min(v, q[cx - 1] + 1); if (cz) v = std::min(v, q[cx - NC] + 1); q[cx] = (uint16_t)std::min(v, 0xFFFF); } }
        for (int cz = NC - 1; cz >= 0; cz--) { uint16_t *q = &d[cz * NC]; for (int cx = NC - 1; cx >= 0; cx--) { int v = q[cx]; if (cx < NC - 1) v = std::min(v, q[cx + 1] + 1); if (cz < NC - 1) v = std::min(v, q[cx + NC] + 1); q[cx] = (uint16_t)std::min(v, 0xFFFF); } }
    };
    for (int i = 0; i < NC * NC; i++) if (cells[i] == C_WATER) { dw[i] = 0; if (city::lake((i % NC) * CELL + 4.f, (i / NC) * CELL + 4.f)) dl[i] = 0; }
    flood(dl); flood(dw);
    // 3. districts (voronoi; the islands and the big park are given)
    auto nearest = [&](float x, float z) { int best = 0; float bd = 1e18f; for (int d = 0; d < NTURF; d++) { if (d == 3 || d == 0) continue; const float dx = x - DISTRICTS[d].sx, dz = z - DISTRICTS[d].sz, dd = dx * dx + dz * dz; if (dd < bd) { bd = dd; best = d; } } return best; };
    const int TB = NC / 16 + 1; std::vector<int8_t> turf(TB * TB); for (int j = 0; j < TB; j++) for (int i = 0; i < TB; i++) {   // the areas have straight edges: if all four corners of a square agree, so does everything in it
        const float x0 = i * 16 * CELL + 4.f, z0 = j * 16 * CELL + 4.f, x1 = x0 + 15 * CELL, z1 = z0 + 15 * CELL; const int a = nearest(x0, z0); turf[j * TB + i] = (int8_t)(nearest(x1, z0) == a && nearest(x0, z1) == a && nearest(x1, z1) == a ? a : -1); }
    for (int cz = 0; cz < NC; cz++) for (int cx = 0; cx < NC; cx++) {
        float x = cx * CELL + 4, z = cz * CELL + 4;
        int best = 0;
        if (z < 330) best = x < 1800 ? 21 : 20;
        else if (x > 3900 && z < 1700) best = 19;
        else if (x > city::PARK_X0 && x < city::PARK_X1 && z >= city::PARK_Z0 && z < city::PARK_Z1) best = 3;
        else if (x < 1890 && z < 16 * 96 && x > 1000 - (z - 1300) * 0.6f) best = 0;   // the old army base
        else { const int q = turf[(cz >> 4) * TB + (cx >> 4)]; best = q >= 0 ? q : nearest(x, z); }
        dists[cz * NC + cx] = (uint8_t)best;
    }
    // 3b. streets, then the drives' footprint: how far is each cell from the edge of the asphalt?
    city::streets(districtAt, [](float x, float z) {
        int cx = (int)(x / CELL), cz = (int)(z / CELL); if (cx < 1 || cz < 1 || cx >= NC - 1 || cz >= NC - 1) return true;
        if (C(cx, cz) == C_WATER && !(creekWater(x, z) && ((int)x / BLOCK == CRK_GAP_A || (int)x / BLOCK == CRK_GAP_B || (int)x % BLOCK >= 16))) return true;   // (the two bridge-out streets still count as streets)
        if (reserved(x, z) || city::circus(x, z) || z > 47 * 96) return true;
        int d = dists[cz * NC + cx]; if (d == 3) return z > city::PARK_Z0 + 8 && z < city::PARK_Z1 - 8 && x < city::PARK_X1 - 8 && !(x > 13 * 96 - 8 && x < 13 * 96 + 24);
        return city::hilltop(x, z);
    });
    for (int cz = (int)CRK_Z0 / CELL; cz * CELL < CRK_Z1; cz++) for (int cx = 0; cx < NC; cx++) if (creekWater(cx * CELL + 4.f, cz * CELL + 4.f) && C(cx, cz) != C_WATER && !city::v(cx * CELL / BLOCK, 28)) C(cx, cz) = C_WATER;   // no street there after all: no bridge
    std::vector<float> ed(NC * NC, 1e9f); std::vector<uint8_t> ek(NC * NC, 0xFF);
    for (auto &d : city::drives) for (size_t i = 0; i + 1 < d.p.size(); i++) {
        V2 a = d.p[i], b = d.p[i + 1]; float R = d.half + 22, ux = b.x - a.x, uz = b.z - a.z, l2 = std::max(1e-4f, ux * ux + uz * uz);
        for (int cz = std::max(0, (int)((std::min(a.z, b.z) - R) / CELL)); cz <= std::min(NC - 1, (int)((std::max(a.z, b.z) + R) / CELL)); cz++)
            for (int cx = std::max(0, (int)((std::min(a.x, b.x) - R) / CELL)); cx <= std::min(NC - 1, (int)((std::max(a.x, b.x) + R) / CELL)); cx++) {
                float x = cx * CELL + 4, z = cz * CELL + 4, t = clampf(((x - a.x) * ux + (z - a.z) * uz) / l2, 0, 1), ex = a.x + ux * t - x, ez = a.z + uz * t - z, e = sqrtf(ex * ex + ez * ez) - d.half;
                int k = cz * NC + cx; if (e < ed[k]) { ed[k] = e; ek[k] = d.kind; }
            }
    }
    // 3c. cell types
    auto street = [&](int cx, int cz) {
        if (cx < 0 || cz < 0) return false; int x = cx * CELL, z = cz * CELL, lx = x % BLOCK, lz = z % BLOCK, bx = x / BLOCK, bz = z / BLOCK; bool vr = lx < 16, hr = lz < 16;
        if (vr && hr) return city::v(bx, bz) || city::v(bx, bz - 1) || city::h(bx, bz) || city::h(bx - 1, bz);
        return vr ? city::v(bx, bz) : hr ? city::h(bx, bz) : false;
    };
    std::vector<uint8_t> st_(NC * NC), byStreet(NC * NC); for (int cz = 0; cz < NC; cz++) for (int cx = 0; cx < NC; cx++) if (street(cx, cz)) { st_[cz * NC + cx] = 1; for (int b = std::max(0, cz - 1); b <= std::min(NC - 1, cz + 1); b++) for (int a = std::max(0, cx - 1); a <= std::min(NC - 1, cx + 1); a++) byStreet[b * NC + a] = 1; }   // the streets, and everything one cell from them
    auto empty = [&](int bx, int bz) { return !city::v(bx, bz) && !city::v(bx + 1, bz) && !city::h(bx, bz) && !city::h(bx, bz + 1); };   // no street on any side: nobody builds there
    for (int cz = 0; cz < NC; cz++) for (int cx = 0; cx < NC; cx++) {
        int k = cz * NC + cx; float x = cx * CELL + 4, z = cz * CELL + 4, e = ed[k];
        over[k] = e < 5.f ? (ek[k] == city::D_PARK ? 2 : 1) | (e < -1 ? 4 : 0) : 0;   // 4: well under it
        if (cells[k] == C_WATER) continue;
        int bx = (int)x / BLOCK, bz = (int)z / BLOCK, di = dists[k]; Style st = DISTRICTS[di].style; bool wild = st == S_FOREST || z > 47 * 96;
        if (st_[k]) { cells[k] = C_ROAD; continue; }
        if (e < 4.6f) { cells[k] = C_DRIVE; continue; }
        uint8_t t = C_LOT; bool walk = byStreet[k];   // 8 m of pavement along every street
        if (e < 10.6f && ek[k] != city::D_PARK && !wild) walk = true;
        if (dw[k] <= 6 && dl[k] > 10 && city::beach(x, z)) t = C_BEACH;
        else if (walk && !(wild && di != 3)) t = C_WALK;
        else if (reserved(x, z)) t = C_PLAZA;
        else if (wild || city::parkland(x, z)) t = C_PARK;
        else if (creekBank(x, z)) t = (z < CRK_Z0 && z >= CRK_Z0 - 8) || (z >= CRK_Z1 && z < CRK_Z1 + 8) ? C_PLAZA : C_PARK;
        else if (x > 2560 && z < 1860 && dw[k] <= 7) t = dw[k] >= 4 && hash2(cx / 3, cz / 3, 88) % 5 < 2 ? C_PLAZA : C_WALK;   // the waterfront promenade, wharf to ballpark
        else if (dw[k] <= 2 && st != S_WARE && dl[k] > 3 && !(e > 40 && empty(bx, bz))) t = C_WALK;
        else if (st != S_WARE && st != S_TOWER && e > 40 && empty(bx, bz)) t = C_PARK;
        else if ((st == S_MID || st == S_TOWER) && hash2(bx, bz, 31) % 23 == 0) t = C_PLAZA;
        cells[k] = t;
    }
    // 4. bridges + piers
    { int c = (int)(city::GATE_X0 / CELL), z1 = 0, z0 = 0; for (int cz = NC / 4; cz > 0; cz--) if (cells[cz * NC + c] == C_WATER || cells[cz * NC + c + 1] == C_WATER) { z1 = cz; break; }
      for (int cz = z1; cz > 0; cz--) if (cells[cz * NC + c] != C_WATER && cells[cz * NC + c + 1] != C_WATER) { z0 = cz + 1; break; }
      gateZ0 = z0 * CELL; gateZ1 = (z1 + 1) * CELL; for (int cz = z0; cz <= z1; cz++) for (int a = 0; a < 2; a++) if (C(c + a, cz) == C_WATER) C(c + a, cz) = C_BRIDGE; }
    { int c = (int)(city::BAY_Z0 / CELL), x0 = (int)(3440 / CELL); auto wet = [&](int cx) { return cells[c * NC + cx] == C_WATER || cells[(c + 1) * NC + cx] == C_WATER; };
      while (!wet(x0)) x0++; int x1 = x0; while (wet(x1)) x1++; int x2 = x1; while (x2 < NC && !wet(x2)) x2++;
      bayX0 = x0 * CELL; bayX1 = x1 * CELL; bayX2 = x2 * CELL; for (int cx = x0; cx < NC; cx++) for (int a = 0; a < 2; a++) if (C(cx, c + a) == C_WATER) C(cx, c + a) = C_BRIDGE; }
    for (auto &p : city::piers) for (int cz = (int)(p.z0 / CELL); cz * CELL < p.z1; cz++) for (int cx = (int)(p.x0 / CELL); cx * CELL < p.x1; cx++) if (C(cx, cz) == C_WATER) C(cx, cz) = C_PIER;
    // 5. vertex heights. The hill bumps are gaussians, exp(-(dx^2+dz^2)) = exp(-dx^2) * exp(-dz^2),
    // so tabulate each hill's falloff per column and per row once
    const int NH = sizeof(HILLS) / sizeof(HILLS[0]);
    std::vector<float> hillX(NH * (NC + 1)), hillZ(NH * (NC + 1));
    for (int k = 0; k < NH; k++) for (int v = 0; v <= NC; v++) {
        float dx = (v * CELL - HILLS[k].x) / HILLS[k].r, dz = (v * CELL - HILLS[k].z) / HILLS[k].r;
        hillX[k * (NC + 1) + v] = expf(-dx * dx); hillZ[k * (NC + 1) + v] = HILLS[k].h * expf(-dz * dz);
    }
    std::vector<float> rise(NC + 1);
    for (int vz = 0; vz <= NC; vz++) { std::fill(rise.begin(), rise.end(), 0.f); for (int k = 0; k < NH; k++) { const float hz = hillZ[k * (NC + 1) + vz], *hx = &hillX[k * (NC + 1)]; if (hz < 1e-20f) continue; float *o = rise.data(); for (int vx = 0; vx <= NC; vx++) o[vx] += hz * hx[vx]; }   // a row at a time: the machine can do four of these at once
      for (int vx = 0; vx <= NC; vx++) {
        float z = vz * CELL;
        int land = 0, beach = 0; float dmin = 1e9f, lmin = 1e9f;
        for (int k = 0; k < 4; k++) {
            int cx = vx - (k & 1), cz = vz - (k >> 1);
            if (cx < 0 || cz < 0 || cx >= NC || cz >= NC) continue;
            uint8_t t = C(cx, cz);
            if (t != C_WATER && t != C_PIER && t != C_BRIDGE) { land++; dmin = std::min(dmin, (float)dw[cz * NC + cx]); lmin = std::min(lmin, (float)dl[cz * NC + cx]); }
            if (t == C_BEACH) beach++;
        }
        float h = 0;
        if (land) {
            float hills = rise[vx];
            hills += z / SIZE * 12.f;
            hills += ((hash2(vx / 6, vz / 6, 3) & 255) / 255.f) * 1.5f;
            h = 3.f + hills * smooth((dmin - 1) / 18.f);
            if (lmin < 8) h = lerpf(0.9f, h, smooth((lmin - 1) / 7.f));   // lakes sit in a dip, not behind a sea wall
            if (beach) h = 0.6f + std::min(dmin, 6.f) * 0.35f;
        }
        H[vz * (NC + 1) + vx] = h;
    } }
    for (auto &q : {V2{3413, 1684}, V2{3363, 1238}}) {   // level ground under the two big waterfront buildings
        float lv = H[(int)(q.z / CELL) * (NC + 1) + (int)(q.x / CELL)];
        for (int vz = (int)(q.z / CELL) - 12; vz <= (int)(q.z / CELL) + 12; vz++) for (int vx = (int)(q.x / CELL) - 8; vx <= (int)(q.x / CELL) + 8; vx++) if (reserved(vx * CELL, vz * CELL) || reserved(vx * CELL + 4, vz * CELL + 4) || reserved(vx * CELL - 4, vz * CELL - 4)) H[vz * (NC + 1) + vx] = lv;
    }
    // 5b. grade the drives: a road climbs smoothly and doesn't tilt sideways, so the ground under it follows its own line
    { std::vector<float> want(H, H + (NC + 1) * (NC + 1)), near(want.size(), 1e9f);
      for (auto &d : city::drives) {
        int n = (int)d.p.size(); std::vector<float> a(n), b(n); for (int i = 0; i < n; i++) a[i] = gridH(d.p[i].x, d.p[i].z);
        for (int pass = 0; pass < 3; pass++) { for (int i = 0; i < n; i++) { float t = 0; int c = 0; for (int k = -5; k <= 5; k++) { int j = i + k; if (d.loop) j = (j + n - 1) % (n - 1); if (j < 0 || j >= n) continue; t += a[j]; c++; } b[i] = !d.loop && (i == 0 || i == n - 1) ? a[i] : t / c; } a.swap(b); }
        for (int i = 0; i + 1 < n; i++) { V2 p = d.p[i], q = d.p[i + 1]; float R = d.half + 15, ux = q.x - p.x, uz = q.z - p.z, l2 = std::max(1e-4f, ux * ux + uz * uz);
          for (int vz = std::max(0, (int)((std::min(p.z, q.z) - R) / CELL)); vz <= std::min(NC, (int)((std::max(p.z, q.z) + R) / CELL)); vz++) for (int vx = std::max(0, (int)((std::min(p.x, q.x) - R) / CELL)); vx <= std::min(NC, (int)((std::max(p.x, q.x) + R) / CELL)); vx++) {
            int k = vz * (NC + 1) + vx; if (H[k] < 0.5f) continue; float t = clampf(((vx * CELL - p.x) * ux + (vz * CELL - p.z) * uz) / l2, 0, 1), ex = p.x + ux * t - vx * CELL, ez = p.z + uz * t - vz * CELL, e = sqrtf(ex * ex + ez * ez) - d.half;
            if (e >= near[k] || e > 15) continue; near[k] = e; want[k] = lerpf(lerpf(a[i], a[i + 1], t), H[k], smooth((e - 6) / 9)); } }
      }
      auto deep = [&](int vx, int vz) { for (int k = 0; k < 4; k++) { int cx = vx - (k & 1), cz = vz - (k >> 1); if (cx < 0 || cz < 0 || cx >= NC || cz >= NC) return true; uint8_t t = C(cx, cz); if (t == C_WATER || t == C_BRIDGE || t == C_PIER) return true; } return false; };
      for (int vz = 0; vz <= NC; vz++) for (int vx = 0; vx <= NC; vx++) { int k = vz * (NC + 1) + vx; if (near[k] < 15 && !deep(vx, vz)) H[k] = want[k]; } }
    // 5c. bevel the shoreline
    { auto dry = [&](int cx, int cz) { uint8_t t = C(cx, cz); return t != C_WATER && t != C_PIER && t != C_BRIDGE; }; auto wet = [&](int cx, int cz) { return C(cx, cz) == C_WATER; };
      for (int cz = 1; cz < NC - 1; cz++) for (int cx = 1; cx < NC - 1; cx++) if (wet(cx, cz) && !creekWater(cx * CELL + 4.f, cz * CELL + 4.f)) {
        bool n = dry(cx, cz - 1), s = dry(cx, cz + 1), w = dry(cx - 1, cz), e = dry(cx + 1, cz); if (n + s + w + e != 2 || (n && s) || (w && e)) continue;
        if ((n ? !wet(cx, cz + 1) : !wet(cx, cz - 1)) || (w ? !wet(cx + 1, cz) : !wet(cx - 1, cz))) continue;   // a pier or a bridge on the far side: leave it square
        cut[cz * NC + cx] = n ? (w ? 1 : 2) : (e ? 3 : 4); } }
    // 6. the map: cells first, then the drives on top as clean lines (1024 px, so a pixel is 4.5 m)
    auto &mm = mapPx; mm.resize(MM * MM * 4);
    static const RGB MC[10] = {rgb(122, 196, 226), rgb(255, 255, 255), rgb(226, 219, 206), rgb(198, 188, 174), rgb(158, 206, 134), rgb(246, 226, 168), rgb(206, 178, 142), rgb(240, 128, 116), rgb(214, 205, 192), rgb(214, 205, 192)};
    std::vector<uint8_t> cc(NC * NC); for (int i = 0; i < NC * NC; i++) { cc[i] = cells[i]; if (cc[i] == C_DRIVE) cc[i] = DISTRICTS[dists[i]].style == S_FOREST ? C_PARK : C_WALK; }
    std::vector<int> mx0(MM); std::vector<float> mxf(MM); for (int x = 0; x < MM; x++) { const float fx = (x + 0.5f) * NC / MM - 0.5f; mx0[x] = (int)floorf(fx); mxf[x] = fx - mx0[x]; }   // blend the four nearest cells: no stair-steps on the coast
    std::vector<uint32_t> flat(NC); int flatOf = -99; uint32_t MC4[10]; for (int i = 0; i < 10; i++) { const uint8_t q[4] = {MC[i].r, MC[i].g, MC[i].b, 255}; memcpy(&MC4[i], q, 4); }
    for (int y = 0; y < MM; y++) {
        const int iz = mx0[y]; const float fz = mxf[y]; const bool in = iz >= 0 && iz < NC - 1; uint8_t *row = &mm[(size_t)y * MM * 4];
        if (in && flatOf != iz) { flatOf = iz; const uint8_t *q = &cc[iz * NC]; for (int c = 0; c < NC - 1; c++) flat[c] = q[c] == q[c + 1] && q[c] == q[c + NC] && q[c] == q[c + NC + 1] ? MC4[q[c]] : 0; flat[NC - 1] = 0; }   // most of it has nothing to blend
        for (int x = 0; x < MM; x++) {
            const int ix = mx0[x]; if (in && ix >= 0 && flat[ix]) { memcpy(row + x * 4, &flat[ix], 4); continue; } const float fx = mxf[x];
            float r = 0, g = 0, b = 0; for (int k = 0; k < 4; k++) { int cx = std::min(NC - 1, std::max(0, ix + (k & 1))), cz = std::min(NC - 1, std::max(0, iz + (k >> 1))); float w = ((k & 1) ? fx : 1 - fx) * ((k >> 1) ? fz : 1 - fz); const RGB &c = MC[cc[cz * NC + cx]]; r += c.r * w; g += c.g * w; b += c.b * w; }
            uint8_t *p = row + x * 4; p[0] = (uint8_t)r; p[1] = (uint8_t)g; p[2] = (uint8_t)b; p[3] = 255;
        }
    }
    const float KM = (float)MM / SIZE;
    for (auto &d : city::drives) for (size_t i = 0; i + 1 < d.p.size(); i++) {
        float ax = d.p[i].x * KM, az = d.p[i].z * KM, bx = d.p[i + 1].x * KM - ax, bz = d.p[i + 1].z * KM - az, l2 = std::max(1e-5f, bx * bx + bz * bz), R = (d.half + (d.kind == city::D_PARK ? 1.f : 2.f)) * KM;
        for (int y = std::max(0, (int)(std::min(az, az + bz) - R - 1)); y <= std::min(MM - 1, (int)(std::max(az, az + bz) + R + 1)); y++) for (int x = std::max(0, (int)(std::min(ax, ax + bx) - R - 1)); x <= std::min(MM - 1, (int)(std::max(ax, ax + bx) + R + 1)); x++) {
            float px = x + 0.5f - ax, pz = y + 0.5f - az, t = clampf((px * bx + pz * bz) / l2, 0, 1), ex = px - bx * t, ez = pz - bz * t, a = clampf(R + 0.5f - sqrtf(ex * ex + ez * ez), 0, 1); if (a <= 0) continue;
            uint8_t *p = &mm[(y * MM + x) * 4]; for (int c = 0; c < 3; c++) p[c] = (uint8_t)std::max((float)p[c], p[c] + (255 - p[c]) * a);
        }
    }
    if (const char *f = getenv("SF_MAPDUMP")) if (FILE *o = fopen(f, "wb")) { fprintf(o, "P6 %d %d 255\n", MM, MM); for (int i = 0; i < MM * MM; i++) fwrite(&mm[i * 4], 1, 3, o); fclose(o); }
    seaInit();
}
static void mapAlleys(std::vector<uint8_t> &mm);
GLuint minimap() {   // made the first time it's wanted: by then everybody knows where the alleys go
    if (!miniTex) { mapAlleys(mapPx); if (getenv("SF_MAPDUMP")) mapSum = fnv(mapPx.data(), mapPx.size()); miniTex = makeTexture(MM, MM, mapPx.data(), true, false); std::vector<uint8_t>().swap(mapPx); } return miniTex;
}
const uint8_t *rawCells(int &n) { n = NC * NC; return cells; } uint64_t hillKey() { return fnv(HILLS, sizeof HILLS); }
std::vector<Spawn> &pendingSpawns() { return spawns; }
std::vector<Spawn> &pendingPickups() { return pickupSpawns; }
static bool roadCell(float x, float z) { return cellAt(x, z) == C_ROAD; }
bool nearestCell(float x, float z, int type, float maxR, float &ox, float &oz) {
    int cx = (int)(x / CELL), cz = (int)(z / CELL), R = (int)(maxR / CELL);
    float best = 1e18f; bool found = false;
    int bx = 0, bz = 0;   // outwards in rings, stopping once nothing further out can be nearer. Ties go to the first in reading order
    for (int r = 0; r <= R; r++) {
        if (found) { const float in = (r - 1) * CELL + 4.f; if (r > 1 && in * in > best) break; }
        auto look = [&](int ix, int iz) {
            const float px = ix * CELL + 4.f, pz = iz * CELL + 4.f, d = (px - x) * (px - x) + (pz - z) * (pz - z);
            if (d < best || (d == best && (iz < bz || (iz == bz && ix < bx)))) { best = d; bx = ix; bz = iz; ox = px; oz = pz; found = true; }
        };
        const int x0 = std::max(0, cx - r), x1 = std::min(NC - 1, cx + r);
        for (int dz = -r; dz <= r; dz++) {
            const int iz = cz + dz; if (iz < 0 || iz >= NC) continue; const uint8_t *row = &cells[iz * NC];
            if (dz == -r || dz == r) { for (int ix = x0; ix <= x1; ix++) { const void *q = memchr(row + ix, type, x1 - ix + 1); if (!q) break; ix = (int)((const uint8_t *)q - row); look(ix, iz); } }   // top and bottom of the ring: most of the time there's none at all
            else { if (cx - r >= 0 && cx - r < NC && row[cx - r] == type) look(cx - r, iz); if (cx + r >= 0 && cx + r < NC && row[cx + r] == type) look(cx + r, iz); }
        }
    }
    return found;
}
static bool signalizedCalc(int ix, int iz);
bool signalized(int ix, int iz) {   // asked every frame by traffic, peds and the signal lights: cache it (cells never change after init)
    static int8_t cache[64 * 64]; static bool filled = false;
    if (ix < 0 || iz < 0 || ix >= 64 || iz >= 64 || !cells) return signalizedCalc(ix, iz);
    if (!filled) { memset(cache, -1, sizeof cache); filled = true; }
    int8_t &c = cache[iz * 64 + ix];
    if (c < 0) c = signalizedCalc(ix, iz) ? 1 : 0;
    return c != 0;
}
static bool signalizedCalc(int ix, int iz) {
    float cx = ix * BLOCK + 8.f, cz = iz * BLOCK + 8.f;
    bool ns = roadCell(cx, cz - 40) || roadCell(cx, cz + 40), ew = roadCell(cx - 40, cz) || roadCell(cx + 40, cz);
    int arms = roadCell(cx, cz - 40) + roadCell(cx, cz + 40) + roadCell(cx - 40, cz) + roadCell(cx + 40, cz);
    return ns && ew && arms >= 3 && roadCell(cx, cz);
}

// ------------------------------------------------------------- chunks
struct Glow { V3 p; RGB c; float r; };
struct Spill { V3 a, b; V2 n; RGB c; float ya, yb; };      // light falling out of a shop window onto the pavement: along the wall from a to b, outwards along n
struct Caster { float x0, z0, x1, z1, h, y; int16_t clip; uint8_t kind; };   // something the sun can't get through. y: a flat roof to fall on, or the ground (GROUND)
enum { K_BOX, K_LEAF, K_RIM, K_MAN }; static const float GROUND = -1e8f; struct Rect4 { float x0, z0, x1, z1; };
// Each chunk's meshes are sorted into a 6x6 grid of 32 m tiles; per tile we keep the vertex range in every mesh and
// one bounding box, so drawing only touches the tiles inside the camera frustum (contiguous ranges merge).
const int TG = 6, NT = TG * TG, SGN = 9 + NGT, NMESH = SGN + 7;   // SGN+2 is ink: outline hulls for trees and street furniture. After it, two more kinds of front (+3, +4) and their lights (+5, +6). mesh slots: 0 opaque, 1-3 facade, 4-6 lit, 7 shadow, 8 neon, 9.. ground, SGN.. signs (two atlas pages)
struct Chunk {
    bool loaded = false; uint32_t used = 0;
    Mesh opaque, facade[NFAC], lit[NFAC], shadow, neon, ground[NGT], sign[2], ink;
    std::vector<Box> boxes; std::vector<Glow> glows; std::vector<Spill> spills;
    // sun shadows: what casts them is kept, and the shapes on the ground are worked out again every second or so as the sun goes round
    std::vector<Caster> cast; std::vector<Rect4> clips; Mesh sun; int castOff[NT + 1], sunOff[NT + 1]; float sunBox[NT][6]; float sunKX = 1e9f, sunKZ = 0, sunA = 0; uint32_t sunAge = 0; bool flat = false;
    // collision bins: a coarse grid over the chunk's boxes so collide/blocksShot/tallestNear only
    // look at the handful of boxes near the query instead of every box in 9 chunks
    float gx0 = 0, gz0 = 0; int gw = 0, gh = 0;
    std::vector<uint32_t> binStart; std::vector<uint16_t> binIdx;
    int toff[NMESH][NT + 1]; int fine[NT], fineInk[NT];   // fine: where each tile's smallest triangles start in the opaque mesh
    uint64_t far_ = 0;                   // tiles too far off for those to show
    float tbox[NT][6]; float cbox[6];   // x0 y0 z0 x1 y1 z1 per tile, and for the whole chunk
    uint64_t vis = 0;                    // visible tiles this frame
    Mesh *slot(int k) { return k == 0 ? &opaque : k < 4 ? &facade[k - 1] : k < 7 ? &lit[k - 4] : k == 7 ? &shadow : k == 8 ? &neon : k < SGN ? &ground[k - 9] : k < SGN + 2 ? &sign[k - SGN] : k == SGN + 2 ? &ink : k < SGN + 5 ? &facade[k - SGN] : &lit[k - SGN - 2]; }
};
static unsigned nearLoads = 0;   // blocks built so far: the map up close wants to know (streetmap.inc)
static Chunk chunks[NCH * NCH];
static uint32_t frameNo;
static const RGB INK = rgb(14, 8, 24);           // CTW comic outline colour

struct Gen {
    MeshBuilder op, fac[NFAC], lit[NFAC], sh, neon, gr[NGT], sign[2], ink;
    std::vector<Box> boxes; std::vector<Glow> glows; std::vector<Spill> spills; std::vector<Caster> cast; std::vector<Rect4> clips; int clip = -1;   // clip: the roof being furnished, if any
    Rng r{1};
    std::vector<Spawn> spawns, pickups;   // held back until the chunk is finished
    MeshBuilder *slot(int k) { return k == 0 ? &op : k < 4 ? &fac[k - 1] : k < 7 ? &lit[k - 4] : k == 7 ? &sh : k == 8 ? &neon : k < SGN ? &gr[k - 9] : k < SGN + 2 ? &sign[k - SGN] : k == SGN + 2 ? &ink : k < SGN + 5 ? &fac[k - SGN] : &lit[k - SGN - 2]; }
    std::vector<std::pair<size_t, Box>> signOn;   // which roofs carry a billboard, and the patch it stands on
    size_t blkFirst = 0, blkLast = 0;   // the boxes of the block being built
    std::vector<size_t> noRoof;   // boxes with a pitched / pagoda roof: no roof clutter on them
};
static void boxShadow(Gen &g, float x0, float z0, float x1, float z1, float hgt, float) { if (hgt > 0.05f) g.cast.push_back({x0, z0, x1, z1, hgt, GROUND, -1, K_BOX}); }
static void roofShadow(Gen &g, float x0, float z0, float x1, float z1, float hgt, float y) { g.cast.push_back({x0, z0, x1, z1, hgt, y, (int16_t)g.clip, K_BOX}); }
struct OnRoof { Gen &g; int was; OnRoof(Gen &g_, float x0, float z0, float x1, float z1) : g(g_), was(g_.clip) { g.clips.push_back({x0, z0, x1, z1}); g.clip = (int)g.clips.size() - 1; } ~OnRoof() { g.clip = was; } };   // shadows cast while one of these is alive stop at the edge of the roof
static float groundMin(float x0, float z0, float x1, float z1) {
    return std::min(std::min(height(x0, z0), height(x1, z0)), std::min(height(x0, z1), height(x1, z1)));
}
static float groundMax(float x0, float z0, float x1, float z1) {
    return std::max(std::max(height(x0, z0), height(x1, z0)), std::max(height(x0, z1), height(x1, z1)));
}
static bool yardBlocks(float x0, float z0, float x1, float z1), paintedRoof(float x0, float z0, float x1, float z1), lifeAt(float x0, float z0, float x1, float z1);   // signs.inc: petrol station forecourts; roofs with an ad painted on them
static const float MERC[][2] = {{1016, 3800}, {1208, 3800}, {1016, 3906}, {1208, 3906}};   // the Park Mercedes towers
static bool mercBlocks(float x0, float z0, float x1, float z1) { for (auto &t : MERC) if (x1 > t[0] - 17 && x0 < t[0] + 17 && z1 > t[1] - 17 && z0 < t[1] + 17) return true; return false; }
static void blockRect(int bx, int bz, float &X0, float &Z0, float &X1, float &Z1);
#include "alleys.inc"
static bool lotFree(float x0, float z0, float x1, float z1) {
    if (yardBlocks(x0, z0, x1, z1) || rob::blocksLot(x0, z0, x1, z1) || gangs::blocksLot(x0, z0, x1, z1) || town::blocks(x0, z0, x1, z1) || mercBlocks(x0, z0, x1, z1)) return false;   // a petrol station / store room / hideout / landmark stands here
    for (int cz = (int)((z0 + 1) / CELL); cz <= (int)((z1 - 1) / CELL); cz++) for (int cx = (int)((x0 + 1) / CELL); cx <= (int)((x1 - 1) / CELL); cx++) if (cx < 0 || cz < 0 || cx >= NC || cz >= NC || C(cx, cz) != C_LOT) return false;
    return true;
}
static bool lotOK(float x0, float z0, float x1, float z1) { return !alleyIn(x0, z0, x1, z1) && lotFree(x0, z0, x1, z1); }
// how far the building plots of a block reach: where no street runs along a side, they carry on to the middle of the gap
static void blockRect(int bx, int bz, float &X0, float &Z0, float &X1, float &Z1) {
    X0 = bx * BLOCK + (city::v(bx, bz) ? 24 : 8); X1 = (bx + 1) * BLOCK - (city::v(bx + 1, bz) ? 8 : -8);
    Z0 = bz * BLOCK + (city::h(bx, bz) ? 24 : 8); Z1 = (bz + 1) * BLOCK - (city::h(bx, bz + 1) ? 8 : -8);
}
// a building's plot; if something (a drive, a creek, a shop) cuts across it, try halves, then halves of those
template <class F> static void fitLot(float x0, float z0, float x1, float z1, float least, const F &f) {
    if (x1 - x0 < least || z1 - z0 < least) return;
    if (lotOK(x0, z0, x1, z1)) { f(x0, z0, x1, z1); return; }
    if (x1 - x0 > z1 - z0) { float m = roundf((x0 + x1) / 16) * 8; fitLot(x0, z0, m - 0.5f, z1, least, f); fitLot(m + 0.5f, z0, x1, z1, least, f); }
    else { float m = roundf((z0 + z1) / 16) * 8; fitLot(x0, z0, x1, m - 0.5f, least, f); fitLot(x0, m + 0.5f, x1, z1, least, f); }
}
static void facadeWall(Gen &g, int st, V3 a, V3 b, V3 c, V3 d, RGB col, float w, float h, float litK) {
    V3 n = cross(b - a, c - a);
    RGB sc = shade(col, faceLight(n));
    // whole windows only: the bays stretch a little to fit the wall. Each wall starts somewhere else on the sheet, so no two show the same sixteen
    uint32_t q = hash2((int)(std::min(a.x, b.x) * 4), (int)(std::min(a.z, b.z) * 4), 6061); float bays = st == 1 ? std::max(1.f, roundf(w / 2.1f)) * 0.5f : std::max(1.f, roundf(w / 4.2f)), u0 = (q & 3) * 0.25f, v0 = ((q >> 2) & 3) * 0.25f, u1 = u0 + bays * 0.25f, v1 = v0 + h / 14.f;
    g.fac[st].quad(a, b, c, d, sc, 255, u0, v0, u1, v1);
    if (litK > 0) { V3 o = norm(n) * 0.06f; g.lit[st].quad(a + o, b + o, c + o, d + o, shade(rgb(255, 255, 255), litK), 255, u0, v0, u1, v1); }
}
static RGB roofPaint(float x0, float z0) {
    static const RGB RP[] = {rgb(206, 108, 76), rgb(70, 146, 148), rgb(224, 172, 84), rgb(136, 104, 158), rgb(126, 160, 112), rgb(190, 176, 158), rgb(82, 104, 156), rgb(196, 88, 96)};
    return RP[hash2((int)(x0 * 2), (int)(z0 * 2), 8181) & 7];
}
// air-con units, skylights, stair huts: chunky, two-tone, each with its own hard shadow
// Outline whatever gets built while one of these is alive: the same triangles again, puffed out along their corners, into the ink mesh.
void inkShell(const MeshBuilder &op, size_t v0, MeshBuilder &ink, float e) {
        size_t n = op.v.size() - v0; if (n < 3 || n > 60000 || e <= 0) return; const Vtx *s = &op.v[v0]; static std::vector<std::pair<uint64_t, int>> key; key.clear(); static std::vector<V3> nrm, off; static std::vector<int> id; nrm.assign(n, {0, 0, 0}); off.assign(n, {0, 0, 0}); id.resize(n);
        for (size_t i = 0; i < n; i++) { uint64_t a = (uint64_t)(int64_t)lroundf(s[i].x * 50) & 0x1FFFFF, b = (uint64_t)(int64_t)lroundf(s[i].y * 50) & 0x1FFFFF, c = (uint64_t)(int64_t)lroundf(s[i].z * 50) & 0x1FFFFF; key.push_back({a << 42 | b << 21 | c, (int)i}); }
        for (size_t t = 0; t + 2 < n; t += 3) { V3 a = {s[t].x, s[t].y, s[t].z}, b = {s[t + 1].x, s[t + 1].y, s[t + 1].z}, c = {s[t + 2].x, s[t + 2].y, s[t + 2].z}, k = cross(b - a, c - a); float l = len(k); if (l > 1e-6f) k = k * (1 / l); nrm[t] = nrm[t + 1] = nrm[t + 2] = k; }
        std::sort(key.begin(), key.end());
        for (size_t i = 0; i < n;) { size_t j = i; while (j < n && key[j].first == key[i].first) j++; V3 u[8]; int nu = 0; for (size_t q = i; q < j; q++) { V3 k = nrm[key[q].second]; bool have = false; for (int w = 0; w < nu; w++) if (dot(u[w], k) > 0.95f) { have = true; break; } if (!have && nu < 8) u[nu++] = k; }
            V3 o = {0, 0, 0}; for (int w = 0; w < nu; w++) o = o + u[w]; float l = len(o); o = l > 0.2f ? o * (e * std::min(1.7f, (float)nu / l) / l) : V3{0, 0, 0}; for (size_t q = i; q < j; q++) { off[key[q].second] = o; id[key[q].second] = (int)i; } i = j; }
        for (size_t t = 0; t + 2 < n; t += 3) { V3 p[3]; for (int k = 0; k < 3; k++) p[k] = {s[t + k].x + off[t + k].x, s[t + k].y + off[t + k].y, s[t + k].z + off[t + k].z}; V3 k = nrm[t]; if (k.y > 0.6f) continue; ink.tri(p[0], p[1], p[2], INK); }   // tops never show: they face you
        // rims: an open edge (an umbrella, a cone, a panel) gets a lip instead, since there's no far side to see
        key.clear(); for (size_t t = 0; t + 2 < n; t += 3) for (int k = 0; k < 3; k++) { uint32_t a = id[t + k], b = id[t + (k + 1) % 3]; if (a != b) key.push_back({(uint64_t)std::min(a, b) << 32 | std::max(a, b), (int)(t + k)}); }
        std::sort(key.begin(), key.end());
        for (size_t i = 0; i < key.size();) { size_t j = i; while (j < key.size() && key[j].first == key[i].first) j++; if (j == i + 1) { int q = key[i].second, t = q / 3 * 3, r = t + (q - t + 1) % 3, o = t + (q - t + 2) % 3; V3 a = {s[q].x, s[q].y, s[q].z}, b = {s[r].x, s[r].y, s[r].z}, c = {s[o].x, s[o].y, s[o].z}, d = b - a; float l = len(d); if (l > 0.12f && nrm[t].y > 0.25f) { d = d * (1 / l); V3 w = a - c; w = w - d * dot(w, d); float m = len(w); if (m > 1e-4f) { w = w * (e * 1.2f / m); V3 x = d * (e * 0.6f), dn = nrm[t] * 0.015f; a = a - dn; b = b - dn; ink.tri(a, b, b + w + x, INK); ink.tri(a, b + w + x, a + w - x, INK); } } } i = j; }
}
struct Inked { Gen &g; size_t v0; float e; Inked(Gen &g_, float e_ = 0.08f) : g(g_), v0(g_.op.v.size()), e(e_) {} ~Inked() { inkShell(g.op, v0, g.ink, e); } };
static void ibox(Gen &g, float x0, float y0, float z0, float x1, float y1, float z1, RGB c, float e = 0.07f);
static void roofItem(Gen &g, float x, float z, float y, int kind) { Inked ink_(g);
    auto sh = [&](float w, float d, float h) { roofShadow(g, x - w, z - d, x + w, z + d, h, y + 0.06f); };
    if (kind == 0) {        // air-con: pale box, dark fan
        sh(0.95f, 0.8f, 0.9f); g.op.box(x - 0.95f, y, z - 0.8f, x + 0.95f, y + 0.9f, z + 0.8f, rgb(214, 214, 220)); g.op.cylinder({x, y + 0.9f, z}, 0.62f, 0.62f, 0.05f, 8, rgb(62, 58, 78));
        g.op.box(x - 0.6f, y + 0.95f, z - 0.07f, x + 0.6f, y + 0.99f, z + 0.07f, rgb(170, 170, 180));
    } else if (kind == 1) { // skylight
        sh(1.1f, 0.8f, 0.4f); g.op.box(x - 1.1f, y, z - 0.8f, x + 1.1f, y + 0.35f, z + 0.8f, rgb(240, 236, 226)); g.op.box(x - 0.9f, y + 0.35f, z - 0.6f, x - 0.06f, y + 0.4f, z + 0.6f, rgb(120, 196, 226)); g.op.box(x + 0.06f, y + 0.35f, z - 0.6f, x + 0.9f, y + 0.4f, z + 0.6f, rgb(150, 214, 236));
    } else if (kind == 2) { // stair hut with a door
        sh(1.2f, 1.2f, 2.1f); g.op.box(x - 1.2f, y, z - 1.2f, x + 1.2f, y + 2.1f, z + 1.2f, rgb(222, 204, 172)); g.op.box(x - 1.35f, y + 2.1f, z - 1.35f, x + 1.35f, y + 2.3f, z + 1.35f, rgb(176, 84, 66)); g.op.box(x - 0.45f, y, z + 1.2f, x + 0.45f, y + 1.7f, z + 1.24f, rgb(72, 84, 128));
    } else {                // a pair of vents
        for (int i = 0; i < 2; i++) { g.op.cylinder({x - 0.5f + i, y, z}, 0.2f, 0.2f, 0.8f, 5, rgb(190, 190, 200)); g.op.cylinder({x - 0.5f + i, y + 0.8f, z}, 0.36f, 0.1f, 0.25f, 5, rgb(230, 110, 60)); }
    }
}
static void building(Gen &g, float x0, float z0, float x1, float z1, float h, RGB wall, RGB roof, int st, bool details = true, float baseOverride = -1e9f, bool parapet = true) {
    float base = groundMin(x0, z0, x1, z1) - 2.f, top = groundMax(x0, z0, x1, z1) + h;
    if (baseOverride > -1e8f) { base = baseOverride; top = base + h; }
    float litK = (g.r.f() < 0.55f) ? g.r.r(0.55f, 1.f) : 0.f;
    const uint32_t look = hash2((int)(x0 * 2), (int)(z0 * 2), 9090); if (litK == 0 && (look >> 9) % 5) litK = 0.6f;
    if (st == 0) st = h > 24 ? (look % 10 < 6 ? 3 : 0) : (look % 10 < 4 ? 0 : look % 10 < 6 ? 1 : 4); else if (st == 1) st = look % 9 < 5 ? 1 : 4;   // own hash: a street of the same shape, no two dressed alike
    { float l = (wall.r * 0.3f + wall.g * 0.59f + wall.b * 0.11f); if (l < 170) wall = mix(wall, rgb(255, 250, 240), (170 - l) / 170.f * 0.45f); }   // dark paint swallows the windows: lift it
    V3 p[8] = {{x0,base,z0},{x1,base,z0},{x1,base,z1},{x0,base,z1},{x0,top,z0},{x1,top,z0},{x1,top,z1},{x0,top,z1}};
    float hh = top - base;
    facadeWall(g, st, p[3], p[2], p[6], p[7], wall, x1 - x0, hh, litK);
    facadeWall(g, st, p[1], p[0], p[4], p[5], wall, x1 - x0, hh, litK);
    facadeWall(g, st, p[2], p[1], p[5], p[6], wall, z1 - z0, hh, litK);
    facadeWall(g, st, p[0], p[3], p[7], p[4], wall, z1 - z0, hh, litK);
    if (abs(roof.r - roof.g) < 50 && abs(roof.g - roof.b) < 28 && roof.r - roof.b < 60) {   // plain grey: paint it. Neighbours differ, the city reads as a patchwork from above
        roof = roofPaint(x0, z0); if (baseOverride > -1e8f) roof = shade(roof, 0.9f);
        float e = 1.5f; if (parapet && x1 - x0 > 7 && z1 - z0 > 7) { float S = 1.f / GROUND_SCALE[G_ROOF]; g.gr[G_ROOF].quad({x0 + e, top + 0.04f, z1 - e}, {x1 - e, top + 0.04f, z1 - e}, {x1 - e, top + 0.04f, z0 + e}, {x0 + e, top + 0.04f, z0 + e}, shade(roof, 1.24f), 255, x0 * S, z0 * S, x1 * S, z1 * S); }   // a lighter panel inside the parapet
    }
    if (parapet && x1 - x0 > 5 && z1 - z0 > 5) g.cast.push_back({x0 + 0.6f, z0 + 0.6f, x1 - 0.6f, z1 - 0.6f, 0.9f, top + 0.05f, -1, K_RIM});   // the wall's own shadow, falling in from the sunny sides
    OnRoof here(g, x0 + 0.6f, z0 + 0.6f, x1 - 0.6f, z1 - 0.6f);
    if (parapet && x1 - x0 > 5.5f && z1 - z0 > 12 && !paintedRoof(x0, z0, x1, z1) && !lifeAt(x0, z0, x1, z1)) {   // own hash, so the city's layout stays exactly where it was
        uint32_t rh2 = hash2((int)(x0 * 4), (int)(z0 * 4), 515); int n = (x1 - x0) * (z1 - z0) > 400 ? 4 : 2;
        for (int i = 0; i < n; i++) { uint32_t q = hash2((int)rh2, i, 77); float fx = 0.26f + (q & 127) / 127.f * 0.48f, fz = (i + 0.3f + ((q >> 7) & 63) / 63.f * 0.4f) / n; if ((q >> 16) % 5 != 0) roofItem(g, lerpf(x0, x1, fx), lerpf(z0 + 1.5f, z1 - 1.5f, fz), top, (q >> 20) % 4); }
    }
    { float S = 1.f / GROUND_SCALE[G_ROOF]; g.gr[G_ROOF].quadShaded(p[7], p[6], p[5], p[4], shade(roof, 1.1f), 255, x0 * S, z0 * S, x1 * S, z1 * S); }
    // parapet
    static const RGB TRIM[6] = {rgb(252, 244, 224), rgb(252, 244, 224), rgb(60, 120, 124), rgb(196, 84, 66), rgb(240, 190, 84), rgb(84, 82, 128)};
    RGB rim = shade(wall, 0.92f); if (parapet && details && x1 - x0 > 7 && z1 - z0 > 7) { rim = TRIM[(look >> 5) % 6]; const float c = 0.36f, y0 = top - 0.5f, y1 = top + 0.16f; RGB k = shade(rim, 0.94f); ibox(g, x0 - c, y0, z0 - c, x1 + c, y1, z0, k, 0.1f); ibox(g, x0 - c, y0, z1, x1 + c, y1, z1 + c, k, 0.1f); ibox(g, x0 - c, y0, z0, x0, y1, z1, k, 0.1f); ibox(g, x1, y0, z0, x1 + c, y1, z1, k, 0.1f); }   // a cornice, in the trim colour
    float t = 0.6f, rh = parapet ? 0.9f : 0.f;
    if (parapet) {
        g.op.box(x0, top, z0, x1, top + rh, z0 + t, rim); g.op.box(x0, top, z1 - t, x1, top + rh, z1, rim);
        g.op.box(x0, top, z0, x0 + t, top + rh, z1, rim); g.op.box(x1 - t, top, z0, x1, top + rh, z1, rim);
        // ink: thin dark line along the parapet's outer top edge
        float yi = top + rh + 0.01f, k = 0.2f;
        g.op.quad({x0, yi, z0 + k}, {x1, yi, z0 + k}, {x1, yi, z0}, {x0, yi, z0}, INK); g.op.quad({x0, yi, z1}, {x1, yi, z1}, {x1, yi, z1 - k}, {x0, yi, z1 - k}, INK);
        g.op.quad({x0, yi, z1}, {x0 + k, yi, z1}, {x0 + k, yi, z0}, {x0, yi, z0}, INK); g.op.quad({x1 - k, yi, z1}, {x1, yi, z1}, {x1, yi, z0}, {x1 - k, yi, z0}, INK);
    }
    {   // CTW edge marking, baked: ink on every corner (both faces - the camera swings all the way round),
        // along the ground line and, with no parapet, the roof edge. Static geometry in the opaque slot: no extra draws.
        float k = 0.26f, o = 0.03f, yt = top + rh;
        float gy = groundMax(x0, z0, x1, z1);
        // south (+z) and north (-z) faces
        g.op.quad({x0, base, z1 + o}, {x0 + k, base, z1 + o}, {x0 + k, yt, z1 + o}, {x0, yt, z1 + o}, INK);
        g.op.quad({x1 - k, base, z1 + o}, {x1, base, z1 + o}, {x1, yt, z1 + o}, {x1 - k, yt, z1 + o}, INK);
        g.op.quad({x1, base, z0 - o}, {x1 - k, base, z0 - o}, {x1 - k, yt, z0 - o}, {x1, yt, z0 - o}, INK);
        g.op.quad({x0 + k, base, z0 - o}, {x0, base, z0 - o}, {x0, yt, z0 - o}, {x0 + k, yt, z0 - o}, INK);
        // east (+x) and west (-x) faces
        g.op.quad({x1 + o, base, z1}, {x1 + o, base, z1 - k}, {x1 + o, yt, z1 - k}, {x1 + o, yt, z1}, INK);
        g.op.quad({x1 + o, base, z0 + k}, {x1 + o, base, z0}, {x1 + o, yt, z0}, {x1 + o, yt, z0 + k}, INK);
        g.op.quad({x0 - o, base, z0}, {x0 - o, base, z0 + k}, {x0 - o, yt, z0 + k}, {x0 - o, yt, z0}, INK);
        g.op.quad({x0 - o, base, z1 - k}, {x0 - o, base, z1}, {x0 - o, yt, z1}, {x0 - o, yt, z1 - k}, INK);
        // the line where the walls meet the pavement
        float y0 = gy - 0.2f, y1 = gy + 0.22f;
        g.op.quad({x0, y0, z1 + o}, {x1, y0, z1 + o}, {x1, y1, z1 + o}, {x0, y1, z1 + o}, INK);
        g.op.quad({x1, y0, z0 - o}, {x0, y0, z0 - o}, {x0, y1, z0 - o}, {x1, y1, z0 - o}, INK);
        g.op.quad({x1 + o, y0, z1}, {x1 + o, y0, z0}, {x1 + o, y1, z0}, {x1 + o, y1, z1}, INK);
        g.op.quad({x0 - o, y0, z0}, {x0 - o, y0, z1}, {x0 - o, y1, z1}, {x0 - o, y1, z0}, INK);
        if (!parapet) {   // bare roof edge: a band round the top of the walls
            float ya = top - k;
            g.op.quad({x0, ya, z1 + o}, {x1, ya, z1 + o}, {x1, top, z1 + o}, {x0, top, z1 + o}, INK);
            g.op.quad({x1, ya, z0 - o}, {x0, ya, z0 - o}, {x0, top, z0 - o}, {x1, top, z0 - o}, INK);
            g.op.quad({x1 + o, ya, z1}, {x1 + o, ya, z0}, {x1 + o, top, z0}, {x1 + o, top, z1}, INK);
            g.op.quad({x0 - o, ya, z0}, {x0 - o, ya, z1}, {x0 - o, top, z1}, {x0 - o, top, z0}, INK);
        }
    }
    if (details && (x1 - x0) * (z1 - z0) > 90) {
        bool ad = true;
        int n = g.r.i(0, 3);
        for (int i = 0; i < n; i++) {
            float w = g.r.r(1.5f, 3.5f), d = g.r.r(1.5f, 3.f);
            float cx = g.r.r(x0 + 2 + w, x1 - 2 - w), cz = g.r.r(z0 + 2 + d, z1 - 2 - d);
            if (cx - w < x0 + 1 || cz - d < z0 + 1) continue;
            float hh = g.r.r(1, 2.2f); if (!ad) g.op.box(cx - w / 2, top, cz - d / 2, cx + w / 2, top + hh, cz + d / 2, rgb(150, 150, 155));
        }
        if (g.r.f() < 0.2f && x1 - x0 > 10 && z1 - z0 > 10)
            { V3 c = {g.r.r(x0 + 4, x1 - 4), top, g.r.r(z0 + 4, z1 - 4)}; if (!ad) g.op.cylinder(c, 1.8f, 1.8f, 3.2f, 6, rgb(130, 95, 70)); }
    }
    g.boxes.push_back({x0, z0, x1, z1, top});
    boxShadow(g, x0, z0, x1, z1, top - groundMin(x0, z0, x1, z1), 0);
}
}
namespace act { bool clearZone(float x, float z); }
namespace world {
static bool inTown = false;                 // town.cpp is planting its own
static bool townOK(float x, float z) { return inTown || !town::blocks(x - 0.8f, z - 0.8f, x + 0.8f, z + 0.8f); }
static void leafShadow(Gen &g, float x, float z, float r, float h); static void tree(Gen &g, float x, float z, float s); static void lamp(Gen &g, float x, float z);
// ------------------------------------------------------------- dressing helpers
// A face frame: origin o on the wall line, u = unit along (left->right seen from outside), n = unit outward.
// All frames are axis-aligned, so local boxes map to plain AABBs.
struct Face { V2 o, u, n; float len; };
static V3 fpt(const Face &f, float a, float d, float y) { return {f.o.x + f.u.x * a + f.n.x * d, y, f.o.z + f.u.z * a + f.n.z * d}; }
static void fbox(MeshBuilder &m, const Face &f, float a0, float a1, float d0, float d1, float y0, float y1, RGB c, bool top = true) {
    V3 p = fpt(f, a0, d0, 0), q = fpt(f, a1, d1, 0);
    m.box(std::min(p.x, q.x), y0, std::min(p.z, q.z), std::max(p.x, q.x), y1, std::max(p.z, q.z), c, top);
}
static void fsolid(Gen &g, const Face &f, float a0, float a1, float d0, float d1, float top) {
    V3 p = fpt(f, a0, d0, 0), q = fpt(f, a1, d1, 0);
    g.boxes.push_back({std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z), top});
}
// flat quad on a face (offset d out of the wall), a0..a1 along, y0..y1 up
static void fquad(MeshBuilder &m, const Face &f, float a0, float a1, float d, float y0, float y1, RGB c) {
    m.quad(fpt(f, a0, d, y0), fpt(f, a1, d, y0), fpt(f, a1, d, y1), fpt(f, a0, d, y1), c);
}
// k: 0 south (+z), 1 north, 2 east (+x), 3 west
static Face boxFace(const Box &b, int k) {
    switch (k) {
        case 0: return {{b.x0, b.z1}, {1, 0}, {0, 1}, b.x1 - b.x0};
        case 1: return {{b.x1, b.z0}, {-1, 0}, {0, -1}, b.x1 - b.x0};
        case 2: return {{b.x1, b.z1}, {0, -1}, {1, 0}, b.z1 - b.z0};
        default: return {{b.x0, b.z0}, {0, 1}, {-1, 0}, b.z1 - b.z0};
    }
}
static float faceGround(const Face &f, float a0, float a1) {
    V3 p = fpt(f, a0, 0.5f, 0), q = fpt(f, a1, 0.5f, 0);
    return std::max(height(p.x, p.z), height(q.x, q.z));
}
// sidewalk frame for block (bx,bz): s 0=W 1=N 2=E 3=S; o = origin at the curb, n points from the curb into the sidewalk
static Face sideFace(int bx, int bz, int s) {
    float X = bx * BLOCK, Z = bz * BLOCK;
    switch (s) {
        case 0: return {{X + 16, Z}, {0, 1}, {1, 0}, 96};
        case 1: return {{X, Z + 16}, {1, 0}, {0, 1}, 96};
        case 2: return {{X + 96, Z}, {0, 1}, {-1, 0}, 96};
        default: return {{X, Z + 96}, {1, 0}, {0, -1}, 96};
    }
}
#include "green.inc"
// ------------------------------------------------------------- district identity props
// Mission / Hashbury mural on a blank wall: bold bands, a big sun, zig-zag hills (a dozen flat quads)
static void mural(Gen &g, const Face &f, float y0, float y1, Rng &r) {
    static const RGB MC[] = {rgb(250, 90, 40), rgb(40, 170, 200), rgb(250, 210, 40), rgb(200, 50, 150), rgb(60, 180, 90), rgb(120, 70, 200), rgb(240, 60, 70)};
    float a0 = 0.6f, a1 = f.len - 0.6f, d = 0.07f; if (a1 - a0 < 4 || y1 - y0 < 3) return;
    int c0 = r.i(0, 6);
    fquad(g.op, f, a0, a1, d, y0, y1, MC[c0]);                                                  // sky
    float hb = y0 + (y1 - y0) * 0.35f;
    fquad(g.op, f, a0, a1, d + 0.01f, y0, hb, MC[(c0 + 3) % 7]);                                // ground band
    int n = std::max(2, (int)((a1 - a0) / 3.f)); float w = (a1 - a0) / n;                      // zig-zag hills
    for (int i = 0; i < n; i++) {
        float m = a0 + (i + 0.5f) * w, ht = hb + (y1 - hb) * r.r(0.2f, 0.55f);
        g.op.tri(fpt(f, a0 + i * w, d + 0.02f, hb), fpt(f, a0 + (i + 1) * w, d + 0.02f, hb), fpt(f, m, d + 0.02f, ht), MC[(c0 + 1 + (i & 1) * 4) % 7]);
    }
    float sa = r.r(a0 + 1.6f, a1 - 1.6f), sy = y1 - 1.6f, sr = std::min(1.3f, (y1 - y0) * 0.2f);   // sun
    for (int i = 0; i < 6; i++) {
        float t0 = i * PI / 3, t1 = (i + 1) * PI / 3;
        g.op.tri(fpt(f, sa, d + 0.03f, sy), fpt(f, sa + cosf(t0) * sr, d + 0.03f, sy + sinf(t0) * sr), fpt(f, sa + cosf(t1) * sr, d + 0.03f, sy + sinf(t1) * sr), MC[(c0 + 2) % 7]);
    }
    fquad(g.op, f, a0 - 0.15f, a1 + 0.15f, d - 0.01f, y1, y1 + 0.18f, INK);                     // ink frame top
}
// Queen Anne corner turret on a row house (Hashbury / Fog Row victorians)
static void turret(Gen &g, float x, float z, float y0, float y1, RGB wall, RGB roofc) { Inked ink_(g);
    g.op.cylinder({x, y0, z}, 1.7f, 1.7f, y1 - y0, 6, wall, false);
    g.op.cylinder({x, y1, z}, 2.0f, 2.0f, 0.35f, 6, rgb(250, 248, 238));
    g.op.cylinder({x, y1 + 0.35f, z}, 2.0f, 0.f, 3.4f, 6, roofc, false);
    g.op.box(x - 0.1f, y1 + 3.6f, z - 0.1f, x + 0.1f, y1 + 4.4f, z + 0.1f, rgb(250, 200, 40));
    g.boxes.push_back({x - 1.5f, z - 1.5f, x + 1.5f, z + 1.5f, y1});
}
// a string of little papel picado flags across a Mission street
static void flagString(Gen &g, V2 a, V2 b, int n) {
    static const RGB FC[] = {rgb(250, 60, 120), rgb(40, 190, 230), rgb(250, 220, 40), rgb(90, 210, 90), rgb(250, 130, 30), rgb(170, 90, 240)};
    float ya = height(a.x, a.z), yb = height(b.x, b.z), top = 7.f;
    for (V2 p : {a, b}) { float y = height(p.x, p.z); g.op.box(p.x - 0.15f, y, p.z - 0.15f, p.x + 0.15f, y + top + 0.4f, p.z + 0.15f, rgb(70, 60, 70), false);
        g.boxes.push_back({p.x - 0.25f, p.z - 0.25f, p.x + 0.25f, p.z + 0.25f, y + top}); }
    V3 prev = {a.x, ya + top, a.z};
    float dx = (b.x - a.x) / (n + 1), dz = (b.z - a.z) / (n + 1), l = sqrtf(dx * dx + dz * dz), ux = dx / l * 0.45f, uz = dz / l * 0.45f;
    for (int i = 1; i <= n + 1; i++) {
        float t = i / (float)(n + 1);
        V3 p = {lerpf(a.x, b.x, t), lerpf(ya, yb, t) + top - sinf(t * PI) * 1.2f, lerpf(a.z, b.z, t)};
        g.op.quad(prev, p, {p.x, p.y + 0.08f, p.z}, {prev.x, prev.y + 0.08f, prev.z}, rgb(30, 20, 30));
        if (i <= n) g.op.tri({p.x - ux, p.y, p.z - uz}, {p.x + ux, p.y, p.z + uz}, {p.x, p.y - 0.9f, p.z}, FC[i % 6]);
        prev = p;
    }
}
// Lantern District market stall on the building line: table of bright produce under a striped awning
static void marketStall(Gen &g, const Face &f, float a, Rng &r) { Inked ink_(g);
    static const RGB PR[] = {rgb(240, 60, 40), rgb(250, 170, 30), rgb(110, 200, 60), rgb(250, 230, 70), rgb(200, 60, 160)};
    float y = faceGround(f, a, a + 3.2f);
    fbox(g.op, f, a, a + 3.2f, 5.2f, 6.6f, y, y + 0.85f, rgb(150, 100, 60));
    for (int i = 0; i < 3; i++) g.op.quad(fpt(f, a + 0.15f + i * 1.0f, 5.35f, y + 0.9f), fpt(f, a + 0.95f + i * 1.0f, 5.35f, y + 0.9f), fpt(f, a + 0.95f + i * 1.0f, 6.45f, y + 1.05f), fpt(f, a + 0.15f + i * 1.0f, 6.45f, y + 1.05f), PR[r.i(0, 4)]);
    fquad(g.op, f, a + 0.05f, a + 0.2f, 5.15f, y, y + 2.4f, rgb(60, 50, 50));
    fquad(g.op, f, a + 3.0f, a + 3.15f, 5.15f, y, y + 2.4f, rgb(60, 50, 50));
    RGB aw = r.f() < 0.5f ? rgb(220, 40, 35) : rgb(250, 190, 30);
    g.op.quad(fpt(f, a - 0.2f, 7.2f, y + 2.7f), fpt(f, a + 3.4f, 7.2f, y + 2.7f), fpt(f, a + 3.4f, 4.8f, y + 2.3f), fpt(f, a - 0.2f, 4.8f, y + 2.3f), aw);
    fquad(g.op, f, a - 0.2f, a + 3.4f, 4.8f, y + 1.95f, y + 2.3f, rgb(250, 245, 230));
    fsolid(g, f, a, a + 3.2f, 5.1f, 6.6f, y + 1.1f);
}
// beach umbrella + towel, or a lifeguard tower
static void beachProp(Gen &g, float x, float z, uint32_t h) { Inked ink_(g);
    if (town::blocks(x - 2, z - 2, x + 2, z + 3)) return;
    float y = height(x, z);
    static const RGB UC[] = {rgb(240, 60, 60), rgb(40, 150, 230), rgb(250, 210, 40), rgb(60, 190, 110), rgb(240, 120, 200)};
    if (h % 7 == 0) {   // lifeguard tower: stilts, a hut, a ramp
        RGB w = rgb(245, 245, 235), red = rgb(220, 50, 40);
        for (int k = 0; k < 4; k++) { float px = x + ((k & 1) ? 1.3f : -1.3f), pz = z + ((k & 2) ? 1.3f : -1.3f); g.op.box(px - 0.15f, y, pz - 0.15f, px + 0.15f, y + 2.4f, pz + 0.15f, w, false); }
        g.op.box(x - 1.6f, y + 2.4f, z - 1.6f, x + 1.6f, y + 4.4f, z + 1.6f, rgb(90, 190, 220));
        g.op.box(x - 1.9f, y + 4.4f, z - 1.9f, x + 1.9f, y + 4.7f, z + 1.9f, red);
        g.op.quad({x - 1.0f, y + 2.4f, z + 1.6f}, {x + 1.0f, y + 2.4f, z + 1.6f}, {x + 1.0f, y + 0.02f, z + 4.6f}, {x - 1.0f, y + 0.02f, z + 4.6f}, rgb(190, 150, 100));
        g.boxes.push_back({x - 1.6f, z - 1.6f, x + 1.6f, z + 1.6f, y + 4.7f});
        boxShadow(g, x - 1.6f, z - 1.6f, x + 1.6f, z + 1.6f, 4.7f, 0);
        return;
    }
    const float tx = x + 0.6f, tz = z + 1.4f; const RGB c = UC[h % 5], c2 = UC[(h >> 4) % 5], cream = rgb(252, 246, 230); const int kind = (h >> 8) % 6;
    auto towel = [&](float px, float pz, RGB k) { for (int i = 0; i < 5; i++) { float b = pz - 1.15f + i * 0.46f; g.op.quad({px - 0.6f, y + 0.06f, b + 0.46f}, {px + 0.6f, y + 0.06f, b + 0.46f}, {px + 0.6f, y + 0.06f, b}, {px - 0.6f, y + 0.06f, b}, i & 1 ? cream : k); } };
    auto tanner = [&](float px, float pz, uint32_t q) {   // face down, having a lovely time. The sign said optional
        static const RGB SK[4] = {rgb(246, 196, 160), rgb(206, 146, 106), rgb(142, 92, 66), rgb(250, 142, 120)}, HR[4] = {rgb(60, 40, 36), rgb(240, 200, 90), rgb(170, 80, 50), rgb(110, 200, 220)}; RGB s = SK[q & 3], k = HR[(q >> 2) & 3]; bool bare = ((q >> 4) & 3) == 0; float b = y + 0.06f;
        for (int e = -1; e <= 1; e += 2) { g.op.box(px + e * 0.17f - 0.11f, b, pz + 0.2f, px + e * 0.17f + 0.11f, b + 0.2f, pz + 1.0f, s); g.op.box(px + e * 0.44f - 0.09f, b, pz - 0.75f, px + e * 0.44f + 0.09f, b + 0.16f, pz - 0.1f, s); g.op.box(px + e * 0.15f - 0.15f, b, pz - 0.08f, px + e * 0.15f + 0.15f, b + 0.36f, pz + 0.24f, bare ? shade(s, 1.08f) : c); }
        g.op.box(px - 0.32f, b, pz - 0.7f, px + 0.32f, b + 0.26f, pz + 0.05f, s); if (!bare) g.op.box(px - 0.33f, b + 0.1f, pz - 0.5f, px + 0.33f, b + 0.28f, pz - 0.4f, c); g.op.box(px - 0.24f, b, pz - 1.16f, px + 0.24f, b + 0.42f, pz - 0.74f, k); };
    if (kind <= 3) {   // a striped umbrella with somebody under it, more or less
        for (int i = 0; i < 8; i++) { float a0 = i * PI / 4, a1 = a0 + PI / 4; auto P = [&](float a, float r, float hh) { return V3{x + cosf(a) * r, y + hh, z + sinf(a) * r}; }; RGB k = i & 1 ? cream : c; float l = 0.86f + 0.16f * (sinf(a0 + 0.4f) * 0.6f + cosf(a0 + 0.4f) * 0.6f); g.op.quad(P(a1, 1.95f, 1.9f), P(a0, 1.95f, 1.9f), P(a0, 1.1f, 2.4f), P(a1, 1.1f, 2.4f), shade(k, l)); g.op.tri(P(a1, 1.1f, 2.4f), P(a0, 1.1f, 2.4f), {x, y + 2.62f, z}, shade(k, l * 1.06f)); }
        g.op.box(x - 0.07f, y, z - 0.07f, x + 0.07f, y + 2.75f, z + 0.07f, rgb(240, 240, 240)); g.cast.push_back({x, z, 2.0f, 0, 2.75f, GROUND, -1, K_LEAF});
        towel(tx + 0.4f, tz + 0.7f, c2); if (kind != 3) tanner(tx + 0.4f, tz + 0.7f, h >> 12); if (kind == 1) { towel(tx + 1.9f, tz + 0.5f, c); tanner(tx + 1.9f, tz + 0.5f, h >> 17); }
        ibox(g, x - 1.7f, y, z + 1.6f, x - 0.8f, y + 0.55f, z + 2.2f, rgb(70, 150, 220)); ibox(g, x - 1.74f, y + 0.55f, z + 1.56f, x - 0.76f, y + 0.68f, z + 2.24f, cream);   // a cooler
    } else if (kind == 4) {   // a sandcastle with planning permission
        const RGB sd = rgb(236, 204, 136); g.op.box(x - 1.3f, y, z - 1.1f, x + 1.3f, y + 0.55f, z + 1.1f, sd); for (int i = 0; i < 4; i++) { float px = x + (i & 1 ? 1.25f : -1.25f), pz = z + (i & 2 ? 1.05f : -1.05f); g.op.cylinder({px, y, pz}, 0.42f, 0.36f, 1.0f, 7, sd); g.op.cylinder({px, y + 1.0f, pz}, 0.42f, 0.04f, 0.5f, 7, shade(sd, 0.88f), false); } g.op.cylinder({x, y + 0.55f, z}, 0.5f, 0.42f, 0.9f, 7, sd); g.op.box(x - 0.03f, y + 1.4f, z - 0.03f, x + 0.03f, y + 2.2f, z + 0.03f, rgb(120, 84, 60)); g.op.tri({x, y + 1.8f, z}, {x + 0.7f, y + 2.0f, z}, {x, y + 2.2f, z}, c);
        for (int i = 0; i < 12; i++) { float a = i * PI / 6; g.op.quad({x + cosf(a + 0.52f) * 2.1f, y + 0.05f, z + sinf(a + 0.52f) * 1.9f}, {x + cosf(a) * 2.1f, y + 0.05f, z + sinf(a) * 1.9f}, {x + cosf(a) * 2.6f, y + 0.05f, z + sinf(a) * 2.4f}, {x + cosf(a + 0.52f) * 2.6f, y + 0.05f, z + sinf(a + 0.52f) * 2.4f}, rgb(96, 190, 220)); } boxShadow(g, x - 1.3f, z - 1.1f, x + 1.3f, z + 1.1f, 0.9f, 0);
    } else {   // a beach ball, a towel, no owner
        towel(tx + 0.6f, tz, c); const RGB BC[3] = {c, cream, c2}; for (int r = 0; r < 3; r++) for (int i = 0; i < 9; i++) { static const float PH[4] = {-0.5f, 0.2f, 0.85f, 1.5708f}; float a0 = i * 2 * PI / 9, a1 = a0 + 2 * PI / 9; auto P = [&](float a, float p) { return V3{x - 0.8f + cosf(a) * cosf(p) * 0.6f, y + 0.5f + sinf(p) * 0.6f, z + sinf(a) * cosf(p) * 0.6f}; }; g.op.quad(P(a1, PH[r]), P(a0, PH[r]), P(a0, PH[r + 1]), P(a1, PH[r + 1]), shade(BC[i / 1 % 3], r == 0 ? 0.8f : 1)); } leafShadow(g, x - 0.8f, z, 0.6f, 0.6f);
    }
}
// a stack of shipping containers: ribs you can count, and what's inside written on the lid
static void shipStack(Gen &g, float x, float y, float z, float L, int n, const RGB *c) {
    { Inked ink_(g, 0.1f); for (int s = 0; s < n; s++) { float o = s ? ((hash2((int)x, s, 3) & 7) - 3.5f) * 0.05f : 0; for (int i = 0; i < 2; i++) g.op.box(x + o + i * L / 2, y + s * 2.6f, z - 1.2f, x + o + (i + 1) * L / 2, y + (s + 1) * 2.6f - 0.06f, z + 1.2f, c[s], s == n - 1); } }
    int nr = (int)(L / 0.62f); for (int s = 0; s < n; s++) for (int i = 0; i < nr; i++) { float a = x + 0.25f + i * 0.62f; g.op.box(a, y + s * 2.6f + 0.16f, z + 1.2f, a + 0.24f, y + s * 2.6f + 2.4f, z + 1.26f, shade(c[s], 0.8f)); }
    float t = y + n * 2.6f - 0.06f; for (int i = 0; i < nr; i++) { float a = x + 0.25f + i * 0.62f; g.op.box(a, t, z - 1.1f, a + 0.24f, t + 0.05f, z + 1.1f, shade(c[n - 1], 0.87f)); }
    static const char *const T[8] = {"EVERSTUCK", "LIVE BEES", "NOT DRUGS", "OOPS LINE", "ALL LEFT SHOES", "GREG", "HAPLESS", "HAUNTED"}; uint32_t h = hash2((int)(x * 3.1f + z * 7.7f), (int)(z * 2.3f), 8181); h ^= h >> 13; if (h % 5 == 4) return;
    RGB k = c[n - 1]; bool pale = k.r + k.g + k.b > 560; const char *w = T[(h >> 4) & 7]; float sz = std::min(1.35f, (L - 0.8f) / ::town::Art::textW(w, 1)); ::town::Art A(&g.op, 0, m4trans(x + L / 2, t + 0.08f, z + sz * 0.5f)); A.text(w, {0, 0, 0}, {1, 0, 0}, {0, 0, -1}, sz, pale ? rgb(200, 60, 48) : rgb(250, 246, 234), 1.2f);
}
// container gantry crane at the water's edge, boom reaching out along (dx,dz)
static void dockCrane(Gen &g, float x, float z, float dx, float dz) { Inked ink_(g);
    float y = height(x, z), H = 24, sx = -dz, sz = dx;   // legs 10 m apart across, 8 m along
    RGB c = rgb(220, 70, 45), w = rgb(240, 240, 235);
    for (int k = 0; k < 4; k++) {
        float al = (k & 1) ? 4.f : -4.f, ac = (k & 2) ? 5.f : -5.f;
        float px = x + dx * al + sx * ac, pz = z + dz * al + sz * ac;
        g.op.box(px - 0.45f, y, pz - 0.45f, px + 0.45f, y + H, pz + 0.45f, c, false);
        g.boxes.push_back({px - 0.5f, pz - 0.5f, px + 0.5f, pz + 0.5f, y + H});
    }
    auto seg = [&](float a0, float a1, float c0, float c1, float y0, float y1, RGB col) {   // box in the crane's frame
        float ax = x + dx * a0 + sx * c0, az = z + dz * a0 + sz * c0, bx = x + dx * a1 + sx * c1, bz = z + dz * a1 + sz * c1;
        g.op.box(std::min(ax, bx), y0, std::min(az, bz), std::max(ax, bx), y1, std::max(az, bz), col);
    };
    seg(-4.4f, 4.4f, -5.5f, -4.5f, y + H - 2, y + H, c); seg(-4.4f, 4.4f, 4.5f, 5.5f, y + H - 2, y + H, c);   // portal beams
    seg(-14.f, 30.f, -1.2f, 1.2f, y + H, y + H + 2.2f, w);                                                       // boom out over the water
    seg(-13.f, -8.f, -2.f, 2.f, y + H - 1.5f, y + H, rgb(120, 120, 125));                                         // counterweight
    seg(-1.5f, 1.5f, -2.5f, 2.5f, y + H + 2.2f, y + H + 9.f, c);                                                  // A-frame head
    seg(6.f, 8.5f, -1.4f, 1.4f, y + H - 2.4f, y + H, rgb(250, 200, 40));                                          // trolley + cab
    seg(6.9f, 7.6f, -0.1f, 0.1f, y + 8.f, y + H - 2.4f, rgb(40, 40, 45));                                         // hoist line
    seg(5.f, 9.5f, -1.3f, 1.3f, y + 6.f, y + 8.f, rgb(50, 110, 170));                                             // a box on the hook
    g.glows.push_back({{x + dx * 30, y, z + dz * 30}, rgb(255, 60, 40), 3});
    boxShadow(g, std::min(x - 6, x + dx * 30), std::min(z - 6, z + dz * 30), std::max(x + 6, x + dx * 30), std::max(z + 6, z + dz * 30), 4, 0);
}
// parked semi-trailer + cab (static set dressing at warehouse loading yards), along x
static void semiTruck(Gen &g, float x, float z, Rng &r) { Inked ink_(g);
    float y = height(x, z);
    static const RGB TC[] = {rgb(240, 240, 235), rgb(200, 60, 45), rgb(50, 100, 170), rgb(250, 190, 40)};
    RGB t = TC[r.i(0, 3)];
    g.op.box(x, y + 0.3f, z - 0.5f, x + 11, y + 1.1f, z + 0.5f, rgb(40, 40, 45), false);
    g.op.box(x, y + 1.1f, z - 1.3f, x + 11, y + 4.0f, z + 1.3f, t);
    g.op.quad({x + 0.5f, y + 4.01f, z + 1.f}, {x + 10.5f, y + 4.01f, z + 1.f}, {x + 10.5f, y + 4.01f, z - 1.f}, {x + 0.5f, y + 4.01f, z - 1.f}, shade(t, 0.9f));
    { static const char *const W[5] = {"WIDE LOAD OF LIES", "FRESH-ISH FISH", "MOVING ON (LINDA)", "CLOWN FREIGHT", "HONK IF GREG"}; const char *w = W[hash2((int)(x * 2.7f + z * 5.3f), 7, 61) % 5]; float sz = std::min(1.3f, 9.6f / ::town::Art::textW(w, 1)); ::town::Art A(&g.op, 0, m4trans(x + 5.5f, y + 4.04f, z + sz * 0.5f)); A.text(w, {0, 0, 0}, {1, 0, 0}, {0, 0, -1}, sz, t.r + t.g + t.b > 600 ? rgb(214, 70, 50) : rgb(250, 246, 234), 1.2f); }
    RGB cab = TC[r.i(0, 3)];
    g.op.box(x + 11.4f, y + 0.4f, z - 1.25f, x + 14.2f, y + 3.4f, z + 1.25f, cab);
    g.op.quad({x + 14.22f, y + 2.0f, z - 1.f}, {x + 14.22f, y + 2.0f, z + 1.f}, {x + 14.22f, y + 3.1f, z + 1.f}, {x + 14.22f, y + 3.1f, z - 1.f}, rgb(40, 55, 80));
    g.boxes.push_back({x, z - 1.3f, x + 14.2f, z + 1.3f, y + 4.f});
    boxShadow(g, x, z - 1.3f, x + 14.2f, z + 1.3f, 4.f, 0);
}
// plaza fountain: basin, water, a column with a bowl; benches round it
static void fountain(Gen &g, float x, float z) { Inked ink_(g);
    float y = height(x, z);
    const RGB st = rgb(226, 216, 196), wa = rgb(96, 196, 226), li = rgb(206, 242, 250);
    g.op.cylinder({x, y - 0.5f, z}, 4.7f, 4.7f, 1.3f, 14, st, false); for (int i = 0; i < 14; i++) { float a0 = i * PI / 7, a1 = a0 + PI / 7; auto P = [&](float a, float r, float h) { return V3{x + cosf(a) * r, y + h, z + sinf(a) * r}; }; g.op.quad(P(a1, 4.0f, 0.82f), P(a0, 4.0f, 0.82f), P(a0, 4.85f, 0.82f), P(a1, 4.85f, 0.82f), i & 1 ? st : shade(st, 0.9f)); g.op.tri({x, y + 0.5f, z}, P(a1, 4.05f, 0.5f), P(a0, 4.05f, 0.5f), wa); g.op.quad(P(a1, 2.3f, 0.53f), P(a0, 2.3f, 0.53f), P(a0, 2.75f, 0.53f), P(a1, 2.75f, 0.53f), li); }
    g.op.cylinder({x, y + 0.5f, z}, 0.7f, 0.5f, 1.3f, 8, st, false); g.op.cylinder({x, y + 1.8f, z}, 0.6f, 2.0f, 0.5f, 12, st, false); g.op.cylinder({x, y + 2.2f, z}, 1.85f, 1.85f, 0.05f, 12, wa); g.op.cylinder({x, y + 2.2f, z}, 0.4f, 0.32f, 1.1f, 7, st, false); g.op.cylinder({x, y + 3.3f, z}, 0.35f, 1.1f, 0.35f, 9, st, false); g.op.cylinder({x, y + 3.6f, z}, 1.0f, 0.1f, 0.9f, 8, li, false);
    for (int i = 0; i < 8; i++) { float a = i * PI / 4 + 0.2f, c = cosf(a), s = sinf(a); g.op.quad({x + c * 1.8f - s * 0.13f, y + 2.3f, z + s * 1.8f + c * 0.13f}, {x + c * 1.8f + s * 0.13f, y + 2.3f, z + s * 1.8f - c * 0.13f}, {x + c * 2.6f + s * 0.2f, y + 0.55f, z + s * 2.6f - c * 0.2f}, {x + c * 2.6f - s * 0.2f, y + 0.55f, z + s * 2.6f + c * 0.2f}, i & 1 ? li : wa); }
    g.boxes.push_back({x - 4.2f, z - 4.2f, x + 4.2f, z + 4.2f, y + 0.7f});
    boxShadow(g, x - 1.5f, z - 1.5f, x + 1.5f, z + 1.5f, 3.5f, 0);
    for (int k = 0; k < 4; k++) {
        float a = k * PI / 2, bx = x + cosf(a) * 7.5f, bz = z + sinf(a) * 7.5f, hw = (k & 1) ? 1.2f : 0.35f, hd = (k & 1) ? 0.35f : 1.2f;
        g.op.box(bx - hw, y + 0.4f, bz - hd, bx + hw, y + 0.6f, bz + hd, rgb(170, 110, 55));
        g.boxes.push_back({bx - hw, bz - hd, bx + hw, bz + hd, y + 0.6f});
    }
}
// building-site tower crane (Financial skyline)
static void towerCrane(Gen &g, float x, float z, float H, float ang) {
    float y = height(x, z), ca = cosf(ang), sa = sinf(ang);
    RGB yl = rgb(250, 190, 30);
    g.op.box(x - 1.f, y, z - 1.f, x + 1.f, y + H, z + 1.f, yl, false);
    g.op.box(x - 1.3f, y + H, z - 1.3f, x + 1.3f, y + H + 2.4f, z + 1.3f, rgb(240, 240, 235));
    float jx = x + ca * 34, jz = z + sa * 34, kx = x - ca * 12, kz = z - sa * 12;
    g.op.box(std::min(kx, jx) - (fabsf(sa) > 0.5f ? 0.7f : 0), y + H + 2.4f, std::min(kz, jz) - (fabsf(ca) > 0.5f ? 0.7f : 0),
             std::max(kx, jx) + (fabsf(sa) > 0.5f ? 0.7f : 0), y + H + 3.6f, std::max(kz, jz) + (fabsf(ca) > 0.5f ? 0.7f : 0), yl);
    g.op.box(kx - 1.5f, y + H + 0.6f, kz - 1.5f, kx + 1.5f, y + H + 2.4f, kz + 1.5f, rgb(120, 120, 125));
    g.op.box(x - 0.3f, y + H + 3.6f, z - 0.3f, x + 0.3f, y + H + 8.f, z + 0.3f, yl, false);
    float hx = x + ca * 24, hz = z + sa * 24;
    g.op.box(hx - 0.06f, y + H * 0.45f, hz - 0.06f, hx + 0.06f, y + H + 2.4f, hz + 0.06f, rgb(40, 40, 45), false);
    g.op.box(hx - 1.6f, y + H * 0.45f - 1.f, hz - 0.5f, hx + 1.6f, y + H * 0.45f, hz + 0.5f, rgb(200, 80, 50));
    g.neon.box(x - 0.35f, y + H + 7.6f, z - 0.35f, x + 0.35f, y + H + 8.2f, z + 0.35f, rgb(255, 50, 40));
    g.boxes.push_back({x - 1.f, z - 1.f, x + 1.f, z + 1.f, y + H});
}
// octagonal glass tower with window facade on every face and a lit crown
static void roundTower(Gen &g, float cx, float cz, float r, float h, RGB wall) {
    float base = groundMin(cx - r, cz - r, cx + r, cz + r) - 2, top = groundMax(cx - r, cz - r, cx + r, cz + r) + h;
    for (int i = 0; i < 8; i++) {
        float a0 = (i + 0.5f) * PI / 4, a1 = (i + 1.5f) * PI / 4;
        V3 p0 = {cx + cosf(a0) * r, base, cz + sinf(a0) * r}, p1 = {cx + cosf(a1) * r, base, cz + sinf(a1) * r};
        V3 q0 = {p0.x, top, p0.z}, q1 = {p1.x, top, p1.z};
        facadeWall(g, 0, p1, p0, q0, q1, wall, r * 0.77f, top - base, 0.8f);
    }
    g.op.cylinder({cx, top, cz}, r * 1.04f, r * 0.8f, 3.f, 8, shade(wall, 1.15f));
    g.op.cylinder({cx, top + 3, cz}, r * 0.8f, r * 0.2f, 9.f, 8, rgb(235, 240, 245));
    g.neon.cylinder({cx, top + 0.4f, cz}, r * 1.06f, r * 1.06f, 0.6f, 8, rgb(120, 220, 255), false);
    g.op.box(cx - 0.2f, top + 12, cz - 0.2f, cx + 0.2f, top + 18, cz + 0.2f, rgb(200, 200, 205), false);
    g.boxes.push_back({cx - r * 0.85f, cz - r * 0.85f, cx + r * 0.85f, cz + r * 0.85f, top});
    boxShadow(g, cx - r * 0.8f, cz - r * 0.8f, cx + r * 0.8f, cz + r * 0.8f, top - base, 0);
}
static const RGB NEON[] = {rgb(255, 60, 160), rgb(60, 230, 255), rgb(255, 230, 60), rgb(80, 255, 120), rgb(255, 90, 50), rgb(190, 90, 255)};
static void spill(Gen &g, const Face &f, float a0, float a1, RGB c);
#include "signs.inc"
#include "people.inc"
#include "roofs.inc"
// Sidewalk furniture: chunky, bold and sparse. Curb-line items sit 0.5-1.6 m in from the curb, building-line
// items 6-7.6 m in, so the middle of the sidewalk stays clear for peds and doors. Never in the corner squares.
static void streetProps(Gen &g, int bx, int bz) {
    Rng r(hash2(bx, bz, 3131));
    int di = districtAt(bx * BLOCK + 56, bz * BLOCK + 56); if (di < 0) return;
    Style st = DISTRICTS[di].style;
    float dens = st == S_TOWER ? 0.44f : st == S_MID ? 0.55f : st == S_ROW ? 0.5f : st == S_WARE ? 0.3f : st == S_SPARSE ? 0.2f : 0.05f;
    bool leafy = st == S_ROW || st == S_MID || st == S_SPARSE;
    auto ok = [&](const Face &f, float a0, float a1, float d0, float d1) {
        V3 p = fpt(f, a0, d0, 0), q = fpt(f, a1, d1, 0);
        const int sideways = fabsf(f.u.x) > 0.5f; if (alleyOf(bx, bz).on && alleyOf(bx, bz).ns == (sideways != 0) && alleyMouth(bx, bz, std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z))) return false;
        return cellAt(p.x, p.z) == C_WALK && cellAt(q.x, q.z) == C_WALK && cellAt(p.x, q.z) == C_WALK && cellAt(q.x, p.z) == C_WALK
            && !town::blocks(std::min(p.x, q.x) - 0.5f, std::min(p.z, q.z) - 0.5f, std::max(p.x, q.x) + 0.5f, std::max(p.z, q.z) + 0.5f)
            && !rob::blocksLot(std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z))
            && !gangs::blocksLot(std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z));   // keep store doors clear
    };
    bool shelterDone = r.f() > (st == S_SPARSE || st == S_FOREST ? 0.05f : 0.3f);
    for (int s = 0; s < 4; s++) {
        Face f = sideFace(bx, bz, s);
        if (!ok(f, 50, 60, 1, 7)) continue;
        // bus shelter (one per block at most) on the building line
        if (!shelterDone && r.f() < 0.4f) {
            float a = r.r(34, 62);
            if (ok(f, a - 0.5f, a + 6, 3.5f, 7.8f)) {
                shelterDone = true;
                float y = faceGround(f, a, a + 5.5f);
                fbox(g.op, f, a, a + 5.5f, 7.1f, 7.3f, y, y + 2.5f, rgb(150, 200, 225), false);          // glass back
                fbox(g.op, f, a, a + 0.2f, 5.2f, 7.3f, y, y + 2.6f, rgb(60, 60, 66), false);
                fbox(g.op, f, a + 5.3f, a + 5.5f, 5.2f, 7.3f, y, y + 2.6f, rgb(60, 60, 66), false);
                fbox(g.op, f, a - 0.3f, a + 5.8f, 4.8f, 7.6f, y + 2.6f, y + 2.85f, rgb(220, 50, 40));        // bold red roof
                shelterAds(g, f, a, y, hash2(bx, bz, 6262));
                fbox(g.op, f, a + 0.5f, a + 5.0f, 6.4f, 7.1f, y + 0.45f, y + 0.65f, rgb(130, 90, 60));       // seat
                fbox(g.op, f, a - 1.2f, a - 0.95f, 0.6f, 0.85f, y, y + 3.0f, rgb(60, 60, 66), false);        // stop sign pole
                fbox(g.op, f, a - 1.45f, a - 0.7f, 0.55f, 0.9f, y + 2.3f, y + 3.3f, rgb(250, 200, 40));
                fsolid(g, f, a, a + 5.5f, 5.2f, 7.3f, y + 2.85f);
                V3 p = fpt(f, a - 0.3f, 4.8f, 0), q = fpt(f, a + 5.8f, 7.6f, 0);
                boxShadow(g, std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z), 2.85f, 0);
                continue;
            }
        }
        // curb line
        for (float a = 28 + r.r(0, 8); a < 82; a += r.r(15, 26)) {
            if (r.f() > dens) continue;
            float k = r.f(), y = faceGround(f, a - 1, a + 1); if (!ok(f, a - 0.8f, a + 1.9f, 0.4f, 1.8f)) continue;   // a slanting street cuts across this kerb: nothing stands in the road
            if (leafy && k < 0.38f) {                                   // street tree in a pit
                if (!ok(f, a - 1, a + 1, 0.4f, 2.4f)) continue;
                V3 c = fpt(f, a, 1.4f, 0);
                g.op.quad(fpt(f, a - 0.9f, 0.5f, y + 0.08f), fpt(f, a + 0.9f, 0.5f, y + 0.08f), fpt(f, a + 0.9f, 2.3f, y + 0.08f), fpt(f, a - 0.9f, 2.3f, y + 0.08f), rgb(90, 70, 50));
                tree(g, c.x, c.z, r.r(0.75f, 0.9f));
                a += 4;
            } else if (k < 0.50f) {                                    // hydrant
                V3 c = fpt(f, a, 0.8f, 0); hydrant(g, c.x, y, c.z);
                g.boxes.push_back({c.x - .4f, c.z - .4f, c.x + .4f, c.z + .4f, y + 1.2f});
            } else if (k < 0.62f) {                                    // trash can
                { V3 c = fpt(f, a, 1.0f, 0); litterBin(g, c.x, y, c.z, hash2((int)c.x, (int)c.z, 5)); }
                fsolid(g, f, a - 0.5f, a + 0.5f, 0.5f, 1.5f, y + 1.3f);
            } else if (k < 0.76f) {                                    // newspaper boxes, bold colours
                static const RGB NB[] = {rgb(40, 90, 200), rgb(250, 200, 30), rgb(220, 50, 40), rgb(240, 240, 235), rgb(40, 160, 90)};
                int n = 2;
                for (int i = 0; i < n; i++) {
                    RGB c = NB[r.i(0, 4)];
                    newsRack(g, f, a + i * 0.85f, y, c, hash2((int)(a * 4), bx * 64 + bz + i, 6));
                }
                fsolid(g, f, a, a + n * 0.85f, 0.5f, 1.2f, y + 1.15f);
                a += 2;
            } else if (k < 0.87f) {                                    // mailbox
                mailbox(g, f, a, y);
                fsolid(g, f, a - 0.45f, a + 0.45f, 0.55f, 1.45f, y + 1.4f);
            } else {                                                   // phone booth, lit panel at night
                RGB c = r.f() < 0.5f ? rgb(210, 40, 40) : rgb(60, 120, 200);
                sBox(g, f, a - 0.6f, a + 0.6f, 0.5f, 1.7f, y, y + 2.4f, c); sBox(g, f, a - 0.68f, a + 0.68f, 0.42f, 1.78f, y + 2.4f, y + 2.62f, shade(c, 1.2f)); sBox(g, f, a - 0.4f, a + 0.4f, 0.7f, 1.5f, y + 2.62f, y + 2.68f, rgb(250, 246, 232), 0);
                fquad(g.op, f, a - 0.45f, a + 0.45f, 0.48f, y + 0.9f, y + 2.2f, rgb(150, 200, 220));      // glass facing the street
                fquad(g.neon, f, a - 0.45f, a + 0.45f, 0.45f, y + 0.9f, y + 2.2f, rgb(140, 160, 120));
                fsolid(g, f, a - 0.6f, a + 0.6f, 0.5f, 1.7f, y + 2.6f);
                V3 p = fpt(f, a - 0.6f, 0.5f, 0), q = fpt(f, a + 0.6f, 1.7f, 0);
                boxShadow(g, std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z), 2.6f, 0);
                a += 1;
            }
        }
        // building line: benches and planters (Lantern: market stalls)
        if (di == 10) {
            Rng mr(hash2(bx * 4 + s, bz, 1212));
            for (float a = 28 + mr.r(0, 6); a < 78; a += mr.r(6, 14)) {
                if (mr.f() > 0.4f || !ok(f, a - 0.3f, a + 3.5f, 4.7f, 7.3f)) continue;
                marketStall(g, f, a, mr); a += 3.2f;
            }
            continue;
        }
        for (float a = 30 + r.r(0, 10); a < 80; a += r.r(18, 30)) {
            if (r.f() > dens * 0.5f) continue;
            float y = faceGround(f, a, a + 2.6f);
            if (r.f() < 0.5f) {                                        // bench facing the street
                if (!ok(f, a, a + 2.4f, 6.4f, 7.4f)) continue;
                parkBench(g, f, a + 1.2f, y);
                fsolid(g, f, a, a + 2.4f, 6.5f, 7.3f, y + 1.15f);
            } else {                                                   // concrete planter with bright flowers
                if (!ok(f, a, a + 3, 6, 7.6f)) continue;
                static const RGB FL[] = {rgb(240, 70, 110), rgb(250, 200, 40), rgb(170, 80, 220), rgb(250, 120, 40)};
                sBox(g, f, a, a + 3, 6.2f, 7.6f, y, y + 0.62f, rgb(196, 188, 176)); sBox(g, f, a + 0.16f, a + 2.84f, 6.36f, 7.44f, y + 0.62f, y + 0.66f, rgb(84, 62, 50), 0);
                RGB fc = FL[r.i(0, 3)]; for (int k = 0; k < 4; k++) { V3 c = fpt(f, a + 0.55f + k * 0.63f, 6.72f + (k & 1) * 0.36f, y + 0.72f); uint32_t bh = hash2((int)(c.x * 4), (int)(c.z * 4), 9); blob(g, c, 0.46f, 0.42f, 5, bh, rgb(74, 150, 74), 0.07f); g.op.box(c.x - 0.14f, c.y + 0.38f, c.z - 0.14f, c.x + 0.14f, c.y + 0.5f, c.z + 0.14f, fc); g.op.box(c.x + 0.12f, c.y + 0.26f, c.z + 0.08f, c.x + 0.34f, c.y + 0.38f, c.z + 0.3f, shade(fc, 1.15f)); }
                fsolid(g, f, a, a + 3, 6.2f, 7.6f, y + 0.9f);
            }
        }
    }
    if (st == S_TOWER || st == S_MID) for (int s = 0; s < 4; s++) { Face f = sideFace(bx, bz, s); for (float a = 32; a < 82; a += 11.5f) if (ok(f, a - 0.4f, a + 0.4f, 0.4f, 1.2f)) { V3 c = fpt(f, a, 0.62f, 0); bool hit = false; for (auto &b : g.boxes) if (c.x > b.x0 - 0.5f && c.x < b.x1 + 0.5f && c.z > b.z0 - 0.5f && c.z < b.z1 + 0.5f) { hit = true; break; } if (!hit) parkingMeter(g, c.x, height(c.x, c.z), c.z, hash2((int)c.x, (int)c.z, 12)); } }
    // a mid-block lamp on the east or south curb, arm over the road
    if (st != S_FOREST && r.f() < 0.35f) {
        int s = r.f() < 0.5f ? 2 : 3; Face f = sideFace(bx, bz, s);
        V3 p = fpt(f, 56, 0.6f, 0);
        if (cellAt(p.x, p.z) == C_WALK) lampDir(g, p.x, p.z, -f.n.x, -f.n.z);
    }
    if (st != S_FOREST && st != S_SPARSE) for (int s = 0; s < 4; s++) {   // and enough of them that no street is ever black: one between the corners on each side, staggered across the road
        Face f = sideFace(bx, bz, s); const float a = (s & 1) ? 41.f : 71.f; if (!ok(f, a - 0.6f, a + 0.6f, 0.3f, 1.4f)) continue; V3 p = fpt(f, a, 0.6f, 0); bool hit = false; for (auto &b : g.boxes) if (p.x > b.x0 - 0.9f && p.x < b.x1 + 0.9f && p.z > b.z0 - 0.9f && p.z < b.z1 + 0.9f) { hit = true; break; }
        if (!hit) lampDir(g, p.x, p.z, -f.n.x, -f.n.z);
    }
}
// ------------------------------------------------------------- building dressing
static const RGB AWN[] = {rgb(215, 45, 40), rgb(30, 140, 80), rgb(30, 90, 190), rgb(245, 180, 30), rgb(150, 60, 170), rgb(240, 110, 30), rgb(20, 150, 160)};
static const RGB PASTEL[] = {rgb(140, 225, 200), rgb(255, 170, 200), rgb(195, 165, 245), rgb(255, 225, 120), rgb(140, 200, 255),
                             rgb(255, 185, 130), rgb(185, 230, 130), rgb(250, 140, 140)};
// ground-floor shop windows (warm at night) with chunky awnings
static void spill(Gen &g, const Face &f, float a0, float a1, RGB c) { V3 p = fpt(f, a0, 0.1f, 0), q = fpt(f, a1, 0.1f, 0); p.y = height(p.x, p.z); q.y = height(q.x, q.z); g.spills.push_back({p, q, {f.n.x, f.n.z}, c, height(p.x + f.n.x * 7, p.z + f.n.z * 7), height(q.x + f.n.x * 7, q.z + f.n.z * 7)}); }
static void storefront(Gen &g, const Face &f, Rng &r, int di, float bay = 0) {
    int nseg = std::max(1, (int)(f.len / 9.f)); float sl = f.len / nseg;
    for (int i = 0; i < nseg; i++) {
        float a0 = i * sl + 0.6f, a1 = (i + 1) * sl - 0.6f; if (a1 - a0 < 2.5f) continue;
        float gy = faceGround(f, a0, a1);
        fquad(g.op, f, a0, a1, 0.06f, gy + 0.3f, gy + 2.6f, rgb(40, 52, 75));
        if (r.f() < 0.8f) { const bool warm = r.f() < 0.6f; fquad(g.neon, f, a0 + 0.15f, a1 - 0.15f, 0.1f, gy + 0.35f, gy + 2.5f, warm ? rgb(196, 138, 58) : rgb(134, 158, 140)); const uint32_t q = hash2((int)(f.o.x * 2) + i, (int)(f.o.z * 2), 8118); static const RGB NEON2[4] = {rgb(255, 90, 150), rgb(90, 220, 230), rgb(170, 110, 255), rgb(255, 110, 70)}; spill(g, f, a0, a1, q % 5 == 0 ? NEON2[(q >> 5) & 3] : warm ? rgb(255, 196, 104) : rgb(222, 236, 190)); }   // what's in the window lands on the pavement
        if (r.f() < 0.75f) {
            RGB c = di == 10 ? (r.f() < 0.65f ? rgb(220, 35, 30) : rgb(250, 190, 30)) : AWN[r.i(0, 6)];
            float y0 = gy + 3.4f, y1 = gy + 2.7f, d = 1.8f; bool pale = r.f() < 0.4f; if (shopSign(g, f, a0, a1, gy, di, i, bay)) continue;
            g.op.quad(fpt(f, a0, 0.05f, y0), fpt(f, a1, 0.05f, y0), fpt(f, a1, d, y1), fpt(f, a0, d, y1), shade(c, 1.05f));
            fquad(g.op, f, a0, a1, d, y1 - 0.5f, y1, pale ? rgb(245, 242, 230) : shade(c, 0.75f));
        } else shopSign(g, f, a0, a1, gy, di, i, bay);
    }
}
static void rollupDoors(Gen &g, const Face &f, Rng &r) {
    int n = r.i(1, 3);
    for (int i = 0; i < n; i++) {
        float a = r.r(1, f.len - 6); float gy = faceGround(f, a, a + 5);
        fquad(g.op, f, a, a + 5, 0.06f, gy + 0.1f, gy + 4.2f, rgb(150, 150, 145));
        fquad(g.op, f, a - 0.3f, a + 5.3f, 0.04f, gy + 4.2f, gy + 4.6f, r.f() < 0.5f ? rgb(245, 180, 30) : rgb(210, 60, 40));
    }
}
// zig-zag fire escape, chunky dark iron
static void fireEscape(Gen &g, const Face &f, float a, float top) {
    RGB c = rgb(45, 42, 48); float w = 5.f;
    float gy = faceGround(f, a, a + w); bool flip = false;
    for (float y = gy + 3.8f; y < top - 1.5f; y += 3.4f) {
        g.op.quad(fpt(f, a, 0.05f, y), fpt(f, a + w, 0.05f, y), fpt(f, a + w, 1.4f, y), fpt(f, a, 1.4f, y), c);
        fquad(g.op, f, a, a + w, 1.4f, y, y + 1.0f, c);
        if (y - 3.4f > gy + 2) {
            float s0 = flip ? a + w - 0.4f : a + 0.4f, s1 = flip ? a + 1.4f : a + w - 1.4f;
            g.op.quad(fpt(f, s0, 0.2f, y - 3.2f), fpt(f, s1, 0.2f, y + 0.1f), fpt(f, s1, 1.15f, y + 0.1f), fpt(f, s0, 1.15f, y - 3.2f), rgb(70, 66, 72));
        }
        flip = !flip;
    }
}
static void waterTower(Gen &g, float x, float z, float y, float s) { Inked ink_(g);
    RGB wood = rgb(160, 105, 60), leg = rgb(55, 52, 58);
    float r = 1.7f * s, lh = 1.8f * s;
    g.op.box(x - r * 0.75f, y, z - r * 0.75f, x + r * 0.75f, y + lh, z + r * 0.75f, leg, false);
    g.op.cylinder({x, y + lh, z}, r, r, 2.8f * s, 8, wood, false); for (int i = 0; i < 3; i++) g.op.cylinder({x, y + lh + (0.4f + i * 0.9f) * s, z}, r + 0.05f, r + 0.05f, 0.14f * s, 8, rgb(92, 84, 92), false);
    g.op.cylinder({x, y + lh + 2.8f * s, z}, r + 0.3f, 0.12f, 1.3f * s, 8, rgb(196, 92, 70), false);
}
static void solarPanels(Gen &g, float x0, float z0, float x1, float z1, float y) { Inked ink_(g);
    int n = 0;
    for (float z = z0; z + 2.f <= z1 && n < 8; z += 2.8f)
        for (float x = x0; x + 3.f <= x1 && n < 8; x += 3.3f, n++) {
            g.op.quad({x, y + 0.3f, z + 2.f}, {x + 3.f, y + 0.3f, z + 2.f}, {x + 3.f, y + 1.1f, z}, {x, y + 1.1f, z}, rgb(236, 240, 246)); float a = 0.4f; auto P = [&](float u, float v) { return V3{x + u, y + 0.32f + 0.8f * (1 - v / 2.f) + 0.02f, z + v}; }; for (int i = 0; i < 3; i++) for (int k = 0; k < 2; k++) { float u0 = 0.12f + i * 0.94f, u1 = u0 + 0.86f, v0 = 0.12f + k * 0.9f, v1 = v0 + 0.84f; RGB c = (i + k + n) & 1 ? rgb(38, 66, 150) : rgb(52, 88, 186); g.op.quad(P(u0, v1), P(u1, v1), P(u1, v0), P(u0, v0), c); if (((i * 2 + k + n) % 4) == 0) g.op.tri(P(u0, v0 + a), P(u0 + a, v0), P(u0, v0), rgb(150, 196, 246)); } 
        }
}
static void roofGarden(Gen &g, float x0, float z0, float x1, float z1, float y, Rng &r) {
    g.op.quad({x0, y + 0.1f, z1}, {x1, y + 0.1f, z1}, {x1, y + 0.1f, z0}, {x0, y + 0.1f, z0}, rgb(100, 170, 70));
    g.op.box(x0, y, z0, x1, y + 0.5f, z0 + 0.7f, rgb(165, 115, 70));
    int n = r.i(1, 2);
    for (int i = 0; i < n; i++) {
        float x = r.r(x0 + 1.2f, x1 - 1.2f), z = r.r(z0 + 1.6f, z1 - 1.2f), s = r.r(0.9f, 1.3f);
        g.op.cylinder({x, y, z}, 1.1f * s, 0.4f * s, 1.5f * s, 4, r.f() < 0.3f ? rgb(240, 120, 160) : rgb(60, 140, 55));
    }
}
static void antenna(Gen &g, float x, float z, float y, float h) { Inked ink_(g);
    RGB c = rgb(90, 90, 100);
    g.op.box(x - 0.2f, y, z - 0.2f, x + 0.2f, y + h, z + 0.2f, c, false);
    g.op.box(x - 1.3f, y + h * 0.55f, z - 0.12f, x + 1.3f, y + h * 0.55f + 0.2f, z + 0.12f, c);
    g.op.box(x - 0.12f, y + h * 0.8f, z - 0.9f, x + 0.12f, y + h * 0.8f + 0.2f, z + 0.9f, c);
    g.op.box(x - 0.3f, y + h, z - 0.3f, x + 0.3f, y + h + 0.5f, z + 0.3f, rgb(220, 40, 40));
    g.neon.box(x - 0.36f, y + h - 0.05f, z - 0.36f, x + 0.36f, y + h + 0.56f, z + 0.36f, rgb(255, 50, 40));
}
static void helipad(Gen &g, float cx, float cz, float y, float s) {
    float h = s / 2, o = 0.12f;
    g.op.quad({cx - h, y + o, cz + h}, {cx + h, y + o, cz + h}, {cx + h, y + o, cz - h}, {cx - h, y + o, cz - h}, rgb(60, 62, 68));
    float b = h - 0.6f, t = 0.45f; RGB yl = rgb(250, 200, 30), wh = rgb(245, 245, 240);
    auto q = [&](float x0, float z0, float x1, float z1, RGB c) { g.op.quad({x0, y + o + .02f, z1}, {x1, y + o + .02f, z1}, {x1, y + o + .02f, z0}, {x0, y + o + .02f, z0}, c); };
    q(cx - b, cz - b, cx + b, cz - b + t, yl); q(cx - b, cz + b - t, cx + b, cz + b, yl);
    q(cx - b, cz - b, cx - b + t, cz + b, yl); q(cx + b - t, cz - b, cx + b, cz + b, yl);
    float hs = s * 0.18f;
    q(cx - hs, cz - hs * 1.3f, cx - hs + 0.7f, cz + hs * 1.3f, wh); q(cx + hs - 0.7f, cz - hs * 1.3f, cx + hs, cz + hs * 1.3f, wh);
    q(cx - hs, cz - 0.35f, cx + hs, cz + 0.35f, wh);
}
// hipped roof (Lantern pavilions, gate)
static void hipRoof(Gen &g, float x0, float z0, float x1, float z1, float y, float h, RGB c) {
    float in = std::min(x1 - x0, z1 - z0) * 0.4f;
    V3 a = {x0, y, z0}, b = {x1, y, z0}, cc = {x1, y, z1}, d = {x0, y, z1};
    V3 A = {x0 + in, y + h, z0 + in}, B = {x1 - in, y + h, z0 + in}, C2 = {x1 - in, y + h, z1 - in}, D = {x0 + in, y + h, z1 - in};
    g.op.quad(d, cc, C2, D, shade(c, 1.1f)); g.op.quad(b, a, A, B, shade(c, 0.8f));
    g.op.quad(cc, b, B, C2, shade(c, 1.0f)); g.op.quad(a, d, D, A, shade(c, 0.88f));
    g.op.quad(D, C2, B, A, shade(c, 1.15f));
    // rows of tiles, and ink down the hips
    auto rows = [&](V3 p, V3 q, V3 q2, V3 p2, RGB k) { int n = (int)clampf(len(p2 - p) / 1.1f, 2, 9); V3 nn = norm(cross(q - p, p2 - p)) * 0.04f; for (int i = 1; i < n; i++) { float t = i / (float)n, w = 0.09f / len(p2 - p); auto L = [&](V3 a0, V3 a1, float u) { return a0 + (a1 - a0) * u + nn; }; g.op.quad(L(p, p2, t - w), L(q, q2, t - w), L(q, q2, t + w), L(p, p2, t + w), k); } };
    rows(d, cc, C2, D, shade(c, 0.78f)); rows(b, a, A, B, shade(c, 0.56f)); rows(cc, b, B, C2, shade(c, 0.7f)); rows(a, d, D, A, shade(c, 0.6f));
    const float hw = clampf(std::min(x1 - x0, z1 - z0) * 0.012f, 0.05f, 0.13f); auto hip = [&](V3 p, V3 q) { V3 t = norm(cross(q - p, V3{0, 1, 0})) * hw, up = {0, 0.07f, 0}; g.op.quad(p - t + up, p + t + up, q + t + up, q - t + up, INK); }; hip(d, D); hip(cc, C2); hip(b, B); hip(a, A); hip(D, C2); hip(C2, B); hip(B, A); hip(A, D);
}
// gable roof over a flat-topped box; ridge along z (ridgeZ) or x. Front gable end painted in trim colour.
static void gableRoof(Gen &g, const Box &b, bool ridgeZ, RGB roofc, RGB wall, RGB trim, int frontK) {
    float y = b.top, ov = 0.35f;
    if (ridgeZ) {
        float xc = (b.x0 + b.x1) / 2, rh = (b.x1 - b.x0) * 0.42f;
        V3 l0 = {b.x0 - ov, y - 0.15f, b.z0 - ov}, l1 = {b.x0 - ov, y - 0.15f, b.z1 + ov}, r0 = {b.x1 + ov, y - 0.15f, b.z0 - ov}, r1 = {b.x1 + ov, y - 0.15f, b.z1 + ov};
        V3 t0 = {xc, y + rh, b.z0 - ov}, t1 = {xc, y + rh, b.z1 + ov};
        g.op.quad(l0, l1, t1, t0, shade(roofc, 0.82f)); g.op.quad(r1, r0, t0, t1, shade(roofc, 1.1f));
        for (int i = 1; i < 5; i++) { float u = i / 5.f, yy = lerpf(y - 0.15f, y + rh, u) + 0.05f, e = 0.10f, xl = lerpf(b.x0 - ov, xc, u), xr = lerpf(b.x1 + ov, xc, u);   // tile courses
            g.op.quad({xl - e, yy - e * 0.84f, b.z0 - ov}, {xl - e, yy - e * 0.84f, b.z1 + ov}, {xl + e, yy + e * 0.84f, b.z1 + ov}, {xl + e, yy + e * 0.84f, b.z0 - ov}, shade(roofc, 0.64f)); g.op.quad({xr + e, yy - e * 0.84f, b.z1 + ov}, {xr + e, yy - e * 0.84f, b.z0 - ov}, {xr - e, yy + e * 0.84f, b.z0 - ov}, {xr - e, yy + e * 0.84f, b.z1 + ov}, shade(roofc, 0.88f)); }
        g.op.quad({xc - 0.12f, y + rh + 0.02f, b.z0 - ov}, {xc + 0.12f, y + rh + 0.02f, b.z0 - ov}, {xc + 0.12f, y + rh + 0.02f, b.z1 + ov}, {xc - 0.12f, y + rh + 0.02f, b.z1 + ov}, INK);
        g.op.tri({b.x0, y, b.z1}, {b.x1, y, b.z1}, {xc, y + rh, b.z1}, frontK == 0 ? trim : wall);
        g.op.tri({b.x0, y, b.z0}, {b.x1, y, b.z0}, {xc, y + rh, b.z0}, frontK == 1 ? trim : shade(wall, 0.85f));
    } else {
        float zc = (b.z0 + b.z1) / 2, rh = (b.z1 - b.z0) * 0.42f;
        V3 l0 = {b.x0 - ov, y - 0.15f, b.z0 - ov}, l1 = {b.x1 + ov, y - 0.15f, b.z0 - ov}, r0 = {b.x0 - ov, y - 0.15f, b.z1 + ov}, r1 = {b.x1 + ov, y - 0.15f, b.z1 + ov};
        V3 t0 = {b.x0 - ov, y + rh, zc}, t1 = {b.x1 + ov, y + rh, zc};
        g.op.quad(l0, l1, t1, t0, shade(roofc, 0.82f)); g.op.quad(r1, r0, t0, t1, shade(roofc, 1.1f));
        for (int i = 1; i < 5; i++) { float u = i / 5.f, yy = lerpf(y - 0.15f, y + rh, u) + 0.05f, e = 0.10f, zl = lerpf(b.z0 - ov, zc, u), zr = lerpf(b.z1 + ov, zc, u);
            g.op.quad({b.x1 + ov, yy - e * 0.84f, zl - e}, {b.x0 - ov, yy - e * 0.84f, zl - e}, {b.x0 - ov, yy + e * 0.84f, zl + e}, {b.x1 + ov, yy + e * 0.84f, zl + e}, shade(roofc, 0.64f)); g.op.quad({b.x0 - ov, yy - e * 0.84f, zr + e}, {b.x1 + ov, yy - e * 0.84f, zr + e}, {b.x1 + ov, yy + e * 0.84f, zr - e}, {b.x0 - ov, yy + e * 0.84f, zr - e}, shade(roofc, 0.88f)); }
        g.op.quad({b.x0 - ov, y + rh + 0.02f, zc - 0.12f}, {b.x1 + ov, y + rh + 0.02f, zc - 0.12f}, {b.x1 + ov, y + rh + 0.02f, zc + 0.12f}, {b.x0 - ov, y + rh + 0.02f, zc + 0.12f}, INK);
        g.op.tri({b.x1, y, b.z0}, {b.x1, y, b.z1}, {b.x1, y + rh, zc}, frontK == 2 ? trim : shade(wall, 0.95f));
        g.op.tri({b.x0, y, b.z0}, {b.x0, y, b.z1}, {b.x0, y + rh, zc}, frontK == 3 ? trim : shade(wall, 0.9f));
    }
}
// what lands on a pitched roof over a hundred years
static void roofBits(Gen &g, const Box &b, bool ridgeZ, RGB rc) {
    uint32_t h = hash2((int)(b.x0 * 4), (int)(b.z0 * 4), 8855); Rng r(h | 1); const float ov = 0.35f, y = b.top, half = (ridgeZ ? b.x1 - b.x0 : b.z1 - b.z0) / 2 + ov, len = ridgeZ ? b.z1 - b.z0 : b.x1 - b.x0, rh = (ridgeZ ? b.x1 - b.x0 : b.z1 - b.z0) * 0.42f, mid = ridgeZ ? (b.x0 + b.x1) / 2 : (b.z0 + b.z1) / 2;
    auto P = [&](int s, float along, float up, float lift) { float d = (s ? 1 : -1) * half * (1 - up), yy = lerpf(y - 0.15f, y + rh, up) + lift, l = (ridgeZ ? b.z0 : b.x0) + along; return ridgeZ ? V3{mid + d, yy, l} : V3{l, yy, mid + d}; };
    auto tile = [&](int s, float a0, float a1, float u0, float u1, RGB c, float o = 0.05f) { g.op.quad(P(s, a0, u0, o), P(s, a1, u0, o), P(s, a1, u1, o), P(s, a0, u1, o), c); };
    for (int s = 0; s < 2; s++) { float k = s ? 1.1f : 0.82f; for (int i = 0; i < (int)(len / 1.7f); i++) { int row = r.i(0, 4); float a = r.r(0.2f, len - 1.6f), w = r.r(0.5f, 1.3f); tile(s, a, a + w, row * 0.2f + 0.025f, row * 0.2f + 0.175f, shade(rc, k * (r.f() < 0.5f ? 1.16f : 0.84f))); } if (r.f() < 0.25f) { float a = r.r(0.5f, len - 2.2f); tile(s, a, a + 1.5f, 0.05f, 0.35f, mix(shade(rc, k), rgb(110, 150, 70), 0.6f), 0.06f); } }
    { float e = 0.11f; for (int s = 0; s < 2; s++) { g.op.quad(P(s, -ov, 0, 0.03f), P(s, len + ov, 0, 0.03f), P(s, len + ov, e / half * 1.6f, 0.05f), P(s, -ov, e / half * 1.6f, 0.05f), INK); for (int q = 0; q < 2; q++) { float a = q ? len + ov - 0.16f : -ov; tile(s, a, a + 0.16f, 0, 1, INK, 0.055f); } } }   // inked all round
    if (r.f() < 0.62f && len > 5) {   // chimney
        int s = r.i(0, 1); float a = r.r(1.4f, len - 1.4f); V3 c = P(s, a, 0.62f, 0); float w = 0.55f, d = 0.42f; if (ridgeZ) std::swap(w, d); ibox(g, c.x - w, c.y - 1.2f, c.z - d, c.x + w, c.y + 1.7f, c.z + d, rgb(184, 96, 74), 0.08f); ibox(g, c.x - w - 0.12f, c.y + 1.7f, c.z - d - 0.12f, c.x + w + 0.12f, c.y + 1.92f, c.z + d + 0.12f, rgb(226, 210, 184), 0.08f); g.op.cylinder({c.x, c.y + 1.92f, c.z}, 0.2f, 0.16f, 0.42f, 6, rgb(206, 120, 80)); g.op.box(c.x - 0.12f, c.y + 2.33f, c.z - 0.12f, c.x + 0.12f, c.y + 2.35f, c.z + 0.12f, INK);
        if (h % 41 == 0) { for (int e = -1; e <= 1; e += 2) { g.op.box(c.x + e * 0.17f - 0.11f, c.y + 1.92f, c.z - 0.11f, c.x + e * 0.17f + 0.11f, c.y + 2.9f, c.z + 0.11f, rgb(214, 40, 40)); g.op.box(c.x + e * 0.17f - 0.14f, c.y + 2.9f, c.z - 0.16f, c.x + e * 0.17f + 0.14f, c.y + 3.2f, c.z + 0.26f, rgb(36, 32, 40)); } }   // he got the dates mixed up
    }
    if (r.f() < 0.5f && len > 6) { int s = r.i(0, 1); float a = r.r(0.8f, len - 2.4f); tile(s, a - 0.12f, a + 1.42f, 0.36f, 0.74f, rgb(246, 242, 230), 0.09f); tile(s, a, a + 1.3f, 0.39f, 0.71f, rgb(120, 186, 216), 0.11f); tile(s, a + 0.1f, a + 0.5f, 0.42f, 0.68f, rgb(196, 232, 242), 0.12f); }   // skylight
    float q = r.f(); int s = r.i(0, 1); V3 c = P(s, r.r(1, std::max(1.1f, len - 1)), 0.8f, 0.05f);
    if (q < 0.16f) { RGB k = r.f() < 0.5f ? rgb(44, 38, 48) : rgb(230, 140, 60); g.op.box(c.x - 0.36f, c.y, c.z - 0.17f, c.x + 0.36f, c.y + 0.4f, c.z + 0.17f, k); g.op.box(c.x + 0.24f, c.y + 0.3f, c.z - 0.18f, c.x + 0.6f, c.y + 0.66f, c.z + 0.18f, k); g.op.box(c.x + 0.28f, c.y + 0.66f, c.z - 0.16f, c.x + 0.36f, c.y + 0.8f, c.z - 0.06f, k); g.op.box(c.x + 0.28f, c.y + 0.66f, c.z + 0.06f, c.x + 0.36f, c.y + 0.8f, c.z + 0.16f, k); g.op.box(c.x - 0.8f, c.y + 0.1f, c.z - 0.06f, c.x - 0.36f, c.y + 0.22f, c.z + 0.06f, k); }   // the owner
    else if (q < 0.24f) { g.op.cylinder({c.x, c.y, c.z}, 0.75f, 0.75f, 0.06f, 9, rgb(250, 250, 246)); g.op.cylinder({c.x, c.y + 0.06f, c.z}, 0.5f, 0.5f, 0.02f, 8, rgb(230, 60, 60)); }   // frisbee
    else if (q < 0.32f) { g.op.box(c.x - 0.22f, c.y, c.z - 0.5f, c.x + 0.22f, c.y + 0.18f, c.z + 0.1f, rgb(236, 90, 60)); g.op.box(c.x - 0.22f, c.y, c.z + 0.1f, c.x + 0.22f, c.y + 0.36f, c.z + 0.5f, rgb(236, 90, 60)); }   // one shoe
}
// angled bay window on a facade, textured with the row-house window facade
static void bayWindow(Gen &g, const Face &f, float a0, float a1, float y0, float y1, RGB wall, RGB trim, float litK) {
    float d = 1.1f, in = 0.8f;
    V3 p0 = fpt(f, a0, 0, y0), p1 = fpt(f, a0 + in, d, y0), p2 = fpt(f, a1 - in, d, y0), p3 = fpt(f, a1, 0, y0);
    V3 q0 = fpt(f, a0, 0, y1), q1 = fpt(f, a0 + in, d, y1), q2 = fpt(f, a1 - in, d, y1), q3 = fpt(f, a1, 0, y1);
    float sw = sqrtf(in * in + d * d) * 1.6f;
    facadeWall(g, 1, p0, p1, q1, q0, shade(wall, 0.92f), sw, y1 - y0, 0);
    facadeWall(g, 1, p1, p2, q2, q1, wall, a1 - a0 - 2 * in, y1 - y0, litK);
    facadeWall(g, 1, p2, p3, q3, q2, shade(wall, 0.92f), sw, y1 - y0, 0);
    V3 t0 = fpt(f, a0 - 0.2f, 0, y1 + 0.3f), t1 = fpt(f, a0 + in - 0.1f, d + 0.25f, y1 + 0.3f), t2 = fpt(f, a1 - in + 0.1f, d + 0.25f, y1 + 0.3f), t3 = fpt(f, a1 + 0.2f, 0, y1 + 0.3f);
    g.op.quad(t0, t1, t2, t3, trim);
}
// SF row house front: painted-lady trim, bay window, garage/stoop or a shop
static void rowFront(Gen &g, const Box &b, int k, RGB wall, int di, Rng &r, bool gable, bool shop = false) {
    Face f = boxFace(b, k);
    V3 out = fpt(f, f.len / 2, 3, 0); if (cellAt(out.x, out.z) != C_WALK) return;
    RGB trim = r.f() < 0.6f ? rgb(250, 248, 238) : PASTEL[r.i(0, 7)];
    float gy = faceGround(f, 0, f.len), top = b.top;
    if (r.f() < (di == 4 || di == 6 ? 0.45f : di == 13 || di == 14 ? 0.3f : 0.12f) || shop) storefront(g, f, r, di, f.len >= 6.f && top - gy > 7.f ? 1.12f : 0);
    else {
        fquad(g.op, f, 0.5f, 3.3f, 0.06f, gy + 0.05f, gy + 2.4f, rgb(235, 232, 222));                        // garage door
        float da = f.len - 1.9f;
        fquad(g.op, f, da, da + 1.2f, 0.06f, gy + 1.0f, gy + 3.0f, AWN[r.i(0, 6)]);                             // front door up the stoop
        fbox(g.op, f, da - 0.2f, da + 1.4f, 0.0f, 1.4f, gy - 0.3f, gy + 0.9f, rgb(200, 195, 185));
    }
    if (f.len >= 6.f && top - gy > 7.f) bayWindow(g, f, f.len * 0.2f, f.len * 0.8f, gy + 3.2f, top - 1.2f, wall, trim, r.f() < 0.5f ? r.r(0.6f, 1.f) : 0.f);
    if (!gable) {
        fbox(g.op, f, -0.15f, f.len + 0.15f, 0, 0.6f, top - 0.2f, top + 1.2f, trim);                         // bold cornice
    }
}
static bool streetFace(const Box &b, int k, int bx, int bz) {
    float X0, Z0, X1, Z1; blockRect(bx, bz, X0, Z0, X1, Z1);
    float gap = k == 0 ? Z1 - b.z1 : k == 1 ? b.z0 - Z0 : k == 2 ? X1 - b.x1 : b.x0 - X0;
    if (gap > 3.5f || gap < -0.5f) return false;
    Face f = boxFace(b, k); V3 m = fpt(f, f.len / 2, gap + 3, 0);
    return cellAt(m.x, m.z) == C_WALK;
}
// shops, fire escapes and roof clutter for the non-row buildings of a block (boxes k0..k1 from lotBuildings)
static void dressBlock(Gen &g, int bx, int bz, size_t k0, size_t k1) {
    int di = districtAt(bx * BLOCK + 56, bz * BLOCK + 56); if (di < 0) return;
    Style st = DISTRICTS[di].style; for (auto &q : g.signOn) if (q.first >= k0 && q.first < k1) { const Box b = g.boxes[q.first]; roofEnds(g, b, q.second); }
    if (st == S_ROW) for (size_t k = k0; k < k1; k++) {   // the flat roofs among the row houses
        Box b = g.boxes[k]; bool covered = std::find(g.noRoof.begin(), g.noRoof.end(), k) != g.noRoof.end() || b.top - groundMax(b.x0, b.z0, b.x1, b.z1) < 5; for (size_t j = k0; j < k1 && !covered; j++) if (j != k) { const Box &o = g.boxes[j]; covered = o.x0 < b.x1 - 0.8f && o.x1 > b.x0 + 0.8f && o.z0 < b.z1 - 0.8f && o.z1 > b.z0 + 0.8f && o.top > b.top; }
        if (!covered) roofLife(g, b);
    }
    if (st == S_ROW || st == S_FOREST) return;
    bool shops = di == 8 || di == 18 || di == 9 || di == 10 || di == 11 || di == 12 || di == 15;
    for (size_t k = k0; k < k1; k++) {
        Box b = g.boxes[k];
        float w = b.x1 - b.x0, d = b.z1 - b.z0; if (w < 6 || d < 6) continue;
        float hgt = b.top - groundMax(b.x0, b.z0, b.x1, b.z1);
        bool covered = false, raised = false;
        for (size_t j = k0; j < k1; j++) {
            if (j == k) continue; const Box &o = g.boxes[j];
            if (o.x0 >= b.x0 && o.x1 <= b.x1 && o.z0 >= b.z0 && o.z1 <= b.z1 && o.top > b.top) covered = true;
            if (b.x0 >= o.x0 && b.x1 <= o.x1 && b.z0 >= o.z0 && b.z1 <= o.z1 && b.top > o.top) raised = true;
        }
        if (hgt < 5 && !raised) continue;
        Rng r(hash2((int)(b.x0 * 3), (int)(b.z0 * 3), 4321));
        if (!raised) {
            int escK = -1;
            for (int fk = 0; fk < 4; fk++) {
                if (!streetFace(b, fk, bx, bz)) continue;
                Face f = boxFace(b, fk);
                if (st == S_WARE && !shops) { if (r.f() < 0.6f) rollupDoors(g, f, r); }
                else if (shops && r.f() < (fk == 0 ? 0.8f : 0.6f)) storefront(g, f, r, di);
                if (escK < 0 && f.len > 9) escK = fk;
            }
            if (escK >= 0 && (st == S_MID || st == S_WARE) && hgt > 10 && r.f() < 0.35f) {
                Face f = boxFace(b, escK);
                fireEscape(g, f, r.f() < 0.5f ? 1.0f : f.len - 6.f, b.top);
            }
        }
        if (covered || std::find(g.noRoof.begin(), g.noRoof.end(), k) != g.noRoof.end()) continue;
        if (st == S_TOWER && w >= 18 && d >= 18 && hash2((int)b.x0, (int)b.z0, 31) % 5 == 0) { helipad(g, (b.x0 + b.x1) / 2, (b.z0 + b.z1) / 2, b.top, std::min(14.f, std::min(w, d) - 5)); continue; }
        if (roofLife(g, b)) continue;
        if (w > 9 && d > 9 && paintedRoof(b.x0, b.z0, b.x1, b.z1)) { uint32_t h = hash2((int)(b.x0 * 4), (int)(b.z0 * 4), 9975); roofFill(g, b.x0 + 1.1f, b.z0 + 1.1f, b.x1 - 1.1f, b.z1 - 1.1f, b.top, streetWay(b, h), h); continue; }   // meant for an advert nobody bought
        // roof: split into quadrants so items don't pile up
        float y = b.top, cx = (b.x0 + b.x1) / 2, cz = (b.z0 + b.z1) / 2;
        bool used[4] = {false, false, false, false};
        auto quad = [&](float &qx0, float &qz0, float &qx1, float &qz1) -> bool {
            int q = r.i(0, 3); for (int t = 0; t < 4 && used[q]; t++) q = (q + 1) & 3;
            if (used[q]) return false; used[q] = true;
            qx0 = (q & 1) ? cx + 0.5f : b.x0 + 1.5f; qx1 = (q & 1) ? b.x1 - 1.5f : cx - 0.5f;
            qz0 = (q & 2) ? cz + 0.5f : b.z0 + 1.5f; qz1 = (q & 2) ? b.z1 - 1.5f : cz - 0.5f;
            return qx1 - qx0 > 2.5f && qz1 - qz0 > 2.5f;
        };
        float qx0, qz0, qx1, qz1;
        if (st == S_TOWER) {
            if (w >= 18 && d >= 18 && r.f() < 0.25f) { helipad(g, cx, cz, y, std::min(14.f, std::min(w, d) - 5)); continue; }
            if (r.f() < 0.5f && quad(qx0, qz0, qx1, qz1)) antenna(g, (qx0 + qx1) / 2, (qz0 + qz1) / 2, y, r.r(5, 10));
            if (r.f() < 0.3f && quad(qx0, qz0, qx1, qz1)) solarPanels(g, qx0, qz0, qx1, qz1, y);
            if (r.f() < 0.2f && quad(qx0, qz0, qx1, qz1)) roofGarden(g, qx0, qz0, qx1, qz1, y, r);
        } else if (st == S_MID) {
            if (di == 10 && r.f() < 0.35f && w > 10 && d > 10) {            // little pagoda pavilion
                float px0 = cx - 3, px1 = cx + 3, pz0 = cz - 3, pz1 = cz + 3;
                g.op.box(px0, y, pz0, px1, y + 2.6f, pz1, rgb(210, 40, 35), false);
                hipRoof(g, px0 - 1.2f, pz0 - 1.2f, px1 + 1.2f, pz1 + 1.2f, y + 2.6f, 2.2f, rgb(40, 150, 90));
                g.op.box(cx - 0.2f, y + 4.8f, cz - 0.2f, cx + 0.2f, y + 5.6f, cz + 0.2f, rgb(250, 200, 40));
                continue;
            }
            if (r.f() < 0.3f && quad(qx0, qz0, qx1, qz1)) waterTower(g, (qx0 + qx1) / 2, (qz0 + qz1) / 2, y, std::min(1.f, (qx1 - qx0) / 4.f + 0.2f));
            if (r.f() < 0.2f && quad(qx0, qz0, qx1, qz1)) roofGarden(g, qx0, qz0, qx1, qz1, y, r);
            if (r.f() < 0.15f && quad(qx0, qz0, qx1, qz1)) solarPanels(g, qx0, qz0, qx1, qz1, y);
            if (r.f() < 0.1f && quad(qx0, qz0, qx1, qz1)) antenna(g, (qx0 + qx1) / 2, (qz0 + qz1) / 2, y, r.r(3, 5));
        } else if (st == S_WARE) {
            if (r.f() < 0.4f) solarPanels(g, b.x0 + 2, b.z0 + 2, b.x1 - 2, cz, y + 0.25f);
            else if (r.f() < 0.3f) waterTower(g, b.x0 + 4, b.z1 - 4, y, 1.f);
        } else if (st == S_SPARSE) {
            if (r.f() < 0.3f) solarPanels(g, b.x0 + 1, b.z0 + 1, b.x1 - 1, cz, y);
        }
    }
}
// ------------------------------------------------------------- waterfront / district flavour
static void palm(Gen &g, float x, float z, float s, Rng &r) { Inked ink_(g);
    if (act::clearZone(x, z) || !townOK(x, z)) return;
    float y = height(x, z), lean = r.r(0, 2 * PI), lx = cosf(lean) * 0.2f * s, lz = sinf(lean) * 0.2f * s;
    RGB bark = rgb(150, 115, 75);
    V3 p = {x, y, z}; float sh = 2.7f * s;
    for (int i = 0; i < 3; i++) {
        float rr = (0.34f - i * 0.05f) * s;
        g.op.cylinder(p, rr, rr - 0.04f * s, sh, 4, (i & 1) ? shade(bark, 0.85f) : bark, false);
        p.x += lx * (i + 1); p.y += sh; p.z += lz * (i + 1);
    }
    int n = 7; float a0 = r.r(0, PI);
    for (int i = 0; i < n; i++) {
        float a = a0 + i * 2 * PI / n, ca = cosf(a), sa = sinf(a), L = r.r(3.0f, 3.8f) * s;
        V3 m = {p.x + ca * L * 0.45f, p.y + 0.6f * s, p.z + sa * L * 0.45f}, e = {p.x + ca * L, p.y - 1.0f * s, p.z + sa * L};
        V3 ml = {m.x - sa * 0.8f * s, m.y, m.z + ca * 0.8f * s}, mr = {m.x + sa * 0.8f * s, m.y, m.z - ca * 0.8f * s};
        RGB c = (i & 1) ? rgb(50, 160, 60) : rgb(80, 190, 70);
        g.op.tri(p, ml, e, c); g.op.tri(p, e, mr, shade(c, 0.85f));
    }
    g.op.cylinder({p.x, p.y - 0.4f, p.z}, 0.55f * s, 0.2f, 0.7f * s, 5, rgb(120, 90, 50));
    g.cast.push_back({x, z, 3.1f * s, 0, p.y - y, GROUND, -1, K_LEAF});
    g.boxes.push_back({x - 0.4f, z - 0.4f, x + 0.4f, z + 0.4f, y + 4.f});
}
static void bollard(Gen &g, float x, float z) {
    float y = height(x, z);
    g.op.cylinder({x, y, z}, 0.5f, 0.45f, 0.8f, 6, rgb(45, 45, 55));
    g.op.cylinder({x, y + 0.8f, z}, 0.62f, 0.62f, 0.22f, 6, rgb(250, 200, 40));
}
static void crates(Gen &g, float x, float z, Rng &r) { Inked ink_(g);
    float y = height(x, z); int n = r.i(1, 3);
    static const RGB CC[] = {rgb(185, 135, 70), rgb(160, 110, 60), rgb(60, 110, 170), rgb(200, 60, 45)};
    float top = y;
    for (int i = 0; i < n; i++) {
        float ox = (i == 1) ? 1.4f : 0, oy = (i == 2) ? 1.3f : 0, s = 1.3f;
        if (r.f() < 0.3f) {   // barrel
            g.op.cylinder({x + ox + 0.65f, y + oy, z + 0.65f}, 0.6f, 0.6f, 1.2f, 6, CC[2 + (i & 1)]);
        } else {
            g.op.box(x + ox, y + oy, z, x + ox + s, y + oy + s, z + s, CC[r.i(0, 1)]);
            g.op.quad({x + ox + .15f, y + oy + s + .01f, z + s - .15f}, {x + ox + s - .15f, y + oy + s + .01f, z + s - .15f},
                      {x + ox + s - .15f, y + oy + s + .01f, z + .15f}, {x + ox + .15f, y + oy + s + .01f, z + .15f}, rgb(130, 90, 50));
        }
        top = std::max(top, y + oy + 1.3f);
    }
    g.boxes.push_back({x, z, x + 2.7f, z + 1.3f, top});
    boxShadow(g, x, z, x + 2.7f, z + 1.3f, top - y, 0);
}
// fishing boat moored alongside a pier, bow to the north (open water)
static void boat(Gen &g, float x, float z, Rng &r) { Inked ink_(g);
    if (town::blocks(x - 3, z - 7, x + 3, z + 7)) return;
    static const RGB HULL[] = {rgb(240, 240, 232), rgb(40, 130, 170), rgb(210, 70, 50), rgb(250, 200, 50)};
    RGB hull = HULL[r.i(0, 3)], trim = hull.r > 200 && hull.g > 200 ? rgb(30, 90, 160) : rgb(245, 245, 240);
    float W = 3.6f, L = 11.f, y0 = -0.5f, y1 = 1.2f, zb = z - L / 2 + 3.f, ze = z + L / 2;
    g.op.box(x - W / 2, y0, zb, x + W / 2, y1, ze, hull);
    V3 tip = {x, y1 + 0.3f, z - L / 2}, a = {x - W / 2, y1, zb}, b = {x + W / 2, y1, zb}, lo = {x, y0, zb - 1.5f};
    V3 aB = {x - W / 2, y0, zb}, bB = {x + W / 2, y0, zb};
    g.op.quadShaded(aB, a, tip, lo, hull); g.op.quadShaded(b, bB, lo, tip, shade(hull, 0.9f));
    g.op.tri(a, b, tip, rgb(170, 125, 80));
    g.op.quad({x - W / 2 + .3f, y1 + .02f, ze - .3f}, {x + W / 2 - .3f, y1 + .02f, ze - .3f}, {x + W / 2 - .3f, y1 + .02f, zb}, {x - W / 2 + .3f, y1 + .02f, zb}, rgb(170, 125, 80));
    g.op.box(x - W / 2 - 0.05f, y1 - 0.5f, zb, x + W / 2 + 0.05f, y1 - 0.2f, ze + 0.05f, trim, false);   // stripe
    float cz0 = z + 0.6f, cz1 = z + 3.4f;                                                                 // wheelhouse
    g.op.box(x - 1.2f, y1, cz0, x + 1.2f, y1 + 2.0f, cz1, rgb(245, 245, 240));
    g.op.box(x - 1.4f, y1 + 2.0f, cz0 - 0.2f, x + 1.4f, y1 + 2.25f, cz1 + 0.2f, trim);
    g.op.quad({x - 1.0f, y1 + 1.0f, cz0 - .02f}, {x + 1.0f, y1 + 1.0f, cz0 - .02f}, {x + 1.0f, y1 + 1.7f, cz0 - .02f}, {x - 1.0f, y1 + 1.7f, cz0 - .02f}, rgb(40, 55, 80));
    g.neon.quad({x - 0.9f, y1 + 1.05f, cz0 - .05f}, {x + 0.9f, y1 + 1.05f, cz0 - .05f}, {x + 0.9f, y1 + 1.65f, cz0 - .05f}, {x - 0.9f, y1 + 1.65f, cz0 - .05f}, rgb(150, 120, 60));
    g.op.box(x - 0.15f, y1, z - 2.2f, x + 0.15f, y1 + 6.f, z - 1.9f, rgb(70, 60, 55), false);           // mast + boom
    g.op.box(x - 0.1f, y1 + 2.2f, z - 2.1f, x + 0.1f, y1 + 2.4f, z + 0.5f, rgb(70, 60, 55));
    g.op.box(x - 0.3f, y1 + 6.f, z - 2.35f, x + 0.3f, y1 + 6.3f, z - 1.75f, rgb(230, 50, 40));
    boxShadow(g, x - W / 2, z - L / 2, x + W / 2, ze, 2.5f, 0);
}
// sagging string of bold red/gold lanterns between two poles, glowing at night
static bool onDrive(float x, float z, float pad) { int k; const float d = city::driveDist(x, z, &k, 0, 12, false); return d < 12 && d < city::drives[k].half + pad; }   // standing in a slanting street
static void lanternString(Gen &g, V2 a, V2 b, int n) {
    if (onDrive(a.x, a.z, 0.4f) || onDrive(b.x, b.z, 0.4f)) return;
    float ya = height(a.x, a.z), yb = height(b.x, b.z), top = 8.f;
    for (V2 p : {a, b}) {
        float y = height(p.x, p.z);
        g.op.box(p.x - 0.22f, y, p.z - 0.22f, p.x + 0.22f, y + top + 0.6f, p.z + 0.22f, rgb(190, 30, 30));
        g.boxes.push_back({p.x - 0.3f, p.z - 0.3f, p.x + 0.3f, p.z + 0.3f, y + top});
    }
    V3 prev = {a.x, ya + top + 0.3f, a.z};
    for (int i = 1; i <= n; i++) {
        float t = i / (float)(n + 1);
        V3 p = {lerpf(a.x, b.x, t), lerpf(ya, yb, t) + top - sinf(t * PI) * 1.6f, lerpf(a.z, b.z, t)};
        g.op.quad({prev.x, prev.y, prev.z}, {p.x, p.y, p.z}, {p.x, p.y + 0.12f, p.z}, {prev.x, prev.y + 0.12f, prev.z}, rgb(30, 20, 30));
        RGB c = (i & 1) ? rgb(235, 35, 30) : rgb(255, 190, 30);
        g.op.box(p.x - 0.65f, p.y - 1.3f, p.z - 0.65f, p.x + 0.65f, p.y, p.z + 0.65f, c);
        g.neon.box(p.x - 0.68f, p.y - 1.25f, p.z - 0.68f, p.x + 0.68f, p.y - 0.05f, p.z + 0.68f, (i & 1) ? rgb(255, 70, 40) : rgb(255, 180, 50));
        if (i & 1) g.glows.push_back({{p.x, height(p.x, p.z), p.z}, rgb(255, 80, 50), 3.4f});
        prev = p;
    }
    V3 e = {b.x, yb + top + 0.3f, b.z};
    g.op.quad(prev, e, {e.x, e.y + 0.12f, e.z}, {prev.x, prev.y + 0.12f, prev.z}, rgb(30, 20, 30));
}
// Lantern District gate spanning a north-south road (x0..x1 = kerb to kerb)
static void dragonGate(Gen &g, float x0, float x1, float z) {
    float y = std::max(height(x0, z), height(x1, z));
    RGB red = rgb(210, 35, 30), green = rgb(40, 150, 90), gold = rgb(250, 195, 40);
    for (float px : {x0 - 3.f, x1 + 1.5f}) {
        g.op.box(px, y - 1, z - 1.2f, px + 1.5f, y + 8.5f, z + 1.2f, red);
        g.op.box(px - 0.3f, y - 1, z - 1.5f, px + 1.8f, y + 0.6f, z + 1.5f, rgb(200, 195, 185));
        g.boxes.push_back({px, z - 1.2f, px + 1.5f, z + 1.2f, y + 8.5f});
    }
    g.op.box(x0 - 3.5f, y + 7.2f, z - 0.8f, x1 + 3.5f, y + 8.2f, z + 0.8f, red);
    g.op.box(x0 + 3.f, y + 8.2f, z - 0.4f, x1 - 3.f, y + 9.4f, z + 0.4f, gold);                  // name board
    g.op.box(x0 - 3.5f, y + 8.2f, z - 0.9f, x1 + 3.5f, y + 8.45f, z + 0.9f, INK);
    hipRoof(g, x0 - 5.f, z - 2.4f, x1 + 5.f, z + 2.4f, y + 9.4f, 2.4f, green);
    g.op.box((x0 + x1) / 2 - 0.4f, y + 11.6f, z - 0.4f, (x0 + x1) / 2 + 0.4f, y + 12.6f, z + 0.4f, gold);
    g.neon.box(x0 + 2.9f, y + 8.15f, z - 0.45f, x1 - 2.9f, y + 9.45f, z + 0.45f, rgb(255, 180, 40));
    boxShadow(g, x0 - 5, z - 2.4f, x1 + 5, z + 2.4f, 11, 0);
    g.glows.push_back({{(x0 + x1) / 2, y, z + 2}, rgb(255, 120, 50), 8});
}
// vertical blade sign sticking out of a south facade; glows at night
static void neonSign(Gen &g, const Box &b, int di) {
    float x = g.r.r(b.x0 + 1.5f, b.x1 - 1.5f), z = b.z1, base = groundMax(b.x0, b.z0, b.x1, b.z1);
    float y0 = base + 3.5f, y1 = std::min(b.top - 1.f, y0 + g.r.r(4, 7));
    if (y1 - y0 < 2.5f) return;
    RGB c = NEON[g.r.i(0, 5)];
    if (signsReady()) bladeSign(g, boxFace(b, 0), x - b.x0, y0 + 1.1f, b.top - 0.2f, bladeFor(di, hash2((int)(x * 4), (int)(z * 4), 31)));
    else g.op.box(x - 0.12f, y0, z, x + 0.12f, y1, z + 1.4f, shade(c, 0.55f)), g.neon.box(x - 0.16f, y0 + 0.3f, z + 0.15f, x + 0.16f, y1 - 0.3f, z + 1.25f, c);
    // storefront strip at street level
    float w0 = std::max(b.x0 + 0.5f, x - g.r.r(2, 5)), w1 = std::min(b.x1 - 0.5f, x + g.r.r(2, 5));
    RGB c2 = NEON[g.r.i(0, 5)];
    g.op.box(w0, base + 2.6f, z, w1, base + 3.2f, z + 0.25f, shade(c2, 0.5f));
    g.neon.box(w0, base + 2.65f, z + 0.2f, w1, base + 3.15f, z + 0.3f, c2);
}
static RGB pick(Gen &g, const District &d) {
    float k = g.r.f(); RGB c = k < 0.4f ? d.a : k < 0.75f ? d.b : d.c;
    c = shade(c, g.r.r(0.92f, 1.08f)); float l = (c.r + c.g + c.b) / 3.f; auto k2 = [&](int q) { return (int)clampf(l + (q - l) * 1.35f, 0, 255); };
    return rgb(k2(c.r), k2(c.g), k2(c.b));   // richer paint
}
// bare ground between buildings: weeds, dirt patches, cones, crates, tyres and litter so lots don't read as flat grey
static void lotLitter(Gen &g, int bx, int bz, size_t firstBox) {
    float X0 = bx * BLOCK + 24, Z0 = bz * BLOCK + 24;
    if (districtAt(X0 + 32, Z0 + 32) < 0) return;
    Rng r(hash2(bx, bz, 9091));
    for (int i = 0; i < 18; i++) {
        float x = X0 + 2 + r.f() * 60, z = Z0 + 2 + r.f() * 60; int kind = (int)(r.f() * 7) % 7;
        bool bad = false;
        for (size_t k = firstBox; k < g.boxes.size() && !bad; k++) { const auto &b = g.boxes[k]; if (x > b.x0 - 1.6f && x < b.x1 + 1.6f && z > b.z0 - 1.6f && z < b.z1 + 1.6f) bad = true; }
        if (bad || !lotOK(x - 1.5f, z - 1.5f, x + 1.5f, z + 1.5f) || act::clearZone(x, z)) continue;
        float y = height(x, z);
        if (fabsf(height(x + 1.5f, z) - y) > 0.4f || fabsf(height(x, z + 1.5f) - y) > 0.4f) continue;   // slopes: leave alone
        Inked ink_(g, kind >= 2 && kind <= 5 ? 0.06f : 0.0f); if (kind >= 2 && kind <= 5) boxShadow(g, x - 0.4f, z - 0.4f, x + 0.4f, z + 0.4f, 0.9f, 0);
        switch (kind) {
        case 0: case 1: {   // weeds, and the odd dandelion
            bool grass = kind == 1; float w = 1.6f + r.f() * 1.8f, d = 1.4f + r.f() * 1.8f;
            for (int t = 0; t < 4; t++) { float tx = x + (r.f() - 0.5f) * w * 1.2f, tz = z + (r.f() - 0.5f) * d * 1.2f, th = 0.45f + r.f() * 0.5f; RGB gc = mix(rgb(84, 156, 76), rgb(150, 196, 84), r.f());
                for (int k = 0; k < 4; k++) { float a = k * 1.7f + t, c = cosf(a), q = sinf(a), l = 0.22f + (k & 1) * 0.12f; g.op.tri({tx - q * 0.09f, y, tz + c * 0.09f}, {tx + q * 0.09f, y, tz - c * 0.09f}, {tx + c * l, y + th * (k & 1 ? 0.8f : 1.1f), tz + q * l}, shade(gc, k & 1 ? 1.15f : 0.9f)); g.op.tri({tx + q * 0.09f, y, tz - c * 0.09f}, {tx - q * 0.09f, y, tz + c * 0.09f}, {tx + c * l, y + th * (k & 1 ? 0.8f : 1.1f), tz + q * l}, gc); }
                if (grass && t < 3) g.op.box(tx - 0.09f, y + th * 0.9f, tz - 0.09f, tx + 0.09f, y + th * 0.9f + 0.12f, tz + 0.09f, t == 1 ? rgb(250, 246, 236) : rgb(252, 208, 70)); }
            break; }
        case 2: g.op.cylinder({x, y, z}, 0.25f, 0.08f, 0.7f, 6, rgb(240, 120, 30)); g.op.cylinder({x, y + 0.25f, z}, 0.2f, 0.17f, 0.1f, 6, rgb(245, 245, 240)); break;   // traffic cone
        case 3: { float s2 = 0.5f + r.f() * 0.4f; g.op.box(x - s2, y, z - s2, x + s2, y + s2 * 1.6f, z + s2, rgb(198, 146, 90), true);       // crates
                  g.op.box(x - s2 * 0.2f, y + s2 * 1.6f, z - s2 * 0.4f, x + s2 * 0.9f, y + s2 * 2.4f, z + s2 * 0.4f, rgb(222, 172, 110), true); break; }
        case 4: g.op.cylinder({x, y, z}, 0.45f, 0.45f, 0.28f, 8, rgb(30, 30, 33)); g.op.cylinder({x, y + 0.28f, z}, 0.45f, 0.45f, 0.28f, 8, rgb(36, 36, 40)); break;   // tyre stack
        case 5: g.op.cylinder({x, y, z}, 0.38f, 0.34f, 0.95f, 8, rgb(60, 110, 70)); g.op.cylinder({x, y + 0.95f, z}, 0.4f, 0.4f, 0.06f, 8, rgb(46, 86, 54)); break;   // bin
        default: for (int t = 0; t < 5; t++) { float tx = x + (r.f() - 0.5f) * 3, tz = z + (r.f() - 0.5f) * 3;   // scattered litter
                     RGB lc = r.f() < 0.4f ? rgb(235, 235, 225) : r.f() < 0.5f ? rgb(215, 60, 55) : rgb(70, 130, 200);
                     g.op.box(tx - 0.12f, y + 0.02f, tz - 0.1f, tx + 0.12f, y + 0.045f, tz + 0.1f, lc, true); }
            break;
        }
    }
}
static void lotBuildings(Gen &g, int bx, int bz) {
    float X0, Z0, X1, Z1; blockRect(bx, bz, X0, Z0, X1, Z1); const float W = X1 - X0, DD = Z1 - Z0;
    int di = districtAt(bx * BLOCK + 56.f, bz * BLOCK + 56.f); if (di < 0) return;
    const District &D = DISTRICTS[di];
    g.r = Rng(hash2(bx, bz, 1234));
    // landmarks
    static int ftBlock = -2;   // Ferro Tower goes on the first clear block next to the pyramid
    if (ftBlock == -2) {
        ftBlock = -1;
        static const int CAND[][2] = {{33, 15}, {34, 15}, {34, 14}, {33, 16}, {32, 15}, {34, 16}, {33, 14}, {32, 16}};
        for (auto &c : CAND) { float a = c[0] * BLOCK + 24.f, b = c[1] * BLOCK + 24.f;
            int dd = districtAt(a + 32, b + 32);
            if (dd == 9 && lotOK(a + 14, b + 14, a + 50, b + 50)) { ftBlock = c[1] * 64 + c[0]; break; } }
        if (getenv("SF_LOG")) printf("FERRO TOWER block %d\n", ftBlock);
    }
    if (bz * 64 + bx == ftBlock) { // Ferro Tower: the tallest thing downtown, an octagonal glass shaft with a lit crown
        roundTower(g, X0 + 32, Z0 + 32, 13, 82, rgb(120, 175, 205));
        if (lotOK(X0 + 6, Z1 - 16, X0 + 18, Z1 - 4)) fountain(g, X0 + 12, Z1 - 10);
        return;
    }
    Style st = D.style; const Alley al = alleyOf(bx, bz);
    RGB roof = rgb(118, 112, 108);
    if (st == S_TOWER && (hash2(bx, bz, 4747) % 9) == 0 && lotOK(X0 + 2, Z0 + 2, X1 - 2, Z1 - 2)) {   // building site
        Rng cr(hash2(bx, bz, 4748));
        float y = groundMax(X0, Z0, X1, Z1);
        for (int k = 0; k < 4; k++) {   // plywood hoarding
            float a0 = k < 2 ? X0 + 1 : (k == 2 ? X0 + 1 : X1 - 1.4f), a1 = k < 2 ? X1 - 1 : (k == 2 ? X0 + 1.4f : X1 - 1);
            float b0 = k == 0 ? Z0 + 1 : k == 1 ? Z1 - 1.4f : Z0 + 1, b1 = k == 0 ? Z0 + 1.4f : k == 1 ? Z1 - 1 : Z1 - 1;
            g.op.box(a0, y - 2, b0, a1, y + 2.4f, b1, k == 1 ? rgb(60, 120, 200) : rgb(190, 160, 110));
            g.boxes.push_back({a0, b0, a1, b1, y + 2.4f});
        }
        float lv = cr.r(3, 7);
        for (int l = 0; l < (int)lv; l++) {   // a half-built frame: slabs on columns
            float sy = y + l * 4.f;
            g.op.box(X0 + 10, sy + 3.6f, Z0 + 10, X1 - 22, sy + 4.f, Z1 - 12, rgb(175, 172, 165));
            for (float cx2 : {X0 + 11.f, X1 - 23.f}) for (float cz2 : {Z0 + 11.f, Z1 - 13.f}) g.op.box(cx2 - 0.4f, sy, cz2 - 0.4f, cx2 + 0.4f, sy + 3.6f, cz2 + 0.4f, rgb(150, 148, 142), false);
        }
        g.op.box(X0 + 18, y - 2, Z0 + 18, X0 + 26, y + lv * 4.f + 5, Z0 + 26, rgb(160, 158, 150));   // concrete core
        g.boxes.push_back({X0 + 10, Z0 + 10, X1 - 22, Z1 - 12, y + lv * 4.f});
        boxShadow(g, X0 + 10, Z0 + 10, X1 - 22, Z1 - 12, lv * 4.f, 0);
        towerCrane(g, X1 - 12, Z0 + 14, cr.r(52, 64), cr.f() * 2 * PI);
        return;
    }
    if (st == S_TOWER) {
        int nx = g.r.i(1, 2), nz = g.r.i(1, 2);
        float dist = sqrtf((X0 - D.sx) * (X0 - D.sx) + (Z0 - D.sz) * (Z0 - D.sz));
        for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) {
            fitLot(X0 + i * W / nx + 2, Z0 + j * DD / nz + 2, X0 + (i + 1) * W / nx - 2, Z0 + (j + 1) * DD / nz - 2, 11, [&](float x0, float z0, float x1, float z1) {
            float h = std::min(64.f, g.r.r(26, 70) * clampf(1.35f - dist / 900.f, 0.45f, 1.2f));
            RGB w = pick(g, D);
            building(g, x0, z0, x1, z1, h, w, rgb(105, 108, 115), 0);
            if (g.r.f() < 0.5f && x1 - x0 > 20) { // set-back crown tier
                float top = groundMax(x0, z0, x1, z1) + h + 0.9f, in = 4;
                building(g, x0 + in, z0 + in, x1 - in, z1 - in, g.r.r(6, 16), w, rgb(90, 95, 100), 0, true, top);
            }
            });
        }
    } else if (st == S_MID) {
        int nx = W > 80 ? 4 : g.r.i(2, 3), nz = DD > 80 ? 3 : 2;
        for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) {
            const float g0 = al.on && i == nx / 2 ? al.w / 2 : 1.f, g1 = al.on && i + 1 == nx / 2 ? al.w / 2 : 1.f;
            fitLot(X0 + i * W / nx + g0, Z0 + j * DD / nz + 1, X0 + (i + 1) * W / nx - g1, Z0 + (j + 1) * DD / nz - 1, 9, [&](float x0, float z0, float x1, float z1) {
            RGB w = pick(g, D);
            RGB rf = di == 10 ? (g.r.f() < 0.5f ? rgb(150, 40, 35) : rgb(50, 110, 80)) : roof;
            Rng pr(hash2((int)x0, (int)z0, 1088));
            bool pagoda = di == 10 && pr.f() < 0.45f;
            building(g, x0, z0, x1, z1, g.r.r(9, 24), w, rf, di == 10 ? 1 : 0, true, -1e9f, !pagoda);
            if (pagoda) {   // flared tile eave + hipped pagoda roof, gold finial
                float top = g.boxes.back().top; g.noRoof.push_back(g.boxes.size() - 1);
                RGB tile = pr.f() < 0.6f ? rgb(40, 150, 90) : rgb(200, 45, 35);
                g.op.box(x0 - 0.3f, top, z0 - 0.3f, x1 + 0.3f, top + 0.5f, z1 + 0.3f, rgb(210, 40, 35));
                hipRoof(g, x0 - 1.6f, z0 - 1.6f, x1 + 1.6f, z1 + 1.6f, top + 0.5f, std::min(4.5f, (x1 - x0) * 0.28f), tile);
                float mx = (x0 + x1) / 2, mz = (z0 + z1) / 2, rt = top + 0.5f + std::min(4.5f, (x1 - x0) * 0.28f);
                g.op.box(mx - 0.25f, rt - 0.2f, mz - 0.25f, mx + 0.25f, rt + 1.0f, mz + 0.25f, rgb(250, 200, 40));
                g.op.quad({x0 - 1.6f, top + 0.48f, z1 + 1.65f}, {x1 + 1.6f, top + 0.48f, z1 + 1.65f}, {x1 + 1.6f, top + 0.7f, z1 + 1.65f}, {x0 - 1.6f, top + 0.7f, z1 + 1.65f}, rgb(250, 195, 40));   // gold eave trim
            }
            });
        }
    } else if (st == S_ROW) {
        int stripSide = 0; const int strip = stripBy(bx, bz, &stripSide); const bool alongX = rowsAlongX(bx, bz, di); const float gapA = al.on ? al.c - al.w / 2 : 1e9f, gapB = al.on ? al.c + al.w / 2 : 1e9f;
        for (int row = 0; row < 2; row++) {
            float pos = alongX ? X0 : Z0, end = alongX ? X1 : Z1;
            bool first = true;
            while (pos < end - 4) {
                float w = std::min(g.r.r(6, 9.5f), end - pos);
                if (pos < gapA && pos + w > gapA - 4.5f) w = gapA - pos < 11.5f ? gapA - pos : (gapA - pos) / 2;   // the last house before the alley comes right up to it
                if (pos >= gapA - 0.1f && pos < gapB - 0.1f) { pos = gapB; first = true; continue; }
                bool isFirst = first, isLast = pos + w >= end - 4 || fabsf(pos + w - gapA) < 0.1f; first = false;
                float a0 = pos, a1 = pos + w, b0 = row == 0 ? (alongX ? Z0 : X0) : (alongX ? Z1 : X1) - 26, b1 = b0 + 26;
                float x0 = alongX ? a0 : b0, x1 = alongX ? a1 : b1, z0 = alongX ? b0 : a0, z1 = alongX ? b1 : a1;
                pos += w;
                if (!lotOK(x0, z0, x1, z1)) {   // a drive clips the back garden: a shorter house
                    float *e = alongX ? (row == 0 ? &z1 : &z0) : (row == 0 ? &x1 : &x0); *e += row == 0 ? -12.f : 12.f; if (!lotOK(x0, z0, x1, z1)) continue; }
                float hgt = g.r.r(7, 12); RGB wc = pick(g, D); RGB rc = rgb(120 + g.r.i(0, 30), 105, 100);
                // painted ladies: bright pastels, gables or bold cornices, bay windows (own Rng: layout stays put)
                Rng lr(hash2((int)(x0 * 4), (int)(z0 * 4), 77));
                bool ladies = (di == 1 || di == 2 || di == 4 || di == 13 || di == 14 || di == 16) && lr.f() < 0.75f;
                if (ladies) wc = PASTEL[lr.i(0, 7)];
                bool gable = lr.f() < 0.65f;
                building(g, x0, z0, x1, z1, hgt, wc, rc, 1, false, -1e9f, !gable);
                Box bb = g.boxes.back();
                if (gable) g.noRoof.push_back(g.boxes.size() - 1);
                int frontK = alongX ? (row == 0 ? 1 : 0) : (row == 0 ? 3 : 2);
                RGB roofCol = rgb(90, 90, 105);
                if (gable) {
                    static const RGB RF[] = {rgb(70, 95, 150), rgb(195, 80, 50), rgb(44, 146, 104), rgb(168, 66, 98), rgb(222, 146, 66)};
                    roofCol = RF[lr.i(0, 4)];
                    gableRoof(g, bb, alongX, roofCol, wc, lr.f() < 0.6f ? rgb(250, 248, 238) : shade(wc, 1.15f), frontK); roofBits(g, bb, alongX, roofCol);
                } else if (lr.f() < 0.2f && !lifeAt(x0, z0, x1, z1)) solarPanels(g, bb.x0 + 1, bb.z0 + 3, bb.x1 - 1, bb.z0 + 9, bb.top);
                static const int SK[4] = {3, 1, 2, 0}; const bool high = strip >= 0 && SK[stripSide] == frontK, corner = !high && Z0 > SOUTH && (isFirst || isLast) && hash2((int)x0, (int)z0, 6464) % 5 < 2;   // the high street's all shops, and a good few corners are one
                rowFront(g, bb, frontK, wc, di, lr, gable, high || corner);
                if (high || corner) for (int fk = 0; fk < 4; fk++) if (fk != frontK && streetFace(bb, fk, bx, bz) && boxFace(bb, fk).len > 8) { Face ff = boxFace(bb, fk), part = ff; const bool atEnd = fabsf(fpt(ff, ff.len, 0, 0).x - fpt(boxFace(bb, frontK), 0, 0, 0).x) + fabsf(fpt(ff, ff.len, 0, 0).z - fpt(boxFace(bb, frontK), 0, 0, 0).z) < 1; part.len = 9.5f; if (atEnd) { const V3 q = fpt(ff, ff.len - 9.5f, 0, 0); part.o = {q.x, q.z}; } storefront(g, part, lr, di); break; }   // round the side as well
                // victorian corner turret on the end houses of a row (Hashbury, Fog Row, Harbor Lights)
                if ((di == 4 || di == 1 || di == 14) && (isFirst || isLast) && lr.f() < 0.55f && bb.x1 - bb.x0 > 5.5f && bb.z1 - bb.z0 > 5.5f) {
                    Face ff = boxFace(bb, frontK); float ca = isFirst ? 1.6f : ff.len - 1.6f;
                    V3 tp = fpt(ff, ca, 0.6f, 0);
                    turret(g, tp.x, tp.z, faceGround(ff, 0, ff.len) + 2.6f, bb.top + 1.2f, shade(wc, 1.05f), roofCol);
                }
                // murals on blank end walls that face a street (Mission, some in Hashbury)
                if ((di == 6 || (di == 4 && lr.f() < 0.4f)) && (isFirst || isLast)) {
                    for (int fk = 0; fk < 4; fk++) {
                        if (fk == frontK || !streetFace(bb, fk, bx, bz)) continue;
                        Face ff = boxFace(bb, fk); float gy = faceGround(ff, 0, ff.len);
                        Rng mr(hash2((int)bb.x0, (int)bb.z0, 3030 + fk));
                        mural(g, ff, gy + 0.6f, std::min(bb.top - 0.8f, gy + 8.5f), mr);
                    }
                }
            }
        }
        // back gardens
        for (int i = 0; i < 3; i++) if (g.r.f() < 0.6f) { float x = g.r.r(X0 + 8, X1 - 8), z = g.r.r(Z0 + 28, Z1 - 28), s2 = g.r.r(0.8f, 1.2f); if (cellAt(x, z) == C_LOT) tree(g, x, z, s2); }
    } else if (st == S_WARE) {
        int n = g.r.i(1, 2);
        // Bayview container terminal: blocks on the bay get a crane yard instead of sheds
        int wk = -1; static const float WX[4] = {1, -1, 0, 0}, WZ[4] = {0, 0, 1, -1};
        if (di == 7) for (int k = 0; k < 4 && wk < 0; k++) {
            float tx = X0 + 32 + WX[k] * 64, tz = Z0 + 32 + WZ[k] * 64;
            if (isWater(tx, tz) || isWater(X0 + 32 + WX[k] * 90, Z0 + 32 + WZ[k] * 90)) wk = k;
        }
        if (wk >= 0) {
            float cx = X0 + 32 + WX[wk] * 24, cz = Z0 + 32 + WZ[wk] * 24;
            if (lotOK(cx - 6, cz - 6, cx + 6, cz + 6)) dockCrane(g, cx, cz, WX[wk], WZ[wk]);
            static const RGB cc[] = {rgb(226, 82, 56), rgb(58, 132, 196), rgb(248, 194, 62), rgb(74, 164, 108), rgb(240, 240, 235)};
            for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) {   // container rows away from the crane
                float x = X0 + 4 + i * 15, z = Z0 + 6 + j * 20;
                if (fabsf(x + 3 - cx) < 10 && fabsf(z - cz) < 10) continue;
                if (!lotOK(x, z - 1.4f, x + 6.5f, z + 1.4f) || g.r.f() < 0.25f) continue;
                float y = height(x, z); int stack = g.r.i(1, 3);
                RGB sc[3]; for (int s2 = 0; s2 < stack; s2++) sc[s2] = cc[g.r.i(0, 4)]; shipStack(g, x, y, z, 6.2f, stack, sc);
                g.boxes.push_back({x, z - 1.2f, x + 6.2f, z + 1.2f, y + stack * 2.6f});
                boxShadow(g, x, z - 1.2f, x + 6.2f, z + 1.2f, stack * 2.6f, 0);
            }
            n = 0;
        }
        for (int i = 0; i < n; i++) {
            const float gw = al.on ? al.w / 2 : 2.f; fitLot(X0 + (i ? gw : 2) + i * W / 2, Z0 + 2, n == 1 ? X1 - 2 : X0 + (i + 1) * W / 2 - (i ? 2 : gw), Z1 - g.r.r(2, 20), 11, [&](float x0, float z0, float x1, float z1) {
            building(g, x0, z0, x1, z1, g.r.r(7, 13), pick(g, D), rgb(150, 152, 150), 2);
            float top = g.boxes.back().top;
            Rng tr(hash2((int)x0, (int)z1, 2525));   // a rig backed up to the loading yard
            if (Z1 - z1 > 6.5f && x1 - x0 > 16 && tr.f() < 0.55f && lotOK(x0 + 1, z1 + 1, x0 + 16, z1 + 4.4f)) semiTruck(g, x0 + 1.2f, z1 + 2.7f, tr);
            });
        }
        if (di == 7) { // shipping containers
            static const RGB cc[] = {rgb(226, 82, 56), rgb(58, 132, 196), rgb(248, 194, 62), rgb(74, 164, 108)};
            for (int i = 0; i < 6; i++) {
                float x = g.r.r(X0 + 4, X1 - 10), z = Z1 - g.r.r(3, 14);
                if (!lotOK(x, z - 2, x + 6, z + 2)) continue;
                float y = height(x, z); int stack = g.r.i(1, 3);
                RGB sc[3]; for (int s = 0; s < stack; s++) sc[s] = cc[g.r.i(0, 3)]; shipStack(g, x, y, z, 6, stack, sc);
                g.boxes.push_back({x, z - 1.2f, x + 6, z + 1.2f, y + stack * 2.6f});
                boxShadow(g, x, z - 1.2f, x + 6, z + 1.2f, stack * 2.6f, 0);
            }
        }
    } else if (st == S_SPARSE) {
        int n = g.r.i(1, 3);
        for (int i = 0; i < n; i++) {
            float x0 = g.r.r(X0 + 2, X1 - 16), z0 = g.r.r(Z0 + 2, Z1 - 14);
            float x1 = x0 + g.r.r(9, 14), z1 = z0 + g.r.r(8, 12);
            if (!lotOK(x0, z0, x1, z1)) continue;
            building(g, x0, z0, x1, z1, g.r.r(6, 9), pick(g, D), rgb(130, 90, 80), 1, false);
        }
        for (int i = 0; i < 5; i++) {
            float x = g.r.r(X0 + 3, X1 - 3), z = g.r.r(Z0 + 3, Z1 - 3);
            if (cellAt(x, z) == C_LOT || cellAt(x, z) == C_PARK) tree(g, x, z, g.r.r(0.9f, 1.4f));
        }
    }
}
// where a drive slices through a block it leaves slivers: fill them with narrow corner buildings, stepping along the diagonal
static void fillSlivers(Gen &g, int bx, int bz, size_t firstBox) {
    int di = districtAt(bx * BLOCK + 56.f, bz * BLOCK + 56.f); if (di < 0) return; Style st = DISTRICTS[di].style; if (st == S_FOREST || st == S_SPARSE) return;
    float X0, Z0, X1, Z1; blockRect(bx, bz, X0, Z0, X1, Z1); int c0 = (int)X0 / CELL, c1 = (int)X1 / CELL, r0 = (int)Z0 / CELL, r1 = (int)Z1 / CELL; bool cut = false;
    for (int cz = r0; cz < r1 && !cut; cz++) for (int cx = c0; cx < c1; cx++) if (cx >= 0 && cz >= 0 && cx < NC && cz < NC && over[cz * NC + cx]) { cut = true; break; }
    if (!cut) return;
    auto freeAt = [&](float x0, float z0, float x1, float z1) { if (!lotOK(x0, z0, x1, z1)) return false; for (size_t k = firstBox; k < g.boxes.size(); k++) { const Box &b = g.boxes[k]; if (x1 > b.x0 - 0.4f && x0 < b.x1 + 0.4f && z1 > b.z0 - 0.4f && z0 < b.z1 + 0.4f) return false; } return true; };
    static const int SZ[][2] = {{3, 3}, {3, 2}, {2, 3}, {2, 2}, {2, 1}, {1, 2}, {1, 1}}; const District &D = DISTRICTS[di];
    for (auto &q : SZ) for (int cz = r0; cz + q[1] <= r1; cz++) for (int cx = c0; cx + q[0] <= c1; cx++) {
        float x0 = cx * CELL + 0.4f, z0 = cz * CELL + 0.4f, x1 = (cx + q[0]) * CELL - 0.4f, z1 = (cz + q[1]) * CELL - 0.4f; if (!freeAt(x0, z0, x1, z1)) continue;
        Rng r(hash2(cx, cz, 6006)); if (r.f() < 0.12f) continue;
        Rng keep = g.r; g.r = r; float a = q[0] * q[1]; RGB w = pick(g, D);
        float h = st == S_TOWER ? r.r(12, 18) + a * r.r(1.5f, 4.f) : st == S_MID ? r.r(9, 14) + a * 0.8f : st == S_ROW ? r.r(7, 10) : r.r(6, 9) + a * 0.4f;
        building(g, x0, z0, x1, z1, h, st == S_ROW ? PASTEL[r.i(0, 7)] : w, rgb(118, 112, 108), st == S_TOWER ? 0 : st == S_WARE ? 2 : 1, false); g.r = keep;
    }
}
static float lawnTone(int cx, int cz) {   // slow patches of lighter and darker green, no chessboard
    auto n = [](int i, int j) { return (hash2(i, j, 313) & 255) / 255.f; }; float fx = cx / 5.f, fz = cz / 5.f; int ix = (int)fx, iz = (int)fz; float tx = smooth(fx - ix), tz = smooth(fz - iz); return lerpf(lerpf(n(ix, iz), n(ix + 1, iz), tx), lerpf(n(ix, iz + 1), n(ix + 1, iz + 1), tx), tz);
}
static RGB cellColor(uint8_t t, int cx, int cz, int di) {
    uint32_t h = hash2(cx, cz, 99);
    float v = 0.95f + (h & 15) / 150.f;
    switch (t) {
        case C_ROAD: return rgb(132, 128, 124);
        case C_WALK: {   // every district has its own pavement
            { const int bx = cx / 12, bz = cz / 12, lx = cx % 12, lz = cz % 12; int q = lx == 2 ? stripOn(true, bx, bz) : lx == 11 ? stripOn(true, bx + 1, bz) : -1; if (q < 0) q = lz == 2 ? stripOn(false, bx, bz) : lz == 11 ? stripOn(false, bx, bz + 1) : -1; if (q >= 0) return shade(((cx + cz) & 1) ? mix(rgb(240, 200, 160), STRIPS[q].paint, 0.42f) : rgb(244, 214, 172), 1.0f); }   // the high streets had theirs done
            RGB p = rgb(212, 196, 168); if (di >= 0) { Style st = DISTRICTS[di].style; if (di == 10) p = rgb(214, 168, 140); else if (di == 6) p = rgb(224, 192, 138); else if (di == 2) p = rgb(226, 204, 156); else if (di == 16) p = rgb(190, 202, 178); else if (di == 17) p = rgb(206, 186, 200); else if (di == 7) p = rgb(204, 176, 156); else if (di == 18) p = rgb(196, 190, 196); else if (st == S_TOWER) p = rgb(186, 188, 208); else if (st == S_WARE) p = rgb(190, 182, 170); else if (st == S_MID) p = rgb(210, 190, 170); }
            return shade(p, ((cx + cz) & 1) ? 1.0f : 0.955f); }
        case C_LOT: return di >= 0 && (DISTRICTS[di].style == S_ROW || DISTRICTS[di].style == S_SPARSE) ? shade(DISTRICTS[di].style == S_ROW ? rgb(118, 200, 86) : rgb(134, 188, 88), 0.93f + 0.1f * lawnTone(cx, cz)) : di >= 0 && DISTRICTS[di].style == S_TOWER ? shade(rgb(168, 160, 172), v) : shade(rgb(156, 138, 118), v);
        case C_PARK: { float w = lawnTone(cx, cz); return mix(shade(rgb(124, 224, 92), 0.94f + 0.1f * w), rgb(176, 208, 88), 0.2f * w); }
        case C_BEACH: { float w = lawnTone(cx, cz); return mix(rgb(255, 232, 170), rgb(246, 210, 140), w); }
        case C_PIER: return shade(rgb(125, 95, 65), ((cz & 1) ? 1.0f : 0.9f));
        case C_BRIDGE: return rgb(134, 128, 122);
        case C_PLAZA: return shade(rgb(196, 176, 140), ((cx + cz) & 1) ? 1.0f : 0.92f);
    }
    return rgb(255, 0, 255);
}
static float cornerH(uint8_t t, float x, float z) {
    if (t == C_PIER) return 2.5f;
    if (t == C_BRIDGE) return deckH(x, z);
    int vx = (int)lroundf(x / CELL), vz = (int)lroundf(z / CELL); return H[std::min(std::max(vz, 0), NC) * (NC + 1) + std::min(std::max(vx, 0), NC)];   // the shared corner itself, so neighbours meet exactly
}
static void fquad_south(Gen &g, float x0, float x1, float z, float y0, float y1, RGB c) {
    g.op.quad({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}, c);
}
static void markQuad(Gen &g, float x0, float z0, float x1, float z1, RGB c) {
    float o = 0.07f;
    g.op.quad({x0, height(x0, z1) + o, z1}, {x1, height(x1, z1) + o, z1}, {x1, height(x1, z0) + o, z0}, {x0, height(x0, z0) + o, z0}, c);
}
// ---------------------------------------------------------------- store interiors (robbable shops, banks)
// Open-roof rooms carved into a lot: the camera looks straight in, CTW style. Dynamic bits (safe door, vault
// door, display glass, cash) are drawn by rob.cpp; this builds the static shell, fittings and collision.
// gang hideout (GTA 6 illegal operation): a grimy room off the street - concrete, boarded windows, a back office
// with the safe, a table covered in product, a couch, mattresses. Loot props are drawn live by gangs.cpp.
static void hideoutInterior(Gen &g, const rob::Layout &L) {
    float w = L.w, d = L.d, hw = w / 2, wallH = 3.6f, y0 = L.floorY, base = y0 - 3;
    auto aabb = [&](float lx0, float lz0, float lx1, float lz1, float &x0, float &z0, float &x1, float &z1) {
        V3 a = L.at(lx0, lz0), b = L.at(lx1, lz1);
        x0 = std::min(a.x, b.x); x1 = std::max(a.x, b.x); z0 = std::min(a.z, b.z); z1 = std::max(a.z, b.z);
    };
    auto lbox = [&](float lx0, float lz0, float lx1, float lz1, float ya, float yb, RGB c, bool solid = true) {
        float x0, z0, x1, z1; aabb(lx0, lz0, lx1, lz1, x0, z0, x1, z1);
        g.op.box(x0, y0 + ya, z0, x1, y0 + yb, z1, c);
        if (solid) g.boxes.push_back({x0, z0, x1, z1, y0 + yb});
    };
    auto wall = [&](float lx0, float lz0, float lx1, float lz1, RGB c) {
        float x0, z0, x1, z1; aabb(lx0, lz0, lx1, lz1, x0, z0, x1, z1);
        g.op.box(x0, base, z0, x1, y0 + wallH, z1, c);
        g.op.box(x0 - 0.02f, y0 + wallH, z0 - 0.02f, x1 + 0.02f, y0 + wallH + 0.08f, z1 + 0.02f, INK);
        g.boxes.push_back({x0, z0, x1, z1, y0 + wallH});
        boxShadow(g, x0, z0, x1, z1, wallH, 0);
    };
    RGB wc = rgb(120, 96, 88), fc = rgb(120, 118, 112);
    {   // cracked concrete floor + foundation
        float x0, z0, x1, z1; aabb(-hw, 0, hw, -d, x0, z0, x1, z1);
        float S = 1.f / GROUND_SCALE[G_GRAVEL], y = y0 + 0.05f;
        g.gr[G_GRAVEL].quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0}, fc, 255, x0 * S, z0 * S, x1 * S, z1 * S);
        g.op.box(x0, base, z0, x1, y0 + 0.04f, z1, shade(wc, 0.6f));
    }
    float t = 0.3f, door = 1.3f;
    wall(-hw - t, -d - t, hw + t, -d, wc);                                  // back
    wall(-hw - t, -d, -hw, 0, wc); wall(hw, -d, hw + t, 0, wc);              // sides
    wall(-hw - t, 0, -door, t, wc); wall(door, 0, hw + t, t, wc);            // front, door in the middle
    // boarded windows on the front, graffiti band
    for (int s = -1; s <= 1; s += 2) { lbox(s * (hw - 2.5f) - 1.2f, t, s * (hw - 2.5f) + 1.2f, t + 0.05f, 1.0f, 2.4f, rgb(140, 100, 60), false);
        for (int k = 0; k < 3; k++) lbox(s * (hw - 2.5f) - 1.3f, t + 0.05f, s * (hw - 2.5f) + 1.3f, t + 0.09f, 1.15f + k * 0.45f, 1.35f + k * 0.45f, rgb(110, 78, 46), false); }
    lbox(-hw - t, t, hw + t, t + 0.03f, 2.7f, 2.95f, rgb(210, 50, 170), false);
    // the back office: a partition with a gap, the safe goes in its corner
    wall(-hw, -d + 3.6f, -hw + 3.0f, -d + 3.9f, shade(wc, 0.9f));
    wall(-hw + 4.6f, -d + 3.6f, -hw + 5.5f, -d + 3.9f, shade(wc, 0.9f));
    wall(-hw + 5.2f, -d, -hw + 5.5f, -d + 3.6f, shade(wc, 0.9f));
    lbox(-hw + 0.3f, -d + 2.0f, -hw + 2.4f, -d + 3.0f, 0, 0.8f, rgb(90, 60, 40));          // office desk
    // the cutting table in the middle (valuables get drawn on it), chairs, a couch, mattresses, a TV
    lbox(-1.4f, -d * 0.5f - 0.9f, 1.4f, -d * 0.5f + 0.9f, 0, 0.82f, rgb(150, 120, 80));
    for (int s = -1; s <= 1; s += 2) lbox(s * 2.0f - 0.3f, -d * 0.5f - 0.3f, s * 2.0f + 0.3f, -d * 0.5f + 0.3f, 0, 0.5f, rgb(60, 60, 66), false);
    lbox(-hw + 0.4f, -3.4f, -hw + 1.3f, -1.0f, 0, 0.55f, rgb(120, 40, 50)); lbox(-hw + 0.4f, -3.4f, -hw + 0.8f, -1.0f, 0.55f, 1.0f, rgb(110, 36, 46));
    lbox(hw - 2.6f, -5.0f, hw - 0.4f, -3.4f, 0, 0.25f, rgb(200, 200, 190), false);
    lbox(hw - 2.6f, -7.2f, hw - 0.4f, -5.6f, 0, 0.25f, rgb(180, 190, 200), false);
    lbox(-0.6f, -d + 0.2f, 0.6f, -d + 0.6f, 0.6f, 1.4f, rgb(30, 30, 34));                   // TV on the back wall
    lbox(-0.5f, -d + 0.15f, 0.5f, -d + 0.2f, 0.7f, 1.3f, rgb(60, 120, 160), false);
}
static void groundText(Gen &g, const char *s, float x, float z, V2 u, float size, RGB col, float lift = 0.09f, float th = 1.05f);
static void storeAlley(Gen &g, const rob::Layout &L) {   // wet tarmac, bins, a mattress, somebody's lunch
    const float hw = L.w / 2, A = 3.4f, d = L.d; Rng r(hash2((int)L.x, (int)L.z, 7177)); float S = 1.f / GROUND_SCALE[G_ASPHALT];
    auto pave = [&](float lx0, float lz0, float lx1, float lz1) { V3 a = L.at(lx0, lz0), b = L.at(lx1, lz1); float x0 = std::min(a.x, b.x), x1 = std::max(a.x, b.x), z0 = std::min(a.z, b.z), z1 = std::max(a.z, b.z); int nx = std::max(1, (int)ceilf((x1 - x0) / 2)), nz = std::max(1, (int)ceilf((z1 - z0) / 2));
        for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { float ax = lerpf(x0, x1, i / (float)nx), bx = lerpf(x0, x1, (i + 1) / (float)nx), az = lerpf(z0, z1, j / (float)nz), bz = lerpf(z0, z1, (j + 1) / (float)nz), o = 0.05f; g.gr[G_ASPHALT].quad({ax, height(ax, bz) + o, bz}, {bx, height(bx, bz) + o, bz}, {bx, height(bx, az) + o, az}, {ax, height(ax, az) + o, az}, rgb(150, 142, 158), 255, ax * S, az * S, bx * S, bz * S); } };
    float o = L.side * (hw + A); pave(L.side * hw, 0, o, -d - A); pave(std::min(L.bx - 1.6f, L.side * hw), -d, std::max(L.bx + 1.6f, L.side * hw), -d - A);
    auto at = [&](float lx, float lz) { V3 p = L.at(lx, lz); p.y = height(p.x, p.z); return p; }; auto put = [&](float lx, float lz, float w, float dd, float h, RGB c, bool solid) { V3 p = at(lx, lz); bool sw = fabsf(sinf(L.h)) > 0.5f; if (sw) std::swap(w, dd); g.op.box(p.x - w, p.y - 0.1f, p.z - dd, p.x + w, p.y + h, p.z + dd, c); if (solid) g.boxes.push_back({p.x - w, p.z - dd, p.x + w, p.z + dd, p.y + h}); return p; };
    float dx = L.side * (hw + A - 0.75f); put(dx, -d * 0.45f, 0.62f, 1.15f, 1.35f, rgb(46, 110, 86), true); put(dx, -d * 0.45f, 0.66f, 1.2f, 1.42f, rgb(36, 84, 66), false); put(dx, -d * 0.45f - 0.6f, 0.6f, 0.5f, 1.5f, rgb(60, 134, 104), false);   // the skip
    for (int i = 0; i < 4; i++) { V3 p = at(L.side * (hw + r.r(1.9f, 2.9f)), -d * 0.45f + 1.7f + i * 0.45f); g.op.cylinder({p.x, p.y, p.z}, 0.42f, 0.16f, 0.6f, 6, rgb(38, 36, 46)); }
    put(L.bx + L.side * 2.3f, -d - A + 0.5f, 0.5f, 0.42f, 0.55f, rgb(176, 128, 78), true); put(L.bx + L.side * 2.4f, -d - A + 0.55f, 0.36f, 0.32f, 1.0f, rgb(196, 148, 92), false);   // boxes nobody flattened
    { V3 p = at(L.bx, -d - 1.7f); V2 u = {sinf(L.h), cosf(L.h)}; groundText(g, "STAFF ONLY", p.x, p.z, u, 0.62f, rgb(226, 200, 90), 0.09f); }
}
#include "inside.inc"
static void storeInterior(Gen &g, const rob::Layout &L) {
    using namespace rob;
    float w = L.w, d = L.d, hw = w / 2, wallH = L.type == BANK ? 4.6f : 3.6f, y0 = L.floorY;
    float base = y0 - 3;
    auto aabb = [&](float lx0, float lz0, float lx1, float lz1, float &x0, float &z0, float &x1, float &z1) {
        V3 a = L.at(lx0, lz0), b = L.at(lx1, lz1);
        x0 = std::min(a.x, b.x); x1 = std::max(a.x, b.x); z0 = std::min(a.z, b.z); z1 = std::max(a.z, b.z);
    };
    auto lbox = [&](float lx0, float lz0, float lx1, float lz1, float ya, float yb, RGB c, bool solid = true) {
        float x0, z0, x1, z1; aabb(lx0, lz0, lx1, lz1, x0, z0, x1, z1);
        g.op.box(x0, y0 + ya, z0, x1, y0 + yb, z1, c);
        if (solid) g.boxes.push_back({x0, z0, x1, z1, y0 + yb});
    };
    auto wall = [&](float lx0, float lz0, float lx1, float lz1, RGB c) {
        float x0, z0, x1, z1; aabb(lx0, lz0, lx1, lz1, x0, z0, x1, z1);
        g.op.box(x0, base, z0, x1, y0 + wallH, z1, c);
        g.op.box(x0 - 0.02f, y0 + wallH, z0 - 0.02f, x1 + 0.02f, y0 + wallH + 0.08f, z1 + 0.02f, INK);   // ink cap
        g.boxes.push_back({x0, z0, x1, z1, y0 + wallH});
        boxShadow(g, x0, z0, x1, z1, wallH, 0);
    };
    static const RGB WALL[NTYPES] = {rgb(235, 235, 240), rgb(250, 236, 200), rgb(120, 80, 60), rgb(60, 30, 80), rgb(230, 222, 200)};
    static const RGB FLOOR[NTYPES] = {rgb(215, 225, 235), rgb(245, 238, 215), rgb(190, 140, 95), rgb(120, 60, 140), rgb(240, 232, 214)};
    static const RGB BAND[NTYPES] = {rgb(60, 200, 90), rgb(240, 120, 40), rgb(200, 160, 60), rgb(240, 200, 60), rgb(90, 140, 255)};
    RGB wc = WALL[L.type], fc = FLOOR[L.type], band = BAND[L.type];
    // floor (tiles; planks for the pawn shop)
    {
        int gm = L.type == PAWN ? G_PLANKS : G_PAVING;
        float S = 1.f / GROUND_SCALE[gm];
        V3 a = L.at(-hw, 0, 0.05f), b = L.at(hw, 0, 0.05f), c = L.at(hw, -d, 0.05f), e = L.at(-hw, -d, 0.05f);
        float x0 = std::min(std::min(a.x, b.x), std::min(c.x, e.x)), x1 = std::max(std::max(a.x, b.x), std::max(c.x, e.x));
        float z0 = std::min(std::min(a.z, b.z), std::min(c.z, e.z)), z1 = std::max(std::max(a.z, b.z), std::max(c.z, e.z));
        float y = y0 + 0.05f;
        g.gr[gm].quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0}, fc, 255, x0 * S, z0 * S, x1 * S, z1 * S);
        // foundation skirt so slopes never show a gap under the floor
        g.op.box(x0, base, z0, x1, y0 + 0.04f, z1, shade(wc, 0.6f));
    }
    if (L.type == BANK) {   // red carpet from the door to the tellers
        V3 a = L.at(-1.6f, -0.4f, 0.07f), c = L.at(1.6f, -6.8f, 0.07f);
        g.op.box(std::min(a.x, c.x), y0 + 0.05f, std::min(a.z, c.z), std::max(a.x, c.x), y0 + 0.09f, std::max(a.z, c.z), rgb(180, 30, 40));
    }
    // shell: back, sides, front with a 3 m doorway; a bold sign band over the front
    float t = 0.4f;
    if (!L.back) wall(-hw, -d, hw, -d + t, wc);
    else {   // a staff door in the back wall (rob.cpp hangs the door), and the alley round to it
        wall(-hw, -d, L.bx - 0.75f, -d + t, wc); wall(L.bx + 0.75f, -d, hw, -d + t, wc); storeAlley(g, L);
    }
    wall(-hw, -d, -hw + t, 0, wc);
    wall(hw - t, -d, hw, 0, wc);
    wall(-hw, -t, -1.5f, 0, wc);
    wall(1.5f, -t, hw, 0, wc);
    if (!storeFront(g, L, wallH)) {
    lbox(-hw, -0.05f, hw, 0.35f, wallH - 0.9f, wallH + 0.2f, band, false);
    lbox(-hw - 0.05f, 0.33f, hw + 0.05f, 0.42f, wallH - 0.95f, wallH + 0.25f, INK, false); }
    lbox(-1.6f, 0.3f, 1.6f, 1.6f, wallH - 1.3f, wallH - 1.1f, shade(band, 0.8f), false);        // awning over the door
    // fittings
    stockRoom(g, L); Inked ink_(g, L.type >= PAWN ? 0.05f : 0.035f);
    RGB counter = rgb(150, 110, 75), counterTop = rgb(230, 225, 210), shelf = rgb(150, 150, 160);
    static const RGB GOODS[] = {rgb(230, 60, 50), rgb(60, 150, 230), rgb(250, 200, 40), rgb(80, 190, 90), rgb(240, 120, 200), rgb(250, 140, 40)};
    auto goodsShelf = [&](float lx0, float lz0, float lx1, float lz1) {
        lbox(lx0, lz0, lx1, lz1, 0, 1.4f, shelf);
        int n = (int)((lx1 - lx0) / 0.7f);
        for (int i = 0; i < n; i++) {
            float a = lx0 + 0.1f + i * 0.7f;
            lbox(a, lz0 + 0.08f, a + 0.55f, lz1 - 0.08f, 1.4f, 1.75f, GOODS[(i * 7 + (int)(L.x + L.z)) % 6], false);
        }
    };
    auto office = [&](float lx0, float lx1, float doorA, float doorB) {   // back office across [lx0,lx1], 3.4 m deep
        float pz = -d + 3.4f;
        if (doorA > lx0) wall(lx0, pz - t, doorA, pz, wc);
        if (doorB < lx1) wall(doorB, pz - t, lx1, pz, wc);
        if (lx0 > -hw + 0.5f) wall(lx0, -d, lx0 + t, pz, wc);
        if (lx1 < hw - 0.5f) wall(lx1 - t, -d, lx1, pz, wc);
        float dx = (lx0 + lx1) / 2;
        if (L.back) { dx = L.type == PAWN ? -4.85f : L.type == JEWEL ? 5.9f : 4.15f; float o = L.type == JEWEL ? 0.6f : 0.8f; lbox(dx - o, -d + 2.05f, dx + o, -d + 2.95f, 0, 0.8f, rgb(120, 85, 55)); return; }   // desk against the partition: the door needs the room
        lbox(dx - 1.0f, -d + 0.6f, dx + 0.4f, -d + 1.5f, 0, 0.8f, rgb(120, 85, 55));                   // desk
        lbox(dx - 0.8f, -d + 0.8f, dx - 0.2f, -d + 1.3f, 0.8f, 1.15f, rgb(40, 40, 50), false);          // monitor
    };
    if (L.type == GAS || L.type == MART) {
        lbox(1.5f, -3.4f, hw - 1.6f, -2.6f, 0, 1.05f, counter);
        lbox(1.5f, -3.45f, hw - 1.6f, -2.55f, 1.05f, 1.15f, counterTop, false);
        lbox(2.0f, -3.2f, 2.8f, -2.8f, 1.15f, 1.45f, rgb(60, 60, 70), false);                           // register
        // a corner shop the way they are: too much of everything
        static const RGB PACK[9] = {rgb(230, 72, 46), rgb(64, 140, 200), rgb(250, 204, 70), rgb(94, 170, 96), rgb(250, 140, 40), rgb(250, 244, 230), rgb(120, 78, 52), rgb(52, 160, 160), rgb(196, 44, 40)};
        auto pk = [&](int k) { return PACK[(uint32_t)(k * 7 + (int)(L.x + L.z)) % 9]; };
        lbox(hw - 2.4f, -5.8f, hw - 0.4f, -5.2f, 0, 2.0f, rgb(74, 54, 44));                             // smokes rack behind
        for (int i = 0; i < 6; i++) { float a = hw - 2.3f + i * 0.31f; lbox(a, -5.5f, a + 0.24f, -5.24f, 2.0f, 2.22f, pk(i), false); lbox(a, -5.2f, a + 0.24f, -5.14f, 1.35f, 1.75f, pk(i + 3), false); }
        for (int r = 0; r < 2; r++) {                                                                   // two aisles, stocked on both sides
            float z0 = r ? -7.0f : -4.3f, x0 = -hw + 1.6f; int n = (int)((0.2f - x0) / 0.44f); lbox(x0, z0, 0.2f, z0 + 0.8f, 0, 1.25f, rgb(206, 198, 184)); lbox(x0, z0 + 0.36f, 0.2f, z0 + 0.44f, 1.25f, 1.95f, rgb(168, 160, 148), false);
            for (int i = 0; i < n; i++) for (int q = 0; q < 2; q++) { int k = i / 2 + r * 5 + q * 3; float a = x0 + 0.1f + i * 0.44f, z = z0 + (q ? 0.47f : 0.05f), tall = 0.26f + (k * 5 % 4) * 0.09f; lbox(a, z, a + 0.36f, z + 0.28f, 1.25f, 1.25f + tall, pk(k), false); }
            lbox(0.2f, z0 + 0.1f, 0.42f, z0 + 0.7f, 0.3f, 1.5f, rgb(236, 108, 44), false);                // whatever's on offer, on the end
        }
        lbox(-hw + 0.4f, -d + 3.6f, -hw + 1.05f, -1.6f, 0, 2.2f, rgb(60, 66, 74));                      // fridges, lit, bottles showing
        lbox(-hw + 0.45f, -d + 3.65f, -hw + 1.0f, -1.65f, 2.2f, 2.26f, rgb(214, 236, 244), false);
        { float z0 = -d + 3.75f, len = d - 5.5f; int n = (int)(len / 0.42f); for (int i = 0; i < n; i++) for (int q = 0; q < 2; q++) lbox(-hw + 1.05f, z0 + i * 0.42f, -hw + 1.14f, z0 + i * 0.42f + 0.28f, 0.45f + q * 0.8f, 1.0f + q * 0.8f, pk(i / 3 + q * 4), false); }
        lbox(-hw + 1.7f, -1.25f, -hw + 3.3f, -0.55f, 0, 0.95f, rgb(240, 240, 236)); lbox(-hw + 1.8f, -1.15f, -hw + 3.2f, -0.65f, 0.95f, 0.99f, rgb(150, 204, 224), false);   // ice cream
        for (int i = 0; i < 4; i++) lbox(-hw + 1.9f + i * 0.33f, -1.05f, -hw + 2.12f + i * 0.33f, -0.75f, 0.99f, 1.03f, pk(i + 2), false);
        lbox(-hw + 1.6f, -d + 0.5f, -hw + 4.3f, -d + 1.2f, 0, 1.0f, counter); lbox(-hw + 1.55f, -d + 0.45f, -hw + 4.35f, -d + 1.25f, 1.0f, 1.08f, counterTop, false);   // coffee, of a kind
        for (int i = 0; i < 2; i++) { float a = -hw + 1.8f + i * 0.75f; lbox(a, -d + 0.55f, a + 0.55f, -d + 1.0f, 1.08f, 1.8f, rgb(48, 44, 46), false); lbox(a + 0.12f, -d + 1.0f, a + 0.43f, -d + 1.05f, 1.2f, 1.42f, rgb(240, 90, 50), false); }
        for (int i = 0; i < 3; i++) lbox(-hw + 3.4f + i * 0.27f, -d + 0.7f, -hw + 3.58f + i * 0.27f, -d + 0.88f, 1.08f, 1.4f + i * 0.08f, rgb(252, 248, 238), false);
        {   // on the counter: the scratch cards in their case, and the hot dogs going round
            float a = L.type == MART ? 3.35f : 2.95f, b = L.type == MART ? 4.45f : 3.68f; lbox(a, -3.2f, a + 0.62f, -2.8f, 1.15f, 1.62f, rgb(36, 28, 26), false); static const RGB C[4] = {rgb(255, 178, 70), rgb(96, 128, 170), rgb(120, 190, 180), rgb(212, 150, 108)};
            for (int i = 0; i < 4; i++) lbox(a + 0.04f + i * 0.14f, -2.8f, a + 0.16f + i * 0.14f, -2.74f, 1.2f, 1.56f, C[i], false); lbox(a - 0.03f, -3.23f, a + 0.65f, -2.77f, 1.62f, 1.7f, rgb(255, 98, 36), false);
            lbox(b, -3.25f, b + 0.6f, -2.75f, 1.15f, 1.32f, rgb(190, 194, 200), false); for (int i = 0; i < 4; i++) lbox(b + 0.05f, -3.2f + i * 0.12f, b + 0.55f, -3.13f + i * 0.12f, 1.32f, 1.4f, rgb(176, 70, 44), false);
        }
        lbox(-1.35f, -1.6f, 1.35f, -0.45f, 0.05f, 0.09f, rgb(74, 58, 50), false); lbox(-1.2f, -1.45f, 1.2f, -0.6f, 0.09f, 0.1f, band, false);   // the mat
        if (L.type == MART) { lbox(-hw + 0.4f, -d + 0.4f, hw - 0.4f, -d + 0.43f, 2.1f, 2.55f, band, false); lbox(-hw + 0.4f, -d + 0.4f, hw - 0.4f, -d + 0.44f, 2.55f, 2.7f, rgb(255, 236, 200), false); }
        office(0.9f, hw, 1.4f, 2.9f);
    } else if (L.type == PAWN) {
        lbox(-hw + 0.4f, -6.2f, hw - 2.0f, -5.6f, 0, 1.05f, counter);
        for (int i = -1; i <= 1; i++) lbox(i * 3.2f - 1.0f, -3.9f, i * 3.2f + 1.0f, -3.1f, 0, 1.0f, rgb(90, 70, 50));   // display cabinets
        goodsShelf(hw - 1.2f, -5.2f, hw - 0.4f, -1.2f);
        office(-hw, -0.6f, -3.6f, -2.2f);
    } else if (L.type == JEWEL) {
        lbox(-3.0f, -8.0f, 3.0f, -7.4f, 0, 1.05f, rgb(40, 20, 50));                                      // back counter
        lbox(-3.0f, -8.05f, 3.0f, -7.35f, 1.05f, 1.12f, rgb(250, 220, 120), false);
        for (int r = 0; r < 2; r++) for (int i = -1; i <= 1; i++) {                                     // case plinths (glass drawn by rob)
            float cx = i * 4.0f, cz = r == 0 ? -2.9f : -5.6f;
            lbox(cx - 0.95f, cz - 0.45f, cx + 0.95f, cz + 0.45f, 0, 0.75f, rgb(220, 200, 140));
        }
        office(3.4f, hw, 3.8f, 5.2f);
    } else if (L.type == BANK) {
        // teller line with a staff gate at the right end
        lbox(-hw + 0.4f, -8.2f, 7.6f, -7.4f, 0, 1.2f, rgb(120, 80, 50));
        lbox(-hw + 0.4f, -8.25f, 7.6f, -7.35f, 1.2f, 1.3f, rgb(235, 225, 200), false);
        for (int i = -1; i <= 1; i++) lbox(i * 5.0f - 1.6f, -7.9f, i * 5.0f + 0.6f, -7.6f, 1.3f, 2.4f, rgb(190, 220, 235), false);   // glass screens
        for (int s = -1; s <= 1; s += 2) {                                                               // pillars
            V3 c = L.at(s * 6.5f, -3.6f);
            g.op.cylinder({c.x, y0, c.z}, 0.55f, 0.55f, wallH, 8, rgb(240, 236, 225));
            g.boxes.push_back({c.x - 0.5f, c.z - 0.5f, c.x + 0.5f, c.z + 0.5f, y0 + wallH});
        }
        lbox(-hw + 0.6f, -2.0f, -hw + 3.6f, -1.2f, 0, 0.5f, rgb(70, 90, 140));                           // waiting bench
        // manager's office, back left
        wall(-hw, -14.5f, -6.5f, -14.1f, wc); wall(-5.0f, -14.5f, -4.0f, -14.1f, wc); wall(-4.4f, -d, -4.0f, -14.1f, wc);
        lbox(-9.0f, -18.8f, -6.8f, -17.6f, 0, 0.8f, rgb(120, 85, 55));
        // vault room, back right: thick walls, doorway at lx 6..8.5 (the round door is rob.cpp's)
        RGB vw = rgb(120, 125, 135);
        wall(2.6f, -13.6f, 6.0f, -13.0f, vw); wall(8.5f, -13.6f, hw, -13.0f, vw); wall(2.6f, -d, 3.2f, -13.0f, vw);
        lbox(3.4f, -d + 0.5f, hw - 0.5f, -d + 1.1f, 0, 2.6f, rgb(170, 150, 90));                       // deposit boxes
        for (float x = 3.6f; x < hw - 0.8f; x += 0.9f) lbox(x, -d + 1.08f, x + 0.7f, -d + 1.12f, 0.3f, 2.4f, rgb(200, 180, 110), false);
    }
    // security camera bracket (the camera itself is rob.cpp's so it can be shot)
    lbox(hw - 0.9f, -0.9f, hw - 0.4f, -0.5f, wallH - 0.6f, wallH - 0.3f, rgb(60, 60, 66), false);
}
static const float BIN = 16;
static inline int binOf(float v, float g0, int n) { int b = (int)floorf((v - g0) / BIN); return b < 0 ? 0 : b >= n ? n - 1 : b; }
static void buildBins(Chunk &c) {
    c.binStart.clear(); c.binIdx.clear(); c.gw = c.gh = 0;
    if (c.boxes.empty() || c.boxes.size() > 65535) return;
    float x0 = 1e9f, z0 = 1e9f, x1 = -1e9f, z1 = -1e9f;
    for (auto &b : c.boxes) { x0 = std::min(x0, b.x0); z0 = std::min(z0, b.z0); x1 = std::max(x1, b.x1); z1 = std::max(z1, b.z1); }
    c.gx0 = x0; c.gz0 = z0;
    c.gw = std::min(64, (int)floorf((x1 - x0) / BIN) + 1); c.gh = std::min(64, (int)floorf((z1 - z0) / BIN) + 1);
    c.binStart.assign(c.gw * c.gh + 1, 0);
    for (int pass = 0; pass < 2; pass++) {
        if (pass) { for (int i = 1; i <= c.gw * c.gh; i++) c.binStart[i] += c.binStart[i - 1]; c.binIdx.resize(c.binStart[c.gw * c.gh]); }
        std::vector<uint32_t> fill; if (pass) fill.assign(c.binStart.begin(), c.binStart.end() - 1);
        for (size_t k = 0; k < c.boxes.size(); k++) {
            const Box &b = c.boxes[k];
            int bx0 = binOf(b.x0, c.gx0, c.gw), bx1 = binOf(b.x1, c.gx0, c.gw), bz0 = binOf(b.z0, c.gz0, c.gh), bz1 = binOf(b.z1, c.gz0, c.gh);
            for (int j = bz0; j <= bz1; j++) for (int i = bx0; i <= bx1; i++) {
                if (!pass) c.binStart[j * c.gw + i + 1]++; else c.binIdx[fill[j * c.gw + i]++] = (uint16_t)k;
            }
        }
    }
}
// visit (in box order, each once) every box of chunk c whose bins touch the rect; f returns true to stop
template <class F> static bool forBoxes(const Chunk &c, float qx0, float qz0, float qx1, float qz1, F f) {
    if (!c.gw || qx1 < c.gx0 || qz1 < c.gz0 || qx0 > c.gx0 + c.gw * BIN || qz0 > c.gz0 + c.gh * BIN) return false;
    int bx0 = binOf(qx0, c.gx0, c.gw), bx1 = binOf(qx1, c.gx0, c.gw), bz0 = binOf(qz0, c.gz0, c.gh), bz1 = binOf(qz1, c.gz0, c.gh);
    if (bx0 == bx1 && bz0 == bz1) {
        int bi = bz0 * c.gw + bx0;
        for (uint32_t k = c.binStart[bi]; k < c.binStart[bi + 1]; k++) if (f(c.boxes[c.binIdx[k]])) return true;
        return false;
    }
    static std::vector<uint16_t> cand; cand.clear();
    for (int j = bz0; j <= bz1; j++) for (int i = bx0; i <= bx1; i++) {
        int bi = j * c.gw + i;
        for (uint32_t k = c.binStart[bi]; k < c.binStart[bi + 1]; k++) {
            const Box &b = c.boxes[c.binIdx[k]];   // a box spanning several bins: take it in the first one of the query
            if (std::max(bx0, binOf(b.x0, c.gx0, c.gw)) == i && std::max(bz0, binOf(b.z0, c.gz0, c.gh)) == j) cand.push_back(c.binIdx[k]);
        }
    }
    std::sort(cand.begin(), cand.end());
    for (uint16_t k : cand) if (f(c.boxes[k])) return true;
    return false;
}
// Chunk generation runs in small resumable parts so streaming never stalls a frame for a whole chunk:
// parts 0..GBANDS-1 = ground rows, GBANDS = shop/hideout interiors, then one part per city block, then landmarks.
// Running every part in order on the same Gen gives exactly the same chunk as one monolithic pass.
const int GROWS = 4, GBANDS = CHUNK / CELL / GROWS, P_ROOMS = GBANDS, P_BLOCK0 = GBANDS + 1, BSL = 7, P_LANDMARKS = P_BLOCK0 + 4 * BSL, P_TOWN = P_LANDMARKS + 1, TOWN_STEPS = 3, NPARTS = P_TOWN + TOWN_STEPS;
static float waterT, viewX, viewZ, viewR = 200;
#include "sea.inc"
static void shoreCorner(Gen &g, int cx, int cz) {   // the filled triangle of a bevelled shore cell, its sea wall and foam
    int k = cut[cz * NC + cx]; bool ox = k == 2 || k == 3, oz = k == 3 || k == 4; uint8_t a = C(cx, oz ? cz + 1 : cz - 1), b = C(ox ? cx + 1 : cx - 1, cz); int di = dists[cz * NC + (ox ? cx + 1 : cx - 1)];
    uint8_t t = a == C_BEACH || b == C_BEACH ? C_BEACH : a == C_PARK || b == C_PARK ? C_PARK : a == C_LOT && b == C_LOT ? C_LOT : C_WALK;
    float X = (cx + ox) * CELL, Z = (cz + oz) * CELL, dx = ox ? -CELL : CELL, dz = oz ? -CELL : CELL; auto y = [&](float x, float z) { return H[(int)(z / CELL + 0.5f) * (NC + 1) + (int)(x / CELL + 0.5f)]; };
    V3 o = {X, y(X, Z), Z}, p = {X + dx, y(X + dx, Z), Z}, q = {X, y(X, Z + dz), Z + dz}; bool flip = (dx > 0) == (dz > 0);
    int gm = t == C_WALK ? G_PAVING : t == C_PARK ? G_GRASS : t == C_BEACH ? G_SAND : (di >= 0 && DISTRICTS[di].style == S_ROW ? G_GRASS : G_GRAVEL); float S = 1.f / GROUND_SCALE[gm]; MeshBuilder &m = g.gr[gm]; size_t v0 = m.v.size();
    V3 nn = flip ? cross(q - o, p - o) : cross(p - o, q - o); if (flip) m.tri(o, q, p, shade(cellColor(t, cx, cz, di), (0.62f + 0.25f * faceLight(nn)) * (t == C_BEACH ? 1.3f : 1.1f))); else m.tri(o, p, q, shade(cellColor(t, cx, cz, di), (0.62f + 0.25f * faceLight(nn)) * (t == C_BEACH ? 1.3f : 1.1f)));
    for (size_t v = v0; v < m.v.size(); v++) { m.v[v].u = m.v[v].x * S; m.v[v].v = m.v[v].z * S; }
    V3 e0 = flip ? p : q, e1 = flip ? q : p; float ux = (dx > 0 ? 1 : -1) * 0.7071f, uz = (dz > 0 ? 1 : -1) * 0.7071f;   // seen from the water: e0 on the right
    g.op.quadShaded({e0.x, -3, e0.z}, {e1.x, -3, e1.z}, e1, e0, rgb(150, 145, 135)); g.op.quadShaded({e1.x, -3, e1.z}, {e0.x, -3, e0.z}, e0, e1, rgb(150, 145, 135));
    float s = 0.7071f; V2 n = {ux, uz}, l = {(ux + uz) * s, (uz - ux) * s}, r = {(ux - uz) * s, (uz + ux) * s}; if ((e0.x - e1.x) * l.x + (e0.z - e1.z) * l.z < 0) std::swap(l, r);   // the two ways it can turn, l at the e0 end
    surf(g, {e0.x, e0.z}, {e1.x, e1.z}, n, t == C_BEACH, city::lake(cx * CELL + 4.f, cz * CELL + 4.f), true, true, l, r, e0.y, e1.y);
}
#include "lots.inc"
#include "shore.inc"
// town.cpp's landmarks, poured into this chunk with the city's own materials
static void townInto(Gen &g, int ci, int cj, int step) {
    town::Out o{g.op, g.neon, g.boxes, {}, {}, {}, {}, {}, {}, {}, {}, {}};
    o.park = [&](float x, float z, float h, int type) { g.spawns.push_back({x, z, h, type, hash2((int)(x * 5), (int)(z * 5), 77)}); }; inTown = true;
    o.glow = [&](V3 p, RGB c, float r) { g.glows.push_back({p, c, r}); };
    o.shadow = [&](float x0, float z0, float x1, float z1, float h) { boxShadow(g, x0, z0, x1, z1, h, 0); };
    o.wall = [&](V3 a, V3 b, V3 c, V3 d, RGB col, float w, float h, float lit) { facadeWall(g, 0, a, b, c, d, col, w, h, lit); };
    o.pave = [&](int m, float x0, float z0, float x1, float z1, RGB c, float lift) {
        static const int GM[6] = {G_PAVING, G_GRASS, G_GRAVEL, G_PLANKS, G_SAND, G_ASPHALT}; int gm = GM[m]; float S = 1.f / GROUND_SCALE[gm];
        for (float z = z0; z < z1 - 0.01f;) { float zn = std::min(z1, (floorf(z / CELL + 1e-3f) + 1) * CELL);   // cut on the cell lines, so it lies on the hill
            for (float x = x0; x < x1 - 0.01f;) { float xn = std::min(x1, (floorf(x / CELL + 1e-3f) + 1) * CELL); auto P2 = [&](float a, float b) { return V3{a, height(std::min(a, xn - 0.01f), std::min(b, zn - 0.01f)) + lift, b}; }; V3 a = P2(x, zn), b = P2(xn, zn), c2 = P2(xn, z), d = P2(x, z);
                g.gr[gm].quad(a, b, c2, d, shade(c, (0.82f + 0.25f * faceLight(cross(b - a, c2 - a)) - 0.2f) * 1.1f), 255, x * S, z * S, xn * S, zn * S); x = xn; }
            z = zn; } };
    o.tree = [&](float x, float z, float s) { tree(g, x, z, s); };
    o.palm = [&](float x, float z, float s) { Rng r(hash2((int)x, (int)z, 5)); palm(g, x, z, s, r); };
    o.lamp = [&](float x, float z, float dx, float dz) { lampDir(g, x, z, dx, dz); };
    o.house = [&](float x0, float z0, float x1, float z1, float h, RGB wall, RGB roof, int k) {
        building(g, x0, z0, x1, z1, h, wall, rgb(150, 100, 90), 1, false, -1e9f, false); Box b = g.boxes.back(); g.noRoof.push_back(g.boxes.size() - 1); Rng r(hash2((int)(x0 * 4), (int)(z0 * 4), 77));
        gableRoof(g, b, k < 2, roof, wall, rgb(250, 248, 238), k); Face f = boxFace(b, k); float gy = faceGround(f, 0, f.len), da = f.len - 2.1f; RGB trim = rgb(250, 248, 238);
        fquad(g.op, f, 0.5f, std::min(3.3f, f.len - 2.6f), 0.06f, gy + 0.05f, gy + 2.4f, rgb(235, 232, 222)); fquad(g.op, f, da, da + 1.2f, 0.06f, gy + 1.0f, gy + 3.0f, AWN[r.i(0, 6)]); fbox(g.op, f, da - 0.2f, da + 1.4f, 0, 1.4f, gy - 0.3f, gy + 0.9f, rgb(200, 195, 185));
        if (b.top - gy > 5.5f) bayWindow(g, f, f.len * 0.16f, f.len * 0.84f, gy + 3.2f, b.top - 0.6f, wall, trim, 0.9f);
        fbox(g.op, f, -0.05f, f.len + 0.05f, 0, 0.35f, b.top - 0.25f, b.top + 0.15f, trim); };
    town::build(ci, cj, o, step, TOWN_STEPS); inTown = false;
}
#include "parks.inc"
#include "paint.inc"
#include "alleydress.inc"
static void genChunkPart(Gen &g, int ci, int cj, int part) {
    int c0x = ci * CHUNK / CELL, c0z = cj * CHUNK / CELL, n = CHUNK / CELL;
    // ground
    int r0 = part < GBANDS ? part * GROWS : n, r1 = part < GBANDS ? r0 + GROWS : n;
    for (int cz = c0z + r0; cz < c0z + r1; cz++) for (int cx = c0x; cx < c0x + n; cx++) {
        uint8_t t = C(cx, cz);
        if (t == C_WATER) { if (cut[cz * NC + cx]) shoreCorner(g, cx, cz); continue; }
        float x0 = cx * CELL, z0 = cz * CELL, x1 = x0 + CELL, z1 = z0 + CELL;
        int di = dists[cz * NC + cx];
        V3 a = {x0, cornerH(t, x0 + .01f, z1 - .01f), z1}, b = {x1, cornerH(t, x1 - .01f, z1 - .01f), z1},
           c = {x1, cornerH(t, x1 - .01f, z0 + .01f), z0}, d = {x0, cornerH(t, x0 + .01f, z0 + .01f), z0};
        if (t == C_DRIVE) {   // the road surface lies on top: sink the ground beneath it so no tuft can show through
            auto deep = [&](int vx, int vz) { for (int q = 0; q < 4; q++) { int ix = vx - (q & 1), iz = vz - (q >> 1); if (ix < 0 || iz < 0 || ix >= NC || iz >= NC || C(ix, iz) != C_DRIVE || !(over[iz * NC + ix] & 4)) return 0.f; } return 0.4f; };
            a.y -= deep(cx, cz + 1); b.y -= deep(cx + 1, cz + 1); c.y -= deep(cx + 1, cz); d.y -= deep(cx, cz);
        }
        V3 nn = cross(b - a, c - a);
        bool wild = di >= 0 && DISTRICTS[di].style == S_FOREST; if (t == C_DRIVE) t = wild || (over[cz * NC + cx] & 3) == 2 ? C_PARK : C_WALK;   // under a drive: whatever's beside it
        RGB col = cellColor(t, cx, cz, di);
        int gm = t == C_ROAD || t == C_BRIDGE ? G_ASPHALT : t == C_WALK || t == C_PLAZA ? G_PAVING : t == C_PARK ? G_GRASS
               : t == C_PIER ? G_PLANKS : t == C_BEACH ? G_SAND : (di >= 0 && (DISTRICTS[di].style == S_ROW || DISTRICTS[di].style == S_SPARSE) ? G_GRASS : G_GRAVEL);
        float S = 1.f / GROUND_SCALE[gm];
        g.gr[gm].quad(a, b, c, d, shade(col, (0.82f + 0.25f * faceLight(nn) - 0.2f) * (t == C_BEACH ? 1.3f : 1.1f)), 255, x0 * S, z0 * S, x1 * S, z1 * S);
        // sea walls / pier sides
        const int nx[4] = {cx, cx + 1, cx, cx - 1}, nz[4] = {cz + 1, cz, cz - 1, cz};
        for (int k = 0; k < 4; k++) {
            bool w = nx[k] < 0 || nz[k] < 0 || nx[k] >= NC || nz[k] >= NC || C(nx[k], nz[k]) == C_WATER;
            if (!w) continue;
            if (nx[k] >= 0 && nz[k] >= 0 && nx[k] < NC && nz[k] < NC && cut[nz[k] * NC + nx[k]]) continue;   // the bevel covers this side
            V3 e0 = k == 0 ? a : k == 1 ? b : k == 2 ? c : d, e1 = k == 0 ? b : k == 1 ? c : k == 2 ? d : a;
            RGB wc = t == C_PIER ? rgb(90, 65, 45) : t == C_BRIDGE ? rgb(170, 50, 40) : rgb(150, 145, 135);
            float bot = t == C_BRIDGE ? e0.y - 3.f : -3.f, bot1 = t == C_BRIDGE ? e1.y - 3.f : -3.f;
            g.op.quadShaded(e1, e0, {e0.x, bot, e0.z}, {e1.x, bot1, e1.z}, wc);
            if (t != C_BRIDGE) {   // comic surf: a bold white foam band hugging the wall, then a pale fringe
                static const V2 ND[4] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}}; auto open = [&](int x, int z) { return x < 0 || z < 0 || x >= NC || z >= NC || (C(x, z) == C_WATER && !cut[z * NC + x]); };
                int kn = (k + 1) & 3, kp = (k + 3) & 3; bool capN = open(nx[kn], nz[kn]) && open(nx[k] + (int)ND[kn].x, nz[k] + (int)ND[kn].z);   // each corner belongs to the side before it
                (void)kp; surf(g, {e0.x, e0.z}, {e1.x, e1.z}, ND[k], t == C_BEACH, city::lake(nx[k] * CELL + 4.f, nz[k] * CELL + 4.f), false, capN, ND[k], ND[kn], e0.y, e1.y);
            }
            if (t == C_BRIDGE) { // railing
                g.op.quadShaded({e0.x, e0.y + 1.3f, e0.z}, {e1.x, e1.y + 1.3f, e1.z}, e1, e0, rgb(200, 60, 45));
            } else if (t == C_ROAD || t == C_WALK || t == C_PLAZA) {   // quayside railing: a top rail on posts
                V3 a0 = {e0.x, e0.y + 1.0f, e0.z}, a1 = {e1.x, e1.y + 1.0f, e1.z};
                g.op.quad(a0, a1, {a1.x, a1.y + 0.18f, a1.z}, {a0.x, a0.y + 0.18f, a0.z}, rgb(70, 110, 140));
                for (float u : {0.f, 0.5f}) { V3 m = {lerpf(e0.x, e1.x, u), lerpf(e0.y, e1.y, u), lerpf(e0.z, e1.z, u)};
                    g.op.quad(m, {m.x + (e1.x - e0.x) * 0.02f, m.y, m.z + (e1.z - e0.z) * 0.02f}, {m.x + (e1.x - e0.x) * 0.02f, m.y + 1.1f, m.z + (e1.z - e0.z) * 0.02f}, {m.x, m.y + 1.1f, m.z}, rgb(60, 95, 120)); }
            }
        }
        // street wear: patches, cracks, manholes, drains, oil - breaks up the big flat asphalt the camera stares at
        const bool under = over[cz * NC + cx];   // a drive runs over this cell: it brings its own surface and paint
        if (t == C_ROAD && !under) {
            uint32_t h = hash2(cx, cz, 4242);
            auto flat = [&](float ax, float az, float bx2, float bz2, RGB c, float o) {   // ground-hugging quad, under the paint
                g.op.quad({ax, height(ax, bz2) + o, bz2}, {bx2, height(bx2, bz2) + o, bz2}, {bx2, height(bx2, az) + o, az}, {ax, height(ax, az) + o, az}, c); };
            auto disc = [&](MeshBuilder &mb2, float cx2, float cz2, float r, RGB c, uint8_t al, float o, int seg) {
                auto P = [&](float a, float q) { float X = cx2 + cosf(a) * q, Z = cz2 + sinf(a) * q; return V3{X, height(X, Z) + o, Z}; };
                for (int i = 0; i < seg; i++) { float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; mb2.tri(P(0, 0), P(a1, r), P(a0, r), c, al); }
            };
            float rx = x0 + 1 + (h & 63) / 63.f * 4, rz = z0 + 1 + ((h >> 6) & 63) / 63.f * 4;
            int pick = (h >> 12) % 23;
            if (pick < 2) {                                   // patched asphalt: a darker rectangle with an inked seam
                float w = 2 + ((h >> 17) & 3), d = 1.5f + ((h >> 19) & 3) * 0.6f;
                flat(rx - 0.08f, rz - 0.08f, rx + w + 0.08f, rz + d + 0.08f, rgb(36, 34, 42), 0.035f);
                flat(rx, rz, rx + w, rz + d, rgb(92, 88, 84), 0.045f);
            } else if (pick < 4) {                            // a crack: three jagged ink strokes
                float px = rx, pz = rz;
                for (int k = 0; k < 3; k++) {
                    float nx2 = px + 1.2f + ((h >> (k * 3)) & 7) * 0.15f, nz2 = pz + (((h >> (k * 3 + 9)) & 7) - 3.5f) * 0.3f;
                    V3 a0 = {px, height(px, pz) + 0.045f, pz}, a1 = {nx2, height(nx2, nz2) + 0.045f, nz2};
                    V3 d0 = norm(v3(-(a1.z - a0.z), 0, a1.x - a0.x)) * 0.07f;
                    g.op.quad(a0 - d0, a1 - d0, a1 + d0, a0 + d0, rgb(30, 28, 36));
                    px = nx2; pz = nz2;
                }
            } else if (pick == 4) {                           // manhole: ink ring, iron lid, a bar across it
                disc(g.op, rx + 1, rz + 1, 0.95f, rgb(22, 18, 28), 255, 0.04f, 10);
                disc(g.op, rx + 1, rz + 1, 0.8f, rgb(92, 88, 96), 255, 0.05f, 10);
                flat(rx + 0.3f, rz + 0.93f, rx + 1.7f, rz + 1.07f, rgb(60, 56, 64), 0.06f);
            } else if (pick < 7) {                            // oil drip: a soft dark blot (blended, shadow pass)
                for (int k = 0; k < 4; k++) disc(g.sh, rx + 1.2f + ((h >> (18 + k * 2)) & 3) * 0.35f, rz + 1.0f + ((h >> (19 + k)) & 3) * 0.3f, k ? 0.16f + 0.07f * k : 0.42f, rgb(8, 6, 14), 46, 0.12f, 6);   // drips, not a puddle
            }
            // kerb: a pale kerbstone band with an ink line on the road side, wherever the road meets the pavement
            {
                auto walkish = [&](int ix, int iz) { if (ix < 0 || iz < 0 || ix >= NC || iz >= NC) return false; uint8_t q = C(ix, iz); return q == C_WALK || q == C_PLAZA; };
                RGB kerb = rgb(206, 198, 178), ink = rgb(22, 18, 28);
                const float K = 0.38f, I = 0.12f;
                if (walkish(cx, cz - 1)) { flat(x0, z0, x1, z0 + K, kerb, 0.06f); flat(x0, z0 + K, x1, z0 + K + I, ink, 0.06f); }
                if (walkish(cx, cz + 1)) { flat(x0, z1 - K, x1, z1, kerb, 0.06f); flat(x0, z1 - K - I, x1, z1 - K, ink, 0.06f); }
                if (walkish(cx - 1, cz)) { flat(x0, z0, x0 + K, z1, kerb, 0.06f); flat(x0 + K, z0, x0 + K + I, z1, ink, 0.06f); }
                if (walkish(cx + 1, cz)) { flat(x1 - K, z0, x1, z1, kerb, 0.06f); flat(x1 - K - I, z0, x1 - K, z1, ink, 0.06f); }
            }
            // storm drain on the gutter, against the kerb
            if ((h >> 24) % 7 == 0) {
                bool wN = cz > 0 && C(cx, cz - 1) == C_WALK, wS = cz + 1 < NC && C(cx, cz + 1) == C_WALK;
                bool wW = cx > 0 && C(cx - 1, cz) == C_WALK, wE = cx + 1 < NC && C(cx + 1, cz) == C_WALK;
                float gx = x0 + 3, gz = z0 + 3;
                if (wN || wS) { float zz = wN ? z0 : z1 - 0.7f; flat(gx, zz, gx + 1.6f, zz + 0.7f, rgb(22, 18, 28), 0.05f);
                                for (int k = 0; k < 4; k++) flat(gx + 0.15f + k * 0.37f, zz + 0.12f, gx + 0.32f + k * 0.37f, zz + 0.58f, rgb(80, 78, 86), 0.06f); }
                else if (wW || wE) { float xx = wW ? x0 : x1 - 0.7f; flat(xx, gz, xx + 0.7f, gz + 1.6f, rgb(22, 18, 28), 0.05f);
                                     for (int k = 0; k < 4; k++) flat(xx + 0.12f, gz + 0.15f + k * 0.37f, xx + 0.58f, gz + 0.32f + k * 0.37f, rgb(80, 78, 86), 0.06f); }
            }
        }
        if (t == C_ROAD && !under) {   // where the tyres run: two dark tracks a lane
            int lx = (int)x0 % BLOCK, lz = (int)z0 % BLOCK; bool vr = lx < 16, hr = lz < 16; auto track = [&](float ax, float az, float bx2, float bz2, uint8_t al) { g.sh.quad({ax, height(ax, bz2) + 0.05f, bz2}, {bx2, height(bx2, bz2) + 0.05f, bz2}, {bx2, height(bx2, az) + 0.05f, az}, {ax, height(ax, az) + 0.05f, az}, rgb(26, 22, 20), al); };
            if (vr != hr) for (float q : {2.5f, 5.3f}) { if (vr) track(x0 + q - 0.45f, z0, x0 + q + 0.45f, z1, 24); else track(x0, z0 + q - 0.45f, x1, z0 + q + 0.45f, 24); }
        }
        // road markings
        if (t == C_ROAD && !under) {
            int lx = (int)x0 % BLOCK, lz = (int)z0 % BLOCK;
            bool vr = lx < 16, hr = lz < 16;
            RGB yl = rgb(226, 176, 62), wh = rgb(226, 221, 206);
            if (vr && !hr && lx == 0 && lz >= 24 && lz < 88) { markQuad(g, x1 - 0.34f, z0, x1 - 0.12f, z1, yl); markQuad(g, x1 + 0.12f, z0, x1 + 0.34f, z1, yl); }
            if (hr && !vr && lz == 0 && lx >= 24 && lx < 88) { markQuad(g, x0, z1 - 0.34f, x1, z1 - 0.12f, yl); markQuad(g, x0, z1 + 0.12f, x1, z1 + 0.34f, yl); }
            if (vr && !hr && (lz == 16 || lz == 88) && lx == 0)
                for (int s = 0; s < 6; s++) markQuad(g, x0 + 1 + s * 2.4f, z0 + 2, x0 + 2.2f + s * 2.4f, z0 + 6.5f, zebra((int)x0 / BLOCK, ((int)z0 + 40) / BLOCK, 0, s, wh));
            if (hr && !vr && (lx == 16 || lx == 88) && lz == 0)
                for (int s = 0; s < 6; s++) markQuad(g, x0 + 2, z0 + 1 + s * 2.4f, x0 + 6.5f, z0 + 2.2f + s * 2.4f, zebra(((int)x0 + 40) / BLOCK, (int)z0 / BLOCK, 0, s, wh));
        }
        if (under || lawn(x0 + 4, z0 + 4)) {}
        else if (t == C_PARK && (wild || di == 5 || z0 > 47 * 96)) {
            float dens = di == 0 ? 0.4f : z0 > 47 * 96 ? 0.3f : di >= NTURF ? 0.1f : 0.24f;
            if (g.r.f() < dens) tree(g, x0 + g.r.r(1.5f, 6.5f), z0 + g.r.r(1.5f, 6.5f), g.r.r(0.9f, 1.5f));
        } else if (t == C_PARK && g.r.f() < 0.12f) tree(g, x0 + 4, z0 + 4, g.r.r(0.9f, 1.3f));
        if (!under && gm == G_GRASS && t != C_ROAD) { uint32_t gh = hash2(cx, cz, 8080); if (townOK(x0 + 4, z0 + 4)) turf(g, x0, z0, gh, col); if (t == C_PARK && gh % 11 == 0 && !lawn(x0 + 4, z0 + 4)) bush(g, x0 + 1.5f + (gh >> 8 & 3), z0 + 1.5f + (gh >> 10 & 3), 1.0f + (gh >> 12 & 3) * 0.15f, gh >> 4); }
        if (t == C_PLAZA && !under && ((cx + cz) % 5 == 0) && !reserved(x0 + 4, z0 + 4)) tree(g, x0 + 4, z0 + 4, 0.9f);
        // cable car tracks on two north-south streets (Nob Knoll -> Lantern -> downtown)
        if (t == C_ROAD && (int)x0 % BLOCK < 16 && cx * CELL / BLOCK == 29 && z0 > 900 && z0 < 1500) {
            for (float lc : {4.f, 12.f}) {
                float lx = 29 * BLOCK + lc;
                if (lx < x0 || lx >= x1) continue;
                auto strip = [&](float a, float b, float o, RGB c) {
                    g.op.quad({a, height(a, z1) + o, z1}, {b, height(b, z1) + o, z1}, {b, height(b, z0) + o, z0}, {a, height(a, z0) + o, z0}, c); };
                strip(lx - 1.05f, lx - 0.7f, 0.1f, rgb(205, 205, 215));
                strip(lx + 0.7f, lx + 1.05f, 0.1f, rgb(205, 205, 215));
            }
        }
        // waterfront palms on sidewalks within a couple of cells of the bay
        if (t == C_WALK && !under && di != 0 && ((cx * 7 + cz * 3) % 5) == 0) {
            bool shore = false;
            for (int dz = -2; dz <= 2 && !shore; dz++) for (int dx = -2; dx <= 2; dx++) {
                int ix = cx + dx, iz = cz + dz;
                if (ix < 0 || iz < 0 || ix >= NC || iz >= NC || C(ix, iz) == C_WATER) { shore = true; break; }
            }
            if (shore) { Rng pr2(hash2(cx, cz, 515)); palm(g, x0 + 4, z0 + 4, pr2.r(0.9f, 1.15f), pr2); }
        }
        if (t == C_BEACH && (hash2(cx, cz, 519) % 7) == 0 && (hash2(cx, cz, 516) % 11) != 0) beachProp(g, x0 + 4, z0 + 4, hash2(cx, cz, 520));
        // San Ferro's steepest sidewalks are stairs: step nosings across the walk
        if (t == C_WALK) {
            float hx = fabsf(gridH(x1, z0 + 4) - gridH(x0, z0 + 4)), hz = fabsf(gridH(x0 + 4, z1) - gridH(x0 + 4, z0));
            if (std::max(hx, hz) > 2.2f) {
                bool alongZ = hz > hx;
                for (int k = 1; k < 8; k++) {
                    float u = k / 8.f;
                    if (alongZ) markQuad(g, x0 + 0.3f, z0 + u * 8 - 0.18f, x1 - 0.3f, z0 + u * 8 + 0.18f, rgb(120, 115, 108));
                    else markQuad(g, x0 + u * 8 - 0.18f, z0 + 0.3f, x0 + u * 8 + 0.18f, z1 - 0.3f, rgb(120, 115, 108));
                }
            }
        }
        if (t == C_BEACH && (hash2(cx, cz, 516) % 11) == 0) { Rng pr2(hash2(cx, cz, 517)); palm(g, x0 + 4, z0 + 4, pr2.r(0.9f, 1.2f), pr2); }
        // piers: bollards along the water edges, lamps, crates and barrels
        if (t == C_PIER) {
            const int ex[4] = {cx, cx + 1, cx, cx - 1}, ez[4] = {cz + 1, cz, cz - 1, cz};
            bool edge = false;
            for (int k = 0; k < 4; k++) {
                if (ex[k] < 0 || ez[k] < 0 || ex[k] >= NC || ez[k] >= NC || C(ex[k], ez[k]) != C_WATER) continue;
                edge = true;
                if (((cx + cz) & 1) == 0) bollard(g, k == 1 ? x1 - 0.7f : k == 3 ? x0 + 0.7f : x0 + 4, k == 0 ? z1 - 0.7f : k == 2 ? z0 + 0.7f : z0 + 4);
            }
            if (C(cx - 1, cz) == C_WATER && cz % 4 == 0) lampDir(g, x0 + 1.0f, z0 + 4, 1, 0);
            uint32_t ph = hash2(cx, cz, 518);
            if (!edge && ph % 7 == 0 && !act::clearZone(x0 + 4, z0 + 4)) { Rng cr(ph); crates(g, x0 + 2.5f, z0 + 3.f, cr); }
        }
    }
    if (part == P_ROOMS) {
    driveMesh(g, ci, cj);
    // robbable store rooms whose door is in this chunk
    for (int i = 0; i < rob::layoutCount(); i++) {
        const rob::Layout &L = rob::layout(i);
        if (L.x >= ci * CHUNK && L.x < (ci + 1) * CHUNK && L.z >= cj * CHUNK && L.z < (cj + 1) * CHUNK) storeInterior(g, L);
    }
    forecourts(g, ci * CHUNK, cj * CHUNK, CHUNK); driveNames(g, ci * CHUNK, cj * CHUNK, CHUNK);
    for (int i = 0; i < gangs::hideoutCount(); i++) {   // gang hideouts
        const rob::Layout &L = gangs::hideout(i);
        if (L.x >= ci * CHUNK && L.x < (ci + 1) * CHUNK && L.z >= cj * CHUNK && L.z < (cj + 1) * CHUNK) hideoutInterior(g, L);
    }
    }
    // blocks whose centre is in this chunk
    for (int bz = cj * 2; bz < cj * 2 + 2; bz++) for (int bx = ci * 2; bx < ci * 2 + 2; bx++) {
        const int slice = part - P_BLOCK0 - ((bz - cj * 2) * 2 + (bx - ci * 2)) * BSL; if (slice < 0 || slice >= BSL) continue;   // each block in four goes: buildings, the gaps between, what's on them, what's in the street
        if (slice == 0) { g.blkFirst = g.boxes.size(); lotBuildings(g, bx, bz); continue; }
        if (slice == 1) { const size_t firstBox = g.blkFirst; fillSlivers(g, bx, bz, firstBox);
        lotLitter(g, bx, bz, firstBox);
        g.blkLast = g.boxes.size();
        {
            int dd = districtAt(bx * BLOCK + 56, bz * BLOCK + 56);
            Rng dr(hash2(bx, bz, 7171)); Rng keep = g.r; g.r = dr;
            size_t last = g.boxes.size();
            for (size_t k = firstBox; k < last; k++) {
                Box b = g.boxes[k];
                float hgt = b.top - groundMax(b.x0, b.z0, b.x1, b.z1);
                if (hgt < 6) continue;
                bool neonish = dd == 10 || dd == 6 || dd == 12 || dd == 8;
                if (neonish && g.r.f() < 0.55f) neonSign(g, b, dd);
            }
            g.r = keep;
        }
        continue; }
        if (slice == 4) { nooks(g, bx, bz); continue; } if (slice == 5) { parkLife(g, bx, bz); continue; } if (slice == 6) { alleyDress(g, bx, bz); stripDress(g, bx, bz); continue; }
        const size_t firstBox = g.blkFirst, lastBuilt = g.blkLast;
        if (slice == 2) { int sd = districtAt(bx * BLOCK + 56, bz * BLOCK + 56); roofSigns(g, firstBox, lastBuilt, sd); dressBlock(g, bx, bz, firstBox, lastBuilt); wallSigns(g, firstBox, lastBuilt, sd); roadsideBoard(g, bx * BLOCK, bz * BLOCK, BLOCK, hash2(bx, bz, 8118)); continue; }
        float lxp = bx * BLOCK + 20, lzp = bz * BLOCK + 20;
        if (cellAt(lxp, lzp) == C_WALK) lamp(g, lxp, lzp);
        streetProps(g, bx, bz); backyards(g, bx, bz, firstBox);
        streetPaint(g, bx, bz);
        if (signalized(bx, bz)) { junctionNames(g, bx, bz);
            float cx = bx * BLOCK + 8.f, cz = bz * BLOCK + 8.f;
            for (int k = 0; k < 4; k++) {
                float x = cx + ((k & 1) ? 10.5f : -10.5f), z = cz + ((k & 2) ? 10.5f : -10.5f);
                if (cellAt(x, z) != C_WALK) continue;
                float y = height(x, z);
                bool ns = k == 0 || k == 3; float hx = ns ? 0.40f : 0.24f, hz = ns ? 0.24f : 0.40f;   // the head faces the two streams it stops
                g.op.box(x - 0.13f, y, z - 0.13f, x + 0.13f, y + 4.5f, z + 0.13f, rgb(58, 70, 62)); g.op.box(x - 0.26f, y, z - 0.26f, x + 0.26f, y + 0.5f, z + 0.26f, rgb(48, 58, 52));
                g.op.box(x - hx, y + 4.4f, z - hz, x + hx, y + 6.2f, z + hz, rgb(40, 40, 42)); { float bx2 = ns ? 0.52f : 0.05f, bz2 = ns ? 0.05f : 0.52f; g.op.box(x - bx2, y + 4.3f, z - bz2, x + bx2, y + 6.3f, z + bz2, rgb(232, 178, 40)); }   // yellow backplate
                static const RGB OFF[3] = {{92, 26, 22}, {96, 70, 20}, {20, 74, 36}};
                for (int l = 0; l < 3; l++) for (int sd = -1; sd <= 1; sd += 2) { float ly = y + 5.86f - l * 0.56f, d = 0.25f * sd, e = d + 0.03f * sd, r = 0.19f, w0 = std::min(d, e), w1 = std::max(d, e);
                    if (ns) { g.op.box(x - r, ly - r, z + w0, x + r, ly + r, z + w1, OFF[l]); float v0 = sd > 0 ? d : d - 0.24f; g.op.box(x - 0.25f, ly + 0.2f, z + v0, x + 0.25f, ly + 0.245f, z + v0 + 0.24f, rgb(28, 28, 30)); }
                    else { g.op.box(x + w0, ly - r, z - r, x + w1, ly + r, z + r, OFF[l]); float v0 = sd > 0 ? d : d - 0.24f; g.op.box(x + v0, ly + 0.2f, z - 0.25f, x + v0 + 0.24f, ly + 0.245f, z + 0.25f, rgb(28, 28, 30)); } }
                g.boxes.push_back({x - 0.3f, z - 0.3f, x + 0.3f, z + 0.3f, y + 5.f});
            }
        }
        {   // pickups: a few per district, always in the same spots
            uint32_t ph = hash2(bx, bz, 909);
            if (ph % 100 < 5) {
                float x = bx * BLOCK + 60.f, z = bz * BLOCK + 20.f;
                if (cellAt(x, z) == C_WALK) {
                    int types[] = {1, 1, 2, 3, 9, 9};
                    g.pickups.push_back({x, z, 0, types[(ph >> 8) % 6], ph | 1});
                }
            }
        }
        // parked cars along the curbs
        Rng pr(hash2(bx, bz, 555));
        int di = districtAt(bx * BLOCK + 48, bz * BLOCK + 48);
        for (int k = 0; k < 8; k++) {
            if (pr.f() > 0.55f) continue;
            bool vert = pr.f() < 0.5f, far = pr.f() < 0.5f;
            float along = pr.r(28, 84), curb = far ? 14.45f : 1.55f;
            // right-hand traffic: west curb faces south, east curb north, south curb east, north curb west
            float x = vert ? bx * BLOCK + curb : bx * BLOCK + along, z = vert ? bz * BLOCK + along : bz * BLOCK + curb;
            float heading = vert ? (far ? PI : 0.f) : (far ? PI / 2 : -PI / 2);
            if (cellAt(x, z) != C_ROAD) continue;
            static const int PT[8] = {0, 1, 2, 3, 7, 8, 0, 7};
            int type = pr.f() < 0.45f && di >= 0 ? DISTRICTS[di].carBias : PT[pr.next() % 8]; { const uint32_t q = hash2((int)(x * 3), (int)(z * 3), 41); if (const int l = localCar(di, (q & 1023) / 1024.f, true)) type = l; }
            if (pr.f() < 0.05f) type = 4;
            g.spawns.push_back({x, z, heading, type, pr.next()});
        }
        if (cellAt(bx * BLOCK + 56, bz * BLOCK + 56) == C_PLAZA && !reserved(bx * BLOCK + 56, bz * BLOCK + 56) && !creekBank(bx * BLOCK + 56, bz * BLOCK + 56)
            && !rob::blocksLot(bx * BLOCK + 46, bz * BLOCK + 46, bx * BLOCK + 66, bz * BLOCK + 66) && !gangs::blocksLot(bx * BLOCK + 46, bz * BLOCK + 46, bx * BLOCK + 66, bz * BLOCK + 66))
            fountain(g, bx * BLOCK + 56, bz * BLOCK + 56);
        if (di == 6) {   // Mission: papel picado strung across the street
            Rng fr(hash2(bx, bz, 6060));
            if (fr.f() < 0.5f) { float z = bz * BLOCK + fr.r(30, 80); if (cellAt(bx * BLOCK + 8, z) == C_ROAD) flagString(g, {bx * BLOCK - 2.5f, z}, {bx * BLOCK + 18.5f, z}, 9); }
            if (fr.f() < 0.4f) { float x = bx * BLOCK + fr.r(30, 80); if (cellAt(x, bz * BLOCK + 8) == C_ROAD) flagString(g, {x, bz * BLOCK - 2.5f}, {x, bz * BLOCK + 18.5f}, 9); }
        }
        // Lantern District: lantern strings across streets (pr draws kept as before)
        if (di == 10 && pr.f() < 0.6f) {
            float z = bz * BLOCK + pr.r(30, 80);
            if (cellAt(bx * BLOCK + 8, z) == C_ROAD) lanternString(g, {bx * BLOCK - 2.5f, z}, {bx * BLOCK + 18.5f, z}, 5);
        }
        if (di == 10) {
            Rng lr(hash2(bx, bz, 1010));
            if (lr.f() < 0.35f) {
                float x = bx * BLOCK + lr.r(30, 80);
                if (cellAt(x, bz * BLOCK + 8) == C_ROAD) lanternString(g, {x, bz * BLOCK - 2.5f}, {x, bz * BLOCK + 18.5f}, 5);
            }
        }
    }
    if (part >= P_TOWN) { townInto(g, ci, cj, part - P_TOWN); return; }
    if (part != P_LANDMARKS) return;
    // landmarks
    auto inChunk = [&](float x, float z) { return x >= ci * CHUNK && x < (ci + 1) * CHUNK && z >= cj * CHUNK && z < (cj + 1) * CHUNK; };
    for (int gb : {30, 31, 32}) {   // the Lantern District gates
        float gx = gb * BLOCK, gz = 13 * BLOCK + 50;
        if (inChunk(gx + 8, gz) && cellAt(gx + 8, gz) == C_ROAD && cellAt(gx - 4, gz) == C_WALK && cellAt(gx + 20, gz) == C_WALK) dragonGate(g, gx, gx + 16, gz);
    }
    {   // Ferro Creek: barriers at the dead-end bridge-out streets, leaving the ramp lane open
        for (int gb : {CRK_GAP_A, CRK_GAP_B}) {
            float x0 = gb * BLOCK, z = gb == CRK_GAP_A ? CRK_Z0 - 1.6f : CRK_Z1 + 1.6f;
            if (!inChunk(x0 + 8, z)) continue;
            float y = height(x0 + 8, z - (gb == CRK_GAP_A ? 2 : -2));
            for (float a : {0.5f, 3.f, 12.5f}) {
                g.op.box(x0 + a, y, z - 0.5f, x0 + a + 2.4f, y + 1.0f, z + 0.5f, rgb(235, 235, 230));
                g.op.box(x0 + a, y + 0.55f, z - 0.52f, x0 + a + 2.4f, y + 0.8f, z + 0.52f, rgb(230, 60, 40));
                g.boxes.push_back({x0 + a, z - 0.5f, x0 + a + 2.4f, z + 0.5f, y + 1.0f});
            }
            for (float a : {-1.0f, 17.0f}) {   // BRIDGE OUT boards on the kerbs
                g.op.box(a + x0 - 0.1f, y, z - 0.1f, a + x0 + 0.1f, y + 2.6f, z + 0.1f, rgb(60, 60, 66), false);
                g.op.box(a + x0 - 1.0f, y + 1.6f, z - 0.12f, a + x0 + 1.0f, y + 2.6f, z + 0.12f, rgb(250, 190, 30));
            }
        }
    }
    shoreLandmarks(g, ci, cj, inChunk);
    {   // the Signal Hill steps: a long public stair down the hill's south face, lamp posts beside it
        float sx = SIGX, z0s = SIGZ + 16, z1s; for (auto &t : town::sites()) if (t.kind == town::NOZZLE) { sx = t.x; z0s = t.z1 + 1; } z1s = z0s;
        for (float zz = z0s + 4; zz < z0s + 160; zz += 4) { if (cellAt(sx, zz) == C_ROAD) break; z1s = zz; }
        for (float zz = z0s; zz < z1s; zz += 1.2f) {
            if (!inChunk(sx, zz)) continue;
            float ya = height(sx, zz), yb = height(sx, zz + 1.2f), top = std::max(ya, yb) + 0.12f, lo = std::min(ya, yb) - 0.2f;
            g.op.quad({sx - 1.8f, top, zz + 1.2f}, {sx + 1.8f, top, zz + 1.2f}, {sx + 1.8f, top, zz}, {sx - 1.8f, top, zz}, rgb(196, 188, 176));
            g.op.quad({sx - 1.8f, lo, zz + 1.2f}, {sx + 1.8f, lo, zz + 1.2f}, {sx + 1.8f, top, zz + 1.2f}, {sx - 1.8f, top, zz + 1.2f}, rgb(150, 142, 132));
            for (int s2 = -1; s2 <= 1; s2 += 2) g.op.quad({sx + s2 * 1.85f, lo, zz}, {sx + s2 * 1.85f, lo, zz + 1.2f}, {sx + s2 * 1.85f, top + 0.5f, zz + 1.2f}, {sx + s2 * 1.85f, top + 0.5f, zz}, rgb(120, 140, 90));
            if (fmodf(zz - z0s, 24.f) < 1.2f) lampDir(g, sx + 2.6f, zz + 0.6f, -1, 0);
        }
    }
}
// sort one mesh's triangles into the chunk's tiles (by centroid), growing the tile boxes; off[t]..off[t+1] = tile t
static VtxVec sortBuf;
// with fine: each tile's crumbs (nothing over 60 cm across, and not lettering, which is marked with alpha 254) go last, so a distant tile can be drawn without them
static std::vector<uint8_t> sortKey; static int sortCnt[NT * 2 + 1];
static const int SORT_SLICE = 5000;   // triangles a step
static bool tileKeys(MeshBuilder &m, int ci, int cj, int *off, float (*tb)[6], int *fine, size_t &pos) {   // first half: who goes where
    auto &key = sortKey; int ntri = (int)m.v.size() / 3, *cnt = sortCnt; if (!pos) { memset(sortCnt, 0, sizeof sortCnt); key.resize(ntri); }
    const int to = std::min(ntri, (int)pos + SORT_SLICE);
    float bx = ci * CHUNK, bz = cj * CHUNK, ts = CHUNK / (float)TG;
    for (int i = (int)pos; i < to; i++) {
        const Vtx *v = &m.v[i * 3];
        float cx = (v[0].x + v[1].x + v[2].x) * (1 / 3.f), cz = (v[0].z + v[1].z + v[2].z) * (1 / 3.f);
        int tx = (int)((cx - bx) / ts), tz = (int)((cz - bz) / ts);
        tx = tx < 0 ? 0 : tx >= TG ? TG - 1 : tx; tz = tz < 0 ? 0 : tz >= TG ? TG - 1 : tz;
        int t = tz * TG + tx, c = t * 2; if (fine && v[0].a != 254) { auto d2 = [&](int p, int q) { float x = v[p].x - v[q].x, y = v[p].y - v[q].y, z = v[p].z - v[q].z; return x * x + y * y + z * z; }; if (d2(0, 1) < 0.36f && d2(1, 2) < 0.36f && d2(2, 0) < 0.36f) c++; }
        key[i] = (uint8_t)c; cnt[c + 1]++;
        float *b = tb[t];
        for (int k = 0; k < 3; k++) {
            b[0] = std::min(b[0], v[k].x); b[1] = std::min(b[1], v[k].y); b[2] = std::min(b[2], v[k].z);
            b[3] = std::max(b[3], v[k].x); b[4] = std::max(b[4], v[k].y); b[5] = std::max(b[5], v[k].z);
        }
    }
    pos = to; if (to < ntri) return false; pos = 0;
    for (int t = 0; t < NT * 2; t++) cnt[t + 1] += cnt[t];
    for (int t = 0; t <= NT; t++) { off[t] = cnt[t * 2] * 3; if (fine && t < NT) fine[t] = cnt[t * 2 + 1] * 3; }
    return true;
}
typedef std::vector<LeanVtx, RawAlloc<LeanVtx>> LeanVec; static LeanVec leanBufs[3];   // solid, neon, ink
static bool tileMove(MeshBuilder &m, bool lean, LeanVec &leanBuf, size_t &pos) {   // second half: go there (dropping what the untextured ones don't need on the way)
    const int ntri = (int)m.v.size() / 3, to = std::min(ntri, (int)pos + SORT_SLICE); if (!pos) { if (lean) leanBuf.resize(m.v.size()); else sortBuf.resize(m.v.size()); }
    if (lean) { for (int i = (int)pos; i < to; i++) { LeanVtx *d = &leanBuf[sortCnt[sortKey[i]]++ * 3]; const Vtx *v = &m.v[i * 3]; for (int k = 0; k < 3; k++) { d[k].x = v[k].x; d[k].y = v[k].y; d[k].z = v[k].z; memcpy(&d[k].r, &v[k].r, 4); } } pos = to; if (to < ntri) return false; pos = 0; return true; }
    for (int i = (int)pos; i < to; i++) { int d = sortCnt[sortKey[i]]++ * 3; sortBuf[d] = m.v[i * 3]; sortBuf[d + 1] = m.v[i * 3 + 1]; sortBuf[d + 2] = m.v[i * 3 + 2]; }
    pos = to; if (to < ntri) return false; pos = 0; m.v.swap(sortBuf); return true;
}
static bool hashOn = false; static uint64_t meshSum = 0;   // test builds: is it still the same city, to the last corner?
static uint64_t fnv(const void *d, size_t n, uint64_t h) { const uint8_t *p = (const uint8_t *)d; for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ull; } return h; }
// ---- streaming job: one chunk at a time, advanced a few parts per frame under a time budget
static Gen genG;
static int jobI = -1, jobJ = -1, jobStep = 0, jobSub = 0; static size_t jobPos = 0;   // finishing a mesh is itself cut into slices, so no single step is long enough to feel
static const int STEP_SORT = NPARTS, STEP_FILE = NPARTS + NMESH, STEP_UPLOAD = STEP_FILE + 1, STEP_DONE = STEP_UPLOAD + NMESH;   // everything before STEP_UPLOAD is sums, and anybody can do it; the rest talks to the graphics chip
static void freeChunk(Chunk &c);
void dropLids(MeshBuilder &m) { auto &v = m.v; size_t w = 0; for (size_t i = 0; i + 2 < v.size(); i += 3) { V3 a = {v[i + 1].x - v[i].x, v[i + 1].y - v[i].y, v[i + 1].z - v[i].z}, b = {v[i + 2].x - v[i].x, v[i + 2].y - v[i].y, v[i + 2].z - v[i].z}, n = cross(a, b); if (n.y > 0 && n.y * n.y > 0.72f * dot(n, n)) continue; if (w != i) { v[w] = v[i]; v[w + 1] = v[i + 1]; v[w + 2] = v[i + 2]; } w += 3; } v.resize(w); }
static void takeBack();
static void dropJob() {   // abandon a half-built chunk (frees any meshes it already uploaded)
    if (jobI < 0) return; takeBack();
    freeChunk(chunks[jobJ * NCH + jobI]);
    jobI = jobJ = -1;
}
static void jobBegin(int i, int j) {
    dropJob();
    Gen &g = genG; ::town::Art::city0 = &genG; ::town::Art::city1 = &genG + 1;
    for (int k = 0; k < NMESH; k++) g.slot(k)->clear();
    g.boxes.clear(); g.glows.clear(); g.spills.clear(); g.cast.clear(); g.clips.clear(); g.clip = -1; g.spawns.clear(); g.pickups.clear(); g.noRoof.clear(); g.signOn.clear();
    g.r = Rng(hash2(i, j, 4242));
    Chunk &ch = chunks[j * NCH + i];
    for (int t = 0; t < NT; t++) { float *b = ch.tbox[t]; b[0] = b[1] = b[2] = 1e30f; b[3] = b[4] = b[5] = -1e30f; }
    jobI = i; jobJ = j; jobStep = 0; jobSub = 0; jobPos = 0;
}
// Chinatown Wars' palette: big surfaces go dusty and warm, and only the small things (signs, awnings, doors) keep their colour
static void weather_(MeshBuilder &m, bool ground, size_t from, size_t to, float dust) {
    uint32_t lastIn = 0, lastOut = 0; float lastBig = -1;   // neighbouring corners nearly always share a colour: only work it out when it changes
    for (size_t i = from; i + 2 < m.v.size() && i < to; i += 3) {
        Vtx *v = &m.v[i]; float big = 1;
        if (!ground) { V3 a = {v[1].x - v[0].x, v[1].y - v[0].y, v[1].z - v[0].z}, b = {v[2].x - v[0].x, v[2].y - v[0].y, v[2].z - v[0].z}, n = cross(a, b); float q = n.x * n.x + n.y * n.y + n.z * n.z; big = (q <= 9.f ? 0 : q >= 961.f ? 1 : (0.5f * sqrtf(q) - 1.5f) / 14.f) * dust; }
        for (int k = 0; k < 3; k++) {
            uint32_t in; memcpy(&in, &v[k].r, 4); if (in == lastIn && big == lastBig) { memcpy(&v[k].r, &lastOut, 4); continue; }
            float r = v[k].r, g = v[k].g, bl = v[k].b, L = 0.3f * r + 0.59f * g + 0.11f * bl, s = lerpf(0.86f, 0.46f, big), d = lerpf(1.f, 0.93f, big);
            r = (L + (r - L) * s) * d; g = (L + (g - L) * s) * d * lerpf(1.f, 0.975f, big); bl = (L + (bl - L) * s) * d * lerpf(1.f, 0.875f, big);
            v[k].r = (uint8_t)clampf(r, 0, 255); v[k].g = (uint8_t)clampf(g, 0, 255); v[k].b = (uint8_t)clampf(bl, 0, 255);
            lastIn = in; lastBig = big; memcpy(&lastOut, &v[k].r, 4);
        }
    }
}
static int visList[NCH * NCH], nVis;
static float sunMax = 0; static const bool stepLog = getenv("SF_SPIKE") != 0;   // test harness: which slice of the streaming takes longest
#include "sunlight.inc"
// advance the job by one step; returns true when the chunk is loaded
static const bool blockLog = getenv("SF_BLOCKS") != 0;
static bool jobStepRun();
static float stepMax[STEP_DONE + 1], stepSum[STEP_DONE + 1];
static bool jobStepOnce() {
    if (!stepLog) return jobStepRun();
    const int st = jobStep; const double t = plat_time(); const bool r = jobStepRun(); const float ms = (float)(plat_time() - t) * 1000; stepMax[st] = std::max(stepMax[st], ms); stepSum[st] += ms; return r;
}
void spikeReset() { memset(stepMax, 0, sizeof stepMax); memset(stepSum, 0, sizeof stepSum); sunMax = 0; }
void spikeReport() { int o[STEP_DONE]; for (int i = 0; i < STEP_DONE; i++) o[i] = i; std::sort(o, o + STEP_DONE, [](int a, int b) { return stepMax[a] > stepMax[b]; }); for (int i = 0; i < 12; i++) printf("SPIKE step %s%d max %.2fms total %.1fms\n", o[i] < NPARTS ? "part " : "upload ", o[i] < NPARTS ? o[i] : o[i] - NPARTS, stepMax[o[i]], stepSum[o[i]]); printf("SPIKE sun rebuild max %.2fms\n", sunMax); }
static bool jobStepRun() {
    Gen &g = genG; Chunk &ch = chunks[jobJ * NCH + jobI]; auto isLean = [](int k) { return k == 0 || k == 8 || k == SGN + 2; }; auto leanOf = [](int k) -> LeanVec & { return leanBufs[k == 0 ? 0 : k == 8 ? 1 : 2]; };   // the untextured ones carry no texture coordinates
    if (jobStep < NPARTS) genChunkPart(g, jobI, jobJ, jobStep);
    else if (jobStep < STEP_FILE) {
        const int k = jobStep - STEP_SORT; MeshBuilder *mb = g.slot(k); const bool lean = isLean(k);
        if (jobSub == 0 && k == SGN + 2) dropLids(*mb);   // outlines are hulls turned inside out: the lids face the camera, so they never draw. Leave them out
        if (jobSub == 0) { const bool front = (k > 0 && k < 4) || k == SGN + 3 || k == SGN + 4; if (k == 0 || front || (k > 8 && k < SGN)) { weather_(*mb, k > 8 && k < SGN, jobPos, jobPos + 9000, front ? 0.55f : 1.f); jobPos += 9000; if (jobPos < mb->v.size()) return false; } jobSub = 1; jobPos = 0; if (mb->v.size() > 6000) return false; }
        if (jobSub == 1) { if (!tileKeys(*mb, jobI, jobJ, ch.toff[k], ch.tbox, k == 0 ? ch.fine : k == SGN + 2 ? ch.fineInk : 0, jobPos)) return false; jobSub = 2; if (mb->v.size() > 6000) return false; }
        if (jobSub == 2) { if (!tileMove(*mb, lean, leanOf(k), jobPos)) return false; jobSub = 0; }
    } else if (jobStep == STEP_FILE) {   // where everything stands, for bumping into and for casting shadows
        float *cb = ch.cbox; cb[0] = cb[1] = cb[2] = 1e30f; cb[3] = cb[4] = cb[5] = -1e30f;
        for (int t = 0; t < NT; t++) for (int a = 0; a < 3; a++) { cb[a] = std::min(cb[a], ch.tbox[t][a]); cb[a + 3] = std::max(cb[a + 3], ch.tbox[t][a + 3]); }
        for (auto &gl : g.glows) {   // glows sit on the ground, possibly outside every triangle box
            cb[0] = std::min(cb[0], gl.p.x - gl.r); cb[2] = std::min(cb[2], gl.p.z - gl.r); cb[3] = std::max(cb[3], gl.p.x + gl.r); cb[5] = std::max(cb[5], gl.p.z + gl.r);
            cb[1] = std::min(cb[1], gl.p.y); cb[4] = std::max(cb[4], gl.p.y + 1);
        }
        ch.boxes.swap(g.boxes); ch.glows.swap(g.glows); ch.spills.swap(g.spills); buildBins(ch); sunAdopt(g, ch, jobI, jobJ);
    } else {
        const int k = jobStep - STEP_UPLOAD; MeshBuilder *mb = g.slot(k); LeanVec &lb = leanOf(k); const bool lean = isLean(k);
        if (hashOn) meshSum = lean ? fnv(lb.data(), mb->v.size() * sizeof(LeanVtx), meshSum) : fnv(mb->v.data(), mb->v.size() * sizeof(Vtx), meshSum);
        if (lean) { ch.slot(k)->uploadLean(lb.data(), (int)mb->v.size()); if (lb.capacity() > 400000) LeanVec().swap(lb); } else ch.slot(k)->upload(*mb);
    }
    if (++jobStep < STEP_DONE) return false;
    ::town::hangInk();
    spawns.insert(spawns.end(), g.spawns.begin(), g.spawns.end());
    pickupSpawns.insert(pickupSpawns.end(), g.pickups.begin(), g.pickups.end());
    if (blockLog) printf("BLOCK %d,%d up, frame %u\n", jobI, jobJ, frameNo);
    ch.loaded = true; jobI = jobJ = -1; nearLoads++;
    return true;
}
// ---- the builder: a thread of its own on another core does the sums for the next block along, so that driving fast costs the frame nothing but the handing over.
// One of us owns the job at a time and says so with the baton; if there's no builder to be had we do it all ourselves, a sliver a frame, as before
static std::atomic<bool> baton(false), hurry_(false); static int builder = -1;   // baton: it's with the builder
static void build_() { while (jobStep < STEP_UPLOAD && !hurry_.load(std::memory_order_relaxed)) jobStepRun(); baton.store(false, std::memory_order_release); }
static bool withBuilder() { return baton.load(std::memory_order_acquire); }
static void takeBack() { if (!withBuilder()) return; hurry_.store(true, std::memory_order_relaxed); while (withBuilder()) par::rest(); hurry_.store(false, std::memory_order_relaxed); }   // it finishes the bit it's on, a few milliseconds at most
void halt() { takeBack(); builder = 0; }
void hold() { takeBack(); }   // whoever asks is about to change something a street might be looking at
static void giveOut() { if (builder < 0) { builder = !stepLog && par::hire(build_) ? 1 : 0; } if (!builder || jobI < 0 || jobStep >= STEP_UPLOAD || withBuilder()) return; signsReady(); baton.store(true, std::memory_order_release); par::callBuilder();
    static const bool step_ = plat_fixed_step() && !getenv("SF_FREE"); if (step_) while (withBuilder()) par::rest(); }   // test runs: the same thing on the same frame every time
static void genChunk(int ci, int cj) {   // whole chunk now (teleports, start-up)
    takeBack();
    if (jobI == ci && jobJ == cj) { while (!jobStepOnce()) {} return; }
    dropJob();   // an unrelated job in flight restarts later
    jobBegin(ci, cj);
    while (!jobStepOnce()) {}
}
template <class T> static void letGo(std::vector<T> &v) { std::vector<T>().swap(v); }   // clear() hangs on to the room, and there are five hundred of these: see the whole city and that was twenty megabytes of nothing
static void freeChunk(Chunk &c) {
    if (sunJob == (int)(&c - chunks)) sunJob = -1;
    c.opaque.free(); c.shadow.free(); c.neon.free(); c.sun.free(); letGo(c.cast); letGo(c.clips); letGo(c.spills); c.sunKX = 1e9f;
    for (int m = 0; m < NGT; m++) c.ground[m].free();
    for (int s = 0; s < NFAC; s++) { c.facade[s].free(); c.lit[s].free(); }
    c.sign[0].free(); c.sign[1].free(); c.ink.free();
    letGo(c.boxes); letGo(c.glows); letGo(c.binStart); letGo(c.binIdx); c.gw = c.gh = 0; c.loaded = false;
}
bool blocksShot(float x, float z, float y) {
    int ci = (int)(x / CHUNK), cj = (int)(z / CHUNK);
    for (int j = cj - 1; j <= cj + 1; j++) for (int i = ci - 1; i <= ci + 1; i++) {
        if (i < 0 || j < 0 || i >= NCH || j >= NCH) continue;
        Chunk &c = chunks[j * NCH + i]; if (!c.loaded) continue;
        if (forBoxes(c, x, z, x, z, [&](const Box &b) { return x > b.x0 && x < b.x1 && z > b.z0 && z < b.z1 && b.top > y; })) return true;
    }
    return false;
}
static void mapAlleys(std::vector<uint8_t> &mm) {   // thin and dashed: a road you're not supposed to take
    const float k = (float)MM / SIZE; for (int bz = 0; bz < NC / 12; bz++) for (int bx = 0; bx < NC / 12; bx++) { const Alley &a = alleyOf(bx, bz); if (!a.on) continue; const float c = a.c * k - 0.5f; const int c0 = (int)floorf(c), t0 = (int)(a.a0 * k), t1 = (int)ceilf(a.a1 * k); for (int t = t0; t <= t1; t++) if ((t - t0) % 5 < 4) for (int s = -1; s < 3; s++) { const float w = clampf(1.35f - fabsf(c0 + s - c), 0, 1); const int x = a.ns ? c0 + s : t, y = a.ns ? t : c0 + s; if (x < 0 || y < 0 || x >= MM || y >= MM) continue; uint8_t *p = &mm[(y * MM + x) * 4]; for (int q = 0; q < 3; q++) p[q] = (uint8_t)std::min(255.f, p[q] + (255 - p[q]) * w); } }
}
// can you get from one end to the other, on foot and in a car? (test builds: "alleyaudit")
void alleyAudit() {
    int n = 0, foot = 0, wheels = 0; std::vector<uint8_t> seen; std::vector<int> q;
    for (int bz = 0; bz < NC / 12; bz++) for (int bx = 0; bx < NC / 12; bx++) { const Alley &a = alleyOf(bx, bz); if (!a.on) continue; n++; for (int j = bz / 2 - 1; j <= bz / 2 + 1; j++) for (int i = bx / 2 - 1; i <= bx / 2 + 1; i++) if (i >= 0 && j >= 0 && i < NCH && j < NCH && !chunks[j * NCH + i].loaded) genChunk(i, j);
        for (int pass = 0; pass < 2; pass++) { const float r = pass ? 1.05f : 0.35f, st = 0.3f, lo = a.a0 - 5, hi = a.a1 + 5; const int L = (int)((hi - lo) / st), W = (int)((a.w + 3) / st); seen.assign((L + 1) * (W + 1), 0); q.clear(); auto ok = [&](int u, int v) { const float al = lo + u * st, ac = a.c - (a.w + 3) / 2 + v * st, x = a.ns ? ac : al, z = a.ns ? al : ac; float px, pz; return !collide(x, z, r, 0.5f, height(x, z) + 0.2f, px, pz); };
            for (int v = 0; v <= W; v++) if (ok(0, v)) { q.push_back(v); seen[v] = 1; } bool through = false; float far = 0; for (size_t h = 0; h < q.size() && !through; h++) { const int u = q[h] / (W + 1), v = q[h] % (W + 1); far = std::max(far, u * st); if (u == L) through = true; static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; for (auto &d : D4) { const int uu = u + d[0], vv = v + d[1]; if (uu < 0 || vv < 0 || uu > L || vv > W || seen[uu * (W + 1) + vv]) continue; seen[uu * (W + 1) + vv] = 1; if (ok(uu, vv)) q.push_back(uu * (W + 1) + vv); } }
            if (through) (pass ? wheels : foot)++; else printf("BLOCKED %s %s c %.1f from %.1f to %.1f gets to %.1f\n", pass ? "car" : "foot", a.ns ? "ns" : "ew", a.c, a.a0, a.a1, lo + far); } if (n % 8 == 0) for (int i = 0; i < NCH * NCH; i++) if (chunks[i].loaded && (abs(i / NCH - bz / 2) > 2 || abs(i % NCH - bx / 2) > 2)) freeChunk(chunks[i]); }
    printf("ALLEYS %d, through on foot %d, by car %d\n", n, foot, wheels);
}
void alleyBins(std::vector<V3> &out) { for (int bz = 0; bz < NC / 12; bz++) for (int bx = 0; bx < NC / 12; bx++) { V3 p; if (alleyBin(bx, bz, p.x, p.z, p.y)) out.push_back(p); } }
// How shut in is it here? 0 out in the street, 1 with a wall at each elbow. An alley counts all the way through, even where it passes the back gardens
float tight(float x, float z, float y) {
    if (alleyIn(x - 0.1f, z - 0.1f, x + 0.1f, z + 0.1f)) return 1; const float R = 9; float d[4] = {R, R, R, R}; const int i0 = (int)floorf((x - R - 14) / CHUNK), i1 = (int)floorf((x + R + 14) / CHUNK), j0 = (int)floorf((z - R - 14) / CHUNK), j1 = (int)floorf((z + R + 14) / CHUNK);
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { if (i < 0 || j < 0 || i >= NCH || j >= NCH) continue; Chunk &c = chunks[j * NCH + i]; if (!c.loaded) continue;
        forBoxes(c, x - R, z - R, x + R, z + R, [&](const Box &b) { if (b.top < y + 4 || b.x1 - b.x0 < 2.5f || b.z1 - b.z0 < 2.5f) return false; if (b.z0 < z + 0.8f && b.z1 > z - 0.8f) { if (b.x1 <= x + 0.3f) d[0] = std::min(d[0], x - b.x1); else if (b.x0 >= x - 0.3f) d[1] = std::min(d[1], b.x0 - x); } if (b.x0 < x + 0.8f && b.x1 > x - 0.8f) { if (b.z1 <= z + 0.3f) d[2] = std::min(d[2], z - b.z1); else if (b.z0 >= z - 0.3f) d[3] = std::min(d[3], b.z0 - z); } return false; }); }
    float t = 0; for (int k = 0; k < 4; k += 2) if (d[k] < R - 0.01f && d[k + 1] < R - 0.01f) t = std::max(t, clampf((11.f - d[k] - d[k + 1]) / 4.f, 0, 1)); return t;
}
#include "streetmap.inc"
float tallestNear(float x, float z, float r) {
    float m = 0; const float e = r + 14; const int i0 = (int)floorf((x - e) / CHUNK), i1 = (int)floorf((x + e) / CHUNK), j0 = (int)floorf((z - e) / CHUNK), j1 = (int)floorf((z + e) / CHUNK);
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
        if (i < 0 || j < 0 || i >= NCH || j >= NCH) continue;
        Chunk &c = chunks[j * NCH + i]; if (!c.loaded) continue;
        forBoxes(c, x - r, z - r, x + r, z + r, [&](const Box &b) { if (b.x1 > x - r && b.x0 < x + r && b.z1 > z - r && b.z0 < z + r) m = std::max(m, b.top); return false; });
    }
    return m;
}
int loadedChunks() { int n = 0; for (auto &c : chunks) n += c.loaded; return n; }

static float lastSX = -1, lastSZ = -1, velX = 0, velZ = 0;
static float reach(int i, int j, float x, float z) { float dx = std::max(0.f, std::max(i * CHUNK - x, x - (i + 1) * CHUNK)), dz = std::max(0.f, std::max(j * CHUNK - z, z - (j + 1) * CHUNK)); return sqrtf(dx * dx + dz * dz); }   // how far a chunk's nearest edge is
bool ready(float x, float z) { int i = (int)(x / CHUNK), j = (int)(z / CHUNK); return i < 0 || j < 0 || i >= NCH || j >= NCH || chunks[j * NCH + i].loaded; }
// "I'll be somewhere else in a moment": called every frame till it happens (the WASTED card, the fail card, the wipe over to somebody across town). With nothing to do
// here the builder starts on there, and what it's built isn't let go of: so when the picture comes back there's a city in it
static float expX = 0, expZ = 0; static uint32_t expT = 0; static bool expected() { return expT && frameNo - expT < 3; }
void expect(float x, float z) { expX = x; expZ = z; expT = frameNo; }
void stream(float x, float z, bool all) {
    frameNo++;
    int ci = (int)(x / CHUNK), cj = (int)(z / CHUNK), R = 3;
    // movement direction (smoothed) so the chunk ahead is built first
    if (lastSX >= 0 && !all) {
        float dx = x - lastSX, dz = z - lastSZ;
        if (dx * dx + dz * dz < 400) { velX = lerpf(velX, dx, 0.1f); velZ = lerpf(velZ, dz, 0.1f); }
    }
    lastSX = x; lastSZ = z;
    float px = x + velX * 90, pz = z + velZ * 90;   // where we'll be in ~3 s
    { float ax = px - x, az = pz - z, l = sqrtf(ax * ax + az * az); if (l > 220) { px = x + ax * 220 / l; pz = z + az * 220 / l; } if (all) { px = x; pz = z; } }
    const float NEED = 240, KEEP = 330;   // the camera never sees past ~200 m: load what's close to where we are or where we're headed, keep a margin so turning round is free
    auto near = [&](int i, int j, float r) { return reach(i, j, x, z) < r || reach(i, j, px, pz) < r; };
    int bestD = 1 << 30, bi = -1, bj = -1, urgentD = 1 << 30;
    if (all) { takeBack(); if (jobI >= 0 && near(jobI, jobJ, NEED)) genChunk(jobI, jobJ); }   // don't throw away one that's half built
    for (int j = cj - R; j <= cj + R; j++) for (int i = ci - R; i <= ci + R; i++) {
        if (i < 0 || j < 0 || i >= NCH || j >= NCH || !near(i, j, NEED)) continue;
        Chunk &c = chunks[j * NCH + i]; c.used = frameNo;
        if (c.loaded) continue;
        if (all) { genChunk(i, j); continue; }
        float dx = (i + 0.5f) * CHUNK - px, dz = (j + 0.5f) * CHUNK - pz; int d = (int)(dx * dx + dz * dz);
        if (i == jobI && j == jobJ) d -= CHUNK * CHUNK / 2;   // finish what's started unless something is much closer
        if (d < bestD) { bestD = d; bi = i; bj = j; }
        int cd = std::max(abs(i - ci), abs(j - cj)); urgentD = std::min(urgentD, cd);
    }
    if (bi >= 0) {
        if (withBuilder()) { if ((bi != jobI || bj != jobJ) && urgentD == 0) { takeBack(); jobBegin(bi, bj); giveOut(); } goto kept; }   // it's being built. Nothing's worth stopping for, unless we're standing where there's no ground
        if ((bi != jobI || bj != jobJ) && (jobI < 0 || jobStep < STEP_UPLOAD)) jobBegin(bi, bj);   // (drops the old job. One that only wants hanging up is as good as done)
        giveOut(); if (withBuilder()) goto kept;
        // budget: a sliver of the frame normally; more when a chunk next to the camera is missing; all of it if ours is
        double budget = urgentD == 0 ? 0.026 : urgentD == 1 ? 0.009 : 0.004;   // never a visible stall: see the switch transition in main.cpp
        double t0 = plat_time();
        do { if (jobStepOnce()) break; } while (plat_time() - t0 < budget);
    } else if (!all && expected()) ahead(expX, expZ, 0.003);
    else if (jobI >= 0 && !near(jobI, jobJ, KEEP)) dropJob();   // out of range
kept:
    const bool soon = !all && expected();
    for (int j = 0; j < NCH; j++) for (int i = 0; i < NCH; i++) {
        Chunk &c = chunks[j * NCH + i];
        if (c.loaded && !near(i, j, soon ? NEED : KEEP) && !(soon && reach(i, j, expX, expZ) < NEED)) freeChunk(c);   // (room for both: the margin round here goes first)
    }
}
// While somebody's waiting for something else (the card, at start-up): the blocks round (x, z), nearest first, one after another
void ahead(float x, float z, double most) {   // most: seconds to spend hanging one up
    if (jobI >= 0 && reach(jobI, jobJ, x, z) >= 240) dropJob();   // that was for somewhere else
    if (withBuilder() || !signsHere()) return; if (jobI >= 0) { if (jobStep < STEP_UPLOAD) giveOut(); if (withBuilder()) return; const double t0 = plat_time(); while (!jobStepOnce()) if (plat_time() - t0 > most) return; }
    float best = 240; int bi = -1, bj = -1; for (int j = std::max(0, (int)(z / CHUNK) - 2); j <= std::min(NCH - 1, (int)(z / CHUNK) + 2); j++) for (int i = std::max(0, (int)(x / CHUNK) - 2); i <= std::min(NCH - 1, (int)(x / CHUNK) + 2); i++) { Chunk &c = chunks[j * NCH + i]; c.used = frameNo; if (c.loaded) continue; const float d = reach(i, j, x, z); if (d < best) { best = d; bi = i; bj = j; } }
    if (bi >= 0) { jobBegin(bi, bj); giveOut(); }
}
static bool pushBox(float x0, float z0, float x1, float z1, float x, float z, float r, float &px, float &pz) {
    float qx = clampf(x, x0, x1), qz = clampf(z, z0, z1);
    float dx = x - qx, dz = z - qz, d2 = dx * dx + dz * dz;
    if (d2 >= r * r) return false;
    if (d2 > 1e-8f) { float d = sqrtf(d2); px += dx / d * (r - d); pz += dz / d * (r - d); return true; }
    float l = x - x0, rr = x1 - x, t = z - z0, b = z1 - z, m = std::min(std::min(l, rr), std::min(t, b));
    if (m == l) px -= l + r; else if (m == rr) px += rr + r; else if (m == t) pz -= t + r; else pz += b + r;
    return true;
}
bool collide(float x, float z, float r, float maxStep, float y, float &px, float &pz) {
    px = pz = 0; bool hit = false;
    if (x < 20) { px += 20 - x; hit = true; } if (z < 20) { pz += 20 - z; hit = true; }
    if (x > SIZE - 20) { px -= x - (SIZE - 20); hit = true; } if (z > SIZE - 20) { pz -= z - (SIZE - 20); hit = true; }
    int c0x = (int)floorf((x - r) / CELL), c1x = (int)floorf((x + r) / CELL), c0z = (int)floorf((z - r) / CELL), c1z = (int)floorf((z + r) / CELL);
    for (int cz = c0z; cz <= c1z; cz++) for (int cx = c0x; cx <= c1x; cx++) {
        // open water is a wall; over Ferro Creek something flying clear of the banks (a stunt jump) passes
        bool solid = cx < 0 || cz < 0 || cx >= NC || cz >= NC || (C(cx, cz) == C_WATER && !(y > 3.6f && creekWater(cx * CELL + 4.f, cz * CELL + 4.f)));
        if (!solid) continue;
        if (cx >= 0 && cz >= 0 && cx < NC && cz < NC && cut[cz * NC + cx]) { if (x < cx * CELL - 0.1f || z < cz * CELL - 0.1f || x > cx * CELL + CELL + 0.1f || z > cz * CELL + CELL + 0.1f) continue; float d = cutDepth(cx, cz, x, z); int k = cut[cz * NC + cx]; if (d < r) { px += (k == 2 || k == 3 ? 0.7071f : -0.7071f) * (r - d); pz += (k == 3 || k == 4 ? 0.7071f : -0.7071f) * (r - d); hit = true; } continue; }
        hit |= pushBox(cx * CELL, cz * CELL, cx * CELL + CELL, cz * CELL + CELL, x, z, r, px, pz);
    }
    int ci = (int)(x / CHUNK), cj = (int)(z / CHUNK);
    for (int j = cj - 1; j <= cj + 1; j++) for (int i = ci - 1; i <= ci + 1; i++) {
        if (i < 0 || j < 0 || i >= NCH || j >= NCH) continue;
        Chunk &c = chunks[j * NCH + i]; if (!c.loaded) continue;
        forBoxes(c, x - r, z - r, x + r, z + r, [&](const Box &b) {
            if (b.top < y + maxStep) return false;
            if (x + r < b.x0 || x - r > b.x1 || z + r < b.z0 || z - r > b.z1) return false;
            hit |= pushBox(b.x0, b.z0, b.x1, b.z1, x, z, r, px, pz);
            return false;
        });
    }
    (void)maxStep;
    return hit;
}
bool collideBoat(float x, float z, float r, float &px, float &pz) {
    px = pz = 0; bool hit = false;
    int c0x = (int)floorf((x - r) / CELL), c1x = (int)floorf((x + r) / CELL), c0z = (int)floorf((z - r) / CELL), c1z = (int)floorf((z + r) / CELL);
    for (int cz = c0z; cz <= c1z; cz++) for (int cx = c0x; cx <= c1x; cx++) {
        if (cx < 0 || cz < 0 || cx >= NC || cz >= NC) continue;   // open sea past the map edge... keep them on the map below
        uint8_t t = C(cx, cz);
        if (cut[cz * NC + cx] && x >= cx * CELL && z >= cz * CELL && x <= cx * CELL + CELL && z <= cz * CELL + CELL) { float d = -cutDepth(cx, cz, x, z); int k = cut[cz * NC + cx]; if (d < r) { px += (k == 2 || k == 3 ? -0.7071f : 0.7071f) * (r - d); pz += (k == 3 || k == 4 ? -0.7071f : 0.7071f) * (r - d); hit = true; } continue; }
        if (t == C_WATER || t == C_BRIDGE) continue;
        hit |= pushBox(cx * CELL, cz * CELL, cx * CELL + CELL, cz * CELL + CELL, x, z, r, px, pz);
    }
    if (x < 20) { px += 20 - x; hit = true; } if (z < 20) { pz += 20 - z; hit = true; }
    if (x > SIZE - 20) { px -= x - (SIZE - 20); hit = true; } if (z > SIZE - 20) { pz -= z - (SIZE - 20); hit = true; }
    return hit;
}
void setView(float x, float z, float r) { viewX = x; viewZ = z; viewR = r; }
static bool visible(const Chunk &c, int idx) {
    if (!c.loaded) return false;
    int i = idx % NCH, j = idx / NCH;
    float x0 = i * CHUNK, z0 = j * CHUNK;
    float qx = clampf(viewX, x0, x0 + CHUNK), qz = clampf(viewZ, z0, z0 + CHUNK);
    return (qx - viewX) * (qx - viewX) + (qz - viewZ) * (qz - viewZ) < viewR * viewR;
}
static int drawn;
int vertexCount() { return drawn; }
// pick the chunks and tiles in view (frustum when the city camera set one, else the old radius test)
static V3 eyeP;
static void computeVisible() {
    nVis = 0;
    int ci = (int)(viewX / CHUNK), cj = (int)(viewZ / CHUNK);
    for (int j = std::max(0, cj - 3); j <= std::min(NCH - 1, cj + 3); j++) for (int i = std::max(0, ci - 3); i <= std::min(NCH - 1, ci + 3); i++) {
        int idx = j * NCH + i; Chunk &c = chunks[idx];
        c.vis = c.far_ = 0;
        if (!visible(c, idx)) continue;
        if (cull::on) {
            if (c.cbox[0] > c.cbox[3] || !cull::box(c.cbox[0], c.cbox[1], c.cbox[2], c.cbox[3], c.cbox[4], c.cbox[5])) continue;
            for (int t = 0; t < NT; t++) {
                const float *b = c.tbox[t];
                if (b[0] <= b[3] && cull::box(b[0], b[1], b[2], b[3], b[4], b[5])) { c.vis |= 1ull << t;
                    float dx = std::max(0.f, std::max(b[0] - eyeP.x, eyeP.x - b[3])), dy = std::max(0.f, eyeP.y - b[4]), dz = std::max(0.f, std::max(b[2] - eyeP.z, eyeP.z - b[5])); if (dx * dx + dy * dy + dz * dz > 62 * 62 || (eyeP.y - (b[1] + 3) > 62 && dy * dy + dx * dx + dz * dz > 40 * 40)) c.far_ |= 1ull << t; }
            }
        } else c.vis = ~0ull;
        visList[nVis++] = idx;
    }
}
// draw the visible tiles of one mesh slot: runs of tiles merge when the skipped gap is small
// every solid thing in the city whose middle is on the tarmac (test builds: "roadaudit")
void roadAudit() {
    int n = 0; for (int j = 0; j < NCH; j++) for (int i = 0; i < NCH; i++) { genChunk(i, j); Chunk &c = chunks[j * NCH + i];
        for (auto &b : c.boxes) { const float x = (b.x0 + b.x1) / 2, z = (b.z0 + b.z1) / 2, w = b.x1 - b.x0, d = b.z1 - b.z0, y = height(x, z); if (b.top < y + 0.3f) continue; const uint8_t t = cellAt(x, z); float s = 0; int k = -1; const float dd = city::driveDist(x, z, &k, &s, 14, false);
            if (t == C_ROAD || (dd < 14 && dd < city::drives[k].half - 0.2f && t != C_WATER)) { n++; printf("INROAD %.1f %.1f size %.1f %.1f h %.1f cell %d drive %.1f\n", x, z, w, d, b.top - y, t, dd < 100 ? dd : -1.f); } }
        for (auto &b : c.boxes) { if (std::max(b.x1 - b.x0, b.z1 - b.z0) < 2.5f) continue; float worst = 0; int wk = -1, hits = 0; float wx = 0, wz = 0;   // big things: does any of the footprint stick out into a road?
            for (float x = b.x0 + 0.2f; x <= b.x1; x += 1.5f) for (float z = b.z0 + 0.2f; z <= b.z1; z += 1.5f) { if (b.top < height(x, z) + 0.6f) continue; const uint8_t t = cellAt(x, z); float s = 0; int k = -1; const float dd = city::driveDist(x, z, &k, &s, 14, false); float in = dd < 14 ? city::drives[k].half - dd : 0; if (t == C_ROAD) in = 3; if (t == C_WATER) in = 0; if (in > 0.6f) hits++; if (in > worst) { worst = in; wk = k; wx = x; wz = z; } }
            if (worst > 0.6f) { n++; printf("OVERLAP box %.1f %.1f - %.1f %.1f h %.1f sticks in %.1f at %.1f %.1f (%s) hits %d\n", b.x0, b.z0, b.x1, b.z1, b.top - height(wx, wz), worst, wx, wz, wk >= 0 ? city::drives[wk].name : "street", hits); } }
        freeChunk(c); }
    printf("INROAD total %d\n", n);
}
void signCount() { int b = 0; long n = 0; for (auto &c : chunks) if (c.loaded) { b++; n += c.sign[0].n + c.sign[1].n; } printf("SIGNS %ld corners on %d blocks\n", n, b); }
void worldHash(bool all) {
    minimap(); printf("HASH cells %016llx dists %016llx H %016llx over %016llx cut %016llx\n", (unsigned long long)fnv(cells, NC * NC), (unsigned long long)fnv(dists, NC * NC), (unsigned long long)fnv(H, (NC + 1) * (NC + 1) * 4), (unsigned long long)fnv(over, NC * NC), (unsigned long long)fnv(cut, NC * NC));
    uint64_t a = 1, t = 1; for (int j = 0; j < NC / 12; j++) for (int i = 0; i < NC / 12; i++) { const Alley &q = alleyOf(i, j); const float f[5] = {(float)q.on, q.on ? (float)q.ns : 0, q.on ? q.c : 0, q.on ? q.a0 : 0, q.on ? q.a1 : 0}; a = fnv(f, sizeof f, a); } for (auto &s : town::sites()) { const float f[10] = {s.x, s.z, s.hw, s.hd, (float)s.dir, s.x0, s.z0, s.x1, s.z1, s.y}; t = fnv(f, sizeof f, t); const int k[3] = {s.kind, s.var, (int)s.seed}; t = fnv(k, sizeof k, t); }
    printf("HASH alleys %016llx town %016llx map %016llx\n", (unsigned long long)a, (unsigned long long)t, (unsigned long long)mapSum); if (!all) return; hashOn = true; uint64_t rest = 1; size_t ns = spawns.size(); long nb = 0;
    for (int j = 0; j < NCH; j++) for (int i = 0; i < NCH; i++) { Chunk &c = chunks[j * NCH + i]; if (c.loaded) freeChunk(c); const uint64_t was = meshSum; genChunk(i, j); for (auto &b : c.boxes) { const float f[5] = {b.x0, b.z0, b.x1, b.z1, b.top}; rest = fnv(f, sizeof f, rest); nb++; } for (auto &g : c.glows) { const float f[4] = {g.p.x, g.p.y, g.p.z, g.r}; rest = fnv(f, sizeof f, rest); } for (auto &q : c.cast) { const float f[6] = {q.x0, q.z0, q.x1, q.z1, q.h, q.y}; rest = fnv(f, sizeof f, rest); } rest = fnv(c.toff, sizeof c.toff, rest); rest = fnv(c.tbox, sizeof c.tbox, rest); if (getenv("SF_CHUNKS")) printf("CHUNK %d,%d %016llx\n", i, j, (unsigned long long)(meshSum ^ was)); freeChunk(c); }
    for (size_t i = ns; i < spawns.size(); i++) { const float f[4] = {spawns[i].x, spawns[i].z, spawns[i].heading, (float)spawns[i].type}; rest = fnv(f, sizeof f, rest); } printf("HASH meshes %016llx rest %016llx boxes %ld spawns %d\n", (unsigned long long)meshSum, (unsigned long long)rest, nb, (int)(spawns.size() - ns)); hashOn = false;
}
static void drawSlot(Chunk &c, int k) {
    Mesh *m = c.slot(k);
    if (!m->n || !c.vis) return;
    const int *off = c.toff[k];
    int rs = -1, re = -1;
    bool bound = false; const bool lod = (k == 0 || k == SGN + 2) && c.far_; const int *fine = k ? c.fineInk : c.fine;
    for (int t = 0; t < NT; t++) {
        if (!(c.vis >> t & 1) || off[t + 1] == off[t]) continue; 
        const int end = lod && (c.far_ >> t & 1) ? fine[t] : off[t + 1]; if (end == off[t]) continue;
        if (rs >= 0 && off[t] - re <= 240) { re = end; continue; }   // merge across a short gap
        if (rs >= 0) { if (!bound) { m->bind(); bound = true; } m->drawRange(rs, re - rs); }
        rs = off[t]; re = end;
    }
    if (rs >= 0) { if (!bound) { m->bind(); bound = true; } m->drawRange(rs, re - rs); }
    if (bound) { Mesh::unbind(); drawn += 0; }
}
static int slotVerts(Chunk &c, int k) {
    int n = 0; const int *off = c.toff[k];
    for (int t = 0; t < NT; t++) if (c.vis >> t & 1) n += off[t + 1] - off[t];
    return n;
}
static void drawSigns() {   // the same quads by day and, additively, lit up at night (vertex alpha = how bright)
    for (int p = 0; p < 2; p++) if (signTex[p][signFar]) { glBindTexture(GL_TEXTURE_2D, signTex[p][signFar]); for (int v = 0; v < nVis; v++) drawSlot(chunks[visList[v]], SGN + p); }
}
void draw(V3 cam, float night) {
    (void)night; signFar = cam.y - height(cam.x, cam.z) > 46;
    waterT += FRAME;
    eyeP = cam; computeVisible();
    drawn = 0;
    // opaque first, then ground and facades, then the sea (depth test rejects whatever the land already covers)
    for (int v = 0; v < nVis; v++) { Chunk &c = chunks[visList[v]]; drawSlot(c, 0); drawn += slotVerts(c, 0) + slotVerts(c, 7) + slotVerts(c, 1) + slotVerts(c, 2) + slotVerts(c, 3); }
    glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); for (int v = 0; v < nVis; v++) { Chunk &c = chunks[visList[v]]; if (c.ink.n) drawSlot(c, SGN + 2); } glCullFace(GL_BACK); glDisable(GL_CULL_FACE);   // outlines: only the far side of each hull shows
    glEnable(GL_TEXTURE_2D);
    for (int m = 0; m < NGT; m++) {
        bool any = false;
        for (int v = 0; v < nVis; v++) if (chunks[visList[v]].ground[m].n) { any = true; break; }
        if (!any) continue;
        glBindTexture(GL_TEXTURE_2D, groundTex[m]);
        for (int v = 0; v < nVis; v++) { Chunk &c = chunks[visList[v]]; drawSlot(c, 9 + m); drawn += slotVerts(c, 9 + m); }
    }
    for (int st = 0; st < NFAC; st++) {
        bool any = false; for (int v = 0; v < nVis && !any; v++) any = chunks[visList[v]].facade[st].n > 0; if (!any) continue;
        glBindTexture(GL_TEXTURE_2D, facadeTex[st][signFar]);
        for (int v = 0; v < nVis; v++) if (chunks[visList[v]].facade[st].n) drawSlot(chunks[visList[v]], st < 3 ? 1 + st : SGN + st);
    }
    drawSigns();
    glDisable(GL_TEXTURE_2D);
    drawWater();
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    { bool any = false; for (int v = 0; v < nVis; v++) if (chunks[visList[v]].shadow.n) any = true; if (any) for (int v = 0; v < nVis; v++) drawSlot(chunks[visList[v]], 7); }   // stains, tyre marks, overspray
    sunTick(); sunDraw();
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}
#include "nightlight.inc"
} // namespace world
