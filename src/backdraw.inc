// what the quiet way in looks like: the staff door, the alarm box, the recorder, and what everyone can see. Included by rob.cpp
static void drawBack(MeshBuilder &m, VtxVec &glow, const Store &s, float tm) {
    const Layout &L = s.L; auto lb = [&](float x0, float z0, float x1, float z1, float y0, float y1, RGB c) { V3 a = L.at(x0, z0, y0), b = L.at(x1, z1, y1); m.box(std::min(a.x, b.x), a.y, std::min(a.z, b.z), std::max(a.x, b.x), b.y, std::max(a.z, b.z), c); };
    const float bx = L.bx, d = L.d; const RGB steel = rgb(104, 118, 128), dark = rgb(24, 20, 28);
    if (!s.backOpen) { lb(bx - 0.78f, -d - 0.02f, bx + 0.78f, -d + 0.30f, 0, 2.9f, dark); lb(bx - 0.72f, -d - 0.07f, bx + 0.72f, -d + 0.34f, 0.04f, 2.94f, steel); lb(bx + 0.38f, -d - 0.16f, bx + 0.60f, -d - 0.06f, 1.2f, 1.42f, rgb(236, 206, 110)); lb(bx - 0.5f, -d - 0.1f, bx + 0.5f, -d - 0.06f, 0.2f, 0.7f, rgb(150, 160, 168)); }
    else { lb(bx - 0.98f, -d - 1.36f, bx - 0.80f, -d + 0.02f, 0.02f, 2.92f, dark); lb(bx - 1.02f, -d - 1.32f, bx - 0.78f, -d - 0.02f, 0.05f, 2.95f, steel); }
    V3 w = L.type == JEWEL ? L.at(3.86f, -d + 2.0f, 1.35f) : L.at(L.type == PAWN ? -3.75f : 3.9f, -d + 0.46f, 1.35f); m.box(w.x - 0.2f, w.y, w.z - 0.2f, w.x + 0.2f, w.y + 0.62f, w.z + 0.2f, dark); m.box(w.x - 0.16f, w.y + 0.03f, w.z - 0.16f, w.x + 0.16f, w.y + 0.66f, w.z + 0.16f, rgb(238, 240, 244));
    RGB led = s.alarmOff ? rgb(90, 230, 120) : rgb(255, 60, 50); m.box(w.x - 0.07f, w.y + 0.66f, w.z - 0.07f, w.x + 0.07f, w.y + 0.74f, w.z + 0.07f, led); if (s.alarmOff || fmodf(tm, s.armT > 0 ? 0.3f : 1.2f) < (s.armT > 0 ? 0.15f : 0.6f)) quadFlat(glow, w.x, w.y + 0.8f, w.z, 0.7f, led, 170);
    V3 r = L.at(deskX(L) + 0.25f, -d + 2.45f, 0.82f); m.box(r.x - 0.3f, r.y, r.z - 0.22f, r.x + 0.3f, r.y + 0.2f, r.z + 0.22f, rgb(52, 50, 60)); m.box(r.x - 0.2f, r.y + 0.2f, r.z - 0.16f, r.x + 0.2f, r.y + 0.52f, r.z + 0.16f, rgb(36, 34, 42)); if (!s.tapeGone && fmodf(tm, 1.f) < 0.55f) quadFlat(glow, r.x + 0.22f, r.y + 0.24f, r.z, 0.24f, rgb(255, 70, 60), 220);
    // the lamp over the staff door
    lb(bx - 0.14f, -d - 0.45f, bx + 0.14f, -d, 3.0f, 3.14f, dark); lb(bx - 0.2f, -d - 0.6f, bx + 0.2f, -d - 0.25f, 2.86f, 3.0f, rgb(255, 226, 150)); V3 g = L.at(bx, -d - 1.2f, 0.1f); quadFlat(glow, g.x, world::height(g.x, g.z) + 0.12f, g.z, 2.4f, rgb(255, 210, 130), 46);
}
static bool sneaky() { if (act < 0 || robbing || report || hostageHeld() || P.car >= 0) return false; const Store &s = stores[act]; bool in = inRoom(s, P.x, P.z); return quietJob || picking || (in && (P.crouch || staffOnly(s.L, P.x, P.z) || s.armT > 0)) || (P.crouch && s.L.back && dist(P.x, P.z, s.L.x, s.L.z) < s.L.d + 9); }
bool sneaking() { return sneaky(); }
static void drawSight(float tm) {   // where they're looking, on the floor, stopping at whatever's in the way
    if (!sneaky()) return; Store &s = stores[act]; static float reach[24][13]; static int turn = 0; turn++; VtxVec v; const int N = 12;
    for (int i = 0; i < (int)npcs.size() && i < 24; i++) {
        Npc &n = npcs[i]; if (!awake(n) || n.phone || i == chokeI) continue; float y = s.L.floorY + 0.13f;
        if ((turn + i) % 3 == 0) for (int k = 0; k <= N; k++) { float a = n.h - WIDE + 2 * WIDE * k / N, r = 0.6f; for (; r < VIEW; r += 0.45f) { float x = n.x + sinf(a) * r, z = n.z + cosf(a) * r; if (world::blocksShot(x, z, s.L.floorY + (P.crouch ? 1.05f : 1.6f)) || !inRoom(s, x, z, 0.1f)) break; } reach[i][k] = r; }
        RGB c = n.susp > 0.6f ? rgb(255, 70, 50) : n.susp > 0.15f ? rgb(255, 170, 50) : rgb(255, 236, 150);
        for (int k = 0; k < N; k++) { float a0 = n.h - WIDE + 2 * WIDE * k / N, a1 = n.h - WIDE + 2 * WIDE * (k + 1) / N, r0 = reach[i][k], r1 = reach[i][k + 1]; uint8_t e0 = (uint8_t)(120 * (1 - r0 / (VIEW * 1.25f))), e1 = (uint8_t)(120 * (1 - r1 / (VIEW * 1.25f)));
            v.push_back({n.x, y, n.z, 0, 0, c.r, c.g, c.b, 130}); v.push_back({n.x + sinf(a0) * r0, y, n.z + cosf(a0) * r0, 0, 0, c.r, c.g, c.b, e0}); v.push_back({n.x + sinf(a1) * r1, y, n.z + cosf(a1) * r1, 0, 0, c.r, c.g, c.b, e1}); }
    }
    MeshBuilder m; for (int i = 0; i < (int)npcs.size(); i++) {   // over their heads: a phone, a question, sleep
        Npc &n = npcs[i]; float y = s.L.floorY + 3.1f; if (n.state == N_KO) { for (int k = 0; k < 3; k++) { float t = fmodf(tm * 0.5f + k / 3.f, 1.f); V3 q = {n.x + sinf(t * 5 + k) * 0.2f + t * 0.4f, s.L.floorY + 0.9f + t * 1.7f, n.z}; float z = 0.12f + t * 0.14f; m.box(q.x - z, q.y, q.z - z, q.x + z, q.y + 0.05f, q.z - z * 0.55f, rgb(220, 235, 255)); m.box(q.x - z, q.y, q.z + z * 0.55f, q.x + z, q.y + 0.05f, q.z + z, rgb(220, 235, 255)); m.quad({q.x - z, q.y + 0.04f, q.z + z}, {q.x - z * 0.3f, q.y + 0.04f, q.z + z}, {q.x + z, q.y + 0.04f, q.z - z}, {q.x + z * 0.3f, q.y + 0.04f, q.z - z}, rgb(220, 235, 255)); } continue; }
        if (!awake(n)) continue; if (n.phone) { V3 q = {n.x + sinf(n.h) * 0.45f, s.L.floorY + 1.75f, n.z + cosf(n.h) * 0.45f}; m.box(q.x - 0.13f, q.y, q.z - 0.18f, q.x + 0.13f, q.y + 0.06f, q.z + 0.18f, rgb(24, 22, 30)); m.box(q.x - 0.1f, q.y + 0.06f, q.z - 0.15f, q.x + 0.1f, q.y + 0.08f, q.z + 0.15f, rgb(120, 210, 255)); }
        else if (n.susp > 0.08f || n.chkT > 0) { float k = std::max(n.susp, n.chkT > 0 ? 0.35f : 0.f), b = 0.5f + 0.06f * sinf(tm * 9); RGB c = k > 0.6f ? rgb(255, 70, 50) : rgb(255, 200, 60); m.box(n.x - 0.42f, y, n.z - 0.12f, n.x + 0.42f, y + 0.08f, n.z + 0.12f, rgb(24, 20, 28)); m.box(n.x - 0.36f, y + 0.08f, n.z - 0.07f, n.x - 0.36f + 0.72f * clampf(k, 0, 1), y + 0.13f, n.z + 0.07f, c); m.box(n.x - 0.09f, y + b, n.z - 0.09f, n.x + 0.09f, y + b + 0.5f, n.z + 0.09f, c); m.box(n.x - 0.09f, y + b - 0.26f, n.z - 0.09f, n.x + 0.09f, y + b - 0.1f, n.z + 0.09f, c); }
    }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); drawArrays(v.data(), (int)v.size()); glDepthMask(GL_TRUE); glDisable(GL_BLEND); drawArrays(m.v.data(), (int)m.v.size());
}
static void drawStealthHUD() {
    if (!sneaky() || sneak::busy()) return; const Store &s = stores[act]; float top = 0; for (auto &n : npcs) if (awake(n)) top = std::max(top, n.susp);
    const float w = 316, x = SCREEN_W / 2 - w / 2, y = 14; hud::panel2D(x, y, w, 58, 8, rgb(38, 30, 34), 226);
    RGB c = top > 0.6f ? rgb(255, 80, 60) : top > 0.15f ? rgb(255, 184, 60) : rgb(110, 226, 140); float ex = x + 32, ey = y + 20, o = 3 + 6 * clampf(top * 1.6f + 0.25f, 0, 1);   // an eye that opens
    hud::quad2D(ex - 17, ey, ex, ey - o - 1, ex + 17, ey, ex, ey + o + 1, c, 255); circle2D(ex, ey, std::min(o, 5.5f), rgb(24, 20, 28), 255, 14);
    rect2D(x + 60, y + 13, w - 84, 13, rgb(20, 16, 20)); rect2D(x + 62, y + 15, (w - 88) * clampf(top, 0, 1), 9, c); if (top < 0.02f) text2D(x + 68, y + 14, npcs.empty() ? "NOBODY HOME" : "UNSEEN", 1.5f, rgb(170, 200, 176), 255, 0, false);
    char b[48]; if (s.armT > 0 && !s.alarmOff) snprintf(b, sizeof b, "ALARM IN %d", (int)ceilf(s.armT)); else snprintf(b, sizeof b, s.alarmOff ? "ALARM DEAD" : s.L.back ? "ALARM ON" : "SILENT ALARM"); bool hot = s.armT > 0 && !s.alarmOff && fmodf(s.armT, 0.6f) < 0.3f;
    text2D(x + 18, y + 36, b, 1.6f, s.alarmOff ? rgb(110, 226, 140) : hot ? rgb(255, 80, 60) : rgb(255, 214, 120), 255, 0, false); const char *t = s.tapeGone ? "TAPES WIPED" : maskOn ? "MASKED" : "CAMERA ROLLING"; text2D(x + w - 14 - textWidth(t, 1.6f), y + 36, t, 1.6f, s.tapeGone || maskOn ? rgb(110, 226, 140) : rgb(255, 214, 120), 255, 0, false);
    if (P.crouch && !npcs.empty()) hud::drawPrompt(SCREEN_W / 2, y + 74, "L: WHISTLE", 1.6f, 200);
}
