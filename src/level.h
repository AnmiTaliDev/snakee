// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_stdinc.h>

#include "config.h"

enum map_id {
    MAP_PILLARS,
    MAP_CROSS,
    MAP_ROOMS,
    MAP_LANES,
    MAP_RANDOM,
    MAP_COUNT,
};

struct level {
    bool walls[FIELD_ROWS][FIELD_COLUMNS];
};

void level_clear(struct level *level);
void level_build(struct level *level, enum map_id map, Uint64 *random_state);
bool level_is_playable(const struct level *level);
const char *level_name(enum map_id map);
