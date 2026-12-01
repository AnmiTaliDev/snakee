// SPDX-License-Identifier: GPL-3.0-only
#include "ui_progress.h"

#include "config.h"
#include "draw.h"
#include "ui_widgets.h"

struct table {
    int title_y;
    int top;
    int name_x;
    int first_column_x;
    int column_spacing;
    int record_row_height;
    int stat_left_x;
    int stat_right_x;
    int stat_row_height;
};

static const struct table LANDSCAPE_TABLE = {14, 46, 60, 280, 70, 13, 110, 370, 16};
static const struct table PORTRAIT_TABLE = {30, 90, 8, 160, 51, 20, 24, 246, 26};

static const struct table *table_for(const struct app *app)
{
    return app->layout.portrait ? &PORTRAIT_TABLE : &LANDSCAPE_TABLE;
}

static void draw_record_row(struct app *app, int y, const char *name, enum game_mode mode, enum map_id map)
{
    const struct theme *theme = ui_theme(app);
    const struct table *table = table_for(app);

    ui_label(app, name, table->name_x, y, 1, ALIGN_LEFT, theme->text);

    for (int speed = 0; speed < SPEED_COUNT; speed++) {
        const int record = *profile_record(&app->profile, mode, map, (enum game_speed)speed);
        char string[16] = "-";

        if (record > 0) {
            SDL_snprintf(string, sizeof(string), "%d", record);
        }

        ui_label(app, string, table->first_column_x + speed * table->column_spacing, y, 1, ALIGN_RIGHT,
                 record > 0 ? theme->accent : theme->text_dim);
    }
}

static void draw_records(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const struct table *table = table_for(app);
    int y = table->top;

    ui_label(app, "Mode", table->name_x, y, 1, ALIGN_LEFT, theme->text_dim);

    for (int speed = 0; speed < SPEED_COUNT; speed++) {
        ui_label(app, game_speed_name((enum game_speed)speed),
                 table->first_column_x + speed * table->column_spacing, y, 1, ALIGN_RIGHT, theme->text_dim);
    }

    y += table->record_row_height + 3;

    for (int mode = 0; mode < MODE_COUNT; mode++) {
        if (mode == MODE_MAZE || mode == MODE_CAMPAIGN) {
            continue;
        }

        draw_record_row(app, y, game_mode_name((enum game_mode)mode), (enum game_mode)mode, MAP_PILLARS);
        y += table->record_row_height;
    }

    for (int map = 0; map < MAP_COUNT; map++) {
        char name[32];

        SDL_snprintf(name, sizeof(name), "Maze: %s", level_name((enum map_id)map));
        draw_record_row(app, y, name, MODE_MAZE, (enum map_id)map);
        y += table->record_row_height;
    }
}

static void draw_stat(struct app *app, int row, const char *name, const char *value)
{
    const struct theme *theme = ui_theme(app);
    const struct table *table = table_for(app);
    const int y = table->top + 8 + row * table->stat_row_height;

    ui_label(app, name, table->stat_left_x, y, 1, ALIGN_LEFT, theme->text);
    ui_label(app, value, table->stat_right_x, y, 1, ALIGN_RIGHT, theme->accent);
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

static void draw_missions(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const struct goals *goals = &app->profile.goals;
    const bool portrait = app->layout.portrait;
    const int center = app->layout.width / 2;
    const int panel_width = portrait ? 250 : 320;
    const int panel_height = portrait ? 40 : 24;
    const int spacing = portrait ? 56 : 34;
    const int top = portrait ? 100 : 56;
    const int summary_y = portrait ? 290 : 168;
    char string[96];

    for (int slot = 0; slot < MISSION_SLOTS; slot++) {
        const int y = top + slot * spacing;

        draw_panel(app->renderer, (SDL_Rect){center - panel_width / 2, y, panel_width, panel_height}, theme->panel,
                   theme->border, theme->shadow);
        mission_text(goals->missions[slot], string, sizeof(string));
        ui_paragraph(app, string, center, y + (portrait ? 9 : 7), panel_width - 12, ALIGN_CENTER, theme->text);
    }

    SDL_snprintf(string, sizeof(string), "Missions completed: %d", goals->missions_completed);
    ui_label(app, string, center, summary_y, 1, ALIGN_CENTER, theme->text_dim);
    SDL_snprintf(string, sizeof(string), "Stars: %d", goals_stars(goals));
    ui_label(app, string, center, summary_y + 16, 1, ALIGN_CENTER, theme->accent);
    ui_paragraph(app, "Each mission and achievement gives a star.", center, summary_y + 36, app->layout.width - 20,
                 ALIGN_CENTER, theme->text_dim);
}

static void draw_achievements(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const bool portrait = app->layout.portrait;
    const int marker_x = portrait ? 8 : 47;
    const int name_x = marker_x + 13;
    const int description_x = portrait ? name_x : 176;
    const int description_offset = portrait ? 11 : 0;

    for (int achievement = 0; achievement < ACHIEVEMENT_COUNT; achievement++) {
        const bool done = goals_has_achievement(&app->profile.goals, achievement);
        const int y = portrait ? 66 + achievement * 24 : 46 + achievement * 12;

        draw_frame(app->renderer, marker_x, y + 2, 5, 5, 1, done ? theme->accent : theme->text_dim);

        if (done) {
            draw_rect(app->renderer, marker_x + 1, y + 3, 3, 3, theme->accent);
        }

        ui_label(app, achievement_name(achievement), name_x, y, 1, ALIGN_LEFT, done ? theme->accent : theme->text);
        ui_label(app, achievement_description(achievement), description_x, y + description_offset, 1, ALIGN_LEFT,
                 done ? theme->text : theme->text_dim);
    }
}

void ui_progress(struct app *app)
{
    const struct theme *theme = ui_theme(app);

    static const char *const titles[PAGE_COUNT] = {"RECORDS", "STATISTICS", "MISSIONS", "ACHIEVEMENTS"};

    ui_label(app, titles[app->page], app->layout.width / 2, table_for(app)->title_y, 3, ALIGN_CENTER, theme->text);

    switch (app->page) {
    case PAGE_RECORDS:
        draw_records(app);
        break;
    case PAGE_STATISTICS:
        draw_statistics(app);
        break;
    case PAGE_MISSIONS:
        draw_missions(app);
        break;
    default:
        draw_achievements(app);
        break;
    }

    ui_menu(app);
}
