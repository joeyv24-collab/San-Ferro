#pragma once
// Starting up. The console shows sce_sys/pic0.png; the first thing drawn here is the same picture, so it just carries on with a bar across the bottom.
// When everything's in, the picture comes apart into its layers and waits for START. Art: tools/mkboot.py
namespace boot { void begin(); void step(float k); void title(bool back); }   // step: 0..1 of the way through; back: there's a save, say what's in it
