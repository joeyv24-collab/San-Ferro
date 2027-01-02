// Driving with style. Near misses, big air and flat-out runs chain into a combo: the more kinds you mix the higher the multiplier, and it only
// pays when you bring it home. Drifting isn't in it: that's its own reward. The nitro bottle fills by itself while you're not using it.
#include "act.h"
#include "hud.h"
#include "audio.h"

namespace flow {
static float bottle = 0.35f, pts = 0, holdT = 0, driftT = 0, airT = 0, fastT = 0, lastHp = 100, flashT = 0, paidT = 0, lossT = 0, soundT = 0; static int mult = 0, chain = 0, best = 0, paid = 0;
static unsigned kinds = 0; static char trick[40] = ""; static uint32_t myCar = 0; static bool everUsed = false, burning = false, empty = false;
enum { K_NEAR = 1, K_ONCOMING = 2, K_DRIFT = 4, K_AIR = 8, K_FAST = 16, K_COP = 32, K_WHEEL = 64 };
struct Pass { uint32_t id; float t; bool hit; }; static std::vector<Pass> passes;   // cars just missed: it only counts once you're clear of them
struct Seen { uint32_t id; float t; }; static std::vector<Seen> seen;
static const float HOLD = 3.6f;

static float restT = 9, farWheel = 0;
static void add(int kind, float p, const char *name) {
    kinds |= kind; chain++; mult = 0; for (unsigned k = kinds; k; k >>= 1) mult += k & 1; mult = std::min(8, mult + chain / 4);
    pts += p; holdT = HOLD; flashT = 1; snprintf(trick, sizeof trick, "%s", name); if (kind != K_NEAR && kind != K_ONCOMING && kind != K_COP) audio::ui(0);
}
static void lose(bool crash) { if (crash && pts * mult > 60) { lossT = 1.6f; audio::ui(2); } pts = 0; mult = 0; chain = 0; kinds = 0; holdT = 0; }
static void bank() {
    int cash = (int)(pts * mult * 0.5f); if (cash > 2500) cash = 2500; cash = cash / 5 * 5;
    if (cash >= 20) { wallet::earn(cash); paid = cash; paidT = 2.2f; audio::ui(1); if (cash > best) { if (best > 0 && cash >= 300) { char b[48]; snprintf(b, sizeof b, "BEST COMBO YET: $%d", cash); showPopup(b); } best = cash; } }
    lose(false);
}
void update(float dt, const Input &in) {
    if (flashT > 0) flashT -= dt * 3; if (paidT > 0) paidT -= dt; if (lossT > 0) lossT -= dt;
    burning = false;
    if ((restT += dt) > 1.2f) bottle = std::min(1.f, bottle + dt / 16.f);
    if (P.car < 0 || P.passenger || isBoat(cars[P.car].type) || cars[P.car].type == CAR_TRAM) { if (pts > 0) bank(); driftT = airT = fastT = 0; passes.clear(); if (P.car < 0) myCar = 0; return; }
    Car &c = cars[P.car]; float sp = sqrtf(c.vx * c.vx + c.vz * c.vz), top = CAR_TYPES[c.type].top;
    if (c.id != myCar) { myCar = c.id; lastHp = c.health; passes.clear(); driftT = 0; if (pts > 0) bank(); static int told_[2] = {0, 0}; int &told = told_[isBike(c.type)]; if (told < 2 && (!everUsed || isBike(c.type)) && (!story::lesson() || !strcmp(story::title(), "SUNDAY DRIVER"))) { told++; char b[72]; snprintf(b, sizeof b, isBike(c.type) ? "HOLD %s: UP ON ONE WHEEL" : "HOLD %s: NITRO. IT REFILLS BY ITSELF", controls::label(B_CIRCLE, true)); showPopup(b); } }
    if (c.health < lastHp - 3.5f) driftT = 0;
    if (c.health < lastHp - 3.5f && pts > 0) { lose(true); for (auto &p : passes) p.hit = true; }   // that was not style
    static float hurtT = 0; if (hurtT > 0) hurtT -= dt; if (c.health < lastHp - 0.4f) hurtT = 0.7f; if (hurtT > 0) for (auto &p : passes) p.hit = true;                              // a scrape isn't a miss
    lastHp = c.health;
    for (auto &s : seen) s.t -= dt; seen.erase(std::remove_if(seen.begin(), seen.end(), [](const Seen &s) { return s.t <= 0; }), seen.end());
    // near misses: something moving goes by within a metre and a bit of the paint
    if (sp > 15 && !c.air) {
        float fx = c.vx / sp, fz = c.vz / sp;
        for (auto &o : cars) {
            if (&o == &c || o.wrecked || !o.hasDriver) continue; float dx = o.x - c.x, dz = o.z - c.z; if (dx * dx + dz * dz > 64) continue;
            float along = dx * fx + dz * fz, side = fabsf(dx * fz - dz * fx), rel = sqrtf((c.vx - o.vx) * (c.vx - o.vx) + (c.vz - o.vz) * (c.vz - o.vz));
            float ca = fabsf(cosf(o.h - atan2f(fx, fz))), half = CAR_TYPES[o.type].wid / 2 * ca + CAR_TYPES[o.type].len / 2 * (1 - ca), gap = side - half - CAR_TYPES[c.type].wid / 2;
            if (fabsf(along) > 3.2f || gap > 1.5f || rel < 9) continue;
            bool known = false; for (auto &s : seen) if (s.id == o.id) { known = true; s.t = 2.5f; } if (known) continue;
            seen.push_back({o.id, 2.5f}); passes.push_back({o.id, 0.35f, false});
        }
    }
    for (size_t i = 0; i < passes.size();) {
        Pass &p = passes[i]; p.t -= dt; if (p.t > 0) { i++; continue; }
        if (!p.hit) if (Car *o = carById(p.id)) {
            float vv = o->vx * c.vx + o->vz * c.vz, os = sqrtf(o->vx * o->vx + o->vz * o->vz); bool head = os > 3 && vv < -0.5f * os * sp;
            if (o->cop && police::stars() > 0) add(K_COP, 45, "SLIPPED THE COPS"); else if (head) add(K_ONCOMING, 40, "ONCOMING"); else add(K_NEAR, 25, "NEAR MISS"); if (!o->cop) audio::nearMiss(o->id, o->x, o->z);
        }
        passes.erase(passes.begin() + i);
    }
    if (c.air) airT += dt; else { if (airT > 0.55f) { char b[40]; snprintf(b, sizeof b, "AIR %.1fs", airT); add(K_AIR, 30 + airT * 55, b); } airT = 0; }
    if (sp > top * 0.93f && !c.air) { if ((fastT += dt) > 3) { fastT = 0; add(K_FAST, 30, "FLAT OUT"); } } else fastT = std::max(0.f, fastT - dt * 2);
    if (pts > 0 && driftT <= 0 && !c.air && (holdT -= dt) <= 0) bank();
    // the front wheel: how long it's been up, and how far that got you
    { static float up = 0, far_ = 0; if (isBike(c.type) && c.wheelie > 0.22f) { up += dt; far_ += sp * dt; } else if (up > 0) { if (up > 1.1f && c.wheelie < 0.22f) { char b[48]; snprintf(b, sizeof b, "WHEELIE %d FT", (int)(far_ * 3.28f / 2)); add(K_WHEEL, 25 + up * 35, b); if (far_ > farWheel) { if (farWheel > 30) { snprintf(b, sizeof b, "YOUR LONGEST WHEELIE: %d FT", (int)(far_ * 3.28f / 2)); showPopup(b); } farWheel = far_; } } up = far_ = 0; } }
    // nitro
    bool want = (in.held & B_CIRCLE) && !P.hide && fabsf(c.vx * sinf(c.h) + c.vz * cosf(c.h)) > 2.5f && !c.wrecked && c.health > 0 && !c.air; if (!want) empty = false;
    if (want && (in.pressed & B_CIRCLE) && bottle < 0.06f) { showPopup(isPedal(c.type) ? "OUT OF BREATH" : "NITRO'S EMPTY - GIVE IT A FEW SECONDS"); empty = true; }
    if (want && bottle > 0 && !empty) {
        burning = true; if (!isBike(c.type)) everUsed = true; restT = 0; bottle -= dt * (isBike(c.type) ? 0.20f : 0.30f); if (bottle <= 0) { bottle = 0; empty = true; }
        if (!isPedal(c.type)) {
        if ((soundT -= dt) <= 0) { soundT = 0.05f; } audio::hose(); shakeCamera(0.05f);
        float L = CAR_TYPES[c.type].len / 2, W = CAR_TYPES[c.type].wid * 0.27f, sx = sinf(c.h), cz = cosf(c.h);
        for (int s = -1; s <= 1; s += 2) { V3 p = {c.x - sx * (L + 0.15f) + cz * W * s, c.y + 0.55f, c.z - cz * (L + 0.15f) - sx * W * s}; if (isBike(c.type)) { if (s < 0) continue; p.y += 0.25f; } fx::fire(p, isBike(c.type) ? 0.38f : 0.55f); if (rand() & 1) fx::sparks(p); } }
    }
}
float boost(const Car &c) { return c.nos > 0 ? 1.f : burning && P.car >= 0 && &cars[P.car] == &c ? 1.f : 0.f; }
bool active() { return burning; }
void hud() {
    bool drive = P.car >= 0 && !P.passenger && !isBoat(cars[P.car].type);
    if (drive) {   // the bottle: blue bar under the car's health
        float x = 40, y = 92, w = 150; vit(x, y);
        RGB f = burning ? mix(rgb(120, 230, 255), rgb(255, 255, 255), 0.5f + 0.5f * sinf(minutes * 60)) : bottle < 0.06f ? rgb(96, 78, 68) : rgb(70, 190, 255); hud::vitalBar(x, y, w, bottle, 0, f, 255);
    }
    float cx = SCREEN_W / 2; char b[64];
    if (pts > 0) {
        float y = story::lesson() ? 98 : 78, k = clampf(flashT, 0, 1); snprintf(b, sizeof b, "%s", trick);
        text2D(cx - textWidth(b, 2.2f) / 2, y, b, 2.2f, mix(rgb(255, 255, 255), rgb(255, 230, 90), k), 255, 0.12f);
        if (pts > 0) {
            snprintf(b, sizeof b, "%d", (int)pts); char m[8]; snprintf(m, sizeof m, "X%d", mult); float s = 4 + k * 0.7f, s2 = 3.f, tw = textWidth(b, s) + 10 + textWidth(m, s2), x = cx - tw / 2;
            static const RGB MC[] = {{255, 255, 255}, {255, 255, 255}, {120, 230, 255}, {120, 255, 150}, {255, 230, 90}, {255, 160, 60}, {255, 90, 90}, {255, 90, 200}, {200, 120, 255}};
            text2D(x, y + 22, b, s, rgb(255, 255, 255), 255, 0.15f); text2D(x + textWidth(b, s) + 10, y + 29, m, s2, MC[std::min(mult, 8)], 255, 0.15f);
            rect2D(cx - 60, y + 58, 120, 5, hud::INK, 200); rect2D(cx - 59, y + 59, 118 * clampf(holdT / HOLD, 0, 1), 3, MC[std::min(mult, 8)]);
        }
    } else if (paidT > 0) { snprintf(b, sizeof b, "STYLE +$%d", paid); float a = clampf(paidT / 0.5f, 0, 1); text2D(cx - textWidth(b, 3) / 2, 92 - (2.2f - paidT) * 8, b, 3, rgb(130, 255, 140), (uint8_t)(255 * a), 0.15f); }
    else if (lossT > 0) { const char *s = "WIPED OUT - COMBO LOST"; text2D(cx - textWidth(s, 2.2f) / 2, 96, s, 2.2f, rgb(255, 100, 90), (uint8_t)(255 * clampf(lossT / 0.5f, 0, 1)), 0.12f); }
}
void vit(float x, float y) { circle2D(x - 13, y + 5, 11.5f, hud::INK, 255, 16); circle2D(x - 13, y + 5, 9.5f, rgb(50, 130, 230), 255, 16); text2D(x - 17.5f, y, "N", 1.6f, rgb(255, 255, 255), 255, 0, false); }
void save(ByteW &w) { w.put(best); w.put(bottle); }   // (the longest wheelie lasts till you turn it off)
void load(ByteR &r) { int b = r.get<int>(); float f = r.get<float>(); if (r.ok) { best = b; bottle = clampf(f, 0, 1); } }
int bestCombo() { return best; }
bool debug(const char *s) {
    if (!strcmp(s, "nitro")) { bottle = 1; return true; }
    float off; if (sscanf(s, "oncoming %f", &off) == 1 && P.car >= 0) {   // test harness: something coming the other way, this far to the side
        Car &c = cars[P.car]; Car o; o.type = CAR_FEROCE; o.color = 2; o.h = wrapAngle(c.h + PI); o.x = c.x + sinf(c.h) * 45 + cosf(c.h) * off; o.z = c.z + cosf(c.h) * 45 - sinf(c.h) * off; o.y = world::height(o.x, o.z);
        o.vx = sinf(o.h) * 12; o.vz = cosf(o.h) * 12; o.ai = AI_IDLE; o.crewOut = 1; o.hasDriver = true; addCar(o); return true; }
    if (!strcmp(s, "flowstat")) { printf("FLOW pts %.0f x%d chain %d best %d bottle %.2f trick %s\n", pts, mult, chain, best, bottle, trick); fflush(stdout); return true; }
    return false;
}
}
