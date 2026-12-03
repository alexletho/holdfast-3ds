// Screenshot-script mode (build with `make script`): replays tokens from sdmc:/3ds/Holdfast/script.txt.
// Tokens, spelled as in tests/host_run.c: wN, A B U D L R S E RT LT, shot:NAME, set:..., quit.
// In normal builds everything here is a no-op.
#ifndef HOLDFAST_SCRIPT_H
#define HOLDFAST_SCRIPT_H

#include <stdint.h>
#include <stdbool.h>
#include "../../source/game.h"

#ifdef SCRIPT
void script_init(void);
bool script_active(void);
uint32_t script_keys(uint32_t realKeysHeld);   // the held KEY_* mask for this frame
void script_after_frame(Game *g);              // call once the frame is shown
bool script_wants_quit(void);
#else
static inline void script_init(void) {}
static inline bool script_active(void) { return false; }
static inline uint32_t script_keys(uint32_t realKeysHeld) { return realKeysHeld; }
static inline void script_after_frame(Game *g) { (void)g; }
static inline bool script_wants_quit(void) { return false; }
#endif

#endif
