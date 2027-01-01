#pragma once
#include "act.h"
namespace rideme {   // RIDE ME: somebody you've never met, in a car they've never cleaned. The phone app; taxi.cpp does the driving
enum Ev { HERE, ABOARD, BORED, SCARED, LOST, COPS, RUNFORIT, DONE, BAILED };
void on(Ev e); void said(int money); void update(float dt); bool keys(const Input &in); void hud(float dt);   // on: what's just happened to your ride. keys: GO ON and SHH, while he's talking
bool menu(const Input &in); void drawPage(); const char *who(); bool booked(); bool riding(); int price();
void drawFace(int f, float x, float y, float r); void save(std::vector<uint8_t> &d); void load(const uint8_t *&p, const uint8_t *e); bool debug(const char *s);
}
