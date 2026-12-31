#pragma once
// Things they do when nobody's being them (home.cpp), indoors and out. One clip each (tools/clips.py)
enum { HA_PHONE, HA_GAME, HA_NAP, HA_ARCADE, HA_DANCEA, HA_DANCEB, HA_DRINK, HA_KIRBY, HA_PLAN, HA_YOGA, HA_PRIMP, HA_PIZZA, HA_TEXT, NHOME, HA_RIDE = NHOME, HA_RIDER, NHA };   // the last two are for hanging off a cable car, one for each side of it
int homeClip(int act);                       // main.cpp: which animation that is, or -1
namespace home { int propOf(int act); }      // what's in her hand: 0 nothing, 1 phone, 2 controller, 3 mug, 4 pizza, 5 marker
