// SPDX-License-Identifier: GPL-3.0-only
#include "ui_progress.h"

#include "config.h"
#include "ui_widgets.h"

static constexpr int CENTER_X = SCREEN_WIDTH / 2;
static constexpr int TITLE_Y = 14;
static constexpr int NAME_X = 60;
static constexpr int FIRST_COLUMN_X = 280;
static constexpr int COLUMN_SPACING = 70;
static constexpr int STAT_LEFT_X = 110;
static constexpr int STAT_RIGHT_X = 370;
static constexpr int TABLE_Y = 46;
static constexpr int RECORD_ROW_HEIGHT = 13;
static constexpr int STAT_ROW_HEIGHT = 16;

static void draw_record_row(struct app *app, int y, const char *name, enum game_mode mode, enum map_id map)
{
    const struct theme *theme = ui_theme(app);

    ui_label(app, name, NAME_X, y, 1, ALIGN_LEFT, theme->text);

    for (int speed = 0; speed < SPEED_COUNT; speed++) {
        const int record = *profile_record(&app->profile, mode, map, (enum game_speed)speed);
        char string[16] = "-";

        if (record > 0) {
            SDL_snprintf(string, sizeof(string), "%d", record);
        }

        ui_label(app, string, FIRST_COLUMN_X + speed * COLUMN_SPACING, y, 1, ALIGN_RIGHT,
                 record > 0 ? theme->accent : theme->text_dim);
    }
}

static void draw_records(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    int y = TABLE_Y;

    ui_label(app, "Mode", NAME_X, y, 1, ALIGN_LEFT, theme->text_dim);

    for (int speed = 0; speed < SPEED_COUNT; speed++) {
        ui_label(app, game_speed_name((enum game_speed)speed), FIRST_COLUMN_X + speed * COLUMN_SPACING, y, 1,
                 ALIGN_RIGHT, theme->text_dim);
    }

    y += RECORD_ROW_HEIGHT + 3;

    for (int mode = 0; mode < MODE_COUNT; mode++) {
        if (mode == MODE_MAZE || mode == MODE_CAMPAIGN) {
            continue;
        }

        draw_record_row(app, y, game_mode_name((enum game_mode)mode), (enum game_mode)mode, MAP_PILLARS);
        y += RECORD_ROW_HEIGHT;
    }

    for (int map = 0; map < MAP_COUNT; map++) {
        char name[32];

        SDL_snprintf(name, sizeof(name), "Maze: %s", level_name((enum map_id)map));
        draw_record_row(app, y, name, MODE_MAZE, (enum map_id)map);
        y += RECORD_ROW_HEIGHT;
    }
}

static void draw_stat(struct app *app, int row, const char *name, const char *value)
{
    const struct theme *theme = ui_theme(app);
    const int y = TABLE_Y + 8 + row * STAT_ROW_HEIGHT;

    ui_label(app, name, STAT_LEFT_X, y, 1, ALIGN_LEFT, theme->text);
    ui_label(app, value, STAT_RIGHT_X, y, 1, ALIGN_RIGHT, theme->accent);
}

static void draw_number(struct app *app, int row, const char *name, Uint64 value)
{
    char string[32];

    SDL_snprintf(string, sizeof(string), "%" SDL_PRIu64, value);
    draw_stat(app, row, name, string);
}

static void draw_statistics(struct app *app)
{
    const struct stats *stats = &app->profile.stats;
    const Uint64 seconds = stats->play_time_ms / 1000;
    const int favorite = stats_favorite_mode(stats);
    char time[32];

    SDL_snprintf(time, sizeof(time), "%dh %02dm %02ds", (int)(seconds / 3600), (int)(seconds / 60 % 60),
                 (int)(seconds % 60));
    draw_number(app, 0, "Runs played", stats_total_runs(stats));
    draw_stat(app, 1, "Time played", time);
    draw_number(app, 2, "Food eaten", stats->foods);
    draw_number(app, 3, "Bonuses taken", stats->bonuses);
    draw_number(app, 4, "Portals used", stats->portals);
    draw_number(app, 5, "Runaway food caught", stats->runners);
    draw_number(app, 6, "Total score", stats->total_score);
    draw_number(app, 7, "Longest snake", stats->longest);
    draw_number(app, 8, "Best combo", stats->best_combo);
    draw_stat(app, 9, "Favorite mode", favorite < 0 ? "-" : game_mode_name((enum game_mode)favorite));
}

void ui_progress(struct app *app)
{
    const struct theme *theme = ui_theme(app);

    if (app->page == PAGE_RECORDS) {
        ui_label(app, "RECORDS", CENTER_X, TITLE_Y, 3, ALIGN_CENTER, theme->text);
        draw_records(app);
    } else {
        ui_label(app, "STATISTICS", CENTER_X, TITLE_Y, 3, ALIGN_CENTER, theme->text);
        draw_statistics(app);
    }

    ui_menu(app);
}
