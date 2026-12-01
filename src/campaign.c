// SPDX-License-Identifier: GPL-3.0-only
#include "campaign.h"

static constexpr Uint64 LEVEL_SEED = 0x51a3c7e9ULL;

struct campaign_level {
    const char *name;
    enum game_speed speed;
    struct rules rules;
};

static const struct campaign_level LEVELS[CAMPAIGN_LEVEL_COUNT] = {
    {"First bites", SPEED_CHILL, {.wraps = true, .goal = GOAL_FOOD, .goal_target = 8}},
    {"Fences", SPEED_CHILL, {.goal = GOAL_FOOD, .goal_target = 12}},
    {"Pillars", SPEED_NORMAL, {.has_map = true, .map = MAP_PILLARS, .goal = GOAL_LENGTH, .goal_target = 15}},
    {"First warp", SPEED_NORMAL, {.wraps = true, .portal_pairs = 1, .goal = GOAL_FOOD, .goal_target = 12}},
    {"Gold rush", SPEED_NORMAL, {.wraps = true, .bonuses = true, .goal = GOAL_SCORE, .goal_target = 400}},
    {"Patrol", SPEED_NORMAL, {.wraps = true, .mover_count = 4, .goal = GOAL_FOOD, .goal_target = 12}},
    {"Runaway", SPEED_NORMAL, {.wraps = true, .flee_every = 1, .goal = GOAL_FOOD, .goal_target = 8}},
    {"Crossroads",
     SPEED_NORMAL,
     {.has_map = true,
      .map = MAP_CROSS,
      .bonuses = true,
      .portal_pairs = 1,
      .goal = GOAL_SCORE,
      .goal_target = 500}},
    {"Beat the clock",
     SPEED_NORMAL,
     {.has_map = true,
      .map = MAP_ROOMS,
      .wraps = true,
      .time_limit_ms = 90000,
      .goal = GOAL_FOOD,
      .goal_target = 15}},
    {"Rush hour",
     SPEED_NORMAL,
     {.has_map = true, .map = MAP_LANES, .wraps = true, .mover_count = 5, .goal = GOAL_FOOD, .goal_target = 15}},
    {"Warp hunt",
     SPEED_NORMAL,
     {.wraps = true, .bonuses = true, .portal_pairs = 2, .flee_every = 2, .goal = GOAL_FOOD, .goal_target = 16}},
    {"Finale",
     SPEED_NORMAL,
     {.has_map = true,
      .map = MAP_RANDOM,
      .wraps = true,
      .bonuses = true,
      .portal_pairs = 2,
      .mover_count = 4,
      .flee_every = 3,
      .goal = GOAL_SCORE,
      .goal_target = 900}},
};

struct game_setup setup_campaign(int level)
{
    struct rules rules = LEVELS[level].rules;

    rules.combos = true;
    rules.accelerates = true;

    return (struct game_setup){
        .mode = MODE_CAMPAIGN,
        .speed = LEVELS[level].speed,
        .rules = rules,
        .seed = LEVEL_SEED + (Uint64)level,
    };
}

const char *campaign_level_name(int level)
{
    return LEVELS[level].name;
}

void campaign_goal_text(const struct rules *rules, char *buffer, size_t size)
{
    static const char *const formats[] = {"", "Eat %d food", "Score %d points", "Grow to length %d"};
    char goal[48];

    SDL_snprintf(goal, sizeof(goal), formats[rules->goal], rules->goal_target);

    if (rules->time_limit_ms > 0) {
        SDL_snprintf(buffer, size, "%s in %d seconds", goal, rules->time_limit_ms / 1000);
    } else {
        SDL_strlcpy(buffer, goal, size);
    }
}
