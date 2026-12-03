// Holdfast for the 3DS: front end (libctru + citro2d) around the shared rules in game.c.
#include <3ds.h>
#include <citro2d.h>
#include "../../source/game.h"
#include "script.h"
#include "session.h"
#include "fieldview.h"

static Session sess;

// Temporary until Task 9: the 3DS keys as the GBA-style button bits.
static uint16_t buttons(uint32_t k) {
    static const struct { uint32_t key; uint16_t bit; } map[] = {
        {KEY_A, BTN_A}, {KEY_B, BTN_B}, {KEY_SELECT, BTN_SELECT}, {KEY_START, BTN_START},
        {KEY_DRIGHT | KEY_CPAD_RIGHT, BTN_RIGHT}, {KEY_DLEFT | KEY_CPAD_LEFT, BTN_LEFT},
        {KEY_DUP | KEY_CPAD_UP, BTN_UP}, {KEY_DDOWN | KEY_CPAD_DOWN, BTN_DOWN}, {KEY_R, BTN_R}, {KEY_L, BTN_L},
    };
    uint16_t b = 0;
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++) if (k & map[i].key) b |= map[i].bit;
    return b;
}


int main(void) {
    romfsInit();
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    // The console's own system font, loaded at run time; the default font if that fails.
    cfguInit();
    u8 region = 0;
    C2D_Font font = NULL;
    if (R_SUCCEEDED(CFGU_SecureInfoGetRegion(&region))) font = C2D_FontLoadSystem((CFG_Region)region);

    C2D_TextBuf buf = C2D_TextBufNew(64);
    C2D_Text title;
    C2D_TextFontParse(&title, font, buf, "Holdfast");
    C2D_TextOptimize(&title);

    fieldview_init();
    session_init(&sess);
    session_new_game(&sess, 1);
    uint16_t lastHeld = 0;
    script_init();
    while (aptMainLoop()) {
        hidScanInput();
        uint32_t held = script_keys(hidKeysHeld());
        if (!script_active() && (hidKeysDown() & KEY_START)) break;   // placeholder exit until Task 9
        uint16_t now = buttons(held);
        Input in = {(uint16_t)(now & ~lastHeld), now, (uint16_t)(now & ~lastHeld), 0};
        lastHeld = now;
        session_frame(&sess, &in);
        sess.wantSave = false;   // no saves until Task 9

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(0x20, 0x30, 0x50, 0xFF));
        C2D_SceneBegin(top);
        fieldview_draw(&sess);
        C2D_TargetClear(bottom, C2D_Color32(0x20, 0x30, 0x50, 0xFF));
        C2D_SceneBegin(bottom);
        C2D_DrawText(&title, C2D_AlignCenter | C2D_AtBaseline | C2D_WithColor, 160.0f, 130.0f, 0.5f,  1.2f, 1.2f, C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF));
        C3D_FrameEnd(0);

        script_after_frame(&sess.g);
        if (script_wants_quit()) break;
    }

    fieldview_exit();
    C2D_TextBufDelete(buf);
    if (font) C2D_FontFree(font);
    cfguExit();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    romfsExit();
    return 0;
}
