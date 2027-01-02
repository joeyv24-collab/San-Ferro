// The city's signs: shop awnings, blade signs, rooftop and roadside billboards, posters, bus shelter ads, the robbable stores'
// own fronts and the petrol stations. Included by world.cpp (it builds into the same chunk meshes), art from tools/mksigns.py.
// Everything finds its own spot from boxes, lots, cells and store layouts, never from fixed coordinates, and skips quietly.
// A sign is one textured quad. Its vertex alpha is how brightly it's lit: ignored by day, used by the additive pass at night.
#include "signdata.h"
static int signFar = 0; static GLuint signTex[2][2];   // [page][0 full, 1 half size for the high camera]: no mipmaps, so signs don't sparkle from a car
static std::vector<uint8_t> signPx[2][2]; static int signJob = -1;   // unpacked by the reader thread, handed to the graphics chip by whoever first hangs one up
static void unpackSigns(void *) {
    long n = 0; uint8_t *f = (uint8_t *)plat_read("signs.bin", &n); if (!f) return; uint32_t cnt = 0; bool ok = n > 8 && !memcmp(f, "SFSG", 4); if (ok) memcpy(&cnt, f + 4, 4);
    for (int page = 0; page < 2 && ok; page++) {
        auto &px = signPx[page][0], &hf = signPx[page][1]; px.assign(1024 * 1024 * 4, 255); hf.resize(512 * 512 * 4); long at = 8;
        for (uint32_t i = 0; i < cnt && ok; i++) {
            uint16_t h[5]; if (at + 778 > n) { ok = false; break; } memcpy(h, f + at, 10); const uint8_t *pal = f + at + 10, *ix = pal + 768; long k = (long)h[3] * h[4];
            if (h[0] > 1 || h[1] + h[3] > 1024 || h[2] + h[4] > 1024 || at + 778 + k > n) { ok = false; break; }
            if (h[0] == page) { uint32_t c4[256]; for (int c = 0; c < 256; c++) { const uint8_t q[4] = {pal[c * 3], pal[c * 3 + 1], pal[c * 3 + 2], 255}; memcpy(&c4[c], q, 4); } for (int y = 0; y < h[4]; y++) { uint8_t *o = &px[((h[2] + y) * 1024 + h[1]) * 4]; for (int x = 0; x < h[3]; x++, o += 4) memcpy(o, &c4[*ix++], 4); } }
            at += 778 + k;
        }
        if (!ok) { px.clear(); hf.clear(); break; }
        for (int y = 0; y < 512; y++) { const uint8_t *p = &px[y * 2 * 4096]; uint8_t *o = &hf[y * 2048]; for (int x = 0; x < 512; x++, p += 8, o += 4) { uint32_t a, b, c, d; memcpy(&a, p, 4); memcpy(&b, p + 4, 4); memcpy(&c, p + 4096, 4); memcpy(&d, p + 4100, 4); const uint32_t M = 0x00FF00FF, e = ((a & M) + (b & M) + (c & M) + (d & M) + 0x00020002) >> 2 & M, f_ = ((a >> 8 & M) + (b >> 8 & M) + (c >> 8 & M) + (d >> 8 & M) + 0x00020002) >> 2 & M, w = e | f_ << 8; memcpy(o, &w, 4); } }   // the mean of four, two colours at a time
    }
    free(f);
}
static bool signsHere() { return signJob >= 0 && fetch::done(signJob); }   // has the reader got them? Not one street's started before: it would go up with its shop signs missing
void wantSigns() { if (signJob < 0) signJob = fetch::job(unpackSigns, 0); }
static void loadSigns() {
    wantSigns(); fetch::wait(signJob); for (int page = 0; page < 2; page++) for (int k = 0; k < 2; k++) { auto &p = signPx[page][k]; if (p.empty()) continue; signTex[page][k] = makeTexture(1024 >> k, 1024 >> k, p.data(), true, false); std::vector<uint8_t>().swap(p); }
}
static bool signsReady() { static int s = 0; if (!s) { s = 1; loadSigns(); } return signTex[1][1] != 0; }
// pale boards need less light behind them
static void signQuad(Gen &g, int id, V3 bl, V3 br, V3 tr, V3 tl, int lit = 150, float k = 1) {
    const SignArt &s = SIGNS[id]; lit = (int)(lit * (1.1f - 0.55f * (s.bg.r + s.bg.g + s.bg.b) / 765.f)); if (lit > 255) lit = 255; const float q = 1 / 1024.f; int c = (int)(255 * k);
    g.sign[s.page].quad(bl, br, tr, tl, rgb(c, c, c), (uint8_t)lit, (s.x + 1) * q, (s.y + 1) * q, (s.x + s.w - 1) * q, (s.y + s.h - 1) * q);
}
// lying flat, read by someone looking along up
static void flatSign(Gen &g, int id, float x, float z, V2 up, float w, float h, float y, int lit, float k = 1) {
    V2 r = {-up.z, up.x}; auto p = [&](float a, float b) { return V3{x + r.x * a * w / 2 + up.x * b * h / 2, y, z + r.z * a * w / 2 + up.z * b * h / 2}; };
    signQuad(g, id, p(-1, -1), p(1, -1), p(1, 1), p(-1, 1), lit, k);
}
static V2 fpt2(const Face &f, float a, float d) { return {f.o.x + f.u.x * a + f.n.x * d, f.o.z + f.u.z * a + f.n.z * d}; }
// a panel standing square to a face (blade signs, shelter ends): readable from both sides along the street
static void crossPanel(Gen &g, const Face &f, float a, float t, float d0, float d1, float y0, float y1, int id, int lit, RGB edge) {
    fbox(g.op, f, a - t + 0.02f, a + t - 0.02f, d0 - 0.05f, d1 + 0.05f, y0 - 0.05f, y1 + 0.05f, edge);
    if (f.u.x * f.n.z - f.u.z * f.n.x < 0) std::swap(d0, d1);   // curb frames run the other way round
    signQuad(g, id, fpt(f, a + t, d1, y0), fpt(f, a + t, d0, y0), fpt(f, a + t, d0, y1), fpt(f, a + t, d1, y1), lit, 0.96f);
    signQuad(g, id, fpt(f, a - t, d0, y0), fpt(f, a - t, d1, y0), fpt(f, a - t, d1, y1), fpt(f, a - t, d0, y1), lit, 0.96f);
}
// a board that leans back so the camera can read it: bottom edge at (d, y), w along the face, h up its own slope
static void leanBoard(Gen &g, const Face &f, float a0, float a1, float d, float y, float h, float tilt, RGB back, float th = 0.3f) {
    float s = sinf(tilt), c = cosf(tilt); auto p = [&](float a, float v, float in) { return fpt(f, a, d - v * s - in * c, y + v * c - in * s); };
    g.op.quad(p(a0, 0, 0.02f), p(a1, 0, 0.02f), p(a1, h, 0.02f), p(a0, h, 0.02f), back);
    g.op.quad(p(a0, h, 0), p(a1, h, 0), p(a1, h, th), p(a0, h, th), shade(back, 1.25f)); g.op.quad(p(a1, 0, th), p(a0, 0, th), p(a0, h, th), p(a1, h, th), shade(back, 0.5f));
    g.op.quad(p(a1, 0, 0), p(a1, 0, th), p(a1, h, th), p(a1, h, 0), shade(back, 0.7f)); g.op.quad(p(a0, 0, th), p(a0, 0, 0), p(a0, h, 0), p(a0, h, th), shade(back, 0.7f));
    g.op.quad(p(a0, h - 0.1f, -0.01f), p(a1, h - 0.1f, -0.01f), p(a1, h, -0.01f), p(a0, h, -0.01f), INK);
}
static void leanSign(Gen &g, int id, const Face &f, float a0, float a1, float d, float y, float h, float tilt, int lit) {
    float s = sinf(tilt), c = cosf(tilt), o = 0.03f; auto p = [&](float a, float v) { return fpt(f, a, d - v * s + o * c, y + v * c + o * s); };
    signQuad(g, id, p(a0, 0), p(a1, 0), p(a1, h), p(a0, h), lit);
}
// ---- who trades where
static const short SHOP[19][8] = {
    {SG_TOURIST_TRAP, SG_BEAN_COUNTERS, SG_SCRAM, SG_KALE_ME_NOW, SG_TOURIST_TRAP, SG_WOOF_OVER_HEADS, SG_SOUR_LOSER, SG_NAMASTAY_RICH},
    {SG_FOGGEDABOUTIT, SG_DIM_N_DIMMER, SG_DIRTY_MONEY, SG_SOUR_LOSER, SG_BALD_SPOT, SG_BALLS_DEEP_BOBA, SG_CLOSET_N_CO, SG_HIGH_STREET},
    {SG_BALLS_DEEP_BOBA, SG_FOGGEDABOUTIT, SG_WOOF_OVER_HEADS, SG_DIRTY_MONEY, SG_BEAN_COUNTERS, SG_CRACK_HOUSE, SG_SOUR_LOSER, SG_PLAQUE_MARKET},
    {SG_KALE_ME_NOW, SG_BEAN_COUNTERS, SG_SCRAM, SG_HIGH_STREET, SG_SOUR_LOSER, SG_NAMASTAY_RICH, SG_WOOF_OVER_HEADS, SG_TOURIST_TRAP},
    {SG_HIGH_STREET, SG_SECOND_HAND, SG_NAMASTAY_RICH, SG_CRACK_HOUSE, SG_BUZZ_WORD, SG_BEAN_COUNTERS, SG_KALE_ME_NOW, SG_HAPPY_ENDINGS},
    {SG_NAMASTAY_RICH, SG_WOOF_OVER_HEADS, SG_BEAN_COUNTERS, SG_CLOSET_N_CO, SG_KALE_ME_NOW, SG_PLAQUE_MARKET, SG_FOGGEDABOUTIT, SG_SOUR_LOSER},
    {SG_HOLY_FRIJOLE, SG_TENDER_LOINS, SG_BAIL_MARY, SG_BALD_SPOT, SG_LIQUID_ASSET, SG_DIRTY_MONEY, SG_BALLS_DEEP_BOBA, SG_CRACK_HOUSE},
    {SG_BAIL_MARY, SG_GOT_CRABS, SG_DIRTY_MONEY, SG_CRACK_HOUSE, SG_LIQUID_ASSET, SG_TENDER_LOINS, SG_BARE_MARKET, SG_SCRAM},
    {SG_DISRUPTLY, SG_BARE_MARKET, SG_SCRAM, SG_BEAN_COUNTERS, SG_SYNERGR, SG_CLOSET_N_CO, SG_KALE_ME_NOW, SG_CRACK_HOUSE},
    {SG_SYNERGR, SG_BEAN_COUNTERS, SG_KALE_ME_NOW, SG_LIQUID_ASSET, SG_DISRUPTLY, SG_PLAQUE_MARKET, SG_CLOSET_N_CO, SG_FOGGEDABOUTIT},
    {SG_DIM_N_DIMMER, SG_MISFORTUNE, SG_WET_NOODLE, SG_BALLS_DEEP_BOBA, SG_HAPPY_ENDINGS, SG_PLAQUE_MARKET, SG_TOURIST_TRAP, SG_DIM_N_DIMMER},
    {SG_NAMASTAY_RICH, SG_CLOSET_N_CO, SG_LIQUID_ASSET, SG_WOOF_OVER_HEADS, SG_BEAN_COUNTERS, SG_SOUR_LOSER, SG_PLAQUE_MARKET, SG_FOGGEDABOUTIT},
    {SG_GOT_CRABS, SG_TOURIST_TRAP, SG_SOUR_LOSER, SG_LUSTY_LADLE, SG_GOT_CRABS, SG_SCRAM, SG_BEAN_COUNTERS, SG_TOURIST_TRAP},
    {SG_LUSTY_LADLE, SG_BARE_MARKET, SG_SOUR_LOSER, SG_BUZZ_WORD, SG_LIQUID_ASSET, SG_HAPPY_ENDINGS, SG_BEAN_COUNTERS, SG_BALD_SPOT},
    {SG_KALE_ME_NOW, SG_NAMASTAY_RICH, SG_PLAQUE_MARKET, SG_WOOF_OVER_HEADS, SG_SCRAM, SG_BEAN_COUNTERS, SG_LIQUID_ASSET, SG_CLOSET_N_CO},
    {SG_LIQUID_ASSET, SG_SECOND_HAND, SG_BALD_SPOT, SG_TENDER_LOINS, SG_SOUR_LOSER, SG_HOLY_FRIJOLE, SG_BUZZ_WORD, SG_BAIL_MARY},
    {SG_BALLS_DEEP_BOBA, SG_DIRTY_MONEY, SG_FOGGEDABOUTIT, SG_WET_NOODLE, SG_CRACK_HOUSE, SG_WOOF_OVER_HEADS, SG_BALD_SPOT, SG_SCRAM},
    {SG_DIRTY_MONEY, SG_HOLY_FRIJOLE, SG_DIM_N_DIMMER, SG_LIQUID_ASSET, SG_BAIL_MARY, SG_CRACK_HOUSE, SG_BALD_SPOT, SG_TENDER_LOINS},
    {SG_SCRAM, SG_BEAN_COUNTERS, SG_TENDER_LOINS, SG_DISRUPTLY, SG_LIQUID_ASSET, SG_WOOF_OVER_HEADS, SG_SYNERGR, SG_KALE_ME_NOW}};
static int pick4(uint32_t h, int a, int b, int c, int d) { const int v[4] = {a, b, c, d}; return v[h & 3]; }
static int bladeFor(int di, uint32_t h) {
    if (di == 10) return pick4(h, SG_NOODLES, SG_MASSAGE, SG_PSYCHIC, SG_BAR);
    if (di == 6 || di == 15) return pick4(h, SG_TACOS, SG_LOANS, SG_TATTOO, SG_LIQUOR);
    if (di == 12 || di == 14) return pick4(h, SG_DONUTS, SG_HOTEL, SG_BAR, SG_DONUTS);
    if (di == 8 || di == 13 || di == 7 || di == 18) return pick4(h, SG_XXX, SG_BAR, SG_HOTEL, SG_LOANS);
    if (di == 4) return pick4(h, SG_PSYCHIC, SG_TATTOO, SG_DONUTS, SG_BAR);
    return pick4(h, SG_HOTEL, SG_BAR, SG_DONUTS, SG_MASSAGE);
}
static int boardFor(int di, uint32_t h) {
    static const short ALL[15] = {SG_BRIDGE, SG_AFFORD, SG_WAYNO, SG_BABY, SG_FIRED, SG_BUTT, SG_BOBA, SG_SLIP, SG_FOG, SG_PILL, SG_CUTE, SG_BARE, SG_SHOEBOX, SG_BISON, SG_SEALION};
    if ((h >> 8) % 5 >= 3) return ALL[(h >> 12) % 14];
    switch (di) {
    case 8: case 9: case 18: return pick4(h, SG_FIRED, SG_CUTE, SG_SHOEBOX, SG_PILL);
    case 10: case 13: return pick4(h, SG_BOBA, SG_BARE, SG_PILL, SG_BUTT);
    case 12: case 14: return pick4(h, SG_SEALION, SG_BRIDGE, SG_WAYNO, SG_SEALION);
    case 6: case 15: return pick4(h, SG_BABY, SG_SLIP, SG_BUTT, SG_AFFORD);
    case 7: return pick4(h, SG_SLIP, SG_BARE, SG_PILL, SG_BRIDGE);
    case 0: case 3: case 4: case 5: return pick4(h, SG_BISON, SG_BABY, SG_BRIDGE, SG_BISON);
    default: return pick4(h, SG_FOG, SG_AFFORD, SG_BRIDGE, SG_WAYNO);
    }
}
static bool isRoad(uint8_t c) { return drivable(c); }
static bool clearGround(float x, float z) { int cx = (int)(x / CELL), cz = (int)(z / CELL); return cx >= 0 && cz >= 0 && cx < NC && cz < NC && !over[cz * NC + cx] && !city::reserved(x, z); }   // no winding drive over it, no landmark on it
// ---- shop awnings: the brand on a steep canvas awning, scalloped edge below. False = no art, the caller draws the plain one.
struct ShopMark { float x, z; int id; };
static std::vector<ShopMark> shopMarks;   // this block's shops: neighbours are never the same brand, and posters keep off their windows
static bool shopSign(Gen &g, const Face &f, float a0, float a1, float gy, int di, int seg, float bay = 0) {   // bay: how far the house's upper floor sticks out
    if (!signsReady() || di < 0 || a1 - a0 < 4.5f) return false;
    static uint32_t turn = 0; uint32_t h = hash2((int)(f.o.x * 2), (int)(f.o.z * 2), 6161); if (shopMarks.empty()) turn = h; V3 m = fpt(f, (a0 + a1) / 2, 0, 0); int id = 0;
    for (int t = 0; t < 4; t++) { id = SHOP[di % 19][(turn + shopMarks.size() + t) & 7]; bool used = false; for (auto &q : shopMarks) if (q.id == id && fabsf(q.x - m.x) + fabsf(q.z - m.z) < 32) used = true; if (!used) break; }
    h = hash2((int)h, seg, 5);
    shopMarks.push_back({m.x, m.z, id});
    if (h % 11 == 3 && !bay) {   // or nobody does: sheets of paper over the windows
        fquad(g.op, f, a0, a1, 0.12f, gy + 0.3f, gy + 2.6f, rgb(186, 160, 120)); float q = a0 + 0.5f + (h >> 8) % 100 / 100.f * (a1 - a0 - 3.6f); signQuad(g, SG_LEASE, fpt(f, q, 0.15f, gy + 0.42f), fpt(f, q + 2.7f, 0.15f, gy + 0.42f), fpt(f, q + 2.7f, 0.15f, gy + 2.45f), fpt(f, q, 0.15f, gy + 2.45f), 0); return true;
    }
    float L = a1 - a0, s = std::min(2.15f, L / 4), w = s * 4, tilt = bay ? 0.9f : 0.80f, am = (a0 + a1) / 2, y1 = gy + (bay ? 2.2f : 2.75f), d0 = 0.05f + bay, d1 = d0 + s * sinf(tilt), y0 = y1 + s * cosf(tilt);
    int lit = h % 9 == 0 ? 0 : 120 + (int)(h >> 5) % 70; RGB bg = SIGNS[id].bg, edge = shade(bg, 0.72f);
    if (lit) { V3 p = fpt(f, a0, 0.1f, 0); if (g.spills.empty() || fabsf(g.spills.back().a.x - p.x) + fabsf(g.spills.back().a.z - p.z) > 1.5f) spill(g, f, a0, a1, mix(rgb(255, 206, 130), bg, 0.45f)); }   // a lit awning colours the pavement under it
    if (L > w + 0.1f) for (int e = 0; e < 2; e++) { float p = e ? am + w / 2 : a0, q = e ? a1 : am - w / 2; g.op.quad(fpt(f, p, d1, y1), fpt(f, q, d1, y1), fpt(f, q, d0, y0), fpt(f, p, d0, y0), bg); }
    signQuad(g, id, fpt(f, am - w / 2, d1, y1), fpt(f, am + w / 2, d1, y1), fpt(f, am + w / 2, d0, y0), fpt(f, am - w / 2, d0, y0), lit);
    g.op.tri(fpt(f, a1, d1, y1), fpt(f, a1, d0, y1), fpt(f, a1, d0, y0), edge); g.op.tri(fpt(f, a0, d0, y1), fpt(f, a0, d1, y1), fpt(f, a0, d0, y0), edge);   // closed ends
    int n = (h & 1) ? std::max(3, (int)(L / 1.3f)) : 1; RGB alt = bg.r + bg.g + bg.b > 420 ? shade(bg, 0.6f) : rgb(245, 240, 225);
    for (int i = 0; i < n; i++) fquad(g.op, f, a0 + L * i / n, a0 + L * (i + 1) / n, d1, y1 - ((i & 1) ? 0.34f : 0.42f), y1, (i & 1) ? alt : edge);   // striped valance
    fquad(g.op, f, a0, a1, d1 + 0.01f, y1 - 0.05f, y1 + 0.04f, INK);
    return true;
}
static void bladeSign(Gen &g, const Face &f, float a, float y0, float top, int id) {
    float h = std::min(top - y0, 6.4f); if (h < 3.4f) return; float w = h / 3;
    crossPanel(g, f, a, 0.14f, 0.35f, 0.35f + w, y0, y0 + h, id, 235, shade(SIGNS[id].bg, 0.7f));
    for (float y : {y0 + h * 0.2f, y0 + h * 0.8f}) fbox(g.op, f, a - 0.06f, a + 0.06f, 0, 0.4f, y, y + 0.12f, INK);
}
// ---- what stands in front of a wall: true when it looks straight onto a sidewalk with a street behind it
static bool onStreet(const Face &f, float a, bool wantRoad = false) {
    bool walk = false;
    for (float d = 1; d < 5; d += 1.5f) { V3 p = fpt(f, a, d, 0); uint8_t c = cellAt(p.x, p.z); if (c == C_WALK) { walk = true; break; } if (c != C_LOT) return false; }
    if (!walk) return false; if (!wantRoad) return true;
    for (float d = 8; d < 16; d += 4) { V3 p = fpt(f, a, d, 0); if (isRoad(cellAt(p.x, p.z))) return true; } return false;
}
// ---- rooftops: billboards on steel legs, and the odd ad painted right across the roof. Runs before dressBlock so the roof stays clear for them.
static V2 streetWay(const Box &b, uint32_t h);
static void rooftopBoard(Gen &g, const Box &b, int k, int id, float w) {   // b: the slab of roof it stands on
    Face f = boxFace(b, k); float h = w / 2, tilt = 0.56f, y = b.top + 1.5f, d = -0.9f, a0 = (f.len - w) / 2, a1 = a0 + w, s = sinf(tilt), c = cosf(tilt); RGB steel = rgb(58, 56, 68);
    {   // its shadow on the roof
        float x0 = 1e9f, z0 = 1e9f, x1 = -1e9f, z1 = -1e9f; for (float a : {a0, a1}) for (float q : {d, d - h * s}) { V3 p = fpt(f, a, q, 0); x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
        OnRoof here(g, b.x0 + 0.6f, b.z0 + 0.6f, b.x1 - 0.6f, b.z1 - 0.6f); roofShadow(g, x0, z0, x1, z1, 1.3f + h * c * 0.8f, b.top + 0.07f);
    }
    leanBoard(g, f, a0 - 0.25f, a1 + 0.25f, d + 0.1f, y - 0.22f, h + 0.44f, tilt, rgb(70, 66, 80), 0.35f); leanSign(g, id, f, a0, a1, d + 0.12f, y, h, tilt, 205);
    for (int i = 0; i < 3; i++) {   // legs and back stays
        float a = lerpf(a0 + 0.8f, a1 - 0.8f, i / 2.f); fbox(g.op, f, a - 0.12f, a + 0.12f, d - 0.5f, d - 0.26f, b.top, y + 0.4f, steel); fbox(g.op, f, a - 0.1f, a + 0.1f, d - h * s - 0.7f, d - h * s - 0.5f, b.top, y + h * c * 0.8f, steel);
    }
    fbox(g.op, f, a0, a1, d + 0.15f, d + 0.75f, y - 0.5f, y - 0.38f, rgb(120, 116, 130));   // catwalk with lamps
    for (int i = 0; i < 4; i++) { float a = lerpf(a0 + 0.9f, a1 - 0.9f, i / 3.f); fbox(g.op, f, a - 0.18f, a + 0.18f, d + 0.75f, d + 1.05f, y - 0.42f, y - 0.16f, rgb(240, 226, 170)); }
}
static bool paintedRoof(float x0, float z0, float x1, float z1) { return x1 - x0 > 13 && z1 - z0 > 8 && hash2((int)(x0 * 4), (int)(z0 * 4), 7709) % 100 < 26; }
static void roofSigns(Gen &g, size_t k0, size_t k1, int di) {
    if (di < 0 || !signsReady()) return; Style st = DISTRICTS[di].style; int left = st == S_ROW ? 2 : 3;
    float p = st == S_WARE ? 0.75f : st == S_MID ? 0.60f : st == S_TOWER ? 0.60f : st == S_ROW ? 0.22f : 0.35f;
    static int last[4]; static int lastAt = 0; auto fresh = [&](int id) {   // never the same ad as the last few put up nearby
        for (int t = 0; t < 3; t++) for (int q : last) if (q == id) id = id >= SG_R_SOUR ? SG_R_SOUR + (id - SG_R_SOUR + 1) % 3 : SG_BRIDGE + (id - SG_BRIDGE + 4) % 15;
        last[lastAt++ & 3] = id; return id; };
    for (int &q : last) q = -1; { uint32_t hb = hash2((int)(k0 < k1 ? g.boxes[k0].x0 : 0), (int)(k0 < k1 ? g.boxes[k0].z0 : 0), 77); last[0] = SG_R_SOUR + hb % 3; last[1] = SG_BRIDGE + (hb >> 5) % 15; lastAt = 2; }
    for (size_t k = k0; k < k1 && left; k++) {
        Box b = g.boxes[k]; float w = b.x1 - b.x0, d = b.z1 - b.z0, hgt = b.top - groundMax(b.x0, b.z0, b.x1, b.z1);
        if (w < 7.4f || d < 6 || hgt < 5 || hgt > 60 || std::find(g.noRoof.begin(), g.noRoof.end(), k) != g.noRoof.end()) continue;
        Rng r(hash2((int)(b.x0 * 4), (int)(b.z0 * 4), 7707)); bool flat = paintedRoof(b.x0, b.z0, b.x1, b.z1), bad = false; if (r.f() > p && !flat) continue;
        int fk = 0; Face f = boxFace(b, fk);
        for (size_t j = k0; j < k1 && !bad; j++) if (j != k) {   // a tier on top of this roof, or something taller right in front
            const Box &o = g.boxes[j]; if (o.x0 < b.x1 - 0.5f && o.x1 > b.x0 + 0.5f && o.z0 < b.z1 - 0.5f && o.z1 > b.z0 + 0.5f && o.top > b.top - 0.5f) bad = true;
            (void)f;
        }
        if (bad) continue; uint32_t h = r.next();
        if (flat) { float aw = std::min(std::min(w - 3.f, (d - 2.5f) * 2), 20.f); V2 up = streetWay(b, h); if (fabsf(up.x) > 0.5f) aw = std::min(std::min(d - 2.5f, (w - 3.f) * 2), 20.f); flatSign(g, fresh((h >> 3) % 9 < 5 ? SG_R_SOUR + (h >> 9) % 3 : boardFor(di, h >> 3)), (b.x0 + b.x1) / 2, (b.z0 + b.z1) / 2, up, aw, aw / 2, b.top + 0.28f, 0); }
        else {   // two boards back to back, square to the traffic: you read one coming and the other going
            V2 u = streetWay(b, h); bool ax = fabsf(u.x) > 0.5f; float along = ax ? w : d, across = ax ? d : w, bw = std::min(std::min(across - 1.6f, hgt > 26 ? 16.f : 12.5f), (along - 2.9f) / 0.53f); if (bw < 5.6f) continue;
            float hl = 1.05f + bw * 0.265f; Box t = b; if (ax) { float m = (b.x0 + b.x1) / 2; t.x0 = m - hl; t.x1 = m + hl; } else { float m = (b.z0 + b.z1) / 2; t.z0 = m - hl; t.z1 = m + hl; }
            rooftopBoard(g, t, ax ? 2 : 0, fresh(boardFor(di, h)), bw); rooftopBoard(g, t, ax ? 3 : 1, fresh(boardFor(di, h >> 7)), bw); }
        { float m = 0; Box q = b; float cx = (b.x0 + b.x1) / 2, cz = (b.z0 + b.z1) / 2; V2 u = streetWay(b, h); bool ax = fabsf(u.x) > 0.5f; if (flat) { float aw = ax ? std::min(std::min(d - 2.5f, (w - 3.f) * 2), 20.f) : std::min(std::min(w - 3.f, (d - 2.5f) * 2), 20.f); float hx = (ax ? aw / 2 : aw) / 2 + 0.4f, hz = (ax ? aw : aw / 2) / 2 + 0.4f; q = {cx - hx, cz - hz, cx + hx, cz + hz, b.top}; } else { float bw = std::min(std::min((ax ? d : w) - 1.6f, hgt > 26 ? 16.f : 12.5f), ((ax ? w : d) - 2.9f) / 0.53f), hl = 1.3f + bw * 0.265f, ha = bw / 2 + 0.6f; q = {cx - (ax ? hl : ha), cz - (ax ? ha : hl), cx + (ax ? hl : ha), cz + (ax ? ha : hl), b.top}; } (void)m; g.signOn.push_back({k, q}); }
        g.noRoof.push_back(k); left--;
    }
}
// ---- blade signs and fly posters on the street walls of a finished block
static void wallSigns(Gen &g, size_t k0, size_t k1, int di) {
    if (di >= 0 && signsReady()) {
        Style st = DISTRICTS[di].style; float pb = di == 10 ? 0.6f : di == 6 || di == 12 || di == 8 || di == 13 ? 0.4f : st == S_MID || st == S_TOWER ? 0.25f : st == S_WARE ? 0.18f : 0.05f, pp = st == S_WARE ? 0.55f : st == S_MID ? 0.4f : st == S_ROW ? 0.12f : 0.3f;
        for (size_t k = k0; k < k1; k++) {
            Box b = g.boxes[k]; if (b.x1 - b.x0 < 5 || b.z1 - b.z0 < 5) continue; { const int qx = (int)((b.x0 + b.x1) / 2 / BLOCK), qz = (int)((b.z0 + b.z1) / 2 / BLOCK); if (stripBy(qx, qz) >= 0) pb = 0.42f; }
            for (int fk = 0; fk < 4; fk++) {
                Face f = boxFace(b, fk); if (!onStreet(f, f.len / 2)) continue; Rng r(hash2((int)(b.x0 * 4) + fk, (int)(b.z0 * 4), 9109)); float gy = faceGround(f, 0, f.len), hgt = b.top - gy; if (hgt < 5) continue;
                if (r.f() < pb && hgt > 8.5f) { bladeSign(g, f, r.f() < 0.5f ? 0.9f : f.len - 0.9f, gy + 4.7f, b.top - 0.2f, bladeFor(di, r.next() >> 4)); }
                if (r.f() < pp) {   // a row of posters, pasted slightly crooked
                    int n = r.i(2, 4); float pw = 1.7f, ph = pw * 128 / 112, a = r.r(0.8f, std::max(0.9f, f.len - n * (pw + 0.12f) - 0.8f)), y = gy + 0.75f; bool shop = false;
                    for (auto &m : shopMarks) { V3 c = fpt(f, a + n * pw / 2, 0, 0); if (fabsf(m.x - c.x) + fabsf(m.z - c.z) < 9) shop = true; }
                    int first = SG_ALCATRASH + (r.next() >> 5) % 8;
                    if (!shop && a + n * (pw + 0.12f) < f.len - 0.4f) for (int i = 0; i < n; i++) { float t = r.r(-0.05f, 0.05f), q = a + i * (pw + 0.12f); signQuad(g, SG_ALCATRASH + (first - SG_ALCATRASH + i * (1 + (n & 1) * 2)) % 8, fpt(f, q, 0.13f, y + t), fpt(f, q + pw, 0.13f, y - t), fpt(f, q + pw + t, 0.13f, y + ph - t), fpt(f, q + t, 0.13f, y + ph + t), 0, 0.96f); }
                }
            }
        }
    }
    shopMarks.clear();
}
// ---- roadside billboards where there's open ground beside a street: parks, beaches, piers
static void roadsideBoard(Gen &g, float X0, float Z0, float span, uint32_t h) {
    if (!signsReady() || h % 100 >= 46) return; int n = (int)(span / CELL), tried = 0;
    for (int t = 0; t < n * n && tried < 40; t++) {
        int q = (int)((t * 37u + h / 100) % (uint32_t)(n * n)); float x = X0 + (q % n) * CELL + 4, z = Z0 + (q / n) * CELL + 4; uint8_t c = cellAt(x, z);
        if (c != C_PARK && c != C_BEACH && c != C_PIER) continue; tried++;
        for (int j = 0; j < 4; j++) {
            Box b = {x - 6.5f, z - 4, x + 6.5f, z + 3, 0}; if (j > 1) b = {x - (j == 2 ? 4.f : 3.f), z - 6.5f, x + (j == 2 ? 3.f : 4.f), z + 6.5f, 0}; if (j == 1) { b.z0 = z - 3; b.z1 = z + 4; }
            Face f = boxFace(b, j); bool ok = true;
            for (float a = -1.5f; a < f.len + 2 && ok; a += 2) for (float d = -9; d <= 3 && ok; d += 2) { V3 p = fpt(f, a, d, 0); ok = cellAt(p.x, p.z) == c && clearGround(p.x, p.z); }
            bool road = false; for (float d = 4; d < 26 && ok && !road; d += 4) { V3 p = fpt(f, f.len / 2, d, 0); road = isRoad(cellAt(p.x, p.z)); }
            if (!ok || !road || act::clearZone(x, z) || rob::blocksLot(b.x0, b.z0, b.x1, b.z1) || gangs::blocksLot(b.x0, b.z0, b.x1, b.z1)) continue;
            for (auto &o : g.boxes) if (o.x0 < b.x1 + 1.5f && o.x1 > b.x0 - 1.5f && o.z0 < b.z1 + 1.5f && o.z1 > b.z0 - 1.5f) { ok = false; break; } if (!ok) continue;
            float y = groundMax(b.x0, b.z0, b.x1, b.z1), w = 11.4f, bh = w / 2, tilt = 0.6f, a0 = (f.len - w) / 2; int id = c == C_PARK ? pick4(h >> 9, SG_BISON, SG_BABY, SG_BISON, SG_BRIDGE) : pick4(h >> 9, SG_SEALION, SG_BRIDGE, SG_SEALION, SG_BUTT);
            float hl = 0.7f + bh * sinf(tilt); Box t = f.n.x != 0 ? Box{x - w / 2, z - hl, x + w / 2, z + hl, 0} : Box{x - hl, z - w / 2, x + hl, z + w / 2, 0};   // side on to the road, a board for each direction
            for (int e = 0; e < 2; e++) { Face q = boxFace(t, (f.n.x != 0 ? 0 : 2) + e); if (e) id = id == SG_BRIDGE ? SG_BABY : SG_BRIDGE; leanBoard(g, q, -0.25f, w + 0.25f, -0.4f, y + 2.6f, bh + 0.44f, tilt, rgb(70, 66, 80), 0.35f); leanSign(g, id, q, 0, w, -0.38f, y + 2.8f, bh, tilt, 205);
                for (int i = 0; i < 3; i++) { float a = lerpf(1, w - 1, i / 2.f); fbox(g.op, q, a - 0.22f, a + 0.22f, -1.2f, -0.76f, y - 1.5f, y + 3.4f, rgb(96, 66, 44)); fsolid(g, q, a - 0.25f, a + 0.25f, -1.25f, -0.7f, y + 3.4f); } }
            boxShadow(g, b.x0 + 1, b.z0 + 1.5f, b.x1 - 1, b.z1 - 1.5f, 5, 0); V3 p = fpt(f, f.len / 2, 1.5f, 0); g.glows.push_back({{p.x, height(p.x, p.z), p.z}, rgb(255, 240, 210), 4.5f}); return;
        }
    }
}
// ---- bus shelters: a strip along the roof, a poster on each end. f runs along the curb, its normal points in to the buildings.
static void shelterAds(Gen &g, const Face &f, float a, float y, uint32_t h) {
    if (!signsReady()) return; V3 c = fpt(f, a + 2.75f, 6.2f, 0); int id = pick4(h, SG_WAYNO_S, SG_SCRAM, SG_FOGGEDABOUTIT, SG_BAIL_MARY), p = SG_ALCATRASH + (h >> 4) % 8, q = SG_ALCATRASH + (h >> 9) % 8;
    flatSign(g, id, c.x, c.z, f.n, 6.1f, 1.53f, y + 2.875f, 170);
    crossPanel(g, f, a - 0.12f, 0.1f, 5.25f, 7.05f, y + 0.3f, y + 2.35f, p, 215, rgb(50, 50, 58)); crossPanel(g, f, a + 5.62f, 0.1f, 5.25f, 7.05f, y + 0.3f, y + 2.35f, q, 215, rgb(50, 50, 58));
}
// ---- street names: green boards on mast arms at the big junctions, and on posts along the roads that don't follow the grid
// Somebody's been at them with a can. [x] is blacked out, {x} is sprayed on; the rest is what the city paid for.
static float glyphW(const char *a, const char *b, float h, float k) { float w = 0; for (; a < b; a++) if (*a >= 32 && *a < 96) w += (GLYPH[*a - 32].w + 0.6f) * h / 21 * k; return w; }
template <class F> static float nameRuns(const char *s, float h, const F &f) {   // f(from, to, at, kind, width given): 0 printed, 1 blacked out, 2 sprayed
    float at = 0; while (*s) { const char *e = s; if (*s == '[') { while (*e && *e != ']') e++; float w = glyphW(s + 1, e, h, 1), w2 = 0; const char *t = *e ? e + 1 : e; if (*t == '{') { const char *q = t; while (*q && *q != '}') q++; w2 = glyphW(t + 1, q, h, 1.12f); float W = std::max(w, w2 + 0.1f); f(s + 1, e, at + (W - w) / 2, 1, W); f(t + 1, q, at + (W - w2) / 2, 2, W); at += W; s = *q ? q + 1 : q; } else { f(s + 1, e, at, 1, w); at += w; s = t; } }
        else if (*s == '{') { while (*e && *e != '}') e++; float w = glyphW(s + 1, e, h, 1.12f); f(s + 1, e, at, 2, w); at += w; s = *e ? e + 1 : e; } else { while (*e && *e != '[' && *e != '{') e++; float w = glyphW(s, e, h, 1); f(s, e, at, 0, w); at += w; s = e; } }
    return at;
}
static float nameWidth(const char *s, float h) { return nameRuns(s, h, [](const char *, const char *, float, int, float) {}); }
static void nameBoard(Gen &g, const char *s, const Face &f, float a, float d, float y, float h) {   // a: the board's middle
    float w = nameWidth(s, h), a0 = a - w / 2, tilt = 0.7f, st = sinf(tilt), ct = cosf(tilt), q = 1 / 1024.f; const RGB green = rgb(18, 112, 78), wh = rgb(255, 255, 255); uint32_t hs = hash2((int)(f.o.x * 3), (int)(f.o.z * 3), 414); static const RGB CAN[4] = {rgb(255, 96, 170), rgb(255, 222, 70), rgb(255, 146, 60), rgb(110, 236, 250)}; const RGB can = CAN[hs & 3];
    leanBoard(g, f, a0 - 0.32f, a0 + w + 0.32f, d, y - 0.12f, h + 0.24f, tilt, rgb(232, 236, 228), 0.14f); auto p = [&](float aa, float v, float o) { return fpt(f, aa, d - v * st + o * ct, y + v * ct + o * st); };
    g.op.quad(p(a0 - 0.24f, -0.05f, 0.015f), p(a0 + w + 0.24f, -0.05f, 0.015f), p(a0 + w + 0.24f, h + 0.05f, 0.015f), p(a0 - 0.24f, h + 0.05f, 0.015f), green);
    nameRuns(s, h, [&](const char *c0, const char *c1, float at, int kind, float W) { float x = a0 + at, k = kind == 2 ? 1.12f : 1.f;
        if (kind == 1) { float xc = a0 + at + glyphW(c0, c1, h, 1) / 2, hw = W / 2 + 0.05f; g.op.quad(p(xc - hw, 0.14f * h, 0.045f), p(xc + hw - 0.08f, 0.05f * h, 0.045f), p(xc + hw, 0.84f * h, 0.045f), p(xc - hw + 0.1f, 0.93f * h, 0.045f), rgb(34, 30, 40)); g.op.quad(p(xc - hw * 0.6f, -0.32f * h, 0.045f), p(xc - hw * 0.6f + 0.09f, -0.32f * h, 0.045f), p(xc - hw * 0.6f + 0.12f, 0.3f * h, 0.045f), p(xc - hw * 0.6f - 0.03f, 0.3f * h, 0.045f), rgb(34, 30, 40)); }
        for (const char *c = c0; c < c1; c++) { if (*c < 32 || *c >= 96) continue; const SignGlyph &G = GLYPH[*c - 32]; float cw = G.w * h / 21 * k; if (*c != ' ') { if (kind < 2) { if (kind == 0) g.sign[0].quad(p(x, 0, 0.03f), p(x + cw, 0, 0.03f), p(x + cw, h, 0.03f), p(x, h, 0.03f), wh, 120, G.x * q, G.y * q, (G.x + G.w) * q, (G.y + 21) * q); }
                else { hs = hs * 1664525u + 1013904223u; float r = (((hs >> 20) & 15) / 15.f - 0.5f) * 0.42f, up = (((hs >> 24) & 7) / 7.f - 0.5f) * 0.16f * h, H2 = h * 1.18f, mx = x + cw / 2, my = h / 2 + up, cr = cosf(r), sr = sinf(r); auto z = [&](float i, float j, float o) { return p(mx + i * cr - j * sr, my + i * sr + j * cr, o); }; float i = cw / 2 * 1.12f, j = H2 / 2; for (int e = 0; e < 2; e++) { float ox = e ? 0 : 0.05f, oy = e ? 0 : -0.05f; g.sign[0].quad(z(-i + ox, -j + oy, 0.06f + e * 0.015f), z(i + ox, -j + oy, 0.06f + e * 0.015f), z(i + ox, j + oy, 0.06f + e * 0.015f), z(-i + ox, j + oy, 0.06f + e * 0.015f), e ? can : rgb(24, 20, 30), e ? 150 : 0, G.x * q, G.y * q, (G.x + G.w) * q, (G.y + 21) * q); } } }
            x += cw + 0.6f * h / 21 * k; }
        if (kind == 2) { float xd = x - 0.2f; g.op.quad(p(xd, -0.34f * h, 0.06f), p(xd + 0.06f, -0.34f * h, 0.06f), p(xd + 0.08f, 0.2f * h, 0.06f), p(xd - 0.02f, 0.2f * h, 0.06f), can); } });
}
static void junctionNames(Gen &g, int bx, int bz) {   // the cross street's name hangs over the road you're on
    if (!signsReady()) return; float cx = bx * BLOCK + 8.f, cz = bz * BLOCK + 8.f; const float o = 10.5f, h = 1.0f;
    for (int q = 0; q < 4; q++) { int k = q & 1; float s = q < 2 ? 1.f : -1.f;   // one for each way you can arrive
        const char *n = k ? city::roadName(cx, cz + 30) : city::roadName(cx + 30, cz); if (!*n) n = k ? city::roadName(cx, cz - 30) : city::roadName(cx - 30, cz); if (!*n) continue; n = city::signText(n);
        float x = cx + o * s, z = k ? cz + o * s : cz - o * s; if (cellAt(x, z) != C_WALK || city::driveDist(cx, cz, 0, 0, 30, false) < 24) continue; float y = height(x, z), w = nameWidth(n, h) + 0.7f; RGB steel = rgb(58, 70, 62);
        Face f = k ? Face{{x, z}, {0, s}, {-s, 0}, 20} : Face{{x, z}, {s, 0}, {0, s}, 20};
        fbox(g.op, f, -0.1f, 0.1f, -0.1f, 0.1f, y + 4, y + 7.4f, steel); fbox(g.op, f, -w - 0.3f, 0, -0.38f, -0.24f, y + 7.0f, y + 7.14f, steel); nameBoard(g, n, f, -w / 2 - 0.5f, 0.1f, y + 6.75f, h);
    }
}
static void driveNames(Gen &g, float X0, float Z0, float span) {
    if (!signsReady()) return;
    for (auto &dr : city::drives) {
        if (dr.kind == city::D_STUB || !dr.name || !*dr.name || dr.x1 < X0 - 20 || dr.x0 > X0 + span + 20 || dr.z1 < Z0 - 20 || dr.z0 > Z0 + span + 20) continue;
        for (float s = 46; s < dr.len() - 30; s += 170) for (int side = 0; side < 2; side++) {
            float x, z, hx, hz; city::at(dr, s + side * 60, x, z, hx, hz); if (side) hx = -hx, hz = -hz; float px = x - hz * (dr.half + 2.2f), pz = z + hx * (dr.half + 2.2f);   // the right-hand kerb
            if (px < X0 || px >= X0 + span || pz < Z0 || pz >= Z0 + span) continue; uint8_t c = cellAt(px, pz); if ((c != C_WALK && c != C_PARK && c != C_BEACH) || city::driveDist(px, pz) < dr.half + 1.2f || act::clearZone(px, pz)) continue;
            bool bad = false; for (auto &b : g.boxes) if (px > b.x0 - 1.2f && px < b.x1 + 1.2f && pz > b.z0 - 1.2f && pz < b.z1 + 1.2f) { bad = true; break; } if (bad) continue;
            Face f = {{px, pz}, {-hz, hx}, {-hx, -hz}, 0}; float y = height(px, pz); g.op.cylinder({px, y, pz}, 0.13f, 0.11f, 4.2f, 5, rgb(120, 124, 128), false); g.boxes.push_back({px - 0.25f, pz - 0.25f, px + 0.25f, pz + 0.25f, y + 4}); nameBoard(g, city::signText(dr.name), f, 0, 0.35f, y + 3.4f, 0.95f);
        }
    }
}
// ---- petrol stations and the robbable stores' own fronts
static Face storeFace(const rob::Layout &L, float shift = 0) { V2 n = {sinf(L.h), cosf(L.h)}; n.x = roundf(n.x); n.z = roundf(n.z); V2 u = {n.z, -n.x}; return {{L.x + u.x * (shift - L.w / 2), L.z + u.z * (shift - L.w / 2)}, u, n, L.w}; }
static bool pumpDump(const rob::Layout &L) { int d = districtAt(L.x, L.z); return d == 6 || d == 9 || d == 10 || d == 11 || d == 15 || d == 7 || d == 13; }
static bool storeFront(Gen &g, const rob::Layout &L, float wallH) {   // false = no art: the caller paints the old plain band
    if (!signsReady()) return false; using namespace rob;
    int id = L.type == GAS ? (pumpDump(L) ? SG_PUMP_N_DUMP : SG_GASP) : L.type == MART ? SG_258 : L.type == PAWN ? SG_HOCK_N_AWE : L.type == JEWEL ? SG_CARAT_N_STICK : SG_FIRST_FAULT;
    Face f = storeFace(L); float s = std::min(L.type == BANK ? 3.4f : 2.7f, (f.len + 0.4f) / 4), tilt = 0.72f, y = L.floorY + wallH - 0.75f, am = f.len / 2; RGB bg = SIGNS[id].bg;
    leanBoard(g, f, -0.2f, f.len + 0.2f, 1.0f, y, s + 0.1f, tilt, bg, 0.3f); leanSign(g, id, f, am - s * 2, am + s * 2, 1.02f, y + 0.04f, s, tilt, 200);
    fquad(g.op, f, -0.2f, f.len + 0.2f, 0.98f, y - 0.3f, y, shade(bg, 0.7f)); fquad(g.op, f, -0.2f, f.len + 0.2f, 0.985f, y - 0.06f, y + 0.02f, INK);
    fbox(g.neon, f, -0.2f, f.len + 0.2f, 0.9f, 1.02f, y - 0.34f, y - 0.26f, mix(bg, rgb(255, 255, 255), 0.35f)); V3 p = fpt(f, am, 3, 0); g.glows.push_back({{p.x, height(p.x, p.z), p.z}, mix(bg, rgb(255, 240, 210), 0.6f), 6});
    return true;
}
struct Forecourt { Face f; float W, D; bool pd; int store; float x0, z0, x1, z1, top; };   // f: along the lot line, out to the street; the ground runs D m in behind it
static std::vector<Forecourt> yards; static int yardsFor = -1;
static void findYards() {
    yardsFor = rob::layoutCount(); yards.clear();
    for (int i = 0; i < rob::layoutCount(); i++) {
        const rob::Layout &L = rob::layout(i); if (L.type != rob::GAS) continue; bool done = false;
        static const float WD[][2] = {{17, 13}, {15, 12}, {13.5f, 11}, {12, 10}};
        for (auto &q : WD) for (int sl = 0; sl < 8 && !done; sl++) {
            float W = q[0], D = q[1], gap = 0.4f + (sl >> 1) * 1.6f, sh = (sl & 1) ? -(L.w / 2 + gap + W / 2) : L.w / 2 + gap + W / 2;
            Face f = storeFace(L, sh); f.o.x -= f.u.x * (W - L.w) / 2; f.o.z -= f.u.z * (W - L.w) / 2; f.len = W; bool ok = true; float lo = 1e9f, hi = -1e9f;
            for (float a = 0.5f; a <= W - 0.4f && ok; a += (W - 1) / 8) {
                for (float d = -D + 0.5f; d <= -0.4f && ok; d += (D - 1) / 6) { V3 p = fpt(f, a, d, 0); ok = cellAt(p.x, p.z) == C_LOT && clearGround(p.x, p.z) && !act::clearZone(p.x, p.z); float y = height(p.x, p.z); lo = std::min(lo, y); hi = std::max(hi, y); }
                V3 s = fpt(f, a, 4, 0), r = fpt(f, a, 12, 0), r2 = fpt(f, a, 16, 0); ok = ok && cellAt(s.x, s.z) == C_WALK && (isRoad(cellAt(r.x, r.z)) || isRoad(cellAt(r2.x, r2.z)));   // a sidewalk, then a road, all the way along
            }
            if (!ok || hi - lo > 1.3f) continue;
            V3 a = fpt(f, 0, -D, 0), b = fpt(f, W, 0, 0); Forecourt y = {f, W, D, pumpDump(L), i, std::min(a.x, b.x), std::min(a.z, b.z), std::max(a.x, b.x), std::max(a.z, b.z), hi};
            for (int j = 0; j < rob::layoutCount() && ok; j++) { const rob::Layout &O = rob::layout(j); V3 p = O.at(-O.w / 2, -O.d), r = O.at(O.w / 2, 0), s = O.at(-2.5f, 7), t = O.at(2.5f, 0); auto hit = [&](V3 m, V3 n, float e) { return y.x1 > std::min(m.x, n.x) - e && y.x0 < std::max(m.x, n.x) + e && y.z1 > std::min(m.z, n.z) - e && y.z0 < std::max(m.z, n.z) + e; }; ok = !hit(p, r, 0.2f) && !hit(s, t, 0.2f); }
            if (!ok || gangs::blocksLot(y.x0, y.z0, y.x1, y.z1)) continue;
            auto near = [&](float x, float z, float m) { return x > y.x0 - m && x < y.x1 + m && z > y.z0 - m && z < y.z1 + m; };
            for (auto &h : prop::houses) if (near(h.x, h.z, 6) || (h.garage && near(h.gx, h.gz, 6))) ok = false; for (auto &h : prop::sprays) if (near(h.x, h.z, 10)) ok = false; for (auto &h : econ::dealers) if (near(h.x, h.z, 5)) ok = false;
            for (auto &o : yards) if (y.x1 > o.x0 && y.x0 < o.x1 && y.z1 > o.z0 && y.z0 < o.z1) ok = false;
            if (ok) { yards.push_back(y); done = true; }
        }
    }
    if (getenv("SF_LOG")) for (auto &y : yards) printf("YARD store %d %s %.0f %.0f  %.1fx%.1f\n", y.store, y.pd ? "PUMP&DUMP" : "GASP", (y.x0 + y.x1) / 2, (y.z0 + y.z1) / 2, y.W, y.D);
}
static bool yardBlocks(float x0, float z0, float x1, float z1) {   // lotOK: buildings, litter and props keep off the forecourts
    if (yardsFor != rob::layoutCount()) findYards();
    for (auto &y : yards) if (x1 > y.x0 - 0.6f && x0 < y.x1 + 0.6f && z1 > y.z0 - 0.6f && z0 < y.z1 + 0.6f) return true;
    return false;
}
static void pumpSpots(const Forecourt &y, V2 *out) {   // two under the canopy's street edge, two out in the open
    for (int i = 0; i < 4; i++) { V3 p = fpt(y.f, y.W / 2 + ((i & 1) ? 2.3f : -2.3f), i < 2 ? -y.D * 0.52f : -y.D * 0.2f, 0); out[i] = {p.x, p.z}; }
}
static void forecourt(Gen &g, const Forecourt &y) {
    if (!signsReady()) return; const Face &f = y.f; RGB bg = y.pd ? rgb(52, 42, 102) : rgb(23, 147, 106), hot = y.pd ? rgb(255, 197, 49) : rgb(242, 96, 42), wh = rgb(238, 234, 222); float S = 1.f / GROUND_SCALE[G_ASPHALT];
    for (float z = y.z0; z < y.z1 - 0.01f;) { float zn = std::min(y.z1, (floorf(z / 4 + 0.001f) + 1) * 4); for (float x = y.x0; x < y.x1 - 0.01f;) { float xn = std::min(y.x1, (floorf(x / 4 + 0.001f) + 1) * 4), o = 0.06f;   // tarmac, following the ground
        g.gr[G_ASPHALT].quad({x, height(x, zn) + o, zn}, {xn, height(xn, zn) + o, zn}, {xn, height(xn, z) + o, z}, {x, height(x, z) + o, z}, rgb(196, 192, 204), 255, x * S, z * S, xn * S, zn * S); x = xn; } z = zn; }
    auto line = [&](float a0, float a1, float d0, float d1, RGB c, float o = 0.09f) { bool lng = a1 - a0 > d1 - d0; int n = std::max(1, (int)((lng ? a1 - a0 : d1 - d0) / 2)); for (int i = 0; i < n; i++) { float p0 = lng ? lerpf(a0, a1, i / (float)n) : a0, p1 = lng ? lerpf(a0, a1, (i + 1) / (float)n) : a1, q0 = lng ? d0 : lerpf(d0, d1, i / (float)n), q1 = lng ? d1 : lerpf(d0, d1, (i + 1) / (float)n);
        auto v = [&](float a, float d) { V3 p = fpt(f, a, d, 0); p.y = height(p.x, p.z) + o; return p; }; g.op.quad(v(p0, q1), v(p1, q1), v(p1, q0), v(p0, q0), c); } };
    line(0.1f, y.W - 0.1f, -0.32f, -0.12f, hot); line(0.1f, 0.3f, -y.D + 0.2f, -0.2f, hot); line(y.W - 0.3f, y.W - 0.1f, -y.D + 0.2f, -0.2f, hot);
    for (int i = 0; i < 3; i++) { float a = y.W / 2 - 4.6f + i * 4.6f; line(a - 0.08f, a + 0.08f, -y.D * 0.46f, -y.D * 0.26f, wh); }
    // pumps: chunky, brand coloured, a globe on top
    V2 ps[4]; pumpSpots(y, ps); int pid = y.pd ? SG_P_PUMP : SG_P_GASP;
    for (int r = 0; r < 2; r++) { float d = r ? -y.D * 0.2f : -y.D * 0.52f, a0 = y.W / 2 - 3.4f, a1 = y.W / 2 + 3.4f; V3 m = fpt(f, y.W / 2, d, 0); float gy = height(m.x, m.z); fbox(g.op, f, a0, a1, d - 0.7f, d + 0.7f, gy - 0.5f, gy + 0.2f, rgb(206, 200, 190)); fbox(g.op, f, a0 - 0.05f, a0 + 0.45f, d - 0.75f, d + 0.75f, gy - 0.5f, gy + 0.23f, rgb(250, 200, 40)); fbox(g.op, f, a1 - 0.45f, a1 + 0.05f, d - 0.75f, d + 0.75f, gy - 0.5f, gy + 0.23f, rgb(250, 200, 40)); }
    for (int i = 0; i < 4; i++) {
        float a = y.W / 2 + ((i & 1) ? 2.3f : -2.3f), d = i < 2 ? -y.D * 0.52f : -y.D * 0.2f, gy = height(ps[i].x, ps[i].z) + 0.2f, hw = 0.62f, t = 0.42f, h = 1.9f;
        fbox(g.op, f, a - hw, a + hw, d - t, d + t, gy, gy + h, bg); fbox(g.op, f, a - hw - 0.08f, a + hw + 0.08f, d - t - 0.08f, d + t + 0.08f, gy + h, gy + h + 0.16f, hot);
        for (int s = 0; s < 2; s++) { Face q = {fpt2(f, s ? a + hw : a - hw, s ? d - t : d + t), {s ? -f.u.x : f.u.x, s ? -f.u.z : f.u.z}, {s ? -f.n.x : f.n.x, s ? -f.n.z : f.n.z}, 2 * hw}; signQuad(g, pid, fpt(q, 0, 0.02f, gy), fpt(q, 2 * hw, 0.02f, gy), fpt(q, 2 * hw, 0.02f, gy + h), fpt(q, 0, 0.02f, gy + h), 150); }
        fbox(g.op, f, a + hw, a + hw + 0.14f, d - 0.12f, d + 0.12f, gy + 0.7f, gy + 1.5f, rgb(40, 38, 48)); fbox(g.op, f, a + hw + 0.02f, a + hw + 0.3f, d + 0.1f, d + 0.2f, gy + 0.3f, gy + 1.2f, INK);   // nozzle and hose
        V3 p = {ps[i].x, gy + h + 0.16f, ps[i].z}; g.op.cylinder(p, 0.3f, 0.42f, 0.28f, 8, wh); g.op.cylinder({p.x, p.y + 0.28f, p.z}, 0.42f, 0.2f, 0.3f, 8, hot); g.neon.cylinder({p.x, p.y, p.z}, 0.34f, 0.44f, 0.5f, 6, rgb(255, 220, 150));
        g.boxes.push_back({ps[i].x - 0.75f, ps[i].z - 0.75f, ps[i].x + 0.75f, ps[i].z + 0.75f, gy + h});
    }
    // canopy: always reads right way up on the map, whichever street the station faces
    {
        float ax = y.x1 - y.x0, cw = std::min(ax - 1.2f, 12.6f), cd = cw * 2 / 3, dep = y.z1 - y.z0; if (cd > dep - 2) { cd = dep - 2; cw = cd * 1.5f; }
        V3 c = fpt(f, y.W / 2, -y.D * 0.62f, 0); float hx = cw / 2, hz = cd / 2, x = clampf(c.x, y.x0 + hx + 0.3f, y.x1 - hx - 0.3f), z = clampf(c.z, y.z0 + hz + 0.3f, y.z1 - hz - 0.3f), yy = y.top + 4.6f, th = 0.75f;
        g.op.box(x - hx, yy, z - hz, x + hx, yy + th, z + hz, wh); g.op.box(x - hx - 0.04f, yy + 0.22f, z - hz - 0.04f, x + hx + 0.04f, yy + 0.55f, z + hz + 0.04f, hot, false); g.op.box(x - hx - 0.03f, yy + th - 0.07f, z - hz - 0.03f, x + hx + 0.03f, yy + th + 0.01f, z + hz + 0.03f, INK);
        flatSign(g, y.pd ? SG_CAN_PUMP : SG_CAN_GASP, x, z, {0, -1}, cw - 0.5f, cd - 0.36f, yy + th + 0.05f, 170); g.neon.box(x - hx - 0.1f, yy + 0.24f, z - hz - 0.1f, x + hx + 0.1f, yy + 0.52f, z + hz + 0.1f, hot, false);
        for (int i = 0; i < 4; i++) { float px = x + ((i & 1) ? hx - 0.9f : -hx + 0.9f), pz = z + ((i & 2) ? hz - 0.8f : -hz + 0.8f), py = height(px, pz); g.op.box(px - 0.2f, py - 0.5f, pz - 0.2f, px + 0.2f, yy, pz + 0.2f, wh, false); g.op.box(px - 0.24f, py, pz - 0.24f, px + 0.24f, py + 0.9f, pz + 0.24f, hot, false); g.boxes.push_back({px - 0.25f, pz - 0.25f, px + 0.25f, pz + 0.25f, yy}); }
        boxShadow(g, x - hx, z - hz, x + hx, z + hz, 4.6f, 0); V3 u = fpt(f, y.W / 2, -y.D * 0.3f, 0); g.glows.push_back({{u.x, height(u.x, u.z), u.z}, rgb(255, 244, 220), 9});
    }
    // price sign on its pole by the sidewalk, on the side away from the store
    {
        const rob::Layout &L = rob::layout(y.store); V3 e = fpt(f, 0, 0, 0); bool farEnd = (e.x - L.x) * (e.x - L.x) + (e.z - L.z) * (e.z - L.z) < (y.W * 0.5f + L.w * 0.5f) * (y.W * 0.5f + L.w * 0.5f); float a = farEnd ? y.W - 1.5f : 1.5f, d = -1.3f; V3 m = fpt(f, a, d, 0); float gy = height(m.x, m.z), w = 2.3f, h = w * 2, tilt = 0.42f;
        for (int s = -1; s <= 1; s += 2) fbox(g.op, f, a + s * 0.8f - 0.12f, a + s * 0.8f + 0.12f, d - 0.5f, d - 0.26f, gy - 0.5f, gy + 3.2f, rgb(90, 86, 98)); fsolid(g, f, a - 0.95f, a + 0.95f, d - 0.55f, d - 0.2f, gy + 4);
        leanBoard(g, f, a - w / 2 - 0.12f, a + w / 2 + 0.12f, d, gy + 2.2f, h + 0.24f, tilt, bg, 0.4f); leanSign(g, y.pd ? SG_PR_PUMP : SG_PR_GASP, f, a - w / 2, a + w / 2, d + 0.02f, gy + 2.31f, h, tilt, 235); boxShadow(g, std::min(m.x - 0.9f, m.x), m.z - 0.5f, m.x + 0.9f, m.z + 0.5f, 5, 0);
    }
    {   // air and water, bins, a rack of propane: along the back
        V3 m = fpt(f, 1.4f, -y.D + 0.9f, 0); float gy = height(m.x, m.z); fbox(g.op, f, 0.9f, 1.9f, -y.D + 0.5f, -y.D + 1.2f, gy, gy + 1.5f, rgb(214, 60, 50)); fbox(g.op, f, 1.05f, 1.75f, -y.D + 1.2f, -y.D + 1.25f, gy + 0.8f, gy + 1.3f, wh); fbox(g.op, f, 2.0f, 2.2f, -y.D + 0.6f, -y.D + 1.0f, gy + 0.2f, gy + 1.1f, rgb(70, 150, 220)); fsolid(g, f, 0.9f, 2.1f, -y.D + 0.5f, -y.D + 1.25f, gy + 1.5f);
        for (int i = 0; i < 2; i++) { float a = y.W - 1.4f - i * 1.1f; V3 b = fpt(f, a, -y.D + 0.9f, 0); float by = height(b.x, b.z); g.op.cylinder({b.x, by, b.z}, 0.42f, 0.36f, 1.1f, 8, i ? rgb(60, 110, 200) : rgb(70, 130, 70)); g.op.cylinder({b.x, by + 1.1f, b.z}, 0.45f, 0.45f, 0.08f, 8, rgb(40, 60, 46)); g.boxes.push_back({b.x - 0.4f, b.z - 0.4f, b.x + 0.4f, b.z + 0.4f, by + 1.1f}); }
        for (int i = 0; i < 3; i++) { V3 b = fpt(f, y.W / 2 - 0.8f + i * 0.7f, -y.D + 0.7f, 0); float by = height(b.x, b.z); g.op.cylinder({b.x, by, b.z}, 0.3f, 0.3f, 0.7f, 6, rgb(232, 228, 220)); g.op.cylinder({b.x, by + 0.7f, b.z}, 0.14f, 0.14f, 0.16f, 5, rgb(214, 60, 50)); }
    }
    uint32_t h = hash2((int)y.x0, (int)y.z0, 4411);   // sometimes a customer, wallet weeping
    if (h % 3 != 0) { V3 p = fpt(f, y.W / 2 - 2.0f, -y.D * 0.2f + 2.1f, 0); static const int T[4] = {0, 2, 1, 7}; g.spawns.push_back({p.x, p.z, atan2f(f.u.x, f.u.z), T[(h >> 5) & 3], (h * 2654435761u) | 1}); }
}
static void forecourts(Gen &g, float x0, float z0, float span) {
    if (yardsFor != rob::layoutCount()) findYards();
    for (auto &y : yards) { float cx = (y.x0 + y.x1) / 2, cz = (y.z0 + y.z1) / 2; if (cx >= x0 && cx < x0 + span && cz >= z0 && cz < z0 + span) forecourt(g, y); }
}
bool pumpAt(float x, float z, float r, int &id, V3 &p) {   // the nearest pump within r: id is stable
    int best = -1; float bd = r * r;
    for (size_t i = 0; i < yards.size(); i++) { if (x < yards[i].x0 - r || x > yards[i].x1 + r || z < yards[i].z0 - r || z > yards[i].z1 + r) continue; V2 s[4]; pumpSpots(yards[i], s); for (int k = 0; k < 4; k++) { float d = (s[k].x - x) * (s[k].x - x) + (s[k].z - z) * (s[k].z - z); if (d < bd) { bd = d; best = (int)i * 4 + k; p = {s[k].x, height(s[k].x, s[k].z), s[k].z}; } } }
    id = best; return best >= 0;
}
