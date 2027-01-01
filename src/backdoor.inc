// The quiet way to rob somewhere, included by rob.cpp. Round the back there's a staff door: pick it (sneak.cpp), stay out of
// sight, kill the alarm, wipe the tapes, put the clerk to sleep if you must, take the lot and walk away. Everyone inside has eyes
// and ears; cones on the floor show the eyes. Nothing here is a robbery until somebody notices it is one.
static bool staffOnly(const Layout &L, float x, float z) {   // behind the counter, in the back, anywhere a customer has no business
    float fx = sinf(L.h), fz = cosf(L.h), dx = x - L.x, dz = z - L.z, lx = dx * cosf(L.h) - dz * sinf(L.h), lz = dx * fx + dz * fz, hw = L.w / 2; if (lz > 0.2f || fabsf(lx) > hw) return false;
    if (L.type == PAWN) return lz < -6.2f; if (L.type == JEWEL) return lz < -8.0f; if (L.type == BANK) return lz < -8.2f;
    return (lz < -L.d + 3.4f && lx > 0.9f) || (lx > 1.5f && lz < -3.4f);
}
static bool sightLine(const Layout &L, float ax, float az, float bx, float bz, float ty) {   // eyes to target height, over whatever's in the way
    float d = dist(ax, az, bx, bz); int n = std::max(2, (int)(d / 0.45f)); for (int i = 1; i < n; i++) { float t = i / (float)n; if (world::blocksShot(ax + (bx - ax) * t, az + (bz - az) * t, L.floorY + 1.75f + (ty - 1.75f) * t)) return false; } return true;
}
static bool awake(const Npc &n) { return n.role >= 0 && (n.state == N_IDLE || n.state == N_HANDSUP || n.state == N_DOWN); }
static const float VIEW = 8.5f, WIDE = 0.86f;
static bool sees(const Store &s, const Npc &n, float x, float z, bool low) {
    if (!awake(n) || n.phone) return false; float dx = x - n.x, dz = z - n.z, d = sqrtf(dx * dx + dz * dz); if (d > VIEW) return false; if (d > 1.1f && fabsf(wrapAngle(atan2f(dx, dz) - n.h)) > WIDE) return false;
    return d < 1.1f || sightLine(s.L, n.x, n.z, x, z, low ? 0.85f : 1.6f);
}
// what somebody behind a counter does all day: stares at the street, glances about, looks at their phone, goes to see what that noise was
static void dayDream(Npc &n, float dt) {
    if (n.chkT > 0) {
        n.chkT -= dt; n.phone = false; float d = dist(n.x, n.z, n.cx, n.cz);
        if (d > 1.2f && n.chkT > 2.4f) { float ox = n.x, oz = n.z; walkTo(n, n.cx, n.cz, 1.9f, dt); if (dist(n.x, n.z, ox, oz) < 0.4f * dt) n.chkT = std::min(n.chkT, 2.4f); }   // can't get there: have a look from here
        else { n.chkT = std::min(n.chkT, 2.4f); n.h = wrapAngle(n.h + cosf(n.chkT * 2.6f) * 1.5f * dt); }
        return;
    }
    if (dist(n.x, n.z, n.homeX, n.homeZ) > 0.25f) { walkTo(n, n.homeX, n.homeZ, 1.9f, dt); return; }
    float want = n.baseH;
    if (n.lookT > 0) { n.lookT -= dt; want = n.lookH; if (n.lookT <= 0) { n.phone = false; n.nextLook = 2.5f + rndf() * 4; } }
    else if ((n.nextLook -= dt) <= 0) { float r = rndf(); n.phone = r < 0.30f; n.lookT = n.phone ? 5 + rndf() * 3 : 1.5f + rndf() * 1.3f; n.lookH = n.phone ? n.baseH : n.baseH + (r < 0.55f ? 1.25f : r < 0.8f ? -1.25f : PI); }   // sometimes right round
    n.h = wrapAngle(n.h + wrapAngle(want - n.h) * clampf(5 * dt, 0, 1));
}
static void heard(Npc &n, float x, float z, bool loud) { if (!awake(n)) return; n.phone = false; if (loud && n.role != R_CUSTOMER) { if (n.chkT <= 0 || dist(n.cx, n.cz, x, z) > 2) { n.chkT = 8; n.cx = x; n.cz = z; } } else { n.lookT = 1.7f; n.lookH = atan2f(x - n.x, z - n.z); n.nextLook = 3; } }
static void noticed(Npc &n) {
    if (lulled) { n.susp = 0; return; }   // Val's got a way of looking like she works there
    static const char *C[] = {"\"HEY! STAFF ONLY!\"", "\"WHO LET YOU BACK HERE?\"", "\"THAT IS NOT THE RESTROOM!\""}, *W[] = {"\"IS SHE ALLOWED BACK THERE?\"", "\"OH MY GOD, SHE'S ROBBING THE PLACE\""}; n.susp = 1;
    startRobbery(n.role == R_CUSTOMER ? W[rand() % 2] : C[rand() % 3]); stallT = 0.2f; if (n.role == R_CUSTOMER) { n.state = N_FLEE; n.t = 0; }
}
static void blockDoor(const Layout &L, float lx0, float lx1, float lz0, float lz1) {   // a door that's shut
    V3 a = L.at(lx0, lz0), b = L.at(lx1, lz1); float x0 = std::min(a.x, b.x), x1 = std::max(a.x, b.x), z0 = std::min(a.z, b.z), z1 = std::max(a.z, b.z), cx = clampf(P.x, x0, x1), cz = clampf(P.z, z0, z1), dx = P.x - cx, dz = P.z - cz, d = sqrtf(dx * dx + dz * dz);
    if (d > 0.45f) return; if (d > 1e-3f) { P.x = cx + dx / d * 0.45f; P.z = cz + dz / d * 0.45f; } else { V3 c = L.at(0, 0); float s = (P.x - c.x) * sinf(L.h) + (P.z - c.z) * cosf(L.h) > (lz0 + lz1) / 2 ? 1.f : -1.f; P.x += sinf(L.h) * s * 0.5f; P.z += cosf(L.h) * s * 0.5f; }
}
static void finishQuiet() {
    Store &s = stores[act]; int bonus = haul > 0 ? std::max(40, std::min(900, (int)(haul * 0.25f) / 5 * 5)) : 0; s.closedUntil = now() + 1440; s.hits++; robbed++; cleanJobs++; quietJob = cracking = locked = false;
    if (camSaw && !maskOn && !s.tapeGone) {} ledger::tag(ledger::HEISTS); if (bonus) wallet::earn(bonus); char b[64]; snprintf(b, sizeof b, "CLEAN JOB. NOBODY SAW A THING: +$%d", bonus); showPopup(b); audio::win(1); haul = 0;
}
// true = it has the buttons this frame
static bool sleepy = false;
static bool backdoor(float dt, const Input &in, bool inside) {
    sleepy = false;
    Store &s = stores[act]; const Layout &L = s.L; const bool shut = now() < s.closedUntil || nightShut(s); V3 dr = L.at(L.bx, -L.d - 0.55f);
    if (P.car < 0 && shut && !inside) blockDoor(L, -1.5f, 1.5f, -0.4f, 0.1f);
    if (L.back && !s.backOpen && P.car < 0) blockDoor(L, L.bx - 0.75f, L.bx + 0.75f, -L.d, -L.d + 0.4f);
    // ---- the lock
    if (picking) {
        int r = sneak::result(); locked = false; triUsed = true;
        if (police::copSees(P.x, P.z, 13)) { if ((seenPick += dt) > 1.4f) { picking = false; sneak::quit(); police::crime(1, 0.2f, P.x, P.z, false); showPopup("A COP'S WATCHING YOU PICK THAT LOCK"); return true; } }
        if (!r) { if (!sneak::busy()) picking = false; return true; }
        picking = false; if (r == 3) return true; s.backOpen = true;
        if (r == 2) { audio::lock(2, dr.x, dr.z); sneak::bang(20); shakeCamera(0.3f); for (int i = 0; i < 4; i++) fx::dust({dr.x, L.floorY + 0.6f + i * 0.5f, dr.z}); if (!npcs.empty()) startRobbery("\"WHAT THE HELL WAS THAT?\""); beginReport("THE DOOR ALARM'S GOING OFF", true); if (!report) showPopup("DOOR'S IN"); }
        else showPopup(shut && !s.alarmOff ? "IT'S OPEN. FIND THE ALARM BOX" : "IT'S OPEN. STAY LOW");
        return true;
    }
    if (L.back && !s.backOpen && P.car < 0 && !hostageHeld() && now() >= s.closedUntil && dist(P.x, P.z, dr.x, dr.z) < 1.5f && !inside) {
        promptTxt = "TRIANGLE: PICK THE LOCK"; if (!story::open(story::U_SNEAK)) { promptTxt = "LOCKED. LIONEL WOULD KNOW WHAT TO DO"; return false; } if (in.pressed & B_TRIANGLE) { triUsed = true; picking = true; seenPick = 0; V3 k = L.at(L.bx, -L.d); sneak::startLock(story::lesson() ? 4 : L.type == JEWEL ? 6 : L.type == PAWN ? 5 : 4, k.x, k.z); { V3 o = L.at(L.bx, -L.d - 1.15f); sneak::standAt(o.x, o.z); } return true; }
    }
    // ---- after hours the box starts counting the moment you're in
    if (nightShut(s) && inside && !s.alarmOff && !report && s.armT < 0) { s.armT = 24; showPopup("ALARM'S COUNTING. THE BOX IS IN THE BACK"); }
    if (s.armT > 0 && !s.alarmOff && !report) { float o = s.armT; s.armT -= dt; if ((int)o != (int)s.armT) audio::lock(s.armT < 8 ? 1 : 7); if (s.armT <= 0) { s.armT = 0; beginReport("BURGLAR ALARM!", true); } }
    if (robbing || hostageHeld()) { chokeI = -1; chokeT = 0; return false; }
    if (npcs.empty() && !quietJob) return false;
    // ---- an arm round the neck
    if (chokeT > 0 && chokeI >= 0 && chokeI < (int)npcs.size()) {
        Npc &n = npcs[chokeI]; chokeT += dt; locked = true; triUsed = true; n.phone = false; n.h = P.h; n.x = P.x + sinf(P.h) * 0.72f; n.z = P.z + cosf(P.h) * 0.72f; P.speed = 0;
        if (chokeT > 1.15f && n.state != N_KO) { n.state = N_KO; n.t = -95; if (n.role == R_CLERK && regState == 0) regState = 4; quietJob = true; showPopup("SWEET DREAMS"); }
        if (chokeT > 1.5f || P.downT > 0) { chokeT = 0; chokeI = -1; locked = false; } return true;
    }
    // ---- eyes and ears
    const bool staff = inside && staffOnly(L, P.x, P.z), busyHands = holdT > 0.05f; float px, pz; const float loud = sneak::noise(); static float earT = 0; earT -= dt; const bool ears = earT <= 0; if (ears) earT = 0.2f; const bool psst = sneak::whistled(px, pz);
    int call = -1; float cd = 15;
    for (int i = 0; i < (int)npcs.size(); i++) {
        Npc &n = npcs[i]; if (!awake(n) || i == chokeI) { n.susp = 0; continue; } float d = dist(n.x, n.z, P.x, P.z);
        if (psst && n.role != R_CUSTOMER && n.role != R_TELLER && d < cd) { cd = d; call = i; }
        if (ears && loud > 0 && (staff || !inside || loud > 9) && d < loud * (sightLine(L, n.x, n.z, P.x, P.z, 1.6f) ? 1.f : 0.6f)) { heard(n, P.x, P.z, loud > 5); if (staff) n.susp = std::min(0.7f, n.susp + 0.10f); }
        bool guilty = staff || busyHands, eye = (inside || d < 5) && (guilty || P.crouch) && sees(s, n, P.x, P.z, P.crouch);
        if (!eye) for (auto &o : npcs) if (o.state == N_KO && dist(o.x, o.z, n.x, n.z) < 7 && sees(s, n, o.x, o.z, true)) { eye = guilty = true; break; }   // somebody asleep on the floor also raises questions
        if (eye && guilty) n.susp += dt * (d < 2.2f ? 1.9f : 1.05f - d * 0.065f) * (P.crouch ? 0.62f : 1.15f) * (n.role == R_CUSTOMER ? 0.45f : 1.f); else if (eye) n.susp = std::min(0.55f, n.susp + 0.2f * dt); else n.susp = std::max(0.f, n.susp - 0.35f * dt);
        if (eye && n.susp > 0.25f) { n.lookT = std::max(n.lookT, 0.8f); n.lookH = atan2f(P.x - n.x, P.z - n.z); n.phone = false; if (n.chkT > 0) n.chkT = std::max(n.chkT, 1.f); }
        if (n.susp >= 1) { noticed(n); return false; }
    }
    if (call >= 0) { heard(npcs[call], px, pz, true); npcs[call].susp = std::min(npcs[call].susp + 0.05f, 0.4f); }
    if (P.crouch && P.car < 0 && P.aimT <= 0) for (int i = 0; i < (int)npcs.size(); i++) {
        Npc &n = npcs[i]; if (!awake(n) || dist(n.x, n.z, P.x, P.z) > 1.75f || fabsf(wrapAngle(atan2f(P.x - n.x, P.z - n.z) - n.h)) < 1.55f) continue;
        promptTxt = "TRIANGLE: PUT THEM TO SLEEP"; sleepy = true; if (in.pressed & B_TRIANGLE) { triUsed = true; chokeI = i; chokeT = 0.001f; P.h = atan2f(n.x - P.x, n.z - P.z); n.chkT = 0; audio::lock(8); } return (in.pressed & B_TRIANGLE) != 0;
    }
    if (quietJob && !inside && P.car < 0 && dist(P.x, P.z, L.x, L.z) > 17 && dist(P.x, P.z, dr.x, dr.z) > 9) { if (haul > 0) finishQuiet(); else quietJob = false; }
    else if (quietJob && P.car >= 0 && dist(P.x, P.z, L.x, L.z) > 14) { if (haul > 0) finishQuiet(); else quietJob = false; }
    return false;
}
