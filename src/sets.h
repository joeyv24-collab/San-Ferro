#pragma once
// Built rooms: the grow house, the lab and the Pink Pelican. Low-poly, painted surfaces, ink on every edge and light baked in from the
// lamps you can see. 1 unit = 1 metre, x right, z towards the camera, the front wall missing.
#include "render.h"
namespace sets {
enum { GROW, LAB, CLUB, STREET, NSET };   // STREET: outside the club, at night
enum { MT_PLAIN, MT_BRICK, MT_TILE, MT_PLASTER, MT_CONC, MT_WOOD, MT_METAL, MT_CLOTH, MT_POSTER, NMT };
void wants(); GLuint tex(int mt);
void draw(int set);                      // the shell and everything that doesn't move (projection and view already set)
void glow(int set, float t, float k = 1);// lamp light, dust, liquids: blended, after the people
void plant(float x, float y, float z, float yaw, float size, float grown, float sway);   // grown 0..1
extern bool distant;                     // plants out of focus at the back of a close-up: no ink, no flowers
void bud(const M4 &m, float glowk = 0);  // one flower on its own (the trimming game)
void figure(float x, float z, float yaw, int kind, int who, float t);   // hired help in hazmat yellow
void ortho();                            // back to plain 2D state
struct Kit {                             // for building other small things in the same style
    MeshBuilder m[NMT], ink;
    void box(int mt, float x0, float y0, float z0, float x1, float y1, float z1, RGB c, float e = 0.022f, float s = 0.5f);
    void beam(int mt, V3 a, V3 b, float w, RGB c, float e = 0.018f);
    void cyl(int mt, V3 b, float r0, float r1, float h, int n, RGB c, float e = 0.022f);
    void ball(V3 c, float r, float sy, RGB col, float e = 0.02f, int n = 8);
};
struct Built { Mesh m[NMT], ink; void make(Kit &k); void draw() const; void free(); };
}
