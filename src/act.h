#pragma once
// Phase 6: open-world activities. act.cpp is the hub (menus, stamina, save blob, dispatch);
// each activity lives in its own file and plugs in through these small interfaces.
#include "game.h"
#include "world.h"
#include <vector>
#include <algorithm>
#include <string.h>
#include <stdio.h>

struct ByteW {
    std::vector<uint8_t> &d;
    template <class T> void put(const T &v) { const uint8_t *p = (const uint8_t *)&v; d.insert(d.end(), p, p + sizeof v); }
};
struct ByteR {
    const uint8_t *p, *e; bool ok = true;
    template <class T> T get() { T v{}; if (p + sizeof v > e) { ok = false; return v; } memcpy(&v, p, sizeof v); p += sizeof v; return v; }
};
namespace act { extern const char *blipName; }
typedef void (*BlipFn)(float x, float z, RGB c, const char *ch);

namespace act {
inline float rnd() { return (rand() & 1023) / 1023.f; }
inline float dist(float ax, float az, float bx, float bz) { return sqrtf((ax - bx) * (ax - bx) + (az - bz) * (az - bz)); }
inline uint32_t hashi(int a, int b, int c) { uint32_t h = (uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u ^ (uint32_t)c * 83492791u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h; }
// world markers drawn in the CTW style: glowing ring + bobbing icon column
void ring(float x, float z, float r, RGB c, uint8_t a = 210);
void column(float x, float z, float w, float h, RGB c, uint8_t a = 150);
void cone(float x, float z, float y, float h, float wide, float range, RGB c, uint8_t a);   // what somebody can see, on the ground. Stops at walls
void flushMarkers();
MeshBuilder &mesh();
bool near(float x, float z, float r);        // player on foot within r of (x,z)
bool visible(float x, float z, float r = 200);
// the sidewalk curb in front of a lot cell near (x,z): where a shop door goes
bool shopSpot(float x, float z, float &ox, float &oz, float &h);
float stam();
}
namespace tattoo {
void init(); bool active(); void update(const Input &in, float dt); void draw();
bool tri(); const char *prompt(); void drawWorld(float t); void blips(BlipFn f); void hud();
void save(ByteW &w); void load(ByteR &r); bool debug(const char *s); int done();
}
namespace extras {
bool find(int what, float r, V3 &p);   // 0 dumpster, 1 package, 2 ramp, 3 race, 4 rampage: the nearest you haven't had
void finish();
void init(); bool update(float dt, const Input &in); void drawWorld(float t); void hud(); const char *prompt();
void blips(BlipFn f); void save(ByteW &w); void load(ByteR &r); bool debug(const char *s); void onKill(float x, float z);
bool digging(); float rampH(float x, float z); bool clearZone(float x, float z); int markers(float *xz, RGB *c, int max); bool busy(); bool planRace(float x0, float z0, float x1, float z1, V3 &at, float &h); bool raceGo(); extern int raceKind; bool raceEnd(float &x, float &z); int raceResult(); bool raceAim(float &x, float &z); void raceOff();
void stats(char out[][48], int &n);
}
namespace biz {
void finish();
void init(); bool update(float dt, const Input &in); void drawWorld(float t); const char *prompt(); void blips(BlipFn f);
void save(ByteW &w); void load(ByteR &r); bool debug(const char *s); void applyLook(int who); void stats(char out[][48], int &n);
bool forSale(float r, V3 &p, int &price); int hatsOwned(); void openWardrobe(int who = -1); bool doorNear(float x, float z, float r); bool where(const char *name, float &x, float &z); bool shopAt(int kind, float &x, float &z);   // 0 clothes, 1 hair
// hats + glasses (GTA 6: the quickest way to stop matching the description)
uint32_t lookKey(int who);                    // everything visible: clothes, hair, hat, glasses
int hat(int who); int glasses(int who); void gift(); bool furs(int who);   // the hat that comes with the walk; and whether she's got it on
void drawAccessories(int who, V3 headCentre, V3 lo, V3 hi);   // model space, inside the character's matrix
void openQuickLook();                         // hold D-pad up: swap hats/glasses on the spot
void saveAcc(ByteW &w); void loadAcc(ByteR &r);
}
namespace farm {   // the weed farms and the labs
void finish();
void init(); bool update(float dt, const Input &in, bool busy); void drawWorld(float t); void hud(); const char *prompt(); void blips(BlipFn f); int markers(float *xz, RGB *col, int max); bool labNear(float x, float z, float &ox, float &oz); void cook(float x, float z); float cooked();   // for the story: the nearest lab, a go on its stove, and how that went (-1: not done yet)
bool active(); void updateModal(const Input &in, float dt); void draw(); bool raiding(); bool mine(int front); int crewCrop(int front); void release(int front); void claim(int front, int who); int count(); bool line(int i, char *l, int ln, char *r, int rn, RGB &c); bool spot(int i, float &x, float &z);
void save(ByteW &w); void load(ByteR &r); bool debug(const char *s); void stats(char out[][48], int &n);
}
namespace comic { void picture(const char *pic, float x, float y, float w, float h); void portrait(const char *pic, float x, float y, float w, float h, float k); bool active(); bool seen(int scene); bool once(int scene, void (*then)() = 0); bool opening(); void play(int scene, void (*then)() = 0); void update(const Input &in, float dt); void draw(); void autoStart(bool on); void save(ByteW &w); void load(ByteR &r); bool debug(const char *s); }   // cutscenes. 0 how it starts, 1 first farm, 2 first lab
namespace ledger { void save(ByteW &w); void load(ByteR &r); }
namespace wallet { void blips(BlipFn f); void save(ByteW &w); void load(ByteR &r); }
namespace heists {   // CTW van hijacks (crack them open at a lockup) + GTA 6 tails: gang vans to hideouts, money trucks to banks
void init(); bool update(float dt, const Input &in); void drawWorld(float t); void hud(); const char *prompt(); void blips(BlipFn f);
bool loaded(float r, V3 &p);   // a van worth robbing, and where it is
bool jacked();   // you're sitting in one with something in the back
bool active(); void updateModal(const Input &in, float dt); void draw();   // the crack-it-open stick minigame
void onCarjack(Car &c);                       // you took one of their vehicles
uint32_t orderTruck(); int truckState(uint32_t id); bool lockup(float x, float z, float &ox, float &oz);
bool debug(const char *s); void stats(char out[][48], int &n);
}
namespace cable {
void init(); void update(float dt); bool riding(); void ride(const Input &in, float dt); bool tryBoard(); const char *prompt(); bool spot(int n, float &x, float &y, float &z, float &h, float &side); float boardSide(); bool alongside(float x, float z, float r); void moved(float &dx, float &dz);   // where the nth person hangs on; near enough to jump for it; how far it went this frame
void drawWorld(float t); void blips(BlipFn f); bool debug(const char *s);
}
namespace controls { bool menu(const Input &in); void leave(); bool debug(const char *s); void drawPage(); void save(ByteW &w); void load(ByteR &r); }
namespace flow { void update(float dt, const Input &in); void hud(); void vit(float x, float y); void save(ByteW &w); void load(ByteR &r); int bestCombo(); bool debug(const char *s); }
namespace story {   // open() and sold() are in game.h
bool hands(); bool camera(float &x, float &z, float &h); void horn();   // SELECT in a car, while there's a job on: whatever that does on this one
void strip(const char *nm, RGB c, const char *text, const char *how, float in); extern float stripBox[3]; extern int stripAge;   // where it is (left, right, top), and how many frames ago that was
 int howFar(); bool apart();   // how far it's got: 0 to 3. And: those two aren't speaking
bool valsOut();   // Val's stood somewhere with a job for you: there's only one of her
bool active(); bool speaking(); bool talking(); void updateTalk(const Input &in); void drawTalk(float dt); void opening(); bool update(float dt, const Input &in, bool busy); void homeTick(float dt); void homeHud(); int markers(float *xz, RGB *col, int max); bool letter(int i, float &x, float &z, const char *&ch, const char *&name, const char *&sub); bool target(float &x, float &z, const char *&goal);
void drawWorld(float t); void hud(); bool titled(); const char *title(); bool down(bool busted); void card(); const char *prompt(); int tradeRow(); const char *tradeTip(); bool menu(const Input &in); void drawPage(); void save(ByteW &w); void load(ByteR &r); const char *status(); void autoStart(bool on); bool debug(const char *s);
}
namespace events { bool active(); void update(float dt, bool busy); int markers(float *xz, RGB *col, int max); void drawWorld(float t); void hud(); void save(ByteW &w); void load(ByteR &r); int count(); void autoStart(bool on); bool debug(const char *s); }
namespace gangs {
bool rumor(int i, float &x, float &z, const char *&where);   // the ones you haven't found, give or take a block
void finish(); void staged(int hideout); void bare(int hideout, bool on);   // the story's putting its own people in there
int turfGang(float x, float z);               // who runs this block (or somebody, if it's yours)
void init(); bool update(float dt, const Input &in); void drawWorld(float t); void hud(); const char *prompt(); void blips(BlipFn f);
void save(ByteW &w); void load(ByteR &r); bool debug(const char *s); void stats(char out[][48], int &n); bool drilling();
}
namespace kirby {   // the cat
void crown(bool on); bool out(); int lives(); void setLives(int n); void rested(); void treat(); bool nineLives(); void invite(uint32_t car, float side, bool taking); bool coming(); bool inside(); void update(float dt); bool pet(const Input &in); const char *prompt(); void drawWorld(float t); enum { SITTING = 1, LOAFING, ROLLING }; void drawAt(const M4 &M, int pose, float t, float size); bool debug(const char *s);
}
namespace pit {   // fight night at the Moo Palace
void grudge(); int grudgeResult(); float lindaHp(); bool where(float &x, float &z);   // somebody's wife: start it (standing in the middle), 1 you won, and how she's doing (1 fresh, 0 sat down, -1 not out yet)
bool on(); int best(); void setBest(int b); void reset(); float noise(); bool camera(float &x, float &z, float &h); bool update(float dt, const Input &in); void onKill(float x, float z); const char *prompt(); void blips(BlipFn f); void hud(); void drawWorld(float t); bool debug(const char *s);
}
namespace bags {
void update(float dt, const Input &in, bool &used); void drawWorld(float t); const char *prompt(); void blips(BlipFn f); void hud();
void dropAll(float x, float z, std::vector<Bag> &from, int whose = -1); bool debug(const char *s);
uint32_t nearest(float x, float z, float r, float lain = 0); bool spot(uint32_t id, float &x, float &z); bool take(uint32_t id, std::vector<Bag> &to); int whose(uint32_t id);   // for anybody else who might pick one up
void duffel(MeshBuilder &m, V3 c, float l, float h, float d, float yaw, int kind);
}
namespace boats {
bool dock(int i, float &x, float &z, float &h, float &lx, float &lz);   // where a boat ties up, and where you stand to get into it
void init(); void update(float dt); void blips(BlipFn f); bool debug(const char *s);
}
