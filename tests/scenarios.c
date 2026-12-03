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
        *e = (Enemy){(int32_t)((4.5 + (x % 3) * 1.2) * 65536), 60 * 256, 60 * 256, (uint16_t)(900 + x), (uint8_t)(x % 3), (uint8_t)x, 0, 0};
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
