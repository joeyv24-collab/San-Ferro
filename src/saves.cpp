// Saving and loading go through the console's own save menu, the one every cartridge game uses (sysdlg.h). This decides what's asked and when:
// pick one, are you sure, saving, saved. If the console won't put it up, or it was put up once and never came down again (it took the game with it),
// the same questions get asked by our own copy of it, which only needs us. Eight places of your own; the autosave's kept apart and never touches yours.
#include "game.h"
#include "hud.h"
#include "audio.h"
#include "world.h"
#include "sysdlg.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <algorithm>

namespace saves {
static bool saving = false, isOpen = false, failed = false, broke = false, wrote = false; static int home_ = 0, focus = -1, result = -2, slot_ = -1, at = 0; static float syT = 0, escT = 0; static double last = 0;
static std::vector<int> rows; static prop::Peek info[prop::SLOTS];
enum { SY_OFF, SY_SETTLE, SY_LABELS, SY_LIST, SY_ASK, SY_BUSY, SY_HUSH, SY_DONE, SY_BYE, SY_LETGO }; static int sy = SY_OFF;
bool system() { return isOpen && !sysdlg::mine(); }
static bool wanted() { return !broke && sysdlg::strikes() < 1 && sysdlg::ready(); }
bool vitas() { return wanted(); } void useVitas(bool yes) { broke = false; sysdlg::strike(yes ? 0 : 9); }
void shut() { isOpen = false; sy = SY_OFF; }
int picked() { return result; }
void open(bool s, int house) {
    saving = s; home_ = house; isOpen = true; failed = wrote = false; result = -2; slot_ = -1; at = 0; syT = escT = 0; last = plat_time(); rows.clear(); uint32_t best = 0; focus = -1;
    for (int i = 0; i < prop::SLOTS; i++) { prop::peek(i, info[i]); if (saving ? i > 0 : info[i].used) rows.push_back(i); if (!saving && info[i].used && info[i].seq > best) { best = info[i].seq; focus = i; } } if (saving) focus = info[prop::mySlot].used ? prop::mySlot : -1;
    sysdlg::ours(!wanted()); sy = SY_SETTLE;
}
// ---------------------------------------------------------------- what's written on each one
static const char *money_(int n) { static char o[4][20]; static int k = 0; char *b = o[k = (k + 1) & 3]; const int a = abs(n); if (a >= 1000000) snprintf(b, 20, "$%d,%03d,%03d", a / 1000000, a / 1000 % 1000, a % 1000); else if (a >= 1000) snprintf(b, 20, "$%d,%03d", a / 1000, a % 1000); else snprintf(b, 20, "$%d", a); return b; }
static void clock12(int h, int m, char *b, int n) { snprintf(b, n, "%d:%02d %s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM"); }
static int lightOf(const prop::Peek &q) { const float h = q.minutes / 60; return h >= 7.5f && h < 17.5f ? 0 : (h >= 17.5f && h < 20.5f) || (h >= 5 && h < 7.5f) ? 1 : 2; }
static const char *proper(const char *s) { static char o[2][64]; static int k = 0; char *b = o[k ^= 1]; int n = 0; bool first = true; for (; s[n] && n < 63; n++) { b[n] = !first && s[n] >= 'A' && s[n] <= 'Z' ? s[n] + 32 : s[n]; first = s[n] == ' ' || s[n] == '-' || s[n] == '('; } b[n] = 0; return b; }   // it's not our menu: it doesn't shout
static void labelFor(int slot, sysdlg::Card &c) {
    const prop::Peek &q = info[slot]; char t[24], b[24]; clock12((int)q.minutes / 60 % 24, (int)q.minutes % 60, t, sizeof t); memset(&c, 0, sizeof c); if (slot) snprintf(c.title, sizeof c.title, "%d. Day %d, %s", slot, q.day + 1, t); else snprintf(c.title, sizeof c.title, "Autosave. Day %d, %s", q.day + 1, t);
    char pc[16] = ""; if (q.pct >= 0) snprintf(pc, sizeof pc, "   %d%% done", q.pct); snprintf(c.sub, sizeof c.sub, "%.18s   %s%s   %s", proper(prop::houses[q.house].name), money_(q.money), pc, proper(crew::name(q.who)));
    snprintf(b, sizeof b, "%s", money_(q.bank)); snprintf(c.detail, sizeof c.detail, "%s\nPlaying %s\n%s in your pocket, %s in the bank%s", proper(prop::houses[q.house].name), proper(crew::name(q.who)), money_(q.money), b, slot ? "" : "\nWritten by itself whenever you get home");
    memcpy(c.when, q.when, sizeof c.when); if (c.when[0] < 2000) plat_clock(c.when); c.photo = std::min(std::max(q.who, 0), 2) * 3 + lightOf(q);
    uint32_t h = 2166136261u; auto mix_ = [&](const void *p, size_t n) { for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 16777619u; }; mix_(c.title, strlen(c.title)); mix_(c.sub, strlen(c.sub)); mix_(c.detail, strlen(c.detail)); mix_(&q.seq, 4); mix_(&c.photo, 4); c.key = h | 1;
}
static bool label(int slot) { sysdlg::Card c; if (info[slot].used) labelFor(slot, c); return sysdlg::label(slot, info[slot].used ? &c : 0); }
// ---------------------------------------------------------------- the asking
static bool list(int f) { int s[prop::SLOTS], n = 0; for (int r : rows) s[n++] = r; sy = SY_LIST; syT = 0; return sysdlg::list(saving, s, n, f); }
static void ourselves(const char *why) {   // the console's let us down. Ours from the start again, unless the job's already done
    plat_log("save menu: doing it ourselves, %s (%s)", why, sysdlg::trouble()); if (getenv("SF_LOG")) printf("SAVES ourselves: %s\n", why); broke = true; sysdlg::ours(true); at = 0; syT = 0; sy = wrote && !failed ? SY_LETGO : SY_SETTLE;
}
bool update(const Input &in) {
    if (!isOpen) return true; const double now = plat_time(); const float dt = plat_fixed_step() ? FIXED : clampf((float)(now - last), 0.001f, 0.05f); last = now; syT += dt; sysdlg::input(in, dt); int q = -1; bool used = false;
    if (!sysdlg::mine()) { escT = (in.held & B_L) && (in.held & B_R) ? escT + dt : 0; if (escT > 1.5f && sy < SY_BUSY) { escT = 0; ourselves("you asked"); sysdlg::strike(9); return false; } }   // nothing on the screen? hold L and R
    if (sy == SY_SETTLE) { if (sysdlg::settled() || syT > 5) { sy = SY_LABELS; syT = 0; } return false; }
    if (sy == SY_LABELS) {
        if (at < prop::SLOTS) { const bool all = sysdlg::mine(); do if (!label(at++)) { ourselves("it wouldn't take a label"); return false; } while (all && at < prop::SLOTS); if (!all) return false; } at = 0;
        if (!sysdlg::mine() && sysdlg::strikes() >= 0) sysdlg::strike(sysdlg::strikes() + 1); if (rows.empty()) { sy = SY_DONE; syT = 0; if (!sysdlg::ask(sysdlg::NOTHING, false, 0)) ourselves("it wouldn't open"); return false; } if (!list(focus)) ourselves("it wouldn't open"); return false;
    }
    const sysdlg::Ev e = sy == SY_LETGO ? sysdlg::WAIT : sysdlg::poll(q, used); if (e == sysdlg::LOST) { ourselves("it went away"); return false; } bool ok = true;
    switch (sy) {
    case SY_LIST: if (e == sysdlg::PICK) { slot_ = q; if (std::find(rows.begin(), rows.end(), q) == rows.end()) { ourselves("it picked something that isn't there"); return false; } used = info[q].used; sy = SY_ASK; syT = 0; ok = sysdlg::ask(saving && used ? sysdlg::OVERWRITE : sysdlg::CONFIRM, saving, q); } else if (e == sysdlg::BACK) { slot_ = -1; sysdlg::finish(); sy = SY_BYE; syT = 0; } break;
    case SY_ASK: if (e == sysdlg::YES) { if (saving) { sy = SY_BUSY; syT = 0; wrote = false; ok = sysdlg::ask(sysdlg::BUSY, true, slot_); } else { result = slot_; sy = SY_DONE; syT = 0; ok = sysdlg::ask(sysdlg::DONE, false, slot_); } } else if (e == sysdlg::NO || e == sysdlg::BACK) ok = list(slot_); break;
    case SY_BUSY: if (!wrote && syT > 0.35f) { wrote = true; failed = !prop::save(home_, slot_); prop::peek(slot_, info[slot_]); if (!failed) label(slot_); if (getenv("SF_LOG")) printf("SAVED slot %d %s\n", slot_, failed ? "FAILED" : "ok"); } if (wrote && syT > 1.0f) { sysdlg::hush(); sy = SY_HUSH; syT = 0; } break;   // once it's had time to say so
    case SY_HUSH: if (e == sysdlg::OVER) { sy = SY_DONE; syT = 0; ok = sysdlg::ask(failed ? sysdlg::TROUBLE : sysdlg::DONE, true, slot_); } else if (syT > 4) { ourselves("the message wouldn't go"); return false; } break;
    case SY_DONE: if (e != sysdlg::WAIT) { sysdlg::finish(); sy = SY_BYE; syT = 0; } break;
    case SY_BYE: if (e == sysdlg::CLOSED) { if (!sysdlg::mine()) sysdlg::strike(-1); sy = SY_LETGO; syT = 0; } else if (syT > 4) { sysdlg::abandon(); if (syT > 6) sy = SY_LETGO; } break;
    case SY_LETGO: if ((syT > 0.1f && !in.held && !in.touches) || syT > 1.5f) { shut(); return true; } break;   // the button that closed it isn't meant for us
    }
    if (!ok) { if (result >= 0 && !saving) { sy = SY_LETGO; syT = 0; plat_log("save menu: loading without a word"); sysdlg::ours(true); } else ourselves("it wouldn't go on"); } return false;
}
void draw() {
    if (!isOpen) return; if (sysdlg::mine() && sy != SY_LIST && !sysdlg::up()) { begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(20, 28, 74)); end2D(); }
    if (!sysdlg::mine() && sy == SY_LABELS && syT > 0.4f) { begin2D(); hud::panel2D(330, 246, 300, 52, 8, rgb(43, 35, 31), 240); const char *t = "GETTING YOUR SAVES..."; text2D(480 - textWidth(t, 2.2f) / 2, 264, t, 2.2f, rgb(255, 255, 255), 255, 0.12f, false); end2D(); } sysdlg::draw();
}
}
