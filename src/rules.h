// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_stdinc.h>

#include "level.h"

static constexpr int SPRINT_DURATION_MS = 60000;

enum game_mode {
    MODE_CLASSIC,
    MODE_WRAP,
    MODE_MAZE,
    MODE_ZEN,
    MODE_SPRINT,
    MODE_CHAOS,
    MODE_DAILY,
    MODE_CAMPAIGN,
    MODE_COUNT,
};

static constexpr int MODE_FREE_COUNT = MODE_DAILY;

enum game_speed {
    SPEED_CHILL,
    SPEED_NORMAL,
    SPEED_FAST,
    SPEED_COUNT,
};

enum goal_kind {
    GOAL_NONE,
    GOAL_FOOD,
    GOAL_SCORE,
    GOAL_LENGTH,
};

struct rules {
    bool has_map;
    enum map_id map;
    bool wraps;
    bool bonuses;
    bool bites;
    bool combos;
    bool accelerates;
    int time_limit_ms;
    int portal_pairs;
    int mover_count;
    int flee_every;
    enum goal_kind goal;
    int goal_target;
};

struct game_setup {
    enum game_mode mode;
    enum game_speed speed;
    struct rules rules;
    Uint64 seed;
};

struct game_setup setup_free(enum game_mode mode, enum map_id map, enum game_speed speed, Uint64 seed);
struct game_setup setup_daily(int day);
const char *game_mode_name(enum game_mode mode);
const char *game_mode_description(enum game_mode mode);
const char *game_speed_name(enum game_speed speed);
