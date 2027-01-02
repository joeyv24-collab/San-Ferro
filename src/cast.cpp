#include "cast.h"
#include "par.h"
#include "platform.h"
#include "game.h"
#include "shade.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>
namespace cast {
int statV = 0, statI = 0, statInkV = 0, statInkI = 0;
enum { NSLOT = 12 };
struct Vert { int16_t p[3]; int8_t n[3]; uint8_t b0, b1, w, slot, sh; };   // as stored: 1/8192 units, up to two bones
struct HVert { int16_t p[3]; int8_t n[3]; uint8_t b0, b1, w; };
struct SV { float x, y, z, nx, ny, nz; uint32_t slot, sh; };              // as skinned: unpacked once at load, and grouped so a whole run shares one matrix
struct HV { float x, y, z, nx, ny, nz; };
struct Run { uint8_t b0, b1, w, near_; uint16_t from, to; };
struct Piece { char name[16]; uint8_t body, use; std::vector<SV> v; std::vector<uint16_t> idx; std::vector<HV> hv; std::vector<uint16_t> hidx, sv, sidx; std::vector<Run> run, hrun; int nv = 0, ni = 0; };   // nv, ni: how much of it there is from far away
struct ClipD { int frames; bool loop; float fps, stride; std::vector<int16_t> key; };
struct Recipe { char name[12]; int weight, body, flags; bool match; float t0, t1; int walk, idle; std::vector<int> bots, tops, heads; std::vector<std::pair<int, int>> ex; std::vector<RGB> pal[NSLOT]; };
static const char *CN[NCLIP] = {"WalkM", "WalkF", "WalkS", "WalkH", "WalkO", "WalkD", "Jog", "Run", "Panic", "IdleM", "IdleF", "IdleO", "IdleHip", "IdlePhoto", "Phone", "Text", "TalkA", "TalkB", "Listen", "Laugh", "Brolly", "Carry", "Hold", "Tuck",
    "Cower", "HandsUp", "Duck", "Dance", "Wave", "Sit", "Pistol", "Guard", "PunchL", "PunchR", "HitF", "HitB", "FallB", "FallF", "GetUpB", "GetUpF", "Death", "Crouch",
    "StepTurn", "JogStop", "CarIn", "CarOut", "CarInR", "CarOutR", "Held", "Grabbed", "Limp", "Stagger", "BatHold", "BatA", "Throw", "Shield", "Bash",
    "Kneel", "Cpr", "Zap", "Lie", "Jolt", "LieThumb", "Daze", "Write", "Sip", "Cuffed", "Huff", "Push", "Lean", "Kick", "Flex", "Balance", "Salute",
    "HitL", "HitR", "HitGut", "HitBk", "Woozy", "FallK", "FallSpin", "Timber"};
static int parent[NB]; static float upper[NB]; static V3 J[4][NB]; static std::vector<Piece> pieces; static std::vector<Recipe> rec; static ClipD clip[NCLIP]; static int totalW = 0; static bool ok = false;
const float LEG = 0.817f;
static int findPiece(const char *n) { for (size_t i = 0; i < pieces.size(); i++) if (!strcmp(pieces[i].name, n)) return (int)i; return -1; }
static int pPhone[4], pPistol, pSmg;
bool ready() { return ok; }
int recipes() { return (int)rec.size(); }
const char *recipeName(int i) { return rec[i].name; }
bool load() {
    long n; uint8_t *d = (uint8_t *)plat_load("cast.bin", &n); if (!d || memcmp(d, "CST1", 4)) { if (d) ::free(d); return false; }
    uint8_t *p = d + 4; auto g = [&](void *o, int k) { if (k > 0) memcpy(o, p, k); p += k; }; auto u8 = [&]() { return *p++; }; auto u16 = [&]() { uint16_t v; g(&v, 2); return (int)v; }; auto u32 = [&]() { uint32_t v; g(&v, 4); return (int)v; }; auto f32 = [&]() { float v; g(&v, 4); return v; };
    if (u32() != NB) { ::free(d); return false; }
    for (int i = 0; i < NB; i++) { p += 8; parent[i] = (int8_t)u8(); upper[i] = u8(); }
    int nb = u32(); for (int b = 0; b < nb && b < 4; b++) for (int i = 0; i < NB; i++) { J[b][i].x = f32(); J[b][i].y = f32(); J[b][i].z = f32(); }
    pieces.resize(u32());
    for (auto &q : pieces) {
        g(q.name, 16); q.body = u8(); q.use = u8(); int nv = u16(); q.nv = u16(); int nt = u16(); q.ni = u16() * 3; int nh = u16(), nht = u16();
        std::vector<Vert> rv(nv); for (auto &v : rv) { g(v.p, 6); g(v.n, 3); g(&v.b0, 5); } q.idx.resize(nt * 3); g(q.idx.data(), nt * 6);
        std::vector<HVert> rh(nh); for (auto &v : rh) { g(v.p, 6); g(v.n, 3); g(&v.b0, 3); } q.hidx.resize(nht * 3); g(q.hidx.data(), nht * 6);
        // sort by what moves them: positions blend linearly, so everybody with the same two bones and weight can share one blended matrix
        auto order = [](auto &raw, int split, std::vector<uint16_t> &ix, std::vector<Run> &runs, auto &&emit) {
            for (auto &v : raw) { v.w = (uint8_t)std::min(255, (v.w + 8) / 16 * 16); if (v.w == 255 || v.b1 == v.b0) { v.w = 255; v.b1 = v.b0; } }
            std::vector<uint16_t> o(raw.size()), to(raw.size()); for (size_t i = 0; i < o.size(); i++) o[i] = (uint16_t)i;
            std::stable_sort(o.begin(), o.end(), [&](uint16_t a, uint16_t b) { bool fa = a >= split, fb = b >= split; if (fa != fb) return fb; const auto &A = raw[a], &B = raw[b]; return A.b0 != B.b0 ? A.b0 < B.b0 : A.b1 != B.b1 ? A.b1 < B.b1 : A.w < B.w; });
            for (size_t i = 0; i < o.size(); i++) { const auto &v = raw[o[i]]; to[o[i]] = (uint16_t)i; uint8_t nr = (int)i >= split; if (runs.empty() || runs.back().b0 != v.b0 || runs.back().b1 != v.b1 || runs.back().w != v.w || runs.back().near_ != nr) runs.push_back({v.b0, v.b1, v.w, nr, (uint16_t)i, (uint16_t)i}); runs.back().to = (uint16_t)(i + 1); emit(v); }
            for (auto &x : ix) x = to[x];
        };
        const float K = 1.f / 8192; order(rv, q.nv, q.idx, q.run, [&](const Vert &v) { q.v.push_back({v.p[0] * K, v.p[1] * K, v.p[2] * K, v.n[0] / 127.f, v.n[1] / 127.f, v.n[2] / 127.f, v.slot, std::min<uint32_t>(128, (v.sh * 113u + 64) >> 7)}); });
        order(rh, 1 << 30, q.hidx, q.hrun, [&](const HVert &v) { q.hv.push_back({v.p[0] * K, v.p[1] * K, v.p[2] * K, v.n[0] / 127.f, v.n[1] / 127.f, v.n[2] / 127.f}); });
        if (!q.hv.empty()) umbra::thin(&q.hv[0].x, 6, (int)q.hv.size(), q.hidx.data(), (int)q.hidx.size(), 0.078f, q.sv, q.sidx);   // and a rough one, for its shadow
    }
    rec.resize(u32()); auto clipId = [&](const char *s) { for (int i = 0; i < NCLIP; i++) if (!strcmp(CN[i], s)) return i; return (int)C_IDLEM; };
    for (auto &r : rec) {
        char w[12], id[12]; g(r.name, 12); g(w, 12); g(id, 12); r.walk = clipId(w); r.idle = clipId(id); r.weight = u8(); r.body = u8(); r.flags = u8(); r.match = u8(); r.t0 = f32(); r.t1 = f32(); totalW += r.weight;
        for (auto *l : {&r.bots, &r.tops, &r.heads}) { l->resize(u8()); for (auto &x : *l) x = u16(); }
        r.ex.resize(u8()); for (auto &x : r.ex) { x.first = u16(); x.second = u8(); }
        for (int s = 0; s < NSLOT; s++) { r.pal[s].resize(u8()); for (auto &c : r.pal[s]) { c.r = u8(); c.g = u8(); c.b = u8(); } }
    }
    int nc = u32(), got = 0;
    for (int i = 0; i < nc; i++) { char nm[12]; g(nm, 12); ClipD c; c.frames = u16(); c.loop = u16(); c.fps = f32(); c.stride = f32(); c.key.resize((size_t)c.frames * NB * 7); g(c.key.data(), (int)c.key.size() * 2); for (int k = 0; k < NCLIP; k++) if (!strcmp(CN[k], nm)) { clip[k] = std::move(c); got++; break; } }
    ::free(d); static const char BL[4] = {'M', 'F', 'B', 'G'}; for (int b = 0; b < 4; b++) { char nm[16]; snprintf(nm, sizeof nm, "x_phone.%c", BL[b]); pPhone[b] = findPiece(nm); } pPistol = findPiece("x_pistol.M"); pSmg = findPiece("x_smg.M");
    ok = got == NCLIP && !rec.empty(); return ok;
}
const V3 *joints(int body) { return J[body & 3]; }
float len(int c) { const ClipD &a = clip[c]; return a.frames ? (a.loop ? a.frames : a.frames - 1) / a.fps : 1.f; }
// ---------------------------------------------------------------- who is this
struct Dice { uint32_t s; uint32_t next() { s = hash32(s + 0x9e3779b9u); return s; } int of(int n) { return n > 0 ? (int)(next() % (uint32_t)n) : 0; } float f() { return (next() & 0xFFFF) / 65535.f; } };
static int recipeNamed(const char *n) { for (size_t i = 0; i < rec.size(); i++) if (!strcmp(rec[i].name, n)) return (int)i; return 0; }
typedef uint32_t Ramp[NSLOT][16];   // each colour from shadow to sun, brightened by 128/113 so the painted-in shade only ever darkens
static void ramps(Ramp &out, int s, RGB c) {
    for (int k = 0; k < 16; k++) { float d = k / 7.5f - 1, w = smooth((d + 0.30f) / 0.62f), hi = smooth((d - 0.62f) / 0.38f) * 0.07f, g = 128.f / 113; auto q = [&](float v) { return (uint32_t)std::min(255.f, v * g); }; out[s][k] = q(c.r * (lerpf(0.60f, 1.03f, w) + hi)) | q(c.g * (lerpf(0.555f, 1.01f, w) + hi)) << 8 | q(c.b * (lerpf(0.70f, 0.98f, w) + hi)) << 16; }
}
static void dress(Who &w, int ri, uint32_t look, int gang) {
    const Recipe &r = rec[ri]; Dice D{hash32(look ^ 0x5bd1e995u)}; w.recipe = ri; w.body = r.body; w.walk = r.walk; w.idle = r.idle; w.flags = r.flags; w.fem = r.body == 1 || r.body == 3; w.n = 0;
    w.piece[w.n++] = r.bots[D.of((int)r.bots.size())]; w.piece[w.n++] = r.tops[D.of((int)r.tops.size())]; w.piece[w.n++] = r.heads[D.of((int)r.heads.size())];
    int used = 0; w.handR = w.handL = w.cup = w.stick = w.bagR = false;
    for (auto &e : r.ex) { bool yes = D.of(100) < e.second; int u = pieces[e.first].use; if (!yes || (u & 7 & used) || w.n >= 8) continue; used |= u & 7; w.piece[w.n++] = e.first; if (u & 1) w.handR = true; if (u & 2) w.handL = true; if (u & 8) w.cup = true; if (u & 16) w.stick = true; if ((u & 1) && !(u & 24)) w.bagR = true; }
    w.tall = lerpf(r.t0, r.t1, D.f()); w.wide = lerpf(0.95f, 1.06f, D.f()) * lerpf(1.f, w.tall, 0.6f);
    for (int s = 0; s < NSLOT; s++) w.col[s] = r.pal[s].empty() ? rgb(200, 200, 200) : r.pal[s][D.of((int)r.pal[s].size())];
    if (r.match) w.col[4] = w.col[2];
    auto near_ = [](RGB a, RGB b) { return abs(a.r - b.r) + abs(a.g - b.g) + abs(a.b - b.b) < 60; };
    if (near_(w.col[3], w.col[2])) w.col[3] = r.pal[3][(size_t)(D.of((int)r.pal[3].size()) + 1) % r.pal[3].size()];
    if (gang >= 0) { RGB c = gangs::color(gang); w.col[2] = c; w.col[6] = shade(c, 0.86f); w.col[7] = rgb(247, 206, 74); }
    for (int s = 0; s < NSLOT; s++) ramps(w.ramp, s, w.col[s]);
}
// The cast: people who always look like themselves. Their look is 0xCA5700 and who they are; anybody can wear it, on the corner or in the crowd.
struct Part { int body; float tall, wide; int walk, idle; const char *p[6]; uint32_t col[8]; };   // skin hair top top2 legs shoes and two extras
static const Part CAST_[] = {
    {2, 1.00f, 1.05f, C_WALKH, C_IDLEM,   {"b_smart.B", "t_loud.B", "h_dad.M", "x_sunnies.M", "x_chain.B"},     {0xD9A070, 0x1E1A1C, 0xE84E26, 0xF4F0E4, 0x2C2834, 0x7A4428, 0xF7D860, 0xF7D860}},   // Richie
    {1, 1.00f, 1.00f, C_WALKF, C_IDLEHIP, {"b_boots.F", "t_coat.F", "h_pony.M", "x_handbag.F"},                 {0xEDB98C, 0x241C22, 0xE8509A, 0xF4F0E4, 0x2A2430, 0x1E1C22, 0xF7C52E, 0x2A2430}},   // Val, on her break
    {1, 0.88f, 1.10f, C_WALKO, C_IDLEO,   {"b_long.F", "t_apron.F", "h_perm.M", "x_glasses.M"},                 {0xE2B084, 0xC9BEDC, 0x8E50C4, 0xE8582A, 0x4A3A5E, 0x2A2024, 0x2FA36B, 0xF4F0E4}},   // Auntie Mo
    {1, 0.88f, 1.06f, C_WALKO, C_IDLEHIP, {"b_boots.F", "t_puffer.F", "h_leathercap.M", "x_scarf.F", "x_sunnies.M"}, {0xEDB98C, 0xE4E4E8, 0x9C5428, 0xF4F0E4, 0x5A4636, 0x3A2A22, 0x7A3E20, 0xF4F0E4}},   // Gran
    {0, 1.06f, 0.92f, C_WALKM, C_IDLEM,   {"b_smart.M", "t_suit.M", "h_quiff.M", "x_glasses.M"},                {0xF6CDA4, 0xD8DAE4, 0x26305A, 0xF4F0E4, 0x26305A, 0x1E1E26, 0xF7C52E, 0xF4F0E4}},   // Lionel
    {0, 1.00f, 1.04f, C_STAGGER, C_IDLEM, {"b_smart.M", "t_suit.M", "h_bandana.M"},                             {0xF2B08C, 0x4A3024, 0x5F6E88, 0xF4F0E4, 0x4A566C, 0x2A2024, 0xE8473A, 0xE8473A}},   // Barry
    {0, 1.06f, 1.06f, C_WALKS, C_IDLEM,   {"b_slim.M", "t_tee.M", "h_visor.M", "x_sunnies.M", "x_chain.M"},     {0xF6CDA4, 0xE2B95E, 0xF478B0, 0xF4F0E4, 0xF4F0E4, 0xF4F2EC, 0xF7C52E, 0xF7C52E}},   // the groom, crowned
    {2, 1.02f, 1.04f, C_WALKS, C_IDLEM,   {"b_shorts.B", "t_tee.B", "h_capback.M", "x_sunnies.M"},              {0xEDB98C, 0x4A3024, 0x3FC4D8, 0xF4F0E4, 0xF4F0E4, 0xF4F2EC, 0xF478B0, 0xF478B0}},   // and the best man
    {0, 1.00f, 1.04f, C_WALKM, C_IDLEM,   {"b_jeans.M", "t_hiviz.M", "h_cap.M"},                                {0xE2A578, 0x8A7C74, 0xEE6A14, 0xB84A3A, 0x4A5A78, 0x4A3428, 0xEE6A14, 0xF4F0E4}},   // Sonny Pew
    {0, 1.10f, 0.94f, C_WALKS, C_IDLEM,   {"b_smart.M", "t_coat.M", "h_phones.M"},                              {0xF0D2C0, 0xECE6EE, 0x2C2836, 0xF4F0E4, 0x242030, 0x14121A, 0xFF7A20, 0xFF7A20}},   // Deacon
    {1, 0.96f, 1.08f, C_WALKF, C_IDLEHIP, {"b_boots.F", "t_blazer.F", "h_bob.M", "x_coffee.F"},                 {0xD09A68, 0x8E8692, 0xB48A50, 0xF4F0E4, 0x3A3440, 0x2A2024, 0xF7C52E, 0xF4F0E4}},   // Ortiz
    {1, 1.06f, 0.94f, C_WALKF, C_IDLEF,   {"b_gown.F", "t_gown.F", "h_wavy.M"},                                 {0xF8CCA6, 0xE08A40, 0xA8DCD0, 0xF7D860, 0x8CC8C0, 0xE8B890, 0xF7D860, 0x54C8DC}},   // Sage
    {0, 1.08f, 0.98f, C_WALKS, C_IDLEM,   {"b_sandals.M", "t_long.M", "h_quiff.M"},                             {0xFFCAA0, 0xC89048, 0xF6ECD8, 0xFFFCF0, 0xD8C8B4, 0xFFCAA0, 0xEE6A1C, 0xF6ECD8}},   // Clay. They're not sandals
    {3, 1.06f, 1.16f, C_WALKH, C_IDLEHIP, {"b_long.G", "t_blouse.G", "h_bigcurls.M"},                           {0xFFB894, 0xECC668, 0xE880A4, 0xF4F0E4, 0xBC4C80, 0xF4F0E4, 0x84DCC8, 0xF4F0E4}},   // Linda
    {0, 1.08f, 0.90f, C_WALKM, C_IDLEM,   {"b_jeans.M", "t_tee.M", "h_cap.M"},                                  {0xFFC8A0, 0x8E5028, 0x36A09A, 0xF4F0E4, 0x50688E, 0xF4F0E4, 0xEE6A1C, 0xF4F0E4}},   // Doug, whatever he's doing this week
    {0, 1.02f, 1.00f, C_WALKS, C_GUARD,   {"b_smart.M", "t_tee.M", "h_capback.M", "x_sunnies.M"},               {0xEDB98C, 0x3A2A22, 0xFF6A1E, 0xF4F0E4, 0xF4F0E4, 0xF4F2EC, 0xFF6A1E, 0xF4F0E4}},   // the Graduation Team
    {0, 1.00f, 1.10f, C_WALKO, C_IDLEO,   {"b_smart.M", "t_robe.M", "h_bald.M", "x_cane.M"},                    {0xF2C8A8, 0xF4F0E4, 0x7A3A9C, 0xF7D860, 0x4A2060, 0x2A2024, 0xF7D860, 0xF7D860}},   // the bishop
    {1, 0.90f, 1.10f, C_WALKO, C_IDLEO,   {"b_long.F", "t_cardi.F", "h_perm.M", "x_glasses.M"},                 {0xF0D2C0, 0xF4F0F8, 0xF478B0, 0xF4F0E4, 0x6A5A8A, 0x4A3A44, 0xF7D860, 0xF4F0E4}},   // DeaconsMom61
};
static void dressAs(Who &w, int i) {
    const Part &q = CAST_[i % (int)(sizeof CAST_ / sizeof *CAST_)]; w.recipe = 0; w.body = q.body; w.walk = q.walk; w.idle = q.idle; w.flags = 0; w.fem = q.body == 1 || q.body == 3; w.tall = q.tall; w.wide = q.wide; w.n = 0; w.handR = w.handL = w.cup = w.stick = w.bagR = false;
    for (const char *p : q.p) if (p) { const int k = findPiece(p); if (k < 0) continue; const int u = pieces[k].use; w.piece[w.n++] = k; if (u & 1) w.handR = true; if (u & 2) w.handL = true; if ((u & 1) && !(u & 24)) w.bagR = true; }
    for (int s = 0; s < NSLOT; s++) { w.col[s] = s < 8 ? rgb(q.col[s] >> 16, q.col[s] >> 8 & 255, q.col[s] & 255) : rec[0].pal[s].empty() ? rgb(200, 200, 200) : rec[0].pal[s][0]; ramps(w.ramp, s, w.col[s]); }
}
static Who cache[256];
const Who &who(uint32_t look, int kind, int gang) {
    uint32_t k = hash32(look * 31u + (uint32_t)kind * 977u + (uint32_t)(gang + 1) * 7919u) | 1u; Who &w = cache[(k >> 8) & 255]; if (w.key == k) return w;
    if ((look & 0xFFFFFFE0u) == CAST) { dressAs(w, look & 31); w.key = k; return w; }
    uint32_t h = hash32(look ^ 0xA11CEu); int ri = 0;
    switch (kind) {
    case COP: ri = recipeNamed(h % 4 == 0 ? "copf" : "cop"); break; case SWAT: ri = recipeNamed("noose"); break; case FIB: ri = recipeNamed("fib"); break; case ARMY: ri = recipeNamed("army"); break;
    case GANG: ri = recipeNamed(h % 4 == 0 ? "gangbig" : "gang"); break; case CLERK: ri = recipeNamed(h & 1 ? "clerk" : "clerkf"); break; case BANKER: ri = recipeNamed(h & 1 ? "banker" : "bankerf"); break; case MEDIC: ri = recipeNamed(h & 1 ? "medic" : "medicf"); break;
    default: { int q = (int)(h % (uint32_t)std::max(1, totalW)); for (size_t i = 0; i < rec.size(); i++) { q -= rec[i].weight; if (q < 0) { ri = (int)i; break; } } } }
    dress(w, ri, look, gang); w.key = k; return w;
}
const Who &sample(int recipe, uint32_t look) { static Who w; dress(w, recipe % (int)rec.size(), look, !strncmp(rec[recipe % rec.size()].name, "gang", 4) ? (int)(look % 6) : -1); return w; }
// ---------------------------------------------------------------- posing
static inline Quat qmix(const Quat &a, const Quat &b, float t) {
    float s = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -t : t, r = 1 - t; Quat q = {a.x * r + b.x * s, a.y * r + b.y * s, a.z * r + b.z * s, a.w * r + b.w * s};
    float l = 1.f / sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w + 1e-12f); q.x *= l; q.y *= l; q.z *= l; q.w *= l; return q;
}
static void at(Pose &out, int ci, float t) {
    const ClipD &a = clip[ci]; int i0, i1; float f = t * a.fps, k;
    if (a.loop) { f = fmodf(f, (float)a.frames); if (f < 0) f += a.frames; i0 = std::min((int)f, a.frames - 1); i1 = (i0 + 1) % a.frames; } else { f = clampf(f, 0, (float)(a.frames - 1)); i0 = (int)f; i1 = std::min(i0 + 1, a.frames - 1); }
    k = f - i0; const int16_t *p0 = &a.key[(size_t)i0 * NB * 7], *p1 = &a.key[(size_t)i1 * NB * 7]; const float Q = 1.f / 32767, O = 1.f / 8192;
    for (int b = 0; b < NB; b++, p0 += 7, p1 += 7) { out.q[b] = qmix({p0[0] * Q, p0[1] * Q, p0[2] * Q, p0[3] * Q}, {p1[0] * Q, p1[1] * Q, p1[2] * Q, p1[3] * Q}, k); out.o[b] = {(p0[4] + (p1[4] - p0[4]) * k) * O, (p0[5] + (p1[5] - p0[5]) * k) * O, (p0[6] + (p1[6] - p0[6]) * k) * O}; }
}
static bool owns(Mask m, int b) { switch (m) { case M_ALL: return true; case M_UPPER: return upper[b] > 0; case M_ARMR: return b >= UAR && b <= HAR; case M_ARML: return b >= UAL && b <= HAL; default: return b >= UAL && b <= HAR; } }
static void mix(Pose &p, const Pose &b, float w, Mask m = M_ALL) { if (w <= 0.001f) return; for (int i = 0; i < NB; i++) if (owns(m, i)) { p.q[i] = qmix(p.q[i], b.q[i], w); p.o[i] = p.o[i] + (b.o[i] - p.o[i]) * w; } }
struct Mx { float r[9]; V3 t; };   // the bone, straight into the world
static Mx M[NB]; static V3 handW[2], headJ;
V3 hand(bool right) { return handW[right]; } V3 head() { const Mx &q = M[HEAD]; const V3 e = headJ; return {q.r[0] * e.x + q.r[1] * e.y + q.r[2] * e.z + q.t.x, q.r[3] * e.x + q.r[4] * e.y + q.r[5] * e.z + q.t.y, q.r[6] * e.x + q.r[7] * e.y + q.r[8] * e.z + q.t.z}; }
struct VtxC { float x, y, z; uint32_t c; };
static std::vector<VtxC, RawAlloc<VtxC>> bv, iv; static std::vector<uint16_t, RawAlloc<uint16_t>> bi, ii;
void begin();
static const V3 SUN = {0.502f, 0.753f, 0.422f};   // render.cpp's
// Posing is done here, on the main thread; bending the pieces to fit is a list of jobs (par.h) that the second core can be getting on with
struct Stance { Mx m[NB]; Ramp ramp; umbra::Ground g; }; static umbra::Ground ground_; void on(const umbra::Ground &g) { ground_ = g; }
struct Was { const Piece *q; size_t at; int n; umbra::Ground g; }; static std::vector<Was> was, brollies; static std::vector<V3> pts;   // a rough copy of everybody as they stood in the last picture: this one's shadows are made of them, so nobody waits for the second core
struct PutJob { const Piece *q; int stance, nv, ni; size_t ov, oi, oiv, oii; float ink, inv; };
static std::vector<Stance> stance; static int nStance = 0; static std::vector<PutJob> puts;
static void strike(const Ramp &r) { if (nStance == (int)stance.size()) stance.resize(nStance + 24); Stance &s = stance[nStance++]; memcpy(s.m, M, sizeof s.m); memcpy(s.ramp, r, sizeof s.ramp); s.g = ground_; }   // hold that
void begin() { if (!puts.empty()) par::finish(); bv.clear(); iv.clear(); bi.clear(); ii.clear(); nStance = 0; puts.clear(); }
static inline void blend(Mx &m, const Mx *M, const Run &r) {   // the run's one matrix
    const Mx &a = M[r.b0]; if (r.w == 255) { m = a; return; } const Mx &b = M[r.b1]; const float k = r.w * (1.f / 255), j = 1 - k; for (int i = 0; i < 9; i++) m.r[i] = a.r[i] * k + b.r[i] * j; m.t = {a.t.x * k + b.t.x * j, a.t.y * k + b.t.y * j, a.t.z * k + b.t.z * j};
}
static void putRun(void *, int at) {
    const PutJob &J_ = puts[at]; const Piece &q = *J_.q; const Mx *M = stance[J_.stance].m; const Ramp &ramp = stance[J_.stance].ramp;
    if (J_.nv) {
        VtxC *w = &bv[J_.ov]; const float inv = J_.inv * 127 * 7.8f; const bool detail = J_.nv == (int)q.v.size();
        for (const Run &r : q.run) {
            if (r.near_ && !detail) break; Mx m; blend(m, M, r);
            const float a = m.r[0], b = m.r[1], c = m.r[2], d = m.r[3], e = m.r[4], f = m.r[5], g = m.r[6], h = m.r[7], i = m.r[8], tx = m.t.x, ty = m.t.y, tz = m.t.z;
            const float lx = (a * SUN.x + d * SUN.y + g * SUN.z) * inv, ly = (b * SUN.x + e * SUN.y + h * SUN.z) * inv, lz = (c * SUN.x + f * SUN.y + i * SUN.z) * inv;   // the sun, as the bone sees it
            for (const SV *__restrict v = &q.v[r.from], *end = v + (r.to - r.from); v != end; v++, w++) {
                const float x = v->x, y = v->y, z = v->z; w->x = a * x + b * y + c * z + tx; w->y = d * x + e * y + f * z + ty; w->z = g * x + h * y + i * z + tz;
                w->c = ramp[v->slot][(int)(lx * v->nx + ly * v->ny + lz * v->nz + 7.99f) & 15]; const uint32_t s = v->sh; if (s != 128) w->c = ((w->c & 0xFF00FFu) * s >> 7 & 0xFF00FFu) | ((w->c & 0xFF00u) * s >> 7 & 0xFF00u) | 0xFF000000u; else w->c |= 0xFF000000u;
            }
        }
        uint16_t *__restrict t = &bi[J_.oi]; const uint16_t *__restrict ix = q.idx.data(); const uint16_t o = (uint16_t)J_.ov; for (int i = 0, n = J_.ni; i < n; i++) t[i] = (uint16_t)(ix[i] + o);
    }
    if (J_.ink > 0 && !q.hv.empty()) {
        VtxC *w = &iv[J_.oiv]; const uint32_t INKW = 14 | 8 << 8 | 24 << 16 | 0xFF000000u; const float ink = J_.ink;
        for (const Run &r : q.hrun) {
            Mx m; blend(m, M, r); const float a = m.r[0], b = m.r[1], c = m.r[2], d = m.r[3], e = m.r[4], f = m.r[5], g = m.r[6], h = m.r[7], i = m.r[8], tx = m.t.x, ty = m.t.y - 0.012f, tz = m.t.z;
            for (const HV *__restrict v = &q.hv[r.from], *end = v + (r.to - r.from); v != end; v++, w++) { const float x = v->x + v->nx * ink, y = v->y + v->ny * ink, z = v->z + v->nz * ink; w->x = a * x + b * y + c * z + tx; w->y = d * x + e * y + f * z + ty; w->z = g * x + h * y + i * z + tz; w->c = INKW; }
        }
        uint16_t *__restrict t = &ii[J_.oii]; const uint16_t *__restrict ix = q.hidx.data(); const uint16_t o = (uint16_t)J_.oiv; for (size_t i = 0, n = q.hidx.size(); i < n; i++) t[i] = (uint16_t)(ix[i] + o);
    }
}
static void put(const Piece &q, bool detail, float ink, float inv) {   // book the room; the work comes later
    PutJob j; j.q = &q; j.stance = nStance - 1; j.nv = detail ? (int)q.v.size() : q.nv; j.ni = detail ? (int)q.idx.size() : q.ni; j.ink = ink; j.inv = inv; j.ov = bv.size(); j.oi = bi.size(); j.oiv = iv.size(); j.oii = ii.size();
    if (j.nv && j.ov + j.nv > 60000) return; if (j.nv) { bv.resize(j.ov + j.nv); bi.resize(j.oi + j.ni); }
    if (ink > 0 && !q.hv.empty()) { if (j.oiv + q.hv.size() > 60000) j.ink = 0; else { iv.resize(j.oiv + q.hv.size()); ii.resize(j.oii + q.hidx.size()); } }
    puts.push_back(j);
}
void kick() { for (int i = 0; i < (int)puts.size(); i++) par::add(putRun, 0, i); par::kick(); }   // nothing may be added after this until flush()
void flush() {
    if (par::pending()) par::finish(); else for (int i = 0; i < (int)puts.size(); i++) putRun(0, i);
    if (was.size() < 900) {
        for (auto &j : puts) if (j.ink > 0 && stance[j.stance].g.a) { const Piece &q = *j.q; if (q.sidx.empty()) continue; was.push_back({&q, pts.size(), (int)q.sv.size(), stance[j.stance].g}); const VtxC *v = &iv[j.oiv]; for (uint16_t i : q.sv) pts.push_back({v[i].x, v[i].y, v[i].z}); }
        for (auto &w : brollies) { was.push_back({0, pts.size(), w.n, w.g}); for (int i = 0; i < w.n; i++) { const VtxC &v = iv[w.at + i]; pts.push_back({v.x, v.y, v.z}); } }
    }
    brollies.clear();
    statV = (int)bv.size(); statI = (int)bi.size(); statInkV = (int)iv.size(); statInkI = (int)ii.size();
    if (!ii.empty()) { glDepthMask(GL_FALSE); drawIndexed(iv.data(), (int)iv.size(), ii.data(), (int)ii.size()); glDepthMask(GL_TRUE); }
    if (!bi.empty()) drawIndexed(bv.data(), (int)bv.size(), bi.data(), (int)bi.size());
    begin();
}
void shadows() {
    static uint16_t straight[24]; if (!straight[1]) for (int i = 0; i < 24; i++) straight[i] = (uint16_t)i;
    for (auto &w : was) if (w.q) umbra::solid(w.g, &pts[w.at], w.n, w.q->sidx.data(), (int)w.q->sidx.size()); else umbra::solid(w.g, &pts[w.at], w.n, straight, w.n); was.clear(); pts.clear();
}
static void umbrella(const Act &a, float tall, float ink) {   // open canopy over the head: eight panels in two tones, from the hand up
    static const RGB UC[] = {rgb(228, 52, 66), rgb(250, 190, 40), rgb(44, 150, 220), rgb(60, 52, 84), rgb(240, 110, 170), rgb(60, 180, 130), rgb(60, 52, 84), rgb(245, 240, 230)}; uint32_t L = hash32(a.seed ^ 77u);
    RGB u = UC[(L >> 12) & 7], u2 = (L >> 15) & 1 ? shade(u, 0.84f) : mix(u, rgb(255, 250, 240), 0.55f); V3 hd = handW[1]; float k = a.scale, top = a.y + 2.26f * k * tall + 0.02f * sinf(a.t * 3), R1 = 0.64f * k, R0 = 0.35f * k; V3 tip = {lerpf(hd.x, a.x, 0.75f), top, lerpf(hd.z, a.z, 0.75f)};
    auto P = [&](int j, float r, float y) { float q = j * PI / 4 + a.h; return V3{tip.x + cosf(q) * r, tip.y - y * k, tip.z + sinf(q) * r}; }; auto pk = [](RGB c) { return (uint32_t)c.r | (uint32_t)c.g << 8 | (uint32_t)c.b << 16 | 0xFF000000u; };
    auto tri = [&](auto &v, auto &ix, V3 p, V3 q, V3 r, uint32_t c) { uint16_t o = (uint16_t)v.size(); for (V3 s : {p, q, r}) v.push_back({s.x, s.y, s.z, c}); ix.push_back(o); ix.push_back(o + 1); ix.push_back(o + 2); };
    for (int i = 0; i < 8; i++) { V3 p = P(i, R0, 0.07f), q = P(i + 1, R0, 0.07f), r = P(i, R1, 0.25f), s = P(i + 1, R1, 0.25f); RGB c = i & 1 ? u2 : u; auto lit = [&](V3 n) { float d = n.x * SUN.x + n.y * SUN.y + n.z * SUN.z; d /= sqrtf(dot(n, n)) + 1e-6f; return 0.70f + 0.36f * clampf(d, 0, 1); };
        uint32_t c0 = pk(shade(c, lit(cross(q - tip, p - tip)))), c1 = pk(shade(c, lit(cross(q - p, r - p)))); tri(bv, bi, tip, q, p, c0); tri(bv, bi, p, q, s, c1); tri(bv, bi, p, s, r, c1);
        if (ink > 0) { float e = ink * k; tri(iv, ii, P(i, 0, 0.12f), P(i + 1, R1 + e, 0.28f), P(i, R1 + e, 0.28f), 14 | 8 << 8 | 24 << 16 | 0xFF000000u); } }
    if (ink > 0 && ground_.a) brollies.push_back({0, iv.size() - 24, 24, ground_});
    V3 e = {0.03f, 0, 0}; uint32_t g = pk(rgb(60, 56, 66)); tri(bv, bi, hd - e, hd + e, tip + e, g); tri(bv, bi, hd - e, tip + e, tip - e, g);
}
void add(const Who &w, const Act &a, Memo *m, bool detail, float ink) {
    if (!ok) return;
    float S = a.scale * w.tall, unit = LEG * S; Pose p; float sp_ = a.speed; int full = a.full; float fullT = a.fullT;
    if (m && a.dt > 1e-4f) {   // speed, turn and lean, all a moment behind, the way weight is
        if (!m->has) { m->sp = a.speed; m->h = a.h; } const float yaw = clampf(wrapAngle(a.h - m->h) / a.dt, -9, 9), was = m->sp; m->h = a.h; m->yaw += (yaw - m->yaw) * clampf(12 * a.dt, 0, 1); m->sp = approach(m->sp, a.speed, (a.speed > m->sp ? 16 : 24) * a.dt);
        const float acc = (m->sp - was) / a.dt, k = clampf(9 * a.dt, 0, 1), on = full < 0 ? 1.f : 0.f; m->roll += (clampf(m->yaw * m->sp * 0.012f, -0.17f, 0.17f) * on - m->roll) * k; m->tilt += (clampf(acc * 0.009f, -0.13f, 0.14f) * on - m->tilt) * k;
        m->ranT = a.speed > 3.6f ? std::min(1.f, m->ranT + a.dt) : a.speed > 1 ? 0 : m->ranT; m->stopT += a.dt; if (a.speed < 0.3f && m->ranT > 0.4f) { if (full < 0) m->stopT = 0; m->ranT = 0; }
        const bool turning = a.speed < 0.3f && fabsf(m->yaw) > 1.0f && full < 0; m->stepW = approach(m->stepW, turning ? 1.f : 0.f, 7 * a.dt);
    }
    if (m) sp_ = std::max(m->sp, a.speed > 0.25f ? 0.3f : 0.f); if (full < 0 && m && m->stopT < len(C_JOGSTOP) && a.speed < 0.3f && a.up < 0) { full = C_JOGSTOP; fullT = m->stopT; }
    const bool moving = full < 0 && a.speed > 0.25f;
    // ---- the base: walking about, or one thing the whole body's doing
    int want = full >= 0 ? full : moving ? -2 : w.idle;
    if (moving) {
        const float sp = sp_; float wR = smooth((sp - 4.4f) / 1.2f), wJ = smooth((sp - 2.6f) / 0.9f) * (1 - wR), wW = 1 - wR - wJ; int run = a.panic ? C_PANIC : C_RUN;
        float st = (clip[w.walk].stride * wW + clip[C_JOG].stride * wJ + clip[run].stride * wR) * unit; float ph = m ? m->ph : a.t * sp / st;
        if (m) { m->ph += a.dt * a.speed / st * (a.back ? -1 : 1); m->ph -= floorf(m->ph); }
        float sum = 0; int C[3] = {w.walk, C_JOG, run}; float W_[3] = {wW, wJ, wR}; for (int i = 0; i < 3; i++) if (W_[i] > 0.01f) { Pose q; at(q, C[i], ph * len(C[i])); sum += W_[i]; if (sum == W_[i]) p = q; else mix(p, q, W_[i] / sum); }
        if (wW > 0.5f && sp < 1.0f) { Pose q; at(q, w.idle, a.t); mix(p, q, 1 - sp); }
    } else { at(p, want, full >= 0 ? fullT : a.t); if (m && m->stepW > 0.01f && full < 0) { m->ph += fabsf(m->yaw) * a.dt * 0.6f; m->ph -= floorf(m->ph); Pose q; at(q, C_STEPTURN, m->ph * len(C_STEPTURN)); mix(p, q, smooth(m->stepW)); } }
    // ---- arms with something in them
    if (a.full < 0 || a.full == w.idle) {
        Pose q; float run = clampf((a.speed - 2.4f) / 2.f, 0, 1);
        if (w.bagR || w.handL) { at(q, C_CARRY, a.t); if (w.bagR) mix(p, q, 0.72f * (1 - run * 0.6f), M_ARMR); if (w.handL) mix(p, q, 0.72f * (1 - run * 0.6f), M_ARML); }
        if (w.cup && !a.phone) { at(q, C_HOLD, a.t); mix(p, q, 0.92f * (1 - run), M_ARMR); }
        if (w.stick) { at(q, C_HOLD, a.t); mix(p, q, 0.55f * (1 - run), M_ARMR); }
    }
    if (a.up >= 0) { Pose q; at(q, a.up, a.upT); float k = a.upW; if (m) { m->upW = m->up == a.up ? std::min(1.f, m->upW + a.dt * 5) : 0; m->up = a.up; k *= smooth(m->upW); } mix(p, q, k, a.mask); } else if (m) { m->up = -1; m->upW = 0; }
    if (a.hit >= 0 && a.hitW > 0) { Pose q; at(q, a.hit, a.hitT); mix(p, q, a.hitW, M_UPPER); }
    // ---- one thing flows into the next (Carry, model.h): what's left of the last movement swings on over the new one
    if (m) {
        const int up_ = a.up; if (a.snap) { m->has = true; m->carry.left = 0; m->last = m->prev = p; } else if (!m->has) { m->has = true; m->carry.left = 0; m->last = m->prev = p; } else if ((want != m->clip || up_ != m->upWas) && !a.freeze) m->carry.start(NB, m->last.q, m->last.o, m->prev.q, m->prev.o, m->dt0, p.q, p.o, want == C_PUNCHL || want == C_PUNCHR || want == C_HITF || want == C_HITB ? 0.07f : 0.15f);
        m->clip = want; m->upWas = up_; m->carry.apply(NB, p.q, p.o, a.dt); if (a.dt > 1e-4f) { m->prev = m->last; m->last = p; m->dt0 = a.dt; }
        if (fabsf(m->roll) + fabsf(m->tilt) > 0.004f) {   // into the corner, off the line
            static const float K[NB] = {0.55f, 1.2f, 0.4f, 1.2f, 1.2f, 1.2f, 1.2f, 1.2f, 1.2f, 0.55f, 0.55f, 0.55f, 0.55f, 0.55f, 0.55f}; const V3 h0 = J[w.body][HIPS]; Quat q[3]; for (int i = 0; i < 3; i++) { const float k = i == 0 ? 0.55f : i == 1 ? 1.2f : 0.4f; q[i] = qexp({m->tilt * k, 0, -m->roll * k}); }
            p.o[HIPS] = qrot(q[0], h0 + p.o[HIPS]) - h0; for (int i = 0; i < NB; i++) p.q[i] = qmul(q[K[i] < 0.5f ? 2 : K[i] > 1 ? 1 : 0], p.q[i]);
        }
    }
    // ---- small adjustments: where they're looking, shoulders up against the rain
    auto turn = [&](int b, float yaw, float pitch) { float cy = cosf(yaw / 2), sy = sinf(yaw / 2), cx = cosf(pitch / 2), sx = sinf(pitch / 2); p.q[b] = qmul(Quat{0, sy, 0, cy}, qmul(Quat{sx, 0, 0, cx}, p.q[b])); };
    if (a.look != 0 || a.nod != 0) turn(HEAD, a.look, a.nod); if (a.hunch != 0) { turn(CHEST, 0, a.hunch * 0.6f); turn(HEAD, 0, a.hunch); }
    if (a.pose) { p = *a.pose; if (a.look != 0 || a.nod != 0) turn(HEAD, a.look, a.nod); }
    // ---- bones into the world
    const V3 *H = J[w.body]; V3 bp[NB]; float R[NB][9]; float ch = cosf(a.h), sh = sinf(a.h), sx = a.scale * w.wide, sy = S;
    for (int b = 0; b < NB; b++) {
        const Quat &q = p.q[b]; float *r = R[b]; r[0] = 1 - 2 * (q.y * q.y + q.z * q.z); r[1] = 2 * (q.x * q.y - q.z * q.w); r[2] = 2 * (q.x * q.z + q.y * q.w); r[3] = 2 * (q.x * q.y + q.z * q.w); r[4] = 1 - 2 * (q.x * q.x + q.z * q.z); r[5] = 2 * (q.y * q.z - q.x * q.w); r[6] = 2 * (q.x * q.z - q.y * q.w); r[7] = 2 * (q.y * q.z + q.x * q.w); r[8] = 1 - 2 * (q.x * q.x + q.y * q.y);
        int pa = parent[b]; if (pa < 0) bp[b] = H[b] + p.o[b]; else { V3 d = H[b] - H[pa] + p.o[b]; const float *k = R[pa]; bp[b] = {bp[pa].x + k[0] * d.x + k[1] * d.y + k[2] * d.z, bp[pa].y + k[3] * d.x + k[4] * d.y + k[5] * d.z, bp[pa].z + k[6] * d.x + k[7] * d.y + k[8] * d.z}; }
    }
    float ct = 1, st = 0, py = 0; if (a.tumble != 0) { ct = cosf(a.tumble); st = sinf(a.tumble); py = 0.75f; }
    for (int b = 0; b < NB; b++) {   // world = place * heading * size * (tumble) * bone
        const float *r = R[b]; V3 h = H[b], t = {bp[b].x - (r[0] * h.x + r[1] * h.y + r[2] * h.z), bp[b].y - (r[3] * h.x + r[4] * h.y + r[5] * h.z), bp[b].z - (r[6] * h.x + r[7] * h.y + r[8] * h.z)}; float q[9]; memcpy(q, r, sizeof q);
        if (a.tumble != 0) { for (int c = 0; c < 3; c++) { float y = q[3 + c], z = q[6 + c]; q[3 + c] = ct * y - st * z; q[6 + c] = st * y + ct * z; } float y = t.y - py; t.y = ct * y - st * t.z + py; t.z = st * y + ct * t.z; }
        Mx &o = M[b]; for (int c = 0; c < 3; c++) { float X = q[c] * sx, Y = q[3 + c] * sy, Z = q[6 + c] * sx; o.r[c] = ch * X + sh * Z; o.r[3 + c] = Y; o.r[6 + c] = -sh * X + ch * Z; }
        float X = t.x * sx, Y = t.y * sy, Z = t.z * sx; o.t = {a.x + ch * X + sh * Z, a.y + Y, a.z - sh * X + ch * Z};
    }
    if (a.frame) for (int b = 0; b < NB; b++) {   // sat on something that leans, climbs and falls over
        const float *r = R[b], *f = a.frame->m; const V3 h = H[b], t = {bp[b].x - (r[0] * h.x + r[1] * h.y + r[2] * h.z), bp[b].y - (r[3] * h.x + r[4] * h.y + r[5] * h.z), bp[b].z - (r[6] * h.x + r[7] * h.y + r[8] * h.z)}; Mx &o = M[b];
        for (int i = 0; i < 3; i++) for (int c = 0; c < 3; c++) o.r[i * 3 + c] = (f[i] * r[c] + f[4 + i] * r[3 + c] + f[8 + i] * r[6 + c]) * S; o.t = m4xform(*a.frame, t * S);
    }
    for (int s = 0; s < 2; s++) { int b = s ? HAR : HAL; V3 e = H[b] + (H[b] - H[b - 1]) * 0.33f; const Mx &q = M[b]; handW[s] = {q.r[0] * e.x + q.r[1] * e.y + q.r[2] * e.z + q.t.x, q.r[3] * e.x + q.r[4] * e.y + q.r[5] * e.z + q.t.y, q.r[6] * e.x + q.r[7] * e.y + q.r[8] * e.z + q.t.z}; }
    // ---- colours: lit warm, shaded cool, two clear tones with a soft edge like a comic panel
    const float inv = 1.f / (127.f * (sx * 2 + sy) / 3); headJ = H[HEAD]; if (a.hot) { static Ramp R; static bool made = false; if (!made) { made = true; for (int s = 0; s < NSLOT; s++) ramps(R, s, rgb(255, 250, 236)); } strike(R); } else strike(w.ramp);   // lit up, for the frame it connects
    for (int i = 0; i < w.n; i++) { const Piece &q = pieces[w.piece[i]]; if ((q.use & 1) && (a.gun || a.phone || a.brolly)) continue; if ((q.use & 3) && full >= 0 && full != w.idle && full != C_SIT && full != C_JOGSTOP) continue; put(q, detail, ink, inv); }   // hands empty themselves in an emergency
    if (a.phone) put(pieces[pPhone[w.body]], detail, ink, inv); if (a.gun) put(pieces[a.gun > 1 ? pSmg : pPistol], detail, ink, inv); if (a.brolly) umbrella(a, w.tall, ink);
}
// ---------------------------------------------------------------- dogs: same kit, four legs. Breeds: hound, sausage, fluff, the one with the face
static int pDog[4] = {-2, 0, 0, 0};
V3 dog(int breed, RGB fur, bool patch, float x, float y, float z, float h, float ph, float go, float t, float ink) {
    if (!ok) return {x, y, z}; if (pDog[0] == -2) { static const char *N[4] = {"x_hound.M", "x_sausage.M", "x_fluff.M", "x_frenchie.M"}; for (int i = 0; i < 4; i++) pDog[i] = findPiece(N[i]); }
    const Piece &q = pieces[pDog[breed & 3]]; const float S = 2.2f, cy = cosf(h), sy = sinf(h); static const float LY[4] = {0.36f, 0.17f, 0.30f, 0.26f}, FZ[4] = {0.17f, 0.22f, 0.15f, 0.13f}, BZ[4] = {-0.19f, -0.24f, -0.17f, -0.14f}, HY[4] = {0.52f, 0.30f, 0.44f, 0.40f}, HZ[4] = {0.26f, 0.32f, 0.22f, 0.20f};
    float bob = fabsf(sinf(ph)) * 0.018f * go, sw = 0.62f * go; int b = breed & 3;
    auto put_ = [&](int bone, V3 pv, float yaw, float pitch) { float c = cosf(pitch), s = sinf(pitch), cw = cosf(yaw), sw2 = sinf(yaw); float r[9] = {cw, sw2 * s, sw2 * c, 0, c, -s, -sw2, cw * s, cw * c}; V3 o = {pv.x - (r[0] * pv.x + r[1] * pv.y + r[2] * pv.z), pv.y - (r[3] * pv.x + r[4] * pv.y + r[5] * pv.z) + bob, pv.z - (r[6] * pv.x + r[7] * pv.y + r[8] * pv.z)};
        Mx &m = M[bone]; for (int k = 0; k < 3; k++) { float X = r[k], Y = r[3 + k], Z = r[6 + k]; m.r[k] = (cy * X + sy * Z) * S; m.r[3 + k] = Y * S; m.r[6 + k] = (-sy * X + cy * Z) * S; } m.t = {x + (cy * o.x + sy * o.z) * S, y + o.y * S, z + (-sy * o.x + cy * o.z) * S}; };
    for (int i = 0; i < NB; i++) put_(i, {0, 0, 0}, 0, 0); put_(HEAD, {0, HY[b], HZ[b]}, 0.25f * sinf(t * 0.7f) * (1 - go), 0.10f * sinf(t * 1.9f)); put_(HAL, {0, LY[b] + 0.05f, BZ[b] - 0.04f}, 0.55f * sinf(t * 13), 0);
    put_(UAL, {0.07f, LY[b], FZ[b]}, 0, sinf(ph) * sw); put_(UAR, {-0.07f, LY[b], FZ[b]}, 0, -sinf(ph) * sw); put_(THL, {0.07f, LY[b], BZ[b]}, 0, -sinf(ph) * sw); put_(THR, {-0.07f, LY[b], BZ[b]}, 0, sinf(ph) * sw);
    static Ramp coat[64]; static uint32_t coatKey[64]; uint32_t ck = hash32((uint32_t)fur.r | (uint32_t)fur.g << 8 | (uint32_t)fur.b << 16 | (patch ? 1u << 24 : 0)) | 1u; Ramp &ramp = coat[ck >> 8 & 63];
    if (coatKey[ck >> 8 & 63] != ck) { coatKey[ck >> 8 & 63] = ck; RGB dark = shade(fur, 0.5f); for (int s = 0; s < NSLOT; s++) ramps(ramp, s, s == 1 ? fur : s == 2 ? (patch ? dark : fur) : s == 3 ? dark : s == 6 ? rgb(230, 40, 50) : s == 9 ? rgb(32, 28, 40) : rgb(248, 244, 234)); }
    strike(ramp); put(q, true, ink, 1.f / (127.f * S)); const Mx &m = M[HEAD]; V3 e = {0, HY[b] - 0.05f, HZ[b] - 0.02f}; return {m.r[0] * e.x + m.r[1] * e.y + m.r[2] * e.z + m.t.x, m.r[3] * e.x + m.r[4] * e.y + m.r[5] * e.z + m.t.y, m.r[6] * e.x + m.r[7] * e.y + m.r[8] * e.z + m.t.z};
}
}
