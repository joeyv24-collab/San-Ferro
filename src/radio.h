#pragma once
#include "platform.h"
// The car radio, as you see and work it (the playing is audio.cpp's): a card with what's on, a word from the sponsors, and the d-pad.
namespace radio { void update(const Input &in, float dt); void draw(float dt); }
