#include <cstdlib>
#include <cstdio>
#include "wham.h"
#include "vehicle.h"
#include "shade.h"
#include "citymap.h"
#include "world.h"
#include "town.h"
#include "audio.h"
#include "game.h"
#include <map>
#include <algorithm>
#include <string.h>

static constexpr CarType BASE[NCARTYPES] = {
    {"Feroce",  4.6f, 1.9f, 1.45f, 38, 11, 9.0f, 2.2f, 1.0f},
    {"Cabbie",  4.8f, 1.9f, 1.50f, 36, 10, 9.0f, 2.1f, 1.0f},
    {"Vela GT", 4.4f, 2.0f, 1.15f, 49, 15, 10.f, 2.5f, 0.9f},
    {"Mule",    5.2f, 2.1f, 2.30f, 30,  7, 7.0f, 1.8f, 1.6f},
    {"Cruiser", 4.9f, 1.95f,1.50f, 47, 14, 10.f, 2.4f, 1.1f},
    {"Engine",  9.0f, 2.5f, 3.10f, 28,  6, 6.0f, 1.4f, 3.0f},
    {"Ambulance",5.6f,2.15f,2.50f, 36,  9, 7.5f, 1.9f, 1.7f},
    {"Pico",    3.7f, 1.75f,1.55f, 34, 12, 9.5f, 2.6f, 0.8f},
    {"Bison",   5.4f, 2.05f,1.85f, 37, 10, 8.0f, 2.0f, 1.4f},
    {"Loan Shark",  6.2f, 2.3f, 1.30f, 34, 9,  2.2f, 1.5f, 1.3f},   // speedboat: low grip = it slides on the water
    {"Wavebug", 2.8f, 1.1f, 1.10f, 30, 13, 2.8f, 2.6f, 0.5f},   // jet ski
    {"Cable Car",11.6f,3.2f, 4.85f, 9,  2,  9.0f, 0.0f, 6.0f},  // runs on its rails (cable.cpp), never driven. Tall enough to stand up in: the people are nearly twice life size
    {"Thunderguts", 4.9f, 1.95f, 1.36f, 48, 15.5f, 8.2f, 2.1f, 1.15f},
    {"El Suave", 5.5f, 2.0f, 1.32f, 36, 9.5f, 8.4f, 1.9f, 1.25f},
    {"Crouton", 2.75f, 1.5f, 1.50f, 29, 11, 9.6f, 3.0f, 0.6f},
    {"Toastr", 4.4f, 1.95f, 1.69f, 46, 19, 9.0f, 2.1f, 1.6f},
    {"Daydream", 4.7f, 1.9f, 2.12f, 28, 7,  7.6f, 2.0f, 1.3f},
    {"Ragazza", 4.5f, 2.05f, 1.06f, 64, 21, 11.f, 2.6f, 0.9f},
    {"LeSofa", 5.5f, 2.0f, 1.74f, 43, 12, 8.2f, 2.0f, 1.3f},
    {"Virtue", 4.3f, 1.78f, 1.50f, 33, 8.5f, 9.0f, 2.2f, 0.95f},
    {"Shuttle", 9.4f, 2.5f, 3.2f, 27, 5, 6.0f, 1.4f, 3.0f},
    {"Wayno", 4.5f, 1.92f, 1.62f, 36, 14, 9.6f, 2.3f, 1.1f},
    {"Landlord", 6.4f, 2.2f, 2.85f, 26, 5.5f, 6.6f, 1.6f, 1.9f},
    {"Nobrakes", 1.75f, 0.56f, 1.05f, 17, 9, 9.0f, 3.1f, 0.24f},   // a fixie
    {"Mopey", 1.95f, 0.64f, 1.25f, 27, 10, 9.0f, 2.9f, 0.34f},     // a scooter
    {"Donor 900", 2.05f, 0.66f, 1.12f, 63, 23, 10.f, 2.6f, 0.42f}, // the fast one
    {"Midlife", 2.50f, 0.80f, 1.36f, 47, 14, 8.6f, 2.1f, 0.55f},   // the loud one
    {"Kneecap 250", 2.15f, 0.76f, 1.18f, 41, 17, 8.4f, 2.9f, 0.36f}, // the muddy one
};
static constexpr CarType grown(int t) { return {BASE[t].name, BASE[t].len * carScale(t), BASE[t].wid * carScale(t), BASE[t].hgt * carScale(t), BASE[t].top, BASE[t].accel, BASE[t].grip, BASE[t].steer, BASE[t].mass}; }
const CarType CAR_TYPES[NCARTYPES] = {grown(0), grown(1), grown(2), grown(3), grown(4), grown(5), grown(6), grown(7), grown(8), grown(9), grown(10), grown(11), grown(12), grown(13), grown(14), grown(15), grown(16), grown(17), grown(18), grown(19), grown(20), grown(21), grown(22), grown(23), grown(24), grown(25), grown(26), grown(27)};
bool carTall(int t) { return BASE[t].hgt > 1.7f && t != CAR_BISON && t != CAR_SOFA; }
static const RGB PALETTE[] = {rgb(214,46,44), rgb(32,92,200), rgb(240,240,236), rgb(44,44,56), rgb(34,150,92),
                              rgb(242,138,32), rgb(104,114,136), rgb(170,52,164), rgb(38,180,198), rgb(246,208,122)};

RGB carColor(const Car &c) {
    if (c.wrecked) return rgb(48, 42, 42);
    if (c.type == CAR_CABBIE) return rgb(242, 196, 36);
    if (c.type == CAR_CRUISER) return rgb(235, 235, 235);
    if (c.cop && c.type == CAR_MULE) return c.unit == 3 ? rgb(84, 96, 58) : rgb(28, 30, 36);   // army olive / NOOSE black
    if (c.type == CAR_ENGINE) return c.color == 11 ? rgb(146, 110, 62) : rgb(205, 35, 30);   // 11: the other kind of tanker
    if (c.type == CAR_AMBULANCE) return rgb(240, 240, 236);
    if (c.type == CAR_SOFA && c.color != 10) { static const RGB CANDY[10] = {rgb(214, 24, 44), rgb(28, 74, 214), rgb(122, 40, 196), rgb(20, 146, 84), rgb(244, 112, 20), rgb(226, 166, 30), rgb(232, 52, 138), rgb(16, 158, 176), rgb(128, 190, 32), rgb(112, 50, 28)}; return CANDY[c.color % 10]; }
    if (c.color == 10) return rgb(255, 198, 40);   // four gallons of the real thing
    if (c.type == CAR_VIRTUE) { static const RGB MILD[5] = {rgb(176, 196, 206), rgb(150, 176, 150), rgb(214, 210, 198), rgb(120, 150, 178), rgb(168, 84, 78)}; return MILD[c.color % 5]; }
    if (c.type == CAR_WAYNO) return rgb(246, 248, 250); if (c.type == CAR_LANDLORD) { static const RGB OLD[4] = {rgb(206, 176, 128), rgb(120, 146, 132), rgb(190, 112, 82), rgb(150, 150, 158)}; return OLD[c.color % 4]; }
    if (c.type == CAR_SHUTTLE) { static const RGB CO[5] = {rgb(40, 130, 230), rgb(230, 60, 90), rgb(120, 70, 220), rgb(30, 170, 120), rgb(244, 140, 30)}; return CO[c.color % 5]; }
    return PALETTE[c.color % 10];
}
// ---------------------------------------------------------------- shaped bodies
// A car body is lofted through cross-sections from tail to nose. Each section: a sill, a flank that bows out to the shoulder,
// a rounded shoulder and a crowned deck. Colour comes from the way each facet leans, with a darker skirt and a bright shoulder line.
struct Sect { float z, w, y0, sh, deck; };   // half width, sill height, shoulder height, centre-line height
static bool s_plain = false;                  // building the ink outline: shapes only, no trim
static float carLight(V3 n) {                 // stronger contrast than the city: tops glow, sides fall away, so a car reads from above
    n = norm(n); V3 l = norm(V3{0.42f, 1.f, 0.38f}); float d = dot(n, l);
    return 0.50f + 0.66f * std::max(0.f, d) + 0.10f * std::max(0.f, -d);
}
static RGB lit(RGB c, float k) {              // past full brightness it goes towards white, like a highlight on paint
    if (k <= 1) return shade(c, k); return mix(c, rgb(255, 255, 255), std::min(0.55f, (k - 1) * 1.9f));
}
static void face(MeshBuilder &m, V3 a, V3 b, V3 c, V3 d, RGB col, float ka = 1, float kb = 1, float kc = 1, float kd = 1) {   // a,b,c,d counter-clockwise from outside
    float L = carLight(cross(b - a, d - a)); V3 p[4] = {a, b, c, d}; float k[4] = {ka, kb, kc, kd}; Vtx v[4];
    for (int i = 0; i < 4; i++) { RGB q = lit(col, L * k[i]); v[i] = {p[i].x, p[i].y, p[i].z, 0, 0, q.r, q.g, q.b, 255}; }
    m.v.push_back(v[0]); m.v.push_back(v[1]); m.v.push_back(v[2]); m.v.push_back(v[0]); m.v.push_back(v[2]); m.v.push_back(v[3]);
}
static void flat(MeshBuilder &m, V3 a, V3 b, V3 c, V3 d, RGB q) { m.quad(a, b, c, d, q); }
enum { SP = 5 };
static void ring(const Sect &s, V3 *o) {      // right-hand half, sill to centre line
    o[0] = {s.w * 0.90f, s.y0, s.z}; o[1] = {s.w, s.y0 + (s.sh - s.y0) * 0.42f, s.z}; o[2] = {s.w * 0.985f, s.sh - 0.07f, s.z};
    o[3] = {s.w * 0.86f, s.sh + (s.deck - s.sh) * 0.55f, s.z}; o[4] = {0, s.deck, s.z};
}
static void loft(MeshBuilder &m, const Sect *S, int n, RGB col) {
    static const float K[SP] = {0.66f, 0.92f, 1.10f, 1.02f, 1.0f};
    V3 a[SP], b[SP]; auto X = [](V3 v) { return V3{-v.x, v.y, v.z}; };
    for (int i = 0; i + 1 < n; i++) {
        ring(S[i], a); ring(S[i + 1], b);
        for (int k = 0; k + 1 < SP; k++) {
            face(m, b[k], a[k], a[k + 1], b[k + 1], col, K[k], K[k], K[k + 1], K[k + 1]);
            face(m, X(a[k]), X(b[k]), X(b[k + 1]), X(a[k + 1]), col, K[k], K[k], K[k + 1], K[k + 1]);
        }
    }
    for (int e = 0; e < 2; e++) {   // tail and nose caps
        ring(S[e ? n - 1 : 0], a);
        for (int k = 0; k + 1 < SP; k++) { if (e) face(m, X(a[k]), a[k], a[k + 1], X(a[k + 1]), col, K[k], K[k], 0.95f, 0.95f); else face(m, a[k], X(a[k]), X(a[k + 1]), a[k + 1], col, K[k], K[k], 0.95f, 0.95f); }
    }
}
struct Cab { float wb, wt, yb, yt, mid, t1, b1, b0, t0; }; static Cab s_cab = {}, CAB[NCARTYPES] = {};   // where each kind of car keeps its side windows
struct Pane { float wb = 0, wt = 0, yb = 0, yt = 0, zb = 0, zt = 0; }; struct Panes { Pane fr, re, sd; }; static Panes s_pane, PANES[NCARTYPES];   // the glass you can see people through: half widths, heights and where along the car, bottom and top. sd: half widths are where the sides are, z the middle of the front window
// the cabin: glass all round, leaning in; painted roof and pillars. b0..b1 = base, t0..t1 = roof (z)
static void cabin(MeshBuilder &m, float wb, float wt, float yb, float yt, float b0, float t0, float t1, float b1, RGB col, float mid, bool solidRear = false) {
    s_cab = {wb, wt, yb, yt, mid, t1, b1, solidRear ? 1.f : b0, t0}; s_pane.fr = {wb, wt, yb, yt, b1, t1}; if (!solidRear) s_pane.re = {wb, wt, yb, yt, b0, t0}; { const float z = (mid + b1) / 2 - 0.10f; s_pane.sd = {wb, wt, yb, yt, z, z - 0.10f}; }
    RGB g = rgb(44, 58, 86), gh = rgb(118, 148, 190); auto X = [](V3 v) { return V3{-v.x, v.y, v.z}; };
    V3 A = {wb, yb, b1}, B = {wb, yb, b0}, C = {wt, yt, t0}, D = {wt, yt, t1};
    if (s_plain) { face(m, A, B, C, D, g); face(m, X(B), X(A), X(D), X(C), g); face(m, X(A), A, D, X(D), g); face(m, B, X(B), X(C), C, g); face(m, X(D), D, C, X(C), col); return; }
    auto G = [&](V3 a, V3 b, V3 c, V3 d) {   // sky in the glass: dark at the bottom, bright near the roof
        Vtx v[4]; V3 p[4] = {a, b, c, d}; RGB k[4] = {g, g, gh, gh}; for (int i = 0; i < 4; i++) v[i] = {p[i].x, p[i].y, p[i].z, 0, 0, k[i].r, k[i].g, k[i].b, 255};
        m.v.push_back(v[0]); m.v.push_back(v[1]); m.v.push_back(v[2]); m.v.push_back(v[0]); m.v.push_back(v[2]); m.v.push_back(v[3]);
    };
    G(X(A), A, D, X(D)); if (solidRear) face(m, B, X(B), X(C), C, col); else G(B, X(B), X(C), C); G(A, B, C, D); G(X(B), X(A), X(D), X(C));
    // roof: a crowned slab that overhangs the glass a touch
    float o = 0.03f; V3 c0 = {0, yt + 0.055f, t0 - o}, c1 = {0, yt + 0.055f, t1 + o}, r0 = {wt + o, yt, t0 - o}, r1 = {wt + o, yt, t1 + o};
    face(m, c1, r1, r0, c0, col, 1.05f, 0.95f, 0.92f, 1.0f); face(m, X(r1), c1, c0, X(r0), col, 0.95f, 1.05f, 1.0f, 0.92f);
    face(m, X(r1), r1, c1, c1, col); face(m, r0, X(r0), c0, c0, col);
    // pillars, just proud of the glass
    auto pillar = [&](float zb, float zt, float w) {
        for (int sd = -1; sd <= 1; sd += 2) { float e = 0.012f; V3 p0 = {sd * (wb + e), yb, zb - w}, p1 = {sd * (wb + e), yb, zb + w}, p2 = {sd * (wt + e), yt + 0.005f, zt + w * 0.8f}, p3 = {sd * (wt + e), yt + 0.005f, zt - w * 0.8f}; if (sd > 0) face(m, p1, p0, p3, p2, col, 0.85f, 0.85f, 1, 1); else face(m, p0, p1, p2, p3, col, 0.85f, 0.85f, 1, 1); } };
    pillar(b1 - 0.05f, t1 - 0.02f, 0.05f); pillar(b0 + 0.09f, t0 + 0.06f, 0.10f); pillar(mid, (t0 + t1) / 2 + (mid - (b0 + b1) / 2) * 0.6f, 0.045f);
    // a streak of reflection across the windscreen
    auto W = [&](float u, float v) { V3 p = X(A) * (1 - v) + X(D) * v, q = A * (1 - v) + D * v; V3 r = p * (1 - u) + q * u; r.z += 0.012f; r.y += 0.006f; return r; };
    flat(m, W(0.14f, 0.12f), W(0.27f, 0.12f), W(0.40f, 0.92f), W(0.27f, 0.92f), rgb(160, 186, 220)); flat(m, W(0.31f, 0.12f), W(0.35f, 0.12f), W(0.48f, 0.92f), W(0.44f, 0.92f), rgb(140, 168, 206));
}
// wheel arches: a dark half-round cut-out with a painted lip over it
static void arches(MeshBuilder &m, float w, float wz, float r, RGB col) {
    if (s_plain) return;
    for (int sd = -1; sd <= 1; sd += 2) for (int e = -1; e <= 1; e += 2) {
        float x = sd * (w + 0.012f), x2 = sd * (w + 0.045f), cz = e * wz, y = r; const int N = 5; float R = r * 1.24f, Q = r * 1.42f;
        for (int i = 0; i < N; i++) {
            float a = -0.12f + (PI + 0.24f) * i / N, b = -0.12f + (PI + 0.24f) * (i + 1) / N;
            V3 c = {x, y, cz}, p = {x, y + sinf(a) * R, cz + cosf(a) * R}, q = {x, y + sinf(b) * R, cz + cosf(b) * R};
            if (sd > 0) m.tri(c, q, p, rgb(16, 15, 20)); else m.tri(c, p, q, rgb(16, 15, 20));
            V3 p2 = {x2, p.y, p.z}, q2 = {x2, q.y, q.z}, p3 = {x, y + sinf(a) * Q, cz + cosf(a) * Q}, q3 = {x, y + sinf(b) * Q, cz + cosf(b) * Q};
            RGB k = lit(col, 0.72f + 0.42f * std::max(0.f, sinf((a + b) / 2)));
            if (sd > 0) m.quad(p2, q2, q3, p3, k); else m.quad(q2, p2, p3, q3, k);
        }
    }
}
// a thin line drawn on the deck (panel gaps, stripes): follows the body's height at two z's
static void seam(MeshBuilder &m, float x0, float z0, float y0, float x1, float z1, float y1, float w, RGB c) {
    if (s_plain) return; float dx = x1 - x0, dz = z1 - z0, l = sqrtf(dx * dx + dz * dz) + 1e-4f, nx = -dz / l * w / 2, nz = dx / l * w / 2, up = 0.012f;
    V3 a = {x0 + nx, y0 + up, z0 + nz}, b = {x0 - nx, y0 + up, z0 - nz}, c2 = {x1 - nx, y1 + up, z1 - nz}, d = {x1 + nx, y1 + up, z1 + nz}; m.quad(a, b, c2, d, c); m.quad(d, c2, b, a, c);
}
static float deckAt(const Sect *S, int n, float z, float fx) {   // body height at z, fx = 0 centre .. 1 shoulder
    for (int i = 0; i + 1 < n; i++) if (z <= S[i + 1].z || i + 2 == n) { float t = clampf((z - S[i].z) / (S[i + 1].z - S[i].z), 0, 1); float d = lerpf(S[i].deck, S[i + 1].deck, t), s = lerpf(S[i].sh, S[i + 1].sh, t); return lerpf(d, s + (d - s) * 0.55f, clampf(fx / 0.86f, 0, 1)); }
    return 1;
}
// saloons, coupes, hatches: everything that isn't a van or a truck
static void buildCar(MeshBuilder &m, int type, RGB body) {
    const CarType &t = BASE[type]; float L = t.len / 2, W = t.wid / 2, H = t.hgt; RGB ink = rgb(22, 18, 28), line = shade(body, 0.52f), chrome = rgb(214, 216, 224);
    float wr = type == CAR_PICO ? 0.33f : 0.38f, wz = L * 0.68f;
    Sect sedan[] = {{-L, W * 0.84f, 0.34f, 0.80f, 0.86f}, {-L + 0.22f, W * 0.96f, 0.27f, 0.90f, 0.97f}, {-L * 0.52f, W, 0.24f, 0.93f, 1.02f}, {0, W, 0.24f, 0.92f, 1.02f}, {L * 0.36f, W, 0.24f, 0.90f, 1.00f}, {L * 0.80f, W * 0.97f, 0.27f, 0.79f, 0.88f}, {L, W * 0.82f, 0.32f, 0.62f, 0.70f}};
    Sect coupe[] = {{-L, W * 0.86f, 0.32f, 0.78f, 0.84f}, {-L + 0.25f, W * 0.98f, 0.24f, 0.87f, 0.93f}, {-L * 0.52f, W * 1.02f, 0.20f, 0.90f, 0.95f}, {-L * 0.05f, W * 0.97f, 0.20f, 0.80f, 0.88f}, {L * 0.36f, W * 0.99f, 0.20f, 0.79f, 0.84f}, {L * 0.74f, W, 0.21f, 0.68f, 0.70f}, {L, W * 0.76f, 0.24f, 0.42f, 0.48f}};
    Sect hatch[] = {{-L, W * 0.88f, 0.32f, 0.84f, 0.90f}, {-L + 0.14f, W * 0.97f, 0.27f, 0.95f, 1.02f}, {-L * 0.5f, W, 0.24f, 0.96f, 1.05f}, {L * 0.1f, W, 0.24f, 0.95f, 1.04f}, {L * 0.5f, W * 0.99f, 0.25f, 0.92f, 1.00f}, {L * 0.84f, W * 0.94f, 0.28f, 0.80f, 0.88f}, {L, W * 0.80f, 0.32f, 0.62f, 0.70f}};
    bool vela = type == CAR_VELA, pico = type == CAR_PICO, cab = type == CAR_CABBIE, cop = type == CAR_CRUISER; const Sect *S = vela ? coupe : pico ? hatch : sedan; const int n = 7;
    RGB black = rgb(34, 34, 42);
    if (cop) {   // black and white: black ends, white doors
        loft(m, S, 3, black); loft(m, S + 2, 3, body); loft(m, S + 4, 3, black);
    } else loft(m, S, n, body);
    float wb = W * 0.86f, wt = W * 0.66f, yt = H - 0.06f, b0, t0, t1, b1, yb;
    if (vela) { b0 = -L * 0.50f; t0 = -L * 0.16f; t1 = L * 0.10f; b1 = L * 0.42f; yb = 0.84f; wt = W * 0.60f; }
    else if (pico) { b0 = -L * 0.94f; t0 = -L * 0.72f; t1 = L * 0.12f; b1 = L * 0.44f; yb = 0.98f; wt = W * 0.72f; }
    else if (type == CAR_FEROCE) { b0 = -L * 0.56f; t0 = -L * 0.26f; t1 = L * 0.06f; b1 = L * 0.36f; yb = 0.94f; }
    else { b0 = -L * 0.56f; t0 = -L * 0.36f; t1 = L * 0.10f; b1 = L * 0.36f; yb = 0.94f; wt = W * 0.70f; }
    float mid = (b0 + b1) / 2 + 0.05f; cabin(m, wb, wt, yb, yt, b0, t0, t1, b1, body, mid);
    arches(m, W * 0.99f, wz, wr, cop ? black : body);
    if (s_plain) { if (vela) m.box(-W * 0.9f, 1.10f, -L, W * 0.9f, 1.15f, -L + 0.36f, ink); if (cop) m.box(-W * 0.66f, H, -0.17f, W * 0.66f, H + 0.2f, 0.17f, ink); if (cab) m.box(-0.42f, H, -0.16f, 0.42f, H + 0.3f, 0.16f, ink); return; }
    auto Y = [&](float z, float f) { return deckAt(S, n, z, f); };
    RGB seamC = cop ? rgb(12, 12, 16) : line;
    // panel gaps you can see from above: bonnet edges, boot lid, doors
    float hz0 = b1 + 0.10f, hz1 = L * 0.86f, hx = W * 0.70f;
    for (int sd = -1; sd <= 1; sd += 2) { seam(m, sd * hx, hz0, Y(hz0, 0.7f), sd * hx * 0.88f, hz1, Y(hz1, 0.62f), 0.03f, seamC); if (!pico) seam(m, sd * hx, -L + 0.30f, Y(-L + 0.30f, 0.7f), sd * hx, b0 - 0.05f, Y(b0 - 0.05f, 0.7f), 0.03f, seamC); }
    seam(m, -hx * 0.88f, hz1, Y(hz1, 0.35f), hx * 0.88f, hz1, Y(hz1, 0.35f), 0.03f, seamC);
    if (!pico) seam(m, -hx, -L + 0.30f, Y(-L + 0.3f, 0.4f), hx, -L + 0.30f, Y(-L + 0.3f, 0.4f), 0.03f, seamC);
    for (int sd = -1; sd <= 1; sd += 2) {   // bonnet creases catch the light
        if (!vela) seam(m, sd * W * 0.36f, hz0 + 0.05f, Y(hz0, 0.36f), sd * W * 0.26f, hz1 - 0.08f, Y(hz1 - 0.08f, 0.26f), 0.045f, lit(cop ? black : body, 1.22f));
        float x = sd * (W + 0.004f);         // doors, handles, side strip
        auto side = [&](float z0, float y0, float z1, float y1, RGB c) { V3 a = {x, y0, z0}, b = {x, y0, z1}, d = {x, y1, z1}, e = {x, y1, z0}; if (sd > 0) m.quad(b, a, e, d, c); else m.quad(a, b, d, e, c); };
        side(mid - 0.015f, 0.34f, mid + 0.015f, 0.88f, line); side(b1 - 0.06f, 0.34f, b1 - 0.03f, 0.86f, line); if (!vela && type != CAR_FEROCE) side(b0 + 0.22f, 0.5f, b0 + 0.25f, 0.86f, line);
        side(mid - 0.30f, 0.72f, mid - 0.10f, 0.765f, chrome); if (!vela && type != CAR_FEROCE) side(b0 + 0.30f, 0.72f, b0 + 0.50f, 0.765f, chrome);
        if (!vela) side(-L * 0.45f, 0.46f, L * 0.45f, 0.51f, cab ? ink : shade(body, 0.6f));
        m.box(sd > 0 ? wb : -wb - 0.17f, yb + 0.02f, b1 - 0.22f, sd > 0 ? wb + 0.17f : -wb, yb + 0.14f, b1 - 0.08f, cop ? black : body);   // mirrors
    }
    // wipers in the scuttle, then the face of the car
    seam(m, -wb * 0.8f, b1 + 0.03f, yb + 0.05f, wb * 0.8f, b1 + 0.03f, yb + 0.05f, 0.07f, ink);
    float ny = S[n - 1].deck, nw = S[n - 1].w; RGB lampIn = rgb(255, 252, 226), tail = rgb(226, 26, 34);
    if (vela) {
        for (int sd = -1; sd <= 1; sd += 2) { float z = L * 0.86f; seam(m, sd * W * 0.40f, z - 0.02f, Y(z, 0.4f), sd * W * 0.74f, z - 0.22f, Y(z - 0.22f, 0.74f), 0.13f, lampIn); seam(m, sd * W * 0.30f, L * 0.44f, Y(L * 0.44f, 0.3f), sd * W * 0.44f, L * 0.62f, Y(L * 0.62f, 0.44f), 0.10f, ink); }
        m.box(-nw * 0.8f, 0.24f, L - 0.05f, nw * 0.8f, 0.38f, L + 0.03f, ink); m.box(-W * 0.92f, 0.16f, L - 0.12f, W * 0.92f, 0.22f, L + 0.08f, ink);
        for (int sd = -1; sd <= 1; sd += 2) { m.box(sd * W * 0.55f - 0.04f, 0.92f, -L + 0.12f, sd * W * 0.55f + 0.04f, 1.10f, -L + 0.24f, ink); m.box(sd * 0.32f - 0.08f, 0.24f, -L - 0.07f, sd * 0.32f + 0.08f, 0.36f, -L + 0.05f, chrome); }
        m.box(-W * 0.9f, 1.10f, -L, W * 0.9f, 1.15f, -L + 0.36f, body);
        for (int k = 0; k < 2; k++) for (int i = 1; i < n - 1; i++) { float x = k ? 0.13f : -0.13f; if (S[i].z < b0 - 0.02f || S[i].z > b1) { float z0 = S[i].z, z1 = std::min(S[i + 1].z, z0 < 0 ? b0 : 9.f); seam(m, x, z0, Y(z0, 0.13f), x, z1, Y(z1, 0.13f), 0.17f, rgb(250, 250, 250)); } }
        for (int k = 0; k < 2; k++) { float x = k ? 0.13f : -0.13f; seam(m, x, t0, yt + 0.045f, x, t1, yt + 0.045f, 0.17f, rgb(250, 250, 250)); }
        for (int i = 0; i < 3; i++) seam(m, -W * 0.42f, b0 - 0.10f - i * 0.13f, Y(b0 - 0.1f, 0.2f) + 0.01f, W * 0.42f, b0 - 0.10f - i * 0.13f, Y(b0 - 0.1f, 0.2f) + 0.01f, 0.05f, ink);   // engine louvres
    } else {
        for (int sd = -1; sd <= 1; sd += 2) {
            float x0 = sd * nw * 0.52f, x1 = sd * nw * 1.0f; m.box(std::min(x0, x1), 0.46f, L - 0.08f, std::max(x0, x1), 0.62f, L + 0.025f, lampIn);            // headlamps, lit from above too
            m.box(std::min(x1, x1 + sd * 0.09f), 0.47f, L - 0.24f, std::max(x1, x1 + sd * 0.09f), 0.60f, L - 0.06f, rgb(255, 164, 50));                       // corner indicators
        }
        m.box(-nw * 0.46f, 0.42f, L - 0.04f, nw * 0.46f, 0.60f, L + 0.02f, ink); if (!pico) for (int i = 0; i < 2; i++) m.box(-nw * 0.44f, 0.46f + i * 0.07f, L + 0.02f, nw * 0.44f, 0.485f + i * 0.07f, L + 0.03f, chrome);
        m.box(-nw * 1.06f, 0.24f, L - 0.12f, nw * 1.06f, 0.40f, L + 0.10f, cab || type == CAR_FEROCE ? chrome : rgb(58, 56, 66)); (void)ny;
    }
    float tw = S[0].w, ty = S[0].sh;
    for (int sd = -1; sd <= 1; sd += 2) { float x0 = sd * tw * 0.50f, x1 = sd * tw * 1.02f; m.box(std::min(x0, x1), ty - 0.24f, -L - 0.025f, std::max(x0, x1), ty - 0.06f, -L + 0.12f, tail); }
    if (type == CAR_FEROCE) m.box(-tw * 0.5f, ty - 0.18f, -L - 0.02f, tw * 0.5f, ty - 0.12f, -L + 0.03f, shade(tail, 0.6f));
    if (!vela) m.box(-tw * 1.03f, 0.26f, -L - 0.10f, tw * 1.03f, 0.42f, -L + 0.12f, cab || type == CAR_FEROCE ? chrome : rgb(58, 56, 66));
    m.box(-0.26f, 0.46f, -L - 0.02f, 0.26f, 0.60f, -L + 0.03f, rgb(244, 242, 230)); m.box(-0.24f, 0.27f, L + 0.10f, 0.24f, 0.38f, L + 0.115f, rgb(244, 242, 230));
    // the bits you only notice when they're missing: pipes, an aerial, a lip on the boot, something on the bonnet
    if (!vela) { m.box(tw * 0.42f, 0.20f, -L - 0.15f, tw * 0.60f, 0.29f, -L + 0.10f, chrome); if (type == CAR_FEROCE) m.box(-tw * 0.60f, 0.20f, -L - 0.15f, -tw * 0.42f, 0.29f, -L + 0.10f, chrome); }
    if (type == CAR_FEROCE) {   // two stripes, nose to tail, and a ducktail
        const RGB st = (int)body.r + body.g + body.b > 560 ? rgb(40, 40, 48) : rgb(246, 242, 230); for (int k = -1; k <= 1; k += 2) { const float x = k * 0.40f; float z0 = b1 + 0.12f; for (int i = 0; i < 4; i++) { const float z1 = lerpf(b1 + 0.12f, L * 0.90f, (i + 1) / 4.f); seam(m, x, z0, Y(z0, 0.42f), x, z1, Y(z1, 0.42f), 0.12f, st); z0 = z1; } seam(m, x, t0, yt + 0.040f, x, t1, yt + 0.040f, 0.12f, st); seam(m, x, -L + 0.14f, Y(-L + 0.14f, 0.42f), x, b0 - 0.06f, Y(b0 - 0.06f, 0.42f), 0.12f, st); }
        m.box(-tw * 0.96f, ty + 0.03f, -L - 0.02f, tw * 0.96f, ty + 0.11f, -L + 0.16f, body);
    }
    if (type == CAR_PICO) { m.box(-tw * 0.80f, yt - 0.02f, t0 - 0.14f, tw * 0.80f, yt + 0.05f, t0 + 0.02f, body); seam(m, -wt * 0.5f, t0 + 0.30f, yt + 0.058f, wt * 0.5f, t0 + 0.30f, yt + 0.058f, 0.34f, rgb(58, 74, 104)); }   // a lip over the back window, a sunroof
    if (cop) {   // a lamp on the pillar, whip aerials, a gold star on each door
        m.box(wb + 0.02f, yb + 0.16f, b1 - 0.02f, wb + 0.20f, yb + 0.32f, b1 + 0.12f, chrome); for (int k = -1; k <= 1; k += 2) m.box(k * W * 0.5f - 0.012f, ty + 0.05f, -L + 0.34f, k * W * 0.5f + 0.012f, ty + 0.95f, -L + 0.364f, ink);
        for (int sd = -1; sd <= 1; sd += 2) { const float x = sd * (W + 0.010f), cy = 0.62f, cz = (mid + b1) / 2 - 0.02f; V3 c0 = {x, cy, cz}; for (int k = 0; k < 10; k++) { auto pt = [&](int j) { const float r = j & 1 ? 0.065f : 0.155f, q = j * PI / 5; return V3{x, cy + cosf(q) * r, cz + sinf(q) * r}; }; if (sd > 0) m.tri(c0, pt(k + 1), pt(k), rgb(236, 186, 60)); else m.tri(c0, pt(k), pt(k + 1), rgb(236, 186, 60)); } }
    }
    if (type == CAR_FEROCE) { m.box(-0.30f, Y(L * 0.55f, 0.1f) - 0.02f, L * 0.46f, 0.30f, Y(L * 0.50f, 0.1f) + 0.06f, L * 0.62f, body); m.box(-0.24f, Y(L * 0.60f, 0.1f), L * 0.62f, 0.24f, Y(L * 0.60f, 0.1f) + 0.05f, L * 0.63f, ink); }   // bonnet scoop
    if (pico) for (int sd = -1; sd <= 1; sd += 2) m.box(sd * wt * 0.82f - 0.03f, yt + 0.03f, t0 + 0.1f, sd * wt * 0.82f + 0.03f, yt + 0.09f, t1 - 0.1f, ink);   // roof rails
    if (cab) {
        m.box(-0.42f, H, -0.16f, 0.42f, H + 0.28f, 0.16f, rgb(255, 250, 235)); m.box(-0.425f, H + 0.09f, -0.165f, 0.425f, H + 0.19f, 0.165f, ink);
        for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i < 14; i++) for (int k = 0; k < 2; k++) if ((i + k) % 2) { float x = sd * (W + 0.008f), z0 = -L * 0.46f + i * L * 0.0657f, z1 = z0 + L * 0.0657f, y0 = 0.53f + k * 0.07f; V3 a = {x, y0, z0}, b = {x, y0, z1}, d = {x, y0 + 0.07f, z1}, e = {x, y0 + 0.07f, z0}; if (sd > 0) m.quad(b, a, e, d, ink); else m.quad(a, b, d, e, ink); }   // checkers
    }
    if (cop) {
        m.box(-W * 0.66f, H, -0.17f, W * 0.66f, H + 0.06f, 0.17f, ink); m.box(-W * 0.64f, H + 0.06f, -0.15f, -0.12f, H + 0.21f, 0.15f, rgb(255, 40, 44)); m.box(0.12f, H + 0.06f, -0.15f, W * 0.64f, H + 0.21f, 0.15f, rgb(48, 104, 255)); m.box(-0.12f, H + 0.06f, -0.13f, 0.12f, H + 0.17f, 0.13f, chrome);
        m.box(-nw * 0.8f, 0.30f, L + 0.09f, nw * 0.8f, 0.74f, L + 0.17f, rgb(26, 26, 32)); for (int sd = -1; sd <= 1; sd += 2) seam(m, sd * 0.10f, t0 + 0.08f, yt + 0.052f, sd * 0.10f, t0 + 0.46f, yt + 0.052f, 0.07f, black);   // push bar, roof number
    }
}
// vans, pickups: a rounded cab with a box or a bed behind it
static void buildTruck(MeshBuilder &m, int type, RGB body) {
    const CarType &t = BASE[type]; float L = t.len / 2, W = t.wid / 2, H = t.hgt; RGB ink = rgb(22, 18, 28), line = shade(body, 0.55f), chrome = rgb(214, 216, 224), lampIn = rgb(255, 252, 226), tail = rgb(226, 26, 34);
    bool pick = type == CAR_BISON, amb = type == CAR_AMBULANCE; float wr = pick ? 0.45f : 0.38f, wz = L * 0.68f;
    if (pick) {
        float cz = -0.45f; Sect f[] = {{cz, W, 0.40f, 1.02f, 1.10f}, {L * 0.30f, W, 0.40f, 1.03f, 1.12f}, {L * 0.42f, W, 0.40f, 1.03f, 1.12f}, {L * 0.90f, W * 0.98f, 0.42f, 0.98f, 1.05f}, {L, W * 0.88f, 0.44f, 0.86f, 0.92f}}; loft(m, f, 5, body);
        cabin(m, W * 0.88f, W * 0.72f, 1.06f, H - 0.06f, cz + 0.06f, cz + 0.22f, L * 0.18f, L * 0.42f, body, cz + 0.62f);
        m.box(-W, 0.42f, -L, W, 0.62f, cz, s_plain ? ink : shade(body, 0.7f)); m.box(-W * 0.99f, 0.60f, -L, -W * 0.88f, 1.06f, cz, body); m.box(W * 0.88f, 0.60f, -L, W * 0.99f, 1.06f, cz, body); m.box(-W * 0.99f, 0.60f, -L, W * 0.99f, 1.06f, -L + 0.09f, body);
        arches(m, W, wz, wr, body); if (s_plain) return;
        m.box(-W * 0.84f, 0.62f, cz - 0.52f, W * 0.84f, 1.02f, cz - 0.14f, rgb(150, 154, 166)); m.box(-W * 0.86f, 0.98f, cz - 0.54f, W * 0.86f, 1.05f, cz - 0.12f, rgb(196, 200, 210)); m.box(-0.05f, 0.90f, cz - 0.555f, 0.05f, 1.0f, cz - 0.53f, ink);   // the toolbox every one of these has and nobody has ever opened
        for (int sd = -1; sd <= 1; sd += 2) m.box(sd * W * 0.80f - 0.15f, 0.12f, -wz - wr * 1.5f, sd * W * 0.80f + 0.15f, 0.46f, -wz - wr * 1.42f, ink);   // mud flaps
        for (int i = 0; i < 7; i++) seam(m, -W * 0.8f + i * W * 0.267f, -L + 0.14f, 0.62f, -W * 0.8f + i * W * 0.267f, cz - 0.05f, 0.62f, 0.05f, rgb(40, 38, 46));   // ribbed bed
        for (int sd = -1; sd <= 1; sd += 2) { m.box(sd * W * 0.6f - 0.04f, 1.0f, cz - 0.10f, sd * W * 0.6f + 0.04f, H + 0.02f, cz - 0.02f, ink); float x0 = sd * W * 0.52f, x1 = sd * W * 0.86f; m.box(std::min(x0, x1), 0.68f, L - 0.06f, std::max(x0, x1), 0.86f, L + 0.03f, lampIn); m.box(sd > 0 ? W * 0.86f : -W, 0.66f, -L - 0.03f, sd > 0 ? W : -W * 0.86f, 1.0f, -L + 0.05f, tail);
            m.box(sd > 0 ? W * 0.9f : -W - 0.12f, 1.08f, L * 0.24f, sd > 0 ? W + 0.12f : -W * 0.9f, 1.26f, L * 0.30f, ink); seam(m, sd * W * 0.62f, L * 0.46f, 1.075f, sd * W * 0.58f, L * 0.88f, 1.02f, 0.03f, line); seam(m, sd * W * 0.3f, L * 0.48f, 1.095f, sd * W * 0.26f, L * 0.86f, 1.05f, 0.05f, lit(body, 1.22f)); }
        m.box(-W * 0.66f, H, cz - 0.10f, W * 0.66f, H + 0.06f, cz - 0.02f, ink); for (int i = 0; i < 3; i++) m.box(-0.40f + i * 0.32f, H + 0.06f, cz - 0.11f, -0.24f + i * 0.32f, H + 0.18f, cz - 0.01f, rgb(255, 214, 120));   // roll bar lamps
        m.box(-W * 0.5f, 0.56f, L - 0.03f, W * 0.5f, 0.86f, L + 0.03f, ink); for (int i = 0; i < 3; i++) m.box(-W * 0.48f, 0.61f + i * 0.08f, L + 0.03f, W * 0.48f, 0.64f + i * 0.08f, L + 0.04f, chrome);
        m.box(-W * 0.95f, 0.38f, L - 0.08f, W * 0.95f, 0.54f, L + 0.12f, chrome); m.box(-W * 0.95f, 0.38f, -L - 0.10f, W * 0.95f, 0.52f, -L + 0.04f, chrome); m.box(-0.26f, 0.7f, -L - 0.02f, 0.26f, 0.84f, -L, rgb(244, 242, 230));
        return;
    }
    // the box, with bevelled top edges
    float bz = L - 1.55f, e = 0.16f; auto X = [](V3 v) { return V3{-v.x, v.y, v.z}; };
    { V3 a0 = {W, 0.34f, -L}, a1 = {W, 0.34f, bz}, b0 = {W, H - e, -L}, b1 = {W, H - e, bz}, c0 = {W - e, H, -L + e * 0.6f}, c1 = {W - e, H, bz - e * 0.4f};
      face(m, a1, a0, b0, b1, body, 0.72f, 0.72f, 1.06f, 1.06f); face(m, X(a0), X(a1), X(b1), X(b0), body, 0.72f, 0.72f, 1.06f, 1.06f); face(m, b1, b0, c0, c1, body); face(m, X(b0), X(b1), X(c1), X(c0), body);
      face(m, X(c1), c1, c0, X(c0), body); face(m, a0, X(a0), X(b0), b0, body, 0.75f, 0.75f, 1, 1); face(m, b0, X(b0), X(c0), c0, body); face(m, X(b1), b1, c1, X(c1), body); face(m, X(a1), a1, b1, X(b1), body); }
    Sect f[] = {{bz, W * 0.98f, 0.32f, 1.16f, 1.24f}, {bz + 0.75f, W * 0.98f, 0.32f, 1.14f, 1.22f}, {L - 0.22f, W * 0.95f, 0.34f, 1.00f, 1.07f}, {L, W * 0.84f, 0.36f, 0.80f, 0.88f}}; loft(m, f, 4, body);
    cabin(m, W * 0.90f, W * 0.78f, 1.18f, std::min(H - 0.22f, 2.05f), bz - 0.05f, bz - 0.02f, bz + 0.42f, L - 0.62f, body, bz + 0.12f, true);
    arches(m, W, wz, wr, body); if (s_plain) { if (amb) m.box(-W * 0.8f, H, bz - 0.35f, W * 0.8f, H + 0.2f, bz - 0.1f, ink); return; }
    for (int sd = -1; sd <= 1; sd += 2) {
        float x = sd * (W + 0.006f); auto side = [&](float z0, float y0, float z1, float y1, RGB c) { V3 a = {x, y0, z0}, b = {x, y0, z1}, d = {x, y1, z1}, g = {x, y1, z0}; if (sd > 0) m.quad(b, a, g, d, c); else m.quad(a, b, d, g, c); };
        if (amb) { side(-L + 0.02f, 1.02f, bz, 1.30f, rgb(226, 40, 44)); side(-L + 0.02f, 0.90f, bz, 0.96f, rgb(40, 90, 220)); } else { side(-L + 0.10f, 1.10f, bz - 0.12f, 1.14f, line); side(-L * 0.25f, 0.42f, -L * 0.25f + 0.03f, H - 0.3f, line); side(-L * 0.25f + 1.2f, 0.42f, -L * 0.25f + 1.23f, H - 0.3f, line); }
        m.box(sd > 0 ? W * 0.9f : -W - 0.14f, 1.30f, L - 0.98f, sd > 0 ? W + 0.14f : -W * 0.9f, 1.58f, L - 0.90f, ink);
        float x0 = sd * W * 0.50f, x1 = sd * W * 0.84f; m.box(std::min(x0, x1), 0.58f, L - 0.06f, std::max(x0, x1), 0.76f, L + 0.03f, lampIn); m.box(sd > 0 ? W * 0.86f : -W, 0.6f, -L - 0.03f, sd > 0 ? W : -W * 0.86f, 0.95f, -L + 0.04f, tail);
        seam(m, sd * (W - 0.34f), -L + 0.25f, H, sd * (W - 0.34f), bz - 0.2f, H, 0.04f, lit(body, 0.82f));
    }
    m.quad({0.015f, 0.42f, -L - 0.006f}, {-0.015f, 0.42f, -L - 0.006f}, {-0.015f, H - 0.24f, -L - 0.006f}, {0.015f, H - 0.24f, -L - 0.006f}, line);
    m.box(-W * 0.46f, 0.50f, L - 0.03f, W * 0.46f, 0.76f, L + 0.025f, ink); m.box(-W * 0.9f, 0.30f, L - 0.10f, W * 0.9f, 0.46f, L + 0.10f, rgb(58, 56, 66)); m.box(-W * 0.95f, 0.30f, -L - 0.10f, W * 0.95f, 0.44f, -L + 0.04f, rgb(58, 56, 66)); m.box(-0.26f, 0.32f, L + 0.10f, 0.26f, 0.44f, L + 0.115f, rgb(244, 242, 230));
    if (amb) {
        seam(m, -0.62f, -L * 0.30f, H + 0.005f, 0.62f, -L * 0.30f, H + 0.005f, 0.44f, rgb(226, 40, 44)); seam(m, 0, -L * 0.30f - 0.62f, H + 0.005f, 0, -L * 0.30f + 0.62f, H + 0.005f, 0.44f, rgb(226, 40, 44));
        m.box(-W * 0.8f, H, bz - 0.35f, -0.1f, H + 0.2f, bz - 0.1f, rgb(255, 40, 44)); m.box(0.1f, H, bz - 0.35f, W * 0.8f, H + 0.2f, bz - 0.1f, rgb(48, 104, 255));
    } else {
        for (int sd = -1; sd <= 1; sd += 2) { m.box(sd * W * 0.62f - 0.03f, H + 0.10f, -L + 0.3f, sd * W * 0.62f + 0.03f, H + 0.15f, bz - 0.25f, ink); for (int k = 0; k < 3; k++) { const float z = lerpf(-L + 0.4f, bz - 0.35f, k / 2.f); m.box(sd * W * 0.62f - 0.03f, H, z - 0.03f, sd * W * 0.62f + 0.03f, H + 0.10f, z + 0.03f, ink); } }   // roof rack, and a ladder on one side of it
        for (int k = 0; k < 2; k++) m.box(W * 0.30f + k * 0.34f, H + 0.15f, -L + 0.1f, W * 0.30f + k * 0.34f + 0.05f, H + 0.20f, bz - 0.1f, rgb(214, 160, 66)); for (int k = 0; k < 8; k++) { const float z = lerpf(-L + 0.25f, bz - 0.25f, k / 7.f); m.box(W * 0.30f, H + 0.15f, z - 0.02f, W * 0.30f + 0.38f, H + 0.18f, z + 0.02f, rgb(236, 186, 90)); }
        m.box(-0.42f, H, -L * 0.35f, 0.42f, H + 0.10f, -L * 0.35f + 0.6f, shade(body, 0.8f)); m.box(-0.34f, H + 0.10f, -L * 0.35f + 0.08f, 0.34f, H + 0.11f, -L * 0.35f + 0.52f, ink); }   // roof vent
}
#include "cars2.inc"
#include "cars3.inc"
#include "hulls.inc"
static int s_nWheel = 0;   // build() emits the wheels first; this is how many vertices they took
static float wheelR(int type) { return type == CAR_SOFA ? 0.52f : type == CAR_VIRTUE ? 0.32f : type == CAR_SHUTTLE ? 0.50f : type == CAR_LANDLORD ? 0.37f : type == CAR_CROUTON ? 0.29f : type == CAR_TOASTR ? 0.36f : type == CAR_THUNDER ? 0.40f : type == CAR_SUAVE ? 0.33f : type == CAR_DAYDREAM ? 0.35f : type == CAR_ENGINE ? 0.55f : type == CAR_BISON ? 0.45f : type == CAR_PICO ? 0.33f : 0.38f; }
static void build_(MeshBuilder &m, int type, RGB body);
static void build(MeshBuilder &m, int type, RGB body) { s_cab = Cab(); s_pane = Panes(); build_(m, type, body); if (s_cab.wb > 0) CAB[type] = s_cab; if (s_pane.fr.wb > 0) PANES[type] = s_pane; }
static void build_(MeshBuilder &m, int type, RGB body) {
    const CarType &t = BASE[type];
    float L = t.len / 2, W = t.wid / 2, H = t.hgt;
    RGB glass = rgb(40, 50, 70), tyre = rgb(25, 25, 28), dark = shade(body, 0.6f), trim = rgb(34, 34, 38);
    RGB hub = type == CAR_VELA ? rgb(210, 210, 215) : type == CAR_CRUISER ? rgb(30, 30, 30) : rgb(165, 165, 170);
    float wr = wheelR(type), wz = L * 0.68f;
    // wheels: tyre, hubcap on the outside face, and a dark arch above
    bool wheels = !isBoat(type) && type != CAR_TRAM;
    for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1 && wheels; sz += 2) {
        float cx = sx * W * 0.87f, cz = sz * wz;
        m.box(cx - 0.18f, 0, cz - wr, cx + 0.18f, wr * 2, cz + wr, tyre);
        float hx = cx + sx * 0.18f;
        if (type == CAR_SOFA) {   // all rim
            auto R = [&](float q, float k, float o) { return V3{hx + sx * o, wr + sinf(q) * wr * k, cz + cosf(q) * wr * k}; }; auto fan = [&](V3 a, V3 b, V3 c, RGB k) { if (sx > 0) m.quad(a, b, c, c, k); else m.quad(a, c, b, b, k); };
            for (int i = 0; i < 8; i++) fan(R(0, 0, 0.02f), R((i + 1) * PI / 4, 0.90f, 0.02f), R(i * PI / 4, 0.90f, 0.02f), rgb(236, 226, 190)); for (int i = 0; i < 5; i++) { const float q = i * 2 * PI / 5 + 0.3f; fan(R(q, 0.10f, 0.035f), R(q + 0.34f, 0.76f, 0.035f), R(q - 0.34f, 0.76f, 0.035f), mix(body, rgb(20, 16, 26), 0.35f)); } continue;
        }
        m.box(std::min(hx, hx + sx * 0.02f), wr * 0.55f, cz - wr * 0.45f, std::max(hx, hx + sx * 0.02f), wr * 1.45f, cz + wr * 0.45f, hub);
    }
    s_nWheel = (int)m.v.size();
    auto lights = [&](float fl, float inset, float w) {
        m.box(-W + inset, fl, L - 0.02f, -W + inset + w, fl + 0.18f, L + 0.06f, rgb(255, 250, 220));
        m.box(W - inset - w, fl, L - 0.02f, W - inset, fl + 0.18f, L + 0.06f, rgb(255, 250, 220));
        m.box(-W + inset, fl, -L - 0.06f, -W + inset + w, fl + 0.18f, -L + 0.02f, rgb(200, 20, 20));
        m.box(W - inset - w, fl, -L - 0.06f, W - inset, fl + 0.18f, -L + 0.02f, rgb(200, 20, 20));
    };
    auto bumpers = [&](float y0, float y1) {
        m.box(-W + 0.04f, y0, L - 0.04f, W - 0.04f, y1, L + 0.1f, trim);
        m.box(-W + 0.04f, y0, -L - 0.1f, W - 0.04f, y1, -L + 0.04f, trim);
    };
    auto mirrors = [&](float y, float z) {
        m.box(-W - 0.16f, y, z - 0.08f, -W, y + 0.12f, z + 0.08f, body);
        m.box(W, y, z - 0.08f, W + 0.16f, y + 0.12f, z + 0.08f, body);
    };
    if (type == CAR_SPEEDER) { buildSpeeder(m, body); return; }
    if (type == CAR_JETSKI) { buildSki(m, body); return; }
    if (type == CAR_TRAM) {                                        // San Ferro cable car: a closed middle, open ends with benches back to back, poles, and a board down each side to hang off
        const RGB maroon = rgb(150, 30, 40), deep = rgb(112, 20, 32), cream = rgb(240, 226, 186), wood = rgb(140, 94, 52), plank = rgb(104, 68, 38), gold = rgb(230, 190, 70); const float c1 = L * 0.28f, F = 0.62f, U = 4.22f;   // F the floor, U under the roof
        m.box(-W + 0.12f, 0.24f, -L + 0.1f, W - 0.12f, 0.5f, L - 0.1f, trim); m.box(-W, 0.5f, -L, W, F, L, plank);
        m.box(-W, F, -c1, W, 1.86f, c1, maroon); m.box(-W - 0.02f, 1.86f, -c1 - 0.02f, W + 0.02f, 1.98f, c1 + 0.02f, gold); m.box(-W - 0.015f, 0.80f, -c1 + 0.16f, W + 0.015f, 1.68f, c1 - 0.16f, deep); m.box(-W - 0.02f, 1.14f, -0.5f, W + 0.02f, 1.36f, 0.5f, gold);
        m.box(-W + 0.06f, 1.98f, -c1 + 0.05f, W - 0.06f, 3.56f, c1 - 0.05f, glass); for (int k = 0; k <= 4; k++) { const float z = -c1 + 2 * c1 * k / 4; m.box(-W, 1.98f, z - 0.08f, W, 3.56f, z + 0.08f, cream); } m.box(-W, 3.56f, -c1, W, U, c1, cream);
        for (int e = -1; e <= 1; e += 2) {
            auto span = [&](float x0, float y0, float a, float x1, float y1, float b, RGB c) { m.box(x0, y0, std::min(a * e, b * e), x1, y1, std::max(a * e, b * e), c); };   // a and b out from the middle
            span(-0.62f, F, c1 + 0.95f, 0.62f, 1.28f, L - 0.5f, wood); span(-0.70f, 1.28f, c1 + 0.95f, 0.70f, 1.38f, L - 0.5f, shade(wood, 1.2f)); span(-0.06f, 1.38f, c1 + 0.95f, 0.06f, 2.35f, L - 0.5f, wood);   // two benches, back to back
            span(-W + 0.14f, F, L - 0.12f, W - 0.14f, 1.72f, L, maroon); span(-W + 0.10f, 1.72f, L - 0.14f, W - 0.10f, 1.84f, L + 0.02f, gold); span(-0.26f, 1.02f, L, 0.26f, 1.50f, L + 0.10f, gold); span(-0.18f, 1.10f, L + 0.10f, 0.18f, 1.42f, L + 0.13f, e > 0 ? rgb(255, 250, 220) : rgb(200, 20, 20));   // the dash and its lamp
            for (int s = -1; s <= 1; s += 2) { const float x = s * (W - 0.07f); for (float z : {c1 + 0.55f, (c1 + L) / 2 + 0.25f, L - 0.12f}) m.box(x - 0.045f, F, z * e - 0.045f, x + 0.045f, U, z * e + 0.045f, gold); span(x - 0.03f, 3.62f, c1, x + 0.03f, 3.68f, L - 0.1f, gold);   // poles, and a rail for the short ones
                m.box(std::min(s * W, s * (W + 0.5f)), 0.36f, std::min(c1 * e, L * e), std::max(s * W, s * (W + 0.5f)), 0.46f, std::max(c1 * e, L * e), plank); m.box(std::min(s * (W + 0.44f), s * (W + 0.5f)), 0.36f, std::min(c1 * e, L * e), std::max(s * (W + 0.44f), s * (W + 0.5f)), 0.48f, std::max(c1 * e, L * e), gold); }   // the running board
            span(-0.95f, 4.30f, L + 0.12f, 0.95f, 4.72f, L + 0.19f, deep); span(-0.82f, 4.40f, L + 0.19f, 0.82f, 4.62f, L + 0.21f, cream);   // where it's going
        }
        m.box(-W - 0.12f, U, -L - 0.12f, W + 0.12f, U + 0.16f, L + 0.12f, cream); m.box(-W * 0.86f, U + 0.16f, -L, W * 0.86f, U + 0.26f, L, shade(cream, 0.95f));
        m.box(-W * 0.46f, U + 0.26f, -L * 0.72f, W * 0.46f, U + 0.52f, L * 0.72f, maroon); for (int k = 0; k < 8; k++) { const float z = L * 0.72f * (-0.86f + k * 0.245f); m.box(-W * 0.46f - 0.015f, U + 0.32f, z - 0.32f, W * 0.46f + 0.015f, U + 0.46f, z + 0.32f, glass); } m.box(-W * 0.52f, U + 0.52f, -L * 0.75f, W * 0.52f, U + 0.60f, L * 0.75f, cream);
        m.box(-0.14f, U + 0.26f, L * 0.80f, 0.14f, U + 0.50f, L * 0.80f + 0.28f, gold);   // the bell
        for (int sz = -1; sz <= 1; sz += 2) for (int sx = -1; sx <= 1; sx += 2) for (float o : {-0.5f, 0.5f}) m.box(sx * 0.95f - 0.1f, 0, sz * L * 0.58f + o - 0.32f, sx * 0.95f + 0.1f, 0.5f, sz * L * 0.58f + o + 0.32f, tyre);
        return;
    }
    if (type == CAR_ENGINE) {
        m.box(-W, 0.5f, -L, W, 2.4f, L, body);
        m.box(-W, 2.4f, L - 2.4f, W, H, L - 0.1f, body);
        m.box(-W + 0.1f, 2.5f, L - 0.12f, W - 0.1f, H - 0.3f, L, glass); s_pane.fr = {W - 0.16f, W - 0.16f, 2.5f, H - 0.3f, L, L};
        m.box(-W - 0.02f, 1.4f, -L, W + 0.02f, 1.7f, L, rgb(235, 235, 235));
        for (float z = -L + 0.5f; z < L - 2.6f; z += 1.3f) {        // equipment lockers
            m.box(-W - 0.02f, 0.6f, z, -W, 1.35f, z + 1.15f, shade(body, 0.85f));
            m.box(W, 0.6f, z, W + 0.02f, 1.35f, z + 1.15f, shade(body, 0.85f));
        }
        m.box(-0.7f, 2.4f, -L + 0.4f, -0.55f, 2.7f, L - 2.6f, rgb(190, 190, 195));
        m.box(0.55f, 2.4f, -L + 0.4f, 0.7f, 2.7f, L - 2.6f, rgb(190, 190, 195));
        for (float z = -L + 0.6f; z < L - 2.6f; z += 0.9f) m.box(-0.7f, 2.6f, z, 0.7f, 2.7f, z + 0.15f, rgb(190, 190, 195));
        m.cylinder({0, 2.4f, L - 2.9f}, 0.35f, 0.3f, 0.5f, 6, rgb(200, 200, 205));          // the water cannon turret
        m.box(-W + 0.3f, H, L - 1.6f, W - 0.3f, H + 0.25f, L - 1.2f, rgb(240, 30, 30));
        bumpers(0.45f, 0.85f); mirrors(2.6f, L - 0.6f); lights(1.0f, 0.15f, 0.45f);
    } else if (type == CAR_THUNDER) buildThunder(m, body); else if (type == CAR_SUAVE) buildSuave(m, body); else if (type == CAR_CROUTON) buildCrouton(m, body); else if (type == CAR_TOASTR) buildToastr(m, body); else if (type == CAR_DAYDREAM) buildDaydream(m, body); else if (type == CAR_RAGAZZA) buildRagazza(m, body); else if (type == CAR_SOFA) buildSofa(m, body); else if (type == CAR_VIRTUE) buildVirtue(m, body); else if (type == CAR_SHUTTLE) buildShuttle(m, body); else if (type == CAR_WAYNO) buildWayno(m, body); else if (type == CAR_LANDLORD) buildLandlord(m, body);
    else if (type == CAR_AMBULANCE || type == CAR_MULE || type == CAR_BISON) buildTruck(m, type, body);
    else buildCar(m, type, body);
}
void initCars() {}
int trunkCap(int t) { static const int c[] = {2, 2, 1, 6, 2, 0, 3, 1, 4, 2, 0, 0, 2, 3, 1, 5, 5, 1, 4, 2, 6, 1, 6, 0, 0, 0, 0, 0}; static_assert(sizeof c / sizeof c[0] == NCARTYPES, "a trunk for everything"); return c[t]; }
float carSpeed(const Car &c) { return c.vx * sinf(c.h) + c.vz * cosf(c.h); }
void carCircles(const Car &c, float o[2][2], float &r) {
    const CarType &t = CAR_TYPES[c.type];
    r = t.wid * 0.5f + 0.1f;
    float d = t.len * 0.5f - r;
    const float s = sinf(c.h) * d, k = cosf(c.h) * d;
    o[0][0] = c.x + s; o[0][1] = c.z + k; o[1][0] = c.x - s; o[1][1] = c.z - k;
}
void damageCar(Car &c, float amount) {
    if (c.wrecked || amount <= 0) return;
    c.health -= amount / CAR_TYPES[c.type].mass / c.armor * (c.ai == AI_CREW ? 0.38f : c.driven ? 0.7f : 1.f);   // a partner at the wheel of your ride counts too   // the player's ride is a bit tougher (CTW): chases last longer than a few rams
    if (isPedal(c.type)) { c.health = std::max(c.health, 12.f); return; }   // there's nothing in it to burn
    if (c.health <= 0 && c.burnT <= 0) { c.health = 0; c.burnT = 4.f; } // catches fire, explodes when burnT runs out
}
// boats: no wheels, no slopes - thrust, drag, a rudder that only bites when moving, bob on the swell; land is the wall
static void updateBoat(Car &c, const CarInput &in0, float dt) {
    const CarType &t = CAR_TYPES[c.type];
    CarInput in = in0;
    if (c.wrecked) { in.throttle = in.brake = in.steer = 0; }
    float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h);
    float vf = c.vx * fx + c.vz * fz, vr = c.vx * rx + c.vz * rz;
    if (in.throttle > 0) vf += t.accel * in.throttle * clampf(1 - vf / t.top, 0, 1) * dt;
    if (in.brake > 0) vf -= (vf > 0 ? 9.f : t.accel * 0.5f) * in.brake * dt;
    vf -= vf * 0.35f * dt; if (fabsf(vf) < 0.05f && in.throttle == 0) vf = 0;
    float sp = fabsf(vf);
    float yaw = in.steer * t.steer * clampf(0.25f + sp / 10.f, 0, 1) * (vf >= -0.5f ? 1 : -1);
    if (in.handbrake) yaw *= 1.6f;
    c.h = wrapAngle(c.h - yaw * dt);
    vr *= expf(-(in.handbrake ? 0.8f : t.grip) * dt);
    c.skid = clampf(fabsf(vr) / 6.f, 0, 1);
    c.vx = fx * vf + rx * vr; c.vz = fz * vf + rz * vr;
    c.x += c.vx * dt; c.z += c.vz * dt;
    static float clk; clk += dt * 0.5f;
    c.y = -0.25f + sinf(clk * 3.1f + c.x * 0.05f) * 0.12f;
    c.pitch = lerpf(c.pitch, -clampf(vf / t.top, 0, 1) * 0.12f + sinf(clk * 2.3f + c.z * 0.07f) * 0.04f, clampf(4 * dt, 0, 1));
    c.roll = lerpf(c.roll, clampf(-vr * 0.03f + yaw * (c.type == CAR_JETSKI ? 0.15f : 0.08f) * clampf(sp / 10, 0, 1), -0.42f, 0.42f), clampf(5 * dt, 0, 1));
    c.braking = false; c.air = false; c.steerVis = lerpf(c.steerVis, clampf(-in.steer * 0.5f, -0.5f, 0.5f), clampf(9 * dt, 0, 1)); c.lean = c.roll;
    float circ[2][2], r; carCircles(c, circ, r);
    for (int i = 0; i < 2; i++) {
        float px, pz, qx, qz; bool hit = world::collideBoat(circ[i][0], circ[i][1], r, px, pz); if (town::rafts(circ[i][0] + px, circ[i][1] + pz, r, qx, qz)) { px += qx; pz += qz; hit = true; }
        if (hit) {
            c.x += px; c.z += pz;
            float l = sqrtf(px * px + pz * pz);
            if (l > 1e-4f) {
                float nxn = px / l, nzn = pz / l, vn = c.vx * nxn + c.vz * nzn;
                if (vn < 0) { c.vx -= 1.3f * vn * nxn; c.vz -= 1.3f * vn * nzn; c.vx *= 0.7f; c.vz *= 0.7f; c.bump = std::max(c.bump, -vn * 0.08f); if (-vn > 7) damageCar(c, (-vn - 7) * 1.2f); }
            }
            carCircles(c, circ, r);
        }
    }
}
// ---------------------------------------------------------------- the car you're in
// Weight is time: the engine winds up, the brakes bite in, the body turns in a moment after the wheel does and swings back after.
// A drift is its own state. The car travels along one line and points along another, the stick sets the angle between them, and a sprung
// mass carries the tail there, so it can overshoot. Gas holds it, lifting lets it come back, and it always costs some speed.
// It's a rear-wheel-drive drift: the front tyres hold and the back comes round them (the car turns about its nose, not its middle), and because it's
// pointing into the corner with the wheels spinning it goes ROUND the corner, tighter than it could with all four gripping.
// It takes speed to get there: below about 45 km/h the handbrake just locks the back wheels and stops you, and a slide that runs out of speed
// straightens itself. How far it goes depends on what you're driving: a low quick one hangs right out, a van steps out a bit and leans, a fire engine won't
static const float REAR_UP[5] = {0.55f, 0.42f, 0.66f, 0.34f, 0.82f};   // how far back each of them will go before it's a different sort of evening
static const float SLIDE[NCARTYPES] = {0.92f, 0.62f, 1.00f, 0.34f, 0.86f, 0.14f, 0.32f, 0.70f, 0.46f, 0, 0, 0, 1.00f, 0.66f, 0.55f, 0.44f, 0.36f, 0.96f, 0.98f, 0.42f, 0.12f, 0.50f, 0.24f, 0.62f, 0.30f, 0.42f, 0.38f, 0.92f};
bool canSideways(int t) { return t >= 0 && t < (int)(sizeof SLIDE / sizeof SLIDE[0]) && SLIDE[t] > 0.2f && !isBike(t); }   // there's no kit for a fire engine
static bool noWalls = false;
// The faster she's going the less she'll hang out: all the way round at 60 km/h, a long shallow slide at 160 that opens up as the speed comes off
static float calm(float v) { const float q = std::max(0.f, v - 17.f) / 24.f; return 1 / (1 + 0.95f * q * sqrtf(q)); }
// The quick ones come with the brakes and the tyres to match. You've still only got the one city block to stop in, whatever you paid for it
static float legs(const CarType &t) { return clampf((t.top - 37) / 23.f, 0, 1.1f); }
static void drive(Car &c, const CarInput &in, const CarType &t, float slope, float dt, float &vf, float &vr) {
    const float m = t.mass, top = t.top * (c.health < 50 ? 0.7f + 0.3f * c.health / 50 : 1.f) * (c.flat ? 0.6f : 1.f), wet = 1 - 0.20f * weather::wetness() * (1 - 0.35f * legs(t)), quick = legs(t), tyre = (c.flat ? 0.6f : 1.f) * wet;
    const float vf0 = vf, sp = sqrtf(vf * vf + vr * vr), nitro = flow::boost(c), gas = nitro > 0 ? 1.f : in.throttle, topN = top * (nitro > 0 ? 1.34f : 1.f);
    c.eng = approach(c.eng, gas, (gas > c.eng ? 4.6f / (0.55f + 0.45f * m) : 9.f) * dt); c.brk = approach(c.brk, in.brake, (in.brake > c.brk ? 7.f : 14.f) * dt);
    // ---- into a slide: a tug on the handbrake with the wheel turned, or too much of everything at once
    const bool kit = c.sideways; const float loose_ = kit ? lerpf(SLIDE[c.type], 1.10f, 0.55f) : SLIDE[c.type], need = (9.6f + 3.6f * (1 - loose_)) * (kit ? 0.72f : 1.f), ang = sp > 3 ? atan2f(-vr, vf) : 0;   // nose minus travel; steering right swings it negative
    c.stab = in.brake > 0.5f ? (c.stab > 1 ? 0 : c.stab + dt) : c.stab <= 1 && c.stab >= 0 ? -c.stab - 0.01f : c.stab < 0 ? 9 : c.stab;   // a dab of the brake: down, and up again. Negative for the one frame it comes off
    c.tap = std::max(0.f, c.tap - dt); if (gas > 0.5f && c.gas0 <= 0.5f && c.drift > 0) c.tap = std::max(c.tap, 0.55f); c.gas0 = gas;   // the gas has gone off and on again in a slide: that's somebody who means to stay in it
    if (c.drift <= 0 && vf > need && (!c.hoon || in.handbrake)) {
        const bool dab = c.stab < 0 && c.stab > -0.24f && gas > 0.5f && fabsf(in.steer) > 0.55f && vf > need + 1.5f && loose_ > 0.4f, pull = (in.handbrake && fabsf(in.steer) > 0.22f) || dab, loose = fabsf(ang) > 0.36f && gas > 0.5f && c.shoved <= 0 && in.steer * (ang < 0 ? 1.f : -1.f) > 0.45f;   // and never because something hit her
        if (pull || loose) { c.side = loose && !pull ? (ang < 0 ? 1 : -1) : in.steer > 0 ? 1 : -1; c.drift = 1; c.driftT = 0; c.slip = -ang * c.side; c.slipV = pull ? (dab ? 2.5f : 3.4f) * (0.35f + 0.65f * loose_) / sqrtf(m) * calm(sp) : 0.4f; }
    }
    c.lock = c.drift > 0 && !in.handbrake && in.steer * c.side > 0 ? 0.f : in.steer; c.tidy = std::max(0.f, c.tidy - dt);
    if (c.drift > 0) {
        c.driftT += dt; const float fast = kit ? lerpf(calm(sp), 1.f, 0.30f) : calm(sp); float s = in.steer * c.side, v = sp, want;   // s: 1 into the corner, -1 opposite lock
        if (in.handbrake && s < -0.35f && c.slip < 0.34f && c.driftT > 0.12f) { c.side = -c.side; c.slip = -c.slip; c.slipV = 2.6f * (0.35f + 0.65f * loose_) / sqrtf(m) * calm(sp); c.driftT = 0; s = -s; }   // still on the handbrake and the stick's gone over: she comes round the other way
        if (in.handbrake) c.tap = std::max(c.tap, gas > 0.5f ? 0.10f : 0.38f);   // foot already off it: somebody who's done this before. Long enough to swap the stick over and find the gas
        const bool straight = !in.handbrake && gas > 0.5f && fabsf(in.steer) < 0.2f && c.driftT > 0.2f;   // stick back to the middle and your foot down: she snaps into line
        const float feather = in.handbrake || nitro > 0 ? 0.f : clampf(c.tap / 0.12f, 0, 1) * clampf((-s - 0.15f) / 0.35f, 0, 1);   // opposite lock and short presses: she stays out there as long as you keep feeding her
        c.against = !in.handbrake && s < -0.45f && feather < 0.2f ? c.against + dt : 0;   // the stick's gone the other way and nobody's feathering anything: that means turn round, now
        if (in.handbrake) want = s > 0 ? lerpf(0.48f, 1.02f, s) : lerpf(0.48f, 0.05f, -s); else if (feather > 0) want = lerpf(gas > 0.3f ? lerpf(0.05f, -0.16f, -s) : -0.10f, 0.76f, feather); else if (straight) want = -0.02f; else if (gas > 0.3f) want = s > 0 ? lerpf(0.05f, 0.92f, sqrtf(s)) : lerpf(0.05f, -0.16f, -s); else { const float hang = clampf(c.tap / 0.12f, 0, 1); want = lerpf(s > 0 ? 0.24f * s : -0.10f, 0.70f, hang); }   // while the stick's on its way across she hangs there
        want *= (want > 0 ? fast : 1.f) * (0.18f + 0.82f * loose_) * (kit ? 1.10f * clampf((v - 2.5f) / 5.f, 0, 1) : clampf((v - 5.f) / 9.f, 0, 1)); const float slip0 = c.slip;
        const float k = (in.handbrake ? 42.f : straight ? 50.f : 26.f) * (0.42f + 0.58f * fast) * (want < c.slip ? 0.72f : 1.f) / (0.45f + 0.55f * m), d = 2 * (straight ? 0.52f : 0.74f + 0.16f * (1 - fast)) * sqrtf(k); c.slipV += ((want - c.slip) * k - c.slipV * d) * dt; c.slip += (c.slipV + -c.spin * c.side) * dt;
        const float hold = (in.handbrake ? 33.f : 36.f) * (t.grip / 9.f) * tyre, turn = std::min((0.30f + 1.75f * clampf(c.slip, 0, 0.95f) + (s < 0 ? lerpf(0.50f, 0.95f, feather) : 0.50f) * s) * (0.55f + 0.2f * t.steer), hold / std::max(v, 4.f)),   // a fast one runs wide
            bite_ = in.handbrake || c.slipV >= 0 ? 0.f : std::min(-c.slipV * 0.62f, std::max(0.f, hold * 1.15f / std::max(v, 4.f) - std::max(0.f, turn)));   // the tail coming back in: the tyres bite, and she goes off where she's pointing instead of swinging back out
        float bend = -c.side * (std::max(0.f, turn) + bite_); const float hv0 = atan2f(c.vx, c.vz);
        if (straight) {
            const auto goes = [&](float a) { return world::drivable(world::cellAt(c.x + sinf(a) * 17, c.z + cosf(a) * 17)) && world::drivable(world::cellAt(c.x + sinf(a) * 9, c.z + cosf(a) * 9)); };   // there's a street that way
            float q = floorf((hv0 - c.side * 0.45f * std::max(0.f, c.slip)) / (PI / 2) + 0.5f) * (PI / 2); if (!goes(q)) { q = floorf(hv0 / (PI / 2)) * (PI / 2); if (!goes(q) || fabsf(wrapAngle(q - hv0)) > fabsf(wrapAngle(q + PI / 2 - hv0))) { const float q2 = q + PI / 2; if (goes(q2)) q = q2; } }
            const float off = wrapAngle(q - hv0); if (!noWalls && fabsf(off) < 0.90f && goes(q) && world::cellAt(c.x, c.z) == world::C_ROAD && city::driveDist(c.x, c.z, 0, 0, 24, false) >= 14) { bend = clampf(off * 6.f, -2.2f, 2.2f); c.tidy = 1.1f; } else bend *= 0.6f; }   // and it's the street she lines up with
        const float hv = hv0 + bend * dt;
        const float r = clampf(v / topN, 0, 1), a = std::max(0.f, cosf(c.slip));
        v += t.accel * 1.05f * c.eng * (1 - r * r) * a * dt; if (nitro > 0) v += 13.f * (1 - r) * dt;
        v -= (0.8f + (kit ? 8.2f : 11.5f) * (1 - 0.30f * feather) * c.slip * std::min(fabsf(c.slip), 0.8f) + (in.handbrake ? 3.6f : 0) + 15.f * c.brk + (gas > 0.3f ? 0 : 2.6f * (1 - feather)) + 1.45f * std::max(0.f, v - 23.f) * std::min(fabsf(c.slip), 0.8f)) * dt; v -= 9.8f * slope * 0.7f * cosf(c.slip) * dt; v = std::max(0.f, v);
        c.h = wrapAngle(hv - c.side * c.slip); c.yawV = -bend + c.side * c.slipV; vf = v * cosf(c.slip); vr = v * sinf(c.slip) * c.side; c.vx = sinf(hv) * v; c.vz = cosf(hv) * v;
        { const float nose = CAR_TYPES[c.type].len * 0.34f, was = c.h + c.side * (c.slip - slip0); if (!noWalls) { c.x += (sinf(was) - sinf(c.h)) * nose; c.z += (cosf(was) - cosf(c.h)) * nose; } }   // about the nose: the tail does the travelling
        c.gripK = 0.62f; c.skid = clampf(fabsf(vr) / 5.f, 0, 1);
        if (v < need * 0.58f || (!in.handbrake && c.driftT > 0.25f && ((straight ? fabsf(c.slip) < 0.09f && fabsf(c.slipV) < 0.7f : c.slip < 0.10f) || (gas < 0.3f && c.slip < 0.2f)))) { c.drift = 0; }   // back on its feet: what's left of the slide is caught by the tyres
        else if (c.against > (gas > 0.3f ? 0.05f : 0.22f)) { c.drift = 0; c.gripK = 0.9f; c.against = 0; }
        else if (c.slip > 1.75f) { c.drift = 0; c.gripK = 0.3f; }
    } else {
        // ---- rolling: engine, brakes, and a nose that takes a moment
        if (nitro > 0 && vf > -1) vf += 15.f * (1 - clampf(vf / topN, 0, 1)) * dt;
        if (gas > 0) { const float r = clampf(vf / topN, 0, 1); vf += t.accel * 1.20f * c.eng * (1 - r * r) * dt * (vf < 0 ? 2.3f : 1.f); }
        if (in.brake > 0) { if (vf > 0.5f) vf = std::max(0.f, vf - 19.f * (1 + quick * clampf(vf / 22.f, 0, 1)) * (0.35f + 0.65f * c.brk) * (0.75f + 0.25f * wet) / (0.86f + 0.14f * m) * dt); else vf -= t.accel * 0.7f * in.brake * clampf(1 + vf / (t.top * 0.35f), 0, 1) * dt; }
        const bool ring = in.handbrake && gas > 0.9f && fabsf(in.steer) > 0.6f && vf > -0.5f && vf < 7.4f && loose_ > 0.4f && !c.flat;   // donuts: hold the lot from a standstill
        c.donut = approach(c.donut, ring ? 1.f : 0.f, (ring ? 1.8f : 3.2f) * dt);
        const float hands = fabsf(in.steer); const bool whip = in.handbrake && !ring && hands > 0.22f && vf > 2.5f;   // too slow for a slide: she still comes round on the handbrake, she just doesn't hang there
        if (in.handbrake && !ring) vf = approach(vf, 0, (whip ? 5.f : gas > 0 ? 4.5f : 9.f) * dt); if (ring) vf = approach(std::min(vf, vf0), 3.0f, 9.f * dt);
        vf -= vf * 0.10f * dt + (vf > 0 ? 1 : vf < 0 ? -1 : 0) * (gas > 0 ? 0 : 0.9f + 0.05f * fabsf(vf)) * dt; if (fabsf(vf) < 0.05f && gas == 0 && in.brake == 0) vf = 0;
        vf -= 9.8f * slope * 0.7f * dt; if (vf > 11) vf -= hands * hands * clampf((vf - 11) / 13.f, 0, 1) * 11.f * dt;   // full lock flat out scrubs the speed off until she'll make the corner
        // The stick turns the car. At any speed, whatever else is going on, that way and straight away
        const float av = fabsf(vf); float yaw = in.steer * t.steer * std::max(clampf(av / 3.6f, 0, 1), 0.60f * gas) * (1 - 0.30f * clampf(av / t.top, 0, 1)) * (vf >= -0.4f ? 1 : -1);   // from a standstill with your foot down the back wheels push her round
        if (vf > 0) yaw *= 1 + 0.16f * c.brk - 0.05f * c.eng * clampf(av / t.top, 0, 1);   // weight on the nose helps it turn; weight on the tail doesn't
        float cap = 37.f * (t.grip / 9.f) * (1 + 0.40f * quick) * tyre / std::max(av, 6.f);
        if (fabsf(vr) > 1.5f && in.steer * vr < 0 && vf > 0) { const float q = 1 + std::min(1.1f, fabsf(vr) * 0.13f); yaw *= q; cap *= q * 1.2f; }                  // opposite lock catches it
        if (whip) { yaw = in.steer * 3.5f * (0.55f + 0.45f * loose_) / sqrtf(m); cap = 9; }
        yaw = clampf(yaw, -cap, cap);
        if (in.steer > -0.04f && in.steer < 0.04f && vf > 6 && fabsf(vr) < 1.5f && !noWalls && world::cellAt(c.x, c.z) == world::C_ROAD) {   // hands off on a straight street: she tidies herself up parallel to it, as Chinatown Wars does
            const float q = floorf(c.h / (PI / 2) + 0.5f) * (PI / 2), off = wrapAngle(q - c.h); if (fabsf(off) < (c.tidy > 0 ? 0.70f : 0.22f) && fabsf(off) > 0.002f && city::driveDist(c.x, c.z, 0, 0, 24, false) >= 14) yaw = c.tidy > 0 ? -clampf(off * 5.f, -1.6f, 1.6f) : -clampf(off * 2.4f, -0.35f, 0.35f);
        }
        if (c.donut > 0 && ring) yaw = lerpf(yaw, in.steer * (3.3f + (kit ? 0.5f : 0.f)) / sqrtf(m), c.donut);
        c.yawV += (yaw - c.yawV) * (1 - expf(-dt * 18.f / (0.55f + 0.45f * m))); { const float was = c.h; c.h = wrapAngle(c.h - (c.yawV + c.spin) * dt); if (c.donut > 0 && !noWalls) { const float nose = t.len * 0.30f * c.donut; c.x += (sinf(was) - sinf(c.h)) * nose; c.z += (cosf(was) - cosf(c.h)) * nose; } }   // round her own front wheels
        c.shoved = std::max(0.f, c.shoved - dt); float bite = in.handbrake && av > 4 ? 0.40f : 1 - 0.30f * clampf((fabsf(vr) - 4) / 6, 0, 1); if (c.brk > 0.6f && fabsf(in.steer) > 0.6f && av > 15) bite = std::min(bite, 0.60f + 0.25f * std::min(1.f, quick)); if (c.shoved > 0) bite = std::max(bite, 0.95f);   // braking hard in a corner loosens the tail. Somebody running into you doesn't
        c.gripK = bite < c.gripK ? bite : approach(c.gripK, bite, 2.3f * dt); if (c.flat && av > 4) c.spin += sinf(c.x * 0.7f + c.z * 0.5f) * 1.2f * dt;
        const float was = vr; vr *= expf(-t.grip * 1.15f * c.gripK * tyre * dt); if (gas > 0 && vf > 3 && fabsf(was) > 1.5f) vf += std::min((fabsf(was) - fabsf(vr)) * 0.55f, std::max(0.f, sqrtf(vf * vf + was * was) - vf));
        c.skid = std::max(clampf(fabsf(vr) / 5.f, 0, 1), std::max(gas > 0.9f && t.accel >= 13.5f && av > 0.5f && av < 6 ? 0.62f : 0.f, c.brk > 0.95f && vf > 13 ? 0.55f : 0.f)); if (c.donut > 0.25f) c.skid = std::max(c.skid, 0.9f * c.donut);   // wheelspin off the line, and hard stops
    }
    c.spin *= expf(-3.5f * dt); if (fabsf(c.spin) < 0.05f) c.spin = 0;
    // ---- the body on its springs: dips under braking, squats off the line, leans out of the corner
    const float acc = clampf((vf - vf0) / std::max(dt, 1e-3f), -24, 16), lat = clampf(c.yawV * sp, -20, 20), soft = 0.8f + 0.25f * m, K = 95 / m, B = 2 * 0.42f * sqrtf(K);
    if (isBike(c.type)) {   // on two wheels she leans into it, and hard on the gas (nitro) the front comes up
        const float up = nitro > 0 && !c.air && vf > 2.5f && fabsf(in.steer) < 0.85f ? REAR_UP[c.type - CAR_NOBRAKES] : 0.f, was = c.wheelie, want = clampf(atanf(c.yawV * sp / 19.f) * (c.drift > 0 ? 0.55f : 1.f), -0.70f, 0.70f) * (1 - 0.5f * clampf(c.wheelie / 0.4f, 0, 1));
        c.wheelieV += ((up - c.wheelie) * (up > c.wheelie ? 26.f : 15.f) - c.wheelieV * (up > 0 ? 7.6f : 3.0f)) * dt; c.wheelie += c.wheelieV * dt; if (c.wheelie <= 0) { if (was > 0 && c.wheelieV < -0.8f) { c.noseV += 0.9f; c.bump = std::max(c.bump, 0.10f); } c.wheelie = c.wheelieV = 0; }
        c.leanV += ((want - c.lean) * 95.f - c.leanV * 15.f) * dt; c.lean = clampf(c.lean + c.leanV * dt, -0.85f, 0.85f); c.noseV += ((-acc * 0.0036f - c.nose) * 110.f - c.noseV * 11.f) * dt; c.nose = clampf(c.nose + c.noseV * dt, -0.08f, 0.13f); return;
    }
    c.noseV += ((-acc * 0.0042f * soft - c.nose) * K - c.noseV * B) * dt; c.nose = clampf(c.nose + c.noseV * dt, -0.13f, 0.15f); c.leanV += ((-lat * 0.0085f * soft - c.lean) * K - c.leanV * B) * dt; c.lean = clampf(c.lean + c.leanV * dt, -0.20f, 0.20f);
}
void updateCar(Car &c, const CarInput &in0, float dt) {
    if (dt <= 0) return;   // time's stopped: how fast the road's coming up would be nothing over nothing, and a car that believed that left the planet
    if (isBoat(c.type)) { updateBoat(c, in0, dt); return; }
    if (c.type == CAR_TRAM) return;   // kinematic: cable.cpp places it
    const CarType &t = CAR_TYPES[c.type];
    CarInput in = in0;
    if (c.wrecked) { in.throttle = 0; in.brake = 0; in.steer = 0; in.handbrake = true; }
    else if (c.health <= 0) in.throttle *= 0.4f;
    float fx = sinf(c.h), fz = cosf(c.h), rx = cosf(c.h), rz = -sinf(c.h);
    float vf = c.vx * fx + c.vz * fz, vr = c.vx * rx + c.vz * rz;
    c.braking = !c.wrecked && ((in.brake > 0 && vf > 0.5f) || (in.handbrake && fabsf(vf) > 1.f));
    float g = world::height(c.x, c.z);
    float slope = (world::height(c.x + fx * 1.5f, c.z + fz * 1.5f) - world::height(c.x - fx * 1.5f, c.z - fz * 1.5f)) / 3.f;
    bool placed = false;
    if (!c.air && (c.driven || c.hoon) && !c.wrecked) { const bool was = c.drift > 0; drive(c, in, t, slope, dt, vf, vr); placed = was || c.drift > 0; }   // a slide sets its own course
    else if (!c.air) {
        c.drift = 0;
        // a beaten-up engine loses its top end; a burning one barely pulls
        float top = t.top * (c.health < 50 ? 0.7f + 0.3f * c.health / 50 : 1.f) * (c.flat ? 0.6f : 1.f);
        if (in.throttle > 0) {   // quadratic fall-off: punchy through the mid-range, still tops out at 'top'
            float r = clampf(vf / top, 0, 1);
            vf += t.accel * 1.15f * in.throttle * (1 - r * r) * dt * (vf < 0 ? 2.5f : 1.f);
        }
        if (in.brake > 0) {
            if (vf > 0.5f) vf -= 24 * in.brake * dt;
            else vf -= t.accel * 0.7f * in.brake * clampf(1 + vf / (t.top * 0.35f), 0, 1) * dt;
        }
        if (in.handbrake) vf = approach(vf, 0, (in.throttle > 0 ? 4.f : 9.f) * dt);
        vf -= vf * 0.12f * dt + (vf > 0 ? 1 : vf < 0 ? -1 : 0) * 0.6f * dt * (in.throttle > 0 ? 0 : 1);
        if (fabsf(vf) < 0.05f && in.throttle == 0 && in.brake == 0) vf = 0;
        vf -= 9.8f * slope * 0.7f * dt;
        float sp = fabsf(vf);
        float yaw = in.steer * t.steer * clampf(sp / 5.f, 0, 1) * (1.f - 0.45f * clampf(sp / t.top, 0, 1)) * (vf >= 0 ? 1 : -1);
        // counter-steer into a slide and the nose answers quicker (catching a drift)
        bool counter = fabsf(vr) > 2.5f && in.steer * vr < 0 && vf > 0;
        if (counter) yaw *= 1.35f;
        if (in.handbrake && sp > 6) yaw *= 1.5f;
        c.h = wrapAngle(c.h - (yaw + c.spin) * dt);
        c.spin *= expf(-3.5f * dt); if (fabsf(c.spin) < 0.05f) c.spin = 0;
        // tyre bite: a handbrake or a big slide breaks traction, and it comes back over ~0.4 s, not instantly
        float slideFrac = clampf((fabsf(vr) - 5.f) / 7.f, 0, 1);
        float bite = in.handbrake ? 0.16f : 1.f - 0.3f * slideFrac * (in.throttle > 0 && !counter ? 1.f : 0.4f);
        c.gripK = bite < c.gripK ? bite : approach(c.gripK, bite, 2.6f * dt);
        if (c.flat && sp > 4) c.spin += sinf(c.x * 0.7f + c.z * 0.5f) * 1.2f * dt;   // rims wander on the tarmac
        float grip = t.grip * c.gripK * (c.flat ? 0.6f : 1.f) * (1.f - 0.22f * weather::wetness() * 0.4f) * (1.f - 0.35f * fabsf(in.steer) * clampf(sp / t.top, 0, 1));
        vr *= expf(-grip * dt);
        c.skid = clampf(fabsf(vr) / 5.f, 0, 1);
        // velocity stays in the old frame: next tick the new heading sees it as sideways slip,
        // which grip then pulls back in line (handbrake = low grip = drift)
    } else {   // off the ground she carries on turning the way she was going round, and a slide's still a slide when she comes down
        c.yawV *= expf(-0.5f * dt); c.h = wrapAngle(c.h - (c.yawV + c.spin + ((c.driven || c.hoon) && !c.wrecked ? in.steer * 0.6f : 0.f)) * dt);
        if (c.drift > 0) { c.slip = clampf(wrapAngle(atan2f(c.vx, c.vz) - c.h) * c.side, 0, 1.4f); c.slipV = 0; }
    }
    if (!placed) { c.vx = fx * vf + rx * vr; c.vz = fz * vf + rz * vr; } else { fx = sinf(c.h); fz = cosf(c.h); rx = cosf(c.h); rz = -sinf(c.h); }
    if (c.air && c.y - g > 1.6f) c.drift = 0;
    float nx = c.x + c.vx * dt, nz = c.z + c.vz * dt;
    float ng = world::height(nx, nz);
    // vertical: follow the ground, take off over crests
    if (c.air) {
        c.vy -= 22.f * dt; c.y += c.vy * dt;
        if (c.y <= ng) { const float down = clampf((ng - g) / dt, -14, 14), hit = down - c.vy; c.bump = std::max(c.bump, hit * 0.09f); if (hit > 12) damageCar(c, (hit - 12) * 1.5f); c.y = ng; c.vy = down; c.air = false; }   // how hard is against the hill, not against the sea
    } else {
        float groundVy = (ng - g) / dt;
        const float up = std::max(std::min(c.vy, 14.f), slope * vf); bool off = false;   // she only leaves the ground if it really drops away from under her: a ramp, a proper crest. Going down a hill isn't flying
        if (groundVy < -3.f && vf > 14) { const float q = 0.2f; off = c.y + up * q - 11.f * q * q - world::height(c.x + c.vx * q, c.z + c.vz * q) > (c.drift > 0 ? 1.5f : 0.85f); }
        if (off) { c.air = true; c.vy = up; c.y += c.vy * dt; }   // keep the lip's upward speed (ramps launch you)
        else { c.y = ng; c.vy = groundVy; }
    }
    c.x = nx; c.z = nz;
    // world collision on both circles
    float circ[2][2], r; carCircles(c, circ, r); if (c.squeeze > 0) { c.squeeze -= dt; if (world::cellAt(nx, nz) != world::C_WATER) r *= c.squeeze > 1 ? 0.02f : 0.35f; }   // been wedged for ages: the bumpers are allowed to fold in
    for (int i = 0; i < 2; i++) {
        float px, pz;
        if (!noWalls && world::collide(circ[i][0], circ[i][1], r, 0.6f, c.y, px, pz)) {
            c.x += px; c.z += pz;
            float l = sqrtf(px * px + pz * pz);
            if (l > 1e-4f) {
                float nxn = px / l, nzn = pz / l, vn = c.vx * nxn + c.vz * nzn;
                if (vn < 0) {
                    // split the hit: the part into the wall bounces back a little, the part along it mostly survives
                    // (Coulomb friction), so a glancing scrape keeps your speed and a head-on stops you dead
                    float tx = -nzn, tz = nxn, vt = c.vx * tx + c.vz * tz, hit = -vn;
                    float e = 0.22f + 0.1f * clampf(hit / 20, 0, 1);
                    float dvt = std::min(fabsf(vt), 0.3f * (1 + e) * hit + 2.5f * dt);
                    vt -= (vt > 0 ? dvt : -dvt);
                    c.vx = nxn * hit * e + tx * vt; c.vz = nzn * hit * e + tz * vt;
                    c.bump = std::max(c.bump, hit * 0.08f); wham::crash(c, {circ[i][0] - nxn * r, c.y, circ[i][1] - nzn * r}, nxn, nzn, hit);
                    if (hit > 9 && c.driven) gas::rammed(circ[i][0], circ[i][1], hit);
                    if (c.drift > 0 && hit < 8.f && fabsf(vt) > hit * 1.1f) c.slipV *= 0.5f;   // a brush with the kerbside doesn't stop a slide
                    else if (hit > 3.5f) { c.drift = 0; c.yawV *= 0.4f; c.noseV += hit * 0.05f; }
                    if (hit > 6) damageCar(c, (hit - 6) * 1.6f);
                    if (hit > 5) addDent(c, circ[i][0] - nxn * r, circ[i][1] - nzn * r, hit);
                    // clipping a corner with the front or back slews the car round
                    c.h = wrapAngle(c.h + (i == 0 ? 1 : -1) * (nxn * rx + nzn * rz) * vn * 0.006f);
                    if (hit > 9) c.gripK = std::min(c.gripK, 0.55f);
                }
                if (i == 0 && (c.driven || c.hoon) && !c.wrecked && (in.throttle > 0.3f || fabsf(in.steer) > 0.3f)) {   // nose against a wall: she comes round along it instead of sitting there pushing. The stick says which way; if it doesn't, whichever's nearer
                    const float hx = sinf(c.h), hz = cosf(c.h), into = -(hx * nxn + hz * nzn); float tx = -nzn, tz = nxn; const float side = fabsf(in.steer) > 0.3f ? (tx * -cosf(c.h) + tz * sinf(c.h)) * in.steer : tx * hx + tz * hz;
                    if (into > 0.05f && (fabsf(in.steer) > 0.3f || into < 0.93f)) { if (side < 0) { tx = -tx; tz = -tz; } const float off = wrapAngle(atan2f(tx, tz) - c.h), step = (1.2f + 2.6f * std::min(1.f, into * 1.4f)) * dt; c.h = wrapAngle(c.h + clampf(off, -step, step)); }
                }
            }
            carCircles(c, circ, r);
        }
    }
    float tp = c.air ? c.pitch : -atanf(slope);
    c.pitch = lerpf(c.pitch, tp, clampf(8 * dt, 0, 1));
    c.roll = lerpf(c.roll, clampf(-vr * 0.02f, -0.12f, 0.12f), clampf(6 * dt, 0, 1));
    if ((c.driven || c.hoon) && !c.air) { c.pitch += (tp + c.nose - c.pitch) * clampf(18 * dt, 0, 1); c.roll = c.lean; }
}
void cornerTest(int type) {   // how much road a right angle takes: stick only, and with a tug on the handbrake
    const Car keep = cars[P.car]; noWalls = true; const float dt = 1 / 60.f; printf("CORNER %-11s", CAR_TYPES[type].name);
    for (float v : {10.f, 18.f, 26.f, 34.f}) { if (v > CAR_TYPES[type].top * 0.9f) continue; printf(" | %2.0f:", v); for (int how = 0; how < 3; how++) { Car c; c.type = type; c.driven = c.hasDriver = true; c.x = keep.x; c.z = keep.z; c.y = keep.y; c.vz = v; c.h = 0; c.eng = 1; float x = 0, z = 0, st = 0, t = 0, end = 0, path = 0; for (; t < 4; t += dt) {
        st = std::min(1.f, st + 12 * dt); CarInput in = {1, 0, st * (0.62f + 0.38f * st), how == 1 && t > 0.05f && t < 0.30f}; if (how == 2) { in.throttle = t > 0.35f; in.brake = t < 0.35f; } updateCar(c, in, dt); x += c.x - keep.x; z += c.z - keep.z; c.x = keep.x; c.z = keep.z; c.y = keep.y; c.air = false; path = fabsf(wrapAngle(atan2f(c.vx, c.vz))); if (path > PI / 2 - 0.08f) { end = sqrtf(c.vx * c.vx + c.vz * c.vz); break; } }
        printf(" %s%.1fs %2.0fm>%2.0f", how == 1 ? "X " : how == 2 ? "L " : "", t, z, end); } }
    printf("\n"); noWalls = false; cars[P.car] = keep;
}
void driveTest(int type) {
    const Car keep = cars[P.car]; noWalls = true; const float dt = 1 / 30.f; const CarType &t = CAR_TYPES[type];
    auto fresh = [&](float v) { Car c; c.type = type; c.driven = c.hasDriver = true; c.x = keep.x; c.z = keep.z; c.y = keep.y; c.vz = v; c.id = 0; c.sideways = keep.sideways; return c; }; auto pin = [&](Car &c) { c.x = keep.x; c.z = keep.z; c.y = keep.y; c.air = false; };
    Car c = fresh(0); float t60 = -1; for (int i = 0; i < 300; i++) { updateCar(c, {1, 0, 0, false}, dt); pin(c); if (t60 < 0 && carSpeed(c) > t.top * 0.6f) t60 = i * dt; } float topv = carSpeed(c); c = fresh(25); float d = 0, dip = 0; while (carSpeed(c) > 0.6f && d < 200) { updateCar(c, {0, 1, 0, false}, dt); d += carSpeed(c) * dt; dip = std::max(dip, c.nose); pin(c); }
    printf("DRIVE %-9s 0-60%% %.1fs top %.0f stop from 25: %.0f m dip %.2f |", t.name, t60, topv, d, dip);
    c = fresh(22); float maxA = 0, h0 = 0, turned = 0, exitT = 0; for (int i = 0; i < 90; i++) { h0 = c.h; updateCar(c, {1, 0, i < 60 ? 1.f : -0.6f, i < 10}, dt); turned += wrapAngle(c.h - h0); pin(c); float a = fabsf(wrapAngle(c.h - atan2f(c.vx, c.vz))); maxA = std::max(maxA, a); if (i == 59) printf(" flick+gas 2s: angle %.0f max %.0f turned %.0f speed %.0f lean %.2f |", a * 57.3f, maxA * 57.3f, turned * 57.3f, sqrtf(c.vx * c.vx + c.vz * c.vz), c.lean); if (i >= 60 && c.drift > 0) exitT = (i - 59) * dt; }
    printf(" out in %.1fs", exitT); c = fresh(22); maxA = turned = 0; for (int i = 0; i < 60; i++) { h0 = c.h; updateCar(c, {0, 0, 1, true}, dt); turned += wrapAngle(c.h - h0); pin(c); maxA = std::max(maxA, fabsf(wrapAngle(c.h - atan2f(c.vx, c.vz)))); } printf(" | held no gas: max %.0f turned %.0f speed %.0f", maxA * 57.3f, turned * 57.3f, sqrtf(c.vx * c.vx + c.vz * c.vz));
    c = fresh(20); turned = 0; maxA = 0; for (int i = 0; i < 30; i++) { h0 = c.h; updateCar(c, {0.6f, 0, 1, false}, dt); turned += wrapAngle(c.h - h0); pin(c); maxA = std::max(maxA, fabsf(wrapAngle(c.h - atan2f(c.vx, c.vz)))); } printf(" | plain turn 1s: %.0f slip %.0f drift %d", turned * 57.3f, maxA * 57.3f, c.drift > 0);
    printf("\n"); c = fresh(20); maxA = 0; int on = 0; auto angOf = [&]() { return fabsf(wrapAngle(c.h - atan2f(c.vx, c.vz))) * 57.3f; }; auto go = [&](CarInput in) { const float a = c.h; updateCar(c, in, dt); turned += wrapAngle(c.h - a); pin(c); on += c.drift > 0; maxA = std::max(maxA, angOf()); };
    for (int i = 0; i < 45; i++) go({1, i >= 3 && i < 7 ? 1.f : 0.f, 1, false}); printf("SLIDE %-9s dab of brake %d frames %.0f |", t.name, on, maxA); c = fresh(10); on = 0; maxA = 0; for (int i = 0; i < 60; i++) go({1, 0, 1, i < 10}); printf(" slow %d frames %.0f |", on, maxA);
    // the lesson: off the gas, turn in, hold the handbrake; let it go, steer the other way, short presses; then straighten up and floor it
    c = fresh(23); on = 0; maxA = 0; turned = 0; for (int i = 0; i < 5; i++) go({0, 0, 0, false}); for (int i = 0; i < 13; i++) go({0, 0, 1, true}); const float a1 = angOf(), t1 = turned; for (int i = 0; i < 5; i++) go({0, 0, 0, false}); float lo = 999, hi = 0; for (int i = 0; i < 48; i++) { go({i % 10 < 4 ? 1.f : 0.f, 0, -0.8f, false}); if (i > 6) lo = std::min(lo, angOf()), hi = std::max(hi, angOf()); }
    const float t2 = turned; const int heldOn = on; int out = 0; for (int i = 0; i < 30; i++) { go({1, 0, 0, false}); if (angOf() > 6) out = i + 1; } printf(" lesson: brake %.0f then %.0f to %.0f for %d frames, turned %.0f %.0f %.0f, straight in %.1fs at %.0f |", a1, lo, hi, heldOn, -t1 * 57.3f, -t2 * 57.3f, -turned * 57.3f, out * dt, carSpeed(c));
    c = fresh(23); on = 0; for (int i = 0; i < 13; i++) go({0, 0, 1, true}); on = 0; for (int i = 0; i < 45; i++) go({0, 0, -0.8f, false}); printf(" no gas %d |", on); c = fresh(23); for (int i = 0; i < 13; i++) go({0, 0, 1, true}); on = 0; for (int i = 0; i < 45; i++) go({1, 0, -0.8f, false}); printf(" flat out %d |", on); c = fresh(23); turned = 0; for (int i = 0; i < 75; i++) go({1, 0, 1, true}); printf(" too much: turned %.0f |", -turned * 57.3f); c = fresh(0); turned = 0; for (int i = 0; i < 90; i++) go({1, 0, 1, true}); printf(" donut 3s: turned %.0f speed %.1f\n", -turned * 57.3f, carSpeed(c)); noWalls = false;
}
#ifndef __vita__
void blockTest(int type) {   // test harness: out of a corner, down one block flat out, and back to corner speed. How much of the block's left? And how tight will she go at 25?
    const Car keep = cars[P.car]; noWalls = true; const float dt = 1 / 60.f; Car c; c.type = type; c.driven = c.hasDriver = true; c.x = keep.x; c.z = keep.z; c.y = keep.y; c.vz = 15; c.eng = 1; auto go = [&](CarInput in) { updateCar(c, in, dt); c.x = keep.x; c.z = keep.z; c.y = keep.y; c.air = false; return hypotf(c.vx, c.vz) * dt; };
    float d = 0; while (d < 60) d += go({1, 0, 0, false}); const float top = carSpeed(c); float b = 0; while (carSpeed(c) > 15 && b < 200) b += go({0, 1, 0, false}); c.h = 0; c.vx = 0; c.vz = 25; c.yawV = 0; c.brk = 0; float turned = 0, run = 0; for (int i = 0; i < 90 && turned < PI / 2; i++) { const float a = atan2f(c.vx, c.vz); run += go({0.35f, 0, 1, false}); turned += fabsf(wrapAngle(atan2f(c.vx, c.vz) - a)); }
    printf("BLOCK %-11s after 60 m: %.0f  back to 15 in %.0f m  corner at 25: %.0f m round, out at %.0f\n", CAR_TYPES[type].name, top, b, run / std::max(turned, 0.01f), carSpeed(c)); noWalls = false;
}
void driftHold(int type) {   // test harness: the way people really do it, frame by frame. Looks for the nose stopping in the middle of a corner
    static const char *N[] = {"held all the way", "tap then stick", "0.8s then stick", "stick only", "held, gas off", "stop and go", "held, swap sides"};
    for (int sc = 0; sc < 7; sc++) for (int v0 = 10; v0 <= 40; v0 += 6) {
        Car c; c.type = type; c.driven = c.hasDriver = true; c.vz = (float)v0; c.eng = 1; c.x = P.x; c.z = P.z; c.y = world::height(P.x, P.z); const Car keep = c; noWalls = true; const float dt = 1 / 60.f; float h0 = c.h, sum = 0, stall = 0, worst = 0, at = 0, vAt = 0; char line[400]; int n = 0; bool d0 = false; int ends = 0;
        for (int i = 0; i < 180; i++) { const float t = i * dt; CarInput in = {1, 0, 1, false}; if (sc == 0) in.handbrake = true; if (sc == 1) in.handbrake = t < 0.15f; if (sc == 2) in.handbrake = t < 0.8f; if (sc == 4) { in.handbrake = true; in.throttle = 0; } if (sc == 5) in.handbrake = fmodf(t, 0.7f) < 0.3f; if (sc == 6) { in.handbrake = true; in.steer = t < 1.2f ? 1 : -1; }
            updateCar(c, in, dt); c.x = keep.x; c.z = keep.z; c.y = keep.y; c.air = false; const float w = fabsf(wrapAngle(c.h - h0)) / dt, sp = sqrtf(c.vx * c.vx + c.vz * c.vz); h0 = c.h; sum += w * dt; if (d0 && c.drift <= 0) ends++; d0 = c.drift > 0;
            if (t > 0.35f && w < 0.45f && sp > 4) { stall += dt; if (stall > worst) { worst = stall; at = t; vAt = sp; } } else stall = 0; if (i % 12 == 0 && n < 380) n += snprintf(line + n, sizeof line - n, "%s%.0f/%.1f", c.drift > 0 ? "*" : " ", sp, w); }
        printf("DH %d %-16s v%d turned %.0f ends %d stall %.2fs at %.1fs v%.0f |%s\n", type, N[sc], v0, sum * 57.3f, ends, worst, at, vAt, line); }
    noWalls = false;
}
void driftMap(int type) {   // test harness: where a slide goes and which way she's pointing, for plotting
    const Car keep = cars[P.car]; noWalls = true; const float dt = 1 / 60.f;
    for (int sc = 0; sc < 4; sc++) for (int v0 : {15, 22, 30, 38, 46}) { if (v0 > CAR_TYPES[type].top) continue; Car c; c.type = type; c.driven = c.hasDriver = true; c.x = keep.x; c.z = keep.z; c.y = keep.y; c.vz = (float)v0; float X = 0, Z = 0;
        for (int i = 0; i < 240; i++) { const float t = i * dt; CarInput in = {1, 0, 0, false}; if (sc == 0) { in.steer = t < 2 ? 1 : 0; in.handbrake = t < 0.33f; } else if (sc == 1) { in.steer = t < 2 ? 1 : 0; } else if (sc == 2) { in.steer = t < 2 ? 0.45f : 0; in.handbrake = t < 0.33f; } else { in.steer = t < 0.5f ? 1 : t < 1.5f ? -0.5f : 0; in.handbrake = t < 0.25f; in.throttle = 0.7f; }
            updateCar(c, in, dt); X += c.x - keep.x; Z += c.z - keep.z; c.x = keep.x; c.z = keep.z; c.y = keep.y; c.air = false; const float sp = sqrtf(c.vx * c.vx + c.vz * c.vz); if (i % 6 == 0) printf("DM %d %d %d %.2f %.2f %.2f %.3f %.3f %.2f %d\n", type, sc, v0, t, X, Z, c.h, sp > 1 ? wrapAngle(c.h - atan2f(c.vx, c.vz)) : 0.f, sp, c.drift > 0); } }
    noWalls = false;
}
#endif
// CTW-style ink outline: a black copy of the body, a touch wider and longer, drawn first (depth writes off).
// Outline and body share one VBO per type/colour: the outline's scale is baked in, so a car is one bind + two ranges.
struct CarMesh { Mesh m; int nOut = 0, nWheel = 0; };
static std::map<int, CarMesh> combo;
static int paintOf(const Car &c) {   // which of its colours it is: some only come in one, and there's no sense building that ten times
    switch (c.type) { case CAR_CABBIE: case CAR_CRUISER: case CAR_AMBULANCE: return 0; case CAR_ENGINE: return c.color == 11 ? 11 : 0; }
    if (c.color == 10) return 10; switch (c.type) { case CAR_WAYNO: return 0; case CAR_VIRTUE: case CAR_SHUTTLE: return c.color % 5; case CAR_LANDLORD: return c.color % 4; } return c.color % 10;
}
static int comboKey(const Car &c) { return c.type * 16 + (c.wrecked ? 15 : (c.cop && c.type == CAR_MULE) ? (c.unit == 3 ? 13 : 14) : paintOf(c)); }
static void shape(const Car &c, VtxVec &o, int &nOut, int &nWheel) {   // the ink, then the car
    const CarType &t = BASE[c.type]; MeshBuilder out; s_plain = true; build(out, c.type, rgb(0, 0, 0)); s_plain = false; const float sx = 1 + 0.22f / t.wid, sz = 1 + 0.22f / t.len;
    for (auto &v : out.v) { v.r = 12; v.g = 8; v.b = 20; v.a = 255; v.x *= sx; v.y -= 0.03f; v.z *= sz; }
    MeshBuilder body; build(body, c.type, carColor(c)); nOut = (int)out.v.size(); nWheel = s_nWheel; out.v.insert(out.v.end(), body.v.begin(), body.v.end()); o.swap(out.v);
}
#include "bikes.inc"
static const CarMesh &comboFor(const Car &c) {
    const int key = comboKey(c); auto it = combo.find(key); if (it != combo.end()) return it->second;
    CarMesh &cm = combo[key]; VtxVec o; shape(c, o, cm.nOut, cm.nWheel); cm.m.upload(o.data(), (int)o.size());
    return cm;
}
void warmCar(const Car &c) { if (isBike(c.type)) bikeFor(c); else if (c.type != CAR_TRAM) comboFor(c); }   // built before anybody's looking
// ---------------------------------------------------------------- crash damage: the metal bends where it was hit
void addDent(Car &c, float wx, float wz, float hit) {
    if (isBoat(c.type) || c.type == CAR_TRAM || isBike(c.type) || hit < 4) return;
    const float q_ = 1 / carScale(c.type); float dx = (wx - c.x) * q_, dz = (wz - c.z) * q_, s = sinf(c.h), k = cosf(c.h), W = BASE[c.type].wid / 2, L = BASE[c.type].len / 2;
    float x = clampf(dx * k - dz * s, -W, W), z = clampf(dx * s + dz * k, -L, L);
    if (W - fabsf(x) < L - fabsf(z)) x = x > 0 ? W : -W; else z = z > 0 ? L : -L;   // out to the skin
    int add = (int)clampf((hit - 3) * 2.4f, 5, 34), at = -1; float near = 0.8f;
    for (int i = 0; i < c.nDent; i++) { float d = fabsf(c.dent[i].x * 0.05f - x) + fabsf(c.dent[i].z * 0.05f - z); if (d < near) { near = d; at = i; } }
    if (at < 0) {
        if (c.nDent < 6) at = c.nDent++; else { at = 0; for (int i = 1; i < 6; i++) if (c.dent[i].d < c.dent[at].d) at = i; if (c.dent[at].d > add) return; }   // full: the smallest gives way
        c.dent[at] = {(int8_t)lroundf(x * 20 > 127 ? 127 : x * 20 < -127 ? -127 : x * 20), (int8_t)clampf(roundf(z * 20), -127, 127), 13, 0}; c.dentVer++;
    }
    int d = std::min(58, c.dent[at].d + add); if (d > c.dent[at].d + 2) { c.dent[at].d = (uint8_t)d; c.dentVer++; }
}
void fixDents(Car &c) { c.caps = 0; if (c.nDent) { c.nDent = 0; c.dentVer++; } }
static void bend(Vtx &v, const Car &c, bool ink) {
    float px = v.x, py = v.y, pz = v.z;
    for (int i = 0; i < c.nDent; i++) {
        const Dent &e = c.dent[i]; float ex = e.x * 0.05f, ez = e.z * 0.05f, dx = px - ex, dy = (py - e.y * 0.05f) * 0.75f, dz = pz - ez;
        float R = 0.62f + e.d * 0.019f, q = (dx * dx + dy * dy + dz * dz) / (R * R); if (q >= 1) continue;
        float n = (hash2((int)floorf(px * 14), (int)floorf(pz * 14), (int)floorf(py * 14)) & 255) / 255.f, f = (1 - q), w = f * e.d * 0.0125f * (0.55f + 0.9f * n);
        bool side = fabsf(ex) / BASE[c.type].wid > fabsf(ez) / BASE[c.type].len;
        if (side) v.x -= ex > 0 ? w : -w; else v.z -= ez > 0 ? w : -w;
        v.y += py > 0.7f ? w * (n - 0.35f) * 0.8f : -w * 0.12f;                 // lids and wings buckle upward
        if (ink) continue;
        float g = f * (0.35f + 0.65f * n) * std::min(1.f, e.d / 22.f);          // scraped to primer and bare metal
        bool glass = v.b > v.r + 24 && v.b > v.g + 8 && py > 0.85f;
        RGB m = mix(rgb(v.r, v.g, v.b), glass ? rgb(214, 230, 240) : n > 0.72f ? rgb(168, 164, 172) : rgb(52, 46, 56), g * (glass ? 0.8f : 0.75f)); v.r = m.r; v.g = m.g; v.b = m.b;
    }
}
// long edges near a dent are split first, or there'd be nothing there to bend. The choice depends on the edge alone, so
// neighbouring triangles always agree and no cracks open up
static void cut(VtxVec &o, const Vtx &a, const Vtx &b, const Vtx &c, const Car &car, bool ink, int lvl) {
    auto len = [&](const Vtx &p, const Vtx &q) {
        float X = (p.x + q.x) / 2, Z = (p.z + q.z) / 2, l = sqrtf((p.x - q.x) * (p.x - q.x) + (p.y - q.y) * (p.y - q.y) + (p.z - q.z) * (p.z - q.z)); if (l < 0.42f) return 0.f;
        for (int i = 0; i < car.nDent; i++) { float ex = X - car.dent[i].x * 0.05f, ez = Z - car.dent[i].z * 0.05f, r = 0.8f + car.dent[i].d * 0.015f + l / 2; if (ex * ex + ez * ez < r * r) return l; } return 0.f; };
    float A = lvl ? len(a, b) : 0, B = lvl ? len(b, c) : 0, C = lvl ? len(c, a) : 0, m = std::max(A, std::max(B, C));
    if (m <= 0) { Vtx t[3] = {a, b, c}; for (Vtx &v : t) { bend(v, car, ink); o.push_back(v); } return; }
    const Vtx &p = A == m ? a : B == m ? b : c, &q = A == m ? b : B == m ? c : a, &r = A == m ? c : B == m ? a : b;
    Vtx h = p; h.x = (p.x + q.x) / 2; h.y = (p.y + q.y) / 2; h.z = (p.z + q.z) / 2; h.r = (uint8_t)((p.r + q.r) / 2); h.g = (uint8_t)((p.g + q.g) / 2); h.b = (uint8_t)((p.b + q.b) / 2);
    cut(o, p, h, r, car, ink, lvl - 1); cut(o, h, q, r, car, ink, lvl - 1);
}
// what a damaged copy is bent out of. The last dozen kinds anybody hit are kept; every kind there is would be eight megabytes
static const VtxVec &metalFor(const Car &c) {
    static struct Metal { int key = -1; unsigned used = 0; VtxVec v; } all[12]; static unsigned n = 0; const int key = comboKey(c); Metal *o = &all[0]; for (auto &q : all) { if (q.key == key) { q.used = ++n; return q.v; } if (q.used < o->used) o = &q; }
    int a, b; shape(c, o->v, a, b); o->key = key; o->used = ++n; return o->v;
}
struct Bent { CarMesh cm; uint32_t id = 0; int ver = -1, key = -1; int used = 0; };
static Bent bent[14]; static int bentFrame = 0, bentBudget = 0;
static const CarMesh &damagedMesh(const Car &c, const CarMesh &whole) {   // a private bent copy for cars near you; one rebuild a frame at most
    float dx = c.x - P.x, dz = c.z - P.z; int key = comboKey(c); Bent *b = 0, *old = &bent[0];
    for (auto &q : bent) { if (q.id == c.id) b = &q; if (q.used < old->used) old = &q; }
    if (b && b->ver == c.dentVer && b->key == key) { b->used = bentFrame; return b->cm; }
    if (dx * dx + dz * dz > 75 * 75 || bentBudget <= 0) { if (b && b->key == key) { b->used = bentFrame; return b->cm; } return whole; }
    if (!b) { if (old->used == bentFrame) return whole; b = old; }
    bentBudget--; b->id = c.id; b->ver = c.dentVer; b->key = key; b->used = bentFrame;
    static VtxVec o; o.clear(); const VtxVec &s = metalFor(c); int nw = whole.nWheel, no = whole.nOut;
    o.insert(o.end(), s.begin(), s.begin() + nw); for (int i = nw; i + 2 < no; i += 3) cut(o, s[i], s[i + 1], s[i + 2], c, true, 5);
    b->cm.nOut = (int)o.size(); b->cm.nWheel = nw;
    o.insert(o.end(), s.begin() + no, s.begin() + no + nw); for (int i = no + nw; i + 2 < (int)s.size(); i += 3) cut(o, s[i], s[i + 1], s[i + 2], c, false, 5);
    b->cm.m.upload(o.data(), (int)o.size());
    return b->cm;
}
// ---------------------------------------------------------------- doors. Each is a slab on a hinge with some weight: it's thrown open, bounces off its stop,
// and swings shut on its own when whoever had hold of it lets go. The Vela's go up instead of out, because of course they do
void swingDoor(Car &c, float side, float hold) { if (isBoat(c.type) || isBike(c.type) || c.type == CAR_TRAM || c.wrecked) return; const int i = side > 0 ? 0 : 1; if (c.doorA[i] < 0.02f && c.doorHold[i] <= 0) audio::door(false, c.x, c.z); c.doorHold[i] = std::max(c.doorHold[i], hold); }
void updateDoors(float dt) {
    if (dt <= 0) return;
    for (auto &c : cars) for (int i = 0; i < 2; i++) {
        float &a = c.doorA[i], &v = c.doorV[i]; if (a <= 0 && c.doorHold[i] <= 0) continue; const float sd = i ? -1.f : 1.f; if (c.doorHold[i] > 0) c.doorHold[i] -= dt; if (fabsf(carSpeed(c)) > 9 && c.doorHold[i] < 0.8f) c.doorHold[i] = 0;
        float left = std::min(dt, 0.06f); while (left > 0) {
            const float h = std::min(left, 0.0125f); left -= h; const bool open = c.doorHold[i] > 0; v += (open ? (1.0f - a) * 210.f - v * 15.f : -(26.f + 60.f * (1 - a)) - v * 4.f) * h; a += v * h;
            if (a > 1.07f) { a = 1.07f; v *= -0.35f; } if (a <= 0) { a = 0; if (v < -1.2f) { audio::door(true, c.x, c.z); c.leanV += sd * 0.30f; } v = 0; if (!open) break; }
        }
    }
}
static void panel(MeshBuilder &m, V3 a, V3 b, V3 c, V3 d, RGB q, float s) { if (s > 0) m.quad(a, b, c, d, q); else m.quad(b, a, d, c, q); }
void drawDoors(const Car &c) {
    if (c.doorA[0] < 0.01f && c.doorA[1] < 0.01f) return; const CarType &t = BASE[c.type]; Cab q = CAB[c.type]; const float L = t.len / 2, W = t.wid / 2;
    if (q.wb <= 0) { q.wb = q.wt = W; q.yb = t.hgt * 0.50f; q.yt = t.hgt * 0.86f; q.b1 = L - 0.55f; q.t1 = q.b1; q.mid = q.b1 - 1.25f; }
    RGB col = c.type == CAR_CRUISER && c.cop && !c.unit ? carColor(c) : carColor(c); const RGB dark = rgb(20, 17, 25), trim = rgb(58, 52, 62), seat = rgb(112, 74, 58), seatL = rgb(150, 104, 80), glass = rgb(92, 122, 158), sky = rgb(150, 182, 214), chrome = rgb(214, 216, 224);
    glDisable(GL_TEXTURE_2D);
    for (int i = 0; i < 2; i++) {
        const float a = c.doorA[i], s = i ? -1.f : 1.f; if (a < 0.01f) continue; const float z1 = q.b1 - 0.04f, z0 = std::min(q.mid, z1 - 0.8f), D = z1 - z0, y0 = c.type == CAR_ENGINE ? 0.75f : 0.31f, ym = y0 + (q.yb - y0) * 0.45f;
        const float px[4] = {W * 0.91f, W, W * 0.985f, q.wb}, py[4] = {y0, ym, q.yb - 0.10f, q.yb};   // the shape of the flank, sill to window
        MeshBuilder h; auto O = [&](float x, float y, float z) { return V3{s * x, y, z}; };
        // the hole it leaves: a dark cabin, a seat, a steering wheel, and the light that comes on when you open a door
        for (int k = 0; k < 3; k++) panel(h, O(px[k] + 0.014f, py[k], z1), O(px[k] + 0.014f, py[k], z0), O(px[k + 1] + 0.014f, py[k + 1], z0), O(px[k + 1] + 0.014f, py[k + 1], z1), k ? dark : trim, s);
        const float tz1 = q.t1 - 0.06f, tz0 = lerpf(z0, tz1, 0.12f); panel(h, O(q.wb + 0.014f, q.yb, z1), O(q.wb + 0.014f, q.yb, z0), O(q.wt + 0.014f, q.yt - 0.03f, tz0), O(q.wt + 0.014f, q.yt - 0.03f, tz1), rgb(46, 38, 44), s);
        { const float sx = W + 0.020f, b0 = z0 + D * 0.06f, b1 = z0 + D * 0.62f, cy = lerpf(y0, q.yb, 0.62f); panel(h, O(sx, y0 + 0.10f, b1), O(sx, y0 + 0.10f, b0), O(sx, cy, b0), O(sx, cy, b1), seat, s); panel(h, O(sx + 0.003f, cy - 0.09f, b1), O(sx + 0.003f, cy - 0.09f, b0), O(sx, cy, b0), O(sx, cy, b1), seatL, s);   // cushion
          panel(h, O(sx + 0.002f, cy - 0.02f, b0 + D * 0.20f), O(sx + 0.002f, cy - 0.02f, b0), O(q.wb + 0.020f, q.yb + 0.16f, b0 - 0.02f), O(q.wb + 0.020f, q.yb + 0.16f, b0 + D * 0.13f), seatL, s);                                   // back
          if (s > 0) { const float wz = z0 + D * 0.80f, wy = q.yb - 0.02f; panel(h, O(sx + 0.004f, wy - 0.16f, wz + 0.03f), O(sx + 0.004f, wy - 0.16f, wz - 0.02f), O(sx + 0.004f, wy + 0.08f, wz - 0.09f), O(sx + 0.004f, wy + 0.08f, wz - 0.04f), rgb(18, 16, 20), s); } }
        glPushMatrix(); drawArrays(h.v.data(), (int)h.v.size());
        // the door itself, about its hinge at the front edge
        M4 m = c.type == CAR_VELA || c.type == CAR_RAGAZZA ? m4trans(s * W, q.yb - 0.18f, z1) * m4rotz(-s * a * 0.16f) * m4rotx(a * 1.02f) * m4trans(0, -(q.yb - 0.18f), 0) : m4trans(s * W, 0, z1) * m4roty(-s * a * 1.18f); glMultMatrixf(m.m);
        MeshBuilder d; auto P = [&](float x, float y, float z) { return V3{s * (x - W), y, z}; }; const float in = 0.085f;
        for (int k = 0; k < 3; k++) {   // outside, shaded like the flank it came off; inside, a trim panel
            const float K0 = k == 0 ? 0.66f : k == 1 ? 0.92f : 1.10f, K1 = k == 0 ? 0.92f : k == 1 ? 1.10f : 1.02f; V3 A = P(px[k] + 0.012f, py[k], -0.01f), B = P(px[k] + 0.012f, py[k], -D), C = P(px[k + 1] + 0.012f, py[k + 1], -D), E = P(px[k + 1] + 0.012f, py[k + 1], -0.01f);
            if (s > 0) face(d, A, B, C, E, col, K0, K0, K1, K1); else face(d, B, A, E, C, col, K0, K0, K1, K1);
            panel(d, P(px[k] - in, py[k], -D), P(px[k] - in, py[k], -0.01f), P(px[k + 1] - in, py[k + 1], -0.01f), P(px[k + 1] - in, py[k + 1], -D), k == 1 ? trim : rgb(40, 36, 46), s);
            for (int e = 0; e < 2; e++) { const float z = e ? -D : -0.01f; V3 a1 = P(px[k] + 0.012f, py[k], z), b1 = P(px[k] - in, py[k], z), c1 = P(px[k + 1] - in, py[k + 1], z), d1 = P(px[k + 1] + 0.012f, py[k + 1], z); d.quad(a1, b1, c1, d1, dark); d.quad(b1, a1, d1, c1, dark); }
        }
        panel(d, P(px[3] + 0.012f, q.yb, -0.01f), P(px[3] + 0.012f, q.yb, -D), P(px[3] - in, q.yb, -D), P(px[3] - in, q.yb, -0.01f), shade(col, 0.8f), s);   // its top edge, which is what you see from up there
        auto box_ = [&](float x0, float y0_, float z0_, float x1, float y1, float z1_, RGB k) { d.box(std::min(s * (x0 - W), s * (x1 - W)), y0_, z0_, std::max(s * (x0 - W), s * (x1 - W)), y1, z1_, k); };
        box_(px[1] - in - 0.09f, ym + 0.02f, -D * 0.78f, px[1] - in, ym + 0.09f, -D * 0.30f, seat); box_(px[2] - in - 0.03f, q.yb - 0.16f, -D * 0.42f, px[2] - in, q.yb - 0.12f, -D * 0.28f, chrome);   // arm rest, handle inside
        box_(px[1] + 0.01f, q.yb - 0.23f, -D + 0.06f, px[1] + 0.035f, q.yb - 0.18f, -D + 0.26f, chrome);   // handle outside
        {   // window: a thin frame leaning in with the cabin, and the glass, unless somebody's been at it
            const float T1 = tz1 - z1, T0 = tz0 - z1, yt = q.yt - 0.03f; const bool gone = c.glass & (s > 0 ? 1 : 2); auto bar = [&](V3 p0, V3 p1, float w) { V3 o = {s * 0.02f, 0, 0}, z = {0, 0, w}, u = {0, w, 0}; const bool up = fabsf(p1.y - p0.y) > fabsf(p1.z - p0.z); V3 n = up ? z : u; for (int k = -1; k <= 1; k += 2) { V3 e = o * (float)k; d.quad(p0 + e - n, p0 + e + n, p1 + e + n, p1 + e - n, col); d.quad(p0 + e + n, p0 + e - n, p1 + e - n, p1 + e + n, col); } };
            bar(P(q.wb, q.yb, -0.03f), P(q.wt, yt, T1), 0.026f); bar(P(q.wb, q.yb, -D + 0.02f), P(q.wt, yt, T0), 0.026f); bar(P(q.wt, yt, T1), P(q.wt, yt, T0), 0.026f);
            if (!gone) for (int k = 0; k < 2; k++) { V3 A = P(q.wb, q.yb, -0.04f), B = P(q.wb, q.yb, -D + 0.03f), C = P(q.wt, yt, T0), E = P(q.wt, yt, T1); Vtx v[4]; V3 pp[4] = {A, B, C, E}; for (int j = 0; j < 4; j++) { const RGB g = j < 2 ? glass : sky; v[j] = {pp[j].x, pp[j].y, pp[j].z, 0, 0, g.r, g.g, g.b, 255}; } static const int I[2][6] = {{0, 1, 2, 0, 2, 3}, {0, 2, 1, 0, 3, 2}}; for (int j : I[k]) d.v.push_back(v[j]); }
        }
        { MeshBuilder o; o.v = d.v; for (auto &v : o.v) { v.r = 12; v.g = 8; v.b = 20; } M4 g = m4trans(0, y0 + (q.yb - y0) * 0.5f, -D / 2) * m4scale3(1.5f, 1.05f, 1.06f) * m4trans(0, -(y0 + (q.yb - y0) * 0.5f), D / 2); glPushMatrix(); glMultMatrixf(g.m); glDepthMask(GL_FALSE); drawArrays(o.v.data(), (int)o.v.size()); glDepthMask(GL_TRUE); glPopMatrix(); }   // ink round it
        drawArrays(d.v.data(), (int)d.v.size()); glPopMatrix();
    }
}
static void drawRiders(const Car &c);
// ---- hydraulics: pumps and batteries where the spare wheel was. Each end goes up on its own and comes down the way things do
void hop(Car &c, float front, float back, float side) {   // one after another and they get higher
    const float k[3] = {front, back, fabsf(side)}; if (c.hopT <= 0) c.hops = 0; bool any = false;
    for (int e = 0; e < 3; e++) if (k[e] > 0 && c.hopY[e] < 0.5f && c.hopV[e] < 1) { c.hopV[e] = ((e == 2 ? 5.2f : 6.8f) + std::min<int>(c.hops, 4) * (e == 2 ? 0.35f : 0.8f)) * k[e]; if (e == 2) c.hopS = side < 0 ? -1.f : 1.f; any = true; }
    if (any) { c.hopN = 1; c.hopT = 1.1f; c.hops++; audio::pump(true, c.x, c.z); }
}
void hydraulics(float dt) {
    static float beat = 0; static int n = 0; beat += dt; if (beat > 0.52f) { beat = 0; n++; for (auto &c : cars) if (c.type == CAR_SUAVE && c.ai == AI_TRAFFIC && c.hasDriver && !c.driven && fabsf(c.vx) + fabsf(c.vz) < 0.25f && c.health > 40 && c.panicT <= 0 && (c.x - P.x) * (c.x - P.x) + (c.z - P.z) * (c.z - P.z) < 45 * 45 && ((n + (int)c.id * 3) % 11) < 6) hop(c, (n + c.id) & 1 ? 0.9f : 0.f, (n + c.id) & 1 ? 0.f : 0.9f); }   // and at the lights, while they're waiting
    for (auto &c : cars) { if (!c.hopN) continue; bool up = false; c.hopT -= dt; for (int e = 0; e < 3; e++) { if (c.hopY[e] <= 0 && c.hopV[e] <= 0) continue; c.hopV[e] -= 19.f * dt; c.hopY[e] += c.hopV[e] * dt; if (c.hopY[e] <= 0) { const float v = -c.hopV[e]; c.hopY[e] = 0; c.hopV[e] = v > 2.4f ? v * 0.24f : 0; if (v > 2.4f) { audio::pump(false, c.x, c.z); if (c.driven) shakeCamera(0.02f * v / 7); } } up |= c.hopY[e] > 0 || c.hopV[e] > 0; } if (!up && c.hopT <= 0) c.hopN = 0; }
}
M4 stance(const Car &c) {   // where it is and how it's sitting
    if (isBoat(c.type)) return m4trans(c.x, c.y + (c.type == CAR_SPEEDER ? 0.22f : 0.10f) + fabsf(sinf(c.pitch)) * CAR_TYPES[c.type].len * 0.45f, c.z) * m4roty(c.h) * m4rotx(c.pitch) * m4rotz(c.roll) * m4scale(carScale(c.type));
    if (!c.hopN) return m4trans(c.x, c.y, c.z) * m4roty(c.h) * m4rotx(c.pitch) * m4rotz(c.roll) * m4scale(carScale(c.type));
    const CarType &t = CAR_TYPES[c.type]; return m4trans(c.x, c.y + (c.hopY[0] + c.hopY[1] + c.hopY[2]) * 0.5f, c.z) * m4roty(c.h) * m4rotx(c.pitch - atan2f(c.hopY[0] - c.hopY[1], t.len * 0.68f)) * m4rotz(c.roll + c.hopS * atan2f(c.hopY[2], t.wid)) * m4scale(carScale(c.type));
}
void drawCar(const Car &c) {
    if (isBike(c.type)) { drawBike(c); return; }
    M4 m = stance(c);
    glPushMatrix(); glMultMatrixf(m.m);
    const CarMesh &whole = comboFor(c), &cm = c.nDent ? damagedMesh(c, whole) : whole;
    cm.m.bind();
    int w = c.wheelsLive ? cm.nWheel : 0;   // live wheels are drawn separately, all cars in one batch
    glDepthMask(GL_FALSE); cm.m.drawRange(w, cm.nOut - w); glDepthMask(GL_TRUE);
    cm.m.drawRange(cm.nOut + w, cm.m.n - cm.nOut - w);
    Mesh::unbind();
    if (c.glass && CAB[c.type].wb > 0) {   // a side window that isn't there any more: a hole, and teeth of glass round the edge
        const Cab &q = CAB[c.type]; MeshBuilder h; for (int k = 0; k < 2; k++) if (c.glass & (1 << k)) {
            float s = k ? -1.f : 1.f, e = 0.016f; auto P = [&](float u, float v, float o) { float z0 = lerpf(q.mid + 0.06f, q.mid + 0.05f, v), z1 = lerpf(q.b1 - 0.12f, q.t1 - 0.08f, v); return V3{s * (lerpf(q.wb, q.wt, v) + o), lerpf(q.yb + 0.03f, q.yt - 0.03f, v), lerpf(z0, z1, u)}; };
            auto two = [&](V3 a, V3 b, V3 c2, RGB col) { h.tri(a, b, c2, col); h.tri(b, a, c2, col); }; two(P(0, 0, e), P(1, 0, e), P(1, 1, e), rgb(20, 18, 26)); two(P(0, 0, e), P(1, 1, e), P(0, 1, e), rgb(20, 18, 26));
            static const float T[7][3] = {{0.02f, 0.2f, 0.42f}, {0.2f, 0.36f, 0.24f}, {0.38f, 0.6f, 0.5f}, {0.62f, 0.76f, 0.2f}, {0.78f, 0.98f, 0.55f}, {0.1f, 0.3f, -0.35f}, {0.55f, 0.85f, -0.3f}};
            for (auto &t : T) { bool top = t[2] < 0; float v0 = top ? 1.f : 0.f; two(P(t[0], v0, e * 2), P(t[1], v0, e * 2), P((t[0] + t[1]) / 2 + 0.03f, top ? 1 + t[2] : t[2], e * 2), rgb(176, 214, 236)); } }
        drawArrays(h.v.data(), (int)h.v.size());
    }
    if (c.wheelsLive) drawRiders(c);
    drawDoors(c); glPopMatrix();
}
#include "riders.inc"
static int s_guest = 0; static RGB s_gHair, s_gTop; void setGuest(int where, RGB hair, RGB top) { s_guest = where; s_gHair = hair; s_gTop = top; }   // somebody who isn't one of yours: 1 up front, 2 asleep in the back
void setRiders(int driver, int beside) { riders[0] = (int8_t)driver; riders[1] = (int8_t)beside; }   // which sisters are in your car: -1 nobody
// Shooting out of the window: a sleeve, a hand and whatever's in it, on whichever side you're pointing. It comes back in to reload
static struct { float out = 0, h = 0, side = 1, kick = 0; int gun = 0; } arm; static float grooveT = 0, groove = 0, dialK = 0;
void armPose(bool aiming, float aimH, int gun, bool busy, bool fired, float dt) {
    if (aiming) { arm.gun = gun; arm.h = arm.out < 0.05f ? aimH : arm.h + wrapAngle(aimH - arm.h) * clampf(18 * dt, 0, 1); } const float want = aiming ? busy ? 0.30f : 1.f : 0.f; arm.out += (want - arm.out) * clampf((want > arm.out ? 13 : 10) * dt, 0, 1); arm.kick = fired ? 1 : std::max(0.f, arm.kick - dt * 9);
}
void radioPose(bool on, float dial, float dt) { groove = approach(groove, on ? 1.f : 0.f, 2 * dt); dialK = approach(dialK, dial > 0 ? 1.f : 0.f, 6 * dt); grooveT += dt * 2 * PI * 1.9f; }
V3 armRoot(const Car &c, float aimH) {   // where that window is: shots start there
    const Cab &q = CAB[c.type]; if (q.wb <= 0) return {c.x, c.y + 1.9f, c.z}; const float a = wrapAngle(aimH - c.h), s = fabsf(sinf(a)) < 0.12f ? arm.side : sinf(a) > 0 ? 1.f : -1.f, z = ((q.mid + q.b1) / 2 - 0.1f) * carScale(c.type), x = s * q.wb * carScale(c.type); return {c.x + cosf(c.h) * x + sinf(c.h) * z, c.y + 1.9f, c.z - sinf(c.h) * x + cosf(c.h) * z};
}
static void limb(MeshBuilder &m, V3 a, V3 b, float r, RGB c) {   // a square bar from one point to another
    const V3 f = norm(b - a), s = norm(cross(fabsf(f.y) > 0.9f ? v3(1, 0, 0) : v3(0, 1, 0), f)), u = cross(f, s); V3 p[8]; for (int i = 0; i < 4; i++) { const float x = i == 0 || i == 3 ? -r : r, y = i < 2 ? -r : r; p[i] = a + s * x + u * y; p[i + 4] = b + s * x + u * y; }
    auto q = [&](int i, int j, int k, int l, RGB t) { m.tri(p[i], p[j], p[k], t); m.tri(p[i], p[k], p[l], t); }; const RGB d = mix(c, rgb(0, 0, 0), 0.28f), e = mix(c, rgb(0, 0, 0), 0.14f); q(3, 2, 6, 7, c); q(0, 4, 5, 1, d); q(1, 5, 6, 2, e); q(0, 3, 7, 4, e); q(4, 7, 6, 5, e); q(0, 1, 2, 3, e);
}
static void drawArm(const Car &c, const Cab &q, RGB sleeve) {
    if (arm.out < 0.04f || arm.gun <= 0) return; const float a = wrapAngle(arm.h - c.h), sn = sinf(a), cs = cosf(a); if (fabsf(sn) > 0.12f) arm.side = sn > 0 ? 1.f : -1.f; const float s = arm.side, k = arm.out;
    const V3 w = {s * (q.wb - 0.10f), lerpf(q.yb, q.yt, 0.30f), (q.mid + q.b1) / 2 - 0.1f}, el = w + v3(s * 0.34f * k, 0.06f, 0.05f * cs), dir = norm(v3(sn, 0.10f * arm.kick + (1 - k) * 0.9f, cs)), hd = el + dir * ((0.52f - 0.10f * arm.kick) * k); if (k < 0.12f) return;
    const float gl = arm.gun == 3 ? 0.95f : arm.gun == 2 ? 0.62f : 0.42f; for (int pass = 0; pass < 2; pass++) { MeshBuilder m; const float o = pass ? 0 : 0.045f; const RGB ink = rgb(14, 10, 20); limb(m, w, el, 0.105f + o, pass ? sleeve : ink); limb(m, el, hd, 0.09f + o, pass ? sleeve : ink); limb(m, hd - dir * (0.02f + o), hd + dir * (0.10f + o), 0.075f + o, pass ? rgb(250, 226, 208) : ink); limb(m, hd + dir * 0.04f + v3(0, 0.05f, 0), hd + dir * (0.04f + gl + o) + v3(0, 0.05f, 0), 0.05f + o, pass ? rgb(58, 60, 70) : ink); if (!pass) glDepthMask(GL_FALSE); drawArrays(m.v.data(), (int)m.v.size()); if (!pass) glDepthMask(GL_TRUE); }
}
static int s_show = -1; void showRiders(int k) { s_show = k; }   // test harness: everybody in every car. 0 Neato and Nyx, 1 Val and Neato, 2 Nyx on her own; 3 up, the same with the cat
static void drawRiders(const Car &c) {
    const Panes &q = PANES[c.type]; if (q.fr.wb <= 0 || c.wrecked || P.hide) return; bool mine = P.car >= 0 && P.car < (int)cars.size() && &cars[P.car] == &c; if (s_show >= 0) { static const int8_t W[3][2] = {{0, 1}, {2, 0}, {1, -1}}; riders[0] = W[s_show % 3][0]; riders[1] = W[s_show % 3][1]; s_cat = s_show > 2; mine = s_show < 6; } else if (!c.hasDriver && !c.driven && !mine) return;
    static MeshBuilder m; m.v.clear(); const float lat = clampf(c.lean * 0.9f, -0.10f, 0.10f);
    // which windows are turned this way? No sense drawing anybody behind the others
    const float ex = hudEye.x - c.x, ez = hudEye.z - c.z, sn = sinf(c.h), cs = cosf(c.h), lz = ex * sn + ez * cs, lx = ex * cs - ez * sn, up = hudEye.y - c.y; auto faces = [&](float nx, float ny, float nz, float z) { return lx * nx + up * ny + (lz - z) * nz > 0; };
    const Pane &f = q.fr, &r = q.re, &d = q.sd; const bool fr = faces(0, f.zb - f.zt, f.yt - f.yb, f.zb), re = r.wb > 0 && faces(0, r.zt - r.zb, r.yb - r.yt, r.zb);
    // they're only in one place: whichever end's showing more of itself. In the other there's the backs of the seats, and they fade from one to the other as she comes round
    const float ed = 1 / sqrtf(lx * lx + up * up + lz * lz + 1), af = fr ? ((f.zb - f.zt) * up + (f.yt - f.yb) * lz) * ed : 0, ar = re ? ((r.zt - r.zb) * up + (r.yb - r.yt) * lz) * ed : 0, wf = !re ? 1 : smooth(clampf((af - ar) / 0.16f + 0.5f, 0, 1)); const float in = f.wb > 0 ? 1 - f.wt / f.wb : 0;
    const Glass gf(m, {0, f.yb, f.zb}, {0, f.yt, f.zt}, {1, 0, 0}, in), gr(m, {0, r.yb, r.zb}, {0, r.yt, r.zt}, {-1, 0, 0}, in);
    auto sit = [&](float side, const Look &l, bool drives, float lean, float nod, bool back) {   // side: 1 the driver's, -1 the other, and anything between for the back seat
        const float x = side * f.wb * 0.46f; if (fr && !back && wf > 0.04f) { seen_ = wf; seated(gf, x + lean, l, 1, drives, nod); } if (re) { seen_ = back ? 1 : 1 - wf; seated(gr, -(x + lean), l, 0, drives, nod); } seen_ = 1;
        if (!back && d.wb > 0) { const float s = side > 0 ? 1.f : -1.f; if (faces(s * (d.yt - d.yb), d.wb - d.wt, 0, 0) && s * lx > d.wb) { const Glass g(m, {s * d.wb, d.yb, d.zb}, {s * d.wt, d.yt, d.zt}, {0, 0, -s}, 0); side2(g, l, s, nod); } }
    };
    const uint32_t k = hash32(c.id * 77u + 5u);
    if (mine) {   // yours nod along to whatever's on, and whoever's driving leans over to change it
        auto nod = [&](float ph) { const float b = sinf(grooveT + ph); return groove * (0.040f * b * fabsf(b) - 0.016f); }; auto by = [&](RGB h, RGB t, int cut) { return Look{h, h, t, cut}; };
        if (s_guest == 2) sit(-0.5f, by(s_gHair, s_gTop, CUT_ROUND), false, lat * 1.8f, -0.11f + 0.012f * sinf(grooveT * 0.5f), true); if (s_guest == 3) sit(-0.7f, by(s_gHair, s_gTop, CUT_SHORT), false, lat, -0.03f, true);
        if (riders[0] >= 0) sit(1, girl[riders[0] % 3], true, lat - 0.30f * smooth(dialK) * f.wb * 0.46f, nod(0), false); if (riders[1] >= 0) sit(-1, girl[riders[1] % 3], false, lat, nod(0.9f), false); else if (s_guest == 1) sit(-1, by(s_gHair, s_gTop, CUT_SHORT), false, lat, nod(0.9f), false);
        if (s_cat) { if (re) seatedCat(gr, -lat * 0.6f); else if (fr && r.wb <= 0) seatedCat(gf, lat * 0.6f); }
        drawArm(c, CAB[c.type], girl[std::max<int>(0, riders[P.passenger && riders[1] >= 0 ? 1 : 0]) % 3].top);
    }
    else if (c.cop && !c.unit) { static const Look COP = {rgb(40, 34, 40), rgb(44, 54, 104), rgb(54, 68, 126), CUT_COP}; sit(1, COP, true, lat, 0, false); if (c.crewOut < 1 && k & 1) sit(-1, COP, false, lat, 0, false); }
    else {   // and everybody else: eight heads of hair, six jackets and however many haircuts
        static const RGB HR[8] = {rgb(52, 38, 32), rgb(112, 70, 40), rgb(226, 186, 104), rgb(44, 40, 48), rgb(176, 84, 44), rgb(176, 172, 176), rgb(78, 54, 40), rgb(222, 96, 160)}, TP[6] = {rgb(196, 66, 60), rgb(66, 110, 190), rgb(228, 220, 206), rgb(70, 150, 100), rgb(96, 88, 110), rgb(236, 170, 60)}, CP[4] = {rgb(206, 62, 56), rgb(58, 110, 186), rgb(238, 232, 220), rgb(86, 152, 96)}; static const uint8_t CT[8] = {CUT_SHORT, CUT_LONG, CUT_SHORT, CUT_BUN, CUT_ROUND, CUT_CAP, CUT_LONG, CUT_SHORT};
        auto some = [&](uint32_t z) { return Look{HR[z & 7], CP[z >> 9 & 3], TP[(z >> 4 & 31) % 6], CT[z >> 11 & 7]}; }; if (c.type == CAR_WAYNO) { if (k & 1) sit(-0.7f, some(k), false, lat, -0.03f, true); } else   // nobody at the wheel, and somebody in the back trying not to think about it
        sit(1, some(k), true, lat, 0, false); if (c.type != CAR_WAYNO && (c.type == CAR_SOFA || (k >> 8) % 3 == 0)) sit(-1, some(k >> 14), false, lat, 0, false);
    }
    if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size());
}
static MeshBuilder wheelMB;
void updateWheels(float dt, float cx, float cz) {
    static float spinT = 0; spinT = fmodf(spinT + dt, 2 * PI * 50); bentFrame++; bentBudget = 1; wheelMB.v.clear(); int budget = g_quality ? 6 : 12; float R2 = g_quality ? 26 * 26.f : 38 * 38.f;
    for (auto &c : cars) {
        c.wheelsLive = false; float dx = c.x - cx, dz = c.z - cz;
        if (isBike(c.type)) { bikeTick(c, dt, dx * dx + dz * dz < 90 * 90); continue; }
        if (isBoat(c.type) || c.type == CAR_TRAM || c.wrecked) continue;
        float d2 = dx * dx + dz * dz; if (d2 > R2 * 2.5f || !cull::sphere(c.x, c.y + 0.7f, c.z, CAR_TYPES[c.type].len * 0.6f)) { c.lastH = c.h; continue; }
        const CarType &t = CAR_TYPES[c.type]; float r = wheelR(c.type), v = c.vx * sinf(c.h) + c.vz * cosf(c.h);
        if (dt > 0) {
            float yaw = wrapAngle(c.h - c.lastH) / dt, st = (c.driven || c.hoon) && c.drift > 0 && fabsf(c.lock) > 0.25f ? -c.lock * (c.sideways ? 0.95f : 0.80f) : c.drift > 0 ? c.side * (c.sideways ? clampf(c.slip * 1.05f, 0, 0.95f) : clampf(c.slip * 0.8f, 0, 0.6f)) : fabsf(v) > 0.8f ? clampf(atanf(yaw * t.len * 0.68f / v), -0.55f, 0.55f) : c.steerVis;
            c.steerVis += (st - c.steerVis) * clampf((c.drift > 0 ? 18 : 12) * dt, 0, 1); c.wheelRot = fmodf(c.wheelRot + v * dt / (r * carScale(c.type)), 2 * PI); c.lastH = c.h;
        }
#ifndef __vita__
        { extern float dbgLock; if (dbgLock != 0) { c.steerVis = dbgLock; c.hoon = true; } }
#endif
        if (!budget && !c.driven) continue; if (budget) budget--; c.wheelsLive = true;   // yours always gets them
        M4 m = stance(c);
        const bool big = c.type == CAR_SOFA; float wz = BASE[c.type].len / 2 * 0.68f, wx = BASE[c.type].wid / 2 * 0.87f + (big ? 0.10f : 0); const float rimR = big ? 0.86f : 0.66f; const RGB hub_ = big ? c.color & 1 ? rgb(240, 200, 96) : rgb(232, 236, 244) : c.type == CAR_VELA || c.type == CAR_SUAVE ? rgb(236, 226, 190) : c.type == CAR_TOASTR || c.type == CAR_RAGAZZA ? rgb(70, 72, 82) : c.type == CAR_DAYDREAM || c.type == CAR_CROUTON ? rgb(250, 244, 226) : c.type == CAR_CRUISER ? rgb(150, 150, 158) : rgb(206, 208, 216);
        for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) {
            const RGB hub = c.caps >> ((sz < 0 ? 2 : 0) | (sx < 0 ? 1 : 0)) & 1 ? rgb(74, 70, 78) : hub_;   // that one's gone off on its own
            const float pop = (c.driven || c.hoon) && sz > 0 ? clampf((fabsf(c.steerVis) - 0.16f) / 0.40f, 0, 1) : 0;   // on full lock the front corner of the tyre shows past the arch, and that's all it does
            float a = sz > 0 ? clampf(c.steerVis, -0.58f, 0.58f) : 0, ca = cosf(a), sa = sinf(a), ox = sx * (wx + 0.09f * pop), oz = sz * wz + 0.03f * pop;
            auto P3 = [&](float lx, float ly, float lz) { float X = ox + lx * ca + lz * sa, Y = r + ly, Z = oz - lx * sa + lz * ca;   // hub space -> world
                return V3{m.m[0] * X + m.m[4] * Y + m.m[8] * Z + m.m[12], m.m[1] * X + m.m[5] * Y + m.m[9] * Z + m.m[13], m.m[2] * X + m.m[6] * Y + m.m[10] * Z + m.m[14]}; };
            auto tri = [&](V3 A, V3 B, V3 C, RGB k) { for (V3 q : {A, B, C}) { Vtx o = {}; o.x = q.x; o.y = q.y; o.z = q.z; o.r = k.r; o.g = k.g; o.b = k.b; o.a = 255; wheelMB.v.push_back(o); } };
            if (pop > 0.02f) { const float X = 0.18f + 0.055f, Z = r + 0.055f; const RGB ink = rgb(12, 8, 20); const V3 A = P3(-X, -0.06f, -Z), B = P3(X, -0.06f, -Z), C = P3(X, -0.06f, Z), E = P3(-X, -0.06f, Z); tri(A, C, B, ink); tri(A, E, C, ink); }   // inked like everything else
            const int N = 8; float out = sx * 0.18f, in = -sx * 0.18f; V3 e[N], f[N];
            for (int i = 0; i < N; i++) { float q = c.wheelRot + i * 2 * PI / N; e[i] = P3(out, cosf(q) * r, sinf(q) * r); f[i] = P3(in, cosf(q) * r, sinf(q) * r); }
            for (int i = 0; i < N; i++) { int j = (i + 1) % N; RGB k = i & 1 ? rgb(20, 20, 24) : rgb(36, 36, 41); tri(e[i], e[j], f[j], k); tri(e[i], f[j], f[i], k); }
            for (int i = 1; i + 1 < N; i++) tri(e[0], e[i], e[i + 1], rgb(25, 25, 28));
            float x = out + sx * 0.012f, x2 = out + sx * 0.020f; V3 g[N];   // alloy: a bright disc with dark cut-outs, so you can see it turn
            for (int i = 0; i < N; i++) { float q = c.wheelRot + i * 2 * PI / N; g[i] = P3(x, cosf(q) * r * rimR, sinf(q) * r * rimR); }
            V3 mid = P3(x, 0, 0); for (int i = 0; i < N; i++) tri(mid, g[i], g[(i + 1) % N], hub);
            if (big) { const float q0 = spinT * (sx > 0 ? 5.2f : -5.2f) + (float)(c.id & 7); for (int b = 0; b < 5; b++) { const float q = q0 + b * 2 * PI / 5, w = 0.34f; tri(P3(x2, cosf(q) * r * 0.10f, sinf(q) * r * 0.10f), P3(x2, cosf(q - w) * r * 0.78f, sinf(q - w) * r * 0.78f), P3(x2, cosf(q + w) * r * 0.78f, sinf(q + w) * r * 0.78f), mix(carColor(c), rgb(20, 16, 26), 0.35f)); } continue; }   // spinners: they never stop, whatever the car's doing
            for (int b = 0; b < 4; b++) { float q = c.wheelRot + b * PI / 2 + 0.4f, w = 0.30f; tri(P3(x2, cosf(q) * r * 0.20f, sinf(q) * r * 0.20f), P3(x2, cosf(q - w) * r * 0.55f, sinf(q - w) * r * 0.55f), P3(x2, cosf(q + w) * r * 0.55f, sinf(q + w) * r * 0.55f), rgb(48, 46, 56));
            }
        }
    }
}
float dbgLock = 0;   // test: front wheels held over
void drawWheels() { if (!wheelMB.v.empty()) { glDisable(GL_TEXTURE_2D); drawArrays(wheelMB.v.data(), (int)wheelMB.v.size()); } }
void drawCarShadow(const Car &c) {   // the body with its corners off, and the cabin on top of it
    if (isBike(c.type)) { bikeShadow(c); return; }
    const CarType &t = CAR_TYPES[c.type]; const umbra::Ground g = umbra::under(c.x, c.z, 1, true); const Cab &q = CAB[c.type]; const bool wet_ = isBoat(c.type); const float s = sinf(c.h), k = cosf(c.h), up = c.y, L = t.len / 2 + 0.10f, W = t.wid / 2 + 0.06f, kL = L * 0.10f, kW = W * 0.24f, yb = q.wb > 0 ? q.yb : t.hgt * 0.95f; const float sx = t.wid / BASE[c.type].wid, sz = t.len / BASE[c.type].len, sy = t.hgt / BASE[c.type].hgt;
    auto at = [&](float x, float y, float z) { return V3{c.x + k * x + s * z, up + y, c.z - s * x + k * z}; };
    { const float X[8] = {W, W, W - kW, -W + kW, -W, -W, -W + kW, W - kW}, Z[8] = {-L + kL, L - kL, L, L, L - kL, -L + kL, -L, -L}; const bool wet = wet_; V3 lo[8], hi[8]; static const float BX[8] = {0.98f, 0.74f, 0.10f, -0.10f, -0.74f, -0.98f, -0.86f, 0.86f}, BZ[8] = {-0.2f, 0.6f, 1, 1, 0.6f, -0.2f, -1, -1}; for (int i = 0; i < 8; i++) { const float x = wet ? BX[i] * W : X[i], z = wet ? BZ[i] * L : Z[i]; lo[i] = at(x, 0.25f, z); hi[i] = at(x * 0.97f, yb * sy * (wet ? 0.72f : 1.f), z * 0.97f); } umbra::prism(g, lo, hi, 8); }
    if (q.wb > 0) { const float X[4] = {1, 1, -1, -1}; V3 lo[4], hi[4]; for (int i = 0; i < 4; i++) { const bool f = i == 1 || i == 2; lo[i] = at(X[i] * q.wb * sx, q.yb * sy, (f ? std::max(q.b0, q.b1) : std::min(q.b0, q.b1)) * sz); hi[i] = at(X[i] * q.wt * sx, q.yt * sy, (f ? std::max(q.t0, q.t1) : std::min(q.t0, q.t1)) * sz); } umbra::prism(g, lo, hi, 4); }
    if (wet_) { umbra::touch(g, c.x - s * L * 0.22f, c.z - k * L * 0.22f, c.h, W + 0.30f, L * 0.78f, 120, 0.62f); return; }
    umbra::touch(g, c.x, c.z, c.h, W + 0.55f, L + 0.55f, 176 * clampf(1 - (c.y - g.y) * 0.5f, 0, 1), 0.52f);
}
