// The city as it's laid out: what every eight metres is, how high it stands, where the streets go, how far out the sea is, and the map of it all. It comes out
// the same every time, so it's worked out once, at home (SF_PLAN=write), and the handheld reads the answer: a second or more it doesn't spend on the loading
// screen. No plan, or one for some other city? Then it's worked out on the spot, as ever. SF_PLAN=check does both and compares. Included by world.cpp.
static uint32_t planKey() {   // is this plan for this city? The things it's worked out from, all but the code (that's what SF_PLAN=check is for)
    uint64_t k = 1; const int n[3] = {NC, MM, city::GN}; k = fnv(n, sizeof n, k); for (auto &d : DISTRICTS) { const float f[3] = {d.sx, d.sz, (float)d.style}; k = fnv(f, sizeof f, k); } for (auto &h : HILLS) { const float f[4] = {h.x, h.z, h.h, h.r}; k = fnv(f, sizeof f, k); }
    for (auto &d : city::drives) if (d.kind != city::D_STUB) { const int f[3] = {(int)d.p.size(), (int)d.kind, (int)(d.half * 2)}; k = fnv(f, sizeof f, k); k = fnv(d.name, strlen(d.name), k); } return (uint32_t)(k ^ k >> 32);
}
static const int PLAN_V = (NC + 1) * (NC + 1);
static std::vector<uint8_t> planOut() {
    std::vector<uint8_t> o; auto put = [&](const void *d, size_t n) { o.insert(o.end(), (const uint8_t *)d, (const uint8_t *)d + n); }; const uint32_t k = planKey(); const float sh[5] = {gateZ0, gateZ1, bayX0, bayX1, bayX2}; put("SFPL", 4); put(&k, 4); put(sh, sizeof sh); city::plan(o);
    for (uint8_t *a : {cells, dists, over, cut, seaD}) put(a, NC * NC); const uint8_t *h = (const uint8_t *)H; for (int b = 3; b >= 0; b--) for (int i = 0; i < PLAN_V; i++) o.push_back(h[i * 4 + b]);   // the heights a byte at a time: they squeeze better that way
    put(mapPx.data(), mapPx.size()); return o;
}
static bool planIn(const uint8_t *p, long n) {
    const uint8_t *const e = p + n; uint32_t k; float sh[5]; if (!p || n < 28 || memcmp(p, "SFPL", 4)) return false; memcpy(&k, p + 4, 4); if (k != planKey()) return false; memcpy(sh, p + 8, sizeof sh); p += 28;
    const size_t rest = (size_t)NC * NC * 5 + (size_t)PLAN_V * 4 + (size_t)MM * MM * 4; if (!city::plan(p, e, rest)) return false; gateZ0 = sh[0]; gateZ1 = sh[1]; bayX0 = sh[2]; bayX1 = sh[3]; bayX2 = sh[4];
    for (uint8_t *a : {cells, dists, over, cut, seaD}) { memcpy(a, p, NC * NC); p += NC * NC; } const uint8_t *a = p, *b = a + PLAN_V, *c = b + PLAN_V, *d = c + PLAN_V; uint32_t w; for (int i = 0; i < PLAN_V; i++) { w = (uint32_t)a[i] << 24 | b[i] << 16 | c[i] << 8 | d[i]; memcpy(&H[i], &w, 4); } p = d + PLAN_V;
    mapPx.assign(p, p + (size_t)MM * MM * 4); return true;
}
static void lay();
void init() {
    for (uint8_t **a : {&cells, &dists, &over, &cut, &seaD}) *a = (uint8_t *)calloc(NC * NC, 1); H = (float *)calloc(PLAN_V, sizeof(float)); city::init(); const char *how = getenv("SF_PLAN"); long n = 0; uint8_t *f = how && strcmp(how, "check") ? 0 : (uint8_t *)plat_load("plan.bin", &n);
    if (how || !planIn(f, n)) { if (!how) plat_log("plan: working it out"); lay(); }
#ifndef __vita__
    if (how && !strcmp(how, "write")) { const auto o = planOut(); if (FILE *w = fopen("assets/plan.bin", "wb")) { fwrite(o.data(), 1, o.size(), w); fclose(w); } printf("PLAN written %d\n", (int)o.size()); }
    if (how && !strcmp(how, "check")) {   // (another compiler may round a height differently in the last place: that's not another city)
        const auto o = planOut(); const std::vector<float> h(H, H + PLAN_V); const std::vector<uint8_t> m = mapPx; const size_t flat = o.size() - (size_t)PLAN_V * 4 - (size_t)MM * MM * 4; bool same = f && n == (long)o.size() && !memcmp(o.data(), f, flat); float dh = 0; int dm = 0;
        city::init(); if (same && (same = planIn(f, n))) { for (int i = 0; i < PLAN_V; i++) dh = std::max(dh, fabsf(h[i] - H[i])); for (size_t i = 0; i < m.size(); i++) dm = std::max(dm, abs(m[i] - mapPx[i])); } else lay(); printf("PLAN %s heights %.5f map %d\n", same && dh < 0.002f && dm < 3 ? "same" : "OUT OF DATE: SF_PLAN=write ./san-ferro-desktop, then python3 tools/squeeze.py", dh, dm);
    }
#endif
    free(f);
}
