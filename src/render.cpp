#define SF_RENDER_IMPL
#include "render.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "platform.h"
#include <algorithm>

static const V3 SUN = {0.5f, 0.75f, 0.42f};
RGB shade(RGB c, float k) {
    return {(uint8_t)clampf(c.r * k, 0, 255), (uint8_t)clampf(c.g * k, 0, 255), (uint8_t)clampf(c.b * k, 0, 255)};
}
RGB mix(RGB a, RGB b, float t) {
    return {(uint8_t)lerpf(a.r, b.r, t), (uint8_t)lerpf(a.g, b.g, t), (uint8_t)lerpf(a.b, b.b, t)};
}
float faceLight(V3 n) {
    n = norm(n);
    float d = dot(n, norm(SUN));
    return 0.62f + 0.42f * (d > 0 ? d : d * 0.25f);
}
void MeshBuilder::tri(V3 a, V3 b, V3 c, RGB col, uint8_t al) {
    v.push_back({a.x, a.y, a.z, 0, 0, col.r, col.g, col.b, al});
    v.push_back({b.x, b.y, b.z, 0, 0, col.r, col.g, col.b, al});
    v.push_back({c.x, c.y, c.z, 0, 0, col.r, col.g, col.b, al});
}
void MeshBuilder::quad(V3 a, V3 b, V3 c, V3 d, RGB col, uint8_t al, float u0, float v0, float u1, float v1) {
    Vtx A = {a.x, a.y, a.z, u0, v1, col.r, col.g, col.b, al};
    Vtx B = {b.x, b.y, b.z, u1, v1, col.r, col.g, col.b, al};
    Vtx C = {c.x, c.y, c.z, u1, v0, col.r, col.g, col.b, al};
    Vtx D = {d.x, d.y, d.z, u0, v0, col.r, col.g, col.b, al};
    v.push_back(A); v.push_back(B); v.push_back(C);
    v.push_back(A); v.push_back(C); v.push_back(D);
}
void MeshBuilder::quadShaded(V3 a, V3 b, V3 c, V3 d, RGB col, uint8_t al, float u0, float v0, float u1, float v1) {
    V3 n = cross(b - a, c - a);
    quad(a, b, c, d, shade(col, faceLight(n)), al, u0, v0, u1, v1);
}
void MeshBuilder::box(float x0, float y0, float z0, float x1, float y1, float z1, RGB col, bool top) {
    V3 p[8] = {{x0,y0,z0},{x1,y0,z0},{x1,y0,z1},{x0,y0,z1},{x0,y1,z0},{x1,y1,z0},{x1,y1,z1},{x0,y1,z1}};
    quadShaded(p[3], p[2], p[6], p[7], col);  // +z
    quadShaded(p[1], p[0], p[4], p[5], col);  // -z
    quadShaded(p[2], p[1], p[5], p[6], col);  // +x
    quadShaded(p[0], p[3], p[7], p[4], col);  // -x
    if (top) quadShaded(p[7], p[6], p[5], p[4], col);
}
void MeshBuilder::obox(V3 c, float hx, float hy, float hz, float ang, RGB col) {
    float cs = cosf(ang), sn = sinf(ang);
    auto P = [&](float x, float y, float z) { return V3{c.x + x * cs + z * sn, c.y + y, c.z - x * sn + z * cs}; };
    V3 p[8] = {P(-hx,-hy,-hz),P(hx,-hy,-hz),P(hx,-hy,hz),P(-hx,-hy,hz),P(-hx,hy,-hz),P(hx,hy,-hz),P(hx,hy,hz),P(-hx,hy,hz)};
    quadShaded(p[3], p[2], p[6], p[7], col); quadShaded(p[1], p[0], p[4], p[5], col);
    quadShaded(p[2], p[1], p[5], p[6], col); quadShaded(p[0], p[3], p[7], p[4], col);
    quadShaded(p[7], p[6], p[5], p[4], col);
}
void MeshBuilder::cylinder(V3 b, float r0, float r1, float h, int sides, RGB col, bool cap) {
    for (int i = 0; i < sides; i++) {
        float a0 = i * 2 * PI / sides, a1 = (i + 1) * 2 * PI / sides;
        V3 p0 = {b.x + cosf(a0) * r0, b.y, b.z + sinf(a0) * r0}, p1 = {b.x + cosf(a1) * r0, b.y, b.z + sinf(a1) * r0};
        V3 q0 = {b.x + cosf(a0) * r1, b.y + h, b.z + sinf(a0) * r1}, q1 = {b.x + cosf(a1) * r1, b.y + h, b.z + sinf(a1) * r1};
        quadShaded(p1, p0, q0, q1, col);
        if (cap && r1 > 0.001f) { V3 t = {b.x, b.y + h, b.z}; V3 n = {0, 1, 0}; tri(t, q1, q0, shade(col, faceLight(n))); }
    }
}
long vboBytes = 0;   // everything uploaded right now (SF_PERF)
void Mesh::upload(const MeshBuilder &b) { upload(b.v.data(), (int)b.v.size()); }
struct VtxC { float x, y, z; uint32_t c; };
static bool leanBound = false;
void Mesh::uploadLean(const MeshBuilder &b) {
    static std::vector<VtxC> t; size_t m = b.v.size(); t.resize(m); for (size_t i = 0; i < m; i++) { const Vtx &q = b.v[i]; t[i].x = q.x; t[i].y = q.y; t[i].z = q.z; memcpy(&t[i].c, &q.r, 4); }
    vboBytes -= n * (lean ? (long)sizeof(VtxC) : (long)sizeof(Vtx)); n = (int)m; lean = true; vboBytes += n * (long)sizeof(VtxC); if (!n) return;
    if (!vbo) glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, n * sizeof(VtxC), t.data(), GL_STATIC_DRAW); glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (t.capacity() > 400000) { std::vector<VtxC>().swap(t); }
}
void Mesh::uploadLean(const LeanVtx *v, int count) {
    vboBytes -= n * (lean ? (long)sizeof(VtxC) : (long)sizeof(Vtx)); n = count; lean = true; vboBytes += n * (long)sizeof(VtxC); if (!n) return; if (!vbo) glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, n * sizeof(LeanVtx), v, GL_STATIC_DRAW); glBindBuffer(GL_ARRAY_BUFFER, 0);
}
void Mesh::upload(const Vtx *v, int count) {
    vboBytes -= n * (lean ? (long)sizeof(VtxC) : (long)sizeof(Vtx)); lean = false; n = count; vboBytes += n * (long)sizeof(Vtx);
    if (!n) return;
    if (!vbo) glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, n * sizeof(Vtx), v, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}
void Mesh::free() { if (vbo) glDeleteBuffers(1, &vbo); vboBytes -= n * (lean ? (long)sizeof(VtxC) : (long)sizeof(Vtx)); vbo = 0; n = 0; lean = false; }
static void setPointers(const char *base) {
    glVertexPointer(3, GL_FLOAT, sizeof(Vtx), base);
    glTexCoordPointer(2, GL_FLOAT, sizeof(Vtx), base + 12);
    glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(Vtx), base + 20);
}
static void leanPointers(bool on) {
    if (on) { glVertexPointer(3, GL_FLOAT, sizeof(VtxC), (const char *)0); glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(VtxC), (const char *)0 + 12); }
    if (on != leanBound) { if (on) glDisableClientState(GL_TEXTURE_COORD_ARRAY); else glEnableClientState(GL_TEXTURE_COORD_ARRAY); leanBound = on; }
}
int perfDraws = 0, perfTris = 0;   // per-frame counters (SF_PERF)
void Mesh::draw() const {
    if (!n) return;
    sfSync();
    perfDraws++; perfTris += n / 3;
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    if (lean) leanPointers(true); else setPointers((const char *)0);
    glDrawArrays(GL_TRIANGLES, 0, n);
    unbind();
}
void Mesh::bind() const {
    sfSync();
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    if (lean) leanPointers(true); else { leanPointers(false); setPointers((const char *)0); }
}
void Mesh::drawRange(int first, int count) const {
    if (count <= 0) return;
    perfDraws++; perfTris += count / 3;
    glDrawArrays(GL_TRIANGLES, first, count);
}
void Mesh::unbind() { glBindBuffer(GL_ARRAY_BUFFER, 0); leanPointers(false); }
static void rawDraw(const Vtx *v, int n) {
    perfDraws++; perfTris += n / 3;
    for (int at = 0; at < n; at += 30000) {   // vitaGL: keep each draw well inside 16-bit indices (30000 is a multiple of 3)
        setPointers((const char *)(v + at));
        glDrawArrays(GL_TRIANGLES, 0, n - at < 30000 ? n - at : 30000);
    }
}

void drawIndexedTex(const Vtx *v, const uint16_t *idx, int n) { if (n <= 0) return; sfSync(); perfDraws++; perfTris += n / 3; setPointers((const char *)v); glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, idx); }
void drawIndexed(const void *pc, int verts, const uint16_t *idx, int n) {
    if (n <= 0 || verts <= 0) return;
    sfSync(); perfDraws++; perfTris += n / 3;
    leanPointers(false); glDisableClientState(GL_TEXTURE_COORD_ARRAY); glVertexPointer(3, GL_FLOAT, sizeof(VtxC), pc); glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(VtxC), (const char *)pc + 12);
    glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, idx); glEnableClientState(GL_TEXTURE_COORD_ARRAY);
}
void SpatialMesh::build(const MeshBuilder &mb, float cell) {
    free();
    std::vector<std::pair<long long, int>> key;   // (cell key, triangle)
    int nt = (int)mb.v.size() / 3;
    key.reserve(nt);
    for (int i = 0; i < nt; i++) {
        const Vtx *v = &mb.v[i * 3];
        long long cx = (long long)floorf((v[0].x + v[1].x + v[2].x) / (3 * cell)), cz = (long long)floorf((v[0].z + v[1].z + v[2].z) / (3 * cell));
        key.push_back({cz * 100000 + cx, i});
    }
    std::stable_sort(key.begin(), key.end(), [](const std::pair<long long, int> &a, const std::pair<long long, int> &b) { return a.first < b.first; });
    VtxVec buf;
    for (size_t s = 0; s < key.size();) {
        size_t e = s; buf.clear();
        Part p; p.b[0] = p.b[1] = p.b[2] = 1e30f; p.b[3] = p.b[4] = p.b[5] = -1e30f;
        while (e < key.size() && key[e].first == key[s].first) {
            for (int k = 0; k < 3; k++) {
                const Vtx &v = mb.v[key[e].second * 3 + k]; buf.push_back(v);
                p.b[0] = std::min(p.b[0], v.x); p.b[1] = std::min(p.b[1], v.y); p.b[2] = std::min(p.b[2], v.z);
                p.b[3] = std::max(p.b[3], v.x); p.b[4] = std::max(p.b[4], v.y); p.b[5] = std::max(p.b[5], v.z);
            }
            e++;
        }
        parts.push_back(p);
        parts.back().m.upload(buf.data(), (int)buf.size());
        s = e;
    }
}
void SpatialMesh::draw() const {
    for (auto &p : parts) if (cull::box(p.b[0], p.b[1], p.b[2], p.b[3], p.b[4], p.b[5])) p.m.draw();
}
void SpatialMesh::free() { for (auto &p : parts) p.m.free(); parts.clear(); }

// ---------------- frustum culling ----------------
namespace cull {
bool on = false;
static float pl[6][4];
static M4 invVP; static bool haveInv;
static bool invert(const float *m, float *o) {   // general 4x4 inverse (column-major in, column-major out)
    float inv[16];
    inv[0] = m[5]*m[10]*m[15]-m[5]*m[11]*m[14]-m[9]*m[6]*m[15]+m[9]*m[7]*m[14]+m[13]*m[6]*m[11]-m[13]*m[7]*m[10];
    inv[4] = -m[4]*m[10]*m[15]+m[4]*m[11]*m[14]+m[8]*m[6]*m[15]-m[8]*m[7]*m[14]-m[12]*m[6]*m[11]+m[12]*m[7]*m[10];
    inv[8] = m[4]*m[9]*m[15]-m[4]*m[11]*m[13]-m[8]*m[5]*m[15]+m[8]*m[7]*m[13]+m[12]*m[5]*m[11]-m[12]*m[7]*m[9];
    inv[12] = -m[4]*m[9]*m[14]+m[4]*m[10]*m[13]+m[8]*m[5]*m[14]-m[8]*m[6]*m[13]-m[12]*m[5]*m[10]+m[12]*m[6]*m[9];
    inv[1] = -m[1]*m[10]*m[15]+m[1]*m[11]*m[14]+m[9]*m[2]*m[15]-m[9]*m[3]*m[14]-m[13]*m[2]*m[11]+m[13]*m[3]*m[10];
    inv[5] = m[0]*m[10]*m[15]-m[0]*m[11]*m[14]-m[8]*m[2]*m[15]+m[8]*m[3]*m[14]+m[12]*m[2]*m[11]-m[12]*m[3]*m[10];
    inv[9] = -m[0]*m[9]*m[15]+m[0]*m[11]*m[13]+m[8]*m[1]*m[15]-m[8]*m[3]*m[13]-m[12]*m[1]*m[11]+m[12]*m[3]*m[9];
    inv[13] = m[0]*m[9]*m[14]-m[0]*m[10]*m[13]-m[8]*m[1]*m[14]+m[8]*m[2]*m[13]+m[12]*m[1]*m[10]-m[12]*m[2]*m[9];
    inv[2] = m[1]*m[6]*m[15]-m[1]*m[7]*m[14]-m[5]*m[2]*m[15]+m[5]*m[3]*m[14]+m[13]*m[2]*m[7]-m[13]*m[3]*m[6];
    inv[6] = -m[0]*m[6]*m[15]+m[0]*m[7]*m[14]+m[4]*m[2]*m[15]-m[4]*m[3]*m[14]-m[12]*m[2]*m[7]+m[12]*m[3]*m[6];
    inv[10] = m[0]*m[5]*m[15]-m[0]*m[7]*m[13]-m[4]*m[1]*m[15]+m[4]*m[3]*m[13]+m[12]*m[1]*m[7]-m[12]*m[3]*m[5];
    inv[14] = -m[0]*m[5]*m[14]+m[0]*m[6]*m[13]+m[4]*m[1]*m[14]-m[4]*m[2]*m[13]-m[12]*m[1]*m[6]+m[12]*m[2]*m[5];
    inv[3] = -m[1]*m[6]*m[11]+m[1]*m[7]*m[10]+m[5]*m[2]*m[11]-m[5]*m[3]*m[10]-m[9]*m[2]*m[7]+m[9]*m[3]*m[6];
    inv[7] = m[0]*m[6]*m[11]-m[0]*m[7]*m[10]-m[4]*m[2]*m[11]+m[4]*m[3]*m[10]+m[8]*m[2]*m[7]-m[8]*m[3]*m[6];
    inv[11] = -m[0]*m[5]*m[11]+m[0]*m[7]*m[9]+m[4]*m[1]*m[11]-m[4]*m[3]*m[9]-m[8]*m[1]*m[7]+m[8]*m[3]*m[5];
    inv[15] = m[0]*m[5]*m[10]-m[0]*m[6]*m[9]-m[4]*m[1]*m[10]+m[4]*m[2]*m[9]+m[8]*m[1]*m[6]-m[8]*m[2]*m[5];
    float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
    if (fabsf(det) < 1e-12f) return false;
    det = 1.f / det;
    for (int i = 0; i < 16; i++) o[i] = inv[i] * det;
    return true;
}
void set(const M4 &proj, const M4 &view) {
    M4 c = proj * view;
    const float *m = c.m;
    for (int k = 0; k < 3; k++) for (int s = 0; s < 2; s++) {   // row3 +/- row k (column-major: row i = m[i], m[4+i], ...)
        float sg = s ? -1.f : 1.f, *p = pl[k * 2 + s];
        for (int j = 0; j < 4; j++) p[j] = m[j * 4 + 3] + sg * m[j * 4 + k];
        float l = sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
        if (l > 1e-8f) for (int j = 0; j < 4; j++) p[j] /= l;
    }
    haveInv = invert(c.m, invVP.m);
    on = true;
}
void off() { on = false; }
bool sphere(float x, float y, float z, float r) {
    if (!on) return true;
    for (int i = 0; i < 6; i++) if (pl[i][0] * x + pl[i][1] * y + pl[i][2] * z + pl[i][3] < -r) return false;
    return true;
}
bool box(float x0, float y0, float z0, float x1, float y1, float z1) {
    if (!on) return true;
    for (int i = 0; i < 6; i++) {
        const float *p = pl[i];
        float x = p[0] > 0 ? x1 : x0, y = p[1] > 0 ? y1 : y0, z = p[2] > 0 ? z1 : z0;   // the corner furthest along the normal
        if (p[0] * x + p[1] * y + p[2] * z + p[3] < 0) return false;
    }
    return true;
}
bool groundRect(float y0, float y1, float &rx0, float &rz0, float &rx1, float &rz1) {
    if (!on || !haveInv) return false;
    // intersect the 4 side edges of the frustum (near corner -> far corner) with the planes y0 and y1
    rx0 = rz0 = 1e30f; rx1 = rz1 = -1e30f;
    const float *m = invVP.m;
    auto un = [&](float x, float y, float z) {
        float w = m[3] * x + m[7] * y + m[11] * z + m[15];
        return V3{(m[0] * x + m[4] * y + m[8] * z + m[12]) / w, (m[1] * x + m[5] * y + m[9] * z + m[13]) / w, (m[2] * x + m[6] * y + m[10] * z + m[14]) / w};
    };
    for (int c = 0; c < 4; c++) {
        float sx = (c & 1) ? 1.f : -1.f, sy = (c & 2) ? 1.f : -1.f;
        V3 a = un(sx, sy, -1), b = un(sx, sy, 1);
        for (float yy : {y0, y1}) {
            float t;
            if (fabsf(b.y - a.y) < 1e-6f) t = 1;
            else t = clampf((yy - a.y) / (b.y - a.y), 0, 1);
            V3 p = a + (b - a) * t;
            rx0 = std::min(rx0, p.x); rx1 = std::max(rx1, p.x); rz0 = std::min(rz0, p.z); rz1 = std::max(rz1, p.z);
        }
        rx0 = std::min(rx0, a.x); rx1 = std::max(rx1, a.x); rz0 = std::min(rz0, a.z); rz1 = std::max(rz1, a.z);
    }
    return true;
}
}

// ---------------- 2D batch ----------------
static GLuint fontTex;
static const float FONT_TH = 128.f;   // atlas height: plain glyphs in rows 0-31, ink-outlined copies from row 32
static float WHITE_U = 124 / 128.f, WHITE_V = 28 / FONT_TH;   // centre of a solid white block in the font texture
namespace r2d {
bool pending = false, texOn = false;
static VtxVec q;
static int mode = 0;          // 0: draw with the caller's texture state; 1: font texture (glyphs + white-texel shapes)
static bool in2D = false;
void flush() {
    pending = false;
    if (q.empty()) return;
    if (mode == 1) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fontTex); }
    rawDraw(q.data(), (int)q.size());
    if (mode == 1) { glDisable(GL_TEXTURE_2D); texOn = false; }
    q.clear();
}
static Vtx *alloc(int m, int n) {
    if (pending && mode != m) flush();
    mode = m; pending = true;
    size_t o = q.size(); q.resize(o + n);
    return &q[o];
}
// untextured geometry: joins the font batch through the white texel unless the caller has a texture switched on
static Vtx *shape(int n) { return texOn ? alloc(0, n) : alloc(1, n); }
static void whiten(Vtx *v, int n) { if (mode == 1) for (int i = 0; i < n; i++) { v[i].u = WHITE_U; v[i].v = WHITE_V; } }
}
void drawArrays(const Vtx *v, int n) {
    if (n <= 0) return;
    if (r2d::in2D) { Vtx *d = r2d::shape(n); memcpy(d, v, n * sizeof(Vtx)); r2d::whiten(d, n); return; }
    sfSync();
    rawDraw(v, n);
}
GLuint makeTexture(int w, int h, const void *rgba, bool linear, bool repeat) {
    sfSync();
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    return t;
}

GLuint paintedTexture(const char *name, int sx, int sy) {
    static std::vector<uint8_t> px; char path[512]; GLuint t = 0;
#ifdef __vita__
    snprintf(path, sizeof path, "app0:assets/tex.bin");
#else
    const char *root = getenv("SF_ASSETS"); snprintf(path, sizeof path, "%s/tex.bin", root ? root : "assets");
#endif
    FILE *f = fopen(path, "rb"); if (!f) return 0;
    char mg[4], nm[12]; uint32_t n = 0; uint16_t wh[2];
    if (fread(mg, 1, 4, f) == 4 && !memcmp(mg, "SFTX", 4) && fread(&n, 4, 1, f) == 1) for (uint32_t i = 0; i < n && i < 64 && !t; i++) {
        if (fread(nm, 1, 12, f) != 12 || fread(wh, 2, 2, f) != 2 || wh[0] > 512 || wh[1] > 512) break; size_t k = (size_t)wh[0] * wh[1];
        if (strncmp(nm, name, 12)) { if (fseek(f, (long)k * 3, SEEK_CUR)) break; continue; }
        px.resize(k * 4); if (fread(px.data(), 1, k * 3, f) != k * 3) break;
        for (size_t q = k; q-- > 0;) { px[q * 4 + 3] = 255; px[q * 4 + 2] = px[q * 3 + 2]; px[q * 4 + 1] = px[q * 3 + 1]; px[q * 4] = px[q * 3]; }   // widen in place, back to front
        if (!strncmp(name, "glow", 4)) {   // sixteen windows, and each knows when it goes dark: the alpha is its place in the queue (see world::drawNight)
            static const uint8_t RANK[16] = {5, 12, 1, 9, 14, 3, 10, 7, 0, 8, 15, 4, 11, 6, 2, 13}; const int s = name[4] - '0'; for (int y = 0; y < wh[1]; y++) for (int x = 0; x < wh[0]; x++) px[((size_t)y * wh[0] + x) * 4 + 3] = (uint8_t)(8 + 15.5f * RANK[((y * 4 / wh[1]) * 4 + x * 4 / wh[0] + s * 5) & 15]); }
        if (!strncmp(name, "glint", 5)) for (size_t q = 0; q < k; q++) { px[q * 4 + 3] = px[q * 4]; px[q * 4] = px[q * 4 + 1] = px[q * 4 + 2] = 255; }   // white, cut out by its own brightness
        if (sx > 1 || sy > 1) {   // shrunk by averaging, in place: stands in for mipmaps where a wall is seen at a slant or from high up
            int w = wh[0] / sx, h = wh[1] / sy; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int c[4] = {0, 0, 0, 0}; for (int j = 0; j < sy; j++) for (int i = 0; i < sx; i++) { const uint8_t *q = &px[((size_t)(y * sy + j) * wh[0] + x * sx + i) * 4]; for (int k = 0; k < 4; k++) c[k] += q[k]; } for (int k = 0; k < 4; k++) px[((size_t)y * w + x) * 4 + k] = (uint8_t)(c[k] / (sx * sy)); }
            wh[0] = (uint16_t)w; wh[1] = (uint16_t)h;
        }
        t = makeTexture(wh[0], wh[1], px.data(), true, true);
    }
    fclose(f); return t;
}

// ---------------- 2D ----------------
void begin2D() {
    sfSync();
    glMatrixMode(GL_PROJECTION);
    M4 o = m4ortho(0, (float)SCREEN_W, (float)SCREEN_H, 0, -1, 1);
    glLoadMatrixf(o.m);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D); r2d::texOn = false;
    r2d::in2D = true;
}
void beginBatch() { sfSync(); r2d::in2D = true; }
void endBatch() { sfSync(); r2d::in2D = false; }
void end2D() { sfSync(); r2d::in2D = false; glEnable(GL_DEPTH_TEST); glDisable(GL_BLEND); }
static inline void put(Vtx *&o, float x, float y, float u, float v, RGB c, uint8_t a) { *o++ = {x, y, 0, u, v, c.r, c.g, c.b, a}; }
void grad2D(float x, float y, float w, float h, RGB c, uint8_t a, uint8_t b, uint8_t d, uint8_t e) {   // one alpha per corner: tl tr br bl
    if (!r2d::in2D) return; Vtx *o = r2d::shape(6); float u = r2d::mode == 1 ? WHITE_U : 0, vv = r2d::mode == 1 ? WHITE_V : 0;
    put(o, x, y, u, vv, c, a); put(o, x + w, y, u, vv, c, b); put(o, x + w, y + h, u, vv, c, d); put(o, x, y, u, vv, c, a); put(o, x + w, y + h, u, vv, c, d); put(o, x, y + h, u, vv, c, e);
}
void rect2D(float x, float y, float w, float h, RGB c, uint8_t a) {
    if (!r2d::in2D) {   // outside a 2D pass: draw straight away as before
        Vtx v[6], *o = v;
        put(o, x, y, 0, 0, c, a); put(o, x + w, y, 0, 0, c, a); put(o, x + w, y + h, 0, 0, c, a);
        put(o, x, y, 0, 0, c, a); put(o, x + w, y + h, 0, 0, c, a); put(o, x, y + h, 0, 0, c, a);
        drawArrays(v, 6); return;
    }
    Vtx *o = r2d::shape(6); float u = r2d::mode == 1 ? WHITE_U : 0, vv = r2d::mode == 1 ? WHITE_V : 0;
    put(o, x, y, u, vv, c, a); put(o, x + w, y, u, vv, c, a); put(o, x + w, y + h, u, vv, c, a);
    put(o, x, y, u, vv, c, a); put(o, x + w, y + h, u, vv, c, a); put(o, x, y + h, u, vv, c, a);
}
void circle2D(float cx, float cy, float r, RGB c, uint8_t a, int seg) {
    static VtxVec tmp; tmp.resize(seg * 3);
    Vtx *o = tmp.data();
    float c0 = 1, s0 = 0;
    for (int i = 0; i < seg; i++) {
        float a1 = (i + 1) * 2 * PI / seg, c1 = cosf(a1), s1 = sinf(a1);
        put(o, cx, cy, 0, 0, c, a); put(o, cx + c0 * r, cy + s0 * r, 0, 0, c, a); put(o, cx + c1 * r, cy + s1 * r, 0, 0, c, a);
        c0 = c1; s0 = s1;
    }
    drawArrays(tmp.data(), seg * 3);
}

static const char FONT_CHARS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ$:.-!'/?%+,()><";
static const uint8_t FONT[][7] = {
 {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},{0x0E,0x11,0x01,0x02,0x04,0x08,0x1F},
 {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E},{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
 {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E},{0x1F,0x01,0x02,0x04,0x08,0x08,0x08},{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},
 {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},
 {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},{0x1C,0x12,0x11,0x11,0x11,0x12,0x1C},{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},
 {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},{0x0E,0x11,0x10,0x17,0x11,0x11,0x0F},{0x11,0x11,0x11,0x1F,0x11,0x11,0x11},
 {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},{0x07,0x02,0x02,0x02,0x02,0x12,0x0C},{0x11,0x12,0x14,0x18,0x14,0x12,0x11},
 {0x10,0x10,0x10,0x10,0x10,0x10,0x1F},{0x11,0x1B,0x15,0x15,0x11,0x11,0x11},{0x11,0x11,0x19,0x15,0x13,0x11,0x11},
 {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D},
 {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},{0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E},{0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
 {0x11,0x11,0x11,0x11,0x11,0x11,0x0E},{0x11,0x11,0x11,0x11,0x11,0x0A,0x04},{0x11,0x11,0x11,0x15,0x15,0x15,0x0A},
 {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},{0x11,0x11,0x11,0x0A,0x04,0x04,0x04},{0x1F,0x01,0x02,0x04,0x08,0x10,0x1F},
 {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04},{0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00},{0x00,0x00,0x00,0x00,0x00,0x0C,0x0C},
 {0x00,0x00,0x00,0x1F,0x00,0x00,0x00},{0x04,0x04,0x04,0x04,0x04,0x00,0x04},{0x0C,0x04,0x08,0x00,0x00,0x00,0x00},
 {0x01,0x01,0x02,0x04,0x08,0x10,0x10},{0x0E,0x11,0x01,0x02,0x04,0x00,0x04},{0x18,0x19,0x02,0x04,0x08,0x13,0x03},
 {0x00,0x04,0x04,0x1F,0x04,0x04,0x00},{0x00,0x00,0x00,0x00,0x0C,0x04,0x08},{0x02,0x04,0x08,0x08,0x08,0x04,0x02},
 {0x08,0x04,0x02,0x02,0x02,0x04,0x08},{0x08,0x04,0x02,0x01,0x02,0x04,0x08},{0x02,0x04,0x08,0x10,0x08,0x04,0x02},
};
static bool loadFont();
void initFont() {
    if (loadFont()) return;
    static uint8_t px[128 * 128 * 4];
    memset(px, 0, sizeof px);
    int n = (int)strlen(FONT_CHARS);
    for (int i = 0; i < n; i++) {
        int cx = (i % 16) * 8, cy = (i / 16) * 8;
        for (int r = 0; r < 7; r++) for (int c = 0; c < 5; c++)
            if (FONT[i][r] & (0x10 >> c)) { uint8_t *p = &px[((cy + r) * 128 + cx + c) * 4]; p[0] = p[1] = p[2] = p[3] = 255; }
    }
    for (int y = 24; y < 32; y++) for (int x = 120; x < 128; x++) { uint8_t *p = &px[(y * 128 + x) * 4]; p[0] = p[1] = p[2] = p[3] = 255; }   // white texel block for batched shapes
    // the same glyphs with the comic ink outline baked in (7x9 in an 8x10 cell): one quad per letter
    // instead of nine offset copies - 9x fewer HUD vertices and no stacked overdraw
    for (int i = 0; i < n; i++) {
        int cx = (i % 16) * 8, cy = 32 + (i / 16) * 10;
        auto on = [&](int r, int c) { return r >= 0 && r < 7 && c >= 0 && c < 5 && (FONT[i][r] & (0x10 >> c)); };
        for (int r = -1; r <= 7; r++) for (int c = -1; c <= 5; c++) {
            uint8_t *p = &px[((cy + r + 1) * 128 + cx + c + 1) * 4];
            if (on(r, c)) { p[0] = p[1] = p[2] = p[3] = 255; continue; }
            bool edge = false;
            for (int dr = -1; dr <= 1 && !edge; dr++) for (int dc = -1; dc <= 1; dc++) if (on(r + dr, c + dc)) { edge = true; break; }
            if (edge) { p[0] = 12; p[1] = 10; p[2] = 20; p[3] = 255; }   // ink: any tint multiplies it and it stays near-black
        }
    }
    // and a solid mask of that outlined shape (glyph + one texel round it, all white) for comic strokes
    for (int i = 0; i < n; i++) {
        int sx = (i % 16) * 8, sy = 32 + (i / 16) * 10, dy = 72 + (i / 16) * 10;
        for (int r = 0; r < 9; r++) for (int c = 0; c < 7; c++) {
            const uint8_t *q = &px[((sy + r) * 128 + sx + c) * 4]; uint8_t *p = &px[((dy + r) * 128 + sx + c) * 4];
            if (q[3]) { p[0] = p[1] = p[2] = p[3] = 255; }
        }
    }
    fontTex = makeTexture(128, 128, px, false, false);
}
// The lettering: Inter ExtraBold (Open Font License), condensed, baked by tools/mkfont.py at two sizes. A capital is 7 units
// tall whatever the size, as with the little pixel font above, which is still here for when the file is missing.
struct Glyph { uint16_t x, y, w, h; float pad, adv, unit; };
static Glyph glyphTab[2][72]; static int8_t glyphOf[256]; static int nGlyph = 0; static float atlasH = 1024, inkRow = 0;
static Glyph chatTab[2][94]; static bool haveChat = false;
static bool loadFont() {
    char path[512];
#ifdef __vita__
    snprintf(path, sizeof path, "app0:assets/font.bin");
#else
    const char *root = getenv("SF_ASSETS"); snprintf(path, sizeof path, "%s/font.bin", root ? root : "assets");
#endif
    FILE *f = fopen(path, "rb"); if (!f) return false;
    char mg[4], ch[72]; uint32_t W, H, n; bool ok = fread(mg, 1, 4, f) == 4 && !memcmp(mg, "SFNT", 4) && fread(&W, 4, 1, f) == 1 && fread(&H, 4, 1, f) == 1 && fread(&n, 4, 1, f) == 1 && fread(ch, 1, 72, f) == 72 && W == 1024 && H <= 252 && n <= 72;
    std::vector<uint8_t> a, px;
    if (ok) for (int s = 0; s < 2; s++) for (uint32_t i = 0; i < n; i++) { Glyph &g = glyphTab[s][i]; ok = ok && fread(&g, 20, 1, f) == 1; }
    if (ok) { a.resize(W * H * 2); ok = fread(a.data(), 1, a.size(), f) == a.size(); }
    if (ok) { uint32_t ch2, n2; size_t base = a.size();   // the upper and lower case face, for texts and talking
        if (fread(mg, 1, 4, f) == 4 && !memcmp(mg, "CHAT", 4) && fread(&ch2, 4, 1, f) == 1 && fread(&n2, 4, 1, f) == 1 && n2 == 94 && base + ch2 * 1024 <= 1016 * 1024) {
            bool k = true; for (int s = 0; s < 2; s++) for (int i = 0; i < 94; i++) { k = k && fread(&chatTab[s][i], 20, 1, f) == 1; chatTab[s][i].y += (uint16_t)(base / 1024); }
            a.resize(base + ch2 * 1024); haveChat = k && fread(&a[base], 1, ch2 * 1024, f) == ch2 * 1024; } }
    fclose(f); if (!ok) return false;
    px.assign(1024 * 1024 * 4, 255); for (size_t i = 0; i < 1024 * 1024; i++) px[i * 4 + 3] = i < a.size() ? a[i] : 0;
    for (int y = 1016; y < 1024; y++) for (int x = 1016; x < 1024; x++) px[(y * 1024 + x) * 4 + 3] = 255;
    memset(glyphOf, -1, sizeof glyphOf); for (uint32_t i = 0; i < n; i++) { glyphOf[(uint8_t)ch[i]] = (int8_t)i; if (ch[i] >= 'A' && ch[i] <= 'Z') glyphOf[ch[i] + 32] = (int8_t)i; }
    fontTex = makeTexture(1024, 1024, px.data(), true, false); WHITE_U = 1020 / 1024.f; WHITE_V = 1020 / 1024.f; inkRow = (float)H; nGlyph = n;
    return true;
}
static const float SPACE_ADV = 2.7f, TRACK = 0.22f;
static float advOf(char c) { int g = glyphOf[(uint8_t)c]; return g < 0 ? SPACE_ADV + TRACK : glyphTab[0][g].adv + TRACK; }
float textWidth(const char *s, float size) { if (!nGlyph) return strlen(s) * 6 * size; float w = 0; for (; *s; s++) { if (*s == '\t' && s[1]) { w = std::max(w, *++s * 6.f); continue; } w += advOf(*s); } return w * size; }   // "\t" + a byte: jump to that column (in old six-unit letters)
static int glyphCount(const char *s) { int n = 0; for (; *s; s++) { if (*s == '\t' && s[1]) { s++; continue; } if (nGlyph) { n += glyphOf[(uint8_t)*s] >= 0; continue; } char ch = (char)toupper(*s); if (ch != ' ' && strchr(FONT_CHARS, ch)) n++; } return n; }
static Vtx *glyphs(Vtx *o, float x, float y, const char *s, float size, RGB c, uint8_t a, float skew, int inked = 0) {
    if (nGlyph) {
        const Glyph *T = glyphTab[size > 2.9f];
        const float xs = x;
        for (; *s; s++) {
            if (*s == '\t' && s[1]) { x = std::max(x, xs + *++s * 6.f * size); continue; }
            int gi = glyphOf[(uint8_t)*s]; if (gi < 0) { x += (SPACE_ADV + TRACK) * size; continue; }
            const Glyph &g = T[gi]; float k = size / g.unit, x0 = x - g.pad * k, y0 = y - g.pad * k, w = g.w * k, h = g.h * k, base = y + 7 * size;
            float u0 = g.x / 1024.f, u1 = (g.x + g.w) / 1024.f, v0 = (g.y + (inked ? inkRow : 0)) / atlasH, v1 = v0 + g.h / atlasH, kt = skew * (base - y0), kb = skew * (base - y0 - h);
            put(o, x0 + kt, y0, u0, v0, c, a); put(o, x0 + w + kt, y0, u1, v0, c, a); put(o, x0 + w + kb, y0 + h, u1, v1, c, a);
            put(o, x0 + kt, y0, u0, v0, c, a); put(o, x0 + w + kb, y0 + h, u1, v1, c, a); put(o, x0 + kb, y0 + h, u0, v1, c, a);
            x += advOf(*s) * size;
        }
        return o;
    }
    const float xs = x;
    for (; *s; s++, x += 6 * size) {
        if (*s == '\t' && s[1]) { x = std::max(x, xs + *++s * 6.f * size) - 6 * size; continue; }
        char ch = (char)toupper(*s);
        const char *f = strchr(FONT_CHARS, ch);
        if (ch == ' ' || !f) continue;
        int i = (int)(f - FONT_CHARS);
        float u0 = (i % 16) * 8 / 128.f, v0 = (i / 16) * 8 / FONT_TH, u1 = u0 + 5 / 128.f, v1 = v0 + 7 / FONT_TH, w = 5 * size, h = 7 * size;
        if (inked) {   // outlined cell: one texel round the glyph, so the quad grows by one font pixel each side
            v0 = (72 + (i / 16) * 10) / FONT_TH; v1 = v0 + 9 / FONT_TH; u1 = u0 + 7 / 128.f; w = 7 * size; h = 9 * size;
        }
        float bx = inked ? x - size : x, by = inked ? y - size : y, k = skew * h;
        put(o, bx + k, by, u0, v0, c, a); put(o, bx + w + k, by, u1, v0, c, a); put(o, bx + w, by + h, u1, v1, c, a);
        put(o, bx + k, by, u0, v0, c, a); put(o, bx + w, by + h, u1, v1, c, a); put(o, bx, by + h, u0, v1, c, a);
    }
    return o;
}
static void textRun(float x, float y, const char *s, float size, RGB c, uint8_t a, float skew, int how) {   // how: 0 plain, 1 ink then letters, 2 the ink shape in one colour
    int n = glyphCount(s) * 6 * (how == 1 ? 2 : 1);
    if (!n) return;
    static VtxVec tmp;
    Vtx *o;
    if (r2d::in2D) o = r2d::alloc(1, n);
    else { tmp.resize(n); o = tmp.data(); }
    Vtx *start = o;
    if (how == 1) o = glyphs(o, x, y, s, size, RGB{12, 10, 20}, a, skew, 1);   // all the ink first, so no letter's outline bites its neighbour
    o = glyphs(o, x, y, s, size, c, a, skew, how == 2);
    if (r2d::in2D) { r2d::texOn = false; return; }   // like the old immediate path: text leaves texturing off
    sfSync();
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fontTex);
    rawDraw(start, (int)(o - start));
    glDisable(GL_TEXTURE_2D); r2d::texOn = false;
}
// ---- the chat face: sizes match text2D's (a capital is 7 units tall)
static float chatAdv(char c) { int i = (uint8_t)c - 33; return i < 0 || i > 93 ? 2.5f : chatTab[0][i].adv; }
float chatWidth(const char *s, float size) { if (!haveChat) return textWidth(s, size); float w = 0; for (; *s; s++) w += chatAdv(*s); return w * size; }
void chat2D(float x, float y, const char *s, float size, RGB c, uint8_t a) {
    if (!haveChat) { text2D(x, y, s, size, c, a, 0, false); return; }
    int n = 0; for (const char *p = s; *p; p++) n += (uint8_t)*p - 33 >= 0 && (uint8_t)*p < 127; if (!n || !r2d::in2D) return;
    Vtx *o = r2d::alloc(1, n * 6); const Glyph *T = chatTab[size > 2.6f];
    for (; *s; s++) {
        int i = (uint8_t)*s - 33; if (i < 0 || i > 93) { x += chatAdv(*s) * size; continue; }
        const Glyph &g = T[i]; float k = size / g.unit, x0 = x - g.pad * k, y0 = y - g.pad * k, w = g.w * k, h = g.h * k, u0 = g.x / 1024.f, u1 = (g.x + g.w) / 1024.f, v0 = g.y / atlasH, v1 = (g.y + g.h) / atlasH;
        put(o, x0, y0, u0, v0, c, a); put(o, x0 + w, y0, u1, v0, c, a); put(o, x0 + w, y0 + h, u1, v1, c, a); put(o, x0, y0, u0, v0, c, a); put(o, x0 + w, y0 + h, u1, v1, c, a); put(o, x0, y0 + h, u0, v1, c, a);
        x += g.adv * size;
    }
    r2d::texOn = false;
}
int chatWrap(const char *s, float size, float w, char out[][72], int max) {   // greedy word wrap, measured
    int n = 0, len = 0; out[0][0] = 0; float cur = 0;
    for (const char *p = s; *p;) {
        int k = 0; float ww = 0; while (p[k] && p[k] != ' ') ww += chatAdv(p[k++]) * size; float sp = len ? chatAdv(' ') * size : 0;
        if (len && (cur + sp + ww > w || len + 1 + k > 70)) { if (++n >= max) return max; len = 0; cur = 0; sp = 0; }
        k = std::min(k, 70); if (len) out[n][len++] = ' '; memcpy(out[n] + len, p, k); len += k; out[n][len] = 0; cur += sp + ww; p += k; while (*p == ' ') p++;
    }
    return n + 1;
}
void text2D(float x, float y, const char *s, float size, RGB c, uint8_t a, float skew, bool outline) { textRun(x, y, s, size, c, a, skew, outline ? 1 : 0); }
// the outlined silhouette in one flat colour (comic strokes): glyph + its ink
void textMask2D(float x, float y, const char *s, float size, RGB c, uint8_t a, float skew) { textRun(x, y, s, size, c, a, skew, 2); }
