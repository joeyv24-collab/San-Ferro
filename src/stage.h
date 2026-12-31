#pragma once
#include "act.h"
// Val's stage at the Pink Pelican (stage.cpp): one set, one pole, five regulars and a man with a broom.
namespace stage { bool active(); void open(int need); int result(); bool tri(); const char *prompt(); void updateModal(const Input &in, float dt); void draw(); void drawWorld(float t); bool spot(float &x, float &z); int best(); void blips(BlipFn f); void save(ByteW &w); void load(ByteR &r); void reset(); bool debug(const char *s); }   // open: how much she needs tonight (0: nobody's counting). result: 1 she made it, 2 she didn't; asking clears it
