// What each puppet does, frame by frame: idle, a Tower Cat's swipe and its merge pop, a mouse's scurry.
// Platform-free (host-tested). Every puppet gets its own random-looking timing from a seed (its tile or mouse id).
#ifndef HOLDFAST_PUPPET_H
#define HOLDFAST_PUPPET_H

#include "rig.h"

#define PUPPET_POP_FRAMES 40     // a merge pop, stars included
#define PUPPET_SWIPE_FRAMES 18   // a Tower Cat's paw swipe

// When this puppet's actions started (frame numbers); 0 = not playing.
typedef struct { uint32_t pop, shot; } PuppetTimes;

// fullIdle: breathing, tail, ears and a glow pulse; otherwise the cats only blink.
void puppet_cat(Pose *p, int tier, uint32_t seed, uint32_t frame, const PuppetTimes *t, bool fullIdle);
void puppet_yarn(Pose *p, uint32_t seed, uint32_t frame, bool fullIdle);
// type: E_GRUNT, E_RUNNER, E_BRUTE (walk speed); flash: the rules' hit flash (frames left)
void puppet_mouse(Pose *p, int type, uint32_t seed, uint32_t frame, int flash);

// Easing, 0..1 -> 0..1 (back overshoots a little past 1 first).
float ease_out_back(float u);
float ease_out_cubic(float u);

#endif
