#pragma once
struct ByteW; struct ByteR;
namespace spot {   // the girls notice things (spot.cpp)
extern bool tips, chats; void update(float dt); void drawWorld(float t); void hud(); bool talking(); bool offering(); bool accept();   // accept: that place she just had an idea about, on the map
void autoStart(bool on); void reset(); void save(ByteW &w); void load(ByteR &r); bool debug(const char *s);
}
