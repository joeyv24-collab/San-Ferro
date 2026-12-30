// The console's own save menu. The SDK's headers don't have it, but the system does: these are its structures and its calls, as the games use them.
#include "sysdlg.h"
#include "hud.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef __vita__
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
namespace sysdlg {
enum { M_LIST = 2, M_SYS = 4, M_ERR = 5 }; enum { D_SAVE = 1, D_LOAD = 2 }; enum { S_NODATA = 1, S_CONFIRM, S_OVERWRITE, S_NOSPACE, S_PROGRESS, S_FINISHED };
static int state = 0; static bool on = false, waiting = false, closing = false, quiet = false, live = false; static int polls = 0;   // state: 0 not asked yet, 1 yes, -1 no. live: this question's been seen on the screen, so an answer is to it and not to the one before
static SdParam prm; static SdList lst; static SdSystem sys; static SdError err; static SceAppUtilSaveDataSlot slots_[9]; static SceAppUtilSaveDataSlotEmptyParam blank;
static void wide(SceWChar16 *o, int n, const char *s) { int i = 0; for (; s[i] && i < n - 1; i++) o[i] = (unsigned char)s[i]; for (; i < n; i++) o[i] = 0; }
static SceAppUtilSaveDataMountPoint *mount() { static SceAppUtilSaveDataMountPoint m; memset(&m, 0, sizeof m); memcpy(m.data, "savedata0:", 11); return &m; }
bool ready() {
    if (state) return state > 0; SceAppUtilInitParam ip; SceAppUtilBootParam bp; memset(&ip, 0, sizeof ip); memset(&bp, 0, sizeof bp);
    const int a = sceAppUtilInit(&ip, &bp); SceCommonDialogConfigParam c; sceCommonDialogConfigParamInit(&c); const int b = sceCommonDialogSetConfigParam(&c);   // its language and which button says yes: whatever the console's set to
    plat_log("save menu: app util 0x%08x, dialogs 0x%08x", (unsigned)a, (unsigned)b); state = (a >= 0 || (unsigned)a == 0x80100603u) && b >= 0 ? 1 : -1; return state > 0;   // ...603: somebody's already set it up
}
bool up() { return on; }
bool label(int slot, const Card *c) {
    static SceAppUtilSaveDataSlotParam p, was; memset(&was, 0, sizeof was); const int g = sceAppUtilSaveDataSlotGetParam(slot, &was, mount()); const bool there = g >= 0;
    if (!c) { if (!there) return true; const int r = sceAppUtilSaveDataSlotDelete(slot, mount()); plat_log("save menu: slot %d taken away 0x%08x", slot, (unsigned)r); return r >= 0; }
    if (there && was.userParam == (int)c->key) return true;   // it says that already
    memset(&p, 0, sizeof p); wide(p.title, 32, c->title); wide(p.subTitle, 64, c->sub); wide(p.detail, 256, c->detail); snprintf(p.iconPath, sizeof p.iconPath, "app0:assets/slot/%d.png", c->photo); p.userParam = (int)c->key; p.sizeKB = 64;
    p.modifiedTime.year = c->when[0]; p.modifiedTime.month = c->when[1]; p.modifiedTime.day = c->when[2]; p.modifiedTime.hour = c->when[3]; p.modifiedTime.minute = c->when[4];
    auto put = [&] { return there ? sceAppUtilSaveDataSlotSetParam(slot, &p, mount()) : sceAppUtilSaveDataSlotCreate(slot, &p, mount()); }; int r = put(); if (r < 0) { plat_log("save menu: slot %d won't have the picture, 0x%08x", slot, (unsigned)r); memset(p.iconPath, 0, sizeof p.iconPath); r = put(); } plat_log("save menu: slot %d %s 0x%08x (it was 0x%08x)", slot, there ? "rewritten" : "made", (unsigned)r, (unsigned)g); return r >= 0;
}
static void base(int mode, bool saving) { memset(&prm, 0, sizeof prm); _sceCommonDialogSetMagicNumber(&prm.common); prm.sdk = PSP2_SDK_VERSION; prm.mode = mode; prm.disp = saving ? D_SAVE : D_LOAD; }
static bool go(const char *what) { const int r = on ? sceSaveDataDialogContinue(&prm) : sceSaveDataDialogInit(&prm); plat_log("save menu: %s %s 0x%08x", on ? "then" : "open", what, (unsigned)r); if (r < 0) return false; on = waiting = true; closing = quiet = live = false; polls = 0; return true; }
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
    if (st != SCE_COMMON_DIALOG_STATUS_RUNNING) { plat_log("save menu: gone by itself, status %d", st); if (st == SCE_COMMON_DIALOG_STATUS_FINISHED) sceSaveDataDialogTerm(); on = false; return LOST; }
    const int sub = sceSaveDataDialogGetSubStatus(); if (sub == SCE_COMMON_DIALOG_STATUS_RUNNING) live = true; if (!waiting || sub != SCE_COMMON_DIALOG_STATUS_FINISHED || (!live && polls < 20)) return WAIT;
    static SceAppUtilSaveDataSlotParam p; SdInfo in; SdResult q; memset(&p, 0, sizeof p); memset(&in, 0, sizeof in); memset(&q, 0, sizeof q); in.slot = &p; q.info = &in; const int r = sceSaveDataDialogGetResult(&q); waiting = false;
    plat_log("save menu: answer 0x%08x mode %d result %d button %d slot %d there %u", (unsigned)r, q.mode, q.result, q.button, q.slot, (unsigned)in.exists); if (r < 0) return LOST;
    if (quiet) return OVER; if (q.result != 0) return BACK; if (q.mode == M_LIST) { slot = q.slot; used = in.exists != 0; return PICK; } return q.button == 2 ? NO : YES;
}
void finish() { SdFinish f; memset(&f, 0, sizeof f); const int r = sceSaveDataDialogFinish(&f); plat_log("save menu: finish 0x%08x", (unsigned)r); closing = true; polls = 0; if (r < 0) sceSaveDataDialogAbort(); }
void abandon() { if (!on) return; const int r = sceSaveDataDialogAbort(); plat_log("save menu: abandoned 0x%08x", (unsigned)r); waiting = false; closing = true; polls = 0; }
static const char *NOTE = "ux0:data/SanFerro/savemenu.txt";
static int note = -99;
int strikes() { if (note != -99) return note; char b[4] = {0}; const SceUID f = sceIoOpen(NOTE, SCE_O_RDONLY, 0); if (f < 0) return note = 0; sceIoRead(f, b, 3); sceIoClose(f); return note = atoi(b); }
void strike(int n) { note = n; sceIoMkdir("ux0:data/SanFerro", 0777); const SceUID f = sceIoOpen(NOTE, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777); if (f < 0) return; char b[4]; const int k = snprintf(b, sizeof b, "%d", n); sceIoWrite(f, b, k); sceIoClose(f); }
bool mock(const Input &) { return false; }
void draw() {}
}
#else
// On a desktop there's no such thing, so this stands in for it: SF_SYSMENU=1 behaves, 2 won't open, 3 opens and never answers, 4 loses its way after the list
namespace sysdlg {
static int kind() { static const int k = getenv("SF_SYSMENU") ? atoi(getenv("SF_SYSMENU")) : 0; return k; }
static Card cards[9]; static bool have[9]; static bool on = false, closing = false, waiting = false, isList = false, saving_ = false; static Ask what_ = CONFIRM; static int rows[9], n_ = 0, cur = 0, yes = 1, target = 0; static Ev ev = WAIT; static bool hushed = false; static int frames = 0;
bool ready() { return kind() > 0; } bool up() { return on; }
bool label(int slot, const Card *c) { if (have[slot] = c != 0) { if (cards[slot].key != c->key) printf("SYS label %d | %s | %s | photo %d\n", slot, c->title, c->sub, c->photo); cards[slot] = *c; } return true; }
bool list(bool s, const int *q, int n, int focus) { if (kind() == 2) return false; saving_ = s; n_ = 0; for (int i = 0; i < n; i++) if (s || have[q[i]]) rows[n_++] = q[i]; cur = 0; for (int i = 0; i < n_; i++) if (rows[i] == focus) cur = i; on = isList = waiting = true; closing = false; ev = WAIT; frames = 0; printf("SYS list %s %d, on %d\n", s ? "save" : "load", n_, n_ ? rows[cur] : -1); return true; }
bool ask(Ask w, bool s, int slot) { if (kind() == 4) return false; static const char *N[] = {"confirm", "overwrite", "busy", "done", "trouble", "nothing"}; saving_ = s; what_ = w; target = slot; on = waiting = true; isList = hushed = closing = false; yes = 1; ev = WAIT; frames = 0; printf("SYS ask %s %d\n", N[w], slot); return true; }
void hush() { hushed = true; }
bool mock(const Input &in) {
    if (!on) return false; frames++; if (kind() == 3 || !waiting || frames < 6) return true; const uint32_t p = in.pressed;
    if (isList) { if (p & B_UP) cur = cur ? cur - 1 : 0; if (p & B_DOWN) cur = cur + 1 < n_ ? cur + 1 : cur; if (p & B_CROSS && n_) ev = PICK; if (p & B_CIRCLE) ev = BACK; }
    else if (what_ == BUSY) { if (hushed) ev = OVER; } else if (what_ <= OVERWRITE) { if (p & (B_LEFT | B_RIGHT)) yes = !yes; if (p & B_CROSS) ev = yes ? YES : NO; if (p & B_CIRCLE) ev = BACK; } else if (p & (B_CROSS | B_CIRCLE)) ev = YES; return true;
}
Ev poll(int &slot, bool &used) { if (!on) return LOST; if (closing) { on = false; printf("SYS closed\n"); return CLOSED; } if (!waiting || ev == WAIT) return WAIT; const Ev e = ev; ev = WAIT; waiting = false; if (e == PICK) { slot = rows[cur]; used = have[slot]; } return e; }
void finish() { closing = true; } void abandon() { if (on) { closing = true; printf("SYS abandoned\n"); } }
static int note = -1; static const char *path() { static char b[300]; snprintf(b, sizeof b, "%s.menu", getenv("SF_SAVE") ? getenv("SF_SAVE") : "/tmp/sf"); return b; }
int strikes() { if (note < 0) { note = 0; if (FILE *f = fopen(path(), "rb")) { if (fscanf(f, "%d", &note) != 1) note = 0; fclose(f); } } return note; }
void strike(int n) { note = n; if (FILE *f = fopen(path(), "wb")) { fprintf(f, "%d", n); fclose(f); } }
void draw() {
    if (!on || kind() == 3) return; begin2D(); rect2D(0, 0, SCREEN_W, SCREEN_H, rgb(0, 0, 0), 120); char b[96];
    if (isList) { rect2D(60, 30, 840, 484, rgb(38, 60, 92), 240); for (int i = 0; i < n_; i++) { const float y = 44 + i * 52.f; if (i == cur) rect2D(66, y, 828, 48, rgb(80, 130, 190), 255); const Card &c = cards[rows[i]]; text2D(180, y + 8, have[rows[i]] ? c.title : "NEW SAVED DATA", 2.f, rgb(255, 255, 255), 255, 0, false); if (have[rows[i]]) { snprintf(b, sizeof b, "%d/%d/%d %02d:%02d  %s", c.when[1], c.when[2], c.when[0], c.when[3], c.when[4], c.sub); text2D(180, y + 28, b, 1.5f, rgb(220, 226, 240), 255, 0, false); } } }
    else { static const char *S[] = {"SAVE IT?", "OVERWRITE THE SAVED DATA?", "SAVING... DON'T TURN IT OFF", "SAVED", "COULDN'T SAVE", "NO SAVED DATA"}, *L[] = {"LOAD THIS?", "", "LOADING", "LOADED", "COULDN'T LOAD", "NO SAVED DATA"}; const char *t = saving_ ? S[what_] : L[what_]; rect2D(200, 180, 560, 180, rgb(38, 60, 92), 250); text2D(480 - textWidth(t, 2.4f) / 2, 230, t, 2.4f, rgb(255, 255, 255), 255, 0, false); if (what_ <= OVERWRITE) text2D(420, 300, yes ? "NO  >YES" : ">NO  YES", 2.f, rgb(255, 255, 255), 255, 0, false); else if (what_ != BUSY) text2D(460, 300, "OK", 2.f, rgb(255, 255, 255), 255, 0, false); }
    end2D();
}
}
#endif
