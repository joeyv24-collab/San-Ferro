#include <ctype.h>
// Safehouse interiors, CTW-style: step through the door into a little 3D room seen from a fixed camera, walk up
// to the furniture to use it. Whoever in the crew isn't out with you is hanging around inside: talk to them to
// switch to playing them; at the door, pick who's coming out with you (everyone, one, or solo). Anyone left
// behind can be called later with MEET UP.
//   couch       save, sleep 6 hours (heal up, the heat dies down)
//   stash box   the shared stash
//   wardrobe    anything you've bought at Threadz / Clipperz
//   whiteboard  progress board
//   shelf       trophies you've earned
//   door        head out
#include "act.h"
#include "town_art.h"
#include "hud.h"
#include "audio.h"
#include "home.h"
#include <stdlib.h>
#include <algorithm>

namespace home {
static bool on = false; static int house = -1; static float doorX, doorZ, doorH;
static Player me;                       // you, in room space
static Player crewP[econ::CREW];        // whoever's home, in room space
static bool coming[econ::CREW];         // picked at the door
static Mesh room, roomInk; static bool built = false;
static float enterT = 0;
// room space: x -5..5, z -4..4, camera looking in from the front (+z), front wall cut away
struct Spot { float x, z; const char *label; };
enum { S_COUCH, S_STASH, S_WARDROBE, S_BOARD, S_SHELF, S_DOOR, S_FRIDGE, NSPOT };
static const Spot SPOTS[NSPOT] = {{-2.8f, -2.6f, "COUCH: SAVE / SLEEP"}, {3.6f, -2.8f, "STASH BOX"}, {-4.0f, 0.2f, "WARDROBE"},
                                  {0.4f, -3.1f, "WHITEBOARD"}, {4.0f, -0.6f, "TROPHY SHELF"}, {3.9f, 3.1f, "DOOR: HEAD OUT"}, {3.8f, 1.45f, "SAVE YOUR GAME"}};
struct Box { float x0, z0, x1, z1; };
static const Box SOLID[] = {{-4.6f, -3.9f, -1.0f, -3.0f},   // couch
                            {2.9f, -3.9f, 4.4f, -3.1f},     // stash box
                            {-4.9f, -0.8f, -4.4f, 1.2f},    // wardrobe
                            {4.4f, -2.0f, 4.9f, 0.6f},      // shelf
                            {4.3f, 1.0f, 4.9f, 1.75f},      // the mini-fridge
                            {-4.9f, 1.75f, -4.2f, 2.5f},    // the arcade machine
                            {1.60f, -3.9f, 2.34f, -3.02f},  // the cat's tree
                            {-1.2f, -0.6f, 1.2f, 0.6f}};    // coffee table
static const float CREW_POS[econ::CREW][2] = {{-2.2f, -2.0f}, {-3.6f, -1.6f}, {1.6f, 1.6f}};
bool active() { return on; }

// Each safehouse gets a room that fits where it is: a walk-up flat, a brick loft, a waterfront warehouse or a
// downtown penthouse. Same furniture spots in every one (couch, stash, wardrobe, board, shelf, door).
enum { T_WALKUP, T_LOFT, T_WAREHOUSE, T_PENTHOUSE, NTHEME };
static const char *THEME_NAME[NTHEME] = {"WALK-UP", "LOFT", "WATERFRONT WAREHOUSE", "PENTHOUSE"};
static int theme = -1, builtTheme = -1;
static int themeFor(int h) {
    if (h < 0 || h >= (int)prop::houses.size()) return T_WALKUP;
    float x = prop::houses[h].x, z = prop::houses[h].z, wx, wz;
    // the city always has at least one of each: the house nearest the bay is the warehouse, the one nearest
    // downtown (Ferro Financial) is the penthouse
    int nearBay = -1, nearDown = -1; float bd = 1e18f, dd = 1e18f;
    for (int i = 0; i < (int)prop::houses.size(); i++) {
        float hx = prop::houses[i].x, hz = prop::houses[i].z;
        float w = world::nearestCell(hx, hz, world::C_WATER, 400, wx, wz) ? (wx - hx) * (wx - hx) + (wz - hz) * (wz - hz) : 1e17f;
        if (w < bd) { bd = w; nearBay = i; }
        float d = (hx - world::DISTRICTS[9].sx) * (hx - world::DISTRICTS[9].sx) + (hz - world::DISTRICTS[9].sz) * (hz - world::DISTRICTS[9].sz);
        if (d < dd && i != nearBay) { dd = d; nearDown = i; }
    }
    char nm[48]; snprintf(nm, sizeof nm, "%s", prop::houses[h].name); for (char *q = nm; *q; q++) *q = (char)toupper((unsigned char)*q);   // names are written "Mission Loft"
    if (strstr(nm, "WAREHOUSE")) return T_WAREHOUSE;
    if (strstr(nm, "WALK-UP")) return T_WALKUP;
    if (strstr(nm, "LOFT")) return T_LOFT;
    if (strstr(nm, "PENTHOUSE")) return T_PENTHOUSE;
    if (h == nearBay) return T_WAREHOUSE;
    if (h == nearDown) return T_PENTHOUSE;
    if (world::nearestCell(x, z, world::C_WATER, 72, wx, wz)) return T_WAREHOUSE;
    int d = world::districtAt(x, z); if (d < 0) return T_WALKUP;
    world::Style st = world::DISTRICTS[d].style;
    if (st == world::S_TOWER) return T_PENTHOUSE;
    if (st == world::S_MID || st == world::S_WARE) return T_LOFT;
    return T_WALKUP;
}
// Lived in: what four people and no cleaner do to a room
static void dress(MeshBuilder &m, MeshBuilder &mi, int th, int hs, float wh, float bz, RGB couch, RGB wall2) {
    town::Art A(&m, &mi, m4id()); A.iw = 0.03f; const RGB cream = rgb(250, 244, 230), dk = rgb(44, 38, 50), red = rgb(228, 68, 56), yel = rgb(250, 206, 84), teal = rgb(70, 170, 180), pink = rgb(246, 124, 178), wood = rgb(176, 118, 74), grn = rgb(96, 172, 98), steel = rgb(196, 202, 212), lit = rgb(255, 236, 170); const bool posh = th == T_PENTHOUSE;
    // the sofa: three seats, four opinions about cushions
    for (int i = 0; i < 3; i++) A.box(-4.32f + i * 1.04f, 0.5f, -3.52f, -3.34f + i * 1.04f, 0.7f, -2.95f, shade(couch, i & 1 ? 1.12f : 1.2f), true);
    { static const RGB P[4] = {rgb(250, 206, 84), rgb(70, 170, 180), rgb(250, 244, 230), rgb(246, 124, 178)}; for (int i = 0; i < 3; i++) { A.at(m4trans(-4.0f + i * 1.2f, 0.98f, -3.36f) * m4rotz(i == 1 ? 0.5f : -0.25f + i * 0.2f) * m4rotx(-0.35f)); A.blob({0, 0, 0}, {0.3f, 0.27f, 0.12f}, 8, 5, P[(i + hs) & 3], true); A.home(); } }
    { A.box(-3.2f, 0.7f, -3.45f, -2.3f, 0.74f, -2.9f, rgb(130, 90, 170), true); for (int i = 0; i < 3; i++) A.box(-3.1f + i * 0.3f, 0.74f, -3.42f, -3.0f + i * 0.3f, 0.75f, -2.9f, yel); A.quad({-3.2f, 0.2f, -2.88f}, {-2.3f, 0.32f, -2.88f}, {-2.3f, 0.74f, -2.9f}, {-3.2f, 0.74f, -2.9f}, rgb(114, 78, 152)); }
    // lamp by the sofa
    { float x = -4.72f, z = -2.5f; A.cyl({x, 0, z}, 0.26f, 0.22f, 0.07f, 9, dk, true); A.cyl({x, 0.07f, z}, 0.035f, 0.035f, 1.75f, 5, posh ? yel : dk); A.cyl({x, 1.75f, z}, 0.36f, 0.22f, 0.42f, 10, lit, true); A.quad({x - 0.7f, 0.035f, z + 0.9f}, {x + 0.9f, 0.035f, z + 0.9f}, {x + 0.7f, 0.035f, z - 0.4f}, {x - 0.5f, 0.035f, z - 0.4f}, mix(lit, rgb(150, 100, 64), 0.72f)); }
    // coffee table: dinner, breakfast, and the good controller
    { float y = 0.45f; A.at(m4trans(-0.55f, y, 0.02f) * m4roty(0.35f)); A.box(-0.4f, 0, -0.38f, 0.4f, 0.06f, 0.38f, rgb(222, 186, 130), true); A.quad({-0.4f, 0.06f, -0.38f}, {0.4f, 0.06f, -0.38f}, {0.4f, 0.62f, -0.62f}, {-0.4f, 0.62f, -0.62f}, rgb(236, 204, 150)); A.quad({0.4f, 0.06f, -0.38f}, {-0.4f, 0.06f, -0.38f}, {-0.4f, 0.62f, -0.62f}, {0.4f, 0.62f, -0.62f}, rgb(200, 164, 110)); for (int i = 0; i < 6; i++) { float a = i * PI / 4 + 0.4f, b = a + PI / 4; A.tri({0, 0.08f, 0}, {cosf(b) * 0.33f, 0.08f, sinf(b) * 0.33f}, {cosf(a) * 0.33f, 0.08f, sinf(a) * 0.33f}, i & 1 ? rgb(250, 196, 84) : rgb(244, 180, 70), false); A.cyl({cosf((a + b) / 2) * 0.2f, 0.08f, sinf((a + b) / 2) * 0.2f}, 0.05f, 0.05f, 0.015f, 6, red); } A.home();
      A.cyl({0.15f, y, -0.3f}, 0.08f, 0.08f, 0.24f, 8, teal, true); A.cyl({0.36f, y, -0.12f}, 0.08f, 0.08f, 0.24f, 8, red, true); A.at(m4trans(0.2f, y + 0.08f, -0.42f) * m4rotz(PI / 2)); A.home(); A.box(0.52f, y, 0.1f, 1.02f, y + 0.07f, 0.4f, dk, true); A.cyl({0.63f, y + 0.07f, 0.24f}, 0.05f, 0.05f, 0.04f, 6, steel); A.cyl({0.9f, y + 0.07f, 0.24f}, 0.05f, 0.05f, 0.04f, 6, red); A.box(0.6f, y, -0.4f, 1.05f, y + 0.05f, -0.08f, cream, true); A.box(0.64f, y + 0.05f, -0.36f, 1.0f, y + 0.09f, -0.12f, pink, true); for (int i = 0; i < 3; i++) A.box(-1.0f + i * 0.05f, y, 0.34f, -0.72f + i * 0.05f, y + 0.05f + i * 0.02f, 0.5f, i & 1 ? rgb(130, 190, 120) : rgb(150, 206, 140), i == 0); }
    // the rug: a border, diamonds, a fringe
    for (int i = 0; i < 7; i++) { float x = -1.62f + i * 0.54f; for (int e = -1; e <= 1; e += 2) { float z = e * 1.05f; A.quad({x - 0.18f, 0.034f, z}, {x, 0.034f, z + 0.18f}, {x + 0.18f, 0.034f, z}, {x, 0.034f, z - 0.18f}, i & 1 ? red : teal); } } for (int i = 0; i < 16; i++) for (int e = -1; e <= 1; e += 2) A.box(e * 2.28f - 0.09f, 0.005f, -1.55f + i * 0.2f, e * 2.28f + 0.09f, 0.02f, -1.47f + i * 0.2f, cream);
    // the plan
    { float z = bz + 0.07f; A.text("THE PLAN", {-0.02f, 2.2f, z}, {1, 0, 0}, {0, 1, 0}, 0.17f, red, 1.1f); static const char *const T[3] = {"1. ROB BANK", "2. ???", "3. MAKE RENT"}; for (int i = 0; i < 3; i++) A.text(T[i], {-0.12f, 1.88f - i * 0.25f, z}, {1, 0, 0}, {0, 1, 0}, 0.1f, i == 1 ? red : rgb(40, 70, 170)); static const RGB N[4] = {rgb(250, 220, 90), rgb(150, 220, 170), rgb(250, 160, 190), rgb(250, 220, 90)}; for (int i = 0; i < 4; i++) { float x = 0.86f + (i & 1) * 0.36f, y = 2.08f - (i >> 1) * 0.42f; A.box(x - 0.14f, y - 0.15f, z - 0.02f, x + 0.14f, y + 0.15f, z, N[i]); A.box(x - 0.09f, y + 0.02f, z, x + 0.08f, y + 0.045f, z + 0.005f, dk); A.box(x - 0.09f, y - 0.05f, z, x + 0.03f, y - 0.025f, z + 0.005f, dk); } A.pipe({0.86f, 2.08f, z + 0.02f}, {1.22f, 1.66f, z + 0.02f}, 0.012f, red, 3); A.box(-0.7f, 1.0f, z - 0.06f, 0.5f, 1.06f, z + 0.06f, steel, true); for (int i = 0; i < 3; i++) A.box(-0.6f + i * 0.2f, 1.06f, z - 0.02f, -0.46f + i * 0.2f, 1.09f, z + 0.02f, i == 0 ? red : i == 1 ? rgb(40, 70, 170) : dk); }
    // records and something to play them on
    if (th != T_WAREHOUSE) { float x = 0.4f, z = -3.68f; A.box(x - 0.85f, 0, z - 0.22f, x + 0.85f, 0.62f, z + 0.24f, wood, true); for (int i = 0; i < 22; i++) A.box(x - 0.78f + i * 0.071f, 0.08f, z + 0.2f, x - 0.725f + i * 0.071f, 0.5f - (i * 7 % 3) * 0.02f, z + 0.27f, i % 5 == 0 ? red : i % 5 == 1 ? teal : i % 5 == 2 ? cream : i % 5 == 3 ? yel : dk); A.box(x - 0.45f, 0.62f, z - 0.2f, x + 0.25f, 0.72f, z + 0.22f, cream, true); A.cyl({x - 0.12f, 0.72f, z}, 0.19f, 0.19f, 0.03f, 12, dk, true); A.cyl({x - 0.12f, 0.75f, z}, 0.07f, 0.07f, 0.005f, 8, red); A.box(x + 0.4f, 0.62f, z - 0.16f, x + 0.76f, 0.95f, z + 0.16f, dk, true); }
    // stash box: strapped shut, and not very
    for (int e = -1; e <= 1; e += 2) A.box(3.65f + e * 0.45f - 0.06f, 0.02f, -3.13f, 3.65f + e * 0.45f + 0.06f, 0.92f, -3.03f, posh ? yel : rgb(70, 50, 40)); A.box(3.0f, 0.9f, -3.8f, 3.55f, 1.0f, -3.45f, rgb(140, 200, 130), true); A.box(3.2f, 0.9f, -3.82f, 3.3f, 1.01f, -3.43f, cream); A.box(3.1f, 1.0f, -3.74f, 3.5f, 1.09f, -3.5f, rgb(126, 186, 118), true); A.cyl({4.05f, 0.9f, -3.55f}, 0.17f, 0.14f, 0.32f, 8, teal, true); A.blob({4.05f, 1.36f, -3.55f}, {0.24f, 0.22f, 0.24f}, 7, 5, grn, true);
    // wardrobe: shoes on top, sleeve out the door
    A.box(-4.85f, 2.6f, -0.6f, -4.45f, 2.85f, 0.1f, rgb(236, 110, 60), true); A.box(-4.85f, 2.6f, 0.3f, -4.45f, 2.8f, 0.95f, cream, true); A.at(m4trans(-4.34f, 1.7f, 0.2f) * m4rotx(0.12f)); A.box(-0.03f, -0.75f, -0.13f, 0.05f, 0.1f, 0.13f, pink, true); A.home(); for (int i = 0; i < 3; i++) for (int e = 0; e < 2; e++) A.blob({-4.05f, 0.09f, -1.5f + i * 0.34f + e * 0.15f}, {0.19f, 0.09f, 0.065f}, 6, 4, i == 0 ? red : i == 1 ? cream : dk, true);
    for (int e = -1; e <= 1; e += 2) A.box(-4.41f, 0.25f, e > 0 ? 0.32f : -0.7f, -4.37f, 2.4f, e > 0 ? 1.08f : 0.08f, shade(posh ? rgb(240, 240, 236) : wood, 1.12f));
    // the arcade machine that was in the bar until Tuesday
    if (th != T_WAREHOUSE) { float z = 2.12f; A.box(-4.9f, 0, z - 0.36f, -4.25f, 1.0f, z + 0.36f, rgb(60, 60, 130), true); A.box(-4.9f, 1.0f, z - 0.36f, -4.5f, 2.15f, z + 0.36f, rgb(60, 60, 130), true); A.box(-4.52f, 1.86f, z - 0.36f, -4.3f, 2.15f, z + 0.36f, yel, true); A.quad({-4.46f, 1.12f, z + 0.28f}, {-4.46f, 1.12f, z - 0.28f}, {-4.49f, 1.76f, z - 0.28f}, {-4.49f, 1.76f, z + 0.28f}, rgb(24, 30, 60)); static const int IV[5] = {14, 31, 21, 31, 10}; for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) if (IV[r] >> c & 1) A.box(-4.47f, 1.62f - r * 0.07f, z - 0.17f + c * 0.07f, -4.44f, 1.68f - r * 0.07f, z - 0.11f + c * 0.07f, rgb(120, 250, 150)); A.box(-4.47f, 1.18f, z - 0.05f, -4.44f, 1.24f, z + 0.07f, pink); A.cyl({-4.36f, 1.0f, z + 0.14f}, 0.02f, 0.02f, 0.14f, 4, dk); A.blob({-4.36f, 1.17f, z + 0.14f}, {0.05f, 0.05f, 0.05f}, 6, 4, red, true); for (int i = 0; i < 2; i++) A.cyl({-4.36f, 1.0f, z - 0.08f - i * 0.12f}, 0.045f, 0.045f, 0.03f, 6, i ? yel : teal); for (int i = 0; i < 3; i++) A.box(-4.27f, 0.25f, z - 0.3f + i * 0.22f, -4.23f, 0.75f, z - 0.16f + i * 0.22f, i == 0 ? pink : i == 1 ? yel : teal); }
    // the corner jungle
    { float x = -4.35f, z = 3.35f; A.cyl({x, 0, z}, 0.28f, 0.37f, 0.52f, 9, posh ? cream : rgb(226, 116, 70), true); for (int i = 0; i < 11; i++) { float t = i * 2.399f, l = 0.55f + (i % 3) * 0.17f, h = 1.0f + (i % 4) * 0.24f; V3 b = {x, 0.5f, z}, c = {x + cosf(t) * l * 0.6f, h + 0.1f, z + sinf(t) * l * 0.6f}, e = {x + cosf(t) * l * 1.15f, h - 0.12f, z + sinf(t) * l * 1.15f}, s = {-sinf(t) * 0.2f, 0, cosf(t) * 0.2f}; RGB g = i & 1 ? grn : rgb(70, 142, 82); A.pipe(b, c, 0.02f, rgb(80, 130, 70), 3); A.quad(c - s * 0.4f, c + s, e, c - s, g, true); A.quad(c + s * 0.4f, c - s, e, c + s, shade(g, 1.12f), true); V3 dn = {0, -0.02f, 0}, o = {cosf(t) * 0.05f, 0, sinf(t) * 0.05f}; mi.tri(c + s * 1.2f + dn, c - s * 1.2f + dn, e + o + dn, town::INKC); mi.tri(c - s * 1.2f + dn, c + s * 1.2f + dn, e + o + dn, town::INKC); } }
    // fridge: magnets, a final demand, the microwave, and whoever's been photographed lately (saves.cpp)
    { float z = 1.38f; for (int i = 0; i < 3; i++) { const float pz = z - 0.26f + i * 0.17f; A.box(4.265f, 0.90f, pz - 0.065f, 4.295f, 1.07f, pz + 0.065f, cream); A.box(4.255f, 0.95f, pz - 0.045f, 4.27f, 1.05f, pz + 0.045f, i == 1 ? yel : i ? teal : red); } A.box(4.3f, 0, z - 0.37f, 4.95f, 1.15f, z + 0.37f, posh ? steel : rgb(240, 120, 80), true); A.box(4.28f, 0.82f, z - 0.37f, 4.31f, 0.86f, z + 0.37f, dk); A.box(4.24f, 0.5f, z + 0.22f, 4.3f, 0.78f, z + 0.28f, cream, true); A.box(4.27f, 0.3f, z - 0.2f, 4.3f, 0.66f, z + 0.08f, cream); A.box(4.26f, 0.56f, z - 0.16f, 4.28f, 0.61f, z + 0.02f, red); A.box(4.38f, 1.15f, z - 0.3f, 4.93f, 1.5f, z + 0.3f, dk, true); A.box(4.36f, 1.2f, z - 0.24f, 4.39f, 1.45f, z + 0.12f, rgb(255, 214, 120)); for (int i = 0; i < 2; i++) A.box(4.45f, 1.5f + i * 0.13f, z - 0.18f, 4.85f, 1.62f + i * 0.13f, z + 0.18f, i ? teal : yel, true); }
    // the door: a frame, three locks, a mat with a point of view
    A.box(4.92f, 0, 2.38f, 5.0f, 2.42f, 2.5f, cream, true); A.box(4.92f, 0, 3.7f, 5.0f, 2.42f, 3.82f, cream, true); A.box(4.92f, 2.3f, 2.38f, 5.0f, 2.44f, 3.82f, cream, true); for (int i = 0; i < 3; i++) A.box(4.9f, 1.3f + i * 0.22f, 3.36f, 4.96f, 1.4f + i * 0.22f, 3.56f, i & 1 ? steel : yel); A.text("OH NO", {4.45f, 0.04f, 3.1f}, {0, 0, -1}, {-1, 0, 0}, 0.24f, cream, 1.2f);
    // pictures on the left wall, bunting of whoever's laundry
    { auto pic = [&](float z, float y, float w, float h, int k) { A.box(-5.0f, y, z - w, -4.95f, y + h, z + w, posh ? yel : dk, true); static const RGB BG[4] = {rgb(250, 160, 80), rgb(120, 200, 210), rgb(246, 150, 190), rgb(250, 220, 120)}; A.quad({-4.94f, y + 0.06f, z + w - 0.06f}, {-4.94f, y + 0.06f, z - w + 0.06f}, {-4.94f, y + h - 0.06f, z - w + 0.06f}, {-4.94f, y + h - 0.06f, z + w - 0.06f}, BG[(k + hs) & 3]); if (k & 1) { A.quad({-4.93f, y + 0.06f, z + w - 0.06f}, {-4.93f, y + 0.06f, z - w + 0.06f}, {-4.93f, y + h * 0.5f, z - w * 0.2f}, {-4.93f, y + h * 0.36f, z + w - 0.06f}, rgb(60, 110, 130)); } else { A.at(m4trans(-4.92f, y + h * 0.55f, z) * m4rotz(-PI / 2)); A.cyl({0, 0, 0}, w * 0.5f, w * 0.5f, 0.01f, 12, k ? red : cream); A.home(); } }; pic(-2.6f, 1.5f, 0.42f, 0.95f, 0); pic(-1.55f, 1.75f, 0.3f, 0.6f, 1); pic(3.2f, 1.7f, 0.42f, 0.8f, 3); }
    for (int i = 0; i < 12; i++) { float t = (i + 0.5f) / 12, x = lerpf(-4.95f, 4.95f, t), y = wh - 0.18f - fabsf(sinf(t * PI * 3)) * 0.26f, z = -3.82f; A.blob({x, y - 0.06f, z}, {0.055f, 0.07f, 0.055f}, 6, 4, i % 3 == 0 ? rgb(255, 150, 120) : i % 3 == 1 ? lit : rgb(150, 230, 210), true); if (i) { float t0 = (i - 0.5f) / 12; A.pipe({lerpf(-4.95f, 4.95f, t0), wh - 0.18f - fabsf(sinf(t0 * PI * 3)) * 0.26f, z}, {x, y, z}, 0.012f, dk, 3); } }
    // the floor, honestly
    A.at(m4trans(2.9f, 0.09f, -0.6f) * m4roty(0.6f)); A.box(-0.5f, 0, -0.14f, 0.5f, 0.04f, 0.14f, pink, true); for (int e = -1; e <= 1; e += 2) for (int q = -1; q <= 1; q += 2) A.blob({e * 0.34f, -0.03f, q * 0.1f}, {0.05f, 0.05f, 0.03f}, 6, 4, cream, false); A.home();
    { static const float SK[4][3] = {{-2.9f, 1.9f, 0.4f}, {-2.6f, 2.3f, 2.0f}, {1.9f, -2.2f, 1.1f}, {3.2f, 1.0f, 2.7f}}; for (int i = 0; i < 4; i++) { A.at(m4trans(SK[i][0], 0.01f, SK[i][1]) * m4roty(SK[i][2])); A.box(-0.06f, 0, -0.18f, 0.06f, 0.05f, 0.12f, i & 1 ? cream : red, true); A.box(-0.06f, 0, 0.12f, 0.16f, 0.05f, 0.23f, i & 1 ? red : cream, true); A.home(); } }
    if (th == T_LOFT) { A.at(m4trans(-0.55f, 0, -3.72f) * m4rotx(-0.16f)); A.blob({0, 0.42f, 0}, {0.3f, 0.34f, 0.1f}, 8, 5, red, true); A.blob({0, 0.82f, 0}, {0.23f, 0.24f, 0.1f}, 8, 5, red, true); A.box(-0.04f, 0.9f, 0.03f, 0.04f, 1.8f, 0.09f, wood, true); A.box(-0.08f, 1.8f, 0.03f, 0.08f, 2.0f, 0.09f, dk, true); A.home(); }
    if (th == T_WAREHOUSE) {   // crates, drums, the life ring off something that sank
        A.box(-4.85f, 0, 1.6f, -3.85f, 0.9f, 2.6f, rgb(206, 150, 92), true); A.box(-4.75f, 0.9f, 1.8f, -3.95f, 1.6f, 2.5f, rgb(222, 170, 110), true); A.text("SOCKS?", {-4.35f, 1.62f, 2.32f}, {1, 0, 0}, {0, 0, -1}, 0.2f, red, 1.2f); for (int i = 0; i < 2; i++) { float x = -3.2f + i * 0.78f, z = 2.7f + i * 0.35f; RGB c = i ? red : rgb(60, 134, 200); A.cyl({x, 0, z}, 0.35f, 0.35f, 0.95f, 12, c, true); for (float h : {0.3f, 0.62f}) A.cyl({x, h, z}, 0.375f, 0.375f, 0.05f, 12, shade(c, 0.75f)); A.cyl({x, 0.95f, z}, 0.29f, 0.29f, 0.01f, 12, shade(c, 0.8f)); }
        { V3 p[13]; float r[13]; for (int i = 0; i < 13; i++) { float t = i * PI / 6; p[i] = {4.9f, 2.25f + sinf(t) * 0.36f, 1.95f + cosf(t) * 0.36f}; r[i] = 0.1f; } A.tube(p, r, 13, 6, [&](int k, int) { return (k / 3) & 1 ? cream : red; }); }
        A.at(m4trans(2.35f, 0, -3.6f)); A.cyl({0, 0.02f, 0}, 0.34f, 0.34f, 0.1f, 10, dk, true); A.cyl({0, 0.14f, 0}, 0.34f, 0.34f, 0.1f, 10, dk, true); A.home(); for (int i = 0; i < 5; i++) A.box(-2.0f + i * 0.35f, 2.95f, -3.86f, -1.8f + i * 0.35f, 3.1f, -3.84f, i & 1 ? dk : yel); }
    if (posh) { A.blob({3.45f, 1.42f, 1.5f}, {0.16f, 0.1f, 0.16f}, 7, 4, yel, true); A.cyl({3.45f, 1.12f, 1.5f}, 0.1f, 0.03f, 0.22f, 6, cream, true); for (int i = 0; i < 2; i++) { float x = 2.2f + i * 1.0f; A.cyl({x, 0, 2.25f}, 0.2f, 0.2f, 0.04f, 8, yel, true); A.cyl({x, 0.04f, 2.25f}, 0.04f, 0.04f, 0.6f, 5, yel); A.cyl({x, 0.64f, 2.25f}, 0.22f, 0.22f, 0.12f, 9, red, true); } }
    (void)wall2;
}
// out of the window: what time it is, and what it's doing
static bool dark() { const float h = minutes / 60.f; return h < 6.4f || h > 19.2f; }
static RGB outside() {
    static const struct { float h; RGB c; } K[] = {{0, {34, 42, 92}}, {5, {34, 42, 92}}, {6.2f, {236, 150, 140}}, {7.6f, {176, 208, 232}}, {10, {132, 200, 240}}, {16.5f, {132, 200, 240}}, {18.3f, {252, 162, 92}}, {19.3f, {204, 96, 120}}, {20.4f, {70, 60, 124}}, {21.2f, {34, 42, 92}}, {24, {34, 42, 92}}};
    const float h = clampf(minutes / 60.f, 0, 23.99f); int i = 0; while (h >= K[i + 1].h) i++; RGB c = mix(K[i].c, K[i + 1].c, (h - K[i].h) / (K[i + 1].h - K[i].h)); return mix(c, shade(rgb(150, 166, 184), dark() ? 0.35f : 1), clampf(weather::gloom() + weather::amount(weather::OVERCAST) * 0.5f, 0, 0.75f));
}
static int builtAt = -1; static int hourNow() { return (int)(minutes / 60) * 4 + weather::state(); }
static void build(int th, int hs) {
    const bool nt = dark(); const RGB sky = outside(), pane = nt ? rgb(255, 220, 120) : mix(sky, rgb(255, 255, 255), 0.55f); builtAt = hourNow();   // town lights after dark, clouds by day
    MeshBuilder m;
    RGB ink = hud::INK;
    RGB wall, wall2, floorC, couch, rug1, rug2;
    switch (th) {
    case T_LOFT:      wall = rgb(170, 80, 60);   wall2 = rgb(150, 70, 55);   floorC = rgb(130, 128, 124); couch = rgb(120, 70, 40);  rug1 = rgb(40, 90, 120); rug2 = rgb(230, 200, 120); break;
    case T_WAREHOUSE: wall = rgb(120, 150, 160); wall2 = rgb(100, 130, 140); floorC = rgb(115, 112, 105); couch = rgb(90, 110, 60);  rug1 = rgb(160, 60, 40); rug2 = rgb(220, 170, 60); break;
    case T_PENTHOUSE: wall = rgb(238, 236, 230); wall2 = rgb(220, 218, 214); floorC = rgb(225, 220, 210); couch = rgb(32, 26, 23);  rug1 = rgb(200, 170, 100); rug2 = rgb(245, 240, 230); break;
    default:          wall = rgb(230, 196, 150); wall2 = rgb(200, 160, 120); floorC = rgb(150, 100, 64);  couch = rgb(60, 110, 160); rug1 = rgb(170, 50, 70); rug2 = rgb(220, 180, 90); break;
    }
    if (th == T_WALKUP || th == T_LOFT) {   // every flat is decorated a little differently
        static const RGB WP[] = {rgb(230, 196, 150), rgb(170, 205, 190), rgb(235, 190, 200), rgb(221, 202, 172), rgb(240, 220, 150)};
        static const RGB CO[] = {rgb(60, 110, 160), rgb(170, 60, 60), rgb(70, 140, 90), rgb(206, 92, 40), rgb(200, 130, 50)};
        int k = (hs * 7 + 3) % 5;
        if (th == T_WALKUP) { wall = WP[k]; wall2 = shade(WP[k], 0.85f); }
        couch = CO[(hs * 3 + 1) % 5]; rug1 = CO[(hs * 3 + 3) % 5];
    }
    // floor: planks (walk-up), concrete slabs (loft / warehouse), marble tiles (penthouse)
    if (th == T_PENTHOUSE) { for (int i = 0; i < 5; i++) for (int k = 0; k < 4; k++) m.box(-5 + i * 2, -0.05f, -4 + k * 2, -5 + i * 2 + 1.96f, 0, -4 + k * 2 + 1.96f, (i + k) % 2 ? floorC : rgb(200, 196, 190)); }
    else if (th == T_WALKUP) { for (int i = 0; i < 10; i++) m.box(-5 + i, -0.05f, -4, -5 + i + 0.97f, 0, 4, i % 2 ? floorC : shade(floorC, 0.92f)); }
    else { for (int i = 0; i < 4; i++) m.box(-5 + i * 2.5f, -0.05f, -4, -5 + i * 2.5f + 2.47f, 0, 4, i % 2 ? floorC : shade(floorC, 0.95f));
           if (th == T_WAREHOUSE) for (int k = 0; k < 5; k++) m.box(-4.8f + k * 0.5f, 0, 3.3f - k * 0.5f, -4.5f + k * 0.5f, 0.012f, 3.6f - k * 0.5f, rgb(240, 200, 40)); }
    m.box(-2.2f, 0, -1.6f, 2.2f, 0.02f, 1.6f, rug1); m.box(-1.9f, 0.02f, -1.3f, 1.9f, 0.03f, 1.3f, rug2);
    // walls: back, left, right (front cut away for the camera) with ink caps
    float wh = th == T_WALKUP ? 3.2f : 3.6f;
    if (th != T_PENTHOUSE) m.box(-5.2f, 0, -4.3f, 5.2f, wh, -4.0f, wall);
    m.box(-5.25f, wh, -4.35f, 5.25f, wh + 0.1f, -3.95f, ink);
    m.box(-5.3f, 0, -4.3f, -5.0f, wh, 4.0f, wall2); m.box(-5.35f, wh, -4.3f, -4.95f, wh + 0.1f, 4.0f, ink);
    m.box(5.0f, 0, -4.3f, 5.3f, wh, 4.0f, wall2); m.box(4.95f, wh, -4.3f, 5.35f, wh + 0.1f, 4.0f, ink);
    if (th == T_WALKUP) {
        m.box(-5.2f, 0, -3.99f, 5.2f, 0.25f, -3.95f, rgb(120, 80, 50));    // skirting
        for (int k = 0; k < 9; k++) if (k != 4) m.box(-4.8f + k * 1.2f, 0.3f, -3.99f, -4.6f + k * 1.2f, wh - 0.1f, -3.98f, shade(wall, 0.93f));   // wallpaper stripes
        for (int s = -1; s <= 1; s += 2) { m.box(s * 2.0f - 0.9f, 1.3f, -3.98f, s * 2.0f + 0.9f, 2.6f, -3.96f, sky); m.box(s * 2.0f - 0.95f, 1.25f, -3.97f, s * 2.0f + 0.95f, 1.32f, -3.94f, ink);
            for (int k = 0; k < 4; k++) if (nt) m.box(s * 2.0f - 0.7f + k * 0.4f, 1.4f + (k % 2) * 0.3f, -3.96f, s * 2.0f - 0.6f + k * 0.4f, 1.55f + (k % 2) * 0.3f, -3.95f, pane); else if (k < 2) m.box(s * 2.0f - 0.7f + k * 0.62f, 2.0f + k * 0.26f, -3.96f, s * 2.0f - 0.02f + k * 0.62f, 2.12f + k * 0.26f, -3.95f, pane); }
        m.box(1.9f, 0.3f, -3.95f, 3.1f, 0.9f, -3.8f, rgb(210, 210, 215));  // radiator
    } else if (th == T_LOFT) {
        for (int r = 0; r < 9; r++) m.box(-5.2f, 0.4f * r, -3.99f, 5.2f, 0.4f * r + 0.05f, -3.97f, rgb(200, 190, 175));   // mortar courses
        for (int s = -1; s <= 1; s += 2) {   // tall steel-frame factory windows
            m.box(s * 2.4f - 1.3f, 0.9f, -3.97f, s * 2.4f + 1.3f, 3.2f, -3.95f, nt ? mix(sky, rgb(60, 80, 120), 0.5f) : sky);
            for (int k = 0; k < 4; k++) m.box(s * 2.4f - 1.3f + k * 0.866f, 0.9f, -3.95f, s * 2.4f - 1.25f + k * 0.866f, 3.2f, -3.93f, rgb(40, 40, 46));
            for (int k = 0; k < 4; k++) m.box(s * 2.4f - 1.3f, 0.9f + k * 0.76f, -3.95f, s * 2.4f + 1.3f, 0.95f + k * 0.76f, -3.93f, rgb(40, 40, 46));
        }
        for (int k = 0; k < 2; k++) m.box(-5.0f, wh - 0.35f, -4.0f + k * 1.1f, 5.0f, wh - 0.05f, -3.7f + k * 1.1f, rgb(110, 75, 50));   // ceiling beams
        m.box(-5.0f, 2.9f, -3.9f, 5.0f, 3.0f, -3.8f, rgb(150, 150, 155));   // pipe
        for (int k = 0; k < 10; k++) m.box(-4.5f + k, 2.75f - (k % 2) * 0.1f, -3.7f, -4.4f + k, 2.85f - (k % 2) * 0.1f, -3.6f, k % 3 ? rgb(255, 220, 120) : rgb(255, 120, 80));   // string lights
    } else if (th == T_WAREHOUSE) {
        for (int k = 0; k < 21; k++) m.box(-5.1f + k * 0.5f, 0, -3.99f, -4.9f + k * 0.5f, wh, -3.94f, shade(wall, 0.85f));   // corrugated ribs
        m.box(-1.6f, 0, -3.93f, 1.6f, 2.8f, -3.9f, rgb(190, 180, 150)); m.box(-1.7f, 2.8f, -3.93f, 1.7f, 3.0f, -3.88f, rgb(240, 190, 30));   // roll-up door
        for (int k = 0; k < 7; k++) m.box(-1.6f, 0.4f * k, -3.9f, 1.6f, 0.4f * k + 0.04f, -3.88f, rgb(150, 140, 120));
        for (int k = 0; k < 2; k++) m.box(-5.0f, wh - 0.3f, -3.9f + k * 1.1f, 5.0f, wh - 0.1f, -3.7f + k * 1.1f, rgb(90, 90, 95));   // trusses
    } else {   // penthouse: a glass wall onto the skyline
        m.box(-5.2f, 0, -4.32f, 5.2f, wh, -4.3f, sky);
        static const float SK[] = {1.4f, 2.6f, 1.9f, 3.3f, 2.2f, 1.6f, 2.9f, 2.0f, 2.5f, 1.5f};
        for (int k = 0; k < 10; k++) {
            float x0 = -5.1f + k * 1.03f, h = SK[k] * 0.8f;
            m.box(x0, 0.2f, -4.29f, x0 + 0.95f, h, -4.27f, nt ? rgb(20, 24, 50) : mix(sky, k & 1 ? rgb(96, 116, 146) : rgb(120, 128, 150), 0.7f));
            for (int w = 0; w < 4; w++) if ((k * 3 + w) % 3) m.box(x0 + 0.15f + (w % 2) * 0.4f, 0.5f + (w / 2) * 0.45f, -4.265f, x0 + 0.35f + (w % 2) * 0.4f, 0.65f + (w / 2) * 0.45f, -4.26f, nt ? rgb(255, 220, 130) : mix(sky, rgb(70, 88, 120), 0.6f));
        }
        for (int k = 0; k <= 5; k++) m.box(-5.2f + k * 2.06f, 0, -4.3f, -5.1f + k * 2.06f, wh, -4.2f, rgb(200, 200, 205));   // mullions
        m.box(1.6f, 0, 1.2f, 3.8f, 1.05f, 1.8f, rgb(40, 40, 46)); m.box(1.55f, 1.05f, 1.15f, 3.85f, 1.12f, 1.85f, rgb(240, 236, 228));   // bar
        for (int k = 0; k < 3; k++) m.box(1.9f + k * 0.7f, 1.12f, 1.4f, 2.0f + k * 0.7f, 1.45f, 1.5f, k == 1 ? rgb(60, 160, 90) : rgb(150, 80, 40));   // bottles
    }
    size_t f0 = m.v.size(); MeshBuilder mi;   // furniture from here on gets an outline
    // couch (back left)
    m.box(-4.6f, 0, -3.9f, -1.0f, 0.55f, -3.0f, couch); m.box(-4.6f, 0.55f, -3.9f, -1.0f, 1.2f, -3.55f, shade(couch, 0.85f));
    m.box(-4.7f, 0, -3.9f, -4.4f, 0.85f, -3.0f, shade(couch, 0.85f)); m.box(-1.2f, 0, -3.9f, -0.9f, 0.85f, -3.0f, shade(couch, 0.85f));
    // stash box (back right): a padlocked chest (a steel locker in the penthouse)
    RGB chest = th == T_PENTHOUSE ? rgb(90, 95, 110) : rgb(120, 80, 45);
    m.box(2.9f, 0, -3.9f, 4.4f, 0.75f, -3.1f, chest); m.box(2.85f, 0.75f, -3.95f, 4.45f, 0.9f, -3.05f, shade(chest, 0.82f));
    m.box(3.55f, 0.45f, -3.1f, 3.75f, 0.7f, -3.05f, rgb(230, 200, 80));
    // whiteboard (back centre; on an easel in front of the glass in the penthouse, beside the roll-up door in the warehouse)
    float bz = th == T_PENTHOUSE ? -3.6f : th == T_WAREHOUSE ? -3.86f : -3.98f;
    if (th == T_PENTHOUSE) { m.box(-0.4f, 0, bz - 0.05f, -0.3f, 1.1f, bz, rgb(60, 60, 66)); m.box(1.2f, 0, bz - 0.05f, 1.3f, 1.1f, bz, rgb(60, 60, 66)); }
    m.box(-0.8f, 1.1f, bz, 1.6f, 2.5f, bz + 0.05f, rgb(245, 245, 240)); m.box(-0.85f, 1.05f, bz - 0.01f, 1.65f, 2.55f, bz + 0.01f, rgb(150, 150, 155));
    // wardrobe (left wall)
    RGB wd = th == T_PENTHOUSE ? rgb(240, 240, 236) : th == T_WAREHOUSE ? rgb(90, 110, 90) : rgb(140, 90, 60);
    m.box(-4.9f, 0, -0.8f, -4.4f, 2.6f, 1.2f, wd); m.box(-4.4f, 0.1f, 0.18f, -4.38f, 2.5f, 0.22f, ink);
    m.box(-4.38f, 1.2f, -0.05f, -4.34f, 1.4f, 0.05f, rgb(230, 200, 80)); m.box(-4.38f, 1.2f, 0.35f, -4.34f, 1.4f, 0.45f, rgb(230, 200, 80));
    // trophy shelf (right wall): planks; trophies are drawn live
    RGB pl = th == T_PENTHOUSE ? rgb(60, 60, 66) : rgb(110, 75, 45);
    for (int k = 0; k < 3; k++) m.box(4.4f, 0.6f + k * 0.8f, -2.0f, 4.9f, 0.68f + k * 0.8f, 0.6f, pl);
    m.box(4.85f, 0, -2.0f, 4.9f, 2.4f, 0.6f, shade(pl, 0.8f));
    // coffee table, plant, the door (front right, on the right wall)
    RGB tb = th == T_PENTHOUSE ? rgb(250, 250, 248) : th == T_LOFT ? rgb(70, 70, 75) : rgb(90, 60, 40);
    m.box(-1.2f, 0, -0.6f, 1.2f, 0.45f, 0.6f, tb);
    m.box(4.96f, 0, 2.5f, 5.0f, 2.3f, 3.7f, th == T_WAREHOUSE ? rgb(90, 95, 100) : rgb(120, 70, 40)); m.box(4.93f, 1.0f, 3.4f, 4.96f, 1.15f, 3.55f, rgb(230, 200, 80));
    m.box(4.0f, 0.01f, 2.6f, 4.9f, 0.03f, 3.6f, rgb(80, 120, 80));   // doormat
    world::inkShell(m, f0, mi, 0.035f); dress(m, mi, th, hs, wh, bz, couch, wall2);
    room.free(); room.upload(m); roomInk.free(); roomInk.upload(mi); built = true; builtTheme = th * 1000 + hs;
}
static bool blocked(float x, float z) {
    if (x < -4.7f || x > 4.7f || z < -3.6f || z > 3.7f) return true;
    for (auto &b : SOLID) if (x > b.x0 - 0.3f && x < b.x1 + 0.3f && z > b.z0 - 0.3f && z < b.z1 + 0.3f) return true;
    return false;
}
static const float TX = 1.97f, TZ = -3.40f; static float petted = 9; static bool catNear() { const float dx = TX - me.x, dz = TZ + 0.55f - me.z; return dx * dx + dz * dz < 0.95f * 0.95f; }
#include "homelife.inc"
static int crewNear() {
    for (int i = 0; i < econ::CREW; i++) if (i != econ::who && crew::atHome(i) && life[i].st != L_AWAY && life[i].st != L_LEAVE) { float dx = crewP[i].x - me.x, dz = crewP[i].z - me.z; if (dx * dx + dz * dz < 1.35f * 1.35f) return i; }
    return -1;
}
static bool onCouch(int i) { return life[i].act <= HA_NAP && life[i].st >= L_SETTLE && life[i].st <= L_RISE; }
static int spotNear() {
    for (int i = 0; i < NSPOT; i++) { float dx = SPOTS[i].x - me.x, dz = SPOTS[i].z - me.z; const float r = i == S_DOOR ? 1.6f : i == S_FRIDGE ? 1.05f : 1.3f; if (dx * dx + dz * dz < r * r) return i; }   // (the door's what you meant if you're anywhere near it: the save spot's right next to it)
    return -1;
}
static int talkable() {   // her, unless you're closer to whatever she's stood next to. On the couch it's always her: the couch comes with her
    const int c = crewNear(), s = spotNear(); if (c < 0 || s < 0 || onCouch(c)) return c; return hypotf(SPOTS[s].x - me.x, SPOTS[s].z - me.z) - 0.45f < hypotf(crewP[c].x - me.x, crewP[c].z - me.z) ? -1 : c;   // (the wardrobe can't come to you; she can)
}
void enter(int h) {
    house = h; on = true; enterT = 0;
    doorX = P.x; doorZ = P.z; doorH = P.h;
    const int with = crew::comeInside(P.x, P.z);   // partners right behind you follow you in
    me = Player(); me.x = SPOTS[S_DOOR].x - 0.6f; me.z = SPOTS[S_DOOR].z - 0.4f; me.h = PI * 1.25f;
    theme = themeFor(h); setLives(with);
    for (int i = 0; i < econ::CREW; i++) coming[i] = false;
    if (!built || builtTheme != theme * 1000 + h) build(theme, h);
    int c = rob::bankCash(); if (c > 0) { char b[48]; snprintf(b, sizeof b, "LAUNDERED $%d", c); showPopup(b); }
    kirby::rested(); petted = 9; prop::autosave(h);
    audio::ui(1);
}
static void leave(int mode) {   // mode: 0 solo, 1 everyone, 2+ = just crew member (mode-2)
    for (int i = 0; i < econ::CREW; i++) {
        if (i == econ::who || !crew::atHome(i)) continue;
        bool go = mode == 1 || mode == 2 + i;
        if (go) crew::joinFromHome(i, doorX, doorZ);
    }
    on = false; prop::autosave(house);
    P.x = doorX; P.z = doorZ; P.y = world::height(doorX, doorZ); P.h = doorH + PI;
    audio::ui(1);
}
static int doorOpt[6], nDoor = 0;
static void doorPick(int c) { if (c < 0 || c >= nDoor) return; leave(doorOpt[c]); }
static void openDoor() {
    std::vector<act::Item> it; nDoor = 0;
    auto add = [&](const char *l, int mode) { act::Item x{}; snprintf(x.label, 44, "%s", l); x.enabled = true; it.push_back(x); doorOpt[nDoor++] = mode; };
    int home = 0, last = -1; for (int i = 0; i < econ::CREW; i++) if (i != econ::who && crew::atHome(i)) { home++; last = i; }
    if (home == 0) { leave(0); return; }
    add("GO SOLO", 0);
    if (home >= 2) add("BRING EVERYONE", 1);
    char b[44];
    for (int i = 0; i < econ::CREW; i++) if (i != econ::who && crew::atHome(i)) { snprintf(b, sizeof b, home >= 2 ? "BRING %s ONLY" : "BRING %s", crew::name(i)); add(b, 2 + i); }
    (void)last;
    act::openMenu("HEADING OUT", it, doorPick, "X PICK   O STAY IN   (CALL THE REST LATER: MEET UP)");
}
static void couchPick(int c) {
    if (c == 0) ui::openSaves(house);
    else if (c == 1) {
        minutes += 360; if (minutes >= 1440) { minutes -= 1440; day++; }
        P.health = jobs::maxHealth(); police::reset(); setLives(0);
        showPopup("SLEPT 6 HOURS - HEALED UP, THE HEAT DIED DOWN");
    }
}
static void boardPick(int) {}
static int talkTo = -1;
static void crewPick(int c) {
    if (c == 3 && talkTo >= 0 && onCouch(talkTo)) { couchPick(1); return; }
    if (c == 1 && talkTo >= 0) { biz::openWardrobe(talkTo); return; }
    if (c == 2 && talkTo >= 0 && crew::atHome(talkTo)) { leave(2 + talkTo); return; }
    if (c == 0 && talkTo >= 0) {
        int old = econ::who; const V3 at = life[talkTo].st == L_WALK ? V3{crewP[talkTo].x, 0, crewP[talkTo].z} : standAt(life[talkTo]);   // on her feet, if she was lying down
        crew::homeSwap(talkTo);
        // you take their spot in the room, they take yours
        const Player t = me; me = Player(); me.x = at.x; me.z = at.z; me.h = crewP[talkTo].h; crewP[old] = t; crewP[old].speed = 0; crewP[old].walkW = 0; crewP[old].y = 0; life[talkTo] = Life(); life[old] = Life(); goDo(old);
        char b[48]; snprintf(b, sizeof b, "YOU'RE PLAYING %s", crew::name(talkTo)); showPopup(b);
    }
}
static void trophies(std::vector<act::Item> &it) {
    auto add = [&](const char *l, bool got) { act::Item x{}; snprintf(x.label, 44, "%s", l); snprintf(x.right, 24, got ? "EARNED" : "-"); x.enabled = false; it.push_back(x); };
    for (int j = 0; j < NJOBS; j++) { char b[44]; snprintf(b, sizeof b, "%s GOLD", jobs::name(j)); add(b, jobs::gold(j)); }
    int owned = 0; for (auto &h : prop::houses) owned += h.owned;
    add("KEY TO THE CITY (ALL SAFEHOUSES)", owned == (int)prop::houses.size()); add("SAN FERRO, ALL OF IT (100%)", ui::complete() >= 1);
}
void update(const Input &in, float dt) {
    enterT += dt; petted += dt;
    // walk: the camera never moves, so the stick maps straight onto the room
    float mx = in.lx, mz = in.ly, mag = sqrtf(mx * mx + mz * mz);
    float target = mag < 0.15f ? 0 : (in.held & B_CROSS) ? 4.5f : 2.8f * std::min(1.f, mag);
    me.speed = approach(me.speed, target, 20 * dt);
    if (mag > 0.15f) {
        me.h = wrapAngle(me.h + wrapAngle(atan2f(mx, mz) - me.h) * clampf(12 * dt, 0, 1));
        float nx = me.x + mx / mag * me.speed * dt, nz = me.z + mz / mag * me.speed * dt;
        if (!blocked(nx, me.z)) me.x = nx;
        if (!blocked(me.x, nz)) me.z = nz;
    }
    me.walkW = approach(me.walkW, me.speed > 0.3f ? 1.f : 0.f, 6 * dt);
    me.animT += dt * clampf(me.speed / 2.4f, 0.6f, 2.6f); me.idleT += dt;
    minutes += dt; if (minutes >= 1440) { minutes -= 1440; day++; }   // the day goes on without you
    lives(dt);
    if ((in.pressed & B_SQUARE) && enterT > 0.3f) { ui::openSaves(house); return; }   // from anywhere in the room: there's always somebody sitting on the couch
    if (!(in.pressed & B_TRIANGLE) || enterT < 0.3f) return;
    if (catNear()) { petted = 0; me.h = atan2f(TX - me.x, TZ - me.z); audio::cat(0, P.x, P.z); return; }
    int cm = talkable();
    if (cm >= 0) {
        talkTo = cm;
        const int n = onCouch(cm) ? 5 : 4; std::vector<act::Item> it(n); const char *const L[5] = {"PLAY AS HER", "HER HAIR + CLOTHES", "HEAD OUT TOGETHER", n == 5 ? "SHOVE OVER, I'M SLEEPING (6 HOURS)" : "NEVER MIND", "NEVER MIND"}; for (int i = 0; i < n; i++) { snprintf(it[i].label, 44, "%s", L[i]); it[i].enabled = true; }
        if (life[cm].act != HA_NAP) { if (life[cm].st == L_WALK) { life[cm].st = L_TALK; life[cm].t = 0; } life[cm].told = true; }
        act::openMenu(crew::name(cm), it, crewPick, "X PICK   O BACK");
        return;
    }
    switch (spotNear()) {
    case S_COUCH: {
        std::vector<act::Item> it(3);
        snprintf(it[0].label, 44, "SAVE GAME"); it[0].enabled = true;
        snprintf(it[1].label, 44, "SLEEP 6 HOURS"); snprintf(it[1].right, 24, "HEAL + LOSE HEAT"); it[1].enabled = true;
        snprintf(it[2].label, 44, "BACK"); it[2].enabled = true;
        act::openMenu(prop::houses[house].name, it, couchPick);
        break;
    }
    case S_FRIDGE: ui::openSaves(house); break;
    case S_STASH: ui::openStash(); break;
    case S_WARDROBE: biz::openWardrobe(); break;
    case S_BOARD: {
        char ls[16][48]; int n = 0; act::stats(ls, n); if (n > 16) n = 16;
        std::vector<act::Item> it;
        for (int i = 0; i < n; i++) { act::Item x{}; snprintf(x.label, 44, "%.43s", ls[i]); x.enabled = false; it.push_back(x); }
        act::Item x{}; snprintf(x.label, 44, "%s", story::status()); it.push_back(x);
        act::openMenu("WHITEBOARD", it, boardPick, "O BACK");
        break;
    }
    case S_SHELF: { std::vector<act::Item> it; trophies(it); act::openMenu("TROPHY SHELF", it, boardPick, "O BACK"); break; }
    case S_DOOR: openDoor(); break;
    default: break;
    }
}
void draw() {
    if (theme >= 0 && builtAt != hourNow()) build(theme, house);   // time passes in here too
    glClearColor(0.07f, 0.05f, 0.12f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    M4 pr = m4persp(40.f * PI / 180.f, (float)SCREEN_W / SCREEN_H, 1.f, 100.f); glLoadMatrixf(pr.m);
    glMatrixMode(GL_MODELVIEW);
    M4 v = m4lookat({0.6f, 9.0f, 10.5f}, {0, 0.6f, -0.6f}, {0, 1, 0}); glLoadMatrixf(v.m);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); roomInk.draw(); glCullFace(GL_BACK); glDisable(GL_CULL_FACE);
    room.draw();
    // trophies: one per gold job (gold cups) + the key when you own every safehouse
    {
        MeshBuilder m; int k = 0;
        for (int j = 0; j < NJOBS; j++) if (jobs::gold(j)) {
            float z = -1.7f + (k % 4) * 0.6f, y = 0.68f + (k / 4) * 0.8f;
            m.cylinder({4.65f, y, z}, 0.1f, 0.16f, 0.35f, 6, rgb(255, 210, 60)); m.box(4.55f, y, z - 0.1f, 4.75f, y + 0.06f, z + 0.1f, rgb(80, 60, 40)); k++;
        }
        int owned = 0; for (auto &h : prop::houses) owned += h.owned;
        if (owned == (int)prop::houses.size()) m.box(4.55f, 2.3f, -0.6f, 4.75f, 2.7f, -0.2f, rgb(120, 220, 255));
        if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size());
    }
    if (theme != T_WAREHOUSE && theme >= 0) {   // the sun comes in and crosses the floor; after dark it's the streetlight
        const float str = weather::sun(); const bool nt = dark(); const RGB c = nt ? rgb(120, 140, 255) : mix(outside(), rgb(255, 226, 170), 0.6f); const uint8_t a = (uint8_t)(nt ? 26 : 74 * str); const float lean = nt ? 0.5f : (12.5f - minutes / 60.f) * 0.28f, far = nt ? 2.4f : 2.2f + fabsf(12.5f - minutes / 60.f) * 0.22f;
        VtxVec v; for (int s = -1; s <= 1; s += 2) { const float x = s * (theme == T_LOFT ? 2.4f : theme == T_PENTHOUSE ? 2.6f : 2.0f), w = theme == T_LOFT ? 1.3f : theme == T_PENTHOUSE ? 2.4f : 0.9f, y = 0.045f; for (int k = 0; k < 2; k++) { const float l = x + (k ? 0.05f : -w), r = x + (k ? w : -0.05f), z0 = -3.4f, z1 = z0 + far; const Vtx p[4] = {{l + lean * 0.35f, y, z0, 0, 0, c.r, c.g, c.b, a}, {r + lean * 0.35f, y, z0, 0, 0, c.r, c.g, c.b, a}, {r + lean * 1.5f, y, z1, 0, 0, c.r, c.g, c.b, (uint8_t)(a * 0.45f)}, {l + lean * 1.5f, y, z1, 0, 0, c.r, c.g, c.b, (uint8_t)(a * 0.45f)}}; const int o[6] = {0, 1, 2, 0, 2, 3}; for (int i : o) v.push_back(p[i]); } }
        if (a > 2) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE); drawArrays(v.data(), (int)v.size()); glDepthMask(GL_TRUE); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_BLEND); }
    }
    {   // the most important furniture in the flat: a rope post, a grey bed, and whose bed it is
        static MeshBuilder op, ink; op.clear(); ink.clear(); town::Art A(&op, &ink, m4trans(TX, 0, TZ)); A.iw = 0.022f; const RGB plush = rgb(84, 88, 108), rope = rgb(236, 222, 192); A.box(-0.36f, 0, -0.30f, 0.36f, 0.08f, 0.34f, plush, true); A.cyl({0, 0.08f, 0}, 0.085f, 0.085f, 0.92f, 8, rope, true); for (int i = 0; i < 7; i++) A.cyl({0, 0.14f + i * 0.12f, 0}, 0.089f, 0.089f, 0.018f, 8, shade(rope, 0.8f)); A.cyl({0, 0.94f, 0}, 0.10f, 0.10f, 0.08f, 8, rgb(44, 46, 60), true); static const float BD[5][2] = {{0.34f, 0}, {0.50f, 0.06f}, {0.54f, 0.17f}, {0.46f, 0.22f}, {0.38f, 0.12f}}; A.lathe({0, 1.0f, 0}, BD, 5, 14, [&](int k, int i) { return k == 3 ? shade(plush, 0.75f) : i & 1 ? plush : shade(plush, 1.08f); }); A.pipe({0.42f, 1.02f, 0.30f}, {0.44f, 0.62f, 0.34f}, 0.012f, rope, 3); A.blob({0.44f, 0.56f, 0.34f}, {0.06f, 0.06f, 0.06f}, 6, 4, rgb(236, 92, 110));
        glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); drawArrays(ink.v.data(), (int)ink.v.size()); glCullFace(GL_BACK); glDisable(GL_CULL_FACE); drawArrays(op.v.data(), (int)op.v.size());
        const float tm = enterT; const bool up = petted > 3 && catNear(); kirby::drawAt(m4trans(TX, petted < 3 ? 1.10f : 1.08f, TZ - 0.02f) * m4roty(petted < 3 ? 1.0f : 0.35f), petted < 3 ? kirby::ROLLING : up ? kirby::SITTING : kirby::LOAFING, tm, 0.46f);
    }
    // the crew at home, then you
    crewDrawScale = 0.5f;
    mats(); for (int i = 0; i < econ::CREW; i++) if (shown(i)) drawCrewBody(crewP[i], rgb(255, 255, 255), false, 0, false, i);
    drawCrewBody(me, rgb(255, 255, 255), false, 0, false, econ::who);
    crewDrawScale = 1;
    begin2D(); if (!act::modal() && !ui::active()) overHeads(pr * v);
    char b[64];
    hud::slant2D(-10, 14, 420, 44, 12, hud::INK, 255);
    hud::slant2D(-6, 18, 412, 36, 12, hud::ORANGE, 255);
    hud::comicText(18, 22, house >= 0 ? prop::houses[house].name : "SAFEHOUSE", 2.6f, rgb(255, 255, 255), 255, 0.2f, false);
    if (theme >= 0) text2D(18, 96, THEME_NAME[theme], 1.6f, rgb(221, 202, 172), 255, 0, false);
    hud::dollars(b, sizeof b, money); text2D(SCREEN_W - textWidth(b, 3) - 18, 20, b, 3, rgb(120, 255, 140));
    hud::drawPopups(FRAME, SCREEN_H - 120, SCREEN_W - 26);
    snprintf(b, sizeof b, "PLAYING: %s", crew::name(econ::who)); text2D(18, 70, b, 2, crew::color(econ::who), 255, 0, false);
    const char *pr2 = 0;
    int cm = talkable(), sp = spotNear();
    static char pb[64];
    if (catNear()) pr2 = petted < 3 ? 0 : "TRIANGLE: PET KIRBY"; else if (cm >= 0) { snprintf(pb, sizeof pb, "TRIANGLE: TALK TO %s", crew::name(cm)); pr2 = pb; }
    else if (sp >= 0) { snprintf(pb, sizeof pb, "TRIANGLE: %s", SPOTS[sp].label); pr2 = pb; }
    if (pr2 && !act::modal() && !ui::active()) {
        float w = textWidth(pr2, 2.4f);
        hud::panel2D(SCREEN_W / 2 - w / 2 - 18, SCREEN_H - 80, w + 36, 34, 8, rgb(35, 29, 25), 225);
        hud::drawPrompt(SCREEN_W / 2, SCREEN_H - 73, pr2, 2.4f, 255, 1, rgb(255, 230, 90));
    }
    if (!act::modal() && !ui::active()) { hud::panel2D(14, SCREEN_H - 52, 208, 34, 8, rgb(35, 29, 25), 225); hud::drawPrompt(26, SCREEN_H - 43, "SQUARE: SAVE GAME", 2.f, 255, 0); }
    end2D();
}
bool debug(const char *s) {
    if (!strcmp(s, "leavehome")) { if (on && !ui::active() && !act::modal()) leave(0); return true; } 
    if (!strcmp(s, "gohome")) { auto &h = prop::houses[0]; debugTeleport(h.x, h.z); enter(0); return true; }
    int hn; if (sscanf(s, "gohome %d", &hn) == 1) { if (hn >= 0 && hn < (int)prop::houses.size()) { auto &h = prop::houses[hn]; debugTeleport(h.x, h.z); enter(hn); printf("ROOM house %d theme %s\n", hn, THEME_NAME[theme]); } return true; }
    int x, z;
    if (sscanf(s, "roomtp %d %d", &x, &z) == 2) { me.x = x / 10.f; me.z = z / 10.f; return true; }
    if (!strcmp(s, "roomspot door")) { me.x = SPOTS[S_DOOR].x; me.z = SPOTS[S_DOOR].z; return true; }
    if (!strcmp(s, "roomspot stash")) { me.x = SPOTS[S_STASH].x; me.z = SPOTS[S_STASH].z + 0.3f; return true; }
    if (!strcmp(s, "roomspot couch")) { me.x = SPOTS[S_COUCH].x; me.z = SPOTS[S_COUCH].z + 0.2f; return true; }
    if (!strcmp(s, "roomcrew")) { for (int i = 0; i < econ::CREW; i++) if (i != econ::who && crew::atHome(i)) { const V3 a = standAt(life[i]); me.x = a.x + 0.3f; me.z = a.z + 0.3f; if (blocked(me.x, me.z)) { me.x = a.x; me.z = a.z; } break; } return true; }
    int g, a; if (sscanf(s, "homeact %d %d", &g, &a) == 2) { g %= econ::CREW; a %= NHOME; crew::debug("homebody 1"); if (g != econ::who) { Life &l = life[g]; l = Life(); l.act = l.last = a; l.seat = a == HA_GAME; l.st = L_DO; l.t = 1; l.left = 999; } return true; }
    if (!strcmp(s, "homestat")) { for (int i = 0; i < econ::CREW; i++) printf("LIFE %d st %d act %d %.1f,%.1f home %d\n", i, life[i].st, life[i].act, crewP[i].x, crewP[i].z, crew::atHome(i)); fflush(stdout); return true; }
    return false;
}
}
