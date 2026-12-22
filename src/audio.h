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
void wasted();
void busted();
}
