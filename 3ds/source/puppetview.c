#include "puppetview.h"
#include <3ds.h>
#include <citro2d.h>
#include "rigdata.h"

#define Z 0.5f

static C2D_SpriteSheet sheet;

void puppetview_init(void) {
    sheet = C2D_SpriteSheetLoad("romfs:/gfx/parts.t3x");
    if (!sheet) svcBreak(USERBREAK_PANIC);
    for (size_t i = 0; i < C2D_SpriteSheetCount(sheet); i++)
        C3D_TexSetFilter(C2D_SpriteSheetGetImage(sheet, i).tex, GPU_LINEAR, GPU_LINEAR);
}

void puppetview_exit(void) {
    if (sheet) C2D_SpriteSheetFree(sheet);
    sheet = NULL;
}

const Rig *puppet_tower_rig(int tier) {
    static const Rig *const R[4] = {&RIG_TOWER1, &RIG_TOWER2, &RIG_TOWER3, &RIG_TOWER4};
    return R[(tier < 1 ? 1 : tier > 4 ? 4 : tier) - 1];
}

void puppet_draw(const Rig *r, const Pose *p, float ox, float oy, float sx, float sy, float alpha) {
    if (!sheet) return;
    PartDraw d[64];
    int n = rig_solve(r, p, ox, oy, sx, sy, d);
    for (int i = 0; i < n; i++) {
        float a = d[i].alpha * alpha;
        if (a <= 0.01f) continue;
        C2D_ImageTint tint;
        bool tinted = a < 0.999f || p->flash > 0;
        if (tinted) C2D_PlainImageTint(&tint, C2D_Color32f(1, 1, 1, a), p->flash);
        C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, d[i].sprite), d[i].x, d[i].y, Z, d[i].angle,
                               tinted ? &tint : NULL, 0.5f * d[i].sx, 0.5f * d[i].sy);
    }
}
