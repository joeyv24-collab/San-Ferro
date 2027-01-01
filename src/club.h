#pragma once
#include "act.h"
// Running the Pink Pelican (club.cpp): who's on tonight, how far up you fill the glass, and what was in the till in the morning.
namespace club { bool yours(); bool active(); bool tri(); const char *prompt(); void update(float dt); void updateModal(const Input &in, float dt); void draw(); void drawWorld(float t); void blips(BlipFn f); void save(ByteW &w); void load(ByteR &r); void reset(); bool debug(const char *s); }
