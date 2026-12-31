// The goods economy: Chinatown Wars' dealing loop with generic contraband.
// Buy where a gang dumps a good cheap, sell where another gang wants it.
#include "game.h"
#include "world.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>

namespace econ {
const Good GOODS[NGOODS] = {   // three tiers, like CTW's six drugs
    {"Smokes",      15,  rgb(200, 200, 190)},
    {"Bootlegs",    22,  rgb(120, 170, 230)},
    {"Fireworks",  260,  rgb(255, 120, 60)},
    {"Pills",      420,  rgb(240, 120, 200)},
    {"Electronics",1150, rgb(90, 220, 220)},
    {"Jewelry",   1600,  rgb(255, 215, 80)},
    {"Weed",       110,  rgb(120, 230, 110)},
    {"Crystal",    380,  rgb(90, 220, 255)},
};
struct Gang { const char *name; int sells, buys; };
static const Gang GANGS[] = {
    {"Lantern Triads", 2, 5}, {"Mission Saints", 0, 3}, {"Bayview Dockers", 4, 2},
    {"Fog Row Irish", 3, 4}, {"Financial Suits", 5, 4}, {"Hashbury Heads", 1, 2},
};
// district index -> gang (see world.cpp DISTRICTS order)
static const int DGANG[] = {3, 3, 3, 5, 5, 5, 1, 2, 2, 4, 0, 4, 0, 4, 5, 5, 1, 1, 2, 5, 2, 3};
std::vector<Dealer> dealers;
std::vector<Mail> mail;
int stash[NGOODS];
int stashMarked = 0;
int bagCap = 25, who = 0;
std::vector<Bag> carry[CREW];
std::vector<Bag> &mine() { return carry[who]; }
int units(const Bag &b) { int n = 0; for (int i = 0; i < NGOODS; i++) n += b.goods[i]; return n; }
int value(const Bag &b) { int v = b.cash + b.marked; for (int i = 0; i < NGOODS; i++) v += b.goods[i] * GOODS[i].base; return v; }
int valueCarried() { int v = 0; for (auto &b : mine()) v += value(b); return v; }
int have(int g) { int n = 0; for (auto &b : mine()) n += b.goods[g]; return n; }
int capacity() { return MAX_CARRY * bagCap; }
void tidy(std::vector<Bag> &v) { v.erase(std::remove_if(v.begin(), v.end(), [](const Bag &b) { return units(b) == 0 && b.cash == 0 && b.marked == 0; }), v.end()); }
bool addTo(std::vector<Bag> &v, int g) {
    for (auto &b : v) if (units(b) < bagCap) { b.goods[g]++; return true; }
    if ((int)v.size() < MAX_CARRY) { Bag b; b.goods[g] = 1; v.push_back(b); return true; }
    return false;
}
bool addGoods(int g) { return addTo(mine(), g); }
bool takeGoods(int g) {
    for (int i = (int)mine().size() - 1; i >= 0; i--) if (mine()[i].goods[g] > 0) { mine()[i].goods[g]--; tidy(mine()); return true; }
    return false;
}
bool camDead[NCAMS];
static V3 cams[NCAMS];
static float mailClock;

int gangOf(int d, const char **name) { int g = DGANG[d < 0 ? 0 : d % (int)(sizeof DGANG / sizeof DGANG[0])]; if (name) *name = GANGS[g].name; return g; }
int carried() { int n = 0; for (auto &b : mine()) n += units(b); return n; }
void breakCameras() { for (bool &b : camDead) b = true; }   // test harness
int camerasDestroyed() { int n = 0; for (bool b : camDead) n += b; return n; }
float cameraDiscount() { return camerasDestroyed() * 0.004f; }   // up to 40% off, like CTW
int camerasNear(float x, float z, float r) {
    int n = 0;
    for (int i = 0; i < NCAMS; i++) if (!camDead[i]) { float dx = cams[i].x - x, dz = cams[i].z - z; if (dx * dx + dz * dz < r * r) n++; }
    return n;
}

}
V3 camPos(int i) { return econ::cams[i]; }
namespace econ {
void forceMail() { mailClock = 999; }
void init() {
    // dealers: spread over the districts on sidewalks, at least 70 m apart
    for (int k = 0; (int)dealers.size() < NDEALERS && k < 4000; k++) {
        int d = k % world::NTURF;
        if (d == 3 || d == 0) continue; // nobody deals in the middle of the park
        uint32_t h = hash2(k, 77, 5);
        float x = world::DISTRICTS[d].sx + ((h & 1023) / 1023.f - 0.5f) * 700.f;
        float z = world::DISTRICTS[d].sz + (((h >> 10) & 1023) / 1023.f - 0.5f) * 700.f;
        float ox, oz;
        if (!world::nearestCell(x, z, world::C_WALK, 40, ox, oz) || world::districtAt(ox, oz) != d) continue;
        bool clash = false;
        for (auto &o : dealers) if ((o.x - ox) * (o.x - ox) + (o.z - oz) * (o.z - oz) < 70 * 70) { clash = true; break; }
        if (clash) continue;
        const Gang &g = GANGS[DGANG[d]];
        Dealer dl; dl.x = ox; dl.z = oz; dl.h = (h >> 20) % 4 * (PI / 2); dl.district = d;
        // dealers only move street product; electronics + jewelry go to fences
        dl.sells = ((h >> 22) % 10 < 7 ? g.sells : (int)((h >> 24) % 6)) % NDRUGS;
        int buys = g.buys % NDRUGS;
        dl.prefers = buys == dl.sells ? (buys + 1) % NDRUGS : buys;
        dl.extra = (dl.sells + 1 + (h >> 27) % 3) % NDRUGS; if (dl.extra == dl.prefers) dl.extra = (dl.extra + 1) % NDRUGS; if (dl.extra == dl.sells) dl.extra = (dl.extra + 1) % NDRUGS;
        dl.found = false; dl.look = hash32(h + 9);
        dealers.push_back(dl);
    }
    // CCTV: one camera on a signal pole at 100 of the city's signalised junctions
    std::vector<std::pair<uint32_t, int>> cand;
    for (int iz = 0; iz < 48; iz++) for (int ix = 0; ix < 48; ix++) if (world::signalized(ix, iz)) cand.push_back({hash2(ix, iz, 4321), iz * 48 + ix});
    std::sort(cand.begin(), cand.end());
    int n = 0;
    for (auto &c : cand) {
        if (n >= NCAMS) break;
        int ix = c.second % 48, iz = c.second / 48;
        float cx = ix * 96 + 8.f, cz = iz * 96 + 8.f;
        for (int k = 0; k < 4; k++) {
            float x = cx + ((k & 1) ? 10.5f : -10.5f), z = cz + ((k & 2) ? 10.5f : -10.5f);
            if (world::cellAt(x, z) != world::C_WALK) continue;
            cams[n++] = {x, world::height(x, z) + 6.2f, z};
            break;
        }
    }
    for (; n < NCAMS; n++) { cams[n] = {-1000, 0, -1000}; camDead[n] = true; }
}
static float fluct(int d, int g, int salt) { return 0.86f + (hash2(d * 7 + g, day, salt) % 29) / 100.f; }
static Mail *tipFor(int d, int g, bool cheap) {
    for (auto &m : mail) if (m.dealer == d && m.good == g && m.cheap == cheap) return &m;
    return 0;
}
float glut[NDEALERS]; int glutDay = 0;
static void clearGlut() { if (glutDay > day) glutDay = day; for (; glutDay < day; glutDay++) for (float &g : glut) g = std::max(0.f, g - 20); }
void soldHome(int d, int n) { story::sold(n); clearGlut(); if (d >= 0 && d < NDEALERS) glut[d] += n; }
int sellPrice(int d, int g) {
    if (fenceGood(g) || g >= G_WEED) return 0;
    const Dealer &dl = dealers[d];
    Mail *t = tipFor(d, g, true);
    if (!t && g != dl.sells && g != dl.extra) return 0;
    float k = g == dl.sells ? 0.62f : 0.96f;
    if (t) k = 0.33f;
    float p = GOODS[g].base * k * fluct(d, g, 1) * (1.f - cameraDiscount()) * gangs::priceMod(dl.district, false);
    return std::max(1, (int)(p + 0.5f));
}
int buyPrice(int d, int g) {
    if (fenceGood(g)) return 0;
    const Dealer &dl = dealers[d];
    if (g >= G_WEED) {   // everyone has a taste for it, some more than others; it changes every three days
        clearGlut(); float w = 0.7f + (hash2(d * 5 + g, day / 3, 17) % 91) / 100.f, full = d < NDEALERS ? std::max(0.45f, 1 - glut[d] * 0.02f) : 1;
        return std::max(1, (int)(GOODS[g].base * w * full * gangs::priceMod(dl.district, true) + 0.5f));
    }
    float k = g == dl.prefers ? 1.55f : 0.8f;
    if (Mail *t = tipFor(d, g, false)) k = t->mult;
    return std::max(1, (int)(GOODS[g].base * k * fluct(d, g, 2) * gangs::priceMod(dl.district, true) + 0.5f));
}
int nearDealer(float x, float z, float r) {
    for (size_t i = 0; i < dealers.size(); i++) { float dx = dealers[i].x - x, dz = dealers[i].z - z; if (dx * dx + dz * dz < r * r) return (int)i; }
    return -1;
}
void tickDealersFound() {
    for (auto &d : dealers) if (!d.found) {
        float dx = d.x - P.x, dz = d.z - P.z;
        if (dx * dx + dz * dz < 26 * 26) {
            d.found = true;
            int n = 0; for (auto &o : dealers) n += o.found;
            char b[40]; snprintf(b, sizeof b, "DEALER FOUND %d/%d", n, (int)dealers.size()); showPopup(b);
        }
    }
}
void finishDeal(int d, int value) {
    if (value <= 0) return;
    gangs::onDeal(dealers[d].district, value);
    float chance = 0.02f + value / 40000.f - camerasDestroyed() * 0.0015f;
    chance = clampf(chance, 0.01f, 0.3f) + wallet::trailRisk();   // VENMOO paper trail: they've been reading the feed
    if ((rand() % 1000) / 1000.f < chance) {
        police::crime(2, 0, dealers[d].x, dealers[d].z, false);
        showPopup("IT'S A SETUP! COPS!");
    }
}
void destroyCamera(int i) {
    if (i < 0 || camDead[i]) return;
    camDead[i] = true;
    fx::sparks(cams[i]); fx::smoke(cams[i], 0.8f);
    char b[48]; snprintf(b, sizeof b, "CCTV %d/%d  PRICES -%.1f%%", camerasDestroyed(), NCAMS, cameraDiscount() * 100);
    showPopup(b);
}
float rayCamera(float x, float z, float dx, float dz, float maxT, int &idx) {
    float best = -1; idx = -1;
    for (int i = 0; i < NCAMS; i++) {
        if (camDead[i]) continue;
        float px = cams[i].x - x, pz = cams[i].z - z, t = px * dx + pz * dz;
        if (t < 0 || t > maxT) continue;
        float p2 = px * px + pz * pz - t * t;
        if (p2 < 0.9f * 0.9f && (best < 0 || t < best)) { best = t; idx = i; }
    }
    return best;
}
void update(float dt) {
    tickDealersFound();
    // tip-off emails every ~3 game hours
    mailClock += dt;
    float now = day * 1440.f + minutes;
    mail.erase(std::remove_if(mail.begin(), mail.end(), [&](const Mail &m) { return m.expiresDay * 1440.f + m.expiresMin < now; }), mail.end());
    if (mailClock > 180 && !dealers.empty()) {
        mailClock = 0;
        if (rand() % 100 < 65 && mail.size() < 6) {
            Mail m; m.dealer = rand() % dealers.size(); m.good = rand() % NDRUGS; m.cheap = rand() % 2;
            m.mult = 2.2f + (rand() % 60) / 100.f; m.read = false;
            m.expiresDay = day + 2; m.expiresMin = minutes;
            Dealer &d = dealers[m.dealer]; d.found = true;
            const char *where = world::districtName(d.district);
            if (m.cheap) snprintf(m.text, sizeof m.text, "%s dealer is dumping %s cheap", where, GOODS[m.good].name);
            else snprintf(m.text, sizeof m.text, "%s dealer paying big for %s", where, GOODS[m.good].name);
            mail.push_back(m);
            showPopup("NEW EMAIL - START");
        }
    }
}
void drawWorld(float t) {
    // dealers standing on their corners
    for (auto &d : dealers) {
        float dx = d.x - P.x, dz = d.z - P.z; if (dx * dx + dz * dz > 120 * 120) continue;
        peds::drawFixture(d.x, d.z, d.h + sinf(t * 0.7f + d.x) * 0.4f, d.look);
    }
    // CCTV cameras with a blinking record light
    static MeshBuilder m; static VtxVec glow; m.clear(); glow.clear();
    bool on = fmodf(t, 1.2f) < 0.6f;
    for (int i = 0; i < NCAMS; i++) {
        if (camDead[i]) continue;
        V3 c = cams[i]; float dx = c.x - P.x, dz = c.z - P.z; if (dx * dx + dz * dz > 130 * 130) continue;
        m.box(c.x - 0.45f, c.y - 0.25f, c.z - 0.25f, c.x + 0.45f, c.y + 0.25f, c.z + 0.25f, rgb(210, 210, 205));
        m.box(c.x + 0.45f, c.y - 0.15f, c.z - 0.15f, c.x + 0.7f, c.y + 0.15f, c.z + 0.15f, rgb(30, 30, 35));
        if (on) { float r = 0.9f; Vtx q[6] = {{c.x-r,c.y+.3f,c.z-r,0,0,255,40,40,230},{c.x+r,c.y+.3f,c.z-r,1,0,255,40,40,230},{c.x+r,c.y+.3f,c.z+r,1,1,255,40,40,230},
                                              {c.x-r,c.y+.3f,c.z-r,0,0,255,40,40,230},{c.x+r,c.y+.3f,c.z+r,1,1,255,40,40,230},{c.x-r,c.y+.3f,c.z+r,0,1,255,40,40,230}};
                  glow.insert(glow.end(), q, q + 6); }
    }
    drawArrays(m.v.data(), (int)m.v.size());
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    drawArrays(glow.data(), (int)glow.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
}
}
