#pragma once
#include <stdint.h>
// The sound: 250 effects, loops and engines kept in memory (assets/snd.bin) and eight radio stations read off the card as they play
// (assets/radio.bin), all made by tools/sound. Mixed at 32 kHz on the second core. Vita: own thread + SceAudioOut port.
// Linux: SF_AUDIO_WAV=/path.wav records the mix (driven by the frame clock), otherwise silent.
namespace audio {
void init();
void update();                                   // once per frame, after the game update
// guns
void shot(int weapon, float x, float z);         // weapons::W_*
void emptyGun(); void reload(int k); /* 0 magazine out, 1 magazine in, 2 the slide, 3 a shell, 4 the pump */ void casing(float x, float z); void bullseye();
void bullet(int what, float x, float z);         // what it hit: 0 a wall, 1 a car, 2 glass
// fists
void punch(bool hit, float x, float z);          // somebody else's
void strike(int hit, int kind, float x, float z);   // yours: peds::HIT_*, and which punch it was (3 = the clothesline)
void bodyFall(float x, float z);
void cat(int k, float x, float z);   // 0 purr, 1 yowl, 2 hiss, 3 mrrp, 4 her bell
void arena(int k);   // the Moo Palace: 0 a roar, 1 a wince, 2 the bell
void blade(int kind, float x, float z, float pitch = 1);   // 0 through the air, 1 through somebody, 2 off something hard, 3 a bat, 4 a loaf, 5 a nine-iron, 6 something heavy going round
void swordOut(); void pin(); void spinUp(); void saw(bool biting); void flame();   // the last two: call every frame they're running
void step(float speed, bool crouch);             // one of your feet just landed
// cars
void explosion(float x, float z);
void carBumps(); void kerb(float x, float z, float k, bool mine); void backing(float x, float z); void overrun(float x, float z); void coinsDown(float x, float z); void pump(bool up, float x, float z); void slide(float x, float z, float k); void gathering(float x, float z, float k); int shifts(); float pedal();                                 // crunches from Car::bump before it is cleared
void playerInput(float throttle);                // player's car pedal, for the engine note
void rideOn(bool cold);                          // getting into a car: its engine was off
void honk(uint32_t carId, float x, float z, float vol); void nearMiss(uint32_t carId, float x, float z);
void broke(float x, float z, int kind);          // street furniture: 0 something wooden, 1 glass, 2 a bin
void door(bool shut, float x, float z);          // a car door, anybody's
void bell(float x, float z);                     // the cable car's
void spray();                                    // a respray
// the rest
void thunder(float delay, float vol);            // a crack and a long roll, after the flash
void hose();                                     // call every frame the water cannon runs
void pickup(); void item(); void bag(bool up);
void ui(int kind);                               // 0 move, 1 accept, 2 back, 3 another page, 4 no, 5 a notch on the wheel
void mapLock(); void waypoint(int what);         // 0 set, 1 cleared, 2 you're there
void popup(); void text(bool mine);
void critter(int kind, float x, float z, float pitch);   // town.cpp: 0 sea lion, 1 parrot, 2/3 bongos, 4 duck, 5 scooters going everywhere, 6 a street piano
void scratch(float k);                           // a coin on foil: call every frame it moves, k = how hard (0..1)
void lock(int k, float x = -1, float z = 0);      // tools: 0 snap gun, 1 pins set, 2 clunk, 3 it opens, 4 glass, 5 a horn, 6 psst, 7 a tick, 8 shush (somebody goes to sleep)
void win(int size);                              // 0 a little one, 1 a winner, 2 the jackpot
void pass(); void wasted(); void busted();
// radio
int stationCount(); const char *stationName(int i); int stationNow();   // -1: off
void radioStep(int dir);                         // the next station along (off is one of them)
void radioSet(int s); void radioShow(); void radioDial(bool open);   // straight to one (-1: off); put its name up; the page of them is open
void radioAbout(int s, const char *&tag, const char *&title, const char *&by);
void club(int how);                              // the Pelican's sound system: the disco station. 1 as loud as it goes, 2 under people talking, 3 through the wall
void title(bool on);                             // the title screen's tune, from the top
bool radioCard(const char *&name, const char *&line, const char *&by, float &t);   // what's on, for a few seconds after it changes
const char *advert(int &station);                // a word from their sponsors
int volume(int which); void setVolume(int which, int v);   // 0 sound, 1 radio: 0..10, going past the end comes back round
double mixCost();                                // test harness
}
