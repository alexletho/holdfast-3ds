// Holdfast game flow for the 3DS front end: the GBA's main.c without drawing, sound playback or coach tips.
// Platform-free: the app feeds one Input per 1/60 s frame and reads back the screen, messages, queued sounds
// and combat events. Settings and the run live here; the app saves them when wantSave is set.
#ifndef HOLDFAST_SESSION_H
#define HOLDFAST_SESSION_H

#include <stdint.h>
#include <stdbool.h>
#include "game.h"
#include "boardanim.h"
#include "nightanim.h"

enum { BTN_A = 1, BTN_B = 2, BTN_SELECT = 4, BTN_START = 8, BTN_RIGHT = 16, BTN_LEFT = 32, BTN_UP = 64, BTN_DOWN = 128,
       BTN_R = 256, BTN_L = 512 };
enum { TA_NONE, TA_UNDO, TA_NIGHT, TA_MENU, TA_SPEED1, TA_SPEED2, TA_SPEED4, TA_PERK0, TA_PERK1, TA_PERK2,
       TA_TITLE0 /* + item index */ };
// pressed: new this frame. held: down now. repeated: pressed, or a direction auto-repeating.
typedef struct { uint16_t pressed, held, repeated; uint8_t touch; } Input;
// The gallery's pages (SELECT on the title) and the Rat Kings in its crowd.
enum { SAMPLE_PAGE_CHESTS = 4, SAMPLE_PAGE_BERGS, SAMPLE_PAGE_MICE, SAMPLE_PAGES, SAMPLE_KINGS = 2 };
enum { SCR_TITLE, SCR_PLAY, SCR_PAUSE, SCR_HELP, SCR_SAMPLE };   // SCR_SAMPLE: the milestone 2 gallery (SELECT on the title)
// Title and pause menu items. A touch button's action is TA_TITLE0 + item on both screens.
enum { TI_CONTINUE, TI_NEW, TI_HELP, TI_TIPS, TI_SOUND, TI_MUSIC, TITLE_ITEMS };
enum { PI_RESUME, PI_HELP, PI_MUSIC, PI_TIPS, PI_TITLE, PAUSE_ITEMS };
// The title and pause menus are drawn as a grid of this many columns, in item order (dash_text.c's menu_grid);
// the title is navigated the same way: UP/DOWN move a row, LEFT/RIGHT a column.
#define TITLE_COLS 2
// Circle Pad positions within this distance of the centre (about 156 at full tilt) steer nowhere.
#define STICK_DEADZONE 40
#define FRAME_EVENTS (4 * MAX_CEVENTS)

typedef struct {
    Game g;                     // the run
    uint8_t screen, titleSel, pauseSel, helpPage, perkSel;
    int8_t cx, cy;              // cursor: row -1 = wall (WALL_ROW), BH = water (WATER_ROW)
    bool grabbed, confirmEnd, inspecting, canUndo, tookDamage, overRecorded;
    Game undoGame; int8_t undoCx, undoCy;
    bool undoSimple; Event undoSwap;   // the last move was a plain swap: undo plays it backwards
    uint8_t speed;              // 1, 2 or 4
    int autoNight, idleFrames;
    char msg[192]; int msgTimer;   // long enough for an event announcement (name, text and how long it lasts)
    EventLog dayLog;            // last day action's events (Milestone 2 animates them)
    uint32_t dayLogSeq;         // goes up each time dayLog is refilled
    BoardAnim anim;             // the board on screen, playing dayLog's events back (day input waits for it)
    CEvent frameEvents[FRAME_EVENTS]; int nFrameEvents;   // this frame's combat events, all speed steps
    NightAnim night;            // each cat's last shot and the mice fading out, fed from frameEvents (nightanim.c)
    uint8_t sfx[16]; int nSfx;  // sounds requested this frame
    bool wantSave;              // set at the GBA's save points; the app writes the file and clears it
    // persisted settings
    uint8_t tipsOff, firstMoveDone, soundOff, musicOff; uint16_t seen; int16_t runs[5]; bool hasGame;
    // internal flow state
    uint8_t lastEvent, helpReturn;   // lastEvent: announces "<event> is over"; helpReturn: screen to go back to
    uint32_t frameCount, lastShotSound;
    // gallery: full idle (breathing, tails, ears) or blinking only, also in the game; the sample's merge pop and crowd
    bool idleFull, sampleCrowd; uint32_t samplePop; uint8_t samplePage;   // samplePage: the gallery page, 0..SAMPLE_PAGES-1
} Session;

void session_init(Session *s);                       // defaults, title screen
void session_title(Session *s);                      // the title, on Continue if there is a run (after loading a save)
void session_new_game(Session *s, uint32_t seed);    // GBA start_game(true)
void session_continue(Session *s);                   // GBA start_game(false): uses s->g as loaded
void session_frame(Session *s, const Input *in);     // one 1/60 s frame of game flow
int  session_rank(const Session *s, int day);        // GBA rank_for
// The Circle Pad as one direction bit (BTN_UP/DOWN/LEFT/RIGHT) or 0: only its dominant axis, past STICK_DEADZONE,
// so an off-axis push never steers two ways at once. dy grows upward, as hidCircleRead reports it.
uint16_t input_stick_dirs(int dx, int dy);

#endif
