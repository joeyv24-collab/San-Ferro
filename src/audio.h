#pragma once
// Synthesised game audio: every sound is generated at start-up or live, no
// asset files. One-shots are pre-rendered into small buffers; loops (engine,
// tyres, siren, chopper, water cannon) are generated in the mixer.
// Vita: own thread + SceAudioOut port. Linux: SF_AUDIO_WAV=/path.wav records
// the mix (driven by the frame clock), otherwise silent.
namespace audio {
void init();
void update();                                   // once per frame, after the game update
void shot(int weapon, float x, float z);         // weapons::W_*
void punch(bool hit, float x, float z);
void explosion(float x, float z);
void carBumps();                                 // crunches from Car::bump before it is cleared
void playerInput(float throttle);                // player's car pedal, for the engine note
void thunder(float delay, float vol);            // a crack and a long roll, after the flash
void hose();                                     // call every frame the water cannon runs
void pickup();
void ui(int kind);                               // 0 move, 1 accept, 2 back
void popup();
void critter(int kind, float x, float z, float pitch);   // town.cpp: 0 sea lion, 1 parrot, 2/3 bongos, 4 duck, 5 scooters going everywhere, 6 a street piano
void scratch(float k);                           // a coin on foil: call every frame it moves, k = how hard (0..1)
void lock(int k, float x = -1, float z = 0);      // tools: 0 snap gun, 1 pins set, 2 clunk, 3 it opens, 4 glass, 5 a car alarm's honk, 6 psst, 7 a tick, 8 shush (somebody goes to sleep)
void win(int size);                              // 0 a little one, 1 a winner, 2 the jackpot
void wasted();
void busted();
}
