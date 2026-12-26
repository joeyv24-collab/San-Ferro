#pragma once
// The law and the ambulance when they aren't after you: coffee on the bonnet, a ticket and an argument about it, a man walking a straight line badly,
// a chase that has nothing to do with you, a stretcher with a mind of its own. Little plays put on up the street from wherever you are.
struct Ped; struct Car;
namespace beat {
void update(float dt); void drawWorld(float t); void hud(float dt); void reset();
bool tri(); const char *prompt();   // TRIANGLE: help yourself to a doughnut, or get seen to
bool debug(const char *s); void shout(Ped &p, const char *t);   // anybody in the street, over their head
}
