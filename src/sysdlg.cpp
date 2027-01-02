// The console's own save menu. The SDK's headers don't have it, but the system does: these are its structures and its calls, as the games use them.
#include "sysdlg.h"
#include "hud.h"
#include "audio.h"
#include <algorithm>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
namespace sysdlg { static bool own_ = false; static char said_[48] = ""; static void said(const char *what, int r) { snprintf(said_, sizeof said_, "%s 0x%08X", what, (unsigned)r); } const char *trouble() { return said_; } }
#ifdef __vita__
#include <psp2/sysmodule.h>
#include <psp2/system_param.h>
#include <psp2/apputil.h>
#include <psp2/common_dialog.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
extern "C" {
struct SdFixed { SceAppUtilSaveDataSlot slot; char pad[32]; };
struct SdList { const SceAppUtilSaveDataSlot *slots; SceUInt32 n; int focusPos; SceUInt32 focusId; const char *title; int style; char pad[28]; };
struct SdUser { int buttons; const char *msg; SceAppUtilSaveDataSlot slot; char pad[32]; };
struct SdSystem { int type, value; SceAppUtilSaveDataSlot slot; char pad[32]; };
struct SdError { int code; SceAppUtilSaveDataSlot slot; char pad[32]; };
struct SdBar { int type; SdSystem sys; const char *msg; SceAppUtilSaveDataSlot slot; char pad[32]; };
struct SdConf { void *mount, *sub; char pad[32]; };
struct SdParam { SceUInt32 sdk; SceCommonDialogParam common; int mode, disp; SdFixed *fixed; SdList *list; SdUser *user; SdSystem *sys; SdError *err; SdBar *bar; SdConf *conf; int flag; void *data; char pad[32]; };
struct SdInfo { SceUInt32 exists; SceAppUtilSaveDataSlotParam *slot; char pad[32]; };
struct SdResult { int mode, result, button, slot; SdInfo *info; void *data; char pad[32]; };
struct SdFinish { int flag; char pad[36]; };
int sceSaveDataDialogInit(const SdParam *p); int sceSaveDataDialogContinue(const SdParam *p); int sceSaveDataDialogFinish(const SdFinish *p); int sceSaveDataDialogGetResult(SdResult *r);
int sceSaveDataDialogGetStatus(void); int sceSaveDataDialogGetSubStatus(void); int sceSaveDataDialogSubClose(void); int sceSaveDataDialogTerm(void); int sceSaveDataDialogAbort(void);
}
static_assert(sizeof(void *) != 4 || (sizeof(SdList) == 52 && sizeof(SdSystem) == 56 && sizeof(SdParam) == 4 + 76 + 8 + 28 + 8 + 32 && sizeof(SdResult) == 56 && sizeof(SdInfo) == 40), "the system's own idea of these");
namespace sysdlg { namespace con {   // the console's own
enum { M_LIST = 2, M_SYS = 4, M_ERR = 5 }; enum { D_SAVE = 1, D_LOAD = 2 }; enum { S_NODATA = 1, S_CONFIRM, S_OVERWRITE, S_NOSPACE, S_PROGRESS, S_FINISHED };
static int state = 0; static bool on = false, waiting = false, closing = false, quiet = false, live = false; static int polls = 0;   // state: 0 not asked yet, 1 yes, -1 no. live: this question's been seen on the screen, so an answer is to it and not to the one before
static SdParam prm; static SdList lst; static SdSystem sys; static SdError err; static SceAppUtilSaveDataSlot slots_[9]; static SceAppUtilSaveDataSlotEmptyParam blank;
static void wide(SceWChar16 *o, int n, const char *s) { int i = 0; for (; s[i] && i < n - 1; i++) o[i] = (unsigned char)s[i]; for (; i < n; i++) o[i] = 0; }
static bool named = false;   // which way of saying "this game's own saves" it likes: nothing at all, as most games put it, or by name
static SceAppUtilSaveDataMountPoint *mount() { static SceAppUtilSaveDataMountPoint m; if (!named) return 0; memset(&m, 0, sizeof m); memcpy(m.data, "savedata0:", 11); return &m; }
bool ready() {
    if (state) return state > 0; sceSysmoduleLoadModule(SCE_SYSMODULE_APPUTIL); SceAppUtilInitParam ip; SceAppUtilBootParam bp; memset(&ip, 0, sizeof ip); memset(&bp, 0, sizeof bp); const int a = sceAppUtilInit(&ip, &bp);
    // It has to be told the language and which button says yes. The header's own "not set" is turned down, and that was that: no menu, ever. So ask the console what it's set to and hand that over
    int lang = SCE_SYSTEM_PARAM_LANG_ENGLISH_US, yes = SCE_SYSTEM_PARAM_ENTER_BUTTON_CROSS; const int l = sceAppUtilSystemParamGetInt((SceSystemParamId)SCE_SYSTEM_PARAM_ID_LANG, &lang), e = sceAppUtilSystemParamGetInt((SceSystemParamId)SCE_SYSTEM_PARAM_ID_ENTER_BUTTON, &yes); if (l < 0 || lang < 0 || lang > 19) lang = SCE_SYSTEM_PARAM_LANG_ENGLISH_US; if (e < 0 || yes < 0 || yes > 1) yes = SCE_SYSTEM_PARAM_ENTER_BUTTON_CROSS;
    int b = -1; for (int go = 0; go < 4 && b < 0; go++) { SceCommonDialogConfigParam c; sceCommonDialogConfigParamInit(&c); c.language = (SceSystemParamLang)(go == 1 || go == 2 ? SCE_SYSTEM_PARAM_LANG_ENGLISH_US : lang); c.enterButtonAssign = (SceSystemParamEnterButtonAssign)(go == 1 || go == 2 ? SCE_SYSTEM_PARAM_ENTER_BUTTON_CROSS : yes); if (go >= 2) c.sdkVersion = 0; b = sceCommonDialogSetConfigParam(&c); plat_log("save menu: set up, go %d: 0x%08x", go, (unsigned)b); }
    plat_log("save menu: app util 0x%08x, language 0x%08x %d, yes 0x%08x %d", (unsigned)a, (unsigned)l, lang, (unsigned)e, yes); if (b < 0) said("setup", b); state = 1; return true;   // even then it's worth a try: the opening of it will say
}
bool up() { return on; }
bool label(int slot, const Card *c) {
    static SceAppUtilSaveDataSlotParam p, was; memset(&was, 0, sizeof was); static const unsigned NONE_ = 0x80100641u; int g = sceAppUtilSaveDataSlotGetParam(slot, &was, mount());
    if (g < 0 && (unsigned)g != NONE_) { named = !named; memset(&was, 0, sizeof was); const int g2 = sceAppUtilSaveDataSlotGetParam(slot, &was, mount()); if (g2 >= 0 || (unsigned)g2 == NONE_) g = g2; else named = !named; } const bool there = g >= 0;
    if (!c) { if (!there) return true; const int r = sceAppUtilSaveDataSlotDelete(slot, mount()); plat_log("save menu: slot %d taken away 0x%08x", slot, (unsigned)r); return r >= 0; }
    if (there && was.userParam == (int)c->key) return true;   // it says that already
    memset(&p, 0, sizeof p); wide(p.title, 32, c->title); wide(p.subTitle, 64, c->sub); wide(p.detail, 256, c->detail); snprintf(p.iconPath, sizeof p.iconPath, "app0:assets/slot/%d.png", c->photo); p.userParam = (int)c->key; p.sizeKB = 64;
    p.modifiedTime.year = c->when[0]; p.modifiedTime.month = c->when[1]; p.modifiedTime.day = c->when[2]; p.modifiedTime.hour = c->when[3]; p.modifiedTime.minute = c->when[4];
    auto put = [&] { return there ? sceAppUtilSaveDataSlotSetParam(slot, &p, mount()) : sceAppUtilSaveDataSlotCreate(slot, &p, mount()); }; int r = put(); if (r < 0) { plat_log("save menu: slot %d won't have the picture, 0x%08x", slot, (unsigned)r); memset(p.iconPath, 0, sizeof p.iconPath); r = put(); } if (r < 0) { char b[24]; snprintf(b, sizeof b, "label %d", slot); said(b, r); } plat_log("save menu: slot %d %s 0x%08x (it was 0x%08x)", slot, there ? "rewritten" : "made", (unsigned)r, (unsigned)g); return r >= 0;
}
static void base(int mode, bool saving) { memset(&prm, 0, sizeof prm); _sceCommonDialogSetMagicNumber(&prm.common); prm.sdk = PSP2_SDK_VERSION; prm.mode = mode; prm.disp = saving ? D_SAVE : D_LOAD; }
static bool go(const char *what) { const int r = on ? sceSaveDataDialogContinue(&prm) : sceSaveDataDialogInit(&prm); plat_log("save menu: %s %s 0x%08x", on ? "then" : "open", what, (unsigned)r); if (r < 0) { said(what, r); return false; } on = waiting = true; closing = quiet = live = false; polls = 0; return true; }
bool list(bool saving, const int *s, int n, int focus) {
    base(M_LIST, saving); memset(slots_, 0, sizeof slots_); memset(&blank, 0, sizeof blank); memset(&lst, 0, sizeof lst); if (n > 9) n = 9;
    for (int i = 0; i < n; i++) { slots_[i].id = s[i]; if (saving) slots_[i].emptyParam = &blank; }   // an empty place is only worth showing if you could put something in it
    lst.slots = slots_; lst.n = n; lst.focusPos = focus >= 0 ? 8 : 0; lst.focusId = focus >= 0 ? focus : 0; prm.list = &lst; return go("list");
}
bool ask(Ask what, bool saving, int slot) {
    static const int T[6] = {S_CONFIRM, S_OVERWRITE, S_PROGRESS, S_FINISHED, 0, S_NODATA}; SceAppUtilSaveDataSlot q; memset(&q, 0, sizeof q); q.id = slot; memset(&blank, 0, sizeof blank); q.emptyParam = &blank;
    if (what == TROUBLE) { base(M_ERR, saving); memset(&err, 0, sizeof err); err.code = (int)0x80010000 | 28; err.slot = q; prm.err = &err; } else { base(M_SYS, saving); memset(&sys, 0, sizeof sys); sys.type = T[what]; sys.slot = q; prm.sys = &sys; }
    if (!go("ask")) return false; quiet = what == BUSY; return true;
}
void hush() { const int r = sceSaveDataDialogSubClose(); if (r < 0) plat_log("save menu: sub close 0x%08x", (unsigned)r); }
Ev poll(int &slot, bool &used) {
    if (!on) return LOST; const int st = sceSaveDataDialogGetStatus(); polls++;
    if (closing) { if (st == SCE_COMMON_DIALOG_STATUS_RUNNING && polls < 240) return WAIT; const int r = sceSaveDataDialogTerm(); plat_log("save menu: closed 0x%08x", (unsigned)r); on = false; return CLOSED; }
    if (st == SCE_COMMON_DIALOG_STATUS_NONE && !live && polls < 90) return WAIT;   // on its way
    if (st != SCE_COMMON_DIALOG_STATUS_RUNNING) { plat_log("save menu: gone by itself, status %d", st); said("it left", st); if (st == SCE_COMMON_DIALOG_STATUS_FINISHED) sceSaveDataDialogTerm(); on = false; return LOST; }
    const int sub = sceSaveDataDialogGetSubStatus(); if (sub == SCE_COMMON_DIALOG_STATUS_RUNNING) live = true; if (!waiting || sub != SCE_COMMON_DIALOG_STATUS_FINISHED || (!live && polls < 20)) return WAIT;
    static SceAppUtilSaveDataSlotParam p; SdInfo in; SdResult q; memset(&p, 0, sizeof p); memset(&in, 0, sizeof in); memset(&q, 0, sizeof q); in.slot = &p; q.info = &in; const int r = sceSaveDataDialogGetResult(&q); waiting = false;
    plat_log("save menu: answer 0x%08x mode %d result %d button %d slot %d there %u", (unsigned)r, q.mode, q.result, q.button, q.slot, (unsigned)in.exists); if (r < 0) { said("answer", r); return LOST; }
    if (quiet) return OVER; if (q.result != 0) return BACK; if (q.mode == M_LIST) { slot = q.slot; used = in.exists != 0; return PICK; } return q.button == 2 ? NO : YES;
}
void finish() { SdFinish f; memset(&f, 0, sizeof f); const int r = sceSaveDataDialogFinish(&f); plat_log("save menu: finish 0x%08x", (unsigned)r); closing = true; polls = 0; if (r < 0) sceSaveDataDialogAbort(); }
void abandon() { if (!on) return; const int r = sceSaveDataDialogAbort(); plat_log("save menu: abandoned 0x%08x", (unsigned)r); waiting = false; closing = true; polls = 0; }
static const char *NOTE = "ux0:data/SanFerro/savemenu2.txt";
static int note = -99;
int strikes() { if (note != -99) return note; char b[4] = {0}; const SceUID f = sceIoOpen(NOTE, SCE_O_RDONLY, 0); if (f < 0) return note = 0; sceIoRead(f, b, 3); sceIoClose(f); return note = atoi(b); }
void strike(int n) { note = n; sceIoMkdir("ux0:data/SanFerro", 0777); const SceUID f = sceIoOpen(NOTE, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777); if (f < 0) return; char b[4]; const int k = snprintf(b, sizeof b, "%d", n); sceIoWrite(f, b, k); sceIoClose(f); }
bool closing_() { return closing; }
} }
#endif
// ---------------------------------------------------------------- ours: the same questions in the same order, for when the console won't (and for the desktop, where there isn't one)
namespace sysdlg { namespace own {
static Card cards[9]; static bool have[9]; static bool on = false, closing = false, waiting = false, isList = false, saving_ = false, hushed = false, info_ = false, touchWas = true; static Ask what_ = CONFIRM; static int rows[9], n_ = 0, cur = 0, yes = 1, target = 0, frames = 0; static Ev ev = WAIT; static float top_ = 0, T = 0, repT = 0; static GLuint pics[9] = {0};
static void art() {
    if (pics[0]) return; long n = 0; uint8_t *d = (uint8_t *)plat_load("save.bin", &n); if (!d || n < 8 || memcmp(d, "SFV3", 4)) { free(d); return; } const uint8_t *p = d + 4, *e = d + n; static std::vector<uint8_t> px;
    for (GLuint &t : pics) { uint16_t wh[2]; if (p + 1028 > e) break; memcpy(wh, p, 4); const uint8_t *pal = p + 4, *ix = pal + 1024; const int m = wh[0] * wh[1]; if (ix + m > e) break; px.resize(m * 4); for (int i = 0; i < m; i++) memcpy(&px[i * 4], pal + ix[i] * 4, 4); t = makeTexture(wh[0], wh[1], px.data(), true, false); p = ix + m; } free(d); std::vector<uint8_t>().swap(px);
}
static void shut() { on = false; for (GLuint &t : pics) if (t) { glDeleteTextures(1, &t); t = 0; } }
bool label(int slot, const Card *c) { if ((have[slot] = c != 0)) { if (cards[slot].key != c->key && getenv("SF_LOG")) printf("SYS label %d | %s | %s | photo %d\n", slot, c->title, c->sub, c->photo); cards[slot] = *c; } return true; }
static void put() { on = waiting = true; closing = info_ = false; ev = WAIT; frames = 0; T = 0; touchWas = true; art(); }
bool list(bool s, const int *q, int n, int focus) { saving_ = s; isList = true; n_ = 0; for (int i = 0; i < n; i++) if (s || have[q[i]]) rows[n_++] = q[i]; cur = 0; for (int i = 0; i < n_; i++) if (rows[i] == focus) cur = i; top_ = clampf(cur - 1.f, 0, std::max(0, n_ - 4)); put(); if (getenv("SF_LOG")) printf("SYS list %s %d, on %d\n", s ? "save" : "load", n_, n_ ? rows[cur] : -1); return true; }
bool ask(Ask w, bool s, int slot) { static const char *N[] = {"confirm", "overwrite", "busy", "done", "trouble", "nothing"}; saving_ = s; what_ = w; target = slot; isList = hushed = false; yes = 1; put(); if (getenv("SF_LOG")) printf("SYS ask %s %d\n", N[w], slot); return true; }
static float rowY(int i) { return 74 + (i - top_) * 104; }
void input(const Input &in, float dt) {
    if (!on) return; frames++; T += dt; const uint32_t p = in.pressed; const bool t = in.touches > 0, tap = t && !touchWas; touchWas = t; { const float to = clampf(top_, cur - 3.f, (float)cur); top_ += (to - top_) * clampf(dt * 16, 0, 1); }
    if (!waiting || frames < 6) return;
    if (isList) {
        if (info_) { if ((p & (B_CROSS | B_CIRCLE | B_TRIANGLE)) || tap) { info_ = false; audio::ui(2); } return; }
        int d = p & B_UP ? -1 : p & B_DOWN ? 1 : 0; const int hd = (in.held & B_UP) || in.ly < -0.55f ? -1 : (in.held & B_DOWN) || in.ly > 0.55f ? 1 : 0; if (d) repT = 0.36f; else if (hd) { if ((repT -= dt) <= 0) { d = hd; repT = 0.14f; } } else repT = 0; if (d && cur + d >= 0 && cur + d < n_) { cur += d; audio::ui(0); }
        bool go = (p & B_CROSS) != 0; if (tap) { if (in.tx < 70 && in.ty < 66) { ev = BACK; audio::ui(2); return; } for (int i = 0; i < n_; i++) { const float y = rowY(i); if (in.ty > std::max(66.f, y) && in.ty < y + 98 && in.tx > 60) { cur = i; if (in.tx > 840 && have[rows[i]]) { info_ = true; audio::ui(1); return; } go = true; } } }
        if (go && n_) { ev = PICK; audio::ui(1); } else if (p & B_CIRCLE) { ev = BACK; audio::ui(2); } else if ((p & B_TRIANGLE) && n_ && have[rows[cur]]) { info_ = true; audio::ui(1); }
    } else if (what_ == BUSY) { if (hushed) ev = OVER; }
    else if (what_ <= OVERWRITE) { if (p & (B_LEFT | B_RIGHT)) { yes = !yes; audio::ui(0); } bool go = (p & B_CROSS) != 0; if (tap && in.ty > 392 && in.ty < 470) { yes = in.tx > 480; go = true; } if (go) { ev = yes ? YES : NO; audio::ui(yes ? 1 : 2); } else if (p & B_CIRCLE) { ev = BACK; audio::ui(2); } }
    else if ((p & (B_CROSS | B_CIRCLE | B_START)) || (tap && in.ty > 392 && in.ty < 470)) { ev = YES; audio::ui(1); }
}
Ev poll(int &slot, bool &used) { if (!on) return LOST; if (closing) { shut(); if (getenv("SF_LOG")) printf("SYS closed\n"); return CLOSED; } if (!waiting || ev == WAIT) return WAIT; const Ev e = ev; ev = WAIT; waiting = false; if (e == PICK) { slot = rows[cur]; used = have[slot]; } return e; }
// ---- drawing: a dark blue room, the saves down the middle, and a pale card in front when there's something to ask
static void grad(float x0, float y0, float x1, float y1, RGB a, uint8_t aa, RGB b, uint8_t ba, bool across = false) { const RGB c1 = across ? b : a, c3 = across ? a : b; const uint8_t a1 = across ? ba : aa, a3 = across ? aa : ba; const Vtx v[6] = {{x0, y0, 0, 0, 0, a.r, a.g, a.b, aa}, {x1, y0, 0, 0, 0, c1.r, c1.g, c1.b, a1}, {x1, y1, 0, 0, 0, b.r, b.g, b.b, ba}, {x0, y0, 0, 0, 0, a.r, a.g, a.b, aa}, {x1, y1, 0, 0, 0, b.r, b.g, b.b, ba}, {x0, y1, 0, 0, 0, c3.r, c3.g, c3.b, a3}}; drawArrays(v, 6); }
static void soft(float x, float y, float w, float h, float r, RGB a, RGB b, uint8_t al) {   // a rounded box, light at the top
    VtxVec V; float P[33][2]; int n = 0; for (int c = 0; c < 4; c++) for (int i = 0; i < 8; i++) { const float an = PI + (c + i / 7.f) * PI / 2; P[n][0] = (c == 0 || c == 3 ? x + r : x + w - r) + cosf(an) * r; P[n][1] = (c < 2 ? y + r : y + h - r) + sinf(an) * r; n++; } auto v = [&](float px, float py) { const RGB q = mix(a, b, clampf((py - y) / h, 0, 1)); V.push_back({px, py, 0, 0, 0, q.r, q.g, q.b, al}); };
    for (int i = 0; i < n; i++) { v(x + w / 2, y + h / 2); v(P[i][0], P[i][1]); v(P[(i + 1) % n][0], P[(i + 1) % n][1]); } drawArrays(V.data(), (int)V.size());
}
static void say(float x, float y, const char *s, float sz, RGB c, int al = 0, float most = 9999) { sz = std::min(sz, sz * most / std::max(1.f, chatWidth(s, sz))); chat2D(x - chatWidth(s, sz) * al * 0.5f, y, s, sz, c); }
static void pic(int slot, float x, float y, float w, float h) {
    if (slot < 0 || !have[slot]) { soft(x, y, w, h, 8, rgb(70, 88, 140), rgb(52, 66, 114), 200); rect2D(x + w / 2 - 14, y + h / 2 - 2.5f, 28, 5, rgb(190, 204, 236)); rect2D(x + w / 2 - 2.5f, y + h / 2 - 14, 5, 28, rgb(190, 204, 236)); return; }
    rect2D(x - 2, y - 2, w + 4, h + 4, rgb(10, 14, 34)); const GLuint t = pics[cards[slot].photo % 9]; if (!t) { rect2D(x, y, w, h, rgb(90, 70, 110)); return; } const Vtx v[6] = {{x, y, 0, 0, 0, 255, 255, 255, 255}, {x + w, y, 0, 1, 0, 255, 255, 255, 255}, {x + w, y + h, 0, 1, 1, 255, 255, 255, 255}, {x, y, 0, 0, 0, 255, 255, 255, 255}, {x + w, y + h, 0, 1, 1, 255, 255, 255, 255}, {x, y + h, 0, 0, 1, 255, 255, 255, 255}}; glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, t); drawArrays(v, 6); glDisable(GL_TEXTURE_2D);
}
static void when(const Card &c, char *b, int n) { snprintf(b, n, "%d/%d/%d  %d:%02d %s", c.when[1], c.when[2], c.when[0], c.when[3] % 12 ? c.when[3] % 12 : 12, c.when[4], c.when[3] < 12 ? "AM" : "PM"); }
static void card(int slot, float x, float y, float s, RGB hi, RGB lo, float most) { char b[48]; pic(slot, x, y, 142 * s, 80 * s); x += 142 * s + 20; if (slot >= 0 && have[slot]) { const Card &c = cards[slot]; say(x, y + 4 * s, c.title, 2.7f * s, hi, 0, most); when(c, b, sizeof b); say(x, y + 33 * s, b, 2.0f * s, lo, 0, most); say(x, y + 57 * s, c.sub, 2.0f * s, lo, 0, most); } else { snprintf(b, sizeof b, "New save in slot %d", slot); say(x, y + 20 * s, b, 2.7f * s, hi, 0, most); say(x, y + 50 * s, "Nothing here yet", 2.0f * s, lo, 0, most); } }
static void button(float x, float y, float w, const char *s, bool sel) { if (sel) { const float p = 0.6f + 0.4f * sinf(T * 5); soft(x - 5, y - 5, w + 10, 54, 14, rgb(255, 255, 255), rgb(255, 255, 255), (uint8_t)(210 * p)); } soft(x, y, w, 44, 10, rgb(236, 242, 250), rgb(168, 182, 206), 255); say(x + w / 2, y + 14, s, 2.6f, rgb(28, 36, 62), 1); }
void draw() {
    if (!on) return; begin2D(); const uint8_t A = own_ ? 255 : 236; grad(0, 0, SCREEN_W, 300, rgb(16, 24, 62), A, rgb(44, 64, 132), A); grad(0, 300, SCREEN_W, SCREEN_H, rgb(44, 64, 132), A, rgb(20, 28, 74), A); for (int i = 0; i < 3; i++) { const float x = 140 + i * 330 + 40 * sinf(T * 0.25f + i * 2); const Vtx v[3] = {{x, -10, 0, 0, 0, 150, 180, 255, 26}, {x - 240, 560, 0, 0, 0, 150, 180, 255, 0}, {x + 60, 560, 0, 0, 0, 150, 180, 255, 0}}; drawArrays(v, 3); }
    const RGB W = rgb(255, 255, 255), D = rgb(196, 210, 240);
    if (isList) {
        for (int i = 0; i < n_; i++) {
            const float y = rowY(i); if (y < -40 || y > SCREEN_H) continue; if (i == cur) { grad(60, y - 1, 480, y + 97, rgb(170, 200, 255), 0, rgb(200, 220, 255), 96, true); grad(480, y - 1, 900, y + 97, rgb(200, 220, 255), 96, rgb(170, 200, 255), 0, true); for (int e = 0; e < 2; e++) { const float ly = e ? y + 96 : y - 1; grad(100, ly, 480, ly + 1.5f, W, 0, W, 190, true); grad(480, ly, 860, ly + 1.5f, W, 190, W, 0, true); } }
            card(rows[i], 104, y + 8, 1, W, D, 570); if (have[rows[i]]) { circle2D(872, y + 48, 14, W, i == cur ? 235 : 130, 20); say(872, y + 40, "i", 2.4f, rgb(36, 52, 110), 1); }
        }
        grad(0, 0, SCREEN_W, 58, rgb(12, 18, 50), 255, rgb(20, 30, 74), 250); grad(0, 58, SCREEN_W, 74, rgb(20, 30, 74), 250, rgb(20, 30, 74), 0); say(480, 20, saving_ ? "Save" : "Load", 3.0f, W, 1); circle2D(36, 30, 17, W, 215, 24); for (int k = -1; k <= 1; k += 2) hud::quad2D(27.5f, 30 - 7 * k, 29.5f, 30 - 9 * k, 44.5f, 30 + 7 * k, 42.5f, 30 + 9 * k, rgb(30, 42, 92), 255);
        grad(0, 476, SCREEN_W, 500, rgb(14, 20, 54), 0, rgb(14, 20, 54), 255); rect2D(0, 500, SCREEN_W, 44, rgb(14, 20, 54)); hud::drawPrompt(480, 516, saving_ ? "X: SAVE HERE   O: BACK" : "X: LOAD   TRIANGLE: ABOUT IT   O: BACK", 2.0f, 255, 1); if (own_ && said_[0]) { char b[80]; snprintf(b, sizeof b, "Vita menu: %s", said_); say(12, 528, b, 1.3f, rgb(150, 166, 210)); }
        if (n_ > 4) { const float h = 416.f * 4 / n_, y = 78 + (416 - h) * top_ / (n_ - 4); rect2D(944, 78, 5, 416, rgb(255, 255, 255), 40); rect2D(944, y, 5, h, rgb(255, 255, 255), 200); }
        if (info_ && n_) { const Card &c = cards[rows[cur]]; rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(0, 0, 10), 130); soft(150, 90, 660, 350, 18, rgb(214, 224, 240), rgb(150, 168, 200), 252); card(rows[cur], 180, 116, 1, rgb(20, 28, 54), rgb(56, 68, 104), 440); char b[256]; snprintf(b, sizeof b, "%s", c.detail); float y = 226; for (char *q = b; q && *q;) { char *e = strchr(q, '\n'); if (e) *e = 0; say(184, y, q, 2.1f, rgb(30, 40, 72), 0, 590); y += 30; q = e ? e + 1 : 0; } button(380, 372, 200, "OK", true); }
    } else {
        static const char *S[] = {"Save here?", "There's a save here already. Write over it?", "Saving. Don't turn it off.", "Saved.", "It couldn't be saved. Is the memory card full?", "There's nothing saved yet."}, *L[] = {"Do you want to load this save?", "", "Loading.", "Loading complete.", "It couldn't be loaded.", "There's nothing saved yet."};
        const float k = 0.94f + 0.06f * hud::easeOut(clampf(T / 0.14f, 0, 1)), w = 780 * k, h = 440 * k; soft(480 - w / 2, 266 - h / 2 + 4, w, h, 20, rgb(0, 0, 0), rgb(0, 0, 0), 90); soft(480 - w / 2, 262 - h / 2, w, h, 20, rgb(216, 226, 242), rgb(140, 158, 192), 253); if (what_ != NOTHING) card(target, 124, 76, 1.1f, rgb(20, 28, 54), rgb(52, 64, 100), 520); rect2D(124, 184, 712, 1.5f, rgb(90, 106, 146), 150);
        const char *t = saving_ ? S[what_] : L[what_]; say(480, 268, t, 2.9f, rgb(18, 26, 52), 1, 700); if (what_ <= OVERWRITE) { button(130, 408, 320, "No", !yes); button(510, 408, 320, "Yes", yes); } else if (what_ != BUSY) button(340, 408, 280, "OK", true); else for (int i = 0; i < 8; i++) { const float a = i * PI / 4; circle2D(480 + cosf(a) * 20, 350 + sinf(a) * 20, 4, rgb(30, 42, 80), (uint8_t)(60 + 195 * fmodf(i / 8.f + 1 - fmodf(T * 0.9f, 1), 1)), 10); }
    }
    end2D();
}
} }
// ---------------------------------------------------------------- whichever it is
namespace sysdlg {
#ifdef __vita__
bool ready() { return con::ready(); } bool up() { return con::on; } int strikes() { return con::strikes(); } void strike(int n) { con::strike(n); }
void ours(bool yes) { if (yes && !own_ && con::on) con::abandon(); own_ = yes; }
bool settled() { if (!own_ || !con::on) return true; int s; bool u; return con::poll(s, u) == CLOSED || !con::on; }   // the console's is still on its way off the screen
bool label(int s, const Card *c) { own::label(s, c); return own_ || con::label(s, c); }
bool list(bool s, const int *q, int n, int f) { return own_ ? own::list(s, q, n, f) : con::list(s, q, n, f); } bool ask(Ask w, bool s, int slot) { return own_ ? own::ask(w, s, slot) : con::ask(w, s, slot); }
void hush() { if (own_) own::hushed = true; else con::hush(); } Ev poll(int &s, bool &u) { return own_ ? own::poll(s, u) : con::poll(s, u); }
void finish() { if (own_) own::closing = true; else con::finish(); } void abandon() { if (own_) own::shut(); else con::abandon(); }
void input(const Input &in, float dt) { if (own_) own::input(in, dt); } void draw() { if (own_) own::draw(); }
#else
// On a desktop there's no console. SF_SYSMENU=1 pretends there's one that behaves, 2 one that won't open, 3 one that opens and never answers, 4 one that loses its way after the list. Nothing: there isn't one
static int kind() { static const int k = getenv("SF_SYSMENU") ? atoi(getenv("SF_SYSMENU")) : 0; return own_ ? 1 : k; }
bool ready() { return kind() > 0; } bool up() { return own::on; } void ours(bool yes) { if (yes && own::on) { own::shut(); printf("SYS abandoned\n"); } own_ = yes; } bool settled() { return true; }
bool label(int s, const Card *c) { return own::label(s, c); } bool list(bool s, const int *q, int n, int f) { if (kind() == 2) { said("list", (int)0x80020431); return false; } return own::list(s, q, n, f); } bool ask(Ask w, bool s, int slot) { return kind() != 4 && own::ask(w, s, slot); }
void hush() { own::hushed = true; } Ev poll(int &s, bool &u) { return own::poll(s, u); } void finish() { own::closing = true; } void abandon() { if (own::on) { own::shut(); printf("SYS abandoned\n"); } }
void input(const Input &in, float dt) { if (kind() != 3) own::input(in, dt); } void draw() { if (kind() != 3) own::draw(); }
static int note = -1; static const char *path() { static char b[300]; snprintf(b, sizeof b, "%s.menu", getenv("SF_SAVE") ? getenv("SF_SAVE") : "/tmp/sf"); return b; }
int strikes() { if (note < 0) { note = 0; if (FILE *f = fopen(path(), "rb")) { if (fscanf(f, "%d", &note) != 1) note = 0; fclose(f); } } return note; }
void strike(int n) { note = n; if (FILE *f = fopen(path(), "wb")) { fprintf(f, "%d", n); fclose(f); } }
#endif
bool mine() { return own_; }
}
