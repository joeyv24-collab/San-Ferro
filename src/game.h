#pragma once
// Shared game state for the systems that live in separate files.
#include "render.h"
#include "cast.h"
#include "vehicle.h"
#include "platform.h"
#include <vector>

static const float PLAYER_SCALE = 1.9f;   // characters drawn larger than life, CTW-style
static const float PED_RADIUS = 0.75f;

struct Player {
    float x = 3090, z = 1300, y = 0, h = PI, speed = 0, animT = 0, idleT = 0, walkW = 0;
    float health = 100, downT = 0, punchT = 0, bustT = 0, aimT = 0, steer = 0;
    float vx = 0, vz = 0;
    float cool = 0, hitDir = 0; int punchN = 0, punchKind = 0, hitN = 0, rollN = 0; float rollT = 0, rollH = 0, lungeT = 0, lungeX = 0, lungeZ = 0; bool stagger = false;   // for the animator: see animator.h
    bool squared = false; int emo = -1; float emoT = 0; int turnN = 0, oneN = 0, oneClip = 0, bitN = 0, bitClip = 0, hold = 0; float look = 0, nod = 0, lookW = 0;   // doubled back; a clip to play, whole body or waist up; somebody by the neck; where she's looking
    int pose = -1; float poseT = 0; int prop = 0;   // something she's busy with (home.h): the clip, how far in, and what's in her hand
    float stepX = 0, stepY = 0, stepZ = 0;   // getting on or off a bike: where she was, from where she is now
    int extra = -1; float extraT = 0, shrink = 0, offX = 0, offZ = 0;   // partners: a clip to play right now, and how far into a car they are
    int car = -1;
    bool passenger = false;   // riding in a crew-driven car (getaway driver)
    bool crouch = false;       // sneaking: slow, quiet, hard to spot
    float dialT = 0;           // leaning over to the radio
    bool dip = false;          // CIRCLE's down and it's not clear yet what for: the knees start to go
    bool hide = false; float hideT = 0;   // ducked down in a parked car, engine and lights off
};
extern Player P;
extern std::vector<Car> cars;
extern int money;
extern float minutes;     // time of day, 0..1440
extern int day;
void showPopup(const char *s); bool screenAt(V3 p, float &x, float &y); int lockedPed(); extern float aimPush;   // where that is on the screen (false: it's not on it); who she's got her gun on (-1)
enum { EM_CHEER, EM_LAUGH, EM_SHRUG, EM_SURPRISE, EM_WAVE, EM_CROSS, EM_THINK, EM_FLIP, NEMOTES };
void playerEmote(int e); float emoteLen(int e); bool bannerUp();   // the district's name is across the screen
inline int stickRep(float v, float &rep) {   // the stick as a D-pad: one row straight away, a breath, then a row at a time for as long as it's held
    if (fabsf(v) < 0.6f) { rep = 0; return 0; } const int d = v > 0 ? 1 : -1; if (rep == 0) { rep = 0.3f; return d; } if ((rep -= FRAME) > 0) return 0; rep = 0.11f; return d;
}
struct TapHold { float t = -1; bool done = false;   // one button, two jobs. 1: it was a tap (when it's let go). 2: it's a hold (the moment it's been down long enough, once)
    int step(bool press, bool held, float dt, float need) { if (press) { t = 0; done = false; } if (t < 0) return 0; if (held) { t += dt; if (!done && t >= need) { done = true; return 2; } return 0; } t = -1; return done ? 0 : 1; }
    bool thinking() const { return t >= 0 && !done; } };
void bodyClip(Player &p, const char *clip, bool whole = false);   // play one of the clips in animator.h on her: from the waist up while she carries on, or all of her
bool playing();            // not wasted, not busted
float cameraHeight();      // world-space height of the camera eye
extern V3 hudEye;          // and all of it, this frame
float cameraYaw();
void star2D(float cx, float cy, float r, RGB c, uint8_t a);   // HUD star shape
void drawCrewBody(const Player &p, RGB tint, bool gun, int weapon, bool down, int who = -1);
extern int g_quality;   // 0 = full, 1/2 = auto-reduced when the frame rate sags (draw distances and crowd size); see main loop
extern float crewDrawScale;
void debugTeleport(float x, float z);   // test harness: tp with streaming
void debugEnterCar(int idx);
void shakeCamera(float amount); void hitPause(float seconds);   // the world holds still for a blink
Car *carById(uint32_t id);
int addCar(const Car &c);         // returns index, assigns id
void removeCar(int i);
void hurtPlayer(float dmg, float fromX, float fromZ, float knock);
void word(V3 at, const char *s, RGB c, float size = 3.4f);   // a comic-book word in the street

// ------------------------------------------------ pedestrians
enum PedState { PED_WALK, PED_FLEE, PED_DOWN, PED_DEAD, PED_COP_CHASE, PED_COP_RETURN, PED_WANDER_OFF, PED_CROSS, PED_IDLE, PED_GANG,
                PED_CALL, PED_FIGHT, PED_HANDSUP, PED_HELD, PED_SCENE };   // witness phoning it in / a civilian who fights back / hands up at gunpoint
struct Ped {
    int purse = 0; bool thud = false, koed = false; uint8_t turns = 0; float airT = 0.4f;   // what falls out of them when they come down; they're about to; seeing stars
    float jamT = 0, sideT = 0, sideA = 0, jamX = 0, jamZ = 0;   // walking into something: how long, and which way round it
    int tac = 0; float tacT = 0, coverX = 0, coverZ = 0, duck = 0;   // gunfights: what they're up to, for how long, where the cover is, how far they're crouched
    float x, z, y, h, speed = 0, animT = 0, stateT = 0;
    float vx = 0, vz = 0, vy = 0, lie = 0;
    int state = PED_WALK, dir = 0, look = 0;
    bool cop = false; uint32_t copCar = 0;
    float fleeX = 0, fleeZ = 0;
    float hp = 40, shootT = 0;
    bool swat = false;
    // ambient life / animation (peds.cpp)
    float hitT = 0, cowerT = 0, lastHp = 40, gx = 0, gz = 0;
    float dogX = 0, dogZ = 0, dogH = 0, dogSp = 0, dogPh = 0;
    int act = 0; bool dog = false;
    // gang members (gangs.cpp): hang around a post; fight when their gang is hostile or they're hit
    int gang = -1; int post = -1; float postX = 0, postZ = 0; bool alert = false; uint8_t weapon = 1;
    // civilian life (peds.cpp): witnesses, tough guys, muggings
    bool tough = false, armed = false, mugged = false; float miffT = 0; bool notYou = false;   // miffT: a gangster you've barged once already
    float hearT = 0, hearX = 0, hearZ = 0;   // somebody went psst
    float callT = 0, callStars = 0, callAdd = 0, callX = 0, callZ = 0, aimHold = 0;
    uint8_t unit = 0;   // cops: 0 LCPD, 1 NOOSE, 2 FIB, 3 army (CTW's ladder)
    float fireT = 0; uint8_t burnBy = 0; int cutId = 0;   // on fire, and whose fault that is; the last swing that reached them
    float big = 1; uint8_t foe = 0; float shieldT = 0, hurlT = 0, roofY = 0;   // 1 a runner with a bat, 2 behind a shield (shieldT: it's down for that long), 3 up on a roof with a crate of bottles
    uint8_t ev = 0;     // 1: the purse snatcher (events.cpp): never stops running from you
    float hs = 1e9f;    // drawn heading: eases toward h so snap turns read as a turn
    float downT = 0, punchT = 9, air = 0, headTurn = 0; uint8_t fall = 0, punchN = 0;   // how long they've been down, which way they went (0 back, 1 front, 2 shot; and from a punch: 3 spun round, 4 off their feet, 5 stood there a second first), last swing
    float takeT = 9; uint8_t take = 0; bool gone = false;   // off home, whatever he was in the middle of: not there next frame
    bool snap = false, fell = false;   // the punch they're taking: how long ago, which clip, and it's only just landed
    float stunT = 0, windT = 0, kx = 0, kz = 0; uint8_t daze = 0; bool flung = false, paid = false;   // fists (peds.cpp): seeing stars, winding one up, being shoved, how many they've taken, sent flying by you
    int was = 0; float heldT = 0, bargeT = 0, outT = 0, outS = 1; bool back = false, sleepy = false; uint32_t outCar = 0;   // moves.cpp: by the neck and for how long, being walked backwards, asleep; knocked aside; climbing out of a car
    uint16_t sc = 0; int8_t full = -1, upc = -1; uint8_t hands = 0; bool medic = false; float clipT = 0, goX = 0, goZ = 0, goSp = 0, wantH = 1e9f, lift = 0, inT = 0;   // beat.cpp: whose play they're in, what they're doing in it, what's in their hands, where they're off to, lying on something, getting into a car
    cast::Memo memo;
};
namespace peds {
int calling(); void hangUp(); void allCall(); int hear(float x, float z, float r);                  // people on the phone to the cops right now; and they all put it down
extern std::vector<Ped> list;
void update(float dt);
void draw();
void drawShadows();
void ejectDriver(const Car &c, bool cop);    // carjacking: driver hops out
void flung(float x, float z, float vx, float vz);
void spawnCops(Car &c, int n); Ped &extra(float x, float z); void outOf(Ped &p, Car &c, float side);   // somebody for beat.cpp to direct; and one leg out of a car
void flingPed(Ped &p, float vx, float vz, float up, bool dead); void shove(Ped &p, float dx, float dz);      // both hands in the back: flat on their face, and into whoever's in the way
void toSleep(Ped &p);                         // out cold for a good while
void scare(float x, float z, float r);       // nearby peds run away
bool reportCrime(float x, float z, float stars, float add);   // a civilian who saw it pulls out their phone (stop them and it never gets called in)
void aimedAt(int idx);                       // the player has a gun on this ped this frame (hands up / mugging)
bool nearestFighter(float x, float z, float r, float &hx, float &hz);
extern float debugMugT;
extern int debugLineup; extern float debugLineupH;
bool unarmedFighterAt(float x, float z);
bool subdue(float x, float z);             // a partner floors a civilian brawler (no crime)   // a civilian swinging at you (for the crew)
enum { HIT_NONE, HIT_JAB, HIT_FLOOR, HIT_COUNTER };
int punch(float x, float z, float h, int kind);   // 0/1 a jab, 2 the big one, 3 at a run. Returns HIT_*
void forceFall(int how); int standing(float x, float z, float r);    // how many round here still mean it
int punchTarget(float x, float z, float h, bool steer, float reach);   // who you'd mean, or -1
struct Blow { float reach, arc, dmg, fling, up, side; bool sharp, heavy; int id; };   // half the sweep; what it does; which way the edge was going (+ her left); id: nobody gets the same swing twice
struct Hurt { int n = 0, dead = 0, floored = 0, blocked = 0; }; Hurt hack(float x, float z, float h, const Blow &b); bool blocks(const Ped &p, float dx, float dz); void burn(float x, float z, float r, float secs, int by);
void clearCops();
void build();   // poses the crowd; draw() puts it on the screen
void drawFixture(float x, float z, float h, uint32_t look, float lie = 0, bool handsUp = false, int kind = 0, int act = -1, float y = -999);
void hose(float x, float z, float h, float range);   // fire-engine water knocks people over
bool nearestCop(float x, float z, float r, float &cx, float &cz);
Ped &spawnThief(float x, float z);
bool spawnThrower(float x, float z, int gang, float r); bool rooftop(float x, float z, float r, float &ox, float &oz, float &oy, float &h); Ped &spawnGang(float x, float z, int gang, int weapon);   // gangs.cpp hands these out
}
// ------------------------------------------------ traffic
namespace traffic {
void update(float dt);                       // spawning/despawn + AI driving for all AI cars
void initLane(Car &c);                       // snap a freshly placed car onto its lane
CarInput racer(Car &c, float dt, float k); CarInput autopilot(Car &c, float dt);        // test harness: drive the player's car
bool laneSpawn(float minR, float maxR, Car &out, bool drives = false);   // drives: off-grid roads will do too
int signal(int ix, int iz, int axis);        // 0 red, 1 green, 2 yellow; axis 0 = north-south
void drawSignals(float cx, float cz); extern int lightsMet, lightsRun;
void panic(float x, float z, float r);       // gunfire: nearby civilian drivers flee
}
// ------------------------------------------------ police
const float CAM_PITCH = 1.15f;   // ~66 degrees down, Chinatown Wars style. Only a landmark can tip it.
// creeping about: how much noise you make, the two lock games, and getting an arm round somebody's neck
namespace moves {       // moves.cpp: grabbing people, sliding over bonnets, shouldering through, bailing out
void control(Input &in, float dt);   // before she moves: takes the buttons it wants
bool holding(); bool standoff();     // got somebody by the neck; nobody dares shoot
bool sliding(float dt);              // on her way over a car
void bail(Car &c); void cancel(); void drawHUD(); bool debug(const char *s);
}
void emoteOff();
namespace wires {   // hotwiring: wires.cpp
void start(uint32_t car, bool fancy); bool on(); uint32_t car(); void quit(); int wrong(); int update(float dt, const Input &in); void draw(); float busyFor(); bool debug(const char *s);
}
namespace sneak {
void update(float dt, const Input &in);     // on foot, once a frame
float noise();                              // how far off you can be heard right now, metres
void bang(float r);                         // something louder than footsteps just happened here
bool busy();                                // a lock has your hands: no walking, no shooting
int result();                               // once, when a game ends: 1 open, 2 did it the loud way, 3 gave up
void startLock(int pins, float x, float z); void standAt(float x, float z);   // standAt: where to kneel, so she isn't picking it from inside the wall
void startJim(uint32_t car, float side);
bool jimming(); void quit();
const char *clip(float &t);                 // what her body should be doing, or 0
bool canWhistle(); float whistleAge();
bool whistled(float &x, float &z);          // true for the frame you whistle
void drawHUD();
bool debug(const char *s);
}
namespace look { void update(float dt, float yaw, float &wantH, bool car, float speed, bool calm, float ax, float az); float pitch(); float shiftX(); float shiftZ(); void snap(); void want(bool on); const char *prompt(); }   // where the camera ought to be to see the good stuff
namespace cine { bool on(); float letterbox(); void update(float dt, const Input &in, bool busy); void view(V3 &eye, V3 &at); void hud(); }   // the film camera, when somebody else drives
namespace police {
bool hidden();                               // ducked and nobody saw you do it
int stars();
float heat();
void crime(float minStars, float add, float x, float z, bool needWitness);
void copCarWrecked();
void update(float dt);
void reset();
bool copSees(float x, float z, float r);
int takedownsNeeded();
int takedownsDone();
bool probation();
void clearUnseen();                          // Pay 'n' Spray
void updateAir(float dt);                    // chopper (4+ stars) and roadblocks (3+)
void drawAir(float t, float night);
void shotAt(float x, float z, float h, float range, float dmg);
bool heliOn();
bool heliBlip(float &x, float &z); bool heliAt(float &x, float &y, float &z);
// GTA 6 police memory: what they've got on you (icons under the stars) + a heat zone that lingers after you lose them
enum { ID_LOOK, ID_CAR, ID_PARTNER, ID_FACE, NIDS };
bool idMatch(int k);                         // that icon is lit: you still match what they have
bool idKnown(int k);                         // they have it at all (lit or crossed out)
bool heatZone(float &x, float &z, float &r, float &left);
bool searchArea(float &x, float &z, float &r);           // while they hunt for you: the red perimeter   // lingering heat after the stars drop
float suspicion();                           // 0..1: a cop's taking a long look at you (zone / plate match)
void forgetCar(uint32_t id);                 // Pay 'n' Spray: new paint, the plate's no longer a match
void setTracker(float sec);                  // stolen vehicle tracker: they know where you are
void setKnown(float sec);                    // your face is on file (unmasked robbery)
float known();
void incognito();                            // masked: lose the mask out of sight, shed a star
void distract();                             // a crew member draws them off
void tickKnown(float dt);
bool seen();                                 // a cop (or the chopper's light) has eyes on you right now
bool searching();                            // wanted but unseen: they're combing the area
float unseenTime();
void chaseTarget(const Car &c, float &tx, float &tz, bool &live);   // where a pursuer heads (you, or the search)
}
// ------------------------------------------------ weapons
namespace weapons {
enum { W_FISTS, W_PISTOL, W_SMG, W_SHOTGUN,   // these four are where old saves think they are
       W_MAGNUM, W_RIFLE, W_MINIGUN, W_ROCKET, W_FLAME, W_GRENADE, W_MOLOTOV, W_KATANA, W_BAT, W_MACHETE, W_SAW, W_GOLF, W_BREAD, NW, PICK_HEALTH = 99 };
enum { K_FIST, K_GUN, K_THROW, K_BLADE };     // what you do with it. A blade is anything you swing; its ammo is 1: you've got it
extern const uint8_t KIND[NW], ORDER[NW]; inline int kind(int w) { return KIND[w]; } inline bool isGun(int w) { return KIND[w] == K_GUN; } inline bool armed(int w) { return KIND[w] == K_GUN || KIND[w] == K_THROW; }   // ORDER: the way they go round when you flick through them
bool heavy(int w);         // takes both hands
enum { BY_PLAYER, BY_COP };
struct Def { const char *name; float dmg, rate, spread, range; int pellets, pickupAmmo; bool autoFire; RGB col; };
extern const Def DEFS[NW];
// ammo is everything you've got for a gun; mag is how much of that is in it (-1: nobody's looked yet, so it's full). Only ammo goes in the save
struct Inventory { int cur = W_PISTOL; int ammo[NW], mag[NW], had[NW]; Inventory() { for (int i = 0; i < NW; i++) { ammo[i] = had[i] = 0; mag[i] = -1; } ammo[W_PISTOL] = 48; ammo[W_KATANA] = 1; } float cool = 0; int reW = 0, reK = 0; float reT = 0, wait = 0, clipT = 0; };
int magSize(int w);
bool trigger(bool want);   // the player's finger: true if this one goes off. An empty gun reloads itself
void spent();              // ...and it did
bool reload();             // TAP SQUARE. False: nothing to do
void hands(bool free);     // every frame: rolling, on the floor or half in a car, nobody's changing a magazine
int reloading(float &clipT, float &k);   // which gun (0: no), where the animation is, 0..1 how far along
extern Inventory inv;
// fire weapon w from (x,z) at height y toward angle h; ignoreCar = id of the shooter's own car
void fire(int w, float x, float z, float y, float h, int by, uint32_t ignoreCar, float extraSpread = 0);
extern float focus;   // 0..1: how settled your aim is on this one target
bool clearShot(float x0, float z0, float x1, float z1, float y);
int autoTarget(float x, float z, float h, float range);  // ped index or -1
void cycle(int dir);
void update(float dt);
void draw();
void spawnPickup(float x, float z, int type, int amount, uint32_t key);
void drawPickups(float t);
void reset();
}
// ------------------------------------------------ everything you swing or throw, and what burns afterwards (arms.cpp)
namespace arms {
void melee(const Input &in, float dt, bool down, bool rolling, float mag, float want, bool steer); void lob(const Input &in, float dt, bool down, bool stick, float aimH, float aimMag);
void update(float dt); void drawWorld(); void hud(); void reset();
void toss(int w, V3 from, float tx, float tz, int by, float t = 0); void special(int w, float x, float z, float y, float h, int by, uint32_t ignoreCar);   // a bottle or a grenade to there; a rocket or a tongue of flame that way
void blast(V3 p, float r, float dmg, int by); void ignite(float x, float z, float r, float secs, int by); bool burning(float x, float z, float r);
bool swat(float x, float z, float r, bool go);   // send back anything thrown at you that's about to arrive
struct Mate { bool on = false, hit = false; float t = 0, chain = 0; int step = 0; }; bool mate(Player &p, int w, Mate &m, float dt, bool go); float bladeReach(int w);   // a sister swinging something; true when it lands
bool parry(float x, float z);          // a bullet on its way to you from there: did it meet the sword?
bool ready();                          // still squared up from the last swing
bool sawing(); int side(); float topSpeed(float want); int spree(); int bestSpree(); void onDown(float x, float z);   // side: which way the last swing went
void save(std::vector<uint8_t> &d); void load(const uint8_t *&p, const uint8_t *e); bool debug(const char *s);
}
// ------------------------------------------------ goods economy (CTW dealing, with goods)
namespace econ {
enum { NGOODS = 8, NDEALERS = 48, NCAMS = 100, NDRUGS = 4, G_WEED = 6, G_CRYSTAL = 7 };   // 0-3: street product (dealers); 4-5: electronics + jewelry (fences); 6-7: home-made (farm.cpp; dealers buy, never sell)
inline bool fenceGood(int g) { return g == 4 || g == 5; }
inline int tradeGood(int row) { return row < NDRUGS ? row : row + 2; }   // the six rows of a dealer's list
extern float glut[NDEALERS]; extern int glutDay; void soldHome(int d, int n);   // sell one dealer too much home-made and he pays less until it clears
struct Good { const char *name; int base; RGB col; };
extern const Good GOODS[NGOODS];
struct Dealer { float x, z, h; int district, sells, prefers, extra; bool found; uint32_t look; };
struct Mail { int dealer, good; float mult; bool cheap; int expiresDay; float expiresMin; bool read; char text[72]; };
extern std::vector<Dealer> dealers;
extern std::vector<Mail> mail;
extern int stash[NGOODS];
extern int stashMarked;                  // marked bank bills kept in the safehouse stash (shared by every safehouse, CTW-style)
// duffel bags: each crew member carries up to MAX_CARRY bags of BAG_CAP goods
enum { MAX_CARRY = 2, CREW = 3 };
extern int bagCap;                       // 25, upgradable later (CTW's holdall upgrade)
extern std::vector<Bag> carry[CREW];     // per character; [who] is the one you control
extern int who;
std::vector<Bag> &mine();
int have(int g);                         // units of good g across your bags
bool addGoods(int g);                    // into a bag with room (grabs a new bag if allowed)
bool addTo(std::vector<Bag> &bags, int g);   // the same, for whoever's bags those are
bool takeGoods(int g);
int capacity();
int units(const Bag &b);
int value(const Bag &b);                 // street value: goods at base price + cash
int valueCarried();
void tidy(std::vector<Bag> &v);          // drop empty bags
extern bool camDead[NCAMS];
void init();
void update(float dt);
int nearDealer(float x, float z, float r);
int sellPrice(int dealer, int good);   // dealer sells to you; 0 = not stocked
int buyPrice(int dealer, int good);    // dealer buys from you
int carried();   // units across your bags
float cameraDiscount();
int camerasDestroyed(); void breakCameras();
int camerasNear(float x, float z, float r);
float rayCamera(float x, float z, float dx, float dz, float maxT, int &idx);
void destroyCamera(int i);
void finishDeal(int dealer, int value);   // raid roll
void drawWorld(float t);
int gangOf(int district, const char **name);
void tickDealersFound();
}
// ------------------------------------------------ property: safehouses, garages, Pay 'n' Spray, dealership
namespace prop {
struct House { const char *name; float sx, sz; int price; bool garage; float x, z, gx, gz; bool owned; };
struct Spray { float x, z; bool vertical; };
struct PV { int type, color, house; bool out, alive; uint32_t carId; std::vector<Bag> trunk; bool sideways = false; };   // personal (registered) vehicle
extern std::vector<House> houses;
extern std::vector<Spray> sprays;
extern std::vector<PV> pvs;
extern float dealershipX, dealershipZ;
extern int soldToday, soldDay;
void init();
void update(float dt);
void drawWorld(float t);
int slots();                 // total garage spaces owned
int freeSlots();
int atHouse(float x, float z), atGarage(float x, float z), atSpray(float x, float z);
bool atDealership(float x, float z);
int registerCost(int type);
int sellValue(int type);
void spawnPV(int i, float x, float z, float h);
bool save(int house, int slot);   // slot 0: the autosave's, 1 and up: yours
enum { SLOTS = 9 };
struct Peek { bool used; int money, bank, day, who, house, district, cat, pct, bytes; float minutes; uint32_t seq; int when[5]; uint32_t learnt; };   // the label on the box
bool peek(int slot, Peek &p); int newest(); int progress(); extern int mySlot;   // the slot you last used yourself
void autosave(int house); void tick(float realDt); int minutesOut(); extern int written; extern float savedT;   // savedT: show the little disk
bool load(int slot);
int lastHouse();
}
// ------------------------------------------------ money: pocket cash (lost when wasted/busted) vs the bank (safe)
namespace ledger {   // where the money comes from and goes: one tag per change, a page a week
enum { DEALS, HEISTS, JOBS, TAKINGS, STREET, PRODUCT, SUPPLIES, WAGES, PROPERTY, CARS, STYLE, TROUBLE, OTHER, LUCK, NCAT };   // new ones go last: books are saved by number
extern int latest;   // what the last money was about
void tag(int cat); void update(); void drawPage(float x, float y, float w, float h); void card(float dt); bool slip(); void flip(int d); bool debug(const char *s);
}
namespace wallet {
extern int bank;
void dropCash(float x, float z, int n);      // a pile of bills on the ground anyone can grab
const int CAP = 50000;                       // what one person can carry in their pockets; the bank has no limit
extern int pocket[4];                        // each crew member's own cash (the active one's lives in `money`)
int earn(int n);                             // into your pocket up to CAP; the rest drops as a cash pile anyone can grab
void switchTo(int from, int to);             // character swap: pockets go with the person
int total();                                 // pocket + bank
bool pay(int n);                             // shops take cards: pocket first, then the bank; false if you can't cover it
void charge(int n);                          // fines/bail: as much as you have, never below zero
void init();
bool update(float dt, const Input &in);      // ATMs (triangle)
void drawWorld(float t);
const char *prompt();
bool nearestATM(float x, float z, float &ax, float &az);
int atmCount(); void atmPos(int i, float &x, float &z);
bool venmooOK(int dealer);                   // some dealers are cash only
void venmooDone(int dealer, int bought, int sold);   // receipt + paper trail
float trailRisk();                           // extra raid chance from the paper trail
bool debug(const char *s);
}
// ------------------------------------------------ menus + PDA
namespace ui {
bool active(); bool covers(); void mapList();
void openPDA(); void setTab(int t); void openWeb(int site, bool counter);   // straight to a page of the phone's browser; counter: you're in the shop itself
void openHouse(int h);
void openBuyHouse(int h);
void openGarage(int h);
void openSpray();
void openTrade(int d);
void openDealership();
void openTrunk(uint32_t carId);
void openCrewBags(int member);
void openSaves(int house);   // the save menu
float complete();                        // how much of San Ferro you've had, 0 to 1
void openStash();                        // straight to the stash box (safehouse rooms)
void update(const Input &in);
void draw();
extern bool waypoint; extern float wpX, wpZ;
bool wasTrading();   // once, after you've been dealing
}
// ------------------------------------------------ the save menu (saves.cpp), the way a handheld used to do it
namespace saves {
bool vitas(); void useVitas(bool yes);   // which of the two it'll be
bool system();   // the console's own menu is doing the asking: keep drawing whatever's behind it
void open(bool saving, int house);
bool update(const Input &in);            // true: it's shut
void draw(); void shut();
int picked();                            // loading: the slot, -1: start again from nothing, -2: backed out
}
// ------------------------------------------------ side jobs
enum { J_TAXI, J_VIG, J_FIRE, J_MED, J_NOODLE, J_AMMU, NJOBS };
enum { OLD_NJOBS = 4 };   // saves before phase 6 hold 4 job records
enum { JT_TARGET = 1, JT_FIRE = 2, JT_AMBUSH = 3 };
namespace jobs {
extern int best[NJOBS];
bool update(const Input &in, float dt, float camYaw);   // true if it used SELECT
bool active();
void cancel();
bool gold(int j);
int goldMark(int j);
const char *name(int j);
const char *perk(int j);
float maxHealth();
const char *prompt();
int markers(float *xz, RGB *col, int max);
bool depot(int i, float &x, float &z, RGB &c, const char *&ch);
bool depotSpot(float x, float z, float r);   // a work vehicle parks here: keep everybody else's car out of it
void drawWorld(float t);
void drawHUD();
void addTimeForTest(float s);
}
// ------------------------------------------------ robberies
namespace rob {
// store types; interiors are real rooms carved into the city (roof cut away for the camera)
enum { GAS, MART, PAWN, JEWEL, BANK, NTYPES };
struct Layout {
    int type;
    float x, z;          // door centre, on the line between sidewalk and lot
    float h;             // outward direction (towards the street)
    float w, d;          // room width (along the street) and depth (into the lot)
    float floorY;
    bool back = false; float bx = 0; int side = 1;   // a locked staff door in the back wall (its middle), and the alley round to it: +1 right, -1 left
    V3 at(float lx, float lz, float y = 0) const {   // local (right, out) -> world
        float fx = sinf(h), fz = cosf(h), rx = cosf(h), rz = -sinf(h);
        return {x + rx * lx + fx * lz, floorY + y, z + rz * lx + fz * lz};
    }
};
extern int robbed, cleanJobs;   // cleanJobs: in, out, and nobody any the wiser
void toggleMask();
int shoutJob(); bool canShout(); float shoutAge(const char *&txt);   // L inside a shop: 0 nothing, 1 starts the robbery, 2 gets them down, 3 just yells; how long ago she last did, and what
extern bool maskOwned, maskOn;
void init();
int layoutCount();
const Layout &layout(int i);
bool blocksLot(float x0, float z0, float x1, float z1);   // world gen: keep buildings out of store rooms
void update(float dt, const Input &in);
const char *clip(float &t);         // what she should be doing with her hands, or 0
bool consumedTriangle();           // this frame's triangle press was used by a robbery interaction
bool sneaking();                   // the quiet way's on: its own HUD's up
bool controlsLocked();             // safe-cracking: the sticks belong to the dial
bool hostageHeld();                // cops hold fire, you move slowly
void onShot();
void shotAt(float x, float z, float y, float h, float range, float dmg);   // player bullets vs staff, cameras, cases
void punchAt(float x, float z, float h);
bool active();                     // a robbery is under way
void cancel();
int bankCash();                    // safehouse: launder dirty cash (not marked bills)
void drawWorld(float t);
extern float maskT; void drawMask(int who, V3 headLo, V3 headHi, V3 fit, float on);   // rubber animal heads, one each
void drawHUD();
const char *prompt();
bool blip(int i, float &x, float &z, RGB &c, const char *&ch);
void debugGoto(float &x, float &z, int type); void debugCalm(); void debugBack(float &x, float &z, int n);
bool debugLocal(float lx, float lz, float &x, float &z);   // test harness: nearest store's local frame
bool hostileNear(float x, float z, float r, float &hx, float &hz);   // staff shooting at us
bool inActiveRoom(float x, float z);
bool doorPoints(float &ox, float &oz, float &ix, float &iz);
bool coverSpot(int slot, float &x, float &z, float &h);      // where a partner stands to hold the room
void debugCode(); void debugStores();
int count();
struct Look { bool near, inside, armed, robbing, hostage, safeOpen, cracking, alarmOff, tapes, backOpen, picking, atSafe; int type, till, clicks, clean, drawers, trolleys, store; bool cam, filmed; float eta, arm; };   // how it's going, for the lessons
enum { PT_CLERK, PT_HOSTAGE, PT_TILL, PT_ALARM, PT_DESK, PT_BACK, PT_SAFE, PT_DOOR, PT_GUARD, PT_DRAWER, PT_NOTE, PT_CAM, PT_VAULT };
bool shutNow(int store); int passing(float x, float z, float r);   /* the nearest one open for business, -1: none */ void look(Look &o); bool point(int what, int n, V3 &p); bool openNow(int store); bool fenceSpot(int i, float &x, float &z); void fresh(int store); void stageBank(int store); void wrap(); extern bool vaultKey, lulled; bool clerkDead(); extern bool doug;   // doug: tonight he does the talking (story.cpp). point: where the n-th of them is
// armoured truck deliveries (heists.cpp drives the real truck): the vault is open while it's parked out front
bool crewWaitSpot(float &lx, float &lz);
bool crewLootSpot(float x, float z, float &lx, float &lz, int &kind, int &idx);   // nearest thing a partner can bag
float crewLootTime(int kind);
bool crewTake(int kind, int idx, std::vector<Bag> &bags, char *what, int n);
int deliveryDue(float x, float z, float r, float soonMin);   // a bank near (x,z) whose truck is due within soonMin game minutes (claims the slot)
void truckParked(int store, bool on, bool tailed);          // on: vault open (tailed: you know the drop - fatter trolleys)
void cancelDelivery(int store);                            // truck hijacked / spooked: no delivery this slot
void frontRoad(int store, float &x, float &z, float &h);   // where a truck pulls up
const char *storeName(int store);
}
// ------------------------------------------------ gangs, turf + hideouts (gangs.cpp)
namespace gangs {
enum { NGANGS = 6, CREW_TURF = 6 };
RGB color(int g);
const char *name(int g);
int owner(int district);                      // gang index, or CREW_TURF once you've taken it
bool hostile(int g, float x, float z);        // will their members open fire on sight here?
int angry(); void calm();                     // how many crews are after you; and everybody gets over it
void provoke(int g);                          // you hit one of theirs
void onKill(const Ped &p);
bool hostileNear(float x, float z, float r, float &hx, float &hz);
float priceMod(int district, bool youSell);   // dealing: your turf pays better
void onDeal(int district, int value);         // selling on someone else's turf has consequences
int hideoutCount();
const rob::Layout &hideout(int i);
bool blocksLot(float x0, float z0, float x1, float z1);
bool crewLootSpot(float x, float z, float &lx, float &lz, int &kind, int &idx, int taken = -1);   // the hideout you're in: the nearest thing a partner could bag, but not the one the other's on
bool crewTake(int kind, int idx, std::vector<Bag> &bags, char *what, int n);
bool den(float x, float z, float r, V3 &p); bool safeAt(V3 &p);   // a hideout nobody's told you about; and the safe in the one you're in
bool safeLeft();                              // and the one thing in it she can't
void mapInfo(int district, RGB &c, const char *&name);
const char *hideoutName(int i);
int hideoutGang(int i);
void hideoutRoad(int i, float &x, float &z);                // where a supply van pulls up
void shipment(int i);                                       // a van you tailed dropped a fresh load: restocked + double score
int product(int g);                                         // the good a gang moves
}
// ------------------------------------------------ the crew (phase 5)
namespace crew { void debugSwap(int t); void march(int i, float x, float z, float h, float sp); }
namespace story { bool onMap(int icon); void unpack(bool on); enum { U_ROB, U_DEAL, U_STAGE, U_JOBS, U_RACE, U_SNEAK, U_CAT, U_SPRAY, U_GUNS, U_TURF, U_DEN, U_COP, U_LAB, U_BOAT, U_PIT, U_BANK }; bool open(int what); void sold(int n); bool lawless(); bool asCat(); bool upHigh(); void backdrop(); bool saints(); bool halfPrice(); bool noFees(); bool favor(); void carSold(uint32_t id); bool lesson(); bool harness(); }   // has the story got that far yet? and: that much not-oregano just went
namespace controls { void apply(Input &in, float dt); uint32_t phys(uint32_t job); const char *label(uint32_t job, bool driving); bool sprintToggles(); void glyphs(bool game); }
namespace guide {   // HOW TO: every racket in town, a step at a time (guide.cpp)
extern uint32_t done, offered; int count(); bool on(); void start(int lesson); void watch(); extern float cardLow; void card(const char *name, RGB c, int key, const char *t, int k, int n, int state, float slide, float skip, const char *foot); void arrow(V3 p, RGB c, float t); void update(const Input &in, float dt); void draw(); bool menu(const Input &in); void drawPage(); bool debug(const char *s);
}
namespace flow { float boost(const Car &c); bool active(); }
namespace tutorial { bool cardUp(); extern unsigned mask; bool finished(); void update(const Input &in, float dt); void draw(); }
namespace wheels {   // what stops time: SQUARE held = weapons, D-PAD RIGHT = crew, D-PAD DOWN in a car = radio
bool active();
void takeOut(int w); int other();   // put that in her hand, properly; and what a tap of SQUARE would swap to
int page();   // 0 none, 1 weapons, 2 crew, 3 radio
void openWeapons(); void openCrew(); void openRadio(); extern int used;   // bit 0: picked something on the weapon wheel, bit 1: the crew wheel
void update(const Input &in, float realDt);
void draw(float realDt);
void orderIcon(int ic, float x, float y, float s, RGB c, RGB bg, uint8_t a); void weaponIcon(int w, float x, float y, float s, uint8_t a, bool plain = false);   // plain: dark, for a light background
}
namespace crew {
extern bool stripUp;                    // the crew strip is on screen (prompts sit above it)
void init();
bool update(float dt, const Input &in, bool squareFree);   // true if it used this frame's square/triangle
enum { IC_NONE, IC_SWITCH, IC_FOLLOW, IC_WAIT, IC_CALL, IC_WHEEL, IC_CAR, IC_FAST, IC_LOOT, IC_HOLD, IC_SPLIT, IC_ATTACK, IC_BAG, IC_FIST, IC_PISTOL, IC_SMG, IC_SHOTGUN, IC_MASK, IC_HAT, IC_SLOW, IC_W0 = 40 };   // IC_W0 + weapons::W_*: every weapon
struct WheelSlot { const char *name, *text; int op, icon; bool ok; };
void wheelSlots(int f, WheelSlot *out8);     // the crew wheel's orders for partner f (econ::CREW = both)
bool wheelPick(int f, int slot);
struct Smart { const char *name = ""; int slot = -1, who = -1; };   // the obvious order, right now: which slice, and who for (econ::CREW: all of them)
bool canAll(int op); void orderAll(int slot, int op); int partners(); int nearestTo(float x, float z, float r);   /* whoever's with you and on her feet, -1: nobody */ bool inYourCar(int i); V3 where(int i); void pointAt(int i, float x, float z); Smart smart(); bool smartGo();          // D-PAD RIGHT twice
int sendAt(); void point(float h);                    // L + D-PAD RIGHT: that one, or over there
int bagMate();                          // somebody standing next to you to swap bags with, when that's plausibly what TRIANGLE's for
void reviveTime(float &k);              // 0..1 while you're getting somebody up
int defaultFocus();
float healthOf(int i);
const char *status(int i);
int driverOf(uint32_t carId); int waitingFor(uint32_t carId); const char *ridePrompt(); bool chauffeur(uint32_t carId);              // a YOU DRIVE partner is at this car's wheel                           // L held next to a partner
const char *name(int i);
RGB color(int i);
bool partner(int i);
void boarding(uint32_t id);       // you're climbing into this car (0: you've stopped)
uint32_t ridingIn(int i);          // the car she's sitting in, 0 if she's on foot
bool armedPartnerNear(float x, float z, float r);
int partnerAt(float x, float z, float r);
void react(int e); bool downedNear(float x, float z); bool debug(const char *s);
void onEnterCar(int carIdx); void pileIn(uint32_t id); bool stillComing(uint32_t id);
void onExitCar();
void onRespawn();
void sendHome();
void getawayTarget(float &x, float &z);
void enterCarFromCrew(int idx);
void shotAt(float x, float z, float h, float range, float dmg);
bool atHome(int i);                          // safehouse rooms: hanging out inside
int fetching(uint32_t bag);                  // who's on her way to pick that up (-1: nobody)
bool handy(int i);                           // you, or somebody near enough to put her bags down where you're putting yours
void sendOut(int i); void backFromErrand(int i); bool where(int i, float &x, float &z);   // errands.cpp: she goes off on a job and comes back
int comeInside(float x, float z);             // who did (bits)
bool outAt(int i, float &x, float &z);       // she's out somewhere of her own: where
void joinFromHome(int i, float x, float z); void seat(int i); void away(int i); void hold(bool on); void gather(float x, float z);   // everybody stay there (or don't); everybody here, now
void homeSwap(int t);
const char *prompt();
void draw(bool poseOnly = false);   // poseOnly: early in the frame, so the second core can bend them while the city's drawn
void drawHUD();
bool blip(int i, float &x, float &z, RGB &c); bool mapSpot(int i, float &x, float &z); const char *initial(int i);
}
// ------------------------------------------------ open-world activities (phase 6: act.cpp + tattoo/extras/biz/cable/boats)
namespace act {
struct Item { char label[44]; char right[24]; bool enabled; };
typedef void (*MenuFn)(int choice);               // -1 = backed out
void openMenu(const char *title, const std::vector<Item> &items, MenuFn fn, const char *hint = 0);
void init();
bool modal();                                     // a full-screen activity (menu, tattoo chair) owns input
void updateModal(const Input &in, float dt);
void drawModal();
bool update(float dt, const Input &in);           // world interactions; true = used this frame's triangle
void drawWorld(float t);
void drawHUD();
const char *prompt();
void blips(void (*add)(float x, float z, RGB c, const char *ch));
int markers(float *xz, RGB *col, int max);
void save(std::vector<uint8_t> &out);
void load(const uint8_t *p, const uint8_t *e);
bool debug(const char *cmd);
void onKill(float x, float z);
bool clearZone(float x, float z);                  // world gen: no trees on a ramp's landing
float rampH(float x, float z);                     // stunt ramps raise the ground (world::height adds this)
bool canSprint();
void sprintBoost(float sec); float sprintMul(); void breath(float k);     // an energy drink: no getting tired, and a bit quicker
bool riding();                                     // on a cable car
void whichModal(); bool frozen();                                     // a stick minigame owns the sticks
void ride(const Input &in, float dt);
void stats(char out[][48], int &n);                // PDA stats lines
void withMirror(void (*draw)(int cur, float t), int at); void onSides(void (*fn)(int dir)); void mirrorCheer(); extern float mirrorYaw, mirrorCheerT;   // after openMenu: somebody to look at while you choose, and where the cursor starts
}
// ------------------------------------------------ safehouse rooms (home.cpp)
namespace home {
void enter(int house);
bool active();
void update(const Input &in, float dt);
void draw();
bool debug(const char *s);
}
// ------------------------------------------------ petrol pumps (gas.cpp)
namespace gas { void shot(float x, float z, float dmg); void rammed(float x, float z, float speed); void update(float dt); void draw(); }
// ------------------------------------------------ effects
namespace fx {
void init();
void smoke(V3 p, float size);
void fire(V3 p, float size); void jet(V3 p, V3 v, float life);   // a tongue of flame going somewhere
void explosion(V3 p);
void update(float dt);
void draw(V3 camRight, V3 camUp);
void drawSirens(float t);
void blood(V3 p);
void sparks(V3 p); void gore(V3 p, float dx, float dz); void splat(float x, float z, float r);   // what a blade does: a sheet of it that way, and a stain
void dust(V3 p); void tyre(V3 p, V3 v, float k, bool dirt); extern float dark;
void muzzle(V3 p);
void water(V3 p, V3 v); void slop(V3 p, V3 v); void gas(V3 p, RGB c, float size);   // slop: it comes out of the same kind of hose
void steam(V3 p); void puff(V3 p, V3 v, float size, float life); void bit(V3 p, V3 v, RGB c, float size, float life, bool flat = false);   // dust going somewhere; something small and solid (flat: money)
void scorch(float x, float z, float r);
void drawScorches();
void casing(V3 p, float h, bool mag = false);
GLuint texture();
void skid(V3 a0, V3 a1, V3 b0, V3 b1);
void drawSkids();
}
// ------------------------------------------------ weather + atmosphere (weather.cpp)
namespace weather {
enum { CLEAR, OVERCAST, FOG, RAIN, NSTATES };
void update(float dt, float px, float pz);   // advances the state machine with game time
int state();                                 // dominant state
float intensity();                           // 0..1 weight of the dominant state
float amount(int s);                         // blended weight of a state
void force(int s);                           // debug: pin a state (-1 = automatic)
void mixForTest(const float *v, float wetness);   // debug: any blend of the four
void clearColor();                           // sets glClearColor to suit the weather
void fogBegin(V3 eye, float px, float py, float pz);   // GL fog for the 3D scene (before world::draw)
void drawWorld(const M4 &view);              // wet sheen, splashes, rain streaks (before the grade)
RGB grade(RGB amb);                          // folds the weather tint into the time-of-day multiply
float wetness();                             // 0..1 how wet the streets are (lingers after rain)
float rain();                                // 0..1 current rainfall
float gloom();                               // 0..1 dark enough that drivers switch their lamps on, whatever the hour
float sun();                                 // 0..1 how hard the shadows are
void shadowDir(float &kx, float &kz);        // where shadows fall: metres sideways per metre of height. Follows the sun, then the moon
void strike();                               // debug: lightning now
float flash();                               // 0..1 lightning, right now
void seaTint(RGB &c, float &k);              // what the sky's doing to the colour of the water, and how much
bool nearWater();                            // any sea or lake within a couple of blocks
float evening();                             // 0..1 how many windows have a light on at this hour
float fog();                                 // 0..1 how thick it is
RGB todAmbient(float hour);                  // average time-of-day tint (haze, lights)
bool drawGrade(const M4 &view, float hour);  // time-of-day gradient + vignette multiply; true if drawn
void afterGrade();                           // additive passes after the grade fade to black, not grey
void drawHaze(const M4 &view, RGB amb);      // soft screen haze around the player; turns GL fog off
void drawIcon(float rightX, float y);        // tiny HUD icon left of the clock
}
