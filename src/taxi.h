#pragma once
#include "game.h"
#include "citymap.h"
#include "world.h"
#include <algorithm>
namespace taxi {
bool update(float dt, const Input &in); void drawWorld(); const char *prompt(); bool vacant(const Car &c);
bool mine(uint32_t car); bool riding(); void boarded(); bool blip(float &x, float &z); void busyButton(); void debug(); void debugRide(float x, float z);
}
void leaveCar(); void wipe();   // main.cpp: the slanted-bar cut, for jumping across town
