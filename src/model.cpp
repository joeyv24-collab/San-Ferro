#include <unordered_map>
#include "wear.h"
#include "model.h"
#include "par.h"
#include "platform.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <algorithm>

static float len_(V3 v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }
bool Model::load(const char *asset) {
    long n; uint8_t *d = (uint8_t *)plat_load(asset, &n);
    if (!d || memcmp(d, "SFM4", 4)) { if (d) ::free(d); return false; }
    uint8_t *p = d + 4;
    auto u32 = [&]() { uint32_t v; memcpy(&v, p, 4); p += 4; return v; };
    auto u16 = [&]() { uint16_t v; memcpy(&v, p, 2); p += 2; return v; };
    auto f32 = [&]() { float v; memcpy(&v, p, 4); p += 4; return v; };
    uint32_t nt = u32();
    for (uint32_t i = 0; i < nt; i++) {
        int w = u16(), h = u16();
        tex.push_back(makeTexture(w, h, p, false, false));
        p += w * h * 4;
    }
    uint32_t ns = u32();
    for (uint32_t i = 0; i < ns; i++) {
        Sub s; s.tex = (int32_t)u32(); s.n = (int)u32();
        s.uv.resize(s.n * 2); memcpy(s.uv.data(), p, s.n * 8); p += s.n * 8;
        size_t o = idx.size(); idx.resize(o + s.n); memcpy(&idx[o], p, s.n * 2); p += s.n * 2;
        subs.push_back(s);
    }
    uint32_t nv = u32();
    vp.resize(nv); for (auto &v : vp) { v.x = f32(); v.y = f32(); v.z = f32(); }
    vb.resize(nv * 4); memcpy(vb.data(), p, nv * 4); p += nv * 4;
    vw.resize(nv * 4); memcpy(vw.data(), p, nv * 4); p += nv * 4;
    skinned.resize(nv);
    uint32_t nb = u32(); if (nb > (uint32_t)MAXBONES) { ::free(d); subs.clear(); idx.clear(); return false; }
    for (uint32_t i = 0; i < nb; i++) {
        Bone b; memcpy(b.name, p, 16); b.name[15] = 0; p += 16; b.parent = (int32_t)u32(); b.upper = f32(); b.head.x = f32(); b.head.y = f32(); b.head.z = f32();
        { const char *n = b.name; b.part = !strncmp(n, "eye", 3) || !strcmp(n, "spine.006") ? 5 : !strcmp(n, "spine.005") || !strcmp(n, "spine.004") ? 4 : b.upper > 0.9f ? 3 : b.upper > 0.6f ? 2 : b.upper > 0.1f ? 1 : 0; }
        bones.push_back(b);
    }
    uint32_t na = u32();
    for (uint32_t i = 0; i < na; i++) {
        Anim a; char nm[17] = {0}; memcpy(nm, p, 16); p += 16; a.name = nm;
        a.frames = u16(); a.loop = u16() != 0; a.fps = f32(); a.stride = f32();
        a.key.resize((size_t)a.frames * nb * 7); memcpy(a.key.data(), p, a.key.size() * 2); p += a.key.size() * 2;
        anims.push_back(std::move(a));
    }
    uint32_t nf = 0;
    if (p + 8 <= d + n && !memcmp(p, "FACE", 4)) { p += 4; nf = u32(); }
    for (uint32_t i = 0; i < nf; i++) {
        Face f; f.sub = (int)u32(); f.role = (int)u32() & 3; f.rest = (int)u32(); int k = (int)u32();
        for (int j = 0; j < k; j++) { int w = u16(), h = u16(); f.cells.push_back(makeTexture(w, h, p, false, false)); p += w * h * 4; }
        cell[f.role] = restCell[f.role] = f.rest; faces.push_back(f);
    }
    wear::feed(asset, d, n); ::free(d);
    headBone = bone("spine.006");
    for (auto &f : faces) if (f.role == 0) {   // where the eyes are: hats, glasses and masks hang off this
        size_t o = 0; for (int i = 0; i < f.sub; i++) o += subs[i].n;
        V3 lo = {9, 9, 9}, hi = {-9, -9, -9};
        for (int i = 0; i < subs[f.sub].n; i++) { V3 v = vp[idx[o + i]]; lo = {std::min(lo.x, v.x), std::min(lo.y, v.y), std::min(lo.z, v.z)}; hi = {std::max(hi.x, v.x), std::max(hi.y, v.y), std::max(hi.z, v.z)}; }
        eyes = {(lo.x + hi.x) / 2, (lo.y + hi.y) / 2, hi.z};
    }
    if (headBone >= 0 && faces.empty()) {   // eyes painted on with the rest of her: the front of the face is as far forward as her head goes at that height
        eyes = bones[headBone].head + V3{0, 0.058f, 0.02f}; for (size_t i = 0; i < vp.size(); i++) if (vb[i * 4] == headBone && vw[i * 4] > 200 && fabsf(vp[i].x - eyes.x) < 0.05f && fabsf(vp[i].y - (eyes.y - 0.03f)) < 0.045f) eyes.z = std::max(eyes.z, vp[i].z);
    }
    if (headBone >= 0) {
        std::vector<float> xs, ys, zs; for (size_t i = 0; i < vp.size(); i++) if (vb[i * 4] == headBone && vw[i * 4] > 200 && vp[i].y > eyes.y - 0.02f) { xs.push_back(fabsf(vp[i].x - eyes.x)); ys.push_back(vp[i].y - eyes.y); zs.push_back(eyes.z - vp[i].z); }
        auto pc = [](std::vector<float> &v, float q) { if (v.empty()) return 0.2f; const size_t k = std::min(v.size() - 1, (size_t)(v.size() * q)); std::nth_element(v.begin(), v.begin() + k, v.end()); return v[k]; }; fit = {pc(xs, 0.985f) + 0.030f, (pc(ys, 0.985f) + 0.03f) / 1.10f, (pc(zs, 0.985f) + 0.095f) / 2};
    }
    if (headBone >= 0) {   // hair hanging well below the chin sways; the further down, the more
        float chin = eyes.y - 0.12f;
        for (size_t i = 0; i < vp.size(); i++) if (vb[i * 4] == headBone && vw[i * 4] > 200 && vp[i].y < chin) { float k = clampf((chin - vp[i].y) / 0.62f, 0, 1.1f); hair.push_back({(uint16_t)i, k * sqrtf(k)}); }
        longHair = hair.size() > 200;
    }
    umbra::thin(&vp[0].x, 3, (int)vp.size(), idx.data(), (int)idx.size(), 0.082f, thinV, thinI);
    sidx.resize(idx.size()); int off = 0;   // corners that share a point and a place in the picture are the same corner
    for (auto &s : subs) {
        std::unordered_map<uint64_t, uint16_t> seen; s.v0 = (int)scratch.size(); s.i0 = off;
        for (int i = 0; i < s.n; i++) { const int u = (int)lroundf(s.uv[i * 2] * 8192), v = (int)lroundf(s.uv[i * 2 + 1] * 8192); const uint64_t k = (uint64_t)idx[off + i] | (uint64_t)(uint32_t)(u & 0xFFFFFF) << 16 | (uint64_t)(uint32_t)(v & 0xFFFFFF) << 40;
            auto it = seen.find(k); if (it == seen.end()) { it = seen.emplace(k, (uint16_t)(scratch.size() - s.v0)).first; Vtx w; memset(&w, 0, sizeof w); w.u = s.uv[i * 2]; w.v = s.uv[i * 2 + 1]; scratch.push_back(w); from.push_back(idx[off + i]); } sidx[off + i] = it->second; }
        off += s.n; std::vector<float>().swap(s.uv);
    }
    return true;
}
// Any model on the same skeleton (same bone names) can be dropped into the game, however tall it is and whatever clips came with it. The ones it
// already has are kept. The ones it's missing are borrowed: each bone gets the other body's turn, corrected for the two bodies not resting in quite
// the same pose, and the hips are raised or lowered so the feet are as far off the ground as they were on the body it was made for.
int Model::adopt(const Model &S) {
    const int nb = (int)bones.size(), sb = (int)S.bones.size(); if (this == &S || !nb || S.anims.empty()) return 0;
    std::vector<int> map(nb); std::vector<Quat> fix(nb); auto child = [](const Model &m, int b) { char n[20]; snprintf(n, sizeof n, "%s", m.bones[b].name); static const char *C[][2] = {{"shoulder.", "upper_arm."}, {"upper_arm.", "forearm."}, {"forearm.", "hand."}, {"thigh.", "shin."}, {"shin.", "foot."}};
        for (auto &c : C) { const size_t l = strlen(c[0]); if (!strncmp(n, c[0], l)) { char a[20], k[20]; snprintf(a, sizeof a, "%s%c", c[0], n[l]); snprintf(k, sizeof k, "%s%c", c[1], n[l]); const int i = m.bone(a), j = m.bone(k); if (i >= 0 && j >= 0) return norm(m.bones[j].head - m.bones[i].head); } }
        return V3{0, 0, 0}; };
    int known = 0; for (int b = 0; b < nb; b++) { map[b] = S.bone(bones[b].name); known += map[b] >= 0; fix[b] = {0, 0, 0, 1}; if (map[b] < 0) continue;
        const char *n = bones[b].name; const int from = !strncmp(n, "hand.", 5) ? bones[b].parent : b, sfrom = !strncmp(n, "hand.", 5) ? S.bones[map[b]].parent : map[b]; if (from < 0 || sfrom < 0) continue;
        const V3 d = child(*this, from), s = child(S, sfrom); if (dot(d, d) < 0.5f || dot(s, s) < 0.5f) continue;
        const V3 ax = cross(d, s); Quat q = {ax.x, ax.y, ax.z, 1 + dot(d, s)}; const float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); if (l > 1e-3f) fix[b] = {q.x / l, q.y / l, q.z / l, q.w / l}; }
    if (known < nb * 2 / 3) return -1;   // some other skeleton altogether
    auto leg = [](const Model &m) { const int t = m.bone("thigh.L"), k = m.bone("shin.L"), f = m.bone("foot.L"); return t < 0 || k < 0 || f < 0 ? 0.8f : len_(m.bones[k].head - m.bones[t].head) + len_(m.bones[f].head - m.bones[k].head); };
    auto feet = [](const Model &m, const BonePose &p) { V3 at[MAXBONES]; float lo = 9; for (size_t i = 0; i < m.bones.size(); i++) { const int pa = m.bones[i].parent; at[i] = pa < 0 ? m.bones[i].head + p.o[i] : at[pa] + qrot(p.q[pa], m.bones[i].head - m.bones[pa].head + p.o[i]); if (!strncmp(m.bones[i].name, "foot.", 5)) lo = std::min(lo, at[i].y - m.bones[i].head.y); } return lo; };
    const float ls = leg(S), ld = leg(*this), K = ld / ls; std::vector<Anim> all; all.reserve(S.anims.size()); int lent = 0;
    for (const Anim &a : S.anims) {
        int has = -1; for (size_t i = 0; i < anims.size(); i++) if (anims[i].name == a.name && !anims[i].key.empty()) has = (int)i;
        if (has >= 0) { all.push_back(std::move(anims[has])); anims[has].key.clear(); anims[has].name = a.name; continue; }
        Anim n; n.name = a.name; n.fps = a.fps; n.frames = a.frames; n.loop = a.loop; n.stride = a.stride * K; n.key.resize((size_t)a.frames * nb * 7); lent++;
        for (int f = 0; f < a.frames; f++) {
            const int16_t *k = &a.key[(size_t)f * sb * 7]; BonePose s, d; for (int b = 0; b < sb; b++, k += 7) { s.q[b] = {k[0] / 32767.f, k[1] / 32767.f, k[2] / 32767.f, k[3] / 32767.f}; s.o[b] = {k[4] / 8192.f, k[5] / 8192.f, k[6] / 8192.f}; }
            for (int b = 0; b < nb; b++) { const int m = map[b], pa = bones[b].parent; if (m >= 0) { d.q[b] = qmul(s.q[m], fix[b]); d.o[b] = s.o[m] * K; } else { d.q[b] = pa < 0 ? Quat{0, 0, 0, 1} : d.q[pa]; d.o[b] = {0, 0, 0}; } }
            if (s.o[0].y > -0.45f * ls) d.o[0].y += feet(S, s) * K - feet(*this, d);
            int16_t *o = &n.key[(size_t)f * nb * 7]; for (int b = 0; b < nb; b++, o += 7) { const float v[4] = {d.q[b].x, d.q[b].y, d.q[b].z, d.q[b].w}; for (int j = 0; j < 4; j++) o[j] = (int16_t)lroundf(clampf(v[j], -1, 1) * 32767); const float w[3] = {d.o[b].x, d.o[b].y, d.o[b].z}; for (int j = 0; j < 3; j++) o[4 + j] = (int16_t)lroundf(clampf(w[j] * 8192, -32767, 32767)); }
        }
        all.push_back(std::move(n));
    }
    anims.swap(all); isSet = false; return lent;
}
int Model::find(const char *name) const {
    for (size_t i = 0; i < anims.size(); i++) if (anims[i].name == name) return (int)i;
    return 0;
}
int Model::bone(const char *name) const {
    for (size_t i = 0; i < bones.size(); i++) if (!strcmp(bones[i].name, name)) return (int)i;
    return -1;
}
static inline Quat qmix(const Quat &a, const Quat &b, float t) {   // normalised lerp, the short way round
    float s = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -t : t, r = 1 - t;
    Quat q = {a.x * r + b.x * s, a.y * r + b.y * s, a.z * r + b.z * s, a.w * r + b.w * s};
    float l = 1.f / sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w + 1e-12f);
    q.x *= l; q.y *= l; q.z *= l; q.w *= l; return q;
}
void Model::sample(BonePose &out, int ai, float t) const {
    const Anim &a = anims[ai]; int nb = (int)bones.size(), i0, i1; float f = t * a.fps, k;
    if (a.loop) { f = fmodf(f, (float)a.frames); if (f < 0) f += a.frames; i0 = std::min((int)f, a.frames - 1); i1 = (i0 + 1) % a.frames; }
    else { f = clampf(f, 0, (float)(a.frames - 1)); i0 = (int)f; i1 = std::min(i0 + 1, a.frames - 1); }
    k = f - i0;
    const int16_t *p0 = &a.key[(size_t)i0 * nb * 7], *p1 = &a.key[(size_t)i1 * nb * 7];
    const float Q = 1.f / 32767, O = 1.f / 8192;
    for (int b = 0; b < nb; b++, p0 += 7, p1 += 7) {
        Quat q0 = {p0[0] * Q, p0[1] * Q, p0[2] * Q, p0[3] * Q}, q1 = {p1[0] * Q, p1[1] * Q, p1[2] * Q, p1[3] * Q};
        out.q[b] = qmix(q0, q1, k);
        out.o[b] = {(p0[4] + (p1[4] - p0[4]) * k) * O, (p0[5] + (p1[5] - p0[5]) * k) * O, (p0[6] + (p1[6] - p0[6]) * k) * O};
    }
}
void Model::mix(BonePose &p, const BonePose &b, float w, bool upperOnly) const {
    if (w <= 0.001f) return;
    for (size_t i = 0; i < bones.size(); i++) {
        float k = upperOnly ? w * bones[i].upper : w; if (k <= 0) continue;
        p.q[i] = qmix(p.q[i], b.q[i], k); p.o[i] = p.o[i] + (b.o[i] - p.o[i]) * k;
    }
}
void Model::set(const BonePose &p) {
    int nb = (int)bones.size();
    if (isSet && !memcmp(p.q, last.q, nb * sizeof(Quat)) && !memcmp(p.o, last.o, nb * sizeof(V3)) && !memcmp(&sway, &lastSway, sizeof sway)) return;   // same pose as last time
    lastSway = sway; isSet = true; memcpy(last.q, p.q, nb * sizeof(Quat)); memcpy(last.o, p.o, nb * sizeof(V3));
    float (*M)[12] = skinM;
    for (int b = 0; b < nb; b++) {
        const Quat &q = p.q[b]; float *r = bm[b];
        r[0] = 1 - 2 * (q.y * q.y + q.z * q.z); r[1] = 2 * (q.x * q.y - q.z * q.w); r[2] = 2 * (q.x * q.z + q.y * q.w);
        r[3] = 2 * (q.x * q.y + q.z * q.w); r[4] = 1 - 2 * (q.x * q.x + q.z * q.z); r[5] = 2 * (q.y * q.z - q.x * q.w);
        r[6] = 2 * (q.x * q.z - q.y * q.w); r[7] = 2 * (q.y * q.z + q.x * q.w); r[8] = 1 - 2 * (q.x * q.x + q.y * q.y);
        int pa = bones[b].parent; V3 h = bones[b].head;
        if (pa < 0) bp[b] = h + p.o[b];
        else { V3 d = h - bones[pa].head + p.o[b]; const float *m = bm[pa]; bp[b] = {bp[pa].x + m[0] * d.x + m[1] * d.y + m[2] * d.z, bp[pa].y + m[3] * d.x + m[4] * d.y + m[5] * d.z, bp[pa].z + m[6] * d.x + m[7] * d.y + m[8] * d.z}; }
        float *o = M[b];
        for (int k = 0; k < 3; k++) { o[k * 4] = r[k * 3]; o[k * 4 + 1] = r[k * 3 + 1]; o[k * 4 + 2] = r[k * 3 + 2]; o[k * 4 + 3] = (k == 0 ? bp[b].x : k == 1 ? bp[b].y : bp[b].z) - (r[k * 3] * h.x + r[k * 3 + 1] * h.y + r[k * 3 + 2] * h.z); }
    }
    if (later) { later = false; par::add([](void *m, int) { ((Model *)m)->skin(); }, this, 0); } else skin();
}
void Model::skin() {
    float (*M)[12] = skinM; size_t nv = vp.size(); const uint8_t *B = vb.data(), *W = vw.data();
    for (size_t i = 0; i < nv; i++, B += 4, W += 4) {
        const V3 v = vp[i]; float m[12]; const float *a = M[B[0]];
        if (W[0] < 255) {
            float w = W[0] * (1.f / 255); for (int k = 0; k < 12; k++) m[k] = a[k] * w;
            for (int j = 1; j < 4 && W[j]; j++) { const float *c = M[B[j]]; w = W[j] * (1.f / 255); for (int k = 0; k < 12; k++) m[k] += c[k] * w; }
            a = m;
        }
        LeanVtx &q = skinned[i]; q.x = a[0] * v.x + a[1] * v.y + a[2] * v.z + a[3]; q.y = a[4] * v.x + a[5] * v.y + a[6] * v.z + a[7]; q.z = a[8] * v.x + a[9] * v.y + a[10] * v.z + a[11];
    }
    if (longHair) {
        float up = (sway.x * sway.x + sway.z * sway.z) * 0.8f;   // swinging out also lifts the tips
        for (auto &h : hair) { LeanVtx &v = skinned[h.first]; v.x += sway.x * h.second; v.z += sway.z * h.second; v.y += (sway.y + up) * h.second; }
    }
    Vtx *o = scratch.data(); const uint16_t *ix = from.data();
    for (size_t i = 0, n = from.size(); i < n; i++) { const LeanVtx &v = skinned[ix[i]]; o[i].x = v.x; o[i].y = v.y; o[i].z = v.z; }
}
M4 Model::boneMatrix(int b) const {
    const float *m = bm[b]; V3 h = bones[b].head, t = bp[b] - boneDir(b, h);
    M4 r = {{m[0], m[3], m[6], 0, m[1], m[4], m[7], 0, m[2], m[5], m[8], 0, t.x, t.y, t.z, 1}}; return r;
}
V3 Model::boneDir(int b, V3 d) const { const float *m = bm[b]; return {m[0] * d.x + m[1] * d.y + m[2] * d.z, m[3] * d.x + m[4] * d.y + m[5] * d.z, m[6] * d.x + m[7] * d.y + m[8] * d.z}; }
void Model::pose(int a, float t, int b, float tb, float wb) { for (int k = 0; k < 4; k++) cell[k] = restCell[k]; sway = {0, 0, 0};
    if (anims.empty()) return;
    BonePose p; sample(p, a, t);
    if (b >= 0 && wb > 0.001f) { BonePose q; sample(q, b, tb); mix(p, q, wb); }
    set(p);
}
GLuint Model::subTex(int si, bool &hide) const {
    GLuint over = 0; for (auto &f : faces) if (f.sub == si) {
        if (f.role == 1 && (cell[0] == 2 || cell[0] == 3 || cell[0] == 7)) hide = true;   // eyes shut: no pupils
        else if (f.role != 1 && cell[f.role] >= 0 && cell[f.role] < (int)f.cells.size()) over = f.cells[cell[f.role]];
    }
    return over ? over : subs[si].tex >= 0 ? tex[subs[si].tex] : 0;
}
void Model::bust(float below, std::vector<Vtx> &out, std::vector<Piece> &pieces) const {
    for (int si = 0; si < (int)subs.size(); si++) { const Sub &s = subs[si]; Piece p = {si, (int)out.size(), 0};
        for (int i = 0; i + 2 < s.n; i += 3) { const Vtx *v[3]; float top = -9; for (int k = 0; k < 3; k++) { v[k] = &scratch[s.v0 + sidx[s.i0 + i + k]]; top = std::max(top, v[k]->y); } if (top < below) continue; for (auto q : v) { out.push_back(*q); out.back().r = out.back().g = out.back().b = out.back().a = 255; } }
        p.count = (int)out.size() - p.first; if (p.count) pieces.push_back(p); }
}
void Model::shade(const M4 &m, const umbra::Ground &g) const {
    static std::vector<V3> t; t.resize(thinV.size()); const float *a = m.m; for (size_t i = 0; i < thinV.size(); i++) { const LeanVtx &v = skinned[thinV[i]]; t[i] = {a[0] * v.x + a[4] * v.y + a[8] * v.z + a[12], a[1] * v.x + a[5] * v.y + a[9] * v.z + a[13], a[2] * v.x + a[6] * v.y + a[10] * v.z + a[14]}; }
    umbra::solid(g, t.data(), (int)t.size(), thinI.data(), (int)thinI.size());
}
void Model::render(bool textured, RGB tint, uint8_t alpha) {
    if (anims.empty()) return;
    int total = (int)scratch.size();
    uint32_t col = tint.r | tint.g << 8 | tint.b << 16 | (uint32_t)alpha << 24;
    if (!textured) {   // flat colour (ink outline, x-ray): one draw for the whole body
        if (!oColOk || col != oCol) { for (auto &q : skinned) { q.r = tint.r; q.g = tint.g; q.b = tint.b; q.a = alpha; } oCol = col; oColOk = true; }
        glDisable(GL_TEXTURE_2D); drawIndexed(skinned.data(), (int)skinned.size(), idx.data(), (int)idx.size()); return;
    }
    if (!cColOk || col != cCol) {
        for (int i = 0; i < total; i++) { scratch[i].r = tint.r; scratch[i].g = tint.g; scratch[i].b = tint.b; scratch[i].a = alpha; }
        cCol = col; cColOk = true;
    }
    int si = -1;
    for (auto &s : subs) {
        si++; bool hide = false; const GLuint tx = subTex(si, hide); if (hide) continue;
        if (tx) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tx); } else glDisable(GL_TEXTURE_2D);
        drawIndexedTex(&scratch[s.v0], &sidx[s.i0], s.n);
    }
    glDisable(GL_TEXTURE_2D);
}
