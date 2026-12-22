#include <cstdlib>
#include <cstdio>
#include "vehicle.h"
#include "world.h"
#include "game.h"
#include <map>
#include <algorithm>

const CarType CAR_TYPES[] = {
    {"Feroce",  4.6f, 1.9f, 1.45f, 38, 11, 9.0f, 2.2f, 1.0f},
    {"Cabbie",  4.8f, 1.9f, 1.50f, 36, 10, 9.0f, 2.1f, 1.0f},
    {"Vela GT", 4.4f, 2.0f, 1.15f, 54, 17, 10.f, 2.5f, 0.9f},
    {"Mule",    5.2f, 2.1f, 2.30f, 30,  7, 7.0f, 1.8f, 1.6f},
    {"Cruiser", 4.9f, 1.95f,1.50f, 47, 14, 10.f, 2.4f, 1.1f},
    {"Engine",  9.0f, 2.5f, 3.10f, 28,  6, 6.0f, 1.4f, 3.0f},
    {"Ambulance",5.6f,2.15f,2.50f, 36,  9, 7.5f, 1.9f, 1.7f},
    {"Pico",    3.7f, 1.75f,1.55f, 34, 12, 9.5f, 2.6f, 0.8f},
    {"Bison",   5.4f, 2.05f,1.85f, 37, 10, 8.0f, 2.0f, 1.4f},
    {"Squalo",  6.2f, 2.3f, 1.30f, 34, 9,  2.2f, 1.5f, 1.3f},   // speedboat: low grip = it slides on the water
    {"Wavebug", 2.8f, 1.1f, 1.10f, 30, 13, 2.8f, 2.6f, 0.5f},   // jet ski
    {"Cable Car",8.6f,2.6f, 3.20f, 9,  2,  9.0f, 0.0f, 6.0f},  // runs on its rails (cable.cpp), never driven
};
static const RGB PALETTE[] = {rgb(200,40,40), rgb(40,80,170), rgb(235,235,230), rgb(30,30,35), rgb(70,140,80),
                              rgb(230,150,40), rgb(120,120,130), rgb(150,40,120), rgb(60,170,190), rgb(190,170,120)};

RGB carColor(const Car &c) {
    if (c.wrecked) return rgb(48, 42, 42);
    if (c.type == CAR_CABBIE) return rgb(242, 196, 36);
    if (c.type == CAR_CRUISER) return rgb(235, 235, 235);
    if (c.cop && c.type == CAR_MULE) return c.unit == 3 ? rgb(84, 96, 58) : rgb(28, 30, 36);   // army olive / NOOSE black
    if (c.type == CAR_ENGINE) return rgb(205, 35, 30);
    if (c.type == CAR_AMBULANCE) return rgb(240, 240, 236);
    return PALETTE[c.color % 10];
}
static int s_nWheel = 0;   // build() emits the wheels first; this is how many vertices they took
static float wheelR(int type) { return type == CAR_ENGINE ? 0.55f : type == CAR_BISON ? 0.45f : type == CAR_PICO ? 0.33f : 0.38f; }
static void build(MeshBuilder &m, int type, RGB body) {
    const CarType &t = CAR_TYPES[type];
    float L = t.len / 2, W = t.wid / 2, H = t.hgt;
    RGB glass = rgb(40, 50, 70), tyre = rgb(25, 25, 28), dark = shade(body, 0.6f), trim = rgb(34, 34, 38);
    RGB hub = type == CAR_VELA ? rgb(210, 210, 215) : type == CAR_CRUISER ? rgb(30, 30, 30) : rgb(165, 165, 170);
    float wr = type == CAR_ENGINE ? 0.55f : type == CAR_BISON ? 0.45f : type == CAR_PICO ? 0.33f : 0.38f, wz = L * 0.68f;
    // wheels: tyre, hubcap on the outside face, and a dark arch above
    bool wheels = !isBoat(type) && type != CAR_TRAM;
    for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1 && wheels; sz += 2) {
        float cx = sx * W * 0.92f, cz = sz * wz;
        m.box(cx - 0.18f, 0, cz - wr, cx + 0.18f, wr * 2, cz + wr, tyre);
        float hx = cx + sx * 0.18f;
        m.box(std::min(hx, hx + sx * 0.02f), wr * 0.55f, cz - wr * 0.45f, std::max(hx, hx + sx * 0.02f), wr * 1.45f, cz + wr * 0.45f, hub);
    }
    s_nWheel = (int)m.v.size();
    auto lights = [&](float fl, float inset, float w) {
        m.box(-W + inset, fl, L - 0.02f, -W + inset + w, fl + 0.18f, L + 0.06f, rgb(255, 250, 220));
        m.box(W - inset - w, fl, L - 0.02f, W - inset, fl + 0.18f, L + 0.06f, rgb(255, 250, 220));
        m.box(-W + inset, fl, -L - 0.06f, -W + inset + w, fl + 0.18f, -L + 0.02f, rgb(200, 20, 20));
        m.box(W - inset - w, fl, -L - 0.06f, W - inset, fl + 0.18f, -L + 0.02f, rgb(200, 20, 20));
    };
    auto bumpers = [&](float y0, float y1) {
        m.box(-W + 0.04f, y0, L - 0.04f, W - 0.04f, y1, L + 0.1f, trim);
        m.box(-W + 0.04f, y0, -L - 0.1f, W - 0.04f, y1, -L + 0.04f, trim);
    };
    auto mirrors = [&](float y, float z) {
        m.box(-W - 0.16f, y, z - 0.08f, -W, y + 0.12f, z + 0.08f, body);
        m.box(W, y, z - 0.08f, W + 0.16f, y + 0.12f, z + 0.08f, body);
    };
    if (type == CAR_SPEEDER) {                                      // speedboat: white hull, coloured deck, windshield
        RGB hull = rgb(236, 236, 230), hullD = rgb(180, 180, 176);
        m.box(-W, -0.35f, -L, W, 0.55f, L * 0.45f, hull);
        m.obox({0, 0.1f, L * 0.68f}, W * 0.72f, 0.45f, L * 0.24f, 0, hull);              // tapering bow
        m.obox({0, 0.1f, L * 0.9f}, W * 0.38f, 0.4f, L * 0.1f, 0, hull);
        m.box(-W - 0.02f, -0.1f, -L, W + 0.02f, 0.12f, L * 0.5f, body);                  // hull stripe
        m.box(-W + 0.12f, 0.55f, -L + 0.2f, W - 0.12f, 0.62f, L * 0.4f, body);           // deck
        m.box(-W + 0.25f, 0.62f, L * 0.05f, W - 0.25f, 1.25f, L * 0.18f, glass);         // windshield
        m.box(-0.55f, 0.62f, -L * 0.25f, 0.55f, 1.0f, -L * 0.05f, shade(body, 0.7f));    // seats
        m.box(-0.35f, 0.55f, -L - 0.25f, 0.35f, 1.0f, -L + 0.05f, trim);                 // outboard
        m.box(-W, 0.55f, -L, -W + 0.08f, 0.75f, L * 0.45f, hullD); m.box(W - 0.08f, 0.55f, -L, W, 0.75f, L * 0.45f, hullD);
        return;
    }
    if (type == CAR_JETSKI) {
        m.box(-W, -0.25f, -L, W, 0.45f, L * 0.3f, body);
        m.obox({0, 0.05f, L * 0.62f}, W * 0.62f, 0.3f, L * 0.3f, 0, body);
        m.box(-W * 0.45f, 0.45f, -L * 0.7f, W * 0.45f, 0.75f, L * 0.05f, rgb(30, 30, 34));   // saddle
        m.box(-W * 0.6f, 0.45f, L * 0.1f, W * 0.6f, 0.95f, L * 0.3f, rgb(240, 240, 240));    // nose cowl
        m.box(-W * 0.9f, 0.95f, L * 0.12f, W * 0.9f, 1.02f, L * 0.2f, rgb(30, 30, 34));      // handlebars
        return;
    }
    if (type == CAR_TRAM) {                                        // San Ferro cable car: maroon + cream, open ends
        RGB maroon = rgb(150, 30, 40), cream = rgb(240, 226, 186), wood = rgb(120, 80, 45), gold = rgb(230, 190, 70);
        float c0 = -L * 0.45f, c1 = L * 0.45f;
        m.box(-W, 0.45f, -L, W, 0.6f, L, wood);                                             // floor
        m.box(-W, 0.6f, c0, W, 1.4f, c1, maroon);                                           // closed middle: maroon below
        m.box(-W, 1.4f, c0, W, 1.55f, c1, gold);
        m.box(-W + 0.05f, 1.55f, c0, W - 0.05f, 2.6f, c1, glass);                          // windows
        for (float z = c0; z <= c1 + 0.01f; z += (c1 - c0) / 5) m.box(-W, 1.55f, z - 0.07f, W, 2.6f, z + 0.07f, cream);
        m.box(-W, 2.6f, c0, W, 2.8f, c1, cream);
        for (int e = -1; e <= 1; e += 2) {                                                  // open ends: benches + poles
            float z0 = e < 0 ? -L : c1, z1 = e < 0 ? c0 : L;
            m.box(-W, 0.6f, z0, -W + 0.45f, 1.05f, z1, wood); m.box(W - 0.45f, 0.6f, z0, W, 1.05f, z1, wood);
            for (int s = -1; s <= 1; s += 2) m.box(s * (W - 0.1f) - 0.04f, 0.6f, e < 0 ? -L + 0.05f : L - 0.13f, s * (W - 0.1f) + 0.04f, 2.8f, e < 0 ? -L + 0.13f : L - 0.05f, gold);
            m.box(-W, 0.45f, e < 0 ? -L - 0.25f : L, W, 0.55f, e < 0 ? -L : L + 0.25f, trim);   // running boards
        }
        m.box(-W - 0.1f, 2.8f, -L - 0.1f, W + 0.1f, 3.0f, L + 0.1f, cream);                    // roof
        m.box(-W * 0.5f, 3.0f, -L * 0.6f, W * 0.5f, 3.2f, L * 0.6f, maroon);                   // clerestory
        m.box(-0.6f, 2.9f, L + 0.05f, 0.6f, 3.15f, L + 0.12f, gold); m.box(-0.6f, 2.9f, -L - 0.12f, 0.6f, 3.15f, -L - 0.05f, gold);   // route boards
        for (int sz = -1; sz <= 1; sz += 2) for (int sx = -1; sx <= 1; sx += 2) m.box(sx * 0.75f - 0.12f, 0, sz * L * 0.6f - 0.35f, sx * 0.75f + 0.12f, 0.5f, sz * L * 0.6f + 0.35f, tyre);
        return;
    }
    if (type == CAR_ENGINE) {
        m.box(-W, 0.5f, -L, W, 2.4f, L, body);
        m.box(-W, 2.4f, L - 2.4f, W, H, L - 0.1f, body);
        m.box(-W + 0.1f, 2.5f, L - 0.12f, W - 0.1f, H - 0.3f, L, glass);
        m.box(-W - 0.02f, 1.4f, -L, W + 0.02f, 1.7f, L, rgb(235, 235, 235));
        for (float z = -L + 0.5f; z < L - 2.6f; z += 1.3f) {        // equipment lockers
            m.box(-W - 0.02f, 0.6f, z, -W, 1.35f, z + 1.15f, shade(body, 0.85f));
            m.box(W, 0.6f, z, W + 0.02f, 1.35f, z + 1.15f, shade(body, 0.85f));
        }
        m.box(-0.7f, 2.4f, -L + 0.4f, -0.55f, 2.7f, L - 2.6f, rgb(190, 190, 195));
        m.box(0.55f, 2.4f, -L + 0.4f, 0.7f, 2.7f, L - 2.6f, rgb(190, 190, 195));
        for (float z = -L + 0.6f; z < L - 2.6f; z += 0.9f) m.box(-0.7f, 2.6f, z, 0.7f, 2.7f, z + 0.15f, rgb(190, 190, 195));
        m.cylinder({0, 2.4f, L - 2.9f}, 0.35f, 0.3f, 0.5f, 6, rgb(200, 200, 205));          // the water cannon turret
        m.box(-W + 0.3f, H, L - 1.6f, W - 0.3f, H + 0.25f, L - 1.2f, rgb(240, 30, 30));
        bumpers(0.45f, 0.85f); mirrors(2.6f, L - 0.6f); lights(1.0f, 0.15f, 0.45f);
    } else if (type == CAR_AMBULANCE || type == CAR_MULE) {
        m.box(-W, 0.35f, -L, W, H, L - 1.3f, body);
        m.box(-W, 0.35f, L - 1.3f, W, 1.25f, L, body);
        m.box(-W + 0.08f, 1.25f, L - 1.35f, W - 0.08f, H - 0.35f, L - 1.0f, glass);
        m.box(-W - 0.02f, 1.25f, L - 1.25f, -W, H - 0.45f, L - 0.5f, glass);                // side windows of the cab
        m.box(W, 1.25f, L - 1.25f, W + 0.02f, H - 0.45f, L - 0.5f, glass);
        m.box(-0.02f, 0.4f, -L - 0.02f, 0.02f, H - 0.15f, -L, dark);                         // rear doors
        m.box(-0.5f, 0.3f, L + 0.05f, 0.5f, 0.75f, L + 0.07f, trim);                          // grille
        if (type == CAR_AMBULANCE) {
            m.box(-W - 0.02f, 1.0f, -L, W + 0.02f, 1.3f, L - 1.3f, rgb(220, 40, 40));
            m.box(-0.25f, H, -L + 1.2f, 0.25f, H + 0.03f, -L + 2.6f, rgb(220, 40, 40));   // red cross on the roof
            m.box(-0.7f, H, -L + 1.65f, 0.7f, H + 0.03f, -L + 2.15f, rgb(220, 40, 40));
            m.box(-W * 0.8f, H, L - 1.6f, 0, H + 0.2f, L - 1.35f, rgb(230, 30, 30));
            m.box(0, H, L - 1.6f, W * 0.8f, H + 0.2f, L - 1.35f, rgb(30, 70, 240));
        } else m.box(-W + 0.3f, H, -L + 0.4f, W - 0.3f, H + 0.05f, L - 1.6f, shade(body, 0.9f));
        bumpers(0.3f, 0.6f); mirrors(1.5f, L - 1.1f); lights(0.7f, 0.12f, 0.4f);
    } else if (type == CAR_BISON) {                                  // pickup: cab up front, open bed behind
        float cabZ = -0.35f, belt = 1.05f;
        m.box(-W, 0.35f, cabZ, W, belt, L, body);                    // cab + hood
        m.box(-W + 0.1f, belt, cabZ + 0.05f, W - 0.1f, H - 0.08f, cabZ + 1.55f, glass);
        m.box(-W + 0.16f, H - 0.08f, cabZ + 0.15f, W - 0.16f, H, cabZ + 1.4f, body);
        m.box(-W, 0.35f, -L, W, 0.55f, cabZ, dark);                  // bed floor
        m.box(-W, 0.55f, -L, -W + 0.1f, belt, cabZ, body); m.box(W - 0.1f, 0.55f, -L, W, belt, cabZ, body);
        m.box(-W, 0.55f, -L, W, belt, -L + 0.1f, body);              // tailgate
        m.box(-W + 0.1f, 0.55f, -L + 0.4f, W - 0.1f, 0.6f, cabZ - 0.2f, shade(dark, 0.8f));   // bed liner
        m.box(-0.6f, belt, cabZ - 0.08f, 0.6f, belt + 0.35f, cabZ, trim);                       // headache rack
        m.box(-0.55f, 0.4f, L + 0.05f, 0.55f, 0.9f, L + 0.08f, rgb(190, 190, 195));            // chrome grille
        bumpers(0.3f, 0.6f); mirrors(1.15f, cabZ + 1.4f); lights(0.75f, 0.12f, 0.36f);
    } else {
        float low = type == CAR_VELA ? 0.85f : type == CAR_PICO ? 1.0f : 1.0f;
        m.box(-W, 0.3f, -L, W, low, L, body);
        m.box(-W + 0.05f, low - 0.06f, L * 0.4f, W - 0.05f, low + 0.04f, L - 0.05f, shade(body, 1.06f));   // hood crown
        float c0 = type == CAR_VELA ? -L * 0.35f : type == CAR_PICO ? -L * 0.88f : -L * 0.45f;
        float c1 = type == CAR_VELA ? L * 0.15f : type == CAR_PICO ? L * 0.3f : L * 0.25f;
        m.box(-W + 0.12f, low, c0, W - 0.12f, H - 0.08f, c1, glass);
        m.box(-W + 0.18f, H - 0.08f, c0 + 0.25f, W - 0.18f, H, c1 - 0.25f, body);
        float pz = (c0 + c1) * 0.5f;                                   // B-pillars
        m.box(-W + 0.1f, low, pz - 0.08f, -W + 0.13f, H - 0.08f, pz + 0.08f, body);
        m.box(W - 0.13f, low, pz - 0.08f, W - 0.1f, H - 0.08f, pz + 0.08f, body);
        m.box(-W - 0.01f, 0.45f, pz - 0.02f, -W + 0.01f, low - 0.08f, pz + 0.02f, dark);       // door seams
        m.box(W - 0.01f, 0.45f, pz - 0.02f, W + 0.01f, low - 0.08f, pz + 0.02f, dark);
        m.box(-W - 0.02f, 0.62f, c0, -W, 0.68f, c1, trim); m.box(W, 0.62f, c0, W + 0.02f, 0.68f, c1, trim);   // rub strips
        if (type != CAR_VELA) m.box(-0.05f, low, c1 + 0.1f, 0.05f, low + 0.05f, L - 0.1f, dark);
        m.box(-0.45f, 0.38f, L + 0.04f, 0.45f, 0.62f, L + 0.07f, trim);                        // grille
        if (type == CAR_VELA) {
            m.box(-W + 0.1f, low + 0.25f, -L, W - 0.1f, low + 0.3f, -L + 0.4f, dark);           // spoiler
            m.box(-W + 0.1f, low, -L + 0.1f, -W + 0.2f, low + 0.25f, -L + 0.3f, dark);
            m.box(W - 0.2f, low, -L + 0.1f, W - 0.1f, low + 0.25f, -L + 0.3f, dark);
            m.box(-0.35f, low + 0.04f, 0, 0.35f, low + 0.05f, L, rgb(240, 240, 240));            // racing stripe
            m.box(-0.35f, H, c0 + 0.25f, 0.35f, H + 0.01f, c1 - 0.25f, rgb(240, 240, 240));
            m.box(-W + 0.3f, 0.22f, -L - 0.08f, -W + 0.5f, 0.32f, -L, rgb(150, 150, 155));     // twin exhausts
            m.box(W - 0.5f, 0.22f, -L - 0.08f, W - 0.3f, 0.32f, -L, rgb(150, 150, 155));
        }
        if (type == CAR_PICO) m.box(-W + 0.25f, H, c0 + 0.4f, W - 0.25f, H + 0.06f, c1 - 0.5f, trim);   // roof rails
        if (type == CAR_CABBIE) {
            m.box(-0.45f, H, -0.25f, 0.45f, H + 0.32f, 0.25f, rgb(250, 250, 240));
            m.box(-0.46f, H + 0.08f, -0.26f, 0.46f, H + 0.2f, 0.26f, rgb(30, 30, 30));
            for (int i = 0; i < 8; i++) m.box(-W - 0.01f, 0.6f, -L + i * L / 4, W + 0.01f, 0.72f, -L + i * L / 4 + L / 8, rgb(20, 20, 20));
        }
        if (type == CAR_CRUISER) {
            m.box(-W, 0.3f, -L, W, low + 0.01f, -L * 0.45f, rgb(25, 25, 30));
            m.box(-W, 0.3f, L * 0.25f, W, low + 0.01f, L, rgb(25, 25, 30));
            m.box(-W * 0.8f, H, -0.2f, 0, H + 0.22f, 0.2f, rgb(230, 30, 30));
            m.box(0, H, -0.2f, W * 0.8f, H + 0.22f, 0.2f, rgb(30, 70, 240));
            m.box(-W + 0.1f, 0.3f, L + 0.07f, W - 0.1f, 0.7f, L + 0.25f, rgb(20, 20, 22));       // push bar
        }
        bumpers(0.28f, 0.5f); mirrors(low + 0.08f, c1 - 0.1f);
        lights(type == CAR_VELA ? 0.6f : 0.66f, 0.15f, 0.4f);
        // finishing touches: plates, door handles, sill, windscreen glints (all inside the one static mesh)
        m.box(-0.28f, 0.34f, L + 0.1f, 0.28f, 0.5f, L + 0.115f, rgb(240, 238, 225));
        m.box(-0.28f, 0.34f, -L - 0.115f, 0.28f, 0.5f, -L - 0.1f, rgb(240, 238, 225));
        for (int sd = -1; sd <= 1; sd += 2) {
            float x0 = sd < 0 ? -W - 0.03f : W, x1 = sd < 0 ? -W : W + 0.03f;
            m.box(x0, low - 0.2f, pz - 0.32f, x1, low - 0.14f, pz - 0.06f, rgb(205, 205, 210));        // door handle
            m.box(x0 + (sd < 0 ? 0.01f : -0.01f), 0.3f, c0 - 0.2f, x1 + (sd < 0 ? 0.01f : -0.01f), 0.4f, c1 + 0.2f, dark);   // sill
        }
        m.box(-W + 0.28f, low + 0.1f, c1, -W + 0.5f, H - 0.18f, c1 + 0.015f, rgb(100, 120, 155));   // glints
        m.box(-W + 0.55f, low + 0.1f, c1, -W + 0.62f, H - 0.18f, c1 + 0.015f, rgb(100, 120, 155));
    }
}
void initCars() {}
int trunkCap(int t) { static const int c[] = {2, 2, 1, 6, 2, 0, 3, 1, 4, 2, 0, 0}; return c[t]; }
float carSpeed(const Car &c) { return c.vx * sinf(c.h) + c.vz * cosf(c.h); }
void carCircles(const Car &c, float o[2][2], float &r) {
    const CarType &t = CAR_TYPES[c.type];
    r = t.wid * 0.5f + 0.1f;
    float d = t.len * 0.5f - r;
    o[0][0] = c.x + sinf(c.h) * d; o[0][1] = c.z + cosf(c.h) * d;
    o[1][0] = c.x - sinf(c.h) * d; o[1][1] = c.z - cosf(c.h) * d;
}
void damageCar(Car &c, float amount) {
    if (c.wrecked || amount <= 0) return;
    c.health -= amount / CAR_TYPES[c.type].mass / c.armor * (c.driven || c.ai == AI_CREW ? 0.7f : 1.f);   // a partner at the wheel of your ride counts too   // the player's ride is a bit tougher (CTW): chases last longer than a few rams
    if (c.health <= 0 && c.burnT <= 0) { c.health = 0; c.burnT = 4.f; } // catches fire, explodes when burnT runs out
}
// boats: no wheels, no slopes - thrust, drag, a rudder that only bites when moving, bob on the swell; land is the wall
static void updateBoat(Car &c, const CarInput &in0, float dt) {
    const CarType &t = CAR_TYPES[c.type];
    CarInput in = in0;
    if (c.wrecked) { in.throttle = in.brake = in.steer = 0; }
    float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h);
    float vf = c.vx * fx + c.vz * fz, vr = c.vx * rx + c.vz * rz;
    if (in.throttle > 0) vf += t.accel * in.throttle * clampf(1 - vf / t.top, 0, 1) * dt;
    if (in.brake > 0) vf -= (vf > 0 ? 9.f : t.accel * 0.5f) * in.brake * dt;
    vf -= vf * 0.35f * dt; if (fabsf(vf) < 0.05f && in.throttle == 0) vf = 0;
    float sp = fabsf(vf);
    float yaw = in.steer * t.steer * clampf(0.25f + sp / 10.f, 0, 1) * (vf >= -0.5f ? 1 : -1);
    if (in.handbrake) yaw *= 1.6f;
    c.h = wrapAngle(c.h - yaw * dt);
    vr *= expf(-(in.handbrake ? 0.8f : t.grip) * dt);
    c.skid = clampf(fabsf(vr) / 6.f, 0, 1);
    c.vx = fx * vf + rx * vr; c.vz = fz * vf + rz * vr;
    c.x += c.vx * dt; c.z += c.vz * dt;
    static float clk; clk += dt * 0.5f;
    c.y = -0.25f + sinf(clk * 3.1f + c.x * 0.05f) * 0.12f;
    c.pitch = lerpf(c.pitch, -clampf(vf / t.top, 0, 1) * 0.12f + sinf(clk * 2.3f + c.z * 0.07f) * 0.04f, clampf(4 * dt, 0, 1));
    c.roll = lerpf(c.roll, clampf(-vr * 0.03f + yaw * 0.08f * clampf(sp / 10, 0, 1), -0.3f, 0.3f), clampf(5 * dt, 0, 1));
    c.braking = false; c.air = false;
    float circ[2][2], r; carCircles(c, circ, r);
    for (int i = 0; i < 2; i++) {
        float px, pz;
        if (world::collideBoat(circ[i][0], circ[i][1], r, px, pz)) {
            c.x += px; c.z += pz;
            float l = sqrtf(px * px + pz * pz);
            if (l > 1e-4f) {
                float nxn = px / l, nzn = pz / l, vn = c.vx * nxn + c.vz * nzn;
                if (vn < 0) { c.vx -= 1.3f * vn * nxn; c.vz -= 1.3f * vn * nzn; c.vx *= 0.7f; c.vz *= 0.7f; c.bump = std::max(c.bump, -vn * 0.08f); if (-vn > 7) damageCar(c, (-vn - 7) * 1.2f); }
            }
            carCircles(c, circ, r);
        }
    }
}
void updateCar(Car &c, const CarInput &in0, float dt) {
    if (isBoat(c.type)) { updateBoat(c, in0, dt); return; }
    if (c.type == CAR_TRAM) return;   // kinematic: cable.cpp places it
    const CarType &t = CAR_TYPES[c.type];
    CarInput in = in0;
    if (c.wrecked) { in.throttle = 0; in.brake = 0; in.steer = 0; in.handbrake = true; }
    else if (c.health <= 0) in.throttle *= 0.4f;
    float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h);
    float vf = c.vx * fx + c.vz * fz, vr = c.vx * rx + c.vz * rz;
    c.braking = !c.wrecked && ((in.brake > 0 && vf > 0.5f) || (in.handbrake && fabsf(vf) > 1.f));
    float g = world::height(c.x, c.z);
    float slope = (world::height(c.x + fx * 1.5f, c.z + fz * 1.5f) - world::height(c.x - fx * 1.5f, c.z - fz * 1.5f)) / 3.f;
    if (!c.air) {
        // a beaten-up engine loses its top end; a burning one barely pulls
        float top = t.top * (c.health < 50 ? 0.7f + 0.3f * c.health / 50 : 1.f) * (c.flat ? 0.6f : 1.f);
        if (in.throttle > 0) {   // quadratic fall-off: punchy through the mid-range, still tops out at 'top'
            float r = clampf(vf / top, 0, 1);
            vf += t.accel * 1.15f * in.throttle * (1 - r * r) * dt * (vf < 0 ? 2.5f : 1.f);
        }
        if (in.brake > 0) {
            if (vf > 0.5f) vf -= 24 * in.brake * dt;
            else vf -= t.accel * 0.7f * in.brake * clampf(1 + vf / (t.top * 0.35f), 0, 1) * dt;
        }
        if (in.handbrake) vf = approach(vf, 0, (c.driven ? (in.throttle > 0 ? 2.2f : 7.f) : in.throttle > 0 ? 4.f : 9.f) * dt);   // power-slide: throttle holds speed through it
        vf -= vf * 0.12f * dt + (vf > 0 ? 1 : vf < 0 ? -1 : 0) * 0.6f * dt * (in.throttle > 0 ? 0 : 1);
        if (fabsf(vf) < 0.05f && in.throttle == 0 && in.brake == 0) vf = 0;
        vf -= 9.8f * slope * 0.7f * dt;
        float sp = fabsf(vf);
        float yaw = in.steer * t.steer * clampf(sp / 5.f, 0, 1) * (1.f - 0.45f * clampf(sp / t.top, 0, 1)) * (vf >= 0 ? 1 : -1);
        // counter-steer into a slide and the nose answers quicker (catching a drift)
        bool counter = fabsf(vr) > 2.5f && in.steer * vr < 0 && vf > 0;
        if (counter) yaw *= 1.35f;
        if (in.handbrake && sp > 6) {
            if (c.driven) {   // yours: the tail steps out at once, then settles at a held angle instead of spinning you round
                float slip = atan2f(fabsf(vr), sp); bool deeper = in.steer * vr >= 0;   // steering further into the slide
                yaw *= 1.9f * (deeper ? 1.f - 0.86f * clampf((slip - 0.30f) / 0.42f, 0, 1) : 1.f);
            } else yaw *= 1.5f;
        }
        c.h = wrapAngle(c.h - (yaw + c.spin) * dt);
        c.spin *= expf(-3.5f * dt); if (fabsf(c.spin) < 0.05f) c.spin = 0;
        // tyre bite: a handbrake or a big slide breaks traction, and it comes back over ~0.4 s, not instantly
        float slideFrac = clampf((fabsf(vr) - 5.f) / 7.f, 0, 1);
        float bite = in.handbrake ? (c.driven ? 0.30f : 0.16f) : 1.f - (c.driven ? 0.5f : 0.3f) * slideFrac * (in.throttle > 0 && !counter ? 1.f : 0.4f);   // on the gas you can hold a drift after letting go
        c.gripK = bite < c.gripK ? bite : approach(c.gripK, bite, (c.driven && in.throttle > 0 ? 1.9f : 2.6f) * dt);
        if (c.flat && sp > 4) c.spin += sinf(c.x * 0.7f + c.z * 0.5f) * 1.2f * dt;   // rims wander on the tarmac
        float grip = t.grip * c.gripK * (c.flat ? 0.6f : 1.f) * (1.f - 0.35f * fabsf(in.steer) * clampf(sp / t.top, 0, 1));
        float vrWas = vr; vr *= expf(-grip * dt);
        if (c.driven && in.throttle > 0 && vf > 3 && fabsf(vrWas) > 2) vf += std::min((fabsf(vrWas) - fabsf(vr)) * 0.75f, std::max(0.f, sqrtf(vf * vf + vrWas * vrWas) - vf));   // a drift bends your speed round the corner instead of throwing it away
        c.skid = clampf(fabsf(vr) / 5.f, 0, 1);
        // velocity stays in the old frame: next tick the new heading sees it as sideways slip,
        // which grip then pulls back in line (handbrake = low grip = drift)
    } else c.h = wrapAngle(c.h - c.spin * dt);
    c.vx = fx * vf + rx * vr; c.vz = fz * vf + rz * vr;
    float nx = c.x + c.vx * dt, nz = c.z + c.vz * dt;
    float ng = world::height(nx, nz);
    // vertical: follow the ground, take off over crests
    if (c.air) {
        c.vy -= 22.f * dt; c.y += c.vy * dt;
        if (c.y <= ng) { c.bump = std::max(c.bump, -c.vy * 0.15f); if (-c.vy > 12) damageCar(c, (-c.vy - 12) * 1.5f); c.y = ng; c.vy = 0; c.air = false; }
    } else {
        float groundVy = (ng - g) / dt;
        if (groundVy < -4.f && vf > 14) { c.air = true; c.vy = std::max(std::min(c.vy, 14.f), slope * vf); c.y += c.vy * dt; }   // keep the lip's upward speed (ramps launch you)
        else { c.y = ng; c.vy = groundVy; }
    }
    c.x = nx; c.z = nz;
    // world collision on both circles
    float circ[2][2], r; carCircles(c, circ, r);
    for (int i = 0; i < 2; i++) {
        float px, pz;
        if (world::collide(circ[i][0], circ[i][1], r, 0.6f, c.y, px, pz)) {
            c.x += px; c.z += pz;
            float l = sqrtf(px * px + pz * pz);
            if (l > 1e-4f) {
                float nxn = px / l, nzn = pz / l, vn = c.vx * nxn + c.vz * nzn;
                if (vn < 0) {
                    // split the hit: the part into the wall bounces back a little, the part along it mostly survives
                    // (Coulomb friction), so a glancing scrape keeps your speed and a head-on stops you dead
                    float tx = -nzn, tz = nxn, vt = c.vx * tx + c.vz * tz, hit = -vn;
                    float e = 0.22f + 0.1f * clampf(hit / 20, 0, 1);
                    float dvt = std::min(fabsf(vt), 0.3f * (1 + e) * hit + 2.5f * dt);
                    vt -= (vt > 0 ? dvt : -dvt);
                    c.vx = nxn * hit * e + tx * vt; c.vz = nzn * hit * e + tz * vt;
                    c.bump = std::max(c.bump, hit * 0.08f);
                    if (hit > 6) damageCar(c, (hit - 6) * 1.6f);
                    // clipping a corner with the front or back slews the car round
                    c.h = wrapAngle(c.h + (i == 0 ? 1 : -1) * (nxn * rx + nzn * rz) * vn * 0.006f);
                    if (hit > 9) c.gripK = std::min(c.gripK, 0.55f);
                }
            }
            carCircles(c, circ, r);
        }
    }
    float tp = c.air ? c.pitch : -atanf(slope);
    c.pitch = lerpf(c.pitch, tp, clampf(8 * dt, 0, 1));
    c.roll = lerpf(c.roll, clampf(-vr * 0.02f, -0.12f, 0.12f), clampf(6 * dt, 0, 1));
}
// CTW-style ink outline: a black copy of the body, a touch wider and longer, drawn first (depth writes off).
// Outline and body share one VBO per type/colour: the outline's scale is baked in, so a car is one bind + two ranges.
struct CarMesh { Mesh m; int nOut = 0, nWheel = 0; };
static std::map<int, CarMesh> combo;
static const CarMesh &comboFor(const Car &c) {
    int key = c.type * 16 + (c.wrecked ? 15 : (c.cop && c.type == CAR_MULE) ? (c.unit == 3 ? 13 : 14) : c.color % 10);
    auto it = combo.find(key);
    if (it != combo.end()) return it->second;
    const CarType &t = CAR_TYPES[c.type];
    MeshBuilder out; build(out, c.type, rgb(0, 0, 0));
    float sx = 1 + 0.22f / t.wid, sz = 1 + 0.22f / t.len;
    for (auto &v : out.v) { v.r = 12; v.g = 8; v.b = 20; v.a = 255; v.x *= sx; v.y -= 0.03f; v.z *= sz; }
    MeshBuilder body; build(body, c.type, carColor(c));
    CarMesh &cm = combo[key]; cm.nOut = (int)out.v.size(); cm.nWheel = s_nWheel;
    out.v.insert(out.v.end(), body.v.begin(), body.v.end());
    cm.m.upload(out);
    return cm;
}
void drawCar(const Car &c) {
    M4 m = m4trans(c.x, c.y, c.z) * m4roty(c.h) * m4rotx(c.pitch) * m4rotz(c.roll);
    glPushMatrix(); glMultMatrixf(m.m);
    const CarMesh &cm = comboFor(c);
    cm.m.bind();
    int w = c.wheelsLive ? cm.nWheel : 0;   // live wheels are drawn separately, all cars in one batch
    glDepthMask(GL_FALSE); cm.m.drawRange(w, cm.nOut - w); glDepthMask(GL_TRUE);
    cm.m.drawRange(cm.nOut + w, cm.m.n - cm.nOut - w);
    Mesh::unbind();
    glPopMatrix();
}
static MeshBuilder wheelMB;
void updateWheels(float dt, float cx, float cz) {
    wheelMB.v.clear(); int budget = g_quality ? 6 : 12; float R2 = g_quality ? 26 * 26.f : 38 * 38.f;
    for (auto &c : cars) {
        c.wheelsLive = false; float dx = c.x - cx, dz = c.z - cz;
        if (isBoat(c.type) || c.type == CAR_TRAM || c.wrecked) continue;
        float d2 = dx * dx + dz * dz; if (d2 > R2 * 2.5f || !cull::sphere(c.x, c.y + 0.7f, c.z, CAR_TYPES[c.type].len * 0.6f)) { c.lastH = c.h; continue; }
        const CarType &t = CAR_TYPES[c.type]; float r = wheelR(c.type), v = c.vx * sinf(c.h) + c.vz * cosf(c.h);
        if (dt > 0) {
            float yaw = wrapAngle(c.h - c.lastH) / dt, st = fabsf(v) > 0.8f ? clampf(atanf(yaw * t.len * 0.68f / v), -0.55f, 0.55f) : c.steerVis;
            c.steerVis += (st - c.steerVis) * clampf(12 * dt, 0, 1); c.wheelRot = fmodf(c.wheelRot + v * dt / r, 2 * PI); c.lastH = c.h;
        }
        if (!budget) continue; budget--; c.wheelsLive = true;
        M4 m = m4trans(c.x, c.y, c.z) * m4roty(c.h) * m4rotx(c.pitch) * m4rotz(c.roll);
        float wz = t.len / 2 * 0.68f, wx = t.wid / 2 * 0.92f; RGB hub = c.type == CAR_VELA ? rgb(210, 210, 215) : c.type == CAR_CRUISER ? rgb(120, 120, 126) : rgb(165, 165, 170);
        for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) {
            float a = sz > 0 ? c.steerVis : 0, ca = cosf(a), sa = sinf(a), ox = sx * wx, oz = sz * wz;
            auto P3 = [&](float lx, float ly, float lz) { float X = ox + lx * ca + lz * sa, Y = r + ly, Z = oz - lx * sa + lz * ca;   // hub space -> world
                return V3{m.m[0] * X + m.m[4] * Y + m.m[8] * Z + m.m[12], m.m[1] * X + m.m[5] * Y + m.m[9] * Z + m.m[13], m.m[2] * X + m.m[6] * Y + m.m[10] * Z + m.m[14]}; };
            auto tri = [&](V3 A, V3 B, V3 C, RGB k) { for (V3 q : {A, B, C}) { Vtx o = {}; o.x = q.x; o.y = q.y; o.z = q.z; o.r = k.r; o.g = k.g; o.b = k.b; o.a = 255; wheelMB.v.push_back(o); } };
            const int N = 8; float out = sx * 0.18f, in = -sx * 0.18f; V3 e[N], f[N];
            for (int i = 0; i < N; i++) { float q = c.wheelRot + i * 2 * PI / N; e[i] = P3(out, cosf(q) * r, sinf(q) * r); f[i] = P3(in, cosf(q) * r, sinf(q) * r); }
            for (int i = 0; i < N; i++) { int j = (i + 1) % N; RGB k = i & 1 ? rgb(20, 20, 24) : rgb(36, 36, 41); tri(e[i], e[j], f[j], k); tri(e[i], f[j], f[i], k); }
            for (int i = 1; i + 1 < N; i++) tri(e[0], e[i], e[i + 1], rgb(25, 25, 28));
            for (int b = 0; b < 2; b++) {   // two crossed spokes, so you can see it turn
                float q = c.wheelRot + b * PI / 2, y = cosf(q) * r * 0.66f, z = sinf(q) * r * 0.66f, py = -sinf(q) * r * 0.2f, pz = cosf(q) * r * 0.2f, x = out + sx * (0.015f + b * 0.006f);
                V3 A = P3(x, y + py, z + pz), B = P3(x, y - py, z - pz), C = P3(x, -y - py, -z - pz), D = P3(x, -y + py, -z + pz); RGB k = b ? hub : shade(hub, 0.86f);
                tri(A, B, C, k); tri(A, C, D, k);
            }
        }
    }
}
void drawWheels() { if (!wheelMB.v.empty()) { glDisable(GL_TEXTURE_2D); drawArrays(wheelMB.v.data(), (int)wheelMB.v.size()); } }
void drawCarShadow(const Car &c) {
    const CarType &t = CAR_TYPES[c.type];
    float L = t.len / 2 + 0.2f, W = t.wid / 2 + 0.15f, off = 0.9f + t.hgt * 0.45f + (c.y - world::height(c.x, c.z));
    float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h);
    float cx = c.x - 0.62f * off, cz = c.z - 0.52f * off, y = world::height(cx, cz) + 0.18f;
    V3 p[4] = {{cx + fx * L + rx * W, y, cz + fz * L + rz * W}, {cx + fx * L - rx * W, y, cz + fz * L - rz * W},
               {cx - fx * L - rx * W, y, cz - fz * L - rz * W}, {cx - fx * L + rx * W, y, cz - fz * L + rz * W}};
    Vtx v[6] = {{p[0].x,p[0].y,p[0].z,0,0,10,8,30,110},{p[1].x,p[1].y,p[1].z,0,0,10,8,30,110},{p[2].x,p[2].y,p[2].z,0,0,10,8,30,110},
                {p[0].x,p[0].y,p[0].z,0,0,10,8,30,110},{p[2].x,p[2].y,p[2].z,0,0,10,8,30,110},{p[3].x,p[3].y,p[3].z,0,0,10,8,30,110}};
    drawArrays(v, 6);
}
