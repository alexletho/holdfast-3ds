// Quiet background music (Direct Sound A), separate from the sound effects. See music.c.
#ifndef HOLDFAST_MUSIC_H
#define HOLDFAST_MUSIC_H

enum { MUS_NONE, MUS_DAY, MUS_NIGHT, MUS_KING, MUS_COUNT };

void music_init(void);           // call once, after sfx_init
void music_enable(int on);       // off fades out
void music_play(int song);       // fades over to this song (MUS_NONE fades out)

#endif
