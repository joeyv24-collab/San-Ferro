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
static int glove = 0;   // SKIN, or what they've got on
static void hand(V p, V w, V d, V u, int kind, float s) {
    d = nrm(d); V r = nrm(v(d.y*u.z-d.z*u.y, d.z*u.x-d.x*u.z, d.x*u.y-d.y*u.x)); u = v(r.y*d.z-r.z*d.y, r.z*d.x-r.x*d.z, r.x*d.y-r.y*d.x);
#define AT(a, b, c) add(w, add(mul(d, (a) * s), add(mul(r, (b) * s), mul(u, (c) * s))))
    float q = cap(p, AT(.01f, 0, 0), AT(.055f, 0, 0), .036f * s, .044f * s);
    for (int i = 0; i < 4; i++) { float o = (i - 1.5f) * .022f; float f; if (kind == 0 || (kind == 1 && i != 0)) { f = cap(p, AT(.085f, o, .004f), AT(.092f, o, -.030f), .0145f * s, .0140f * s); f = fminf(f, cap(p, AT(.092f, o, -.030f), AT(.058f, o, -.042f), .0135f * s, .012f * s)); }
        else if (kind == 1) { f = cap(p, AT(.08f, o, .004f), AT(.165f, o, .006f), .0155f * s, .0125f * s); } else { float sp = o * 1.9f; f = cap(p, AT(.08f, o, 0), AT(.125f, o + sp * .4f, .012f), .015f * s, .0135f * s); f = sm(f, cap(p, AT(.125f, o + sp * .4f, .012f), AT(.165f, o + sp, -.012f), .0135f * s, .0115f * s), .006f); } q = sm(q, f, .010f * s); }
    { float f = kind == 2 ? cap(p, AT(.03f, -.035f, -.01f), AT(.075f, -.092f, -.004f), .0165f * s, .0125f * s) : cap(p, AT(.035f, -.034f, -.012f), AT(.088f, -.030f, -.044f), .0165f * s, .0135f * s); q = sm(q, f, .014f * s); } put(q, glove);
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
static int shoe = 0;
static void newgirl(V p) {   // all we ever see is her outline in the doorway: hip out, hair up, drill in the air
    float d = ell(p, v(0, 1.545f, .01f), v(.072f, .088f, .085f)); d = sm(d, ell(p, v(0, 1.478f, .040f), v(.040f, .034f, .040f)), .035f); put(d, INKM); put(ell(p, v(0, 1.572f, -.015f), v(.086f, .082f, .095f)), INKM);
    for (int s = -1; s <= 1; s += 2) { put(cap(p, v(s*.074f, 1.57f, .03f), v(s*.088f, 1.425f, .03f), .022f, .003f), INKM); put(cap(p, v(s*.03f, 1.645f, .0f), v(s*.062f, 1.688f, .01f), .014f, .002f), INKM); }
    { float t = cap(p, v(-.02f, 1.635f, -.05f), v(-.055f, 1.725f, -.07f), .026f, .034f); t = sm(t, cap(p, v(-.055f, 1.725f, -.07f), v(-.175f, 1.690f, -.08f), .040f, .046f), .03f); t = sm(t, cap(p, v(-.175f, 1.690f, -.08f), v(-.235f, 1.520f, -.08f), .046f, .046f), .03f); t = sm(t, cap(p, v(-.235f, 1.520f, -.08f), v(-.205f, 1.330f, -.08f), .044f, .024f), .03f); t = sm(t, cap(p, v(-.205f, 1.330f, -.08f), v(-.255f, 1.215f, -.08f), .024f, .002f), .02f); t = fminf(t, cap(p, v(-.245f, 1.50f, -.08f), v(-.305f, 1.330f, -.08f), .030f, .002f)); t = fminf(t, cap(p, v(-.195f, 1.42f, -.08f), v(-.150f, 1.295f, -.08f), .020f, .002f)); t = fminf(t, cap(p, v(-.11f, 1.735f, -.07f), v(-.215f, 1.785f, -.08f), .024f, .002f)); put(t, INKM); }
    put(cap(p, v(0, 1.46f, 0), v(0, 1.36f, -.01f), .027f, .032f), INKM);
    float b = cap(p, v(-.095f, 1.318f, 0), v(.095f, 1.318f, 0), .042f, .042f); b = sm(b, ell(p, v(0, 1.245f, .02f), v(.112f, .080f, .085f)), .04f); b = sm(b, cap(p, v(.004f, 1.17f, 0), v(.012f, 1.075f, 0), .072f, .066f), .05f); b = sm(b, ell(p, v(.030f, .955f, 0), v(.128f, .095f, .100f)), .06f); b = sm(b, cap(p, v(.085f, .90f, 0), v(.075f, .50f, .02f), .078f, .050f), .04f); b = sm(b, cap(p, v(-.030f, .90f, 0), v(-.125f, .50f, .05f), .078f, .050f), .03f); put(b, INKM);
    float a = cap(p, v(-.135f, 1.312f, 0), v(-.262f, 1.135f, -.03f), .034f, .027f); a = sm(a, cap(p, v(-.262f, 1.135f, -.03f), v(-.118f, 1.015f, .06f), .028f, .021f), .02f); put(a, INKM); hand(p, v(-.125f, 1.020f, .065f), v(.7f, -.6f, .1f), v(0, 0, 1), 0, .7f);
    a = cap(p, v(.135f, 1.312f, 0), v(.255f, 1.150f, .04f), .034f, .027f); a = sm(a, cap(p, v(.255f, 1.150f, .04f), v(.238f, 1.345f, .10f), .028f, .020f), .02f); put(a, INKM); hand(p, v(.238f, 1.345f, .10f), v(-.1f, 1, 0), v(1, 0, 0), 0, .80f);
    if (shoe == 2) return; if (shoe) { put(cap(p, v(.215f, 1.400f, .11f), v(.330f, 1.470f, .11f), .020f, .024f), ORANGE); put(cap(p, v(.330f, 1.470f, .11f), v(.395f, 1.440f, .11f), .024f, .014f), ORANGE); put(cap(p, v(.220f, 1.405f, .11f), v(.232f, 1.300f, .11f), .009f, .005f), ORANGE); return; }   // it's the only one she got back
    put(box(p, v(.212f, 1.398f, .10f), v(.060f, .020f, .022f), .012f), METAL); put(box(p, v(.140f, 1.395f, .10f), v(.024f, .036f, .034f), .010f), METAL);   // battery and grip
    put(cap(p, v(.262f, 1.392f, .10f), v(.262f, 1.520f, .10f), .040f, .036f), ORANGE); put(cap(p, v(.262f, 1.540f, .10f), v(.262f, 1.585f, .10f), .026f, .014f), METAL); put(cap(p, v(.262f, 1.59f, .10f), v(.262f, 1.775f, .10f), .0095f, .0060f), METAL);
}
static void auntie(V p, int pose) {   // Auntie Mo: perm, visor, ladle. Runs a noodle shop and everything else
    V hc = v(0, 1.47f, .03f); V p0 = add(p, v(0, .058f, 0)); V h = rotx(roty(rotz(p0, hc, pose ? -.06f : .05f), hc, pose ? .10f : -.20f), hc, pose ? -.05f : .04f);
    float d = ell(h, v(0, 1.500f, .02f), v(.110f, .114f, .110f)); for (int s = -1; s <= 1; s += 2) { d = sm(d, ell(h, v(s*.060f, 1.442f, .064f), v(.060f, .050f, .054f)), .04f); d = sm(d, ell(h, v(s*.114f, 1.470f, .0f), v(.018f, .034f, .024f)), .012f); }
    d = sm(d, ell(h, v(0, 1.402f, .070f), v(.050f, .034f, .046f)), .03f); d = sm(d, ell(h, v(0, 1.462f, .140f), v(.024f, .021f, .024f)), .012f); put(d, SKIN);
    for (int s = -1; s <= 1; s += 2) { put(ell(h, v(s*.122f, 1.418f, .012f), v(.015f, .026f, .013f)), ORANGE); put(ell(h, v(s*.121f, 1.447f, .012f), v(.008f, .008f, .008f)), GOLD); }
    for (int j = 0; j < 4; j++) for (int i = 0; i < 9; i++) { float a = (i + (j & 1) * .5f) * 6.2832f / 9, e = -.10f + j * .46f, c = cosf(e); V q = v(cosf(a) * c * .122f, 1.530f + sinf(e) * .118f, -.018f + sinf(a) * c * .118f); if (q.z > .055f && q.y < 1.605f) continue; if (q.y < 1.52f && q.z > .02f) continue; put(len(sub(h, q)) - .046f, HAIR); }
    { V q = rotx(h, v(0, 1.585f, .06f), .22f); { V q2 = rotx(h, v(0, 1.590f, .105f), .62f); put(ell(q2, v(0, 1.590f, .150f), v(.128f, .010f, .082f)), ORANGE); } put(ell(q, v(0, 1.594f, .010f), v(.126f, .017f, .128f)), GOLD); }
    put(cap(p, v(0, 1.36f, .0f), v(0, 1.26f, -.01f), .062f, .075f), SKIN);
    float b = ell(p, v(0, 1.17f, .0f), v(.205f, .150f, .140f)); b = sm(b, ell(p, v(0, .98f, .045f), v(.245f, .21f, .21f)), .10f); for (int s = -1; s <= 1; s += 2) { b = sm(b, ell(p, v(s*.175f, 1.215f, 0), v(.080f, .070f, .080f)), .06f); b = sm(b, ell(p, v(s*.080f, 1.115f, .105f), v(.098f, .074f, .066f)), .05f); }
    { int bib = p.z > 0 && fabsf(p.x) < .118f + (1.20f - p.y) * .10f && p.y < 1.195f; int strap = p.y >= 1.195f && fabsf(fabsf(p.x) - (.098f - (p.y - 1.195f) * .28f)) < .016f; int nk = p.z > 0 && p.y > 1.245f && fabsf(p.x) < (p.y - 1.245f) * .75f; put(b, nk ? SKIN : bib || strap ? WHITE : SHIRT); }
    for (int s = -1; s <= 1; s += 2) put(box(rotz(rotx(p, v(s*.055f, 1.275f, .085f), -.55f), v(s*.055f, 1.275f, .085f), s * .75f), v(s*.056f, 1.262f, .094f), v(.022f, .052f, .009f), .007f), SHIRT);
    V S[2] = {v(-.215f, 1.200f, .01f), v(.215f, 1.200f, .01f)}, E[2], W[2], D[2], U[2]; int K[2];
    if (!pose) { E[0] = v(-.345f, 1.045f, -.03f); W[0] = v(-.215f, .93f, .12f); D[0] = v(.8f, -.3f, .2f); U[0] = v(0, 0, 1); K[0] = 0; E[1] = v(.330f, 1.045f, .10f); W[1] = v(.265f, 1.205f, .215f); D[1] = v(-.75f, .45f, .15f); U[1] = v(.4f, .4f, .75f); K[1] = 0; }
    else { E[0] = v(-.355f, 1.085f, .08f); W[0] = v(-.285f, 1.265f, .20f); D[0] = v(.05f, 1, .10f); U[0] = v(.2f, .1f, -1); K[0] = 1; E[1] = v(.385f, 1.165f, .07f); W[1] = v(.350f, 1.375f, .15f); D[1] = v(-.4f, .85f, .2f); U[1] = v(.5f, .3f, .8f); K[1] = 0; }
    for (int i = 0; i < 2; i++) { V m = add(S[i], mul(sub(E[i], S[i]), .70f)); float a = cap(p, S[i], E[i], .060f, .050f); a = sm(a, cap(p, E[i], W[i], .052f, .033f), .03f); put(a, SKIN); put(cap(p, S[i], m, .078f, .082f), SHIRT); hand(p, W[i], D[i], U[i], K[i], 1.25f); if (i == 1) { V c = add(W[i], mul(sub(E[i], W[i]), .20f)), c2 = add(W[i], mul(sub(E[i], W[i]), .27f)); put(cap(p, c, c2, .042f, .042f), ORANGE); } }
    { V a = pose ? v(.300f, 1.350f, .22f) : v(.285f, 1.10f, .275f), b2 = pose ? v(.265f, 1.640f, .26f) : v(.300f, 1.470f, .28f); V dir = nrm(sub(b2, a)); put(cap(p, a, b2, .0115f, .0095f), METAL); V c = add(b2, mul(dir, .030f)); c.x -= .035f; float o = ell(p, c, v(.066f, .048f, .066f)); put(o, METAL); V c2 = c; c2.y += .030f; put(ell(p, c2, v(.056f, .020f, .056f)), INKM); }
}
static void clerk(V p) {   // Doug. Having the best night of his life
    V hc = v(0, 1.50f, .03f); V h = rotx(roty(rotz(p, hc, -.07f), hc, -.10f), hc, -.06f);
    float d = ell(h, v(0, 1.540f, .015f), v(.088f, .112f, .100f)); d = sm(d, ell(h, v(0, 1.445f, .040f), v(.070f, .075f, .074f)), .05f); d = sm(d, ell(h, v(0, 1.385f, .062f), v(.036f, .028f, .034f)), .03f); d = sm(d, cap(h, v(0, 1.525f, .105f), v(0, 1.476f, .158f), .014f, .021f), .014f);
    for (int s = -1; s <= 1; s += 2) { d = sm(d, ell(rotz(h, v(s*.10f, 1.515f, 0), s * -.25f), v(s*.112f, 1.515f, -.005f), v(.032f, .046f, .013f)), .010f); } put(d, SKIN);
    for (int s = -1; s <= 1; s += 2) { put(ell(h, v(s*.083f, 1.575f, -.015f), v(.022f, .058f, .070f)), HAIR); put(cap(h, v(s*.080f, 1.560f, .045f), v(s*.092f, 1.500f, .040f), .014f, .004f), HAIR); } put(ell(h, v(0, 1.545f, -.075f), v(.085f, .075f, .055f)), HAIR); put(cap(h, v(.02f, 1.60f, .095f), v(.050f, 1.565f, .108f), .014f, .004f), HAIR);
    { V q = rotx(h, v(0, 1.60f, 0), -.10f); float c = ell(q, v(0, 1.602f, .0f), v(.106f, .098f, .118f)); c = fmaxf(c, 1.598f - q.y); put(c, ORANGE); put(ell(q, v(0, 1.606f, .130f), v(.086f, .011f, .088f)), ORANGE); put(ell(q, v(0, 1.70f, 0), v(.012f, .008f, .012f)), WHITE); }
    put(cap(p, v(0, 1.39f, .01f), v(0, 1.24f, -.01f), .043f, .050f), SKIN); put(ell(p, v(0, 1.325f, .046f), v(.013f, .017f, .014f)), SKIN);
    float b = ell(p, v(0, 1.165f, .0f), v(.165f, .140f, .098f)); b = sm(b, ell(p, v(0, .99f, .008f), v(.150f, .20f, .105f)), .08f); for (int s = -1; s <= 1; s += 2) b = sm(b, ell(p, v(s*.150f, 1.222f, 0), v(.062f, .054f, .060f)), .05f);
    { int nk = p.z > 0 && p.y > 1.200f && fabsf(p.x) < (p.y - 1.200f) * .42f; int st = p.y < 1.075f && p.y > 1.035f; put(b, nk ? SKIN : st ? ORANGE : SHIRT); }
    for (int s = -1; s <= 1; s += 2) put(box(rotz(rotx(p, v(s*.050f, 1.268f, .055f), -.65f), v(s*.050f, 1.268f, .055f), s * .70f), v(s*.052f, 1.255f, .066f), v(.021f, .050f, .009f), .007f), ORANGE);
    V S[2] = {v(-.180f, 1.215f, 0), v(.180f, 1.215f, 0)}, E[2] = {v(-.335f, 1.155f, .05f), v(.335f, 1.165f, .05f)}, W[2] = {v(-.330f, 1.395f, .10f), v(.325f, 1.405f, .10f)};
    for (int i = 0; i < 2; i++) { V m = add(S[i], mul(sub(E[i], S[i]), .62f)); float a = cap(p, S[i], E[i], .046f, .038f); a = sm(a, cap(p, E[i], W[i], .038f, .025f), .02f); put(a, SKIN); put(cap(p, S[i], m, .060f, .066f), SHIRT); { V m2 = add(S[i], mul(sub(E[i], S[i]), .66f)); put(cap(p, m, m2, .068f, .068f), ORANGE); } hand(p, W[i], v(i ? -.05f : .05f, 1, .06f), v(i ? .2f : -.2f, 0, -1), 2, 1.12f); }
}

static float torus(V p, V c, float R, float r, float tilt) { V q = rotx(p, c, tilt); q = sub(q, c); float a = sqrtf(q.x*q.x + q.y*q.y) - R; return sqrtf(a*a + q.z*q.z) - r; }
static void arms(V p, V *S, V *E, V *W, V *D, V *U, int *K, float ru, float rf, float cuff, float hs) { for (int i = 0; i < 2; i++) { V m = add(E[i], mul(sub(W[i], E[i]), cuff)); float a = cap(p, S[i], E[i], ru, ru * .86f); a = sm(a, cap(p, E[i], m, ru * .86f, rf * 1.2f), .03f); put(a, SHIRT); put(cap(p, m, W[i], rf, rf * .8f), SKIN); hand(p, W[i], D[i], U[i], K[i], hs); } }
static void gran(V p) {   // 76, and still the best wheel in the city. She brings her own
    V hc = v(0, 1.45f, .03f); V p0 = add(p, v(0, .075f, 0)); V h = rotx(roty(rotz(p0, hc, .05f), hc, .16f), hc, .10f);
    float d = ell(h, v(0, 1.500f, .02f), v(.100f, .112f, .104f)); for (int s = -1; s <= 1; s += 2) { d = sm(d, ell(h, v(s*.056f, 1.440f, .060f), v(.050f, .044f, .048f)), .04f); d = sm(d, ell(h, v(s*.106f, 1.478f, .0f), v(.020f, .040f, .026f)), .012f); }
    d = sm(d, ell(h, v(0, 1.392f, .070f), v(.040f, .030f, .044f)), .03f); d = sm(d, ell(h, v(0, 1.462f, .138f), v(.020f, .024f, .026f)), .012f); put(d, SKIN);
    put(ell(h, v(0, 1.556f, -.018f), v(.118f, .092f, .116f)), CIGAR); for (int s = -1; s <= 1; s += 2) put(cap(h, v(s*.112f, 1.54f, .0f), v(s*.100f, 1.41f, .015f), .020f, .013f), CIGAR);   // the leather cap, ear flaps down
    for (int s = -1; s <= 1; s += 2) { put(cap(h, v(s*.050f, 1.585f, .098f), v(s*.050f, 1.590f, .122f), .036f, .034f), METAL); put(ell(h, v(s*.050f, 1.590f, .148f), v(.026f, .024f, .012f)), ORANGE); } put(cap(h, v(-.02f, 1.588f, .118f), v(.02f, 1.588f, .118f), .010f, .010f), METAL);
    { float t = fabsf(h.y - 1.588f) - .012f; float o = ell(h, v(0, 1.556f, -.018f), v(.124f, .098f, .122f)); put(fmaxf(o, t), INKM); }
    for (int i = 0; i < 7; i++) { float a = -.9f + i * .3f; put(len(sub(h, v(sinf(a) * .098f, 1.545f - fabsf(a) * .035f, .078f - fabsf(a) * .035f))) - .024f, HAIR); }
    put(cap(p, v(0, 1.33f, .0f), v(0, 1.22f, -.01f), .048f, .06f), SKIN); { float s = torus(p, v(0, 1.245f, .015f), .085f, .040f, 1.45f); s = sm(s, cap(p, v(.05f, 1.215f, .10f), v(.095f, 1.05f, .17f), .036f, .026f), .03f); put(s, WHITE); }
    float b = ell(p, v(0, 1.11f, .0f), v(.165f, .135f, .115f)); b = sm(b, ell(p, v(0, .93f, .02f), v(.185f, .20f, .155f)), .10f); for (int s = -1; s <= 1; s += 2) b = sm(b, ell(p, v(s*.150f, 1.150f, 0), v(.066f, .058f, .066f)), .05f);
    put(b, fabsf(p.x) < .008f && p.z > 0 ? GOLD : SHIRT); put(torus(p, v(0, .955f, .300f), .165f, .017f, -.55f), INKM); { V q = rotx(p, v(0, .955f, .300f), -.55f); put(ell(q, v(0, .955f, .300f), v(.040f, .040f, .020f)), GOLD); for (int i = 0; i < 3; i++) { float a = 1.5708f + i * 2.0944f; put(cap(q, v(0, .955f, .300f), v(cosf(a) * .16f, .955f + sinf(a) * .16f, .300f), .010f, .010f), METAL); } }
    V S[2] = {v(-.180f, 1.140f, 0), v(.180f, 1.140f, 0)}, E[2] = {v(-.300f, .955f, .06f), v(.305f, .965f, .06f)}, W[2] = {v(-.178f, 1.005f, .245f), v(.172f, 1.020f, .250f)}, D[2] = {v(.35f, .6f, .35f), v(-.35f, .6f, .35f)}, U[2] = {v(-.5f, .1f, .9f), v(.5f, .1f, .9f)}; int K[2] = {0, 0}; arms(p, S, E, W, D, U, K, .062f, .036f, .74f, 1.15f);
}
static void lionel(V p, int pose) {   // retired. He still can't walk past a window
    V hc = v(0, 1.50f, .03f); V h = rotx(roty(rotz(p, hc, pose ? -.10f : .07f), hc, pose ? .16f : -.26f), hc, pose ? .20f : .02f);
    float d = ell(h, v(0, 1.560f, .010f), v(.080f, .108f, .098f)); d = sm(d, ell(h, v(0, 1.455f, .038f), v(.058f, .088f, .066f)), .05f); d = sm(d, ell(h, v(0, 1.382f, .066f), v(.030f, .030f, .032f)), .03f); d = sm(d, cap(h, v(0, 1.548f, .096f), v(0, 1.480f, .162f), .013f, .019f), .014f);
    for (int s = -1; s <= 1; s += 2) { d = sm(d, ell(h, v(s*.060f, 1.490f, .058f), v(.026f, .020f, .030f)), .02f); d = sm(d, ell(rotz(h, v(s*.09f, 1.525f, 0), s * -.18f), v(s*.094f, 1.525f, -.005f), v(.020f, .042f, .014f)), .010f); } put(d, SKIN);
    put(ell(h, v(0, 1.605f, -.030f), v(.086f, .082f, .098f)), HAIR); for (int s = -1; s <= 1; s += 2) { put(ell(h, v(s*.080f, 1.555f, -.028f), v(.018f, .062f, .062f)), HAIR); put(cap(h, v(s*.004f, 1.452f, .118f), v(s*.040f, 1.446f, .096f), .0072f, .0036f), HAIR); } put(cap(h, v(-.045f, 1.655f, .055f), v(.055f, 1.668f, .03f), .020f, .016f), HAIR);
    put(cap(p, v(0, 1.385f, .010f), v(0, 1.27f, -.01f), .050f, .060f), SHIRT); put(torus(p, v(0, 1.352f, .006f), .046f, .018f, 1.5f), SHIRT);
    float b = ell(p, v(0, 1.165f, .0f), v(.165f, .145f, .095f)); b = sm(b, ell(p, v(0, .98f, .0f), v(.135f, .20f, .095f)), .08f); for (int s = -1; s <= 1; s += 2) b = sm(b, ell(p, v(s*.150f, 1.225f, 0), v(.060f, .052f, .058f)), .05f); put(b, SHIRT);
    put(cap(p, v(-.155f, 1.27f, .085f), v(.13f, 1.00f, .115f), .0105f, .0105f), GOLD); put(box(p, v(.150f, .955f, .095f), v(.060f, .055f, .030f), .012f), CIGAR); put(box(p, v(.150f, .975f, .122f), v(.050f, .020f, .010f), .006f), GOLD);   // the bag of tools
    V S[2] = {v(-.180f, 1.215f, 0), v(.180f, 1.215f, 0)}, E[2], W[2], D[2], U[2]; int K[2]; glove = WHITE;
    if (!pose) { E[0] = v(-.305f, 1.080f, .07f); W[0] = v(-.012f, 1.275f, .240f); D[0] = v(.10f, 1, .06f); U[0] = v(-.2f, .1f, 1); K[0] = 1; E[1] = v(.330f, 1.100f, .04f); W[1] = v(.335f, 1.320f, .13f); D[1] = v(-.15f, 1, .05f); U[1] = v(.2f, 0, 1); K[1] = 0; put(cap(p, v(.300f, 1.385f, .175f), v(.215f, 1.620f, .185f), .0085f, .0065f), METAL); put(cap(p, v(.215f, 1.620f, .185f), v(.190f, 1.605f, .185f), .0065f, .005f), METAL); }
    else { E[0] = v(-.300f, 1.105f, .10f); W[0] = v(-.085f, 1.330f, .215f); D[0] = v(.75f, .55f, -.05f); U[0] = v(0, 0, 1); K[0] = 0; E[1] = v(.300f, 1.115f, .10f); W[1] = v(.095f, 1.330f, .225f); D[1] = v(-.75f, .55f, -.05f); U[1] = v(0, 0, 1); K[1] = 0; float k = ell(p, v(-.004f, 1.408f, .235f), v(.082f, .062f, .030f)); k = sm(k, ell(p, v(.03f, 1.325f, .245f), v(.060f, .070f, .020f)), .03f); put(k + .004f * sinf(p.x * 90) * sinf(p.y * 70), ORANGE); }
    arms(p, S, E, W, D, U, K, .046f, .030f, .86f, 1.06f); glove = SKIN;
}
static void barry(V p) {   // the back seat, about four in the morning
    V hc = v(0, 1.42f, .02f); V p0 = add(p, v(.02f, .03f, 0)); V h = rotx(roty(rotz(p0, hc, -.42f), hc, .20f), hc, -.20f);
    float d = ell(h, v(0, 1.535f, .02f), v(.112f, .122f, .118f)); d = sm(d, ell(h, v(0, 1.440f, .045f), v(.104f, .080f, .096f)), .05f); for (int s = -1; s <= 1; s += 2) { d = sm(d, ell(h, v(s*.062f, 1.425f, .070f), v(.050f, .044f, .054f)), .03f); d = sm(d, ell(h, v(s*.120f, 1.505f, .010f), v(.018f, .034f, .024f)), .012f); }
    d = sm(d, ell(h, v(0, 1.490f, .152f), v(.028f, .026f, .028f)), .014f); put(d, SKIN); for (int s = -1; s <= 1; s += 2) put(ell(h, v(s*.104f, 1.535f, -.035f), v(.026f, .056f, .068f)), HAIR); put(cap(h, v(-.095f, 1.628f, .02f), v(.075f, 1.655f, .045f), .012f, .006f), HAIR);
    { float t = fabsf(rotz(h, v(0, 1.60f, 0), .14f).y - 1.592f) - .015f; float o = ell(h, v(0, 1.535f, .02f), v(.121f, .131f, .127f)); put(fmaxf(o, t), ORANGE); put(cap(h, v(.105f, 1.59f, .05f), v(.150f, 1.40f, .06f), .012f, .024f), ORANGE); put(ell(h, v(.156f, 1.385f, .06f), v(.028f, .034f, .012f)), ORANGE); }   // his tie. It's not on his neck
    put(cap(p, v(0, 1.36f, .0f), v(0, 1.24f, -.01f), .070f, .085f), SKIN); float b = ell(p, v(0, 1.13f, .0f), v(.215f, .160f, .135f)); b = sm(b, ell(p, v(0, .95f, .055f), v(.225f, .200f, .200f)), .10f); for (int s = -1; s <= 1; s += 2) b = sm(b, ell(p, v(s*.185f, 1.190f, 0), v(.084f, .072f, .082f)), .06f);
    { float o = .040f + (1.26f - p.y) * .34f; int sh = p.z > 0 && fabsf(p.x) < fminf(o, .13f); int nk = p.z > 0 && p.y > 1.17f && fabsf(p.x) < (p.y - 1.17f) * .8f; put(b, nk ? SKIN : sh ? WHITE : SHIRT); }
    V S[2] = {v(-.220f, 1.180f, .01f), v(.220f, 1.180f, .01f)}, E[2] = {v(-.300f, .960f, .08f), v(.300f, .955f, .08f)}, W[2] = {v(-.090f, 1.000f, .270f), v(.095f, .965f, .275f)}, D[2] = {v(.9f, .1f, .1f), v(-.9f, .15f, .1f)}, U[2] = {v(0, .3f, 1), v(0, .3f, 1)}; int K[2] = {0, 0}; arms(p, S, E, W, D, U, K, .066f, .042f, .82f, 1.15f);
}
static void groom(V p) {   // getting married on Saturday, if anybody finds his car
    V hc = v(0, 1.50f, .03f); V h = rotx(roty(rotz(p, hc, .08f), hc, -.14f), hc, -.10f);
    float d = ell(h, v(0, 1.555f, .015f), v(.100f, .112f, .106f)); d = sm(d, box(h, v(0, 1.452f, .045f), v(.082f, .058f, .070f), .045f), .05f); d = sm(d, ell(h, v(0, 1.402f, .085f), v(.044f, .028f, .036f)), .02f); d = sm(d, ell(h, v(0, 1.502f, .140f), v(.020f, .024f, .026f)), .012f); for (int s = -1; s <= 1; s += 2) d = sm(d, ell(h, v(s*.106f, 1.525f, 0), v(.016f, .034f, .022f)), .010f); put(d, SKIN);
    put(ell(h, v(0, 1.618f, -.012f), v(.108f, .074f, .110f)), HAIR); for (int i = 0; i < 6; i++) put(cap(h, v(-.07f + i * .028f, 1.655f, .065f), v(-.085f + i * .036f, 1.700f, .10f), .022f, .008f), HAIR); { V q = rotz(h, v(0, 1.66f, 0), -.20f); float r = sqrtf((q.x-.015f)*(q.x-.015f) + (q.z)*(q.z)); float a = atan2f(q.z, q.x - .015f); float top = 1.735f + .030f * cosf(a * 6); float o = fmaxf(fabsf(r - .092f) - .007f, fmaxf(q.y - top, 1.665f - q.y)); put(o * .7f, GOLD); }   // a plastic crown
    for (int s = -1; s <= 1; s += 2) put(box(h, v(s*.044f, 1.540f, .118f), v(.036f, .020f, .012f), .008f), INKM); put(cap(h, v(-.03f, 1.548f, .124f), v(.03f, 1.548f, .124f), .007f, .007f), INKM);
    put(cap(p, v(0, 1.38f, .0f), v(0, 1.26f, -.01f), .072f, .092f), SKIN); float b = ell(p, v(0, 1.175f, .0f), v(.225f, .150f, .125f)); b = sm(b, ell(p, v(0, .98f, .020f), v(.175f, .200f, .135f)), .09f); for (int s = -1; s <= 1; s += 2) { b = sm(b, ell(p, v(s*.200f, 1.235f, 0), v(.090f, .078f, .084f)), .06f); b = sm(b, ell(p, v(s*.080f, 1.170f, .085f), v(.090f, .064f, .050f)), .04f); }
    { float u = (p.x * .72f + (p.y - 1.13f) * .69f); int sash = fabsf(u) < .040f && p.z > -.05f; int nk = p.z > 0 && p.y > 1.255f && fabsf(p.x) < (p.y - 1.255f) * 1.0f; put(b, nk ? SKIN : sash ? WHITE : SHIRT); }
    V S[2] = {v(-.245f, 1.225f, .01f), v(.245f, 1.225f, .01f)}, E[2] = {v(-.385f, 1.180f, .06f), v(.365f, 1.030f, .03f)}, W[2] = {v(-.360f, 1.420f, .13f), v(.270f, .890f, .14f)}, D[2] = {v(.1f, 1, .1f), v(-.8f, -.1f, .3f)}, U[2] = {v(-.3f, 0, 1), v(.2f, .3f, 1)}; int K[2] = {0, 0}; arms(p, S, E, W, D, U, K, .072f, .046f, .10f, 1.3f);
    put(cap(p, v(-.335f, 1.440f, .235f), v(-.325f, 1.600f, .235f), .040f, .056f), ORANGE); put(torus(p, v(-.325f, 1.622f, .235f), .056f, .010f, 1.45f), WHITE);
}
#include "sdf5.inc"
static float map(V p, int who) { best = 1e9f; bm = -1; if (who < 2) richie(p, who); else if (who == 2 || who == 11 || who == 12) { shoe = who == 2 ? 0 : who - 10; newgirl(p); } else if (who < 5) auntie(p, who - 3); else if (who == 5) clerk(p); else if (who == 6) gran(p); else if (who < 9) lionel(p, who - 7); else if (who == 9) barry(p); else if (who < 13) groom(p); else if (who < 15) sonny(p, who - 13); else if (who < 17) deacon(p, who - 15); else if (who < 19) ortiz(p, who - 17); else if (who < 21) sage(p, who - 19); else if (who < 23) clay(p, who - 21); else linda(p); return best; }
void sculpt(int who, float yaw, float cx, float cy, float ppu, int W, int H, const float *L, int *mat, float *nb, float *zb, uint8_t *lit, float *loc) {
    float s = sinf(yaw), c = cosf(yaw); V l = nrm(v(L[0], L[1], L[2]));
#define TO(q) v((q).x * c - (q).z * s, (q).y, (q).x * s + (q).z * c)
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int i = y * W + x; V o = v(cx + (x + .5f - W * .5f) / ppu, cy - (y + .5f - H * .5f) / ppu, 1.2f); float t = 0, d = 1; for (int k = 0; k < 110 && t < 2.4f; k++) { V q = v(o.x, o.y, o.z - t); d = map(TO(q), who); if (d < .0006f) break; t += d * .8f; }
        mat[i] = -1; zb[i] = 1e9f; lit[i] = 1; if (d >= .002f) continue; V q = v(o.x, o.y, o.z - t); float e = .0012f; V n = v(map(TO(v(q.x+e, q.y, q.z)), who) - map(TO(v(q.x-e, q.y, q.z)), who), map(TO(v(q.x, q.y+e, q.z)), who) - map(TO(v(q.x, q.y-e, q.z)), who), map(TO(v(q.x, q.y, q.z+e)), who) - map(TO(v(q.x, q.y, q.z-e)), who)); n = nrm(n); map(TO(q), who); mat[i] = bm; nb[i*3] = n.x; nb[i*3+1] = n.y; nb[i*3+2] = n.z; zb[i] = 1.2f - q.z; V lo = TO(q); loc[i*3] = lo.x; loc[i*3+1] = lo.y; loc[i*3+2] = lo.z;
        V a = add(q, mul(n, .006f)); float u = .004f; for (int k = 0; k < 50 && u < .8f; k++) { float g = map(TO(add(a, mul(l, u))), who); if (g < .0008f) { lit[i] = 0; break; } u += fmaxf(g, .004f); } }
}
