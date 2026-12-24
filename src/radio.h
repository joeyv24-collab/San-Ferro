#pragma once
#include "game.h"
// The car radio, as you see and work it (the playing is audio.cpp's): a card with what's on, a word from the sponsors, and which car has one.
namespace radio { void update(const Input &in, float dt); void draw(float dt); bool riding(); RGB tint(int station); float beat(int bar); }   // riding: there's a radio to work; tint: the station's colour; beat: 0..1, how high that bar is dancing
