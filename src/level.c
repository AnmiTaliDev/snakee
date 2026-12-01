// SPDX-License-Identifier: GPL-3.0-only
#include "level.h"

struct block {
    int x;
    int y;
    int width;
    int height;
};

static const struct block PILLARS[] = {
    {5, 4, 2, 2}, {12, 4, 2, 2}, {18, 4, 2, 2}, {25, 4, 2, 2},
    {5, 14, 2, 2}, {12, 14, 2, 2}, {18, 14, 2, 2}, {25, 14, 2, 2},
};

static const struct block CROSS[] = {
    {15, 3, 2, 5}, {15, 12, 2, 5}, {4, 6, 7, 1},
    {21, 6, 7, 1}, {4, 13, 7, 1}, {21, 13, 7, 1},
};

static const struct block ROOMS[] = {
    {10, 0, 1, 7}, {10, 13, 1, 7}, {21, 0, 1, 7},
    {21, 13, 1, 7}, {14, 4, 4, 1}, {14, 15, 4, 1},
};

static const struct block LANES[] = {
    {3, 3, 11, 1}, {18, 3, 11, 1}, {10, 7, 12, 1},
    {10, 13, 12, 1}, {3, 16, 11, 1}, {18, 16, 11, 1},
};

static constexpr int RANDOM_SEGMENTS = 12;
static constexpr int RANDOM_SEGMENT_MIN = 2;
static constexpr int RANDOM_SEGMENT_MAX = 6;

void level_clear(struct level *level)
{
    SDL_zerop(level);
}

static void place_blocks(struct level *level, const struct block *blocks, int count)
{
    for (int i = 0; i < count; i++) {
        for (int y = blocks[i].y; y < blocks[i].y + blocks[i].height; y++) {
            for (int x = blocks[i].x; x < blocks[i].x + blocks[i].width; x++) {
                level->walls[y][x] = true;
            }
        }
    }
}

static bool is_start_zone(int x, int y)
{
    return y >= START_ROW - 2 && y <= START_ROW + 2 && x >= 2 && x <= START_COLUMN + 10;
}

static void place_random_segment(struct level *level, Uint64 *random_state)
{
    const int length = RANDOM_SEGMENT_MIN + SDL_rand_r(random_state, RANDOM_SEGMENT_MAX - RANDOM_SEGMENT_MIN + 1);
    const bool horizontal = SDL_rand_r(random_state, 2) == 0;
    const int start_x = 1 + SDL_rand_r(random_state, FIELD_COLUMNS - 2);
    const int start_y = 1 + SDL_rand_r(random_state, FIELD_ROWS - 2);

    for (int i = 0; i < length; i++) {
        const int x = start_x + (horizontal ? i : 0);
        const int y = start_y + (horizontal ? 0 : i);

        if (x < FIELD_COLUMNS - 1 && y < FIELD_ROWS - 1 && !is_start_zone(x, y)) {
            level->walls[y][x] = true;
        }
    }
}

static bool is_free(const struct level *level, int x, int y)
{
    return x >= 0 && x < FIELD_COLUMNS && y >= 0 && y < FIELD_ROWS && !level->walls[y][x];
}

bool level_is_playable(const struct level *level)
{
    static const int offsets[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    bool visited[FIELD_ROWS][FIELD_COLUMNS] = {};
    int stack[FIELD_CELLS];
    int stack_size = 0;
    int free_count = 0;
    int visited_count = 0;

    for (int y = 0; y < FIELD_ROWS; y++) {
        for (int x = 0; x < FIELD_COLUMNS; x++) {
            if (!is_free(level, x, y)) {
                continue;
            }

            int neighbors = 0;

            for (int i = 0; i < 4; i++) {
                neighbors += is_free(level, x + offsets[i][0], y + offsets[i][1]) ? 1 : 0;
            }

            if (neighbors < 2) {
                return false;
            }

            if (free_count == 0) {
                visited[y][x] = true;
                stack[stack_size++] = y * FIELD_COLUMNS + x;
            }

            free_count++;
        }
    }

    while (stack_size > 0) {
        const int index = stack[--stack_size];

        visited_count++;

        for (int i = 0; i < 4; i++) {
            const int x = index % FIELD_COLUMNS + offsets[i][0];
            const int y = index / FIELD_COLUMNS + offsets[i][1];

            if (is_free(level, x, y) && !visited[y][x]) {
                visited[y][x] = true;
                stack[stack_size++] = y * FIELD_COLUMNS + x;
            }
        }
    }

    return visited_count == free_count;
}

static void build_random(struct level *level, Uint64 *random_state)
{
    do {
        level_clear(level);

        for (int i = 0; i < RANDOM_SEGMENTS; i++) {
            place_random_segment(level, random_state);
        }
    } while (!level_is_playable(level));
}

void level_build(struct level *level, enum map_id map, Uint64 *random_state)
{
    level_clear(level);

    switch (map) {
    case MAP_PILLARS:
        place_blocks(level, PILLARS, SDL_arraysize(PILLARS));
        break;
    case MAP_CROSS:
        place_blocks(level, CROSS, SDL_arraysize(CROSS));
        break;
    case MAP_ROOMS:
        place_blocks(level, ROOMS, SDL_arraysize(ROOMS));
        break;
    case MAP_LANES:
        place_blocks(level, LANES, SDL_arraysize(LANES));
        break;
    case MAP_RANDOM:
        build_random(level, random_state);
        break;
    case MAP_COUNT:
        break;
    }
}

const char *level_name(enum map_id map)
{
    static const char *const names[MAP_COUNT] = {"Pillars", "Cross", "Rooms", "Lanes", "Random"};

    return names[map];
}
