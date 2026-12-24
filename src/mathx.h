#pragma once
#include <cmath>
#include <math.h>
#include <stdint.h>
// The console's own sinf/cosf/floorf are calls into a library written for exactness; a frame makes a couple of thousand of them. These are inline and
// good to a few millionths, which is far under a pixel (or anything you can hear).
static inline float sf_poly(float x) { const float q = x * x; return x * (0.99999999f + q * (-0.16666657f + q * (0.0083330255f + q * (-0.00019807414f + q * 2.6019031e-6f)))); }   // -pi/2 .. pi/2
static inline float sf_turn(float x) { const float k = x * 0.15915494f; const float n = (float)(int)(k + (k >= 0 ? 0.5f : -0.5f)); return (x - n * 6.28125f) - n * 0.0019353072f; }          // -pi .. pi
static inline float sf_sin(float x) { x = sf_turn(x); if (x > 1.5707963f) x = 3.1415927f - x; else if (x < -1.5707963f) x = -3.1415927f - x; return sf_poly(x); }
static inline float sf_cos(float x) { x = sf_turn(x); return sf_poly(1.5707963f - (x < 0 ? -x : x)); }
static inline float sf_floor(float x) { const int i = (int)x; return (float)(i - (x < (float)i)); }
#define sinf(x) sf_sin(x)
#define cosf(x) sf_cos(x)
#define floorf(x) sf_floor(x)
static const float PI = 3.14159265f;
struct V2 { float x, z; };
struct V3 { float x, y, z; };
inline V3 v3(float x, float y, float z) { return {x, y, z}; }
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return sqrtf(dot(a, a)); }
inline V3 norm(V3 a) { float l = len(a); return l > 1e-6f ? a * (1.f / l) : a; }
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float smooth(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
inline float wrapAngle(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
inline float approach(float v, float t, float d) { return v < t ? (v + d > t ? t : v + d) : (v - d < t ? t : v - d); }

// column-major 4x4, matches glLoadMatrixf
struct M4 { float m[16]; };
inline M4 m4id() { M4 r = {{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}}; return r; }
inline M4 operator*(const M4 &a, const M4 &b) {
    M4 r;   // a column at a time: four lanes wide, so it turns into four vector multiply-adds per column
    for (int c = 0; c < 16; c += 4) { const float x = b.m[c], y = b.m[c + 1], z = b.m[c + 2], w = b.m[c + 3]; for (int i = 0; i < 4; i++) r.m[c + i] = a.m[i] * x + a.m[4 + i] * y + a.m[8 + i] * z + a.m[12 + i] * w; }
    return r;
}
inline M4 m4trans(float x, float y, float z) { M4 r = m4id(); r.m[12] = x; r.m[13] = y; r.m[14] = z; return r; }
inline M4 m4scale(float s) { M4 r = m4id(); r.m[0] = r.m[5] = r.m[10] = s; return r; }
inline M4 m4scale3(float x, float y, float z) { M4 r = m4id(); r.m[0] = x; r.m[5] = y; r.m[10] = z; return r; }
inline M4 m4roty(float a) { M4 r = m4id(); float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r; }
inline M4 m4rotx(float a) { M4 r = m4id(); float c = cosf(a), s = sinf(a); r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r; }
inline M4 m4rotz(float a) { M4 r = m4id(); float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r; }
inline M4 m4persp(float fovy, float asp, float n, float f) {
    float t = 1.f / tanf(fovy * 0.5f); M4 r = {{0}};
    r.m[0] = t / asp; r.m[5] = t; r.m[10] = (f + n) / (n - f); r.m[11] = -1; r.m[14] = 2 * f * n / (n - f);
    return r;
}
inline M4 m4ortho(float l, float r_, float b, float t, float n, float f) {
    M4 r = m4id();
    r.m[0] = 2 / (r_ - l); r.m[5] = 2 / (t - b); r.m[10] = -2 / (f - n);
    r.m[12] = -(r_ + l) / (r_ - l); r.m[13] = -(t + b) / (t - b); r.m[14] = -(f + n) / (f - n);
    return r;
}
inline M4 m4lookat(V3 eye, V3 at, V3 up) {
    V3 f = norm(at - eye), s = norm(cross(f, up)), u = cross(s, f);
    M4 r = {{s.x, u.x, -f.x, 0, s.y, u.y, -f.y, 0, s.z, u.z, -f.z, 0, -dot(s, eye), -dot(u, eye), dot(f, eye), 1}};
    return r;
}
inline V3 m4xform(const M4 &a, V3 p, float *w = 0) {
    float x = a.m[0]*p.x + a.m[4]*p.y + a.m[8]*p.z + a.m[12];
    float y = a.m[1]*p.x + a.m[5]*p.y + a.m[9]*p.z + a.m[13];
    float z = a.m[2]*p.x + a.m[6]*p.y + a.m[10]*p.z + a.m[14];
    float ww = a.m[3]*p.x + a.m[7]*p.y + a.m[11]*p.z + a.m[15];
    if (w) *w = ww;
    return {x, y, z};
}
// deterministic hash RNG
inline uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16; return x; }
inline uint32_t hash2(int a, int b, int c = 0) { return hash32((uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u ^ (uint32_t)c * 83492791u); }
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed ? seed : 1) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() & 0xFFFFFF) / 16777216.f; }
    float r(float a, float b) { return a + (b - a) * f(); }
    int i(int a, int b) { return a + (int)(next() % (uint32_t)(b - a + 1)); }
};
