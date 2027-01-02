#pragma once
#include <stdint.h>
enum Btn {
    B_CROSS = 1, B_CIRCLE = 2, B_SQUARE = 4, B_TRIANGLE = 8, B_L = 16, B_R = 32,
    B_START = 64, B_SELECT = 128, B_UP = 256, B_DOWN = 512, B_LEFT = 1024, B_RIGHT = 2048
};
struct Input {
    float lx, ly, rx, ry;      // -1..1, y down = +1
    uint32_t held, pressed;    // pressed = went down this frame
    int touches; float tx, ty; // front touch, in 960x544 screen coords
    char debug[64];            // test-harness commands (Linux only)
};
static const int SCREEN_W = 960, SCREEN_H = 544;
bool plat_init();
void plat_poll(Input &in);
void plat_swap();
double plat_time();          // seconds
bool plat_quit();
bool plat_fixed_step();      // test harness: every frame's FIXED long, whatever the clock says
inline float FIXED = 1 / 30.f;   // SF_STEP=60 runs the same test the way a Vita does, 20 the way a struggling one would
inline float FRAME = 1 / 30.f;   // how long the last frame really took. Anything that counts a frame at a time counts in these, or it runs double speed on a Vita
void *plat_load(const char *asset, long *size); // asset path relative to assets/. Yours to free
void *plat_read(const char *asset, long *size); // the same, straight off the card: see fetch.h
void *plat_open(const char *asset); long plat_pread(void *file, long at, void *into, long n); void plat_close(void *file);   // a piece of one
void plat_screenshot(const char *path);
// slot 0 is the autosave's own; 1 and up are yours
bool plat_write_save(int slot, const void *data, int size);
bool plat_write_save_later(int slot, const void *d, int n);   // same, but nobody waits for the memory card. False: it's still busy with the last one
int plat_read_save(int slot, void *data, int max);
void plat_clock(int ymdhm[5]);   // the real time, on the wall where you are
int plat_battery();              // percent, -1: plugged in or no idea
void plat_log(const char *fmt, ...);   // Vita: appends to ux0:data/SanFerro/log.txt (fresh each launch); desktop: only if SF_LOGFILE is set   // bytes read, 0 if none
