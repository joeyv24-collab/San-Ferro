#pragma once
// 25/8, "Open an extra day.": what's on the counter at every corner shop, and the scratch cards.
#include "act.h"
namespace mart {
void open(int store, bool brand, int hits);        // up to the counter with empty hands. brand: a 25/8 (not a gas station's kiosk); hits: times you've robbed it
bool active(); bool full();                        // full: a card's out and fills the screen, so the city needn't be drawn
void updateModal(const Input &in, float dt); void draw();
void save(ByteW &w); void load(ByteR &r); bool debug(const char *s);
}
