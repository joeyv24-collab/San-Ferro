#pragma once
#include "act.h"
namespace sideshow { void update(float dt, bool busy); void blips(BlipFn f); void hud(); bool debug(const char *s); void reset(); bool on(); float hold(const Car &c); }   // hold: how fast anybody who only wanted to get home may go towards it
