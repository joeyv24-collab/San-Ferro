#pragma once
// Tiny opt-in subsystem profiler (SF_PROF=1): accumulates avg + worst per slot and
// prints one PROF line every 150 frames. Costs one branch per slot when off.
#include "platform.h"
#include <cstdio>
#include <cstdlib>
namespace prof {
enum { P_PLAYER, P_ROB, P_CREW, P_ACT, P_PEDS, P_POLICE, P_FX, P_WEAPONS, P_ECON, P_STREAM, P_TRAFFIC, P_CARCOL, P_CARFX, P_PEDDRAW, P_PEDBUILD, P_UPDATE, NSLOT };
struct Slot { double sum = 0, worst = 0; };
inline bool on() { static int e = -1; if (e < 0) e = getenv("SF_PROF") ? 1 : 0; return e == 1; }
inline Slot *slots() { static Slot s[NSLOT]; return s; }
inline void add(int i, double t) { Slot &s = slots()[i]; s.sum += t; if (t > s.worst) s.worst = t; }
inline void frame() {
    static int n = 0; if (!on() || ++n < 150) return;
    static const char *names[NSLOT] = {"player", "rob", "crew", "act", "peds", "police", "fx", "weapons", "econ", "stream", "traffic", "carcol", "carfx", "peddraw", "pedbuild", "UPDATE"};
    printf("PROF");
    for (int i = 0; i < NSLOT; i++) { Slot &s = slots()[i]; printf(" %s %.3f/%.2f", names[i], s.sum / n * 1000, s.worst * 1000); s = Slot(); }
    printf("  (avg/worst ms)\n");
    n = 0;
}
struct Scope { int i; double t0; Scope(int s) : i(s), t0(on() ? plat_time() : 0) {} ~Scope() { if (on()) add(i, plat_time() - t0); } };
}
#define PROF_SCOPE(slot) prof::Scope prof_scope_##__LINE__(prof::slot)
