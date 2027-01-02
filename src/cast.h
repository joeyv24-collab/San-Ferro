#pragma once
#include "shade.h"
// The people of San Ferro (tools/cast.py): wardrobe pieces on one small skeleton, mixed into outfits, posed by clips and skinned here.
#include "render.h"
#include "model.h"
namespace cast {
const int NB = 15;   // hips chest head, arm L (upper fore hand), arm R, leg L (thigh shin foot), leg R
enum { HIPS, CHEST, HEAD, UAL, FAL, HAL, UAR, FAR_, HAR, THL, SHL, FTL, THR, SHR, FTR };
struct Pose { Quat q[NB]; V3 o[NB]; };
enum Clip { C_WALKM, C_WALKF, C_WALKS, C_WALKH, C_WALKO, C_WALKD, C_JOG, C_RUN, C_PANIC, C_IDLEM, C_IDLEF, C_IDLEO, C_IDLEHIP, C_IDLEPHOTO, C_PHONE, C_TEXT, C_TALKA, C_TALKB, C_LISTEN, C_LAUGH, C_BROLLY, C_CARRY, C_HOLD, C_TUCK,
            C_COWER, C_HANDSUP, C_DUCK, C_DANCE, C_WAVE, C_SIT, C_PISTOL, C_GUARD, C_PUNCHL, C_PUNCHR, C_HITF, C_HITB, C_FALLB, C_FALLF, C_GETUPB, C_GETUPF, C_DEATH, C_CROUCH,
            C_STEPTURN, C_JOGSTOP, C_CARIN, C_CAROUT, C_CARINR, C_CAROUTR, C_HELD, C_GRABBED, C_LIMP, C_STAGGER, C_BATHOLD, C_BATSW, C_HURL, C_SHIELD, C_BASH,
            C_KNEEL, C_CPR, C_ZAP, C_LIE, C_JOLT, C_LIETHUMB, C_DAZE, C_WRITE, C_SIP, C_CUFFED, C_HUFF, C_PUSH, C_LEAN, C_KICK, C_FLEX, C_BALANCE, C_SALUTE,
            C_HITL, C_HITR, C_HITGUT, C_HITBK, C_WOOZY, C_FALLK, C_FALLSPIN, C_TIMBER, NCLIP };   // taking a punch, and not getting over it
enum Kind { CIV, COP, SWAT, FIB, ARMY, GANG, CLERK, BANKER, MEDIC };
enum Mask { M_ALL, M_UPPER, M_ARMR, M_ARML, M_ARMS };
struct Memo { Pose last, prev; Carry<NB> carry; float dt0 = 0, ph = 0, upW = 0, t = 0, sp = 0, h = 0, yaw = 0, roll = 0, tilt = 0, ranT = 0, stopT = 9, stepW = 0; int clip = -1, up = -1, upWas = -1; bool has = false; };   // what somebody was just doing, so the next thing flows out of it
struct Who {
    uint32_t ramp[12][16];   // every colour they are wearing, from shadow to sun   // one person, worked out from their look: what they're wearing and how they carry themselves
    uint32_t key = 0; int recipe = 0, body = 0, n = 0, piece[9]; float tall = 1, wide = 1; int walk = C_WALKM, idle = C_IDLEM, flags = 0; bool handR = false, handL = false, cup = false, stick = false, fem = false, bagR = false; RGB col[12];
};
struct Act {   // what they're doing this frame
    float x = 0, y = 0, z = 0, h = 0, speed = 0, dt = 0, t = 0, scale = 1.9f;   // speed in the world, t = this person's own clock
    int full = -1; float fullT = 0; bool freeze = false;                          // a clip for the whole body instead of walking about; freeze = fullT is the exact moment
    int up = -1; Mask mask = M_UPPER; float upT = 0, upW = 1;                     // something the arms are doing meanwhile
    int hit = -1; float hitT = 0, hitW = 0;
    float look = 0, nod = 0, hunch = 0, tumble = 0;                               // head turn, chin down, shoulders up round the ears, end over end
    const Pose *pose = 0; const M4 *frame = 0;                                    // riding something: exactly this, in exactly that (its metres already the world's)
    bool panic = false, back = false, hot = false, snap = false; int gun = 0; bool phone = false, brolly = false; uint32_t seed = 0;   // back: walking backwards. snap: be in this pose now, don't flow into it
};
enum : uint32_t { CAST = 0xCA5700u, RICHIE = CAST, VAL, MO, GRAN, LIONEL, BARRY, GROOM, BESTMAN, SONNY, DEACON, ORTIZ, SAGE, CLAY, LINDA, DOUG, TEAM, BISHOP, MOM };   // looks that belong to somebody
bool load();
bool ready();
float len(int clip); extern const float LEG;
const Who &who(uint32_t look, int kind = CIV, int gang = -1);
const V3 *joints(int body);
void begin();
void add(const Who &w, const Act &a, Memo *m, bool detail, float ink);   // ink: outline width in model units, 0 = none
void flush(); void kick();
void on(const umbra::Ground &g); void shadows();   // on: the ground under whoever's added next, for their shadow. shadows: everybody's, as they stood in the last picture
V3 dog(int breed, RGB fur, bool patch, float x, float y, float z, float h, float ph, float go, float t, float ink);   // returns the collar
V3 hand(bool right); V3 head();   // of whoever was added last, in the world
int recipes(); const char *recipeName(int i); const Who &sample(int recipe, uint32_t look);
extern int statV, statI, statInkV, statInkI;
}
