// Linux desktop test harness: X11 + GLX window, keyboard input, and a
// scripted mode (SF_SCRIPT=file) used for automated screenshots.
#ifndef __vita__
#include "platform.h"
#include "seal.h"
#include "gl_api.h"
namespace r2d { extern bool pending; void flush(); }   // render.cpp: draw any pending 2D batch
#include <malloc.h>
#include <unistd.h>
#include <algorithm>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vector>
#include <string>

typedef struct __GLXcontextRec *GLXContext;
extern "C" {
XVisualInfo *glXChooseVisual(Display *, int, int *);
GLXContext glXCreateContext(Display *, XVisualInfo *, GLXContext, Bool);
Bool glXMakeCurrent(Display *, Window, GLXContext);
void glXSwapBuffers(Display *, Window);
}
#define GLX_RGBA 4
#define GLX_DOUBLEBUFFER 5
#define GLX_DEPTH_SIZE 12
#define GLX_RED_SIZE 8
#define GLX_GREEN_SIZE 9
#define GLX_BLUE_SIZE 10
#define GLX_STENCIL_SIZE 13

static Display *dpy; static Window win; static bool quit;
static bool keys[512]; static uint32_t prevH;
struct Cmd { int frame; std::string op, a, b; };
static std::vector<Cmd> script; static size_t sp; static int frame;
static float s_lx, s_ly, s_rx, s_ry; static bool s_touch = false; static float s_tx = 0, s_ty = 0; static uint32_t s_held; static std::string pendingShot;

bool plat_init() {
    dpy = XOpenDisplay(0); if (!dpy) { fprintf(stderr, "no display\n"); return false; }
    int att[] = {GLX_RGBA, GLX_DOUBLEBUFFER, GLX_DEPTH_SIZE, 24, GLX_STENCIL_SIZE, 8, GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8, 0};
    XVisualInfo *vi = glXChooseVisual(dpy, DefaultScreen(dpy), att);
    if (!vi) { fprintf(stderr, "no visual\n"); return false; }
    XSetWindowAttributes swa; memset(&swa, 0, sizeof swa);
    swa.colormap = XCreateColormap(dpy, RootWindow(dpy, vi->screen), vi->visual, AllocNone);
    swa.event_mask = KeyPressMask | KeyReleaseMask | StructureNotifyMask;
    win = XCreateWindow(dpy, RootWindow(dpy, vi->screen), 0, 0, SCREEN_W, SCREEN_H, 0, vi->depth, InputOutput, vi->visual, CWColormap | CWEventMask, &swa);
    XStoreName(dpy, win, "San Ferro (desktop test)");
    XMapWindow(dpy, win);
    GLXContext ctx = glXCreateContext(dpy, vi, 0, True);
    glXMakeCurrent(dpy, win, ctx);
    const int rate = getenv("SF_STEP") ? std::max(10, atoi(getenv("SF_STEP"))) : 30; FIXED = 1.f / rate;
    if (const char *sf = getenv("SF_SCRIPT")) {
        FILE *f = fopen(sf, "r");
        char line[256];
        while (f && fgets(line, sizeof line, f)) {
            char op[32] = "", a[64] = "", b[64] = ""; int fr;
            if (line[0] == '#' || sscanf(line, "%d %31s %63s %63s", &fr, op, a, b) < 2) continue;
            script.push_back({fr * rate / 30, op, a, b});   // written in thirtieths of a second
        }
        if (f) fclose(f);
    }
    return true;
}
static int kidx(KeySym k) { return (int)(k & 511); }
static bool K(KeySym k) { return keys[kidx(k)]; }
static uint32_t btnOf(const std::string &s) {
    static const char *n[] = {"cross","circle","square","triangle","l","r","start","select","up","down","left","right"};
    for (int i = 0; i < 12; i++) if (s == n[i]) return 1u << i;
    return 0;
}
void plat_poll(Input &in) {
    while (XPending(dpy)) {
        XEvent e; XNextEvent(dpy, &e);
        if (e.type == KeyPress || e.type == KeyRelease) {
            KeySym k = XLookupKeysym(&e.xkey, 0);
            keys[kidx(k)] = e.type == KeyPress;
            if (k == XK_Escape) quit = true;
        }
    }
    in.debug[0] = 0;
    uint32_t h = 0;
    if (!script.empty()) {
        while (sp < script.size() && script[sp].frame <= frame) {
            Cmd &c = script[sp];
            if (c.op == "release" && (s_held & btnOf(c.a)) && !(prevH & btnOf(c.a))) break;   // at 20 a second a quick tap lands on one frame: let it be seen first
            sp++;
            if (c.op == "stick") { s_lx = atof(c.a.c_str()); s_ly = atof(c.b.c_str()); }
            else if (c.op == "rstick") { s_rx = atof(c.a.c_str()); s_ry = atof(c.b.c_str()); }
            else if (c.op == "touch") { s_touch = true; s_tx = atof(c.a.c_str()); s_ty = atof(c.b.c_str()); }
            else if (c.op == "untouch") s_touch = false;
            else if (c.op == "hold") s_held |= btnOf(c.a);
            else if (c.op == "release") s_held &= ~btnOf(c.a);
            else if (c.op == "shot") pendingShot = c.a;
            else if (c.op == "quit") quit = true;
            else { snprintf(in.debug, sizeof in.debug, "%s %s %s", c.op.c_str(), c.a.c_str(), c.b.c_str()); break; } // one game command per frame
        }
        h = s_held; in.lx = s_lx; in.ly = s_ly; in.rx = s_rx; in.ry = s_ry;
        frame++;
    } else {
        in.lx = (K(XK_d) ? 1 : 0) - (K(XK_a) ? 1 : 0); in.ly = (K(XK_s) ? 1 : 0) - (K(XK_w) ? 1 : 0);
        in.rx = (K(XK_Right) ? 1 : 0) - (K(XK_Left) ? 1 : 0); in.ry = (K(XK_Down) ? 1 : 0) - (K(XK_Up) ? 1 : 0);
        if (K(XK_space)) h |= B_CROSS; if (K(XK_c)) h |= B_CIRCLE; if (K(XK_q)) h |= B_SQUARE;
        if (K(XK_e)) h |= B_TRIANGLE; if (K(XK_j)) h |= B_L; if (K(XK_k)) h |= B_R;
        if (K(XK_Return)) h |= B_START; if (K(XK_Tab)) h |= B_SELECT;
    }
    in.pressed = h & ~prevH; in.held = h; prevH = h; in.touches = s_touch ? 1 : 0; in.tx = s_tx; in.ty = s_ty;
}
void plat_screenshot(const char *path) {
    std::vector<unsigned char> px(SCREEN_W * SCREEN_H * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, SCREEN_W, SCREEN_H, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    FILE *f = fopen(path, "wb"); if (!f) return;
    fprintf(f, "P6 %d %d 255\n", SCREEN_W, SCREEN_H);
    for (int y = SCREEN_H - 1; y >= 0; y--) fwrite(&px[y * SCREEN_W * 3], 1, SCREEN_W * 3, f);
    fclose(f);
}
void plat_swap() { static const bool memLog = getenv("SF_MEM") != 0; if (memLog) { static size_t most = 0; const auto mi = mallinfo2(); const size_t u = mi.uordblks + mi.hblkhd; if (u > most + (1 << 20)) { most = u; printf("MEM frame %d %.1f MB\n", frame, u / 1048576.0); } }
    static const int pace = getenv("SF_PACE") ? atoi(getenv("SF_PACE")) : 0; if (pace) { static double next = 0; const double now = plat_time(); if (next > now) usleep((useconds_t)((next - now) * 1e6)); next = std::max(now, next) + pace / 1000.0; }   // test: frames as far apart as they would be
   
    if (r2d::pending) r2d::flush();
    if (!pendingShot.empty()) { plat_screenshot(pendingShot.c_str()); pendingShot.clear(); }
    glXSwapBuffers(dpy, win);
}
double plat_time() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
bool plat_quit() { if (quit && getenv("SF_CREWLOG")) printf("QUIT at frame %d\n", frame); return quit; }
void plat_log(const char *fmt, ...) {
    static const char *path = getenv("SF_LOGFILE"); if (!path) return;
    static bool first = true; FILE *f = fopen(path, first ? "w" : "a"); if (!f) return; first = false;
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap); fputc('\n', f); fclose(f);
}
bool plat_fixed_step() { return !script.empty(); }
static void card(long n) { static const float mb = getenv("SF_CARD") ? (float)atof(getenv("SF_CARD")) : 0; if (mb > 0) usleep((useconds_t)(n / mb)); }   // test: a memory card this many megabytes a second fast
static FILE *asset_(const char *asset) { const char *root = getenv("SF_ASSETS"); char path[512]; snprintf(path, sizeof path, "%s%s%s", root ? root : "", root ? "/../packed/" : "packed/", asset); if (FILE *f = fopen(path, "rb")) return f; snprintf(path, sizeof path, "%s/%s", root ? root : "assets", asset); return fopen(path, "rb"); }   // squeezed, as the handheld has them (tools/squeeze.py)
void *plat_open(const char *asset) { return asset_(asset); }
long plat_pread(void *h, long at, void *into, long n) { FILE *f = (FILE *)h; card(n); return fseek(f, at, SEEK_SET) ? 0 : (long)fread(into, 1, n, f); }
void plat_close(void *h) { fclose((FILE *)h); }
void *plat_read(const char *asset, long *size) {
    FILE *f = asset_(asset); if (!f) return 0; fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET);
    void *d = malloc(n > 0 ? n : 1); if (fread(d, 1, n, f) != (size_t)n) {} fclose(f); card(n); if (size) *size = n; return d;
}
#endif
#ifndef __vita__
static std::string savePath(int slot) { const char *p = getenv("SF_SAVE"); std::string s = p ? p : "sanferro_save.dat"; if (slot == 0) s += ".auto"; else if (slot > 1) s += "." + std::to_string(slot); return s; }
static bool putSave(int slot, const void *d, int n) { std::string p = savePath(slot), t = p + ".new", b = p + ".bak"; FILE *f = fopen(t.c_str(), "wb"); if (!f) return false; const bool ok = (int)fwrite(d, 1, n, f) == n; if (fclose(f) || !ok) return false; remove(b.c_str()); rename(p.c_str(), b.c_str()); return !rename(t.c_str(), p.c_str()); }
bool plat_write_save_later(int slot, const void *d, int n) { return putSave(slot, d, n); }
bool plat_write_save(int slot, const void *d, int n) { return putSave(slot, d, n); }
int plat_read_save(int slot, void *d, int max) { const std::string p = savePath(slot); static const char *EXT[3] = {"", ".new", ".bak"}; return seal::pick(d, [&](int k) { FILE *f = fopen((p + EXT[k]).c_str(), "rb"); if (!f) return 0; const int n = (int)fread(d, 1, max, f); fclose(f); return n; }); }
void plat_clock(int t[5]) { time_t n = time(0); const tm *q = localtime(&n); t[0] = q->tm_year + 1900; t[1] = q->tm_mon + 1; t[2] = q->tm_mday; t[3] = q->tm_hour; t[4] = q->tm_min; }
int plat_battery() { return 70; }
#endif
