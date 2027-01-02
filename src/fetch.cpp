#include "fetch.h"
#include "platform.h"
#include "squeeze.h"
#include <atomic>
#include <string.h>
#include <stdlib.h>
#ifdef __vita__
#include <psp2/kernel/threadmgr.h>
static SceUID sema = -1;
static void wake() { sceKernelSignalSema(sema, 1); }
static void sleepTillWoken() { sceKernelWaitSema(sema, 1, 0); }
static void nap() { sceKernelDelayThread(500); }
#else
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
static sem_t sema;
static void wake() { sem_post(&sema); }
static void sleepTillWoken() { while (sem_wait(&sema)) {} }
static void nap() { usleep(200); }
#endif
namespace fetch {
enum { ASKED = 1, HERE, TAKEN }; static const int N = 48;
struct Slot { char name[24]; void (*fn)(void *) = 0; void *arg = 0; void *d = 0; long n = 0; std::atomic<int> st{0}; };
void (*meanwhile)() = 0; static Slot slot[N]; static int used = 0; static bool helper = false;   // only the main thread adds to the list, only the reader works down it
static void run(Slot &s) { if (s.fn) s.fn(s.arg); else s.d = squeeze::open(plat_read(s.name, &s.n), &s.n); s.st.store(HERE, std::memory_order_release); }
#ifdef __vita__
static int body(SceSize, void *) { for (int i = 0; i < N; i++) { sleepTillWoken(); run(slot[i]); } return 0; }
#else
static void *body(void *) { for (int i = 0; i < N; i++) { sleepTillWoken(); run(slot[i]); } return 0; }
#endif
void begin() {
#ifdef __vita__
    sema = sceKernelCreateSema("sf_fetch", 0, 0, N, 0); if (sema < 0) return; SceUID th = sceKernelCreateThread("sf_fetch", body, 0x10000100 + 4, 0x10000, 0, 0x40000, 0); if (th < 0) return; helper = sceKernelStartThread(th, 0, 0) >= 0;
#else
    if (getenv("SF_ONECORE")) return; sem_init(&sema, 0, 0); pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 0x10000); pthread_t t; helper = pthread_create(&t, &a, body, 0) == 0;   // as little stack as the handheld gives it, so a test falls over before the handheld does if (helper) pthread_detach(t);
#endif
}
static int add(const char *name, void (*fn)(void *), void *arg) {
    if (used >= N) { if (fn) fn(arg); return -1; }
    Slot &s = slot[used]; strncpy(s.name, name, sizeof s.name - 1); s.name[sizeof s.name - 1] = 0; s.fn = fn; s.arg = arg; s.st.store(ASKED, std::memory_order_release); if (helper) wake(); return used++;
}
void ahead(const char *asset) { if (helper && used < N) add(asset, 0, 0); }   // with nobody to send, it'll be read when it's wanted, as ever
int job(void (*fn)(void *), void *arg) { return add("", fn, arg); }
bool done(int t) { return t < 0 || slot[t].st.load(std::memory_order_acquire) >= HERE; }
void wait(int t) { if (t < 0) return; Slot &s = slot[t]; if (!helper) { if (s.st.load(std::memory_order_acquire) == ASKED) run(s); return; } while (s.st.load(std::memory_order_acquire) < HERE) { if (meanwhile) meanwhile(); nap(); } }
void halt() { for (int i = 0; i < used; i++) wait(i); }
static int find(const char *a) { for (int i = 0; i < used; i++) if (!slot[i].fn && slot[i].st.load(std::memory_order_acquire) < TAKEN && !strcmp(slot[i].name, a)) return i; return -1; }
bool coming(const char *a) { const int i = find(a); return i >= 0 && !done(i); }
void *take(const char *a, long *n) { const int i = find(a); if (i < 0) return 0; wait(i); Slot &s = slot[i]; void *d = s.d; if (n) *n = s.n; s.d = 0; s.st.store(TAKEN, std::memory_order_release); return d; }
}
void *plat_load(const char *asset, long *size) { if (void *d = fetch::take(asset, size)) return d; long n = 0; void *d = squeeze::open(plat_read(asset, &n), &n); if (size) *size = n; return d; }
