#ifdef SCRIPT
#include "script.h"
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "../../tests/scenarios.h"

#define DIR_BASE "sdmc:/3ds/Holdfast"
#define MAX_TOKENS 512

static char *text;                 // the script file, split in place into tokens
static char *tokens[MAX_TOKENS];
static int nTokens, pos, waitFrames;
static bool active, quit, releaseNext;
static uint32_t pressed;           // keys for the coming frame

// Records a failed step in errors.txt so emu_run.sh can tell the run did not fully work.
static void fail(const char *what, const char *name) {
    FILE *f = fopen(DIR_BASE "/errors.txt", "ab");
    if (!f) return;
    fprintf(f, "%s %s\n", what, name);
    fclose(f);
}

void script_init(void) {
    mkdir("sdmc:/3ds", 0777); mkdir(DIR_BASE, 0777); mkdir(DIR_BASE "/shots", 0777);
    FILE *f = fopen(DIR_BASE "/script.txt", "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fail("read", "script.txt"); fclose(f); return; }
    text = malloc((size_t)n + 1);
    if (!text) { fail("alloc", "script.txt"); fclose(f); return; }
    n = (long)fread(text, 1, (size_t)n, f);
    text[n] = 0;
    fclose(f);
    for (char *t = strtok(text, " \t\r\n"); t && nTokens < MAX_TOKENS; t = strtok(NULL, " \t\r\n")) tokens[nTokens++] = t;
    active = true;
}

bool script_active(void) { return active; }
bool script_wants_quit(void) { return quit; }

uint32_t script_keys(uint32_t realKeysHeld) { return active ? pressed : realKeysHeld; }

// Saves both screens as one 400x480 24-bit BMP: the top screen above, the bottom one centred below on black.
// The framebuffers are BGR8, column-major and rotated: screen pixel (x, y) is at (x * 240 + (239 - y)) * 3.
static void save_shot(const char *name) {
    char path[160];
    snprintf(path, sizeof path, DIR_BASE "/shots/%s.bmp", name);
    FILE *f = fopen(path, "wb");
    if (!f) { fail("open", name); return; }
    bool ok = true;
    const uint8_t *top = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL);
    const uint8_t *bot = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, NULL, NULL);
    uint32_t size = 54 + 400 * 480 * 3;
    uint8_t hdr[54] = {'B', 'M'};
    memcpy(hdr + 2, &size, 4);
    uint32_t off = 54, dib = 40, w = 400, h = 480;
    uint16_t planes = 1, bpp = 24;
    memcpy(hdr + 10, &off, 4); memcpy(hdr + 14, &dib, 4);
    memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4);
    memcpy(hdr + 26, &planes, 2); memcpy(hdr + 28, &bpp, 2);
    ok = fwrite(hdr, 1, sizeof hdr, f) == sizeof hdr;
    static uint8_t row[400 * 3];
    for (int r = 479; r >= 0; r--) {   // BMP rows run bottom-up
        memset(row, 0, sizeof row);
        for (int x = 0; x < 400; x++) {
            const uint8_t *p = NULL;
            if (r < 240) p = top + (x * 240 + (239 - r)) * 3;
            else if (x >= 40 && x < 360) p = bot + ((x - 40) * 240 + (239 - (r - 240))) * 3;
            if (p) memcpy(row + x * 3, p, 3);
        }
        if (fwrite(row, 1, sizeof row, f) != sizeof row) ok = false;
    }
    if (fclose(f) != 0) ok = false;
    if (!ok) fail("write", name);
}

static void write_done(void) {
    FILE *f = fopen(DIR_BASE "/done.txt", "wb");
    if (!f) { fail("open", "done.txt"); }
    else { fputs("done\n", f); fclose(f); }
    quit = true;
}

static uint32_t key_token(const char *t) {
    static const struct { const char *name; uint32_t key; } map[] = {
        {"A", KEY_A}, {"B", KEY_B}, {"U", KEY_DUP}, {"D", KEY_DDOWN}, {"L", KEY_DLEFT}, {"R", KEY_DRIGHT},
        {"S", KEY_START}, {"E", KEY_SELECT}, {"RT", KEY_R}, {"LT", KEY_L},
    };
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++)
        if (!strcmp(t, map[i].name)) return map[i].key;
    return 0;
}

void script_after_frame(Game *g) {
    if (!active || quit) return;
    pressed = 0;
    if (releaseNext) { releaseNext = false; return; }   // a key is released for a frame before the next token
    if (waitFrames > 0) { waitFrames--; return; }
    while (pos < nTokens) {
        const char *t = tokens[pos++];
        if (t[0] == 'w' && t[1] >= '0' && t[1] <= '9') { waitFrames = atoi(t + 1); return; }
        if (!strncmp(t, "shot:", 5)) { save_shot(t + 5); continue; }
        if (!strcmp(t, "quit")) { write_done(); return; }
        if (!strcmp(t, "set:mixed")) { scen_mixed(g); continue; }
        if (!strcmp(t, "set:mice")) { scen_mice(g); continue; }
        if (!strcmp(t, "set:endnight")) { scen_endnight(g); continue; }
        if (!strcmp(t, "set:boss")) { scen_boss(g); continue; }
        if (!strncmp(t, "set:day=", 8)) { g->day = (int16_t)atoi(t + 8); continue; }
        if (!strncmp(t, "set:moves=", 10)) { g->moves = (int16_t)atoi(t + 10); continue; }
        uint32_t k = key_token(t);
        if (k) { pressed = k; releaseNext = true; return; }
    }
    write_done();   // ran out of tokens
}
#endif
