#ifdef __vita__
#include "platform.h"
#include "gl_api.h"
namespace r2d { extern bool pending; void flush(); }   // render.cpp: draw any pending 2D batch
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <math.h>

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
    if (r2d::pending) r2d::flush(); vglSwapBuffers(GL_FALSE); }
double plat_time() { return sceKernelGetProcessTimeWide() / 1000000.0; }
bool plat_quit() { return false; }
bool plat_fixed_step() { return false; }
void *plat_load(const char *asset, long *size) {
    char path[256]; snprintf(path, sizeof path, "app0:assets/%s", asset);
    FILE *f = fopen(path, "rb"); if (!f) return 0;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    void *d = malloc(n); fread(d, 1, n, f); fclose(f);
    if (size) *size = n;
    return d;
}
void plat_screenshot(const char *) {}
void plat_log(const char *fmt, ...) {
    static bool first = true;
    sceIoMkdir("ux0:data/SanFerro", 0777);
    if (first) { remove("ux0:data/SanFerro/log_previous.txt"); rename("ux0:data/SanFerro/log.txt", "ux0:data/SanFerro/log_previous.txt"); }   // a crash log survives the next launch
    FILE *f = fopen("ux0:data/SanFerro/log.txt", first ? "w" : "a"); if (!f) return;
    first = false;
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    fputc('\n', f); fclose(f);
}
// The save never goes over the old one in place: it's written next to it and swapped in, so a flat battery halfway leaves you the last good one.
// Autosaves are written by a thread of their own; a memory card can take its time and nobody should feel it.
#define SAVE_DIR "ux0:data/SanFerro/"
static bool putSave(const void *d, int n) {
    sceIoMkdir("ux0:data/SanFerro", 0777); SceUID f = sceIoOpen(SAVE_DIR "save.new", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777); if (f < 0) return false;
    const bool ok = sceIoWrite(f, d, n) == n; if (sceIoClose(f) < 0 || !ok) return false; sceIoSync("ux0:", 0);
    sceIoRemove(SAVE_DIR "save.bak"); sceIoRename(SAVE_DIR "save.dat", SAVE_DIR "save.bak"); return sceIoRename(SAVE_DIR "save.new", SAVE_DIR "save.dat") >= 0;
}
static SceUID saveSema = -1; static volatile bool saving_ = false; static uint8_t *later = 0; static int laterN = 0;
static int saver(SceSize, void *) { for (;;) { sceKernelWaitSema(saveSema, 1, 0); putSave(later, laterN); saving_ = false; } return 0; }
bool plat_write_save(const void *d, int n) { while (saving_) sceKernelDelayThread(2000); return putSave(d, n); }
bool plat_write_save_later(const void *d, int n) {
    if (saving_) return false;
    if (saveSema < 0) { saveSema = sceKernelCreateSema("sf_save", 0, 0, 1, 0); if (saveSema < 0) return putSave(d, n); SceUID t = sceKernelCreateThread("sf_save", saver, 0x10000100 + 30, 0x8000, 0, 0x20000, 0); if (t < 0 || sceKernelStartThread(t, 0, 0) < 0) { sceKernelDeleteSema(saveSema); saveSema = -1; return putSave(d, n); } }
    uint8_t *p = (uint8_t *)realloc(later, n); if (!p) return false; later = p; laterN = n; memcpy(later, d, n); saving_ = true; sceKernelSignalSema(saveSema, 1); return true;
}
int plat_read_save(void *d, int max) {
    static const char *F[3] = {SAVE_DIR "save.dat", SAVE_DIR "save.new", SAVE_DIR "save.bak"};   // the last two only if it went flat in the middle of the swap
    for (const char *p : F) { FILE *f = fopen(p, "rb"); if (!f) continue; const int n = (int)fread(d, 1, max, f); fclose(f); if (n >= 4 && !memcmp(d, "SFS", 3)) return n; } return 0;
}
#endif
