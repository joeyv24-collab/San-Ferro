// Who's in, and what they're up to. Each of them picks something to do, walks over, does it for a while and wanders off to do something else.
// Somebody's always leaving or just got in (crew.cpp knows where they are when they're not here).
struct Doing { const char *clip; float sx, sz; float px, py, pz, h; float lo, hi; int prop; bool seat; };   // where she walks to, where she ends up (sat down, lying on the couch) and which way she faces
static const Doing DO[NHOME] = {
    {"SitPhone", -3.80f, -2.42f, -3.80f, 0.80f, -3.20f, 0.05f, 14, 30, 1, true}, {"SitGame", -2.70f, -2.42f, -2.70f, 0.80f, -3.16f, 0.0f, 16, 34, 2, true}, {"Sleep", -2.70f, -2.42f, -2.55f, 0.72f, -3.22f, PI / 2, 60, 140, 0, false},
    {"Arcade", -3.66f, 2.12f, -3.70f, 0, 2.12f, -PI / 2, 12, 28, 0, false}, {"DanceA", -0.60f, 2.55f, -0.60f, 0, 2.55f, 0.15f, 9, 18, 0, false}, {"DanceB", 1.05f, 2.35f, 1.05f, 0, 2.35f, -0.1f, 9, 18, 0, false},
    {"Drink", 3.45f, 0.55f, 3.45f, 0, 0.55f, -0.9f, 10, 20, 3, false}, {"Pet", 1.93f, -2.62f, 1.93f, 0, -2.70f, PI, 9, 18, 0, false}, {"Write", -0.62f, -3.02f, -0.62f, 0, -3.10f, PI - 0.25f, 10, 20, 5, false},
    {"Yoga", 1.95f, 2.85f, 1.95f, 0, 2.85f, 0.0f, 17, 34, 0, false}, {"Primp", -3.80f, 0.25f, -3.85f, 0, 0.25f, -PI / 2, 10, 16, 0, false}, {"FloorEat", -0.35f, 1.22f, -0.35f, 0.03f, 1.12f, PI, 14, 28, 4, false}, {"Text", 2.95f, -1.35f, 2.95f, 0, -1.35f, -0.55f, 9, 18, 1, false}};
int propOf(int a) { return a >= 0 && a < NHA ? DO[a].prop : 0; }
enum { L_AWAY, L_WALK, L_SETTLE, L_DO, L_RISE, L_LEAVE, L_TALK };
struct Life { int st = L_AWAY, act = HA_TEXT, last = -1, seat = 0; float t = 0, left = 0, k = 0, stuck = 0; std::vector<V3> path; bool told = false; const char *line = 0; float lineT = 9; };
static Life life[econ::CREW]; static float lifeT = 0;
static const float DOORX = 4.05f, DOORZ = 3.05f;
static const char *LINES[econ::CREW][NHOME][2] = {
   {{"I'm looking at apartments. Just looking.", "Nine unread texts. All Nyx."}, {"One more level, then rent.", "The tutorial killed me."}, {0, 0}, {"I put four dollars in this. In my own house.", "I know the pattern now."}, {"Don't look at me.", "Okay, look at me a little."}, {"This one's our song. I decided.", 0},
    {"It's mostly ice.", "We own one mug."}, {"Who's a good girl. It's you.", "She bit me. Lovingly."}, {"Step two is still question marks.", "I moved one sticky note. Big day."}, {"Breathe in. Breathe out. Rent's due.", 0}, {"Does this say 'I have a job'?", 0}, {"It's from Tuesday. It's fine.", "I left you the crusts."}, {"The landlord sent a thumbs up. What does it mean?", 0}},
   {{"im reading the comments. big mistake", "this raccoon has a JOB"}, {"HE WAS LAGGING", "dont talk im in the ZONE"}, {0, 0}, {"im literally the high score", "it ate my dollar so i ate its dollar"}, {"DANCE BREAK. mandatory", "u have to. its the law"}, {"this is my cardio", "the downstairs guy knocked. he's a fan"},
    {"its soup. in a mug. im a genius", 0}, {"kirby said im her favorite", "she runs this place. we just live here"}, {"i drew a guy on the plan. he's helping", 0}, {"i can see my own butt from here", "namaste in bed tmrw"}, {"do i look rich. be honest", 0}, {"found it under the couch!!", "floor pizza is still pizza"}, {"im texting u. from here", "sent u 40 raccoons"}},
   {{"A man on here wants my feet insured.", 0}, {"I press all of them. It works.", 0}, {0, 0}, {"I dated a man like this machine.", "It takes quarters. I respect that."}, {"I'm off the clock. This one's free.", "Heels off, brain off."}, {"Watch the hips. That's the rent.", 0},
    {"Coffee. It's evening for me.", "Don't talk to me till the bottom of the mug."}, {"She doesn't tip. I let it go.", 0}, {"Your plan has a typo. It says 'plan'.", 0}, {"You try eight hours in those boots.", "Something in my back just said hello."}, {"Ten more minutes. That means forty.", 0}, {"This is breakfast. Don't start.", 0}, {"Richie wants me in early. Richie can want.", 0}}};
static float seatLift(int i) { static const float L[3] = {-0.74f, -0.675f, -0.80f}; return L[i % 3]; }   // how high each of them sits by herself: the couch makes up the rest
static bool couchTaken(int not_, int a, int seat) { for (int k = 0; k < econ::CREW; k++) if (k != not_ && life[k].st != L_AWAY && life[k].st != L_LEAVE) { const int b = life[k].act; if (b == HA_NAP || (a == HA_NAP && b <= HA_NAP) || (b <= HA_GAME && life[k].seat == seat)) return true; } return false; }
static bool room_(int a) { return !(theme == T_WAREHOUSE && a == HA_ARCADE); }
static bool freeSpot(int i, int a) {
    if (!room_(a)) return false; if (a <= HA_NAP) { if (a == HA_NAP) return !couchTaken(i, a, 0); return !couchTaken(i, a, 0) || !couchTaken(i, a, 1); }
    for (int k = 0; k < econ::CREW; k++) if (k != i && life[k].st != L_AWAY && life[k].act == a) return false; const float dx = me.x - DO[a].sx, dz = me.z - DO[a].sz; return dx * dx + dz * dz > 0.9f * 0.9f;
}
static void choose(int i) {   // what'll she do next? Depends who she is and what time it is
    Life &l = life[i]; const float h = minutes / 60.f; const bool asleep = i == 0 ? h < 6 : i == 1 ? h > 2.5f && h < 10 : (h > 1.4f && h < 7) || (h > 10 && h < 12.5f); int best = HA_TEXT; float bs = -1;
    static const float LIKES[econ::CREW][NHOME] = {{1.0f, 0.5f, 0, 0.6f, 0.5f, 0.3f, 1.0f, 1.5f, 1.6f, 0.6f, 0.4f, 0.8f, 0.7f}, {1.0f, 1.7f, 0, 1.5f, 1.2f, 1.0f, 0.4f, 0.9f, 0.4f, 0.4f, 0.5f, 1.3f, 0.6f}, {0.8f, 0.3f, 0, 0.4f, 0.8f, 1.2f, 1.2f, 0.5f, 0.3f, 1.5f, 1.5f, 0.5f, 0.8f}};
    for (int a = 0; a < NHOME; a++) { if (a == l.last || !freeSpot(i, a)) continue; float s = a == HA_NAP ? asleep ? 9.f : 0.f : LIKES[i][a] * (0.25f + act::rnd()); if ((a == HA_DANCEA || a == HA_DANCEB) && h > 1 && h < 9) s *= 0.15f; if (a == HA_DRINK && h > 6 && h < 11) s *= 2; if (s > bs && s > 0) { bs = s; best = a; } }
    l.last = l.act = best; l.told = false; if (best <= HA_GAME) l.seat = couchTaken(i, best, best == HA_GAME ? 1 : 0) ? best == HA_GAME ? 0 : 1 : best == HA_GAME ? 1 : 0; l.left = DO[best].lo + act::rnd() * (DO[best].hi - DO[best].lo);
}
static V3 standAt(const Life &l) { const Doing &d = DO[l.act]; return {l.act <= HA_GAME ? l.seat ? -2.55f : -3.80f : d.sx, 0, d.sz}; }
static V3 poseAt(int i, const Life &l) { const Doing &d = DO[l.act]; return {l.act <= HA_GAME ? l.seat ? -2.55f : -3.80f : d.px, d.seat ? d.py + seatLift(i) : d.py, d.pz}; }
// a way across the room that doesn't go through the coffee table
static void route(Life &l, float x0, float z0, float x1, float z1) {
    enum { W = 40, H = 32 }; static int16_t from[W * H]; memset(from, -1, sizeof from); auto X = [](int c) { return -5 + (c % W + 0.5f) * 0.25f; }; auto Z = [](int c) { return -4 + (c / W + 0.5f) * 0.25f; }; auto C = [](float x, float z) { return std::max(0, std::min(H - 1, (int)((z + 4) / 0.25f))) * W + std::max(0, std::min(W - 1, (int)((x + 5) / 0.25f))); };
    auto near_ = [&](int c) { if (!blocked(X(c), Z(c))) return c; int b = c; float bd = 1e9f; for (int q = 0; q < W * H; q++) if (!blocked(X(q), Z(q))) { const float dx = X(q) - X(c), dz = Z(q) - Z(c), d = dx * dx + dz * dz; if (d < bd) { bd = d; b = q; } } return b; };
    const int s = near_(C(x0, z0)), e = near_(C(x1, z1)); static std::vector<int> q; q.clear(); q.push_back(e); from[e] = (int16_t)e; for (size_t k = 0; k < q.size() && from[s] < 0; k++) { const int c = q[k], cx = c % W, cz = c / W; static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DZ[8] = {0, 0, 1, -1, 1, -1, 1, -1}; for (int d = 0; d < 8; d++) { const int nx = cx + DX[d], nz = cz + DZ[d], n = nz * W + nx; if (nx < 0 || nz < 0 || nx >= W || nz >= H || from[n] >= 0 || blocked(X(n), Z(n))) continue; if (d > 3 && (blocked(X(cz * W + nx), Z(cz * W + nx)) || blocked(X(nz * W + cx), Z(nz * W + cx)))) continue; from[n] = (int16_t)c; q.push_back(n); } }
    l.path.clear(); if (from[s] < 0) { l.path.push_back({x1, 0, z1}); return; } std::vector<V3> raw; for (int c = s; c != e; c = from[c]) raw.push_back({X(c), 0, Z(c)}); raw.push_back({x1, 0, z1});
    auto clear_ = [](const V3 &a, const V3 &b) { const int n = 1 + (int)(hypotf(b.x - a.x, b.z - a.z) / 0.12f); for (int i = 1; i < n; i++) if (blocked(a.x + (b.x - a.x) * i / n, a.z + (b.z - a.z) * i / n)) return false; return true; };
    V3 at = {x0, 0, z0}; for (size_t i = 0; i < raw.size();) { size_t j = i; for (size_t k = raw.size(); k-- > i;) if (clear_(at, raw[k])) { j = k; break; } l.path.push_back(raw[j]); at = raw[j]; i = j + 1; }
}
static void goDo(int i) { Life &l = life[i]; choose(i); const V3 s = standAt(l); route(l, crewP[i].x, crewP[i].z, s.x, s.z); l.st = L_WALK; l.t = 0; }
static void inPlace(int i) {   // she was already at it when you walked in
    Life &l = life[i]; choose(i); const V3 p = poseAt(i, l); Player &c = crewP[i]; c.x = p.x; c.y = p.y; c.z = p.z; c.h = DO[l.act].h; c.speed = 0; l.st = L_DO; l.t = act::rnd() * 3; l.left *= 0.4f + 0.6f * act::rnd(); l.lineT = 9;
}
static void setLives(int cameWithYou) {
    for (int i = 0; i < econ::CREW; i++) { life[i] = Life(); crewP[i] = Player(); crewP[i].idleT = i * 1.7f; }
    for (int i = 0; i < econ::CREW; i++) if (i != econ::who && crew::atHome(i)) { if (cameWithYou >> i & 1) { crewP[i].x = DOORX - 0.35f * (i & 1); crewP[i].z = DOORZ + 0.3f; crewP[i].h = -PI / 2; goDo(i); life[i].t = -0.35f * (i + 1); } else inPlace(i); }
}
static bool walkOn(int i, float dt, float pace) {   // along the path; true when she's there
    Life &l = life[i]; Player &c = crewP[i]; if (l.path.empty()) { c.speed = approach(c.speed, 0, 14 * dt); return true; } const V3 g = l.path[0]; const float dx = g.x - c.x, dz = g.z - c.z, d = sqrtf(dx * dx + dz * dz); if (d < (l.path.size() > 1 ? 0.22f : 0.06f)) { l.path.erase(l.path.begin()); return false; }
    const float turn = wrapAngle(atan2f(dx, dz) - c.h); c.h = wrapAngle(c.h + turn * clampf(9 * dt, 0, 1)); c.speed = approach(c.speed, fabsf(turn) > 1.2f ? 0.5f : l.path.size() == 1 ? clampf(d * 4, 0.5f, pace) : pace, 8 * dt); const float s = std::min(d, c.speed * dt); float nx = c.x + dx / d * s, nz = c.z + dz / d * s;
    const float mx = nx - me.x, mz = nz - me.z, md = sqrtf(mx * mx + mz * mz); if (md < 0.55f && md > 0.01f) { const float px = -mz / md, pz = mx / md, w = 1.6f * dt; nx += mx / md * w * 0.6f + px * w; nz += mz / md * w * 0.6f + pz * w; }   // round you
    c.x = nx; c.z = nz; l.stuck += dt; if (l.stuck > 12) { if (getenv("SF_LOG")) printf("STUCK %d act %d at %.2f %.2f\n", i, l.act, c.x, c.z); c.x = l.path.back().x; c.z = l.path.back().z; l.path.clear(); l.stuck = 0; } return false;
}
static void say(int i, const char *s) { life[i].line = s; life[i].lineT = 0; }
static void lives(float dt) {
    lifeT += dt;
    for (int i = 0; i < econ::CREW; i++) {
        Life &l = life[i]; Player &c = crewP[i]; c.idleT += dt; l.lineT += dt; c.pose = -1; c.prop = 0; if (i == econ::who) { l.st = L_AWAY; continue; }
        const bool in = crew::atHome(i); const Doing &d = DO[l.act]; const float dx = me.x - c.x, dz = me.z - c.z, md = sqrtf(dx * dx + dz * dz); l.t += dt;
        if (in && l.st == L_AWAY) { c = Player(); c.idleT = i * 1.7f; c.x = DOORX + 0.35f; c.z = DOORZ; c.h = -PI / 2; goDo(i); l.stuck = 0; audio::door(false, P.x, P.z); static const char *HI[3][2] = {{"I'm home. Did we get robbed or is it always like this?", "Hi. I got milk. I drank the milk."}, {"IM BACK did u miss me", "honey im hoooome"}, {"I'm back. Nobody talk for ten minutes.", "What a night. What day is it?"}}; say(i, HI[i][rand() & 1]); continue; }
        if (!in && l.st != L_AWAY && l.st != L_LEAVE) { if (l.st == L_DO || l.st == L_SETTLE || l.st == L_RISE) { const V3 s = standAt(l); c.x = s.x; c.z = s.z; c.y = 0; } route(l, c.x, c.z, DOORX, DOORZ); l.st = L_LEAVE; l.t = l.stuck = 0; static const char *BYE[3][2] = {{"Heading out. Don't burn it down.", "I'm going for a walk. A legal one."}, {"ok bye dont be weird", "going OUT. dont wait up"}, {"I'm late. I'm always late. It works.", "Lock the door behind me. All three."}}; say(i, BYE[i][rand() & 1]); }
        auto look = [&]() { const float off = wrapAngle(atan2f(dx, dz) - c.h), w = l.act == HA_NAP && l.st != L_WALK ? 0 : md < 2.6f && fabsf(off) < 1.9f ? 0.9f : 0; if (w > 0) { c.look = clampf(off, -1.1f, 1.1f); c.nod = 0; } c.lookW = approach(c.lookW, w, 4 * dt); }; look();
        switch (l.st) {
        case L_AWAY: break;
        case L_WALK: if (l.t < 0) break; if (walkOn(i, dt, 1.9f)) { l.stuck = 0; const float t = wrapAngle(d.h - c.h); c.h = wrapAngle(c.h + t * clampf(9 * dt, 0, 1)); if (fabsf(t) < 0.12f) { l.st = L_SETTLE; l.t = 0; } } break;
        case L_SETTLE: case L_RISE: { const float k = clampf(l.t / 0.42f, 0, 1), e = smooth(l.st == L_SETTLE ? k : 1 - k); const V3 a = standAt(l), b = poseAt(i, l); c.x = lerpf(a.x, b.x, e); c.y = lerpf(0, b.y, e) + (fabsf(b.y) > 0.3f ? sinf(e * PI) * 0.12f : 0); c.z = lerpf(a.z, b.z, e); c.h = l.act == HA_NAP ? wrapAngle(d.h * e) : d.h; c.speed = 0;
            if (l.st == L_SETTLE) { c.pose = homeClip(l.act); c.poseT = l.t; c.prop = d.prop; if (k >= 1) { l.st = L_DO; l.t = 0.42f; } } else if (k >= 1) { c.y = 0; goDo(i); } break; }
        case L_DO: c.pose = homeClip(l.act); c.poseT = l.t; c.prop = d.prop; { const V3 b = poseAt(i, l); c.x = b.x; c.y = b.y; c.z = b.z; c.h = d.h; }
            if (md < 1.9f && !l.told && l.act != HA_NAP) { l.told = true; const char *const *o = LINES[i][l.act]; if (const char *s = o[o[1] ? rand() & 1 : 0]) say(i, s); }
            if (l.t > l.left && !(md < 1.7f)) { l.st = L_RISE; l.t = 0; } break;   // not while you're stood there talking to her
        case L_TALK: { const float t = wrapAngle(atan2f(dx, dz) - c.h); c.h = wrapAngle(c.h + t * clampf(7 * dt, 0, 1)); c.speed = 0; if (l.t > 2.2f || md > 2.4f) goDo(i); break; }
        case L_LEAVE: if (walkOn(i, dt, 2.1f) || l.t > 9) { l.st = L_AWAY; audio::door(true, P.x, P.z); } break;
        }
    }
}
static bool shown(int i) { return i != econ::who && life[i].st != L_AWAY; }
// a mat, notes in the air, a Z or three, and what she's got to say
static bool project(const M4 &vp, V3 p, float &x, float &y) { const float w = vp.m[3] * p.x + vp.m[7] * p.y + vp.m[11] * p.z + vp.m[15]; if (w < 0.1f) return false; x = (0.5f + 0.5f * (vp.m[0] * p.x + vp.m[4] * p.y + vp.m[8] * p.z + vp.m[12]) / w) * SCREEN_W; y = (0.5f - 0.5f * (vp.m[1] * p.x + vp.m[5] * p.y + vp.m[9] * p.z + vp.m[13]) / w) * SCREEN_H; return true; }
static void mats() { static MeshBuilder m; m.clear(); for (int i = 0; i < econ::CREW; i++) if (shown(i) && life[i].act == HA_YOGA && life[i].st >= L_SETTLE && life[i].st <= L_RISE) { const Doing &d = DO[HA_YOGA]; const float k = life[i].st == L_SETTLE ? clampf(life[i].t / 0.42f, 0, 1) : life[i].st == L_RISE ? 1 - clampf(life[i].t / 0.42f, 0, 1) : 1; m.box(d.px - 1.0f * k, 0.004f, d.pz - 0.42f, d.px + 1.0f * k, 0.03f, d.pz + 0.42f, rgb(120, 196, 180)); m.box(d.px - 0.94f * k, 0.03f, d.pz - 0.36f, d.px + 0.94f * k, 0.034f, d.pz + 0.36f, rgb(150, 216, 200)); } if (!m.v.empty()) drawArrays(m.v.data(), (int)m.v.size()); }
static void note(float x, float y, float s, RGB c, uint8_t a) { circle2D(x, y, 5.4f * s, hud::INK, a, 12); rect2D(x + 1.6f * s, y - 17 * s, 5 * s, 17 * s, hud::INK, a); rect2D(x + 1.6f * s, y - 17 * s, 11 * s, 6 * s, hud::INK, a); circle2D(x, y, 3.6f * s, c, a, 12); rect2D(x + 2.8f * s, y - 15.6f * s, 2.4f * s, 15 * s, c, a); rect2D(x + 2.8f * s, y - 15.6f * s, 8.4f * s, 3 * s, c, a); }
static void overHeads(const M4 &vp) {
    float x, y; for (int i = 0; i < econ::CREW; i++) if (shown(i)) {
        const Life &l = life[i]; const Player &c = crewP[i]; const bool doing = l.st == L_DO; if (doing && l.act == HA_NAP && project(vp, {c.x - 0.95f, 1.35f, c.z}, x, y)) for (int k = 0; k < 3; k++) { const float t = fmodf(l.t * 0.42f + k / 3.f, 1), s = 1.5f + 1.7f * t; const uint8_t a = (uint8_t)(255 * std::min(1.f, 4 * t) * clampf((1 - t) * 3, 0, 1)); text2D(x + 8 + t * 26 + 5 * sinf(t * 9 + k), y - t * 54, "Z", s, rgb(214, 226, 255), a, 0.12f); }
        if (doing && (l.act == HA_DANCEA || l.act == HA_DANCEB) && project(vp, {c.x, 2.0f, c.z}, x, y)) for (int k = 0; k < 2; k++) { const float t = fmodf(l.t * 0.55f + k * 0.5f, 1); note(x + (k ? 34 : -40) + 8 * sinf(t * 8), y + 6 - t * 46, 0.9f + 0.2f * sinf(t * 12), k ? rgb(255, 130, 190) : rgb(120, 220, 230), (uint8_t)(255 * std::min(1.f, 5 * t) * clampf((1 - t) * 3, 0, 1))); }
    }
    for (int i = 0; i < econ::CREW; i++) if (shown(i) && life[i].line && life[i].lineT < 3.6f) {
        const Life &l = life[i]; const Player &c = crewP[i]; if (!project(vp, {c.x, (c.y > 0.3f ? 1.7f : l.act == HA_PIZZA && l.st == L_DO ? 1.45f : 2.15f), c.z}, x, y)) continue; const float in = hud::easeBack(clampf(l.lineT / 0.18f, 0, 1)), out = clampf((3.6f - l.lineT) / 0.25f, 0, 1); const uint8_t a = (uint8_t)(255 * out);
        char row[3][72]; const float s = 2.0f; const int n = chatWrap(l.line, s, 250, row, 3); float w = 0; for (int k = 0; k < n; k++) w = std::max(w, chatWidth(row[k], s)); const float W = w + 28, H = 14 + 20 * n, X = clampf(x - W / 2, 10, SCREEN_W - W - 10), Y = clampf(y - H - 14 + (1 - in) * 14, 62, SCREEN_H - 130); const RGB pc = rgb(255, 250, 238);
        hud::quad2D(x - 9, Y + H - 1, x + 9, Y + H - 1, x + 1, Y + H + 14, x - 1, Y + H + 14, hud::INK, a); rect2D(X - 3, Y - 3, W + 6, H + 6, hud::INK, a); rect2D(X, Y, W, H, pc, a); rect2D(X, Y, 5, H, crew::color(i), a); hud::quad2D(x - 5, Y + H - 1, x + 5, Y + H - 1, x + 1, Y + H + 8, x - 1, Y + H + 8, pc, a); for (int k = 0; k < n; k++) chat2D(X + 15, Y + 7 + k * 20, row[k], s, hud::INK, a);
    }
}
