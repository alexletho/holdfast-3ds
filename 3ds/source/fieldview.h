// The 3DS top screen: the field (wall, board, shore, sea, mice, shots, cursor), drawn with citro2d.
// Named fieldview.* because tex3ds generates its own field.h from gfx/field.t3s.
#ifndef HOLDFAST_FIELDVIEW_H
#define HOLDFAST_FIELDVIEW_H

#include <citro2d.h>
#include "session.h"

void fieldview_init(C2D_Font font);        // loads romfs:/gfx/field.t3x; call after romfsInit and C2D_Init (font may be NULL)
void fieldview_draw(const Session *s);     // once per frame, with the top target already set as the scene
void fieldview_exit(void);
void fieldview_draw_sample(const Session *s);   // the art sample's top screen
// Sprites for the bottom screen's cards (2x art: draw at scale 0.5 for the field's size). tex is NULL if none.
C2D_Image fieldview_tile_image(Tile t);
C2D_Image fieldview_enemy_image(int type);

#endif
