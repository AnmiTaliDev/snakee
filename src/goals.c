// SPDX-License-Identifier: GPL-3.0-only
#include "goals.h"

#include "campaign.h"

static constexpr int TIER_MAX = 3;

enum metric {
    METRIC_FOOD,
    METRIC_SCORE,
    METRIC_LENGTH,
    METRIC_COMBO_FIVES,
    METRIC_PURE_FOOD,
    METRIC_BONUSES,
    METRIC_PORTALS,
    METRIC_RUNNERS,
    METRIC_SECONDS,
    METRIC_TOTAL_FOOD,
    METRIC_TOTAL_PORTALS,
    METRIC_TOTAL_RUNNERS,
    METRIC_DAILY_DAYS,
    METRIC_MODES_PLAYED,
    METRIC_CAMPAIGN,
    METRIC_TOTAL_MINUTES,
};

struct mission_template {
    const char *format;
    enum metric metric;
    int base;
    int step;
};

struct achievement {
    const char *name;
    const char *description;
    enum metric metric;
    int target;
};

static const struct mission_template MISSIONS[] = {
    {"Eat %d food in one run", METRIC_FOOD, 15, 10},
    {"Score %d in one run", METRIC_SCORE, 200, 200},
    {"Grow to length %d", METRIC_LENGTH, 20, 8},
    {"Reach combo x5 %d times in one run", METRIC_COMBO_FIVES, 1, 1},
    {"Eat %d food before taking a bonus", METRIC_PURE_FOOD, 12, 6},
    {"Take %d bonuses in one run", METRIC_BONUSES, 3, 1},
    {"Use portals %d times in one run", METRIC_PORTALS, 4, 3},
    {"Catch %d runaways in one run", METRIC_RUNNERS, 2, 2},
    {"Survive %d seconds in one run", METRIC_SECONDS, 50, 30},
};

static const struct achievement ACHIEVEMENTS[ACHIEVEMENT_COUNT] = {
    {"First meal", "Eat your first food", METRIC_FOOD, 1},
    {"Hundred club", "Score 100 in one run", METRIC_SCORE, 100},
    {"High roller", "Score 1000 in one run", METRIC_SCORE, 1000},
    {"Long one", "Grow to length 30", METRIC_LENGTH, 30},
    {"Combo master", "Reach x5 three times in a run", METRIC_COMBO_FIVES, 3},
    {"Purist", "Eat 30 food before any bonus", METRIC_PURE_FOOD, 30},
    {"Gourmet", "Eat 500 food in total", METRIC_TOTAL_FOOD, 500},
    {"Warp traveler", "Use portals 25 times", METRIC_TOTAL_PORTALS, 25},
    {"Hunter", "Catch 20 runaways", METRIC_TOTAL_RUNNERS, 20},
    {"Daily habit", "Play daily runs on 3 days", METRIC_DAILY_DAYS, 3},
    {"Explorer", "Play every free mode", METRIC_MODES_PLAYED, MODE_FREE_COUNT},
    {"Halfway", "Clear 6 campaign levels", METRIC_CAMPAIGN, 6},
    {"Champion", "Clear the campaign", METRIC_CAMPAIGN, CAMPAIGN_LEVEL_COUNT},
    {"Dedicated", "Play for one hour", METRIC_TOTAL_MINUTES, 60},
};

static constexpr int MISSION_COUNT = SDL_arraysize(MISSIONS);

static bool is_run_metric(enum metric metric)
{
    return metric <= METRIC_SECONDS;
}

static int run_value(enum metric metric, const struct game *game)
{
    switch (metric) {
    case METRIC_FOOD:
        return game->foods_eaten;
    case METRIC_SCORE:
        return game->score;
    case METRIC_LENGTH:
        return game->longest;
    case METRIC_COMBO_FIVES:
        return game->combo_fives;
    case METRIC_PURE_FOOD:
        return game->pure_foods;
    case METRIC_BONUSES:
        return game->bonuses_taken;
    case METRIC_PORTALS:
        return game->portals_used;
    case METRIC_RUNNERS:
        return game->runners_caught;
    case METRIC_SECONDS:
        return game->played_ms / 1000;
    default:
        return 0;
    }
}

static int modes_played(const struct stats *stats)
{
    int count = 0;

    for (int mode = 0; mode < MODE_FREE_COUNT; mode++) {
        count += stats->runs[mode] > 0 ? 1 : 0;
    }

    return count;
}

static int lifetime_value(enum metric metric, struct achievement_context context)
{
    switch (metric) {
    case METRIC_TOTAL_FOOD:
        return (int)SDL_min(context.stats->foods, (Uint64)SDL_MAX_SINT32);
    case METRIC_TOTAL_PORTALS:
        return (int)SDL_min(context.stats->portals, (Uint64)SDL_MAX_SINT32);
    case METRIC_TOTAL_RUNNERS:
        return (int)SDL_min(context.stats->runners, (Uint64)SDL_MAX_SINT32);
    case METRIC_DAILY_DAYS:
        return context.daily->days_played;
    case METRIC_MODES_PLAYED:
        return modes_played(context.stats);
    case METRIC_CAMPAIGN:
        return context.campaign_completed;
    case METRIC_TOTAL_MINUTES:
        return (int)SDL_min(context.stats->play_time_ms / 60000, (Uint64)SDL_MAX_SINT32);
    default:
        return 0;
    }
}

void goals_reset(struct goals *goals)
{
    SDL_zerop(goals);

    for (int slot = 0; slot < MISSION_SLOTS; slot++) {
        goals->missions[slot].index = slot;
    }

    goals->next_mission = MISSION_SLOTS;
}

bool goals_valid(const struct goals *goals)
{
    for (int slot = 0; slot < MISSION_SLOTS; slot++) {
        if (goals->missions[slot].index < 0 || goals->missions[slot].index >= MISSION_COUNT
            || goals->missions[slot].tier < 0) {
            return false;
        }
    }

    return goals->missions_completed >= 0 && goals->next_mission >= 0;
}

bool goals_run_counts(const struct game *game)
{
    return !game->rules.bites;
}

int goals_stars(const struct goals *goals)
{
    int stars = goals->missions_completed;

    for (int achievement = 0; achievement < ACHIEVEMENT_COUNT; achievement++) {
        stars += goals_has_achievement(goals, achievement) ? 1 : 0;
    }

    return stars;
}

int mission_target(struct mission mission)
{
    const struct mission_template *template = &MISSIONS[mission.index];

    return template->base + template->step * SDL_min(mission.tier, TIER_MAX);
}

int mission_value(struct mission mission, const struct game *game)
{
    return run_value(MISSIONS[mission.index].metric, game);
}

void mission_text(struct mission mission, char *buffer, size_t size)
{
    SDL_snprintf(buffer, size, MISSIONS[mission.index].format, mission_target(mission));
}

static bool mission_active(const struct goals *goals, int index)
{
    for (int slot = 0; slot < MISSION_SLOTS; slot++) {
        if (goals->missions[slot].index == index) {
            return true;
        }
    }

    return false;
}

bool goals_complete_mission(struct goals *goals, int slot, const struct game *game)
{
    if (!goals_run_counts(game) || mission_value(goals->missions[slot], game) < mission_target(goals->missions[slot])) {
        return false;
    }

    while (mission_active(goals, goals->next_mission % MISSION_COUNT)) {
        goals->next_mission++;
    }

    goals->missions[slot] = (struct mission){
        .index = goals->next_mission % MISSION_COUNT,
        .tier = goals->next_mission / MISSION_COUNT,
    };
    goals->next_mission++;
    goals->missions_completed++;
    return true;
}

bool goals_has_achievement(const struct goals *goals, int achievement)
{
    return (goals->achievements & (1u << achievement)) != 0;
}

bool goals_unlock_achievement(struct goals *goals, int achievement, struct achievement_context context)
{
    const struct achievement *entry = &ACHIEVEMENTS[achievement];

    if (goals_has_achievement(goals, achievement)) {
        return false;
    }

    int value = 0;

    if (!is_run_metric(entry->metric)) {
        value = lifetime_value(entry->metric, context);
    } else if (context.run != nullptr && goals_run_counts(context.run)) {
        value = run_value(entry->metric, context.run);
    }

    if (value < entry->target) {
        return false;
    }

    goals->achievements |= 1u << achievement;
    return true;
}

const char *achievement_name(int achievement)
{
    return ACHIEVEMENTS[achievement].name;
}

const char *achievement_description(int achievement)
{
    return ACHIEVEMENTS[achievement].description;
}
