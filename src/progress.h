// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_stdinc.h>

#include "game.h"

struct stats {
    Uint64 runs[MODE_COUNT];
    Uint64 play_time_ms;
    Uint64 foods;
    Uint64 bonuses;
    Uint64 portals;
    Uint64 runners;
    Uint64 total_score;
    Uint64 longest;
    Uint64 best_combo;
};

struct daily {
    int day;
    int best;
    int days_played;
};

void daily_submit(struct daily *daily, int day, int score);
int daily_best(const struct daily *daily, int day);
void stats_add_run(struct stats *stats, const struct game *game);
Uint64 stats_total_runs(const struct stats *stats);
int stats_favorite_mode(const struct stats *stats);
