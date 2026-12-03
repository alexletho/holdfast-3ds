// Holdfast for the 3DS: front end (libctru + citro2d) around the shared rules in game.c.
#include <3ds.h>
#include <citro2d.h>
#include "../../source/game.h"
#include "script.h"

static Game game;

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

    script_init();
    while (aptMainLoop()) {
        hidScanInput();
        uint32_t held = script_keys(hidKeysHeld());
        if (!script_active() && (hidKeysDown() & KEY_START)) break;   // placeholder exit until Task 9
        (void)held;

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, C2D_Color32(0x20, 0x30, 0x50, 0xFF));
        C2D_SceneBegin(top);
        C2D_DrawText(&title, C2D_AlignCenter | C2D_AtBaseline | C2D_WithColor, 200.0f, 130.0f, 0.5f,  1.2f, 1.2f, C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF));
        C2D_TargetClear(bottom, C2D_Color32(0x20, 0x30, 0x50, 0xFF));
        C2D_SceneBegin(bottom);
        C2D_DrawText(&title, C2D_AlignCenter | C2D_AtBaseline | C2D_WithColor, 160.0f, 130.0f, 0.5f,  1.2f, 1.2f, C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF));
        C3D_FrameEnd(0);

        script_after_frame(&game);
        if (script_wants_quit()) break;
    }

    C2D_TextBufDelete(buf);
    if (font) C2D_FontFree(font);
    cfguExit();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    romfsExit();
    return 0;
}
