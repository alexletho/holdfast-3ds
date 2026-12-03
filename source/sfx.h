// Sound effects on the GBA's built-in sound chip, no samples needed:
// a soft wave-table voice for melodies, two square voices for harmony and accents, and noise for hits.
#ifndef HOLDFAST_SFX_H
#define HOLDFAST_SFX_H

enum {
    SFX_CURSOR, SFX_PICK, SFX_SWAP, SFX_NOPE, SFX_MATCH, SFX_BUILD, SFX_UPGRADE, SFX_BONUS,
    SFX_CACHE, SFX_HEAL, SFX_UNDO, SFX_NIGHT, SFX_DAWN, SFX_SHOOT, SFX_SHOOT_BIG, SFX_DIE,
    SFX_HIT, SFX_BOSS, SFX_BOSS_DIE, SFX_TALK, SFX_MENU, SFX_SELECT, SFX_REWARD, SFX_GAMEOVER,
    SFX_ARROW, SFX_GUN,
    SFX_COUNT
};

void sfx_init(void);
void sfx_enable(int on);
void sfx_play(int id);
void sfx_update(void);   // call once per frame

#endif
