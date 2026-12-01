// SPDX-License-Identifier: GPL-3.0-only
#include "hazards.h"

static constexpr int PLACEMENT_ATTEMPTS = 500;
static constexpr int PORTAL_PAIR_DISTANCE = 8;
static constexpr int PORTAL_CLEARANCE = 2;
static constexpr int MOVER_CLEARANCE = 2;
static constexpr int MOVER_INTERVAL_MS = 420;
static constexpr int FLEE_RADIUS = 6;
static constexpr int FLEE_SLOWNESS_PERCENT = 250;

static int distance(struct cell first, struct cell second)
{
    return SDL_abs(first.x - second.x) + SDL_abs(first.y - second.y);
}

static bool near(struct cell first, struct cell second, int radius)
{
    return SDL_abs(first.x - second.x) <= radius && SDL_abs(first.y - second.y) <= radius;
}

bool hazards_portal_exit(const struct game *game, struct cell entry, struct cell *exit_portal)
{
    for (int pair = 0; pair < game->portal_count; pair++) {
        for (int end = 0; end < 2; end++) {
            if (cell_equals(game->portals[pair][end], entry)) {
                *exit_portal = game->portals[pair][1 - end];
                return true;
            }
        }
    }

    return false;
}

bool hazards_portal_at(const struct game *game, struct cell cell)
{
    struct cell exit_portal;

    return hazards_portal_exit(game, cell, &exit_portal);
}

bool hazards_mover_at(const struct game *game, struct cell cell)
{
    for (int i = 0; i < game->mover_count; i++) {
        if (cell_equals(game->movers[i].cell, cell)) {
            return true;
        }
    }

    return false;
}

static struct cell random_interior_cell(struct game *game)
{
    return (struct cell){
        2 + SDL_rand_r(&game->random_state, FIELD_COLUMNS - 4),
        2 + SDL_rand_r(&game->random_state, FIELD_ROWS - 4),
    };
}

static bool is_start_area(struct cell cell)
{
    return cell.y >= START_ROW - 2 && cell.y <= START_ROW + 2 && cell.x <= START_COLUMN + 10;
}

static bool open_surroundings(const struct game *game, struct cell cell)
{
    for (int y = cell.y - 1; y <= cell.y + 1; y++) {
        for (int x = cell.x - 1; x <= cell.x + 1; x++) {
            if (game->level.walls[y][x]) {
                return false;
            }
        }
    }

    return true;
}

static bool portal_fits(const struct game *game, struct cell cell)
{
    if (is_start_area(cell) || !open_surroundings(game, cell)) {
        return false;
    }

    for (int pair = 0; pair < game->portal_count; pair++) {
        if (near(cell, game->portals[pair][0], PORTAL_CLEARANCE)
            || near(cell, game->portals[pair][1], PORTAL_CLEARANCE)) {
            return false;
        }
    }

    return true;
}

static bool find_portal_cell(struct game *game, const struct cell *partner, struct cell *result)
{
    for (int attempt = 0; attempt < PLACEMENT_ATTEMPTS; attempt++) {
        const struct cell cell = random_interior_cell(game);

        if (portal_fits(game, cell) && (partner == nullptr || distance(cell, *partner) >= PORTAL_PAIR_DISTANCE)) {
            *result = cell;
            return true;
        }
    }

    return false;
}

static void place_portals(struct game *game)
{
    for (int pair = 0; pair < game->rules.portal_pairs; pair++) {
        struct cell first;
        struct cell second;

        if (find_portal_cell(game, nullptr, &first) && find_portal_cell(game, &first, &second)) {
            game->portals[pair][0] = first;
            game->portals[pair][1] = second;
            game->portal_count++;
        }
    }
}

static bool mover_fits(const struct game *game, struct cell cell)
{
    if (is_start_area(cell) || game->level.walls[cell.y][cell.x] || hazards_portal_at(game, cell)) {
        return false;
    }

    for (int i = 0; i < game->mover_count; i++) {
        if (near(cell, game->movers[i].cell, MOVER_CLEARANCE)) {
            return false;
        }
    }

    return true;
}

static void place_movers(struct game *game)
{
    for (int attempt = 0; attempt < PLACEMENT_ATTEMPTS && game->mover_count < game->rules.mover_count; attempt++) {
        const struct cell cell = random_interior_cell(game);

        if (mover_fits(game, cell)) {
            const enum direction direction = game->mover_count % 2 == 0 ? DIRECTION_RIGHT : DIRECTION_DOWN;

            game->movers[game->mover_count++] = (struct mover){cell, direction};
        }
    }
}

void hazards_place(struct game *game)
{
    place_portals(game);
    place_movers(game);
}

static struct cell neighbor(struct cell cell, enum direction direction)
{
    const struct cell offset = direction_offset(direction);

    return (struct cell){cell.x + offset.x, cell.y + offset.y};
}

static bool cell_ahead_of_head(const struct game *game, struct cell cell)
{
    struct cell ahead = neighbor(game->snake[0], game->direction);

    ahead.x = (ahead.x + FIELD_COLUMNS) % FIELD_COLUMNS;
    ahead.y = (ahead.y + FIELD_ROWS) % FIELD_ROWS;

    return cell_equals(ahead, cell);
}

static void move_movers(struct game *game)
{
    for (int i = 0; i < game->mover_count; i++) {
        struct mover *mover = &game->movers[i];
        const struct cell target = neighbor(mover->cell, mover->direction);

        if (game_cell_open(game, target) && !cell_ahead_of_head(game, target)) {
            mover->cell = target;
        } else {
            mover->direction = direction_opposite(mover->direction);
        }
    }
}

static void move_food(struct game *game)
{
    if (game->food.x < 0 || distance(game->food, game->snake[0]) > FLEE_RADIUS) {
        return;
    }

    struct cell best = game->food;

    for (int direction = DIRECTION_UP; direction <= DIRECTION_LEFT; direction++) {
        const struct cell target = neighbor(game->food, (enum direction)direction);

        if (game_cell_open(game, target) && distance(target, game->snake[0]) > distance(best, game->snake[0])) {
            best = target;
        }
    }

    game->food = best;
}

void hazards_update(struct game *game, int elapsed_ms)
{
    const int mover_interval = game->slow_left_ms > 0 ? MOVER_INTERVAL_MS * 3 / 2 : MOVER_INTERVAL_MS;
    const int flee_interval = game_step_interval(game) * FLEE_SLOWNESS_PERCENT / 100;

    game->mover_elapsed_ms += elapsed_ms;

    if (game->mover_elapsed_ms >= mover_interval) {
        game->mover_elapsed_ms = 0;
        move_movers(game);
    }

    if (!game->food_flees) {
        return;
    }

    game->flee_elapsed_ms += elapsed_ms;

    if (game->flee_elapsed_ms >= flee_interval) {
        game->flee_elapsed_ms = 0;
        move_food(game);
    }
}
