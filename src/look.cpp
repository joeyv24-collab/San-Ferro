// The camera's eye for a good view. Next to a landmark you can hold D-PAD LEFT, and the camera pulls out and slides over until the whole thing is
// in frame, tipping down a little to show it off. Let go and it's back behind you. It never does it by itself: you've got things to do.
#include "game.h"
#include "act.h"
#include "citymap.h"
#include "town.h"
#include "world.h"
namespace look {
static const float REACH = 96;
struct Frame { float x, z, hw, hd, top; bool fromBoxes; };   // top: height above the ground at the middle
static std::vector<Frame> F; static bool ready_ = false;
static float pitch_ = CAM_PITCH, sx, sz, tick; static int cur = -1; static bool wanted = false; static int near_ = -1; static float shownT = 0;
void want(bool on) { if (on != wanted) { wanted = on; tick = 0; } }
static float tH, tP = CAM_PITCH, tX, tZ, tW;   // what it's easing towards
static void setup() {
    ready_ = true;
    F = {{3361, 1238, 13, 22, 58, false}, {3413, 1684, 40, 40, 16, false}, {2952, 634, 15, 10, 30, false}, {2590, 212, 44, 24, 24, false}, {330, 2164, 11, 11, 24, false}, {1564, 2136, 30, 10, 17, false},
         {760, 2160, 34, 22, 4, false}, {1360, 2146, 20, 20, 12, false}, {1290, 2146, 14, 14, 18, false}, {1096, 2130, 40, 26, 5, false}, {206, 1716, 19, 11, 17, false}, {1420, 26, 12, 9, 16, false}, {4160, 1210, 26, 18, 20, false}, {1112, 3856, 34, 26, 40, false}};
    for (auto &s : town::sites()) if (s.hw >= 8 && s.kind != town::RAINBOW) { bool turn = s.dir > 1; F.push_back({s.x, s.z, (turn ? s.hd : s.hw) * (s.big ? 0.8f : 0.92f), (turn ? s.hw : s.hd) * (s.big ? 0.8f : 0.92f), 8, true}); }
}
// does everything fit on the screen from here? the landmark's corners, and you
static bool fits(const Frame &f, float yaw, float pitch, float H, float ax, float ay, float az) {
    float cp = cosf(pitch), sp = sinf(pitch), sy = sinf(yaw), cy = cosf(yaw), back = H / tanf(pitch); V3 e = {ax - sy * back, ay + H, az - cy * back}, fw = {sy * cp, -sp, cy * cp}, up = {sy * sp, cp, cy * sp}, rt = {-cy, 0, sy};
    float gy = world::height(f.x, f.z);
    auto in = [&](V3 p, float mx, float my, float mt) { V3 d = p - e; float w = dot(d, fw); if (w < 2) return false; float u = dot(d, rt) / (w * 0.6076f), v = dot(d, up) / (w * 0.3443f); return fabsf(u) < mx && v < mt && v > -my; };
    for (int i = 0; i < 8; i++) if (!in({f.x + (i & 1 ? f.hw : -f.hw), gy + (i & 4 ? f.top : 0), f.z + (i & 2 ? f.hd : -f.hd)}, 1.02f, 1.02f, 0.99f)) return false;
    return in({P.x, P.y + 1, P.z}, 0.86f, 0.8f, 0.8f);
}
// how far it may tip at this height: past about a hundred metres of city there's nothing to gain and a lot to draw
static float tipAt(float H, float want) { return std::min(CAM_PITCH, std::max(want, 0.3316f + atanf(H / REACH))); }
static float dist(const Frame &f) { float dx = std::max(0.f, fabsf(P.x - f.x) - f.hw), dz = std::max(0.f, fabsf(P.z - f.z) - f.hd); return sqrtf(dx * dx + dz * dz); }
// Is there a tower between the camera and you? Points down the line of sight, from the lens to a little above your head
static bool clear(float yaw, float pitch, float H, float ax, float az) {
    const float back = H / tanf(pitch), ex = ax - sinf(yaw) * back, ez = az - cosf(yaw) * back;
    for (int i = 0; i < 7; i++) { const float t = i * 0.13f, x = lerpf(ex, P.x, t), z = lerpf(ez, P.z, t), y = P.y + H * (1 - t); if (world::tallestNear(x, z, i ? 1.6f : 2.6f) > y - (i ? 0.5f : 2.5f)) return false; }
    return true;
}
static void think(float yaw, float baseH, bool car, float speed, bool calm, float ax, float az) {
    tH = baseH; tP = CAM_PITCH; tX = tZ = 0; tW = 0; int best = -1; float bw = 0; (void)speed; (void)car;
    if (calm) for (size_t i = 0; i < F.size(); i++) {
        Frame &f = F[i]; if (fabsf(f.x - P.x) > 130 || fabsf(f.z - P.z) > 130) continue; float d = dist(f), reach = 18 + f.top * 0.4f + std::min(f.hw, f.hd) * 0.3f, w = clampf((reach - d) / (reach * 0.32f), 0, 1);
        if ((int)i == cur) w = std::min(1.f, w * 1.25f); if (w > bw) { bw = w; best = (int)i; }
    }
    {   // among the towers: stay low, and lean further over the top of you rather than fly up to the roofs
        bool ok = false; for (float H = baseH; H < baseH * 1.75f && !ok; H *= 1.18f) for (float p = CAM_PITCH; p < 1.47f; p += 0.055f) if (clear(yaw, p, H, ax, az)) { tH = H; tP = p; ok = true; break; }
        if (!ok) { tH = baseH * 1.5f; tP = 1.47f; } tW = tH > baseH ? 1 : 0;
    }
    cur = best; if (best != near_) { near_ = best; shownT = 0; }
    if (best >= 0 && wanted) { bw = 1;
        Frame &f = F[best]; if (f.fromBoxes) f.top = clampf(world::tallestNear(f.x, f.z, std::max(3.f, std::min(f.hw, f.hd) * 0.6f)) - world::height(f.x, f.z), 5, 70);
        float dx = f.x - P.x, dz = f.z - P.z, ahead = dx * sinf(yaw) + dz * cosf(yaw), l = sqrtf(dx * dx + dz * dz) + 0.01f, k = std::min(0.62f, 26.f / l), pp = ahead > 0 ? clampf(1.0f - f.top * 0.0065f, 0.76f, 0.93f) : CAM_PITCH, most = f.top > 22 ? 72.f : 63.f, H = std::max(26.f, baseH * 0.9f);
        for (; H < most; H += 3) if (fits(f, yaw, tipAt(H, pp), H, P.x + dx * k, P.y, P.z + dz * k)) break;
        tW = bw; tH = lerpf(baseH, H, bw); tP = lerpf(CAM_PITCH, tipAt(std::max(tH, baseH), pp), bw); if (baseH > tH) tH = baseH; tX = dx * k * bw; tZ = dz * k * bw;
    }
}
void update(float dt, float yaw, float &wantH, bool car, float speed, bool calm, float ax, float az) {
    if (!ready_) setup();
    tick -= dt; if (tick <= 0) { tick = 0.12f; think(yaw, wantH, car, speed, calm, ax, az); }
    if (near_ >= 0 && speed < 3) shownT += dt; float k = clampf((wanted ? 3.f : 4.f) * dt, 0, 1); pitch_ = lerpf(pitch_, tP, k); sx = lerpf(sx, tX, k); sz = lerpf(sz, tZ, k); if (tW > 0) wantH = std::max(wantH, tH);
}
const char *prompt() {   // only while you're standing about next to one, and only for a few seconds
    static char b[72]; if (near_ < 0 || wanted || shownT > 6 || shownT < 0.4f || police::stars() > 0 || pit::on() || story::active()) return 0; const Frame &f = F[near_]; const char *n = 0; float bd = 90 * 90;
    for (auto &t : town::sites()) { float q = (t.x - f.x) * (t.x - f.x) + (t.z - f.z) * (t.z - f.z); if (q < 16) { n = t.name; bd = 0; } }
    if (!n) for (int i = 0; i < city::NSIGHTS; i++) { float dx = city::sights[i].x - f.x, dz = city::sights[i].z - f.z, q = dx * dx + dz * dz; if (q < bd) { bd = q; n = city::sights[i].name; } }
    snprintf(b, sizeof b, "HOLD DPAD LEFT: SEE %s", n ? n : "THE SIGHT"); return b;
}
float pitch() { return pitch_; } float shiftX() { return sx; } float shiftZ() { return sz; }
void snap() { tick = 0; pitch_ = tP; sx = tX; sz = tZ; }
}
