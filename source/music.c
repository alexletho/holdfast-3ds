// Background music on the GBA's Direct Sound channel A (8-bit samples), so it never fights the sound effects,
// which use the four DMG channels. A tiny synth: three voices (a soft sine lead, music-box plucks and a
// gentle bass) mixed into one 176-sample buffer per frame at 10512 Hz (exactly one frame of sound).
// The mixing runs in the VBlank interrupt from IWRAM, so the music keeps time even when a busy night
// makes the game itself drop frames. Kept quiet on purpose: it should sit under the game, not over it.
#include "music.h"
#include "gba.h"

#define REG32(off) (*(volatile u32 *)(IO_BASE + (off)))
#define REG_DISPSTAT   REG16(0x004)
#define REG_SOUNDCNT_H REG16(0x082)
#define REG_DMA1SAD    REG32(0x0BC)
#define REG_DMA1DAD    REG32(0x0C0)
#define REG_DMA1CNT_H  REG16(0x0C6)
#define REG_TM0CNT_L   REG16(0x100)
#define REG_TM0CNT_H   REG16(0x102)
#define REG_IE         REG16(0x200)
#define REG_IF         REG16(0x202)
#define REG_IME        REG16(0x208)
#define FIFO_A_ADDR    0x040000A0u

#ifdef HOST_CHECK
#define IWRAM_FN static
#else
#define IWRAM_FN __attribute__((section(".iwram"), long_call, target("arm"), noinline))
#endif

#define SPF 176              // samples per frame: 16777216 Hz / 1596 cycles = 10512 Hz = 176 per 280896-cycle frame
#define TIMER_RELOAD (65536 - 1596)

typedef struct { u8 note, len; } Step;   // MIDI note (0 = rest), length in steps
enum { ENV_PLUCK, ENV_LEAD, ENV_BASS };
enum { W_SINE, W_TRI };
typedef struct { const Step *steps; u8 wave, env, vol; } Track;
typedef struct { u8 stepFrames; Track t[3]; } Song;

static const Step day_lead[] = {{72, 4}, {76, 2}, {79, 2}, {81, 4}, {79, 2}, {76, 2}, {77, 4}, {76, 2}, {74, 2}, {74, 6}, {0, 2}, {72, 4}, {76, 2}, {79, 2}, {84, 4}, {83, 2}, {81, 2}, {79, 2}, {77, 2}, {76, 2}, {74, 2}, {72, 6}, {0, 2}, {0, 2}, {77, 2}, {81, 2}, {84, 2}, {79, 6}, {76, 2}, {77, 2}, {76, 2}, {74, 2}, {72, 2}, {74, 6}, {0, 2}, {0, 2}, {77, 2}, {81, 2}, {84, 2}, {84, 4}, {79, 4}, {79, 2}, {77, 2}, {74, 2}, {71, 2}, {72, 8}, {0, 0}};
static const Step day_arp[] = {{60, 2}, {67, 2}, {64, 2}, {67, 2}, {60, 2}, {69, 2}, {64, 2}, {69, 2}, {60, 2}, {69, 2}, {65, 2}, {69, 2}, {62, 2}, {71, 2}, {67, 2}, {71, 2}, {60, 2}, {67, 2}, {64, 2}, {67, 2}, {60, 2}, {69, 2}, {64, 2}, {69, 2}, {60, 2}, {69, 2}, {65, 2}, {69, 2}, {60, 2}, {67, 2}, {64, 2}, {67, 2}, {60, 2}, {69, 2}, {65, 2}, {69, 2}, {60, 2}, {67, 2}, {64, 2}, {67, 2}, {62, 2}, {69, 2}, {65, 2}, {69, 2}, {62, 2}, {71, 2}, {67, 2}, {71, 2}, {60, 2}, {69, 2}, {65, 2}, {69, 2}, {60, 2}, {67, 2}, {64, 2}, {67, 2}, {62, 2}, {71, 2}, {67, 2}, {71, 2}, {60, 2}, {67, 2}, {64, 2}, {67, 2}, {0, 0}};
static const Step day_bass[] = {{48, 4}, {55, 4}, {57, 4}, {52, 4}, {53, 4}, {48, 4}, {55, 4}, {50, 4}, {48, 4}, {55, 4}, {57, 4}, {52, 4}, {53, 4}, {48, 4}, {48, 4}, {55, 4}, {53, 4}, {48, 4}, {48, 4}, {55, 4}, {50, 4}, {57, 4}, {55, 4}, {50, 4}, {53, 4}, {48, 4}, {48, 4}, {55, 4}, {55, 4}, {50, 4}, {48, 4}, {55, 4}, {0, 0}};
static const Step night_lead[] = {{76, 8}, {77, 4}, {76, 4}, {72, 8}, {71, 4}, {68, 4}, {76, 8}, {79, 4}, {77, 4}, {77, 4}, {74, 4}, {71, 8}, {0, 4}, {72, 4}, {76, 4}, {72, 4}, {69, 8}, {68, 8}, {69, 4}, {72, 4}, {67, 4}, {72, 4}, {74, 4}, {77, 4}, {76, 4}, {71, 4}, {0, 0}};
static const Step night_arp[] = {{60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {65, 1}, {69, 1}, {65, 1}, {60, 1}, {65, 1}, {69, 1}, {65, 1}, {64, 1}, {68, 1}, {71, 1}, {68, 1}, {64, 1}, {68, 1}, {71, 1}, {68, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {64, 1}, {68, 1}, {71, 1}, {68, 1}, {64, 1}, {68, 1}, {71, 1}, {68, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {64, 1}, {69, 1}, {64, 1}, {60, 1}, {65, 1}, {69, 1}, {65, 1}, {60, 1}, {65, 1}, {69, 1}, {65, 1}, {64, 1}, {68, 1}, {71, 1}, {68, 1}, {64, 1}, {68, 1}, {71, 1}, {68, 1}, {60, 1}, {65, 1}, {69, 1}, {65, 1}, {60, 1}, {65, 1}, {69, 1}, {65, 1}, {60, 1}, {64, 1}, {67, 1}, {64, 1}, {60, 1}, {64, 1}, {67, 1}, {64, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {64, 1}, {68, 1}, {71, 1}, {68, 1}, {64, 1}, {68, 1}, {71, 1}, {68, 1}, {0, 0}};
static const Step night_bass[] = {{57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {53, 2}, {53, 2}, {53, 2}, {53, 2}, {52, 2}, {52, 2}, {52, 2}, {52, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {50, 2}, {50, 2}, {50, 2}, {50, 2}, {52, 2}, {52, 2}, {52, 2}, {52, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {57, 2}, {53, 2}, {53, 2}, {53, 2}, {53, 2}, {52, 2}, {52, 2}, {52, 2}, {52, 2}, {53, 2}, {53, 2}, {53, 2}, {53, 2}, {48, 2}, {48, 2}, {48, 2}, {48, 2}, {50, 2}, {50, 2}, {50, 2}, {50, 2}, {52, 2}, {52, 2}, {52, 2}, {52, 2}, {0, 0}};
static const Step king_lead[] = {{74, 6}, {0, 2}, {77, 4}, {76, 2}, {74, 2}, {70, 6}, {0, 2}, {69, 4}, {73, 4}, {74, 4}, {81, 4}, {79, 2}, {77, 2}, {76, 2}, {74, 2}, {77, 8}, {76, 4}, {73, 4}, {0, 0}};
static const Step king_arp[] = {{62, 1}, {65, 1}, {69, 1}, {65, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {58, 1}, {62, 1}, {65, 1}, {62, 1}, {58, 1}, {62, 1}, {65, 1}, {62, 1}, {57, 1}, {61, 1}, {64, 1}, {61, 1}, {57, 1}, {61, 1}, {64, 1}, {61, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1}, {58, 1}, {62, 1}, {65, 1}, {62, 1}, {58, 1}, {62, 1}, {65, 1}, {62, 1}, {57, 1}, {61, 1}, {64, 1}, {61, 1}, {57, 1}, {61, 1}, {64, 1}, {61, 1}, {0, 0}};
static const Step king_bass[] = {{50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {58, 1}, {0, 1}, {58, 1}, {0, 1}, {58, 1}, {0, 1}, {58, 1}, {0, 1}, {57, 1}, {0, 1}, {57, 1}, {0, 1}, {57, 1}, {0, 1}, {57, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {50, 1}, {0, 1}, {58, 1}, {0, 1}, {58, 1}, {0, 1}, {58, 1}, {0, 1}, {58, 1}, {0, 1}, {57, 1}, {0, 1}, {57, 1}, {0, 1}, {57, 1}, {0, 1}, {57, 1}, {0, 1}, {0, 0}};

static const Song SONGS[MUS_COUNT] = {
    [MUS_DAY] = {22, {{day_lead, W_SINE, ENV_LEAD, 150}, {day_arp, W_SINE, ENV_PLUCK, 110}, {day_bass, W_TRI, ENV_BASS, 120}}},
    [MUS_NIGHT] = {18, {{night_lead, W_SINE, ENV_LEAD, 140}, {night_arp, W_SINE, ENV_PLUCK, 90}, {night_bass, W_TRI, ENV_BASS, 130}}},
    [MUS_KING] = {14, {{king_lead, W_SINE, ENV_LEAD, 150}, {king_arp, W_SINE, ENV_PLUCK, 90}, {king_bass, W_TRI, ENV_BASS, 150}}},
};

// Phase steps (Q32 of a wave cycle per sample) for MIDI 60..71; other octaves shift.
static const u32 PITCH[12] = {106894335, 113250603, 119984834, 127119503, 134678422, 142686818,
                              151171418, 160160538, 169684179, 179774126, 190464052, 201789633};
static const s8 SINE_ROM[256] = {0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46, 49, 51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78, 81, 83, 85, 88, 90, 92, 94, 96, 98, 100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116, 117, 118, 120, 121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127, 127, 127, 127, 127, 126, 126, 126, 125, 125, 124, 123, 122, 122, 121, 120, 118, 117, 116, 115, 113, 112, 111, 109, 107, 106, 104, 102, 100, 98, 96, 94, 92, 90, 88, 85, 83, 81, 78, 76, 73, 71, 68, 65, 63, 60, 57, 54, 51, 49, 46, 43, 40, 37, 34, 31, 28, 25, 22, 19, 16, 12, 9, 6, 3, 0, -3, -6, -9, -12, -16, -19, -22, -25, -28, -31, -34, -37, -40, -43, -46, -49, -51, -54, -57, -60, -63, -65, -68, -71, -73, -76, -78, -81, -83, -85, -88, -90, -92, -94, -96, -98, -100, -102, -104, -106, -107, -109, -111, -112, -113, -115, -116, -117, -118, -120, -121, -122, -122, -123, -124, -125, -125, -126, -126, -126, -127, -127, -127, -127, -127, -127, -127, -126, -126, -126, -125, -125, -124, -123, -122, -122, -121, -120, -118, -117, -116, -115, -113, -112, -111, -109, -107, -106, -104, -102, -100, -98, -96, -94, -92, -90, -88, -85, -83, -81, -78, -76, -73, -71, -68, -65, -63, -60, -57, -54, -51, -49, -46, -43, -40, -37, -34, -31, -28, -25, -22, -19, -16, -12, -9, -6, -3};

// Everything the interrupt touches lives in IWRAM (plain .bss / .data on the GBA).
static s8 wave[2][256];
static s8 buf[2][SPF] __attribute__((aligned(4)));
typedef struct { const Step *pos; u16 left; u32 phase, inc; s16 env; u8 amp, lastStep; } Voice;
static Voice voice[3];
static volatile u8 want, on = 1;
static u8 cur, ready;
static s16 master;   // 0..64

static void IWRAM_FN start_song(int s) {
    cur = (u8)s;
    for (int v = 0; v < 3; v++) {
        voice[v].pos = s ? SONGS[s].t[v].steps : 0;
        voice[v].left = 0;
        voice[v].env = 0;
    }
}

static void IWRAM_FN tick(void) {
    // Fade out to switch songs (or to stop), then fade in.
    int target = (on && want == cur && cur) ? 64 : 0;
    if (master > target) master -= 2; else if (master < target) master++;
    if (master <= 0 && cur != want) start_song(want);
    if (!cur) return;
    const Song *song = &SONGS[cur];
    for (int v = 0; v < 3; v++) {
        Voice *o = &voice[v];
        const Track *t = &song->t[v];
        if (o->left == 0) {
            if (!o->pos->len) o->pos = t->steps;   // loop
            const Step *st = o->pos++;
            o->left = (u16)(st->len * song->stepFrames);
            o->lastStep = 0;
            if (st->note) {
                int n = st->note, oct = n / 12 - 5;
                u32 inc = PITCH[n % 12];
                o->inc = oct >= 0 ? inc << oct : inc >> -oct;
                o->env = t->env == ENV_PLUCK ? 255 : 0;
            } else o->lastStep = 1;   // a rest: let the last note die away
        }
        // Envelopes, once a frame.
        int e = o->env;
        if (o->lastStep || o->left <= 3) e = e * 3 / 4;                         // release (no clicks between notes)
        else if (t->env == ENV_PLUCK) e = e * 238 >> 8;                          // music box: ping, then fade
        else if (t->env == ENV_LEAD) { if (o->left + 6 >= (u16)(o->pos[-1].len * song->stepFrames) && e < 255) e += 40; else if (e > 150) e = e * 252 >> 8; }
        else { if (e < 200 && o->left + 3 >= (u16)(o->pos[-1].len * song->stepFrames)) e += 70; else if (e > 120) e = e * 250 >> 8; }
        if (e > 255) e = 255;
        o->env = (s16)e;
        o->amp = (u8)((e * t->vol * master) >> 14);
        o->left--;
    }
}

static void IWRAM_FN mix(s8 *dst) {
    if (!cur || master <= 0) { for (int i = 0; i < SPF; i++) dst[i] = 0; return; }
    const s8 *w0 = wave[SONGS[cur].t[0].wave], *w1 = wave[SONGS[cur].t[1].wave], *w2 = wave[SONGS[cur].t[2].wave];
    u32 p0 = voice[0].phase, p1 = voice[1].phase, p2 = voice[2].phase;
    u32 i0 = voice[0].inc, i1 = voice[1].inc, i2 = voice[2].inc;
    int a0 = voice[0].amp, a1 = voice[1].amp, a2 = voice[2].amp;
    for (int i = 0; i < SPF; i++) {
        int s = w0[p0 >> 24] * a0 + w1[p1 >> 24] * a1 + w2[p2 >> 24] * a2;
        s >>= 9;
        dst[i] = (s8)(s > 127 ? 127 : s < -127 ? -127 : s);
        p0 += i0; p1 += i1; p2 += i2;
    }
    voice[0].phase = p0; voice[1].phase = p1; voice[2].phase = p2;
}

// VBlank: play the buffer mixed last time, then mix the next one.
static void IWRAM_FN irq(void) {
    u16 f = REG_IF;
    if (f & 1) {
        REG_DMA1CNT_H = 0;
        REG_DMA1SAD = (u32)(uintptr_t)buf[ready];
        REG_DMA1CNT_H = 0xB640;   // on, start on FIFO request, 32-bit, repeat, fixed destination
        ready ^= 1;
        tick();
        mix(buf[ready]);
    }
    REG_IF = f;
#ifndef HOST_CHECK
    *(volatile u16 *)0x03007FF8 |= f;   // the BIOS's copy, for IntrWait
#endif
}

void music_init(void) {
    for (int i = 0; i < 256; i++) {
        wave[W_SINE][i] = SINE_ROM[i];
        int tri = i < 64 ? i * 2 : i < 192 ? 255 - i * 2 : i * 2 - 512;   // -128..127 triangle
        wave[W_TRI][i] = (s8)(tri > 127 ? 127 : tri < -127 ? -127 : tri);
    }
    REG_SOUNDCNT_H = 0x0002 | 0x0300 | 0x0800;   // DMG 100%, Direct Sound A at 50% to both speakers on timer 0, FIFO reset
    REG_TM0CNT_H = 0;
    REG_TM0CNT_L = TIMER_RELOAD;
    REG_TM0CNT_H = 0x0080;
    REG_DMA1DAD = FIFO_A_ADDR;
#ifndef HOST_CHECK
    REG_IME = 0;
    *(volatile u32 *)0x03007FFC = (u32)(uintptr_t)irq;
    REG_DISPSTAT |= 0x0008;   // VBlank interrupt
    REG_IE |= 1;
    REG_IME = 1;
#else
    (void)irq;
#endif
}
void music_enable(int enable) { on = (u8)(enable != 0); }
void music_play(int song) { if (song >= 0 && song < MUS_COUNT) want = (u8)song; }
