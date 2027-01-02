#pragma once
#include "render.h"
#include <vector>

// San Ferro: 4.6 km square map, 8 m cells, 96 m city blocks, streamed in
// 192 m chunks around the camera.
namespace world {
const int CELL = 8, BLOCK = 96, CHUNK = 192, NCH = 24, SIZE = NCH * CHUNK, NC = SIZE / CELL;

enum Cell : uint8_t { C_WATER, C_ROAD, C_WALK, C_LOT, C_PARK, C_BEACH, C_PIER, C_BRIDGE, C_PLAZA, C_DRIVE };   // C_DRIVE: a road off the grid (citymap.h) - asphalt, but not one of the streets the grid drivers know

enum Style { S_TOWER, S_MID, S_ROW, S_WARE, S_SPARSE, S_FOREST };
struct District {
    const char *name; float sx, sz; Style style; RGB a, b, c; // seed + palette
    int carBias; // preferred vehicle type for parked cars
};
extern const District DISTRICTS[];
extern const int NDIST;
const int NTURF = 19;                     // the districts gangs fight over; the rest are islands

struct Box { float x0, z0, x1, z1, top; };
struct Spawn { float x, z, heading; int type; uint32_t seed; };
struct Lamp { V3 p; };

void init();                     // the city, laid out
void paint();                    // and its textures
uint8_t cellAt(float x, float z);
int districtAt(float x, float z);
const char *districtName(int d);
float height(float x, float z);           // walkable surface (deck on bridge)
bool isWater(float x, float z);
inline bool drivable(int c) { return c == C_ROAD || c == C_DRIVE || c == C_BRIDGE; }
// circle-vs-world collision. returns true if pushed; writes push-out vector.
bool collide(float x, float z, float r, float maxStep, float y, float &px, float &pz);
bool collideBoat(float x, float z, float r, float &px, float &pz);   // boats: everything but open water (and under bridges) is solid
bool ready(float x, float z);              // is the ground there built yet?
void spikeReport(); void spikeReset();
void stream(float x, float z, bool all);  // keep chunks around a point loaded
void draw(V3 cam, float night);
const uint8_t *rawCells(int &n); uint64_t hillKey(); void halt(); void ahead(float x, float z, double most = 1); void hold(); void expect(float x, float z); void wants(); void wantSigns(); void worldHash(bool chunks); void signCount(); void sunStat(); void roadAudit();                          // test harness
void shadowMark(int what);               // stencil for shadows: 2 the city's, 1 cars and people, 0 finished
void lightPool(float x, float y, float z, float r, RGB c, float k);   // light for the next drawNight to cast: k 0..1
void lightFan(const V3 *p, const RGB *c, int n);                    // the same as loose triangles, one colour per corner
void drawNight(float night);              // emissive windows + lamp glows (call after night tint)
GLuint minimap();                          // 512x512 texture of the whole city
GLuint streetMap(float x, float z, float reach, bool work, float &x0, float &z0);   // the 512 m round you at a metre to the pixel, buildings and all (streetmap.inc). 0: not ready, or too far off the middle
extern unsigned nearDone; float footing(float x, float z);   // what it costs to walk there: 1 a pavement, 0 no way through
// new parked cars when chunks load (consumed by game)
std::vector<Spawn> &pendingSpawns();
std::vector<Spawn> &pendingPickups();       // type = weapon index or 9 (health)
bool blocksShot(float x, float z, float y);  // building/prop in the way of a bullet
bool pumpAt(float x, float z, float r, int &id, V3 &p);   // nearest petrol pump within r (signs.inc)
bool signalized(int ix, int iz);            // intersection (ix*96+8, iz*96+8) has traffic lights
bool nearestCell(float x, float z, int type, float maxR, float &ox, float &oz); // centre of nearest cell of a type
int loadedChunks();
void creekJumps(float &xa, float &xb, float &z0, float &z1);   // the two bridge-out streets over Ferro Creek and its banks
int vertexCount();
void setView(float x, float z, float r);   // cull chunks outside this circle
int localCar(int district, float k, bool parked = false);   // 0, or something you'd only see round there. k: 0..1, the dice
int localBike(int district, float k);   // what they ride there: one of the five
float tallestNear(float x, float z, float r); // highest roof around a point
float tight(float x, float z, float y);         // 0 out in the open, 1 between two walls
void alleyAudit(); void alleyBins(std::vector<V3> &out);          // the big bin in every alley: x, z, and in y which way it's pushed
}
