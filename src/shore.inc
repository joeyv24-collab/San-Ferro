// Included by world.cpp: everything the coast and the drives bring with them. The drives' own mesh (smooth asphalt, kerbs,
// paint), both bridges, piers and their sheds, the Ferry Building, the ballpark, the big park and the islands.
typedef std::function<bool(float, float)> InChunk;

// ---------------------------------------------------------------- the drives
static bool lawn(float x, float z) {   // open ground in the big park and out at the point: no trees planted here
    static const float L[][3] = {{330,2164,40},{470,2184,34},{760,2160,52},{1360,2160,70},{1564,2140,46},{1290,2148,26},{1690,2166,30},{230,1700,60},{300,1650,40}};
    for (auto &l : L) if ((x - l[0]) * (x - l[0]) + (z - l[1]) * (z - l[1]) < l[2] * l[2]) return true;
    return false;
}
static void driveMesh(Gen &g, int ci, int cj) {
    float X0 = ci * CHUNK, Z0 = cj * CHUNK, X1 = X0 + CHUNK, Z1 = Z0 + CHUNK;
    const RGB ASPH = rgb(132, 128, 124), KERB = rgb(206, 198, 178), LINE = rgb(22, 18, 28), YEL = rgb(226, 176, 62), WHT = rgb(226, 221, 206), RED = rgb(150, 84, 70), RAIL = rgb(98, 94, 96);
    for (size_t k = 0; k < city::drives.size(); k++) {
        const city::Drive &d = city::drives[k]; float R = d.half + 4;
        if (d.x1 < X0 - R || d.x0 > X1 + R || d.z1 < Z0 - R || d.z0 > Z1 + R) continue;
        int n = (int)d.p.size(); bool ave = d.kind == city::D_AVENUE, park = d.kind == city::D_PARK, stub = d.kind == city::D_STUB, red = k == 0, tram = k == 1;
        auto norml = [&](int i) { int a = i - 1, b = i + 1; if (d.loop) { if (a < 0) a = n - 2; if (b >= n) b = 1; } else { a = std::max(0, a); b = std::min(n - 1, b); }
            float x = d.p[b].x - d.p[a].x, z = d.p[b].z - d.p[a].z, l = sqrtf(x * x + z * z) + 1e-5f; return V2{z / l, -x / l}; };   // to the left of travel
        auto other = [&](float x, float z) { for (size_t j = 0; j < city::drives.size(); j++) { if (j == k) continue; const city::Drive &o = city::drives[j]; float q = o.half; if (x < o.x0 - q || x > o.x1 + q || z < o.z0 - q || z > o.z1 + q) continue;
            for (size_t i = 0; i < o.p.size(); i++) if ((o.p[i].x - x) * (o.p[i].x - x) + (o.p[i].z - z) * (o.p[i].z - z) < q * q + 9) return true; } return false; };
        for (int i = 0; i + 1 < n; i++) {
            V2 a = d.p[i], b = d.p[i + 1]; float mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2; if (mx < X0 || mx >= X1 || mz < Z0 || mz >= Z1) continue;
            V2 na = norml(i), nb = norml(i + 1);
            const bool span = cellAt(mx, mz) == C_BRIDGE; auto hy = [&](float x, float z, float px, float pz) { if (!span) return height(x, z); const float dk = deckH(px, pz); return cellAt(px, pz) == C_BRIDGE ? dk : std::max(dk, height(x, z)); };   // on a bridge the edge of the road is the edge of the world
            auto at = [&](int e, float w, float o) { V2 p = e ? b : a, q = e ? nb : na; float x = p.x + q.x * w, z = p.z + q.z * w; return V3{x, hy(x, z, p.x, p.z) + o, z}; };
            auto band = [&](MeshBuilder &m, float w0, float w1, float t0, float t1, float o, RGB c) {   // w: across (left +), t: along 0..1
                auto P = [&](float w, float t) { V3 p = at(0, w, 0), q = at(1, w, 0); float x = lerpf(p.x, q.x, t), z = lerpf(p.z, q.z, t); return V3{x, hy(x, z, lerpf(a.x, b.x, t), lerpf(a.z, b.z, t)) + o + 0.05f, z}; };
                m.quad(P(w1, t0), P(w0, t0), P(w0, t1), P(w1, t1), c); };
            float S = 1.f / GROUND_SCALE[G_ASPHALT]; bool mid = other(mx, mz);
            auto P2 = [&](float w, float t) { V3 p = at(0, w, 0), q = at(1, w, 0); float x = lerpf(p.x, q.x, t), z = lerpf(p.z, q.z, t); return V3{x, hy(x, z, lerpf(a.x, b.x, t), lerpf(a.z, b.z, t)) + 0.14f, z}; };
            int C4 = 4, T = 1; if (!span) for (; C4 < 12; C4 *= 2, T *= 2) {   // where the ground kinks (a junction, the foot of a hill) use a finer mesh, so it can't poke through
                float worst = 0; for (int c = 0; c < C4; c++) for (int t = 0; t < T; t++) { float w0 = lerpf(-d.half, d.half, c / (float)C4), w1 = lerpf(-d.half, d.half, (c + 1) / (float)C4), t0 = t / (float)T, t1 = (t + 1) / (float)T; V3 q0 = P2(w0, t0), q1 = P2(w1, t0), q2 = P2(w0, t1), q3 = P2(w1, t1), m = P2((w0 + w1) / 2, (t0 + t1) / 2);
                    worst = std::max(worst, m.y - (q0.y + q1.y + q2.y + q3.y) / 4); worst = std::max(worst, P2((w0 + w1) / 2, t0).y - (q0.y + q1.y) / 2); worst = std::max(worst, P2(w0, (t0 + t1) / 2).y - (q0.y + q2.y) / 2); }
                if (worst < 0.06f) break;
            }
            for (int c = 0; c < C4; c++) for (int t = 0; t < T; t++) {
                float w0 = lerpf(-d.half, d.half, c / (float)C4), w1 = lerpf(-d.half, d.half, (c + 1) / (float)C4), t0 = t / (float)T, t1 = (t + 1) / (float)T; V3 p[4] = {P2(w1, t0), P2(w0, t0), P2(w0, t1), P2(w1, t1)};
                V3 nn = cross(p[1] - p[0], p[2] - p[0]); RGB col = shade(ASPH, (0.62f + 0.25f * faceLight(nn)) * 1.1f); MeshBuilder &m = g.gr[G_ASPHALT];
                size_t v0 = m.v.size(); m.quad(p[0], p[1], p[2], p[3], col); for (size_t v = v0; v < m.v.size(); v++) { m.v[v].u = m.v[v].x * S; m.v[v].v = m.v[v].z * S; }
            }
            if (red && !mid) for (int s = -1; s <= 1; s += 2) band(g.op, s * 1.0f - 0.0f, s * 4.3f, 0, 1, 0.105f, RED);   // the transit lanes, which everyone parks in
            if (tram) for (float w : {-3.3f, -1.9f, 1.9f, 3.3f}) band(g.op, w - 0.09f, w + 0.09f, 0, 1, 0.12f, RAIL);
            if (!mid) {
                if (park) { if (i % 2 == 0) band(g.op, -0.13f, 0.13f, 0.1f, 0.9f, 0.13f, YEL); }
                else for (int s = -1; s <= 1; s += 2) band(g.op, s * 0.24f - 0.11f, s * 0.24f + 0.11f, 0, 1, 0.13f, YEL);
                if (ave && d.half > 7.5f && i % 2 == 0) for (int s = -1; s <= 1; s += 2) band(g.op, s * d.half * 0.5f - 0.1f, s * d.half * 0.5f + 0.1f, 0.15f, 0.65f, 0.13f, WHT);
            }
            for (int s = -1; s <= 1; s += 2) {
                float ex = mx + na.x * s * (d.half + 1.6f), ez = mz + na.z * s * (d.half + 1.6f); uint8_t c = cellAt(ex, ez);
                if (c == C_BRIDGE || c == C_ROAD || c == C_WATER || other(ex, ez)) continue;
                if (park) { band(g.op, s * (d.half - 0.5f) - 0.08f, s * (d.half - 0.5f) + 0.08f, 0, 1, 0.13f, WHT); continue; }
                band(g.op, s * d.half - 0.1f, s * d.half + 0.32f * s + 0.1f, 0, 1, 0.14f, KERB); band(g.op, s * (d.half - 0.2f) - 0.07f, s * (d.half - 0.2f) + 0.07f, 0, 1, 0.135f, LINE);
            }
            // lamps and trees down both sides
            if (stub || other(mx, mz)) continue;
            int step = ave ? 6 : 9, side = (i / step) % 2 ? 1 : -1;
            auto spot = [&](int s, float off, float &x, float &z) { x = mx + na.x * s * off; z = mz + na.z * s * off; uint8_t c = cellAt(x, z); return (c == C_WALK || c == C_PLAZA || (c == C_PARK && park) || (c == C_DRIVE)) && !other(x, z) && !rob::blocksLot(x - 1, z - 1, x + 1, z + 1) && !gangs::blocksLot(x - 1, z - 1, x + 1, z + 1) && city::driveDist(x, z, 0, 0, 12) >= d.half + 1; };
            float lx, lz;
            if (i % step == 2 && spot(side, d.half + 1.5f, lx, lz)) { bool ax = fabsf(na.x) > fabsf(na.z); lampDir(g, lx, lz, ax ? -side * (na.x > 0 ? 1.f : -1.f) : 0, ax ? 0 : -side * (na.z > 0 ? 1.f : -1.f)); }
            if (ave && i % 4 == 0) for (int s = -1; s <= 1; s += 2) if ((i / 4 + s) % 3 && spot(s, d.half + 2.4f, lx, lz)) { Rng pr(hash2(i, (int)k * 2 + s, 8118)); if (tram || k == 2) palm(g, lx, lz, pr.r(0.95f, 1.15f), pr); else tree(g, lx, lz, pr.r(0.7f, 0.85f)); }
        }
    }
}
// ---------------------------------------------------------------- bits
static void solid(Gen &g, float x0, float y0, float z0, float x1, float y1, float z1, RGB c, bool shadow = true) {   // a box you can bump into, with an inked top edge
    g.op.box(x0, y0, z0, x1, y1, z1, c); g.boxes.push_back({x0, z0, x1, z1, y1}); if (shadow) boxShadow(g, x0, z0, x1, z1, y1 - y0, 0);
}
static void barrel(Gen &g, bool alongX, float x0, float z0, float x1, float z1, float y, float h, RGB c, RGB end) {   // a round-topped roof
    const int N = 6; auto pt = [&](int i, int e) { float a = PI * i / N, u = -cosf(a), w = sinf(a) * h; return alongX ? V3{e ? x1 : x0, y + w, lerpf(z0, z1, (u + 1) / 2)} : V3{lerpf(x0, x1, (u + 1) / 2), y + w, e ? z1 : z0}; };
    for (int i = 0; i < N; i++) { V3 a = pt(i, 0), b = pt(i, 1), c2 = pt(i + 1, 1), d = pt(i + 1, 0); if (alongX) g.op.quadShaded(a, b, c2, d, c); else g.op.quadShaded(d, c2, b, a, c);
        V3 m0 = alongX ? V3{x0, y, (z0 + z1) / 2} : V3{(x0 + x1) / 2, y, z0}, m1 = alongX ? V3{x1, y, (z0 + z1) / 2} : V3{(x0 + x1) / 2, y, z1}; g.op.tri(m0, a, d, end); g.op.tri(m0, d, a, end); g.op.tri(m1, b, c2, end); g.op.tri(m1, c2, b, end); }
}
static void clockFace(Gen &g, float x, float y, float z, int face, float r) { Inked ink_(g, 0.12f);   // stuck at 4:20, like everyone inside
    V3 u = face < 2 ? V3{1, 0, 0} : V3{0, 0, 1}, n = face == 0 ? V3{0, 0, 1} : face == 1 ? V3{0, 0, -1} : face == 2 ? V3{1, 0, 0} : V3{-1, 0, 0}; if (face == 1 || face == 2) u = u * -1.f;
    V3 c = {x, y, z}; auto P = [&](float a, float b, float o) { return V3{c.x + u.x * a + n.x * o, c.y + b, c.z + u.z * a + n.z * o}; };
    const int N = 12; for (int i = 0; i < N; i++) { float a = i * 2 * PI / N, b = (i + 1) * 2 * PI / N; g.op.tri(P(0, 0, 0.05f), P(cosf(a) * r * 1.12f, sinf(a) * r * 1.12f, 0.05f), P(cosf(b) * r * 1.12f, sinf(b) * r * 1.12f, 0.05f), INK); g.op.tri(P(0, 0, 0.1f), P(cosf(a) * r, sinf(a) * r, 0.1f), P(cosf(b) * r, sinf(b) * r, 0.1f), rgb(250, 244, 224)); g.neon.tri(P(0, 0, 0.12f), P(cosf(a) * r, sinf(a) * r, 0.12f), P(cosf(b) * r, sinf(b) * r, 0.12f), rgb(120, 110, 80)); }
    auto hand = [&](float ang, float l, float w) { float s = sinf(ang), k = cosf(ang); g.op.quad(P(-k * w, s * w, 0.16f), P(k * w, -s * w, 0.16f), P(s * l + k * w, k * l - s * w, 0.16f), P(s * l - k * w, k * l + s * w, 0.16f), INK); };
    hand(130 * PI / 180, r * 0.55f, r * 0.08f); hand(120 * PI / 180, r * 0.82f, r * 0.05f);
}
// a painted board on two posts, facing the camera (south) unless told otherwise: 0 south, 2 east, 3 west
static void notice(Gen &g, float x, float z, float wd, const char *a, const char *b, RGB bg, RGB ink, int face = 0, float y = -1e9f) {
    static const float ANG[4] = {0, PI, PI / 2, -PI / 2}; if (y < -1e8f) y = height(x, z); ::town::Art A(&g.op, 0, m4trans(x, y, z) * m4roty(ANG[face])); A.sign(0, 0, 0.9f, wd, 2.5f, a, b, bg, ink, 0.95f);
    float hx = face < 2 ? wd / 2 : 0.6f, hz = face < 2 ? 0.6f : wd / 2; g.boxes.push_back({x - hx, z - hz, x + hx, z + hz, y + 2.4f});
}
// ---------------------------------------------------------------- the waterfront
static void pierShed(Gen &g, const city::Pier &p) { Inked ink_(g, 0.12f);   // a long shed down the pier with a big arched front on the street end
    float x0 = p.x0 + 6, x1 = p.x1 - 6, z0 = p.z0 + 6, z1 = p.z1 - 6, y = 2.5f, h = 7; RGB wall = hash2(p.num, 3) & 1 ? rgb(236, 226, 200) : rgb(214, 222, 220), roof = hash2(p.num, 5) & 1 ? rgb(92, 128, 136) : rgb(168, 92, 72);
    // the street end is wherever the land is; the shed stops 14 m short of it
    if (p.vert) { while (z1 > z0 && cellAt((x0 + x1) / 2, z1 + 10) != C_PIER) z1 -= 4; z0 += 14; } else { while (x0 < x1 && cellAt(x0 - 10, (z0 + z1) / 2) != C_PIER) x0 += 4; x1 -= 14; }
    if (x1 - x0 < 14 || z1 - z0 < 14) return;
    solid(g, x0, y, z0, x1, y + h, z1, wall); barrel(g, !p.vert, x0 - 0.6f, z0 - 0.6f, x1 + 0.6f, z1 + 0.6f, y + h, 3.6f, roof, shade(wall, 0.9f));
    for (float t = 6; t < (p.vert ? z1 - z0 : x1 - x0) - 6; t += 9) for (int s = 0; s < 2; s++) {   // loading doors down both sides
        RGB dc = ((int)t / 9) % 3 ? rgb(70, 96, 104) : rgb(200, 120, 60);
        if (p.vert) { float x = s ? x1 + 0.04f : x0 - 0.04f; V3 a = {x, y, z0 + t}, b = {x, y, z0 + t + 5}, c = {x, y + 4.4f, z0 + t + 5}, d = {x, y + 4.4f, z0 + t}; if (s) g.op.quad(b, a, d, c, dc); else g.op.quad(a, b, c, d, dc); }
        else { float z = s ? z1 + 0.04f : z0 - 0.04f; V3 a = {x0 + t, y, z}, b = {x0 + t + 5, y, z}, c = {x0 + t + 5, y + 4.4f, z}, d = {x0 + t, y + 4.4f, z}; if (s) g.op.quad(a, b, c, d, dc); else g.op.quad(b, a, d, c, dc); }
    }
    // the headhouse: taller, white, an arch, a flagpole
    float a0 = p.vert ? z1 - 3 : x0 - 3, w0 = (p.vert ? x0 : z0) - 2.5f, w1 = (p.vert ? x1 : z1) + 2.5f, mid = (w0 + w1) / 2; RGB wh = rgb(246, 242, 228);
    if (p.vert) solid(g, w0, y, a0, w1, y + 11, a0 + 5, wh); else solid(g, a0, y, w0, a0 + 5, y + 11, w1, wh);
    if (p.vert) { solid(g, mid - 5, y + 11, a0, mid + 5, y + 13.4f, a0 + 5, wh, false); g.op.box(w0 - 0.4f, y + 10.4f, a0 - 0.2f, w1 + 0.4f, y + 11, a0 + 5.4f, rgb(200, 168, 96)); }
    else { solid(g, a0, y + 11, mid - 5, a0 + 5, y + 13.4f, mid + 5, wh, false); g.op.box(a0 - 0.4f, y + 10.4f, w0 - 0.4f, a0 + 5.2f, y + 11, w1 + 0.4f, rgb(200, 168, 96)); }
    const int N = 8; float R = 4.6f, f = p.vert ? a0 + 5.06f : a0 - 0.06f; auto P = [&](float u, float v2) { return p.vert ? V3{mid + u, y + v2, f} : V3{f, y + v2, mid + u}; };   // the arch: dark mouth, white keystones
    g.op.quad(P(-R, 0), P(R, 0), P(R, 4), P(-R, 4), rgb(48, 52, 66)); g.op.quad(P(R, 0), P(-R, 0), P(-R, 4), P(R, 4), rgb(48, 52, 66));
    for (int i = 0; i < N; i++) { float a = PI * i / N, b = PI * (i + 1) / N; g.op.tri(P(0, 4), P(cosf(a) * R, 4 + sinf(a) * R), P(cosf(b) * R, 4 + sinf(b) * R), rgb(48, 52, 66)); g.op.tri(P(0, 4), P(cosf(b) * R, 4 + sinf(b) * R), P(cosf(a) * R, 4 + sinf(a) * R), rgb(48, 52, 66)); }
    float px = p.vert ? mid : a0 + 2.5f, pz = p.vert ? a0 + 2.5f : mid; g.op.box(px - 0.12f, y + 13.4f, pz - 0.12f, px + 0.12f, y + 20, pz + 0.12f, rgb(230, 230, 235)); g.op.box(px, y + 18.2f, pz - 0.05f, px + 2.6f, y + 19.8f, pz + 0.05f, rgb(214, 60, 48));
    g.glows.push_back({{p.vert ? mid : a0 - 3, y, p.vert ? a0 + 8 : mid}, rgb(255, 214, 140), 10});
}
static void ferrisWheel(Gen &g, float px, float wz) { Inked ink_(g, 0.12f);
    float R = 14, cy = 2.5f + R + 3, zf = wz + 1.6f, zb = wz - 1.6f; int N = 16;
    RGB rim = rgb(240, 240, 245), sp = rgb(200, 200, 210);
    static const RGB GC[] = {rgb(230, 50, 50), rgb(250, 200, 40), rgb(40, 150, 220), rgb(80, 190, 90)};
    for (int i = 0; i < N; i++) {
        float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N;
        for (float zz : {zf, zb}) {
            V3 o0 = {px + cosf(a0) * R, cy + sinf(a0) * R, zz}, o1 = {px + cosf(a1) * R, cy + sinf(a1) * R, zz};
            V3 i0 = {px + cosf(a0) * (R - 0.7f), cy + sinf(a0) * (R - 0.7f), zz}, i1 = {px + cosf(a1) * (R - 0.7f), cy + sinf(a1) * (R - 0.7f), zz};
            g.op.quad(i0, i1, o1, o0, rim);
            if (zz == zf) g.neon.quad({o0.x, o0.y, zz + 0.05f}, {o1.x, o1.y, zz + 0.05f}, {px + cosf(a1) * (R - 0.3f), cy + sinf(a1) * (R - 0.3f), zz + 0.05f}, {px + cosf(a0) * (R - 0.3f), cy + sinf(a0) * (R - 0.3f), zz + 0.05f}, NEON[i % 6]);
            if (i % 2 == 0) { float ca = cosf(a0), sa = sinf(a0), nx = -sa * 0.15f, ny = ca * 0.15f;
                g.op.quad({px + nx, cy + ny, zz}, {px - nx, cy - ny, zz}, {px + ca * R - nx, cy + sa * R - ny, zz}, {px + ca * R + nx, cy + sa * R + ny, zz}, sp); }
        }
        if (i % 4 == 0 || i % 4 == 2) {   // gondolas hang under every other rim joint
            float gx2 = px + cosf(a0) * R, gy = cy + sinf(a0) * R;
            g.op.box(gx2 - 0.9f, gy - 2.4f, wz - 1.1f, gx2 + 0.9f, gy - 0.6f, wz + 1.1f, GC[(i / 2) % 4]);
            g.op.box(gx2 - 1.0f, gy - 0.6f, wz - 1.2f, gx2 + 1.0f, gy - 0.4f, wz + 1.2f, rgb(245, 245, 240));
        }
    }
    g.op.box(px - 0.8f, cy - 0.8f, zb - 0.6f, px + 0.8f, cy + 0.8f, zf + 0.6f, rgb(90, 90, 100));   // hub
    for (float zz : {zf + 0.9f, zb - 0.9f}) for (int s2 = -1; s2 <= 1; s2 += 2) {   // A-frame legs
        V3 a = {px + s2 * 8.f, 2.5f, zz}, b = {px + s2 * 6.6f, 2.5f, zz}, c = {px + s2 * 0.2f, cy, zz}, d = {px + s2 * 1.2f, cy, zz};
        g.op.quadShaded(b, a, d, c, rgb(200, 60, 50));
    }
    g.op.box(px - 9, 2.5f, wz - 4, px + 9, 3.3f, wz + 4, rgb(170, 160, 150));   // platform + ticket booth
    g.op.box(px + 10, 2.5f, wz + 2, px + 13, 5.2f, wz + 5, rgb(230, 60, 60));
    g.boxes.push_back({px - 9, wz - 4, px + 9, wz + 4, 3.3f}); g.boxes.push_back({px + 10, wz + 2, px + 13, wz + 5, 5.2f});
    g.boxes.push_back({px - 1, wz - 2.5f, px + 1, wz + 2.5f, cy});
    for (int s2 = -1; s2 <= 1; s2 += 2) g.boxes.push_back({px + s2 * 7.4f - 0.6f, wz - 2.5f, px + s2 * 7.4f + 0.6f, wz + 2.5f, 8.f});
    boxShadow(g, px - R, wz - 2, px + R, wz + 2, cy + R, 0);
    g.glows.push_back({{px, 2.5f, wz + 6}, rgb(255, 120, 200), 14});
}
static void ferryBuilding(Gen &g) { Inked ink_(g, 0.12f);   // a long arcade with a clock tower in the middle, facing up Markup Street
    float x0 = 3352, x1 = 3374, z0 = 1178, z1 = 1298, y = groundMax(x0, z0, x1, z1), base = y - 2; RGB wall = rgb(232, 220, 194), trim = rgb(250, 246, 234), roof = rgb(150, 78, 62);
    solid(g, x0, base, z0, x1, y + 9, z1, wall); hipRoof(g, x0 - 0.8f, z0 - 0.8f, x1 + 0.8f, z1 + 0.8f, y + 9, 3.6f, roof);
    g.op.box(x0 - 0.5f, y + 8.4f, z0 - 0.5f, x1 + 0.5f, y + 9.05f, z1 + 0.5f, trim);
    for (int s = 0; s < 2; s++) for (float z = z0 + 4; z < z1 - 5; z += 7.3f) {   // the arcade, both long sides
        float x = s ? x1 + 0.05f : x0 - 0.05f; auto Q = [&](float a, float b, float h0, float h1, RGB c) { V3 p = {x, y + h0, a}, q = {x, y + h0, b}, r = {x, y + h1, b}, t = {x, y + h1, a}; if (s) g.op.quad(q, p, t, r, c); else g.op.quad(p, q, r, t, c); };
        Q(z, z + 4.6f, 0, 4.6f, rgb(64, 60, 74)); Q(z + 0.7f, z + 3.9f, 4.6f, 5.4f, rgb(64, 60, 74)); Q(z + 0.6f, z + 1.9f, 6.2f, 7.8f, rgb(96, 120, 142)); Q(z + 2.7f, z + 4.f, 6.2f, 7.8f, rgb(96, 120, 142));
        if (!s) { V3 p = {x - 0.02f, y + 0.2f, z + 0.3f}, q = {x - 0.02f, y + 0.2f, z + 4.3f}; g.neon.quad(p, q, {q.x, y + 4.4f, q.z}, {p.x, y + 4.4f, p.z}, rgb(120, 90, 46)); }
    }
    float cx = (x0 + x1) / 2 - 2, cz = 1238, r = 4.6f;   // the tower: square shaft, clock, belfry, little temple on top
    solid(g, cx - r, y + 8, cz - r, cx + r, y + 38, cz + r, trim); g.boxes.push_back({cx - r, cz - r, cx + r, cz + r, y + 60});
    for (float h : {15.f, 24.f, 38.f}) g.op.box(cx - r - 0.5f, y + h, cz - r - 0.5f, cx + r + 0.5f, y + h + 0.7f, cz + r + 0.5f, rgb(206, 178, 116));
    clockFace(g, cx, y + 31.5f, cz + r, 0, 3.4f); clockFace(g, cx, y + 31.5f, cz - r, 1, 3.4f); clockFace(g, cx + r, y + 31.5f, cz, 2, 3.4f); clockFace(g, cx - r, y + 31.5f, cz, 3, 3.4f);
    for (int i = 0; i < 4; i++) { float a = i & 1 ? 1 : -1, b = i & 2 ? 1 : -1; g.op.box(cx + a * 3.4f - 0.6f, y + 38.7f, cz + b * 3.4f - 0.6f, cx + a * 3.4f + 0.6f, y + 46, cz + b * 3.4f + 0.6f, trim); }
    g.neon.box(cx - 2, y + 39, cz - 2, cx + 2, y + 45, cz + 2, rgb(200, 150, 70)); g.op.box(cx - 4.4f, y + 46, cz - 4.4f, cx + 4.4f, y + 46.8f, cz + 4.4f, rgb(206, 178, 116));
    g.op.cylinder({cx, y + 46.8f, cz}, 3, 3, 4, 8, trim, false); g.op.cylinder({cx, y + 50.8f, cz}, 3.5f, 0.2f, 4.4f, 8, rgb(92, 142, 128)); g.op.box(cx - 0.12f, y + 55, cz - 0.12f, cx + 0.12f, y + 61, cz + 0.12f, rgb(230, 230, 235)); g.op.box(cx, y + 59, cz - 0.05f, cx + 2.8f, y + 60.8f, cz + 0.05f, rgb(240, 150, 40));
    boxShadow(g, cx - r, cz - r, cx + r, cz + r, 54, 0);
    for (float z : {1190.f, 1216.f, 1260.f, 1286.f}) g.glows.push_back({{x0 - 4, y, z}, rgb(255, 210, 130), 9});
    for (int i = 0; i < 7; i++) { Rng pr(4400 + i); palm(g, 3341, 1184 + i * 18.f, 1.1f, pr); }
}
static void ballpark(Gen &g) {   // the ballpark: a horseshoe of stands round a green diamond, open to the bay, with a giant mitt out back
    float cx = 3413, cz = 1684, y = groundMax(cx - 38, cz - 38, cx + 38, cz + 38); RGB brick = rgb(176, 92, 68), seat = rgb(38, 72, 74), conc = rgb(214, 206, 190); const int N = 22; float R0 = 25, R1 = 41;
    for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) { float a = cx - 24 + i * 6, b = cz - 24 + j * 6; if ((a + 3 - cx) * (a + 3 - cx) + (b + 3 - cz) * (b + 3 - cz) > 25 * 25) continue; g.op.quad({a, y + 0.1f, b + 6}, {a + 6, y + 0.1f, b + 6}, {a + 6, y + 0.1f, b}, {a, y + 0.1f, b}, (i + j) & 1 ? rgb(92, 166, 74) : rgb(74, 146, 62)); }
    { float hx = cx - 13, hz = cz, s = 11; auto dq = [&](float r, RGB c, float o) { g.op.quad({hx + s - r, y + o, hz}, {hx + s, y + o, hz + r}, {hx + s + r, y + o, hz}, {hx + s, y + o, hz - r}, c); }; dq(13, rgb(196, 134, 84), 0.14f); dq(8.4f, rgb(92, 166, 74), 0.17f); for (int k = 0; k < 4; k++) { float a = k * PI / 2; markQuad(g, hx + s + cosf(a) * 10.6f - 0.6f, hz + sinf(a) * 10.6f - 0.6f, hx + s + cosf(a) * 10.6f + 0.6f, hz + sinf(a) * 10.6f + 0.6f, rgb(250, 250, 245)); } g.op.cylinder({hx + s, y + 0.15f, hz}, 2, 1.6f, 0.4f, 8, rgb(196, 134, 84)); }
    for (int i = 0; i < N; i++) {   // stands all the way round except the bay side
        float a = PI * 0.34f + i * (2 * PI - PI * 0.68f) / N, b = PI * 0.34f + (i + 1) * (2 * PI - PI * 0.68f) / N; auto P = [&](float an, float r, float h) { return V3{cx + cosf(an) * r, y + h, cz + sinf(an) * r}; };
        for (int t = 0; t < 3; t++) { float r0 = lerpf(R0, R1 - 1, t / 3.f), r1 = lerpf(R0, R1 - 1, (t + 1) / 3.f), h0 = 1.6f + t * 4, h1 = h0 + 3; g.op.quadShaded(P(b, r0, h0), P(a, r0, h0), P(a, r1, h1), P(b, r1, h1), t & 1 ? shade(seat, 1.25f) : seat); g.op.quadShaded(P(b, r1, h1), P(a, r1, h1), P(a, r1, h1 + 1), P(b, r1, h1 + 1), conc); }
        for (int t = 0; t < 3; t++) { float r0 = lerpf(R0, R1 - 1, t / 3.f), r1 = lerpf(R0, R1 - 1, (t + 1) / 3.f), h0 = 1.6f + t * 4, h1 = h0 + 3; static const RGB CR[7] = {rgb(255, 132, 50), rgb(250, 248, 240), rgb(40, 36, 48), rgb(226, 62, 54), rgb(255, 214, 80), rgb(80, 170, 220), rgb(236, 176, 140)};
            for (int k = 0; k < 3; k++) { float f = (k + 0.62f) / 3, f1 = f + 0.09f; g.op.quad(P(b, lerpf(r0, r1, f), lerpf(h0, h1, f) + 0.05f), P(a, lerpf(r0, r1, f), lerpf(h0, h1, f) + 0.05f), P(a, lerpf(r0, r1, f1), lerpf(h0, h1, f1) + 0.05f), P(b, lerpf(r0, r1, f1), lerpf(h0, h1, f1) + 0.05f), rgb(126, 214, 190));
                for (int m = 0; m < 4; m++) { uint32_t q = hash2(i * 16 + m, t * 4 + k, 929); if ((q & 7) < 3) continue; float an = lerpf(a, b, (m + 0.2f + ((q >> 4) & 7) * 0.08f) / 4), rr = lerpf(r0, r1, f - 0.12f), hh = lerpf(h0, h1, f - 0.12f); V3 c = P(an, rr, hh); RGB cl = CR[(q >> 8) % 7]; g.op.cylinder({c.x, c.y, c.z}, 0.46f, 0.34f, 0.7f, 4, cl, false); RGB hd = (q >> 12) & 1 ? CR[6] : rgb(120, 78, 56); g.op.quad({c.x - 0.22f, c.y + 1.0f, c.z + 0.22f}, {c.x + 0.22f, c.y + 1.0f, c.z + 0.22f}, {c.x + 0.22f, c.y + 1.0f, c.z - 0.22f}, {c.x - 0.22f, c.y + 1.0f, c.z - 0.22f}, hd); g.op.quad({c.x - 0.22f, c.y + 0.62f, c.z + 0.22f}, {c.x + 0.22f, c.y + 0.62f, c.z + 0.22f}, {c.x + 0.22f, c.y + 1.0f, c.z + 0.22f}, {c.x - 0.22f, c.y + 1.0f, c.z + 0.22f}, shade(hd, 0.7f)); } } }
        g.op.quadShaded(P(b, R0, 0), P(a, R0, 0), P(a, R0, 1.6f), P(b, R0, 1.6f), rgb(46, 110, 70)); g.op.quadShaded(P(a, R1, -2), P(b, R1, -2), P(b, R1, 14), P(a, R1, 14), brick); g.op.quad(P(a, R1 - 1, 14), P(b, R1 - 1, 14), P(b, R1, 14), P(a, R1, 14), conc); g.op.quad(P(b, R1 - 1, 14), P(a, R1 - 1, 14), P(a, R1, 14), P(b, R1, 14), conc); g.op.quadShaded(P(b, R1 - 1, 13), P(a, R1 - 1, 13), P(a, R1 - 1, 14), P(b, R1 - 1, 14), conc);
        if (i % 2 == 0) { V3 p = P(a + 0.08f, R1 + 0.05f, 0), q = P(b - 0.08f, R1 + 0.05f, 0); g.op.quad(p, q, {q.x, y + 6, q.z}, {p.x, y + 6, p.z}, rgb(56, 50, 60)); g.op.quad(q, p, {p.x, y + 6, p.z}, {q.x, y + 6, q.z}, rgb(56, 50, 60)); }
        for (int t = 0; t < 3; t++) { float m = (a + b) / 2, r = lerpf(R0 + 3, R1 - 3, t / 2.f), x = cx + cosf(m) * r, z = cz + sinf(m) * r; g.boxes.push_back({x - 3.4f, z - 3.4f, x + 3.4f, z + 3.4f, y + 3 + t * 5.f}); }
    }
    for (int i = 0; i < 4; i++) { float a = PI * 0.55f + i * PI * 0.3f, x = cx + cosf(a) * (R1 + 0.6f), z = cz + sinf(a) * (R1 + 0.6f); g.op.box(x - 0.4f, y, z - 0.4f, x + 0.4f, y + 27, z + 0.4f, rgb(210, 212, 216)); g.op.box(x - 3, y + 26, z - 0.5f, x + 3, y + 30, z + 0.5f, rgb(70, 74, 84)); g.neon.box(x - 2.8f, y + 26.3f, z - 0.6f, x + 2.8f, y + 29.7f, z + 0.6f, rgb(255, 244, 210)); }
    { float bx = cx + 27, bz = cz - 14; g.op.box(bx, y, bz - 9, bx + 2, y + 12, bz + 9, rgb(44, 70, 66)); g.op.box(bx - 0.2f, y + 4.4f, bz - 8, bx, y + 11, bz + 8, rgb(24, 30, 34)); g.neon.box(bx - 0.3f, y + 5, bz - 7, bx - 0.2f, y + 10.4f, bz + 7, rgb(60, 90, 50)); g.boxes.push_back({bx, bz - 9, bx + 2, bz + 9, y + 12}); }   // scoreboard
    { float bx = cx + 30, bz = cz + 13; RGB lea = rgb(166, 102, 58); g.op.cylinder({bx, y, bz}, 3.2f, 3.8f, 5, 8, lea); for (int k = 0; k < 4; k++) g.op.cylinder({bx - 2.7f + k * 1.8f, y + 4.6f, bz}, 0.95f, 0.8f, 4.2f - (k == 0 || k == 3), 6, shade(lea, 1.08f)); g.op.cylinder({bx - 4.4f, y + 2.4f, bz + 0.4f}, 0.95f, 0.8f, 3.4f, 6, shade(lea, 0.95f)); g.boxes.push_back({bx - 4, bz - 3, bx + 4, bz + 3, y + 9}); }   // the mitt
    g.glows.push_back({{cx, y + 0.4f, cz}, rgb(220, 255, 210), 34}); boxShadow(g, cx - 40, cz - 24, cx + 20, cz + 24, 12, 0);
}
// ---------------------------------------------------------------- the bridges
static void suspension(Gen &g, bool alongZ, float line0, float line1, float s0, float s1, float t0, float t1, float top, RGB col, RGB cable, const InChunk &inChunk, int ci, int cj) {   // deck between line0..line1; shores s0..s1; towers at t0, t1
    auto tower = [&](float t) {
        float m = (line0 + line1) / 2; if (!inChunk(alongZ ? m : t, alongZ ? t : m)) return;
        for (int s = 0; s < 2; s++) { float a = s ? line1 + 3 : line0 - 9, b = a + 6; if (alongZ) { g.op.box(a, -4, t - 3, b, top, t + 3, col); g.boxes.push_back({a, t - 3, b, t + 3, top}); } else { g.op.box(t - 3, -4, a, t + 3, top, b, col); g.boxes.push_back({t - 3, a, t + 3, b, top}); } }
        for (float f : {0.5f, 0.75f, 0.96f}) { if (alongZ) g.op.box(line0 - 9, top * f, t - 2, line1 + 9, top * f + 4, t + 2, col); else g.op.box(t - 2, top * f, line0 - 9, t + 2, top * f + 4, line1 + 9, col); }
        for (int s = 0; s < 2; s++) { float a = s ? line1 + 6 : line0 - 6; g.neon.box((alongZ ? a : t) - 0.7f, top + 0.4f, (alongZ ? t : a) - 0.7f, (alongZ ? a : t) + 0.7f, top + 2, (alongZ ? t : a) + 0.7f, rgb(255, 60, 40)); }
        if (alongZ) boxShadow(g, line0 - 9, t - 3, line1 + 9, t + 3, top, 0); else boxShadow(g, t - 3, line0 - 9, t + 3, line1 + 9, top, 0);
    };
    tower(t0); tower(t1);
    auto deck = [&](float s) { return alongZ ? deckH((line0 + line1) / 2, s) : deckH(s, (line0 + line1) / 2); };
    auto cab = [&](float s) { float hi = top - 2; if (s >= t0 && s <= t1) { float u = (s - t0) / (t1 - t0) * 2 - 1; return deck(s) + 4 + (hi - deck(s) - 4) * u * u; } if (s < t0) return lerpf(deck(s) + 2, hi, clampf((s - s0) / (t0 - s0), 0, 1)); return lerpf(hi, deck(s) + 2, clampf((s - t1) / (s1 - t1), 0, 1)); };
    int own = (int)((alongZ ? line0 : line0) / CHUNK); if ((alongZ ? ci : cj) != own) return; float lo = (alongZ ? cj : ci) * (float)CHUNK;
    for (float s = lo; s < lo + CHUNK; s += 6) {
        if (s < s0 - 20 || s > s1 + 20) continue; float y0 = cab(s), y1 = cab(s + 6), dy = deck(s) + 1.3f;
        for (int e = 0; e < 2; e++) { float a = e ? line1 + 1.6f : line0 - 1.6f; V3 p = alongZ ? V3{a, y0, s} : V3{s, y0, a}, q = alongZ ? V3{a, y1, s + 6} : V3{s + 6, y1, a};
            for (int f = 0; f < 2; f++) { V3 w = f ? V3{0, 0.55f, 0} : alongZ ? V3{0.55f, 0, 0} : V3{0, 0, 0.55f}; g.op.quad(p - w, q - w, q + w, p + w, cable); g.op.quad(q - w, p - w, p + w, q + w, cable); }
            if (y0 > dy + 1 && ((int)(s / 6)) % 2 == 0) { if (alongZ) g.op.box(a - 0.09f, dy, s - 0.09f, a + 0.09f, y0, s + 0.09f, cable, false); else g.op.box(s - 0.09f, dy, a - 0.09f, s + 0.09f, y0, a + 0.09f, cable, false); } }
    }
}
static void barrier(Gen &g, float x0, float z0, float x1, float z1, float y) {   // red and white boards across a road
    bool ax = x1 - x0 > z1 - z0; float L = ax ? x1 - x0 : z1 - z0; int n = (int)(L / 4);
    for (int i = 0; i < n; i++) { float a = i * L / n, b = a + L / n - 0.4f; if (ax) g.op.box(x0 + a, y, z0, x0 + b, y + 1.2f, z1, i & 1 ? rgb(240, 240, 240) : rgb(230, 60, 40)); else g.op.box(x0, y, z0 + a, x1, y + 1.2f, z0 + b, i & 1 ? rgb(240, 240, 240) : rgb(230, 60, 40)); }
    g.boxes.push_back({x0, z0, x1, z1, y + 2.5f});
}
static void bridges(Gen &g, int ci, int cj, const InChunk &inChunk) {
    // where a deck meets the land: one plate over the join, so nothing shows through the crack
    { struct M { bool z; float c, at; }; const M m[] = {{true, 1160, gateZ0}, {true, 1160, gateZ1}, {false, 1448, bayX0}, {false, 1448, bayX1}, {false, 1448, bayX2}}; const float S = 1.f / GROUND_SCALE[G_ASPHALT];
      for (auto &q : m) { if (!(q.z ? inChunk(q.c, q.at) : inChunk(q.at, q.c))) continue; auto Y = [&](float t) { float y = -9; for (int i = -4; i <= 4; i++) { float o = i * 1.95f; y = std::max(y, q.z ? height(q.c + o, t) : height(t, q.c + o)); } return y + 0.17f; };
        for (int i = -9; i < 9; i++) { float t0 = q.at + i * 2.f, t1 = t0 + 2, y0 = Y(t0), y1 = Y(t1); V3 a, b, c, d; if (q.z) { a = {q.c - 7.9f, y1, t1}; b = {q.c + 7.9f, y1, t1}; c = {q.c + 7.9f, y0, t0}; d = {q.c - 7.9f, y0, t0}; } else { a = {t0, y0, q.c + 7.9f}; b = {t1, y1, q.c + 7.9f}; c = {t1, y1, q.c - 7.9f}; d = {t0, y0, q.c - 7.9f}; }
          MeshBuilder &g2 = g.gr[G_ASPHALT]; size_t v0 = g2.v.size(); g2.quad(a, b, c, d, shade(rgb(132, 128, 124), (0.62f + 0.25f * faceLight(cross(b - a, c - a))) * 1.1f)); for (size_t v = v0; v < g2.v.size(); v++) { g2.v[v].u = g2.v[v].x * S; g2.v[v].v = g2.v[v].z * S; }
          for (int e = -1; e <= 1; e += 2) { float w0 = q.c + e * 0.24f - 0.11f, w1 = w0 + 0.22f; if (q.z) g.op.quad({w0, y1 + 0.03f, t1}, {w1, y1 + 0.03f, t1}, {w1, y0 + 0.03f, t0}, {w0, y0 + 0.03f, t0}, rgb(226, 176, 62)); else g.op.quad({t0, y0 + 0.03f, w1}, {t1, y1 + 0.03f, w1}, {t1, y1 + 0.03f, w0}, {t0, y0 + 0.03f, w0}, rgb(226, 176, 62)); } } } }
    float gx0 = city::GATE_X0, gx1 = city::GATE_X1, bz0 = city::BAY_Z0, bz1 = city::BAY_Z1;
    if (cj <= 5 && ci >= 4 && ci <= 7) suspension(g, true, gx0, gx1, gateZ0, gateZ1, gateZ0 + 130, gateZ1 - 130, 100, rgb(200, 62, 44), rgb(190, 58, 42), inChunk, ci, cj);
    if (cj >= 6 && cj <= 8) { RGB st = rgb(146, 156, 166); suspension(g, false, bz0, bz1, bayX0, bayX1, bayX0 + 130, bayX1 - 130, 84, st, rgb(166, 174, 182), inChunk, ci, cj);
        if (inChunk(bayX2 + 110, bz0 + 8)) {   // the other half: one white tower, some cables, no road past it
            float x = bayX2 + 110, y = deckH(x, bz0 + 8); RGB w = rgb(236, 238, 236); g.op.box(x - 2, -4, bz0 - 6, x + 2, 92, bz0 - 2, w); g.op.box(x - 2, -4, bz1 + 2, x + 2, 92, bz1 + 6, w); g.op.box(x - 2, 84, bz0 - 6, x + 2, 92, bz1 + 6, w); g.boxes.push_back({x - 2, bz0 - 6, x + 2, bz0 - 2, 92}); g.boxes.push_back({x - 2, bz1 + 2, x + 2, bz1 + 6, 92});
            for (int k = 1; k < 9; k++) for (int s = 0; s < 2; s++) for (int e = -1; e <= 1; e += 2) { float a = s ? bz1 + 1 : bz0 - 1, bx = x + e * k * 10.f; V3 p = {x, 88.f - k * 3, s ? bz1 + 4 : bz0 - 4}, q = {bx, deckH(bx, bz0 + 8) + 1, a}; g.op.quad({p.x, p.y - 0.2f, p.z}, {q.x, q.y - 0.2f, q.z}, {q.x, q.y + 0.2f, q.z}, {p.x, p.y + 0.2f, p.z}, w); g.op.quad({q.x, q.y - 0.2f, q.z}, {p.x, p.y - 0.2f, p.z}, {p.x, p.y + 0.2f, p.z}, {q.x, q.y + 0.2f, q.z}, w); }
            (void)y;
        }
    }
    for (float z = gateZ0 + 24; z < gateZ1 - 10; z += 48) for (int s = 0; s < 2; s++) { float x = s ? gx1 - 0.6f : gx0 + 0.6f; if (inChunk(x, z) && cellAt(x, z) == C_BRIDGE) lampDir(g, x, z, s ? -1.f : 1.f, 0); }
    for (float x = bayX0 + 24; x < bayX1 - 10; x += 48) for (int s = 0; s < 2; s++) { float z = s ? bz1 - 0.6f : bz0 + 0.6f; if (inChunk(x, z) && cellAt(x, z) == C_BRIDGE) lampDir(g, x, z, 0, s ? -1.f : 1.f); }
    if (inChunk(bayX2 + 64, bz0 + 8)) barrier(g, bayX2 + 60, bz0, bayX2 + 62, bz1, deckH(bayX2 + 60, bz0 + 8));   // road closed, budget spent
    // the tunnel out of town on the north side: a rainbow round a wall
    float tx = 1420, tz = 26; if (inChunk(tx, tz)) {
        float y = height(tx - 8, tz + 2); g.op.box(tx, y - 3, tz - 14, tx + 14, y + 12, tz + 14, rgb(150, 138, 112)); g.boxes.push_back({tx, tz - 14, tx + 14, tz + 14, y + 12});
        static const RGB RB[] = {rgb(228, 60, 52), rgb(246, 150, 40), rgb(250, 214, 60), rgb(76, 176, 86), rgb(52, 120, 206), rgb(140, 74, 180)}; const int N = 10;
        auto P = [&](float r, float a) { return V3{tx - 0.05f, y + sinf(a) * r, tz + cosf(a) * r}; };
        for (int i = 0; i < N; i++) { float a = PI * i / N, b = PI * (i + 1) / N; g.op.tri({tx - 0.04f, y, tz}, P(7, a), P(7, b), rgb(26, 24, 34)); g.op.tri({tx - 0.04f, y, tz}, P(7, b), P(7, a), rgb(26, 24, 34)); for (int c = 0; c < 6; c++) { float r0 = 7 + (5 - c) * 0.5f, r1 = r0 + 0.5f; g.op.quad(P(r0, a), P(r1, a), P(r1, b), P(r0, b), RB[c]); g.op.quad(P(r1, a), P(r0, a), P(r0, b), P(r1, b), RB[c]); } }
        barrier(g, tx - 6, tz - 7, tx - 4.8f, tz + 7, y);
    }
    // toll gate on the city side
    float tz2 = gateZ1 + 42; if (inChunk(1160, tz2)) {
        float y = height(1160, tz2); RGB gc = rgb(60, 62, 70);
        solid(g, 1148.5f, y, tz2 - 0.4f, 1149.5f, y + 7.4f, tz2 + 0.4f, gc, false); solid(g, 1170.5f, y, tz2 - 0.4f, 1171.5f, y + 7.4f, tz2 + 0.4f, gc, false); g.op.box(1148.5f, y + 6.6f, tz2 - 0.5f, 1171.5f, y + 7.4f, tz2 + 0.5f, gc);
        for (int s = 0; s < 2; s++) { float a = 1152.5f + s * 8; g.op.box(a, y + 7.4f, tz2 - 0.2f, a + 7, y + 9.6f, tz2 + 0.2f, rgb(30, 120, 70)); g.op.box(a + 0.5f, y + 8.8f, tz2 + 0.2f, a + 6.5f, y + 9.0f, tz2 + 0.25f, rgb(245, 245, 240)); float bx = s ? 1174.f : 1143.f; float by = height(bx + 1.5f, tz2 + 6); solid(g, bx, by, tz2 + 4, bx + 3, by + 2.8f, tz2 + 8, rgb(240, 235, 220), false); g.op.box(bx - 0.4f, by + 2.8f, tz2 + 3.6f, bx + 3.4f, by + 3.2f, tz2 + 8.4f, rgb(200, 62, 44)); }
    }
}
// ---------------------------------------------------------------- the big park
static void parkThings(Gen &g, const InChunk &inChunk) {
    auto G = [&](float x, float z) { return height(x, z); };
    if (inChunk(330, 2164)) {   // the windmill by the ocean, and its tulips
        Inked ink_(g, 0.12f); float x = 330, z = 2164, y = G(x, z) - 0.5f;
        g.op.cylinder({x, y, z}, 5.f, 3.2f, 14, 8, rgb(240, 232, 210), false); g.op.cylinder({x, y + 14, z}, 3.8f, 0.4f, 3.6f, 8, rgb(70, 60, 60));
        float hy = y + 13.f, hz = z + 4.2f; g.op.box(x - 0.6f, hy - 0.6f, z + 2.8f, x + 0.6f, hy + 0.6f, hz + 0.3f, rgb(60, 50, 45));
        for (int k = 0; k < 4; k++) { float a = PI / 4 + k * PI / 2, ca = cosf(a), sa = sinf(a), nx = -sa * 1.1f, ny = ca * 1.1f, L = 11.5f;
            g.op.quad({x + ca * 1.5f, hy + sa * 1.5f, hz}, {x + ca * L, hy + sa * L, hz}, {x + ca * L + nx, hy + sa * L + ny, hz}, {x + ca * 1.5f + nx, hy + sa * 1.5f + ny, hz}, rgb(235, 225, 200));
            g.op.quad({x, hy, hz + 0.05f}, {x + ca * L, hy + sa * L, hz + 0.05f}, {x + ca * L - sa * 0.2f, hy + sa * L + ca * 0.2f, hz + 0.05f}, {x - sa * 0.2f, hy + ca * 0.2f, hz + 0.05f}, rgb(110, 70, 45)); }
        static const RGB TU[] = {rgb(240, 50, 60), rgb(250, 200, 40), rgb(240, 120, 200), rgb(250, 130, 40)};
        for (int r = 0; r < 3; r++) for (int k = 0; k < 7; k++) { float a = x - 26 + k * 7.4f, b = z + 12 + r * 6; flowerBed(g, a, b, a + 6.4f, b + 4.4f, TU[(k + r) % 4]); }
        g.boxes.push_back({x - 4, z - 4, x + 4, z + 4, y + 14}); boxShadow(g, x - 4, z - 4, x + 4, z + 4, 16, 0);
    }
    if (inChunk(1564, 2136)) {   // the glasshouse
        Inked ink_(g, 0.12f); float x = 1564, z = 2136, y = G(x, z) - 0.5f; RGB wh = rgb(245, 245, 240), gl = rgb(170, 215, 235);
        g.op.box(x - 26, y, z - 5, x + 26, y + 5, z + 5, gl); g.op.box(x - 26.3f, y + 5, z - 5.3f, x + 26.3f, y + 5.5f, z + 5.3f, wh); barrel(g, true, x - 26, z - 5, x + 26, z + 5, y + 5.5f, 2.6f, shade(gl, 1.08f), wh);
        g.op.cylinder({x, y, z}, 8.f, 8.f, 8, 10, gl, false); g.op.cylinder({x, y + 8, z}, 8.4f, 8.4f, 0.6f, 10, wh, false); g.op.cylinder({x, y + 8.6f, z}, 8.f, 5.4f, 3.4f, 10, gl, false); g.op.cylinder({x, y + 12, z}, 5.4f, 1.2f, 2.6f, 10, shade(gl, 1.1f), false); g.op.cylinder({x, y + 14.6f, z}, 1.4f, 0.f, 2.4f, 8, wh);
        for (int k = -4; k <= 4; k++) if (abs(k) > 1) for (int s = -1; s <= 1; s += 2) g.op.box(x + k * 6 - 0.2f, y, z + s * 5.05f - 0.05f, x + k * 6 + 0.2f, y + 5, z + s * 5.05f + 0.05f, wh);
        static const RGB FL[] = {rgb(240, 60, 110), rgb(250, 200, 40), rgb(170, 80, 220), rgb(250, 120, 40)};
        for (int k = 0; k < 9; k++) flowerBed(g, x - 30 + k * 7, z + 11, x - 25 + k * 7, z + 16, FL[k % 4]);
        g.boxes.push_back({x - 26, z - 6, x + 26, z + 6, y + 8}); g.boxes.push_back({x - 8, z - 8, x + 8, z + 8, y + 14}); boxShadow(g, x - 26, z - 5, x + 26, z + 5, 6, 0); g.glows.push_back({{x, y + 0.5f, z + 7}, rgb(200, 240, 255), 11});
    }
    if (inChunk(1360, 2160)) {   // the music concourse: a bandshell facing rows of clipped trees and empty benches
        float x = 1360, z = 2136, y = G(x, z); RGB st = rgb(226, 214, 190);
        solid(g, x - 14, y - 1, z - 5, x + 14, y + 1.2f, z + 4, st); solid(g, x - 14, y + 1.2f, z - 5, x - 7, y + 9, z - 1, st); solid(g, x + 7, y + 1.2f, z - 5, x + 14, y + 9, z - 1, st); solid(g, x - 7, y + 1.2f, z - 6, x + 7, y + 11, z - 4.4f, shade(st, 0.94f)); g.op.box(x - 15, y + 9, z - 5.6f, x + 15, y + 9.8f, z - 0.4f, rgb(206, 178, 116));
        const int N = 8; for (int i = 0; i < N; i++) { float a = PI * i / N, b = PI * (i + 1) / N; g.op.quadShaded({x + cosf(a) * 7, y + 3 + sinf(a) * 7, z - 0.8f}, {x + cosf(b) * 7, y + 3 + sinf(b) * 7, z - 0.8f}, {x + cosf(b) * 5, y + 3 + sinf(b) * 5, z - 4.4f}, {x + cosf(a) * 5, y + 3 + sinf(a) * 5, z - 4.4f}, rgb(244, 222, 170)); }
        for (int r = 0; r < 4; r++) for (int k = -3; k <= 3; k++) { float a = x + k * 8, b = z + 14 + r * 7, h = G(a, b); g.op.box(a - 2.6f, h + 0.4f, b, a + 2.6f, h + 0.6f, b + 0.6f, rgb(150, 98, 58)); g.op.box(a - 2.6f, h + 0.6f, b + 0.5f, a + 2.6f, h + 1.1f, b + 0.66f, rgb(150, 98, 58)); }
        for (int k = -2; k <= 2; k++) for (int r = 0; r < 2; r++) { float a = x + k * 13 + 6, b = z + 45 + r * 8; tree(g, a, b, 0.8f); } fountain(g, x - 34, z + 26); fountain(g, x + 34, z + 26);
    }
    if (inChunk(1290, 2148)) {   // the tea garden: a red pagoda, a moon bridge nobody can walk over
        Inked ink_(g, 0.12f); float x = 1290, z = 2142, y = G(x, z); for (int t = 0; t < 4; t++) { float r = 4.6f - t * 0.8f, b = y + t * 4.2f; g.op.box(x - r, b, z - r, x + r, b + 3.2f, z + r, rgb(196, 58, 44)); hipRoof(g, x - r - 1.6f, z - r - 1.6f, x + r + 1.6f, z + r + 1.6f, b + 3.2f, 1.4f, rgb(56, 116, 96)); } g.op.cylinder({x, y + 17, z}, 0.3f, 0.05f, 5, 5, rgb(240, 196, 70)); g.boxes.push_back({x - 4.6f, z - 4.6f, x + 4.6f, z + 4.6f, y + 17}); boxShadow(g, x - 4, z - 4, x + 4, z + 4, 17, 0);
        for (int i = 0; i < 10; i++) { float a = PI * i / 10, b = PI * (i + 1) / 10; g.op.quadShaded({x + 12 - cosf(a) * 5, y + sinf(a) * 3, z + 13}, {x + 12 - cosf(b) * 5, y + sinf(b) * 3, z + 13}, {x + 12 - cosf(b) * 5, y + sinf(b) * 3, z + 10}, {x + 12 - cosf(a) * 5, y + sinf(a) * 3, z + 10}, rgb(214, 70, 50)); } g.boxes.push_back({x + 7, z + 10, x + 17, z + 13, y + 3});
        for (int k = 0; k < 5; k++) { float a = k * 1.3f; g.op.cylinder({x + cosf(a) * 13, y, z + 4 + sinf(a) * 11}, 1.5f, 0.6f, 1.6f, 7, rgb(226, 120, 150)); }
    }
    for (int k = 0; k < 6; k++) {   // the bison paddock
        float x = 734 + (k * 37 % 58), z = 2142 + (k * 23 % 38); if (!inChunk(x, z) || cellAt(x, z) != C_PARK) continue; float y = G(x, z), s = k & 1 ? 1.f : -1.f; RGB br = rgb(92, 62, 44); Inked ink_(g);
        g.op.box(x - 1.5f, y + 0.8f, z - 0.6f, x + 1.4f, y + 2.0f, z + 0.6f, br); g.op.box(x + s * 0.9f - 0.8f, y + 1.0f, z - 0.75f, x + s * 0.9f + 0.8f, y + 2.7f, z + 0.75f, shade(br, 0.72f)); g.op.box(x + s * 1.9f - 0.5f, y + 0.8f, z - 0.45f, x + s * 1.9f + 0.5f, y + 1.8f, z + 0.45f, shade(br, 0.6f)); for (int e = 0; e < 4; e++) g.op.box(x + (e & 1 ? 1.f : -1.2f) - 0.15f, y, z + (e & 2 ? 0.35f : -0.5f), x + (e & 1 ? 1.f : -1.2f) + 0.15f, y + 0.9f, z + (e & 2 ? 0.5f : -0.35f), shade(br, 0.6f), false);
        for (int e = -1; e <= 1; e += 2) g.op.box(x + s * 1.8f - 0.1f, y + 1.8f, z + e * 0.5f - 0.1f, x + s * 1.8f + 0.1f, y + 2.2f, z + e * 0.5f + 0.1f, rgb(236, 228, 206)); g.boxes.push_back({x - 1.6f, z - 0.8f, x + 1.6f, z + 0.8f, y + 2.2f}); boxShadow(g, x - 1.6f, z - 0.7f, x + 1.6f, z + 0.7f, 2, 0);
    }
    for (int k = 0; k < 4; k++) for (int e = 0; e < 11; e++) {   // its fence
        float t = e / 11.f, a = k < 2 ? 712 + t * 96 : (k == 2 ? 712.f : 808.f), b = k < 2 ? (k ? 2198.f : 2122.f) : 2122 + t * 76; if (!inChunk(a, b) || cellAt(a, b) != C_PARK) continue; float y = G(a, b), L = (k < 2 ? 96 : 76) / 11.f; g.op.box(a - 0.12f, y, b - 0.12f, a + 0.12f, y + 1.5f, b + 0.12f, rgb(128, 92, 60)); for (float h : {0.6f, 1.2f}) g.op.box(a, y + h, b - 0.05f, a + (k < 2 ? L : 0.1f), y + h + 0.16f, b + (k < 2 ? 0.05f : L), rgb(150, 110, 72));
    }
    if (inChunk(1096, 2090)) { float x = 1096, z = 2091, y = G(x, z); solid(g, x - 11, y - 1, z - 4, x + 11, y + 4, z + 4, rgb(222, 196, 150)); gableRoof(g, g.boxes.back(), true, rgb(78, 118, 92), rgb(222, 196, 150), rgb(250, 246, 236), 0); }   // Stowaway Lake boathouse
    for (int k = 0; k < 8; k++) { float a = k * 0.8f + 0.3f, x = 1096 + cosf(a) * 62, z = 2137 + sinf(a) * 28; if (!inChunk(x, z) || !isWater(x, z)) continue; RGB c = k % 3 ? NEON[k % 6] : rgb(245, 245, 240); Inked ink_(g); g.op.box(x - 1.3f, 0, z - 0.7f, x + 1.3f, 0.7f, z + 0.7f, c); g.op.box(x - 0.9f, 0.7f, z - 0.55f, x - 0.5f, 1.4f, z + 0.55f, shade(c, 0.8f)); if (k % 3 == 0) { g.op.box(x + 1.1f, 0.6f, z - 0.15f, x + 1.4f, 2.0f, z + 0.15f, rgb(250, 250, 245)); g.op.box(x + 1.3f, 1.7f, z - 0.12f, x + 1.9f, 2.0f, z + 0.12f, rgb(250, 160, 40)); } }   // pedal boats, some shaped like swans
}
// ---------------------------------------------------------------- the edges of the map
static void islands(Gen &g, const InChunk &inChunk) {
    if (inChunk(2590, 210)) {   // Alcatrash: the cell block, the water tower, the light, and a great deal of garbage
        float x = 2590, z = 212, y = groundMin(x - 34, z - 8, x + 34, z + 8); RGB c = rgb(212, 200, 174);
        solid(g, x - 34, y - 2, z - 9, x + 34, y + 15, z + 9, c); g.op.box(x - 34.6f, y + 15, z - 9.6f, x + 34.6f, y + 16, z + 9.6f, rgb(150, 140, 124));
        for (int s = 0; s < 2; s++) for (int r = 0; r < 3; r++) for (int k = 0; k < 15; k++) { float a = x - 32 + k * 4.4f, b = s ? z + 9.05f : z - 9.05f, h = y + 3 + r * 4; V3 p = {a, h, b}, q = {a + 1.8f, h, b}, u = {a + 1.8f, h + 2.4f, b}, w = {a, h + 2.4f, b}; if (s) g.op.quad(p, q, u, w, rgb(58, 60, 72)); else g.op.quad(q, p, w, u, rgb(58, 60, 72)); }
        g.op.cylinder({x + 46, y, z - 4}, 3, 2.4f, 24, 8, rgb(240, 238, 230), false); g.op.cylinder({x + 46, y + 24, z - 4}, 3.2f, 3.2f, 3, 8, rgb(60, 60, 70), false); g.neon.cylinder({x + 46, y + 24.4f, z - 4}, 2.8f, 2.8f, 2.2f, 8, rgb(255, 240, 170), false); g.op.cylinder({x + 46, y + 27, z - 4}, 3.4f, 0.4f, 2.6f, 8, rgb(196, 60, 48)); g.boxes.push_back({x + 43, z - 7, x + 49, z - 1, y + 27});
        for (int k = 0; k < 4; k++) g.op.box(x - 48 + (k & 1) * 6, y - 2, z - 8 + (k >> 1) * 6, x - 47.4f + (k & 1) * 6, y + 12, z - 7.4f + (k >> 1) * 6, rgb(130, 120, 110), false); g.op.cylinder({x - 44.7f, y + 12, z - 4.7f}, 5, 5, 6, 10, rgb(206, 196, 176)); g.op.cylinder({x - 44.7f, y + 18, z - 4.7f}, 5.2f, 0.3f, 2.4f, 10, rgb(150, 90, 70)); g.boxes.push_back({x - 50, z - 10, x - 40, z + 1, y + 18});
    }
    for (int k = 0; k < 60; k++) {   // the trash
        Rng r(hash2(k, 777)); float x = 2590 + r.r(-100, 100), z = 214 + r.r(-52, 52); if (!inChunk(x, z)) continue; uint8_t c = cellAt(x, z), c2 = cellAt(x + 5, z), c3 = cellAt(x - 5, z); if (c != C_PARK || c2 != C_PARK || c3 != C_PARK || (fabsf(x - 2590) < 40 && fabsf(z - 212) < 15)) continue; float y = height(x, z), s = r.r(0.7f, 1.6f);
        static const RGB BG[] = {rgb(44, 44, 52), rgb(60, 60, 70), rgb(236, 236, 230), rgb(60, 116, 78), rgb(150, 116, 78)};
        g.op.cylinder({x, y - 0.2f, z}, 2.6f * s, 0.8f * s, 2.2f * s, 7, BG[r.i(0, 4)]); for (int j = 0; j < 5; j++) { float a = x + r.r(-2.6f, 2.6f) * s, b = z + r.r(-2.6f, 2.6f) * s; g.op.cylinder({a, y, b}, 0.8f, 0.2f, r.r(0.7f, 1.2f), 5, BG[r.i(0, 4)]); } if (k % 5 == 0) g.op.box(x - 0.8f, y + 1.8f * s, z - 0.5f, x + 0.9f, y + 1.8f * s + 0.9f, z + 0.5f, rgb(206, 90, 70)); g.boxes.push_back({x - 2 * s, z - 2 * s, x + 2 * s, z + 2 * s, y + 1.6f * s});
    }
    if (inChunk(4160, 1210)) {   // Pleasure Island: what's left of the naval base after a festival
        float x = 4160, z = 1240, y = groundMax(x - 26, z - 40, x + 26, z + 40);
        for (int k = 0; k < 3; k++) { float a = z - 62 + k * 40; float b0 = height(x, a + 9); solid(g, x - 16, b0 - 2, a, x + 16, b0 + 6, a + 18, k & 1 ? rgb(220, 210, 180) : rgb(190, 200, 196)); barrel(g, true, x - 16.5f, a - 0.5f, x + 16.5f, a + 18.5f, b0 + 6, 5, k & 1 ? rgb(120, 140, 128) : rgb(168, 100, 76), rgb(206, 200, 184)); g.op.box(x - 16.2f, b0, a + 4, x - 16.04f, b0 + 5, a + 14, rgb(60, 64, 76), false); }
        (void)y;
    }
    if (inChunk(210, 1716)) {   // the restaurant on the cliff, prices to match the drop
        float x = 206, z = 1716, y = groundMax(x - 16, z - 10, x + 16, z + 10); if (cellAt(x, z) != C_WATER) { solid(g, x - 18, y - 4, z - 9, x + 18, y + 7, z + 9, rgb(246, 244, 236)); g.op.box(x - 18.6f, y + 7, z - 9.6f, x + 18.6f, y + 7.8f, z + 9.6f, rgb(70, 110, 130)); solid(g, x - 8, y + 7, z - 6, x + 10, y + 12, z + 6, rgb(246, 244, 236), false); g.op.box(x - 8.5f, y + 12, z - 6.5f, x + 10.5f, y + 12.7f, z + 6.5f, rgb(70, 110, 130));
            for (int k = 0; k < 8; k++) for (int s = 0; s < 2; s++) { float a = x - 16.6f + k * 4.2f, b = s ? z + 9.05f : z - 9.05f; V3 p = {a, y + 2, b}, q = {a + 3.2f, y + 2, b}, u = {a + 3.2f, y + 5.6f, b}, w = {a, y + 5.6f, b}; if (s) { g.op.quad(p, q, u, w, rgb(86, 128, 150)); g.neon.quad(p + V3{0, 0, 0.03f}, q + V3{0, 0, 0.03f}, u + V3{0, 0, 0.03f}, w + V3{0, 0, 0.03f}, rgb(190, 140, 70)); } else g.op.quad(q, p, w, u, rgb(86, 128, 150)); } g.glows.push_back({{x, y, z + 13}, rgb(255, 214, 150), 12}); }
    }
}
static void mercTowers(Gen &g, const InChunk &inChunk) {   // thirteen floors, a plan like a plus sign, all identical so nobody finds their own door
    for (auto &t : MERC) { float x = t[0], z = t[1]; if (!inChunk(x, z)) continue; float y = groundMin(x - 15, z - 15, x + 15, z + 15); RGB w = rgb(226, 212, 186), w2 = rgb(206, 188, 158); const float H0 = 40;
        building(g, x - 15, z - 5.5f, x + 15, z + 5.5f, H0, w, rgb(170, 158, 140), 1, false); building(g, x - 5.5f, z - 15, x + 5.5f, z + 15, H0, w, rgb(170, 158, 140), 1, false);
        for (int e = 0; e < 4; e++) { float a = e < 2 ? (e ? 15.f : -15.f) : 0, b = e < 2 ? 0 : (e == 3 ? 15.f : -15.f); g.op.box(x + a - (e < 2 ? 0.5f : 5.9f), y + H0 - 4, z + b - (e < 2 ? 5.9f : 0.5f), x + a + (e < 2 ? 0.5f : 5.9f), y + H0 + 1.6f, z + b + (e < 2 ? 5.9f : 0.5f), w2); }
        g.op.box(x - 4, y + H0, z - 4, x + 4, y + H0 + 5, z + 4, w2); g.op.cylinder({x + 1.5f, y + H0 + 5, z}, 1.8f, 1.8f, 3, 8, rgb(150, 100, 70)); g.op.box(x - 2.6f, y + H0 + 5, z - 0.1f, x - 2.4f, y + H0 + 11, z + 0.1f, rgb(90, 90, 100)); g.neon.box(x - 2.8f, y + H0 + 11, z - 0.3f, x - 2.2f, y + H0 + 11.6f, z + 0.3f, rgb(255, 60, 40));
        for (int s = -1; s <= 1; s += 2) for (int q = -1; q <= 1; q += 2) tree(g, x + s * 11, z + q * 11, 0.9f); }
    if (inChunk(1112, 3856)) { fountain(g, 1112, 3856); for (int i = 0; i < 10; i++) { float a = i * PI / 5 + 0.3f, r = i & 1 ? 40.f : 26.f; tree(g, 1112 + sinf(a) * r, 3856 + cosf(a) * r, 0.9f); } }   // the green in the middle
}
static void notices(Gen &g, const InChunk &inChunk) {
    static const struct { float x, z, w; const char *a, *b; RGB bg, ink; int face; } N[] = {
        {1409, 44, 11, "MARIN COUNTY", "MEMBERS ONLY", {40, 96, 74}, {255, 255, 255}, 0},
        {1182, 806, 12, "GOLDEN BRIDGE", "TOLL $9 OR A REASON", {200, 62, 44}, {255, 246, 220}, 0},
        {3492, 1466, 11.5f, "OAKLAND 1 MILE", "NEXT UPDATE MAYBE", {30, 110, 70}, {255, 255, 255}, 0},
        {4240, 1470, 11.5f, "ROAD CLOSED", "WE SPENT THE BUDGET", {250, 206, 60}, {30, 22, 34}, 0},
        {4122, 1186, 11, "PLEASURE ISLAND", "FINISH BY 10PM", {126, 60, 140}, {255, 232, 170}, 0},
        {2560, 252, 11.5f, "ALCATRASH", "NOBODY LEAVES CLEAN", {60, 116, 78}, {255, 240, 200}, 0},
        {2952, 806, 9, "PIER 69", "PANTS OPTIONAL", {240, 90, 60}, {255, 250, 230}, 0},
        {270, 2104, 12, "GOLDEN FIELDS", "KEEP OFF THE GRASS. BUY SOME.", {74, 110, 62}, {255, 232, 150}, 0},
        {760, 2204, 10, "BISON", "DO NOT PET OR VENMOO", {146, 96, 60}, {255, 240, 210}, 0},
        {1096, 2184, 10.5f, "STOWAWAY LAKE", "SWANS BITE. GOOD.", {50, 110, 150}, {255, 255, 255}, 0},
        {1564, 2160, 10.5f, "THE GLASSHOUSE", "THROW NO STONES", {90, 140, 100}, {255, 255, 255}, 0},
        {330, 2196, 9, "THE WINDMILL", "SHE BLOWS DAILY", {170, 100, 60}, {255, 240, 210}, 0},
        {742, 3994, 11.5f, "LAKE MERCEDES", "STOP PARKING IN IT", {50, 110, 150}, {255, 255, 255}, 0},
        {1112, 3896, 11.5f, "PARK MERCEDES", "YES THEY ALL LOOK THE SAME", {196, 172, 128}, {60, 40, 36}, 0},
        {1376, 3582, 10, "OLD RACETRACK", "HOMEOWNERS HATE THIS", {150, 70, 60}, {255, 240, 210}, 0},
    };
    auto roof = [&](float x, float z, float y, float wd, float ht, const char *a, const char *b, RGB bg, RGB ink) { if (!inChunk(x, z)) return; ::town::Art A(&g.op, 0, m4trans(x, y, z)); A.sign(0, 0, 0.9f, wd, ht, a, b, bg, ink, ht * 0.4f); };   // big letters up on a roof
    roof(3363, 1290, groundMax(3352, 1178, 3374, 1298) + 11.5f, 21, 5, "FERRY BUILDING", "$38 CHEESE. NO FERRIES.", rgb(60, 104, 94), rgb(255, 250, 230));
    roof(3405, 1646, groundMax(3375, 1646, 3451, 1722) + 14.8f, 26, 6, "YOUR BRAND HERE PARK", "BEER $19 - HOPE FREE", rgb(38, 72, 74), rgb(250, 170, 70));
    roof(206, 1721, groundMax(190, 1706, 222, 1726) + 13.4f, 17, 4.4f, "CLIFF RESTAURANT", "VIEW $40 - FOOD EXTRA", rgb(70, 110, 130), rgb(255, 255, 255));
    for (auto &n : N) if (inChunk(n.x, n.z)) {   // the nearest bit of open ground to where it was meant to go
        float bx = 0, bz = 0; bool ok = false; for (int r = 0; r < 7 && !ok; r++) for (int b = -r; b <= r && !ok; b++) for (int a = -r; a <= r && !ok; a++) { if (std::max(abs(a), abs(b)) != r) continue; float x = n.x + a * 6, z = n.z + b * 6; ok = true;
            for (float t = -n.w / 2 - 1; t <= n.w / 2 + 1 && ok; t += 3) for (int s = -1; s <= 1; s++) { uint8_t c = cellAt(x + t, z + s * 1.5f); if (c == C_ROAD || c == C_DRIVE || c == C_WATER || c == C_BRIDGE || c == C_LOT) { ok = false; break; } for (auto &q : g.boxes) if (x + t > q.x0 - 0.5f && x + t < q.x1 + 0.5f && z + s * 1.5f > q.z0 - 1 && z + s * 1.5f < q.z1 + 1) { ok = false; break; } }
            if (ok) { bx = x; bz = z; } }
        if (ok) notice(g, bx, bz, n.w, n.a, n.b, n.bg, n.ink, n.face);
    }
}
static void shoreLandmarks(Gen &g, int ci, int cj, const InChunk &inChunk) {
    for (auto &p : city::piers) {
        float mx = (p.x0 + p.x1) / 2, mz = (p.z0 + p.z1) / 2; if (!inChunk(mx, mz)) continue;
        if (p.kind == 1) pierShed(g, p); else if (p.kind == 2) ferrisWheel(g, mx, p.z0 + 34);
    }
    for (auto &p : city::piers) for (int side = 0; side < 2; side++) for (int j = 0; j < 3; j++) {   // boats tied up along both sides
        Rng br(hash2(p.num, j * 2 + side, 999)); float t = 18 + j * 44.f, x = p.vert ? (side ? p.x1 + 3 : p.x0 - 3) : p.x1 - t, z = p.vert ? p.z0 + t : (side ? p.z1 + 6.5f : p.z0 - 6.5f);
        if (br.f() > 0.45f || !inChunk(x, z)) continue; if (!isWater(x - 3, z - 7) || !isWater(x + 3, z + 7) || !isWater(x + 3, z - 7) || !isWater(x - 3, z + 7)) continue; boat(g, x, z, br);
    }
    if (inChunk(3363, 1238)) ferryBuilding(g);
    if (inChunk(3413, 1684)) ballpark(g);
    mercTowers(g, inChunk); bridges(g, ci, cj, inChunk); parkThings(g, inChunk); islands(g, inChunk); notices(g, inChunk);
}
