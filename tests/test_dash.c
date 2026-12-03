// Host-side tests for the 3DS bottom screen's layout and text (dash_text.c).
#include "dash_text.h"
#include "texts.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, msg); failures++; } } while (0)

static Session S;

static void fresh(int phase) {
    session_init(&S);
    session_new_game(&S, 1);
    S.g.phase = (uint8_t)phase;
}

static void check_layout(const TouchButton *b, int n) {
    for (int i = 0; i < n; i++) {
        CHECK(b[i].x >= 0 && b[i].y >= 0 && b[i].x + b[i].w <= 320 && b[i].y + b[i].h <= 240, "button inside 320x240");
        for (int j = i + 1; j < n; j++)
            CHECK(b[i].x + b[i].w <= b[j].x || b[j].x + b[j].w <= b[i].x ||
                  b[i].y + b[i].h <= b[j].y || b[j].y + b[j].h <= b[i].y, "buttons do not overlap");
    }
}

static void test_dash_buttons_day_night(void) {
    TouchButton b[DASH_MAX_BUTTONS];
    fresh(PH_DAY);
    int n = dash_buttons(&S, b, DASH_MAX_BUTTONS);
    CHECK(n == 3, "day has 3 buttons");
    if (n == 3) CHECK(b[0].action == TA_UNDO && b[1].action == TA_NIGHT && b[2].action == TA_MENU, "day: undo, night, menu");
    check_layout(b, n);
    fresh(PH_NIGHT);
    n = dash_buttons(&S, b, DASH_MAX_BUTTONS);
    CHECK(n == 4, "night has 4 buttons");
    if (n == 4)
        CHECK(b[0].action == TA_SPEED1 && b[1].action == TA_SPEED2 && b[2].action == TA_SPEED4 && b[3].action == TA_MENU,
              "night: 1x 2x 4x menu");
    check_layout(b, n);
    fresh(PH_PERK);
    S.g.nOffered = 3;
    n = dash_buttons(&S, b, DASH_MAX_BUTTONS);
    CHECK(n == 3 && b[0].action == TA_PERK0 && b[2].action == TA_PERK2, "reward: one button per offer");
    check_layout(b, n);
    S.g.nOffered = 2;
    CHECK(dash_buttons(&S, b, DASH_MAX_BUTTONS) == 2, "reward with 2 offers");
    session_init(&S);
    n = dash_buttons(&S, b, DASH_MAX_BUTTONS);
    CHECK(n == TITLE_ITEMS && b[0].action == TA_TITLE0, "title: one per item");
    check_layout(b, n);
    S.screen = SCR_PAUSE;
    n = dash_buttons(&S, b, DASH_MAX_BUTTONS);
    CHECK(n == PAUSE_ITEMS && b[PAUSE_ITEMS - 1].action == TA_TITLE0 + PAUSE_ITEMS - 1, "pause: one per item");
    check_layout(b, n);
}

static void test_dash_hit(void) {
    TouchButton b[DASH_MAX_BUTTONS];
    int phases[] = {PH_DAY, PH_NIGHT, PH_PERK};
    for (int p = 0; p < 4; p++) {
        if (p < 3) { fresh(phases[p]); S.g.nOffered = 3; } else session_init(&S);
        int n = dash_buttons(&S, b, DASH_MAX_BUTTONS);
        CHECK(n > 0, "has buttons");
        CHECK(dash_hit(&S, 0, 0) == TA_NONE, "(0,0) hits nothing");
        for (int i = 0; i < n; i++) {
            CHECK(dash_hit(&S, b[i].x + b[i].w / 2, b[i].y + b[i].h / 2) == b[i].action, "centre hits the button");
            CHECK(dash_hit(&S, b[i].x, b[i].y) == b[i].action, "top-left corner is inside");
            CHECK(dash_hit(&S, b[i].x - 1, b[i].y + b[i].h / 2) == TA_NONE, "1 px left is outside");
            CHECK(dash_hit(&S, b[i].x + b[i].w, b[i].y + b[i].h / 2) == TA_NONE, "1 px right is outside");
            CHECK(dash_hit(&S, b[i].x + b[i].w / 2, b[i].y - 1) == TA_NONE, "1 px above is outside");
            CHECK(dash_hit(&S, b[i].x + b[i].w / 2, b[i].y + b[i].h) == TA_NONE, "1 px below is outside");
        }
    }
}

static void test_cursor_text(void) {
    char t[64], d[96];
    fresh(PH_DAY);
    S.cx = 2; S.cy = 2;
    S.g.board[2][2] = (Tile){500, K_LAUNCHER, 3};
    dash_cursor_text(&S, t, sizeof t, d, sizeof d);
    CHECK(!strcmp(t, "Gun Cat III"), "title of a Gun Cat III");
    CHECK(strstr(d, "row") != NULL, "a Gun Cat fires along its row");
    S.g.board[2][2] = (Tile){501, K_SENTRY, 0};
    dash_cursor_text(&S, t, sizeof t, d, sizeof d);
    CHECK(!strcmp(t, "Yarn"), "title of a Yarn");
    S.g.water[2] = (Tile){502, K_ICEBERG, 2};
    S.cy = WATER_ROW;
    dash_cursor_text(&S, t, sizeof t, d, sizeof d);
    CHECK(strstr(d, "% speed") != NULL, "iceberg slows");
    CHECK(!strcmp(t, "Iceberg Cat II"), "title of an iceberg");
    S.g.water[2].id = 0;
    dash_cursor_text(&S, t, sizeof t, d, sizeof d);
    CHECK(!strcmp(t, "Sea") && strstr(d, "drop"), "empty water");
    S.cy = WALL_ROW;
    S.g.wall[2] = W_WALL;
    dash_cursor_text(&S, t, sizeof t, d, sizeof d);
    CHECK(!strcmp(t, "Wall") && strstr(d, "hidden"), "wall");
    S.g.wall[2] = W_DOOR;
    dash_cursor_text(&S, t, sizeof t, d, sizeof d);
    CHECK(!strcmp(t, "Door") && strstr(d, "A, DOWN"), "door");
    char tiny[5], tinyb[4];
    dash_cursor_text(&S, tiny, sizeof tiny, tinyb, sizeof tinyb);
    CHECK(strlen(tiny) < sizeof tiny && strlen(tinyb) < sizeof tinyb, "small buffers stay terminated");
}

static void test_night_stats(void) {
    int left, total, per[E_COUNT];
    fresh(PH_NIGHT);
    S.g.nEnemies = 1; S.g.enemies[0].type = E_RUNNER;
    S.g.nPlan = 3; S.g.nextSpawn = 1;
    S.g.plan[0].type = E_GRUNT; S.g.plan[1].type = E_BRUTE; S.g.plan[2].type = E_GRUNT;
    dash_night_stats(&S, &left, &total, per);
    CHECK(left == 3 && total == 3, "left counts alive plus unspawned");
    CHECK(per[E_RUNNER] == 1 && per[E_BRUTE] == 1 && per[E_GRUNT] == 1, "counts by type");
}

int test_dash_run(void) {
    test_dash_buttons_day_night();
    test_dash_hit();
    test_cursor_text();
    test_night_stats();
    return failures;
}
