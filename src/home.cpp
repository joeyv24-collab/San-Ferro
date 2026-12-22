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
#include "hud.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>

namespace home {
static bool on = false; static int house = -1; static float doorX, doorZ, doorH;
static Player me;                       // you, in room space
static Player crewP[econ::CREW];        // whoever's home, in room space
static bool coming[econ::CREW];         // picked at the door
static Mesh room; static bool built = false;
static float enterT = 0;
// room space: x -5..5, z -4..4, camera looking in from the front (+z), front wall cut away
struct Spot { float x, z; const char *label; };
enum { S_COUCH, S_STASH, S_WARDROBE, S_BOARD, S_SHELF, S_DOOR, NSPOT };
static const Spot SPOTS[NSPOT] = {{-2.8f, -2.6f, "COUCH: SAVE / SLEEP"}, {3.6f, -2.8f, "STASH BOX"}, {-4.0f, 0.2f, "WARDROBE"},
                                  {0.4f, -3.1f, "WHITEBOARD"}, {4.0f, -0.6f, "TROPHY SHELF"}, {3.9f, 3.1f, "DOOR: HEAD OUT"}};
struct Box { float x0, z0, x1, z1; };
static const Box SOLID[] = {{-4.6f, -3.9f, -1.0f, -3.0f},   // couch
                            {2.9f, -3.9f, 4.4f, -3.1f},     // stash box
                            {-4.9f, -0.8f, -4.4f, 1.2f},    // wardrobe
                            {4.4f, -2.0f, 4.9f, 0.6f},      // shelf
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
static void build(int th, int hs) {
    MeshBuilder m;
    RGB ink = hud::INK;
    RGB wall, wall2, floorC, couch, rug1, rug2;
    switch (th) {
    case T_LOFT:      wall = rgb(170, 80, 60);   wall2 = rgb(150, 70, 55);   floorC = rgb(130, 128, 124); couch = rgb(120, 70, 40);  rug1 = rgb(40, 90, 120); rug2 = rgb(230, 200, 120); break;
    case T_WAREHOUSE: wall = rgb(120, 150, 160); wall2 = rgb(100, 130, 140); floorC = rgb(115, 112, 105); couch = rgb(90, 110, 60);  rug1 = rgb(160, 60, 40); rug2 = rgb(220, 170, 60); break;
    case T_PENTHOUSE: wall = rgb(238, 236, 230); wall2 = rgb(220, 218, 214); floorC = rgb(225, 220, 210); couch = rgb(30, 30, 40);  rug1 = rgb(200, 170, 100); rug2 = rgb(245, 240, 230); break;
    default:          wall = rgb(230, 196, 150); wall2 = rgb(200, 160, 120); floorC = rgb(150, 100, 64);  couch = rgb(60, 110, 160); rug1 = rgb(170, 50, 70); rug2 = rgb(220, 180, 90); break;
    }
    if (th == T_WALKUP || th == T_LOFT) {   // every flat is decorated a little differently
        static const RGB WP[] = {rgb(230, 196, 150), rgb(170, 205, 190), rgb(235, 190, 200), rgb(190, 190, 230), rgb(240, 220, 150)};
        static const RGB CO[] = {rgb(60, 110, 160), rgb(170, 60, 60), rgb(70, 140, 90), rgb(130, 80, 150), rgb(200, 130, 50)};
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
        for (int s = -1; s <= 1; s += 2) { m.box(s * 2.0f - 0.9f, 1.3f, -3.98f, s * 2.0f + 0.9f, 2.6f, -3.96f, rgb(40, 50, 100)); m.box(s * 2.0f - 0.95f, 1.25f, -3.97f, s * 2.0f + 0.95f, 1.32f, -3.94f, ink);
            for (int k = 0; k < 4; k++) m.box(s * 2.0f - 0.7f + k * 0.4f, 1.4f + (k % 2) * 0.3f, -3.96f, s * 2.0f - 0.6f + k * 0.4f, 1.55f + (k % 2) * 0.3f, -3.95f, rgb(255, 220, 120)); }
        m.box(1.9f, 0.3f, -3.95f, 3.1f, 0.9f, -3.8f, rgb(210, 210, 215));  // radiator
    } else if (th == T_LOFT) {
        for (int r = 0; r < 9; r++) m.box(-5.2f, 0.4f * r, -3.99f, 5.2f, 0.4f * r + 0.05f, -3.97f, rgb(200, 190, 175));   // mortar courses
        for (int s = -1; s <= 1; s += 2) {   // tall steel-frame factory windows
            m.box(s * 2.4f - 1.3f, 0.9f, -3.97f, s * 2.4f + 1.3f, 3.2f, -3.95f, rgb(60, 80, 120));
            for (int k = 0; k < 4; k++) m.box(s * 2.4f - 1.3f + k * 0.866f, 0.9f, -3.95f, s * 2.4f - 1.25f + k * 0.866f, 3.2f, -3.93f, rgb(40, 40, 46));
            for (int k = 0; k < 4; k++) m.box(s * 2.4f - 1.3f, 0.9f + k * 0.76f, -3.95f, s * 2.4f + 1.3f, 0.95f + k * 0.76f, -3.93f, rgb(40, 40, 46));
        }
        for (int k = 0; k < 3; k++) m.box(-5.0f, wh - 0.35f, -4.0f + k * 1.4f, 5.0f, wh - 0.05f, -3.7f + k * 1.4f, rgb(110, 75, 50));   // ceiling beams
        m.box(-5.0f, 2.9f, -3.9f, 5.0f, 3.0f, -3.8f, rgb(150, 150, 155));   // pipe
        for (int k = 0; k < 10; k++) m.box(-4.5f + k, 2.75f - (k % 2) * 0.1f, -3.7f, -4.4f + k, 2.85f - (k % 2) * 0.1f, -3.6f, k % 3 ? rgb(255, 220, 120) : rgb(255, 120, 80));   // string lights
    } else if (th == T_WAREHOUSE) {
        for (int k = 0; k < 21; k++) m.box(-5.1f + k * 0.5f, 0, -3.99f, -4.9f + k * 0.5f, wh, -3.94f, shade(wall, 0.85f));   // corrugated ribs
        m.box(-1.6f, 0, -3.93f, 1.6f, 2.8f, -3.9f, rgb(190, 180, 150)); m.box(-1.7f, 2.8f, -3.93f, 1.7f, 3.0f, -3.88f, rgb(240, 190, 30));   // roll-up door
        for (int k = 0; k < 7; k++) m.box(-1.6f, 0.4f * k, -3.9f, 1.6f, 0.4f * k + 0.04f, -3.88f, rgb(150, 140, 120));
        m.cylinder({4.95f, 1.8f, 1.6f}, 0.45f, 0.45f, 0.12f, 8, rgb(240, 80, 60));   // life ring
        m.box(-4.8f, 0, 1.6f, -3.8f, 0.9f, 2.6f, rgb(170, 120, 70)); m.box(-4.7f, 0.9f, 1.8f, -3.9f, 1.7f, 2.5f, rgb(150, 105, 60));   // crates
        m.cylinder({-3.3f, 0, 2.9f}, 0.35f, 0.35f, 0.95f, 8, rgb(40, 110, 170)); m.cylinder({-2.6f, 0, 3.2f}, 0.35f, 0.35f, 0.95f, 8, rgb(200, 60, 45));   // drums
        for (int k = 0; k < 3; k++) m.box(-5.0f, wh - 0.3f, -3.9f + k * 1.5f, 5.0f, wh - 0.1f, -3.7f + k * 1.5f, rgb(90, 90, 95));   // trusses
    } else {   // penthouse: a glass wall onto the night skyline
        m.box(-5.2f, 0, -4.32f, 5.2f, wh, -4.3f, rgb(30, 40, 90));
        static const float SK[] = {1.4f, 2.6f, 1.9f, 3.3f, 2.2f, 1.6f, 2.9f, 2.0f, 2.5f, 1.5f};
        for (int k = 0; k < 10; k++) {
            float x0 = -5.1f + k * 1.03f, h = SK[k] * 0.8f;
            m.box(x0, 0.2f, -4.29f, x0 + 0.95f, h, -4.27f, rgb(20, 24, 50));
            for (int w = 0; w < 4; w++) if ((k * 3 + w) % 3) m.box(x0 + 0.15f + (w % 2) * 0.4f, 0.5f + (w / 2) * 0.45f, -4.265f, x0 + 0.35f + (w % 2) * 0.4f, 0.65f + (w / 2) * 0.45f, -4.26f, rgb(255, 220, 130));
        }
        for (int k = 0; k <= 5; k++) m.box(-5.2f + k * 2.06f, 0, -4.3f, -5.1f + k * 2.06f, wh, -4.2f, rgb(200, 200, 205));   // mullions
        m.box(1.6f, 0, 1.2f, 3.8f, 1.05f, 1.8f, rgb(40, 40, 46)); m.box(1.55f, 1.05f, 1.15f, 3.85f, 1.12f, 1.85f, rgb(240, 236, 228));   // bar
        for (int k = 0; k < 3; k++) m.box(1.9f + k * 0.7f, 1.12f, 1.4f, 2.0f + k * 0.7f, 1.45f, 1.5f, k == 1 ? rgb(60, 160, 90) : rgb(150, 80, 40));   // bottles
        m.cylinder({-4.3f, 0, -0.3f + 3.5f}, 0.35f, 0.3f, 0.6f, 6, rgb(240, 240, 240)); m.cylinder({-4.3f, 0.6f, 3.2f}, 0.7f, 0.1f, 1.6f, 6, rgb(60, 140, 70));
    }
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
    for (int k = 0; k < 4; k++) m.box(-0.6f, 2.2f - k * 0.3f, bz + 0.06f, -0.6f + 0.4f + (k * 37 % 5) * 0.3f, 2.25f - k * 0.3f, bz + 0.065f, k % 2 ? rgb(220, 60, 60) : rgb(40, 80, 200));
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
    m.box(-1.2f, 0, -0.6f, 1.2f, 0.45f, 0.6f, tb); m.box(-0.3f, 0.45f, -0.2f, 0.1f, 0.5f, 0.1f, rgb(230, 230, 230));
    m.box(-0.5f, 0.45f, 0.15f, -0.38f, 0.65f, 0.27f, rgb(200, 40, 40));
    if (th != T_PENTHOUSE && th != T_WAREHOUSE) { m.cylinder({-4.3f, 0, 3.2f}, 0.35f, 0.3f, 0.6f, 6, rgb(170, 90, 60)); m.cylinder({-4.3f, 0.6f, 3.2f}, 0.6f, 0.1f, 1.2f, 6, rgb(60, 140, 70)); }
    m.box(4.96f, 0, 2.5f, 5.0f, 2.3f, 3.7f, th == T_WAREHOUSE ? rgb(90, 95, 100) : rgb(120, 70, 40)); m.box(4.93f, 1.0f, 3.4f, 4.96f, 1.15f, 3.55f, rgb(230, 200, 80));
    m.box(4.0f, 0.01f, 2.6f, 4.9f, 0.03f, 3.6f, rgb(80, 120, 80));   // doormat
    room.free(); room.upload(m); built = true; builtTheme = th * 1000 + hs;
}
static bool blocked(float x, float z) {
    if (x < -4.7f || x > 4.7f || z < -3.6f || z > 3.7f) return true;
    for (auto &b : SOLID) if (x > b.x0 - 0.3f && x < b.x1 + 0.3f && z > b.z0 - 0.3f && z < b.z1 + 0.3f) return true;
    return false;
}
static int crewNear() {
    for (int i = 0; i < econ::CREW; i++) if (i != econ::who && crew::atHome(i)) { float dx = crewP[i].x - me.x, dz = crewP[i].z - me.z; if (dx * dx + dz * dz < 1.6f * 1.6f) return i; }
    return -1;
}
static int spotNear() {
    for (int i = 0; i < NSPOT; i++) { float dx = SPOTS[i].x - me.x, dz = SPOTS[i].z - me.z; if (dx * dx + dz * dz < 1.3f * 1.3f) return i; }
    return -1;
}
static void placeCrew() {
    for (int i = 0; i < econ::CREW; i++) {
        crewP[i] = Player(); crewP[i].x = CREW_POS[i][0]; crewP[i].z = CREW_POS[i][1]; crewP[i].h = atan2f(0 - crewP[i].x, 1 - crewP[i].z);
        crewP[i].idleT = i * 1.7f;
    }
}
void enter(int h) {
    house = h; on = true; enterT = 0;
    doorX = P.x; doorZ = P.z; doorH = P.h;
    crew::comeInside(P.x, P.z);          // partners right behind you follow you in
    me = Player(); me.x = SPOTS[S_DOOR].x - 0.6f; me.z = SPOTS[S_DOOR].z - 0.4f; me.h = PI * 1.25f;
    placeCrew();
    for (int i = 0; i < econ::CREW; i++) coming[i] = false;
    theme = themeFor(h);
    if (!built || builtTheme != theme * 1000 + h) build(theme, h);
    int c = rob::bankCash(); if (c > 0) { char b[48]; snprintf(b, sizeof b, "LAUNDERED $%d", c); showPopup(b); }
    audio::ui(1);
}
static void leave(int mode) {   // mode: 0 solo, 1 everyone, 2+ = just crew member (mode-2)
    for (int i = 0; i < econ::CREW; i++) {
        if (i == econ::who || !crew::atHome(i)) continue;
        bool go = mode == 1 || mode == 2 + i;
        if (go) crew::joinFromHome(i, doorX, doorZ);
    }
    on = false;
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
    if (c == 0) { if (prop::save(house)) showPopup("GAME SAVED"); else showPopup("SAVE FAILED"); }
    else if (c == 1) {
        minutes += 360; if (minutes >= 1440) { minutes -= 1440; day++; }
        P.health = jobs::maxHealth(); police::reset();
        showPopup("SLEPT 6 HOURS - HEALED UP, THE HEAT DIED DOWN");
    }
}
static void boardPick(int) {}
static int talkTo = -1;
static void crewPick(int c) {
    if (c == 0 && talkTo >= 0) {
        int old = econ::who;
        crew::homeSwap(talkTo);
        // you take their spot in the room, they take yours
        Player t = me; me = crewP[talkTo]; crewP[old] = t; crewP[old].speed = 0; crewP[old].walkW = 0;
        char b[48]; snprintf(b, sizeof b, "YOU'RE PLAYING %s", crew::name(talkTo)); showPopup(b);
    }
}
static void trophies(std::vector<act::Item> &it) {
    auto add = [&](const char *l, bool got) { act::Item x{}; snprintf(x.label, 44, "%s", l); snprintf(x.right, 24, got ? "EARNED" : "-"); x.enabled = false; it.push_back(x); };
    for (int j = 0; j < NJOBS; j++) { char b[44]; snprintf(b, sizeof b, "%s GOLD", jobs::name(j)); add(b, jobs::gold(j)); }
    int owned = 0; for (auto &h : prop::houses) owned += h.owned;
    add("KEY TO THE CITY (ALL SAFEHOUSES)", owned == (int)prop::houses.size());
}
void update(const Input &in, float dt) {
    enterT += dt;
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
    for (auto &c : crewP) { c.idleT += dt; float want = atan2f(me.x - c.x, me.z - c.z); c.h = wrapAngle(c.h + wrapAngle(want - c.h) * clampf(2 * dt, 0, 1)); }
    if (!(in.pressed & B_TRIANGLE) || enterT < 0.3f) return;
    int cm = crewNear();
    if (cm >= 0) {
        talkTo = cm;
        std::vector<act::Item> it(2);
        snprintf(it[0].label, 44, "PLAY AS %s", crew::name(cm)); it[0].enabled = true;
        snprintf(it[1].label, 44, "NEVER MIND"); it[1].enabled = true;
        act::openMenu(crew::name(cm), it, crewPick, "X PICK   O BACK   (PICK WHO COMES OUT WITH YOU AT THE DOOR)");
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
    case S_STASH: ui::openStash(); break;
    case S_WARDROBE: biz::openWardrobe(); break;
    case S_BOARD: {
        char ls[16][48]; int n = 0; act::stats(ls, n); if (n > 16) n = 16;
        std::vector<act::Item> it;
        for (int i = 0; i < n; i++) { act::Item x{}; snprintf(x.label, 44, "%.43s", ls[i]); x.enabled = false; it.push_back(x); }
        act::Item x{}; snprintf(x.label, 44, "STORY MISSIONS: COMING LATER"); it.push_back(x);
        act::openMenu("WHITEBOARD", it, boardPick, "O BACK");
        break;
    }
    case S_SHELF: { std::vector<act::Item> it; trophies(it); act::openMenu("TROPHY SHELF", it, boardPick, "O BACK"); break; }
    case S_DOOR: openDoor(); break;
    default: break;
    }
}
void draw() {
    glClearColor(0.07f, 0.05f, 0.12f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    M4 pr = m4persp(40.f * PI / 180.f, (float)SCREEN_W / SCREEN_H, 1.f, 100.f); glLoadMatrixf(pr.m);
    glMatrixMode(GL_MODELVIEW);
    M4 v = m4lookat({0.6f, 9.0f, 10.5f}, {0, 0.6f, -0.6f}, {0, 1, 0}); glLoadMatrixf(v.m);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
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
    // the crew at home, then you
    crewDrawScale = 0.5f;
    for (int i = 0; i < econ::CREW; i++) if (i != econ::who && crew::atHome(i)) drawCrewBody(crewP[i], rgb(255, 255, 255), false, 0, false, i);
    drawCrewBody(me, rgb(255, 255, 255), false, 0, false, econ::who);
    crewDrawScale = 1;
    begin2D();
    char b[64];
    hud::slant2D(-10, 14, 420, 44, 12, hud::INK, 255);
    hud::slant2D(-6, 18, 412, 36, 12, rgb(210, 40, 60), 255);
    hud::comicText(18, 22, house >= 0 ? prop::houses[house].name : "SAFEHOUSE", 2.6f, rgb(255, 255, 255), 255, 0.2f, false);
    if (theme >= 0) text2D(18, 96, THEME_NAME[theme], 1.6f, rgb(200, 190, 230), 255, 0, false);
    snprintf(b, sizeof b, "$%d", money); text2D(SCREEN_W - textWidth(b, 3) - 18, 20, b, 3, rgb(120, 255, 140));
    hud::drawPopups(1 / 30.f, SCREEN_H - 120, SCREEN_W - 26);
    snprintf(b, sizeof b, "PLAYING: %s", crew::name(econ::who)); text2D(18, 70, b, 2, crew::color(econ::who), 255, 0, false);
    const char *pr2 = 0;
    int cm = crewNear(), sp = spotNear();
    static char pb[64];
    if (cm >= 0) { snprintf(pb, sizeof pb, "TRIANGLE: TALK TO %s", crew::name(cm)); pr2 = pb; }
    else if (sp >= 0) { snprintf(pb, sizeof pb, "TRIANGLE: %s", SPOTS[sp].label); pr2 = pb; }
    if (pr2 && !act::modal() && !ui::active()) {
        float w = textWidth(pr2, 2.4f);
        hud::panel2D(SCREEN_W / 2 - w / 2 - 18, SCREEN_H - 80, w + 36, 34, 8, rgb(24, 18, 44), 225);
        text2D(SCREEN_W / 2 - w / 2, SCREEN_H - 73, pr2, 2.4f, rgb(255, 230, 90));
    }
    end2D();
}
bool debug(const char *s) {
    if (!strcmp(s, "gohome")) { auto &h = prop::houses[0]; debugTeleport(h.x, h.z); enter(0); return true; }
    int hn; if (sscanf(s, "gohome %d", &hn) == 1) { if (hn >= 0 && hn < (int)prop::houses.size()) { auto &h = prop::houses[hn]; debugTeleport(h.x, h.z); enter(hn); printf("ROOM house %d theme %s\n", hn, THEME_NAME[theme]); } return true; }
    int x, z;
    if (sscanf(s, "roomtp %d %d", &x, &z) == 2) { me.x = x / 10.f; me.z = z / 10.f; return true; }
    if (!strcmp(s, "roomspot door")) { me.x = SPOTS[S_DOOR].x; me.z = SPOTS[S_DOOR].z; return true; }
    if (!strcmp(s, "roomspot stash")) { me.x = SPOTS[S_STASH].x; me.z = SPOTS[S_STASH].z + 0.3f; return true; }
    if (!strcmp(s, "roomspot couch")) { me.x = SPOTS[S_COUCH].x; me.z = SPOTS[S_COUCH].z + 0.2f; return true; }
    if (!strcmp(s, "roomcrew")) { for (int i = 0; i < econ::CREW; i++) if (i != econ::who && crew::atHome(i)) { me.x = crewP[i].x + 0.8f; me.z = crewP[i].z + 0.6f; break; } return true; }
    return false;
}
}
