// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_stdinc.h>

#include "config.h"
#include "level.h"

constexpr int TURN_QUEUE_SIZE = 3;
constexpr int GAME_EVENT_CAPACITY = 16;

constexpr int COMBO_MAX = 5;
constexpr int COMBO_WINDOW_MS = 4000;
constexpr int SLOW_DURATION_MS = 8000;
constexpr int GHOST_DURATION_MS = 6000;
constexpr int DOUBLE_DURATION_MS = 10000;
constexpr int BONUS_LIFETIME_MS = 7000;
constexpr int FOODS_PER_BONUS = 4;
constexpr int SPRINT_DURATION_MS = 60000;
constexpr int CUT_LENGTH = 4;
constexpr int MINIMUM_LENGTH = 3;
constexpr int FOOD_POINTS = 10;
constexpr int GOLD_POINTS = 50;

enum direction {
    DIRECTION_UP,
    DIRECTION_RIGHT,
    DIRECTION_DOWN,
    DIRECTION_LEFT,
};

enum game_mode {
    MODE_CLASSIC,
    MODE_WRAP,
    MODE_MAZE,
    MODE_ZEN,
    MODE_SPRINT,
    MODE_COUNT,
};

enum game_speed {
    SPEED_CHILL,
    SPEED_NORMAL,
    SPEED_FAST,
    SPEED_COUNT,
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
};

enum game_event_kind {
    EVENT_EAT,
    EVENT_BONUS_SPAWN,
    EVENT_BONUS_TAKE,
    EVENT_BITE,
    EVENT_DIE,
    EVENT_TIME_UP,
    EVENT_WIN,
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

struct game {
    enum game_mode mode;
    enum game_speed speed;
    enum game_status status;
    struct level level;

    struct cell snake[FIELD_CELLS];
    int length;
    struct cell previous_tail;
    enum direction direction;
    enum direction turns[TURN_QUEUE_SIZE];
    int turn_count;

    struct cell food;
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
    int best_combo;
    int longest;
    int played_ms;
    int step_elapsed_ms;
    int time_left_ms;
    Uint64 random_state;

    struct game_event events[GAME_EVENT_CAPACITY];
    int event_count;
};

void game_start(struct game *game, enum game_mode mode, enum map_id map, enum game_speed speed, Uint64 seed);
void game_turn(struct game *game, enum direction direction);
void game_update(struct game *game, int elapsed_ms);
int game_step_interval(const struct game *game);
float game_step_progress(const struct game *game);
bool game_has_bonuses(enum game_mode mode);
enum direction direction_opposite(enum direction direction);
struct cell direction_offset(enum direction direction);
bool cell_equals(struct cell first, struct cell second);
const char *game_mode_name(enum game_mode mode);
const char *game_mode_description(enum game_mode mode);
const char *game_speed_name(enum game_speed speed);
const char *bonus_name(enum bonus_kind bonus);
