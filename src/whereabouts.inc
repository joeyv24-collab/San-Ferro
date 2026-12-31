// What the two you're not being do all day. They've got lives: sleep, a shift, breakfast at four in the morning. Worked out from the clock, so
// there's nothing to save and she's always where the map says. Go there and she's really there: say hi and she'll come along.
enum { V_ARCADE, V_CLUB, V_ANCHOR, V_TEA, V_THREADZ, V_CLIPPERZ, V_PELICAN, V_BOWL, V_PIER, NVENUE };
struct Venue { const char *status, *tag; int act; float x, z, h; bool ok; };   // act: what she's doing there (home.h's HA_)
static Venue ven[NVENUE] = {{"AT THE ARCADE", "ARCADE", HA_TEXT, 0, 0, 0, false}, {"DANCING AT THE NIGHTOWL", "CLUB", HA_DANCEB, 0, 0, 0, false}, {"AT THE RUSTY ANCHOR", "BAR", HA_DRINK, 0, 0, 0, false}, {"AT THE TEA HOUSE", "TEA", HA_DRINK, 0, 0, 0, false},
    {"SHOPPING", "SHOPS", HA_PRIMP, 0, 0, 0, false}, {"GETTING HER HAIR DONE", "HAIR", HA_PRIMP, 0, 0, 0, false}, {"AT WORK", "WORK", HA_TEXT, 0, 0, 0, false}, {"GETTING NOODLES", "FOOD", HA_DRINK, 0, 0, 0, false}, {"DOWN AT THE PIER", "PIER", HA_YOGA, 0, 0, 0, false}};
struct Shift { float from, to; int8_t v[3]; };   // hours; past 24 is the small hours of the next day
static const Shift DAY[econ::CREW][3] = {
    {{6.5f, 9, {V_PIER, V_PIER, V_TEA}}, {11, 14.5f, {V_BOWL, V_TEA, V_THREADZ}}, {20, 23.5f, {V_PIER, V_ANCHOR, V_BOWL}}},
    {{10.5f, 13, {V_BOWL, V_TEA, V_BOWL}}, {16, 19, {V_ARCADE, V_ARCADE, V_THREADZ}}, {23, 27, {V_CLUB, V_ARCADE, V_ANCHOR}}},
    {{7.5f, 10, {V_BOWL, V_PIER, V_TEA}}, {13.5f, 16, {V_CLIPPERZ, V_PIER, V_THREADZ}}, {19.5f, 25.5f, {V_PELICAN, V_PELICAN, V_PELICAN}}}};   // mostly one of them's in. Now and then it's both, now and then you've got the place to yourself
static float stayT[econ::CREW] = {}; static bool allIn = false;   // she came home with you, or you sent her there: not straight out again (game minutes) / tests: everybody home
static uint32_t mix_(uint32_t a, uint32_t b) { uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA6Bu; h ^= h >> 15; h *= 0x2C1B3C6Du; return h ^ h >> 13; }
static int planned(int i, int d, float hr) {   // which venue at this hour of that day, or -1
    for (int k = 0; k < 3; k++) { const Shift &s = DAY[i][k]; const uint32_t h = mix_(d * 3 + k, i + 11); const float slip = ((int)(h & 63) - 32) / 64.f; if (s.v[0] != V_PELICAN && (h >> 8) % 7 == 0) continue; if (hr >= s.from + slip && hr < s.to + slip) return s.v[(h >> 16) % 3]; }   // the odd day she can't be bothered, or runs half an hour late
    return -1;
}
static void findVenues() {
    static bool done = false; if (done) return; done = true;
    auto put = [&](int v, float x, float z, float h) { for (float r = 0; r < 14; r += 1.5f) for (int k = 0; k < (r > 0 ? 10 : 1); k++) { const float a = k * PI / 5, X = x + cosf(a) * r, Z = z + sinf(a) * r; const int c = world::cellAt(X, Z); if ((c == world::C_WALK || c == world::C_PIER) && walkable(X, Z)) { ven[v].x = X; ven[v].z = Z; ven[v].h = h; ven[v].ok = true; return; } } };
    static const struct { int v; const char *n; } B[] = {{V_ARCADE, "GOLDEN GATE ARCADE"}, {V_CLUB, "NIGHTOWL CLUB"}, {V_ANCHOR, "THE RUSTY ANCHOR"}, {V_TEA, "LANTERN TEA HOUSE"}}; float x, z; for (auto &b : B) if (biz::where(b.n, x, z)) put(b.v, x + 3.4f, z + 1.4f, 0.3f);
    if (biz::shopAt(0, x, z)) put(V_THREADZ, x - 3.2f, z + 1.2f, 0.4f); if (biz::shopAt(1, x, z)) put(V_CLIPPERZ, x + 3.2f, z + 1.2f, -0.3f);
    for (auto &s : town::sites()) if (s.kind == town::PINKPELICAN) put(V_PELICAN, s.x + 6.5f, s.z + s.hd + 2.2f, 0.2f); else if (s.kind == town::LUCKYBOWL) put(V_BOWL, s.x + 4.5f, s.z + s.hd + 2.4f, 0.2f);
    x = 2950; z = 740; city::remap(x, z); float a, b; if (world::nearestCell(x, z, world::C_PIER, 400, a, b)) put(V_PIER, a + 7, b + 3, 0.2f);
}
static int venueOf(int i) {   // where she is right now if she isn't home, with you, or on a job for you
    if (i == me() || i < 0 || i >= econ::CREW || allIn || errands::out(i) || M[i].eta > 0 || M[i].after || stayT[i] > 0) return -1;
    if (M[i].inWorld && !M[i].hang) return -1;
    const float hr = minutes / 60.f; int v = planned(i, day, hr); if (v < 0) v = planned(i, day - 1, hr + 24); if (v < 0) return -1; findVenues(); return ven[v].ok ? v : -1;
}
bool outAt(int i, float &x, float &z) { const int v = venueOf(i); if (v < 0) return false; x = ven[v].x; z = ven[v].z; return true; }
static void hangOff(int i) { Member &m = M[i]; if (!m.hang) return; m.hang = false; m.p.pose = -1; m.p.prop = 0; }
static void pastTime(float dt) {
    static float was = -1; const float now_ = day * 1440.f + minutes; const float gone = was < 0 || now_ < was ? 0 : now_ - was; was = now_; for (auto &s : stayT) s = std::max(0.f, s - gone);
    static float look = 0; const bool check = (look -= dt) <= 0; if (check) look = 0.4f;
    for (int i = 0; i < econ::CREW; i++) {
        Member &m = M[i]; if (i == me()) { hangOff(i); continue; }
        if (m.hang && (!m.inWorld || m.mode != M_WAIT || m.inCar)) hangOff(i);   // you've told her to do something: she's yours again
        if (!check && !m.hang) continue; const int v = venueOf(i);
        if (!m.hang) {   // round the corner from her: put her there
            if (m.inWorld || v < 0 || rob::active() || story::active() || dist(ven[v].x, ven[v].z, P.x, P.z) > 85 || (i == 2 && story::valsOut())) continue;
            int slot = 0; for (int k = 0; k < i; k++) if (k != me() && venueOf(k) == v) slot = 1;   // both here: next to each other
            m.p = Player(); m.p.x = ven[v].x + slot * 2.2f; m.p.z = ven[v].z + slot * 0.5f; m.p.y = world::height(m.p.x, m.p.z); m.p.h = ven[v].h; m.p.health = 100; m.p.idleT = i * 1.7f; m.inWorld = true; m.inCar = m.driving = false; m.downT = 0; m.mode = M_WAIT; m.post = false; m.waitX = m.p.x; m.waitZ = m.p.z; m.hang = true; m.hangV = v; m.hangT = 0; m.waved = false;
            continue;
        }
        const float d = dist(m.p.x, m.p.z, P.x, P.z); if ((v != m.hangV && d > 45) || d > 105) { m.inWorld = false; hangOff(i); continue; }   // moved on
        { float hx, hz; if (P.car < 0 && d < 24 && m.downT <= 0 && P.downT <= 0 && threatAt(P.x, P.z, 15, hx, hz)) { hangOff(i); m.mode = M_FOLLOW; m.calmT = 0; say(m, "SAW THE TROUBLE"); continue; } }   // she's not going to stand there texting
        m.hangT += dt; const bool calm = m.calmT > 2 && m.downT <= 0 && m.p.speed < 0.3f && m.aimT <= 0; const bool hi = d < (P.car >= 0 ? 15 : 7) && !m.waved && calm;
        if (hi) { m.waved = true; m.p.emo = EM_WAVE; m.p.emoT = 0; } if (d > 40) m.waved = false;
        if (d < 9 && calm) m.p.h = wrapAngle(m.p.h + wrapAngle(atan2f(P.x - m.p.x, P.z - m.p.z) - m.p.h) * clampf(3 * dt, 0, 1)); else if (calm) m.p.h = wrapAngle(m.p.h + wrapAngle(ven[m.hangV].h - m.p.h) * clampf(2 * dt, 0, 1));
        const bool busy = calm && m.p.emo < 0 && !(d < 3.2f && P.car < 0); m.p.pose = busy ? homeClip(ven[m.hangV].act) : -1; m.p.poseT = m.hangT; m.p.prop = busy ? home::propOf(ven[m.hangV].act) : 0;
    }
}
static int hangNear(float r) { if (P.car < 0 && P.downT <= 0) for (int i = 0; i < econ::CREW; i++) if (partner(i) && M[i].hang && M[i].downT <= 0 && dist(M[i].p.x, M[i].p.z, P.x, P.z) < r) return i; return -1; }
static void joinIn(int i) { Member &m = M[i]; hangOff(i); m.mode = M_FOLLOW; m.p.h = atan2f(P.x - m.p.x, P.z - m.p.z); nod(m, IC_FOLLOW); say(m, "BUMPED INTO YOU"); }
