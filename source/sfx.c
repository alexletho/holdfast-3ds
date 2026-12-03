// Sound effects for Holdfast on the GBA's built-in (DMG) sound channels.
//   channel 3: wave table with a smooth sine-like wave: the soft lead voice for melodies and UI
//   channels 1 and 2: square waves at 50% duty (the softest square), quieter, for harmony and accents
//   channel 4: noise, for whooshes, thuds and puffs
// Each effect has up to two parts on different channels. Notes can fade out and slide in pitch.
// A playing effect is only interrupted by one of equal or higher priority (so shots never cut a jingle).
// Melodies and jingles also get an echo: the lead line repeated a moment later, quietly, on square channel 1,
// and long notes on the wave voice get a gentle vibrato. Together they sound fuller and less "beepy".
#include "sfx.h"
#include "gba.h"

#define REG_SOUND1CNT_L REG16(0x060)   // sweep
#define REG_SOUND1CNT_H REG16(0x062)   // duty / envelope
#define REG_SOUND1CNT_X REG16(0x064)   // frequency / restart
#define REG_SOUND2CNT_L REG16(0x068)
#define REG_SOUND2CNT_H REG16(0x06C)
#define REG_SOUND3CNT_L REG16(0x070)   // wave: enable / bank
#define REG_SOUND3CNT_H REG16(0x072)   // wave: volume
#define REG_SOUND3CNT_X REG16(0x074)   // wave: frequency / restart
#define REG_SOUND4CNT_L REG16(0x078)
#define REG_SOUND4CNT_H REG16(0x07C)
#define REG_SOUNDCNT_L  REG16(0x080)
#define REG_SOUNDCNT_H  REG16(0x082)
#define REG_SOUNDCNT_X  REG16(0x084)
#define WAVE_RAM ((volatile u16 *)(IO_BASE + 0x090))

// Pitches in Hz.
enum { G2 = 98, C3 = 131, E3 = 165, G3 = 196, A3 = 220, B3 = 247, C4 = 262, D4 = 294, E4 = 330, F4 = 349, G4 = 392,
       A4 = 440, B4 = 494, C5 = 523, D5 = 587, E5 = 659, F5 = 698, G5 = 784, A5 = 880, B5 = 988, C6 = 1047,
       D6 = 1175, E6 = 1319, G6 = 1568, C7 = 2093 };

// One note: pitch (Hz; for noise: (shift << 4) | divider, higher shift = deeper), length in frames,
// volume 0-15, fade speed 0-7 (0 = hold, 1 = fastest), pitch slide in Hz per frame.
typedef struct { u16 pitch; u8 frames, vol, fade; s8 slide; } Note;
typedef struct { u8 ch; const Note *notes; } Part;
typedef struct { u8 prio; Part a, b; u8 echo; } Effect;   // echo: delay in frames for an echo of part a (0 = none)

#define END {0, 0, 0, 0, 0}
// ---- UI ----
static const Note n_cursor[] = {{A5, 3, 6, 1, 0}, END};
static const Note n_pick[] = {{C6, 4, 9, 1, 12}, END};
static const Note n_swap[] = {{G5, 3, 9, 0, 0}, {C6, 6, 9, 2, 0}, END};
static const Note n_nope[] = {{E4, 5, 7, 2, -3}, {C4, 8, 7, 3, -2}, END};
static const Note n_menu[] = {{E6, 3, 6, 1, 0}, END};
static const Note n_select[] = {{E5, 4, 11, 0, 0}, {A5, 10, 11, 3, 0}, END};
static const Note n_select2[] = {{C5, 4, 5, 0, 0}, {E5, 10, 5, 3, 0}, END};
static const Note n_talk[] = {{A5, 2, 5, 1, -10}, END};
static const Note n_undo[] = {{G5, 3, 9, 0, 0}, {C5, 8, 9, 3, -6}, END};
// ---- Board ----
static const Note n_match[] = {{C5, 4, 12, 0, 0}, {E5, 4, 12, 0, 0}, {G5, 8, 12, 3, 0}, END};
static const Note n_match2[] = {{G4, 4, 5, 0, 0}, {C5, 4, 5, 0, 0}, {E5, 8, 5, 3, 0}, END};
static const Note n_build[] = {{C5, 4, 13, 0, 0}, {E5, 4, 13, 0, 0}, {G5, 4, 13, 0, 0}, {C6, 18, 13, 4, 0}, END};
static const Note n_build2[] = {{G4, 4, 5, 0, 0}, {C5, 4, 5, 0, 0}, {E5, 4, 5, 0, 0}, {G5, 18, 5, 4, 0}, END};
static const Note n_upgrade[] = {{G5, 4, 14, 0, 0}, {B5, 4, 14, 0, 0}, {D6, 4, 14, 0, 0}, {G6, 22, 14, 5, 0}, END};
static const Note n_upgrade2[] = {{D5, 4, 6, 0, 0}, {G5, 4, 6, 0, 0}, {B5, 4, 6, 0, 0}, {D6, 22, 6, 5, 0}, END};
static const Note n_bonus[] = {{E6, 4, 10, 0, 0}, {G6, 12, 10, 3, 0}, END};
static const Note n_cache[] = {{C6, 3, 12, 0, 0}, {E6, 3, 12, 0, 0}, {G6, 3, 12, 0, 0}, {C7, 16, 12, 4, 0}, END};
static const Note n_cache2[] = {{0x02, 20, 4, 3, 0}, END};   // soft shimmer
static const Note n_heal[] = {{C5, 6, 11, 0, 0}, {G5, 6, 11, 0, 0}, {C6, 18, 11, 4, 0}, END};
static const Note n_heal2[] = {{E4, 6, 5, 0, 0}, {C5, 6, 5, 0, 0}, {E5, 18, 5, 4, 0}, END};
// ---- Night ----
static const Note n_night[] = {{G4, 10, 12, 0, 0}, {E4, 10, 12, 0, 0}, {C4, 10, 12, 0, 0}, {G3, 36, 12, 5, 0}, END};
static const Note n_night2[] = {{C4, 10, 5, 0, 0}, {G3, 10, 5, 0, 0}, {E3, 10, 5, 0, 0}, {C3, 36, 5, 5, 0}, END};
static const Note n_dawn[] = {{C5, 7, 12, 0, 0}, {E5, 7, 12, 0, 0}, {G5, 7, 12, 0, 0}, {C6, 26, 12, 5, 0}, END};
static const Note n_dawn2[] = {{E4, 7, 5, 0, 0}, {G4, 7, 5, 0, 0}, {C5, 7, 5, 0, 0}, {E5, 26, 5, 5, 0}, END};
static const Note n_yarn[] = {{E5, 7, 7, 2, -14}, END};              // soft "boing" as the yarn is tossed
static const Note n_arrow[] = {{0x11, 4, 6, 1, 0}, END};             // airy "thwip"
static const Note n_arrow2[] = {{A5, 3, 4, 1, 40}, END};
static const Note n_gun[] = {{0x43, 5, 9, 1, 0}, END};               // muffled "pop"
static const Note n_gun2[] = {{C3, 4, 6, 1, -6}, END};
static const Note n_shoot_big[] = {{0x43, 5, 8, 1, 0}, END};
static const Note n_die[] = {{0x34, 7, 6, 2, 0}, END};               // puff
static const Note n_squeak[] = {{C7, 4, 6, 1, -60}, END};            // tiny mouse squeak
static const Note n_hit[] = {{0x76, 24, 13, 3, 0}, END};             // thud on the wall
static const Note n_hit2[] = {{C3, 14, 9, 3, -2}, END};
static const Note n_boss[] = {{C4, 12, 13, 0, 0}, {C4, 6, 0, 0, 0}, {C4, 8, 13, 0, 0}, {G3, 40, 13, 6, -1}, END};
static const Note n_boss2[] = {{G2, 12, 7, 0, 0}, {G2, 6, 0, 0, 0}, {G2, 8, 7, 0, 0}, {C3, 40, 7, 6, 0}, END};
static const Note n_boss_die[] = {{0x86, 44, 15, 5, 0}, END};
static const Note n_boss_die2[] = {{G4, 8, 12, 0, 0}, {E4, 8, 12, 0, 0}, {C4, 8, 12, 0, 0}, {G3, 30, 12, 5, 0}, END};
// ---- Jingles ----
static const Note n_reward[] = {{C5, 6, 13, 0, 0}, {E5, 6, 13, 0, 0}, {G5, 6, 13, 0, 0}, {C6, 6, 13, 0, 0}, {E6, 6, 13, 0, 0}, {G6, 30, 13, 5, 0}, END};
static const Note n_reward2[] = {{E4, 6, 5, 0, 0}, {G4, 6, 5, 0, 0}, {C5, 6, 5, 0, 0}, {E5, 6, 5, 0, 0}, {G5, 6, 5, 0, 0}, {C6, 30, 5, 5, 0}, END};
static const Note n_gameover[] = {{G4, 14, 12, 0, 0}, {E4, 14, 12, 0, 0}, {C4, 14, 12, 0, 0}, {G3, 50, 12, 6, -1}, END};
static const Note n_gameover2[] = {{C4, 14, 5, 0, 0}, {G3, 14, 5, 0, 0}, {E3, 14, 5, 0, 0}, {C3, 50, 5, 6, 0}, END};

#define P1(c, n) {c, n}
#define NONE {0, 0}
static const Effect EFFECTS[SFX_COUNT] = {
    [SFX_CURSOR] = {1, P1(3, n_cursor), NONE},      [SFX_PICK] = {2, P1(3, n_pick), NONE},
    [SFX_SWAP] = {2, P1(3, n_swap), NONE},          [SFX_NOPE] = {2, P1(2, n_nope), NONE},
    [SFX_MATCH] = {3, P1(3, n_match), P1(2, n_match2), 5},
    [SFX_BUILD] = {3, P1(3, n_build), P1(2, n_build2), 5},
    [SFX_UPGRADE] = {3, P1(3, n_upgrade), P1(2, n_upgrade2), 5},
    [SFX_BONUS] = {2, P1(1, n_bonus), NONE},
    [SFX_CACHE] = {3, P1(3, n_cache), P1(4, n_cache2), 5},
    [SFX_HEAL] = {3, P1(3, n_heal), P1(2, n_heal2), 5},
    [SFX_UNDO] = {2, P1(3, n_undo), NONE},
    [SFX_NIGHT] = {4, P1(3, n_night), P1(2, n_night2), 7},
    [SFX_DAWN] = {4, P1(3, n_dawn), P1(2, n_dawn2), 7},
    [SFX_SHOOT] = {1, P1(1, n_yarn), NONE},
    [SFX_SHOOT_BIG] = {1, P1(4, n_shoot_big), NONE},
    [SFX_ARROW] = {1, P1(4, n_arrow), P1(1, n_arrow2)},
    [SFX_GUN] = {1, P1(4, n_gun), P1(1, n_gun2)},
    [SFX_DIE] = {1, P1(4, n_die), P1(2, n_squeak)},
    [SFX_HIT] = {3, P1(4, n_hit), P1(1, n_hit2)},
    [SFX_BOSS] = {4, P1(3, n_boss), P1(2, n_boss2)},
    [SFX_BOSS_DIE] = {4, P1(4, n_boss_die), P1(3, n_boss_die2), 5},
    [SFX_TALK] = {1, P1(3, n_talk), NONE},
    [SFX_MENU] = {1, P1(3, n_menu), NONE},
    [SFX_SELECT] = {2, P1(3, n_select), P1(2, n_select2), 5},
    [SFX_REWARD] = {4, P1(3, n_reward), P1(2, n_reward2), 7},
    [SFX_GAMEOVER] = {4, P1(3, n_gameover), P1(2, n_gameover2), 7},
};

// One sine-like cycle, 32 four-bit samples (warm, no harsh edges).
static const u8 WAVE[16] = {0x89, 0xBC, 0xDE, 0xEF, 0xFF, 0xFE, 0xED, 0xCB, 0x98, 0x64, 0x32, 0x11, 0x00, 0x01, 0x12, 0x34};

typedef struct { const Note *note; u8 left, prio, level, fadeTick, wait, quiet, age; u16 hz; } Voice;   // wait: frames before starting; quiet: echo
static Voice voices[5];   // indexed by channel number 1..4
static int enabled = 1;

static u16 sq_freq(int hz) { if (hz < 64) hz = 64; return (u16)(2048 - 131072 / hz); }
static u16 wave_freq(int hz) { if (hz < 32) hz = 32; return (u16)(2048 - 65536 / hz); }

// Wave channel has no hardware fade: volume steps 100%, 75%, 50%, 25%, off from a 0-15 level.
static void wave_volume(int level) {
    u16 v = level >= 13 ? 0x2000 : level >= 10 ? 0x8000 : level >= 6 ? 0x4000 : level >= 2 ? 0x6000 : 0;
    REG_SOUND3CNT_H = v;
}

static void start_note(int ch, Voice *v) {
    const Note *n = v->note;
    v->hz = n->pitch;
    int vol = v->quiet ? n->vol / 3 : n->vol;   // the echo plays at a third of the volume
    v->level = (u8)vol;
    v->fadeTick = 0;
    v->age = 0;
    u16 env = (u16)((n->fade << 8) | (vol << 12));   // decreasing hardware envelope
    if (ch == 1) {
        REG_SOUND1CNT_L = 0x0008;                        // no hardware sweep: slides are done by hand
        REG_SOUND1CNT_H = (u16)(env | (2 << 6));          // 50% duty
        REG_SOUND1CNT_X = (u16)(sq_freq(n->pitch) | 0x8000);
    } else if (ch == 2) {
        REG_SOUND2CNT_L = (u16)(env | (2 << 6));
        REG_SOUND2CNT_H = (u16)(sq_freq(n->pitch) | 0x8000);
    } else if (ch == 3) {
        wave_volume(vol);
        REG_SOUND3CNT_X = (u16)(wave_freq(n->pitch) | 0x8000);
    } else {
        REG_SOUND4CNT_L = env;
        REG_SOUND4CNT_H = (u16)((n->pitch & 0xF7) | 0x8000);
    }
}

static void silence(int ch) {
    if (ch == 1) { REG_SOUND1CNT_H = 0; REG_SOUND1CNT_X = 0x8000; }
    else if (ch == 2) { REG_SOUND2CNT_L = 0; REG_SOUND2CNT_H = 0x8000; }
    else if (ch == 3) { REG_SOUND3CNT_H = 0; }
    else { REG_SOUND4CNT_L = 0; REG_SOUND4CNT_H = 0x8000; }
}

void sfx_init(void) {
    REG_SOUNDCNT_X = 0x0080;          // sound on
    REG_SOUNDCNT_L = 0xFF66;          // all four channels to both speakers, a little under full volume
    REG_SOUNDCNT_H = 0x0002;          // DMG channels at 100%
    // Load the wave: write the bank that isn't playing, then play it.
    REG_SOUND3CNT_L = 0x0000;
    for (int i = 0; i < 8; i++) WAVE_RAM[i] = (u16)(WAVE[2 * i] | (WAVE[2 * i + 1] << 8));
    REG_SOUND3CNT_L = 0x00C0;         // play bank 1 (the one just written), channel on
    REG_SOUND3CNT_H = 0;
}

void sfx_enable(int on) {
    enabled = on;
    if (!on) for (int ch = 1; ch <= 4; ch++) { silence(ch); voices[ch].note = 0; }
}

static void start_part(int ch, const Note *notes, int prio, int wait, int quiet) {
    if (!notes) return;
    Voice *v = &voices[ch];
    if (v->note && v->prio > prio) return;   // something more important is playing here
    v->note = notes;
    v->left = notes->frames;
    v->prio = (u8)prio;
    v->wait = (u8)wait;
    v->quiet = (u8)quiet;
    if (!wait) start_note(ch, v);
}

void sfx_play(int id) {
    if (!enabled || id < 0 || id >= SFX_COUNT) return;
    const Effect *e = &EFFECTS[id];
    start_part(e->a.ch, e->a.notes, e->prio, 0, 0);
    start_part(e->b.ch, e->b.notes, e->prio, 0, 0);
    // Echo the melody (the wave-voice part) on square channel 1, if that channel isn't already in use by this effect.
    const Part *mel = e->a.ch == 3 ? &e->a : e->b.ch == 3 ? &e->b : 0;
    if (e->echo && mel && e->a.ch != 1 && e->b.ch != 1) start_part(1, mel->notes, e->prio, e->echo, 1);
}

void sfx_update(void) {
    for (int ch = 1; ch <= 4; ch++) {
        Voice *v = &voices[ch];
        if (!v->note) continue;
        if (v->wait) { if (--v->wait == 0) start_note(ch, v); continue; }   // echo waiting to come in
        const Note *n = v->note;
        // Gentle vibrato on long notes of the wave voice, after a moment.
        if (ch == 3 && !n->slide && n->frames >= 14 && ++v->age > 8) {
            int wob = ((v->age >> 2) & 3) == 0 ? 0 : ((v->age >> 2) & 3) == 1 ? 1 : ((v->age >> 2) & 3) == 2 ? 0 : -1;
            REG_SOUND3CNT_X = wave_freq(v->hz + wob * (v->hz / 90));
        }
        // Pitch slide (square and wave channels).
        if (n->slide && ch != 4) {
            int hz = v->hz + n->slide;
            v->hz = (u16)(hz < 40 ? 40 : hz);
            if (ch == 1) REG_SOUND1CNT_X = sq_freq(v->hz);
            else if (ch == 2) REG_SOUND2CNT_H = sq_freq(v->hz);
            else REG_SOUND3CNT_X = wave_freq(v->hz);
        }
        // Soft fade on the wave channel (the others fade in hardware).
        if (ch == 3 && n->fade && v->level > 0 && ++v->fadeTick >= n->fade) {
            v->fadeTick = 0;
            v->level--;
            wave_volume(v->level);
        }
        if (v->left > 0 && --v->left > 0) continue;
        v->note++;
        if (!v->note->frames) {   // effect finished: squares and noise ring out on their envelope; the wave voice stops
            v->note = 0;
            if (ch == 3) wave_volume(0);   // it has no hardware fade, so it would otherwise hold its last level forever
            continue;
        }
        v->left = v->note->frames;
        start_note(ch, v);
    }
}
