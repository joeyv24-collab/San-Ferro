// Safehouses, garages, Pay 'n' Spray (respray / register / sell), the car
// dealership, personal (registered) vehicles, and save/load.
#include "web.h"
#include "seal.h"
#include "game.h"
#include "world.h"
#include "citymap.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>

namespace prop {
std::vector<House> houses;
std::vector<Spray> sprays;
std::vector<PV> pvs;
float dealershipX, dealershipZ;
int soldToday, soldDay = -1;
static int lastH = 0;

static const struct { const char *name; float x, z; int price; bool garage; } HOUSES[] = {
    {"Lantern Walk-up",      3120, 1300,     0, true},   // starting safehouse
    {"Fog Row Flat",          900, 1750,  6000, false},
    {"Lakeview House",       2400, 4250,  6000, true},
    {"Fort Vista Bunker",    1050, 1150,  7000, true},
    {"Fillmore Flat",        2300, 1850,  7000, false},
    {"Pier Row Shed",        2950,  800,  7000, true},
    {"Sunset Bungalow",       950, 3550,  8000, true},
    {"Mission Loft",         2900, 3150,  8000, true},
    {"Market South Studio",  3300, 2300,  8000, false},
    {"Golden Fields Lodge",  1250, 2620,  8000, true},
    {"Hashbury Victorian",   2050, 2600,  9000, true},
    {"Bayview Warehouse",    3550, 3900,  9000, true},
    {"Signal Hill Apartment",3450, 1000, 10000, false},
    {"Harbor Lights Condo",  1950, 1050, 11000, true},
    {"Twin Crowns Hideaway", 2100, 3100, 12000, true},
    {"Nob Knoll Townhouse",  2650, 1600, 13000, true},
    {"Financial Penthouse",  3550, 1550, 15000, true},
    {"Park Mercedes Pad",    1061, 3784,     0, true},   // yours from the start. Already a spot on the new map
};
static const float SPRAYS[][2] = {{3200, 2150}, {2800, 3300}, {1100, 1900}, {2150, 900}, {3700, 3700}}, SPRAYS2[][2] = {{860, 2900}, {900, 4060}, {2450, 4000}};   // the second lot are spots on the new map

void init() {
    for (auto &s : HOUSES) {
        House h; h.name = s.name; h.sx = s.x; h.sz = s.z; if (&s != &HOUSES[17]) city::remap(h.sx, h.sz); h.price = s.price; h.garage = s.garage; h.owned = s.price == 0;
        if (!world::nearestCell(h.sx, h.sz, world::C_WALK, 260, h.x, h.z)) { h.x = h.sx; h.z = h.sz; }
        h.gx = h.x; h.gz = h.z;
        if (h.garage) world::nearestCell(h.x, h.z, world::C_ROAD, 60, h.gx, h.gz);
        houses.push_back(h);
    }
    for (int i = 0; i < 8; i++) {   // the nearest mid-block spot with a street running through it
        const float *s = i < 5 ? SPRAYS[i] : SPRAYS2[i - 5]; float x = s[0], z = s[1], best = 1e18f; if (i < 5) city::remap(x, z); Spray sp{};
        for (int bz = 0; bz < 48; bz++) for (int bx = 0; bx < 48; bx++) for (int v = 0; v < 2; v++) {
            if (!(v ? city::v(bx, bz) : city::h(bx, bz))) continue; float mx = bx * 96 + (v ? 8.f : 56.f), mz = bz * 96 + (v ? 56.f : 8.f), d = (mx - x) * (mx - x) + (mz - z) * (mz - z);
            if (d < best && world::cellAt(mx, mz) == world::C_ROAD && city::driveDist(mx, mz, 0, 0, 40) > 30) { best = d; sp.x = mx; sp.z = mz; sp.vertical = v; }
        }
        if (best < 1e17f) sprays.push_back(sp);
    }
    { float x = 3400, z = 2450; city::remap(x, z); if (!world::nearestCell(x, z, world::C_WALK, 260, dealershipX, dealershipZ)) { dealershipX = x; dealershipZ = z; } }
}
int slots() { int n = 0; for (auto &h : houses) if (h.owned && h.garage) n += 2; return n + 2 * web::bays; }
int freeSlots() { return slots() - (int)pvs.size(); }
static bool near(float ax, float az, float bx, float bz, float r) { return (ax - bx) * (ax - bx) + (az - bz) * (az - bz) < r * r; }
int atHouse(float x, float z) { for (size_t i = 0; i < houses.size(); i++) if (near(x, z, houses[i].x, houses[i].z, 2.2f)) return (int)i; return -1; }
int atGarage(float x, float z) { for (size_t i = 0; i < houses.size(); i++) if (houses[i].owned && houses[i].garage && near(x, z, houses[i].gx, houses[i].gz, 4.5f)) return (int)i; return -1; }
int atSpray(float x, float z) { for (size_t i = 0; i < sprays.size(); i++) if (near(x, z, sprays[i].x, sprays[i].z, 6.f)) return (int)i; return -1; }
bool atDealership(float x, float z) { return near(x, z, dealershipX, dealershipZ, 2.2f); }
int registerCost(int t) { static const int c[] = {800, 700, 2500, 1000, 0, 1500, 1300, 500, 900, 0, 0, 0, 1800, 1600, 400, 2200, 900, 6000, 1500, 700, 2500, 2400, 1100, 100, 350, 2600, 2000, 900}; static_assert(sizeof c / sizeof c[0] == NCARTYPES, "a price for everything"); return c[t]; }
int sellValue(int t) { static const int c[] = {450, 350, 1800, 600, 0, 900, 750, 300, 550, 0, 0, 0, 1300, 1150, 250, 1600, 650, 4200, 1200, 450, 2000, 1900, 700, 60, 200, 1900, 1400, 650}; static_assert(sizeof c / sizeof c[0] == NCARTYPES, "a price for everything"); return c[t]; }
int lastHouse() { return lastH; }

void spawnPV(int i, float x, float z, float h) {
    Car c; c.type = pvs[i].type; c.color = pvs[i].color; c.x = x; c.z = z; c.h = h; c.y = world::height(x, z);
    c.personal = i; c.lights = true; c.trunk = pvs[i].trunk; c.sideways = pvs[i].sideways;
    int idx = addCar(c);
    pvs[i].out = true; pvs[i].carId = cars[idx].id;
}
void update(float) {
    if (soldDay != day) { soldDay = day; soldToday = 0; }
    for (size_t i = 0; i < pvs.size(); i++) {
        PV &p = pvs[i];
        if (!p.out) continue;
        Car *c = carById(p.carId);
        if (!c) { p.out = false; continue; }
        else p.trunk = c->trunk;              // keep the record in sync
        if (c->wrecked || c->health <= 0) {   // insurance tows a fresh one home; the trunk burned with it
            c->personal = -1; p.out = false;
            if (!p.trunk.empty()) showPopup("TRUNK CONTENTS DESTROYED");
            p.trunk.clear(); c->trunk.clear();
            char b[64]; snprintf(b, sizeof b, "%s TOWED TO %s", CAR_TYPES[p.type].name, houses[p.house].name); showPopup(b);
        }
    }
}

// ---------------------------------------------------------------- markers
static VtxVec glow, beam;
static void ring(float x, float z, float r, RGB c, uint8_t a) {
    float y = world::height(x, z) + 0.3f;
    Vtx q[6] = {{x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z-r,1,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},
                {x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},{x-r,y,z+r,0,1,c.r,c.g,c.b,a}};
    glow.insert(glow.end(), q, q + 6);
}
static void column(float x, float z, float r, float h, RGB c, uint8_t a) {
    float y = world::height(x, z);
    for (int k = 0; k < 2; k++) {
        float dx = k ? r : 0, dz = k ? 0 : r;
        Vtx q[6] = {{x-dx,y,z-dz,0,0,c.r,c.g,c.b,a},{x+dx,y,z+dz,0,0,c.r,c.g,c.b,a},{x+dx,y+h,z+dz,0,0,c.r,c.g,c.b,0},
                    {x-dx,y,z-dz,0,0,c.r,c.g,c.b,a},{x+dx,y+h,z+dz,0,0,c.r,c.g,c.b,0},{x-dx,y+h,z-dz,0,0,c.r,c.g,c.b,0}};
        beam.insert(beam.end(), q, q + 6);
    }
}
void drawWorld(float t) {
    glow.clear(); beam.clear();
    MeshBuilder m;
    float pulse = 0.85f + 0.15f * sinf(t * 4);
    auto vis = [](float x, float z) { float dx = x - P.x, dz = z - P.z; return dx * dx + dz * dz < 160 * 160; };
    for (auto &h : houses) {
        if (vis(h.x, h.z)) {
            RGB c = h.owned ? rgb(80, 255, 120) : rgb(255, 220, 80);
            ring(h.x, h.z, 2.4f * pulse, c, 200); column(h.x, h.z, 0.9f, 5, c, 150);
            float y = world::height(h.x, h.z) + 3.2f + sinf(t * 2) * 0.3f;
            m.obox({h.x, y, h.z}, 0.6f, 0.45f, 0.6f, t, c);                        // little house icon
            m.cylinder({h.x, y + 0.45f, h.z}, 0.85f, 0, 0.6f, 4, shade(c, 0.7f));
        }
        if (h.owned && h.garage && vis(h.gx, h.gz)) { ring(h.gx, h.gz, 4.2f * pulse, rgb(80, 160, 255), 170); column(h.gx, h.gz, 1.6f, 3.5f, rgb(80, 160, 255), 110); }
    }
    for (auto &s : sprays) {
        if (!vis(s.x, s.z)) continue;
        ring(s.x, s.z, 6.f * pulse, rgb(60, 200, 190), 160);
        // drive-through arch spanning the road
        float y = world::height(s.x, s.z), ax = s.vertical ? 1.f : 0.f, az = s.vertical ? 0.f : 1.f;
        for (int side = -1; side <= 1; side += 2) {
            float px = s.x + ax * 8.3f * side, pz = s.z + az * 8.3f * side;
            m.box(px - 0.5f, y, pz - 0.5f, px + 0.5f, y + 6.5f, pz + 0.5f, rgb(70, 70, 80));
        }
        float hx = s.vertical ? 9 : 2.5f, hz = s.vertical ? 2.5f : 9;
        if (fabsf(P.x - s.x) < hx + 3 && fabsf(P.z - s.z) < hz + 6) {   // you're under it: the roof's rolled back, so you can see what they're doing to your car
            const RGB pk = rgb(235, 60, 170), wh = rgb(250, 250, 250); for (int e = -1; e <= 1; e += 2) { m.box(s.x - hx, y + 6.5f, s.z + e * (hz - 0.25f) - 0.25f, s.x + hx, y + 7.2f, s.z + e * (hz - 0.25f) + 0.25f, s.vertical ? pk : wh); m.box(s.x + e * (hx - 0.25f) - 0.25f, y + 6.5f, s.z - hz, s.x + e * (hx - 0.25f) + 0.25f, y + 7.2f, s.z + hz, s.vertical ? wh : pk); }
            continue;
        }
        m.box(s.x - hx, y + 6.5f, s.z - hz, s.x + hx, y + 7.4f, s.z + hz, rgb(235, 60, 170));
        m.box(s.x - hx * 0.6f, y + 7.4f, s.z - hz * 0.6f, s.x + hx * 0.6f, y + 8.6f, s.z + hz * 0.6f, rgb(250, 250, 250));
        for (int k = 0; k < 3; k++) {   // colour stripes on the sign
            RGB sc = k == 0 ? rgb(60, 200, 255) : k == 1 ? rgb(255, 220, 60) : rgb(235, 60, 170);
            float o = (k - 1) * 1.6f;
            m.box(s.x - (s.vertical ? 0.7f : 0) + (s.vertical ? o : 0) - 0.5f, y + 8.6f, s.z + (s.vertical ? 0 : o) - 0.5f,
                  s.x + (s.vertical ? o : 0) + 0.5f, y + 8.75f, s.z + (s.vertical ? 0 : o) + 0.5f, sc);
        }
    }
    if (vis(dealershipX, dealershipZ)) {
        ring(dealershipX, dealershipZ, 2.4f * pulse, rgb(90, 220, 255), 200); column(dealershipX, dealershipZ, 0.9f, 5, rgb(90, 220, 255), 150);
        float y = world::height(dealershipX, dealershipZ) + 3.2f + sinf(t * 2) * 0.3f;
        m.obox({dealershipX, y, dealershipZ}, 0.9f, 0.3f, 0.45f, t, rgb(90, 220, 255));
        m.obox({dealershipX, y + 0.35f, dealershipZ}, 0.45f, 0.2f, 0.4f, t, rgb(40, 60, 80));
    }
    if (ui::waypoint && vis(ui::wpX, ui::wpZ)) { ring(ui::wpX, ui::wpZ, 3.f * pulse, rgb(255, 230, 60), 200); column(ui::wpX, ui::wpZ, 1.2f, 14, rgb(255, 230, 60), 160); }
    drawArrays(m.v.data(), (int)m.v.size());
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    drawArrays(beam.data(), (int)beam.size());
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
    drawArrays(glow.data(), (int)glow.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}

// ---------------------------------------------------------------- save / load
// SFS2: a simple tagged byte stream so bags/trunks of any size fit.
struct W { std::vector<uint8_t> d; template <class T> void put(const T &v) { const uint8_t *p = (const uint8_t *)&v; d.insert(d.end(), p, p + sizeof v); }
           // a bag is written as its goods + cash (the original 28-byte layout); marked bills go in a later section
           void bags(const std::vector<Bag> &v) { put((int)v.size()); for (auto &b : v) { for (int g = 0; g < 6; g++) put(b.goods[g]); put(b.cash); } } };
struct R { const uint8_t *p, *e; bool ok = true;
           template <class T> T get() { T v{}; if (p + sizeof v > e) { ok = false; return v; } memcpy(&v, p, sizeof v); p += sizeof v; return v; }
           std::vector<Bag> bags() { std::vector<Bag> v; int n = get<int>(); if (n < 0 || n > 64) { ok = false; return v; } for (int i = 0; i < n; i++) { Bag b; for (int g = 0; g < 6; g++) b.goods[g] = get<int>(); b.cash = get<int>(); v.push_back(b); } return v; } };
static std::vector<uint8_t> pack(int h) {
    W w; w.d.insert(w.d.end(), {'S', 'F', 'S', '2'});
    w.put(money); w.put(minutes); w.put(day); w.put(P.health); w.put(h);
    uint32_t owned = 0; for (size_t i = 0; i < houses.size() && i < 32; i++) if (houses[i].owned) owned |= 1u << i;
    w.put(owned);
    w.put((int)pvs.size());
    for (auto &v : pvs) { w.put(v.type); w.put(v.color); w.put(v.house); w.bags(v.trunk); }
    for (int g = 0; g < 6; g++) w.put(econ::stash[g]);
    w.put(econ::bagCap);
    for (int c = 0; c < econ::CREW; c++) w.bags(econ::carry[c]);
    for (int i = 0; i < 4; i++) w.put(weapons::inv.ammo[i]);   // the four there were to begin with; the rest go at the end (arms::save)
    w.put(weapons::inv.cur);
    for (int i = 0; i < econ::NCAMS; i++) w.put((uint8_t)econ::camDead[i]);
    w.put((int)econ::dealers.size()); for (auto &d : econ::dealers) w.put((uint8_t)d.found);
    w.put(soldToday); w.put(soldDay);
    for (int j = 0; j < OLD_NJOBS; j++) w.put(jobs::best[j]);   // phase 4 (older saves just end here); newer jobs live in the activity blob
    w.put(rob::robbed);
    // robbery update: mask, then the marked bills of every bag in save order (trunks first, then crew bags)
    w.put((uint8_t)rob::maskOwned);
    for (auto &v : pvs) for (auto &b : v.trunk) w.put(b.marked);
    for (int c = 0; c < econ::CREW; c++) for (auto &b : econ::carry[c]) w.put(b.marked);
    w.put((uint8_t)econ::who);   // crew: who you're playing
    { std::vector<uint8_t> blob; act::save(blob); w.put((int)blob.size()); w.d.insert(w.d.end(), blob.begin(), blob.end()); }   // phase 6
    w.put((uint32_t)(0x54550000u | (tutorial::mask & 0xffu)));   // first-night tutorial
    w.put((uint32_t)0x32444f47); auto more = [&](const std::vector<Bag> &v) { for (auto &b : v) for (int g = 6; g < econ::NGOODS; g++) w.put(b.goods[g]); };   // "GOD2": the home-made goods of the stash and every bag, in save order
    for (int g = 6; g < econ::NGOODS; g++) w.put(econ::stash[g]); for (auto &v : pvs) more(v.trunk); for (int c = 0; c < econ::CREW; c++) more(econ::carry[c]);
    arms::save(w.d); web::save(w.d);
    return w.d;
}
// Stuck on the end of every save: what it says on the box, so the save menu needn't open it. Older games just don't look this far.
struct Label { uint32_t magic, seq; int32_t bank; uint32_t learnt; uint16_t year; uint8_t mon, d, h, m, who, cat, pct, district, pad[2]; };
static uint32_t seq = 0; int mySlot = 1;
int progress() { return (int)(ui::complete() * 100); }   // how much of San Ferro you've had, out of 100: the same sum as the STATS page
static std::vector<uint8_t> boxed(int h) {
    story::unpack(true); std::vector<uint8_t> d = pack(h); story::unpack(false); Label l; memset(&l, 0, sizeof l); l.magic = 0x314c4253; l.seq = ++seq; l.bank = wallet::bank; l.learnt = guide::done | guide::offered << 16; int t[5]; plat_clock(t); l.year = (uint16_t)t[0]; l.mon = (uint8_t)t[1]; l.d = (uint8_t)t[2]; l.h = (uint8_t)t[3]; l.m = (uint8_t)t[4];
    l.who = (uint8_t)econ::who; l.cat = (uint8_t)ledger::latest; l.pct = (uint8_t)progress(); l.district = (uint8_t)std::max(0, world::districtAt(P.x, P.z)); const uint8_t *q = (const uint8_t *)&l; d.insert(d.end(), q, q + sizeof l); seal::close(d); return d;
}
static uint8_t file[1 << 16];
static bool label(const uint8_t *d, int n, Label &l) { if (n < (int)sizeof l + 32) return false; memcpy(&l, d + n - sizeof l, sizeof l); return l.magic == 0x314c4253; }
bool peek(int slot, Peek &p) {
    memset(&p, 0, sizeof p); const int n = plat_read_save(slot, file, sizeof file); if (n < 28) return false; p.used = true; p.bytes = n; Label l;
    if (!memcmp(file, "SFS2", 4)) { memcpy(&p.money, file + 4, 4); memcpy(&p.minutes, file + 8, 4); memcpy(&p.day, file + 12, 4); memcpy(&p.house, file + 20, 4); } if (p.house < 0 || p.house >= (int)houses.size()) p.house = 0;
    p.district = -1; p.pct = -1; if (label(file, n, l)) { p.seq = l.seq; p.bank = l.bank; p.who = l.who % econ::CREW; p.cat = l.cat; p.pct = l.pct; p.district = l.district; p.learnt = l.learnt; p.when[0] = l.year; p.when[1] = l.mon; p.when[2] = l.d; p.when[3] = l.h; p.when[4] = l.m; } return true;
}
int newest() { int b = -1; uint32_t bs = 0, ms = 0; for (int i = 1; i <= SLOTS; i++) { Peek p; const int k = i % SLOTS; if (!peek(k, p)) continue; seq = std::max(seq, p.seq); if (b < 0 || p.seq > bs) { b = k; bs = p.seq; } if (k && p.seq >= ms) { ms = p.seq; mySlot = k; } } return b; }   // whichever was written last, yours or the autosave
static float sinceSave = 0; float savedT = 0; int written = 0;   // written: saves she asked for herself
bool save(int h, int slot) { lastH = h; const std::vector<uint8_t> d = boxed(h); if (!plat_write_save(slot, d.data(), (int)d.size())) return false; sinceSave = 0; if (slot) { mySlot = slot; written++; } else savedT = 2.2f; return true; }
// Nothing's saved out on the street: that's what makes the walk home worth something. The autosave writes itself as you come in the door of a safehouse
// and again as you go out; your own slots are on the couch.
void autosave(int h) { lastH = h; const std::vector<uint8_t> d = boxed(h); if (plat_write_save_later(0, d.data(), (int)d.size())) { sinceSave = 0; savedT = 2.6f; if (getenv("SF_LOG")) { printf("AUTOSAVE %d bytes\n", (int)d.size()); fflush(stdout); } } }
void tick(float realDt) { sinceSave += realDt; if (savedT > 0) savedT -= realDt; }
int minutesOut() { return (int)(sinceSave / 60); }
// phase-3 saves (fixed struct) still load; their holdall becomes bags
struct SaveV1 {
    char magic[4]; int version; int money; float minutes; int day; float health; int house;
    uint32_t owned; int npv; struct { int type, color, house; } pv[32];
    int holdall[6], stash[6], holdallCap; int ammo[4], curW; uint8_t cams[100]; uint8_t found[64]; int soldToday, soldDay;
};
bool load(int slot) {
    uint8_t *buf = file; int n = plat_read_save(slot, file, sizeof file); { Label l; if (label(file, n, l)) { guide::done = l.learnt & 0xffff; guide::offered = l.learnt >> 16; ledger::latest = l.cat < ledger::NCAT ? l.cat : ledger::OTHER; } }
    if (n >= 4 && !memcmp(buf, "SFS1", 4) && n == (int)sizeof(SaveV1)) {
        SaveV1 s; memcpy(&s, buf, sizeof s);
        money = s.money; minutes = s.minutes; day = s.day; P.health = s.health > 0 ? s.health : 100; lastH = s.house;
        for (size_t i = 0; i < houses.size() && i < 32; i++) houses[i].owned = ((s.owned >> i) & 1) || houses[i].price == 0;
        pvs.clear(); for (int i = 0; i < s.npv; i++) pvs.push_back({s.pv[i].type, s.pv[i].color, s.pv[i].house, false, true, 0, {}});
        memcpy(econ::stash, s.stash, sizeof s.stash);
        econ::carry[0].clear(); for (int g = 0; g < 6; g++) for (int k = 0; k < s.holdall[g]; k++) econ::addGoods(g);
        memcpy(weapons::inv.ammo, s.ammo, sizeof s.ammo); weapons::inv.cur = s.curW;
        for (int i = 0; i < econ::NCAMS; i++) econ::camDead[i] = s.cams[i];
        for (size_t i = 0; i < econ::dealers.size() && i < 64; i++) econ::dealers[i].found = s.found[i];
        soldToday = s.soldToday; soldDay = s.soldDay;
        return true;
    }
    if (n < 4 || memcmp(buf, "SFS2", 4)) return false;
    R r{buf + 4, buf + n};
    int m = r.get<int>(); float mi = r.get<float>(); int dy = r.get<int>(); float hp = r.get<float>(); int h = r.get<int>();
    uint32_t owned = r.get<uint32_t>();
    int np = r.get<int>(); if (np < 0 || np > 64) return false;
    std::vector<PV> pv;
    for (int i = 0; i < np; i++) { PV v{}; auto in = [&](int lo, int hi) { const int k = r.get<int>(); return k < lo || k >= hi ? 0 : k; }; v.type = in(0, NCARTYPES); v.color = in(0, 256); v.house = in(-1, (int)houses.size()); v.alive = true; v.trunk = r.bags(); pv.push_back(v); }
    int st[econ::NGOODS] = {0}; for (int g = 0; g < 6; g++) st[g] = r.get<int>();
    int cap = r.get<int>();
    std::vector<Bag> cr[econ::CREW]; for (int c = 0; c < econ::CREW; c++) cr[c] = r.bags();
    int whoLoaded = 0;
    int am[4]; for (int i = 0; i < 4; i++) am[i] = r.get<int>();
    int cw = r.get<int>();
    bool cams[econ::NCAMS]; for (int i = 0; i < econ::NCAMS; i++) cams[i] = r.get<uint8_t>();
    int nd = r.get<int>(); std::vector<uint8_t> fd; for (int i = 0; i < nd && i < 256; i++) fd.push_back(r.get<uint8_t>());
    int sT = r.get<int>(), sD = r.get<int>();
    if (!r.ok) return false;
    int jb[NJOBS] = {0}; for (int j = 0; j < OLD_NJOBS; j++) { R r2 = r; int v = r.get<int>(); if (!r.ok) { r = r2; r.ok = true; break; } jb[j] = v; }
    memcpy(jobs::best, jb, sizeof jb);
    { R r2 = r; int v = r.get<int>(); rob::robbed = r.ok ? v : 0; if (!r.ok) r = r2; }   // truncated or corrupt: start fresh rather than half-load
    {   // robbery section (optional)
        R r2 = r; uint8_t mo = r.get<uint8_t>();
        if (r.ok) {
            rob::maskOwned = mo != 0;
            for (auto &v : pv) for (auto &b : v.trunk) { int k = r.get<int>(); if (r.ok) b.marked = k; }
            for (int c = 0; c < econ::CREW; c++) for (auto &b : cr[c]) { int k = r.get<int>(); if (r.ok) b.marked = k; }
            R r3 = r; uint8_t wh = r.get<uint8_t>(); if (r.ok && wh < econ::CREW) whoLoaded = wh; else { r = r3; r.ok = true; }
            R r4 = r; int bl = r.get<int>();   // phase 6 activity blob
            if (r.ok && bl >= 0 && r.p + bl <= r.e) { act::load(r.p, r.p + bl); r.p += bl; R r5 = r; uint32_t tu = r.get<uint32_t>(); if (r.ok && (tu >> 16) == 0x5455) tutorial::mask = tu & 0xff; else { r = r5; r.ok = true; } } else { r = r4; r.ok = true; }
            { R q = r; if (q.get<uint32_t>() == 0x32444f47 && q.ok) { auto more = [&](std::vector<Bag> &v) { for (auto &b : v) for (int g = 6; g < econ::NGOODS; g++) { int k = q.get<int>(); if (q.ok) b.goods[g] = std::max(0, k); } };
                for (int g = 6; g < econ::NGOODS; g++) { int k = q.get<int>(); if (q.ok) st[g] = std::max(0, k); } for (auto &v : pv) more(v.trunk); for (int c = 0; c < econ::CREW; c++) more(cr[c]); if (q.ok) r = q; } }
        } else { r = r2; r.ok = true; }
    }
    money = std::max(0, m); minutes = mi >= 0 && mi < 1440 ? mi : 480; day = std::max(0, dy); P.health = hp > 0 ? hp : 100; lastH = h;
    for (size_t i = 0; i < houses.size() && i < 32; i++) houses[i].owned = ((owned >> i) & 1) || houses[i].price == 0;   // the free ones are yours whatever an older save says
    pvs = pv;
    memcpy(econ::stash, st, sizeof st); econ::bagCap = cap > 0 ? cap : 25;
    for (int c = 0; c < econ::CREW; c++) econ::carry[c] = cr[c];
    econ::who = whoLoaded;
    memcpy(weapons::inv.ammo, am, sizeof am); weapons::inv.cur = cw >= 0 && cw < weapons::NW ? cw : 0; arms::load(r.p, r.e); web::load(r.p, r.e);
    { auto sane = [](int &k) { k = std::max(0, std::min(k, 9999)); }; for (int w = 0; w < weapons::NW; w++) sane(weapons::inv.ammo[w]); for (int &k : econ::stash) sane(k); for (auto &c : econ::carry) for (auto &b : c) for (int &k : b.goods) sane(k); for (auto &v : pvs) for (auto &b : v.trunk) for (int &k : b.goods) sane(k); if (econ::bagCap > 500) econ::bagCap = 25; }   // (the last of a save that was damaged before they were sealed)
    for (int i = 0; i < econ::NCAMS; i++) econ::camDead[i] = cams[i];
    for (size_t i = 0; i < econ::dealers.size() && i < fd.size(); i++) econ::dealers[i].found = fd[i];
    soldToday = sT; soldDay = sD;
    return true;
}
}
