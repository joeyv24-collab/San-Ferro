#pragma once
#include "platform.h"
// The console's own save menu: the one every game off a cartridge uses. saves.cpp decides what's asked and when; this knows how to ask the system.
// It can only put up what's in the system's own list of saves for this game, so each of ours has a label written there: the title, a line under it, a picture.
namespace sysdlg {
struct Card { char title[32], sub[64], detail[256]; int when[5]; int photo; uint32_t key; };   // photo: 0..5 (assets/slot). key: changes when anything on it does
enum Ask { CONFIRM, OVERWRITE, BUSY, DONE, TROUBLE, NOTHING };   // the system has its own words for all of these, in your language
enum Ev { WAIT, PICK, YES, NO, BACK, OVER, CLOSED, LOST };       // OVER: a message with no buttons has gone. LOST: something went wrong; it's off the screen
bool ready();                                 // is there one? The first time of asking sets it up
void ours(bool yes); bool mine(); bool settled();   // use our own copy of it instead (full screen). settled: the console's has finished getting out of the way
const char *trouble();                        // what the console said when it wouldn't, for the log and the corner of ours
bool up();                                    // it's on the screen: the frame has to be handed over with it (plat_swap)
bool label(int slot, const Card *c);          // 0: nothing there any more
bool list(bool saving, const int *slots, int n, int focus);
bool ask(Ask what, bool saving, int slot);
void hush();                                  // take down a message with no buttons
Ev poll(int &slot, bool &used);               // slot, used: with PICK
void finish(); void abandon();                // finish: wait for CLOSED. abandon: now
int strikes(); void strike(int n);            // how many times running it's been opened and never closed again. Kept on the card
void input(const Input &in, float dt);        // the console reads its own buttons; ours need telling
void draw();
}
