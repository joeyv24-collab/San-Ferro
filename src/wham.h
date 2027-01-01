#pragma once
// What a hit feels like: the flash where it lands, the world catching its breath, dust where somebody comes down. wham.cpp
#include "game.h"
namespace wham {
enum { YOURS, THEIRS, BIG, METAL };   // bullets, bumpers and explosions. Not fists: how somebody takes a punch says it better than a flash does (peds.cpp, take)
void hit(V3 p, float dx, float dz, float size, int kind = YOURS);   // it landed here, going that way
void land(V3 p, float k);                                           // somebody, or something, comes down here
void landSoon(float x, float z, float k, float in);
void crash(Car &c, V3 p, float nx, float nz, float v);               // a car into something: where, which way it's thrown back, how hard
void mown(const Car &c, V3 p, float v, bool yours);                 // somebody over the bonnet
void blast(V3 p, float size);                                       // the big one: a cloud with an edge to it
void scrap(const Car &c);                                           // what comes off a car when it goes up
void drawWorld();
void kick(float dx, float dz, float k);                             // the camera's shoved that way and comes back
void bits(V3 p, float dx, float dz, int teeth, int bills);
void dizzy(V3 head, float t, float w);                              // little stars, for this frame
void floored(int n, int need = 2);                                                // you put somebody down with your hands: was that the last of them?
void slow(float secs);
float rate();                                                       // how fast time's going
float closer();                                                     // 1: where the camera usually is
void update(float real);
void nudge(V3 &eye, V3 &at);
void draw(V3 r, V3 u);
void reset();
bool debug(const char *s);
}
void rockCar(Car &c, float dx, float dz, float k); bool heldStill(); int hitFrame();   // main.cpp: the world's stopped for a hit; which frame this is
