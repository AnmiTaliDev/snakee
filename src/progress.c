// SPDX-License-Identifier: GPL-3.0-only
#include "progress.h"

void daily_submit(struct daily *daily, int day, int score)
{
    if (daily->day != day) {
        daily->day = day;
        daily->best = 0;
        daily->days_played++;
    }

    daily->best = SDL_max(daily->best, score);
}

int daily_best(const struct daily *daily, int day)
{
    return daily->day == day ? daily->best : 0;
}

void stats_add_run(struct stats *stats, const struct game *game)
{
    stats->runs[game->mode]++;
    stats->play_time_ms += (Uint64)game->played_ms;
    stats->foods += (Uint64)game->foods_eaten;
    stats->bonuses += (Uint64)game->bonuses_taken;
    stats->portals += (Uint64)game->portals_used;
    stats->runners += (Uint64)game->runners_caught;
    stats->total_score += (Uint64)game->score;
    stats->longest = SDL_max(stats->longest, (Uint64)game->longest);
    stats->best_combo = SDL_max(stats->best_combo, (Uint64)game->best_combo);
}

Uint64 stats_total_runs(const struct stats *stats)
{
    Uint64 total = 0;

    for (int mode = 0; mode < MODE_COUNT; mode++) {
        total += stats->runs[mode];
    }

    return total;
}

int stats_favorite_mode(const struct stats *stats)
{
    int favorite = -1;
    Uint64 most = 0;

    for (int mode = 0; mode < MODE_COUNT; mode++) {
        if (stats->runs[mode] > most) {
            most = stats->runs[mode];
            favorite = mode;
        }
    }

    return favorite;
}
