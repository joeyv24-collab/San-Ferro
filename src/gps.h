#pragma once
#include "render.h"
#include <vector>
namespace gps {   // the way there
void sail(float px, float pz, float gx, float gz, std::vector<V3> &out);   // the same, for boats
void line(float px, float pz, float gx, float gz, std::vector<V3> &out, float h = -99);   // by road. h: which way you're pointing, if turning round would be a nuisance
void walk(float px, float pz, float gx, float gz, std::vector<V3> &out);                 // on foot. Ask every frame: it does a bit of the working out each time
void warm();
bool corner(const std::vector<V3> &path, float &dist, V2 &turn, V2 &where);
}
