// The room and everybody in it, in pixels three to a side: assets/stage.bin (tools/artgen/stagebin.py and stagegirl.py make it). Val's her own model,
// posed move by move and drawn as sprites; the pole's left out of her where it's in front, so it's simply drawn first. Everything lands on the same grid.
static const int U = 3, PX = 160, FY = 128, LIPY = 141;   // screen to a dot; where the pole stands; the front edge of the boards
struct Bit { char name[9]; int x, y, w, h; }; struct Fr { int x, y, w, h, ox, oy; };
static std::vector<Bit> bits; static std::vector<Fr> girl_[4]; static std::vector<uint8_t> raw_; static size_t suitAt[4]; static int first_[16], count_[16], nmoves_ = 0, bitW = 512, bitH = 512; static GLuint tRoom = 0, tBits = 0, tGirl = 0; static int tSuit = -1;
enum { A_IDLE, A_HOLD, A_SPIN, A_CLIMB, A_HANG, A_FLOOR, A_LISTEN, A_BOW, A_FALL, A_SPLAT, A_SIT, A_WALK };
static GLuint sheet_(const uint8_t *pal, const uint8_t *ix, int w, int h, int tw, int th) {
    static std::vector<uint32_t> px; px.assign((size_t)tw * th, 0); uint32_t P_[256]; memcpy(P_, pal, 1024); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) px[(size_t)y * tw + x] = P_[ix[(size_t)y * w + x]]; const GLuint t = makeTexture(tw, th, px.data(), false, false); std::vector<uint32_t>().swap(px); return t;
}
static void artIn() {
    if (!tRoom) {
        long n = 0; uint8_t *d = (uint8_t *)plat_load("stage.bin", &n); if (!d || n < 16 || memcmp(d, "STG1", 4)) { free(d); plat_log("stage: no pictures"); return; } const uint8_t *p = d + 4; auto U16 = [&]() { uint16_t v; memcpy(&v, p, 2); p += 2; return (int)v; };
        const int w = U16(), h = U16(); tRoom = sheet_(p, p + 1024, w, h, 512, 256); p += 1024 + w * h; bitW = U16(); bitH = U16(); const int k = U16(); tBits = sheet_(p, p + 1024, bitW, bitH, bitW, bitH); p += 1024 + bitW * bitH; bits.clear();
        for (int i = 0; i < k; i++) { Bit b; memcpy(b.name, p, 8); b.name[8] = 0; p += 8; b.x = U16(); b.y = U16(); b.w = U16(); b.h = U16(); bits.push_back(b); } nmoves_ = std::min<int>(16, *p++); const int suits = std::min<int>(4, *p++); int all = 0; for (int i = 0; i < nmoves_; i++) { first_[i] = all; count_[i] = p[i]; all += p[i]; } p += nmoves_;
        for (int s = 0; s < suits; s++) { suitAt[s] = (size_t)(p - d); p += 1024 + 1024 * 512; girl_[s].clear(); for (int i = 0; i < all; i++) { Fr f; f.x = U16(); f.y = U16(); f.w = U16(); f.h = U16(); f.ox = (int16_t)U16(); f.oy = (int16_t)U16(); girl_[s].push_back(f); } } raw_.assign(d, d + n); free(d);
    }
    if (tSuit != costume && !raw_.empty()) { if (tGirl) glDeleteTextures(1, &tGirl); const uint8_t *q = &raw_[suitAt[costume]]; tGirl = sheet_(q, q + 1024, 1024, 512, 1024, 512); tSuit = costume; }
}
static void artOut() { for (GLuint *t : {&tRoom, &tBits, &tGirl}) if (*t) { glDeleteTextures(1, t); *t = 0; } tSuit = -1; std::vector<uint8_t>().swap(raw_); }
static VtxVec Q; static GLuint qTex = 0; static bool qAdd = false;
static void qout() { if (Q.empty()) return; if (r2d::pending) r2d::flush(); glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, qTex); if (qAdd) glBlendFunc(GL_SRC_ALPHA, GL_ONE); drawArrays(Q.data(), (int)Q.size()); if (qAdd) glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_TEXTURE_2D); Q.clear(); }
static void quad(GLuint t, int tw, int th, int sx, int sy, int w, int h, int x, int y, RGB c = {255, 255, 255}, uint8_t a = 255, bool add = false, bool flipX = false, bool flipY = false, float tall = 1) {
    if (!t || !a) return; if (t != qTex || add != qAdd) { qout(); qTex = t; qAdd = add; } float u0 = sx / (float)tw, u1 = (sx + w) / (float)tw, v0 = sy / (float)th, v1 = (sy + h) / (float)th; if (flipX) std::swap(u0, u1); if (flipY) std::swap(v0, v1); const float X = x * U, Y = y * U, X2 = X + w * U, Y2 = Y + floorf(h * tall) * U;
    const Vtx V_[4] = {{X, Y, 0, u0, v0, c.r, c.g, c.b, a}, {X2, Y, 0, u1, v0, c.r, c.g, c.b, a}, {X2, Y2, 0, u1, v1, c.r, c.g, c.b, a}, {X, Y2, 0, u0, v1, c.r, c.g, c.b, a}}; for (int i : {0, 1, 2, 0, 2, 3}) Q.push_back(V_[i]);
}
static const Bit *bit(const char *n) { for (auto &b : bits) if (!strcmp(b.name, n)) return &b; return 0; }
static void put(const char *n, int x, int y, uint8_t a = 255, bool add = false, RGB c = {255, 255, 255}, bool flip = false) { if (const Bit *b = bit(n)) quad(tBits, bitW, bitH, b->x, b->y, b->w, b->h, x, y, c, a, add, flip); }
static void block(int x, int y, int w, int h, RGB c, uint8_t a) { qout(); rect2D(x * U, y * U, w * U, h * U, c, a); }   // a plain dot, or a few
static float beat_() { const float k = 0.5f + 0.5f * cosf(T * 2 * PI * 118 / 60); return k * k * k; }
static uint8_t step_(float a, int n = 8) { return (uint8_t)(255 * floorf(clampf(a, 0, 1) * n + 0.5f) / n); }   // light comes and goes in steps, like everything else in here
// which drawing of her, and where
struct Now { int f = 0, x = PX, y = FY; bool flip = false; }; static Now now_;
static void pickFrame() {
    auto at = [](int a, float t) { return first_[a] + ((int)floorf(t * count_[a]) % count_[a] + count_[a]) % count_[a]; }; Now n; const float k = move >= 0 && move < NMOVE ? clampf(moveT / LEN[move], 0, 0.999f) : 0; n.y = FY - (int)(h * 4 / 3);
    if (phase == LEAVE) { n.f = at(A_WALK, phT * 1.35f); n.x = PX + (int)(phT * 74); n.y = FY; }
    else if (phase != PLAY) { n.f = at(A_IDLE, T * 0.42f); n.y = FY; }
    else if (move == BOW) { const int s = (int)(clampf(moveT, 0, 0.999f) * 6); n.f = first_[A_BOW] + (s < 3 ? s : 5 - s); n.y = FY - (int)(h * 4 / 3); }
    else if (move == FALL) { if (moveT < 0.36f) { n.f = first_[A_FALL] + std::min(2, (int)(moveT / 0.12f)); const float q = moveT / 0.36f; n.y = FY - (int)(h * 4 / 3 * (1 - q * q)); } else if (moveT < 1.05f) { n.f = at(A_SPLAT, moveT * 2); n.y = FY - (int)(moveT < 0.66f ? 5 * fabsf(sinf((moveT - 0.36f) * 15)) * (0.66f - moveT) / 0.3f : 0); } else { n.f = at(A_SIT, moveT * 1.6f); n.y = FY; } }
    else if (h > 7 && (move == FLOORW || move == LISTEN)) n.f = at(A_HOLD, moveT * 2);   // sliding down to it
    else if (move == SPIN) n.f = at(A_SPIN, k * 2);
    else if (move == CLIMB) n.f = at(A_CLIMB, moveT * 2.4f);
    else if (move == HANG) n.f = at(A_HANG, moveT * 0.75f);
    else if (move == FLOORW) n.f = at(A_FLOOR, moveT * 1.2f);
    else if (move == LISTEN) n.f = at(A_LISTEN, moveT * 1.0f);
    else if (h > 4) n.f = at(A_HOLD, T * 0.8f);
    else if (fabsf(bal) > 0.34f) n.f = first_[A_IDLE] + (bal > 0 ? 1 + ((int)(T * 7) & 1) : 4 + ((int)(T * 7) & 1));   // going: she's hanging on
    else n.f = at(A_IDLE, T * 0.85f);
    now_ = n;
}
static void her(bool mirrored = false) {
    if (now_.f < 0 || now_.f >= (int)girl_[costume].size()) return; const Fr &f = girl_[costume][now_.f]; const int wob = phase == PLAY && move < 0 && fabsf(bal) > 0.72f ? ((int)(T * 24) & 1 ? 1 : -1) : 0;
    if (!mirrored) { quad(tGirl, 1024, 512, f.x, f.y, f.w, f.h, now_.x + f.ox + wob, now_.y + f.oy); return; }
    const int feet = now_.y + f.oy + f.h, gap = FY + 2 - feet, top = FY + 2 + std::max(0, gap) * 2 / 5, room_ = LIPY - top; if (room_ <= 0) return; const int src = std::min(f.h, (int)(room_ / 0.4f)); quad(tGirl, 1024, 512, f.x, f.y + f.h - src, f.w, src, now_.x + f.ox, top, rgb(200, 170, 220), 70, false, false, true, 0.4f);   // upside down in the varnish
}
static void room() {
    quad(tRoom, 512, 256, 0, 0, 320, 182, 0, 0); const float b = beat_(), fl = fmodf(T, 7.3f) < 0.22f && (int)(T * 30) % 3 ? 0.25f : 1; const bool dead = (int)(T * 1.3f) % 23 == 7;
    put("bird", 92, 30, step_(fl * (0.84f + 0.16f * b))); put("pink", 176, 30, step_(0.84f + 0.16f * b)); put("pelican", 170, 50, dead ? 90 : 255); put("refunds", 178, 67, 230);
    for (int i = 0; i < 26; i++) {   // what the mirror ball throws about
        const float a = T * 0.35f + i * 0.61f, x = PX + 150 * sinf(a * 0.9f + i), y = 22 + (i * 37 % 88) + 7 * cosf(a * 1.3f), br = 0.5f + 0.5f * sinf(a * 3 + i * 2.1f); if (x < 40 || x > 280) continue; block((int)x, (int)y, i % 3 ? 2 : 3, i % 3 ? 1 : 2, i % 3 == 0 ? rgb(255, 170, 214) : i % 3 == 1 ? rgb(190, 236, 255) : rgb(255, 240, 200), step_(br * 0.34f, 16));
    }
    block(233, 4, 1, 12, rgb(20, 14, 26), 255); put((const char *[]){"ball0", "ball1", "ball2", "ball3"}[(int)(T * 7) & 3], 223, 15);
    const float crowdy = phase == PLAY ? 0.55f + 0.45f * crowd : 0.6f; put("lamp", 66, 15); put("lamp", 243, 15, 255, false, rgb(255, 255, 255), true); put("beamp", 66, 25, step_(crowdy * (0.72f + 0.28f * b)), true); put("beamw", 161, 25, step_(crowdy * 0.85f), true);
}
static void lip() {   // bulbs chasing round the edge, faster when it's going well
    const float sp = phase == PLAY ? 3 + 5 * crowd : 2.5f; for (int i = 0; i < 25; i++) { const bool on_ = ((i + (int)(T * sp)) % 3) != 0; put(on_ ? "bulb1" : "bulb0", 2 + i * 13, LIPY + 4); }
}
static void row_() {
    static const char *const M[4] = {"a", "b", "c", "d"}; for (int i = 0; i < NREG; i++) {
        const bool glad = want[i].glad > 0, up_ = glad || (crowd > 0.8f && (i + (int)(T * 1.5f)) % 4 == 0), gone = !glad && doze[i] > 0; char n[9]; snprintf(n, sizeof n, "reg%d%s", i, M[gone ? 3 : up_ ? 1 + ((int)(T * 7 + i) & 1) : 0]); const int x = (int)((REG[i].x + 9) * 4 / 3) - 23, y = 182 - 38 - (up_ ? (int)(3 * fabsf(sinf(T * 9 + i))) : (int)(1.6f * crowd * fabsf(sinf(T * 3 + i)) + beat_() * 0.9f)); put(n, x, y); if (gone) { const float z = fmodf(T + i, 1.5f) / 1.5f; qout(); text2D((x + 30 + z * 7) * U, (y + 8 - z * 12) * U, "z", 2.2f + z, rgb(200, 210, 255), (uint8_t)(255 * (1 - z)), 0.1f); }
    }
    for (int i = 0; i < 4; i++) { const int x = (int)((REG[i].x + REG[i + 1].x + 18) * 2 / 3) - 2; block(x - 9, 181, 23, 1, rgb(70, 30, 34), 255); put((int)(T * 7 + i * 3) % 5 < 3 ? "cand0" : "cand1", x, 171); }
}
static void note(const Bill &b) { const int x = (int)((b.x * 4 + 10) / 3) - 4, y = (int)((b.y * 4 + 4) / 3) - 2; if (b.down) { if (y < LIPY - 2) put("bill0", x, y, 255, false, rgb(214, 200, 214)); return; } static const char *const N[4] = {"bill0", "bill1", "bill2", "bill3"}; put(N[((int)(b.r * 1.4f) % 4 + 4) % 4], x, y); }
static void glitter() {   // for a combination they've got a name for, and a wink off the pole when a move lands
    if (shoutT > 0) { const float t = 1.5f - shoutT; for (int i = 0; i < 52; i++) { const int x = 18 + i * 61 % 284, y = (int)(-16 + t * (78 + i * 37 % 54) + (i * 23 % 42) - 18); if (y < 2 || y > LIPY - 3) continue; static const RGB C_[4] = {{255, 110, 176}, {110, 232, 238}, {255, 214, 96}, {255, 255, 255}}; const bool thin_ = (int)(T * 12 + i) & 1; block(x, y, thin_ ? 1 : 2, thin_ ? 2 : 1, C_[i & 3], 255); } }
    if (multT > 0) { const float k = 1 - multT / 0.4f; const int cx = now_.x + 16, cy = now_.y - 48; for (int i = 0; i < 8; i++) { const float a = i * PI / 4 + 0.3f; put("glint", cx + (int)(cosf(a) * (22 + 34 * k)) - 2, cy + (int)(sinf(a) * (20 + 32 * k)) - 2, step_(1.2f - k)); } }
}
static void stage_() {
    artIn(); pickFrame(); room(); her(true); { const float up_ = clampf((FY - now_.y) / 60.f, 0, 1); put("shade", now_.x + (move == FLOORW || move == FALL ? 4 : -8), FY - 3, (uint8_t)(230 * (1 - 0.6f * up_))); }
    for (auto &b : bills) if (b.down || b.y < 96) note(b);
    put("pole", PX - 3, -1); her(); if (phase == PLAY && move == FALL && moveT > 0.45f && moveT < 1.8f) for (int i = 0; i < 3; i++) { const float a = T * 5 + i * 2 * PI / 3; const int hx = now_.x + (moveT < 1.05f ? 54 : 22), hy = now_.y - (moveT < 1.05f ? 20 : 52); put("star", hx + (int)(cosf(a) * 13) - 3, hy + (int)(sinf(a) * 4)); }
    if (phase == PLAY && move == FALL && moveT < 1.5f) { const float q = clampf(moveT / 1.3f, 0, 1); put("broom0", 226 - (int)(q * 150) + (int)(4 * sinf(moveT * 18)), LIPY - 14); }   // that's Richie's
    glitter(); lip(); for (auto &b : bills) if (!b.down && b.y >= 96) note(b); row_(); qout();
}
