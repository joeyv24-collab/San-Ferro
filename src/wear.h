#pragma once
// Dye: a girl's own textures with the top, the legs or the hair in another colour and everything else left alone (tools/wear.py says which bit's which).
#include "render.h"
namespace wear {
enum { TOP, LEGS, HAIR, NPART };
void init(); void feed(const char *asset, const uint8_t *file, long n);   // init first, then the models
bool has(int who);                                              // she's got things that can be dyed
bool can(int who, int part);                                    // this one, on her
void set(int who, int slot, const RGB *const part[NPART]);      // slot 0: what she's wearing, 1: what she's trying on in the mirror. 0 for a part leaves it as it was made
GLuint tex(int who, int t);                                     // what to use instead of her texture t, or 0
int spilled(int who);                                            // texels that changed colour and shouldn't have (tests)
extern bool trying;                                             // the mirror's being drawn
}
