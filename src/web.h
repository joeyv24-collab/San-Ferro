#pragma once
#include "act.h"
namespace web {   // the phone's browser: three sites that will take your money, and what turns up afterwards
void open(int site, bool counter); bool menu(const Input &in); void drawPage();   // menu: true = it used the buttons (O came out of a site, not off the phone). counter: you're standing in the shop
void update(float dt); void drawWorld(float t); void blips(BlipFn f); void save(std::vector<uint8_t> &d); void load(const uint8_t *&p, const uint8_t *e); bool debug(const char *s);
extern int bays; extern bool goldBlade, statue;
}
void drawGilded(float x, float y, float z, float yaw, float size);   // main.cpp: you, in gold
void drawCarCard(int type, int color, float x, float y, float w, float h, float yaw);   // main.cpp: one car, turning, in a window
