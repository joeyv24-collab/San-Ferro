// Phase 6 hub: the open world's activities plug in here. Shared pieces live here too:
// the comic list menu any shop can open, sprint stamina, world markers, and the save blob.
#include "tread.h"
#include "sideshow.h"
#include "wham.h"
#include "walkin.h"
#include "club.h"
#include "spot.h"
#include "beat.h"
#include "act.h"
#include "stage.h"
#include "taxi.h"
#include "rideme.h"
#include "errands.h"
#include "mart.h"
#include "web.h"
#include "hud.h"
#include "kit.h"
#include "audio.h"
#include <stdlib.h>
#include <algorithm>
#include <string>

namespace act {
// ---------------------------------------------------------------- markers
static MeshBuilder mb; static VtxVec glow, beam;
MeshBuilder &mesh() { return mb; }
void ring(float x, float z, float r, RGB c, uint8_t a) {
    float y = world::height(x, z) + 0.25f;
    Vtx q[6] = {{x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z-r,1,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},
                {x-r,y,z-r,0,0,c.r,c.g,c.b,a},{x+r,y,z+r,1,1,c.r,c.g,c.b,a},{x-r,y,z+r,0,1,c.r,c.g,c.b,a}};
    glow.insert(glow.end(), q, q + 6);
}
void column(float x, float z, float w, float h, RGB c, uint8_t a) {
    float y = world::height(x, z), yt = y + h; uint8_t t = 0;
    float cy = cameraYaw(), ox = cosf(cy) * w, oz = -sinf(cy) * w;
    Vtx q[6] = {{x-ox,y,z-oz,0,0,c.r,c.g,c.b,a},{x+ox,y,z+oz,0,0,c.r,c.g,c.b,a},{x+ox,yt,z+oz,0,0,c.r,c.g,c.b,t},
                {x-ox,y,z-oz,0,0,c.r,c.g,c.b,a},{x+ox,yt,z+oz,0,0,c.r,c.g,c.b,t},{x-ox,yt,z-oz,0,0,c.r,c.g,c.b,t}};
    beam.insert(beam.end(), q, q + 6);
}
void cone(float x, float z, float y, float h, float wide, float range, RGB c, uint8_t a) {
    const int N = 12; V3 p[N + 1]; for (int k = 0; k <= N; k++) { const float q = h - wide + 2 * wide * k / N; float r = 0.8f; for (; r < range; r += 0.9f) if (world::blocksShot(x + sinf(q) * r, z + cosf(q) * r, y + 1.5f)) break; p[k] = {x + sinf(q) * r, 0, z + cosf(q) * r}; p[k].y = std::max(y, world::height(p[k].x, p[k].z)) + 0.2f; }
    for (int k = 0; k < N; k++) { const Vtx v[3] = {{x, y + 0.2f, z, 0, 0, c.r, c.g, c.b, a}, {p[k].x, p[k].y, p[k].z, 0, 0, c.r, c.g, c.b, (uint8_t)(a / 3)}, {p[k + 1].x, p[k + 1].y, p[k + 1].z, 0, 0, c.r, c.g, c.b, (uint8_t)(a / 3)}}; beam.insert(beam.end(), v, v + 3); }
}
void flushMarkers() {
    if (!mb.v.empty()) drawArrays(mb.v.data(), (int)mb.v.size());
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    if (!beam.empty()) drawArrays(beam.data(), (int)beam.size());
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, fx::texture());
    if (!glow.empty()) drawArrays(glow.data(), (int)glow.size());
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_TEXTURE_2D);
    mb.clear(); glow.clear(); beam.clear();
}
bool near(float x, float z, float r) { return P.car < 0 && P.downT <= 0 && dist(P.x, P.z, x, z) < r; }
bool visible(float x, float z, float r) { return dist(P.x, P.z, x, z) < r; }
bool shopSpot(float x, float z, float &ox, float &oz, float &h) {
    // a sidewalk cell with a lot behind it: the door faces the street
    for (float rr = 0; rr < 360; rr += 8) for (int k = 0; k < 16; k++) {
        float a = k * PI / 8, sx = x + cosf(a) * rr, sz = z + sinf(a) * rr;
        if (world::cellAt(sx, sz) != world::C_WALK) continue;
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {1, 0, -1, 0};
        for (int d = 0; d < 4; d++) {
            if (world::cellAt(sx + DX[d] * 8, sz + DZ[d] * 8) == world::C_LOT && world::cellAt(sx - DX[d] * 8, sz - DZ[d] * 8) == world::C_ROAD) {
                ox = floorf(sx / 8) * 8 + 4 + DX[d] * 2.5f; oz = floorf(sz / 8) * 8 + 4 + DZ[d] * 2.5f; h = atan2f(-(float)DX[d], -(float)DZ[d]);
                return true;
            }
        }
        if (rr == 0) break;
    }
    return false;
}

// ---------------------------------------------------------------- list menu
static bool menuOn = false; static std::string mTitle, mHint; static std::vector<Item> mItems; static MenuFn mFn; static int mCur; static float mOpenT;
static void (*mMirror)(int, float) = 0; static float mClock = 0; float mirrorYaw = 0, mirrorCheerT = 9;   // somebody to look at while you choose
void withMirror(void (*draw)(int cur, float t), int at) { mMirror = draw; if (at > 0 && at < (int)mItems.size()) mCur = at; mOpenT = 1; } void mirrorCheer() { mirrorCheerT = 0; }
static void (*mSides)(int) = 0; void onSides(void (*fn)(int dir)) { mSides = fn; }   // L and R do something here
void openMenu(const char *title, const std::vector<Item> &items, MenuFn fn, const char *hint) {
    mTitle = title; mItems = items; mFn = fn; mCur = 0; menuOn = true; mOpenT = 0; mMirror = 0; mSides = 0; mHint = hint ? hint : "X SELECT   O BACK";
    while (mCur < (int)mItems.size() - 1 && !mItems[mCur].enabled) mCur++;
    audio::ui(1);
}
static void menuUpdate(const Input &in) {
    static float rep = 0; int n = (int)mItems.size();
    int mv = 0;
    if (in.pressed & B_UP) mv = -1; if (in.pressed & B_DOWN) mv = 1;
    if (const int q = stickRep(in.ly, rep)) mv = q;
    if (mv && n) { mCur = (mCur + mv + n) % n; audio::ui(0); }
    if (mMirror) { if (fabsf(in.rx) > 0.15f) mirrorYaw = wrapAngle(mirrorYaw + in.rx * 3.2f / 30); if (in.touches > 0 && in.tx > 640) { static float tx = 0; static double at = 0; const double now = plat_time(); if (now - at < 0.15) mirrorYaw = wrapAngle(mirrorYaw + (in.tx - tx) * 0.012f); tx = in.tx; at = now; } }
    if (mSides && (in.pressed & (B_L | B_R))) { void (*f)(int) = mSides; menuOn = false; audio::ui(0); f(in.pressed & B_R ? 1 : -1); return; }
    if (in.pressed & B_CROSS) {
        if (n && mItems[mCur].enabled) { menuOn = false; audio::ui(1); MenuFn f = mFn; f(mCur); }
        else audio::ui(2);
    } else if (in.pressed & (B_CIRCLE | B_TRIANGLE)) { menuOn = false; MenuFn f = mFn; f(-1); }
}
static void menuDraw() {
    static kit::Slide sl; static int frame = 0; frame++; mOpenT += FRAME; mClock += FRAME; mirrorCheerT += FRAME; if (mMirror) mMirror(mCur, mClock); begin2D();
    const float w = 580, rowH = 38; const int n = (int)mItems.size(), show = std::min(n, 9); const float h = 92 + rowH * show, x = mMirror ? 34 : SCREEN_W / 2 - w / 2, y0 = SCREEN_H / 2 - h / 2 + 10, y = y0 + kit::sheet(x, y0, w, h, mTitle.c_str(), mOpenT * (mMirror ? 9 : 1), 0, !mMirror);
    const int first = std::max(0, std::min(mCur - 4, n - 9)); sl.step(y + 42 + (mCur - first) * rowH, frame); kit::bar(sl, x + 12, w - 24, rowH - 4, mClock);
    for (int i = first; i < n && i < first + 9; i++) {
        const float ry = y + 50 + (i - first) * rowH; const bool sel = i == mCur; const Item &it = mItems[i]; const float rw = it.right[0] ? std::min(200.f, textWidth(it.right, 2.3f)) : 0;
        kit::put(x + 34, ry, kit::commas(it.label), 2.3f, w - 80 - rw, !it.enabled ? sel ? rgb(168, 150, 126) : kit::OFF : sel ? rgb(255, 255, 255) : hud::INK, sel ? 0.1f : 0); if (it.right[0]) kit::putR(x + w - 28, ry, kit::commas(it.right), 2.3f, 200, !it.enabled ? kit::OFF : sel ? kit::GOLD : kit::GOOD);
    }
    if (first > 0) kit::arrow(x + w / 2, y + 36, 6, 2, kit::SUB); if (first + 9 < n) kit::arrow(x + w / 2, y + 42 + show * rowH + 4, 6, 3, kit::SUB);   // there's more
    kit::foot(x + 24, y + h - 22, 0, mHint.c_str()); end2D();
}

// ---------------------------------------------------------------- stamina
static float stamina = 1; static bool winded = false; static float boostT = 0; static bool hundred = false; static float hunT = -1, breathT = 0;   // hundred: you've done the lot
void sprintBoost(float sec) { boostT = sec; stamina = 1; winded = false; }
void breath(float k) { stamina = std::min(1.f, stamina + k); if (stamina > 0.3f) winded = false; }
float sprintMul() { return boostT > 0 ? 1.22f : 1; }
float stam() { return stamina; }
bool canSprint() { return !winded; }
static void updateStamina(float dt) {
    bool sprinting = P.car < 0 && P.speed > 8.4f;
    if (hundred) stamina = 1; breathT -= dt;
    if (boostT > 0) { stamina = 1; if ((boostT -= dt) <= 0) showPopup("THE TREMOR'S WORN OFF"); }
    if (cable::riding()) stamina += 0.7f * dt;
    else if (sprinting) stamina -= (jobs::gold(J_NOODLE) ? 0.055f : 0.11f) * dt;
    else stamina += (P.speed < 0.5f ? 0.22f : 0.13f) * dt;
    stamina = clampf(stamina, 0, 1);
    if (stamina <= 0 && !winded) { winded = true; static int told = 0; if (told < 2 || breathT <= 0) { told++; breathT = 900; showPopup("OUT OF BREATH"); } }   // you know. The bar says so
    if (winded && stamina > 0.3f) winded = false;
}

// ---------------------------------------------------------------- a hundred percent
static void hundredTick(float dt) {
    if (hunT >= 0 && (hunT += dt) > 9) hunT = -1; static float look = 4; if (hundred || !playing() || P.car >= 0 || police::stars() > 0 || P.downT > 0 || (look -= dt) > 0) return; look = 3; if (ui::complete() < 1) return;
    hundred = true; hunT = 0; kirby::crown(true); wallet::bank += 250000; for (int i = 0; i < 10; i++) wallet::dropCash(P.x + cosf(i * 0.63f) * 3.2f, P.z + sinf(i * 0.63f) * 3.2f, 100); playerEmote(EM_CHEER); audio::pass(); audio::win(2); plat_log("a hundred percent");
}
static void hundredHUD() {
    if (hunT < 0) return; const float in = hud::easeBack(clampf(hunT / 0.5f, 0, 1)), out = clampf((9 - hunT) / 0.6f, 0, 1); const uint8_t a = (uint8_t)(255 * std::min(clampf(hunT * 4, 0, 1), out)); static VtxVec B; B.clear();
    for (int i = 0; i < 12; i++) { const float q = i * PI / 6 + hunT * 0.25f, w = 0.13f; B.push_back({480, 190, 0, 0, 0, 255, 196, 60, (uint8_t)(a * 0.55f)}); B.push_back({480 + cosf(q - w) * 620 * in, 190 + sinf(q - w) * 620 * in, 0, 0, 0, 255, 160, 40, 0}); B.push_back({480 + cosf(q + w) * 620 * in, 190 + sinf(q + w) * 620 * in, 0, 0, 0, 255, 160, 40, 0}); } drawArrays(B.data(), (int)B.size());
    const char *t = "SAN FERRO'S YOURS"; const float s = 7.4f * (0.6f + 0.4f * in); hud::slant2D(480 - 400 * in, 148, 800 * in, 92, 22, hud::INK, (uint8_t)(a * 0.94f)); hud::slant2D(480 - 400 * in, 234, 800 * in, 7, 2, hud::ORANGE, a); hud::comicText(480 - textWidth(t, s) / 2, 166, t, s, rgb(255, 214, 70), a, 0.18f);
    if (hunT > 0.7f) { static const char *L[] = {"100%.  THERE ISN'T A STREET LEFT THAT DOESN'T KNOW YOU", "$250,000 IN THE BANK.  YOU NEVER RUN OUT OF BREATH.  KIRBY GETS A CROWN"}; for (int i = 0; i < 2; i++) { const float k = clampf((hunT - 0.7f - i * 0.5f) * 4, 0, 1); hud::slant2D(480 - 300, 252 + i * 30, 600, 25, 6, hud::INK, (uint8_t)(a * k * 0.85f)); text2D(480 - textWidth(L[i], 1.9f) / 2, 258 + i * 30, L[i], 1.9f, i ? rgb(255, 226, 150) : rgb(255, 255, 255), (uint8_t)(a * k), 0.1f, false); } }
}
// ---------------------------------------------------------------- dispatch
void init() { gangs::init(); tattoo::init(); extras::init(); biz::init(); cable::init(); boats::init(); wallet::init(); heists::init(); farm::init(); }
bool modal() { return comic::active() || story::talking() || menuOn || tattoo::active() || heists::active() || farm::active() || errands::active() || mart::active() || stage::active() || club::active(); }
void whichModal() {
#ifndef __vita__
    printf("MODAL"); if (comic::active()) printf(" %s", "comic::active()"); if (story::talking()) printf(" %s", "story::talking()"); if (menuOn) printf(" %s", "menuOn"); if (tattoo::active()) printf(" %s", "tattoo::active()"); if (heists::active()) printf(" %s", "heists::active()"); if (farm::active()) printf(" %s", "farm::active()"); if (errands::active()) printf(" %s", "errands::active()"); if (mart::active()) printf(" %s", "mart::active()"); if (stage::active()) printf(" %s", "stage::active()"); if (club::active()) printf(" %s", "club::active()"); printf("\n"); fflush(stdout);
#endif
}
void updateModal(const Input &in, float dt) { if (comic::active()) comic::update(in, dt); else if (story::talking()) story::updateTalk(in); else if (stage::active()) stage::updateModal(in, dt); else if (club::active()) club::updateModal(in, dt); else if (menuOn) menuUpdate(in); else if (farm::active()) farm::updateModal(in, dt); else if (errands::active()) errands::updateModal(in, dt); else if (mart::active()) mart::updateModal(in, dt); else if (tattoo::active()) tattoo::update(in, dt); else if (heists::active()) heists::updateModal(in, dt); }
void drawModal() { if (comic::active()) { comic::draw(); return; } if (stage::active()) { stage::draw(); if (story::talking()) story::drawTalk(FRAME); return; } if (club::active()) { club::draw(); return; } if (tattoo::active()) tattoo::draw(); if (heists::active()) heists::draw(); if (farm::active()) farm::draw(); if (errands::active()) errands::draw(); if (mart::active()) mart::draw(); if (menuOn) menuDraw(); if (story::talking()) story::drawTalk(FRAME); }
bool riding() { return cable::riding(); }
bool frozen() { return extras::digging() || gangs::drilling(); }
void ride(const Input &in, float dt) { cable::ride(in, dt); }
bool update(float dt, const Input &in) {
    if (playing() && police::stars() == 0 && P.car < 0 && econ::who == 0 && comic::opening()) { story::opening(); return false; }   // a new game opens on this
    updateStamina(dt); hundredTick(dt);
    cable::update(dt);
    flow::update(dt, in);
    bool used = false; { bool busy = jobs::active() || rob::active() || extras::busy() || cable::riding() || heists::active(); const bool was = story::active(); used = story::update(dt, in, busy || events::active()); if (was && !story::active()) used = true; /* the press that finishes a job doesn't open the next door along */ events::update(dt, busy || story::active()); }
    sideshow::update(dt, jobs::active() || rob::active() || extras::busy() || cable::riding() || heists::active() || story::active() || events::active() || P.passenger); boats::update(dt); club::update(dt); errands::update(dt); web::update(dt); kirby::update(dt); beat::update(dt);
    if (!used && (in.pressed & B_TRIANGLE) && P.car < 0 && P.downT <= 0) {
        if (beat::tri()) used = true;
        else if (cable::tryBoard()) used = true;
        else if (tattoo::tri() || stage::tri() || club::tri()) used = true;
    }
    Input in2 = in; if (used) in2.pressed &= ~B_TRIANGLE;
    bags::update(dt, in2, used); if (used) in2.pressed &= ~B_TRIANGLE;
    if (gangs::update(dt, in2)) { used = true; in2.pressed &= ~B_TRIANGLE; in2.held &= ~B_TRIANGLE; }
    if (heists::update(dt, in2)) { used = true; in2.pressed &= ~B_TRIANGLE; in2.held &= ~B_TRIANGLE; }
    if (wallet::update(dt, in2)) { used = true; in2.pressed &= ~B_TRIANGLE; }
    if (farm::update(dt, in2, jobs::active() || rob::active() || extras::busy() || cable::riding() || story::active() || events::active())) { used = true; in2.pressed &= ~B_TRIANGLE; }
    if (pit::update(dt, in2)) { used = true; in2.pressed &= ~B_TRIANGLE; }
    used |= biz::update(dt, in2);
    if (used) in2.pressed &= ~B_TRIANGLE;
    used |= extras::update(dt, in2);
    rideme::update(dt); rideme::keys(in2); if (taxi::update(dt, used ? Input() : in2)) used = true;
    if (kirby::pet(used ? Input() : in2)) used = true;
    return used;
}
void drawWorld(float t) {
    web::drawWorld(t); walkin::drawWorld(t); spot::drawWorld(t); club::drawWorld(t); stage::drawWorld(t); kirby::drawWorld(t); beat::drawWorld(t); pit::drawWorld(t); gangs::drawWorld(t); heists::drawWorld(t); wallet::drawWorld(t); bags::drawWorld(t); tattoo::drawWorld(t); extras::drawWorld(t); events::drawWorld(t); story::drawWorld(t); biz::drawWorld(t); taxi::drawWorld(); farm::drawWorld(t); cable::drawWorld(t);
    flushMarkers();
}
void drawHUD() {
    if (!modal()) beat::hud(FRAME); if (!jobs::active() && !story::active() && !events::active()) sideshow::hud();
    if (!jobs::active() && !extras::busy() && !rob::active()) { if (farm::raiding()) farm::hud(); else events::hud(); }
    if (!jobs::active() && !extras::busy() && !rob::active() && !events::active() && !farm::raiding()) story::hud();
    flow::hud(); if (P.car < 0) arms::hud(); pit::hud(); extras::hud(); hundredHUD(); tattoo::hud(); gangs::hud(); heists::hud(); bags::hud();
}
const char *prompt() {
    if (const char *p = story::prompt()) return p;
    if (const char *p = stage::prompt()) return p;
    if (const char *p = club::prompt()) return p;
    if (const char *p = beat::prompt()) return p;
    if (const char *p = cable::prompt()) return p;
    if (const char *p = heists::prompt()) return p;
    if (const char *p = pit::prompt()) return p;
    if (const char *p = gangs::prompt()) return p;
    if (const char *p = wallet::prompt()) return p;
    if (const char *p = bags::prompt()) return p;
    if (const char *p = tattoo::prompt()) return p;
    if (const char *p = farm::prompt()) return p;
    if (const char *p = biz::prompt()) return p;
    if (const char *p = extras::prompt()) return p;
    if (const char *p = crew::ridePrompt()) return p;
    if (const char *p = taxi::prompt()) return p;
    return kirby::prompt();
}
const char *blipName = 0;   // set by whoever's about to add one, so the map can say what it is
static void (*blipAdd)(float, float, RGB, const char *);
static void blipThunk(float x, float z, RGB c, const char *ch) { blipAdd(x, z, c, ch); }
void blips(void (*add)(float x, float z, RGB c, const char *ch)) {
    blipAdd = add;
    web::blips(blipThunk); sideshow::blips(blipThunk); stage::blips(blipThunk); club::blips(blipThunk); pit::blips(blipThunk); gangs::blips(blipThunk); heists::blips(blipThunk); wallet::blips(blipThunk); bags::blips(blipThunk); tattoo::blips(blipThunk); extras::blips(blipThunk); biz::blips(blipThunk); farm::blips(blipThunk); cable::blips(blipThunk); boats::blips(blipThunk);
}
int markers(float *xz, RGB *col, int max) { int n = extras::markers(xz, col, max); n += events::markers(xz + n * 2, col + n, max - n); n += farm::markers(xz + n * 2, col + n, max - n); return n + story::markers(xz + n * 2, col + n, max - n); }
void onKill(float x, float z) { extras::onKill(x, z); pit::onKill(x, z); }
float rampH(float x, float z) { return extras::rampH(x, z); }
bool clearZone(float x, float z) { return extras::clearZone(x, z); }
void stats(char out[][48], int &n) {
    snprintf(out[n++], 48, "BEST STYLE COMBO: $%d", flow::bestCombo()); snprintf(out[n++], 48, "STREET EVENTS WON: %d", events::count());
    snprintf(out[n++], 48, "TATTOOS INKED: %d", tattoo::done()); if (stage::best()) snprintf(out[n++], 48, "VAL'S BEST NIGHT: $%d", stage::best());
    gangs::stats(out, n); heists::stats(out, n); biz::stats(out, n); farm::stats(out, n); extras::stats(out, n);
}
bool debug(const char *s) {
    if (!strncmp(s, "hundred", 7)) { for (auto &h : prop::houses) h.owned = true; for (auto &d : econ::dealers) d.found = true; for (int j = 0; j < NJOBS; j++) jobs::best[j] = std::max(jobs::best[j], jobs::goldMark(j)); extras::finish(); gangs::finish(); biz::finish(); farm::finish(); econ::breakCameras(); printf("COMPLETE %.3f\n", ui::complete()); return true; }   // test harness: one of everything
    if (!strncmp(s, "stam ", 5)) { stamina = (float)atof(s + 5); return true; }
#ifndef __vita__
    if (wires::debug(s)) return true;
#endif
    return tread::debug(s) || sideshow::debug(s) || wham::debug(s) || club::debug(s) || spot::debug(s) || walkin::debug(s) || rideme::debug(s) || stage::debug(s) || beat::debug(s) || crew::debug(s) || arms::debug(s) || web::debug(s) || kirby::debug(s) || pit::debug(s) || comic::debug(s) || controls::debug(s) || flow::debug(s) || events::debug(s) || story::debug(s) || home::debug(s) || wallet::debug(s) || heists::debug(s) || gangs::debug(s) || bags::debug(s) || tattoo::debug(s) || extras::debug(s) || biz::debug(s) || farm::debug(s) || errands::debug(s) || mart::debug(s) || ledger::debug(s) || cable::debug(s) || boats::debug(s);
}
// ---------------------------------------------------------------- save blob: tagged sections, so any piece can grow later
void save(std::vector<uint8_t> &out) {
    ByteW w{out};
    w.put((uint32_t)0x31544341);   // "ACT1"
    for (int j = OLD_NJOBS; j < NJOBS; j++) w.put(jobs::best[j]);
    auto section = [&](uint32_t tag, void (*fn)(ByteW &)) {
        std::vector<uint8_t> tmp; ByteW t{tmp}; fn(t);
        w.put(tag); w.put((int)tmp.size()); out.insert(out.end(), tmp.begin(), tmp.end());
    };
    section('Z', stage::save); section('H', [](ByteW &s) { s.put((uint8_t)hundred); });
    section('S', [](ByteW &s) { s.put(econ::stashMarked); });
    section('T', tattoo::save); section('X', extras::save); section('B', biz::save); section('G', gangs::save);
    section('W', wallet::save); section('A', biz::saveAcc); section('C', controls::save); section('F', flow::save); section('E', events::save); section('M', story::save); section('D', farm::save); section('R', errands::save); section('L', ledger::save); section('K', comic::save); section('N', mart::save); section('V', spot::save); section('P', club::save);
    w.put((uint32_t)0);
}
void load(const uint8_t *p, const uint8_t *e) {
    ByteR r{p, e};
    if (r.get<uint32_t>() != 0x31544341 || !r.ok) return;
    for (int j = OLD_NJOBS; j < NJOBS; j++) { int v = r.get<int>(); if (r.ok) jobs::best[j] = v; }
    hundred = false; hunT = -1; stage::reset(); spot::reset(); club::reset();
    while (r.ok) {
        uint32_t tag = r.get<uint32_t>(); if (!r.ok || tag == 0) break;
        int n = r.get<int>(); if (!r.ok || n < 0 || r.p + n > r.e) break;
        ByteR s{r.p, r.p + n};
        if (tag == 'C') controls::load(s); else if (tag == 'F') flow::load(s); else if (tag == 'E') events::load(s); else if (tag == 'M') story::load(s); else if (tag == 'D') farm::load(s); else if (tag == 'R') errands::load(s); else if (tag == 'L') ledger::load(s); else if (tag == 'K') comic::load(s); else if (tag == 'N') mart::load(s); else if (tag == 'V') spot::load(s); else if (tag == 'P') club::load(s); else
        if (tag == 'Z') stage::load(s); else if (tag == 'H') { const uint8_t v = s.get<uint8_t>(); hundred = s.ok && v; }
        else if (tag == 'S') { int v = s.get<int>(); if (s.ok) econ::stashMarked = v; }
        else if (tag == 'T') tattoo::load(s); else if (tag == 'X') extras::load(s); else if (tag == 'B') biz::load(s); else if (tag == 'G') gangs::load(s); else if (tag == 'W') wallet::load(s); else if (tag == 'A') biz::loadAcc(s);
        r.p += n;
    }
    for (int i = 0; i < econ::CREW; i++) biz::applyLook(i); kirby::crown(hundred);
}
}
