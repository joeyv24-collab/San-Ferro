#pragma once
#include "render.h"

// A duffel bag of loot. Goods (by econ index) plus dirty cash for later robberies.
struct Bag { int goods[8] = {0, 0, 0, 0, 0, 0, 0, 0}; int cash = 0; int marked = 0; };   // cash: launder at a safehouse; marked: bank bills, fence only
#include <vector>
struct CarType {
    const char *name; float len, wid, hgt;
    float top, accel, grip, steer, mass;
};
extern const CarType CAR_TYPES[];
enum { CAR_FEROCE, CAR_CABBIE, CAR_VELA, CAR_MULE, CAR_CRUISER, CAR_ENGINE, CAR_AMBULANCE, CAR_PICO, CAR_BISON, CAR_SPEEDER, CAR_JETSKI, CAR_TRAM, CAR_THUNDER, CAR_SUAVE, CAR_CROUTON, CAR_TOASTR, CAR_DAYDREAM, CAR_RAGAZZA, CAR_SOFA, CAR_VIRTUE, CAR_SHUTTLE, CAR_WAYNO, CAR_LANDLORD, CAR_NOBRAKES, CAR_MOPEY, CAR_DONOR, CAR_MIDLIFE, CAR_KNEECAP, NCARTYPES };
inline bool isBike(int type) { return type >= CAR_NOBRAKES && type <= CAR_KNEECAP; }   // two wheels (bikes.inc), and somebody you can see on top (saddle.cpp)
inline bool isPedal(int type) { return type == CAR_NOBRAKES; }                      // and no engine
// People are drawn nearly twice life size so you can read them from up there. The cars are helped along a bit too, or they'd look like toys beside them.
// CAR_TYPES is how big they really are in the street; the bodies are modelled at the size on the brochure and scaled when they're drawn
constexpr float carScale(int type) { return type >= CAR_NOBRAKES ? 1.75f : type == CAR_JETSKI ? 1.55f : type == CAR_SPEEDER ? 1.36f : type == CAR_TRAM || type == CAR_ENGINE || type == CAR_SHUTTLE ? 1.f : 1.18f; }
bool carTall(int type);   // you get in at the front, not behind the front wheel
inline bool isBoat(int type) { return type == CAR_SPEEDER || type == CAR_JETSKI; }

struct Dent { int8_t x, z; uint8_t y, d; };   // where on the body (5 cm steps), how deep (cm)
struct Car {
    Dent dent[6] = {}; uint8_t nDent = 0; uint16_t dentVer = 0;   // crash damage you can see; ver ticks when it changes
    int type = 0; int color = 0;
    float x = 0, z = 0, y = 0, vy = 0, h = 0, vx = 0, vz = 0;
    float pitch = 0, roll = 0, steerVis = 0, skid = 0, wheelRot = 0, lastH = 0; bool wheelsLive = false; float passT = 0;
    bool driven = false, air = false, lights = false, braking = false;
    float bump = 0; // last impact strength (for camera shake)
    // phase 2: damage + AI
    float health = 100, burnT = 0; bool wrecked = false, exploded = false;
    int ai = 0;            // AI_NONE / AI_TRAFFIC / AI_PURSUIT / AI_IDLE
    bool cop = false, hasDriver = false;
    int dir = 0, nextDir = -1, crewOut = 0;
    float stuckT = 0, reverseT = 0, waitT = 0, holdT = 0, sirenT = 0, lockT = 0;
    bool counted = false; // takedown already credited
    float skidPos[4] = {0, 0, 0, 0}; bool skidOn = false;
    float easy = 1;        // a racer who's letting you catch up
    bool wired = false;    // it starts when you ask it: somebody's done it already, or left the keys in
    bool locked = false; uint8_t glass = 0; float alarmT = 0;   // parked and locked; side windows gone (1 right, 2 left); the alarm's going
    int personal = -1;      // index into prop::pvs when registered
    float gunT = 0;         // recently shot by the player (wrecks then don't count as takedowns)
    std::vector<Bag> trunk; // duffel bags stashed in the trunk
    int job = 0;            // side-job tag: JT_TARGET (vigilante), JT_FIRE (firefighter)
    float fireHP = 0;       // job fire: burns without exploding until hosed down
    bool siren = false;     // player's emergency vehicle with lights on
    bool flash = false; float yieldT = 0;   // lights without the noise; and pulled over to let one past
    float panicT = 0;
    float goX = 0, goZ = 0; int goMode = 0;   // 3 cruise to a destination, 4 drive off (split up & take)
    int8_t blink = 0; float blinkT = 0;   // indicators: 1 / -1 a side, 2 both (waiting at the kerb)
    bool goFast = false, pullOver = false, hoon = false; uint8_t why = 0; float nos = 0, squeeze = 0;   // hoon: a girl told to step on it gets the same car you do, slides and nitro and all
      // AI_CREW: 0 drive to (goX,goZ) and wait there, 1 hold, 2 getaway run       // civilian driver spooked by gunfire: floors it away from you
    int jobVeh = -1;       // spawned at a job depot (noodle / Ammu-Nation vans only start their job from these)
    uint32_t id = 0;
    float yawV = 0, slip = 0, slipV = 0, drift = 0, driftT = 0, eng = 0, brk = 0, stab = 9, tap = 0, gas0 = 0, donut = 0, lock = 0, tidy = 0, nose = 0, noseV = 0, lean = 0, leanV = 0; int8_t side = 0; bool sideways = false;   // yours only: see drive() in vehicle.cpp. sideways: she's had the drift setup
    float doorA[2] = {0, 0}, doorV[2] = {0, 0}, doorHold[2] = {0, 0};   // front doors, left then right: how far open, swinging how fast, held open for how long
    float against = 0, shoved = 0;      // somebody's just run into you: that's not you asking for a slide
    float ghostT = 0;      // nobody at the wheel and still in gear
    float gripK = 1;       // tyre bite: drops in a slide or a handbrake turn, recovers over ~half a second
    bool flat = false;     // tyres shredded by a spike strip: slow and skittish until a Pay 'n' Spray
    float spin = 0;        // yaw rate from a hit (PIT manoeuvre / heavy side impact), decays
    float armor = 1;       // damage divider (armoured money trucks)
    uint8_t unit = 0;      // cop cars: 0 LCPD, 1 NOOSE, 2 FIB, 3 army
    int16_t rib = -1; int8_t ribDir = 1; float ribS = 0;   // driving along a city::drives road: which, which way, how far along
    float evadeT = 0;      // crew getaway driver: time until they re-pick an escape line
    float hopY[3] = {0, 0, 0}, hopV[3] = {0, 0, 0}, hopT = 0, hopS = 1; uint8_t hopN = 0, hops = 0;   // hydraulics: how far up the front, the back and one side are, how fast they're going, which side it is, and how many in a row
    float wheelie = 0, wheelieV = 0, crank = 0, prop = 1, fallen = 0, stand = 0, foot = 0, thrown = 0, thX = 0, thZ = 0; bool tipped = false;   // bikes: front wheel's in the air (radians), the pedals, leaning on its stand, on its side, rider's up off the seat
    uint8_t gnd[2] = {255, 255}, caps = 0; float rough = 0, clod = 0;   // tread.cpp: what the front and back wheels are on, and which hubcaps have gone
};
enum { AI_NONE, AI_TRAFFIC, AI_PURSUIT, AI_IDLE, AI_FLEE, AI_CREW, AI_GANG, AI_RACE, AI_CABLE, AI_ROUTE, AI_STORY };   // AI_STORY: story2.inc has the wheel   // AI_ROUTE: heists.cpp delivery runs (drive to goX/goZ by the rules, park)
struct CarInput { float throttle, brake, steer; bool handbrake; };

void initCars();
void updateCar(Car &c, const CarInput &in, float dt);
void driveTest(int type);   // test harness: prints how each car stops, turns and slides
void driftMap(int type); void driftHold(int type); void blockTest(int type);
void drawCar(const Car &c);
void swingDoor(Car &c, float side, float hold);   // side 1 is the driver's; it shuts itself when nobody's holding it
void armPose(bool aiming, float aimH, int gun, bool busy, bool fired, float dt); V3 armRoot(const Car &c, float aimH);   // shooting out of the window of the car you're in
void radioPose(bool on, float dial, float dt);   // is there music on, is somebody changing it
void setGuest(int where, RGB hair, RGB top);   // and somebody who isn't one of yours: 1 beside you, 2 asleep in the back, 3 wide awake in the back
void setRiders(int driver, int beside);   // which sisters are in the car you're in (-1: nobody)
void riderLook(int who, const RGB *top, const RGB *hair);   // what she looks like through a window, if she's had something dyed (0: as she came)
void updateDoors(float dt); void drawDoors(const Car &c);
void addDent(Car &c, float wx, float wz, float hit);   // world point of the blow, closing speed
void fixDents(Car &c);
void updateWheels(float dt, float cx, float cz);   // nearby cars get wheels that roll and steer
void drawWheels(); void warmCar(const Car &c); void cornerTest(int type); void hop(Car &c, float front, float back, float side = 0); void hydraulics(float dt);   // 0..1 each end, -1..1 for a side
void drawCarShadow(const Car &c); M4 bikeStance(const Car &c), bikeFront(const Car &c), stance(const Car &c);   // a bike's own frame, and its front end inside that
float carSpeed(const Car &c);       // forward speed m/s
void carCircles(const Car &c, float out[2][2], float &r);
RGB carColor(const Car &c);
void damageCar(Car &c, float amount); bool canSideways(int type); void setCat(bool in);   // somebody small on the parcel shelf
int trunkCap(int type);
