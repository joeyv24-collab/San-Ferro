// The big map (PDA, first tab). Included by ui.cpp. Left stick moves, right stick zooms, and the cursor settles on whatever icon you stop near:
// it tells you what it is, and X sends you there. D-pad hops from icon to icon.
struct Pin { float x, z; RGB c; const char *ch; char name[44], sub[40]; int pri; };   // pri: how close in you have to be before it shows (0 always)
static std::vector<Pin> pins;
static const float MX = 30, MY = 84, MW = 590, MH = 383, KEYH = 27;   // KEYH: the colour key, under it
static float mapPx() { return MH / world::SIZE * expf(mapK * 1.75f); }   // pixels a metre
static int mapOnly = -1;   // SELECT: one kind of place at a time, at any zoom
static bool shown(const Pin &p) { if (mapOnly >= 0) { const int k = mkOf(p.c); return k < 0 || k == mapOnly; } return p.pri == 0 || (p.pri == 1 ? mapK > 0.28f : mapK > 0.52f); }
static void pin(float x, float z, RGB c, const char *ch, int pri, const char *name, const char *sub = "") {
    if (x < 0 || z < 0 || x > world::SIZE || z > world::SIZE) return; Pin p; p.x = x; p.z = z; p.c = c; p.ch = ch; p.pri = pri; snprintf(p.name, sizeof p.name, "%s", name); snprintf(p.sub, sizeof p.sub, "%s", sub); pins.push_back(p);
}
static void pinsUpdate() {
    pins.clear(); float x, z; RGB c; const char *ch; char b[40];
    for (int i = 0; i < econ::CREW; i++) if (crew::mapSpot(i, x, z)) pin(x, z, crew::color(i), crew::initial(i), 0, crew::name(i), crew::status(i));
    if (taxi::blip(x, z)) pin(x, z, mk(MK_YOURS), mi(MI_TAXI), 0, "YOUR CAB", "ON ITS WAY");
    { const char *n, *s; for (int i = 0; story::letter(i, x, z, ch, n, s); i++) if (x > 0) pin(x, z, mk(MK_STORY), ch, 0, n, s); if (story::target(x, z, n)) pin(x, z, mk(MK_STORY), mi(MI_ALERT), 0, n, "YOUR JOB RIGHT NOW"); }
    if (waypoint) pin(wpX, wpZ, hud::ORANGE, mi(MI_PIN), 0, "YOUR WAYPOINT", "X TO CLEAR IT");
    for (auto &v : prop::pvs) if (v.out) if (Car *q = carById(v.carId)) if (P.car < 0 || q != &cars[P.car]) pin(q->x, q->z, mk(MK_YOURS), mi(MI_CAR), 0, CAR_TYPES[q->type].name, "YOUR CAR");
    for (auto &h : prop::houses) { if (h.owned) snprintf(b, sizeof b, "YOUR SAFEHOUSE"); else snprintf(b, sizeof b, "FOR SALE $%d", h.price); pin(h.x, h.z, mk(h.owned ? MK_YOURS : MK_SPEND), mi(MI_HOUSE), h.owned ? 0 : 1, h.name, b); }
    { static const char *G[] = {"DEALER"}; if (story::open(story::U_DEAL)) for (auto &d : econ::dealers) if (d.found) { snprintf(b, sizeof b, "SELLS %s", econ::GOODS[econ::tradeGood(d.sells)].name); pin(d.x, d.z, mk(MK_DEAL), mi(MI_PILL), 1, G[0], b); } }
    for (auto &s : prop::sprays) pin(s.x, s.z, mk(MK_SPEND), mi(MI_SPRAY), 1, "SPRAY & PRAY", "REPAIRS, PAINT, NO MORE COPS");
    pin(prop::dealershipX, prop::dealershipZ, mk(MK_SPEND), mi(MI_KEY), 1, "FERRO MOTORS", "BUY A CAR");
    for (int i = 0; rob::blip(i, x, z, c, ch); i++) { const int k = miOf(ch); if (k == MI_FENCE) pin(x, z, c, ch, 2, "THE FENCE", "BUYS WHAT YOU STOLE"); else if (story::open(story::U_ROB)) pin(x, z, c, ch, k == MI_GEM || k == MI_BANK ? 1 : 2, rob::storeName(i), "ROBBABLE"); }
    for (int i = 0; jobs::depot(i, x, z, c, ch); i++) if (x > 0) { const int k = miOf(ch); const char *n = k == MI_CROSS ? "HOSPITAL: AMBULANCE" : k == MI_BADGE ? "POLICE HQ: CRUISER" : k == MI_FLAME ? "FIRE STATION: ENGINE" : k == MI_TAXI ? "CAB RANK: CABBIE" : k == MI_BOWL ? "NOODLE DELIVERY CAR" : "GUN DELIVERY VAN"; pin(x, z, c, ch, 2, n, "SIDE JOB: PRESS SELECT IN IT"); }
    act::blips([](float px, float pz, RGB col, const char *l) { const char *n = act::blipName ? act::blipName : "SOMETHING"; act::blipName = 0; const int k = miOf(l); const char *u = k == MI_NEEDLE ? "TATTOO PARLOR" : k == MI_SHIRT ? "CLOTHES" : k == MI_SKULL ? "GANG HIDEOUT" : k == MI_ANCHOR ? "MARINA" : k == MI_LEAF ? "FARM" : k == MI_FLASK ? "LAB" : k == MI_CARD ? "NEAREST ONE" : k == MI_SCISSORS ? "BARBER" : k == MI_STORE ? "BUSINESS" : k == MI_BAG || k == MI_CASH ? "YOURS IF YOU GET THERE" : ""; pin(px, pz, col, l, k == MI_ALERT || k == MI_BOOM || k == MI_VAN || k == MI_DROP || k == MI_BAG ? 0 : k == MI_LEAF || k == MI_FLASK ? 1 : 2, n, u); });
    for (auto &t : town::sites()) if (t.big) pin(t.x, t.z, mk(MK_FUN), mi(MI_SIGHT), 2, t.name, "LANDMARK");
    for (int i = 0; i < city::NSIGHTS; i++) pin(city::sights[i].x, city::sights[i].z, mk(MK_FUN), mi(MI_SIGHT), 1, city::sights[i].name, "LANDMARK");
}
static float viewX = 2304, viewZ = 2304; static bool tapGo = false;   // the middle of what's on screen; a finger tapped the icon that was already picked
static void mapInput(const Input &in) {
    pinsUpdate(); const uint32_t p = in.pressed; const float dt = FRAME * 2, px = mapPx(), mag = sqrtf(in.lx * in.lx + in.ly * in.ly); static bool lockedOn = false; static float zoomed = 0;
    if (fabsf(in.ry) > 0.25f) { mapWant = clampf(mapWant - in.ry * dt * 1.1f, 0, 1); zoomed = 0.2f; } if (p & B_SQUARE) mapWant = mapWant > 0.7f ? 0 : mapWant > 0.3f ? 1.f : 0.5f; if (zoomed > 0) zoomed -= dt;
    auto near_ = [&](float reach) { int b = -1; float bd = reach * reach; for (int i = 0; i < (int)pins.size(); i++) if (shown(pins[i])) { float dx = (pins[i].x - mapX) * px, dz = (pins[i].z - mapZ) * px, d = dx * dx + dz * dz + pins[i].pri * 12; if (d < bd) { bd = d; b = i; } } return b; };
    static bool down = false, drag = false; static float tx0 = 0, ty0 = 0, tx = 0, ty = 0, slideX = 0, slideZ = 0; const bool touching = in.touches > 0, onMap = in.tx > MX && in.tx < MX + MW && in.ty > MY && in.ty < MY + MH;
    static bool onKey = false; if (touching && !down && !onKey && in.tx > MX && in.tx < MX + MW && in.ty > MY + MH && in.ty < MY + MH + KEYH) { onKey = true; const int k = std::min((int)MK_COUNT - 1, (int)((in.tx - MX) / (MW / MK_COUNT))); mapOnly = mapOnly == k ? -1 : k; mapPin = -1; audio::ui(0); } if (!touching) onKey = false;
    if (touching && !down && onMap && !onKey) { down = true; drag = false; tx0 = tx = in.tx; ty0 = ty = in.ty; slideX = slideZ = 0; }
    else if (touching && down) {   // a finger drags the map about
        if (!drag && fabsf(in.tx - tx0) + fabsf(in.ty - ty0) > 10) { drag = true; mapX = viewX; mapZ = viewZ; } if (drag) { slideX = lerpf(slideX, (tx - in.tx) / px, 0.5f); slideZ = lerpf(slideZ, (ty - in.ty) / px, 0.5f); mapX = clampf(mapX + (tx - in.tx) / px, 0, world::SIZE); mapZ = clampf(mapZ + (ty - in.ty) / px, 0, world::SIZE); mapPin = -1; lockedOn = true; } tx = in.tx; ty = in.ty;
    } else if (down) {   // let go: a flick keeps going, a tap goes to whatever's under it, and a second tap there sends you
        down = false; if (!drag) { const float wx = clampf(viewX + (tx - MX - MW / 2) / px, 0, world::SIZE), wz = clampf(viewZ + (ty - MY - MH / 2) / px, 0, world::SIZE); int b = -1; float bd = 24; for (int i = 0; i < (int)pins.size(); i++) if (shown(pins[i])) { const float d = hypotf((pins[i].x - wx) * px, (pins[i].z - wz) * px); if (d < bd) { bd = d; b = i; } }
            const float gx = b >= 0 ? pins[b].x : wx, gz = b >= 0 ? pins[b].z : wz; if (b >= 0 && fabsf(mapX - gx) < 3 && fabsf(mapZ - gz) < 3) tapGo = true; else audio::ui(0); mapX = gx; mapZ = gz; lockedOn = true; }
    }
    if (!down && drag) { mapX = clampf(mapX + slideX, 0, world::SIZE); mapZ = clampf(mapZ + slideZ, 0, world::SIZE); { const float k = powf(0.86f, FRAME * 60); slideX *= k; slideZ *= k; } if (fabsf(slideX) + fabsf(slideZ) < 0.4f) drag = false; if (mag > 0.15f) drag = false; }
    const bool fingers = down && drag;
    if (mag > 0.15f) {   // a little sticky as it passes over something
        const float sp = 330.f / px * dt * mag * (near_(11) >= 0 ? 0.5f : 1.f); mapX = clampf(mapX + in.lx * sp, 0, world::SIZE); mapZ = clampf(mapZ + in.ly * sp, 0, world::SIZE); lockedOn = false;
    } else if (!lockedOn && mapPin >= 0) { lockedOn = true; audio::mapLock(); }
    const int dx = (p & B_RIGHT ? 1 : 0) - (p & B_LEFT ? 1 : 0), dy = (p & B_DOWN ? 1 : 0) - (p & B_UP ? 1 : 0);
    if (dx || dy) { int b = -1; float bs = 1e9f; for (int i = 0; i < (int)pins.size(); i++) if (shown(pins[i])) { float x = (pins[i].x - mapX) * px, z = (pins[i].z - mapZ) * px, along = x * dx + z * dy, side = fabsf(x * dy) + fabsf(z * dx), s = along + side * 2.2f; if (along > 9 && side < along * 1.6f && s < bs) { bs = s; b = i; } } if (b >= 0) { mapX = pins[b].x; mapZ = pins[b].z; } }
    mapPin = fingers || drag ? -1 : near_(mag > 0.15f ? 15.f : 19.f); if (mapPin >= 0 && mag < 0.15f) { mapX = lerpf(mapX, pins[mapPin].x, 0.45f); mapZ = lerpf(mapZ, pins[mapPin].z, 0.45f); }   // let go near one and you're on it
    if ((p & B_CROSS) || tapGo) {
        tapGo = false; const float x = mapPin >= 0 ? pins[mapPin].x : mapX, z = mapPin >= 0 ? pins[mapPin].z : mapZ;
        if (waypoint && fabsf(wpX - x) < 12 && fabsf(wpZ - z) < 12) { waypoint = false; audio::waypoint(1); say("WAYPOINT CLEARED"); } else { audio::waypoint(0); waypoint = true; wpX = x; wpZ = z; char b[80]; snprintf(b, sizeof b, "WAYPOINT: %s", mapPin >= 0 ? pins[mapPin].name : "THAT SPOT"); say(b); if (getenv("SF_LOG")) printf("MAP %s\n", b); }
    }
    if (p & B_TRIANGLE) { mapX = P.x; mapZ = P.z; }
    if (p & B_SELECT) { mapOnly = mapOnly + 1 >= MK_COUNT ? -1 : mapOnly + 1; mapPin = -1; audio::ui(0); }
}
static void drawMap() {
    static float vx = 2304, vz = 2304, zk = -1; mapK = lerpf(mapK, mapWant, 0.3f); if (fabsf(mapK - mapWant) < 0.003f) mapK = mapWant; if (pins.empty()) pinsUpdate();
    const float K = mapPx(), half = world::SIZE / 2.f, hx = MW / 2 / K, hz = MH / 2 / K, cx = hx >= half ? half : clampf(mapX, hx, world::SIZE - hx), cz = hz >= half ? half : clampf(mapZ, hz, world::SIZE - hz);
    if (zk != mapK || fabsf(vx - cx) > hx * 2) { vx = cx; vz = cz; } else { vx = lerpf(vx, cx, 0.4f); vz = lerpf(vz, cz, 0.4f); } zk = mapK; viewX = vx; viewZ = vz;
    hud::panel2D(MX - 4, MY - 4, MW + 8, MH + KEYH + 8, 0, hud::INK, 255); rect2D(MX, MY, MW, MH, rgb(122, 196, 226));
    auto at = [&](float wx, float wz, float &sx, float &sy) { sx = MX + MW / 2 + (wx - vx) * K; sy = MY + MH / 2 + (wz - vz) * K; };
    auto hold = [&](float &sx, float &sy, float m) { sx = clampf(sx, MX + m, MX + MW - m); sy = clampf(sy, MY + m, MY + MH - m); };   // somewhere right on the edge of the world still gets a whole icon: it leans in from the frame
    auto in = [&](float sx, float sy, float m) { return sx > MX + m && sx < MX + MW - m && sy > MY + m && sy < MY + MH - m; };
    { float x0, y0, x1, y1; at(0, 0, x0, y0); at(world::SIZE, world::SIZE, x1, y1); float cx0 = std::max(x0, MX), cy0 = std::max(y0, MY), cx1 = std::min(x1, MX + MW), cy1 = std::min(y1, MY + MH), u0 = (cx0 - x0) / (x1 - x0), v0 = (cy0 - y0) / (y1 - y0), u1 = (cx1 - x0) / (x1 - x0), v1 = (cy1 - y0) / (y1 - y0);
      glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, world::minimap());
      Vtx q[6] = {{cx0,cy0,0,u0,v0,255,255,255,255},{cx1,cy0,0,u1,v0,255,255,255,255},{cx1,cy1,0,u1,v1,255,255,255,255},{cx0,cy0,0,u0,v0,255,255,255,255},{cx1,cy1,0,u1,v1,255,255,255,255},{cx0,cy1,0,u0,v1,255,255,255,255}};
      drawArrays(q, 6); glDisable(GL_TEXTURE_2D); }
    static VtxVec B; B.clear(); float sx, sy;
    if (waypoint) {   // the way there
        static std::vector<V3> path; if (P.car >= 0 && isBoat(cars[P.car].type)) gps::sail(P.x, P.z, wpX, wpZ, path); else gps::line(P.x, P.z, wpX, wpZ, path);
        for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i + 1 < path.size(); i++) {
            float x0, y0, x1, y1; at(path[i].x, path[i].z, x0, y0); at(path[i + 1].x, path[i + 1].z, x1, y1); float dx = x1 - x0, dy = y1 - y0, t0 = 0, t1 = 1; bool ok = true;
            auto clip = [&](float p, float q) { if (fabsf(p) < 1e-5f) { if (q < 0) ok = false; return; } float r = q / p; if (p < 0) t0 = std::max(t0, r); else t1 = std::min(t1, r); };
            clip(-dx, x0 - MX - 4); clip(dx, MX + MW - 4 - x0); clip(-dy, y0 - MY - 4); clip(dy, MY + MH - 4 - y0); if (!ok || t0 >= t1) continue;
            float ax = x0 + dx * t0, ay = y0 + dy * t0, bx = x0 + dx * t1, by = y0 + dy * t1, l = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)); if (l < 0.3f) continue; float w = pass ? 1.8f : 3.2f, nx = -(by - ay) / l * w, ny = (bx - ax) / l * w; RGB c = pass ? hud::ORANGE : hud::INK;
            hud::bQuad(B, ax + nx, ay + ny, bx + nx, by + ny, bx - nx, by - ny, ax - nx, ay - ny, c, 255); hud::bCircle(B, bx, by, w, c, 255, 8);
        }
    }
    if (mapK < 0.75f) for (int d = 0; d < world::NTURF; d++) { RGB c; const char *gn; gangs::mapInfo(d, c, gn); at(world::DISTRICTS[d].sx, world::DISTRICTS[d].sz, sx, sy); if (in(sx, sy, 12)) { hud::bQuad(B, sx, sy - 7, sx + 7, sy, sx, sy + 7, sx - 7, sy, hud::INK, 200); hud::bQuad(B, sx, sy - 5, sx + 5, sy, sx, sy + 5, sx - 5, sy, c, 230); } }   // whose turf: a coloured diamond
    if (!B.empty()) drawArrays(B.data(), (int)B.size()); B.clear();
    if (mapK > 0.45f) for (int d = 0; d < world::NTURF; d++) {   // up close: district names
        at(world::DISTRICTS[d].sx, world::DISTRICTS[d].sz, sx, sy); float w = textWidth(world::DISTRICTS[d].name, 1.7f); if (in(sx - w / 2, sy + 10, 3) && in(sx + w / 2, sy + 24, 3)) text2D(sx - w / 2, sy + 10, world::DISTRICTS[d].name, 1.7f, rgb(255, 255, 255)); }
    static VtxVec IV; auto flush = [&] { if (!B.empty()) drawArrays(B.data(), (int)B.size()); B.clear(); miDraw(IV); }; flush(); const float grow = 0.75f + 0.45f * mapK;
    for (int lay = 2; lay >= 0; lay--) for (int i = 0; i < (int)pins.size(); i++) {   // the important ones on top
        const Pin &p = pins[i]; if (p.pri != lay || i == mapPin || !shown(p)) continue; at(p.x, p.z, sx, sy); const int ic = miOf(p.ch); const float r = (lay ? ic == MI_SIGHT ? 5.f : 7.5f : 9.f) * grow; if (!in(sx, sy, -1)) continue; hold(sx, sy, r + 3);
        hud::bCircle(B, sx, sy, r + 2, lay ? hud::INK : rgb(255, 255, 255), 255, 14); if (!lay) hud::bCircle(B, sx, sy, r + 0.8f, hud::INK, 255, 14); hud::bCircle(B, sx, sy, r, p.c, 255, 14); 
        if (ic >= 0) miAdd(IV, ic, sx, sy, r * 1.72f, miInk(p.c), 255); else if (*p.ch) { flush(); const float ts = r / 6.5f * 1.25f; text2D(sx - textWidth(p.ch, ts) / 2 + 0.5f, sy - ts * 3.5f, p.ch, ts, hud::INK, 255, 0, false); }
        if (i % 6 == 5) flush();   // near enough in order that neighbours cover each other properly
    }
    flush();
    { at(P.x, P.z, sx, sy); if (in(sx, sy, -1)) { hold(sx, sy, 12); const float a = P.h, fx = sinf(a), fy = cosf(a); hud::bCircle(B, sx, sy, 11, hud::INK, 255, 16); hud::bCircle(B, sx, sy, 9, rgb(255, 60, 60), 255, 16); hud::bQuad(B, sx + fx * 7, sy + fy * 7, sx - fx * 4 + fy * 5, sy - fy * 4 - fx * 5, sx - fx * 2, sy - fy * 2, sx - fx * 4 - fy * 5, sy - fy * 4 + fx * 5, rgb(255, 255, 255), 255); } }
    if (!B.empty()) drawArrays(B.data(), (int)B.size()); B.clear();
    // the key: what each colour's for
    rect2D(MX, MY + MH, MW, KEYH, rgb(26, 21, 18), 255); for (int k = 0; k < MK_COUNT; k++) { const float w = MW / MK_COUNT, x = MX + k * w, y = MY + MH + KEYH / 2; const bool on = mapOnly == k, dim = mapOnly >= 0 && !on; if (on) rect2D(x + 1, MY + MH + 2, w - 2, KEYH - 4, mk(k)); const float tw = textWidth(mkName(k), 1.45f), x0 = x + (w - tw - 15) / 2; if (!on) { hud::bCircle(B, x0 + 5, y, 6.2f, hud::INK, 255, 14); hud::bCircle(B, x0 + 5, y, 5, dim ? mkOff(k) : mk(k), 255, 14); } else { hud::bCircle(B, x0 + 5, y, 5, hud::INK, 255, 14); hud::bCircle(B, x0 + 5, y, 3.4f, mk(k), 255, 14); } drawArrays(B.data(), (int)B.size()); B.clear(); text2D(x0 + 14, y - 5, mkName(k), 1.45f, on ? miInk(mk(k)) : dim ? rgb(120, 108, 96) : rgb(255, 255, 255), 255, 0, false); }
    // the cursor: a cross on its own, a ring closing round the icon it's on
    at(mapX, mapZ, sx, sy); hold(sx, sy, 11); static float ring = 0; ring = lerpf(ring, mapPin >= 0 ? 1.f : 0.f, 0.35f);
    if (mapPin >= 0 && mapPin < (int)pins.size()) {
        const Pin &p = pins[mapPin]; float qx, qy; at(p.x, p.z, qx, qy); hold(qx, qy, 17); const float r = 11, q = 17 + (1 - ring) * 14 + sinf(animT * 6);
        for (int k = 0; k < 4; k++) { const float a = animT * 1.2f + k * PI / 2; for (int j = 0; j < 5; j++) { const float a0 = a + j * 0.2f, a1 = a0 + 0.2f; hud::bQuad(B, qx + cosf(a0) * q, qy + sinf(a0) * q, qx + cosf(a1) * q, qy + sinf(a1) * q, qx + cosf(a1) * (q - 4), qy + sinf(a1) * (q - 4), qx + cosf(a0) * (q - 4), qy + sinf(a0) * (q - 4), hud::ORANGE, 255); } }
        hud::bCircle(B, qx, qy, r + 2.5f, rgb(255, 255, 255), 255, 18); hud::bCircle(B, qx, qy, r + 1, hud::INK, 255, 18); hud::bCircle(B, qx, qy, r, p.c, 255, 18); drawArrays(B.data(), (int)B.size()); B.clear(); if (miOf(p.ch) >= 0) { miAdd(IV, miOf(p.ch), qx, qy, 18, miInk(p.c), 255); miDraw(IV); } else if (*p.ch) text2D(qx - textWidth(p.ch, 2.2f) / 2 + 0.5f, qy - 7.7f, p.ch, 2.2f, hud::INK, 255, 0, false);
        const float sz = std::min(1.9f, 1.9f * 250 / textWidth(p.name, 1.9f)), w = textWidth(p.name, sz) + 18, bx = clampf(qx - w / 2, MX + 4, MX + MW - w - 4), by = qy > MY + 60 ? qy - 48 : qy + 26; hud::panel2D(bx, by, w, 22, 5, rgb(26, 21, 18), 240); text2D(bx + 9, by + 5, p.name, sz, rgb(255, 255, 255), 255, 0, false);
    } else { rect2D(sx - 11, sy - 2, 22, 4, hud::INK); rect2D(sx - 2, sy - 11, 4, 22, hud::INK); rect2D(sx - 10, sy - 1, 20, 2, HI); rect2D(sx - 1, sy - 10, 2, 20, HI); }
    // ---- the card on the right: what that is, and where the girls are
    const float lx = MX + MW + 26, ly = MY + 4, LW = SCREEN_W - 24 - lx; int d = world::cellAt(mapX, mapZ) == world::C_WATER && !city::lake(mapX, mapZ) ? -1 : world::districtAt(mapX, mapZ); auto fit = [&](const char *t, float s) { return std::min(s, s * LW / std::max(1.f, textWidth(t, s))); };
    const char *title = mapPin >= 0 ? pins[mapPin].name : d >= 0 ? world::districtName(d) : "THE BAY"; text2D(lx, ly, title, fit(title, 2.6f), HI, 255, 0.2f);
    const char *road = city::roadName(mapX, mapZ), *sub = mapPin >= 0 ? pins[mapPin].sub : road; { const int k = mapPin >= 0 ? mkOf(pins[mapPin].c) : -1; float x = lx; if (k >= 0) { const char *n = mkName(k); const float w = textWidth(n, 1.6f) + 16; hud::slant2D(lx, ly + 25, w, 20, 4, mk(k), 255); text2D(lx + 8, ly + 30, n, 1.6f, miInk(mk(k)), 255, 0, false); x += w + 10; } if (*sub) text2D(x, ly + 28, sub, std::min(2.f, 2.f * (LW - (x - lx)) / std::max(1.f, textWidth(sub, 2.f))), INK, 255, 0, false); }
    char b[64]; { float m = sqrtf((mapX - P.x) * (mapX - P.x) + (mapZ - P.z) * (mapZ - P.z)); if (m < 1000) snprintf(b, sizeof b, "%d M AWAY", (int)(m / 10) * 10); else snprintf(b, sizeof b, "%.1f KM AWAY", m / 1000); text2D(lx, ly + 52, b, 1.8f, DIM, 255, 0, false); }
    if (d >= 0 && d < world::NTURF) { RGB gc; const char *gn; gangs::mapInfo(d, gc, gn); circle2D(lx + 6, ly + 83, 6, gc, 255, 10); snprintf(b, sizeof b, "%s TURF", gn); text2D(lx + 20, ly + 76, b, fit(b, 1.8f), DIM, 255, 0, false); }
    rect2D(lx, ly + 104, LW, 2, rgb(74, 60, 52)); text2D(lx, ly + 114, "THE GIRLS", 1.9f, HI, 255, 0, false); float y = ly + 140;
    for (int i = 0; i < econ::CREW; i++) { float gx, gz; if (!crew::mapSpot(i, gx, gz)) continue; circle2D(lx + 10, y + 12, 11, hud::INK, 255, 16); circle2D(lx + 10, y + 12, 9.5f, crew::color(i), 255, 16); text2D(lx + 10 - textWidth(crew::initial(i), 1.6f) / 2, y + 6, crew::initial(i), 1.6f, hud::INK, 255, 0, false); text2D(lx + 30, y, crew::name(i), 2.f, INK, 255, 0, false);
        float m = sqrtf((gx - P.x) * (gx - P.x) + (gz - P.z) * (gz - P.z)); snprintf(b, sizeof b, m < 1000 ? "%s, %.0f M" : "%s, %.1f KM", crew::status(i), m < 1000 ? floorf(m / 5) * 5 : m / 1000); text2D(lx + 30, y + 18, b, std::min(1.6f, 1.6f * (LW - 30) / textWidth(b, 1.6f)), DIM, 255, 0, false); y += 44; }
    const bool here = mapPin >= 0 && waypoint && fabsf(wpX - pins[mapPin].x) < 12 && fabsf(wpZ - pins[mapPin].z) < 12;
    {   // the buttons, as pictures
        const float ky = MY + MH + KEYH - 147; struct { int g; const char *t; } K[5] = {{hud::BG_CROSS, here ? "TAKE THE PIN OFF" : mapPin >= 0 ? "GO THERE" : "DROP A PIN"}, {hud::BG_DPAD, "NEXT ICON"}, {hud::BG_TRI, "BACK TO YOU"}, {hud::BG_SELECT, mapOnly < 0 ? "ONE COLOR AT A TIME" : mapOnly == MK_COUNT - 1 ? "SHOW EVERYTHING" : "NEXT COLOR"}, {-1, "ZOOM. OR DRAG AND TAP"}};
        for (int i = 0; i < 5; i++) { const float y = ky + i * 30; if (K[i].g >= 0) hud::buttonGlyph(lx, y + 6, K[i].g, 2.3f, 255); else { circle2D(lx + 10.6f, y + 6, 12, hud::INK, 255, 18); circle2D(lx + 10.6f, y + 6, 10.6f, rgb(42, 34, 30), 255, 18); circle2D(lx + 10.6f + 3 * sinf(animT * 2.4f), y + 6, 6, rgb(235, 216, 184), 255, 16); } text2D(lx + (K[i].g == hud::BG_SELECT ? 42 : 32), y, K[i].t, 1.8f, i ? rgb(214, 196, 166) : rgb(255, 255, 255), 255, 0, false); }
    }
}
void mapList() { pinsUpdate(); for (auto &p : pins) printf("PIN %.1f %.1f icon %d pri %d %s | %s | %s\n", p.x, p.z, miOf(p.ch), p.pri, p.name, p.sub, mkOf(p.c) < 0 ? "NO KIND" : mkName(mkOf(p.c))); }   // test harness
