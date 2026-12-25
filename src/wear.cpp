#include "wear.h"
#include "platform.h"
#include <vector>
#include <algorithm>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

namespace wear {
struct Sheet { int t = 0, w = 0, h = 0; std::vector<uint32_t> base; std::vector<uint16_t> code; uint8_t parts = 0; GLuint out[2] = {0, 0}; uint32_t key[2] = {0, 0}; };   // code: which part (1..3) << 8 | how bright; 0: hands off
struct Girl { uint8_t ref[NPART]; std::vector<Sheet> s; };
static Girl G[2]; static const char *FILES[2] = {"neato.mdl", "nyx.mdl"}; bool trying = false; static std::vector<uint32_t> keep[2][4];
static FILE *open(const char *asset) {
    char p[512];
#ifdef __vita__
    snprintf(p, sizeof p, "app0:assets/%s", asset);
#else
    const char *root = getenv("SF_ASSETS"); snprintf(p, sizeof p, "%s/%s", root ? root : "assets", asset);
#endif
    return fopen(p, "rb");
}
bool has(int who) { return who >= 0 && who < 2 && !G[who].s.empty(); }
void init() {
    long n = 0; uint8_t *d = (uint8_t *)plat_load("wear.bin", &n); if (!d || n < 5 || memcmp(d, "SFW1", 4)) { free(d); return; } const uint8_t *p = d + 5, *e = d + n; const int girls = std::min<int>(2, d[4]);
    for (int g = 0; g < girls && p + 4 <= e; g++) {
        memcpy(G[g].ref, p, 3); const int k = p[3]; p += 4;
        for (int i = 0; i < k && p + 9 <= e; i++) {
            Sheet s; uint16_t wh[2]; uint32_t runs; s.t = p[0]; memcpy(wh, p + 1, 4); memcpy(&runs, p + 5, 4); p += 9; s.w = wh[0]; s.h = wh[1]; if (p + (size_t)runs * 3 > e || s.w > 1024 || s.h > 1024) { p = e; break; }
            s.code.assign((size_t)s.w * s.h, 0); size_t o = 0; for (uint32_t r = 0; r < runs; r++, p += 3) { uint16_t c; memcpy(&c, p + 1, 2); for (int q = 0; q < c && o < s.code.size(); q++) s.code[o++] = (uint16_t)(p[0] << 8); if (p[0]) s.parts |= 1 << (p[0] - 1); }
            G[g].s.push_back(std::move(s));
        }
        // only the pictures that matter, straight out of her model: no need to read the other two megabytes again
        FILE *f = open(FILES[g]); char m[4]; uint32_t nt = 0; bool ok = f && fread(m, 1, 4, f) == 4 && !memcmp(m, "SFM4", 4) && fread(&nt, 4, 1, f) == 1; size_t got = 0;
        for (uint32_t t = 0; ok && t < nt && got < G[g].s.size(); t++) {
            uint16_t wh[2]; if (fread(wh, 2, 2, f) != 2) { ok = false; break; } const size_t px = (size_t)wh[0] * wh[1]; Sheet *s = 0; for (auto &q : G[g].s) if (q.t == (int)t) s = &q;
            if (!s) { if (fseek(f, (long)px * 4, SEEK_CUR)) ok = false; continue; }
            if (s->w != wh[0] || s->h != wh[1]) { ok = false; break; } s->base.resize(px); if (fread(s->base.data(), 4, px, f) != px) { ok = false; break; } got++;
            for (size_t i = 0; i < px; i++) if (s->code[i]) { const uint8_t *c = (const uint8_t *)&s->base[i]; s->code[i] |= (uint16_t)((c[0] * 77 + c[1] * 151 + c[2] * 28) >> 8); }
        }
        if (f) fclose(f); if (!ok || got < G[g].s.size()) { plat_log("wear: %s doesn't match wear.bin", FILES[g]); G[g].s.clear(); }
    }
    free(d);
}
// the dye lands on the garment's main tone; what was darker is a shade of the new colour, leaning a little towards night, and what was lighter catches the light
static uint32_t tone(RGB c, float l) {
    float r = c.r, g = c.g, b = c.b; if (l <= 1) { const float k = (1 - l) * 0.20f; r = r * l * (1 - k) + 26 * k; g = g * l * (1 - k) + 14 * k; b = b * l * (1 - k) + 44 * k; } else { const float k = std::min(0.55f, (l - 1) * 0.75f); r += (255 - r) * k; g += (255 - g) * k; b += (255 - b) * k; }
    auto q = [](float v) { return (uint32_t)std::max(0.f, std::min(255.f, v + 0.5f)); }; return q(r) | q(g) << 8 | q(b) << 16 | 0xff000000u;
}
void set(int who, int slot, const RGB *const part[NPART]) {
    if (!has(who)) return; Girl &g = G[who]; static uint32_t lut[4][256]; static std::vector<uint32_t> px;
    for (auto &s : g.s) {
        uint32_t key = 0; for (int k = 0; k < NPART; k++) if ((s.parts >> k & 1) && part[k]) key = (key * 31 + 1 + k) * 0x01000193u ^ (part[k]->r | part[k]->g << 8 | part[k]->b << 16 | 1u << 24);
        if (key == s.key[slot] && (key == 0) == (s.out[slot] == 0)) continue; s.key[slot] = key; if (s.out[slot]) { glDeleteTextures(1, &s.out[slot]); s.out[slot] = 0; } if (!key) continue;
        for (int k = 0; k < NPART; k++) if (part[k]) for (int i = 0; i < 256; i++) lut[k + 1][i] = tone(*part[k], i / (float)std::max<int>(1, g.ref[k]));
        px.resize(s.base.size()); for (size_t i = 0; i < px.size(); i++) { const uint16_t c = s.code[i]; px[i] = c && part[(c >> 8) - 1] ? lut[c >> 8][c & 255] : s.base[i]; }
        s.out[slot] = makeTexture(s.w, s.h, px.data(), false, false);
#ifndef __vita__
        { const size_t k = &s - &g.s[0]; if (k < 4) keep[who][k] = px; }
#endif
    }
}
int spilled(int who) { int n = 0; if (!has(who)) return -1; for (size_t k = 0; k < G[who].s.size() && k < 4; k++) { auto &s = G[who].s[k]; auto &p = keep[who][k]; if (p.size() == s.base.size()) for (size_t i = 0; i < p.size(); i++) n += !s.code[i] && p[i] != s.base[i]; } return n; }
GLuint tex(int who, int t) { if (!has(who)) return 0; for (auto &s : G[who].s) if (s.t == t) return s.out[trying ? 1 : 0]; return 0; }
}
