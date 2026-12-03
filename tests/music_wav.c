// Renders the background music to WAV files on the desktop: cc -DHOST_CHECK -Isource tests/music_wav.c -o build/music_wav
// ./build/music_wav OUTDIR   -> day.wav, night.wav, king.wav (40 s each) plus peak / clipping stats.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
uint8_t host_io[0x400], host_pal[0x400], host_vram[0x18000], host_oam[0x400], host_sram[0x10000];
#include "../source/music.c"

static void put32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void put16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    const char *names[MUS_COUNT] = {0, "day", "night", "king"};
    music_init();
    for (int s = MUS_DAY; s < MUS_COUNT; s++) {
        // fresh start
        cur = 0; master = 0; want = 0; memset(voice, 0, sizeof voice);
        music_play(s);
        int frames = 60 * 40, n = frames * SPF, peak = 0, clip = 0; double rms = 0;
        int8_t *pcm = malloc(n);
        for (int fr = 0; fr < frames; fr++) {
            tick(); mix(buf[0]);
            for (int i = 0; i < SPF; i++) {
                int v = buf[0][i]; pcm[fr * SPF + i] = (int8_t)v;
                if (abs(v) > peak) peak = abs(v);
                if (abs(v) >= 127) clip++;
                rms += v * v;
            }
        }
        char path[512]; snprintf(path, sizeof path, "%s/%s.wav", dir, names[s]);
        FILE *f = fopen(path, "wb");
        fwrite("RIFF", 4, 1, f); put32(f, 36 + n); fwrite("WAVEfmt ", 8, 1, f);
        put32(f, 16); put16(f, 1); put16(f, 1); put32(f, 10512); put32(f, 10512); put16(f, 1); put16(f, 8);
        fwrite("data", 4, 1, f); put32(f, n);
        for (int i = 0; i < n; i++) fputc((uint8_t)(pcm[i] + 128), f);
        fclose(f); free(pcm);
        printf("%-6s peak %3d/127  rms %5.1f  clipped samples %d\n", names[s], peak, sqrt(rms / n), clip);
    }
    return 0;
}
