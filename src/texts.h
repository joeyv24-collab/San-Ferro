#pragma once
// The group chat. Little see-through bubbles in the bottom-right corner, like texts on screen in a film: whoever's writing gets her
// face and name on top, theirs on the left, yours on the right in orange, two at a time. Everything said is kept for the phone.
#include "game.h"
#include <stddef.h>
namespace texts {
struct Entry { int who; int day; float min; char text[96]; };
void send(int who, const char *text, float wait = 0);      // exact words; wait = seconds after the one before it
void say(int who, const char *key, float wait = 0);        // a crew callout: a stock key ("ALMOST THERE") picks a line in her own voice
void fact(int who, const char *key, float wait, const char *fmt, ...);   // your own words, logged under a key
void update(float dt); void draw(float dt); void clear();
bool showing(); void floor(float y); float top();                               // y of the highest bubble (popups and the like stay clear of it)
int count(); const Entry &entry(int back);                 // 0 = newest
int unread(); void readAll();
}
void drawFace(int who, float cx, float cy, float r, RGB bg);   // main.cpp: her real model, head and shoulders, in a circle (outside begin2D)
