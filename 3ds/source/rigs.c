#include "rigs.h"
#include <stddef.h>
#include "rigdata.h"

static const Rig *const TOWER[4] = {&RIG_TOWER1, &RIG_TOWER2, &RIG_TOWER3, &RIG_TOWER4};
static const Rig *const GUN[4] = {&RIG_GUN1, &RIG_GUN2, &RIG_GUN3, &RIG_GUN4};
static const Rig *const ARCHER[4] = {&RIG_ARCHER1, &RIG_ARCHER2, &RIG_ARCHER3, &RIG_ARCHER4};
static const Rig *const ICE[4] = {&RIG_ICE1, &RIG_ICE2, &RIG_ICE3, &RIG_ICE4};

const Rig *rig_for_tile(Tile t) {
    if (!t.id) return NULL;
    int tier = t.tier > 4 ? 4 : t.tier;
    switch (t.kind) {
    case K_SENTRY: return tier == 0 ? &RIG_YARN : TOWER[tier - 1];
    case K_LAUNCHER: return tier == 0 ? NULL : GUN[tier - 1];
    case K_LANCER: return tier == 0 ? NULL : ARCHER[tier - 1];
    case K_FROST: return tier == 0 ? NULL : ICE[tier - 1];
    default: return NULL;
    }
}

const Rig *rig_for_enemy(int type) {
    return type == E_GRUNT ? &RIG_MOUSE : NULL;
}
