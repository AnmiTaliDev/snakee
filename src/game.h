// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_stdinc.h>

#include "config.h"
#include "level.h"
#include "rules.h"

static constexpr int TURN_QUEUE_SIZE = 3;
static constexpr int GAME_EVENT_CAPACITY = 16;

static constexpr int COMBO_MAX = 5;
static constexpr int COMBO_WINDOW_MS = 4000;
static constexpr int SLOW_DURATION_MS = 8000;
static constexpr int GHOST_DURATION_MS = 6000;
static constexpr int DOUBLE_DURATION_MS = 10000;
static constexpr int BONUS_LIFETIME_MS = 7000;
static constexpr int FOODS_PER_BONUS = 4;
static constexpr int CUT_LENGTH = 4;
static constexpr int MINIMUM_LENGTH = 3;
static constexpr int FOOD_POINTS = 10;
static constexpr int PORTAL_PAIRS_MAX = 2;
static constexpr int MOVERS_MAX = 6;
static constexpr int GOLD_POINTS = 50;

enum direction {
    DIRECTION_UP,
    DIRECTION_RIGHT,
    DIRECTION_DOWN,
    DIRECTION_LEFT,
};

enum bonus_kind {
    BONUS_NONE,
    BONUS_GOLD,
    BONUS_SLOW,
    BONUS_GHOST,
    BONUS_CUT,
    BONUS_DOUBLE,
    BONUS_COUNT,
};

enum game_status {
    GAME_RUNNING,
    GAME_DIED,
    GAME_TIME_UP,
    GAME_WON,
    GAME_COMPLETED,
};

enum game_event_kind {
    EVENT_EAT,
    EVENT_BONUS_SPAWN,
    EVENT_BONUS_TAKE,
    EVENT_BITE,
    EVENT_PORTAL,
    EVENT_DIE,
    EVENT_TIME_UP,
    EVENT_WIN,
    EVENT_COMPLETE,
};

struct cell {
    int x;
    int y;
};

struct game_event {
    enum game_event_kind kind;
    struct cell cell;
    enum bonus_kind bonus;
    int points;
    int combo;
};

struct mover {
    struct cell cell;
    enum direction direction;
};

struct game {
    enum game_mode mode;
    enum game_speed speed;
    struct rules rules;
    enum game_status status;
    struct level level;

    struct cell snake[FIELD_CELLS];
    enum direction moves[FIELD_CELLS];
    int length;
    struct cell previous_tail;
    enum direction direction;
    enum direction turns[TURN_QUEUE_SIZE];
    int turn_count;

    struct cell portals[PORTAL_PAIRS_MAX][2];
    int portal_count;
    struct mover movers[MOVERS_MAX];
    int mover_count;
    int mover_elapsed_ms;

    struct cell food;
    bool food_flees;
    int flee_elapsed_ms;
    enum bonus_kind bonus;
    struct cell bonus_cell;
    int bonus_left_ms;
    int foods_since_bonus;

    int slow_left_ms;
    int ghost_left_ms;
    int double_left_ms;
    int combo;
    int combo_left_ms;

    int score;
    int foods_eaten;
    int bonuses_taken;
    int portals_used;
    int combo_fives;
    int pure_foods;
    int runners_caught;
    int best_combo;
    int longest;
    int played_ms;
    int step_elapsed_ms;
    int time_left_ms;
    Uint64 random_state;

    struct game_event events[GAME_EVENT_CAPACITY];
    int event_count;
};

void game_start(struct game *game, const struct game_setup *setup);
void game_turn(struct game *game, enum direction direction);
void game_update(struct game *game, int elapsed_ms);
int game_step_interval(const struct game *game);
float game_step_progress(const struct game *game);
int game_goal_value(const struct game *game);
enum direction direction_opposite(enum direction direction);
struct cell direction_offset(enum direction direction);
bool cell_equals(struct cell first, struct cell second);
bool game_cell_open(const struct game *game, struct cell cell);
const char *bonus_name(enum bonus_kind bonus);
