// San Ferro cable cars: maroon-and-cream cars clanking round fixed loops in the middle of the street, pausing
// at stops. Hop on (triangle) anywhere they're slow enough - even mid-chase: you get your breath back, patch
// up, and if no cop has eyes on you for a while the heat starts to drop. Triangle again to jump off.
#include "act.h"
#include "mapicons.h"
#include "citymap.h"
#include "audio.h"
#include "home.h"
#include "cast.h"
#include <stdlib.h>
#include <algorithm>

namespace cable {
using act::dist;
struct Route { std::vector<V3> pts; std::vector<float> acc; float len; std::vector<float> stops; SpatialMesh rails; bool built = false; const char *name; };
struct Tram { int route; float s, dwell; uint32_t id; int nextStop; float blockT = 0; };
static std::vector<Route> routes;
static std::vector<Tram> trams;
static float movedX = 0, movedZ = 0; static int ridingIdx = -1; static float rideSide = 1; static float unseenT = 0, distractCool = 0;
static const float SPEED = 8.5f, DWELL = 5.f, SITY = 0.62f;

static bool roadLine(float x0, float z0, float x1, float z1) {
    int n = (int)(dist(x0, z0, x1, z1) / 6);
    for (int i = 0; i <= n; i++) { float t = i / (float)std::max(1, n); uint8_t c = world::cellAt(x0 + (x1 - x0) * t, z0 + (z1 - z0) * t); if (c != world::C_ROAD) return false; }
    return true;
}
static void pointAt(const Route &r, float s, float &x, float &z, float &h) {
    s = fmodf(s, r.len); if (s < 0) s += r.len;
    size_t i = 0; while (i + 1 < r.acc.size() && r.acc[i + 1] <= s) i++;
    const V3 &a = r.pts[i], &b = r.pts[(i + 1) % r.pts.size()];
    float seg = r.acc[i + 1] - r.acc[i], t = seg > 0 ? (s - r.acc[i]) / seg : 0;
    x = a.x + (b.x - a.x) * t; z = a.z + (b.z - a.z) * t; h = atan2f(b.x - a.x, b.z - a.z);
}
static bool tryRoute(int ix, int iz, int w, int hgt, const char *name) {
    float x0 = ix * 96 + 8.f, z0 = iz * 96 + 8.f, x1 = (ix + w) * 96 + 8.f, z1 = (iz + hgt) * 96 + 8.f;
    if (!roadLine(x0, z0, x1, z0) || !roadLine(x1, z0, x1, z1) || !roadLine(x1, z1, x0, z1) || !roadLine(x0, z1, x0, z0)) return false;
    for (auto &r : routes) for (auto &p : r.pts) if (p.x > x0 - 100 && p.x < x1 + 100 && p.z > z0 - 100 && p.z < z1 + 100) return false;   // keep loops apart
    Route r; r.name = name;
    // round the corners a little so the cars turn instead of snapping
    V3 c[4] = {{x0, 0, z0}, {x1, 0, z0}, {x1, 0, z1}, {x0, 0, z1}};
    for (int k = 0; k < 4; k++) {
        V3 p = c[k], prev = c[(k + 3) % 4], next = c[(k + 1) % 4];
        float ax = prev.x - p.x, az = prev.z - p.z, al = sqrtf(ax * ax + az * az), bx = next.x - p.x, bz = next.z - p.z, bl = sqrtf(bx * bx + bz * bz);
        for (int j = 0; j <= 4; j++) {
            float t = j / 4.f, u = 1 - t;   // quadratic bezier from 6 m before the corner to 6 m after
            float sx = p.x + ax / al * 6, sz = p.z + az / al * 6, ex = p.x + bx / bl * 6, ez = p.z + bz / bl * 6;
            r.pts.push_back({u * u * sx + 2 * u * t * p.x + t * t * ex, 0, u * u * sz + 2 * u * t * p.z + t * t * ez});
        }
    }
    r.acc.push_back(0);
    for (size_t i = 0; i < r.pts.size(); i++) { const V3 &a = r.pts[i], &b = r.pts[(i + 1) % r.pts.size()]; r.acc.push_back(r.acc.back() + dist(a.x, a.z, b.x, b.z)); }
    r.len = r.acc.back();
    for (float s = 40; s < r.len - 20; s += 150) r.stops.push_back(s);   // a stop roughly every block and a half
    routes.push_back(r);
    return true;
}
void init() {
    static const struct { float x, z; const char *n; } SEEDS[] = {{2790, 1200, "HOWELL + LANTERN LINE"}, {2300, 1300, "HIDE HILL LINE"}, {700, 2700, "BEACH LINE"}};
    for (auto &sd : SEEDS) {
        int bx = (int)floorf((sd.x - 8) / 96.f + 0.5f), bz = (int)floorf((sd.z - 8) / 96.f + 0.5f);
        bool done = false;
        for (int rr = 0; rr < 9 && !done; rr++)
            for (int dx = -rr; dx <= rr && !done; dx++) for (int dz = -rr; dz <= rr && !done; dz++)
                for (int w = 4; w >= 2 && !done; w--) for (int h = 3; h >= 2 && !done; h--) done = tryRoute(bx + dx, bz + dz, w, h, sd.n);
    }
    for (int r = 0; r < (int)routes.size(); r++) for (int k = 0; k < 2; k++) {
        Tram t; t.route = r; t.s = routes[r].len * k / 2 + 1; t.dwell = 0; t.nextStop = 0; t.id = 0;
        while (t.nextStop < (int)routes[r].stops.size() && routes[r].stops[t.nextStop] < t.s) t.nextStop++;
        trams.push_back(t);
    }
}
static Car *carOf(Tram &t) {
    Car *c = t.id ? carById(t.id) : 0;
    if (!c) {
        Car n; n.type = CAR_TRAM; n.ai = AI_CABLE; n.hasDriver = true; n.color = 0; n.health = 1000;
        pointAt(routes[t.route], t.s, n.x, n.z, n.h); n.y = world::height(n.x, n.z);
        t.id = cars[addCar(n)].id; c = carById(t.id);
    }
    return c;
}
void update(float dt) {
    if (distractCool > 0) distractCool -= dt;
    for (auto &t : trams) {
        Route &r = routes[t.route];
        float sp = SPEED;
        if (t.dwell > 0) { t.dwell -= dt; sp = 0; }
        else {
            float stopS = t.nextStop < (int)r.stops.size() ? r.stops[t.nextStop] : r.stops[0];
            if (t.nextStop == 0 && t.s > r.stops.back()) stopS = r.len + r.stops[0];   // the next stop is past the loop seam
            float d = stopS - t.s;
            if (d < 14) sp = std::max(1.5f, SPEED * d / 14);
            if (d < 0.5f) { t.dwell = DWELL; t.nextStop++; if (t.nextStop >= (int)r.stops.size()) t.nextStop = 0; sp = 0; if (Car *q = carOf(t)) audio::bell(q->x, q->z); }
        }
        // a car blocking the rails ahead: wait for it (and ring the bell, CTW-style, by honking)
        Car *c = carOf(t);
        float fx = sinf(c->h), fz = cosf(c->h);
        bool blocked = false;
        for (auto &o : cars) {
            if (&o == c || o.type == CAR_TRAM || o.air) continue;
            float dx = o.x - c->x, dz = o.z - c->z, a = dx * fx + dz * fz, sd = dx * fz - dz * fx;
            if (a > 4 && a < CAR_TYPES[CAR_TRAM].len / 2 + 5 && fabsf(sd) < 2.5f) {
                blocked = true;
                if (t.blockT > 2.5f) {   // lost patience: the cable doesn't stop - shove it off the rails
                    float push = sd >= 0 ? 1.f : -1.f;
                    o.vx += (fz * push * 6 + fx * 2) * dt * 10; o.vz += (-fx * push * 6 + fz * 2) * dt * 10;
                } else sp = std::min(sp, 0.f);
            }
        }
        t.blockT = blocked && t.dwell <= 0 ? t.blockT + dt : 0;
        float olds = t.s;
        t.s += sp * dt;
        if (t.s >= r.len) t.s -= r.len;
        (void)olds;
        float x, z, h; pointAt(r, t.s, x, z, h);
        c->vx = (x - c->x) / std::max(dt, 1e-4f); c->vz = (z - c->z) / std::max(dt, 1e-4f);
        if (dt > 0 && (c->vx * c->vx + c->vz * c->vz) > 40 * 40) { c->vx = c->vz = 0; }
        if (ridingIdx >= 0 && &t == &trams[ridingIdx]) { movedX = x - c->x; movedZ = z - c->z; }
        c->x = x; c->z = z;
        c->h = wrapAngle(c->h + wrapAngle(h - c->h) * clampf(6 * dt, 0, 1));
        float yf = world::height(x + sinf(c->h) * 4, z + cosf(c->h) * 4), yb = world::height(x - sinf(c->h) * 4, z - cosf(c->h) * 4);
        c->y = (yf + yb) / 2; c->pitch = -atanf((yf - yb) / 8); c->roll = 0;
        c->health = 1000; c->wrecked = false; c->burnT = 0; c->hasDriver = true; c->ai = AI_CABLE; c->lights = minutes < 7 * 60 || minutes > 19 * 60;
    }
}
bool riding() { return ridingIdx >= 0; } float boardSide() { return rideSide; }
// Where everybody hangs on: you on the board you boarded from, at the back; the first of the girls up front on the same side, the next across from you.
bool spot(int n, float &x, float &y, float &z, float &h, float &side) {
    if (ridingIdx < 0) return false; Car *c = carById(trams[ridingIdx].id); if (!c) return false; const float L = CAR_TYPES[CAR_TRAM].len / 2, W = CAR_TYPES[CAR_TRAM].wid / 2; side = n == 2 ? -rideSide : rideSide; const float pole = (L * 0.28f + L) / 2 + 0.25f, lz = n == 1 ? pole - 0.42f : -pole - 0.42f, lx = side * (W + 0.27f);   // stood behind the pole, holding it
    const float rx = cosf(c->h), rz = -sinf(c->h), fx = sinf(c->h), fz = cosf(c->h); x = c->x + rx * lx + fx * lz; z = c->z + rz * lx + fz * lz; y = c->y + 0.47f - sinf(c->pitch) * lz; h = wrapAngle(c->h + side * 0.42f); return true;
}
void moved(float &dx, float &dz) { dx = movedX; dz = movedZ; }
bool alongside(float x, float z, float r) { if (ridingIdx < 0) return false; Car *c = carById(trams[ridingIdx].id); if (!c) return false; const float fx = sinf(c->h), fz = cosf(c->h), dx = x - c->x, dz = z - c->z, half = CAR_TYPES[CAR_TRAM].len / 2, a = clampf(dx * fx + dz * fz, -half, half); return dist(x, z, c->x + fx * a, c->z + fz * a) < CAR_TYPES[CAR_TRAM].wid / 2 + r; }
static int nearTram(float r) {
    for (size_t i = 0; i < trams.size(); i++) {
        Car *c = carById(trams[i].id); if (!c || sqrtf(c->vx * c->vx + c->vz * c->vz) > 9.5f) continue;
        // distance to the car's long axis, not its centre: it's a long one
        float fx = sinf(c->h), fz = cosf(c->h), dx = P.x - c->x, dz = P.z - c->z;
        const float half = CAR_TYPES[CAR_TRAM].len / 2, a = clampf(dx * fx + dz * fz, -half, half);
        if (dist(P.x, P.z, c->x + fx * a, c->z + fz * a) < r) return (int)i;
    }
    return -1;
}
bool tryBoard() {
    if (ridingIdx >= 0) return false;
    int i = nearTram(4.f); if (i < 0) return false;
    ridingIdx = i; unseenT = 0;
    if (Car *c = carById(trams[i].id)) {   // hang off whichever side you boarded from
        float rx = cosf(c->h), rz = -sinf(c->h);
        rideSide = (P.x - c->x) * rx + (P.z - c->z) * rz >= 0 ? 1.f : -1.f;
    }
    showPopup(police::stars() ? "HOPPED ON - STAY LOW" : "ALL ABOARD - TRIANGLE TO HOP OFF");
    P.speed = 0; P.walkW = 0;
    return true;
}
void ride(const Input &in, float dt) {
    Tram &t = trams[ridingIdx];
    Car *c = carById(t.id);
    if (!c) { ridingIdx = -1; P.pose = -1; P.y = world::height(P.x, P.z); return; }
    float hx, sd; spot(0, P.x, P.y, P.z, hx, sd); const float rx = cosf(c->h), rz = -sinf(c->h); static float rideT = 0; rideT += dt;
    float aim = cine::on() ? 0 : sqrtf(in.rx * in.rx + in.ry * in.ry);
    float cy = cameraYaw(), cfx = sinf(cy), cfz = cosf(cy), crx = -cosf(cy), crz = sinf(cy);
    if (aim > 0.5f) {   // shoot from the platform
        float ah = atan2f(crx * in.rx - cfx * in.ry, crz * in.rx - cfz * in.ry);
        P.h = ah; P.aimT = 0.3f; P.pose = -1;
        int w = weapons::inv.cur;
        if (weapons::trigger((in.held & B_R) != 0)) {
            weapons::fire(w, P.x, P.z, P.y + 2.0f, ah, weapons::BY_PLAYER, c->id, 0.05f);
            weapons::spent();
        }
    } else { P.h = hx; P.pose = P.aimT > 0 ? -1 : homeClip(rideSide > 0 ? HA_RIDE : HA_RIDER); P.poseT = rideT; }
    P.speed = 0; P.walkW = 0; P.idleT += dt; P.vx = c->vx; P.vz = c->vz;
    if (P.health > 0 && P.health < jobs::maxHealth()) P.health = std::min(jobs::maxHealth(), P.health + 3 * dt);
    // heat: no cop eyes on you for a while and the trail goes cold
    if (police::stars() > 0) {
        if (police::copSees(P.x, P.z, 45)) unseenT = 0; else unseenT += dt;
        if (unseenT > 7 && distractCool <= 0) { police::distract(); distractCool = 10; unseenT = 0; showPopup(police::stars() ? "THEY'RE LOSING YOUR TRAIL" : "YOU BLENDED IN - LOST THEM"); }
    }
    if ((in.pressed & B_TRIANGLE) || P.downT > 0) {   // hop off to the kerb side
        float sp = sqrtf(c->vx * c->vx + c->vz * c->vz);
        ridingIdx = -1; P.pose = -1; const float off = CAR_TYPES[CAR_TRAM].wid / 2 + 1.3f, bx = P.x, bz = P.z;
        P.x = bx + rx * 1.0f * rideSide; P.z = bz + rz * 1.0f * rideSide; P.y = world::height(P.x, P.z);
        float px, pz; if (world::collide(P.x, P.z, 0.45f, 0.6f, P.y, px, pz)) { P.x = c->x - rx * off * rideSide; P.z = c->z - rz * off * rideSide; P.y = world::height(P.x, P.z); }
        if (sp > 6) { P.vx = c->vx * 0.5f; P.vz = c->vz * 0.5f; P.downT = 0.6f; }   // jumped off a moving car: stumble
    }
}
const char *prompt() {
    if (ridingIdx >= 0) return "TRIANGLE: HOP OFF";
    if (P.car < 0 && nearTram(4.f) >= 0) return "TRIANGLE: HOP ON THE CABLE CAR";
    return 0;
}
// The other passengers. The roof hides them from up on the rooftops, so they only turn up for the film camera. Different ones after every stop
static void passengers() {
    if (ridingIdx < 0 || !cine::on()) return; const Tram &t = trams[ridingIdx]; Car *c = carById(t.id); if (!c) return; const float L = CAR_TYPES[CAR_TRAM].len / 2, c1 = L * 0.28f, rx = cosf(c->h), rz = -sinf(c->h), fx = sinf(c->h), fz = cosf(c->h);
    struct Seat { float x, z, turn; int act; bool stays; }; const Seat S[] = {{0, c1 + 0.42f, 0, cast::C_PUSH, true}, {0.42f, c1 + 1.75f, 1, cast::C_SIT, false}, {-0.42f, c1 + 2.35f, -1, cast::C_SIT, false}, {-0.42f, -c1 - 1.65f, -1, cast::C_SIT, false}, {0.42f, -c1 - 2.45f, 1, cast::C_SIT, false}};
    for (int i = 0; i < 5; i++) { const Seat &q = S[i]; const uint32_t who = q.stays ? 0x6121Bu : (uint32_t)(t.nextStop * 0x9E37u + ridingIdx * 0x51F1u + i * 0x2C1Bu + 0x3D00u); if (!q.stays && (who >> 3) % 5 == 0) continue; const float x = c->x + rx * q.x + fx * q.z, z = c->z + rz * q.x + fz * q.z, y = c->y - sinf(c->pitch) * q.z + (q.stays ? 0.62f : SITY); peds::drawFixture(x, z, wrapAngle(c->h + q.turn * PI / 2), who, 0, false, cast::CIV, q.act, y); }
}
void drawWorld(float t) {
    (void)t; passengers();
    for (auto &r : routes) {
        if (!r.built) {   // rails: two steel strips with the cable slot between, laid once
            MeshBuilder m;
            for (size_t i = 0; i < r.pts.size(); i++) {
                const V3 &a = r.pts[i], &b = r.pts[(i + 1) % r.pts.size()];
                float dx = b.x - a.x, dz = b.z - a.z, l = sqrtf(dx * dx + dz * dz); if (l < 0.01f) continue;
                int n = std::max(1, (int)(l / 4));
                for (int k = 0; k < n; k++) {
                    float t0 = k / (float)n, t1 = (k + 1) / (float)n;
                    float x0 = a.x + dx * t0, z0 = a.z + dz * t0, x1 = a.x + dx * t1, z1 = a.z + dz * t1;
                    float px = -dz / l, pz = dx / l;
                    float y0 = world::height(x0, z0) + 0.06f, y1 = world::height(x1, z1) + 0.06f;
                    auto strip = [&](float off, float w, RGB c) {
                        m.quad({x0 + px * (off - w), y0, z0 + pz * (off - w)}, {x0 + px * (off + w), y0, z0 + pz * (off + w)},
                               {x1 + px * (off + w), y1, z1 + pz * (off + w)}, {x1 + px * (off - w), y1, z1 + pz * (off - w)}, c);
                    };
                    strip(-0.95f, 0.09f, rgb(150, 150, 160)); strip(0.95f, 0.09f, rgb(150, 150, 160)); strip(0, 0.05f, rgb(30, 30, 34));
                    strip(-1.6f, 0.04f, rgb(110, 100, 90)); strip(1.6f, 0.04f, rgb(110, 100, 90));
                }
            }
            // stop signs: maroon pole + plaque on the kerb side
            for (float s : r.stops) {
                float x, z, h; pointAt(r, s, x, z, h);
                float rx = cosf(h), rz = -sinf(h), sx = x + rx * 7.2f, sz = z + rz * 7.2f, y = world::height(sx, sz);
                m.box(sx - 0.07f, y, sz - 0.07f, sx + 0.07f, y + 3.0f, sz + 0.07f, rgb(150, 30, 40));
                m.obox({sx, y + 2.7f, sz}, 0.5f, 0.32f, 0.05f, h, rgb(240, 226, 186));
                m.obox({sx, y + 2.7f, sz}, 0.4f, 0.12f, 0.06f, h, rgb(150, 30, 40));
            }
            r.rails.build(m, 64); r.built = true;   // 64 m cells: only the stretch on screen is drawn
        }
        r.rails.draw();
    }
}
void blips(BlipFn f) { for (auto &t : trams) if (Car *c = carById(t.id)) act::blipName = "CABLE CAR", f(c->x, c->z, mk(MK_FUN), mi(MI_TRAM)); }
bool debug(const char *s) {
    if (!strcmp(s, "goto tram")) {
        if (!trams.empty()) if (Car *c = carById(trams[0].id)) debugTeleport(c->x + cosf(c->h) * 3.2f, c->z - sinf(c->h) * 3.2f);
        return true;
    }
    if (!strcmp(s, "traminfo")) { for (auto &t : trams) if (Car *c = carById(t.id)) printf("TRAM %.1f %.1f v %.1f %.1f  P %.1f %.1f\n", c->x, c->z, c->vx, c->vz, P.x, P.z); for (auto &r : routes) printf("ROUTE %s len %.0f stops %d\n", r.name, r.len, (int)r.stops.size()); printf("TRAMS %d riding %d\n", (int)trams.size(), ridingIdx); return true; }
    return false;
}
}
