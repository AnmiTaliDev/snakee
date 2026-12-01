// SPDX-License-Identifier: GPL-3.0-only
#include "game.h"

#include "hazards.h"

bool cell_equals(struct cell first, struct cell second)
{
    return first.x == second.x && first.y == second.y;
}

enum direction direction_opposite(enum direction direction)
{
    return (enum direction)((direction + 2) % 4);
}

struct cell direction_offset(enum direction direction)
{
    static const struct cell offsets[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

    return offsets[direction];
}

static void push_event(struct game *game, struct game_event event)
{
    if (game->event_count < GAME_EVENT_CAPACITY) {
        game->events[game->event_count++] = event;
    }
}

static int snake_index_at(const struct game *game, struct cell cell, int first, int end)
{
    for (int i = first; i < end; i++) {
        if (cell_equals(game->snake[i], cell)) {
            return i;
        }
    }

    return -1;
}

bool game_cell_open(const struct game *game, struct cell cell)
{
    if (cell.x < 0 || cell.x >= FIELD_COLUMNS || cell.y < 0 || cell.y >= FIELD_ROWS) {
        return false;
    }

    const bool has_bonus = game->bonus != BONUS_NONE && cell_equals(cell, game->bonus_cell);

    return !game->level.walls[cell.y][cell.x] && !cell_equals(cell, game->food) && !has_bonus
           && !hazards_portal_at(game, cell) && !hazards_mover_at(game, cell)
           && snake_index_at(game, cell, 0, game->length) < 0;
}

static bool pick_free_cell(struct game *game, struct cell *result)
{
    struct cell free_cells[FIELD_CELLS];
    int count = 0;

    for (int y = 0; y < FIELD_ROWS; y++) {
        for (int x = 0; x < FIELD_COLUMNS; x++) {
            const struct cell cell = {x, y};

            if (game_cell_open(game, cell)) {
                free_cells[count++] = cell;
            }
        }
    }

    if (count == 0) {
        return false;
    }

    *result = free_cells[SDL_rand_r(&game->random_state, count)];
    return true;
}

static bool place_food(struct game *game)
{
    struct cell food;

    game->food = (struct cell){-1, -1};

    if (!pick_free_cell(game, &food)) {
        return false;
    }

    game->food = food;
    game->food_flees = game->rules.flee_every > 0 && (game->foods_eaten + 1) % game->rules.flee_every == 0;
    game->flee_elapsed_ms = 0;
    return true;
}

void game_start(struct game *game, const struct game_setup *setup)
{
    SDL_zerop(game);
    game->mode = setup->mode;
    game->speed = setup->speed;
    game->rules = setup->rules;
    game->random_state = setup->seed;
    game->direction = DIRECTION_RIGHT;
    game->length = START_LENGTH;
    game->longest = START_LENGTH;

    for (int i = 0; i < START_LENGTH; i++) {
        game->snake[i] = (struct cell){START_COLUMN - i, START_ROW};
        game->moves[i] = DIRECTION_RIGHT;
    }

    game->previous_tail = game->snake[START_LENGTH - 1];

    if (game->rules.has_map) {
        level_build(&game->level, game->rules.map, &game->random_state);
    }

    game->time_left_ms = game->rules.time_limit_ms;

    game->food = (struct cell){-1, -1};
    hazards_place(game);
    place_food(game);
    game->step_elapsed_ms = game_step_interval(game);
}

void game_turn(struct game *game, enum direction direction)
{
    const enum direction last = game->turn_count > 0 ? game->turns[game->turn_count - 1] : game->direction;

    if (game->turn_count < TURN_QUEUE_SIZE && direction != last && direction != direction_opposite(last)) {
        game->turns[game->turn_count++] = direction;
    }
}

int game_step_interval(const struct game *game)
{
    static const int base_intervals[SPEED_COUNT] = {150, 112, 84};
    const int base = base_intervals[game->speed];
    int interval = base;

    if (game->rules.accelerates) {
        interval -= SDL_min(game->foods_eaten, base * 2 / 5);
    }

    if (game->slow_left_ms > 0) {
        interval = interval * 3 / 2;
    }

    return interval;
}

float game_step_progress(const struct game *game)
{
    return SDL_min((float)game->step_elapsed_ms / (float)game_step_interval(game), 1.0f);
}

static void finish(struct game *game, enum game_status status, enum game_event_kind kind)
{
    game->status = status;
    push_event(game, (struct game_event){.kind = kind, .cell = game->snake[0]});
}

static bool wraps_edges(const struct game *game)
{
    return game->rules.wraps || game->ghost_left_ms > 0;
}

static void move_snake(struct game *game, struct cell head, bool grow)
{
    game->previous_tail = game->snake[game->length - 1];

    if (grow && game->length < FIELD_CELLS) {
        game->length++;
        game->previous_tail = game->snake[game->length - 2];
    }

    SDL_memmove(&game->snake[1], &game->snake[0], sizeof(game->snake[0]) * (size_t)(game->length - 1));
    SDL_memmove(&game->moves[1], &game->moves[0], sizeof(game->moves[0]) * (size_t)(game->length - 1));
    game->snake[0] = head;
    game->moves[0] = game->direction;
}

static void spawn_bonus(struct game *game)
{
    struct cell cell;

    if (!pick_free_cell(game, &cell)) {
        return;
    }

    game->bonus = (enum bonus_kind)(BONUS_GOLD + SDL_rand_r(&game->random_state, BONUS_COUNT - BONUS_GOLD));
    game->bonus_cell = cell;
    game->bonus_left_ms = BONUS_LIFETIME_MS;
    game->foods_since_bonus = 0;
    push_event(game, (struct game_event){.kind = EVENT_BONUS_SPAWN, .cell = cell, .bonus = game->bonus});
}

static void eat_food(struct game *game)
{
    int points = FOOD_POINTS;

    if (game->food_flees) {
        points *= 2;
        game->runners_caught++;
    }

    if (game->bonuses_taken == 0) {
        game->pure_foods++;
    }

    if (game->rules.combos) {
        const int previous = game->combo_left_ms > 0 ? game->combo : 0;

        game->combo = SDL_min(previous + 1, COMBO_MAX);
        game->combo_fives += game->combo == COMBO_MAX && previous != COMBO_MAX ? 1 : 0;
        game->combo_left_ms = COMBO_WINDOW_MS;
        points *= game->combo;
        game->best_combo = SDL_max(game->best_combo, game->combo);
    }

    if (game->double_left_ms > 0) {
        points *= 2;
    }

    game->score += points;
    game->foods_eaten++;
    game->foods_since_bonus++;
    push_event(game, (struct game_event){
        .kind = EVENT_EAT, .cell = game->snake[0], .points = points, .combo = game->combo});

    if (game->rules.bonuses && game->bonus == BONUS_NONE && game->foods_since_bonus >= FOODS_PER_BONUS) {
        spawn_bonus(game);
    }

    if (!place_food(game)) {
        finish(game, GAME_WON, EVENT_WIN);
    }
}

static void take_bonus(struct game *game)
{
    const enum bonus_kind bonus = game->bonus;
    int points = 0;

    game->bonus = BONUS_NONE;
    game->bonuses_taken++;

    switch (bonus) {
    case BONUS_GOLD:
        points = game->double_left_ms > 0 ? GOLD_POINTS * 2 : GOLD_POINTS;
        game->score += points;
        break;
    case BONUS_SLOW:
        game->slow_left_ms = SLOW_DURATION_MS;
        break;
    case BONUS_GHOST:
        game->ghost_left_ms = GHOST_DURATION_MS;
        break;
    case BONUS_CUT:
        game->length = SDL_max(game->length - CUT_LENGTH, SDL_min(game->length, MINIMUM_LENGTH));
        game->previous_tail = game->snake[game->length - 1];
        break;
    case BONUS_DOUBLE:
        game->double_left_ms = DOUBLE_DURATION_MS;
        break;
    case BONUS_NONE:
    case BONUS_COUNT:
        break;
    }

    push_event(game, (struct game_event){
        .kind = EVENT_BONUS_TAKE, .cell = game->snake[0], .bonus = bonus, .points = points});
}

int game_goal_value(const struct game *game)
{
    switch (game->rules.goal) {
    case GOAL_FOOD:
        return game->foods_eaten;
    case GOAL_SCORE:
        return game->score;
    case GOAL_LENGTH:
        return game->length;
    case GOAL_NONE:
        break;
    }

    return 0;
}

static void check_goal(struct game *game)
{
    if (game->status == GAME_RUNNING && game->rules.goal != GOAL_NONE
        && game_goal_value(game) >= game->rules.goal_target) {
        finish(game, GAME_COMPLETED, EVENT_COMPLETE);
    }
}

static bool is_blocked(const struct game *game, struct cell cell)
{
    return game->level.walls[cell.y][cell.x] || hazards_mover_at(game, cell);
}

static void step(struct game *game)
{
    if (game->turn_count > 0) {
        game->direction = game->turns[0];
        game->turn_count--;
        SDL_memmove(&game->turns[0], &game->turns[1], sizeof(game->turns[0]) * (size_t)game->turn_count);
    }

    const struct cell offset = direction_offset(game->direction);
    struct cell head = {game->snake[0].x + offset.x, game->snake[0].y + offset.y};

    if (head.x < 0 || head.x >= FIELD_COLUMNS || head.y < 0 || head.y >= FIELD_ROWS) {
        if (!wraps_edges(game)) {
            finish(game, GAME_DIED, EVENT_DIE);
            return;
        }

        head.x = (head.x + FIELD_COLUMNS) % FIELD_COLUMNS;
        head.y = (head.y + FIELD_ROWS) % FIELD_ROWS;
    }

    struct cell exit_portal;
    const bool teleports = hazards_portal_exit(game, head, &exit_portal);

    if (teleports) {
        head = (struct cell){exit_portal.x + offset.x, exit_portal.y + offset.y};
    }

    const bool ghost = game->ghost_left_ms > 0;

    if (!ghost && is_blocked(game, head)) {
        finish(game, GAME_DIED, EVENT_DIE);
        return;
    }

    const bool eats = cell_equals(head, game->food);
    const int solid_length = eats ? game->length : game->length - 1;
    const int hit = ghost ? -1 : snake_index_at(game, head, 0, solid_length);

    if (hit >= 0 && !game->rules.bites) {
        finish(game, GAME_DIED, EVENT_DIE);
        return;
    }

    move_snake(game, head, eats);

    if (teleports) {
        game->portals_used++;
        push_event(game, (struct game_event){.kind = EVENT_PORTAL, .cell = head});
    }
    game->longest = SDL_max(game->longest, game->length);

    if (hit >= 0) {
        game->length = hit + 1;
        game->previous_tail = game->snake[game->length - 1];
        push_event(game, (struct game_event){.kind = EVENT_BITE, .cell = head});
    }

    if (game->bonus != BONUS_NONE && cell_equals(head, game->bonus_cell)) {
        take_bonus(game);
    }

    if (eats) {
        eat_food(game);
    }

    check_goal(game);
}

static int count_down(int value, int elapsed_ms)
{
    return SDL_max(value - elapsed_ms, 0);
}

static void update_timers(struct game *game, int elapsed_ms)
{
    const bool had_ghost = game->ghost_left_ms > 0;

    game->slow_left_ms = count_down(game->slow_left_ms, elapsed_ms);
    game->ghost_left_ms = count_down(game->ghost_left_ms, elapsed_ms);
    game->double_left_ms = count_down(game->double_left_ms, elapsed_ms);
    game->combo_left_ms = count_down(game->combo_left_ms, elapsed_ms);

    if (had_ghost && game->ghost_left_ms == 0) {
        const struct cell head = game->snake[0];

        if (is_blocked(game, head) || snake_index_at(game, head, 1, game->length) >= 0) {
            game->ghost_left_ms = 1;
        }
    }

    if (game->bonus != BONUS_NONE) {
        game->bonus_left_ms = count_down(game->bonus_left_ms, elapsed_ms);

        if (game->bonus_left_ms == 0) {
            game->bonus = BONUS_NONE;
        }
    }
}

void game_update(struct game *game, int elapsed_ms)
{
    if (game->status != GAME_RUNNING) {
        return;
    }

    if (game->rules.time_limit_ms > 0) {
        game->time_left_ms = count_down(game->time_left_ms, elapsed_ms);

        if (game->time_left_ms == 0) {
            finish(game, GAME_TIME_UP, EVENT_TIME_UP);
            return;
        }
    }

    game->played_ms += elapsed_ms;
    update_timers(game, elapsed_ms);
    hazards_update(game, elapsed_ms);
    game->step_elapsed_ms += elapsed_ms;

    while (game->status == GAME_RUNNING && game->step_elapsed_ms >= game_step_interval(game)) {
        game->step_elapsed_ms -= game_step_interval(game);
        step(game);
    }

    if (game->status != GAME_RUNNING) {
        game->step_elapsed_ms = game_step_interval(game);
    }
}

const char *bonus_name(enum bonus_kind bonus)
{
    static const char *const names[BONUS_COUNT] = {"", "Gold", "Slow", "Ghost", "Cut", "Double"};

    return names[bonus];
}
