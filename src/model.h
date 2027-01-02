#pragma once
#include "render.h"
#include "shade.h"
#include <vector>
#include <string>

struct Quat { float x, y, z, w; };
static const int MAXBONES = 40;
// one skeleton pose: every bone's rotation (model space, relative to the bind pose) and its offset from where its parent would carry it
struct BonePose { Quat q[MAXBONES]; V3 o[MAXBONES]; };
static inline Quat qmul(const Quat &a, const Quat &b) { return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z}; }
static inline Quat qconj(const Quat &q) { return {-q.x, -q.y, -q.z, q.w}; }
static inline V3 qrot(const Quat &q, V3 v) { const V3 u = {q.x, q.y, q.z}, t = cross(u, v) * 2.f; return v + t * q.w + cross(u, t); }
static inline V3 qlog(Quat q) { if (q.w < 0) q = {-q.x, -q.y, -q.z, -q.w}; const float s = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z), k = s < 1e-4f ? 2.f : 2 * atan2f(s, q.w) / s; return {q.x * k, q.y * k, q.z * k}; }   // axis times angle
static inline Quat qexp(V3 r) { const float a = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z), k = a < 1e-4f ? 0.5f : sinf(a * 0.5f) / a; return {r.x * k, r.y * k, r.z * k, a < 1e-4f ? 1.f : cosf(a * 0.5f)}; }
// Changing from one movement to another without a join. Fading between two clips makes a body stop and slide; a real one keeps going. So the
// new clip takes over at once, and what's left of the old movement (how far each bone was from where it's wanted, and how fast it was
// travelling) is carried on top and dies away, a spring to each bone. Nothing pops, nothing freezes, and swings follow through by themselves
template <int N> struct Carry {
    V3 r[N], rv[N], o[N], ov[N]; float y = 20, left = 0; bool fresh = false; Quat want[N]; V3 wantO[N];
    static V3 lim(V3 v, float m) { const float l = v.x * v.x + v.y * v.y + v.z * v.z; return l > m * m ? v * (m / sqrtf(l)) : v; }
    // now, before: the last two poses on screen, dt0 apart. p: where the new movement would have them
    void start(int n, const Quat *q1, const V3 *o1, const Quat *q0, const V3 *o0, float dt0, const Quat *q, const V3 *of, float len) {
        y = 2.4f / std::max(0.02f, len); left = len * 3.2f; fresh = true; const float k = dt0 > 1e-4f ? 1 / dt0 : 0;
        for (int i = 0; i < n; i++) { r[i] = qlog(qmul(q1[i], qconj(q[i]))); rv[i] = lim(qlog(qmul(q1[i], qconj(q0[i]))) * k, 16); o[i] = o1[i] - of[i]; ov[i] = lim((o1[i] - o0[i]) * k, 5); want[i] = q[i]; wantO[i] = of[i]; }
    }
    void apply(int n, Quat *q, V3 *of, float dt) {
        if (left <= 0) return;
        if (fresh && dt > 1e-4f && (want[0].x != q[0].x || want[0].w != q[0].w || want[n - 1].x != q[n - 1].x)) { const float k = 1 / dt; fresh = false; for (int i = 0; i < n; i++) { rv[i] = rv[i] - lim(qlog(qmul(q[i], qconj(want[i]))) * k, 16); ov[i] = ov[i] - lim((of[i] - wantO[i]) * k, 5); } }   // the new clip is moving as well: only the difference is left over
        const float e = expf(-y * dt); left -= dt; const float out = clampf(left * y * 0.8f, 0, 1);
        for (int i = 0; i < n; i++) {
            V3 j = rv[i] + r[i] * y; r[i] = (r[i] + j * dt) * e; rv[i] = (rv[i] - j * (y * dt)) * e; j = ov[i] + o[i] * y; o[i] = (o[i] + j * dt) * e; ov[i] = (ov[i] - j * (y * dt)) * e;
            q[i] = qmul(qexp(r[i] * out), q[i]); of[i] = of[i] + o[i] * out;
        }
    }
};

// Skinned model (SFM4) produced by tools/fbx2mdl.py --skel
struct Model {
    struct Sub { int tex; int n; std::vector<float> uv; int v0 = 0, i0 = 0; };   // v0, i0: where its corners start in scratch and in sidx
    struct Anim { std::string name; float fps; int frames; bool loop; float stride; /* ground covered per cycle, model units */ std::vector<int16_t> key; /* frames * bones * 7 */ };
    struct Bone { char name[16]; int parent; float upper; V3 head; uint8_t part = 0; };   // part: 0 hips and legs, 1-3 up the back (3 has the arms), 4 neck, 5 head
    std::vector<GLuint> tex;
    std::vector<Sub> subs;
    std::vector<Anim> anims;
    std::vector<Bone> bones;
    // faces: eyes 0, pupils 1, mouth 2, brows 3. cell[] picks the expression from the artist's strips
    struct Face { int sub, role, rest; std::vector<GLuint> cells; };
    std::vector<Face> faces; int cell[4] = {0, 0, 0, 0}, restCell[4] = {0, 0, 0, 0};
    V3 fit = {0.2f, 0.21f, 0.2f};    // how big a mask has to be to go over all that hair
    V3 eyes = {0, 1.5f, 0.1f};       // middle of the eyes at the bind pose, z = the front of the face
    V3 sway = {0, 0, 0};             // how far the tips of long hair trail behind, model units
    int headBone = -1; bool longHair = false;
    M4 boneMatrix(int b) const;       // carries bind-pose coordinates along with a bone
    VtxVec scratch;
    bool load(const char *asset);
    int adopt(const Model &from);             // give this one every movement the other one knows, in the same order (see model.cpp)
    int find(const char *name) const;         // 0 if it isn't there
    int bone(const char *name) const;         // -1 if it isn't there
    float len(int a) const { return a < 0 || a >= (int)anims.size() ? 1.f : (anims[a].loop ? anims[a].frames : anims[a].frames - 1) / anims[a].fps; }
    // building a pose: sample clips, mix them (upperOnly = arms, chest and head), then set it to move the vertices
    void sample(BonePose &p, int a, float t) const;
    void mix(BonePose &p, const BonePose &b, float w, bool upperOnly = false) const;
    void set(const BonePose &p);
    void render(bool textured = true, RGB tint = {255, 255, 255}, uint8_t alpha = 255);   // draw the pose that was last set
    // shorthand: anim a at time t blended toward anim b
    void pose(int a, float t, int b = -1, float tb = 0, float wb = 0);
    void draw(int a, float t, int b = -1, float tb = 0, float wb = 0, bool textured = true, RGB tint = {255, 255, 255}, uint8_t alpha = 255) { pose(a, t, b, tb, wb); render(textured, tint, alpha); }
    V3 vtx(int i) const { return {scratch[i].x, scratch[i].y, scratch[i].z}; }
    bool later = false; void skin();   // later: the next set() only works out the bones, and leaves the skin to the second core (par.h)
    GLuint subTex(int si, bool &hide) const;   // the picture a piece wears right now, expression and all
    M4 stood; V3 stoodAt = {0, 0, 0}; unsigned stoodN = 0;   // where she was the last time she was drawn, for her shadow
    void shade(const M4 &m, const umbra::Ground &g) const;
    struct Piece { int sub, first, count; };
    void bust(float below, std::vector<Vtx> &out, std::vector<Piece> &pieces) const;   // a frozen copy of everything above a height, in the pose that was last set
    int vertexCount() const { return (int)scratch.size(); }
    V3 bonePos(int b) const { return bp[b]; }
    V3 boneDir(int b, V3 bind) const;         // a bind-pose direction carried along by a bone
private:
    std::vector<V3> vp; std::vector<uint8_t> vb, vw; std::vector<uint16_t> idx, sidx, from, thinV, thinI; std::vector<LeanVtx> skinned;   // skinned: one per point, and what the ink outline is drawn from; scratch: one per corner that looks different, from[] says which point it is; sidx: triangles, counted from the start of each sub
    std::vector<std::pair<uint16_t, float>> hair; V3 lastSway = {0, 0, 0};
    V3 bp[MAXBONES]; float bm[MAXBONES][9], skinM[MAXBONES][12]; bool isSet = false; BonePose last;
    uint32_t cCol = 0, oCol = 0; bool cColOk = false, oColOk = false;
};
