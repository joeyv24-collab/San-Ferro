#pragma once
#include "render.h"
#include <vector>
#include <string>

struct Quat { float x, y, z, w; };
static const int MAXBONES = 40;
// one skeleton pose: every bone's rotation (model space, relative to the bind pose) and its offset from where its parent would carry it
struct BonePose { Quat q[MAXBONES]; V3 o[MAXBONES]; };

// Skinned model (SFM4) produced by tools/fbx2mdl.py --skel
struct Model {
    struct Sub { int tex; int n; std::vector<float> uv; int v0 = 0, i0 = 0; };   // v0, i0: where its corners start in scratch and in sidx
    struct Anim { std::string name; float fps; int frames; bool loop; float stride; /* ground covered per cycle, model units */ std::vector<int16_t> key; /* frames * bones * 7 */ };
    struct Bone { char name[16]; int parent; float upper; V3 head; };
    std::vector<GLuint> tex;
    std::vector<Sub> subs;
    std::vector<Anim> anims;
    std::vector<Bone> bones;
    // faces: eyes 0, pupils 1, mouth 2, brows 3. cell[] picks the expression from the artist's strips
    struct Face { int sub, role, rest; std::vector<GLuint> cells; };
    std::vector<Face> faces; int cell[4] = {0, 0, 0, 0}, restCell[4] = {0, 0, 0, 0};
    V3 eyes = {0, 1.5f, 0.1f};       // middle of the eyes at the bind pose, z = the front of the face
    V3 sway = {0, 0, 0};             // how far the tips of long hair trail behind, model units
    int headBone = -1; bool longHair = false;
    M4 boneMatrix(int b) const;       // carries bind-pose coordinates along with a bone
    VtxVec scratch;
    bool load(const char *asset);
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
    struct Piece { int sub, first, count; };
    void bust(float below, std::vector<Vtx> &out, std::vector<Piece> &pieces) const;   // a frozen copy of everything above a height, in the pose that was last set
    int vertexCount() const { return (int)scratch.size(); }
    V3 bonePos(int b) const { return bp[b]; }
    V3 boneDir(int b, V3 bind) const;         // a bind-pose direction carried along by a bone
private:
    std::vector<V3> vp; std::vector<uint8_t> vb, vw; std::vector<uint16_t> idx, sidx, from; std::vector<LeanVtx> skinned;   // skinned: one per point, and what the ink outline is drawn from; scratch: one per corner that looks different, from[] says which point it is; sidx: triangles, counted from the start of each sub
    std::vector<std::pair<uint16_t, float>> hair; V3 lastSway = {0, 0, 0};
    V3 bp[MAXBONES]; float bm[MAXBONES][9], skinM[MAXBONES][12]; bool isSet = false; BonePose last;
    uint32_t cCol = 0, oCol = 0; bool cColOk = false, oColOk = false;
};
