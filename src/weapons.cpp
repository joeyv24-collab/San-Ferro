// Guns: hitscan bullets with tracers. The player aims with the right stick
// (with soft auto-lock); cops use the same code to shoot back.
#include "game.h"
#include "world.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>
#include <stdio.h>

namespace weapons {
const Def DEFS[NW] = {
    {"Fists",   0,  2.5f, 0,     2,  1, 0,  false, rgb(220, 220, 220)},
    {"Pistol",  34, 3.2f, 0.035f, 60, 1, 24, false, rgb(120, 220, 120)},
    {"SMG",     17, 11.f, 0.09f, 50, 1, 90, true,  rgb(110, 170, 255)},
    {"Shotgun", 20, 1.1f, 0.22f, 24, 6, 12, false, rgb(255, 160, 60)},
};
Inventory inv;
struct Tracer { V3 a, b; float t; RGB c; };
static std::vector<Tracer> tracers;
struct Pickup { float x, z; int type, amount; uint32_t key; };
static std::vector<Pickup> pickups;
static std::vector<std::pair<uint32_t, float>> taken; // key -> time picked up
static float now, shotsCrimeT; float focus = 0;
static float rnd() { return (rand() & 1023) / 1023.f; }

void reset() { inv = Inventory(); }
// ---------------------------------------------------------------- magazines
// the three animations (tools/clips.py) and what happens when: out, in, the slide, ready. The shotgun's middle bit goes round once for every shell
static const int MAG[NW] = {0, 12, 30, 6}; static const float OUT_[3] = {0, 0.20f, 0.24f}, IN_[3] = {0, 0.62f, 0.76f}, RACK[3] = {0, 0.84f, 1.06f}, END[3] = {0, 1.00f, 1.26f};
static const float S0 = 0.20f, SH = 0.34f, SPUSH = 0.20f, SEND = 0.40f; static bool handsFree = true;
int magSize(int w) { return w > 0 && w < NW ? MAG[w] : 0; }
static void tidy() {   // guns come loaded; and you can't have more in it than you own
    for (int w = 1; w < NW; w++) { if (inv.mag[w] < 0 || (inv.had[w] <= 0 && inv.ammo[w] > 0)) inv.mag[w] = MAG[w]; inv.had[w] = inv.ammo[w]; inv.mag[w] = std::max(0, std::min(inv.mag[w], std::min(MAG[w], inv.ammo[w]))); }
}
bool reload() {
    tidy(); const int w = inv.cur; if (w == W_FISTS || inv.reW || !handsFree || inv.mag[w] >= MAG[w] || inv.mag[w] >= inv.ammo[w]) return false;
    inv.reW = w; inv.reK = 0; inv.reT = inv.clipT = 0; inv.wait = 0; return true;
}
bool trigger(bool want) {
    const int w = inv.cur; if (!want || w == W_FISTS || inv.ammo[w] <= 0) return false; tidy();
    if (inv.reW == w && w == W_SHOTGUN && inv.mag[w] > 0 && inv.reK < 9) { inv.reK = 9; inv.reT = 0.12f; inv.clipT = S0 + SH; inv.cool = std::max(inv.cool, 0.16f); return false; }   // that'll do: shut it and shoot
    if (inv.reW || inv.cool > 0) return false; if (inv.mag[w] <= 0) { reload(); return false; } return true;
}
void spent() {
    const int w = inv.cur; inv.ammo[w]--; inv.had[w] = inv.ammo[w]; inv.mag[w]--; inv.cool = 1.f / DEFS[w].rate; inv.wait = 0.22f;
    if (inv.ammo[w] <= 0) { showPopup("OUT OF AMMO"); cycle(1); }
}
void hands(bool free) { handsFree = free; }
static void reloadTick(float dt) {
    tidy(); int &w = inv.reW; if (inv.wait > 0) inv.wait -= dt;
    if (w && (w != inv.cur || !handsFree || inv.ammo[w] <= 0)) w = 0;
    if (!w) { if (inv.cur != W_FISTS && handsFree && inv.mag[inv.cur] <= 0 && inv.ammo[inv.cur] > 0 && inv.wait <= 0) reload(); return; }
    const float was = inv.reT, t = inv.reT += dt; auto at = [&](float k) { return was < k && t >= k; };
    if (w != W_SHOTGUN) {
        inv.clipT = t; if (at(OUT_[w])) { audio::reload(0); if (P.car < 0) fx::casing({P.x + sinf(P.h) * 0.6f, P.y + 1.7f, P.z + cosf(P.h) * 0.6f}, P.h, true); }
        if (at(IN_[w])) { inv.mag[w] = std::min(MAG[w], inv.ammo[w]); audio::reload(1); } if (at(RACK[w])) audio::reload(2); if (t >= END[w]) w = 0;
        return;
    }
    if (inv.reK == 9) { inv.clipT = S0 + SH + t; if (at(0.14f)) audio::reload(4); if (t >= SEND) w = 0; return; }   // pump it and go
    if (inv.reK == 0) { inv.clipT = t; if (t >= S0) { inv.reK = 1; inv.reT = 0; } return; }
    inv.clipT = S0 + std::min(t, SH - 0.001f); if (at(SPUSH)) { inv.mag[w]++; audio::reload(3); }
    if (t >= SH) { inv.reT = 0; if (inv.mag[w] >= MAG[w] || inv.mag[w] >= inv.ammo[w]) inv.reK = 9; }
}
int reloading(float &clipT, float &k) { const int w = inv.reW; if (!w) return 0; clipT = inv.clipT; k = w == W_SHOTGUN ? inv.mag[w] / (float)std::min(MAG[w], std::max(1, inv.ammo[w])) : clampf(inv.reT / END[w], 0, 1); return w; }
void cycle(int dir) {
    for (int k = 1; k <= NW; k++) {
        int w = ((inv.cur + dir * k) % NW + NW) % NW;
        if (econ::mine().size() >= 2 && (w == W_SMG || w == W_SHOTGUN)) continue;   // second bag = one free hand
        if (w == W_FISTS || inv.ammo[w] > 0) { inv.cur = w; char b[32]; snprintf(b, sizeof b, "%s", DEFS[w].name); showPopup(b); return; }
    }
}
bool clearShot(float x0, float z0, float x1, float z1, float y) {
    float dx = x1 - x0, dz = z1 - z0, l = sqrtf(dx * dx + dz * dz);
    int n = (int)(l / 1.5f);
    for (int i = 1; i < n; i++) { float t = i / (float)n; if (world::blocksShot(x0 + dx * t, z0 + dz * t, y)) return false; }
    return true;
}
// ray vs circle: distance along the ray to the hit, or -1
static float rayCircle(float ox, float oz, float dx, float dz, float cx, float cz, float r, float maxT) {
    float px = cx - ox, pz = cz - oz, t = px * dx + pz * dz;
    if (t < 0 || t > maxT + r) return -1;
    float p2 = px * px + pz * pz - t * t;
    if (p2 > r * r) return -1;
    float th = t - sqrtf(r * r - p2);
    return th < 0 ? 0 : th;
}
int autoTarget(float x, float z, float h, float range) {
    float fx = sinf(h), fz = cosf(h); int best = -1; float bs = 1e9f;
    bool wanted = police::stars() > 0;
    for (size_t i = 0; i < peds::list.size(); i++) {
        Ped &p = peds::list[i];
        if (p.state == PED_DEAD || p.state == PED_DOWN || p.state == PED_HELD) continue;
        float dx = p.x - x, dz = p.z - z, d = sqrtf(dx * dx + dz * dz);
        if (d > range || d < 0.5f) continue;
        float c = (dx * fx + dz * fz) / d;
        if (c < 0.82f) continue;                              // ~35 degree cone
        float score = d * (2 - c) - (wanted && p.cop ? 25 : 0);  // prefer cops when they're after you
        if (score < bs && clearShot(x, z, p.x, p.z, P.y + 2)) { bs = score; best = (int)i; }
    }
    return best;
}
static void hitPed(Ped &p, float dmg, float dx, float dz, int by) {
    const bool sharp = by == BY_PLAYER && focus > 0.95f && dmg > 30 && P.car < 0; if (sharp) dmg *= 2.2f;   // took your time: right between the eyes
    p.hp -= dmg; p.windT = 0;
    fx::blood({p.x, p.y + 2.f, p.z});
    if (p.hp <= 0) {
        bool wasCop = p.cop;
        // knockback scales with the hit: a pistol drops them, a point-blank shotgun blast throws them
        float kb = 2.5f + dmg * 0.12f;
        p.state = PED_DEAD; p.stateT = 25; p.vx = dx * kb; p.vz = dz * kb; p.vy = 1.5f + dmg * 0.04f; p.y += 0.1f;
        if (by == BY_PLAYER) shakeCamera(sharp ? 0.12f : 0.05f);   // a little kick on the kill
        if (sharp) audio::bullseye(), word({p.x, p.y + 4.2f, p.z}, "BULLSEYE!", rgb(255, 90, 70), 3.8f);
        if (by == BY_PLAYER) {
            if (wasCop) { police::crime(3, 1.0f, p.x, p.z, false); spawnPickup(p.x, p.z, W_PISTOL, 12, 0); }
            else police::crime(1, 0.4f, p.x, p.z, true);
        }
    } else if (!p.cop) { p.state = PED_FLEE; p.stateT = 6; p.fleeX = p.x - dx; p.fleeZ = p.z - dz; p.x += dx * 0.3f; p.z += dz * 0.3f; }
    else if (by == BY_PLAYER) police::crime(2, 0.5f, p.x, p.z, false);
}
static void shot(const Def &d, float x, float z, float y, float h, int by, uint32_t ignoreCar) {
    float dx = sinf(h), dz = cosf(h), best = d.range;
    enum { NONE, PED, CAR, PLAYER, WALL } kind = NONE; int idx = -1;
    for (size_t i = 0; i < peds::list.size(); i++) {
        Ped &p = peds::list[i];
        if (p.state == PED_DEAD || p.state == PED_DOWN || (p.state == PED_HELD && by == BY_PLAYER)) continue;
        if (by == BY_COP && p.state != PED_HELD && (p.cop || (p.gang >= 0 && p.alert))) continue;   // no friendly fire among cops or a gang crew
        float t = rayCircle(x, z, dx, dz, p.x, p.z, 0.85f, best);
        if (t >= 0 && t < best) { best = t; kind = PED; idx = (int)i; }
    }
    for (size_t i = 0; i < cars.size(); i++) {
        Car &c = cars[i];
        if (c.id == ignoreCar) continue;
        if (by == BY_COP && P.car != (int)i && (c.x - x) * (c.x - x) + (c.z - z) * (c.z - z) < 3.8f * 3.8f) continue;   // shooting over the car they're hiding behind
        float cc[2][2], r; carCircles(c, cc, r);
        for (auto &k : cc) {
            float t = rayCircle(x, z, dx, dz, k[0], k[1], r, best);
            if (t >= 0 && t < best) { best = t; kind = (P.car == (int)i && by == BY_COP) ? PLAYER : CAR; idx = (int)i; }
        }
    }
    if (by == BY_COP && P.car < 0) {
        float t = rayCircle(x, z, dx, dz, P.x, P.z, 0.95f, best);
        if (t >= 0 && t < best) { best = t; kind = PLAYER; }
    }
    if (by == BY_PLAYER) {   // CCTV cameras on the signal poles
        int ci; float t = econ::rayCamera(x, z, dx, dz, best, ci);
        if (ci >= 0 && t < best) { best = t; kind = NONE; econ::destroyCamera(ci); audio::broke(x + dx * t, z + dz * t, 1); }
    }
    // walls: march the ray
    for (float t = 1.5f; t < best; t += 1.5f) if (world::blocksShot(x + dx * t, z + dz * t, y)) { best = t; kind = WALL; break; }
    V3 a = {x + dx * 1.2f, y, z + dz * 1.2f}, b = {x + dx * best, y, z + dz * best};
    tracers.push_back({a, b, 0.11f, by == BY_COP ? rgb(255, 110, 80) : rgb(255, 240, 160)});
    switch (kind) {
    case PED: hitPed(peds::list[idx], d.dmg, dx, dz, by); break;
    case CAR: {
        Car &c = cars[idx]; audio::bullet(1, b.x, b.z); damageCar(c, d.dmg * (by == BY_COP && c.ai == AI_CREW ? 0.22f : 0.55f) * CAR_TYPES[c.type].mass); fx::sparks(b);
        if (by == BY_PLAYER) c.gunT = 4;
        if (by == BY_PLAYER && c.cop) police::crime(2, 0.3f, c.x, c.z, false);
        break;
    }
    case PLAYER:
        if (P.car >= 0) { damageCar(cars[P.car], d.dmg * 0.5f * CAR_TYPES[cars[P.car].type].mass); fx::sparks(b); hurtPlayer(d.dmg * 0.1f, x, z, 0); }
        else { hurtPlayer(d.dmg * 0.33f, x, z, 0); fx::blood({P.x, P.y + 2, P.z}); }
        break;
    case WALL: audio::bullet(0, b.x, b.z); fx::sparks(b); if (by == BY_PLAYER) gas::shot(b.x, b.z, d.dmg); break;
    default: break;
    }
}
void fire(int w, float x, float z, float y, float h, int by, uint32_t ignoreCar, float extra) {
    if (by == BY_COP && (rob::hostageHeld() || moves::standoff())) return;          // nobody risks the hostage
    if (by == BY_COP) crew::shotAt(x, z, h, DEFS[w].range, DEFS[w].dmg);
    const Def &d = DEFS[w];
    fx::muzzle({x + sinf(h) * 1.4f, y, z + cosf(h) * 1.4f});
    audio::shot(w, x, z);
    for (int i = 0; i < d.pellets; i++) shot(d, x, z, y, h + (rnd() - 0.5f) * 2 * (d.spread + extra) * (by == BY_PLAYER && P.car < 0 ? 1.25f - 0.95f * focus : 1.f), by, ignoreCar);
    peds::scare(x, z, 35);
    if (w != W_FISTS) traffic::panic(x, z, 40);
    if (by == BY_PLAYER) { police::shotAt(x, z, h, d.range, d.dmg * d.pellets); rob::shotAt(x, z, y, h, d.range, d.dmg * d.pellets); }
    if (by == BY_PLAYER && P.car < 0 && w != W_FISTS) fx::casing({x, y - 0.4f, z}, h), audio::casing(x, z);
    if (by == BY_PLAYER && shotsCrimeT <= 0) { police::crime(1, 0.05f, x, z, true); shotsCrimeT = 2.f; }
}
void spawnPickup(float x, float z, int type, int amount, uint32_t key) {
    if (key) {
        for (auto &p : pickups) if (p.key == key) return;
        for (auto &t : taken) if (t.first == key && now - t.second < 240) return; // respawns after 4 minutes
    }
    pickups.push_back({x, z, type, amount, key});
}
void update(float dt) {
    now += dt; shotsCrimeT -= dt; inv.cool -= dt; reloadTick(dt);
    for (auto &t : tracers) t.t -= dt;
    tracers.erase(std::remove_if(tracers.begin(), tracers.end(), [](const Tracer &t) { return t.t <= 0; }), tracers.end());
    // world pickups from freshly streamed chunks
    for (auto &s : world::pendingPickups()) spawnPickup(s.x, s.z, s.type, s.type == PICK_HEALTH ? 50 : DEFS[s.type].pickupAmmo * 2, s.seed);
    world::pendingPickups().clear();
    for (size_t i = 0; i < pickups.size(); i++) {
        Pickup &p = pickups[i];
        float dx = p.x - P.x, dz = p.z - P.z;
        if (dx * dx + dz * dz > 400 * 400 && p.key) { pickups.erase(pickups.begin() + i); i--; continue; }
        if (P.car >= 0 || dx * dx + dz * dz > 2.2f * 2.2f) continue;
        char b[40];
        if (p.type == PICK_HEALTH) {
            if (P.health >= jobs::maxHealth()) continue;
            P.health = std::min(jobs::maxHealth(), P.health + p.amount); snprintf(b, sizeof b, "HEALTH");
        } else {
            bool had = inv.ammo[p.type] > 0;
            inv.ammo[p.type] += p.amount;
            if (!had) inv.cur = p.type;
            snprintf(b, sizeof b, "%s +%d", DEFS[p.type].name, p.amount);
        }
        showPopup(b); audio::pickup(); bodyClip(P, "Pickup");
        if (p.key) taken.push_back({p.key, now});
        pickups.erase(pickups.begin() + i); i--;
    }
}
void draw() {
    if (tracers.empty()) return;
    static VtxVec v; v.clear();
    for (auto &t : tracers) {
        V3 d = norm(t.b - t.a); V3 s = {-d.z * 0.16f, 0, d.x * 0.16f};
        uint8_t a = (uint8_t)(255 * clampf(t.t / 0.11f, 0, 1));
        V3 p[4] = {t.a - s, t.a + s, t.b + s, t.b - s};
        int o[6] = {0, 1, 2, 0, 2, 3};
        for (int k : o) v.push_back({p[k].x, p[k].y, p[k].z, 0, 0, t.c.r, t.c.g, t.c.b, a});
    }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    drawArrays(v.data(), (int)v.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
}
void drawPickups(float t) {
    static MeshBuilder m; static VtxVec glow; m.clear(); glow.clear();   // reused: no heap churn per frame
    for (auto &p : pickups) {
        float dx = p.x - P.x, dz = p.z - P.z; if (dx * dx + dz * dz > 140 * 140) continue;
        float y = world::height(p.x, p.z), bob = sinf(t * 3 + p.x) * 0.3f + 1.6f;
        RGB c = p.type == PICK_HEALTH ? rgb(240, 240, 240) : DEFS[p.type].col;
        m.obox({p.x, y + bob, p.z}, 0.75f, 0.45f, 0.3f, t * 2.2f, c);
        if (p.type == PICK_HEALTH) {
            m.obox({p.x, y + bob, p.z}, 0.45f, 0.12f, 0.32f, t * 2.2f, rgb(220, 30, 30));
            m.obox({p.x, y + bob, p.z}, 0.12f, 0.45f, 0.32f, t * 2.2f, rgb(220, 30, 30));
        } else m.obox({p.x + sinf(t * 2.2f) * 0.3f, y + bob - 0.45f, p.z + cosf(t * 2.2f) * 0.3f}, 0.15f, 0.35f, 0.15f, t * 2.2f, shade(c, 0.6f));
        float r = 2.2f + sinf(t * 4) * 0.2f; uint8_t a = 150;
        Vtx q[6] = {{p.x-r,y+.25f,p.z-r,0,0,c.r,c.g,c.b,a},{p.x+r,y+.25f,p.z-r,1,0,c.r,c.g,c.b,a},{p.x+r,y+.25f,p.z+r,1,1,c.r,c.g,c.b,a},
                    {p.x-r,y+.25f,p.z-r,0,0,c.r,c.g,c.b,a},{p.x+r,y+.25f,p.z+r,1,1,c.r,c.g,c.b,a},{p.x-r,y+.25f,p.z+r,0,1,c.r,c.g,c.b,a}};
        glow.insert(glow.end(), q, q + 6);
    }
    drawArrays(m.v.data(), (int)m.v.size());
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    drawArrays(glow.data(), (int)glow.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
}
