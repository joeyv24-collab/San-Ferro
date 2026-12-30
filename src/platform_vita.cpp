#ifdef __vita__
#include "platform.h"
#include "gl_api.h"
#include "logq.h"
#include "sysdlg.h"
namespace r2d { extern bool pending; void flush(); }   // render.cpp: draw any pending 2D batch
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <psp2/rtc.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <math.h>
#include <algorithm>

int _newlib_heap_size_user = 128 * 1024 * 1024;
static uint32_t prev;

#ifndef SF_PAD
#define SF_PAD 0
#endif
extern const volatile unsigned char sf_pad[SF_PAD + 4]; const volatile unsigned char sf_pad[SF_PAD + 4] = {1};   // room for vita-elf-create, only when it asks (build.yml)
bool plat_init() {
    (void)sf_pad[0];
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    vglInit(0x800000);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
    return true;
}
static float axis(unsigned char v) {
    float f = (v - 128) / 127.f;
    float dz = 0.18f;
    if (fabsf(f) < dz) return 0;
    f = (fabsf(f) - dz) / (1 - dz) * (f < 0 ? -1 : 1);
    return f > 1 ? 1 : f < -1 ? -1 : f;
}
static void clocks() { scePowerSetArmClockFrequency(444); scePowerSetBusClockFrequency(222); scePowerSetGpuClockFrequency(222); scePowerSetGpuXbarClockFrequency(166); }
void plat_poll(Input &in) {
    static int tick = 0; if (++tick % 300 == 0 && scePowerGetArmClockFrequency() < 444) clocks();   // it can wake from sleep slower than it dozed off
    SceCtrlData pad; sceCtrlPeekBufferPositive(0, &pad, 1);
    uint32_t h = 0;
    if (pad.buttons & SCE_CTRL_CROSS) h |= B_CROSS;
    if (pad.buttons & SCE_CTRL_CIRCLE) h |= B_CIRCLE;
    if (pad.buttons & SCE_CTRL_SQUARE) h |= B_SQUARE;
    if (pad.buttons & SCE_CTRL_TRIANGLE) h |= B_TRIANGLE;
    if (pad.buttons & SCE_CTRL_LTRIGGER) h |= B_L;
    if (pad.buttons & SCE_CTRL_RTRIGGER) h |= B_R;
    if (pad.buttons & SCE_CTRL_START) h |= B_START;
    if (pad.buttons & SCE_CTRL_SELECT) h |= B_SELECT;
    if (pad.buttons & SCE_CTRL_UP) h |= B_UP;
    if (pad.buttons & SCE_CTRL_DOWN) h |= B_DOWN;
    if (pad.buttons & SCE_CTRL_LEFT) h |= B_LEFT;
    if (pad.buttons & SCE_CTRL_RIGHT) h |= B_RIGHT;
    in.pressed = h & ~prev; in.held = h; prev = h;
    in.lx = axis(pad.lx); in.ly = axis(pad.ly); in.rx = axis(pad.rx); in.ry = axis(pad.ry);
    SceTouchData t; sceTouchPeek(SCE_TOUCH_PORT_FRONT, &t, 1);
    in.touches = t.reportNum;
    if (t.reportNum) { in.tx = t.report[0].x * 0.5f; in.ty = t.report[0].y * 0.5f; }
    in.debug[0] = 0;
}
void plat_swap() {
    if (r2d::pending) r2d::flush(); vglSwapBuffers(sysdlg::up() ? GL_TRUE : GL_FALSE); }   // the system draws its own menus on top as the frame goes out
double plat_time() { return sceKernelGetProcessTimeWide() / 1000000.0; }
bool plat_quit() { return false; }
bool plat_fixed_step() { return false; }
// Straight from the system and in big bites. The C library's own reads go through a buffer of a kilobyte, a trip to the kernel for every one of them: fifteen thousand trips for the sounds alone
void *plat_open(const char *asset) { char path[256]; snprintf(path, sizeof path, "app0:assets/%s", asset); const SceUID f = sceIoOpen(path, SCE_O_RDONLY, 0); return f < 0 ? 0 : (void *)(intptr_t)(f + 1); }
long plat_pread(void *h, long at, void *into, long n) { const SceUID f = (SceUID)(intptr_t)h - 1; long got = 0; while (got < n) { const long k = n - got > (1 << 20) ? 1 << 20 : n - got; const int r = sceIoPread(f, (uint8_t *)into + got, (SceSize)k, at + got); if (r <= 0) break; got += r; } return got; }
void plat_close(void *h) { sceIoClose((SceUID)(intptr_t)h - 1); }
void *plat_read(const char *asset, long *size) {
    void *f = plat_open(asset); if (!f) return 0; const long n = (long)sceIoLseek((SceUID)(intptr_t)f - 1, 0, 2); if (n <= 0) { plat_close(f); return 0; }
    void *d = malloc(n); if (d && plat_pread(f, 0, d, n) != n) { free(d); d = 0; } plat_close(f); if (size) *size = n; return d;
}
void plat_screenshot(const char *) {}
static LogQ logq; static SceUID logBell = -1;
static void logOut() {   // whatever's waiting, in one go
    static bool first = true; if (first) { sceIoMkdir("ux0:data/SanFerro", 0777); sceIoRemove("ux0:data/SanFerro/log_previous.txt"); sceIoRename("ux0:data/SanFerro/log.txt", "ux0:data/SanFerro/log_previous.txt"); }   // a crash log survives the next launch
    const SceUID f = sceIoOpen("ux0:data/SanFerro/log.txt", SCE_O_WRONLY | SCE_O_CREAT | (first ? SCE_O_TRUNC : SCE_O_APPEND), 0777); first = false;
    logq.drain([&](const char *t, int n) { if (f >= 0) sceIoWrite(f, t, n); }); if (f >= 0) sceIoClose(f); logq.written();
}
static int logger(SceSize, void *) { for (;;) { sceKernelWaitSema(logBell, 1, 0); if (!logq.empty()) logOut(); } return 0; }
static void logEnd() { for (int i = 0; i < 150 && !logq.empty(); i++) sceKernelDelayThread(2000); }
static bool logStart() {
    logBell = sceKernelCreateSema("sf_log", 0, 0, 4096, 0); if (logBell < 0) return false; const SceUID t = sceKernelCreateThread("sf_log", logger, 0x10000100 + 24, 0x4000, 0, 0x60000, 0);
    if (t < 0 || sceKernelStartThread(t, 0, 0) < 0) return false; atexit(logEnd); return true;
}
void plat_log(const char *fmt, ...) {
    static const bool up = logStart(); LogQ::Line *q; int tries = 0; while (!(q = logq.claim())) { if (!up || ++tries > 100) return; sceKernelDelayThread(1000); }
    va_list ap; va_start(ap, fmt); const int n = vsnprintf(q->s, LogQ::W - 1, fmt, ap); va_end(ap); q->n = std::max(0, std::min(n, LogQ::W - 2)); q->s[q->n++] = '\n'; logq.put(q); if (up) sceKernelSignalSema(logBell, 1); else logOut();
}
// The save never goes over the old one in place: it's written next to it and swapped in, so a flat battery halfway leaves you the last good one.
// Autosaves are written by a thread of their own; a memory card can take its time and nobody should feel it.
static const char *saveName(int slot, const char *ext) { static char b[4][64]; static int k = 0; char *o = b[k = (k + 1) & 3]; if (slot == 0) snprintf(o, 64, "ux0:data/SanFerro/auto.%s", ext); else if (slot == 1) snprintf(o, 64, "ux0:data/SanFerro/save.%s", ext); else snprintf(o, 64, "ux0:data/SanFerro/save%d.%s", slot, ext); return o; }
static bool putSave(int slot, const void *d, int n) {
    char tmp[64], dat[64], bak[64]; snprintf(tmp, 64, "%s", saveName(slot, "new")); snprintf(dat, 64, "%s", saveName(slot, "dat")); snprintf(bak, 64, "%s", saveName(slot, "bak"));
    sceIoMkdir("ux0:data/SanFerro", 0777); SceUID f = sceIoOpen(tmp, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777); if (f < 0) return false;
    const bool ok = sceIoWrite(f, d, n) == n; if (sceIoClose(f) < 0 || !ok) return false; sceIoSync("ux0:", 0);
    sceIoRemove(bak); sceIoRename(dat, bak); return sceIoRename(tmp, dat) >= 0;
}
static SceUID saveSema = -1; static volatile bool saving_ = false; static uint8_t *later = 0; static int laterN = 0, laterSlot = 0;
static int saver(SceSize, void *) { for (;;) { sceKernelWaitSema(saveSema, 1, 0); putSave(laterSlot, later, laterN); saving_ = false; } return 0; }
bool plat_write_save(int slot, const void *d, int n) { while (saving_) sceKernelDelayThread(2000); return putSave(slot, d, n); }
bool plat_write_save_later(int slot, const void *d, int n) {
    if (saving_) return false;
    if (saveSema < 0) { saveSema = sceKernelCreateSema("sf_save", 0, 0, 1, 0); if (saveSema < 0) return putSave(slot, d, n); SceUID t = sceKernelCreateThread("sf_save", saver, 0x10000100 + 30, 0x8000, 0, 0x20000, 0); if (t < 0 || sceKernelStartThread(t, 0, 0) < 0) { sceKernelDeleteSema(saveSema); saveSema = -1; return putSave(slot, d, n); } }
    uint8_t *p = (uint8_t *)realloc(later, n); if (!p) return false; later = p; laterN = n; laterSlot = slot; memcpy(later, d, n); saving_ = true; sceKernelSignalSema(saveSema, 1); return true;
}
int plat_read_save(int slot, void *d, int max) {
    while (saving_) sceKernelDelayThread(2000);
    static const char *EXT[3] = {"dat", "new", "bak"}; for (const char *e : EXT) { FILE *f = fopen(saveName(slot, e), "rb"); if (!f) continue; const int n = (int)fread(d, 1, max, f); fclose(f); if (n >= 4 && !memcmp(d, "SFS", 3)) return n; } return 0;   // the last two only if it went flat in the middle of the swap
}
void plat_clock(int t[5]) { SceDateTime q; memset(&q, 0, sizeof q); sceRtcGetCurrentClockLocalTime(&q); t[0] = q.year; t[1] = q.month; t[2] = q.day; t[3] = q.hour; t[4] = q.minute; }
int plat_battery() { return scePowerIsBatteryCharging() ? -1 : scePowerGetBatteryLifePercent(); }
#endif
