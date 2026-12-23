#pragma once
// Jobs for whoever isn't with you: take product to a dealer you choose, or bring in a crop. She goes on her own and texts as she does.
#include "act.h"
namespace errands {
bool active(); void open(int who); void updateModal(const Input &in, float dt); void draw();   // the page: what to sell, and who to
const char *place(int dealer); void update(float dt); bool out(int who); const char *status(int who); void cancel(int who);
void farm(int who, int front); bool blip(int who, float &x, float &z);
void save(ByteW &w); void load(ByteR &r); bool debug(const char *s);
}
