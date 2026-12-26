#pragma once
// A second pair of hands. The console has three cores for a game and this one used to do nearly everything on the first. Small jobs of pure arithmetic
// (bending bodies into their poses) are written on a list; a helper on another core starts on it while the main thread draws the city, and
// finish() joins in with whatever's left. If the helper can't be had, finish() simply does the lot, as before.
namespace par {
typedef void (*Job)(void *what, int i);
bool hire(void (*fn)()); void callBuilder(); void rest();   // somebody with one long job of their own (world.cpp's builder), called out when there's work; and a breather while you wait for them
void init();
void add(Job fn, void *what, int i);   // main thread only, never between kick() and finish()
void kick();
void finish();                         // everything added is done when this returns
bool pending();
}
