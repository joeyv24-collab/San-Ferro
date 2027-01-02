#include "citymap.h"
#include "game.h"
#include "world.h"
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
namespace city {
// ---------------------------------------------------------------- the coast, traced from the real thing and squeezed a bit
static const float COAST[][2] = {
    {440,4640},{414,4150},{362,3700},{306,3100},{244,2500},{190,2100},{160,1905},{118,1840},{150,1760},{205,1660},{262,1560},{361,1486},   // ocean beach up to Lands End
    {470,1428},{560,1450},{640,1470},{730,1440},{810,1405},{880,1330},{930,1250},{975,1170},{1010,1060},{1040,950},{1075,850},{1118,768},{1186,748},{1250,790},   // Baker Beach, the fort
    {1360,848},{1523,880},{1700,868},{1880,884},{2010,884},{2060,846},{2210,846},{2330,836},{2395,790},{2500,782},{2552,830},{2585,888},{2650,892},{2700,838},   // the marina, Fort Mason, the cove
    {2763,787},{2949,753},{3040,772},{3120,838},{3185,925},{3245,1015},{3306,1124},{3330,1164},{3392,1166},{3400,1306},{3432,1332},{3490,1430},{3529,1519},{3545,1640},{3537,1752},   // the wharf round to the ballpark
    {3500,1806},{3352,1850},{3336,1890},{3352,1926},{3505,1950},{3556,2085},{3620,2250},{3690,2418},{3655,2560},{3640,2668},{3655,2790},{3793,2902},{3800,3030},{3873,3151},
    {4000,3250},{4180,3340},{4295,3484},{4280,3620},{4150,3740},{4031,3817},{3850,3900},{3730,4000},{3690,4083},{3560,4200},{3500,4330},{3560,4480},{3610,4640}};   // the shipyard point, the stick
static const float VISTA[][2] = {{880,-40},{872,40},{950,118},{1080,150},{1210,146},{1330,96},{1500,70},{1580,-40}};
static const float TRASH[][2] = {{2470,226},{2500,176},{2580,150},{2670,160},{2716,206},{2690,258},{2610,280},{2520,270}};
static const float PLEASURE[][2] = {{4048,1500},{4052,1400},{4030,1300},{4042,1130},{4090,1066},{4210,1052},{4262,1110},{4270,1290},{4296,1400},{4290,1504},{4210,1572},{4100,1564}};
static const float MERCEDES[][2] = {{652,3560},{716,3524},{796,3590},{846,3700},{824,3840},{768,3950},{706,3910},{712,3800},{664,3700}};
static bool in(const float (*p)[2], int n, float x, float z) {
    bool r = false; for (int i = 0, j = n - 1; i < n; j = i++) if (((p[i][1] > z) != (p[j][1] > z)) && x < (p[j][0] - p[i][0]) * (z - p[i][1]) / (p[j][1] - p[i][1]) + p[i][0]) r = !r;
    return r;
}
#define IN(P) in(P, sizeof(P) / sizeof(P[0]), x, z)
static bool ell(float x, float z, float cx, float cz, float rx, float rz) { float a = (x - cx) / rx, b = (z - cz) / rz; return a * a + b * b < 1; }
bool lake(float x, float z) {
    if (x > 1000 && x < 1200 && z > 2060 && z < 2200) return ell(x, z, 1096, 2136, 84, 40) && !ell(x, z, 1096, 2138, 42, 17);   // Stowaway Lake and its island
    if (x > 480 && x < 660 && z > 2100 && z < 2230) return ell(x, z, 572, 2164, 46, 22);
    if (x > 640 && x < 860 && z > 3500 && z < 3970) return IN(MERCEDES);
    return false;
}
bool land(float x, float z) { if (IN(COAST)) return !lake(x, z); return z < 320 ? (x < 1700 ? IN(VISTA) : IN(TRASH)) : x > 3900 && z < 1700 && IN(PLEASURE); }
static void crossings(const float (*p)[2], int n, float z, std::vector<float> &c) { for (int i = 0, j = n - 1; i < n; j = i++) if ((p[i][1] > z) != (p[j][1] > z)) c.push_back((p[j][0] - p[i][0]) * (z - p[i][1]) / (p[j][1] - p[i][1]) + p[i][0]); }
void landRow(float z, uint8_t *out, int n, float cell) {   // same answer as land(), but each outline is only cut once per row
    memset(out, 0, n); std::vector<float> c; auto fill = [&](const float (*p)[2], int k) { c.clear(); crossings(p, k, z, c); std::sort(c.begin(), c.end()); for (size_t i = 0; i + 1 < c.size(); i += 2) for (int x = std::max(0, (int)ceilf(c[i] / cell - 0.5f)); x < n && (x + 0.5f) * cell < c[i + 1]; x++) out[x] = 1; };
    fill(COAST, sizeof COAST / sizeof COAST[0]); if (z < 320) { fill(VISTA, sizeof VISTA / sizeof VISTA[0]); fill(TRASH, sizeof TRASH / sizeof TRASH[0]); } if (z < 1700) fill(PLEASURE, sizeof PLEASURE / sizeof PLEASURE[0]);
    for (int x = 0; x < n; x++) if (out[x] && lake((x + 0.5f) * cell, z)) out[x] = 0;
}
bool beach(float x, float z) {
    if (z > 1890) return x < 560;                                   // the long one, all down the west side
    if (x > 540 && x < 740 && z > 1400 && z < 1500) return true;    // the little cove
    if (x > 840 && x < 1110 && z > 830 && z < 1400) return true;    // under the big bridge, swimwear optional
    if (x > 1240 && x < 1890 && z < 940) return true;               // the marina green end
    return x > 2540 && x < 2710 && z > 860 && z < 940;              // the cove by the wharf
}
const float PARK_X0 = 236, PARK_Z0 = 21 * 96 + 16, PARK_X1 = 18 * 96, PARK_Z1 = 24 * 96;
static const int SQUARES[][2] = {{23, 18}, {25, 25}, {30, 11}, {18, 21}, {19, 21}, {20, 21}, {27, 37}, {28, 37}, {27, 38}, {28, 38}, {14, 14}, {33, 25}};   // block columns/rows that are a park
static const float TOPS[][3] = {{1900,2590,100},{1735,2560,90},{1742,3138,96},{1338,2600,70},{2104,2230,70},{2816,2984,86},{3040,1010,44},{520,1590,200},{3850,3480,70}};
static const float MERC_X = 1112, MERC_Z = 3856;   // Park Mercedes: towers round a circle, streets running out of it like spokes
bool hilltop(float x, float z) {   // not circles: a wobble in the edge so they look like hills on the map
    static uint8_t near_[49 * 49]; static bool have = false; if (!have) { have = true; for (auto &t : TOPS) { const float r = t[2] * 1.31f; for (int j = std::max(0, (int)((t[1] - r) / 96)); j <= std::min(48, (int)((t[1] + r) / 96)); j++) for (int i = std::max(0, (int)((t[0] - r) / 96)); i <= std::min(48, (int)((t[0] + r) / 96)); i++) near_[j * 49 + i] = 1; } }   // blocks with a hill anywhere near them
    if (x >= 0 && z >= 0 && x < 4700 && z < 4700 && !near_[(int)(z / 96) * 49 + (int)(x / 96)]) return false;
    for (auto &t : TOPS) { float dx = x - t[0], dz = z - t[1], d2 = dx * dx + dz * dz; if (d2 > t[2] * t[2] * 1.7f) continue; float a = atan2f(dz, dx), r = t[2] * (1 + 0.16f * sinf(a * 2 + t[0]) + 0.1f * sinf(a * 3 + t[1])); if (d2 < r * r) return true; }
    return false;
}
bool circus(float x, float z) { return (x - MERC_X) * (x - MERC_X) + (z - MERC_Z) * (z - MERC_Z) < 50 * 50; }
bool reserved(float x, float z) {
    return (x > 3368 && x < 3458 && z > 1640 && z < 1728)          // the ballpark
        || (x > 3334 && x < 3400 && z > 1160 && z < 1312);         // the Ferry Building and its quay
}
static const Pier PIERS[] = {{2736,640,2776,840,true,45,0},{2832,630,2872,830,true,43,0},{2928,600,2976,800,true,69,2},{3032,630,3072,830,true,35,1},
                             {3160,936,3330,968,false,31,1},{3220,1032,3390,1064,false,27,1},{3420,1364,3590,1396,false,14,1},{3500,1512,3660,1544,false,30,1},{3520,1600,3670,1632,false,38,0}};
const Pier *Piers::begin() const { return PIERS; }
const Pier *Piers::end() const { return PIERS + sizeof(PIERS) / sizeof(PIERS[0]); }
const Piers piers = {};
bool parkland(float x, float z) {
    if (x > PARK_X0 && x < PARK_X1 && z >= PARK_Z0 && z < PARK_Z1) return true;
    if (z > 3440 && z < 4030 && ell(x, z, 756, 3744, 150, 285)) return true;   // the links round the lake
    if ((x - MERC_X) * (x - MERC_X) + (z - MERC_Z) * (z - MERC_Z) < 58 * 58) return true;
    int bx = (int)(x / 96), bz = (int)(z / 96);
    for (auto &q : SQUARES) if (q[0] == bx && q[1] == bz) return true;
    return hilltop(x, z) || z > 47 * 96;                                              // San Bruiso Mountain: the city stops here
}
const float GATE_X0 = 12 * 96, GATE_X1 = 12 * 96 + 16, BAY_Z0 = 15 * 96, BAY_Z1 = 15 * 96 + 16;

// ---------------------------------------------------------------- the drives
std::vector<Drive> drives;
static void finish(Drive &d) {
    d.s.clear(); float a = 0; d.x0 = d.z0 = 1e9f; d.x1 = d.z1 = -1e9f;
    for (size_t i = 0; i < d.p.size(); i++) {
        if (i) { float dx = d.p[i].x - d.p[i - 1].x, dz = d.p[i].z - d.p[i - 1].z; a += sqrtf(dx * dx + dz * dz); }
        d.s.push_back(a); d.x0 = std::min(d.x0, d.p[i].x); d.x1 = std::max(d.x1, d.p[i].x); d.z0 = std::min(d.z0, d.p[i].z); d.z1 = std::max(d.z1, d.p[i].z);
    }
}
// a smooth line through the control points (centripetal enough at these spacings), then evenly resampled
static void add(const char *name, DriveKind kind, bool loop, float half, std::vector<V2> c) {
    std::vector<V2> f; int n = (int)c.size(), seg = loop ? n : n - 1;
    auto P = [&](int i) { return loop ? c[(i % n + n) % n] : c[std::max(0, std::min(n - 1, i))]; };
    for (int i = 0; i < seg; i++) for (int k = 0; k < 24; k++) {
        float t = k / 24.f, t2 = t * t, t3 = t2 * t; V2 a = P(i - 1), b = P(i), d = P(i + 1), e = P(i + 2);
        f.push_back({0.5f * (2 * b.x + (d.x - a.x) * t + (2 * a.x - 5 * b.x + 4 * d.x - e.x) * t2 + (3 * b.x - a.x - 3 * d.x + e.x) * t3),
                     0.5f * (2 * b.z + (d.z - a.z) * t + (2 * a.z - 5 * b.z + 4 * d.z - e.z) * t2 + (3 * b.z - a.z - 3 * d.z + e.z) * t3)});
    }
    f.push_back(loop ? c[0] : c[n - 1]);
    float L = 0; for (size_t i = 1; i < f.size(); i++) L += sqrtf((f[i].x - f[i - 1].x) * (f[i].x - f[i - 1].x) + (f[i].z - f[i - 1].z) * (f[i].z - f[i - 1].z));
    int m = std::max(1, (int)(L / 6)); float st = L / m, a = 0; Drive d; d.name = name; d.kind = kind; d.loop = loop; d.half = half; d.traffic = kind != D_STUB;
    d.p.push_back(f[0]); size_t i = 1; float acc = 0;
    for (int k = 1; k < m; k++) {
        a = k * st;
        for (;; i++) { float dx = f[i].x - f[i - 1].x, dz = f[i].z - f[i - 1].z, l = sqrtf(dx * dx + dz * dz); if (acc + l >= a || i + 1 >= f.size()) { float t = l > 0 ? (a - acc) / l : 0; d.p.push_back({f[i - 1].x + dx * t, f[i - 1].z + dz * t}); break; } acc += l; }
    }
    d.p.push_back(f.back()); finish(d); drives.push_back(d);
}
static V2 N(int bx, int bz) { return {bx * 96 + 8.f, bz * 96 + 8.f}; }   // a junction
void init() {
    drives.clear();
    // Markup Street: the diagonal that ruins everybody's sense of direction, then over the hill
    add("MARKUP STREET", D_AVENUE, false, 9.f, {{3328, 1264}, {3278, 1336}, {3060, 1530}, {2820, 1742}, {2580, 1954}, {2400, 2115}, {2270, 2230}, {2184, 2330}, {2112, 2440}, {2078, 2560}, {2094, 2680}, {2040, 2780}, {1930, 2840}, {1800, 2890}, {1660, 2960}, {1550, 3030}, N(15, 32)});
    add("THE EMBARCADON'T", D_AVENUE, false, 9.f, {N(28, 10), {2708, 924}, {2752, 884}, {2840, 862}, {2950, 850}, {3040, 872}, {3110, 940}, {3180, 1030}, {3250, 1134}, {3308, 1232}, {3335, 1310}, {3386, 1378}, {3438, 1446}, {3474, 1530}, {3486, 1640}, {3466, 1738}, {3400, 1788}, {3310, 1812}, {3230, 1828}, N(33, 19)});
    add("THE JUST-OK HIGHWAY", D_AVENUE, false, 8.f, {N(3, 18), {240, 1772}, {212, 1840}, {222, 1930}, {250, 2060}, {276, 2220}, {304, 2480}, {340, 2800}, {368, 3100}, {396, 3400}, {426, 3700}, {456, 3950}, {476, 4160}, {506, 4310}, {590, 4400}, N(8, 46)});
    add("COLUMBUST AVENUE", D_AVENUE, false, 8.f, {N(32, 14), {3010, 1258}, {2920, 1136}, {2836, 1012}, {2776, 910}, {2758, 882}});
    add("BAY BRIDGE", D_AVENUE, false, 8.f, {{3441, 1448}, {3600, 1448}, {3800, 1448}, {4050, 1448}});
    add("GOLDEN BRIDGE", D_AVENUE, false, 8.f, {{1160, 752}, {1160, 600}, {1160, 300}, {1160, 150}});
    add("DRIVE-BY DRIVE", D_PARK, false, 8.f, {{1160, 752}, {1160, 850}, {1196, 926}, {1290, 962}, {1430, 960}, {1580, 938}, {1720, 944}, {1840, 962}, N(20, 10)});
    add("LINCOLN'T BOULEVARD", D_PARK, false, 7.f, {{1172, 890}, {1128, 960}, {1110, 1060}, {1076, 1160}, {1030, 1270}, {990, 1370}, {960, 1460}, N(9, 16)});
    add("PRESIDON'T AVENUE", D_PARK, false, 7.f, {{1330, 964}, {1360, 1050}, {1330, 1140}, {1370, 1230}, {1470, 1270}, {1560, 1320}, {1600, 1410}, {1636, 1480}, N(17, 16)});
    add("PARK PRESIDON'T", D_PARK, false, 8.f, {{1110, 1060}, {1160, 1150}, {1190, 1260}, {1240, 1360}, {1256, 1450}, N(13, 16)});
    add("JOKE DRIVE", D_PARK, false, 7.f, {{252, 2080}, {330, 2076}, {430, 2112}, {540, 2110}, {640, 2100}, {740, 2076}, {860, 2098}, {980, 2076}, {1090, 2068}, {1200, 2082}, {1330, 2070}, {1450, 2096}, {1570, 2074}, {1660, 2084}, {1736, 2100}});
    add("MIDDLE DRIVE SOUTH-ISH", D_PARK, false, 7.f, {{280, 2256}, {370, 2246}, {470, 2262}, {590, 2230}, {700, 2256}, {820, 2234}, {930, 2256}, {1040, 2216}, {1160, 2212}, {1290, 2244}, {1420, 2222}, {1540, 2250}, {1650, 2230}, {1736, 2236}});
    add("TRANSVERSE DRIVE", D_PARK, false, 7.f, {{860, 2098}, {900, 2140}, {884, 2190}, {930, 2256}});
    add("CROWN LOOP", D_PARK, true, 7.f, {{2000, 2700}, {1930, 2740}, {1850, 2710}, {1812, 2630}, {1806, 2540}, {1836, 2470}, {1910, 2462}, {1968, 2510}, {1986, 2600}});
    add("CROWN LOOP", D_PARK, false, 7.f, {{2000, 2700}, {2050, 2722}, {2082, 2712}});
    add("LAKE MERCEDES DRIVE", D_PARK, true, 7.f, {{620, 3500}, {730, 3476}, {830, 3530}, {890, 3650}, {890, 3790}, {850, 3930}, {780, 4010}, {690, 3980}, {654, 3860}, {630, 3740}, {600, 3620}});
    add("URBAN'T DRIVE", D_AVENUE, true, 7.f, {{1376, 3470}, {1476, 3480}, {1536, 3526}, {1536, 3582}, {1476, 3628}, {1376, 3638}, {1276, 3628}, {1216, 3582}, {1216, 3526}, {1276, 3480}});
    { std::vector<V2> c; for (int i = 0; i < 12; i++) c.push_back({MERC_X + sinf(i * PI / 6) * 58, MERC_Z - cosf(i * PI / 6) * 58}); add("PARK MERCEDES CIRCLE", D_AVENUE, true, 7.f, c); }
    add("SAN HOSE AVENUE", D_AVENUE, false, 8.f, {N(26, 29), {2478, 2900}, {2440, 3040}, {2330, 3190}, {2210, 3310}, {2110, 3450}, {1960, 3570}, {1800, 3650}, {1660, 3740}, {1560, 3830}, {1512, 3950}, N(15, 43)});
    add("BAYSNORE BOULEVARD", D_AVENUE, false, 8.f, {N(31, 29), {3010, 2900}, {3074, 3030}, {3090, 3180}, {3050, 3330}, {3070, 3480}, {3150, 3620}, {3230, 3780}, {3270, 3950}, {3300, 4130}, {3350, 4290}, N(35, 46)});
    add("SHIPYARD ROAD", D_AVENUE, false, 8.f, {N(36, 32), {3610, 3110}, {3730, 3170}, {3850, 3250}, {3990, 3340}, {4120, 3420}, {4190, 3520}, {4150, 3620}, {4030, 3690}, {3880, 3740}, {3740, 3800}, {3600, 3830}, N(36, 40)});
    add("PLEASURE ISLAND LOOP", D_AVENUE, false, 7.f, {{4050, 1448}, {4110, 1448}, {4150, 1410}, {4120, 1340}, {4094, 1240}, {4110, 1140}, {4170, 1106}, {4216, 1150}, {4214, 1260}, {4210, 1350}, {4180, 1420}, {4200, 1448}, {4290, 1448}});
    add("VISTA POINT", D_PARK, false, 8.f, {{1160, 150}, {1160, 92}, {1200, 56}, {1300, 40}, {1420, 26}});
}
void at(const Drive &d, float s, float &x, float &z, float &hx, float &hz) {
    s = clampf(s, 0, d.len()); int lo = 0, hi = (int)d.s.size() - 1; while (hi - lo > 1) { int m = (lo + hi) / 2; if (d.s[m] <= s) lo = m; else hi = m; }
    float l = d.s[hi] - d.s[lo], t = l > 0 ? (s - d.s[lo]) / l : 0; hx = (d.p[hi].x - d.p[lo].x) / std::max(l, 1e-4f); hz = (d.p[hi].z - d.p[lo].z) / std::max(l, 1e-4f);
    x = d.p[lo].x + (d.p[hi].x - d.p[lo].x) * t; z = d.p[lo].z + (d.p[hi].z - d.p[lo].z) * t;
}
float driveDist(float x, float z, int *di, float *so, float maxR, bool stubs) {
    float best = maxR * maxR; bool got = false;
    for (size_t k = 0; k < drives.size(); k++) {
        const Drive &d = drives[k]; float R = sqrtf(best); if (!stubs && d.kind == D_STUB) continue;
        if (x < d.x0 - R || x > d.x1 + R || z < d.z0 - R || z > d.z1 + R) continue;
        for (size_t i = 0; i + 1 < d.p.size();) {
            float ax = d.p[i].x, az = d.p[i].z, q = (x - ax) * (x - ax) + (z - az) * (z - az);
            if (q > (R + 14) * (R + 14)) { size_t skip = (size_t)((sqrtf(q) - R - 7) / 6.6f); if (skip > 1) { i += skip; continue; } }   // points are ~6 m apart: can't get there sooner
            float bx = d.p[i + 1].x - ax, bz = d.p[i + 1].z - az, l2 = bx * bx + bz * bz, t = l2 > 0 ? clampf(((x - ax) * bx + (z - az) * bz) / l2, 0, 1) : 0, ex = ax + bx * t - x, ez = az + bz * t - z, e = ex * ex + ez * ez;
            if (e < best) { best = e; got = true; R = sqrtf(best); if (di) *di = (int)k; if (so) *so = d.s[i] + sqrtf(l2) * t; }
            i++;
        }
    }
    return got ? sqrtf(best) : 1e9f;
}

// ---------------------------------------------------------------- the grid
static uint8_t V[GN][GN], Hh[GN][GN];
bool v(int bx, int bz) { return bx >= 0 && bz >= 0 && bx < GN && bz < GN && V[bz][bx]; }
bool h(int bx, int bz) { return bx >= 0 && bz >= 0 && bx < GN && bz < GN && Hh[bz][bx]; }
static float rh(int a, int b, int s) { return (hash2(a, b, s) & 1023) / 1023.f; }
// does this district want a street here? The avenues out west run long and thin, downtown is a full grid, the warehouse
// blocks south of Markup are double size, the hills and the south side have gaps, so corners come as crossroads, Ts and bends
static int want(bool vert, int bx, int bz, int d) {
    static const int VA[] = {13, 26, 35, 9, 20}, HA[] = {11, 16, 18, 21, 24, 29, 32, 36, 40, 46};   // the big through streets
    if (vert) { for (int a : VA) if (bx == a && !(a == 9 && bz < 24) && !(a == 20 && bz > 22) && !(a == 35 && bz < 19)) return 2; } else for (int a : HA) if (bz == a) return 2;
    if (bx >= 9 && bx <= 13 && bz >= 38 && bz <= 42 && !(vert ? bz == 42 : bx == 13)) return 2;   // Park Mercedes: the spokes need streets to run out to
    float r = rh(bx * 2 + vert, bz, 6161);
    switch (d) {
        case 0: case 3: case 19: case 20: case 21: return 0;
        case 1: return vert ? 1 : ((bz + bx / 6) % 2 == 0);
        case 2: return vert ? 1 : ((bz + bx / 5) % 2 == 0 ? 1 : r < 0.12f);
        case 4: return r > 0.12f;
        case 5: return r > 0.42f;
        case 6: return vert ? r > 0.06f : (bz % 2 == 1 || r < 0.4f);
        case 7: return vert ? (bx % 2 == 0 || r < 0.25f) : (bz % 2 == 0 || r < 0.25f);
        case 8: return vert ? (bx % 2 == 0 || r < 0.2f) : (bz % 2 == 0 || r < 0.35f);
        case 13: return r > 0.12f;
        case 15: return vert ? r > 0.04f : r > 0.16f;
        case 16: return r > 0.3f;
        case 17: return vert ? r > 0.08f : ((bz + bx / 3) % 2 == 0 || r < 0.12f);
        case 18: return vert ? (bx % 2 == 0 || r < 0.5f) : r > 0.2f;
    }
    return 1;
}
struct Edge { int bx, bz; bool vert; };
static uint8_t &E(bool vert, int bx, int bz) { return vert ? V[bz][bx] : Hh[bz][bx]; }
static uint8_t joined[GN][GN];   // a drive starts or ends at this junction, so a street that leads here isn't a dead end
static int deg(int x, int z) { return v(x, z) + v(x, z - 1) + h(x, z) + h(x - 1, z); }
void streets(int (*districtAt)(float, float), bool (*blocked)(float, float)) {
    memset(V, 0, sizeof V); memset(Hh, 0, sizeof Hh); memset(joined, 0, sizeof joined);
    for (auto &q : {V2{10, 40}, V2{13, 40}, V2{11, 39}, V2{12, 39}, V2{11, 41}, V2{12, 41}}) joined[(int)q.z][(int)q.x] = 1;
    for (auto &d : drives) if (!d.loop) for (int k = 0; k < 2; k++) { V2 p = k ? d.p.back() : d.p[0]; int bx = (int)floorf((p.x - 8) / 96 + 0.5f), bz = (int)floorf((p.z - 8) / 96 + 0.5f); if (fabsf(p.x - bx * 96 - 8) + fabsf(p.z - bz * 96 - 8) < 3 && bx >= 0 && bz >= 0 && bx < GN && bz < GN) joined[bz][bx] = 1; }
    for (int bz = 0; bz < GN - 1; bz++) for (int bx = 0; bx < GN - 1; bx++) for (int vert = 0; vert < 2; vert++) {
        float mx = bx * 96 + (vert ? 8.f : 56.f), mz = bz * 96 + (vert ? 56.f : 8.f);
        if (!want(vert, bx, bz, districtAt(mx, mz))) continue;
        bool ok = true; float along = 0;
        for (float t = 4; t < 112 && ok; t += 8) for (float w = -4; w < 24; w += 8) {   // both junctions and the strip between, plus a pavement's width, must be dry and free
            float x = bx * 96 + (vert ? w : t), z = bz * 96 + (vert ? t : w); if (blocked(x, z)) { ok = false; break; }
        }
        if (!ok) continue;
        for (float t = 0; t <= 96; t += 6) { float x = bx * 96 + (vert ? 8.f : 8 + t), z = bz * 96 + (vert ? 8 + t : 8.f); int di = 0; float s = 0, dd = driveDist(x, z, &di, &s, 24); if (dd < drives[di].half + 9) { float hx, hz, px, pz; at(drives[di], s, px, pz, hx, hz); along += 6 * fabsf(vert ? hz : hx) * (fabsf(vert ? hz : hx) > 0.86f ? 2.f : 0.6f); } }
        if (along > 46 && !(joined[bz][bx] || joined[bz + !!vert][bx + !vert])) continue;
        if (along > 90) continue;   // a drive runs right along it: that's the street here
        E(vert, bx, bz) = 1;
    }
    // no dead ends: peel them off until every junction has somewhere else to go
    auto prune = [&]() { bool more = true; while (more) { more = false;
        for (int z = 0; z < GN; z++) for (int x = 0; x < GN; x++) if (deg(x, z) == 1 && !joined[z][x]) { if (v(x, z)) V[z][x] = 0; else if (v(x, z - 1)) V[z - 1][x] = 0; else if (h(x, z)) Hh[z][x] = 0; else Hh[z][x - 1] = 0; more = true; } } };
    prune();
    // one connected network
    static int id[GN][GN]; memset(id, 0, sizeof id); int n = 0, best = 0, bestN = 0; std::vector<int> q;
    for (int z = 0; z < GN; z++) for (int x = 0; x < GN; x++) if (!id[z][x] && deg(x, z)) {
        n++; q.assign(1, z * GN + x); id[z][x] = n;
        for (size_t i = 0; i < q.size(); i++) { int cx = q[i] % GN, cz = q[i] / GN; auto go = [&](int a, int b, bool ok) { if (ok && !id[b][a]) { id[b][a] = n; q.push_back(b * GN + a); } };
            go(cx, cz + 1, v(cx, cz)); go(cx, cz - 1, v(cx, cz - 1)); go(cx + 1, cz, h(cx, cz)); go(cx - 1, cz, h(cx - 1, cz)); }
        if ((int)q.size() > bestN) { bestN = (int)q.size(); best = n; }
    }
    for (int z = 0; z < GN; z++) for (int x = 0; x < GN; x++) if (id[z][x] != best) V[z][x] = Hh[z][x] = 0;
    // ends of streets that stop short of a drive carry on and meet it
    std::vector<Drive> stubs; static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
    auto nearStub = [&](float x, float z) { for (auto &d : stubs) if (x > d.x0 - 26 && x < d.x1 + 26 && z > d.z0 - 26 && z < d.z1 + 26) for (auto &p : d.p) if ((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < 26 * 26) return true; return false; };
    for (int z = 1; z < GN - 1; z++) for (int x = 1; x < GN - 1; x++) {
        if (!deg(x, z)) continue; V2 a = N(x, z);
        for (int d = 0; d < 4; d++) {
            bool on = d == 0 ? v(x, z - 1) : d == 1 ? h(x, z) : d == 2 ? v(x, z) : h(x - 1, z); if (on) continue;
            float hit = -1; int di = -1;
            if (driveDist(a.x, a.z, 0, 0, 20, false) < 17) break;          // the drive goes through this very corner
            for (float t = 14; t < 190; t += 4) {
                float px = a.x + DX[d] * t, pz = a.z + DZ[d] * t; if (blocked(px, pz) || nearStub(px, pz)) break;
                float ux = px + DZ[d] * 10, uz = pz + DX[d] * 10, wx = px - DZ[d] * 10, wz = pz - DX[d] * 10; if (blocked(ux, uz) || blocked(wx, wz)) break;
                int gx = (int)(px / 96), gz = (int)(pz / 96); if (t > 20 && ((fmodf(px, 96) < 17 && v(gx, gz) && DX[d]) || (fmodf(pz, 96) < 17 && h(gx, gz) && DZ[d]))) break;   // ran into another street
                float s; if (driveDist(px, pz, &di, &s, 6, false) < 4) { float qx, qz, hx, hz; at(drives[di], s, qx, qz, hx, hz); if (fabsf(hx * DX[d] + hz * DZ[d]) < 0.86f) hit = t; break; }
            }
            if (hit < 0) continue;
            bool park = drives[di].kind == D_PARK; if (park && a.z >= 2016 && a.z <= 2320 && a.x < 1740 && x % 4 != 1) continue;   // the big park: a gate every few streets, not every one
            Drive st; st.name = ""; st.kind = D_STUB; st.loop = st.traffic = false; st.half = 7.5f;
            int m = std::max(2, (int)(hit / 6)); for (int k = 0; k <= m; k++) st.p.push_back({a.x + DX[d] * hit * k / m, a.z + DZ[d] * hit * k / m}); finish(st); stubs.push_back(st);
        }
    }
    for (auto &d : stubs) drives.push_back(d);
    if (getenv("SF_LOG")) {
        int e = 0; for (int z = 0; z < GN; z++) for (int x = 0; x < GN; x++) e += V[z][x] + Hh[z][x]; printf("CITY streets %d junctions %d stubs %d drives %d\n", e, bestN, (int)stubs.size(), (int)drives.size());
        for (auto &d : drives) if (d.kind != D_STUB && !d.loop) for (int k = 0; k < 2; k++) { V2 p = k ? d.p.back() : d.p[0]; int bx = (int)floorf((p.x - 8) / 96 + 0.5f), bz = (int)floorf((p.z - 8) / 96 + 0.5f); float nd = fabsf(p.x - bx * 96 - 8) + fabsf(p.z - bz * 96 - 8), od = 1e9f;
            for (auto &o : drives) if (&o != &d) for (auto &w : o.p) od = std::min(od, sqrtf((w.x - p.x) * (w.x - p.x) + (w.z - p.z) * (w.z - p.z)));
            printf("  %s %s: junction %.0f deg %d, other drive %.0f\n", d.name, k ? "end" : "start", nd, deg(bx, bz), od); }
    }
}
void plan(std::vector<uint8_t> &o) {
    auto put = [&](const void *d, size_t n) { o.insert(o.end(), (const uint8_t *)d, (const uint8_t *)d + n); }; put(V, sizeof V); put(Hh, sizeof Hh); uint16_t n = 0; for (auto &d : drives) n += d.kind == D_STUB; put(&n, 2); for (auto &d : drives) if (d.kind == D_STUB) { const uint16_t k = (uint16_t)d.p.size(); put(&k, 2); put(d.p.data(), k * sizeof(V2)); }
}
bool plan(const uint8_t *&p, const uint8_t *e, size_t rest) {   // nothing's touched till it's sure that it's all there
    const uint8_t *q = p + sizeof V + sizeof Hh; if (e - p < (long)(sizeof V + sizeof Hh + 2)) return false; uint16_t n, k; memcpy(&n, q, 2); q += 2; std::vector<Drive> st;
    for (int i = 0; i < n; i++) { if (e - q < 2) return false; memcpy(&k, q, 2); q += 2; if (k < 2 || e - q < (long)(k * sizeof(V2))) return false; Drive d; d.name = ""; d.kind = D_STUB; d.loop = d.traffic = false; d.half = 7.5f; d.p.resize(k); memcpy((void *)d.p.data(), q, k * sizeof(V2)); q += k * sizeof(V2); finish(d); st.push_back(d); }
    if ((size_t)(e - q) != rest) return false; memcpy(V, p, sizeof V); memcpy(Hh, p + sizeof V, sizeof Hh); drives.insert(drives.end(), st.begin(), st.end()); p = q; return true;
}
const Sight sights[] = {{"THE FERRY BUILDING", 3363, 1238}, {"THE BALLPARK", 3413, 1684}, {"PIER 69", 2952, 700}, {"GOLDEN BRIDGE", 1160, 450}, {"BAY BRIDGE", 3790, 1448}, {"ALCATRASH", 2590, 212}, {"PLEASURE ISLAND", 4160, 1250},
    {"VISTA POINT", 1240, 60}, {"THE RAINBOW TUNNEL", 1420, 26}, {"THE WINDMILL", 330, 2164}, {"THE GLASSHOUSE", 1564, 2136}, {"STOWAWAY LAKE", 1096, 2136}, {"THE BISON PADDOCK", 760, 2160}, {"THE BANDSHELL", 1360, 2136}, {"THE TEA GARDEN", 1290, 2142},
    {"LAKE MERCEDES", 760, 3740}, {"THE CLIFF RESTAURANT", 206, 1716}, {"FERRO CREEK", 3400, 2744}, {"THE OLD RACETRACK", 1376, 3554}, {"PARK MERCEDES", 1112, 3856}};
const int NSIGHTS = sizeof sights / sizeof sights[0];
static const struct { bool vert; int line; const char *name; } STREETS[] = {{false, 11, "LUMBAGO STREET"}, {false, 16, "CALIFORNICATION STREET"}, {false, 18, "GEEZER BOULEVARD"}, {false, 21, "FULTRON STREET"}, {false, 24, "LINCOLN'T WAY"}, {false, 29, "CESAR SALAD CHAVEZ"},
    {false, 32, "TARAVALUE STREET"}, {false, 36, "SLOTH BOULEVARD"}, {false, 40, "OCEANISH AVENUE"}, {false, 46, "COUNTY LINE ROAD"}, {true, 13, "19TH NERVOUS AVENUE"}, {true, 26, "VAN MESS AVENUE"}, {true, 35, "TURD STREET"}, {true, 9, "SUNSET-ISH BOULEVARD"}, {true, 20, "DIVISADERRIERE"}, {true, 28, "PO-HO STREET"}, {true, 31, "GRUNT AVENUE"},
    {true, 0, "LAST AVENUE"}, {true, 1, "48TH-ISH AVENUE"}, {true, 2, "THE GREAT LOWWAY"}, {true, 3, "FOG AVENUE"}, {true, 4, "WETSUIT WAY"}, {true, 5, "45TH TRY AVENUE"}, {true, 6, "NAPPING AVENUE"}, {true, 7, "TWENTY-NOPE AVENUE"}, {true, 8, "SOURDOUGH ROAD"}, {true, 10, "MOIST AVENUE"}, {true, 11, "SIDE EYE AVENUE"}, {true, 12, "20TH EXCUSE AVENUE"}, {true, 14, "FUNSTONED AVENUE"}, {true, 15, "7TH EX AVENUE"}, {true, 16, "STANYAWN STREET"}, {true, 17, "COLE SLAW STREET"}, {true, 18, "HASHBERRY STREET"}, {true, 19, "BAKED STREET"}, {true, 21, "SCOTT FREE STREET"}, {true, 22, "FILL ME MORE STREET"}, {true, 23, "WEBSTIR STREET"}, {true, 24, "OCTAVIA'S SECRET"}, {true, 25, "GOUGED STREET"}, {true, 27, "POKE STREET"}, {true, 29, "HIDE STREET"}, {true, 30, "JONESING STREET"}, {true, 32, "STOCKED-A-TON STREET"}, {true, 33, "CARNE ASADA STREET"}, {true, 34, "MONTGAMBLERY STREET"}, {true, 36, "FOURTH-ISH STREET"}, {true, 37, "DAY DRINKER STREET"}, {true, 38, "PIER PRESSURE"}, {true, 39, "ILLINOYED STREET"}, {true, 40, "TENNESSEE-SAW"}, {true, 41, "DOCK STREET"}, {true, 42, "BITTER END"},
    {false, 4, "BAY-ISH STREET"}, {false, 5, "MARINARA BOULEVARD"}, {false, 6, "CHEST NUTS STREET"}, {false, 7, "FRANCISCO'S EX STREET"}, {false, 8, "FILBERT'S FAULT"}, {false, 9, "UNION DISPUTE STREET"}, {false, 10, "GREENISH STREET"}, {false, 12, "BROKEWAY"}, {false, 13, "PASSIVE AVENUE"}, {false, 14, "JACKED SON STREET"}, {false, 15, "SACRAMENTAL STREET"}, {false, 17, "PINING STREET"}, {false, 19, "ELLIS D STREET"}, {false, 20, "TURKISH DELIGHT STREET"}, {false, 22, "HAZE STREET"}, {false, 23, "OAKAY STREET"}, {false, 25, "IRVING'S WAY"}, {false, 26, "JUDAH FRUIT STREET"}, {false, 27, "KIRKHAMSTER STREET"}, {false, 28, "LAWTON ORDER STREET"}, {false, 30, "NORIEGRET STREET"}, {false, 31, "ORTEGASP STREET"}, {false, 33, "ULLOAF STREET"}, {false, 34, "VICENTE'S VICE"}, {false, 35, "WAWONAGAIN STREET"}, {false, 37, "YORBAHAHA STREET"}, {false, 38, "ZOO LANE-ISH"}, {false, 39, "WINSTON CHILL STREET"}, {false, 41, "HOLLOW WAY"}, {false, 42, "RANDY OFF STREET"}, {false, 43, "ALEMANIAC BOULEVARD"}, {false, 44, "GENEVA CONVENTION"}, {false, 45, "NAPLES SYRUP STREET"}, {false, 47, "OUT OF BUDGET STREET"}};
static const char *const VANDAL[] = {"L[O]{U}MBA[RD]{GO} STREET", "CALIFORNI[A]{CATION} STREET", "GE[ARY]{EZER} BOULEVARD", "FULT{R}ON STREET", "LINCOLN{'T} WAY", "CESAR {SALAD }CHAVEZ", "TARAVAL{UE} STREET", "SLO[AT]{TH} BOULEVARD", "OCEAN{ISH} AVENUE", "19TH {NERVOUS }AVENUE", "VAN [N]{M}ESS AVENUE", "T[HI]{U}RD STREET", "SUNSET{-ISH} BOULEVARD",
    "DIVISADER[O]{RIERE}", "PO[LK]{-HO} STREET", "GR[A]{U}NT AVENUE", "48TH{-ISH} AVENUE", "THE GREAT [HIGH]{LOW}WAY", "45TH {TRY }AVENUE", "[36TH]{NAPPING} AVENUE", "TWENTY-N[INTH]{OPE} AVENUE", "[22ND]{MOIST} AVENUE", "[21ST]{SIDE EYE} AVENUE", "20TH {EXCUSE }AVENUE", "FUNSTON{ED} AVENUE", "7TH {EX }AVENUE", "STANYA{W}N STREET", "COLE {SLAW }STREET",
    "{H}ASHB[U]{E}R{R}Y STREET", "BAKE[R]{D} STREET", "SCOTT {FREE }STREET", "FILL{ ME }MORE STREET", "WEBST[E]{I}R STREET", "OCTAVIA{'S SECRET}", "GOUG[H]{ED} STREET", "[LARKIN]{POKE} STREET", "H[Y]{I}DE STREET", "JONES{ING} STREET", "STOCK{ED-A-}TON STREET", "[KEARNY]{CARNE ASADA} STREET", "MONTG[OMERY]{AMBLERY} STREET", "FOURTH{-ISH} STREET", "D[RUMM]{AY DRINKER} STREET",
    "PIER{ PRESSURE}", "ILLINO[IS]{YED} STREET", "TENNESSEE{-SAW}", "[WATER]{BITTER} END", "BAY{-ISH} STREET", "MARINA{RA} BOULEVARD", "CHEST{ }NUT{S} STREET", "FRANCISCO{'S EX} STREET", "FILBERT{'S FAULT}", "UNION {DISPUTE }STREET", "GREEN{ISH} STREET", "BRO[AD]{KE}WAY", "PA[CIF]{SS}I[C]{VE} AVENUE", "JACK{ED }SON STREET", "SACRAMENT[O]{AL} STREET", "PIN[E]{ING} STREET",
    "ELLIS {D }STREET", "TURK{ISH DELIGHT} STREET", "HA[YES]{ZE} STREET", "OAK{AY} STREET", "IRVING{'S} WAY", "JUDAH {FRUIT }STREET", "KIRKHAM{STER} STREET", "LAWTON {ORDER }STREET", "NORIEG[A]{RET} STREET", "ORTEG[A]{ASP} STREET", "ULLOA{F} STREET", "VICENTE{'S VICE}", "WAWONA{GAIN} STREET", "YORBA{HAHA} STREET", "ZOO LANE{-ISH}", "WINSTON {CHILL }STREET",
    "RAND[OLPH]{Y OFF} STREET", "ALEMAN[Y]{IAC} BOULEVARD", "GENEVA{ CONVENTION}", "NAPLES {SYRUP }STREET", "{OUT OF }BUDGET STREET", "MARK[ET]{UP} STREET", "THE EMBARCAD[ERO]{ON'T}", "THE [GREAT]{JUST-OK} HIGHWAY", "COLUMBUS{T} AVENUE", "[MASON]{DRIVE-BY} DRIVE", "LINCOLN{'T} BOULEVARD", "PRESID[IO]{ON'T} AVENUE", "PARK PRESID[IO]{ON'T}", "J[FK]{OKE} DRIVE", "MIDDLE DRIVE SOUTH{-ISH}",
    "LAKE MERCED{ES} DRIVE", "URBA[NO]{N'T} DRIVE", "PARK MERCED{ES} CIRCLE", "SAN [J]{H}OSE AVENUE", "BAY[SH]{SN}ORE BOULEVARD"};
const char *signText(const char *n) {
    for (const char *v : VANDAL) { const char *a = v, *b = n; while (*a) { if (*a == '[') { while (*a && *a != ']') a++; if (*a) a++; continue; } if (*a == '{' || *a == '}') { a++; continue; } if (*a != *b) break; a++; b++; } if (!*a && !*b) return v; }
    return n;
}
const char *roadName(float x, float z) {
    int k; if (driveDist(x, z, &k, 0, 16, false) < 14) return drives[k].name; int bx = (int)(x / 96), bz = (int)(z / 96); bool vr = fmodf(x, 96) < 16 && v(bx, bz), hr = fmodf(z, 96) < 16 && h(bx, bz);
    for (auto &q : STREETS) if (q.vert ? (vr && bx == q.line) : (hr && bz == q.line)) return q.name; return "";
}
int driveAt(int bx, int bz, bool &end) {
    if (bx < 0 || bz < 0 || bx >= GN || bz >= GN || !joined[bz][bx]) return -1; V2 a = N(bx, bz);
    for (size_t k = 0; k < drives.size(); k++) { const Drive &d = drives[k]; if (d.loop || !d.traffic) continue; for (int e = 0; e < 2; e++) { V2 p = e ? d.p.back() : d.p[0]; if (fabsf(p.x - a.x) + fabsf(p.z - a.z) < 3) { end = e; return (int)k; } } }
    return -1;
}
// ---------------------------------------------------------------- where did everything go?
static const float OLD[17][2] = {{1000,900},{900,1750},{950,3600},{1200,2380},{2050,2550},{2050,3250},{2900,3150},{3600,3950},{3300,2300},{3520,1550},{3080,1250},{2650,1550},{2950,820},{3480,950},{1950,1000},{2300,1850},{2400,4250}};
void remap(float &x, float &z) {
    int b = 0; float bd = 1e18f; for (int i = 0; i < 17; i++) { float d = (OLD[i][0] - x) * (OLD[i][0] - x) + (OLD[i][1] - z) * (OLD[i][1] - z); if (d < bd) { bd = d; b = i; } }
    x = world::DISTRICTS[b].sx + (x - OLD[b][0]) * 0.8f; z = world::DISTRICTS[b].sz + (z - OLD[b][1]) * 0.8f;
}
}
