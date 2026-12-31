// STEP ON IT. One of the girls driving like the video's rolling: flat out, all of the road, through whichever gap opens first.
// She has the whole route as a smooth line with the corners rounded off, knows how fast each bend can be taken, and ten times a second plays the next
// couple of seconds forward for every line across the road (and again with a dab of the brakes), with every car and everybody on foot carrying on as they
// are, and takes the one that gets her through soonest. Corners she throws it in sideways. (Included by traffic.cpp.)
struct CutPt { float x, z, ux, uz, k, v, lo, hi; };   // every STEP metres: where, which way, how tightly it bends (+ right), how fast, and how far over she can go to either side
struct Cut {
    uint32_t id = 0; float gx = 0, gz = 0, at = 0, lat = 0, think = 0, want = 99, still = 0, nos = 1, burn = 0, slideT = 0, seen = 0, clearFor = 0, shove = 0, horn = 0, jam = 0, last = -9; int swaps = 0, side = 0, close = 0, gear = 0; size_t known = 0; bool threat = false, sliding = false, round = false; std::vector<CutPt> p;
    float len() const { return p.empty() ? 0 : (p.size() - 1) * 2.5f; }
};
static Cut cut; static const float CUTSTEP = 2.5f;
static CutPt cutAt(float s) { const float f = clampf(s / CUTSTEP, 0, (float)cut.p.size() - 1.001f); const size_t i = (size_t)f; const float t = f - i; const CutPt &a = cut.p[i], &b = cut.p[i + 1]; CutPt q = b; q.x = lerpf(a.x, b.x, t); q.z = lerpf(a.z, b.z, t); q.ux = lerpf(a.ux, b.ux, t); q.uz = lerpf(a.uz, b.uz, t); const float l = sqrtf(q.ux * q.ux + q.uz * q.uz) + 1e-4f; q.ux /= l; q.uz /= l; q.k = lerpf(a.k, b.k, t); q.v = std::min(a.v, b.v); return q; }
// with the law about: junction by junction over the street grid, round whichever ones have got a cop car sat on them
static void cutHeat(const Car &c, float tx, float tz, std::vector<V3> &g) {
    const float hv = c.vx * c.vx + c.vz * c.vz > 9 ? atan2f(c.vx, c.vz) : c.h; int d = headingDir(hv), ix[2], iz[2]; const bool ns = fmodf(c.x, 96.f) < 16, ew = fmodf(c.z, 96.f) < 16; if (ns && !ew && (d & 1)) d = cosf(hv) > 0 ? 2 : 0; if (ew && !ns && !(d & 1)) d = sinf(hv) > 0 ? 1 : 3; float k[2]; const Field &f = fieldTo(tx, tz, true);
    for (int i = 0; i < 2; i++) { const float away = ahead(c, i ? (d + 2) & 3 : d, ix[i], iz[i]); k[i] = ix[i] < 0 || iz[i] < 0 || ix[i] >= GN || iz[i] >= GN || f.d[ix[i]][iz[i]] == 0xffff ? 1e8f : away + f.d[ix[i]][iz[i]] + (i ? (c.vx * c.vx + c.vz * c.vz > 144 ? 520 : 150) : 0); }
    const int w = k[1] < k[0]; if (k[w] > 1e7f) return; if (w) d = (d + 2) & 3; int x = ix[w], z = iz[w]; g.push_back({c.x, 0, c.z});
    for (int n = 0; n < 16; n++) { g.push_back({x * 96 + 8.f, 0, z * 96 + 8.f}); if ((x * 96 + 8 - tx) * (x * 96 + 8 - tx) + (z * 96 + 8 - tz) * (z * 96 + 8 - tz) < 80 * 80) break; const int e = routeDir(d, x, z, tx, tz, true); if (e < 0) break; d = e; x += (int)DX[e]; z += (int)DZ[e]; }
}
static bool cutPlan(const Car &c, float tx, float tz, float top, bool heat) {
    std::vector<V3> g, q; if (heat && roadAt(c.x, c.z)) cutHeat(c, tx, tz, g); if (g.size() < 3) { g.clear(); gps::line(c.x, c.z, tx, tz, g, c.h); } for (auto &a : g) if (q.empty() || (a.x - q.back().x) * (a.x - q.back().x) + (a.z - q.back().z) * (a.z - q.back().z) > 1) q.push_back(a);
    cut.p.clear(); cut.gx = tx; cut.gz = tz; cut.at = 0; cut.known = 0; if (q.size() < 2) return false;
    {   // down the middle of the street, not slantwise across it from wherever she happens to be
        auto mid = [](V3 &a, const V3 &b) { if (!roadAt(a.x, a.z) || !roadAt(b.x, b.z)) return; const float dx = fabsf(a.x - b.x), dz = fabsf(a.z - b.z); if (dx < 8.5f && dz > 9) a.x = b.x; else if (dz < 8.5f && dx > 9) a.z = b.z; }; if (q.size() > 2) { mid(q[0], q[1]); mid(q.back(), q[q.size() - 2]); } }
    // round the corners off
    std::vector<V2> r; r.push_back({q[0].x, q[0].z});
    for (size_t i = 1; i + 1 < q.size(); i++) {
        float ax = q[i].x - q[i - 1].x, az = q[i].z - q[i - 1].z, bx = q[i + 1].x - q[i].x, bz = q[i + 1].z - q[i].z; const float la = sqrtf(ax * ax + az * az), lb = sqrtf(bx * bx + bz * bz); ax /= la; az /= la; bx /= lb; bz /= lb;
        const float a = acosf(clampf(ax * bx + az * bz, -1, 1)); if (a < 0.12f) { r.push_back({q[i].x, q[i].z}); continue; }
        const float T = std::min(17.f * tanf(std::min(a, 2.4f) / 2), 0.46f * std::min(la, lb)), Rr = T / tanf(std::min(a, 3.0f) / 2), sd = az * bx - ax * bz > 0 ? 1.f : -1.f; const int n = 2 + (int)(a * 5);
        for (int j = 0; j <= n; j++) { const float f = a * j / n, u = Rr * sinf(f) - T, w = sd * Rr * (1 - cosf(f)); r.push_back({q[i].x + ax * u + az * w, q[i].z + az * u - ax * w}); }
    }
    r.push_back({q.back().x, q.back().z});
    // evenly spaced from here on
    float left = 0; for (size_t i = 0; i + 1 < r.size(); i++) { float dx = r[i + 1].x - r[i].x, dz = r[i + 1].z - r[i].z; const float l = sqrtf(dx * dx + dz * dz); if (l < 0.01f) continue; dx /= l; dz /= l; float s = left; for (; s < l; s += CUTSTEP) cut.p.push_back({r[i].x + dx * s, r[i].z + dz * s, dx, dz, 0, top, -2, 2}); left = s - l; }
    if (cut.p.size() < 4) return false;
    for (size_t i = 1; i + 1 < cut.p.size(); i++) { const CutPt &a = cut.p[i - 1], &b = cut.p[i + 1]; const float dx = b.x - a.x, dz = b.z - a.z, l = sqrtf(dx * dx + dz * dz) + 1e-4f; cut.p[i].ux = dx / l; cut.p[i].uz = dz / l; }
    for (size_t i = 2; i + 2 < cut.p.size(); i++) { const CutPt &a = cut.p[i - 2], &b = cut.p[i + 2]; cut.p[i].k = (a.uz * b.ux - a.ux * b.uz) / (CUTSTEP * 4) * -1; }   // + is to the right
    const float hold = 20.f * CAR_TYPES[c.type].grip / 9.f * (1 - 0.18f * weather::wetness());
    for (auto &a : cut.p) if (fabsf(a.k) > 0.008f) a.v = std::min(top, std::max(7.f, sqrtf(hold / fabsf(a.k))));
    cut.p.back().v = cut.p[cut.p.size() - 2].v = 6; for (size_t i = cut.p.size() - 1; i-- > 0;) cut.p[i].v = std::min(cut.p[i].v, sqrtf(cut.p[i + 1].v * cut.p[i + 1].v + 2 * 9.5f * CUTSTEP));   // and brake in time for them
    return true;
}
static bool cutOk(float x, float z) {   // room for a car here?
    if (!roadAt(x, z)) { int k; const float d = city::driveDist(x, z, &k, 0, 12, false); if (d < 1e8f ? d > city::drives[k].half - 1.5f : !world::drivable(world::cellAt(x, z))) return false; }
    float px, pz; return !world::collide(x, z, 1.45f, 0.6f, world::height(x, z), px, pz);
}
static void cutRoad(float upto) {   // how wide is it along here, and is there a crest that'd have her in the air just before a corner? Looked up as she gets to it
    const size_t n = std::min(cut.p.size(), (size_t)(upto / CUTSTEP) + 1); int most = 9; for (; cut.known < n && (most-- > 0 || cut.known * CUTSTEP < cut.at + 32); cut.known++) {   // a few at a time: it's a lot of asking what's solid
        const size_t i = cut.known; CutPt &a = cut.p[i]; a.lo = a.hi = 0; for (float o = 1.2f; o < 6.2f; o += 1.2f) { if (a.hi > o - 1.3f && cutOk(a.x - a.uz * o, a.z + a.ux * o)) a.hi = o; if (a.lo < 1.3f - o && cutOk(a.x + a.uz * o, a.z - a.ux * o)) a.lo = -o; }
        if (i >= 2 && i + 2 < cut.p.size()) { const float drop = 2 * world::height(a.x, a.z) - world::height(cut.p[i - 2].x, cut.p[i - 2].z) - world::height(cut.p[i + 2].x, cut.p[i + 2].z); bool bend = false; for (size_t q = i; q < std::min(cut.p.size(), i + 16) && !bend; q++) bend = fabsf(cut.p[q].k) > 0.02f; const float v = drop > 0.05f ? sqrtf((bend ? 16.f : 60.f) * 25 / drop) : 99; if (v < a.v) { a.v = std::max(9.f, v); for (size_t q = i; q-- > 0;) { const float m = sqrtf(cut.p[q + 1].v * cut.p[q + 1].v + 2 * 11.f * CUTSTEP); if (cut.p[q].v <= m) break; cut.p[q].v = m; } } }
    }
}
// who's she just missed, and what's she got to say about it
static void cutTalk(Car &c, float dt) {
    static uint32_t seen[8]; static float seenT[8]; static int next = 0; static float quiet = 0, slid = 0, up = 0, hp = 100; static uint32_t id = 0; if (id != c.id) { id = c.id; quiet = 4; slid = up = 0; hp = c.health; } quiet -= dt; for (auto &t : seenT) t -= dt;
    const int w = crew::driverOf(c.id); auto tell = [&](const char *k, float gap) { if (quiet > 0 || w < 0) return; texts::say(w, k); quiet = gap; };
    const float sp = sqrtf(c.vx * c.vx + c.vz * c.vz); const bool hurt = c.health < hp - 0.9f; hp = c.health;
    if (hurt) { quiet = std::min(quiet, 1.f); tell("CUT HIT", 8); for (auto &t : seenT) t = std::max(t, 0.6f); }
    if (c.drift > 0) slid += dt; else { if (slid > 0.75f && sp > 11 && !hurt) tell("CUT SIDEWAYS", 11); slid = 0; }
    if (c.air) up += dt; else { if (up > 0.5f && !hurt) tell("CUT AIR", 10); up = 0; }
    if (sp < 14 || c.air) return; const float fx = c.vx / sp, fz = c.vz / sp;
    for (auto &o : cars) { if (&o == &c || o.wrecked || !o.hasDriver) continue; const float dx = o.x - c.x, dz = o.z - c.z; if (dx * dx + dz * dz > 64) continue;
        const float al = fabsf(sinf(o.h) * fx + cosf(o.h) * fz), gap = fabsf(dx * fz - dz * fx) - al * CAR_TYPES[o.type].wid / 2 - (1 - al) * CAR_TYPES[o.type].len / 2 - CAR_TYPES[c.type].wid / 2, rel = (c.vx - o.vx) * (c.vx - o.vx) + (c.vz - o.vz) * (c.vz - o.vz);
        if (fabsf(dx * fx + dz * fz) > 3.2f || gap > 1.7f || rel < 81) continue; bool known = false; for (int i = 0; i < 8; i++) if (seen[i] == o.id && seenT[i] > 0) known = true; if (known) continue;
        seen[next] = o.id; seenT[next] = 3; next = (next + 1) & 7; cut.close++; audio::nearMiss(o.id, o.x, o.z); shakeCamera(0.10f); if (cut.close % 3 == 1) tell("CUT CLOSE", 9); }
}
// something to cut up: while she's at it the traffic turns up on the road she's about to take, both sides of it, instead of any old street
static bool cutTraffic(Car &out) {
    if (cut.p.size() < 60 || cut.at + 150 > cut.len() - 30) return false; const Car *me = carById(cut.id); if (!me || !me->hoon) return false;
    for (int t = 0; t < 8; t++) {
        const float s = std::min(cut.at + 135 + rnd() * 75, cut.len() - 30); const CutPt a = cutAt(s);
        if (!roadAt(a.x, a.z)) {   // out on one of the drives
            int k; float q; if (city::driveDist(a.x, a.z, &k, &q, 8, false) > 8 || !city::drives[k].traffic) continue; const city::Drive &dv = city::drives[k]; if (!dv.loop && (q < 30 || q > dv.len() - 30)) continue; float x, z, hx, hz; city::at(dv, q, x, z, hx, hz); const int w = (hx * a.ux + hz * a.uz > 0) == (rnd() < 0.6f) ? 1 : -1; hx *= w; hz *= w; x -= hz * dv.half * 0.45f; z += hx * dv.half * 0.45f;
            bool clear = (x - P.x) * (x - P.x) + (z - P.z) * (z - P.z) > 105 * 105; for (auto &o : cars) if ((o.x - x) * (o.x - x) + (o.z - z) * (o.z - z) < 13 * 13) clear = false; if (!clear) continue;
            out = Car(); out.x = x; out.z = z; out.h = atan2f(hx, hz); out.dir = headingDir(out.h); out.y = world::height(x, z); out.vx = hx * 9; out.vz = hz * 9; out.lights = true; out.hasDriver = true; out.rib = (int16_t)k; out.ribS = q; out.ribDir = (int8_t)w; return true;
        }
        if (std::max(fabsf(a.ux), fabsf(a.uz)) < 0.985f) continue;
        const int d0 = headingDir(atan2f(a.ux, a.uz)), d = rnd() < 0.6f ? d0 : (d0 + 2) & 3, ix = (int)floorf((a.x - 8) / 96.f + 0.5f), iz = (int)floorf((a.z - 8) / 96.f + 0.5f); if (fabsf(a.x - ix * 96 - 8) + fabsf(a.z - iz * 96 - 8) < 20) continue; const bool vert = !(d & 1);
        const float x = vert ? ix * 96 + laneOff(d, false) : a.x, z = vert ? a.z : iz * 96 + laneOff(d, false); if (!roadAt(x, z) || (x - P.x) * (x - P.x) + (z - P.z) * (z - P.z) < 105 * 105) continue;
        bool clear = true; for (auto &o : cars) if (fabsf(o.x - x) < 21 && fabsf(o.z - z) < 21 && (vert ? fabsf(o.x - x) < 4 : fabsf(o.z - z) < 4)) { clear = false; break; } if (!clear) continue;
        out = Car(); out.x = x; out.z = z; out.h = dirHeading(d); out.dir = d; out.y = world::height(x, z); out.vx = DX[d] * 9; out.vz = DZ[d] * 9; out.lights = true; out.hasDriver = true; return true;
    }
    return false;
}
static bool cutDrive(Car &c, float dt, float tx, float tz, CarInput &out, bool heat = false) {
    if (cut.id != c.id && !(P.passenger && P.car >= 0 && &cars[P.car] == &c) && tclock - cut.last < 1.f && tclock >= cut.last) return false;   // one at a time: whoever's got you aboard first
    const CarType &t = CAR_TYPES[c.type]; const float top = std::min(t.top, 50.f) * 0.98f;
    if (cut.id != c.id) { cut = Cut(); cut.id = c.id; } cut.last = tclock; if (cut.p.empty() || fabsf(cut.gx - tx) + fabsf(cut.gz - tz) > 6) { if (!cutPlan(c, tx, tz, top, heat)) return false; const CutPt a = cutAt(0); cut.lat = -(c.x - a.x) * a.uz + (c.z - a.z) * a.ux; }
    if (c.reverseT > 0) { cut.still = 0; c.hoon = false; }
    float bd = 1e9f, bs = cut.at; for (float s = std::max(0.f, cut.at - 5); s <= std::min(cut.len(), cut.at + 25); s += 1.25f) { const CutPt a = cutAt(s); const float q = (c.x - a.x) * (c.x - a.x) + (c.z - a.z) * (c.z - a.z); if (q < bd) { bd = q; bs = s; } } cut.at = bs;
    if (bd > 15 * 15) { cut.p.clear(); return cutPlan(c, tx, tz, top, heat) && false; }   // knocked right off it: next time round there's a new line from here
    const float sp = sqrtf(c.vx * c.vx + c.vz * c.vz), hv = sp > 2.5f ? atan2f(c.vx, c.vz) : c.h; const CutPt me = cutAt(cut.at); const float lat = -(c.x - me.x) * me.uz + (c.z - me.z) * me.ux; cutRoad(cut.at + 130);
    if (cut.horn > 0) cut.horn -= dt; if (cut.shove > 0) cut.shove -= dt;
    if (sp < 9 && cut.want < 9 && cut.at > 12 && cut.at < cut.len() - 30) { if ((cut.jam += dt) > 0.35f && cut.horn <= 0) { cut.horn = 2.4f; audio::lock(5, c.x, c.z); } } else cut.jam = 0;   // nobody's moving: lean on the horn till they do
    if (cut.burn > 0) cut.burn -= dt; else if (heat && cut.len() - cut.at < 100) { c.evadeT = 0; cut.nos = std::min(1.f, cut.nos + dt / 9.f); } else cut.nos = std::min(1.f, cut.nos + dt / 9.f);
    // ---- which gap?
    if ((cut.think -= dt) <= 0) {
        cut.think = 0.09f; enum { NT = 15 }; const float DT = 0.16f; struct Ob { float x, z, vx, vz, hx, hz, len, wid, now; bool foot, foe; float tt, nx, nz; }; static Ob ob[80]; int nob = 0; const float reach = 26 + sp * 2.6f;
        for (auto &o : cars) { if (&o == &c || nob >= 68 || (cut.shove > 0 && o.ai != AI_CABLE)) continue; const float dx = o.x - c.x, dz = o.z - c.z, f = dx * me.ux + dz * me.uz; const bool foe = o.ai == AI_PURSUIT || o.ai == AI_GANG; if (dx * dx + dz * dz > reach * reach || f < (foe ? 3.5f : -12.f)) continue; /* no use worrying about who's behind you or leaning on you */ ob[nob++] = {o.x, o.z, o.vx, o.vz, sinf(o.h), cosf(o.h), CAR_TYPES[o.type].len / 2, CAR_TYPES[o.type].wid / 2, 0, false, foe, 99, 0, 0};
            if (o.ai == AI_TRAFFIC && o.rib < 0) {   // he's indicating, or already half way round: that's where he'll be
                Ob &q = ob[nob - 1]; if (o.lockT > 0.2f && fabsf(wrapAngle(dirHeading(o.dir) - o.h)) > 0.25f) { q.tt = 0.12f; const float v = std::max(4.f, sqrtf(o.vx * o.vx + o.vz * o.vz)); q.nx = DX[o.dir] * v; q.nz = DZ[o.dir] * v; }
                else if (o.nextDir >= 0 && o.nextDir != o.dir) { int ix, iz; const float away = ahead(o, o.dir, ix, iz) - 5.f, v = std::max(2.5f, sqrtf(o.vx * o.vx + o.vz * o.vz)); if (away < 30) { q.tt = std::max(0.f, away) / v; q.nx = DX[o.nextDir] * 6.5f; q.nz = DZ[o.nextDir] * 6.5f; } }
            } }
        for (auto &p : peds::list) { if (nob >= 80) break; if (p.state == PED_DEAD) continue; const float dx = p.x - c.x, dz = p.z - c.z, f = dx * me.ux + dz * me.uz; if (f < 1 || f > 55 || dx * dx + dz * dz > 60 * 60 || !world::drivable(world::cellAt(p.x, p.z))) continue; ob[nob++] = {p.x, p.z, sinf(p.h) * p.speed, cosf(p.h) * p.speed, 0, 1, 0.9f, 0.9f, 0, true, false, 99, 0, 0}; }
        const float amax = std::min(19.f * t.grip / 9.f, sp * 1.8f + 3), latv = -c.vx * me.uz + c.vz * me.ux; static const float DEC[4] = {0, 0, 8, 19}, SLOWER[4] = {0, 0.35f, 0.9f, 1.7f}; struct Slot { CutPt a; float v; } way[4][NT];   // foot down, as she is, off the gas, standing on the brakes
        for (int b = 0; b < 4; b++) { float v = sp, s = cut.at; for (int i = 0; i < NT; i++) { v = b == 3 ? std::max(0.f, v - 19 * DT) : b ? std::max(4.5f, std::min(cutAt(s).v + 2, v - DEC[b] * DT)) : std::min(cutAt(s).v + 2, v + (v < 14 ? 11 : 5) * DT); s += v * DT; way[b][i].a = cutAt(s); way[b][i].v = v; } }
                for (int n = 0; n < nob; n++) { Ob &o = ob[n]; const float dx = o.x - c.x, dz = o.z - c.z, co = fabsf(o.hx * me.ux + o.hz * me.uz), si = fabsf(o.hx * me.uz - o.hz * me.ux); o.now = fabsf(dx * me.ux + dz * me.uz) - (co * o.len + si * o.wid) - t.len / 2; }
        float lo = me.lo, hi = me.hi; for (float q = 0; q < std::max(8.f, sp * 1.1f); q += CUTSTEP) { const CutPt &a = cut.p[std::min(cut.known - 1, (size_t)((cut.at + q) / CUTSTEP))]; lo = std::max(lo, a.lo); hi = std::min(hi, a.hi); } if (lo > hi) lo = hi = (lo + hi) / 2;
        // where the next bend wants her: out wide first, then in tight
        float bias = std::min(3.2f, hi), biasW = 0.035f; for (float q = 0; q < 60; q += 5) { const CutPt a = cutAt(cut.at + q); if (fabsf(a.k) > 0.03f) { const float sd = a.k > 0 ? 1.f : -1.f; bias = q > 14 ? (sd > 0 ? lo : hi) * 0.75f : (sd > 0 ? hi : lo) * 0.35f; biasW = 0.09f; break; } }
        float best = 1e9f, bl = cut.lat; int bb = 0; float bt = 99; enum { NL = 10 };
        for (int j = 0; j <= NL; j++) {
            const float L = j == NL ? clampf(cut.lat, lo, hi) : lerpf(lo, hi, j / (float)(NL - 1));
            for (int b = 0; b < (heat ? 2 : 4); b++) {
                float hit = 99, squeeze = 0, l = lat, lv = latv, v0 = std::max(sp, 6.f);
                for (int i = 0; i < NT && hit > 90; i++) {
                    const float tt = (i + 1) * DT; { const float w = clampf(((L - l) * v0 / (6.5f + v0 * 0.46f) - lv) * 5.f, -amax, amax); lv += w * DT; l += lv * DT; } const CutPt &a = way[b][i].a; const float x = a.x - a.uz * l, z = a.z + a.ux * l;
                    for (int n = 0; n < nob; n++) { const Ob &o = ob[n]; const float t1 = std::min(tt, o.tt), t2 = tt - t1, dx = o.x + o.vx * t1 + o.nx * t2 - x, dz = o.z + o.vz * t1 + o.nz * t2 - z; if (fabsf(dx) > 13 || fabsf(dz) > 13) continue; const float f = fabsf(dx * a.ux + dz * a.uz); const float w = fabsf(-dx * a.uz + dz * a.ux), co = fabsf(o.hx * a.ux + o.hz * a.uz), si = fabsf(o.hx * a.uz - o.hz * a.ux);
                        const float gf = f - (co * o.len + si * o.wid) - t.len / 2, gw = w - (si * o.len + co * o.wid) - t.wid / 2; if (gf > 0.6f + tt * 0.5f || (gf > 0.05f && gf > o.now - 0.12f)) continue; if (gw < (o.foot ? 0.7f : (o.foe ? 0.7f : 0.30f) + (si > 0.4f ? tt * 0.35f : tt * 0.08f))) { hit = tt; break; } if (gw < 1.1f) squeeze = std::max(squeeze, 1.1f - gw); }
                }
                const float cost = (hit < 90 ? 6 + 30 * (1 - hit / (NT * DT)) : 0) + squeeze * 0.35f + 0.10f * fabsf(L - lat) + (fabsf(L - cut.lat) > 0.9f ? 0.35f : 0) + (L < -1 ? 0.15f : 0) + (heat ? 0.f : 0.26f) * std::max(0.f, 1 - fabsf(L) / 2.4f)   /* splitting the middle's for when there's no lane to be had */ + biasW * fabsf(L - bias) + SLOWER[b] + (b && b != cut.gear ? 0.25f : 0);
                if (cost < best) { best = cost; bl = L; bb = b; bt = hit; }
            }
        }
        if (fabsf(bl - cut.lat) > 1.5f) cut.swaps++; cut.lat = bl; cut.threat = bt < 90; cut.want = 99; cut.clearFor = bt < 90 || bb ? 0 : cut.clearFor + 0.09f;
        cut.gear = bb; if (bb) cut.want = std::max(0.f, way[bb][2].v - (bb == 1 ? 0.f : 1.f)); if (bt < 0.5f && sp < 7) cut.want = std::min(cut.want, 1.5f);   // nowhere to go but behind somebody, for now
        if (heat) cut.want = std::max(cut.want, sp < 6 ? 8.f : 15.f);   // not stopping for anybody
    }
    if (P.passenger && P.car >= 0 && &cars[P.car] == &c) cutTalk(c, dt);
    // ---- drive it
    float want = std::min(cutAt(cut.at + sp * 0.2f).v, cut.want); const float ahead_ = 6.5f + sp * (cut.sliding ? 0.34f : 0.46f); CutPt a = cutAt(cut.at + ahead_); const CutPt &rm = cut.p[std::min(cut.known - 1, (size_t)((cut.at + ahead_) / CUTSTEP))]; const float L = clampf(cut.lat, rm.lo, rm.hi) * (cut.len() - cut.at < 16 ? 0.7f : 1.f); const float ax = a.x - a.uz * L, az = a.z + a.ux * L;
    if (c.reverseT > 0) { out = steerTo(c, ax, az, want, dt); return true; }
    c.hoon = true; const float e = wrapAngle(atan2f(ax - c.x, az - c.z) - hv), en = wrapAngle(atan2f(ax - c.x, az - c.z) - c.h); out = CarInput{0, 0, 0, false};
    float turn = 0, tight = 0; for (float q = sp * 0.18f; q < sp * 0.18f + 24; q += CUTSTEP) { const float k = cutAt(cut.at + q).k; turn += k * CUTSTEP; if (q < sp * 0.18f + 9) tight = std::max(tight, fabsf(k)); }   // how much of a corner is this, and has it started
    const bool round = c.drift <= 0 && fabsf(en) > (cut.round ? 0.35f : 1.0f) && sp < 9; cut.round = round; if (c.drift <= 0 && fabsf(en) > 0.7f) want = std::min(want, 7.5f); if (cut.shove > 0) want = std::min(want, 6.5f);
    if (c.drift <= 0 && !round && fabsf(e) > 0.6f && sp > 11) want = std::min(want, 9.f);   // the line's off to one side: get hold of it first
    if (round) {   // pointing the wrong way: spin her round on the spot
        out.steer = en > 0 ? -1.f : 1.f; out.throttle = 1; out.handbrake = canSideways(c.type) && sp < 7.2f && !cut.threat; if (sp > 7.2f) { out.throttle = 0; out.brake = 0.5f; }
    } else if (c.drift <= 0) {
        cut.sliding = false; out.steer = clampf(-en * 2.6f, -1, 1); if (sp < want) out.throttle = clampf((want - sp) / 3.f, 0.3f, 1); else if (sp > want + 1.5f) out.brake = clampf((sp - want) / 5.f, 0, 1);
        if (fabsf(turn) > 0.62f && tight > 0.03f && sp > 13 && canSideways(c.type) && cut.slideT <= 0 && fabsf(e) < 0.6f && !cut.threat && !c.air && e * turn < 0.12f) { cut.sliding = true; cut.side = turn > 0 ? 1 : -1; out.handbrake = true; out.steer = (float)cut.side; out.throttle = 1; out.brake = 0; }
        if (cut.slideT > 0) cut.slideT -= dt;
    } else {   // sideways: gas on, and the wheel says how much
        const float need = 2 * sinf(clampf(e, -1.4f, 1.4f)) / ahead_ * std::max(sp, 6.f) * -c.side, g = 0.55f + 0.2f * t.steer, s = clampf((need / g - 0.30f - 1.75f * clampf(c.slip + c.slipV * 0.10f, 0, 0.95f)) / 0.5f, -1, 1);   // how fast she's got to come round, and what the wheel has to do about it from here
        const bool more = fabsf(turn) > 0.30f || fabsf(e) > 0.28f; out.throttle = 1; out.steer = more ? s * c.side : 0; if (c.driftT < 0.16f && need > 0.4f) { out.handbrake = true; out.steer = (float)c.side; } if (fabsf(e) > 0.9f && sp > 10) { out.throttle = 0; out.brake = 0.7f; } else if (sp > want + 3 && more) { out.throttle = 0.4f; out.brake = 0.35f; } cut.slideT = 0.5f;
    }
    // nitro when there's nothing in the way for a good while
    if (cut.burn <= 0 && cut.nos > 0.6f && !cut.threat && cut.clearFor > 0.35f && c.drift <= 0 && want > sp + 5 && sp > 9 && cutAt(cut.at + 45).v > sp + 4 && fabsf(en) < 0.12f && fabsf(e) < 0.12f) { cut.burn = 1.1f + rnd() * 0.6f; cut.nos = 0; }
    if (cut.burn > 0 && (out.brake > 0 || c.drift > 0 || want < sp)) cut.burn = 0; c.nos = cut.burn > 0 ? 1.f : 0.f;
    if (sp < 1.2f && want > 2) { if ((cut.still += dt) > 0.9f) { cut.still = 0; c.reverseT = 1.0f; cut.think = 0; } } else cut.still = std::max(0.f, cut.still - dt * 2);
    if (want < 0.5f) { out.throttle = 0; out.brake = 1; if (sp < 0.8f) { out.brake = 0; out.handbrake = true; if ((cut.seen += dt) > 1.4f) { cut.seen = 0; cut.shove = 2.2f; cut.think = 0; audio::lock(5, c.x, c.z); } } } else cut.seen = 0;
    static const bool lg = getenv("SF_CUTLOG") != 0; if (lg) printf("CUT %.2f at %.0f/%.0f lat %.1f>%.1f sp %.1f want %.1f/%.1f drift %.0f slip %.2f turn %.2f e %.2f thr %d nos %.0f pos %.1f %.1f\n", tclock, cut.at, cut.len(), lat, cut.lat, sp, want, cut.want, c.drift, c.slip, turn, e, cut.threat, c.nos, c.x, c.z);
    return true;
}
