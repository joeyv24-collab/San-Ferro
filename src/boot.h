#pragma once
// Starting up. The console shows sce_sys/pic0.png; the first thing drawn here is the same picture, so it just carries on with a bar across the bottom.
// When everything's in, the picture comes apart into its layers and waits for START. Art: tools/mkboot.py
namespace boot { void begin(); void step(float k); int title(int newest); }   // step: 0..1 of the way through; title: newest is the last save written (-1: none), gives back the one to load, -1 for a new game
