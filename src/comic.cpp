// Cutscenes, told the Chinatown Wars way: still drawings, two of each person at most, in front of a painted room, with the talking typed
// out underneath. No voices. The drawings are pixel art in tools/art/*.png (tools/mkpix.py packs them); one drawn pixel is 4 on screen.
// Each scene is two tables, the frames and the lines, so writing a new one never touches the code. X: next, O or START: skip.
#include "act.h"
#include "hud.h"
#include "audio.h"
#include "platform.h"

namespace comic {
enum { NEATO, NYX, NEXA, RICHIE, STRANGER, CAP = -1, END = -9 };   // CAP: a caption box in the corner of the frame
enum { FULL, LEFT, RIGHT };
enum { BURST = 1, ALARM = 2, TITLE = 4 };
enum { NEATO_A, NEATO_B, NYX_A, NYX_B, NEXA_A, NEXA_B, RICHIE_A, RICHIE_B, NEWGIRL, NPIC };   // A: how they usually are. B: when it all goes wrong
static const char *PIC[NPIC] = {"neato_a", "neato_b", "nyx_a", "nyx_b", "nexa_a", "nexa_b", "richie_a", "richie_b", "newgirl"}; static const int WHO[NPIC] = {NEATO, NEATO, NYX, NYX, NEXA, NEXA, RICHIE, RICHIE, STRANGER};
struct Cast { int pic, x, y; bool flip; };   // x: middle, y: top, in drawn pixels (the screen is 240 x 136). pic -1 ends the list
struct Panel { int page, lay; const char *room; int pan; const char *front; int fx; Cast a[4]; };   // pan: how far along the room we're looking. front: what stands before them
struct Line { int panel, who; const char *text; };
struct Scene { const Panel *p; const Line *l; };
#define NOBODY {-1, 0, 0, false}

// ---------------------------------------------------------------- LAST CALL: how they lost their jobs
static const Panel P0[] = {
    {0, FULL, "street", 0, 0, 0, {NOBODY}},
    {1, LEFT, "bar", 26, 0, 0, {{RICHIE_A, 74, 2, false}, NOBODY}},
    {1, RIGHT, "bar", -44, "barfront", 0, {{NEATO_A, 178, 4, false}, NOBODY}},
    {2, LEFT, "booth", 60, "boothfront", 0, {{NYX_A, 62, 2, false}, NOBODY}},
    {2, RIGHT, "door", -46, 0, 0, {{NEWGIRL, 178, 3, false}, NOBODY}},
    {3, FULL, "alarm", 14, 0, BURST | ALARM, {{RICHIE_B, 120, 3, false}, {NEATO_B, 38, 14, true}, {NYX_B, 206, 14, false}, NOBODY}},
    {4, FULL, "street", 6, 0, 0, {{NEATO_A, 74, 6, true}, {NYX_A, 168, 6, true}, NOBODY}},
    {5, FULL, "street", 26, 0, 0, {{NEATO_A, 68, 6, true}, {NEXA_B, 172, -14, true}, NOBODY}},
    {6, FULL, "skyline", 8, 0, TITLE, {{NYX_A, 48, 3, false}, {NEXA_A, 192, -21, false}, {NEATO_A, 120, 2, false}, NOBODY}}};
static const Line L0[] = {
    {0, CAP, "The Pink Pelican. Pier Row. 2:40 a.m."},
    {1, RICHIE, "Neato. Neato. What did we say about smiling?"},
    {2, NEATO, "That it's extra."},
    {1, RICHIE, "That's forty bucks off your pay. And that's not me doing that. That's the universe."},
    {3, NYX, "Hey, new girl! Is that a drill?"},
    {4, STRANGER, "Yes."},
    {3, NYX, "Cool. Cool cool cool. Is it for a shelf?"},
    {4, STRANGER, "...Sure."},
    {5, CAP, "Eleven seconds later."},
    {5, NEATO, "Is that the safe?!"},
    {5, NYX, "She said SHELF!"},
    {5, RICHIE, "You're fired! Both of you! And her! Whoever she is!"},
    {6, NEATO, "We just lost our jobs."},
    {6, NYX, "We worked for tips in a building with one toilet. I'm fine."},
    {7, NEXA, "I leave you two alone for one shift."},
    {7, NEATO, "Rent's due, Nexa. All of it. What do we do now?"},
    {8, NEXA, "Something that pays better."}, {0, END, 0}};
// ---------------------------------------------------------------- the first grow house
static const Panel P1[] = {
    {0, FULL, "grow", 10, 0, 0, {{NYX_B, 168, 5, false}, {NEATO_A, 70, 5, true}, NOBODY}},
    {1, LEFT, "grow", 28, 0, 0, {{NEXA_B, 62, -14, false}, NOBODY}},
    {1, RIGHT, "grow", 0, 0, 0, {{NYX_B, 180, 5, false}, NOBODY}}};
static const Line L1[] = {
    {0, NYX, "It smells like a skunk's birthday in here."},
    {0, NEATO, "That's the smell of rent."},
    {1, NEXA, "We trim it, we bag it, we sell it. We do not sample it. Nyx."},
    {2, NYX, "I did ONE thing ONE time."}, {0, END, 0}};
// ---------------------------------------------------------------- the first lab
static const Panel P2[] = {
    {0, FULL, "lab", 0, 0, 0, {{NEXA_B, 104, -14, false}, NOBODY}},
    {1, LEFT, "lab", 0, 0, 0, {{NYX_B, 66, 5, true}, NOBODY}},
    {1, RIGHT, "lab", -14, "flamingo", 0, {{NEATO_A, 158, 5, true}, NOBODY}},
    {2, FULL, "lab", 26, "flamingo", 0, {{NEXA_A, 110, -14, false}, NOBODY}}};
static const Line L2[] = {
    {0, NEXA, "Nobody touches anything. Nobody licks anything."},
    {1, NYX, "Why did you look at ME?"},
    {2, NEATO, "Why is there a flamingo?"},
    {3, NEXA, "...Ventilation."}, {0, END, 0}};
static const Scene SC[] = {{P0, L0}, {P1, L1}, {P2, L2}}; static const int NSC = 3;

static uint32_t seen_ = 0; static int cur = -1, li = 0, page = -1; static float lt = 0, T = 0, pt[12] = {0}, closing = 0; static bool shown[12] = {false}; static void (*after)() = 0; static bool autoOn = true; static char cap[96] = "";
bool active() { return cur >= 0; } bool seen(int s) { return seen_ >> s & 1; } void autoStart(bool on) { autoOn = on; }
static const Line &ln() { return SC[cur].l[li]; } static const Panel &pn(int i) { return SC[cur].p[i]; }
static void step() {   // put the current line's frame on the page
    const Line &l = ln(); lt = 0; int p = l.panel; if (pn(p).page != page) { page = pn(p).page; for (int i = 0; i < 12; i++) shown[i] = false; cap[0] = 0; }
    if (!shown[p]) { shown[p] = true; pt[p] = 0; audio::ui(1); if (pn(p).fx & BURST) audio::ui(2); } if (l.who == CAP) snprintf(cap, sizeof cap, "%s", l.text);
}
void play(int s, void (*fn)()) { cur = s; li = 0; page = -1; T = closing = 0; after = fn; seen_ |= 1u << s; step(); plat_log("cutscene %d", s); }
bool once(int s, void (*fn)()) { if (!autoOn || seen(s) || active()) return false; play(s, fn); return true; }
static void finish() { cur = -1; void (*f)() = after; after = 0; if (f) f(); }
void update(const Input &in, float dt) {
    T += dt; lt += dt; for (float &q : pt) q += dt; if (closing > 0) { if ((closing -= dt) <= 0) finish(); return; }
    const Line &l = ln(); bool all = l.who == CAP ? lt > 0.5f : lt * 46 >= (int)strlen(l.text); if (in.pressed & (B_START | B_CIRCLE)) { audio::ui(2); closing = 0.25f; return; }
    if (in.pressed & (B_CROSS | B_TRIANGLE | B_SQUARE | B_R)) { if (!all) { lt = 99; return; } li++; audio::ui(0); if (ln().who == END) { li--; closing = 0.35f; return; } step(); }
}
// ---------------------------------------------------------------- drawing
struct Pix { char name[12]; int w, h; GLuint t; }; static std::vector<Pix> art; static bool artRead = false;
static void readArt() {
    if (artRead) return; artRead = true; long n; uint8_t *d = (uint8_t *)plat_load("pix.bin", &n); if (!d) return; if (n < 8 || memcmp(d, "SFPX", 4)) { ::free(d); return; }
    uint8_t *p = d + 8, *e = d + n; uint32_t k; memcpy(&k, d + 4, 4); std::vector<uint8_t> px(256 * 128 * 4);
    for (uint32_t i = 0; i < k && p + 18 <= e; i++) {
        Pix q; memcpy(q.name, p, 12); q.name[11] = 0; uint16_t v[3]; memcpy(v, p + 12, 6); p += 18; q.w = v[0]; q.h = v[1]; const uint8_t *pal = p, *ix = p + v[2] * 3; if (q.w > 256 || q.h > 128 || ix + q.w * q.h > e) break;
        std::fill(px.begin(), px.end(), 0); for (int y = 0; y < q.h; y++) for (int x = 0; x < q.w; x++) { int c = ix[y * q.w + x]; if (!c || c > v[2]) continue; uint8_t *o = &px[(y * 256 + x) * 4]; memcpy(o, pal + (c - 1) * 3, 3); o[3] = 255; }
        q.t = makeTexture(256, 128, px.data(), false, false); art.push_back(q); p = (uint8_t *)ix + q.w * q.h;
    }
    ::free(d);
}
static const Pix *pix(const char *n) { for (auto &q : art) if (!strcmp(q.name, n)) return &q; return 0; }
static const float U = 4;   // screen pixels to a drawn one
static float F[4][2];       // the frame, corner by corner, in drawn pixels
static void frame(int lay, int dx, int dy) { static const float L[3][4][2] = {{{6, 5}, {234, 5}, {234, 105}, {6, 105}}, {{6, 5}, {131, 5}, {109, 105}, {6, 105}}, {{135, 5}, {234, 5}, {234, 105}, {113, 105}}}; for (int i = 0; i < 4; i++) { F[i][0] = L[lay][i][0] + dx; F[i][1] = L[lay][i][1] + dy; } }
static void flat() { sfSync(); cull::off(); glMatrixMode(GL_PROJECTION); M4 o = m4ortho(0, SCREEN_W, SCREEN_H, 0, -1, 1); glLoadMatrixf(o.m); glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
struct PV { float x, y, u, v; };
static void put(const Pix *q, float x, float y, bool flip, RGB c, uint8_t a) {   // a drawing (or, with none, a flat colour) trimmed to the frame
    PV A[12], B[12]; float w = q ? q->w : 240, h = q ? q->h : 136, u0 = 0, u1 = w / 256.f, v1 = h / 128.f; if (flip) std::swap(u0, u1); int n = 4; A[0] = {x, y, u0, 0}; A[1] = {x + w, y, u1, 0}; A[2] = {x + w, y + h, u1, v1}; A[3] = {x, y + h, u0, v1};
    for (int e = 0; e < 4 && n; e++) { float ax = F[e][0], ay = F[e][1], dx = F[(e + 1) & 3][0] - ax, dy = F[(e + 1) & 3][1] - ay; int m = 0; auto D = [&](const PV &p) { return dx * (p.y - ay) - dy * (p.x - ax); };
        for (int i = 0; i < n; i++) { const PV &p = A[i], &r = A[(i + 1) % n]; float d0 = D(p), d1 = D(r); if (d0 >= 0) B[m++] = p; if ((d0 >= 0) != (d1 >= 0)) { float t = d0 / (d0 - d1); B[m++] = {p.x + (r.x - p.x) * t, p.y + (r.y - p.y) * t, p.u + (r.u - p.u) * t, p.v + (r.v - p.v) * t}; } } n = m; for (int i = 0; i < n; i++) A[i] = B[i]; }
    Vtx v[36]; int k = 0; for (int i = 1; i + 1 < n; i++) for (const PV &p : {A[0], A[i], A[i + 1]}) v[k++] = {p.x * U, p.y * U, 0, p.u, p.v, c.r, c.g, c.b, a}; if (!k) return;
    if (q) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, q->t); } else glDisable(GL_TEXTURE_2D); drawArrays(v, k); glDisable(GL_TEXTURE_2D);
}
static float hop(float t) { return t < 0 ? 0 : t < 0.07f ? -2 : t < 0.14f ? -3 : t < 0.20f ? -1 : 0; }   // whoever starts talking
static void panel(int i, bool now) {
    const Panel &p = pn(i); const Line &l = ln(); float k = clampf(pt[i] / 0.20f, 0, 1), in = 1 - hud::easeOut(k); int sx = (int)(in * (p.lay == LEFT ? -130 : p.lay == RIGHT ? 130 : 0)), sy = (int)(in * (p.lay == FULL ? -16 : 0)); if (p.fx & BURST && pt[i] < 0.5f) { sx += (int)(4 * sinf(pt[i] * 70) * (1 - pt[i] * 2)); sy += (int)(3 * sinf(pt[i] * 53) * (1 - pt[i] * 2)); }
    frame(p.lay, sx, sy); flat(); RGB lit = now ? rgb(255, 255, 255) : rgb(120, 110, 130);
    if (const Pix *q = pix(p.room)) { int drift = std::min(4, (int)(pt[i] / 1.6f)); float x = 6 - p.pan - drift; if (p.lay == FULL) x = std::max(x, 234.f - q->w); put(q, x + sx, 3 + sy, false, lit, 255); }   // the room creeps by, a pixel at a time
    if (p.fx & BURST) { static const char *B[3] = {"burst0", "burst1", "burst2"}; if (const Pix *q = pix(B[(int)(T * 9) % 3])) put(q, 6 + sx, 5 + sy, false, rgb(255, 255, 255), 255); }
    bool here = false; for (int a = 0; a < 4 && p.a[a].pic >= 0; a++) here |= now && l.who == WHO[p.a[a].pic]; bool all = p.fx & (BURST | TITLE);
    for (int pass = 0; pass < 2; pass++) for (int a = 0; a < 4 && p.a[a].pic >= 0; a++) {   // whoever's talking stands in front
        const Cast &c = p.a[a]; bool talks = here && l.who == WHO[c.pic]; if ((talks && !all) != (pass == 1)) continue; const Pix *q = pix(PIC[c.pic]); if (!q) continue;
        float e = 1 - hud::easeOut(clampf((pt[i] - 0.12f - a * 0.05f) / 0.22f, 0, 1)); int x = c.x - q->w / 2 + sx + (int)(e * (p.lay == RIGHT || (p.lay == FULL && c.x > 120) ? 90 : p.lay == FULL && c.x == 120 ? 0 : -90)), y = c.y + sy + (int)(c.x == 120 && p.lay == FULL ? e * 100 : 0) + (int)(talks ? hop(lt) : 0);
        put(q, x, y, c.flip, !now ? rgb(128, 116, 140) : here && !talks && !all ? rgb(150, 136, 160) : rgb(255, 255, 255), 255);
    }
    if (p.front) if (const Pix *q = pix(p.front)) { bool toy = q->w < 100; put(q, (toy ? 172 : 6 - p.pan) + sx, (toy ? 52 : 3) + sy, false, lit, 255); }
    if (p.fx & ALARM) put(0, 0, 0, false, rgb(255, 20, 10), (uint8_t)(46 * (fmodf(T, 0.7f) < 0.35f)));
    if (p.fx & TITLE && pt[i] > 1.0f) if (const Pix *q = pix("title")) { float t = 1 - hud::easeOut(clampf((pt[i] - 1.0f) / 0.18f, 0, 1)); put(q, -4, 60 + (int)(t * 50), false, rgb(255, 255, 255), 255); }
    glDisable(GL_BLEND);
    begin2D(); auto E = [&](int o, int w, RGB c) {   // the border, in the same big pixels: slanted sides climb in steps
        float y0 = F[0][1] - o, y1 = F[2][1] + o; rect2D((F[0][0] - o) * U, y0 * U, (F[1][0] - F[0][0] + 2 * o) * U, w * U, c); rect2D((F[3][0] - o) * U, (y1 - w) * U, (F[2][0] - F[3][0] + 2 * o) * U, w * U, c);
        for (int s = 0; s < 2; s++) { float a = F[s ? 1 : 0][0], b = F[s ? 2 : 3][0]; if (a == b) { rect2D((s ? a + o - w : a - o) * U, y0 * U, w * U, (y1 - y0) * U, c); continue; } for (float y = y0; y < y1; y++) { float x = floorf(a + (b - a) * clampf((y + 0.5f - F[0][1]) / (F[2][1] - F[0][1]), 0, 1)); rect2D((s ? x + o - w : x - o) * U, y * U, w * U, U, c); } } };
    E(2, 1, rgb(0, 0, 0)); E(1, 2, k < 1 ? rgb(255, 255, 255) : now ? rgb(255, 246, 226) : rgb(140, 128, 140)); end2D();
}
static RGB color(int w) { return w <= NEXA ? crew::color(w) : w == RICHIE ? rgb(96, 206, 180) : rgb(214, 206, 214); }
static const char *who(int w) { return w == RICHIE ? "RICHIE" : w == STRANGER ? "THE NEW GIRL" : crew::name(w); }
void draw() {
    if (cur < 0) return; readArt(); begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(10, 7, 12)); end2D(); const Line &l = ln(); int n = 0; for (int i = 0; i < 12 && n < 3; i++) if (shown[i] && i != l.panel) { panel(i, false); n++; } panel(l.panel, true);
    begin2D(); if (cap[0]) { float w = 4 * ceilf((chatWidth(cap, 2.7f) + 28) / 4), a = l.who == CAP ? clampf(lt * 6 - 1, 0, 1) : 1; uint8_t A = (uint8_t)(255 * a); rect2D(36, 360, w + 8, 48, rgb(24, 12, 28), A); rect2D(40, 364, w, 40, hud::CREAM, A); rect2D(40, 400, w, 4, rgb(206, 168, 126), A); chat2D(54, 373, cap, 2.7f, rgb(30, 20, 18), A); }
    if (l.who != CAP) {
        RGB c = color(l.who); const char *nm = who(l.who); float nw = textWidth(nm, 2.7f) + 30; hud::slant2D(36, 428, nw + 8, 30, 8, rgb(0, 0, 0), 255); hud::slant2D(40, 430, nw, 26, 8, c, 255); text2D(57, 434, nm, 2.7f, hud::INK, 255, 0.1f, false);
        char row[3][72]; int nr = chatWrap(l.text, 3.3f, 860, row, 3), left = (int)(lt * 46); for (int i = 0; i < nr; i++) { int k = (int)strlen(row[i]); if (left < k) row[i][std::max(0, left)] = 0; left -= k; if (row[i][0]) chat2D(48, 466 + i * 34, row[i], 3.3f, rgb(255, 255, 255)); if (left <= 0) break; }
    }
    if (l.who == CAP ? lt > 0.5f : lt * 46 >= (int)strlen(l.text)) { float b = 3 * fabsf(sinf(T * 5)); hud::quad2D(912, 506 + b, 932, 506 + b, 922, 520 + b, 922, 520 + b, hud::ORANGE, 255); } hud::drawPrompt(900, 516, "O: SKIP", 1.5f, 150, 2, rgb(150, 140, 136), false);
    float cl = closing > 0 ? 1 - closing / 0.35f : std::max(0.f, 1 - T * 4); if (cl > 0) rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(0, 0, 0), (uint8_t)(255 * clampf(cl, 0, 1))); end2D();
}
static const uint32_t REDRAWN = 1u << 31;   // saves from before the pixel art see the scenes again
void save(ByteW &w) { w.put(seen_ | REDRAWN); } void load(ByteR &r) { uint32_t s = r.get<uint32_t>(); if (r.ok) seen_ = s & REDRAWN ? s & ~REDRAWN : 0; }
void reset() { seen_ = 0; cur = -1; }
bool debug(const char *s) { int a, b = 0; if (sscanf(s, "comic %d %d", &a, &b) >= 1 && a >= 0 && a < NSC) { play(a, 0); for (int i = 0; i < b && SC[a].l[li + 1].who != END; i++) { li++; step(); } lt = 99; T = 1.2f; for (float &q : pt) q = 2; return true; } if (!strcmp(s, "comic stat")) { printf("COMIC on %d seen %u\n", active(), seen_); return true; } if (!strcmp(s, "comics on")) { autoOn = true; return true; } return false; }
}
