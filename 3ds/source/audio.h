// 3DS sound and music. Milestone 1: a stub, every call is a no-op (Milestone 4 adds the mixer).
#ifndef HOLDFAST_AUDIO_H
#define HOLDFAST_AUDIO_H

#include <stdint.h>

void audio_init(void);
void audio_sfx(uint8_t id);   // an SFX_* id from sfx.h, as queued in Session.sfx
void audio_music(int song);
void audio_exit(void);

#endif
