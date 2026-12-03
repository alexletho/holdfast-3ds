// What the 3DS bottom screen says and where its touch buttons sit. Platform-free so the host tests can check it;
// dash.c does the drawing.
#ifndef HOLDFAST_DASH_TEXT_H
#define HOLDFAST_DASH_TEXT_H

#include <stdint.h>
#include "session.h"

typedef struct { int16_t x, y, w, h; uint8_t action; } TouchButton;
#define DASH_MAX_BUTTONS 8

// Pause menu items (button action is TA_TITLE0 + index, as on the title screen).
enum { PI_RESUME, PI_HELP, PI_MUSIC, PI_TIPS, PI_TITLE, PAUSE_ITEMS };

// The buttons for the current state. Day: Undo, Start night, Menu. Night: 1x, 2x, 4x, Menu. Reward: one per offer.
// Title and pause: one per item. Returns the count written (at most max).
int dash_buttons(const Session *s, TouchButton *out, int max);
// The action of the button containing (tx, ty), or TA_NONE.
uint8_t dash_hit(const Session *s, int tx, int ty);
// Label of a button from dash_buttons (points to out, or to a constant string).
const char *dash_button_label(const Session *s, uint8_t action, char *out, int cap);
// True when the button is the highlighted one (current speed, current menu item).
int dash_button_on(const Session *s, uint8_t action);
// What the cursor is on: a title ("Gun Cat III") and a line of detail. The GBA's describe_cursor, split in two.
void dash_cursor_text(const Session *s, char *title, int titleCap, char *body, int bodyCap);
// Night: mice still to kill (alive and not yet spawned), the night's total, and the left count per enemy type.
void dash_night_stats(const Session *s, int *left, int *total, int perType[E_COUNT]);

#endif
