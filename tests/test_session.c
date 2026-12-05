// Host-side tests for the 3DS game flow (Session): driven only through session_frame.
#include "session.h"
#include "layout.h"
#include "texts.h"
#include "../tests/scenarios.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, msg); failures++; } } while (0)

static Session S;

static void frame(Session *s, uint16_t pressed, uint8_t touch) {
    Input in = {pressed, pressed, pressed, touch};
    session_frame(s, &in);
}
static void press(Session *s, uint16_t b) { frame(s, b, TA_NONE); }
static void tap(Session *s, uint8_t t) { frame(s, 0, t); }
static void idle(Session *s) { frame(s, 0, TA_NONE); }
// Day input waits while a move plays on the board (as on the GBA): wait it out.
static void settle(Session *s) { for (int i = 0; i < 300 && s->anim.animating; i++) idle(s); }

// A board where a swap of (1,1) and (2,1) matches nothing, 10 moves, day phase, cursor on (1,1).
static void quiet_day(Session *s, int moves) {
    session_init(s);
    session_new_game(s, 1);
    s->wantSave = false;
    for (int y = 0; y < BH; y++)
        for (int x = 0; x < BW; x++) s->g.board[y][x] = (Tile){(uint16_t)(1000 + y * BW + x), (uint8_t)((x + 2 * y) % 5), 0};
    s->g.moves = (int16_t)moves;
    s->cx = 1; s->cy = 1;
    boardanim_sync(&s->anim, &s->g);
}
static void push_right(Session *s) { press(s, BTN_A); press(s, BTN_RIGHT); }

static void test_push_uses_a_move(void) {
    quiet_day(&S, 10);
    push_right(&S);
    CHECK(S.g.moves == 9, "a push costs one move");
    CHECK(S.canUndo, "push can be undone");
    CHECK(S.wantSave, "push saves");
    CHECK(S.cx == 2 && S.cy == 1, "cursor follows the tile");
    CHECK(S.firstMoveDone, "first move recorded");
}

static void test_undo_restores(void) {
    quiet_day(&S, 10);
    press(&S, BTN_A);
    Game before = S.g;
    press(&S, BTN_RIGHT);
    CHECK(memcmp(&before, &S.g, sizeof before) != 0, "push changed the game");
    settle(&S);
    press(&S, BTN_L);
    CHECK(memcmp(&before, &S.g, sizeof before) == 0, "undo restores the game exactly");
    CHECK(!S.canUndo, "undo used up");
    CHECK(strcmp(S.msg, "Move undone.") == 0, "undo message");
    CHECK(S.cx == 1 && S.cy == 1, "cursor back");
    settle(&S);
    press(&S, BTN_L);
    CHECK(strcmp(S.msg, "Nothing to undo.") == 0, "second undo message");
}

static void test_r_twice_starts_night(void) {
    quiet_day(&S, 10);
    press(&S, BTN_R);
    CHECK(S.confirmEnd, "first R asks");
    CHECK(strcmp(S.msg, "R or tap again to start the night") == 0, "confirm message (R or the touch button)");
    CHECK(S.g.phase == PH_DAY, "still day");
    press(&S, BTN_R);
    CHECK(S.g.phase == PH_NIGHT, "second R starts the night");
    CHECK(S.speed == 1, "night starts at 1x");
}

static void test_auto_night(void) {
    quiet_day(&S, 0);
    for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) S.g.board[y][x].kind = (uint8_t)((x + y) % 4);
    for (int i = 0; i < 50; i++) { idle(&S); CHECK(S.g.phase == PH_DAY, "night waits 50 frames"); }
    idle(&S);
    CHECK(S.g.phase == PH_NIGHT, "night starts on the 51st frame");
}

static void test_speed_cycles(void) {
    quiet_day(&S, 0);
    press(&S, BTN_R);
    CHECK(S.g.phase == PH_NIGHT, "at night");
    press(&S, BTN_A); CHECK(S.speed == 2, "1 -> 2");
    press(&S, BTN_A); CHECK(S.speed == 4, "2 -> 4");
    press(&S, BTN_A); CHECK(S.speed == 1, "4 -> 1");
}

static void test_night_speed4_events_fit(void) {
    quiet_day(&S, 0);
    press(&S, BTN_R);
    scen_mixed(&S.g);   // a row of each kind of cat, levels I-IV
    scen_mice(&S.g);
    // A crowd on top of scen_mice: weak mice (so many die in the same frames) all along the board.
    for (int i = 0; i < 60; i++) {
        int32_t hp = (i % 2 ? 1 : 60) * 256;
        S.g.enemies[S.g.nEnemies++] = (Enemy){(int32_t)((1.0 + (i * 7) % 40 / 10.0) * 65536), hp, hp,
                                              (uint16_t)(1000 + i), (uint8_t)(i % 3), (uint8_t)(i % BW), 0, 0};
    }
    S.g.hearts = S.g.maxHearts = 30000;   // the base survives, so the night ends at dawn
    press(&S, BTN_A); press(&S, BTN_A);
    CHECK(S.speed == 4, "4x");
    int overs = 0, frames = 0, maxEv = 0, shots = 0, died = 0;
    while (S.g.phase == PH_NIGHT && frames++ < 100000) {
        idle(&S);
        if (S.nFrameEvents > maxEv) maxEv = S.nFrameEvents;
        for (int i = 0; i < S.nFrameEvents; i++) {
            if (S.frameEvents[i].type == CE_NIGHT_OVER) overs++;
            if (S.frameEvents[i].type == CE_SHOT) shots++;
            if (S.frameEvents[i].type == CE_DIED) died++;
        }
    }
    printf("night at 4x: %d frames, max %d events in a frame, %d shots, %d deaths\n", frames, maxEv, shots, died);
    CHECK(S.g.phase != PH_NIGHT && S.g.phase != PH_OVER, "night ended at dawn");
    CHECK(shots > 0 && died > 0, "the night had real combat");
    // Observed peak is 24 (the same night at 1x averages about 0.5 events a frame): a heavy 4x frame, not an empty night.
    CHECK(maxEv >= 16, "a 4x frame carries a heavy combat load");
    CHECK(overs == 1, "exactly one night-over event");
}

// The cats cheer at the dawn of a night that never touched the wall, and flinch when it was touched.
static void test_night_reactions(void) {
    quiet_day(&S, 0);
    press(&S, BTN_R);
    scen_endnight(&S.g);
    for (int i = 0; i < 400 && S.g.phase == PH_NIGHT; i++) idle(&S);
    CHECK(S.g.phase != PH_NIGHT && S.night.cheer != 0 && S.night.flinch == 0, "a night without damage ends in a cheer");
    CHECK(!S.tookDamage, "and the next night starts clean");

    quiet_day(&S, 0);
    press(&S, BTN_R);
    scen_endnight(&S.g);
    S.g.hearts = S.g.maxHearts = 30000;
    S.g.enemies[S.g.nEnemies++] = (Enemy){1 * 65536 / 4, 60 * 256, 60 * 256, 7, E_GRUNT, 3, 0, 0};   // right at the wall
    S.g.nextSpawn = 0;
    for (int i = 0; i < 2000 && S.g.phase == PH_NIGHT; i++) idle(&S);
    CHECK(S.g.phase != PH_NIGHT && S.night.flinch != 0, "a mouse biting the wall makes the cats flinch");
    CHECK(S.night.cheer == 0, "a night with damage ends without a cheer");
}

static void test_touch_matches_buttons(void) {
    // Undo while holding a tile: ignored, like L.
    quiet_day(&S, 10);
    press(&S, BTN_A);
    tap(&S, TA_UNDO);
    CHECK(S.grabbed && S.g.moves == 10 && S.msg[0] == 0, "undo ignored while holding");
    press(&S, BTN_RIGHT);
    settle(&S);
    tap(&S, TA_UNDO);
    CHECK(S.g.moves == 10 && !S.canUndo && strcmp(S.msg, "Move undone.") == 0, "touch undo undoes");
    settle(&S);
    tap(&S, TA_UNDO);
    CHECK(strcmp(S.msg, "Nothing to undo.") == 0, "touch undo with nothing");
    // Night needs two taps.
    tap(&S, TA_NIGHT);
    CHECK(S.confirmEnd && S.g.phase == PH_DAY, "first night tap asks");
    CHECK(strcmp(S.msg, "R or tap again to start the night") == 0, "the tap's confirm message names the tap too");
    tap(&S, TA_NIGHT);
    CHECK(S.g.phase == PH_NIGHT, "second night tap starts it");
    // Speed buttons: night only.
    tap(&S, TA_SPEED4); CHECK(S.speed == 4, "touch 4x");
    tap(&S, TA_SPEED2); CHECK(S.speed == 2, "touch 2x");
    tap(&S, TA_SPEED1); CHECK(S.speed == 1, "touch 1x");
    quiet_day(&S, 10);
    tap(&S, TA_SPEED4);
    CHECK(S.speed == 1 && S.g.phase == PH_DAY, "speed ignored by day");
    // Menu button pauses and resumes.
    tap(&S, TA_MENU); CHECK(S.screen == SCR_PAUSE, "menu pauses");
    tap(&S, TA_MENU); CHECK(S.screen == SCR_PLAY, "menu resumes");
}

static void test_saves_at_gba_points(void) {
    quiet_day(&S, 10);
    press(&S, BTN_RIGHT); press(&S, BTN_DOWN); press(&S, BTN_LEFT);
    CHECK(!S.wantSave, "cursor moves don't save");
    quiet_day(&S, 10);
    push_right(&S); CHECK(S.wantSave, "push saves");
    settle(&S);
    S.wantSave = false;
    press(&S, BTN_L); CHECK(S.wantSave, "undo saves");
    // Open a chest.
    quiet_day(&S, 10);
    S.g.board[1][1].kind = K_CACHE; S.g.board[1][1].tier = 1;
    press(&S, BTN_A); press(&S, BTN_A);
    CHECK(S.wantSave && S.g.moves > 10, "opening a chest saves");
    // Choose a reward, then place it.
    quiet_day(&S, 10);
    S.g.phase = PH_PERK; S.g.nOffered = 1;
    S.g.offered[0] = (Offer){P_PLACE, K_SENTRY, 2};
    press(&S, BTN_A);
    CHECK(S.g.phase == PH_PLACE && S.wantSave, "choosing a reward saves");
    S.wantSave = false;
    press(&S, BTN_A);
    CHECK(S.wantSave, "placing saves");
    // Dawn.
    quiet_day(&S, 0);
    press(&S, BTN_R);
    scen_endnight(&S.g);
    S.wantSave = false;
    for (int i = 0; i < 1000 && S.g.phase == PH_NIGHT; i++) idle(&S);
    CHECK(S.g.phase != PH_NIGHT && S.wantSave, "dawn saves");
}

static void test_reward_and_place_flow(void) {
    quiet_day(&S, 10);
    S.g.phase = PH_PERK; S.g.nOffered = 1;
    S.g.offered[0] = (Offer){P_PLACE, K_SENTRY, 2};
    S.cx = 0; S.cy = 0;
    press(&S, BTN_A);
    CHECK(S.g.phase == PH_PLACE, "reward leads to placing");
    CHECK(S.cx == 3 && S.cy == 3, "cursor starts at (3,3)");
    S.g.board[4][1] = (Tile){0, 0, 0};   // an empty cell
    press(&S, BTN_DOWN); press(&S, BTN_LEFT); press(&S, BTN_LEFT);
    CHECK(S.cx == 1 && S.cy == 4, "cursor moved to the empty cell");
    press(&S, BTN_A);
    CHECK(S.g.phase == PH_DAY, "back to day");
    CHECK(S.g.board[4][1].id != 0 && S.g.board[4][1].kind == K_SENTRY && S.g.board[4][1].tier == 2, "piece placed");
    CHECK(strcmp(S.msg, "Placed!") == 0, "placed message");
}

static void test_touch_picks_reward(void) {
    quiet_day(&S, 10);
    S.g.phase = PH_PERK; S.g.nOffered = 2;
    S.g.offered[0] = (Offer){P_EXTRA_MOVES, 0, 0};
    S.g.offered[1] = (Offer){P_PLACE, K_LANCER, 1};
    tap(&S, TA_PERK1);
    CHECK(S.g.phase == PH_PLACE && S.g.pending.kind == K_LANCER, "touch picks the second reward");
}

static void test_game_over_records_run(void) {
    quiet_day(&S, 10);
    S.g.phase = PH_OVER; S.g.day = 12;
    int16_t runs[5] = {20, 10, 0, 0, 0};
    memcpy(S.runs, runs, sizeof runs);
    idle(&S);
    CHECK(S.runs[0] == 20 && S.runs[1] == 12 && S.runs[2] == 10 && S.runs[3] == 0, "run recorded in order");
    CHECK(S.overRecorded && S.wantSave, "recorded and saved");
    idle(&S);
    CHECK(S.runs[2] == 10 && S.runs[3] == 0, "recorded once");
    press(&S, BTN_A);
    CHECK(S.screen == SCR_TITLE && !S.hasGame, "A returns to the title without a run");
    CHECK(S.titleSel == TI_NEW, "title starts on New Game");
}

static void test_title_and_pause(void) {
    session_init(&S);
    CHECK(S.screen == SCR_TITLE && S.titleSel == TI_NEW, "starts on the title");
    press(&S, BTN_UP); CHECK(S.titleSel == TI_NEW, "no Continue without a run");
    tap(&S, TA_TITLE0 + TI_CONTINUE); CHECK(S.screen == SCR_TITLE, "continue ignored without a run");
    tap(&S, TA_TITLE0 + TI_NEW);
    CHECK(S.screen == SCR_PLAY && S.hasGame && S.wantSave && S.g.phase == PH_DAY, "new game starts");
    press(&S, BTN_START); CHECK(S.screen == SCR_PAUSE, "pause");
    press(&S, BTN_SELECT); CHECK(S.tipsOff && S.screen == SCR_PLAY && strcmp(S.msg, "Tips off") == 0, "select toggles tips");
    press(&S, BTN_START); press(&S, BTN_L); CHECK(S.musicOff, "L toggles music");
    press(&S, BTN_R); CHECK(S.screen == SCR_HELP && S.helpPage == 0, "R opens help");
    press(&S, BTN_B); CHECK(S.screen == SCR_PAUSE, "B closes help back to pause");
    S.wantSave = false;
    press(&S, BTN_B);
    CHECK(S.screen == SCR_TITLE && S.hasGame && S.wantSave && S.titleSel == TI_CONTINUE, "B leaves to the title with a run");
    tap(&S, TA_TITLE0 + TI_CONTINUE); CHECK(S.screen == SCR_PLAY, "continue resumes");
}

// The gallery: SELECT on the title opens it; LEFT/RIGHT turn the page and stop at both ends; R swaps in the crowd and
// L the idle mode without moving the page; B leaves.
static void test_gallery_pages(void) {
    session_init(&S);
    press(&S, BTN_SELECT); CHECK(S.screen == SCR_SAMPLE && S.samplePage == 0, "SELECT opens the gallery on page 1");
    press(&S, BTN_LEFT); CHECK(S.samplePage == 0, "no page before the first");
    for (int i = 0; i < SAMPLE_PAGES - 1; i++) { press(&S, BTN_RIGHT); CHECK(S.samplePage == i + 1, "RIGHT turns the page"); }
    press(&S, BTN_RIGHT); CHECK(S.samplePage == SAMPLE_PAGES - 1 && SAMPLE_PAGES == 7, "no page past the Mice");
    press(&S, BTN_LEFT); CHECK(S.samplePage == SAMPLE_PAGES - 2, "LEFT turns back");
    press(&S, BTN_R); CHECK(S.sampleCrowd && S.samplePage == SAMPLE_PAGES - 2, "R shows the crowd, keeping the page");
    press(&S, BTN_R); CHECK(!S.sampleCrowd, "R again leaves the crowd");
    bool idle0 = S.idleFull; press(&S, BTN_L); CHECK(S.idleFull != idle0, "L switches idle");
    press(&S, BTN_A); CHECK(S.samplePop > S.frameCount - 1, "A replays the pop");
    press(&S, BTN_B); CHECK(S.screen == SCR_TITLE, "B back to the title");
}

// Each pause touch button does exactly what its button does: the whole Session must come out the same.
static Session T;
static void test_pause_touch_matches_buttons(void) {
    static const uint16_t BUTTON[PAUSE_ITEMS] = {BTN_A, BTN_R, BTN_L, BTN_SELECT, BTN_B};
    for (int i = 0; i < PAUSE_ITEMS; i++) {
        quiet_day(&S, 10);
        press(&S, BTN_START);
        CHECK(S.screen == SCR_PAUSE, "paused");
        S.wantSave = false;
        memcpy(&T, &S, sizeof S);
        press(&S, BUTTON[i]);
        tap(&T, (uint8_t)(TA_TITLE0 + i));
        CHECK(S.screen != SCR_PAUSE || i == PI_MUSIC, "the button left the pause menu (music stays)");
        CHECK(T.screen == S.screen && T.musicOff == S.musicOff && T.tipsOff == S.tipsOff &&
              T.wantSave == S.wantSave && T.hasGame == S.hasGame && T.helpPage == S.helpPage &&
              T.helpReturn == S.helpReturn && T.titleSel == S.titleSel && !strcmp(T.msg, S.msg), "touch matches the button");
        CHECK(memcmp(&T, &S, sizeof S) == 0, "touch leaves the same Session as the button");
    }
    // Out-of-range pause items do nothing.
    quiet_day(&S, 10);
    press(&S, BTN_START);
    memcpy(&T, &S, sizeof S);
    tap(&T, (uint8_t)(TA_TITLE0 + PAUSE_ITEMS));
    CHECK(T.screen == SCR_PAUSE && T.musicOff == S.musicOff && T.tipsOff == S.tipsOff, "no item past the last");
}

static void test_title_after_load(void) {
    session_init(&S);
    S.hasGame = true;
    session_title(&S);
    CHECK(S.screen == SCR_TITLE && S.titleSel == TI_CONTINUE, "a loaded run selects Continue");
    S.hasGame = false;
    session_title(&S);
    CHECK(S.titleSel == TI_NEW, "no run selects New Game");
}

// Every settings toggle is a save point, as the GBA's save_write calls: the app writes only at save points.
static void test_settings_toggles_save(void) {
    static const int TITLE_TOGGLES[3] = {TI_TIPS, TI_SOUND, TI_MUSIC};
    for (int i = 0; i < 3; i++) {
        session_init(&S);
        S.titleSel = (uint8_t)TITLE_TOGGLES[i];
        S.wantSave = false;
        uint8_t before[3] = {S.tipsOff, S.soundOff, S.musicOff};
        press(&S, BTN_A);
        CHECK(S.wantSave, "title toggle (A) saves");
        CHECK(before[0] != S.tipsOff || before[1] != S.soundOff || before[2] != S.musicOff, "title toggle changed a setting");
        session_init(&S);
        S.wantSave = false;
        tap(&S, (uint8_t)(TA_TITLE0 + TITLE_TOGGLES[i]));
        CHECK(S.wantSave, "title toggle (touch) saves");
    }
    static const uint16_t PAUSE_TOGGLES[2] = {BTN_L, BTN_SELECT};   // music, tips (the GBA pause has no sound toggle)
    static const int PAUSE_ITEMS_T[2] = {PI_MUSIC, PI_TIPS};
    for (int i = 0; i < 2; i++) {
        quiet_day(&S, 10);
        press(&S, BTN_START);
        S.wantSave = false;
        press(&S, PAUSE_TOGGLES[i]);
        CHECK(S.wantSave, "pause toggle (button) saves");
        quiet_day(&S, 10);
        press(&S, BTN_START);
        S.wantSave = false;
        tap(&S, (uint8_t)(TA_TITLE0 + PAUSE_ITEMS_T[i]));
        CHECK(S.wantSave, "pause toggle (touch) saves");
    }
    // Starting the night is not a save point (the GBA's start_night doesn't save): a quit mid-night resumes the day.
    quiet_day(&S, 10);
    press(&S, BTN_R); press(&S, BTN_R);
    CHECK(S.g.phase == PH_NIGHT && !S.wantSave, "the night starts without a save");
}

static void test_rank(void) {
    session_init(&S);
    S.runs[0] = 30;
    CHECK(session_rank(&S, 100000) == 1, "best of all");
    CHECK(session_rank(&S, 30) >= 1, "rank is at least 1");
    int r5 = session_rank(&S, 5);
    S.runs[1] = 6;
    CHECK(session_rank(&S, 5) == r5 + 1, "a better run pushes the rank down");
}

static void test_layout(void) {
    CHECK(cell_x(0) == 88 && cell_x(6) == 280, "columns");
    CHECK(cell_y(WALL_ROW) == 0 && cell_y(0) == 22 && cell_y(4) == 150, "rows");
    CHECK(cell_y(WATER_ROW) == FY0 + 5 * CELLPX + SHOREH - 8, "water row");
    CHECK(depth_y(0) == 22, "depth 0");
    CHECK(depth_y(5 << 16) == 182, "shore line");
    CHECK(cell_x(6) + CELLPX <= 312, "board fits");
}

// The Circle Pad steers in one direction at a time: the dominant axis past the deadzone.
static void test_stick_dirs(void) {
    CHECK(input_stick_dirs(0, 0) == 0, "centred stick: nothing");
    CHECK(input_stick_dirs(STICK_DEADZONE - 1, 0) == 0 && input_stick_dirs(0, -(STICK_DEADZONE - 1)) == 0, "inside the deadzone");
    CHECK(input_stick_dirs(STICK_DEADZONE, 0) == BTN_RIGHT, "right");
    CHECK(input_stick_dirs(-STICK_DEADZONE, 0) == BTN_LEFT, "left");
    CHECK(input_stick_dirs(0, STICK_DEADZONE) == BTN_UP, "up (the Circle Pad's y grows upward)");
    CHECK(input_stick_dirs(0, -STICK_DEADZONE) == BTN_DOWN, "down");
    CHECK(input_stick_dirs(120, 90) == BTN_RIGHT, "diagonal, mostly right: right only");
    CHECK(input_stick_dirs(-60, -140) == BTN_DOWN, "diagonal, mostly down: down only");
    CHECK(input_stick_dirs(-100, 110) == BTN_UP, "diagonal, mostly up: up only");
    for (int dx = -156; dx <= 156; dx += 12)
        for (int dy = -156; dy <= 156; dy += 12) {
            uint16_t d = input_stick_dirs(dx, dy);
            CHECK(d == 0 || d == BTN_UP || d == BTN_DOWN || d == BTN_LEFT || d == BTN_RIGHT, "never two directions");
        }
}

// The title menu is drawn as a grid of TITLE_COLS columns, in item order: UP/DOWN move a row, LEFT/RIGHT a column.
static void test_title_grid_nav(void) {
    session_init(&S);
    S.hasGame = true; session_title(&S);
    CHECK(S.titleSel == TI_CONTINUE, "starts on Continue");
    press(&S, BTN_DOWN); CHECK(S.titleSel == TI_CONTINUE + TITLE_COLS, "DOWN moves one row");
    press(&S, BTN_DOWN); CHECK(S.titleSel == TI_CONTINUE + 2 * TITLE_COLS, "DOWN again");
    press(&S, BTN_DOWN); CHECK(S.titleSel == TI_CONTINUE + 2 * TITLE_COLS, "DOWN stops at the last row");
    press(&S, BTN_RIGHT); CHECK(S.titleSel == TI_CONTINUE + 2 * TITLE_COLS + 1, "RIGHT moves one column");
    press(&S, BTN_RIGHT); CHECK(S.titleSel == TI_CONTINUE + 2 * TITLE_COLS + 1, "RIGHT stops at the row's end");
    press(&S, BTN_UP); CHECK(S.titleSel == TI_CONTINUE + TITLE_COLS + 1, "UP moves one row");
    press(&S, BTN_LEFT); CHECK(S.titleSel == TI_CONTINUE + TITLE_COLS, "LEFT moves one column");
    press(&S, BTN_LEFT); CHECK(S.titleSel == TI_CONTINUE + TITLE_COLS, "LEFT stops at the row's start");
    press(&S, BTN_UP); CHECK(S.titleSel == TI_CONTINUE, "UP to Continue with a run");
    press(&S, BTN_UP); CHECK(S.titleSel == TI_CONTINUE, "UP stops at the top");
    // Without a run, Continue is skipped.
    session_init(&S);
    CHECK(S.titleSel == TI_NEW, "starts on New game");
    press(&S, BTN_LEFT); CHECK(S.titleSel == TI_NEW, "LEFT can't reach Continue without a run");
    press(&S, BTN_UP); CHECK(S.titleSel == TI_NEW, "UP can't reach Continue without a run");
    S.titleSel = TI_HELP;
    press(&S, BTN_UP); CHECK(S.titleSel == TI_NEW, "UP from under Continue skips to New game");
    S.titleSel = TI_TIPS;
    press(&S, BTN_UP); CHECK(S.titleSel == TI_NEW, "UP from under New game");
    for (int i = 0; i < TITLE_ITEMS; i++) {
        uint16_t dirs[4] = {BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT};
        for (int d = 0; d < 4; d++) {
            session_init(&S);
            S.titleSel = (uint8_t)(i < TI_NEW ? TI_NEW : i);
            press(&S, dirs[d]);
            CHECK(S.titleSel >= TI_NEW && S.titleSel < TITLE_ITEMS, "selection stays on an item it may use");
        }
    }
}

// The GBA announces a new weekly event even with tips off (coach_force): name, text and how long it lasts.
static void test_event_start_announced(void) {
    for (int tips = 0; tips < 2; tips++) {
        quiet_day(&S, 10);
        S.tipsOff = (uint8_t)tips;
        S.g.day = 9;
        S.g.event = EVT_FOG;   // as maybe_start_event does at dawn
        idle(&S);
        CHECK(strstr(S.msg, EVENT_NAME[EVT_FOG]) != NULL, "event start: the message names the event");
        CHECK(strstr(S.msg, EVENT_TEXT[EVT_FOG]) != NULL, "event start: the message has the event's text");
        CHECK(strstr(S.msg, "day 14") != NULL, "event start: until the boss on day 14");
        CHECK(S.msgTimer >= 300, "event start: a long message");
    }
    quiet_day(&S, 10);
    S.g.event = EVT_BOUNTY; S.g.bountyPct = 12;
    idle(&S);
    CHECK(strstr(S.msg, "Bounty Week") && strstr(S.msg, "12% more"), "Bounty Week says its own percentage");
    // Its end is announced as before.
    S.g.event = EVT_NONE;
    idle(&S);
    CHECK(strcmp(S.msg, "Bounty Week is over") == 0, "event end message");
}

// A banner from the night (the speed) doesn't carry over onto the reward screen: the GBA shows none there.
static void test_reward_drops_night_banner(void) {
    quiet_day(&S, 0);
    S.g.day = 7;
    press(&S, BTN_R);
    CHECK(S.g.phase == PH_NIGHT, "boss night");
    scen_mixed(&S.g);
    scen_boss(&S.g);
    S.g.hearts = S.g.maxHearts = 30000;
    press(&S, BTN_A); press(&S, BTN_A);   // Speed 4x
    for (int i = 0; i < 5000 && S.g.phase == PH_NIGHT; i++) { S.msgTimer = 150; idle(&S); }
    CHECK(S.g.phase == PH_PERK, "the boss night ends in a reward");
    CHECK(S.msgTimer == 0, "no stale speed banner on the reward screen");
    // Dawn after an ordinary night keeps its message.
    quiet_day(&S, 0);
    press(&S, BTN_R);
    scen_endnight(&S.g);
    for (int i = 0; i < 1000 && S.g.phase == PH_NIGHT; i++) idle(&S);
    CHECK(S.g.phase == PH_DAY && S.msgTimer > 0 && strstr(S.msg, "moves"), "dawn message kept");
}

int test_session_run(void) {
    test_push_uses_a_move();
    test_undo_restores();
    test_r_twice_starts_night();
    test_auto_night();
    test_speed_cycles();
    test_night_speed4_events_fit();
    test_night_reactions();
    test_touch_matches_buttons();
    test_saves_at_gba_points();
    test_reward_and_place_flow();
    test_touch_picks_reward();
    test_game_over_records_run();
    test_title_and_pause();
    test_pause_touch_matches_buttons();
    test_title_after_load();
    test_settings_toggles_save();
    test_rank();
    test_layout();
    test_stick_dirs();
    test_title_grid_nav();
    test_event_start_announced();
    test_gallery_pages();
    test_reward_drops_night_banner();
    return failures;
}
