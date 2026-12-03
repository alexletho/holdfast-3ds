// The 3DS bottom screen: the dashboard (day, hearts, moves, what the cursor is on, what is next in the wall,
// night progress) and the touch buttons. Layout and wording are in dash_text.c; this file only draws.
#ifndef HOLDFAST_DASH_H
#define HOLDFAST_DASH_H

#include <citro2d.h>
#include "session.h"

// Loads romfs:/gfx/ui.t3x. Call after romfsInit and C2D_Init, and after fieldview_init (the cards reuse its
// sprites). `font` is the app's system font (NULL = the default font); it is shared, not owned.
void dash_init(C2D_Font font);
// The day or night dashboard (the menus draw the other screens): once per frame, with the bottom target already
// set as the scene. Ends with dash_draw_controls.
void dash_draw(const Session *s);
// The touch buttons for the current state, then the message banner on top. After a menus_* view.
void dash_draw_controls(const Session *s);
void dash_exit(void);

#endif
