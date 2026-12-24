// Synthesised audio: a tiny 16-voice mixer (22050 Hz, int16 stereo) plus
// live loops. The game thread only queues events and sets loop targets; the
// mixer (own thread on Vita, frame-driven WAV writer on Linux) does the rest.
#include "audio.h"
#include "game.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <atomic>
#include <vector>
#ifdef __vita__
#include <psp2/audioout.h>
#include <psp2/kernel/threadmgr.h>
#endif

namespace audio {
static const int RATE = 22050, BLOCK = 256, NVOICE = 16;
static const float TAU = 6.2831853f;

// ---------------------------------------------------------------- sound bank
enum { S_THUNDER, S_PISTOL, S_SMG, S_SHOTGUN, S_PUNCH, S_WHOOSH, S_BOOM, S_CRUNCH, S_CHIME, S_CASH,
       S_BLIP, S_ACCEPT, S_BACK, S_POPUP, S_WASTED, S_BUSTED, S_BARK, S_SQUAWK, S_BONGO, S_QUACK, S_PLINK, S_WIN0, S_WIN1, S_JACKPOT, S_SNAP, S_SETP, S_CLUNK, S_OPENL, S_GLASS, S_HONK, S_PSST, S_TICK, S_HUSH, NSND };
struct Sample { std::vector<int16_t> d; };
static Sample bank[NSND];

static uint32_t seed = 12345;
static float noise() { seed = seed * 1664525u + 1013904223u; return (int32_t)seed * (1.f / 2147483648.f); }
static float lpA(float fc) { return 1 - expf(-TAU * fc / RATE); }
struct LP { float y = 0; float run(float x, float a) { y += a * (x - y); return y; } };

// float scratch -> int16, normalised to the given peak
static void store(int id, std::vector<float> &f, float peak) {
    float m = 1e-6f; for (float v : f) m = fmaxf(m, fabsf(v));
    Sample &s = bank[id]; s.d.resize(f.size());
    for (size_t i = 0; i < f.size(); i++) s.d[i] = (int16_t)(f[i] / m * peak * 32767);
}
static std::vector<float> buf(float secs) { return std::vector<float>((size_t)(secs * RATE), 0.f); }

static void genGun(int id, float len, float crack, float body, float tail, float lpc, float boom, float peak) {
    auto f = buf(len); LP a, b, c, d; float ph = 0, aA = lpA(lpc), aB = lpA(900), aC = lpA(500), aD = lpA(3500);
    for (size_t i = 0; i < f.size(); i++) {
        float t = i / (float)RATE, n = noise();
        float hi = a.run(n, aA) * expf(-t / crack);
        float mid = b.run(n, aB) * expf(-t / body) * 2.2f;
        float tl = c.run(n, aC) * expf(-t / tail) * 1.6f;
        ph += TAU * (40 + 150 * expf(-t / 0.03f)) / RATE;
        float th = sinf(ph) * expf(-t / boom) * 0.9f;
        float att = fminf(1.f, t / 0.0006f);
        f[i] = (d.run(hi, aD) * 0.5f + hi * 0.5f + mid + tl + th) * att;
    }
    store(id, f, peak);
}
static void genShotgunPump(std::vector<float> &f, float at) {   // chk-chk
    for (int k = 0; k < 2; k++) {
        size_t s = (size_t)((at + k * 0.09f) * RATE);
        for (size_t i = 0; i < 600 && s + i < f.size(); i++) { float t = i / (float)RATE; f[s + i] += noise() * expf(-t / 0.006f) * 0.18f + sinf(TAU * 1800 * t) * expf(-t / 0.004f) * 0.1f; }
    }
}
static void genTone(std::vector<float> &f, float start, float dur, float freq, float amp, int wave, float decay, float glide = 0) {
    size_t s = (size_t)(start * RATE), n = (size_t)(dur * RATE); float ph = 0;
    for (size_t i = 0; i < n && s + i < f.size(); i++) {
        float t = i / (float)RATE, fr = freq * (1 + glide * t / dur);
        ph += fr / RATE; ph -= floorf(ph);
        float w = wave == 0 ? sinf(TAU * ph) : wave == 1 ? (ph < 0.5f ? 1.f : -1.f) * 0.6f : wave == 2 ? (2 * ph - 1) * 0.7f : (fabsf(4 * ph - 2) - 1);
        float env = fminf(1.f, t / 0.003f) * (decay > 0 ? expf(-t / decay) : 1.f) * fminf(1.f, (dur - t) / 0.01f);
        f[s + i] += w * amp * env;
    }
}
static void genBell(std::vector<float> &f, float start, float freq, float amp, float decay) {
    static const float P[4] = {1, 2.76f, 5.4f, 8.93f}, A[4] = {1, 0.45f, 0.25f, 0.12f};
    for (int k = 0; k < 4; k++) genTone(f, start, decay * 4, freq * P[k], amp * A[k], 0, decay / (1 + k * 0.7f));
}
// town life: a throaty bark, a screech, a skin drum, a bath duck, a piano that's been outside all winter
static void genTown() {
    { auto f = buf(0.34f); LP a, b; float ph = 0; for (size_t i = 0; i < f.size(); i++) { float t = i / (float)RATE, u = t / 0.34f, fr = 175 + 190 * sinf(PI * powf(u, 0.6f)); ph += fr / RATE; ph -= floorf(ph); float w = (2 * ph - 1) * (1 + 0.5f * sinf(TAU * 34 * t)) + noise() * 0.35f; f[i] = (a.run(w, lpA(1500)) - b.run(w, lpA(260)) * 0.6f) * fminf(1.f, t / 0.02f) * powf(1 - u, 0.7f); } store(S_BARK, f, 0.7f); }
    { auto f = buf(0.42f); LP a; float ph = 0; for (size_t i = 0; i < f.size(); i++) { float t = i / (float)RATE, k = fmodf(t, 0.14f) / 0.14f, fr = 1500 + 900 * sinf(PI * k) + 120 * sinf(TAU * 60 * t); ph += fr / RATE; ph -= floorf(ph); f[i] = a.run((ph < 0.5f ? 1.f : -1.f) + noise() * 0.5f, lpA(4200)) * sinf(PI * k) * (1 - t / 0.42f); } store(S_SQUAWK, f, 0.4f); }
    { auto f = buf(0.24f); float ph = 0; LP a; for (size_t i = 0; i < f.size(); i++) { float t = i / (float)RATE; ph += TAU * (210 + 90 * expf(-t / 0.012f)) / RATE; f[i] = sinf(ph) * expf(-t / 0.06f) + a.run(noise(), lpA(2600)) * expf(-t / 0.006f) * 0.9f; } store(S_BONGO, f, 0.6f); }
    { auto f = buf(0.2f); LP a; float ph = 0; for (size_t i = 0; i < f.size(); i++) { float t = i / (float)RATE; ph += (760 - 1500 * t) / RATE; ph -= floorf(ph); f[i] = a.run((2 * ph - 1), lpA(2600)) * fminf(1.f, t / 0.01f) * (1 - t / 0.2f); } store(S_QUACK, f, 0.4f); }
    { auto f = buf(0.9f); for (int k = 0; k < 2; k++) { genTone(f, 0, 0.9f, 392.f * (k ? 1.009f : 1.f), 0.6f, 3, 0.28f); genTone(f, 0, 0.5f, 784.f * (k ? 1.006f : 1.f), 0.25f, 0, 0.12f); } store(S_PLINK, f, 0.5f); }
}
static void genTools() {
    auto tap = [](std::vector<float> &f, float at, float fr, float amp, float dec, float hiss) { size_t s = (size_t)(at * RATE); for (size_t i = 0; s + i < f.size() && i < RATE / 4; i++) { float t = i / (float)RATE; f[s + i] += (sinf(TAU * fr * t) + 0.5f * sinf(TAU * fr * 2.76f * t)) * amp * expf(-t / dec) + noise() * hiss * expf(-t / 0.004f); } };
    { auto f = buf(0.2f); tap(f, 0, 900, 0.5f, 0.012f, 1.0f); tap(f, 0.012f, 2900, 0.5f, 0.02f, 0.4f); for (int i = 0; i < 6; i++) tap(f, 0.05f + i * 0.021f, 3300 + (i * 577) % 1400, 0.16f, 0.012f, 0.08f); store(S_SNAP, f, 0.6f); }   // the hammer, and pins rattling down
    { auto f = buf(0.16f); tap(f, 0, 2300, 0.8f, 0.02f, 0.5f); tap(f, 0.05f, 3100, 0.7f, 0.03f, 0.3f); store(S_SETP, f, 0.55f); }
    { auto f = buf(0.22f); tap(f, 0, 210, 1.f, 0.035f, 0.9f); tap(f, 0.03f, 640, 0.4f, 0.03f, 0.2f); store(S_CLUNK, f, 0.6f); }
    { auto f = buf(0.42f); tap(f, 0, 1500, 0.6f, 0.02f, 0.7f); tap(f, 0.09f, 420, 1.f, 0.05f, 0.7f); tap(f, 0.17f, 2100, 0.5f, 0.07f, 0.2f); store(S_OPENL, f, 0.65f); }
    { auto f = buf(0.8f); LP a; for (size_t i = 0; i < f.size(); i++) { float t = i / (float)RATE, n = noise(); f[i] = (n - a.run(n, lpA(3800))) * (1.6f * expf(-t / 0.05f) + 0.25f * expf(-t / 0.25f)); } for (int i = 0; i < 16; i++) tap(f, 0.02f + i * 0.035f + (i * 37 % 11) * 0.004f, 2600 + (i * 911) % 3800, 0.55f * expf(-i * 0.13f), 0.05f, 0.1f); store(S_GLASS, f, 0.8f); }
    { auto f = buf(0.34f); for (int k = 0; k < 2; k++) genTone(f, 0, 0.32f, k ? 494.f : 415.f, 0.5f, 1, 0.6f); store(S_HONK, f, 0.6f); }
    { auto f = buf(0.5f); LP a; for (int k = 0; k < 2; k++) { size_t s = (size_t)(k * 0.2f * RATE); for (size_t i = 0; i < RATE * 0.2f && s + i < f.size(); i++) { float t = i / (float)RATE, n = noise(); f[s + i] += (n - a.run(n, lpA(2600))) * fminf(1.f, t / 0.01f) * expf(-t / (k ? 0.09f : 0.03f)); } } store(S_PSST, f, 0.45f); }
    { auto f = buf(0.04f); tap(f, 0, 1700, 0.6f, 0.006f, 0.5f); store(S_TICK, f, 0.35f); }
    { auto f = buf(0.7f); LP a, b; for (size_t i = 0; i < f.size(); i++) { float t = i / (float)RATE, n = noise(); f[i] = b.run(n - a.run(n, lpA(500)), lpA(1700)) * sinf(PI * fminf(1.f, t / 0.7f)) * (0.6f + 0.4f * sinf(TAU * 9 * t)); } store(S_HUSH, f, 0.4f); }
}
static void buildBank() {
    genTown(); genTools();
    genGun(S_PISTOL, 0.32f, 0.018f, 0.045f, 0.11f, 4500, 0.035f, 0.95f);
    genGun(S_SMG, 0.18f, 0.012f, 0.028f, 0.05f, 6000, 0.02f, 0.8f);
    {   // shotgun: same recipe, fatter, then the pump
        genGun(S_SHOTGUN, 0.6f, 0.025f, 0.08f, 0.14f, 3000, 0.07f, 1.0f);
        std::vector<float> f(bank[S_SHOTGUN].d.size()); for (size_t i = 0; i < f.size(); i++) f[i] = bank[S_SHOTGUN].d[i] / 32767.f;
        genShotgunPump(f, 0.36f); store(S_SHOTGUN, f, 1.0f);
    }
    {   // punch: thud + slap
        auto f = buf(0.18f); LP a; float ph = 0, aa = lpA(1400);
        for (size_t i = 0; i < f.size(); i++) {
            float t = i / (float)RATE; ph += TAU * (60 + 90 * expf(-t / 0.02f)) / RATE;
            f[i] = a.run(noise(), aa) * expf(-t / 0.018f) * 2.5f + sinf(ph) * expf(-t / 0.05f);
        }
        store(S_PUNCH, f, 0.9f);
    }
    {   // whoosh
        auto f = buf(0.2f); LP a, b;
        for (size_t i = 0; i < f.size(); i++) {
            float t = i / (float)RATE, e = sinf(PI * t / 0.2f);
            float n = noise(); float lo = a.run(n, lpA(500 + 2500 * e)); float bp = lo - b.run(lo, lpA(300));
            f[i] = bp * e * e;
        }
        store(S_WHOOSH, f, 0.5f);
    }
    {   // explosion: crack, rumble sweeping down, sub drop, crackle tail
        auto f = buf(1.5f); LP a, b, c; float ph = 0;
        for (size_t i = 0; i < f.size(); i++) {
            float t = i / (float)RATE, n = noise();
            float cut = 150 + 3500 * expf(-t / 0.12f);
            float r = a.run(b.run(n, lpA(cut)), lpA(cut * 1.5f)) * 3.0f * expf(-t / 0.32f);   // arcade: big hit, short tail
            float crack = n * expf(-t / 0.012f) * 0.8f;
            ph += TAU * (30 + 60 * expf(-t / 0.15f)) / RATE;
            float sub = sinf(ph) * expf(-t / 0.35f) * 0.9f;
            float cr = (t > 0.12f && noise() > 0.9985f) ? 0.6f * expf(-t / 0.4f) : 0;
            f[i] = (r + crack + sub) * fminf(1.f, t / 0.002f) + c.run(cr, lpA(2500)) * 6;
        }
        store(S_BOOM, f, 1.0f);
    }
    {   // thunder: a crack, then a roll that tumbles away
        auto f = buf(3.4f); LP a, b, c;
        for (size_t i = 0; i < f.size(); i++) {
            float t = i / (float)RATE, n = noise(), roll = (0.55f + 0.45f * sinf(TAU * (2.3f * t + 0.6f * sinf(t * 3.1f)))) * (0.7f + 0.3f * sinf(TAU * 5.7f * t));
            f[i] = (c.run(b.run(n, lpA(170)), lpA(150)) * 6.f * roll * expf(-t / 1.1f) * fminf(1.f, t / 0.05f) + a.run(n, lpA(1800)) * expf(-t / 0.09f) * 0.7f) * fminf(1.f, (3.4f - t) / 0.5f);
        }
        store(S_THUNDER, f, 0.9f);
    }
    {   // car crunch: thud, crumpling metal partials, glass tinkle
        auto f = buf(0.6f); LP a, b; float ph = 0;
        static const float M[6] = {317, 463, 702, 1031, 1497, 2210};
        float mph[6]; for (int k = 0; k < 6; k++) mph[k] = noise() * TAU;
        for (size_t i = 0; i < f.size(); i++) {
            float t = i / (float)RATE, n = noise();
            float crush = a.run(n, lpA(2200)) * expf(-t / 0.07f) * 2.2f * (1 + 0.6f * sinf(TAU * 23 * t));
            float metal = 0; for (int k = 0; k < 6; k++) metal += sinf(mph[k] + TAU * M[k] * t * (1 - 0.04f * t)) * expf(-t / (0.16f - k * 0.018f));
            ph += TAU * (55 + 50 * expf(-t / 0.03f)) / RATE;
            float thud = sinf(ph) * expf(-t / 0.07f);
            float glass = (t > 0.04f && t < 0.45f && noise() > 0.996f) ? 1.f : 0.f;
            float g = glass - b.run(glass, lpA(4000));
            f[i] = (crush + metal * 0.22f + thud + g * 0.9f) * fminf(1.f, t / 0.001f);
        }
        store(S_CRUNCH, f, 0.9f);
    }
    { auto f = buf(0.7f); genBell(f, 0, 1046.5f, 0.6f, 0.09f); genBell(f, 0.07f, 1318.5f, 0.6f, 0.09f); genBell(f, 0.14f, 1568, 0.7f, 0.14f); store(S_CHIME, f, 0.55f); }
    {   // ka-ching: drawer clunk, then the bell, then coins
        auto f = buf(0.8f); LP a;
        for (size_t i = 0; i < 900; i++) { float t = i / (float)RATE; f[i] += a.run(noise(), lpA(1500)) * expf(-t / 0.01f) * 1.5f; }
        genBell(f, 0.06f, 2093, 0.7f, 0.16f); genBell(f, 0.06f, 2637, 0.4f, 0.12f);
        for (int k = 0; k < 7; k++) genTone(f, 0.1f + k * 0.035f + noise() * 0.01f, 0.05f, 4200 + noise() * 900, 0.18f, 0, 0.012f);
        store(S_CASH, f, 0.6f);
    }
    { auto f = buf(0.05f); genTone(f, 0, 0.045f, 1320, 0.5f, 1, 0.02f); store(S_BLIP, f, 0.3f); }
    { auto f = buf(0.13f); genTone(f, 0, 0.05f, 988, 0.5f, 1, 0.03f); genTone(f, 0.055f, 0.07f, 1480, 0.5f, 1, 0.035f); store(S_ACCEPT, f, 0.33f); }
    { auto f = buf(0.13f); genTone(f, 0, 0.05f, 880, 0.5f, 1, 0.03f); genTone(f, 0.055f, 0.07f, 587, 0.5f, 1, 0.035f); store(S_BACK, f, 0.33f); }
    { auto f = buf(0.22f); genTone(f, 0, 0.07f, 784, 0.5f, 3, 0.05f); genTone(f, 0.07f, 0.15f, 1175, 0.5f, 3, 0.06f); store(S_POPUP, f, 0.3f); }
    { auto f = buf(0.4f); genBell(f, 0, 1568, 0.6f, 0.06f); genBell(f, 0.06f, 2093, 0.6f, 0.09f); store(S_WIN0, f, 0.42f); }
    {   // a winner: up the chord, then coins into the tray
        auto f = buf(1.1f); static const float N[5] = {659, 784, 988, 1319, 1568};
        for (int k = 0; k < 5; k++) { genTone(f, k * 0.075f, 0.13f, N[k], 0.34f, 1, 0.07f); genBell(f, k * 0.075f, N[k] * 2, 0.3f, 0.07f); }
        for (int k = 0; k < 14; k++) genTone(f, 0.42f + k * 0.04f + noise() * 0.012f, 0.05f, 3600 + noise() * 1100, 0.2f, 0, 0.012f);
        store(S_WIN1, f, 0.6f);
    }
    {   // the jackpot: a slot-hall fanfare with a bell going mad under it
        auto f = buf(3.2f); static const float N[8] = {523, 659, 784, 1047, 784, 1047, 1319, 1568};
        for (int k = 0; k < 8; k++) { genTone(f, k * 0.12f, 0.2f, N[k], 0.36f, 1, 0.12f); genTone(f, k * 0.12f, 0.2f, N[k] / 2, 0.3f, 2, 0.12f); }
        for (float c : {523.f, 784.f, 1047.f, 1568.f}) genTone(f, 0.98f, 1.7f, c, 0.22f, 2, 0.7f);
        for (int k = 0; k < 34; k++) genBell(f, 0.9f + k * 0.06f, k & 1 ? 2349.f : 2093.f, 0.22f, 0.04f);
        for (int k = 0; k < 40; k++) genTone(f, 1.0f + k * 0.045f + noise() * 0.015f, 0.05f, 3800 + noise() * 1300, 0.16f, 0, 0.012f);
        store(S_JACKPOT, f, 0.75f);
    }
    {   // WASTED: falling minor triad on saw + low hit
        auto f = buf(2.0f);
        static const float N[4] = {440, 349.2f, 293.7f, 220};
        for (int k = 0; k < 4; k++) { genTone(f, k * 0.16f, 0.5f, N[k], 0.35f, 2, 0.25f, -0.03f); genTone(f, k * 0.16f, 0.5f, N[k] * 1.005f, 0.25f, 2, 0.25f, -0.03f); }
        genTone(f, 0.64f, 1.3f, 110, 0.45f, 2, 0.5f, -0.25f); genTone(f, 0.64f, 1.3f, 55, 0.6f, 0, 0.6f, -0.2f);
        LP a; for (auto &v : f) v = a.run(v, lpA(2600));
        store(S_WASTED, f, 0.7f);
    }
    {   // BUSTED: two-tone siren stab x3 then a low hit
        auto f = buf(1.8f);
        for (int k = 0; k < 3; k++) { genTone(f, k * 0.26f, 0.13f, 960, 0.35f, 1, 0); genTone(f, k * 0.26f + 0.13f, 0.13f, 770, 0.35f, 1, 0); }
        genTone(f, 0.8f, 0.9f, 98, 0.6f, 2, 0.35f); genTone(f, 0.8f, 0.9f, 147, 0.4f, 2, 0.3f); genTone(f, 0.8f, 0.9f, 49, 0.6f, 0, 0.4f);
        LP a; for (auto &v : f) v = a.run(v, lpA(3000));
        store(S_BUSTED, f, 0.7f);
    }
}

// ---------------------------------------------------------------- event queue (game -> mixer)
struct Ev { uint8_t snd; float gl, gr, pitch; };
static Ev ring[64];
static std::atomic<int> rHead(0), rTail(0);
static void push(int snd, float gl, float gr, float pitch) {
    int h = rHead.load(std::memory_order_relaxed), n = (h + 1) & 63;
    if (n == rTail.load(std::memory_order_acquire)) return;    // full: drop
#ifndef __vita__
    static const char *NM[NSND] = {"thunder", "pistol", "smg", "shotgun", "punch", "whoosh", "boom", "crunch", "chime", "cash", "blip", "accept", "back", "popup", "wasted", "busted", "win0", "win1", "jackpot"};
    static int logOn = getenv("SF_AUDIO_LOG") ? 1 : 0;
    if (logOn) printf("AUDIO: %s L%.2f R%.2f p%.2f\n", NM[snd], gl, gr, pitch);
#endif
    ring[h] = {(uint8_t)snd, gl, gr, pitch};
    rHead.store(n, std::memory_order_release);
}
// loop targets, written by the game, read by the mixer (tearing is harmless)
struct LoopParams { volatile float engG, engF, engBright, skidG, sirG, sirL, sirR, heliG, heliL, heliR, hoseG, rainG, rainBody, scrG; };
static LoopParams LPm;

// ---------------------------------------------------------------- mixer (mixer thread only)
struct Voice { const int16_t *d = 0; uint32_t len = 0, pos = 0, step = 0; float gl = 0, gr = 0; };
static Voice voices[NVOICE];
struct LoopState {
    float engPh = 0, engSub = 0, engG = 0, engF = 40, engB = 0; LP engLp, engLp2;
    float skidG = 0, skidPh = 0, skidV = 0; LP skidLp, skidHp;
    float sirG = 0, sirL = 0, sirR = 0, sirPh = 0, sirT = 0;
    float heliG = 0, heliL = 0, heliR = 0, heliPh = 0; LP heliLp;
    float hoseG = 0; LP hoseLp, hoseLp2; float rainG = 0, rainBody = 0, drop = 0, dropPh = 0, dropF = 0; LP rnL, rnR, rnL2, rnR2; float scrG = 0, scrE = 0; LP scA, scB;
};
static LoopState LS;

static void startVoice(const Ev &e) {
    if (e.snd >= NSND || bank[e.snd].d.empty()) return;
    int pick = -1; float worst = 1e9f;
    for (int i = 0; i < NVOICE; i++) {
        if (!voices[i].d) { pick = i; break; }
        float rem = (1 - (voices[i].pos >> 16) / (float)voices[i].len) * (voices[i].gl + voices[i].gr);   // steal the quietest / most finished
        if (rem < worst) { worst = rem; pick = i; }
    }
    Voice &v = voices[pick];
    v.d = bank[e.snd].d.data(); v.len = (uint32_t)bank[e.snd].d.size(); v.pos = 0;
    v.step = (uint32_t)(e.pitch * 65536); v.gl = e.gl; v.gr = e.gr;
}
static inline float smoothTo(float cur, float tgt, float k) { return cur + (tgt - cur) * k; }

// mix n stereo frames into out (interleaved int16)
static void mix(int16_t *out, int n) {
    static float acc[BLOCK * 2];
    while (rTail.load(std::memory_order_relaxed) != rHead.load(std::memory_order_acquire)) {
        int t = rTail.load(std::memory_order_relaxed);
        startVoice(ring[t]);
        rTail.store((t + 1) & 63, std::memory_order_release);
    }
    memset(acc, 0, sizeof(float) * 2 * n);
    for (auto &v : voices) {
        if (!v.d) continue;
        for (int i = 0; i < n; i++) {
            uint32_t ip = v.pos >> 16;
            if (ip >= v.len) { v.d = 0; break; }
            float s = v.d[ip] * (1.f / 32768.f);
            acc[i * 2] += s * v.gl; acc[i * 2 + 1] += s * v.gr;
            v.pos += v.step;
        }
    }
    // ---- loops: targets eased once per block, rendered per sample
    const float k = 0.15f; LoopState &L = LS;
    L.engG = smoothTo(L.engG, LPm.engG, k); L.engF = smoothTo(L.engF, LPm.engF, 0.25f); L.engB = smoothTo(L.engB, LPm.engBright, k);
    L.skidG = smoothTo(L.skidG, LPm.skidG, 0.2f);
    L.sirG = smoothTo(L.sirG, LPm.sirG, k); L.sirL = smoothTo(L.sirL, LPm.sirL, k); L.sirR = smoothTo(L.sirR, LPm.sirR, k);
    L.heliG = smoothTo(L.heliG, LPm.heliG, 0.08f); L.heliL = smoothTo(L.heliL, LPm.heliL, k); L.heliR = smoothTo(L.heliR, LPm.heliR, k);
    L.hoseG = smoothTo(L.hoseG, LPm.hoseG, 0.25f); L.rainG = smoothTo(L.rainG, LPm.rainG, 0.06f); L.rainBody = smoothTo(L.rainBody, LPm.rainBody, 0.1f);
    if (L.engG > 0.002f) {
        float aLp = lpA(300 + 1400 * L.engB), f = L.engF;
        for (int i = 0; i < n; i++) {
            L.engPh += f / RATE; if (L.engPh >= 1) { L.engPh -= 1; L.engSub = 1 - L.engSub; }
            float saw = 2 * L.engPh - 1, pulse = L.engPh < 0.3f ? 1.f : -0.4f;
            float fire = 0.75f + 0.25f * sinf(TAU * L.engPh * 0.5f + L.engSub * PI);   // uneven firing: lumpy
            float s = L.engLp2.run(L.engLp.run((saw * 0.6f + pulse * 0.5f) * fire + noise() * 0.08f * L.engB, aLp), aLp);
            acc[i * 2] += s * L.engG; acc[i * 2 + 1] += s * L.engG;
        }
    }
    if (L.skidG > 0.002f) {
        float aLp = lpA(2600), aHp = lpA(500);
        for (int i = 0; i < n; i++) {
            L.skidV += (noise() * 0.02f - L.skidV * 0.002f);                         // wandering squeal pitch
            L.skidPh += (980 + 260 * L.skidV + 40 * noise()) / RATE; L.skidPh -= floorf(L.skidPh);
            float sq = sinf(TAU * L.skidPh) * 0.55f + sinf(TAU * L.skidPh * 2.01f) * 0.15f;
            float n2 = L.skidLp.run(noise(), aLp); n2 -= L.skidHp.run(n2, aHp);
            float s = (sq + n2 * 0.9f) * L.skidG;
            acc[i * 2] += s; acc[i * 2 + 1] += s;
        }
    }
    if (L.sirG > 0.002f) {
        for (int i = 0; i < n; i++) {
            L.sirT += 1.f / RATE; if (L.sirT > 3.4f) L.sirT -= 3.4f;
            float m = 0.5f - 0.5f * cosf(TAU * L.sirT / 3.4f);                      // slow wail
            L.sirPh += (620 + 760 * m) / RATE; L.sirPh -= floorf(L.sirPh);
            float s = (sinf(TAU * L.sirPh) + 0.25f * sinf(TAU * L.sirPh * 3)) * L.sirG;
            acc[i * 2] += s * L.sirL; acc[i * 2 + 1] += s * L.sirR;
        }
    }
    if (L.heliG > 0.002f) {
        float aLp = lpA(380);
        for (int i = 0; i < n; i++) {
            L.heliPh += 11.5f / RATE; if (L.heliPh >= 1) L.heliPh -= 1;
            float env = expf(-L.heliPh * 7.f);
            float s = (L.heliLp.run(noise(), aLp) * 3.f * (0.1f + env) + sinf(TAU * L.heliPh * 0.5f + PI * env) * env * 0.8f) * L.heliG;   // punchy thwup, little hiss
            acc[i * 2] += s * L.heliL; acc[i * 2 + 1] += s * L.heliR;
        }
    }
    if (L.hoseG > 0.002f) {
        float a1 = lpA(6000), a2 = lpA(900);
        for (int i = 0; i < n; i++) {
            float x = L.hoseLp.run(noise(), a1); float s = (x - L.hoseLp2.run(x, a2)) * L.hoseG * (0.9f + 0.1f * noise());
            acc[i * 2] += s; acc[i * 2 + 1] += s;
        }
    }
    if (L.rainG > 0.002f) {   // rain: a wide hiss with drips in it; on a car roof it goes dull and drums
        float a1 = lpA(5200 - 3900 * L.rainBody), a2 = lpA(420 - 260 * L.rainBody);
        for (int i = 0; i < n; i++) {
            float l = L.rnL.run(noise(), a1), r = L.rnR.run(noise(), a1); l -= L.rnL2.run(l, a2); r -= L.rnR2.run(r, a2);
            if (noise() > 0.9994f - 0.0012f * L.rainBody) { L.drop = 0.5f + 0.5f * fabsf(noise()); L.dropF = (900 + 700 * noise()) * (1 - 0.75f * L.rainBody); }
            L.drop *= 0.9975f; L.dropPh += L.dropF / RATE; L.dropPh -= floorf(L.dropPh);
            float d = sinf(TAU * L.dropPh) * L.drop * (0.10f + 0.16f * L.rainBody), g = L.rainG * (1 + 0.8f * L.rainBody);
            acc[i * 2] += (l + d) * g; acc[i * 2 + 1] += (r + d * 0.7f) * g;
        }
    }
    L.scrG = smoothTo(L.scrG, LPm.scrG, 0.45f);
    if (L.scrG > 0.002f) {   // coin on foil: gritty high noise that catches and lets go
        float a1 = lpA(7200), a2 = lpA(2300);
        for (int i = 0; i < n; i++) {
            if (noise() > 0.985f) L.scrE = 0.55f + 0.45f * fabsf(noise()); L.scrE *= 0.9972f;
            float x = L.scA.run(noise(), a1); float s = (x - L.scB.run(x, a2)) * L.scrG * (0.35f + L.scrE);
            acc[i * 2] += s; acc[i * 2 + 1] += s;
        }
    }
    // soft limiter (tanh-ish) -> int16
    for (int i = 0; i < n * 2; i++) {
        float x = acc[i] * 0.8f;
        if (x > 3) x = 3; else if (x < -3) x = -3;
        x = x * (27 + x * x) / (27 + 9 * x * x);
        out[i] = (int16_t)(x * 32000);
    }
}

// ---------------------------------------------------------------- backends
static bool on = false;
#ifdef __vita__
static int port = -1;
static int16_t vbuf[2][BLOCK * 2];
static int audioThread(SceSize, void *) {
    int cur = 0;
    for (;;) { mix(vbuf[cur], BLOCK); sceAudioOutOutput(port, vbuf[cur]); cur ^= 1; }
    return 0;
}
static void backendInit() {
    port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, BLOCK, RATE, SCE_AUDIO_OUT_MODE_STEREO);
    if (port < 0) return;
    int vol[2] = {SCE_AUDIO_VOLUME_0DB, SCE_AUDIO_VOLUME_0DB};
    sceAudioOutSetVolume(port, (SceAudioOutChannelFlag)(SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH), vol);
    // a bit above the game thread's priority, on the second user core
    SceUID th = sceKernelCreateThread("sf_audio", audioThread, 0x10000100 - 16, 0x8000, 0, 0x20000, 0);
    if (th < 0) return;
    sceKernelStartThread(th, 0, 0);
    on = true;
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
static void backendInit() {
    const char *p = getenv("SF_AUDIO_WAV"); if (!p) return;
    wav = fopen(p, "wb"); if (!wav) return;
    wavHeader(); atexit(wavClose); on = true;
}
static double lastT = -1;
static void backendFrame() {
    if (!wav) return;
    double now = plat_time(), dt = plat_fixed_step() ? 1 / 30.0 : (lastT < 0 ? 1 / 30.0 : now - lastT);
    lastT = now; if (dt > 0.1) dt = 0.1;
    wavAcc += dt * RATE;
    int16_t b[BLOCK * 2];
    while (wavAcc >= 1) {
        int n = wavAcc > BLOCK ? BLOCK : (int)wavAcc;
        mix(b, n); fwrite(b, 4, n, wav); wavBytes += n * 4; wavAcc -= n;
    }
    static int fr; if (++fr % 30 == 0) { wavHeader(); fflush(wav); }   // valid file even if killed
}
#endif

// ---------------------------------------------------------------- game side
static float boomT = -1, boomV;
static float cashCool, crunchCool, punchCool, hoseT, scrT, scrK, throttle;
static int lastMoney = -1; static bool soundThisFrame, popupPending;

static void place(float x, float z, float ref, float maxD, float &gl, float &gr) {
    float dx = x - P.x, dz = z - P.z, d = sqrtf(dx * dx + dz * dz);
    float g = d >= maxD ? 0 : (1 - d / maxD) * ref / (ref + d);
    float yaw = cameraYaw(), rx = -cosf(yaw), rz = sinf(yaw);   // screen-right in world x,z
    float pan = d > 0.5f ? (dx * rx + dz * rz) / d : 0; pan = clampf(pan * 0.8f, -0.8f, 0.8f);
    float a = (pan + 1) * PI * 0.25f;
    gl = g * cosf(a) * 1.4142f; gr = g * sinf(a) * 1.4142f;
}
static float jitter(float amt) { return 1 + noise() * amt; }
static void play3d(int s, float x, float z, float vol, float ref, float maxD, float pitch) {
    if (!on) return;
    float gl, gr; place(x, z, ref, maxD, gl, gr);
    if (gl + gr < 0.01f) return;
    push(s, gl * vol, gr * vol, pitch);
}
static void play2d(int s, float vol, float pitch = 1) { if (on) { push(s, vol, vol, pitch); soundThisFrame = true; } }

void init() { buildBank(); backendInit(); }
void shot(int w, float x, float z) {
    int s = w == weapons::W_SMG ? S_SMG : w == weapons::W_SHOTGUN ? S_SHOTGUN : S_PISTOL;
    play3d(s, x, z, s == S_SMG ? 0.55f : 0.65f, 14, 180, jitter(0.05f));
}
void punch(bool hit, float x, float z) {
    if (punchCool > 0) return;
    punchCool = 0.1f;
    play3d(hit ? S_PUNCH : S_WHOOSH, x, z, hit ? 0.8f : 0.5f, 10, 60, jitter(0.08f));
}
void explosion(float x, float z) { play3d(S_BOOM, x, z, 1.0f, 30, 400, jitter(0.06f)); }
void carBumps() {
    if (crunchCool > 0) return;
    float best = 0; const Car *bc = 0;
    for (auto &c : cars) if (c.bump > best) { best = c.bump; bc = &c; }
    if (!bc || best < 0.28f) return;
    float v = clampf(best / 1.6f, 0.15f, 1.f);
    play3d(S_CRUNCH, bc->x, bc->z, 0.35f + 0.65f * v, 14, 160, (1.15f - 0.3f * v) * jitter(0.05f));
    crunchCool = 0.12f;
}
void playerInput(float t) { throttle = t; }
void hose() { hoseT = 0.12f; }
void scratch(float k) { scrT = 0.07f; scrK = k; }
void win(int n) { play2d(n <= 0 ? S_WIN0 : n == 1 ? S_WIN1 : S_JACKPOT, 0.8f); }
void thunder(float delay, float vol) { boomT = delay; boomV = vol; }
void critter(int k, float x, float z, float pitch) { static const int SN[7] = {S_BARK, S_SQUAWK, S_BONGO, S_BONGO, S_QUACK, S_CRUNCH, S_PLINK}; static const float V[7] = {0.5f, 0.32f, 0.4f, 0.36f, 0.3f, 0.7f, 0.5f}; if (k >= 0 && k < 7) play3d(SN[k], x, z, V[k], 12, 110, pitch * (k == 3 ? 1.38f : 1.f)); }
void lock(int k, float x, float z) {
    static const int SN[9] = {S_SNAP, S_SETP, S_CLUNK, S_OPENL, S_GLASS, S_HONK, S_PSST, S_TICK, S_HUSH}; static const float V[9] = {0.6f, 0.6f, 0.65f, 0.7f, 0.85f, 0.5f, 0.6f, 0.35f, 0.5f}; if (k < 0 || k > 8) return;
    if (x < 0) play2d(SN[k], V[k]); else play3d(SN[k], x, z, V[k], 10, k == 5 ? 130 : 70, 1.f);
}
void pickup() { play2d(S_CHIME, 0.6f); }
void ui(int kind) { if (kind < 0) return; play2d(kind == 1 ? S_ACCEPT : kind == 2 ? S_BACK : S_BLIP, 0.6f); }
void popup() { popupPending = true; }
void wasted() { play2d(S_WASTED, 0.85f); }
void busted() { play2d(S_BUSTED, 0.8f); }

void update() {
    if (!on) return;
    static double lt = -1; double now = plat_time();
    float dt = plat_fixed_step() || lt < 0 ? 1 / 30.f : clampf((float)(now - lt), 0.f, 0.1f); lt = now;
    cashCool -= dt; crunchCool -= dt; punchCool -= dt; hoseT -= dt; scrT -= dt;
    if (lastMoney >= 0 && money > lastMoney && cashCool <= 0) { play2d(S_CASH, 0.6f); cashCool = 0.25f; }
    lastMoney = money;
    if (boomT >= 0 && (boomT -= dt) < 0) { bool s = soundThisFrame; play2d(S_THUNDER, boomV, jitter(0.12f)); soundThisFrame = s; }
    if (popupPending && !soundThisFrame) play2d(S_POPUP, 0.45f);
    popupPending = soundThisFrame = false;

    bool menu = ui::active();
    // engine + tyres of the player's car
    float engG = 0, skidG = 0, engF = 40, bright = 0;
    if (P.car >= 0 && P.car < (int)cars.size() && !menu) {
        const Car &c = cars[P.car];
        if (!c.wrecked && !P.hide) {
            float sp = fabsf(carSpeed(c)), top = CAR_TYPES[c.type].top;
            // fake gearbox: rpm climbs through each gear then drops
            float g = sp / (top * 0.25f + 1); int gear = (int)g; if (gear > 3) gear = 3;
            float rpm = gear >= 3 ? clampf(0.45f + (g - 3) * 0.5f, 0.45f, 1.f) : 0.3f + 0.7f * (g - gear);
            rpm = fmaxf(rpm, 0.2f + 0.25f * throttle);
            float base = (c.type == CAR_MULE || c.type == CAR_ENGINE || c.type == CAR_BISON) ? 0.72f : c.type == CAR_FEROCE ? 1.15f : 1.f;
            engF = (28 + 85 * rpm) * base;
            bright = clampf(0.2f + 0.8f * fabsf(throttle), 0, 1);
            engG = 0.07f + 0.11f * bright;   // quiet when coasting: no drone
            if (!c.air && c.skid > 0.35f && sp > 4) skidG = (c.skid - 0.35f) / 0.65f * clampf(sp / 12, 0, 1) * 0.32f;
        }
    }
    LPm.engG = engG; LPm.engF = engF; LPm.engBright = bright; LPm.skidG = skidG;
    // siren: loudest of the pursuing cop cars / lit emergency vehicles
    float sg = 0, sl = 0, sr = 0;
    for (auto &c : cars) {
        if (c.wrecked || !((c.cop && c.ai == AI_PURSUIT) || c.siren)) continue;
        float gl, gr; place(c.x, c.z, 25, 240, gl, gr);
        if (gl + gr > sl + sr) { sl = gl; sr = gr; }
    }
    sg = (sl + sr > 0.01f && !menu) ? 0.16f : 0;
    LPm.sirL = sl; LPm.sirR = sr; LPm.sirG = sg;
    float hx, hz;
    if (police::heliOn() && police::heliBlip(hx, hz) && !menu) { float gl, gr; place(hx, hz, 40, 350, gl, gr); LPm.heliL = gl; LPm.heliR = gr; LPm.heliG = 0.3f; }
    else LPm.heliG = 0;
    LPm.scrG = scrT > 0 ? 0.16f + 0.3f * scrK : 0;
    LPm.hoseG = hoseT > 0 && !menu ? 0.3f : 0;
    LPm.rainG = weather::rain() * (menu ? 0.05f : 0.17f); LPm.rainBody = P.car >= 0 ? 1.f : 0.f;
    backendFrame();
}
}
