#pragma once
#include <sys/types.h>
#undef quad   // the Vita's newlib has "#define quad quad_t", which renames MeshBuilder::quad in some files and not others
#include "gl_api.h"
#include "mathx.h"
#include <memory>
#include <vector>
#include <stdint.h>

struct Vtx { float x, y, z, u, v; uint8_t r, g, b, a; };
// a vector of vertices that doesn't zero what it's about to have written into it (resize() is on every frame's hot path)
template <class T> struct RawAlloc : std::allocator<T> {
    template <class U> struct rebind { typedef RawAlloc<U> other; };
    RawAlloc() {} template <class U> RawAlloc(const RawAlloc<U> &) {}
    template <class U> void construct(U *p) { ::new ((void *)p) U; }
    template <class U, class... A> void construct(U *p, A &&...a) { ::new ((void *)p) U(std::forward<A>(a)...); }
};
typedef std::vector<Vtx, RawAlloc<Vtx>> VtxVec;
struct RGB { uint8_t r, g, b; };
inline RGB rgb(int r, int g, int b) { return {(uint8_t)r, (uint8_t)g, (uint8_t)b}; }
RGB shade(RGB c, float k);
RGB mix(RGB a, RGB b, float t);
float faceLight(V3 n);  // baked sun shading factor for a face normal

struct LeanVtx { float x, y, z; uint8_t r, g, b, a; };
struct MeshBuilder {
    VtxVec v;
    void tri(V3 a, V3 b, V3 c, RGB col, uint8_t alpha = 255);
    // quad a-b-c-d counter-clockwise when seen from outside; optional uv rect
    void quad(V3 a, V3 b, V3 c, V3 d, RGB col, uint8_t alpha = 255,
              float u0 = 0, float v0 = 0, float u1 = 0, float v1 = 0);
    void quadShaded(V3 a, V3 b, V3 c, V3 d, RGB col, uint8_t alpha = 255,
                    float u0 = 0, float v0 = 0, float u1 = 0, float v1 = 0);
    // axis-aligned box, all faces shaded; skipBottom default
    void box(float x0, float y0, float z0, float x1, float y1, float z1, RGB col, bool top = true);
    // box rotated around Y by angle at center, given half extents
    void obox(V3 c, float hx, float hy, float hz, float ang, RGB col);
    // n-sided prism / frustum around Y axis
    void cylinder(V3 base, float r0, float r1, float h, int sides, RGB col, bool cap = true);
    void clear() { v.clear(); }
};

struct Mesh {
    GLuint vbo = 0; int n = 0; bool lean = false;   // lean: place and colour only, a third smaller. For anything drawn without a texture
    void uploadLean(const MeshBuilder &b);
    void uploadLean(const LeanVtx *v, int count);
    void upload(const MeshBuilder &b);
    void upload(const Vtx *v, int count);
    void free();
    void draw() const;
    // bind once, then draw any number of vertex ranges [first, first+count)
    void bind() const;
    void drawRange(int first, int count) const;
    static void unbind();
};
// A big static mesh (e.g. rails across the city) split into square cells, each culled against the view on its own.
struct SpatialMesh {
    struct Part { Mesh m; float b[6]; };
    std::vector<Part> parts;
    void build(const MeshBuilder &b, float cell);
    void draw() const;
    void free();
    bool empty() const { return parts.empty(); }
};
extern int perfDraws, perfTris;
void drawArrays(const Vtx *v, int n);   // client-side, for dynamic geometry (merged into one draw inside begin2D/end2D)

// View-frustum culling for the city view. main.cpp sets it once the camera is known and switches it off when the
// 3D pass ends, so everything else (safehouse rooms, menus) is never culled. All tests are conservative.
namespace cull {
extern bool on;
void set(const M4 &proj, const M4 &view);
void off();
bool sphere(float x, float y, float z, float r);                           // true = maybe visible
bool box(float x0, float y0, float z0, float x1, float y1, float z1);      // world AABB
// visible ground rectangle (world xz bounds of the frustum between heights y0..y1); false when culling is off
bool groundRect(float y0, float y1, float &x0, float &z0, float &x1, float &z1);
}

namespace world { void dropLids(MeshBuilder &ink); void inkShell(const MeshBuilder &op, size_t v0, MeshBuilder &ink, float e); }   // an outline for everything built since v0: draw it inside out
void drawIndexedTex(const Vtx *v, const uint16_t *idx, int n);   // full vertices, shared: a third of the copying drawArrays would do
void drawIndexed(const void *posColour, int verts, const uint16_t *idx, int n);   // 16-byte vertices (x y z rgba), untextured: a crowd in one go
GLuint paintedTexture(const char *name, int shrinkX = 1, int shrinkY = 1);   // a surface from assets/tex.bin (tools/mktex.py), 0 if it isn't there
void wantTexture(const char *name, int sx = 1, int sy = 1); void wantTextures();   // say what you'll be asking for; then: that's everything, go and get it
GLuint makeTexture(int w, int h, const void *rgba, bool linear, bool repeat);

// 2D overlay
extern float shift2DX, shift2DY; void begin2D();
void end2D();
void grad2D(float x, float y, float w, float h, RGB c, uint8_t tl, uint8_t tr, uint8_t br, uint8_t bl);
void rect2D(float x, float y, float w, float h, RGB c, uint8_t a = 255);
void circle2D(float cx, float cy, float r, RGB c, uint8_t a, int seg = 28);
void initFont();
// size = pixel scale per font pixel; skew > 0 = italic. outline draws a dark rim.
void text2D(float x, float y, const char *s, float size, RGB c, uint8_t a = 255, float skew = 0, bool outline = true);
void textMask2D(float x, float y, const char *s, float size, RGB c, uint8_t a = 255, float skew = 0);
float chatWidth(const char *s, float size); void chat2D(float x, float y, const char *s, float size, RGB c, uint8_t a = 255);   // upper and lower case: texts, talking
int chatWrap(const char *s, float size, float w, char out[][72], int max);
float textWidth(const char *s, float size);

// ---- 2D batching. Between begin2D/end2D, rect2D/circle2D/text2D/drawArrays are appended to one vertex batch and
// drawn together (untextured shapes ride along with the font texture through a solid white texel). Every GL state
// change made through the wrappers below flushes the pending batch first, so callers can keep changing blend
// modes, textures and matrices freely and still get exactly the old result with far fewer draw calls.
namespace r2d { extern bool pending; extern bool texOn; void flush(); }
// the same merging for a run of 3D drawArrays calls (e.g. all the blob shadows): wrap them in beginBatch/endBatch
void beginBatch();
void endBatch();
inline void sfSync() { if (r2d::pending) r2d::flush(); }
#ifndef SF_RENDER_IMPL
inline void sfEnable(GLenum c) { sfSync(); if (c == GL_TEXTURE_2D) r2d::texOn = true; glEnable(c); }
inline void sfDisable(GLenum c) { sfSync(); if (c == GL_TEXTURE_2D) r2d::texOn = false; glDisable(c); }
inline void sfBlendFunc(GLenum a, GLenum b) { sfSync(); glBlendFunc(a, b); }
inline void sfBindTexture(GLenum t, GLuint x) { sfSync(); glBindTexture(t, x); }
inline void sfDepthMask(GLboolean f) { sfSync(); glDepthMask(f); }
inline void sfDepthFunc(GLenum f) { sfSync(); glDepthFunc(f); }
inline void sfAlphaFunc(GLenum f, GLfloat r) { sfSync(); glAlphaFunc(f, r); }
inline void sfMatrixMode(GLenum m) { sfSync(); glMatrixMode(m); }
inline void sfLoadMatrixf(const GLfloat *m) { sfSync(); glLoadMatrixf(m); }
inline void sfLoadIdentity() { sfSync(); glLoadIdentity(); }
inline void sfMultMatrixf(const GLfloat *m) { sfSync(); glMultMatrixf(m); }
inline void sfPushMatrix() { sfSync(); glPushMatrix(); }
inline void sfPopMatrix() { sfSync(); glPopMatrix(); }
inline void sfColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { sfSync(); glColor4f(r, g, b, a); }
inline void sfColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a) { sfSync(); glColor4ub(r, g, b, a); }
inline void sfClear(GLbitfield m) { sfSync(); glClear(m); }
inline void sfViewport(GLint x, GLint y, GLsizei w, GLsizei h) { sfSync(); glViewport(x, y, w, h); }
inline void sfDrawArrays(GLenum m, GLint f, GLsizei n) { sfSync(); glDrawArrays(m, f, n); }
inline void sfFinish() { sfSync(); glFinish(); }
inline void sfCullFace(GLenum m) { sfSync(); glCullFace(m); }
inline void sfFrontFace(GLenum m) { sfSync(); glFrontFace(m); }
inline void sfDeleteTextures(GLsizei n, const GLuint *t) { sfSync(); glDeleteTextures(n, t); }
inline void sfTexParameteri(GLenum t, GLenum p, GLint v) { sfSync(); glTexParameteri(t, p, v); }
inline void sfReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, void *d) { sfSync(); glReadPixels(x, y, w, h, f, t, d); }
inline void sfTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum ty, const void *d) { sfSync(); glTexImage2D(t, l, i, w, h, b, f, ty, d); }
#define glEnable sfEnable
#define glDisable sfDisable
#define glBlendFunc sfBlendFunc
#define glBindTexture sfBindTexture
#define glDepthMask sfDepthMask
#define glDepthFunc sfDepthFunc
#define glAlphaFunc sfAlphaFunc
#define glMatrixMode sfMatrixMode
#define glLoadMatrixf sfLoadMatrixf
#define glLoadIdentity sfLoadIdentity
#define glMultMatrixf sfMultMatrixf
#define glPushMatrix sfPushMatrix
#define glPopMatrix sfPopMatrix
#define glColor4f sfColor4f
#define glColor4ub sfColor4ub
#define glClear sfClear
#define glViewport sfViewport
#define glDrawArrays sfDrawArrays
#define glFinish sfFinish
#define glCullFace sfCullFace
#define glFrontFace sfFrontFace
#define glDeleteTextures sfDeleteTextures
#define glTexParameteri sfTexParameteri
#define glReadPixels sfReadPixels
#define glTexImage2D sfTexImage2D
#endif
