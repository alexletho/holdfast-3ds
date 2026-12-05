// Game flow ported from the GBA's source/main.c (day_input, start_night, night_update, play_frame, start_game,
// the pause menu, the title menu, record_run, rank_for). No drawing, sound playback or coach tips: those come from
// the app. Sounds are queued in s->sfx, messages go to s->msg. The board's playback (s->anim, boardanim.c) runs here
// as the GBA's start_animation / update_animation calls do, and day input waits for it.
#include "session.h"
#include "sfx.h"
#include "texts.h"
#include <string.h>
#include <stdio.h>

// Four speed steps of up to MAX_CEVENTS events each must fit, so frameEvents never drops one.
typedef char frame_events_hold_four_steps[FRAME_EVENTS >= 4 * MAX_CEVENTS ? 1 : -1];

static void say(Session *s, const char *t) { snprintf(s->msg, sizeof s->msg, "%s", t); s->msgTimer = 150; }
static void sfx(Session *s, int id) { if (s->nSfx < (int)sizeof s->sfx) s->sfx[s->nSfx++] = (uint8_t)id; }
// The GBA's save_write(): the file says whether a run is in progress, so the title offers Continue.
static void save_point(Session *s) { s->hasGame = s->g.phase != PH_OVER; s->wantSave = true; }

// The playback's sounds and message for this call go out through the session's own queue and message.
static void anim_out(Session *s) {
    for (int i = 0; i < s->anim.nSfx; i++) sfx(s, s->anim.sfx[i]);
    if (s->anim.msg[0]) say(s, s->anim.msg);
    s->anim.nSfx = 0; s->anim.msg[0] = 0;
}
// The frame number the app draws this session_frame's result with (frameCount counts up at session_frame's end):
// boardanim's frames are in these numbers, so a mover's start is the frame fieldview first draws it at t == 0.
static uint32_t draw_frame(const Session *s) { return s->frameCount + 1; }
// The GBA's start_animation: play dayLog's events from the screen as it is now.
static void anim_start(Session *s) { boardanim_start(&s->anim, &s->g, &s->dayLog, draw_frame(s)); anim_out(s); }
static void anim_sync(Session *s) { boardanim_sync(&s->anim, &s->g); }

int session_rank(const Session *s, int day) {
    int better = 0;
    for (int i = 0; i < 6; i++) if (RIVAL_DAY[i] > day) better++;
    for (int i = 0; i < 5; i++) if (s->runs[i] > day) better++;
    return better + 1;
}
uint16_t input_stick_dirs(int dx, int dy) {
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (ax >= ay) return ax < STICK_DEADZONE ? 0 : dx > 0 ? BTN_RIGHT : BTN_LEFT;
    return ay < STICK_DEADZONE ? 0 : dy > 0 ? BTN_UP : BTN_DOWN;
}

static void record_run(Session *s, int day) {
    for (int i = 0; i < 5; i++) {
        if (day > s->runs[i]) {
            for (int j = 4; j > i; j--) s->runs[j] = s->runs[j - 1];
            s->runs[i] = (int16_t)day;
            return;
        }
    }
}

static void enter_title(Session *s) {
    s->screen = SCR_TITLE;
    anim_sync(s);
    s->titleSel = s->hasGame ? TI_CONTINUE : TI_NEW;
}

void session_title(Session *s) { enter_title(s); }

void session_init(Session *s) {
    memset(s, 0, sizeof *s);
    s->speed = 1;
    s->cx = 3; s->cy = 3;
    s->lastEvent = EVT_NONE;
    enter_title(s);
}

static void start_game(Session *s, bool fresh, uint32_t seed) {
    if (fresh) game_new(&s->g, seed);
    else {
        // Saves from before the lane was stored: take the King's lane from tonight's plan.
        Game *g = &s->g;
        if (!g->bossLane) for (int i = 0; i < g->nPlan; i++) if (g->plan[i].type == E_BOSS) g->bossLane = (uint8_t)(g->plan[i].col + 1);
    }
    s->screen = SCR_PLAY;
    s->grabbed = s->confirmEnd = s->inspecting = false;
    s->canUndo = false;
    s->cx = 3; s->cy = 3; s->speed = 1; s->idleFrames = 0; s->autoNight = 0;
    s->tookDamage = false;
    nightanim_reset(&s->night);
    s->overRecorded = false;
    s->perkSel = 0;
    s->lastEvent = fresh ? EVT_NONE : s->g.event;   // a continued game doesn't re-announce its event
    s->msg[0] = 0; s->msgTimer = 0;
    s->dayLog.n = 0;
    anim_sync(s);   // (the GBA's opening drop of a new board is not played here)
    save_point(s);
}
void session_new_game(Session *s, uint32_t seed) { start_game(s, true, seed); }
void session_continue(Session *s) { start_game(s, false, 0); }

static void start_night(Session *s) {
    Game *g = &s->g;
    s->canUndo = false;
    bool boss = false;
    for (int i = 0; i < g->nPlan; i++) if (g->plan[i].type == E_BOSS) boss = true;
    sfx(s, boss ? SFX_BOSS : SFX_NIGHT);
    game_end_day(g);
    s->speed = 1;
    s->grabbed = s->confirmEnd = false;
    s->msgTimer = 0;
    s->tookDamage = false;
    nightanim_reset(&s->night);
}

static void day_input(Session *s, const Input *in) {
    Game *g = &s->g;
    uint16_t P = in->pressed, R = in->repeated | in->pressed;
    if (R & (BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT | BTN_A | BTN_B | BTN_R)) s->idleFrames = 0;
    if (s->grabbed) {
        int dir = -1;
        if (P & BTN_UP) dir = D_UP;
        else if (P & BTN_DOWN) dir = D_DOWN;
        else if (P & BTN_LEFT) dir = D_LEFT;
        else if (P & BTN_RIGHT) dir = D_RIGHT;
        if (P & BTN_B) { s->grabbed = false; sfx(s, SFX_MENU); return; }
        if (P & BTN_A) {
            s->grabbed = false;
            if (s->cy >= 0 && s->cy < BH && g->board[s->cy][s->cx].kind == K_CACHE && g->board[s->cy][s->cx].tier > 0 &&
                game_open_cache(g, s->cx, s->cy, &s->dayLog) == OK) {
                s->dayLogSeq++;
                s->canUndo = false;
                anim_start(s);
                save_point(s);
            }
            return;
        }
        if (dir < 0) return;
        s->grabbed = false;
        s->undoGame = *g;
        s->undoCx = s->cx; s->undoCy = s->cy;
        int r = game_move(g, s->cx, s->cy, dir, &s->dayLog);
        s->dayLogSeq++;
        switch (r) {
        case OK:
            sfx(s, SFX_SWAP);
            s->firstMoveDone = 1;
            s->canUndo = true;
            // A plain swap (nothing matched) can be played backwards on undo.
            s->undoSimple = s->dayLog.n > 0 && s->dayLog.e[0].type == EV_SWAP;
            for (int i = 0; i < s->dayLog.n; i++)
                if (s->dayLog.e[i].type != EV_SWAP && s->dayLog.e[i].type != EV_STEP_END) s->undoSimple = false;
            if (s->undoSimple) s->undoSwap = s->dayLog.e[0];
            anim_start(s);
            if (dir == D_LEFT && s->cx > 0) s->cx--;
            if (dir == D_RIGHT && s->cx < BW - 1) s->cx++;
            if (dir == D_UP && s->cy > WALL_ROW && !(s->cy == 0 && g->wall[s->cx] != W_DOOR)) s->cy--;
            if (dir == D_DOWN && s->cy < BH - 1) s->cy++;
            save_point(s);
            break;
        case ERR_NO_MOVES: say(s, "No moves left!"); sfx(s, SFX_NOPE); break;
        case ERR_SAME: say(s, "Same tile."); break;
        case ERR_CANT_LEAVE: say(s, "Only heal tiles go up."); break;
        case ERR_NO_LAND: {
            char t[64]; snprintf(t, sizeof t, "%ss stay in %s.", BLOCK_NAME, WATER_THE); say(s, t); break;
        }
        case ERR_WATER_TAKEN: say(s, "That water is taken."); break;
        case ERR_HEARTS_FULL: say(s, "25 hearts is the most."); break;
        case ERR_NOT_DOOR: say(s, "Only doors open."); break;
        default: break;
        }
        if (r != OK && r != ERR_NO_MOVES) sfx(s, SFX_NOPE);
        return;
    }
    if (P & BTN_L) {
        if (!s->canUndo) { say(s, "Nothing to undo."); sfx(s, SFX_NOPE); }
        else {
            *g = s->undoGame;
            s->canUndo = false;
            s->cx = s->undoCx; s->cy = s->undoCy;
            s->confirmEnd = false;
            if (s->undoSimple) {
                // Play the swap backwards, then show the restored game.
                Event e = s->undoSwap;
                e.ax = s->undoSwap.bx; e.ay = s->undoSwap.by; e.bx = s->undoSwap.ax; e.by = s->undoSwap.ay;
                s->dayLog.e[0] = e; s->dayLog.n = 1;
                s->dayLogSeq++;
                anim_start(s);
            } else anim_sync(s);
            say(s, "Move undone.");
            sfx(s, SFX_UNDO);
            save_point(s);
        }
        return;
    }
    int ox = s->cx, oy = s->cy;
    if ((R & BTN_UP) && s->cy > WALL_ROW) s->cy--;
    if ((R & BTN_DOWN) && s->cy < WATER_ROW) s->cy++;
    if ((R & BTN_LEFT) && s->cx > 0) s->cx--;
    if ((R & BTN_RIGHT) && s->cx < BW - 1) s->cx++;
    if (ox != s->cx || oy != s->cy) sfx(s, SFX_CURSOR);
    // Hold B to inspect the tile under the cursor (the app shows the merge partners and range).
    s->inspecting = (in->held & BTN_B) != 0;
    if (P & BTN_B) sfx(s, SFX_MENU);
    if (P & BTN_A) {
        if (s->cy == WALL_ROW && g->wall[s->cx] != W_DOOR) { say(s, g->wall[s->cx] == W_WINDOW ? "Windows can't open." : "That's a wall."); sfx(s, SFX_NOPE); }
        else if (s->cy == WATER_ROW && !g->water[s->cx].id) {
            char t[64]; snprintf(t, sizeof t, "Nothing in %s here.", WATER_THE); say(s, t); sfx(s, SFX_NOPE);
        }
        else { s->grabbed = true; s->confirmEnd = false; s->inspecting = false; sfx(s, SFX_PICK); }
    }
    if (P & BTN_R) {
        if (s->confirmEnd || g->moves == 0) { start_night(s); return; }
        else { s->confirmEnd = true; say(s, "R or tap again to start the night"); sfx(s, SFX_MENU); }
    }
    // (The GBA's first-launch hint after 150 idle frames is left to Milestone 4.)
    // Out of moves (nothing to cash in): night falls by itself.
    if (game_day_is_over(g)) {
        if (++s->autoNight > 50) { s->autoNight = 0; start_night(s); return; }
    } else s->autoNight = 0;
}

static void set_speed(Session *s, int speed) {
    s->speed = (uint8_t)speed;
    char t[16]; snprintf(t, sizeof t, "Speed %dx", speed); say(s, t);
    sfx(s, SFX_MENU);
}

static void night_update(Session *s, const Input *in) {
    Game *g = &s->g;
    static CombatLog clog;
    if (in->pressed & BTN_A) set_speed(s, s->speed >= 4 ? 1 : s->speed * 2);
    else if (in->touch == TA_SPEED1) set_speed(s, 1);
    else if (in->touch == TA_SPEED2) set_speed(s, 2);
    else if (in->touch == TA_SPEED4) set_speed(s, 4);
    bool nightOver = false;
    for (int st = 0; st < s->speed && g->phase == PH_NIGHT; st++) {
        int hearts = g->hearts;
        game_step_night(g, &clog);
        if (g->hearts < hearts) s->tookDamage = true;
        for (int i = 0; i < clog.n; i++) {
            const CEvent *c = &clog.e[i];
            if (s->nFrameEvents < FRAME_EVENTS) s->frameEvents[s->nFrameEvents++] = *c;
            if (c->type == CE_SHOT) {
                if (s->frameCount - s->lastShotSound >= 4) {
                    sfx(s, c->kind == K_SENTRY ? SFX_SHOOT : c->kind == K_LANCER ? SFX_ARROW : SFX_GUN);
                    s->lastShotSound = s->frameCount;
                }
            }
            else if (c->type == CE_BASEHIT) sfx(s, SFX_HIT);
            else if (c->type == CE_DIED) sfx(s, c->etype == E_BOSS ? SFX_BOSS_DIE : SFX_DIE);
            else if (c->type == CE_BURST) { if (c->value == 1) sfx(s, SFX_BOSS_DIE); }
            else if (c->type == CE_NIGHT_OVER) {
                sfx(s, g->phase == PH_PERK ? SFX_REWARD : SFX_DAWN);
                // The reward screen shows no message on the GBA: drop a night banner (the speed) still showing.
                if (g->phase == PH_PERK) { s->perkSel = 0; s->msgTimer = 0; }
                if (g->phase == PH_DAY) {
                    char t[64];
                    snprintf(t, sizeof t, "%s%d moves", g->lastDayMoves >= 10 + 2 * g->perks[P_EXTRA_MOVES] ? "Perfect! +" : "Dawn: +", g->lastDayMoves);
                    say(s, t);
                    // Warn about the Rat King the day before (no lane yet), and show its lane on the day.
                    if (game_is_boss_day(g->day)) {
                        snprintf(t, sizeof t, "Tonight: Rat King, lane %d!", game_boss_lane(g));
                        say(s, t); s->msgTimer = 360;
                    } else if (game_is_boss_day(g->day + 1)) { say(s, "Rat King tomorrow night!"); s->msgTimer = 360; }
                }
                if (g->phase == PH_DAY && g->event == EVT_QUAKE) {   // the board shook at dawn
                    boardanim_start_shuffle(&s->anim, g, draw_frame(s));
                    anim_out(s);
                } else anim_sync(s);
                nightOver = true;   // tookDamage is cleared below, after nightanim has seen it (a cheer needs a clean night)
                s->cx = 3; s->cy = 3;
                save_point(s);
            }
        }
    }
    // This frame is drawn with the next frame number (frameCount counts up at session_frame's end).
    nightanim_events(&s->night, g, s->frameEvents, s->nFrameEvents, draw_frame(s), s->tookDamage);
    if (nightOver) s->tookDamage = false;
}

static void perk_phase(Session *s, const Input *in) {
    Game *g = &s->g;
    uint16_t R = in->repeated | in->pressed;
    bool choose = (in->pressed & BTN_A) != 0;
    if ((R & BTN_UP) && s->perkSel > 0) { s->perkSel--; sfx(s, SFX_CURSOR); }
    if ((R & BTN_DOWN) && s->perkSel < g->nOffered - 1) { s->perkSel++; sfx(s, SFX_CURSOR); }
    if (in->touch >= TA_PERK0 && in->touch <= TA_PERK2 && in->touch - TA_PERK0 < g->nOffered) {
        s->perkSel = (uint8_t)(in->touch - TA_PERK0);
        choose = true;
    }
    if (choose) {
        sfx(s, SFX_SELECT);
        game_choose_perk(g, s->perkSel, &s->dayLog);
        s->dayLogSeq++;
        s->perkSel = 0;
        s->canUndo = false;
        if (g->phase == PH_PLACE) { s->cx = 3; s->cy = g->pending.kind == K_ICEBERG ? WATER_ROW : 3; }
        else anim_start(s);
        save_point(s);
    }
}

static void place_phase(Session *s, const Input *in) {
    Game *g = &s->g;
    uint16_t R = in->repeated | in->pressed;
    int ox = s->cx, oy = s->cy;
    bool ice = g->pending.kind == K_ICEBERG;   // icebergs can only go in the water
    if (ice) s->cy = WATER_ROW;
    if ((R & BTN_UP) && s->cy > 0 && !ice) s->cy--;
    if ((R & BTN_DOWN) && s->cy < BH - 1 && !ice) s->cy++;
    if ((R & BTN_LEFT) && s->cx > 0) s->cx--;
    if ((R & BTN_RIGHT) && s->cx < BW - 1) s->cx++;
    if (ox != s->cx || oy != s->cy) sfx(s, SFX_CURSOR);
    if (in->pressed & BTN_A) {
        game_place(g, s->cx, s->cy, &s->dayLog);
        s->dayLogSeq++;
        sfx(s, SFX_BUILD);
        say(s, "Placed!");
        anim_start(s);
        save_point(s);
    }
}

static void game_over_phase(Session *s, const Input *in) {
    if (!s->overRecorded) {
        record_run(s, s->g.day);
        s->overRecorded = true;
        save_point(s);
        sfx(s, SFX_GAMEOVER);
    }
    if (in->pressed & (BTN_A | BTN_START)) { s->overRecorded = false; enter_title(s); }
}

// A new weekly event: the GBA's coach box for it (coach_force, shown even with tips off), as one long message.
static void announce_event(Session *s) {
    const Game *g = &s->g;
    int e = g->event < EVT_COUNT ? g->event : EVT_NONE;
    char body[96];
    if (e == EVT_BOUNTY) snprintf(body, sizeof body, "Chests pay %d%% more and you get 1 extra move each day.", game_bounty_pct(g));
    else snprintf(body, sizeof body, "%s", EVENT_TEXT[e]);
    snprintf(s->msg, sizeof s->msg, "This week: %s. %s Lasts until the boss on day %d is beaten.", EVENT_NAME[e], body,
             (g->day + WEEK - 1) / WEEK * WEEK);
    s->msgTimer = 600;
}

static void play_frame(Session *s, const Input *in) {
    Game *g = &s->g;
    if (s->msgTimer > 0) s->msgTimer--;
    if (g->phase == PH_OVER) { game_over_phase(s, in); return; }
    if (g->phase == PH_PERK && !s->anim.animating) { perk_phase(s, in); return; }
    if (g->phase == PH_PLACE && !s->anim.animating) { place_phase(s, in); return; }
    if (g->event != s->lastEvent) {
        if (g->event) announce_event(s);
        else {
            char t[64]; snprintf(t, sizeof t, "%s is over", EVENT_NAME[s->lastEvent]); say(s, t);
        }
        s->lastEvent = g->event;
    }
    if (in->pressed & BTN_START) { sfx(s, SFX_MENU); s->screen = SCR_PAUSE; s->grabbed = false; return; }
    boardanim_step(&s->anim, g, &s->dayLog, draw_frame(s));   // the GBA's update_animation
    anim_out(s);
    if (g->phase == PH_DAY) { if (!s->anim.animating) day_input(s, in); }   // day input waits for the playback
    else if (g->phase == PH_NIGHT) night_update(s, in);
}

static void help_open(Session *s, uint8_t from) { s->helpReturn = from; s->screen = SCR_HELP; s->helpPage = 0; sfx(s, SFX_MENU); }

static void help_frame(Session *s, const Input *in) {
    uint16_t P = in->pressed;
    if ((P & BTN_B) || ((P & (BTN_A | BTN_START)) && s->helpPage == HELP_PAGES - 1)) {
        sfx(s, SFX_MENU);
        s->screen = s->helpReturn;
        return;
    }
    if ((P & (BTN_RIGHT | BTN_A | BTN_START)) && s->helpPage < HELP_PAGES - 1) { s->helpPage++; sfx(s, SFX_CURSOR); }
    else if ((P & BTN_LEFT) && s->helpPage > 0) { s->helpPage--; sfx(s, SFX_CURSOR); }
}

static void pause_frame(Session *s, const Input *in) {
    uint16_t P = in->pressed;
    if (P & BTN_R) { help_open(s, SCR_PAUSE); return; }
    if (P & BTN_L) { s->musicOff = !s->musicOff; s->wantSave = true; sfx(s, SFX_SELECT); }
    if (P & (BTN_A | BTN_START)) s->screen = SCR_PLAY;
    else if (P & BTN_B) { s->hasGame = s->g.phase != PH_OVER; s->wantSave = true; enter_title(s); }
    else if (P & BTN_SELECT) {
        s->tipsOff = !s->tipsOff; s->wantSave = true;
        say(s, s->tipsOff ? "Tips off" : "Tips on");
        s->screen = SCR_PLAY;
    }
}

static void title_activate(Session *s, int item, const Input *in) {
    if (item == TI_HELP) { help_open(s, SCR_TITLE); return; }
    if (item == TI_TIPS) {
        s->tipsOff = !s->tipsOff;
        if (!s->tipsOff) { s->seen = 0; s->firstMoveDone = 0; }   // sound and music settings live apart from the tips
        s->wantSave = true; sfx(s, SFX_SELECT);
    } else if (item == TI_SOUND) { s->soundOff = !s->soundOff; s->wantSave = true; sfx(s, SFX_SELECT); }
    else if (item == TI_MUSIC) { s->musicOff = !s->musicOff; s->wantSave = true; sfx(s, SFX_SELECT); }
    else {
        sfx(s, SFX_SELECT);
        // The GBA seeds from its frame counter and the keys held: same here.
        start_game(s, item == TI_NEW, s->frameCount * 2654435761u ^ (uint32_t)in->held ^ 0xA5A5u);
    }
}

static void title_frame(Session *s, const Input *in) {
    int minSel = s->hasGame ? TI_CONTINUE : TI_NEW;
    uint16_t R = in->repeated | in->pressed;
    // The items sit in a grid of TITLE_COLS columns (as drawn): UP/DOWN move a row, LEFT/RIGHT a column, never onto
    // Continue without a run (UP from under it lands on New game, the first item left).
    int sel = s->titleSel;
    if ((R & BTN_UP) && sel - TITLE_COLS >= 0) sel = sel - TITLE_COLS < minSel ? minSel : sel - TITLE_COLS;
    if ((R & BTN_DOWN) && sel + TITLE_COLS < TITLE_ITEMS) sel += TITLE_COLS;
    if ((R & BTN_LEFT) && sel % TITLE_COLS > 0 && sel - 1 >= minSel) sel--;
    else if ((R & BTN_RIGHT) && sel % TITLE_COLS < TITLE_COLS - 1 && sel + 1 < TITLE_ITEMS) sel++;
    if (sel != s->titleSel) { s->titleSel = (uint8_t)sel; sfx(s, SFX_CURSOR); }
    if (in->pressed & BTN_SELECT) { s->screen = SCR_SAMPLE; s->samplePop = s->frameCount + 20; sfx(s, SFX_SELECT); return; }
    if (in->touch >= TA_TITLE0 && in->touch - TA_TITLE0 < TITLE_ITEMS && in->touch - TA_TITLE0 >= minSel) {
        s->titleSel = (uint8_t)(in->touch - TA_TITLE0);
        title_activate(s, s->titleSel, in);
    } else if (in->pressed & (BTN_A | BTN_START)) title_activate(s, s->titleSel, in);
}

// The gallery: LEFT/RIGHT turn the page (no wrap), A replays the merge pop (chests: the lid), L switches idle (blinking only / full), R the crowd.
static void sample_frame(Session *s, const Input *in) {
    uint16_t P = in->pressed;
    if ((P & BTN_LEFT) && s->samplePage > 0) { s->samplePage--; sfx(s, SFX_CURSOR); }
    if ((P & BTN_RIGHT) && s->samplePage < SAMPLE_PAGES - 1) { s->samplePage++; sfx(s, SFX_CURSOR); }
    if (P & BTN_A) { s->samplePop = s->frameCount + 1; sfx(s, SFX_SELECT); }
    if (P & BTN_L) { s->idleFull = !s->idleFull; say(s, s->idleFull ? "Idle: full" : "Idle: blinking only"); sfx(s, SFX_CURSOR); }
    if (P & BTN_R) { s->sampleCrowd = !s->sampleCrowd; sfx(s, SFX_CURSOR); }
    if (P & (BTN_B | BTN_SELECT | BTN_START)) { s->screen = SCR_TITLE; sfx(s, SFX_MENU); }
}

void session_frame(Session *s, const Input *inp) {
    Input in = *inp;
    s->nSfx = 0;
    s->nFrameEvents = 0;
    // The Earthquake's shake counts down every frame, whatever the screen (the GBA's main loop does it after drawing:
    // a quake set during a frame is drawn at full strength first).
    if (s->anim.quake > 0) s->anim.quake--;
    // Touch buttons act like the matching GBA key press.
    if (s->screen == SCR_PLAY) {
        if (in.touch == TA_UNDO) in.pressed |= BTN_L;
        else if (in.touch == TA_NIGHT) in.pressed |= BTN_R;
    }
    if (in.touch == TA_MENU && (s->screen == SCR_PLAY || s->screen == SCR_PAUSE)) in.pressed |= BTN_START;
    // Pause items press the pause menu's button for that item.
    if (s->screen == SCR_PAUSE && in.touch >= TA_TITLE0 && in.touch < TA_TITLE0 + PAUSE_ITEMS) {
        static const uint16_t PAUSE_BUTTON[PAUSE_ITEMS] = {
            [PI_RESUME] = BTN_A, [PI_HELP] = BTN_R, [PI_MUSIC] = BTN_L, [PI_TIPS] = BTN_SELECT, [PI_TITLE] = BTN_B};
        in.pressed |= PAUSE_BUTTON[in.touch - TA_TITLE0];
    }
    switch (s->screen) {
    case SCR_TITLE: title_frame(s, &in); break;
    case SCR_PLAY: play_frame(s, &in); break;
    case SCR_PAUSE: pause_frame(s, &in); break;
    case SCR_HELP: help_frame(s, &in); break;
    case SCR_SAMPLE: sample_frame(s, &in); break;
    }
    s->frameCount++;
}
