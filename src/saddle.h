#pragma once
// Whoever's on the bike. There's no clip for it: hips on the seat, hands on the grips and feet on the pegs are worked out every frame for whichever
// body it is on whichever bike, so short Nyx reaches the same bars as tall Val, and the bars can turn and the pedals can go round under them.
#include "model.h"
#include "cast.h"
#include "vehicle.h"
namespace saddle {
struct Want { V3 hip, hand[2], foot[2]; float pel = 0, chest = 0, head = 0, sway = 0, look = 0, twist = 0, knee = 0.3f, toe[2] = {0, 0}; V3 elbow = {0.8f, -0.4f, -0.5f}; };   // [0] her left. Metres off the brochure, in the bike's own frame; angles in radians, forwards positive
void aim(Want &w, V3 dir, float k);                                 // right arm out along dir (the bike's frame), k: how far she's got with it
Want seat(const Car &c, int n, float t);                       // how you'd sit on it, doing what it's doing
void pose(const Model &m, BonePose &out, const Want &w, float k);    // k: one of those metres, in the model's own units
void pose(cast::Pose &out, int body, const Want &w, float k);
inline int seats(int type) { return type == CAR_NOBRAKES ? 1 : 2; }
inline M4 frame(const Car &c) { return (isBoat(c.type) ? stance(c) : bikeStance(c)) * m4scale(1 / carScale(c.type)); }   // where it is and how it's leaning, in real metres
const float SMALL = 0.90f;                                          // people are drawn big; on a bike, a bit less so
}
