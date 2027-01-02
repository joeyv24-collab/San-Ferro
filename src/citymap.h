#pragma once
// The shape of San Ferro: coastline, islands, lakes, which block edges have a street, and the "drives" - the roads that
// don't follow the grid (Markup Street's diagonal, the waterfront curve, park drives, the crown loop). world.cpp turns
// it into cells, heights and meshes; gps.cpp, traffic.cpp and the map read the drives directly.
#include "render.h"
#include <vector>
#include <stdint.h>
namespace city {
enum DriveKind { D_AVENUE, D_PARK, D_STUB };   // avenue: kerbs, pavement, yellow line. park: just a road through grass. stub: joins a street to a drive
struct Drive {
    const char *name; DriveKind kind; bool loop, traffic; float half;
    std::vector<V2> p; std::vector<float> s;   // points ~6 m apart and the distance along at each
    float len() const { return s.empty() ? 0 : s.back(); }
    float x0, z0, x1, z1;                      // bounding box (centre line)
};
extern std::vector<Drive> drives;
void init();                                   // coast tests + smooth drives; call first
void landRow(float z, uint8_t *out, int n, float cell);   // a whole row of cell centres at once
bool land(float x, float z);                   // inside the coast or an island, and not in a lake
bool lake(float x, float z);
bool beach(float x, float z);                  // sandy shore here, if it's near enough to the water
bool hilltop(float x, float z);                 // kept wild
bool circus(float x, float z);                  // the green inside Park Mercedes Circle
bool reserved(float x, float z);                // ground a landmark stands on: no streets, no lots
bool parkland(float x, float z);               // the big park, the panhandle, the small square parks and the hilltops
extern const float PARK_X0, PARK_Z0, PARK_X1, PARK_Z1;
// streets: bit per block edge. v(bx,bz) runs from junction (bx,bz) south to (bx,bz+1); h(bx,bz) runs east to (bx+1,bz)
enum { GN = 49 };
bool v(int bx, int bz); bool h(int bx, int bz);
void streets(int (*districtAt)(float, float), bool (*blocked)(float, float));   // lay the grid, prune dead ends, join it to the drives
void plan(std::vector<uint8_t> &o); bool plan(const uint8_t *&p, const uint8_t *e, size_t rest);   // the streets, as streets() left them: out to a file, and back in again (see plan.inc; rest: what has to come after them)
float driveDist(float x, float z, int *di = 0, float *s = 0, float maxR = 60, bool stubs = true);   // to the nearest centre line; 1e9 if none within maxR
void at(const Drive &d, float s, float &x, float &z, float &hx, float &hz);     // point and direction at distance s
struct Pier { float x0, z0, x1, z1; bool vert; int num, kind; };   // kind 0 open wharf, 1 long shed, 2 the fun one with the wheel
struct Piers { const Pier *begin() const; const Pier *end() const; };
extern const Piers piers;
extern const float GATE_X0, GATE_X1, BAY_Z0, BAY_Z1;   // the two bridges: columns of the north one, rows of the east one
struct Sight { const char *name; float x, z; };
extern const Sight sights[]; extern const int NSIGHTS;   // the places worth a detour, for the map
const char *signText(const char *name);      // the same name as it hangs over the street: [blacked out] {sprayed on}
const char *roadName(float x, float z);         // what's this road called? "" off the named ones
int driveAt(int bx, int bz, bool &end);        // the through drive that starts (or, end = true, finishes) at this junction; -1 none
// old map (rounded square) -> where the same spot of the same district is now
void remap(float &x, float &z);
}
