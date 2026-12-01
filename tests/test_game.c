// SPDX-License-Identifier: GPL-3.0-only
#include <stdio.h>

#include <SDL3/SDL.h>

#include "campaign.h"
#include "game.h"
#include "goals.h"
#include "keys.h"
#include "theme.h"
#include "hazards.h"
#include "level.h"
#include "progress.h"
#include "storage.h"

static int failures;

#define CHECK(condition)                                                \
    do {                                                                \
        if (!(condition)) {                                             \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            failures++;                                                 \
        }                                                               \
    } while (false)

static struct game game;

static void start(enum game_mode mode)
{
    const struct game_setup setup = setup_free(mode, MAP_PILLARS, SPEED_NORMAL, 1);

    game_start(&game, &setup);
    game.food = (struct cell){0, 0};
}

static void advance(int steps)
{
    for (int i = 0; i < steps; i++) {
        game_update(&game, game_step_interval(&game) - game.step_elapsed_ms);
    }
}

static void first_step(void)
{
    game_update(&game, 0);
}

static void place_loop(void)
{
    const struct cell body[] = {{5, 5}, {5, 6}, {6, 6}, {6, 5}};

    SDL_memcpy(game.snake, body, sizeof(body));
    game.length = 4;
    game.direction = DIRECTION_UP;
    game.turn_count = 0;
    game_turn(&game, DIRECTION_RIGHT);
}

static void test_turn_queue(void)
{
    start(MODE_CLASSIC);
    game_turn(&game, DIRECTION_LEFT);
    CHECK(game.turn_count == 0);
    game_turn(&game, DIRECTION_UP);
    game_turn(&game, DIRECTION_DOWN);
    game_turn(&game, DIRECTION_LEFT);
    CHECK(game.turn_count == 2);
    first_step();
    CHECK(cell_equals(game.snake[0], (struct cell){START_COLUMN, START_ROW - 1}));
    advance(1);
    CHECK(cell_equals(game.snake[0], (struct cell){START_COLUMN - 1, START_ROW - 1}));
}

static void test_edges(void)
{
    start(MODE_CLASSIC);
    first_step();
    advance(FIELD_COLUMNS);
    CHECK(game.status == GAME_DIED);
    CHECK(game.snake[0].x == FIELD_COLUMNS - 1);

    start(MODE_WRAP);
    first_step();
    advance(FIELD_COLUMNS - START_COLUMN - 1);
    CHECK(game.status == GAME_RUNNING);
    CHECK(game.snake[0].x == 0);
}

static void test_eating_and_combo(void)
{
    start(MODE_CLASSIC);
    game.food = (struct cell){START_COLUMN + 1, START_ROW};
    first_step();
    CHECK(game.length == START_LENGTH + 1);
    CHECK(game.score == FOOD_POINTS);
    game.food = (struct cell){START_COLUMN + 2, START_ROW};
    advance(1);
    CHECK(game.combo == 2);
    CHECK(game.score == FOOD_POINTS * 3);
}

static void test_self_collision(void)
{
    start(MODE_CLASSIC);
    place_loop();
    first_step();
    CHECK(game.status == GAME_RUNNING);

    start(MODE_CLASSIC);
    game.length = 5;
    game.direction = DIRECTION_LEFT;
    game.turn_count = 0;
    game_turn(&game, DIRECTION_DOWN);
    game.snake[0] = (struct cell){6, 5};
    game.snake[1] = (struct cell){7, 5};
    game.snake[2] = (struct cell){7, 6};
    game.snake[3] = (struct cell){6, 6};
    game.snake[4] = (struct cell){5, 6};
    first_step();
    CHECK(game.status == GAME_DIED);
}

static void test_zen_bite(void)
{
    start(MODE_ZEN);
    game.snake[0] = (struct cell){6, 5};
    game.snake[1] = (struct cell){7, 5};
    game.snake[2] = (struct cell){7, 6};
    game.snake[3] = (struct cell){6, 6};
    game.snake[4] = (struct cell){5, 6};
    game.length = 5;
    game.direction = DIRECTION_LEFT;
    game_turn(&game, DIRECTION_DOWN);
    first_step();
    CHECK(game.status == GAME_RUNNING);
    CHECK(game.length == 4);
}

static void test_ghost(void)
{
    start(MODE_CLASSIC);
    game.ghost_left_ms = 100000;
    first_step();
    advance(FIELD_COLUMNS);
    CHECK(game.status == GAME_RUNNING);

    start(MODE_MAZE);
    game.snake[0] = (struct cell){5, 4};
    game.ghost_left_ms = 1;
    game.step_elapsed_ms = 0;
    game_update(&game, 10);
    CHECK(game.ghost_left_ms == 1);
}

static void test_cut_bonus(void)
{
    start(MODE_WRAP);
    game.bonus = BONUS_CUT;
    game.bonus_left_ms = 1000;
    game.bonus_cell = (struct cell){START_COLUMN + 1, START_ROW};
    first_step();
    CHECK(game.length == MINIMUM_LENGTH);
    CHECK(game.bonus == BONUS_NONE);
}

static void test_sprint(void)
{
    start(MODE_SPRINT);
    game_update(&game, SPRINT_DURATION_MS);
    CHECK(game.status == GAME_TIME_UP);
}

static void test_levels(void)
{
    struct level level;
    Uint64 random_state = 1;

    for (int map = 0; map < MAP_RANDOM; map++) {
        level_build(&level, (enum map_id)map, &random_state);
        CHECK(level_is_playable(&level));

        for (int x = START_COLUMN - START_LENGTH + 1; x <= START_COLUMN + 8; x++) {
            CHECK(!level.walls[START_ROW][x]);
        }
    }

    for (int i = 0; i < 500; i++) {
        level_build(&level, MAP_RANDOM, &random_state);
        CHECK(level_is_playable(&level));

        for (int x = START_COLUMN - START_LENGTH + 1; x <= START_COLUMN + 8; x++) {
            CHECK(!level.walls[START_ROW][x]);
        }
    }
}

static void test_long_runs(void)
{
    Uint64 random_state = 7;

    for (int run = 0; run < 300; run++) {
        const struct game_setup setup = run % 2 == 0
                                            ? setup_free((enum game_mode)(run / 2 % MODE_FREE_COUNT),
                                                         (enum map_id)(run % MAP_COUNT), SPEED_FAST, (Uint64)run + 1)
                                            : setup_daily(20260101 + run);

        game_start(&game, &setup);

        for (int tick = 0; tick < 3000 && game.status == GAME_RUNNING; tick++) {
            game_turn(&game, (enum direction)SDL_rand_r(&random_state, 4));
            game_update(&game, 40);
            game.event_count = 0;
            CHECK(game.length >= MINIMUM_LENGTH && game.length <= FIELD_CELLS);
            CHECK(game.snake[0].x >= 0 && game.snake[0].x < FIELD_COLUMNS);
            CHECK(game.snake[0].y >= 0 && game.snake[0].y < FIELD_ROWS);
        }
    }
}

static void test_stats(void)
{
    struct stats stats = {};

    start(MODE_CLASSIC);
    game.food = (struct cell){START_COLUMN + 1, START_ROW};
    first_step();
    game_update(&game, 1000000);
    stats_add_run(&stats, &game);
    CHECK(stats.runs[MODE_CLASSIC] == 1);
    CHECK(stats.foods >= 1);
    CHECK(stats.longest >= START_LENGTH + 1);
    CHECK(stats_total_runs(&stats) == 1);
    CHECK(stats_favorite_mode(&stats) == MODE_CLASSIC);
}

static void test_daily(void)
{
    static struct game other;
    const struct game_setup setup = setup_daily(20261201);
    struct daily daily = {};

    game_start(&game, &setup);
    game_start(&other, &setup);
    CHECK(SDL_memcmp(&game.level, &other.level, sizeof(game.level)) == 0);
    CHECK(cell_equals(game.food, other.food));

    daily_submit(&daily, 20261201, 50);
    daily_submit(&daily, 20261201, 30);
    CHECK(daily_best(&daily, 20261201) == 50);
    CHECK(daily.days_played == 1);
    daily_submit(&daily, 20261202, 10);
    CHECK(daily_best(&daily, 20261202) == 10);
    CHECK(daily.days_played == 2);
}

static void test_portal(void)
{
    start(MODE_CLASSIC);
    game.portal_count = 1;
    game.portals[0][0] = (struct cell){START_COLUMN + 1, START_ROW};
    game.portals[0][1] = (struct cell){20, 4};
    first_step();
    CHECK(cell_equals(game.snake[0], (struct cell){21, 4}));
    CHECK(game.portals_used == 1);
}

static void test_movers(void)
{
    start(MODE_CLASSIC);
    game.mover_count = 1;
    game.movers[0] = (struct mover){{START_COLUMN + 1, START_ROW}, DIRECTION_DOWN};
    first_step();
    CHECK(game.status == GAME_DIED);

    start(MODE_CLASSIC);
    game.mover_count = 1;
    game.movers[0] = (struct mover){{FIELD_COLUMNS - 1, 2}, DIRECTION_RIGHT};
    hazards_update(&game, 10000);
    CHECK(game.movers[0].direction == DIRECTION_LEFT);
    CHECK(game.movers[0].cell.x == FIELD_COLUMNS - 1);
    hazards_update(&game, 10000);
    CHECK(game.movers[0].cell.x == FIELD_COLUMNS - 2);
}

static void test_runaway_food(void)
{
    start(MODE_CLASSIC);
    game.food = (struct cell){START_COLUMN + 3, START_ROW};
    game.food_flees = true;
    hazards_update(&game, 10000);
    CHECK(!cell_equals(game.food, (struct cell){START_COLUMN + 3, START_ROW}));
}

static void test_hazard_placement(void)
{
    for (int seed = 1; seed <= 300; seed++) {
        const struct game_setup setup = setup_free(MODE_CHAOS, MAP_PILLARS, SPEED_NORMAL, (Uint64)seed);

        game_start(&game, &setup);
        CHECK(game.portal_count == 2);
        CHECK(game.mover_count == 4);
        CHECK(!hazards_portal_at(&game, game.food));
        CHECK(!hazards_mover_at(&game, game.food));
    }
}

static void test_campaign(void)
{
    for (int level = 0; level < CAMPAIGN_LEVEL_COUNT; level++) {
        const struct game_setup setup = setup_campaign(level);

        game_start(&game, &setup);
        CHECK(setup.rules.goal != GOAL_NONE);
        CHECK(level_is_playable(&game.level));
        CHECK(game.portal_count == setup.rules.portal_pairs);
        CHECK(game.mover_count == setup.rules.mover_count);
    }

    const struct game_setup setup = setup_campaign(0);

    game_start(&game, &setup);
    game.foods_eaten = setup.rules.goal_target - 1;
    game.food = (struct cell){START_COLUMN + 1, START_ROW};
    first_step();
    CHECK(game.status == GAME_COMPLETED);
}

static void test_goals(void)
{
    struct goals goals;
    struct stats stats = {};
    struct daily daily = {};

    goals_reset(&goals);
    start(MODE_CLASSIC);
    CHECK(!goals_complete_mission(&goals, 0, &game));
    game.foods_eaten = mission_target(goals.missions[0]);

    const struct achievement_context context = {&stats, &daily, 0, &game};

    CHECK(goals_complete_mission(&goals, 0, &game));
    CHECK(goals.missions_completed == 1);
    CHECK(goals_unlock_achievement(&goals, 0, context));
    CHECK(!goals_unlock_achievement(&goals, 0, context));
    CHECK(goals_stars(&goals) == 2);

    for (int i = 0; i < 200; i++) {
        game.foods_eaten = game.score = game.longest = 100000;
        game.combo_fives = game.pure_foods = game.bonuses_taken = 100000;
        game.portals_used = game.runners_caught = 100000;
        game.played_ms = SDL_MAX_SINT32;
        CHECK(goals_complete_mission(&goals, i % MISSION_SLOTS, &game));
        CHECK(goals.missions[0].index != goals.missions[1].index);
        CHECK(goals.missions[1].index != goals.missions[2].index);
        CHECK(goals.missions[0].index != goals.missions[2].index);
        CHECK(goals_valid(&goals));
    }

    start(MODE_ZEN);
    game.foods_eaten = game.score = game.longest = 100000;
    CHECK(!goals_complete_mission(&goals, 0, &game));
    CHECK(!goals_unlock_achievement(&goals, 2, context));
}

static void test_combo_fives(void)
{
    start(MODE_CLASSIC);

    for (int i = 1; i <= 7; i++) {
        game.food = (struct cell){START_COLUMN + i, START_ROW};

        if (i == 1) {
            first_step();
        } else {
            advance(1);
        }
    }

    CHECK(game.combo == COMBO_MAX);
    CHECK(game.combo_fives == 1);
}

static void test_keys(void)
{
    struct key_bindings bindings;

    keys_reset(&bindings);
    CHECK(keys_valid(&bindings));
    CHECK(!keys_assign(&bindings, KEY_ACTION_UP, SDL_SCANCODE_ESCAPE));
    CHECK(keys_assign(&bindings, KEY_ACTION_UP, SDL_SCANCODE_S));
    CHECK(bindings.keys[KEY_ACTION_UP] == SDL_SCANCODE_S);
    CHECK(bindings.keys[KEY_ACTION_DOWN] == SDL_SCANCODE_W);
    CHECK(keys_valid(&bindings));
    bindings.keys[KEY_ACTION_LEFT] = bindings.keys[KEY_ACTION_RIGHT];
    CHECK(!keys_valid(&bindings));
}

static void test_storage(const char *path)
{
    struct profile saved;
    struct profile loaded;

    profile_reset(&saved);
    saved.settings.theme = 2;
    saved.settings.countdown = true;
    keys_assign(&saved.settings.bindings, KEY_ACTION_UP, SDL_SCANCODE_I);
    saved.settings.skin = SKIN_STRIPES;
    saved.goals.achievements = 5;
    saved.goals.missions_completed = 2;
    saved.settings.volume = 0;
    saved.settings.music = 9;
    saved.settings.rumble = false;
    saved.settings.mode = MODE_MAZE;
    saved.settings.map = MAP_LANES;
    *profile_record(&saved, MODE_MAZE, MAP_LANES, SPEED_FAST) = 420;
    saved.stats.play_time_ms = 5000000000ULL;
    saved.stats.runs[MODE_SPRINT] = 7;
    saved.campaign_completed = 5;
    saved.daily = (struct daily){20261201, 80, 3};
    CHECK(profile_save(&saved, path));
    CHECK(profile_save(&saved, path));
    profile_load(&loaded, path);
    CHECK(SDL_memcmp(&saved.records, &loaded.records, sizeof(saved.records)) == 0);
    CHECK(loaded.settings.theme == 2);
    CHECK(loaded.settings.countdown);
    CHECK(loaded.settings.bindings.keys[KEY_ACTION_UP] == SDL_SCANCODE_I);
    CHECK(loaded.settings.skin == SKIN_STRIPES);
    CHECK(SDL_memcmp(&saved.goals, &loaded.goals, sizeof(saved.goals)) == 0);
    CHECK(loaded.campaign_completed == 5);
    CHECK(loaded.daily.best == 80 && loaded.daily.days_played == 3);
    CHECK(SDL_memcmp(&saved.stats, &loaded.stats, sizeof(saved.stats)) == 0);
    CHECK(loaded.settings.volume == 0);
    CHECK(loaded.settings.music == 9);
    CHECK(!loaded.settings.rumble);
    CHECK(loaded.settings.map == MAP_LANES);

    const char *broken = "theme 99\nvolume -1\nrecord 9 9 9 9\nnonsense\n";

    CHECK(SDL_SaveFile(path, broken, SDL_strlen(broken)));
    profile_load(&loaded, path);
    CHECK(loaded.settings.theme == 0);
    CHECK(loaded.settings.volume == 6);
    const char *locked = "theme 6\nskin 4\n";

    CHECK(SDL_SaveFile(path, locked, SDL_strlen(locked)));
    profile_load(&loaded, path);
    CHECK(loaded.settings.theme == 0);
    CHECK(loaded.settings.skin == SKIN_PLAIN);
    SDL_RemovePath(path);
}

int main(void)
{
    test_turn_queue();
    test_edges();
    test_eating_and_combo();
    test_self_collision();
    test_zen_bite();
    test_ghost();
    test_cut_bonus();
    test_sprint();
    test_stats();
    test_daily();
    test_portal();
    test_movers();
    test_runaway_food();
    test_hazard_placement();
    test_campaign();
    test_goals();
    test_combo_fives();
    test_keys();
    test_levels();
    test_long_runs();
    test_storage("test_profile.txt");

    return failures == 0 ? 0 : 1;
}
