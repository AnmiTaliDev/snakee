// SPDX-License-Identifier: GPL-3.0-only
#include "game.h"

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

bool game_has_bonuses(enum game_mode mode)
{
    return mode == MODE_WRAP || mode == MODE_MAZE || mode == MODE_SPRINT;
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

static bool pick_free_cell(struct game *game, struct cell *result)
{
    struct cell free_cells[FIELD_CELLS];
    int count = 0;

    for (int y = 0; y < FIELD_ROWS; y++) {
        for (int x = 0; x < FIELD_COLUMNS; x++) {
            const struct cell cell = {x, y};
            const bool has_food = cell_equals(cell, game->food);
            const bool has_bonus = game->bonus != BONUS_NONE && cell_equals(cell, game->bonus_cell);

            if (!game->level.walls[y][x] && !has_food && !has_bonus
                && snake_index_at(game, cell, 0, game->length) < 0) {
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

void game_start(struct game *game, enum game_mode mode, enum map_id map, enum game_speed speed, Uint64 seed)
{
    SDL_zerop(game);
    game->mode = mode;
    game->speed = speed;
    game->random_state = seed;
    game->direction = DIRECTION_RIGHT;
    game->length = START_LENGTH;
    game->longest = START_LENGTH;

    for (int i = 0; i < START_LENGTH; i++) {
        game->snake[i] = (struct cell){START_COLUMN - i, START_ROW};
    }

    game->previous_tail = game->snake[START_LENGTH - 1];

    if (mode == MODE_MAZE) {
        level_build(&game->level, map, &game->random_state);
    }

    if (mode == MODE_SPRINT) {
        game->time_left_ms = SPRINT_DURATION_MS;
    }

    game->food = (struct cell){-1, -1};

    struct cell food;

    if (pick_free_cell(game, &food)) {
        game->food = food;
    }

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

    if (game->mode != MODE_ZEN) {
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
    return game->mode == MODE_WRAP || game->mode == MODE_ZEN || game->mode == MODE_SPRINT || game->ghost_left_ms > 0;
}

static void move_snake(struct game *game, struct cell head, bool grow)
{
    game->previous_tail = game->snake[game->length - 1];

    if (grow && game->length < FIELD_CELLS) {
        game->length++;
        game->previous_tail = game->snake[game->length - 2];
    }

    SDL_memmove(&game->snake[1], &game->snake[0], sizeof(game->snake[0]) * (size_t)(game->length - 1));
    game->snake[0] = head;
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

    if (game->mode != MODE_ZEN) {
        game->combo = game->combo_left_ms > 0 ? SDL_min(game->combo + 1, COMBO_MAX) : 1;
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

    if (game_has_bonuses(game->mode) && game->bonus == BONUS_NONE && game->foods_since_bonus >= FOODS_PER_BONUS) {
        spawn_bonus(game);
    }

    struct cell food;

    if (pick_free_cell(game, &food)) {
        game->food = food;
    } else {
        game->food = (struct cell){-1, -1};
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

    const bool ghost = game->ghost_left_ms > 0;

    if (!ghost && game->level.walls[head.y][head.x]) {
        finish(game, GAME_DIED, EVENT_DIE);
        return;
    }

    const bool eats = cell_equals(head, game->food);
    const int solid_length = eats ? game->length : game->length - 1;
    const int hit = ghost ? -1 : snake_index_at(game, head, 0, solid_length);

    if (hit >= 0 && game->mode != MODE_ZEN) {
        finish(game, GAME_DIED, EVENT_DIE);
        return;
    }

    move_snake(game, head, eats);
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

        if (game->level.walls[head.y][head.x] || snake_index_at(game, head, 1, game->length) >= 0) {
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

    if (game->mode == MODE_SPRINT) {
        game->time_left_ms = count_down(game->time_left_ms, elapsed_ms);

        if (game->time_left_ms == 0) {
            finish(game, GAME_TIME_UP, EVENT_TIME_UP);
            return;
        }
    }

    game->played_ms += elapsed_ms;
    update_timers(game, elapsed_ms);
    game->step_elapsed_ms += elapsed_ms;

    while (game->status == GAME_RUNNING && game->step_elapsed_ms >= game_step_interval(game)) {
        game->step_elapsed_ms -= game_step_interval(game);
        step(game);
    }

    if (game->status != GAME_RUNNING) {
        game->step_elapsed_ms = game_step_interval(game);
    }
}

const char *game_mode_name(enum game_mode mode)
{
    static const char *const names[MODE_COUNT] = {"Classic", "No walls", "Maze", "Zen", "Sprint"};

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
    };

    return descriptions[mode];
}

const char *game_speed_name(enum game_speed speed)
{
    static const char *const names[SPEED_COUNT] = {"Chill", "Normal", "Fast"};

    return names[speed];
}

const char *bonus_name(enum bonus_kind bonus)
{
    static const char *const names[BONUS_COUNT] = {"", "Gold", "Slow", "Ghost", "Cut", "Double"};

    return names[bonus];
}
