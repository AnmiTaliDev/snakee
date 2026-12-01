// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_stdinc.h>

#include "game.h"
#include "progress.h"

static constexpr int MISSION_SLOTS = 3;
static constexpr int ACHIEVEMENT_COUNT = 14;

struct mission {
    int index;
    int tier;
};

struct goals {
    struct mission missions[MISSION_SLOTS];
    int missions_completed;
    int next_mission;
    Uint32 achievements;
};

struct achievement_context {
    const struct stats *stats;
    const struct daily *daily;
    int campaign_completed;
    const struct game *run;
};

void goals_reset(struct goals *goals);
bool goals_valid(const struct goals *goals);
bool goals_run_counts(const struct game *game);
int goals_stars(const struct goals *goals);
int mission_target(struct mission mission);
int mission_value(struct mission mission, const struct game *game);
void mission_text(struct mission mission, char *buffer, size_t size);
bool goals_complete_mission(struct goals *goals, int slot, const struct game *game);
bool goals_has_achievement(const struct goals *goals, int achievement);
bool goals_unlock_achievement(struct goals *goals, int achievement, struct achievement_context context);
const char *achievement_name(int achievement);
const char *achievement_description(int achievement);
