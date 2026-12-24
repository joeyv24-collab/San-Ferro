#ifdef __vita__
#include "platform.h"
#include "gl_api.h"
namespace r2d { extern bool pending; void flush(); }   // render.cpp: draw any pending 2D batch
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <psp2/io/stat.h>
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
void plat_poll(Input &in) {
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
bool plat_write_save(const void *d, int n) {
    sceIoMkdir("ux0:data/SanFerro", 0777);
    FILE *f = fopen("ux0:data/SanFerro/save.dat", "wb"); if (!f) return false;
    fwrite(d, 1, n, f); fclose(f); return true;
}
int plat_read_save(void *d, int max) {
    FILE *f = fopen("ux0:data/SanFerro/save.dat", "rb"); if (!f) return 0;
    int n = (int)fread(d, 1, max, f); fclose(f); return n;
}
#endif
