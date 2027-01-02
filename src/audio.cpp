// The sound. Everything you hear was made in tools/sound and packed into two files: snd.bin (effects, loops, engines; stays in memory)
// and radio.bin (eight stations, read off the card a second and a half ahead). This file mixes them: 32 kHz stereo, on a core of its own.
// The game thread only drops events in a ring and sets targets; the mixer eases towards them, so nothing ever clicks or waits.
//   world bus: one-shots (placed, muffled by distance) + loops + engines + a small reverb; sinks underwater when time stops
//   radio:     clear in the car, a thump through somebody else's door on the street
//   ui bus:    dry and always clear
#include "fetch.h"
#include "audio.h"
#include "act.h"
#include "game.h"
#include "world.h"
#include "citymap.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <atomic>
#include <vector>
#ifdef __vita__
#include <psp2/audioout.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#endif

namespace audio {
static const int RATE = 32000, BLOCK = 512, NVOICE = 28;
static const float TAU = 6.2831853f;
static uint32_t seed = 12345;
static float noise() { seed = seed * 1664525u + 1013904223u; return (int32_t)seed * (1.f / 2147483648.f); }
static float rnd01() { static uint32_t s = 77; s = s * 1664525u + 1013904223u; return (s >> 8) * (1.f / 16777216.f); }   // the game thread's own dice
static float lpA(float fc) { return fc >= 15000 ? 1.f : 1 - expf(-TAU * fc / RATE); }

// ---------------------------------------------------------------- the bank
struct Snd { char name[24]; uint32_t off, len, rate; uint8_t fmt, ch, loop, pad; int16_t st[4]; uint32_t pad2; };   // fmt 0: 16-bit, 1: ADPCM. st: the decoder's state where the loop joins up
static uint8_t *file = 0; static const Snd *bank = 0; static int nBank = 0; static std::atomic<bool> bankUp(false);   // up: all here, and the mixer may touch it
static const int16_t *pcm(const Snd &s) { return (const int16_t *)(file + s.off); }
static int findSnd(const char *n) { for (int i = 0; i < nBank; i++) if (!strncmp(bank[i].name, n, 24)) return i; return -1; }

#define SFX(X) X(pistol) X(smg) X(shotgun) X(pistol_far) X(shotgun_far) X(gun_empty) X(mag_out) X(mag_in) X(rack) X(shell_in) X(pump) X(bullet_hit) X(bullet_metal) X(bullet_glass) X(casing) X(lock_target) X(bullseye) X(punch) X(punch_big) X(whoosh) X(counter) \
  X(body_fall) X(clothesline) X(explosion) X(explosion_far) X(crash_light) X(crash_heavy) X(glass_smash) X(prop_break) X(thing_hit) X(door_open) X(door_close) X(car_start) X(handbrake) X(trunk) X(horn) X(car_alarm_chirp) \
  X(nitro_on) X(blowoff) X(gear) X(step_hard) X(step_soft) X(step_wood) X(roll) X(jump_land) X(cash) X(coins) X(pickup) X(item_get) X(buy) X(bag_drop) X(bag_lift) X(phone_buzz) X(phone_send) X(camera_shutter) X(spray) X(keys) \
  X(drill_bite) X(safe_click) X(safe_open) X(ui_move) X(ui_accept) X(ui_back) X(ui_deny) X(ui_tab) X(ui_open) X(ui_close) X(wheel_open) X(wheel_tick) X(map_lock) X(waypoint_set) X(popup) X(arrived) \
  X(win_small) X(win_mid) X(jackpot) X(mission_pass) X(wasted) X(busted) X(star_up) X(stars_gone) X(district) \
  X(gull) X(sealion) X(parrot) X(pigeon_coo) X(pigeon_fly) X(dog_bark) X(cat) X(duck) X(crow) X(foghorn) X(cable_bell) X(ship_horn) X(thunder) X(church_bell) X(distant_siren) X(distant_horn) X(busker_bongo) X(street_piano) X(bus_airbrake) X(garbage_lid) X(crosswalk_beep) \
  X(blade) X(slice) X(clang) X(swordout) X(batcrack) X(bread) X(iron) X(rifle) X(magnum) X(mini) X(rocket) X(spinup) X(pin) X(roar) X(ooh) X(bell) X(purr) X(hiss) X(mrrp) X(yowl) X(jingle)
#define X(n) F_##n,
enum { SFX(X) NFX };
#undef X
#define X(n) #n,
static const char *FXN[] = {SFX(X)};
#undef X
static int fxAt[NFX][5], fxN[NFX];
#define LOOPS(X) X(bed_downtown) X(bed_streets) X(bed_night) X(bed_park) X(bed_shore) X(bed_wind) X(bed_crowd) X(bed_warehouse) X(bed_room) X(bed_club) X(rain) X(rain_roof) X(wind_rush) X(siren_wail) X(siren_yelp) X(heli) \
  X(tyre_squeal) X(tyre_scrub) X(road_roll) X(metal_scrape) X(fire) X(hose) X(boat_water) X(cable_car) X(neon_buzz) X(spray_loop) X(saw_idle) X(saw_cut) X(flamejet)
#define X(n) L_##n,
enum { LOOPS(X) NLOOP };
#undef X
#define X(n) #n,
static const char *LPN[] = {LOOPS(X)};
#undef X
static int lpAt[NLOOP];
enum { E_I4, E_HATCH, E_SPORT, E_V8, E_TRUCK, E_BOAT, E_SKI, E_EV, E_MOTO, E_TWIN, E_THUMP, E_MOPED, NENG };
static const char *ENGN[NENG] = {"i4", "hatch", "sport", "v8", "truck", "boat", "ski", "ev", "moto", "twin", "thump", "moped"};
static const int LAY = 5; static const float CYCLES = 20;   // every engine loop holds twenty turns of the engine, whatever its speed
struct EngLayer { const int16_t *d[2]; float len[2], rpm; }; static EngLayer eng[NENG][LAY]; static bool engOk = false;

static void loadBank() {
    long n = 0; file = (uint8_t *)plat_load("snd.bin", &n); if (!file || n < 8 || memcmp(file, "SFS1", 4)) { plat_log("audio: no snd.bin"); return; }
    uint32_t c; memcpy(&c, file + 4, 4); bank = (const Snd *)(file + 8); nBank = (int)c;
    for (int i = 0; i < NFX; i++) { fxN[i] = 0; char b[32]; for (int k = 1; k <= 4; k++) { snprintf(b, sizeof b, "%s_%d", FXN[i], k); int j = findSnd(b); if (j >= 0) fxAt[i][fxN[i]++] = j; } if (!fxN[i]) { int j = findSnd(FXN[i]); if (j >= 0) fxAt[i][fxN[i]++] = j; } if (!fxN[i]) plat_log("audio: no %s", FXN[i]); }
    for (int i = 0; i < NLOOP; i++) { lpAt[i] = findSnd(LPN[i]); if (lpAt[i] < 0) plat_log("audio: no loop %s", LPN[i]); }
    engOk = true;
    for (int e = 0; e < NENG; e++) for (int l = 0; l < LAY; l++) for (int k = 0; k < 2; k++) { char b[32]; snprintf(b, sizeof b, "eng_%s_%d%s", ENGN[e], l, k ? "on" : "off"); int j = findSnd(b); if (j < 0) { engOk = false; continue; } eng[e][l].d[k] = pcm(bank[j]); eng[e][l].len[k] = (float)bank[j].len; eng[e][l].rpm = CYCLES * 120 * RATE / (float)bank[j].len; }
}
// ---------------------------------------------------------------- ADPCM
static const int16_t ST[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int8_t IX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
struct Dec { int p = 0, i = 0; inline int step(int c) { const int s = ST[i]; int v = s >> 3; if (c & 4) v += s; if (c & 2) v += s >> 1; if (c & 1) v += s >> 2; p += c & 8 ? -v : v; if (p > 32767) p = 32767; else if (p < -32768) p = -32768; i += IX[c & 7]; if (i < 0) i = 0; else if (i > 88) i = 88; return p; } };

// ---------------------------------------------------------------- game -> mixer
struct Ev { int16_t snd; uint8_t ui, duck; float gl, gr, pitch, lp, send; };   // lp: 0..1 one-pole coefficient. duck: how far the music steps back, per cent
static Ev ring[128]; static std::atomic<int> rHead(0), rTail(0);
struct LoopT { volatile float gl, gr, pitch, lp; }; static LoopT LT[NLOOP];
struct EngT { volatile float gl, gr, rpm, load, lp; volatile int set, id; }; static const int NE = 3; static EngT ET[NE];
static volatile float vSfx = 1, vMus = 1, tRevG = 0, tRevFb = 0.6f, tSlap = 0, tFocus = 1, tMusL = 0, tMusR = 0, tMusLp = 1, tScr = 0, tStatic = 0;

// ---------------------------------------------------------------- radio: a reader that keeps a second and a half ahead, and the mixer that eats it
struct Station { char name[24], tag[48], ad[3][64]; }; struct Track { uint32_t st, off, blocks, last; char title[32], artist[32]; };
static std::vector<Station> stations; static std::vector<Track> tracks; static const int BL = 1024, BB = 2 * (4 + BL / 2), NB = 48;
struct Slot { int gen, track, len; float g0, g1; uint8_t d[BB]; }; static Slot slots[NB]; static std::atomic<unsigned> sW(0), sR(0);
static std::atomic<int> wantGen(0); static volatile int wantTrack = -1, wantBlock = 0, nowTrack = -1;
#ifdef __vita__
static SceUID rf = -1; static bool rOpen() { rf = sceIoOpen("app0:assets/radio.bin", SCE_O_RDONLY, 0); return rf >= 0; }
static bool rRead(uint32_t off, void *d, int n) {   // files don't always survive the console going to sleep: open it again and carry on
    if (rf >= 0 && sceIoPread(rf, d, n, off) == n) return true; static int tries = 0; if (stations.empty() || (++tries & 7) != 1) return false; if (rf >= 0) sceIoClose(rf); if (!rOpen() || sceIoPread(rf, d, n, off) != n) return false; tries = 0; return true;
}
#else
static FILE *rf = 0; static bool rOpen() { char p[512]; const char *root = getenv("SF_ASSETS"); snprintf(p, sizeof p, "%s/radio.bin", root ? root : "assets"); rf = fopen(p, "rb"); return rf != 0; }
static bool rRead(uint32_t off, void *d, int n) { return !fseek(rf, off, SEEK_SET) && (int)fread(d, 1, n, rf) == n; }
#endif
static void loadRadio() {
    uint32_t h[4]; if (!rOpen() || !rRead(0, h, 16) || memcmp(h, "SFR1", 4) || h[1] > 16 || h[2] > 64 || h[3] != (uint32_t)BL) { plat_log("audio: no radio.bin"); return; }
    stations.resize(h[1]); tracks.resize(h[2]); if (!rRead(16, stations.data(), (int)(h[1] * sizeof(Station))) || !rRead(16 + h[1] * sizeof(Station), tracks.data(), (int)(h[2] * sizeof(Track)))) { stations.clear(); tracks.clear(); }
}
static bool radioFill() {   // one block, if there's room. Reader thread on the console, in line on the desktop. A tune goes round once, or twice if the station's only got the two, then fades into whatever the station plays between tunes, and then the next
    static int gen = -1, tr = -1, bl = 0, lap = 0, laps = 1; auto lapsOf = [](int t) { int n = 0; for (auto &q : tracks) n += q.st == tracks[t].st && q.title[0]; return n > 2 || !tracks[t].title[0] ? 1 : 2; }; const int g = wantGen.load(std::memory_order_acquire); if (g != gen) { gen = g; tr = wantTrack; bl = wantBlock; lap = 0; if (tr >= 0 && tr < (int)tracks.size()) laps = lapsOf(tr); }
    if (tr < 0 || tr >= (int)tracks.size()) return false; const unsigned w = sW.load(std::memory_order_relaxed); if (w - sR.load(std::memory_order_acquire) >= NB) return false;
    if (bl >= (int)tracks[tr].blocks) { bl = 0; if (++lap >= laps) { lap = 0; int n = tr; do n = (n + 1) % (int)tracks.size(); while (tracks[n].st != tracks[tr].st); tr = n; laps = lapsOf(tr); } }
    const Track &T = tracks[tr]; const int left = lap == laps - 1 && T.title[0] ? (int)T.blocks - bl : 99; const float F = 24; Slot &s = slots[w % NB]; s.gen = gen; s.track = tr; s.len = bl == (int)T.blocks - 1 ? (int)T.last : BL; s.g0 = left <= F ? left / F : 1; s.g1 = left <= F ? (left - 1) / F : 1;
    if (!rRead(T.off + bl * BB, s.d, BB)) memset(s.d, 0, BB); bl++; sW.store(w + 1, std::memory_order_release); return true;
}
static float musBuf[2][BL]; static int musAt = BL, musLen = BL;
static bool musicNext() {
    const int g = wantGen.load(std::memory_order_acquire);
    for (;;) { const unsigned r = sR.load(std::memory_order_relaxed); if (r == sW.load(std::memory_order_acquire)) return false; Slot &s = slots[r % NB]; if (s.gen != g) { sR.store(r + 1, std::memory_order_release); continue; }
        for (int c = 0; c < 2; c++) { const uint8_t *q = s.d + c * (4 + BL / 2); Dec d; int16_t p; memcpy(&p, q, 2); d.p = p; d.i = q[2] > 88 ? 88 : q[2]; q += 4; float *o = musBuf[c]; for (int i = 0; i < BL; i += 2, q++) { o[i] = d.step(*q & 15) * (1.f / 32768); o[i + 1] = d.step(*q >> 4) * (1.f / 32768); } }
        if (s.g0 < 1) for (int i = 0; i < BL; i++) { const float k = s.g0 + (s.g1 - s.g0) * i * (1.f / BL); musBuf[0][i] *= k; musBuf[1][i] *= k; }
        musLen = s.len; nowTrack = s.track; sR.store(r + 1, std::memory_order_release); musAt = 0; return true; }
}

// ---------------------------------------------------------------- mixer (mixer thread only)
struct Voice { const int16_t *d = 0; uint32_t len = 0, pos = 0, frac = 0, step = 0; float gl = 0, gr = 0, lp = 1, y = 0, send = 0; bool ui = false; };
static Voice voices[NVOICE];
struct LoopS { float gl = 0, gr = 0, pitch = 1, lp = 1, y[2] = {0, 0}; uint32_t pos = 0, frac = 0; Dec d[2]; int a[2] = {0, 0}, b[2] = {0, 0}; bool init = false; }; static LoopS LS[NLOOP];
struct EngS { float gl = 0, gr = 0, rpm = 800, load = 0, ph = 0, lp = 1, y = 0; int set = -1, id = -1; }; static EngS ES[NE];
static float duck = 0, revG = 0, revFb = 0.6f, slap = 0, focus_ = 1, musL = 0, musR = 0, musLp = 1, scrG = 0, statG = 0;
static float mw[BLOCK * 2], mu[BLOCK * 2], snd_[BLOCK];
static void startVoice(const Ev &e) {
    if (e.snd < 0 || e.snd >= nBank) return; const Snd &s = bank[e.snd]; if (s.fmt || !s.len) return;
    int pick = -1; float worst = 1e9f;
    for (int i = 0; i < NVOICE; i++) { if (!voices[i].d) { pick = i; break; } const float rem = (1 - voices[i].pos / (float)voices[i].len) * (voices[i].gl + voices[i].gr) + (voices[i].ui ? 1 : 0); if (rem < worst) { worst = rem; pick = i; } }   // steal the quietest / most finished
    Voice &v = voices[pick]; v.d = pcm(s); v.len = s.len; v.pos = v.frac = 0; v.step = (uint32_t)(e.pitch * 65536.f * s.rate / RATE); v.gl = e.gl; v.gr = e.gr; v.lp = e.lp; v.y = 0; v.send = e.send; v.ui = e.ui != 0; duck = std::max(duck, e.duck * 0.01f);
}
static inline void ease(float &c, float t, float k) { c += (t - c) * k; }
static void mixVoice(Voice &v, int n) {
    float *o = v.ui ? mu : mw; const float gl = v.gl, gr = v.gr, a = v.lp, send = v.send; float y = v.y; uint32_t pos = v.pos, fr = v.frac; const uint32_t st = v.step, last = v.len - 1; const int16_t *d = v.d;
    for (int i = 0; i < n; i++) {
        if (pos >= last) { v.d = 0; return; }
        const float s0 = d[pos], s = (s0 + (d[pos + 1] - s0) * (fr * (1.f / 65536))) * (1.f / 32768); y += a * (s - y);
        o[i * 2] += y * gl; o[i * 2 + 1] += y * gr; snd_[i] += y * send; fr += st; pos += fr >> 16; fr &= 65535;
    }
    v.pos = pos; v.frac = fr; v.y = y;
}
static void mixLoop(int k, int n) {
    LoopS &L = LS[k]; const LoopT &T = LT[k]; const int id = lpAt[k]; if (id < 0) return; const float g0 = L.gl, g1 = L.gr; ease(L.gl, T.gl, 0.14f); ease(L.gr, T.gr, 0.14f); if (L.gl + L.gr + g0 + g1 < 0.0008f) { L.gl = L.gr = 0; L.pitch = T.pitch; L.lp = T.lp; return; }
    ease(L.pitch, T.pitch, 0.25f); ease(L.lp, T.lp, 0.2f); const Snd &s = bank[id]; const int ch = s.ch; const uint8_t *q = file + s.off; const uint32_t half = s.len / 2; if (!L.init) { L.init = true; for (int c = 0; c < ch; c++) { L.d[c].p = s.st[c * 2]; L.d[c].i = s.st[c * 2 + 1]; } }
    const uint32_t step = (uint32_t)(std::max(0.05f, L.pitch) * 65536.f * s.rate / RATE); const float a = L.lp, dl = (L.gl - g0) / n, dr = (L.gr - g1) / n; float gl = g0, gr = g1;
    for (int i = 0; i < n; i++) {
        L.frac += step; while (L.frac >= 65536) { L.frac -= 65536; for (int c = 0; c < ch; c++) { const uint8_t v = q[c * half + (L.pos >> 1)]; L.a[c] = L.b[c]; L.b[c] = L.d[c].step(L.pos & 1 ? v >> 4 : v & 15); } if (++L.pos >= s.len) { L.pos = 0; for (int c = 0; c < ch; c++) { L.d[c].p = s.st[c * 2]; L.d[c].i = s.st[c * 2 + 1]; } } }
        const float f = L.frac * (1.f / 65536); const float x = (L.a[0] + (L.b[0] - L.a[0]) * f) * (1.f / 32768); L.y[0] += a * (x - L.y[0]); float r = L.y[0]; if (ch == 2) { const float z = (L.a[1] + (L.b[1] - L.a[1]) * f) * (1.f / 32768); L.y[1] += a * (z - L.y[1]); r = L.y[1]; }
        gl += dl; gr += dr; mw[i * 2] += L.y[0] * gl; mw[i * 2 + 1] += r * gr;
    }
}
static void mixEngine(int k, int n) {
    EngS &E = ES[k]; const EngT &T = ET[k]; const bool swap = T.id != E.id; const float g0 = E.gl, g1 = E.gr; ease(E.gl, swap ? 0 : T.gl, swap ? 0.4f : 0.12f); ease(E.gr, swap ? 0 : T.gr, swap ? 0.4f : 0.12f);
    if (swap && E.gl + E.gr < 0.004f) { E.id = T.id; E.set = T.set; E.rpm = T.rpm; E.load = T.load; E.lp = T.lp; }
    if (E.set < 0 || E.gl + E.gr + g0 + g1 < 0.0008f) return;
    const float r0 = E.rpm, l0 = E.load; if (!swap) { ease(E.rpm, T.rpm, 0.30f); ease(E.load, T.load, 0.30f); ease(E.lp, T.lp, 0.2f); } const EngLayer *L = eng[E.set]; int i = 0; while (i < LAY - 2 && E.rpm > L[i + 1].rpm) i++;
    float w = clampf((E.rpm - L[i].rpm) / (L[i + 1].rpm - L[i].rpm), 0, 1); const float wa = cosf(w * PI / 2), wb = sinf(w * PI / 2), on0 = l0, don = (E.load - l0) / n; float dgl = (E.gl - g0) / n, dgr = (E.gr - g1) / n, gl = g0, gr = g1, ph = E.ph, r = r0, on = on0, y = E.y; const float dr = (E.rpm - r0) / n, kph = 1.f / (120 * CYCLES * RATE), a = E.lp;
    const EngLayer &A = L[i], &B = L[i + 1]; auto rd = [&](const EngLayer &q, int m) { const float p = ph * q.len[m]; int j = (int)p; const float f = p - j; const int len = (int)q.len[m]; if (j >= len) j = 0; const int j2 = j + 1 >= len ? 0 : j + 1; const float s = q.d[m][j]; return s + (q.d[m][j2] - s) * f; };
    for (int s = 0; s < n; s++) {
        r += dr; ph += r * kph; if (ph >= 1) ph -= 1; on += don; float x = 0; if (wa > 0.02f) x += wa * (rd(A, 1) * on + rd(A, 0) * (1 - on)); if (wb > 0.02f) x += wb * (rd(B, 1) * on + rd(B, 0) * (1 - on));
        y += a * (x * (1.f / 32768) - y); gl += dgl; gr += dgr; mw[s * 2] += y * gl; mw[s * 2 + 1] += y * gr;
    }
    E.ph = ph; E.y = y;
}
// a street, not a cathedral: four short delay lines feeding each other, and the slap that comes back off the towers
static float rv[4][2048], sl[8192]; static int rvAt = 0, slAt = 0; static float rvLp[4];
static void mixReverb(int n) {
    static const int D[4] = {1117, 1367, 1559, 1801}; if (revG < 0.001f && slap < 0.001f) return; const float fb = revFb * 0.5f;
    for (int i = 0; i < n; i++) {
        const float x = snd_[i] + 1e-12f; float o[4], sum = 0; for (int k = 0; k < 4; k++) { const float v = rv[k][(rvAt - D[k]) & 2047]; rvLp[k] += 0.38f * (v - rvLp[k]); o[k] = rvLp[k]; sum += o[k]; }
        for (int k = 0; k < 4; k++) rv[k][rvAt] = x + (sum - 2 * o[k]) * fb; rvAt = (rvAt + 1) & 2047;
        sl[slAt] = x; const float a = sl[(slAt - 3300) & 8191], b = sl[(slAt - 4700) & 8191]; slAt = (slAt + 1) & 8191; mw[i * 2] += (o[0] - o[2]) * revG + a * slap; mw[i * 2 + 1] += (o[1] - o[3]) * revG + b * slap;
    }
}
static void mix(int16_t *out, int n) {   // n stereo frames, n <= BLOCK
    const bool up = bankUp.load(std::memory_order_acquire); while (up && rTail.load(std::memory_order_relaxed) != rHead.load(std::memory_order_acquire)) { const int t = rTail.load(std::memory_order_relaxed); startVoice(ring[t]); rTail.store((t + 1) & 127, std::memory_order_release); }
    memset(mw, 0, sizeof(float) * 2 * n); memset(mu, 0, sizeof(float) * 2 * n); memset(snd_, 0, sizeof(float) * n);
    for (auto &v : voices) if (v.d) mixVoice(v, n);
    if (up) { for (int k = 0; k < NLOOP; k++) mixLoop(k, n); if (engOk) for (int k = 0; k < NE; k++) mixEngine(k, n); }
    ease(revG, tRevG, 0.05f); ease(revFb, tRevFb, 0.05f); ease(slap, tSlap, 0.05f); mixReverb(n);
    ease(scrG, tScr, 0.45f); if (scrG > 0.002f) { static float e = 0, a = 0, b = 0; const float a1 = lpA(7200), a2 = lpA(2300); for (int i = 0; i < n; i++) { if (noise() > 0.985f) e = 0.55f + 0.45f * fabsf(noise()); e *= 0.9978f; a += a1 * (noise() - a); b += a2 * (a - b); const float s = (a - b) * scrG * (0.35f + e); mu[i * 2] += s; mu[i * 2 + 1] += s; } }   // a coin on foil: gritty high noise that catches and lets go
    // ---- the radio
    const float m0 = musL, m1 = musR; ease(musL, tMusL, 0.10f); ease(musR, tMusR, 0.10f); ease(musLp, tMusLp, 0.15f); duck *= powf(0.35f, n / (float)RATE); if (duck < 0.01f) duck = 0; const float dk = 1 - 0.75f * duck;
    static float yl = 0, yr = 0, zl = 0, zr = 0; const float step = 1.f / n; bool dead = false;
    for (int i = 0; i < n && !dead; i++) { if (musAt >= musLen && !musicNext()) { dead = true; break; } const float a = musLp, u = i * step, gl = (m0 + (musL - m0) * u) * dk, gr = (m1 + (musR - m1) * u) * dk; yl += a * (musBuf[0][musAt] - yl); yr += a * (musBuf[1][musAt] - yr); zl += a * (yl - zl); zr += a * (yr - zr); musAt++; mu[i * 2] += zl * gl; mu[i * 2 + 1] += zr * gr; }
    ease(statG, tStatic, 0.3f); if (statG > 0.002f) { static float a = 0, b = 0, w = 0; for (int i = 0; i < n; i++) { w += 0.0007f * (noise() - w * 0.02f); a += 0.45f * (noise() - a); b += 0.08f * (a - b); const float s = (a - b) * statG * (0.6f + 6 * fabsf(w)); mu[i * 2] += s; mu[i * 2 + 1] += s; } }   // between stations
    // ---- time standing still puts the world behind a door; then everything through a soft ceiling
    ease(focus_, tFocus, 0.12f); static float f1[2], f2[2]; const float fa = focus_, vs = vSfx; const bool open_ = fa > 0.985f;
    for (int i = 0; i < n * 2; i++) {
        float w = mw[i]; const int c = i & 1; f1[c] += fa * (w - f1[c]); f2[c] += fa * (f1[c] - f2[c]); if (!open_) w = f2[c];
        float x = w * vs + mu[i]; if (x > 3) x = 3; else if (x < -3) x = -3; x = x * (27 + x * x) / (27 + 9 * x * x); out[i] = (int16_t)(x * 32000);
    }
}

// ---------------------------------------------------------------- backends
static bool on = false;
#ifdef __vita__
static int port = -1; static int16_t vbuf[2][BLOCK * 2];
static int audioThread(SceSize, void *) { int cur = 0; for (;;) { mix(vbuf[cur], BLOCK); sceAudioOutOutput(port, vbuf[cur]); cur ^= 1; } return 0; }
static int readerThread(SceSize, void *) { for (;;) { if (!radioFill()) sceKernelDelayThread(12000); } return 0; }
static void backendInit() {
    port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, BLOCK, RATE, SCE_AUDIO_OUT_MODE_STEREO); if (port < 0) { plat_log("audio: port %x", port); return; }
    int vol[2] = {SCE_AUDIO_VOLUME_0DB, SCE_AUDIO_VOLUME_0DB}; sceAudioOutSetVolume(port, (SceAudioOutChannelFlag)(SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH), vol);
    SceUID th = sceKernelCreateThread("sf_audio", audioThread, 0x10000100 - 16, 0x8000, 0, 0x20000, 0); if (th < 0) return;   // the second user core, a bit above the game thread's priority
    if (!tracks.empty()) { SceUID r = sceKernelCreateThread("sf_radio", readerThread, 0x10000100 + 8, 0x4000, 0, 0x20000, 0); if (r >= 0) sceKernelStartThread(r, 0, 0); }
    sceKernelStartThread(th, 0, 0); on = true;
}
static void backendFrame() {}
#else
static FILE *wav = 0; static uint32_t wavBytes = 0; static double wavAcc = 0;
static void wavHeader() {
    uint32_t r = RATE, br = RATE * 4, sz = 36 + wavBytes; uint16_t fmt = 1, ch = 2, ba = 4, bits = 16; uint32_t f16 = 16;
    fseek(wav, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, wav); fwrite(&sz, 4, 1, wav); fwrite("WAVEfmt ", 1, 8, wav); fwrite(&f16, 4, 1, wav);
    fwrite(&fmt, 2, 1, wav); fwrite(&ch, 2, 1, wav); fwrite(&r, 4, 1, wav); fwrite(&br, 4, 1, wav); fwrite(&ba, 2, 1, wav); fwrite(&bits, 2, 1, wav);
    fwrite("data", 1, 4, wav); fwrite(&wavBytes, 4, 1, wav);
    fseek(wav, 0, SEEK_END);
}
static void wavClose() { if (wav) { wavHeader(); fclose(wav); wav = 0; } }
static void backendInit() { const char *p = getenv("SF_AUDIO_WAV"); if (!p) return; wav = fopen(p, "wb"); if (!wav) return; wavHeader(); atexit(wavClose); on = true; }
static double lastT = -1;
static void backendFrame() {
    if (!wav) return;
    double now = plat_time(), dt = plat_fixed_step() ? (double)FIXED : (lastT < 0 ? 1 / 30.0 : now - lastT);
    lastT = now; if (dt > 0.1) dt = 0.1;
    wavAcc += dt * RATE; int16_t b[BLOCK * 2]; for (int i = 0; i < 12 && radioFill(); i++) {}
    while (wavAcc >= 1) { int n = wavAcc > BLOCK ? BLOCK : (int)wavAcc; mix(b, n); fwrite(b, 4, n, wav); wavBytes += n * 4; wavAcc -= n; }
    static int fr; if (++fr % 30 == 0) { wavHeader(); fflush(wav); }   // valid file even if killed
}
#endif
double mixCost() {   // test harness: seconds of processor per second of sound, with everything going at once
    int16_t b[BLOCK * 2]; for (int k = 0; k < NLOOP; k++) { LT[k].gl = LT[k].gr = 0.2f; LT[k].pitch = 1; LT[k].lp = 0.5f; } for (int k = 0; k < NE; k++) { ET[k].id = k + 1; ET[k].set = k; ET[k].rpm = 2500; ET[k].load = 0.6f; ET[k].gl = ET[k].gr = 0.2f; ET[k].lp = 0.6f; } tRevG = 0.3f; tMusL = tMusR = 0.4f;
    const double t = plat_time(); for (int i = 0; i < 625; i++) { if (i % 8 == 0) for (int k = 0; k < NVOICE; k++) { const int h = rHead.load(); ring[h] = {(int16_t)fxAt[F_explosion][0], 0, 0, 0.1f, 0.1f, 1, 0.5f, 0.1f}; rHead.store((h + 1) & 127); } while (radioFill()) {} mix(b, BLOCK); } return (plat_time() - t) / 10;
}

// ---------------------------------------------------------------- game side
static float boomT = -1, boomV = 0, cashCool = 0, crunchCool = 0, punchCool = 0, hitCool = 0, hoseT = 0, scrT = 0, scrK = 0, throttle = 0, scrapeT = 0, scrapeK = 0, statT = 0, starCool = 0, uiCool = 0, textCool = 0, sawT = 0, flameT = 0; static bool sawBites = false;
static int lastMoney = -1; static bool soundThisFrame = false, popupPending = false, rideCold = false; static float sideDoorT = -1;
static float envSend = 0.2f, shut = 0;   // how much of a street there is for things to echo in; how closed-in you are (in a car, in a room)
static int volS = 8, volM = 7, station = -1, picked = -2, cardStation = -1, cardTrack = -1; static float cardT = 0; static double clock_ = 0;

static void push(int snd, float gl, float gr, float pitch, float lp, float send, bool ui, int duckPc) {
    const int h = rHead.load(std::memory_order_relaxed), n = (h + 1) & 127; if (snd < 0 || n == rTail.load(std::memory_order_acquire)) return;    // full: drop
#ifndef __vita__
    static const bool logOn = getenv("SF_AUDIO_LOG") != 0; if (logOn) printf("AUDIO: %.24s L%.2f R%.2f p%.2f lp%.2f\n", bank[snd].name, gl, gr, pitch, lp);
#endif
    ring[h] = {(int16_t)snd, (uint8_t)ui, (uint8_t)duckPc, gl, gr, pitch, lp, send}; rHead.store(n, std::memory_order_release);
}
static float place(float x, float z, float ref, float maxD, float &gl, float &gr) {   // returns the distance
    const float dx = x - P.x, dz = z - P.z, d = sqrtf(dx * dx + dz * dz), g = d >= maxD ? 0 : (1 - d / maxD) * ref / (ref + d), yaw = cameraYaw(), rx = -cosf(yaw), rz = sinf(yaw);   // screen-right in world x,z
    float pan = d > 0.5f ? (dx * rx + dz * rz) / d : 0; pan = clampf(pan * 0.8f, -0.8f, 0.8f); const float a = (pan + 1) * PI * 0.25f; gl = g * cosf(a) * 1.4142f; gr = g * sinf(a) * 1.4142f; return d;
}
static float jitter(float amt) { return 1 + (rnd01() * 2 - 1) * amt; }
static int variant(int fx) { static uint8_t was[NFX]; const int n = fxN[fx]; if (n < 1) return -1; int k = n == 1 ? 0 : (int)(rnd01() * n) % n; if (n > 1 && k == was[fx]) k = (k + 1) % n; was[fx] = (uint8_t)k; return fxAt[fx][k]; }
static float dull(float d) { return lpA(std::max(900.f, 15500 * expf(-d / 75)) * (1 - 0.72f * shut)); }   // the air takes the top off, and so does a shut window
static void at(int fx, float x, float z, float vol, float ref, float maxD, float pitch = 1, int duckPc = 0, int which = -1) {
    if (!on) return; float gl, gr; const float d = place(x, z, ref, maxD, gl, gr); gl *= vol * (1 - 0.35f * shut); gr *= vol * (1 - 0.35f * shut); if (gl + gr < 0.004f) return;
    push(which >= 0 && which < fxN[fx] ? fxAt[fx][which] : variant(fx), gl, gr, pitch, dull(d), envSend * (gl + gr) * (0.5f + std::min(1.f, d / 50)), false, (int)(duckPc * std::min(1.f, gl + gr)));
}
static void flat(int fx, float vol, float pitch = 1, int duckPc = 0) { if (on) { vol *= volS * volS / 64.f; push(variant(fx), vol, vol, pitch, 1, 0, true, duckPc); soundThisFrame = true; } }
static void close(int fx, float vol, float pitch = 1, float send = 0.3f) { if (on) push(variant(fx), vol, vol, pitch, 1, envSend * send * vol, false, 0); }   // yours: feet, hands, your own car

static void arrive() { static bool been = false; if (been) return; been = true; loadBank(); bankUp.store(nBank > 0, std::memory_order_release); plat_log("audio: %d sounds", nBank); }   // fifteen megabytes: the music and the title don't wait for them
void init() { if (!plat_fixed_step()) for (int i = (int)(fmod(plat_time() * 1e6, 4000)); i > 0; i--) rnd01(); loadRadio(); backendInit(); wantTrack = -1; if ((plat_fixed_step() && !getenv("SF_FREE")) || !fetch::coming("snd.bin")) arrive(); plat_log("audio: %d stations", (int)stations.size()); }
void shot(int w, float x, float z) {
    float gl, gr; const float d = place(x, z, 14, 260, gl, gr); const int F = w == weapons::W_SMG ? F_smg : w == weapons::W_SHOTGUN ? F_shotgun : w == weapons::W_RIFLE ? F_rifle : w == weapons::W_MAGNUM ? F_magnum : w == weapons::W_MINIGUN ? F_mini : w == weapons::W_ROCKET ? F_rocket : F_pistol;
    if (d > 62) { at(w == weapons::W_SHOTGUN ? F_shotgun_far : F_pistol_far, x, z, 1.5f, 40, 300, jitter(0.07f), 20); return; }
    at(F, x, z, F == F_smg ? 0.50f : F == F_shotgun || F == F_magnum ? 0.78f : F == F_mini ? 0.46f : F == F_rifle ? 0.56f : F == F_rocket ? 0.85f : 0.62f, 16, 200, jitter(0.035f), F == F_shotgun ? 60 : 38);
}
void emptyGun() { close(F_gun_empty, 0.5f); }
void reload(int k) { static const int F[5] = {F_mag_out, F_mag_in, F_rack, F_shell_in, F_pump}; static const float V[5] = {0.42f, 0.55f, 0.52f, 0.50f, 0.62f}; if (k >= 0 && k < 5) close(F[k], V[k]); }
void casing(float x, float z) { static float cool = 0; static double was = 0; if (clock_ - was < 0.05 && cool > 0) return; cool = 1; was = clock_; at(F_casing, x, z, 0.26f, 8, 30, jitter(0.12f)); }
void bullet(int what, float x, float z) { if (hitCool > 0) return; hitCool = 0.035f; at(what == 1 ? F_bullet_metal : what == 2 ? F_bullet_glass : F_bullet_hit, x, z, what == 1 ? 0.5f : 0.42f, 10, 90, jitter(0.10f)); }
void bullseye() { flat(F_bullseye, 0.55f); }
void punch(bool hit, float x, float z) { if (punchCool > 0) return; punchCool = 0.09f; at(hit ? F_punch : F_whoosh, x, z, hit ? 0.75f : 0.38f, 10, 60, jitter(0.08f), hit ? 15 : 0); }
void strike(int hit, int kind, float x, float z) {   // your own: what it landed as
    if (hit <= 0) { at(F_whoosh, x, z, kind >= 2 ? 0.5f : 0.4f, 10, 60, (kind >= 2 ? 0.86f : 1.f) * jitter(0.06f)); return; }
    if (hit == peds::HIT_COUNTER) { at(F_counter, x, z, 0.8f, 12, 60, 1, 30); at(F_punch_big, x, z, 0.6f, 12, 60, jitter(0.05f)); } else if (kind == 3) at(F_clothesline, x, z, 0.85f, 12, 60, 1, 30); else if (hit == peds::HIT_FLOOR) at(F_punch_big, x, z, 0.85f, 12, 60, jitter(0.05f), 30); else at(F_punch, x, z, 0.75f, 12, 60, jitter(0.07f), 15);
}
void bodyFall(float x, float z) { at(F_body_fall, x, z, 0.6f, 9, 50, jitter(0.08f)); }
void explosion(float x, float z) { float gl, gr; if (place(x, z, 30, 400, gl, gr) > 95) at(F_explosion_far, x, z, 1.3f, 60, 520, jitter(0.05f), 40); else at(F_explosion, x, z, 0.95f, 40, 400, jitter(0.05f), 90); }
void carBumps() {
    float best = 0, graze = 0; const Car *bc = 0; for (auto &c : cars) { if (c.bump > best) { best = c.bump; bc = &c; } if (P.car >= 0 && &c == &cars[P.car]) graze = c.bump; }
    if (graze > 0.02f && P.car >= 0 && fabsf(carSpeed(cars[P.car])) > 5) { scrapeT = 0.12f; scrapeK = clampf(fabsf(carSpeed(cars[P.car])) / 22, 0.2f, 1); }
    if (crunchCool > 0 || !bc || best < 0.22f) return; const float v = clampf(best / 1.6f, 0.15f, 1.f);
    if (best > 0.85f) { at(F_crash_heavy, bc->x, bc->z, 0.45f + 0.5f * v, 16, 170, (1.08f - 0.16f * v) * jitter(0.05f), (int)(60 * v)); if (best > 1.5f) at(F_glass_smash, bc->x, bc->z, 0.4f, 12, 90, jitter(0.08f)); } else at(F_crash_light, bc->x, bc->z, 0.30f + 0.6f * v, 13, 130, (1.1f - 0.1f * v) * jitter(0.07f), 20); crunchCool = 0.13f;
}
static float myDoor = 9;   // how long since one shut right next to you
void door(bool shut, float x, float z) { const float dx = x - P.x, dz = z - P.z; const bool mine = dx * dx + dz * dz < 16; if (mine && shut) myDoor = 0; if (mine) close(shut ? F_door_close : F_door_open, shut ? 0.5f : 0.42f); else at(shut ? F_door_close : F_door_open, x, z, 0.5f, 8, 48, jitter(0.06f)); }
void broke(float x, float z, int kind) { at(kind == 1 ? F_glass_smash : kind == 2 ? F_garbage_lid : F_prop_break, x, z, 0.6f, 12, 90, jitter(0.10f)); }
void playerInput(float t) { throttle = t; }
static int shifted = 0; int shifts() { return shifted; } float pedal() { return throttle; }   // how many times your gearbox has gone up, and where your foot is
void kerb(float x, float z, float k, bool mine) { static double was = 0; if (clock_ - was < (mine ? 0.05 : 0.12)) return; was = clock_; if (mine) close(F_jump_land, 0.34f * k, 0.66f * jitter(0.06f)); else at(F_jump_land, x, z, 0.30f * k, 8, 40, 0.66f * jitter(0.08f)); }
void backing(float x, float z) { at(F_crosswalk_beep, x, z, 0.34f, 9, 50, 0.84f); }
void overrun(float x, float z) { at(F_blowoff, x, z, 0.20f, 12, 50, 1.25f * jitter(0.08f)); }
void coinsDown(float x, float z) { at(F_garbage_lid, x, z, 0.22f, 9, 45, 1.5f * jitter(0.06f)); }
void hose() { hoseT = 0.12f; }
void saw(bool biting) { sawT = 0.12f; sawBites = biting; } void flame() { flameT = 0.12f; } void spinUp() { close(F_spinup, 0.5f); } void swordOut() { close(F_swordout, 0.55f); } void pin() { close(F_pin, 0.5f); }
void cat(int k, float x, float z) { static const int SN[5] = {F_purr, F_yowl, F_hiss, F_mrrp, F_jingle}; static const float V[5] = {0.9f, 0.45f, 0.4f, 0.5f, 0.22f}; k = std::max(0, std::min(4, k)); at(SN[k], x, z, V[k], 12, 90, 0.96f + (rand() & 63) * 0.0013f); }
void pump(bool up, float x, float z) { static double was[2]; if (clock_ - was[up] < 0.05) return; was[up] = clock_; if (up) at(F_bus_airbrake, x, z, 0.34f, 10, 60, 1.75f * jitter(0.08f)); else at(F_thing_hit, x, z, 0.42f, 10, 60, 0.62f * jitter(0.08f)); }   // hydraulics: the pumps, and what comes back down
static float othG[2] = {0, 0}, othP = 1, gatG[2] = {0, 0};   // other people's tyres, and a crowd with somewhere to be: call every frame
void slide(float x, float z, float k) { float l, r; const float d = place(x, z, 10, 80, l, r); if ((l + r) * k > othG[0] + othG[1]) { othG[0] = l * k * 0.5f; othG[1] = r * k * 0.5f; othP = 0.84f + 0.08f * sinf((float)clock_ * 1.7f) - 0.0006f * d; } }
void gathering(float x, float z, float k) { float l, r; place(x, z, 16, 110, l, r); gatG[0] = l * k; gatG[1] = r * k; }
void arena(int k) { flat(k == 0 ? F_roar : k == 1 ? F_ooh : F_bell, k == 2 ? 0.7f : 0.6f); }
void blade(int k, float x, float z, float pitch) {   // 0 through the air, 1 through somebody, 2 off something hard, 3 wood, 4 bread, 5 a nine-iron, 6 something heavy through the air
    static double was[7]; if (k < 0 || k > 6 || clock_ - was[k] < 0.03) return; was[k] = clock_; static const int F[7] = {F_blade, F_slice, F_clang, F_batcrack, F_bread, F_iron, F_whoosh}; static const float V[7] = {0.50f, 0.80f, 0.60f, 0.85f, 0.70f, 0.75f, 0.55f};
    at(F[k], x, z, V[k], 12, k == 0 || k == 6 ? 60 : 90, pitch * jitter(0.07f), k == 1 || k == 3 || k == 5 ? 22 : 0);
}
void scratch(float k) { scrT = 0.07f; scrK = k; }
void win(int n) { flat(n <= 0 ? F_win_small : n == 1 ? F_win_mid : F_jackpot, 0.6f, 1, n > 1 ? 80 : 30); }
void thunder(float delay, float vol) { boomT = delay; boomV = vol; }
void critter(int k, float x, float z, float pitch) {   // town.cpp's list
    static const int SN[8] = {F_sealion, F_parrot, F_busker_bongo, F_busker_bongo, F_duck, F_crash_light, F_street_piano, F_dog_bark}; static const float V[8] = {0.55f, 0.4f, 0.5f, 0.45f, 0.4f, 0.6f, 0.6f, 0.6f}; if (k >= 0 && k < 8) at(SN[k], x, z, V[k], 12, 110, pitch * (k == 3 ? 1.38f : 1.f));
}
void honk(uint32_t id, float x, float z, float vol) { at(F_horn, x, z, 0.5f * vol, 14, 130, 0.96f + 0.08f * ((id * 2654435761u >> 20) & 15) / 15.f, 0, (int)(id * 2654435761u >> 28) % 3); }
void lock(int k, float x, float z) {
    static int snap = -2, psst = -1, hush = -1; if (snap == -2) { snap = findSnd("snap_1"); psst = findSnd("psst_1"); hush = findSnd("hush_1"); } if (!on) return;
    float gl = 1, gr = 1, d = 0; const float V[9] = {0.6f, 0.6f, 0.6f, 0.6f, 0.75f, 0.5f, 0.6f, 0.4f, 0.55f}; if (k < 0 || k > 8) return; if (x >= 0) d = place(x, z, 10, k == 5 ? 130 : 70, gl, gr); if (gl + gr < 0.01f) return;
    if (k == 5 && x >= 0) { honk((uint32_t)(x * 3) ^ (uint32_t)(z * 7), x, z, 1); return; } const int s = k == 0 ? snap : k == 6 ? psst : k == 8 ? hush : variant(k == 1 || k == 7 ? F_safe_click : k == 2 ? F_thing_hit : k == 3 ? F_safe_open : k == 4 ? F_glass_smash : F_horn);
    push(s, gl * V[k], gr * V[k], k == 7 ? 1.5f : k == 2 ? 1.35f : 1, x < 0 ? 1 : dull(d), 0.1f * envSend, x < 0, 0);
}
void pickup() { flat(F_pickup, 0.5f); }
void item() { flat(F_item_get, 0.5f); }
void bag(bool up) { flat(up ? F_bag_lift : F_bag_drop, 0.6f); }
void ui(int k) { static const int SN[6] = {F_ui_move, F_ui_accept, F_ui_back, F_ui_tab, F_ui_deny, F_wheel_tick}; static const float V[6] = {0.55f, 0.6f, 0.55f, 0.6f, 0.6f, 0.7f}; if (k < 0 || k > 5 || (k == 0 && uiCool > 0)) return; uiCool = 0.03f; flat(SN[k], V[k]); }
void mapLock() { flat(F_map_lock, 0.6f); }
void waypoint(int k) { flat(k == 2 ? F_arrived : F_waypoint_set, 0.6f, k == 1 ? 0.8f : 1); }
void popup() { popupPending = true; }
void text(bool mine) { if (textCool > 0) return; textCool = 0.25f; flat(mine ? F_phone_send : F_phone_buzz, mine ? 0.45f : 0.55f); }
void pass() { flat(F_mission_pass, 0.7f, 1, 100); }
void bell(float x, float z) { at(F_cable_bell, x, z, 0.6f, 18, 160); }
void spray() { flat(F_spray, 0.5f); }
void wasted() { flat(F_wasted, 0.75f, 1, 100); }
void busted() { flat(F_busted, 0.7f, 1, 100); }
void rideOn(bool cold) { rideCold = cold; }
void step(float speed, bool crouch) {   // a foot just came down
    if (!on || P.car >= 0 || P.y > world::height(P.x, P.z) + 0.8f) return; const uint8_t c = world::cellAt(P.x, P.z); const bool in = home::active() || rob::inActiveRoom(P.x, P.z), wood = c == world::C_PIER && !in, soft = !in && (c == world::C_PARK || c == world::C_BEACH || c == world::C_LOT);
    const float v = (crouch ? 0.05f : speed > 8.4f ? 0.30f : speed > 4.6f ? 0.22f : 0.13f) * (soft ? 0.9f : 1.f); close(wood ? F_step_wood : soft ? F_step_soft : F_step_hard, v, jitter(0.07f) * (speed > 8.4f ? 1.06f : 1), 0.35f); if (weather::wetness() > 0.4f && !in && !crouch) close(F_step_soft, v * 0.6f, 1.5f * jitter(0.1f), 0.1f);
}
void nearMiss(uint32_t id, float x, float z) { at(F_whoosh, x, z, 0.5f, 14, 60, 0.6f * jitter(0.05f)); if (rnd01() < 0.65f) honk(id, x, z, 1); }

// ---------------------------------------------------------------- engines: a gearbox for each one you can hear
struct Box_ { uint32_t id = 0; int g = 0; float shiftT = 0, rpm = 800, was = 0, dist = 0; bool fresh = true; }; static Box_ box[NE];
static int engSet(int t) { return t == CAR_DONOR ? E_MOTO : t == CAR_MIDLIFE ? E_TWIN : t == CAR_KNEECAP ? E_THUMP : t == CAR_MOPEY ? E_MOPED : t == CAR_VELA || t == CAR_RAGAZZA ? E_SPORT : t == CAR_PICO || t == CAR_CROUTON || t == CAR_DAYDREAM ? E_HATCH : t == CAR_CRUISER || t == CAR_BISON || t == CAR_THUNDER || t == CAR_SUAVE || t == CAR_SOFA ? E_V8 : t == CAR_MULE || t == CAR_ENGINE || t == CAR_AMBULANCE || t == CAR_SHUTTLE || t == CAR_LANDLORD ? E_TRUCK : t == CAR_SPEEDER ? E_BOAT : t == CAR_JETSKI ? E_SKI : t == CAR_TOASTR || t == CAR_WAYNO || t == CAR_VIRTUE ? E_EV : E_I4; }
static float runEngine(Box_ &b, const Car &c, float load, float dt, bool mine, float &loadOut) {
    const int set = engSet(c.type); const float idle = eng[set][0].rpm, red = eng[set][LAY - 1].rpm * 1.03f, span = red - idle, top = CAR_TYPES[c.type].top * 1.04f, sp = sqrtf(c.vx * c.vx + c.vz * c.vz), k = 12 * dt; if (b.fresh) { b.g = 0; b.shiftT = 0; b.rpm = idle; }
    if (isBoat(c.type)) { b.rpm += (idle + span * clampf(0.10f + 0.75f * load * (0.45f + 0.55f * sp / top) + 0.15f * sp / top, 0, 1) - b.rpm) * std::min(1.f, 4 * dt); loadOut = load; b.fresh = false; return b.rpm; }
    const int n = set == E_EV || set == E_MOPED ? 1 : set == E_SPORT || set == E_TRUCK || set == E_MOTO ? 5 : 4; auto gt = [&](int g) { return top * powf((g + 1) / (float)n, 0.82f); };
    if (b.shiftT > 0) b.shiftT -= dt;
    else { const float u = sp / gt(b.g), keen = 0.60f + 0.40f * load; if (u > 0.90f * keen && b.g < n - 1) { b.g++; b.shiftT = set == E_TRUCK ? 0.34f : 0.20f; if (mine) { shifted++; close(F_gear, 0.30f, jitter(0.06f), 0); } } else if (b.g > 0 && sp < gt(b.g - 1) * 0.46f * keen) { b.g--; b.shiftT = 0.10f; } }
    if (b.fresh) { while (b.g < n - 1 && sp > gt(b.g) * 0.7f) b.g++; }
    float want = idle + span * clampf(sp / gt(b.g), 0, 1); if (sp < 7 && set != E_EV) want = std::max(want, idle + span * load * 0.36f * (1 - sp / 9)); if (mine && c.skid > 0.3f && load > 0.3f) want += span * 0.16f * c.skid * load; if (c.air) want += span * 0.25f * load; if (b.fresh) b.rpm = want; b.rpm += (std::min(want, red) - b.rpm) * std::min(1.f, k); b.fresh = false;
    loadOut = b.shiftT > 0.05f ? 0 : load; if (mine && sp < 0.6f && load < 0.05f) b.rpm += span * 0.004f * sinf((float)clock_ * 5.1f); return b.rpm;
}

// ---------------------------------------------------------------- radio
int stationCount() { return (int)stations.size(); }
const char *stationName(int i) { return i >= 0 && i < (int)stations.size() ? stations[i].name : "RADIO OFF"; }
int stationNow() { return station; }
static bool titleOn = false; static int clubOn = 0; static bool dial = false;   // the radio page is up: hear it properly
static void tune(int s) {   // they've all been playing the whole time: you come in wherever the tune's got to
    if (s < 0 || s >= (int)stations.size()) { station = -1; return; } station = s; int total = 0, first = -1; for (int i = 0; i < (int)tracks.size(); i++) if ((int)tracks[i].st == s) { if (first < 0) first = i; total += tracks[i].blocks; } if (first < 0) return;
    int at_ = (int)fmod(clock_ * RATE / BL + s * 977.0, (double)total); for (int i = first; i < (int)tracks.size(); i++) if ((int)tracks[i].st == s) { if (at_ < (int)tracks[i].blocks) { wantTrack = i; wantBlock = at_; break; } at_ -= tracks[i].blocks; }
    wantGen.fetch_add(1, std::memory_order_release); statT = 0.24f;
}
void radioStep(int d) { if (stations.empty()) return; const int n = (int)stations.size() + 1; int s = station < 0 ? (int)stations.size() : station; s = (s + d + n) % n; picked = s == (int)stations.size() ? -1 : s; tune(picked); if (picked < 0) statT = 0.1f; cardT = 4.2f; cardStation = picked; cardTrack = -2; flat(F_ui_tab, 0.4f); }
void radioSet(int s) { if (stations.empty()) return; if (s >= (int)stations.size()) s = -1; if (s == station && s == picked) return; picked = s; const bool same = s == station; if (!same) tune(s); if (s < 0) statT = 0.1f; cardStation = s; cardTrack = -2; }
void title(bool on_) {   // not a station you've picked, just whoever plays the best getaway music
    titleOn = on_; if (!on_) { station = -1; wantTrack = -1; wantGen.fetch_add(1, std::memory_order_release); return; } const int s = std::min(5, (int)stations.size() - 1); for (int i = 0; i < (int)tracks.size(); i++) if ((int)tracks[i].st == s) { wantTrack = i; wantBlock = std::min(208, (int)tracks[i].blocks - 1); wantGen.fetch_add(1, std::memory_order_release); return; }   // a bar before the drums come in
}
void club(int on_) { const bool was = clubOn; clubOn = on_; if (stations.empty() || was == (on_ > 0)) return; if (on_) { tune(std::min(2, (int)stations.size() - 1)); statT = 0; } else { station = -1; wantTrack = -1; wantGen.fetch_add(1, std::memory_order_release); } }
void radioShow() { cardT = 3.0f; }
void radioDial(bool open) { dial = open; }
void radioAbout(int s, const char *&tag, const char *&title, const char *&by) {   // what they are, and what's playing there this second
    tag = title = by = ""; if (s < 0 || s >= (int)stations.size()) return; tag = stations[s].tag; const int k = nowTrack; if (s == station && k >= 0 && k < (int)tracks.size() && (int)tracks[k].st == s && tracks[k].title[0]) { title = tracks[k].title; by = tracks[k].artist; return; }
    int total = 0; for (auto &t : tracks) if ((int)t.st == s) total += t.blocks; if (!total) return; int a = (int)fmod(clock_ * RATE / BL + s * 977.0, (double)total); for (auto &t : tracks) if ((int)t.st == s) { if (a < (int)t.blocks && t.title[0]) { title = t.title; by = t.artist; return; } a -= t.blocks; }
}
bool radioCard(const char *&name, const char *&line, const char *&by, float &t) {
    if (cardT <= 0) return false; t = cardT; if (cardStation < 0) { name = "RADIO OFF"; line = "JUST YOU AND THE ENGINE"; by = ""; return true; } const Station &s = stations[cardStation]; name = s.name; const int k = nowTrack; if (k >= 0 && k < (int)tracks.size() && (int)tracks[k].st == cardStation && tracks[k].title[0]) { line = tracks[k].title; by = tracks[k].artist; } else { line = s.tag; by = ""; } return true;
}
const char *advert(int &st) { if (station < 0) return 0; static int k = 0; st = station; return stations[station].ad[k++ % 3]; }
int volume(int which) { return which ? volM : volS; }
void setVolume(int which, int v) { v = v < 0 ? 10 : v > 10 ? 0 : v; (which ? volM : volS) = v; }

// ---------------------------------------------------------------- what the place sounds like
static void loopTo(int k, float g, float pitch = 1, float lp = 1, float pan = 0) { LT[k].gl = g * (1 - std::max(0.f, pan)); LT[k].gr = g * (1 + std::min(0.f, pan)); LT[k].pitch = pitch; LT[k].lp = lp; }
struct Env { float down = 0, street = 0, park = 0, shore = 0, ware = 0, wind = 0, crowd = 0, room = 0, club = 0; }; static Env E, T; static float shoreX = 0, shoreZ = 0;
static void sense() {
    Env e; int sea = 0, park = 0, n = 0, tall = 0, ware = 0; float sx = 0, sz = 0, nearSea = 1e9f;
    for (int r = 0; r < 3; r++) for (int i = 0; i < (r ? 8 : 1); i++) { const float R_ = r * 34.f, a = i * PI / 4 + r * 0.4f, x = P.x + sinf(a) * R_, z = P.z + cosf(a) * R_; const uint8_t c = world::cellAt(x, z); n++; if (c == world::C_WATER || c == world::C_BEACH) { sea++; sx += x; sz += z; nearSea = std::min(nearSea, R_); } if (c == world::C_PARK) park++; const int d = world::districtAt(x, z); if (d >= 0) { const int s = world::DISTRICTS[d].style; tall += s == world::S_TOWER || s == world::S_MID; ware += s == world::S_WARE; } }
    const float inv = 1.f / n; e.shore = sea ? clampf(1.25f - nearSea / 60, 0, 1) * clampf(sea * inv * 3, 0.3f, 1) : 0; if (sea) { shoreX = sx / sea; shoreZ = sz / sea; } e.park = clampf(park * inv * 1.6f, 0, 1); e.down = tall * inv; e.ware = ware * inv; e.street = clampf(1 - e.down - e.ware - e.park * 0.7f, 0, 1); const float dry = 1 - 0.6f * e.shore; e.down *= dry; e.street *= dry; e.ware *= dry;
    const uint8_t here = world::cellAt(P.x, P.z); e.wind = here == world::C_BRIDGE ? 1.f : clampf((P.y - 30) / 40, 0, 0.7f); if (isBoat(P.car >= 0 ? cars[P.car].type : 0)) e.wind = 0.5f;
    int folk = 0; for (auto &p : peds::list) if (p.state != PED_DEAD && p.state != PED_DOWN && fabsf(p.x - P.x) + fabsf(p.z - P.z) < 30) folk++; e.crowd = std::max(clampf((folk - 3) / 12.f, 0, 1), pit::noise()); if (home::active() || rob::inActiveRoom(P.x, P.z)) e.room = 1;
    const float cx = P.x - 2750, cz = P.z - 3200; e.club = clampf(1 - sqrtf(cx * cx + cz * cz) / 34, 0, 1); T = e;
}
struct Amb { int fx; float every, vol, near_, far_; }; enum { A_GULL, A_DOG, A_CAT, A_CROW, A_COO, A_SIREN, A_HORN, A_BRAKE, A_LID, A_XWALK, A_FOG, A_SHIP, NAMB };
static const Amb AMB[NAMB] = {{F_gull, 7, 0.34f, 20, 60}, {F_dog_bark, 26, 0.30f, 30, 80}, {F_cat, 70, 0.26f, 20, 50}, {F_crow, 34, 0.26f, 20, 60}, {F_pigeon_coo, 20, 0.20f, 8, 25}, {F_distant_siren, 55, 0.26f, 60, 120}, {F_distant_horn, 13, 0.22f, 50, 110}, {F_bus_airbrake, 48, 0.24f, 30, 70}, {F_garbage_lid, 60, 0.26f, 20, 60}, {F_crosswalk_beep, 17, 0.16f, 14, 30}, {F_foghorn, 34, 0.42f, 80, 200}, {F_ship_horn, 80, 0.26f, 90, 200}};
static float ambT[NAMB]; static bool ambInit = false;
static void ambience(float dt, float night) {
    if (!ambInit) { ambInit = true; for (int i = 0; i < NAMB; i++) ambT[i] = AMB[i].every * rnd01(); } const float day = 1 - night, rain = weather::rain(), out = 1 - E.room, built = E.down + E.street + E.ware;
    const float W[NAMB] = {E.shore * (0.25f + day) * (1 - 0.7f * rain), (E.street + 0.4f * E.ware) * (0.6f + 0.6f * night) * (1 - 0.5f * rain), (E.street + E.down * 0.5f) * night, (E.park + 0.25f * E.street) * day * (1 - rain), (E.down + 0.4f * E.street) * day * (1 - rain), E.down + 0.6f * E.street, (E.down + 0.5f * E.street) * (0.45f + 0.75f * day), E.down, (E.down * 0.6f + E.street) * night, E.down * day, clampf(weather::fog() * 1.6f + E.shore * night * 0.5f, 0, 1.2f), E.shore};
    for (int i = 0; i < NAMB; i++) { ambT[i] -= dt * W[i] * out; if (ambT[i] > 0) continue; ambT[i] = AMB[i].every * (0.55f + 0.9f * rnd01()); float a = rnd01() * 2 * PI, d = AMB[i].near_ + (AMB[i].far_ - AMB[i].near_) * rnd01(), x = P.x + sinf(a) * d, z = P.z + cosf(a) * d; if (i == A_GULL || i == A_SHIP || i == A_FOG) { const float dx = shoreX - P.x, dz = shoreZ - P.z, l = sqrtf(dx * dx + dz * dz); if (l > 1 && E.shore > 0.05f) { x = P.x + dx / l * d + (rnd01() - 0.5f) * d; z = P.z + dz / l * d + (rnd01() - 0.5f) * d; } } at(AMB[i].fx, x, z, AMB[i].vol, 400, 1500, jitter(0.05f)); }
    static int hourWas = -1; const int h = (int)(minutes / 60); if (hourWas >= 0 && h != hourWas && h >= 7 && h <= 21 && built > 0.3f) at(F_church_bell, P.x + 90, P.z - 60, 0.3f, 400, 1500); hourWas = h;
}
static void traffic_(float dt) {   // somebody's always got something to say about your parking
    static float t = 0; if ((t -= dt) > 0) return; t = 0.5f; for (auto &c : cars) { if (c.wrecked || c.ai != AI_TRAFFIC || !c.hasDriver || c.cop) continue; const float dx = P.x - c.x, dz = P.z - c.z, d2 = dx * dx + dz * dz; if (d2 > 45 * 45) continue; const float f = dx * sinf(c.h) + dz * cosf(c.h), l = fabsf(dx * cosf(c.h) - dz * sinf(c.h)); const bool me = f > 0 && f < 11 && l < 3 && fabsf(carSpeed(c)) < 1.5f; if ((me && rnd01() < 0.30f) || (c.waitT > 2.4f && rnd01() < 0.10f)) { honk(c.id, c.x, c.z, me ? 1.f : 0.7f); t = 1.6f + rnd01() * 1.5f; return; } }
}

void update() {
    if (!bankUp.load(std::memory_order_relaxed) && !fetch::coming("snd.bin")) arrive();
    static double lt = -1; const double now = plat_time(); const float dt = plat_fixed_step() || lt < 0 ? FIXED : clampf((float)(now - lt), 0.f, 0.1f); lt = now; clock_ += dt; if (cardT > 0) cardT -= dt; if (!on) return;
    for (float *t : {&cashCool, &crunchCool, &punchCool, &hitCool, &hoseT, &scrT, &scrapeT, &statT, &starCool, &uiCool, &textCool, &sawT, &flameT}) *t -= dt;
    const bool wheel = wheels::active(), menu = ui::active() || act::modal() || titleOn, still = menu || wheel; static bool wheelWas = false, menuWas = false; if (wheel && !wheelWas) flat(F_wheel_open, 0.6f); if (ui::active() != menuWas) flat(ui::active() ? F_ui_open : F_ui_close, 0.5f); wheelWas = wheel; menuWas = ui::active();
    if (lastMoney >= 0 && money > lastMoney && cashCool <= 0) { flat(F_cash, 0.45f); cashCool = 0.3f; } else if (lastMoney >= 0 && money < lastMoney && menu && cashCool <= 0) { flat(F_buy, 0.45f); cashCool = 0.3f; } lastMoney = money;
    if (boomT >= 0 && (boomT -= dt) < 0) { const float a = rnd01() * 0.5f - 0.25f; push(variant(F_thunder), boomV * (0.75f + a), boomV * (0.75f - a), jitter(0.10f), lpA(9000 * (1 - 0.7f * shut)), 0.1f, false, 25); }
    static int starWas = 0; const int st = (int)police::stars(); if (st != starWas && playing()) { if (st > starWas && starCool <= 0) { flat(F_star_up, 0.5f, 0.94f + 0.03f * st, 40); starCool = 1; } else if (!st) flat(F_stars_gone, 0.5f); } starWas = st;
    if (popupPending && !soundThisFrame) flat(F_popup, 0.40f); popupPending = soundThisFrame = false;

    // ---- where you are
    static float senseT = 0; if ((senseT -= dt) <= 0) { senseT = 0.25f; sense(); } { const float k = std::min(1.f, dt * 1.1f); for (int i = 0; i < (int)(sizeof E / sizeof(float)); i++) ((float *)&E)[i] += (((float *)&T)[i] - ((float *)&E)[i]) * (i == 7 ? std::min(1.f, dt * 6) : k); }
    const float hr = minutes / 60.f, night = clampf(hr < 12 ? (6.6f - hr) / 1.2f : (hr - 19) / 1.5f, 0, 1), rain = weather::rain(); const bool inCar = P.car >= 0 && P.car < (int)cars.size(), boat = inCar && isBoat(cars[P.car].type); shut += ((E.room > 0.5f ? 0.85f : inCar && !boat ? 0.42f : 0) - shut) * std::min(1.f, dt * 7);
    envSend = E.room > 0.5f ? 0.5f : 0.10f + 0.34f * E.down + 0.18f * E.street + 0.24f * E.ware; tRevG = still ? 0.1f : 0.32f; tRevFb = E.room > 0.5f ? 0.55f : 0.60f + 0.16f * E.down; tSlap = E.room > 0.5f ? 0 : 0.20f * E.down + 0.12f * E.ware;
    const float bed = 0.60f * (1 - 0.45f * shut), lpB = lpA(15000 * (1 - 0.80f * shut)), dayK = 1 - 0.55f * night, dr = 1 - 0.35f * rain;
    loopTo(L_bed_downtown, bed * E.down * dayK * dr, 1, lpB); loopTo(L_bed_streets, bed * 0.9f * E.street * dayK * dr, 1, lpB); loopTo(L_bed_night, bed * night * dr * (1 - 0.4f * E.down) * (1 - 0.5f * E.shore), 1, lpB); loopTo(L_bed_park, bed * E.park * (1 - 0.75f * night) * (1 - 0.8f * rain), 1, lpB);
    { float gl, gr; place(shoreX, shoreZ, 60, 400, gl, gr); const float p = E.shore > 0.02f ? clampf((gr - gl) / (gr + gl + 1e-4f), -0.6f, 0.6f) : 0; loopTo(L_bed_shore, bed * 1.1f * E.shore, 0.93f, lpB, p); }
    loopTo(L_bed_wind, bed * (0.15f * E.shore + E.wind + 0.35f * weather::amount(weather::OVERCAST) + 0.3f * rain) * (1 - E.room), 1, lpB); loopTo(L_bed_crowd, bed * 0.75f * E.crowd * (1 - E.room), 1, lpB); LT[L_bed_crowd].gl += gatG[0]; LT[L_bed_crowd].gr += gatG[1]; if (gatG[0] + gatG[1] > 0.02f) LT[L_bed_crowd].lp = 1; gatG[0] = gatG[1] = 0; loopTo(L_bed_warehouse, bed * 0.9f * E.ware * dr, 1, lpB); loopTo(L_bed_room, 0.45f * E.room, 1, 1); loopTo(L_bed_club, 0.75f * E.club * (0.3f + 0.7f * night), 1, lpA(500 + 900 * E.club));
    loopTo(L_rain, 0.62f * rain * (E.room > 0.5f ? 0.35f : inCar && !boat ? 0.40f : 1), 1, lpA(E.room > 0.5f ? 1800 : 15000 * (1 - 0.6f * shut))); loopTo(L_rain_roof, 0.7f * rain * (inCar && !boat ? 1 : E.room > 0.5f ? 0.4f : 0));
    if (!still) { ambience(dt, night); traffic_(dt); }

    myDoor += dt;
    // ---- your car, and the two nearest others
    Car *me = inCar ? &cars[P.car] : 0; const bool runs = me && !me->wrecked && !P.hide && me->type != CAR_TRAM && !isPedal(me->type); static uint32_t was = 0; static float startT = 0; const uint32_t id = me ? me->id : 0;
    if (id != was) { if (id && !boat && !isPedal(me->type)) { if (myDoor > 1.2f && !isBike(me->type)) close(F_door_close, 0.5f); if (rideCold) { if (engSet(me->type) == E_EV) { close(F_arrived, 0.26f, 1.5f); startT = 0.3f; } else { close(F_car_start, 0.5f); startT = 0.82f; } } }  was = id; rideCold = false; box[0].fresh = true; } if (sideDoorT >= 0 && (sideDoorT -= dt) < 0) close(F_door_close, 0.42f); if (startT > 0) startT -= dt;
    float sp = me ? sqrtf(me->vx * me->vx + me->vz * me->vz) : 0; if (engOk) {
        EngT &e = ET[0]; if (runs) { const float load = P.passenger ? clampf((sp - box[0].was) / std::max(dt, 0.001f) * 0.12f + 0.25f, 0.05f, 1) : clampf(std::max(throttle, me->eng), 0, 1); float ld; const float r = runEngine(box[0], *me, load, dt, true, ld); box[0].was = sp; const float g = still ? 0 : startT > 0.09f ? 0 : 0.30f + 0.20f * ld + 0.10f * clampf(sp / 30, 0, 1); e.set = engSet(me->type); e.id = (int)id; e.rpm = r * (flow::boost(*me) > 0 ? 1.07f : 1); e.load = ld; e.gl = e.gr = g * (boat ? 1.1f : 0.9f) * (station >= 0 && volM > 0 ? 0.74f : 1);   // leave the radio some room
        e.lp = lpA(5200 + 7000 * ld); } else e.gl = e.gr = 0;
        for (int k = 1; k < NE; k++) {
            Box_ &b = box[k]; const uint32_t other = box[3 - k].id; Car *best = 0; float bd = 55 * 55; for (auto &c : cars) { if (&c == me || c.id == other || c.wrecked || c.type == CAR_TRAM || isPedal(c.type) || (!c.hasDriver && !c.driven)) continue; const float dx = c.x - P.x, dz = c.z - P.z; float d2 = dx * dx + dz * dz; if (c.id == b.id) d2 *= 0.55f; if (d2 < bd) { bd = d2; best = &c; } }
            EngT &o = ET[k]; if (!best || still) { o.gl = o.gr = 0; if (!best) { b.id = 0; b.fresh = true; } continue; } float gl, gr; const float d = place(best->x, best->z, 9, 58, gl, gr); if (best->id != b.id) { b = Box_(); b.id = best->id; b.dist = d; } const float v = sqrtf(best->vx * best->vx + best->vz * best->vz), acc = (v - b.was) / std::max(dt, 0.001f); b.was = v; float ld; const float r = runEngine(b, *best, clampf(0.22f + acc * 0.10f, 0.05f, 1), dt, false, ld), dop = clampf(1 + (b.dist - d) / std::max(dt, 0.001f) / 170, 0.88f, 1.12f); b.dist = d; const float g = (best->cop && best->ai == AI_PURSUIT ? 0.55f : 0.42f) * (1 - 0.35f * shut); o.set = engSet(best->type); o.id = (int)best->id; o.rpm = r * dop; o.load = ld; o.gl = gl * g; o.gr = gr * g; o.lp = dull(d) * 0.8f;
        }
    }
    { float sq = 0, sc = 0, pit = 1; if (runs && !me->air && !boat && !still) { const uint8_t c = world::cellAt(me->x, me->z); const bool soft = c == world::C_PARK || c == world::C_BEACH || c == world::C_LOT; const float k = me->skid > 0.32f && sp > 3 ? (me->skid - 0.32f) / 0.68f * clampf(sp / 11, 0, 1) : 0; const float w = clampf(weather::wetness() * 1.2f, 0, 1); sq = soft ? 0 : k * (1 - 0.7f * w) * 0.42f; sc = (soft ? k * 0.7f : k * (0.15f + 0.5f * w)) + (soft ? 0.12f * clampf(sp / 14, 0, 1) : 0); pit = 0.88f + 0.16f * clampf(sp / 26, 0, 1) + 0.08f * me->skid; }
      loopTo(L_tyre_squeal, sq, pit); if (!still && othG[0] + othG[1] > sq * 2) { LT[L_tyre_squeal].gl = othG[0]; LT[L_tyre_squeal].gr = othG[1]; LT[L_tyre_squeal].pitch = othP; LT[L_tyre_squeal].lp = 1; } othG[0] = othG[1] = 0; loopTo(L_tyre_scrub, sc, pit); const float v = clampf(sp / 34, 0, 1.2f); loopTo(L_road_roll, runs && !boat && !still ? 0.34f * v * v * (1 + 0.6f * weather::wetness()) : 0, 0.75f + 0.45f * v, lpA(3000 + 7000 * v)); loopTo(L_wind_rush, me && !still ? (boat ? 0.4f : 0.24f) * std::max(0.f, v - 0.35f) : 0, 0.8f + 0.4f * v); loopTo(L_boat_water, boat && !still ? 0.12f + 0.4f * v : 0, 0.85f + 0.4f * v); loopTo(L_metal_scrape, scrapeT > 0 && !still ? 0.42f * scrapeK : 0, 0.85f + 0.3f * scrapeK); }
    { static float ldWas = 0; const float l = runs && !P.passenger ? throttle : 0; if (ldWas > 0.7f && l < 0.1f && runs && engSet(me->type) == E_SPORT && box[0].rpm > 3600) close(F_blowoff, 0.34f, jitter(0.05f), 0.2f); ldWas = l; static bool nit = false; const bool b = runs && !P.passenger && flow::boost(*me) > 0; if (b && !nit) close(F_nitro_on, 0.55f); nit = b; static bool air = false; const bool a = runs && me->air; if (air && !a && sp > 6) close(F_crash_light, 0.30f, 0.8f); air = a; static bool hb = false; const bool h = runs && !boat && !P.passenger && me->drift > 0; if (h && !hb) close(F_handbrake, 0.28f, 1, 0); hb = h; static int roll = -1; if (roll >= 0 && P.rollN != roll) close(F_roll, 0.45f, jitter(0.06f)); roll = P.rollN; }
    // sirens: the two nearest, one of each kind, so a chase is never one note
    { float g[2][2] = {{0, 0}, {0, 0}}, d_[2] = {1e9f, 1e9f}; uint32_t i_[2] = {0, 0}; for (auto &c : cars) { if (c.wrecked || !((c.cop && c.ai == AI_PURSUIT) || c.siren)) continue; const float dx = c.x - P.x, dz = c.z - P.z, d = dx * dx + dz * dz; if (d < d_[0]) { d_[1] = d_[0]; i_[1] = i_[0]; d_[0] = d; i_[0] = c.id; } else if (d < d_[1]) { d_[1] = d; i_[1] = c.id; } }
      static float ds[2] = {0, 0}; static uint32_t wi[2] = {0, 0}; float pit[2] = {1, 1}, lp[2] = {1, 1}; for (int k = 0; k < 2; k++) if (i_[k]) for (auto &c : cars) if (c.id == i_[k]) { const float d = place(c.x, c.z, 28, 260, g[k][0], g[k][1]); if (wi[k] == c.id) pit[k] = clampf(1 + (ds[k] - d) / std::max(dt, 0.001f) / 200, 0.92f, 1.08f); ds[k] = d; wi[k] = c.id; lp[k] = dull(d * 0.6f); break; }
      const bool flip = i_[0] & 1; const int a = flip ? L_siren_yelp : L_siren_wail, b = flip ? L_siren_wail : L_siren_yelp; const float v = still ? 0 : 0.40f * (1 - 0.3f * shut); LT[a].gl = g[0][0] * v; LT[a].gr = g[0][1] * v; LT[a].pitch = pit[0]; LT[a].lp = lp[0]; LT[b].gl = g[1][0] * v * 0.75f; LT[b].gr = g[1][1] * v * 0.75f; LT[b].pitch = pit[1]; LT[b].lp = lp[1]; }
    { float hx, hz, gl = 0, gr = 0; if (!still && police::heliOn() && police::heliBlip(hx, hz)) place(hx, hz, 40, 350, gl, gr); LT[L_heli].gl = gl * 0.55f; LT[L_heli].gr = gr * 0.55f; LT[L_heli].pitch = 1; LT[L_heli].lp = lpA(9000 * (1 - 0.5f * shut)); }
    { float fg[2] = {0, 0}, tg[2] = {0, 0}, f1 = 0, t1 = 0; if (!still) for (auto &c : cars) { const bool burning = c.burnT > 0 || c.fireHP > 0, tram = c.type == CAR_TRAM && fabsf(carSpeed(c)) > 0.5f; if (!burning && !tram) continue; float gl, gr; place(c.x, c.z, 10, tram ? 60 : 70, gl, gr); if (burning && gl + gr > f1) { f1 = gl + gr; fg[0] = gl; fg[1] = gr; } if (tram && gl + gr > t1) { t1 = gl + gr; tg[0] = gl; tg[1] = gr; } } LT[L_fire].gl = fg[0] * 0.6f; LT[L_fire].gr = fg[1] * 0.6f; LT[L_fire].pitch = LT[L_fire].lp = 1; LT[L_cable_car].gl = tg[0] * 0.5f; LT[L_cable_car].gr = tg[1] * 0.5f; LT[L_cable_car].pitch = LT[L_cable_car].lp = 1; }
    loopTo(L_saw_idle, sawT > 0 && !still && !sawBites ? 0.34f : 0); loopTo(L_saw_cut, sawT > 0 && !still && sawBites ? 0.52f : 0, 1 + 0.03f * sinf((float)clock_ * 9)); loopTo(L_flamejet, flameT > 0 && !still ? 0.62f : 0);
    loopTo(L_hose, hoseT > 0 && !still ? 0.5f : 0); tScr = scrT > 0 ? 0.16f + 0.3f * scrK : 0; loopTo(L_neon_buzz, 0); loopTo(L_spray_loop, 0);

    // ---- the radio: every car comes with somebody's taste in music, until you pick your own
    const bool set_ = runs && !boat && playing(); static bool setWas = false; if (!stations.empty()) {
        if (set_ && !setWas) { const int s = picked >= -1 ? picked : (int)((id * 2654435761u) >> 16) % (int)stations.size(); if (s != station || s < 0) tune(s); if (s >= 0) { cardT = 4.2f; cardStation = s; } else statT = 0; }
        float l = 0, r = 0, lp = 1; const float v = 0.74f; if (set_ && station >= 0) { l = r = v * (startT > 0.1f ? 0 : 1); if (menu) { l = r = v * 0.55f; lp = lpA(1500); } else if (wheel && !dial) lp = lpA(900); }
        else if (!inCar && playing() && !still) { for (int k = 1; k < NE; k++) { const uint32_t o = box[k].id; if (!o || (o * 2654435761u >> 27) % 5) continue; for (auto &c : cars) if (c.id == o) { float gl, gr; place(c.x, c.z, 8, 42, gl, gr); if (gl + gr > l + r) { if (station < 0) tune((int)(o % stations.size())), statT = 0; l = gl * 0.75f; r = gr * 0.75f; lp = lpA(430); } break; } } }   // the bass out of somebody else's boot
        if (titleOn || clubOn) l = r = titleOn ? 0.92f : clubOn == 1 ? 0.80f : 0.30f, lp = clubOn == 3 ? lpA(420) : 1; tMusL = l; tMusR = r; tMusLp = lp; setWas = set_; if (cardTrack != nowTrack) { if (set_ && cardTrack >= 0 && nowTrack >= 0 && station >= 0) { cardT = 4.2f; cardStation = station; } cardTrack = nowTrack; }
    }
    tStatic = statT > 0 && set_ ? 0.10f : 0; tFocus = clubOn ? 1 : wheel ? lpA(750) : menu ? lpA(1100) : !playing() ? lpA(1800) : 1; { const float a = volS / 8.f, b = volM / 7.f; vSfx = 1.30f * a * a * (titleOn ? 0.30f : clubOn ? 0.9f : menu ? 0.45f : 1); vMus = b * b; } tMusL = tMusL * vMus; tMusR = tMusR * vMus;
    backendFrame();
}
}
