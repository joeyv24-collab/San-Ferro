#pragma once
#include "render.h"
#include <vector>
// Shadows with the right shape (shade.cpp): whatever's moving is laid flat on the ground, away from the sun, or from the nearest street lamp once it's dark.
namespace umbra {
struct Ground { float x = 0, y = 0, z = 0, gx = 0, gz = 0, kx = 0, kz = 0; uint8_t a = 0; };   // the ground under somebody, and which way (and how far) a metre of height falls
Ground under(float x, float z, float alpha = 1, bool wide = false);   // wide: something as long as a car, so the slope's measured both ways
static inline void lay(const Ground &g, float x, float y, float z, float *o) { float h = y - g.y - (x - g.x) * g.gx - (z - g.z) * g.gz; h = h < 0 ? 0 : h; o[0] = x + g.kx * h; o[2] = z + g.kz * h; o[1] = g.y + (o[0] - g.x) * g.gx + (o[2] - g.z) * g.gz + 0.17f; }
void solid(const Ground &g, const V3 *v, int n, const uint16_t *ix, int ni);   // any shape at all: every corner goes down, the triangles are the same ones
void prism(const Ground &g, const V3 *lo, const V3 *hi, int n);                // what's between two outlines, one above the other (n corners each)
void touch(const Ground &g, float x, float z, float h, float rx, float rz, float alpha, float core = 0);   // the soft dark patch where something meets the ground, sun or no sun. rx, rz: half its width and length, core: how much of that is as dark as it gets
void lamp(float x, float z, float on);   // a street lamp that's lit and in view: remembered for the next picture
void frame();                            // those lamps are the ones to go by from here
void flush();                            // all of it, in one go
// a lighter skin for the job: points close together become one. ids: the points that are left, ix: triangles between them
void thin(const float *xyz, int stride, int n, const uint16_t *idx, int ni, float cell, std::vector<uint16_t> &ids, std::vector<uint16_t> &ix);
}
