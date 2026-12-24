#include "mapicons.h"
#include "mapicons.inc"
#include <vector>
static_assert(NICON == MI_COUNT, "tools/mapicons.py and mapicons.h have different lists");
static char names[MI_COUNT][3];
const char *mi(int k) { names[k][0] = 1; names[k][1] = (char)(k + 1); return names[k]; }
int miOf(const char *ch) { return ch && ch[0] == 1 ? ch[1] - 1 : -1; }
static GLuint tex() {   // 256 x 256: the full size ones, 8 to a row, and under them the same at half size for the minimap
    static GLuint t = 0; if (t) return t; std::vector<uint8_t> px(256 * 256 * 4, 255); for (int i = 0; i < 256 * 256; i++) px[i * 4 + 3] = 0;
    for (int k = 0; k < NICON; k++) for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { const char h = ICON32[k * 1024 + y * 32 + x]; px[((k / 8 * 32 + y) * 256 + k % 8 * 32 + x) * 4 + 3] = (uint8_t)((h <= '9' ? h - '0' : h - 'a' + 10) * 17); }
    for (int k = 0; k < NICON; k++) for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int s = 0; for (int j = 0; j < 4; j++) s += px[((k / 8 * 32 + y * 2 + (j >> 1)) * 256 + k % 8 * 32 + x * 2 + (j & 1)) * 4 + 3]; px[((160 + k / 16 * 16 + y) * 256 + k % 16 * 16 + x) * 4 + 3] = (uint8_t)std::min(255, s * 11 / 40); }
    for (int y = 240; y < 256; y++) for (int x = 240; x < 256; x++) px[(y * 256 + x) * 4 + 3] = 255;   // a corner of nothing but white, for the discs
    return t = makeTexture(256, 256, px.data(), true, false);
}
void miAdd(VtxVec &v, int k, float cx, float cy, float size, RGB c, uint8_t a) {
    if (k < 0 || k >= NICON) return; const bool small = size < 21; const float e = small ? 16.f : 32.f, u0 = (small ? k % 16 * 16 : k % 8 * 32) / 256.f, v0 = (small ? 160 + k / 16 * 16 : k / 8 * 32) / 256.f, u1 = u0 + e / 256, v1 = v0 + e / 256, h = size / 2;
    const Vtx q[4] = {{cx - h, cy - h, 0, u0, v0, c.r, c.g, c.b, a}, {cx + h, cy - h, 0, u1, v0, c.r, c.g, c.b, a}, {cx + h, cy + h, 0, u1, v1, c.r, c.g, c.b, a}, {cx - h, cy + h, 0, u0, v1, c.r, c.g, c.b, a}};
    for (int i : {0, 1, 2, 0, 2, 3}) v.push_back(q[i]);
}
void miSolid(VtxVec &v, size_t from) { for (size_t i = from; i < v.size(); i++) v[i].u = v[i].v = 248 / 256.f; }
void miDraw(VtxVec &v) { if (v.empty()) return; glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tex()); drawArrays(v.data(), (int)v.size()); glDisable(GL_TEXTURE_2D); v.clear(); }
