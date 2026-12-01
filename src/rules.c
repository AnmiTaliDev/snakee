// SPDX-License-Identifier: GPL-3.0-only
#include "rules.h"

static constexpr Uint64 DAILY_SEED_FACTOR = 0x9e3779b97f4a7c15ULL;

static struct rules rules_for_mode(enum game_mode mode, enum map_id map)
{
    const bool zen = mode == MODE_ZEN;
    const bool chaos = mode == MODE_CHAOS;

    return (struct rules){
        .has_map = mode == MODE_MAZE,
        .map = map,
        .wraps = mode == MODE_WRAP || zen || chaos || mode == MODE_SPRINT,
        .bonuses = mode == MODE_WRAP || mode == MODE_MAZE || chaos || mode == MODE_SPRINT,
        .bites = zen,
        .combos = !zen,
        .accelerates = !zen,
        .time_limit_ms = mode == MODE_SPRINT ? SPRINT_DURATION_MS : 0,
        .portal_pairs = chaos ? 2 : 0,
        .mover_count = chaos ? 4 : 0,
        .flee_every = chaos ? 3 : 0,
    };
}

struct game_setup setup_free(enum game_mode mode, enum map_id map, enum game_speed speed, Uint64 seed)
{
    return (struct game_setup){.mode = mode, .speed = speed, .rules = rules_for_mode(mode, map), .seed = seed};
}

struct game_setup setup_daily(int day)
{
    const Uint64 seed = (Uint64)day * DAILY_SEED_FACTOR;
    Uint64 random_state = seed;
    struct rules rules = {
        .has_map = true,
        .bonuses = true,
        .combos = true,
        .accelerates = true,
    };

    rules.map = (enum map_id)SDL_rand_r(&random_state, MAP_COUNT);
    rules.wraps = SDL_rand_r(&random_state, 2) == 0;

    const int mechanics = 1 + SDL_rand_r(&random_state, 7);

    rules.portal_pairs = (mechanics & 1) != 0 ? 1 + SDL_rand_r(&random_state, 2) : 0;
    rules.mover_count = (mechanics & 2) != 0 ? 2 + SDL_rand_r(&random_state, 3) : 0;
    rules.flee_every = (mechanics & 4) != 0 ? 3 : 0;

    return (struct game_setup){.mode = MODE_DAILY, .speed = SPEED_NORMAL, .rules = rules, .seed = seed};
}

const char *game_mode_name(enum game_mode mode)
{
    static const char *const names[MODE_COUNT] = {"Classic", "No walls", "Maze", "Zen", "Sprint", "Chaos", "Daily", "Campaign"};

    return names[mode];
}

const char *game_mode_description(enum game_mode mode)
{
    static const char *const descriptions[MODE_COUNT] = {
        "Walls kill. No bonuses.",
        "Pass through edges. Bonuses on.",
        "Avoid the blocks. Bonuses on.",
        "No death. Biting yourself cuts the tail.",
        "Score as much as you can in 60 seconds.",
        "Portals, patrols and runaway food.",
        "One map per day for everyone.",
        "Twelve levels with goals.",
    };

    return descriptions[mode];
}

const char *game_speed_name(enum game_speed speed)
{
    static const char *const names[SPEED_COUNT] = {"Chill", "Normal", "Fast"};

    return names[speed];
}
