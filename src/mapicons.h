#pragma once
// The pictures on the minimap and the big map (tools/mapicons.py draws them). They travel as the same little strings the letters did:
// mi(MI_GAS) is a pump, "Y" is still a Y.
#include "render.h"
enum MapIcon { MI_GAS, MI_BASKET, MI_PAWN, MI_GEM, MI_BANK, MI_FENCE, MI_PILL, MI_SPRAY, MI_KEY, MI_HOUSE, MI_CAR, MI_CROSS, MI_BADGE, MI_FLAME, MI_TAXI, MI_BOWL, MI_GUN, MI_SKULL, MI_VAN, MI_CASH, MI_CARD, MI_BAG, MI_NEEDLE, MI_FLAG,
               MI_BOOM, MI_STORE, MI_SHIRT, MI_SCISSORS, MI_ANCHOR, MI_TRAM, MI_LEAF, MI_FLASK, MI_DROP, MI_PIN, MI_PHONE, MI_HELI, MI_SIGHT, MI_ALERT, MI_STAGE, MI_PAW, MI_COUNT };
const char *mi(int icon);
int miOf(const char *ch);                                                    // which picture this is, or -1: it's a letter
void miAdd(VtxVec &out, int icon, float cx, float cy, float size, RGB c, uint8_t a);   // into a batch of its own
void miSolid(VtxVec &v, size_t from);                                         // plain shapes in the same batch: everything added since 'from'
void miDraw(VtxVec &v);                                                      // draws the batch and empties it
inline RGB miInk(RGB on) { return on.r * 3 + on.g * 6 + on.b > 900 ? rgb(26, 21, 18) : rgb(255, 255, 255); }   // dark on bright, white on dark

// What an icon's colour means, on both maps: what the place is FOR. The picture says which kind of place it is.
enum MapKey { MK_STORY, MK_EARN, MK_DEAL, MK_SELL, MK_SPEND, MK_FUN, MK_YOURS, MK_TROUBLE, MK_COUNT };
RGB mk(int key);        // its colour
RGB mkOff(int key);     // the same, asleep: shut for now, robbed lately, nothing to collect yet
int mkOf(RGB c);        // and back again: which group a colour is, or -1 (somebody, or a flag)
const char *mkName(int key);
