#include "par.h"
#include <atomic>
#include <vector>
#include <stdlib.h>
#ifdef __vita__
#include <psp2/kernel/threadmgr.h>
static SceUID sema = -1;
static void wake() { sceKernelSignalSema(sema, 1); }
static void sleepTillWoken() { sceKernelWaitSema(sema, 1, 0); }
static void breathe() { sceKernelDelayThread(30); }
#else
#include <pthread.h>
#include <semaphore.h>
#include <sched.h>
static sem_t sema;
static void wake() { sem_post(&sema); }
static void sleepTillWoken() { while (sem_wait(&sema)) {} }
static void breathe() { sched_yield(); }
#endif
namespace par {
struct Item { Job fn; void *what; int i; };
static std::vector<Item> list; static std::atomic<int> left{0}, done{0}; static bool helper = false, open_ = false; static int total = 0;
// 'left' counts down from the length of the list: whoever takes it from n to n-1 owns item n-1. A helper that wakes up late finds 0, or a whole new list; both are fine
static void work() {
    for (;;) {
        int v = left.load(std::memory_order_acquire);
        do { if (v <= 0) return; } while (!left.compare_exchange_weak(v, v - 1, std::memory_order_acq_rel, std::memory_order_acquire));
        const Item &t = list[v - 1]; t.fn(t.what, t.i); done.fetch_add(1, std::memory_order_acq_rel);
    }
}
#ifdef __vita__
static int body(SceSize, void *) { for (;;) { sleepTillWoken(); work(); } return 0; }
#else
static void *body(void *) { for (;;) { sleepTillWoken(); work(); } return 0; }
#endif
void init() {
    list.reserve(1024);
#ifdef __vita__
    sema = sceKernelCreateSema("sf_help", 0, 0, 4096, 0); if (sema < 0) return;
    SceUID th = sceKernelCreateThread("sf_help", body, 0x10000100, 0x10000, 0, 0x40000, 0);   // the third user core: the first is ours, the second has the sound
    if (th < 0) return; helper = sceKernelStartThread(th, 0, 0) >= 0;
#else
    if (getenv("SF_ONECORE")) return; sem_init(&sema, 0, 0); pthread_t t; helper = pthread_create(&t, 0, body, 0) == 0; if (helper) pthread_detach(t);
#endif
}
void add(Job fn, void *what, int i) { if (open_) finish(); list.push_back({fn, what, i}); }
void kick() { if (open_ || list.empty() || !helper) return; open_ = true; total = (int)list.size(); done.store(0, std::memory_order_relaxed); left.store(total, std::memory_order_release); wake(); }
void finish() {
    if (!open_) { for (auto &t : list) t.fn(t.what, t.i); list.clear(); return; }
    work(); for (int spin = 0; done.load(std::memory_order_acquire) < total; spin++) if (spin > 400) breathe();   // the helper's on its last one
    open_ = false; list.clear();
}
bool pending() { return open_ || !list.empty(); }
}
