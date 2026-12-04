// Screenshot-script mode (build with `make script`): replays tokens from sdmc:/3ds/Holdfast/script.txt.
// Tokens, spelled as in tests/host_run.c: wN, A B U D L R S E RT LT, shot:NAME, set:..., quit.
// Also, 3DS only: H<key> holds a key until R<key> releases it (HB ... RB), and set:event=N starts event N.
// A line starting with '#' is a comment.
// In normal builds everything here is a no-op.
//
// The app calls, each frame: script_keys before session_frame, script_frame_begun right after C3D_FrameBegin,
// script_frame_ending right before C3D_FrameEnd, and script_after_frame after it.
// shot:NAME captures the next frame drawn after the token (so it shows every token before it, set: included):
// that frame's framebuffers are noted at C3D_FrameEnd and saved once the following C3D_FrameBegin has waited for
// the GPU to finish them. A shot holds the script for two frames.
#ifndef HOLDFAST_SCRIPT_H
#define HOLDFAST_SCRIPT_H

#include <stdint.h>
#include <stdbool.h>
#include "../../source/game.h"

#ifdef SCRIPT
void script_init(void);
bool script_active(void);
uint32_t script_keys(uint32_t realKeysHeld);   // the held KEY_* mask for this frame
void script_frame_begun(void);                 // right after C3D_FrameBegin: saves a finished shot
void script_frame_ending(void);                // right before C3D_FrameEnd: notes where a shot frame goes
bool script_after_frame(Game *g);              // after C3D_FrameEnd: runs the next tokens; true if a set: token changed the board
bool script_wants_quit(void);
void script_finish(void);                      // after the loop and the app's last save: writes done.txt
#else
static inline void script_init(void) {}
static inline bool script_active(void) { return false; }
static inline uint32_t script_keys(uint32_t realKeysHeld) { return realKeysHeld; }
static inline void script_frame_begun(void) {}
static inline void script_frame_ending(void) {}
static inline bool script_after_frame(Game *g) { (void)g; return false; }
static inline bool script_wants_quit(void) { return false; }
static inline void script_finish(void) {}
#endif

#endif
