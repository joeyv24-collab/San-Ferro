#pragma once
// What the wheels are running over, and what comes off them: kerbs you can feel, grass and sand thrown up behind, exhausts that cough and bang, and hubcaps that go their own way. tread.cpp
#include "game.h"
namespace tread {
void update(float dt);
void cap(Car &c, float nx, float nz, float v);   // that was a proper hit: does a hubcap come off?
void drawWorld();                                // the ones rolling about
void reset();
bool debug(const char *s);
}
