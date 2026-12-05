#include "scenarios.h"

void scen_mixed(Game *g) {
    for (int x = 0; x < BW; x++) {
        g->board[1][x].kind = K_SENTRY; g->board[1][x].tier = (uint8_t)(1 + x % 4);
        g->board[2][x].kind = K_LANCER; g->board[2][x].tier = (uint8_t)(1 + (x + 1) % 4);
        g->board[3][x].kind = K_LAUNCHER; g->board[3][x].tier = (uint8_t)(1 + (x + 2) % 4);
    }
    g->board[4][1].kind = K_FROST; g->board[4][1].tier = 2; g->board[4][5].kind = K_CACHE; g->board[4][5].tier = 3;
}

void scen_mice(Game *g) {
    g->nEnemies = 0; g->nPlan = 0; g->nextSpawn = 0;
    for (int x = 0; x < BW; x++) {
        Enemy *e = &g->enemies[g->nEnemies++];
        *e = (Enemy){(int32_t)((4.5 + (x % 3) * 1.2) * 65536), 60 * 256, 60 * 256, (uint16_t)(900 + x), (uint8_t)(x % 4), (uint8_t)x, 0, 0};   // Mouse, Shrew, Rat, Rat King, round again
    }
}

void scen_crowd(Game *g) {
    g->nEnemies = 0; g->nPlan = 0; g->nextSpawn = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g->enemies[g->nEnemies++];
        int32_t y = (int32_t)(65536 + (int64_t)(i / BW) * 8 * 65536 / (MAX_ENEMIES / BW + 1));   // rows 1..9, lane by lane
        *e = (Enemy){y, 200 * 256, 200 * 256, (uint16_t)(4000 + i), (uint8_t)(i % 4), (uint8_t)(i % BW), 0, 0};
    }
}

void scen_endnight(Game *g) {
    g->nPlan = 0; g->nextSpawn = 0; g->nEnemies = 0;
}

void scen_boss(Game *g) {
    g->nEnemies = 0; g->nPlan = 0; g->nextSpawn = 0;
    g->enemies[g->nEnemies++] = (Enemy){(int32_t)(3.5 * 65536), 42 * 256, 42 * 256, 950, E_BOSS, 3, 0, 0};
}

void scen_hearts(Game *g, int halves) { g->hearts = (int16_t)halves; }

// A window in columns 1 and 5 and a door in column 3, each with a cat waiting behind it: a Gun Cat II, an Ice Cat III and
// a Tower Cat IV (its glow is wider than its cell, so a clip that leaks shows).
void scen_walls(Game *g) {
    g->wall[1] = W_WINDOW; g->wall[3] = W_DOOR; g->wall[5] = W_WINDOW;
    g->next[1] = (Tile){g->nextId++, K_LAUNCHER, 2};
    g->next[3] = (Tile){g->nextId++, K_FROST, 3};
    g->next[5] = (Tile){g->nextId++, K_SENTRY, 4};
}
