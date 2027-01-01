#pragma once
#include "mathx.h"
#include <initializer_list>
struct Input;
namespace walkin {
struct Show { const char *title; const char *tag[3]; bool greet; Show(const char *t = "", std::initializer_list<const char *> g = {"", "", ""}, bool gr = false) : title(t), greet(gr) { int i = 0; for (auto q : g) if (i < 3) tag[i++] = q; } };   // tags: Neato, Nyx, Val
bool start(const Show &q, float x, float z, void (*then)()); bool on(); void autoStart(bool a);
float step(const Input &in, float realDt); void place(float dt); void view(V3 &e, V3 &a); void drawWorld(float t); void hud(); bool debug(const char *s);
}
