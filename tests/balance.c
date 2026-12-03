// Balance check: plays many games with two bots and prints how far they get. `make balance`
// greedy = only takes ready-made matches; planner = also sets up matches two moves ahead and saves chests to level III.
// Includes game.c directly to reach its internal helpers.
#ifndef GAME_C
#define GAME_C "../source/game.c"
#endif
#include GAME_C
#include <stdio.h>
#include <stdlib.h>
static int cmp(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static void night(Game *g) {
    static CombatLog log;
    game_end_day(g);
    for (int f = 0; g->phase == PH_NIGHT && f < 60 * 900; f++) game_step_night(g, &log);
}
static int score_board(Game *t) {
    int group[NCELLS];
    if (!find_groups(t, group)) return 0;
    int s = 0;
    for (int c = 0; c < NCELLS; c++) if (group[c] >= 0) s += 10 + game_tile_at(t, c % BW, c / BW - 1)->tier * 13;
    return s;
}
static void swp(Game *t, int x, int y, int x2, int y2) { Tile a = t->board[y][x]; t->board[y][x] = t->board[y2][x2]; t->board[y2][x2] = a; }
// Best two-swap setup; returns the first swap.
static bool plan2(const Game *g, int *ox, int *oy, int *od) {
    static Game t;
    memcpy(&t, g, sizeof t);
    int best = 0;
    for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) for (int d = 0; d < 2; d++) {
        int nx = x + (d == 0), ny = y + (d == 1);
        if (!in_board(nx, ny) || matches(&t.board[y][x], &t.board[ny][nx])) continue;
        swp(&t, x, y, nx, ny);
        for (int y2 = 0; y2 < BH; y2++) for (int x2 = 0; x2 < BW; x2++) for (int d2 = 0; d2 < 2; d2++) {
            int mx = x2 + (d2 == 0), my = y2 + (d2 == 1);
            if (!in_board(mx, my) || matches(&t.board[y2][x2], &t.board[my][mx])) continue;
            swp(&t, x2, y2, mx, my);
            int s = score_board(&t);
            if (s > best) { best = s; *ox = x; *oy = y; *od = d == 0 ? D_RIGHT : D_DOWN; }
            swp(&t, x2, y2, mx, my);
        }
        swp(&t, x, y, nx, ny);
    }
    return best > 0;
}
// level: 0 = takes only ready matches, 1 = also plans two moves ahead and saves chests to level III.
static int play(uint32_t seed, int level, int *bossDeaths) {
    static Game g; static EventLog log;
    game_new(&g, seed);
    while (g.phase != PH_OVER && g.day < 150) {
        if (g.phase == PH_PERK) { game_choose_perk(&g, 0, &log); continue; }
        if (g.phase == PH_PLACE) { game_place(&g, (g.day * 3) % BW, g.pending.kind == K_ICEBERG ? WATER_ROW : 3, &log); continue; }
        for (int guard = 0; g.moves > 0 && guard < 400; guard++) {
            int done = 0;
            if (g.hearts < g.maxHearts - 2)
                for (int x = 0; x < BW && !done; x++)
                    if (g.board[0][x].kind == K_SENTRY && g.board[0][x].tier == 0 && g.wall[x] != W_DOOR && game_move(&g, x, 0, D_UP, &log) == OK) done = 1;
            if (done) continue;
            int minTier = level ? 3 : 2;
            for (int y = 0; y < BH && !done; y++) for (int x = 0; x < BW && !done; x++)
                if (g.board[y][x].kind == K_CACHE && g.board[y][x].tier >= minTier && game_open_cache(&g, x, y, &log) == OK) done = 1;
            if (done) continue;
            int hx, hy, hd;
            if (game_hint(&g, &hx, &hy, &hd) && game_move(&g, hx, hy, hd, &log) == OK) continue;
            if (level && g.moves >= 2 && plan2(&g, &hx, &hy, &hd) && game_move(&g, hx, hy, hd, &log) == OK) continue;
            break;
        }
        if (level && g.moves == 0)   // nothing left: cash in level II chests too
            for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++)
                if (g.board[y][x].kind == K_CACHE && g.board[y][x].tier == 2) game_open_cache(&g, x, y, &log);
        int day = g.day;
        night(&g);
        if (g.phase == PH_OVER && game_is_boss_day(day)) (*bossDeaths)++;
    }
    return g.day;
}
// Skip test: a strong board built by day `from` (most cells cats at level III-IV, icebergs in the water), then
// no more moves at all: just end every day. Returns the day it falls. Skipping should lose within a few days.
static int skip_run(uint32_t seed, int from, int strength) {
    static Game g; static EventLog log;
    game_new(&g, seed);
    g.day = (int16_t)from;
    g.hearts = 40; g.maxHearts = 50;
    for (int y = 0; y < BH; y++) for (int x = 0; x < BW; x++) {
        Tile *t = &g.board[y][x];
        int r = rnd_int(&g, 100);
        if (r < strength) { t->kind = (uint8_t)rnd_int(&g, 3); t->tier = (uint8_t)(3 + rnd_int(&g, 2)); }
        else if (r < strength + 15) { t->kind = K_FROST; t->tier = (uint8_t)(3 + rnd_int(&g, 2)); }
        else t->tier = 0;
    }
    for (int x = 0; x < BW; x++) g.water[x] = (Tile){g.nextId++, K_ICEBERG, (uint8_t)(3 + (x & 1))};
    plan_wave(&g);
    while (g.phase != PH_OVER && g.day < 300) {
        if (g.phase == PH_PERK) { game_choose_perk(&g, 0, &log); continue; }
        if (g.phase == PH_PLACE) { game_place(&g, (g.day * 3) % BW, g.pending.kind == K_ICEBERG ? WATER_ROW : 3, &log); continue; }
        g.moves = 0;
        night(&g);
    }
    return g.day;
}
static void skip_report(int n, int from, int strength) {
    int d[1000];
    for (int i = 0; i < n; i++) d[i] = skip_run((uint32_t)(i + 1) * 104729u, from, strength) - from;
    qsort(d, n, sizeof(int), cmp);
    printf("skip from day %2d, %d%% cats III-IV: survives median %d more days  (p10 %d, p90 %d, max %d)\n",
           from, strength, d[n / 2], d[n / 10], d[n * 9 / 10], d[n - 1]);
}
int main(int argc, char **argv) {
    int n = argc > 1 ? atoi(argv[1]) : 100;
    for (int level = 0; level < 2; level++) {
        int d[1000], sum = 0, bossDeaths = 0;
        for (int i = 0; i < n; i++) { d[i] = play((uint32_t)(i + 1) * 7919u, level, &bossDeaths); sum += d[i]; }
        qsort(d, n, sizeof(int), cmp);
        printf("%s bot: median %d  p25 %d  p75 %d  p90 %d  max %d  mean %.1f  (died on boss night %d%%)\n", level ? "planner" : "greedy ",
               d[n / 2], d[n / 4], d[n * 3 / 4], d[n * 9 / 10], d[n - 1], sum / (double)n, bossDeaths * 100 / n);
    }
    for (int from = 15; from <= 45; from += 15) { skip_report(n, from, 50); skip_report(n, from, 75); }
    return 0;
}
