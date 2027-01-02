#pragma once
// Town dressing: the landmarks and running jokes that make San Ferro San Ferro. Nothing here knows a coordinate:
// town.cpp looks at the finished map (districts, cells, heights) and finds each thing a home near its district,
// or quietly leaves it out. townart.cpp builds the shapes; world.cpp calls build() as each chunk is generated.
#include "render.h"
#include "world.h"
#include <vector>
#include <functional>
namespace town {
enum { MAXS = 256 };
enum Kind { POINTY, CITYHALL, PIERPLAZA, STANDOFF, SISTERS, WIGGLE, PALACE, COOKIE, SPOON, LAKE, BURRITO, LAVALAMP, FOGMACHINE, SANDCASTLE,
            CANNONS, DRUMS, FORK, NOZZLE, SPILL, SEALIONS, LIVER, PIANO, LIBRARY, PARKLET, ROBOTAXI, SCRAM, PARROTS, RAINBOW,
            MOOPALACE, CASTLE, ROCKET, CROWN, STARTERJAR, GRILL, GUNSHOP,
            MOTEL, DRIVEIN, TRAILERS, KNOCKS, CARWASH, SKATEPARK, GARDEN, CHURCH, JUNKYARD, FLEAS, CEMETERY, STORAGE, MINIGOLF, BIGBUNS, NUMBERTWO, BIGEMPTY, GUTTERBALLS, PINKPELICAN, LUCKYBOWL, NKINDS };   // MOTEL on: a whole block each, all down south
struct Site {
    int kind, var; float x, z, y;          // centre; y = the highest ground under it
    float hw, hd;                          // half width (along the front) and half depth
    int dir;                               // which way the front faces: 0 +z (the camera's side), 1 -z, 2 +x, 3 -x
    const char *name, *joke; bool big; uint32_t seed;
    float x0, z0, x1, z1;                  // ground it takes
};
// what the shapes are poured into while a chunk is built (world.cpp fills these in)
struct Out {
    MeshBuilder &op, &neon; std::vector<world::Box> &boxes;
    std::function<void(V3, RGB, float)> glow;                                     // a pool of light at night
    std::function<void(float, float, float, float, float)> shadow;                // x0 z0 x1 z1 height
    std::function<void(V3, V3, V3, V3, RGB, float, float, float)> wall;           // a wall of windows: corners, colour, width, height, how lit
    std::function<void(int, float, float, float, float, RGB, float)> pave;        // ground cover: 0 paving 1 grass 2 gravel 3 planks 4 sand 5 asphalt
    std::function<void(float, float, float)> tree, palm;                          // x z size
    std::function<void(float, float, float, float)> lamp;                         // x z, arm direction
    std::function<void(float, float, float, float, float, RGB, RGB, int)> house;  // a gabled row house: x0 z0 x1 z1, height, wall, roof, which face is the front (0 S 1 N 2 E 3 W)
    std::function<void(float, float, float, int)> park;                           // a real car, yours if you want it: x z, heading, type
};
bool blocks(float x0, float z0, float x1, float z1);     // world gen: a landmark stands here, build nothing else on it
void build(int ci, int cj, Out &o, int step, int steps); // everything whose centre is in this chunk, a share of it per step
void drawInk(const std::vector<int> &near); void dropInk(int i);   // comic outlines for the plots in view
void hangInk(); bool raftBox(float b[4]), rafts(float x, float z, float r, float &px, float &pz);   // the sea lions' pontoons: a boat can't go through those
const std::vector<Site> &sites(); void bakePlan(const char *file);
void update(float dt); void draw(float t); void drawNight(float night, float t); void hud(float dt);
bool debug(const char *s);
}
