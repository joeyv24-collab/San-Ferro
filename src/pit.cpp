// Fight night at the Moo Palace. Walk to the middle, and everybody in town with a bat gets a go. No guns: they frisk you at the gate, they just don't frisk you well.
// The pot goes up a wave at a time. Between waves the gate's open, and walking out with the money is allowed. It isn't respected, but it's allowed.
#include "web.h"
#include "hud.h"
#include "audio.h"
#include "town.h"
#include "mapicons.h"

namespace pit {
enum { OFF, CALL, FIGHT, REST }; static int st = OFF, wave = 0, best_ = 0, left_ = 0, queued = 0, pot = 0, kills = 0; static float t = 0, spawnT = 0, cheer = 0, askT = 0, bigT = 0, sx = 0, sz = 0, sy = 0; static bool found = false, looked = false, crowned = false; static const char *bigName = "";
static int gr = 0, res_ = 0; static float lhp = -1, lx_ = 0, lz_ = 0;   // the grudge match: 1 the warm-up, 2 her, 3 she's sat down
static const float MIDZ = 3.5f; static float rnd() { return (rand() & 1023) / 1023.f; }
static bool site() { if (!looked) { looked = true; for (auto &s : town::sites()) if (s.kind == town::MOOPALACE) { sx = s.x; sz = s.z; sy = s.y; found = true; } } return found; }
bool on() { return st != OFF; } int best() { return best_; } void setBest(int b) { best_ = b; crowned = b >= 10; st = OFF; pot = 0; } float noise() { return st == OFF ? 0 : clampf(0.55f + cheer * 0.45f, 0, 1); }
bool camera(float &x, float &z, float &h) { if (st == OFF) return false; x = lerpf(P.x, sx, 0.45f); z = lerpf(P.z, sz + 0.5f, 0.45f); h = std::max(h, 33.f); return true; }
static int prize(int w) { static const int A[10] = {150, 250, 400, 600, 900, 1200, 1600, 2100, 2700, 5000}; return w <= 10 ? A[std::max(1, w) - 1] : 5000 + (w - 10) * 750; }
static bool mine(const Ped &p) { return p.post == -77; }
static void tidy() { for (auto &p : peds::list) if (mine(p)) { p.post = -1; if (p.state != PED_DEAD) { p.gang = -1; p.alert = false; p.foe = 0; p.roofY = 0; p.big = 1; p.y = world::height(p.x, p.z); p.state = PED_FLEE; p.stateT = 9; p.fleeX = sx; p.fleeZ = sz; } } }
static void stop() { gr = 0; tidy(); st = OFF; pot = 0; queued = 0; left_ = 0; }
void reset() { gr = res_ = 0; st = OFF; pot = queued = left_ = 0; }
static void lob(int w, int n, const char *say) { const float a = rnd() * 2 * PI; weapons::spawnPickup(sx + cosf(a) * 5, sz + MIDZ + sinf(a) * 4, w, n, 0); if (say) showPopup(say); }
static void begin(int w) {
    wave = w; st = CALL; t = 2.4f; spawnT = 0; queued = std::min(16, 3 + w + w / 2); audio::arena(2); if (weapons::isGun(weapons::inv.cur)) { int b = weapons::W_KATANA; for (int i = weapons::W_KATANA; i < weapons::NW; i++) if (weapons::inv.ammo[i] > 0) { b = i; break; } weapons::inv.ammo[b] = 1; weapons::inv.cur = b; }
}
static Ped *linda() { for (auto &p : peds::list) if (mine(p) && p.look == (int)cast::LINDA) return &p; return 0; }
static void lindaIn() { gr = 2; Ped &p = peds::spawnGang(sx, sz - 3.8f, 3, weapons::W_BAT); p.post = -77; p.alert = true; p.look = cast::LINDA; p.big = 1.34f; p.hp = p.lastHp = 620; p.h = 0; bigName = "LINDA"; bigT = 3; audio::arena(1); shakeCamera(0.4f); }
static void come(bool boss) {   // through one of three gates
    static const float G[3][2] = {{0, -3.8f}, {-13.6f, 3.5f}, {13.6f, 3.5f}}; const int g = rand() % 3; const float x = sx + G[g][0] + (rnd() - 0.5f) * 2, z = sz + G[g][1] + (rnd() - 0.5f) * 2; const int team = (wave + wave / 3) % 4; const float k = rnd(); int kind = wave < 2 ? 0 : k < 0.42f ? 0 : k < 0.80f ? 1 : wave >= 3 ? 2 : 1;
    if (!boss && wave >= 4 && queued % 5 == 2) {   // one of the crowd's brought his own drinks
        const int e = rnd() < 0.5f ? 1 : -1; Ped &p = peds::spawnGang(sx + e * (5.f + rnd() * 9), sz - 8.f, team, weapons::W_MOLOTOV); p.foe = 3; p.roofY = p.y = sy + 2.4f; p.h = 0; p.hp = p.lastHp = 40; p.hurlT = 1.5f + rnd() * 2; p.post = -77; p.alert = true; return; }
    Ped &p = peds::spawnGang(x, z, team, boss || kind == 1 ? weapons::W_BAT : weapons::W_FISTS); p.post = -77; p.alert = true; p.h = atan2f(P.x - x, P.z - z); p.hp = 45 + wave * 5.f; if (kind == 1 && !boss) p.hp += 15; if (kind == 2 && !boss) { p.foe = 2; p.hp = 100 + wave * 5.f; p.punchT = 9; p.shootT = 1; }
    if (boss) { p.big = 1.45f; p.hp = 380 + wave * 34.f; static const char *N[5] = {"BIG BRISKET", "RUMP ROAST", "THE SIRLOIN", "UNCLE TENDERLOIN", "PRIME RIB"}; bigName = N[(wave / 5 - 1) % 5]; bigT = 3; audio::arena(1); shakeCamera(0.4f); } p.lastHp = p.hp;
}
static void payout(int n) { ledger::tag(ledger::OTHER); wallet::earn(n); }
bool update(float dt, const Input &in) {
    if (!site()) return false; if (askT > 0) askT -= dt; if (cheer > 0) cheer = std::max(0.f, cheer - dt * 0.5f); if (bigT > 0) bigT -= dt; const float dx = P.x - sx, dz = P.z - sz;
    if (st == OFF) {
        if (P.car < 0 && !story::active() && story::open(story::U_PIT) && fabsf(dx) < 3 && fabsf(dz - MIDZ) < 3 && playing() && in.pressed & B_TRIANGLE) { if (police::stars() > 0) { if (askT <= 0) showPopup("LOSE THE COPS. THIS IS A FAMILY VENUE"); askT = 3; return true; } pot = 0; kills = 0; begin(1); showPopup("NO GUNS. EVERYTHING ELSE IS A CONVERSATION"); return true; }
        return false;
    }
    if (P.health <= 0 || fabsf(dx) > 70 || fabsf(dz) > 70) { char b[64]; if (pot > 0) { snprintf(b, sizeof b, "THE PALACE KEEPS YOUR $%d. HOUSE RULES", pot); showPopup(b); } stop(); return false; }
    if (gr == 2) { Ped *w = linda(); lhp = w ? clampf((w->hp - 180) / 440.f, 0, 1) : 0; if (w) { lx_ = w->x; lz_ = w->z; } if (!w || w->hp <= 180 || w->state == PED_DEAD) { for (size_t i = 0; i < peds::list.size(); i++) if (w == &peds::list[i]) { peds::list.erase(peds::list.begin() + i); break; } res_ = 1; audio::arena(0); cheer = 1; stop(); return false; } }
    left_ = 0; for (auto &p : peds::list) if (mine(p) && p.state != PED_DEAD) { if (p.sleepy) { p.hp = 0; p.state = PED_DEAD; p.stateT = 12; continue; } p.alert = true; left_++; if (!(p.foe == 3 && p.roofY > 0)) { p.x = clampf(p.x, sx - 14.5f, sx + 14.5f); p.z = clampf(p.z, sz - 4.5f, sz + 11.5f); } }
    if (st == CALL || st == FIGHT) { P.x = clampf(P.x, sx - 14.4f, sx + 14.4f); P.z = clampf(P.z, sz - 4.4f, sz + 11.4f); if (weapons::isGun(weapons::inv.cur)) { weapons::inv.cur = weapons::inv.ammo[weapons::W_KATANA] > 0 ? weapons::W_KATANA : weapons::W_FISTS; if (askT <= 0) { showPopup("NO GUNS IN THE PALACE"); askT = 4; } } }
    if (st == CALL) { if ((t -= dt) <= 0) { st = FIGHT; if (gr == 0 && wave % 5 == 0) come(true); } }
    else if (st == FIGHT) {
        const int cap = std::min(9, 4 + wave / 2); if (queued > 0 && (spawnT -= dt) <= 0 && left_ < cap) { come(false); queued--; spawnT = 0.55f + rnd() * 0.5f; }
        if (queued == 0 && left_ == 0 && gr) { if (gr == 1) { if (wave < 2) begin(wave + 1); else lindaIn(); } return false; }
        if (queued == 0 && left_ == 0) {
            pot += prize(wave); if (wave > best_) best_ = wave; st = REST; t = 11; cheer = 1; audio::arena(0); playerEmote(EM_LAUGH); lob(weapons::PICK_HEALTH, 1, 0);
            if (wave == 10 && !crowned) { crowned = true; if (!web::goldBlade) { web::goldBlade = true; weapons::inv.ammo[weapons::W_KATANA] = 1; showPopup("TEN WAVES! THEY'VE THROWN IN THE GOLD SWORD"); } }
            else if (wave % 2 == 0) { static const struct { int w, n; const char *s; } G[5] = {{weapons::W_MACHETE, 1, "THE CROWD THROWS YOU A MACHETE"}, {weapons::W_GOLF, 1, "THE CROWD THROWS YOU A NINE-IRON"}, {weapons::W_SAW, 1, "SOMEBODY'S THROWN YOU A CHAINSAW. SOMEBODY'S DAD, PROBABLY"}, {weapons::W_MOLOTOV, 4, "THE CROWD THROWS YOU SOMETHING FLAMMABLE"}, {weapons::W_BREAD, 1, "THE CROWD THROWS YOU BREAD. THEY'RE HUNGRY TOO"}}; auto &g = G[(wave / 2 - 1) % 5]; lob(g.w, g.n, g.s); }
        }
    } else {   // REST: the gate's open
        if (dz > 15.5f || fabsf(dx) > 21 || dz < -11) { char b[64]; snprintf(b, sizeof b, "YOU WALKED OUT WITH $%d", pot); showPopup(b); payout(pot); ledger::tag(ledger::OTHER); stop(); return false; }
        if ((t -= dt) <= 0) begin(wave + 1);
    }
    return false;
}
void onKill(float x, float z) { if (st == FIGHT && fabsf(x - sx) < 24 && fabsf(z - sz) < 24) { kills++; cheer = std::min(1.f, cheer + 0.34f); if (kills % 6 == 0) audio::arena(rnd() < 0.5f ? 0 : 1); } }
void grudge() { if (!site()) return; pot = kills = 0; gr = 1; res_ = 0; lhp = -1; begin(1); }
int grudgeResult() { return res_; } float lindaHp() { return res_ == 1 ? 0 : gr == 2 ? lhp : -1; } bool where(float &x, float &z) { if (!site()) return false; x = sx; z = sz + MIDZ; return true; }
const char *prompt() { if (st == OFF && !story::active() && story::open(story::U_PIT) && found && P.car < 0 && fabsf(P.x - sx) < 3 && fabsf(P.z - sz - MIDZ) < 3) { static char b[48]; if (best_) snprintf(b, sizeof b, "TRIANGLE: FIGHT NIGHT. YOUR BEST: ROUND %d", best_); else snprintf(b, sizeof b, "TRIANGLE: FIGHT NIGHT"); return b; } return 0; }
void blips(BlipFn f) { if (site() && st == OFF && story::open(story::U_PIT)) { act::blipName = "FIGHT NIGHT"; f(sx, sz + MIDZ, mk(MK_FUN), mi(MI_SKULL)); } }
void hud() {
    if (st == OFF) return; char b[64], c[64]; const float cx = SCREEN_W / 2; snprintf(b, sizeof b, "WAVE %d", wave); if (gr) snprintf(c, sizeof c, "FOR THE CLUB"); else snprintf(c, sizeof c, "POT $%d", pot); if (gr == 2) snprintf(b, sizeof b, "LINDA"); const float w0 = textWidth(b, 3.2f), w1 = textWidth(c, 2.4f), w = w0 + w1 + 74; hud::slant2D(cx - w / 2 - 3, 9, w + 6, 46, 10, hud::INK, 235); hud::slant2D(cx - w / 2, 12, w0 + 40, 40, 9, rgb(206, 52, 44), 245); hud::slant2D(cx - w / 2 + w0 + 36, 12, w1 + 38, 40, 9, rgb(44, 36, 34), 245); hud::comicText(cx - w / 2 + 18, 19, b, 3.2f, rgb(255, 255, 255), 255, 0.12f, false); text2D(cx - w / 2 + w0 + 54, 23, c, 2.4f, rgb(150, 240, 120), 255, 0.08f, false);
    if (st == FIGHT) { snprintf(b, sizeof b, "%d TO GO", left_ + queued); text2D(cx + w / 2 + 12, 24, b, 2.0f, hud::INK, 255, 0.1f, false); text2D(cx + w / 2 + 10, 22, b, 2.0f, rgb(255, 230, 140), 255, 0.1f, false); }
    if (st == CALL) { const float k = 2.4f - t, s = hud::easeBack(std::min(1.f, k * 3.2f)); snprintf(b, sizeof b, "WAVE %d", wave); const float z = 8.f * s + 0.01f; hud::comicText(cx - textWidth(b, z) / 2, 170 - z * 3.5f, b, z, rgb(255, 90, 110), 255, 0.14f, true); static const char *L[8] = {"MIND THE STRAW", "THEY'VE BROUGHT BATS", "AND A SHIELD, APPARENTLY", "WATCH THE CHEAP SEATS", "SOMEBODY'S LET THE BIG ONE OUT", "THIS IS BEING FILMED", "NO REFUNDS", "MOO"}; const char *l = wave % 5 == 0 ? L[4] : wave <= 4 ? L[wave - 1] : L[5 + wave % 3]; if (k > 0.35f) hud::comicText(cx - textWidth(l, 2.4f) / 2, 216, l, 2.4f, rgb(255, 255, 255), 255, 0.1f, true); }
    if (st == REST) { snprintf(b, sizeof b, "STAY: WAVE %d PAYS $%d", wave + 1, prize(wave + 1)); snprintf(c, sizeof c, "OR WALK OUT THE GATE WITH $%d", pot); hud::comicText(cx - textWidth(b, 2.8f) / 2, 156, b, 2.8f, rgb(255, 230, 90), 255, 0.12f, true); hud::comicText(cx - textWidth(c, 2.1f) / 2, 187, c, 2.1f, rgb(150, 240, 120), 255, 0.1f, true); const float f = clampf(t / 11, 0, 1); rect2D(cx - 122, 212, 244, 10, hud::INK); rect2D(cx - 120, 214, 240 * f, 6, t < 3.5f ? rgb(255, 70, 60) : rgb(255, 230, 90)); }
    if (bigT > 0) { const float k = clampf((3 - bigT) * 4, 0, 1), z = 5.f; hud::comicText(cx - textWidth(bigName, z) / 2 + (1 - k) * 300, 300, bigName, z, rgb(255, 200, 70), (uint8_t)(255 * clampf(bigT * 2, 0, 1)), 0.14f, true); }
    for (auto &p : peds::list) if (mine(p) && p.big > 1.1f && p.state != PED_DEAD) { const float f = gr == 2 ? clampf(lhp, 0, 1) : clampf(p.hp / (380 + wave * 34.f), 0, 1); rect2D(cx - 162, 456, 324, 14, hud::INK); rect2D(cx - 160, 458, 320, 10, rgb(70, 20, 24)); rect2D(cx - 160, 458, 320 * f, 10, rgb(236, 60, 50)); hud::comicText(cx - textWidth(bigName, 2.2f) / 2, 432, bigName, 2.2f, rgb(255, 200, 70), 255, 0.12f, true); }
}
static void fan(MeshBuilder &m, float x, float y, float z, float h, RGB c, float up) { const float s = sinf(h), k = cosf(h); m.obox({x, y + 0.48f, z}, 0.36f, 0.48f, 0.23f, h, c); m.obox({x, y + 1.26f, z}, 0.24f, 0.26f, 0.24f, h, rgb(224, 170, 130)); m.obox({x - s * 0.05f, y + 1.46f, z - k * 0.05f}, 0.27f, 0.12f, 0.27f, h, rgb(60, 44, 50)); for (int e = -1; e <= 1; e += 2) m.obox({x + k * e * 0.44f, y + 0.7f + up * 0.75f, z - s * e * 0.44f}, 0.09f, 0.46f, 0.09f, h, rgb(224, 170, 130)); }
void drawWorld(float tm) {
    if (!site() || !act::visible(sx, sz, 90)) return; MeshBuilder &m = act::mesh(); if (st == OFF) act::ring(sx, sz + MIDZ, 1.7f, rgb(255, 90, 130), 150);
    static const RGB C[6] = {rgb(224, 66, 56), rgb(62, 140, 206), rgb(250, 206, 74), rgb(120, 190, 110), rgb(236, 120, 180), rgb(250, 246, 236)};   // the keen ones, down at the front
    if (st != OFF || (P.x - sx) * (P.x - sx) + (P.z - sz) * (P.z - sz) < 40 * 40) for (int i = 0; i < 18; i++) { const int side = i % 3; const float u = (i / 3 + 0.5f) / 6.f, k = st == OFF ? 0.15f : 0.35f + cheer * 0.65f, hop = fabsf(sinf(tm * (5.5f + i % 4) + i * 1.9f)) * k * 0.55f; float x, z, h; if (side < 2) { x = sx + (side ? 15.75f : -15.75f); z = sz - 4 + u * 15; h = side ? -PI / 2 : PI / 2; } else { x = sx + (i / 3 < 3 ? -1 : 1) * (4.4f + (i / 3 % 3) * 4.6f); z = sz - 5.75f; h = 0; } fan(m, x, sy + 1.25f + hop, z, h, C[(i * 5) % 6], k > 0.3f ? clampf(sinf(tm * 3 + i * 2.4f) * 1.5f + 0.4f, 0, 1) : 0); }
    const float gy = world::height(sx, sz + 14.2f), shut = st == CALL || st == FIGHT ? 1.f : 0.f; static float g = 0; g += (shut - g) * clampf(FRAME * 7, 0, 1); if (g > 0.02f) for (int i = 0; i < 7; i++) m.obox({sx - 3.1f + i * 1.03f, gy - 1.6f + g * 1.9f, sz + 14.6f}, 0.09f, 1.6f, 0.09f, 0, rgb(188, 198, 214)); if (g > 0.02f) m.obox({sx, gy + 0.1f + g * 1.9f, sz + 14.6f}, 3.5f, 0.12f, 0.14f, 0, rgb(246, 190, 52));
}
bool debug(const char *s) { float a; if (!strcmp(s, "pit")) { if (site()) debugTeleport(sx, sz + MIDZ); return true; } if (sscanf(s, "pitwave %f", &a) == 1) { if (site()) { debugTeleport(sx, sz + MIDZ); pot = 0; begin((int)a); } return true; } if (!strcmp(s, "pitclear")) { for (auto &p : peds::list) if (mine(p)) p.hp = 0, p.state = PED_DEAD, p.stateT = 8; queued = 0; return true; } if (!strcmp(s, "pitstat")) { printf("PIT st %d wave %d left %d queued %d pot %d best %d kills %d t %.1f hp %.0f at %.1f %.1f stars %d cash %d\n", st, wave, left_, queued, pot, best_, kills, t, P.health, P.x - sx, P.z - sz, police::stars(), wallet::total()); fflush(stdout); return true; } return false; }
}
