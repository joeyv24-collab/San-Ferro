#include "saddle.h"
#include "game.h"
#include <string.h>
namespace saddle {
static V3 lerp3(V3 a, V3 b, float t) { return a + (b - a) * t; }
struct M3 { V3 a, b, c; };   // three columns
static V3 mul(const M3 &m, V3 v) { return m.a * v.x + m.b * v.y + m.c * v.z; }
static M3 basis(V3 d, V3 pole) { d = norm(d); V3 p = pole - d * dot(pole, d); if (dot(p, p) < 1e-6f) p = cross(d, v3(1, 0, 0)); p = norm(p); return {d, p, cross(d, p)}; }
static Quat quat(const M3 &m) {   // from a turn written out as columns
    const float r[3][3] = {{m.a.x, m.b.x, m.c.x}, {m.a.y, m.b.y, m.c.y}, {m.a.z, m.b.z, m.c.z}}, t = r[0][0] + r[1][1] + r[2][2]; Quat q;
    if (t > 0) { const float s = sqrtf(t + 1) * 2; q = {(r[2][1] - r[1][2]) / s, (r[0][2] - r[2][0]) / s, (r[1][0] - r[0][1]) / s, s / 4}; }
    else if (r[0][0] > r[1][1] && r[0][0] > r[2][2]) { const float s = sqrtf(1 + r[0][0] - r[1][1] - r[2][2]) * 2; q = {s / 4, (r[0][1] + r[1][0]) / s, (r[0][2] + r[2][0]) / s, (r[2][1] - r[1][2]) / s}; }
    else if (r[1][1] > r[2][2]) { const float s = sqrtf(1 + r[1][1] - r[0][0] - r[2][2]) * 2; q = {(r[0][1] + r[1][0]) / s, s / 4, (r[1][2] + r[2][1]) / s, (r[0][2] - r[2][0]) / s}; }
    else { const float s = sqrtf(1 + r[2][2] - r[0][0] - r[1][1]) * 2; q = {(r[0][2] + r[2][0]) / s, (r[1][2] + r[2][1]) / s, s / 4, (r[1][0] - r[0][1]) / s}; }
    return q;
}
static Quat carry(V3 to, V3 pTo, V3 from, V3 pFrom) { const M3 A = basis(to, pTo), B = basis(from, pFrom); auto row = [&](V3 e) { return v3(dot(B.a, e), dot(B.b, e), dot(B.c, e)); }; return quat({mul(A, row(v3(1, 0, 0))), mul(A, row(v3(0, 1, 0))), mul(A, row(v3(0, 0, 1)))}); }   // turns one bone, and the way its joint bends, into another
static Quat yaw(float a) { return {0, sinf(a / 2), 0, cosf(a / 2)}; }
static Quat pitch(float a) { return {sinf(a / 2), 0, 0, cosf(a / 2)}; }
static Quat roll(float a) { return {0, 0, sinf(a / 2), cosf(a / 2)}; }
static Quat part(const Quat &a, const Quat &b, float t) { const float s = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -t : t, r = 1 - t; Quat q = {a.x * r + b.x * s, a.y * r + b.y * s, a.z * r + b.z * s, a.w * r + b.w * s}; const float l = 1 / sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w + 1e-9f); return {q.x * l, q.y * l, q.z * l, q.w * l}; }
static V3 knee(V3 a, V3 &end, float l1, float l2, V3 pole) {   // where the joint in the middle goes. If it won't reach, it goes as far as it goes
    V3 d = end - a; const float D0 = len(d), D = clampf(D0, fabsf(l1 - l2) + 1e-3f, (l1 + l2) * 0.998f); const V3 u = d * (1 / std::max(D0, 1e-4f)); end = a + u * D;
    const float x = (l1 * l1 - l2 * l2 + D * D) / (2 * D), y = sqrtf(std::max(0.f, l1 * l1 - x * x)); V3 p = pole - u * dot(pole, u); p = dot(p, p) > 1e-6f ? norm(p) : norm(cross(u, v3(1, 0, 0))); return a + u * x + p * y;
}
// ---------------------------------------------------------------- how you'd sit on it
struct Fit { V3 hip, hand, foot; float pel, chest, head, knee; V3 up, behind, peg; };   // hand and foot: the left one. up: off the seat. behind, peg: for two
static const Fit FIT[5] = {
    {{0, 1.06f, -0.20f}, {0.25f, 1.05f, 0.48f}, {0.14f, 0.34f, -0.06f}, 0.42f, 0.66f, 0.10f, 0.05f, {0, 1.16f, -0.02f}, {0, 1.1f, -0.5f}, {0.1f, 0.4f, -0.5f}},
    {{0, 0.96f, -0.26f}, {0.29f, 1.09f, 0.40f}, {0.10f, 0.40f, 0.20f}, 0.02f, 0.10f, 0.06f, 0.16f, {0, 0.98f, -0.26f}, {0, 0.98f, -0.60f}, {0.19f, 0.42f, -0.16f}},
    {{0, 1.00f, -0.34f}, {0.30f, 0.97f, 0.39f}, {0.20f, 0.52f, -0.42f}, 0.52f, 0.86f, 0.16f, 0.34f, {0, 1.02f, -0.34f}, {0, 1.09f, -0.72f}, {0.19f, 0.62f, -0.62f}},
    {{0, 0.80f, -0.28f}, {0.385f, 1.40f, 0.18f}, {0.22f, 0.44f, 0.54f}, -0.12f, -0.16f, -0.02f, 0.50f, {0, 0.82f, -0.28f}, {0, 0.93f, -0.68f}, {0.21f, 0.50f, -0.40f}},
    {{0, 1.12f, -0.20f}, {0.36f, 1.18f, 0.36f}, {0.17f, 0.50f, -0.04f}, 0.16f, 0.34f, 0.10f, 0.40f, {0, 1.34f, -0.30f}, {0, 1.12f, -0.56f}, {0.18f, 0.58f, -0.46f}}};
static Want afloat(const Car &c, int n, float t) {   // in a boat, or on one of those things
    Want w; const float v = fabsf(carSpeed(c)), fast = clampf((v - 6) / 20, 0, 1), hum = fast * (0.012f * sinf(t * 23) + 0.008f * sinf(t * 37)); auto both = [](V3 *o, float x, float half, float y, float z) { for (int s = 0; s < 2; s++) o[s] = {x + (s ? -half : half), y, z}; }; w.look = clampf(c.steerVis * 1.2f, -0.7f, 0.7f);
    if (c.type == CAR_JETSKI) { const float up = fast * 0.13f; w.hip = {-c.lean * 0.16f, 0.86f + up + hum, -0.22f}; w.pel = 0.20f + 0.14f * fast; w.chest = 0.44f + 0.20f * fast; w.head = 0.06f + 0.10f * fast; w.sway = -c.lean * 0.30f; w.knee = 0.42f; both(w.hand, 0, 0.31f, 1.05f, 0.19f); both(w.foot, 0, 0.35f, 0.45f, -0.08f); w.elbow = {1.f, -0.1f, -0.35f};
        if (n) { const V3 m_ = w.hip; w.hip = {m_.x * 0.7f, 0.93f + hum, -0.66f}; w.pel = 0.08f; w.chest = 0.26f + 0.12f * fast; w.head = 0.04f; w.look = 0.35f * sinf(t * 0.5f + c.id); both(w.hand, m_.x, 0.08f, m_.y + 0.20f, m_.z + 0.15f); both(w.foot, 0, 0.35f, 0.44f, -0.50f); w.elbow = {1.f, -0.5f, 0.1f}; } return w; }
    w.sway = c.roll * 0.5f; w.knee = 0.10f; if (n < 2) { const float x = n ? 0.46f : -0.46f; w.hip = {x, 0.72f + hum, -0.44f}; w.pel = -0.10f; w.chest = -0.04f + 0.06f * fast; both(w.foot, x, 0.13f, 0.38f, 0.16f); w.toe[0] = w.toe[1] = -0.15f; w.elbow = {0.7f, -0.8f, -0.1f};
        if (!n) { both(w.hand, x, 0.155f, 0.96f, 0.16f); const float a = c.steerVis * 1.6f; for (int s = 0; s < 2; s++) { const float o = s ? -0.155f : 0.155f; w.hand[s] = {x + o * cosf(a), 0.96f, 0.16f - o * sinf(a)}; } }
        else { w.look = 0.5f * sinf(t * 0.37f + c.id) * (1 - fast * 0.6f); w.hand[0] = {x + 0.34f, 0.84f, 0.04f}; w.hand[1] = {x - 0.16f, 0.74f, 0.02f}; } }
    else { w.hip = {0, 0.74f + hum, -2.14f}; w.pel = -0.20f; w.chest = -0.16f; w.head = 0.06f; w.look = 0.6f * sinf(t * 0.31f + c.id); both(w.foot, 0, 0.17f, 0.38f, -1.52f); both(w.hand, 0, 0.56f, 1.00f, -2.36f); w.elbow = {0.9f, -0.3f, -0.4f}; }   // the back seat's all hers
    return w;
}
Want seat(const Car &c, int n, float t) {
    if (isBoat(c.type)) return afloat(c, n, t); const bool behind = n > 0;
    const int k = c.type - CAR_NOBRAKES; const Fit &f = FIT[k]; Want w; const float v = fabsf(carSpeed(c)), fast = clampf((v - 14) / 22, 0, 1), up = std::max(clampf(c.wheelie / 0.5f, 0, 1), c.air ? 1.f : 0.f), hum = clampf(v / 12, 0, 1) * 0.004f * sinf(t * 41);
    w.hip = lerp3(f.hip, f.up, k == 4 || k == 0 ? up * (k ? 1.f : 0.8f) : 0); w.hip.y += hum; w.pel = f.pel; w.chest = f.chest; w.head = f.head; w.knee = f.knee; w.sway = -c.lean * (k == 2 ? -0.10f : k == 4 ? 0.34f : 0.16f); w.look = clampf(c.steerVis * 1.1f, -0.7f, 0.7f);
    if (k == 2) { w.chest += 0.16f * fast; w.pel += 0.06f * fast; w.head += 0.10f * fast; w.hip.x += -c.lean * 0.10f; }   // tucked in behind the screen, and off the inside of it in a corner
    if (k == 1 || k == 3) w.chest += 0.10f * fast; if (k == 0) { const float push = clampf(c.eng, 0, 1) * clampf(v / 6, 0, 1); w.hip.x += 0.020f * sinf(c.crank) * (1 + push); w.sway += 0.05f * sinf(c.crank) * (1 + push); }
    w.chest -= up * (k == 3 ? 0.10f : 0.24f); w.head += up * 0.10f; w.hip.z -= up * 0.05f;   // leaning back to hold it there
    w.pel -= c.foot * 0.10f * (k == 2 ? 1 : 0); w.chest -= c.foot * (k == 2 ? 0.34f : k == 0 ? 0.20f : 0.04f); w.head -= c.foot * (k == 2 ? 0.10f : 0);   // sat up at the lights
    const M4 F = bikeFront(c); for (int s = 0; s < 2; s++) { const float o = s ? -1.f : 1.f; w.hand[s] = m4xform(F, {f.hand.x * o, f.hand.y, f.hand.z}); w.foot[s] = {f.foot.x * o, f.foot.y, f.foot.z}; w.toe[s] = k == 2 ? 0.30f : k == 3 ? -0.55f : 0.05f;
        if (k == 0) { const float a = c.crank; w.foot[s] = {o * 0.14f, 0.30f + cosf(a) * 0.17f * o + 0.065f, -0.06f + sinf(a) * 0.17f * o - 0.03f}; w.toe[s] = 0.18f - 0.16f * cosf(a) * o; } }
    if (c.foot > 0) { const float e = smooth(c.foot); w.foot[0] = lerp3(w.foot[0], v3(0.34f, 0.075f, f.hip.z + 0.16f), e); w.toe[0] *= 1 - e; }   // one down at the lights
    if (behind) {   // and somebody holding on round her middle
        const V3 m = w.hip; w.hip = f.behind; w.hip.y += hum; w.pel = k == 2 ? 0.30f : 0.04f; w.chest = k == 2 ? 0.52f : 0.14f + 0.10f * fast; w.head = k == 2 ? 0.10f : 0.02f; w.sway *= 0.8f; w.look = 0.35f * sinf(t * 0.5f + c.id); w.knee = 0.42f;
        for (int s = 0; s < 2; s++) { const float o = s ? -1.f : 1.f; w.hand[s] = {o * 0.07f, m.y + 0.17f + (k == 2 ? 0.06f : 0), m.z + 0.13f + (k == 2 ? 0.12f : 0)}; w.foot[s] = {f.peg.x * o, f.peg.y, f.peg.z}; w.toe[s] = 0.1f; } w.elbow = {1.f, -0.5f, 0.1f};
    } else if (k == 4) w.elbow = {1.f, 0.35f, -0.35f}; else if (k == 2) w.elbow = {0.9f, -0.7f, -0.2f}; else if (k == 3) w.elbow = {0.7f, -0.8f, -0.1f};
    return w;
}
void aim(Want &w, V3 dir, float k) {
    if (k <= 0) return; const float a = atan2f(dir.x, dir.z); w.twist = clampf(a, -1.25f, 1.25f) * 0.62f * k; w.chest *= 1 - 0.45f * k; w.look *= 1 - k; const V3 sh = w.hip + v3(-0.16f, 0.46f, 0.10f); w.hand[1] = lerp3(w.hand[1], sh + norm(v3(dir.x, 0.04f, dir.z)) * 0.60f, smooth(k));
}
// ---------------------------------------------------------------- and where that puts everything. Both kinds of body come down to the same few joints
struct Limbs { V3 spine, chest, head, hip[2], knee[2], foot[2], arm[2], elbow[2], hand[2], collar[2]; };   // at rest
struct Solved { V3 root; Quat pel, chest, head, thigh[2], shin[2], foot[2], collar[2], arm[2], fore[2]; };
static Solved solve(const Limbs &b, const Want &w, float k, const V3 *mid, int nMid) {   // mid: the joints up the back between hips and chest
    Solved o; o.pel = qmul(roll(w.sway * 0.4f), pitch(w.pel)); o.chest = qmul(roll(w.sway), qmul(yaw(w.twist), pitch(w.chest))); o.head = qmul(yaw(w.look + w.twist * 0.6f), pitch(w.head)); const V3 hips = (b.hip[0] + b.hip[1]) * 0.5f; o.root = w.hip * k - qrot(o.pel, hips - b.spine);
    V3 at = o.root, was = b.spine; Quat q = o.pel; for (int i = 0; i < nMid; i++) { at = at + qrot(q, mid[i] - was); was = mid[i]; q = i + 1 == nMid ? o.chest : part(o.pel, o.chest, nMid == 1 ? 1 : i == 0 ? 0.33f : 0.7f); } const V3 chestAt = at + qrot(q, b.chest - was);
    for (int s = 0; s < 2; s++) { const float x = s ? -1.f : 1.f;
        const V3 h = o.root + qrot(o.pel, b.hip[s] - b.spine); V3 f = w.foot[s] * k; const V3 pole = norm(v3(x * w.knee, 0.25f, 1)), n = knee(h, f, len(b.knee[s] - b.hip[s]), len(b.foot[s] - b.knee[s]), pole);
        o.thigh[s] = carry(n - h, pole, b.knee[s] - b.hip[s], v3(0, 0, 1)); o.shin[s] = carry(f - n, pole, b.foot[s] - b.knee[s], v3(0, 0, 1)); o.foot[s] = qmul(yaw(x * 0.16f), pitch(w.toe[s]));
        o.collar[s] = o.chest; const V3 a = chestAt + qrot(o.chest, b.arm[s] - b.chest); V3 e = w.hand[s] * k; const V3 ep = qrot(o.chest, norm(v3(x * w.elbow.x, w.elbow.y, w.elbow.z))), m = knee(a, e, len(b.elbow[s] - b.arm[s]), len(b.hand[s] - b.elbow[s]), ep);
        o.arm[s] = carry(m - a, ep, b.elbow[s] - b.arm[s], v3(0, 0, -1)); o.fore[s] = carry(e - m, ep, b.hand[s] - b.elbow[s], v3(0, 0, -1)); }
    return o;
}
void pose(const Model &M, BonePose &out, const Want &w, float k) {
    struct Map { const Model *m = 0; size_t n = 0; Limbs b; V3 mid[3]; uint8_t what[MAXBONES]; }; static Map maps[4]; static int nMap = 0; Map *q = 0; for (int i = 0; i < nMap; i++) if (maps[i].m == &M && maps[i].n == M.bones.size()) q = &maps[i];
    if (!q) { q = &maps[nMap < 4 ? nMap++ : 3]; q->m = &M; q->n = M.bones.size(); auto H = [&](const char *n) { const int i = M.bone(n); return i < 0 ? V3{0, 0, 0} : M.bones[i].head; }; Limbs &b = q->b; b.spine = H("spine"); b.chest = H("spine.003"); b.head = H("spine.006"); q->mid[0] = H("spine.001"); q->mid[1] = H("spine.002"); q->mid[2] = H("spine.003");
        for (int s = 0; s < 2; s++) { char n[20]; const char c = s ? 'R' : 'L'; auto J = [&](const char *t) { snprintf(n, sizeof n, "%s%c", t, c); return H(n); }; b.hip[s] = J("thigh."); b.knee[s] = J("shin."); b.foot[s] = J("foot."); b.collar[s] = J("shoulder."); b.arm[s] = J("upper_arm."); b.elbow[s] = J("forearm."); b.hand[s] = J("hand."); }
        for (size_t i = 0; i < M.bones.size(); i++) {   // 0 whatever its parent's doing, then hips, lower back, upper back, chest, two of neck, head, and eight for the left and eight for the right
            const char *n = M.bones[i].name; auto is = [&](const char *t) { return !strncmp(n, t, strlen(t)); }; uint8_t v = 0; const int r = is("spine") || is("pelvis") ? 0 : strstr(n, ".R") ? 8 : 0;
            if (!strcmp(n, "spine") || is("pelvis")) v = 1; else if (is("spine.001")) v = 2; else if (is("spine.002")) v = 3; else if (is("spine.003")) v = 4; else if (is("spine.004")) v = 5; else if (is("spine.005")) v = 6; else if (is("spine.006")) v = 7;
            else if (is("thigh")) v = 8 + r; else if (is("shin")) v = 9 + r; else if (is("foot") || is("toe")) v = 10 + r; else if (is("shoulder")) v = 11 + r; else if (is("upper_arm")) v = 12 + r; else if (is("forearm") || is("hand")) v = 13 + r; q->what[i] = v; } }
    const Solved s = solve(q->b, w, k, q->mid, 3); const int nb = (int)M.bones.size(); for (int i = 0; i < nb; i++) { out.o[i] = {0, 0, 0}; const int v = q->what[i], e = v >= 16, j = e ? v - 8 : v;
        out.q[i] = v == 1 ? s.pel : v == 2 ? part(s.pel, s.chest, 0.33f) : v == 3 ? part(s.pel, s.chest, 0.7f) : v == 4 ? s.chest : v == 5 ? part(s.chest, s.head, 0.4f) : v == 6 ? part(s.chest, s.head, 0.7f) : v == 7 ? s.head : j == 8 ? s.thigh[e] : j == 9 ? s.shin[e] : j == 10 ? s.foot[e] : j == 11 ? s.collar[e] : j == 12 ? s.arm[e] : j == 13 ? s.fore[e] : M.bones[i].parent >= 0 ? out.q[M.bones[i].parent] : Quat{0, 0, 0, 1}; }
    out.o[0] = s.root - M.bones[0].head;
}
void pose(cast::Pose &out, int body, const Want &w, float k) {
    using namespace cast; const V3 *J = joints(body); Limbs b; b.spine = J[HIPS]; b.chest = J[CHEST]; b.head = J[HEAD]; static const int L[2][6] = {{THL, SHL, FTL, UAL, FAL, HAL}, {THR, SHR, FTR, UAR, FAR_, HAR}}; for (int s = 0; s < 2; s++) { b.hip[s] = J[L[s][0]]; b.knee[s] = J[L[s][1]]; b.foot[s] = J[L[s][2]]; b.arm[s] = J[L[s][3]]; b.elbow[s] = J[L[s][4]]; b.hand[s] = J[L[s][5]]; b.collar[s] = b.arm[s]; }
    const Solved s = solve(b, w, k, &b.chest, 1); for (int i = 0; i < NB; i++) out.o[i] = {0, 0, 0}; out.o[HIPS] = s.root - J[HIPS]; out.q[HIPS] = s.pel; out.q[CHEST] = s.chest; out.q[HEAD] = s.head; for (int i = 0; i < 2; i++) { out.q[L[i][0]] = s.thigh[i]; out.q[L[i][1]] = s.shin[i]; out.q[L[i][2]] = s.foot[i]; out.q[L[i][3]] = s.arm[i]; out.q[L[i][4]] = out.q[L[i][5]] = s.fore[i]; }
}
}
