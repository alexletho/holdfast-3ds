// Holdfast for the 3DS: front end (libctru + citro2d) around the shared rules in game.c. This file is the loop
// and the platform glue; the game flow is in session.c, the screens in fieldview.c, dash.c and menus.c.
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include "../../source/game.h"
#include "script.h"
#include "session.h"
#include "save3ds.h"
#include "fieldview.h"
#include "puppetview.h"
#include "dash.h"
#include "dash_text.h"
#include "menus.h"
#include "audio.h"

// Held directions repeat after REPEAT_FIRST frames, then every REPEAT_NEXT frames: the GBA's input_update.
#define REPEAT_FIRST 16
#define REPEAT_NEXT 5
#define DIRS (BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)

static Session sess;

// The 3DS keys as the GBA-style button bits. The D-pad steers here; the Circle Pad is read apart (read_stick).
static uint16_t buttons(uint32_t k) {
    static const struct { uint32_t key; uint16_t bit; } map[] = {
        {KEY_A, BTN_A}, {KEY_B, BTN_B}, {KEY_SELECT, BTN_SELECT}, {KEY_START, BTN_START},
        {KEY_DRIGHT, BTN_RIGHT}, {KEY_DLEFT, BTN_LEFT}, {KEY_DUP, BTN_UP}, {KEY_DDOWN, BTN_DOWN}, {KEY_R, BTN_R}, {KEY_L, BTN_L},
    };
    uint16_t b = 0;
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++) if (k & map[i].key) b |= map[i].bit;
    return b;
}

// The Circle Pad as one direction: its dominant axis past the deadzone, so a diagonal push never steers two ways
// (libctru's KEY_CPAD_* bits are per axis and would). The script build steers with its own keys only.
static uint16_t read_stick(void) {
    if (script_active()) return 0;
    circlePosition cp;
    hidCircleRead(&cp);
    return input_stick_dirs(cp.dx, cp.dy);
}

// This frame's Input from the held keys and the stick: new presses, and held directions auto-repeating (the GBA's
// input_update; the stick repeats the same way as the D-pad).
static Input read_input(uint32_t heldKeys, uint16_t stick) {
    static uint16_t prev;
    static int repTimer;
    uint16_t now = buttons(heldKeys) | stick;
    Input in = {(uint16_t)(now & ~prev), now, (uint16_t)(now & ~prev), TA_NONE};
    uint16_t dirs = now & DIRS;
    if (dirs && (dirs & prev)) {
        if (++repTimer >= REPEAT_FIRST) { in.repeated |= dirs; repTimer = REPEAT_FIRST - REPEAT_NEXT; }
    } else repTimer = 0;
    prev = now;
    return in;
}

static void save(void) {
    if (save3ds_write(SAVE3DS_PATH, &sess)) return;
    snprintf(sess.msg, sizeof sess.msg, "Could not save to the SD card");
    sess.msgTimer = 150;
}

int main(void) {
    osSetSpeedupEnable(true);   // New 3DS: 804 MHz and the L2 cache; does nothing on an Old 3DS
    romfsInit();
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(8192);   // room for a crowd of mouse puppets (about 10 parts each)
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    // The console's own system font, loaded at run time; the default font if that fails.
    cfguInit();
    u8 region = 0;
    C2D_Font font = NULL;
    if (R_SUCCEEDED(CFGU_SecureInfoGetRegion(&region))) font = C2D_FontLoadSystem((CFG_Region)region);

    fieldview_init(font);
    puppetview_init();
    dash_init(font);
    menus_init(font);
    audio_init();
    save3ds_read(SAVE3DS_PATH, &sess);   // settings, best runs and the run in progress; defaults if none
    session_title(&sess);
    script_init();

    // HOME -> close ends aptMainLoop (as does the script's quit).
    while (aptMainLoop()) {
        hidScanInput();
        Input in = read_input(script_keys(hidKeysHeld()), read_stick());
        if (!script_active() && (hidKeysDown() & KEY_TOUCH)) {   // a tap on a bottom-screen button
            touchPosition tp;
            hidTouchRead(&tp);
            in.touch = dash_hit(&sess, tp.px, tp.py);
        }
        session_frame(&sess, &in);
        if (!sess.soundOff) for (int i = 0; i < sess.nSfx; i++) audio_sfx(sess.sfx[i]);
        if (sess.wantSave) { sess.wantSave = false; save(); }   // the session's save points

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        script_frame_begun();
        C2D_TargetClear(top, C2D_Color32(0x20, 0x30, 0x50, 0xFF));
        C2D_SceneBegin(top);
        if (!menus_draw_top(&sess)) fieldview_draw(&sess);
        C2D_TargetClear(bottom, C2D_Color32(0x20, 0x30, 0x50, 0xFF));
        C2D_SceneBegin(bottom);
        if (menus_draw_bottom(&sess)) dash_draw_controls(&sess);
        else dash_draw(&sess);
        script_frame_ending();
        C3D_FrameEnd(0);

        script_after_frame(&sess.g);
        if (script_wants_quit()) break;
    }

    // Quitting never writes the live game (mid-night, mid-reward): Continue resumes at the last save point, as on
    // the GBA. Only a save point still pending is written.
    if (sess.wantSave) { sess.wantSave = false; save(); }
    script_finish();   // script mode: done.txt, after the last file write
    audio_exit();
    menus_exit();
    dash_exit();
    puppetview_exit();
    fieldview_exit();
    if (font) C2D_FontFree(font);
    cfguExit();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    romfsExit();
    return 0;
}
