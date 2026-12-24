// Owning the city: buy businesses that earn while you're out (collect at the counter, upgrade once),
// plus Threadz (clothes) and Clipperz (hair). Outfits recolour the character's own texture: the shirt,
// trousers and hair regions are found by colour, and repainted keeping the original shading and print.
#include "act.h"
#include "mapicons.h"
#include "citymap.h"
#include "hud.h"
#include "audio.h"
#include "platform.h"
#include <stdlib.h>
#include <algorithm>

namespace biz {
using act::dist;
struct Business { const char *name; float sx, sz; int price, perDay; float x, z, h; bool ok, owned, upgraded; float earned; };
static Business list[] = {
    {"SUDS CITY CAR WASH", 2900, 1700, 8000, 420, 0, 0, 0, false, false, false, 0},
    {"PIER 9 BAIT + TACKLE", 3000, 1000, 6000, 300, 0, 0, 0, false, false, false, 0},
    {"FOLD + HOLD LAUNDROMAT", 2550, 2300, 12000, 560, 0, 0, 0, false, false, false, 0},
    {"THE RUSTY ANCHOR", 2200, 2700, 20000, 900, 0, 0, 0, false, false, false, 0},
    {"GOLDEN GATE ARCADE", 3350, 2100, 25000, 1150, 0, 0, 0, false, false, false, 0},
    {"FERRO TOWING", 1900, 2200, 30000, 1300, 0, 0, 0, false, false, false, 0},
    {"LANTERN TEA HOUSE", 3250, 1150, 15000, 700, 0, 0, 0, false, false, false, 0},
    {"NIGHTOWL CLUB", 2750, 3200, 50000, 2400, 0, 0, 0, false, false, false, 0},
};
static const int NB = sizeof list / sizeof list[0];
struct Shop { const char *name; float sx, sz; int kind; float x, z, h; bool ok; };   // kind 0 clothes, 1 barber
static Shop shops[] = {
    {"THREADZ", 3080, 1420, 0, 0, 0, 0, false},
    {"THREADZ", 2350, 2550, 0, 0, 0, 0, false},
    {"CLIPPERZ", 3180, 1520, 1, 0, 0, 0, false},
    {"CLIPPERZ", 1800, 2800, 1, 0, 0, 0, false},
};
static const int NS = sizeof shops / sizeof shops[0];

// ---------------------------------------------------------------- outfits
struct Look { const char *name; RGB c; int price; };
static const Look SHIRTS[] = {{"SUNSHINE (ORIGINAL)", {0, 0, 0}, 0}, {"CHERRY", {220, 40, 50}, 120}, {"OCEAN", {40, 110, 220}, 120}, {"MINT", {90, 220, 160}, 150},
                              {"MIDNIGHT", {40, 40, 60}, 180}, {"LILAC", {180, 130, 240}, 150}, {"TANGERINE", {255, 130, 30}, 120}, {"SNOW", {240, 240, 240}, 200}, {"GOLD RUSH", {255, 200, 40}, 400}};
static const Look PANTS[] = {{"NAVY (ORIGINAL)", {0, 0, 0}, 0}, {"DENIM", {70, 110, 170}, 90}, {"KHAKI", {180, 160, 110}, 90}, {"BLACK", {28, 28, 32}, 110},
                             {"OXBLOOD", {110, 30, 40}, 140}, {"OLIVE", {90, 100, 50}, 110}, {"WHITE", {230, 230, 225}, 160}};
static const Look HAIR[] = {{"CRIMSON (ORIGINAL)", {0, 0, 0}, 0}, {"JET BLACK", {30, 26, 34}, 40}, {"PLATINUM", {245, 235, 200}, 120}, {"BUBBLEGUM", {255, 120, 200}, 90},
                            {"ELECTRIC BLUE", {40, 140, 255}, 90}, {"TOXIC GREEN", {90, 240, 80}, 90}, {"COPPER", {200, 100, 40}, 60}, {"SILVER FOX", {170, 170, 180}, 70}, {"PURPLE HAZE", {130, 60, 200}, 90}};
static const int NSH = sizeof SHIRTS / sizeof SHIRTS[0], NPA = sizeof PANTS / sizeof PANTS[0], NHA = sizeof HAIR / sizeof HAIR[0];
static uint8_t look[econ::CREW][3];          // shirt, pants, hair per crew member
static uint16_t ownedLook[3] = {1, 1, 1};    // bit per item bought (anyone in the crew can wear it); bit 0 = the original
static GLuint tex[econ::CREW];
static std::vector<uint8_t> base; static std::vector<uint8_t> region; static int TW = 0, TH = 0;
static float regLum[3] = {1, 1, 1};
static void rgb2hsv(float r, float g, float b, float &h, float &s, float &v) {
    float mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b)), d = mx - mn;
    v = mx; s = mx > 0 ? d / mx : 0; h = 0;
    if (d > 1e-5f) { if (mx == r) h = fmodf((g - b) / d, 6); else if (mx == g) h = (b - r) / d + 2; else h = (r - g) / d + 4; h *= 60; if (h < 0) h += 360; }
}
// only texture #3 (the body skin) is needed: seek through the SFM2 header instead of reading
// the whole 8.9 MB model a second time (main.cpp already loaded it for drawing)
static FILE *openAsset(const char *asset) {
    char path[512];
#ifdef __vita__
    snprintf(path, sizeof path, "app0:assets/%s", asset);
#else
    const char *root = getenv("SF_ASSETS"); snprintf(path, sizeof path, "%s/%s", root ? root : "assets", asset);
#endif
    return fopen(path, "rb");
}
static void loadBase() {
    FILE *f = openAsset("neato.mdl"); if (!f) return;
    char magic[4]; uint32_t nt = 0;
    if (fread(magic, 1, 4, f) != 4 || (memcmp(magic, "SFM2", 4) && memcmp(magic, "SFM4", 4)) || fread(&nt, 4, 1, f) != 1) { fclose(f); return; }
    for (uint32_t i = 0; i < nt && i <= 3; i++) {
        uint16_t wh[2]; if (fread(wh, 2, 2, f) != 2) break;
        long bytes = (long)wh[0] * wh[1] * 4;
        if (i == 3) {
            base.resize(bytes);
            if (fread(base.data(), 1, bytes, f) != (size_t)bytes) base.clear(); else { TW = wh[0]; TH = wh[1]; }
            break;
        }
        if (fseek(f, bytes, SEEK_CUR)) break;
    }
    fclose(f);
    if (base.empty()) return;
    region.assign(TW * TH, 255);
    double lum[3] = {0, 0, 0}; int cnt[3] = {0, 0, 0};
    for (int i = 0; i < TW * TH; i++) {
        float r = base[i * 4] / 255.f, g = base[i * 4 + 1] / 255.f, b = base[i * 4 + 2] / 255.f, hh, s, v;
        if (base[i * 4 + 3] < 128) continue;
        rgb2hsv(r, g, b, hh, s, v);
        int k = 255;
        if (hh >= 38 && hh <= 66 && s > 0.35f && v > 0.45f) k = 0;                       // the yellow shirt
        else if (hh >= 195 && hh <= 265 && s > 0.08f && s < 0.6f && v > 0.1f && v < 0.42f) k = 1;   // navy trousers
        else if ((hh >= 325 || hh <= 12) && s > 0.45f && v > 0.25f) k = 2;                 // crimson hair
        region[i] = (uint8_t)k;
        if (k < 3) { lum[k] += 0.3f * r + 0.59f * g + 0.11f * b; cnt[k]++; }
    }
    for (int k = 0; k < 3; k++) regLum[k] = cnt[k] ? (float)(lum[k] / cnt[k]) : 1;
}
void applyLook(int who) {
    if (who < 0 || who >= econ::CREW || base.empty()) return;
    if (tex[who]) { glDeleteTextures(1, &tex[who]); tex[who] = 0; }
    if (!look[who][0] && !look[who][1] && !look[who][2]) return;
    std::vector<uint8_t> px = base;
    RGB tgt[3] = {SHIRTS[look[who][0] % NSH].c, PANTS[look[who][1] % NPA].c, HAIR[look[who][2] % NHA].c};
    for (int i = 0; i < TW * TH; i++) {
        int k = region[i]; if (k > 2 || !look[who][k]) continue;
        float r = base[i * 4] / 255.f, g = base[i * 4 + 1] / 255.f, b = base[i * 4 + 2] / 255.f;
        float l = (0.3f * r + 0.59f * g + 0.11f * b) / regLum[k];   // keep the print + shading
        px[i * 4] = (uint8_t)clampf(tgt[k].r * l, 0, 255); px[i * 4 + 1] = (uint8_t)clampf(tgt[k].g * l, 0, 255); px[i * 4 + 2] = (uint8_t)clampf(tgt[k].b * l, 0, 255);
    }
    tex[who] = makeTexture(TW, TH, px.data(), false, false);
}
GLuint outfitTex(int who) { return who >= 0 && who < econ::CREW ? tex[who] : 0; }

// ---------------------------------------------------------------- hats + glasses
// Swapping them is the fastest way to stop matching what the cops have on you (police.cpp reads lookKey).
enum { H_NONE, H_CAP, H_BEANIE, H_BUCKET, H_COWBOY, H_TOP, H_CROWN };
enum { G_NONE, G_SHADES, G_AVIATOR, G_NERD, G_STAR, G_VISOR, G_3D };
struct Acc { const char *name; int shape; RGB c, c2; int price; };
static const Acc HATS[] = {{"NO HAT", H_NONE, {0, 0, 0}, {0, 0, 0}, 0}, {"BALL CAP", H_CAP, {210, 40, 50}, {240, 240, 240}, 60},
    {"BEANIE", H_BEANIE, {40, 50, 110}, {230, 230, 230}, 45}, {"BUCKET HAT", H_BUCKET, {190, 170, 120}, {150, 130, 90}, 80},
    {"TRUCKER CAP", H_CAP, {240, 240, 240}, {60, 160, 80}, 55}, {"COWBOY HAT", H_COWBOY, {130, 80, 40}, {40, 26, 16}, 150},
    {"TOP HAT", H_TOP, {28, 26, 32}, {200, 40, 50}, 220}, {"FISHERMAN", H_BUCKET, {250, 210, 40}, {200, 160, 20}, 70},
    {"GOLD CROWN", H_CROWN, {255, 205, 50}, {220, 40, 60}, 900}};
static const Acc SPECS[] = {{"NO GLASSES", G_NONE, {0, 0, 0}, {0, 0, 0}, 0}, {"SHADES", G_SHADES, {20, 20, 24}, {20, 20, 24}, 40},
    {"AVIATORS", G_AVIATOR, {230, 190, 60}, {70, 50, 40}, 120}, {"NERD SPECS", G_NERD, {20, 18, 22}, {190, 230, 255}, 60},
    {"STAR SHADES", G_STAR, {255, 90, 190}, {60, 20, 60}, 90}, {"SKI VISOR", G_VISOR, {240, 240, 240}, {60, 220, 255}, 150},
    {"3D GLASSES", G_3D, {245, 245, 245}, {230, 40, 40}, 30}};
static const int NHT = sizeof HATS / sizeof HATS[0], NGL = sizeof SPECS / sizeof SPECS[0];
static uint8_t acc[econ::CREW][2];             // hat, glasses per crew member
static uint16_t accOwned[2] = {1, 1};
int hat(int who) { return who >= 0 && who < econ::CREW ? acc[who][0] : 0; }
int glasses(int who) { return who >= 0 && who < econ::CREW ? acc[who][1] : 0; }
uint32_t lookKey(int who) {
    if (who < 0 || who >= econ::CREW) return 0;
    return act::hashi(look[who][0] | look[who][1] << 8 | look[who][2] << 16, acc[who][0] | acc[who][1] << 8, who + 1);
}
void drawAccessories(int who, V3 hc, V3 lo, V3 hi) {
    if (who < 0 || who >= econ::CREW || (!acc[who][0] && !acc[who][1])) return;
    MeshBuilder m;
    float W = (hi.x - lo.x) * 0.94f, D = hi.z - lo.z, top = hi.y + 0.02f, cx = (lo.x + hi.x) / 2, cz = (lo.z + hi.z) / 2;
    (void)hc;
    const Acc &h = HATS[acc[who][0] % NHT];
    RGB ink = rgb(14, 8, 24);
    switch (h.shape) {
    case H_CAP:
        m.cylinder({cx, top - 0.08f, cz - 0.01f}, W * 0.56f, W * 0.42f, 0.12f, 10, h.c);
        m.box(cx - W * 0.4f, top - 0.08f, cz + D * 0.25f, cx + W * 0.4f, top - 0.05f, cz + D * 0.25f + 0.2f, h.c2);   // the bill
        m.box(cx - 0.03f, top + 0.04f, cz - 0.04f, cx + 0.03f, top + 0.06f, cz + 0.02f, h.c2);                         // button
        break;
    case H_BEANIE:
        m.cylinder({cx, top - 0.1f, cz}, W * 0.57f, W * 0.48f, 0.15f, 10, h.c);
        m.cylinder({cx, top - 0.11f, cz}, W * 0.6f, W * 0.6f, 0.05f, 10, shade(h.c, 0.75f));   // the fold
        m.box(cx - 0.05f, top + 0.05f, cz - 0.05f, cx + 0.05f, top + 0.11f, cz + 0.05f, h.c2);   // pompom
        break;
    case H_BUCKET:
        m.cylinder({cx, top - 0.09f, cz}, W * 0.85f, W * 0.62f, 0.04f, 12, h.c2);
        m.cylinder({cx, top - 0.07f, cz}, W * 0.5f, W * 0.44f, 0.14f, 10, h.c);
        break;
    case H_COWBOY:
        m.cylinder({cx, top - 0.06f, cz}, W * 0.82f, W * 0.74f, 0.03f, 14, h.c);
        m.cylinder({cx, top - 0.05f, cz}, W * 0.44f, W * 0.36f, 0.2f, 10, h.c);
        m.cylinder({cx, top - 0.03f, cz}, W * 0.45f, W * 0.45f, 0.04f, 10, h.c2);   // band
        break;
    case H_TOP:
        m.cylinder({cx, top - 0.06f, cz}, W * 0.75f, W * 0.75f, 0.03f, 12, h.c);
        m.cylinder({cx, top - 0.05f, cz}, W * 0.42f, W * 0.44f, 0.34f, 10, h.c);
        m.cylinder({cx, top - 0.02f, cz}, W * 0.45f, W * 0.45f, 0.05f, 10, h.c2);
        break;
    case H_CROWN:
        m.cylinder({cx, top - 0.06f, cz}, W * 0.5f, W * 0.52f, 0.09f, 10, h.c);
        for (int k = 0; k < 5; k++) { float a = k * 2 * PI / 5; float x = cx + sinf(a) * W * 0.44f, z = cz + cosf(a) * W * 0.44f; m.box(x - 0.03f, top + 0.02f, z - 0.03f, x + 0.03f, top + 0.12f, z + 0.03f, h.c); }
        m.box(cx - 0.04f, top - 0.02f, cz + W * 0.5f, cx + 0.04f, top + 0.03f, cz + W * 0.52f + 0.02f, h.c2);   // a ruby
        break;
    }
    const Acc &g = SPECS[acc[who][1] % NGL];
    if (g.shape != G_NONE) {
        W = 0.235f;   // face width, not hair width
        float ey = hi.y - 0.155f, fz = hi.z - 0.012f, lw = W * 0.35f, lh = g.shape == G_AVIATOR ? 0.066f : g.shape == G_STAR ? 0.07f : 0.052f, gap = W * 0.06f;
        if (g.shape == G_VISOR) {
            m.box(cx - W * 0.5f, ey - 0.045f, fz, cx + W * 0.5f, ey + 0.045f, fz + 0.035f, g.c2);
            m.box(cx - W * 0.52f, ey + 0.035f, fz - 0.005f, cx + W * 0.52f, ey + 0.055f, fz + 0.04f, g.c);
        } else {
            for (int sd = -1; sd <= 1; sd += 2) {
                float x0 = sd < 0 ? cx - gap - lw : cx + gap, x1 = x0 + lw;
                RGB lens = g.shape == G_3D ? (sd < 0 ? rgb(230, 40, 40) : rgb(60, 200, 255)) : g.c2;
                m.box(x0 - 0.012f, ey - lh / 2 - 0.012f, fz, x1 + 0.012f, ey + lh / 2 + 0.012f, fz + 0.025f, g.shape == G_NERD ? ink : g.c);   // frame
                m.box(x0, ey - lh / 2, fz + 0.022f, x1, ey + lh / 2, fz + 0.03f, lens);
            }
            m.box(cx - gap - 0.005f, ey + lh * 0.1f, fz, cx + gap + 0.005f, ey + lh * 0.1f + 0.018f, fz + 0.02f, g.c);   // bridge
        }
        m.box(cx - W * 0.5f - 0.008f, ey, cz, cx - W * 0.5f, ey + 0.014f, fz + 0.02f, g.c);   // arms back to the ears
        m.box(cx + W * 0.5f, ey, cz, cx + W * 0.5f + 0.008f, ey + 0.014f, fz + 0.02f, g.c);
    }
    if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size());
}
static int accCat = 0;   // 0 hats, 1 glasses (shop list)
static void accPick(int i) {
    if (i < 0) return;
    const Acc *L = accCat ? SPECS : HATS; int n = accCat ? NGL : NHT, who = econ::who;
    if (i >= n) return;
    if (acc[who][accCat] == i) { showPopup("YOU'RE ALREADY WEARING IT"); return; }
    if (!((accOwned[accCat] >> i) & 1)) {
        int pr = (int)(L[i].price * (tattoo::done() >= 25 ? 0.8f : 1.f));
        ledger::tag(ledger::STYLE); if (!wallet::pay(pr)) { showPopup("CAN'T AFFORD IT"); return; }
        accOwned[accCat] |= 1 << i;
    }
    acc[who][accCat] = (uint8_t)i;
    char b[64]; snprintf(b, sizeof b, i ? "NOW WEARING: %s" : "%s", L[i].name); showPopup(b);
    playerEmote(EM_CHEER);
}
static void openAccList(int c) {
    accCat = c;
    const Acc *L = c ? SPECS : HATS; int n = c ? NGL : NHT;
    std::vector<act::Item> it(n);
    for (int i = 0; i < n; i++) {
        snprintf(it[i].label, 44, "%s", L[i].name);
        if (acc[econ::who][c] == i) snprintf(it[i].right, 24, "WEARING");
        else if ((accOwned[c] >> i) & 1) snprintf(it[i].right, 24, "OWNED");
        else snprintf(it[i].right, 24, "$%d", (int)(L[i].price * (tattoo::done() >= 25 ? 0.8f : 1.f)));
        it[i].enabled = true;
    }
    act::openMenu(c ? "THREADZ: GLASSES" : "THREADZ: HATS", it, accPick, "X BUY / WEAR   O BACK   (NEW LOOK = NEW DESCRIPTION)");
}
// hold D-pad up anywhere: the hats + glasses you own, on or off in a second
static int qlCat[24], qlIdx[24];
static void quickPick(int c) {
    if (c < 0 || c >= 24 || qlCat[c] < 0) return;
    int who = econ::who, k = qlCat[c], i = qlIdx[c];
    acc[who][k] = (uint8_t)i;
    const Acc *L = k ? SPECS : HATS;
    char b[64];
    if (i == 0) snprintf(b, sizeof b, k ? "GLASSES OFF" : "HAT OFF");
    else snprintf(b, sizeof b, "ON: %s", L[i].name);
    showPopup(b);
}
void openQuickLook() {
    std::vector<act::Item> it; int n = 0;
    for (int k = 0; k < 2; k++) {
        const Acc *L = k ? SPECS : HATS; int cnt = k ? NGL : NHT;
        for (int i = 0; i < cnt && n < 24; i++) if ((accOwned[k] >> i) & 1) {
            act::Item x{}; snprintf(x.label, 44, "%s", i == 0 ? (k ? "TAKE GLASSES OFF" : "TAKE HAT OFF") : L[i].name);
            snprintf(x.right, 24, acc[econ::who][k] == i && i ? "ON" : ""); x.enabled = acc[econ::who][k] != i;
            it.push_back(x); qlCat[n] = k; qlIdx[n] = i; n++;
        }
    }
    if (n <= 2) { showPopup("NO HATS OR GLASSES YET - THREADZ SELLS THEM"); return; }
    act::openMenu("QUICK CHANGE", it, quickPick, "X PUT ON   O BACK   (NEW LOOK = NEW DESCRIPTION)");
}
void saveAcc(ByteW &w) { w.put(accOwned[0]); w.put(accOwned[1]); for (int c = 0; c < econ::CREW; c++) { w.put(acc[c][0]); w.put(acc[c][1]); } }
void loadAcc(ByteR &r) {
    uint16_t a = r.get<uint16_t>(), b = r.get<uint16_t>(); if (!r.ok) return;
    accOwned[0] = a | 1; accOwned[1] = b | 1;
    for (int c = 0; c < econ::CREW; c++) { uint8_t h = r.get<uint8_t>(), g = r.get<uint8_t>(); if (r.ok) { acc[c][0] = h % NHT; acc[c][1] = g % NGL; } }
}

// ---------------------------------------------------------------- shop menus
static int curShop = -1, curBiz = -1, cat = 0;
static float discount() { return tattoo::done() >= 25 ? 0.8f : 1.f; }   // tattoo artists get the trade discount
static int priceOf(int c, int i) { const Look *L = c == 0 ? SHIRTS : c == 1 ? PANTS : HAIR; return (int)(L[i].price * discount()); }
static void openList(int c);
static void listPick(int i) {
    if (i < 0) return;
    int who = econ::who, n = cat == 0 ? NSH : cat == 1 ? NPA : NHA;
    if (i >= n) return;
    int pr = priceOf(cat, i);
    if (look[who][cat] == i) { showPopup("YOU'RE ALREADY WEARING IT"); return; }
    if ((ownedLook[cat] >> i) & 1) { look[who][cat] = (uint8_t)i; applyLook(who); showPopup("ALREADY YOURS - PUT IT ON"); return; }
    ledger::tag(ledger::STYLE); if (!wallet::pay(pr)) { showPopup("CAN'T AFFORD IT"); return; }
    look[who][cat] = (uint8_t)i; ownedLook[cat] |= 1 << i; applyLook(who);
    const Look *L = cat == 0 ? SHIRTS : cat == 1 ? PANTS : HAIR;
    char b[64]; snprintf(b, sizeof b, "%s: %s", cat == 2 ? "NEW HAIR" : "NEW LOOK", L[i].name); showPopup(b);
    playerEmote(EM_CHEER);
}
static void openList(int c) {
    cat = c;
    const Look *L = c == 0 ? SHIRTS : c == 1 ? PANTS : HAIR; int n = c == 0 ? NSH : c == 1 ? NPA : NHA;
    std::vector<act::Item> it(n);
    for (int i = 0; i < n; i++) {
        snprintf(it[i].label, 44, "%s", L[i].name);
        if (look[econ::who][c] == i) snprintf(it[i].right, 24, "WEARING");
        else snprintf(it[i].right, 24, "$%d", priceOf(c, i));
        it[i].enabled = true;
    }
    char t[48]; snprintf(t, sizeof t, c == 0 ? "THREADZ: SHIRTS" : c == 1 ? "THREADZ: TROUSERS" : "CLIPPERZ");
    act::openMenu(t, it, listPick, tattoo::done() >= 25 ? "X BUY   O BACK   (ARTIST DISCOUNT 20%)" : "X BUY   O BACK");
}
// the safehouse wardrobe: everything you've bought, free to swap
static int wardCat[48], wardIdx[48];
static void wardPick(int c) {
    if (c < 0 || c >= 48 || wardCat[c] < 0) return;
    if (wardCat[c] >= 3) { acc[econ::who][wardCat[c] - 3] = (uint8_t)wardIdx[c]; playerEmote(EM_CHEER); return; }
    look[econ::who][wardCat[c]] = (uint8_t)wardIdx[c]; applyLook(econ::who);
    playerEmote(EM_CHEER);
}
void openWardrobe() {
    std::vector<act::Item> it; int n = 0;
    const Look *L[3] = {SHIRTS, PANTS, HAIR}; int cnt[3] = {NSH, NPA, NHA}; const char *cn[3] = {"SHIRT", "TROUSERS", "HAIR"};
    for (int c = 0; c < 3; c++) for (int i = 0; i < cnt[c] && n < 48; i++) if ((ownedLook[c] >> i) & 1) {
        act::Item x{}; snprintf(x.label, 44, "%s: %s", cn[c], L[c][i].name);
        snprintf(x.right, 24, look[econ::who][c] == i ? "WEARING" : ""); x.enabled = true; it.push_back(x);
        wardCat[n] = c; wardIdx[n] = i; n++;
    }
    for (int k = 0; k < 2; k++) for (int i = 0; i < (k ? NGL : NHT) && n < 48; i++) if ((accOwned[k] >> i) & 1) {
        act::Item x{}; snprintf(x.label, 44, "%s", (k ? SPECS : HATS)[i].name);
        snprintf(x.right, 24, acc[econ::who][k] == i ? "WEARING" : ""); x.enabled = true; it.push_back(x);
        wardCat[n] = 3 + k; wardIdx[n] = i; n++;
    }
    act::openMenu("WARDROBE", it, wardPick, "X WEAR   O BACK   (BUY MORE AT THREADZ + CLIPPERZ)");
}
static void clothesPick(int i) { if (i == 0) openList(0); else if (i == 1) openList(1); else if (i == 2) openAccList(0); else if (i == 3) openAccList(1); }
static void bizPick(int c) {
    if (curBiz < 0 || c < 0) return;
    Business &b = list[curBiz];
    char m[64];
    if (!b.owned) {
        if (c == 0) {
            ledger::tag(ledger::PROPERTY); if (!wallet::pay(b.price)) { showPopup("NOT ENOUGH MONEY"); return; }
            b.owned = true; b.earned = 0;
            snprintf(m, sizeof m, "YOU OWN %s!", b.name); showPopup(m); playerEmote(EM_CHEER);
        }
        return;
    }
    if (c == 0) { int e = (int)b.earned; if (e > 0) { ledger::tag(ledger::TAKINGS); wallet::earn(e); b.earned = 0; snprintf(m, sizeof m, "COLLECTED $%d", e); showPopup(m); } else showPopup("NOTHING TO COLLECT YET"); }
    else if (c == 1 && !b.upgraded) {
        int cost = b.price / 2;
        ledger::tag(ledger::PROPERTY); if (!wallet::pay(cost)) { showPopup("NOT ENOUGH MONEY"); return; }
        b.upgraded = true; showPopup("UPGRADED - INCOME +50%");
    }
}
static int rate(const Business &b) { return b.upgraded ? b.perDay * 3 / 2 : b.perDay; }
static void openBiz(int i) {
    curBiz = i; Business &b = list[i];
    std::vector<act::Item> it;
    act::Item x{};
    if (!b.owned) {
        snprintf(x.label, 44, "BUY IT"); snprintf(x.right, 24, "$%d", b.price); x.enabled = wallet::total() >= b.price; it.push_back(x);
        snprintf(x.label, 44, "EARNS PER DAY"); snprintf(x.right, 24, "$%d", b.perDay); x.enabled = false; it.push_back(x);
    } else {
        snprintf(x.label, 44, "COLLECT EARNINGS"); snprintf(x.right, 24, "$%d", (int)b.earned); x.enabled = true; it.push_back(x);
        if (!b.upgraded) { snprintf(x.label, 44, "UPGRADE (+50%% INCOME)"); snprintf(x.right, 24, "$%d", b.price / 2); x.enabled = wallet::total() >= b.price / 2; it.push_back(x); }
        snprintf(x.label, 44, "EARNS PER DAY"); snprintf(x.right, 24, "$%d", rate(b)); x.enabled = false; it.push_back(x);
    }
    snprintf(x.label, 44, "LEAVE"); x.right[0] = 0; x.enabled = true; it.push_back(x);
    act::openMenu(b.name, it, bizPick, b.owned ? "X SELECT   O BACK   (SAFE HOLDS 3 DAYS OF TAKINGS)" : "X SELECT   O BACK");
}

// ---------------------------------------------------------------- world
void init() {
    for (auto &b : list) city::remap(b.sx, b.sz); for (auto &q : shops) city::remap(q.sx, q.sz);   // the tables are in the old map's coordinates
    for (auto &b : list) b.ok = act::shopSpot(b.sx, b.sz, b.x, b.z, b.h);
    for (auto &s : shops) s.ok = act::shopSpot(s.sx, s.sz, s.x, s.z, s.h);
    // never two counters on the same door
    for (int i = 0; i < NB; i++) for (int j = 0; j < i; j++) if (list[i].ok && list[j].ok && dist(list[i].x, list[i].z, list[j].x, list[j].z) < 6) list[i].ok = act::shopSpot(list[i].sx + 60, list[i].sz + 40, list[i].x, list[i].z, list[i].h);
    loadBase();
}
bool doorNear(float x, float z, float r) { for (auto &b : list) if (b.ok && dist(b.x, b.z, x, z) < r) return true; for (auto &s : shops) if (s.ok && dist(s.x, s.z, x, z) < r) return true; return false; }
static int atBiz() { for (int i = 0; i < NB; i++) if (list[i].ok && act::near(list[i].x, list[i].z, 2.4f)) return i; return -1; }
static int atShop() { for (int i = 0; i < NS; i++) if (shops[i].ok && act::near(shops[i].x, shops[i].z, 2.4f)) return i; return -1; }
bool update(float dt, const Input &in) {
    // takings build up with game time (1 day = 1440 game minutes), the safe holds 3 days' worth
    static float lastMin = -1;
    float gm = day * 1440.f + minutes;
    if (lastMin >= 0 && gm > lastMin) {
        float d = (gm - lastMin) / 1440.f;
        for (auto &b : list) if (b.owned) b.earned = std::min(b.earned + rate(b) * d, rate(b) * 3.f);
    }
    lastMin = gm; (void)dt;
    if (!(in.pressed & B_TRIANGLE)) return false;
    int b = atBiz();
    if (b >= 0) { openBiz(b); return true; }
    int s = atShop();
    if (s >= 0) {
        curShop = s;
        if (shops[s].kind == 1) openList(2);
        else {
            std::vector<act::Item> it(5);
            snprintf(it[0].label, 44, "SHIRTS"); it[0].enabled = true;
            snprintf(it[1].label, 44, "TROUSERS"); it[1].enabled = true;
            snprintf(it[2].label, 44, "HATS"); it[2].enabled = true;
            snprintf(it[3].label, 44, "GLASSES"); it[3].enabled = true;
            snprintf(it[4].label, 44, "LEAVE"); it[4].enabled = true;
            act::openMenu("THREADZ", it, clothesPick);
        }
        return true;
    }
    return false;
}
const char *prompt() {
    static char b[64];
    int i = atBiz();
    if (i >= 0) {
        if (!list[i].owned) snprintf(b, sizeof b, "TRIANGLE: %s - $%d", list[i].name, list[i].price);
        else snprintf(b, sizeof b, "TRIANGLE: COLLECT $%d", (int)list[i].earned);
        return b;
    }
    int s = atShop();
    if (s >= 0) { snprintf(b, sizeof b, "TRIANGLE: %s", shops[s].kind ? "CLIPPERZ - HAIRCUTS" : "THREADZ - CLOTHES"); return b; }
    return 0;
}
void drawWorld(float t) {
    float pulse = 0.85f + 0.15f * sinf(t * 4);
    for (auto &b : list) {
        if (!b.ok || !act::visible(b.x, b.z)) continue;
        RGB c = b.owned ? rgb(80, 255, 120) : rgb(255, 210, 60);
        act::ring(b.x, b.z, 2.2f * pulse, c);
        float y = world::height(b.x, b.z) + 3 + sinf(t * 2) * 0.25f;   // a spinning $ sign: two boxes
        act::mesh().obox({b.x, y, b.z}, 0.5f, 0.12f, 0.08f, t * 1.5f, c);
        act::mesh().obox({b.x, y, b.z}, 0.08f, 0.6f, 0.1f, t * 1.5f, c);
        if (b.owned && b.earned >= rate(b) * 0.5f) act::column(b.x, b.z, 0.8f, 6, rgb(80, 255, 120), 140);
    }
    for (auto &s : shops) {
        if (!s.ok || !act::visible(s.x, s.z)) continue;
        RGB c = s.kind ? rgb(120, 200, 255) : rgb(255, 140, 220);
        act::ring(s.x, s.z, 2.0f * pulse, c);
        float y = world::height(s.x, s.z) + 3 + sinf(t * 2) * 0.25f;
        if (s.kind) {   // barber pole
            act::mesh().cylinder({s.x, y - 0.6f, s.z}, 0.22f, 0.22f, 1.2f, 8, rgb(240, 240, 240));
            for (int k = 0; k < 3; k++) act::mesh().obox({s.x, y - 0.4f + k * 0.4f, s.z}, 0.24f, 0.06f, 0.24f, t * 2 + k, k % 2 ? rgb(40, 80, 220) : rgb(220, 40, 40));
        } else {        // a t-shirt
            act::mesh().obox({s.x, y, s.z}, 0.45f, 0.5f, 0.08f, t * 1.5f, c);
            act::mesh().obox({s.x, y + 0.3f, s.z}, 0.75f, 0.15f, 0.07f, t * 1.5f, c);
        }
    }
}
void blips(BlipFn f) {
    for (auto &b : list) if (b.ok) act::blipName = b.name, f(b.x, b.z, b.owned ? rgb(80, 255, 120) : rgb(255, 210, 60), mi(MI_STORE));
    for (auto &s : shops) if (s.ok) act::blipName = s.name, f(s.x, s.z, s.kind ? rgb(120, 200, 255) : rgb(255, 140, 220), mi(s.kind ? MI_SCISSORS : MI_SHIRT));
}
void stats(char out[][48], int &n) {
    int o = 0, inc = 0; for (auto &b : list) if (b.owned) { o++; inc += rate(b); }
    snprintf(out[n++], 48, "BUSINESSES: %d/%d  ($%d/DAY)", o, NB, inc);
}
void save(ByteW &w) {
    w.put((int)NB); for (auto &b : list) { w.put((uint8_t)b.owned); w.put((uint8_t)b.upgraded); w.put(b.earned); }
    for (int c = 0; c < econ::CREW; c++) for (int k = 0; k < 3; k++) w.put(look[c][k]);
    for (int k = 0; k < 3; k++) w.put(ownedLook[k]);
}
void load(ByteR &r) {
    int n = r.get<int>(); if (!r.ok) return;
    for (int i = 0; i < n && r.ok; i++) { uint8_t o = r.get<uint8_t>(), u = r.get<uint8_t>(); float e = r.get<float>(); if (r.ok && i < NB) { list[i].owned = o; list[i].upgraded = u; list[i].earned = e; } }
    for (int c = 0; c < econ::CREW; c++) for (int k = 0; k < 3; k++) { uint8_t v = r.get<uint8_t>(); if (r.ok) look[c][k] = v; }
    for (int k = 0; k < 3; k++) { uint16_t v = r.get<uint16_t>(); if (r.ok) ownedLook[k] = v | 1; }
    for (int c = 0; c < econ::CREW; c++) for (int k = 0; k < 3; k++) ownedLook[k] |= 1 << look[c][k];   // older saves: whatever you're wearing is yours
}
bool debug(const char *s) {
    int a, b;
    if (!strcmp(s, "goto biz")) { if (list[0].ok) debugTeleport(list[0].x, list[0].z); return true; }
    if (!strcmp(s, "goto threadz")) { if (shops[0].ok) debugTeleport(shops[0].x, shops[0].z); return true; }
    if (sscanf(s, "look %d %d", &a, &b) == 2) { look[econ::who][a % 3] = (uint8_t)b; applyLook(econ::who); return true; }
    if (sscanf(s, "mask %d", &a) == 1) { rob::maskOwned = rob::maskOn = a; return true; }
    if (!strcmp(s, "ownbiz")) { list[0].owned = true; return true; }
    if (!strcmp(s, "accinfo")) { printf("ACC hat %d glasses %d owned %x %x key %08x\n", acc[econ::who][0], acc[econ::who][1], accOwned[0], accOwned[1], lookKey(econ::who)); return true; }
    if (sscanf(s, "hat %d", &a) == 1) { acc[econ::who][0] = (uint8_t)(a % NHT); accOwned[0] |= 1 << (a % NHT); return true; }
    if (sscanf(s, "glasses %d", &a) == 1) { acc[econ::who][1] = (uint8_t)(a % NGL); accOwned[1] |= 1 << (a % NGL); return true; }
    if (!strcmp(s, "bizinfo")) { for (auto &q : list) printf("BIZ %s ok %d owned %d earned %.0f\n", q.name, q.ok, q.owned, q.earned); printf("OUTFIT regions lum %.2f %.2f %.2f tex %dx%d\n", regLum[0], regLum[1], regLum[2], TW, TH); return true; }
    return false;
}
}
