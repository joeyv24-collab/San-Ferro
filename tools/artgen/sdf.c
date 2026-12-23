// a little sculpting kit: Richie and the new girl, modelled as blobs, rendered to material / normal / depth / light buffers
#include <math.h>
#include <stdint.h>
typedef struct { float x, y, z; } V; static V v(float x, float y, float z) { V r = {x, y, z}; return r; }
static V sub(V a, V b) { return v(a.x-b.x, a.y-b.y, a.z-b.z); } static V add(V a, V b) { return v(a.x+b.x, a.y+b.y, a.z+b.z); } static V mul(V a, float s) { return v(a.x*s, a.y*s, a.z*s); } static float dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; } static float len(V a) { return sqrtf(dot(a, a)); } static V nrm(V a) { return mul(a, 1.f / fmaxf(len(a), 1e-9f)); }
enum { SKIN, HAIR, SHIRT, PANTS, GOLD, INKM, WHITE, METAL, CIGAR, EMBER, ORANGE, NM };
static float best; static int bm;
static float sm(float a, float b, float k) { float h = fmaxf(k - fabsf(a - b), 0) / k; return fminf(a, b) - h * h * k * .25f; }
static float ell(V p, V c, V r) { V q = sub(p, c); float k0 = len(v(q.x/r.x, q.y/r.y, q.z/r.z)), k1 = len(v(q.x/(r.x*r.x), q.y/(r.y*r.y), q.z/(r.z*r.z))); return k0 * (k0 - 1) / fmaxf(k1, 1e-6f); }
static float cap(V p, V a, V b, float ra, float rb) { V pa = sub(p, a), ba = sub(b, a); float h = fminf(1, fmaxf(0, dot(pa, ba) / dot(ba, ba))); return len(sub(pa, mul(ba, h))) - (ra + (rb - ra) * h); }
static float box(V p, V c, V h, float r) { V q = sub(p, c); q = v(fabsf(q.x)-h.x+r, fabsf(q.y)-h.y+r, fabsf(q.z)-h.z+r); V m = v(fmaxf(q.x,0), fmaxf(q.y,0), fmaxf(q.z,0)); return len(m) + fminf(fmaxf(q.x, fmaxf(q.y, q.z)), 0) - r; }
static void put(float d, int m) { if (d < best) { best = d; bm = m; } }
static V rotz(V p, V c, float a) { V q = sub(p, c); float s = sinf(a), k = cosf(a); return add(c, v(q.x*k + q.y*s, -q.x*s + q.y*k, q.z)); }
static V roty(V p, V c, float a) { V q = sub(p, c); float s = sinf(a), k = cosf(a); return add(c, v(q.x*k + q.z*s, q.y, -q.x*s + q.z*k)); }
static V rotx(V p, V c, float a) { V q = sub(p, c); float s = sinf(a), k = cosf(a); return add(c, v(q.x, q.y*k + q.z*s, -q.y*s + q.z*k)); }
// hand: dir = where the fingers go, up = back of the hand; kind 0 fist, 1 pointing, 2 open claw
static void hand(V p, V w, V d, V u, int kind, float s) {
    d = nrm(d); V r = nrm(v(d.y*u.z-d.z*u.y, d.z*u.x-d.x*u.z, d.x*u.y-d.y*u.x)); u = v(r.y*d.z-r.z*d.y, r.z*d.x-r.x*d.z, r.x*d.y-r.y*d.x);
#define AT(a, b, c) add(w, add(mul(d, (a) * s), add(mul(r, (b) * s), mul(u, (c) * s))))
    float q = cap(p, AT(.01f, 0, 0), AT(.055f, 0, 0), .036f * s, .044f * s);
    for (int i = 0; i < 4; i++) { float o = (i - 1.5f) * .022f; float f; if (kind == 0 || (kind == 1 && i != 0)) { f = cap(p, AT(.085f, o, .004f), AT(.092f, o, -.030f), .0145f * s, .0140f * s); f = fminf(f, cap(p, AT(.092f, o, -.030f), AT(.058f, o, -.042f), .0135f * s, .012f * s)); }
        else if (kind == 1) { f = cap(p, AT(.08f, o, .004f), AT(.165f, o, .006f), .0155f * s, .0125f * s); } else { float sp = o * 1.9f; f = cap(p, AT(.08f, o, 0), AT(.125f, o + sp * .4f, .012f), .015f * s, .0135f * s); f = sm(f, cap(p, AT(.125f, o + sp * .4f, .012f), AT(.165f, o + sp, -.012f), .0135f * s, .0115f * s), .006f); } q = sm(q, f, .010f * s); }
    { float f = kind == 2 ? cap(p, AT(.03f, -.035f, -.01f), AT(.075f, -.092f, -.004f), .0165f * s, .0125f * s) : cap(p, AT(.035f, -.034f, -.012f), AT(.088f, -.030f, -.044f), .0165f * s, .0135f * s); q = sm(q, f, .014f * s); } put(q, SKIN);
}
static void richie(V p, int pose) {
    V hc = v(0, 1.50f, .03f); float tilt = pose ? -.10f : .06f, turn = pose ? -.12f : .28f; V h = rotx(roty(rotz(p, hc, pose ? .05f : 0), hc, -turn), hc, tilt);
    // head: a potato with jowls
    float d = ell(h, v(0, 1.545f, .02f), v(.118f, .125f, .125f)); d = sm(d, ell(h, v(0, 1.455f, .045f), v(.128f, .088f, .112f)), .06f); for (int s = -1; s <= 1; s += 2) { d = sm(d, ell(h, v(s*.080f, 1.43f, .065f), v(.062f, .058f, .068f)), .035f); d = sm(d, ell(h, v(s*.128f, 1.515f, .015f), v(.020f, .036f, .026f)), .012f); }
    d = sm(d, ell(h, v(0, 1.408f, .095f), v(.052f, .036f, .046f)), .03f); d = sm(d, ell(h, v(0, 1.492f, .166f), v(.034f, .030f, .034f)), .014f); for (int s = -1; s <= 1; s += 2) d = sm(d, ell(h, v(s*.026f, 1.486f, .150f), v(.018f, .017f, .02f)), .010f); d = sm(d, cap(h, v(-.075f, 1.578f, .122f), v(.075f, 1.578f, .122f), .017f, .017f), .03f); put(d, SKIN);
    for (int s = -1; s <= 1; s += 2) { put(ell(h, v(s*.108f, 1.532f, -.03f), v(.028f, .060f, .075f)), HAIR); put(cap(h, v(s*.004f, 1.462f, .176f), v(s*.066f, 1.440f, .140f), .021f, .013f), HAIR); }
    put(cap(h, v(-.06f, 1.655f, .05f), v(.06f, 1.655f, .05f), .010f, .010f), INKM); for (int s = -1; s <= 1; s += 2) { put(ell(h, v(s*.048f, 1.640f, .088f), v(.040f, .026f, .012f)), INKM); put(cap(h, v(s*.085f, 1.650f, .07f), v(s*.126f, 1.570f, -.01f), .006f, .005f), GOLD); }   // shades pushed up
    if (!pose) { put(cap(h, v(.020f, 1.418f, .150f), v(.125f, 1.428f, .285f), .0135f, .0165f), CIGAR); put(ell(h, v(.133f, 1.4285f, .295f), v(.017f, .017f, .013f)), EMBER); }
    // body
    put(cap(p, v(0, 1.36f, .0f), v(0, 1.28f, -.01f), .088f, .11f), SKIN);
    float b = ell(p, v(0, 1.18f, .0f), v(.235f, .16f, .150f)); b = sm(b, ell(p, v(0, .97f, .055f), v(.245f, .215f, .225f)), .10f); for (int s = -1; s <= 1; s += 2) { b = sm(b, ell(p, v(s*.20f, 1.235f, 0), v(.095f, .080f, .090f)), .06f); b = sm(b, ell(p, v(s*.085f, 1.165f, .105f), v(.095f, .070f, .060f)), .05f); }
    { V q = p; float open = .088f - (1.33f - q.y) * .42f; int chest = q.y > 1.12f && q.y < 1.36f && fabsf(q.x) < open && q.z > 0; put(b, chest ? SKIN : SHIRT); }
    for (int s = -1; s <= 1; s += 2) { put(box(rotz(rotx(p, v(s*.075f, 1.285f, .10f), -.55f), v(s*.075f, 1.285f, .10f), s * .62f), v(s*.082f, 1.265f, .112f), v(.028f, .080f, .010f), .008f), SHIRT); }
    { float a = atan2f(p.x, 1); (void)a; V q = p; float yy = 1.225f + q.x*q.x*5.5f; float zz = .148f - q.x*q.x*1.3f; if (fabsf(q.x) < .115f) put(len(v(0, q.y - yy, q.z - zz)) - .0085f, GOLD); put(ell(p, v(0, 1.205f, .163f), v(.017f, .019f, .008f)), GOLD); }
    // arms: upper, sleeve, forearm, hand
    V S[2] = {v(-.255f, 1.235f, .01f), v(.255f, 1.235f, .01f)}, E[2], W[2], D[2], U[2]; int K[2]; float hs = pose ? 1.25f : 1.65f;
    if (!pose) { E[0] = v(-.325f, 1.085f, .10f); W[0] = v(-.265f, 1.265f, .215f); D[0] = v(.10f, 1, .10f); U[0] = v(.2f, .1f, -1); K[0] = 1; E[1] = v(.385f, 1.045f, -.03f); W[1] = v(.30f, .875f, .11f); D[1] = v(-.6f, -.3f, .4f); U[1] = v(.4f, .2f, 1); K[1] = 0; }
    else { E[0] = v(-.425f, 1.215f, .06f); W[0] = v(-.395f, 1.435f, .12f); D[0] = v(.05f, 1, .06f); U[0] = v(-.2f, 0, -1); K[0] = 2; E[1] = v(.425f, 1.225f, .06f); W[1] = v(.405f, 1.445f, .12f); D[1] = v(-.05f, 1, .06f); U[1] = v(.2f, 0, -1); K[1] = 2; }
    for (int i = 0; i < 2; i++) { V m = add(S[i], mul(sub(E[i], S[i]), .72f)); float a = cap(p, S[i], E[i], .070f, .058f); a = sm(a, cap(p, E[i], W[i], .062f, .038f), .03f); put(a, SKIN); put(cap(p, S[i], m, .090f, .092f), SHIRT); V r = K[i] == 2 && i == 1 ? D[i] : D[i]; hand(p, W[i], r, U[i], K[i], hs); if (i == 1) { V c = add(W[i], mul(sub(E[i], W[i]), .22f)), c2 = add(W[i], mul(sub(E[i], W[i]), .32f)); put(cap(p, c, c2, .049f, .050f), GOLD); } }
    put(ell(p, v(0, .74f, .02f), v(.235f, .13f, .19f)), PANTS);
}
static void newgirl(V p) {   // all we ever see is her outline in the doorway: hip out, hair up, drill in the air
    float d = ell(p, v(0, 1.545f, .01f), v(.072f, .088f, .085f)); d = sm(d, ell(p, v(0, 1.478f, .040f), v(.040f, .034f, .040f)), .035f); put(d, INKM); put(ell(p, v(0, 1.572f, -.015f), v(.086f, .082f, .095f)), INKM);
    for (int s = -1; s <= 1; s += 2) { put(cap(p, v(s*.074f, 1.57f, .03f), v(s*.088f, 1.425f, .03f), .022f, .003f), INKM); put(cap(p, v(s*.03f, 1.645f, .0f), v(s*.062f, 1.688f, .01f), .014f, .002f), INKM); }
    { float t = cap(p, v(-.02f, 1.635f, -.05f), v(-.055f, 1.725f, -.07f), .026f, .034f); t = sm(t, cap(p, v(-.055f, 1.725f, -.07f), v(-.175f, 1.690f, -.08f), .040f, .046f), .03f); t = sm(t, cap(p, v(-.175f, 1.690f, -.08f), v(-.235f, 1.520f, -.08f), .046f, .046f), .03f); t = sm(t, cap(p, v(-.235f, 1.520f, -.08f), v(-.205f, 1.330f, -.08f), .044f, .024f), .03f); t = sm(t, cap(p, v(-.205f, 1.330f, -.08f), v(-.255f, 1.215f, -.08f), .024f, .002f), .02f); t = fminf(t, cap(p, v(-.245f, 1.50f, -.08f), v(-.305f, 1.330f, -.08f), .030f, .002f)); t = fminf(t, cap(p, v(-.195f, 1.42f, -.08f), v(-.150f, 1.295f, -.08f), .020f, .002f)); t = fminf(t, cap(p, v(-.11f, 1.735f, -.07f), v(-.215f, 1.785f, -.08f), .024f, .002f)); put(t, INKM); }
    put(cap(p, v(0, 1.46f, 0), v(0, 1.36f, -.01f), .027f, .032f), INKM);
    float b = cap(p, v(-.095f, 1.318f, 0), v(.095f, 1.318f, 0), .042f, .042f); b = sm(b, ell(p, v(0, 1.245f, .02f), v(.112f, .080f, .085f)), .04f); b = sm(b, cap(p, v(.004f, 1.17f, 0), v(.012f, 1.075f, 0), .072f, .066f), .05f); b = sm(b, ell(p, v(.030f, .955f, 0), v(.128f, .095f, .100f)), .06f); b = sm(b, cap(p, v(.085f, .90f, 0), v(.075f, .50f, .02f), .078f, .050f), .04f); b = sm(b, cap(p, v(-.030f, .90f, 0), v(-.125f, .50f, .05f), .078f, .050f), .03f); put(b, INKM);
    float a = cap(p, v(-.135f, 1.312f, 0), v(-.262f, 1.135f, -.03f), .034f, .027f); a = sm(a, cap(p, v(-.262f, 1.135f, -.03f), v(-.118f, 1.015f, .06f), .028f, .021f), .02f); put(a, INKM); hand(p, v(-.125f, 1.020f, .065f), v(.7f, -.6f, .1f), v(0, 0, 1), 0, .7f);
    a = cap(p, v(.135f, 1.312f, 0), v(.255f, 1.150f, .04f), .034f, .027f); a = sm(a, cap(p, v(.255f, 1.150f, .04f), v(.238f, 1.345f, .10f), .028f, .020f), .02f); put(a, INKM); hand(p, v(.238f, 1.345f, .10f), v(-.1f, 1, 0), v(1, 0, 0), 0, .80f);
    put(box(p, v(.212f, 1.398f, .10f), v(.060f, .020f, .022f), .012f), METAL); put(box(p, v(.140f, 1.395f, .10f), v(.024f, .036f, .034f), .010f), METAL);   // battery and grip
    put(cap(p, v(.262f, 1.392f, .10f), v(.262f, 1.520f, .10f), .040f, .036f), ORANGE); put(cap(p, v(.262f, 1.540f, .10f), v(.262f, 1.585f, .10f), .026f, .014f), METAL); put(cap(p, v(.262f, 1.59f, .10f), v(.262f, 1.775f, .10f), .0095f, .0060f), METAL);
}
static float map(V p, int who) { best = 1e9f; bm = -1; if (who < 2) richie(p, who); else newgirl(p); return best; }
void sculpt(int who, float yaw, float cx, float cy, float ppu, int W, int H, const float *L, int *mat, float *nb, float *zb, uint8_t *lit, float *loc) {
    float s = sinf(yaw), c = cosf(yaw); V l = nrm(v(L[0], L[1], L[2]));
#define TO(q) v((q).x * c - (q).z * s, (q).y, (q).x * s + (q).z * c)
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int i = y * W + x; V o = v(cx + (x + .5f - W * .5f) / ppu, cy - (y + .5f - H * .5f) / ppu, 1.2f); float t = 0, d = 1; for (int k = 0; k < 110 && t < 2.4f; k++) { V q = v(o.x, o.y, o.z - t); d = map(TO(q), who); if (d < .0006f) break; t += d * .8f; }
        mat[i] = -1; zb[i] = 1e9f; lit[i] = 1; if (d >= .002f) continue; V q = v(o.x, o.y, o.z - t); float e = .0012f; V n = v(map(TO(v(q.x+e, q.y, q.z)), who) - map(TO(v(q.x-e, q.y, q.z)), who), map(TO(v(q.x, q.y+e, q.z)), who) - map(TO(v(q.x, q.y-e, q.z)), who), map(TO(v(q.x, q.y, q.z+e)), who) - map(TO(v(q.x, q.y, q.z-e)), who)); n = nrm(n); map(TO(q), who); mat[i] = bm; nb[i*3] = n.x; nb[i*3+1] = n.y; nb[i*3+2] = n.z; zb[i] = 1.2f - q.z; V lo = TO(q); loc[i*3] = lo.x; loc[i*3+1] = lo.y; loc[i*3+2] = lo.z;
        V a = add(q, mul(n, .006f)); float u = .004f; for (int k = 0; k < 50 && u < .8f; k++) { float g = map(TO(add(a, mul(l, u))), who); if (g < .0008f) { lit[i] = 0; break; } u += fmaxf(g, .004f); } }
}
