// SPDX-License-Identifier: GPL-3.0-only
#include "ui.h"

#include "campaign.h"
#include "config.h"
#include "draw.h"
#include "gamepad.h"
#include "render.h"
#include "theme.h"
#include "ui_campaign.h"
#include "ui_progress.h"
#include "ui_widgets.h"

static constexpr int HUD_Y = 6;
static constexpr int PORTRAIT_HUD_Y = 12;
static constexpr int PORTRAIT_HUD_SECOND_Y = 28;
static constexpr int BAR_HEIGHT = 2;
static constexpr int BADGE_WIDTH = 64;
static constexpr int BADGE_HEIGHT = 15;
static constexpr int SPRINT_WARNING_MS = 10000;
static constexpr int OVERLAY_ALPHA = 170;
static constexpr int TEXT_MARGIN = 10;

static int center_x(const struct app *app)
{
    return app->layout.width / 2;
}

static int pick_y(const struct app *app, int landscape, int portrait)
{
    return app->layout.portrait ? portrait : landscape;
}

static void centered_text(const struct app *app, const char *string, int y, SDL_Color color)
{
    ui_paragraph(app, string, center_x(app), y, app->layout.width - TEXT_MARGIN * 2, ALIGN_CENTER, color);
}

static void draw_title_snake(const struct app *app, int y)
{
    const struct theme *theme = ui_theme(app);

    for (int i = 0; i < 14; i++) {
        const int wave = (int)SDL_roundf(SDL_sinf((float)(app->time_ms % 6283) / 220.0f + (float)i * 0.6f) * 2.0f);
        const int x = center_x(app) - 56 + i * 8;

        draw_rect(app->renderer, x - 1, y + wave - 1, 10, 10, theme->outline);
        draw_rect(app->renderer, x, y + wave, 8, 8, i % 3 == 0 ? theme->snake_light : theme->snake);

        if (i == 13) {
            draw_rect(app->renderer, x + 4, y + wave + 1, 2, 2, theme->outline);
            draw_rect(app->renderer, x + 4, y + wave + 5, 2, 2, theme->outline);
        }
    }
}

static void draw_selection_info(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const struct settings *settings = &app->profile.settings;
    struct menu menu;
    char description[80];
    char best[48];

    app_build_menu(app, &menu);

    const enum menu_action action = menu.items[app->selected].action;

    if (action == ITEM_CAMPAIGN) {
        SDL_strlcpy(description, game_mode_description(MODE_CAMPAIGN), sizeof(description));
        SDL_snprintf(best, sizeof(best), "Completed %d of %d", app->profile.campaign_completed,
                     CAMPAIGN_LEVEL_COUNT);
    } else if (action == ITEM_DAILY) {
        const int today = app_today();
        const struct game_setup setup = setup_daily(today);

        SDL_snprintf(description, sizeof(description), "%s, %s%s%s%s", level_name(setup.rules.map),
                     setup.rules.wraps ? "open edges" : "walls",
                     setup.rules.portal_pairs > 0 ? ", portals" : "", setup.rules.mover_count > 0 ? ", patrols" : "",
                     setup.rules.flee_every > 0 ? ", runners" : "");
        SDL_snprintf(best, sizeof(best), "Today's best: %d", daily_best(&app->profile.daily, today));
    } else if (action == ITEM_PLAY || app->screen == SCREEN_SETUP) {
        SDL_strlcpy(description, game_mode_description(settings->mode), sizeof(description));
        SDL_snprintf(best, sizeof(best), "%s, %s. Best: %d", game_mode_name(settings->mode),
                     game_speed_name(settings->speed),
                     *profile_record(&app->profile, settings->mode, settings->map, settings->speed));
    } else {
        return;
    }

    centered_text(app, description, pick_y(app, 220, 394), theme->text);
    centered_text(app, best, pick_y(app, 236, 426), theme->accent);
}

static void draw_choose_hint(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    char hint[64];

    if (app->using_gamepad) {
        SDL_snprintf(hint, sizeof(hint), "D-pad or stick: choose.  %s: confirm.",
                     gamepad_button_name(app, SDL_GAMEPAD_BUTTON_SOUTH));
    } else if (app->layout.touch) {
        SDL_strlcpy(hint, "Tap to choose.", sizeof(hint));
    } else {
        SDL_strlcpy(hint, "Arrows or mouse: choose.  Enter: confirm.", sizeof(hint));
    }

    centered_text(app, hint, pick_y(app, 255, 454), theme->text_dim);
}

static void draw_main_screen(struct app *app)
{
    const struct theme *theme = ui_theme(app);

    ui_label(app, "SNAKEE", center_x(app), pick_y(app, 12, 26), 4, ALIGN_CENTER, theme->snake_light);
    draw_title_snake(app, pick_y(app, 52, 70));
    ui_menu(app);
    draw_selection_info(app);
    draw_choose_hint(app);
}

static void draw_list_screen(struct app *app, const char *title)
{
    ui_label(app, title, center_x(app), pick_y(app, 18, 30), 3, ALIGN_CENTER, ui_theme(app)->text);
    ui_menu(app);
    draw_selection_info(app);
    draw_choose_hint(app);
}

static void draw_next_unlock(struct app *app, int y)
{
    const int stars = goals_stars(&app->profile.goals);
    const char *name = nullptr;
    const char *kind = "";
    int needed = SDL_MAX_SINT32;
    char string[64];

    for (int theme = 0; theme < THEME_COUNT; theme++) {
        if (theme_stars(theme) > stars && theme_stars(theme) < needed) {
            needed = theme_stars(theme);
            name = theme_get(theme)->name;
            kind = "theme";
        }
    }

    for (int skin = 0; skin < SKIN_COUNT; skin++) {
        if (skin_stars(skin) > stars && skin_stars(skin) < needed) {
            needed = skin_stars(skin);
            name = skin_name(skin);
            kind = "skin";
        }
    }

    if (name == nullptr) {
        SDL_snprintf(string, sizeof(string), "Stars %d. Everything is unlocked.", stars);
    } else {
        SDL_snprintf(string, sizeof(string), "Stars %d/%d for %s %s", stars, needed, name, kind);
    }

    centered_text(app, string, y, ui_theme(app)->accent);
}

static void draw_settings_screen(struct app *app)
{
    const struct theme *theme = ui_theme(app);

    ui_label(app, "SETTINGS", center_x(app), pick_y(app, 18, 30), 3, ALIGN_CENTER, theme->text);
    ui_menu(app);
    char hint[64];

    if (app->using_gamepad) {
        SDL_snprintf(hint, sizeof(hint), "%s: back", gamepad_button_name(app, SDL_GAMEPAD_BUTTON_EAST));
    } else {
        SDL_strlcpy(hint, app->layout.touch ? "" : "F11: fullscreen at any time", sizeof(hint));
    }

    draw_next_unlock(app, pick_y(app, 224, 414));
    centered_text(app, hint, pick_y(app, 244, 448), theme->text_dim);
}

static void draw_controls_help(const struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const SDL_Scancode *keys = app->profile.settings.bindings.keys;
    char lines[4][64] = {"", "", "", "Eat quickly to build a combo up to x5"};

    SDL_snprintf(lines[0], sizeof(lines[0]), "Arrows or %s %s %s %s: turn",
                 SDL_GetScancodeName(keys[KEY_ACTION_UP]), SDL_GetScancodeName(keys[KEY_ACTION_LEFT]),
                 SDL_GetScancodeName(keys[KEY_ACTION_DOWN]), SDL_GetScancodeName(keys[KEY_ACTION_RIGHT]));
    SDL_snprintf(lines[1], sizeof(lines[1]), "Space or %s: pause", SDL_GetScancodeName(keys[KEY_ACTION_PAUSE]));
    SDL_snprintf(lines[2], sizeof(lines[2]), "%s: restart    Esc: back",
                 SDL_GetScancodeName(keys[KEY_ACTION_RESTART]));

    if (app->using_gamepad) {
        SDL_strlcpy(lines[0], "D-pad / left stick: turn", sizeof(lines[0]));
        SDL_strlcpy(lines[1], "Start: pause", sizeof(lines[1]));
        SDL_snprintf(lines[2], sizeof(lines[2]), "%s: restart    %s: back",
                     gamepad_button_name(app, SDL_GAMEPAD_BUTTON_NORTH),
                     gamepad_button_name(app, SDL_GAMEPAD_BUTTON_EAST));
    } else if (app->layout.touch) {
        SDL_strlcpy(lines[0], "Swipe anywhere to turn", sizeof(lines[0]));
        SDL_strlcpy(lines[1], "Keep your finger down to turn again", sizeof(lines[1]));
        SDL_strlcpy(lines[2], "Pause button or Back: pause", sizeof(lines[2]));
    }

    for (int i = 0; i < (int)SDL_arraysize(lines); i++) {
        centered_text(app, lines[i], pick_y(app, 70 + i * 28, 110 + i * 56), theme->text);
    }
}

static int help_icon_x(const struct app *app)
{
    return app->layout.portrait ? 16 : 120;
}

static int help_row_y(const struct app *app, int row)
{
    return app->layout.portrait ? 100 + row * 48 : 64 + row * 28;
}

static void draw_help_row(const struct app *app, int row, const char *string)
{
    const int x = help_icon_x(app) + 20;

    ui_paragraph(app, string, x, help_row_y(app, row), app->layout.width - x - TEXT_MARGIN, ALIGN_LEFT,
                 ui_theme(app)->text);
}

static void draw_bonus_help(struct app *app)
{
    static const char *const descriptions[BONUS_COUNT] = {
        "",
        "Gold: extra points",
        "Slow: slower snake",
        "Ghost: pass through blocks and tail",
        "Cut: shorter snake",
        "Double: double points",
    };

    for (int bonus = BONUS_GOLD; bonus < BONUS_COUNT; bonus++) {
        const int row = bonus - BONUS_GOLD;

        render_bonus_icon(app->renderer, ui_theme(app), (enum bonus_kind)bonus, help_icon_x(app),
                          help_row_y(app, row) - 1);
        draw_help_row(app, row, descriptions[bonus]);
    }
}

static void draw_arena_help(struct app *app)
{
    const struct theme *theme = ui_theme(app);

    render_portal_icon(app->renderer, 0, help_icon_x(app) - 1, help_row_y(app, 0) - 2, app->time_ms);
    draw_help_row(app, 0, "Portal: leads to its twin");
    render_mover_icon(app->renderer, theme, help_icon_x(app), help_row_y(app, 1) - 1);
    draw_help_row(app, 1, "Patrol: moving block, deadly");
    render_runner_icon(app->renderer, theme, help_icon_x(app), help_row_y(app, 2) - 1);
    draw_help_row(app, 2, "Runaway food: double points");
}

static void draw_help_screen(struct app *app)
{
    ui_label(app, "HOW TO PLAY", center_x(app), pick_y(app, 14, 30), 3, ALIGN_CENTER, ui_theme(app)->text);

    if (app->page == HELP_CONTROLS) {
        draw_controls_help(app);
    } else if (app->page == HELP_BONUSES) {
        draw_bonus_help(app);
    } else {
        draw_arena_help(app);
    }

    ui_menu(app);
}

static void draw_bar(const struct app *app, int x, int y, int width, int value, int maximum, SDL_Color color)
{
    draw_rect(app->renderer, x, y, width * value / maximum, BAR_HEIGHT, color);
}

static void draw_hud_center(struct app *app, int y)
{
    const struct theme *theme = ui_theme(app);
    const struct game *game = &app->game;
    const int seconds = (game->time_left_ms + 999) / 1000;
    char time[16] = "";
    char string[48];

    if (game->rules.time_limit_ms > 0) {
        SDL_snprintf(time, sizeof(time), "%d:%02d", seconds / 60, seconds % 60);
    }

    if (game->mode == MODE_CAMPAIGN) {
        SDL_snprintf(string, sizeof(string), "Goal %d/%d  %s",
                     SDL_min(game_goal_value(game), game->rules.goal_target), game->rules.goal_target, time);
    } else if (game->rules.time_limit_ms > 0) {
        SDL_strlcpy(string, time, sizeof(string));
    } else {
        SDL_strlcpy(string, game_mode_name(game->mode), sizeof(string));
    }

    const bool urgent = game->rules.time_limit_ms > 0 && game->time_left_ms <= SPRINT_WARNING_MS;

    ui_label(app, string, center_x(app), y, 1, ALIGN_CENTER, urgent ? theme->accent : theme->text);
}

static void draw_hud(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const struct game *game = &app->game;
    const SDL_Rect field = app->layout.field;
    const int top_y = pick_y(app, HUD_Y, PORTRAIT_HUD_Y);
    const int second_y = pick_y(app, HUD_Y, PORTRAIT_HUD_SECOND_Y);
    const int combo_x = field.x + (app->layout.portrait ? 0 : 100);
    char string[48];

    SDL_snprintf(string, sizeof(string), "Score %d", game->score);
    ui_label(app, string, field.x, top_y, 1, ALIGN_LEFT, theme->text);

    if (game->combo > 1 && game->combo_left_ms > 0) {
        SDL_snprintf(string, sizeof(string), "x%d", game->combo);
        ui_label(app, string, combo_x, second_y, 1, ALIGN_LEFT, theme->accent);
        draw_bar(app, combo_x, second_y + 11, 24, game->combo_left_ms, COMBO_WINDOW_MS, theme->accent);
    }

    draw_hud_center(app, second_y);

    if (game->mode == MODE_CAMPAIGN) {
        SDL_snprintf(string, sizeof(string), "Level %d", app->campaign_level + 1);
    } else {
        SDL_snprintf(string, sizeof(string), "Best %d", SDL_max(app->record_at_start, game->score));
    }

    ui_label(app, string, field.x + field.w, top_y, 1, ALIGN_RIGHT, theme->text_dim);
}

static void draw_effect_badges(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const struct {
        enum bonus_kind bonus;
        int left_ms;
        int duration_ms;
    } badges[] = {
        {BONUS_SLOW, app->game.slow_left_ms, SLOW_DURATION_MS},
        {BONUS_GHOST, app->game.ghost_left_ms, GHOST_DURATION_MS},
        {BONUS_DOUBLE, app->game.double_left_ms, DOUBLE_DURATION_MS},
    };
    int x = app->layout.field.x + app->layout.field.w - BADGE_WIDTH - 2;

    for (int i = 0; i < (int)SDL_arraysize(badges); i++) {
        if (badges[i].left_ms == 0) {
            continue;
        }

        const int y = app->layout.field.y + 2;

        draw_rect(app->renderer, x, y, BADGE_WIDTH, BADGE_HEIGHT, theme->panel);
        ui_label(app, bonus_name(badges[i].bonus), x + BADGE_WIDTH / 2, y + 2, 1, ALIGN_CENTER, theme->text);
        draw_bar(app, x, y + BADGE_HEIGHT - BAR_HEIGHT, BADGE_WIDTH, badges[i].left_ms, badges[i].duration_ms,
                 render_bonus_color(badges[i].bonus));
        x -= BADGE_WIDTH + 4;
    }
}

static void draw_pause_button(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const SDL_Rect button = layout_pause_button(&app->layout);
    const int bar_height = button.h / 2;

    draw_panel(app->renderer, button, theme->panel, theme->border, theme->shadow);

    for (int side = -1; side <= 1; side += 2) {
        draw_rect(app->renderer, button.x + button.w / 2 + side * 4 - 2, button.y + (button.h - bar_height) / 2, 4,
                  bar_height, theme->text);
    }
}

static void draw_game(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const SDL_Point shake = effects_shake_offset(&app->effects);
    const struct playfield_view view = {
        .origin = {app->layout.field.x + shake.x, app->layout.field.y + shake.y},
        .progress = app->profile.settings.smooth ? game_step_progress(&app->game) : 1.0f,
        .time_ms = app->time_ms,
        .skin = app->profile.settings.skin,
        .rotated = app->layout.portrait,
    };

    render_playfield(app->renderer, theme, &app->game, view);
    draw_hud(app);
    draw_effect_badges(app);
    effects_draw(&app->effects, app->renderer, &app->text, theme->shadow, app->layout.width);

    if (app->layout.touch && app->screen == SCREEN_PLAYING) {
        draw_pause_button(app);
    }
}

static void draw_overlay(struct app *app, int y, int minimum_height, int padding)
{
    const struct theme *theme = ui_theme(app);
    struct menu menu;

    app_build_menu(app, &menu);

    const SDL_Rect last = menu.items[menu.count - 1].rect;
    const int height = SDL_max(last.y + last.h + padding - y, minimum_height);
    SDL_Color veil = theme->shadow;

    veil.a = OVERLAY_ALPHA;
    SDL_SetRenderDrawBlendMode(app->renderer, SDL_BLENDMODE_BLEND);
    draw_rect(app->renderer, app->layout.field.x, app->layout.field.y, app->layout.field.w, app->layout.field.h, veil);
    SDL_SetRenderDrawBlendMode(app->renderer, SDL_BLENDMODE_NONE);
    draw_panel(app->renderer, (SDL_Rect){center_x(app) - 110, y, 220, height}, theme->background, theme->border,
               theme->shadow);
}

static void draw_waiting_hint(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const SDL_Rect field = app->layout.field;
    const bool has_goal = app->game.rules.goal != GOAL_NONE;
    const int height = has_goal ? 44 : 28;
    const int top = app->layout.portrait ? field.y + 40 : field.y + field.h - height - 20;
    char hint[64];

    draw_panel(app->renderer, (SDL_Rect){center_x(app) - 110, top, 220, height}, theme->panel, theme->border,
               theme->shadow);

    if (has_goal) {
        campaign_goal_text(&app->game.rules, hint, sizeof(hint));
        ui_label(app, hint, center_x(app), top + 9, 1, ALIGN_CENTER, theme->text);
    }

    if (app->using_gamepad) {
        SDL_snprintf(hint, sizeof(hint), "Press a direction or %s",
                     gamepad_button_name(app, SDL_GAMEPAD_BUTTON_SOUTH));
    } else {
        SDL_strlcpy(hint, app->layout.touch ? "Swipe or tap to start" : "Press a direction or Space", sizeof(hint));
    }

    ui_label(app, hint, center_x(app), top + (has_goal ? 25 : 9), 1, ALIGN_CENTER, theme->accent);
}

static void draw_pause_screen(struct app *app)
{
    const int top = app->layout.height / 2 - 55;

    draw_overlay(app, top, 116, 16);
    ui_label(app, "PAUSED", center_x(app), top + 10, 3, ALIGN_CENTER, ui_theme(app)->text);
    ui_menu(app);
}

static const char *over_title(enum game_status status)
{
    if (status == GAME_COMPLETED) {
        return "LEVEL CLEAR";
    }

    if (status == GAME_TIME_UP) {
        return "TIME IS UP";
    }

    return status == GAME_WON ? "YOU WIN" : "GAME OVER";
}

static void draw_over_screen(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const int top = app->layout.height / 2 - 75;
    char string[48];

    draw_overlay(app, top, 148, 10);
    ui_label(app, over_title(app->game.status), center_x(app), top + 12, 2, ALIGN_CENTER, theme->text);
    SDL_snprintf(string, sizeof(string), "Score %d    Length %d", app->game.score, app->game.length);
    ui_label(app, string, center_x(app), top + 44, 1, ALIGN_CENTER, theme->text);

    if (app->game.mode == MODE_CAMPAIGN) {
        ui_label(app, campaign_level_name(app->campaign_level), center_x(app), top + 66, 1, ALIGN_CENTER, theme->accent);
    } else if (app->game.score > app->record_at_start) {
        ui_label(app, "NEW BEST!", center_x(app), top + 66, 1, ALIGN_CENTER,
                   (app->time_ms / 300) % 2 == 0 ? theme->accent : theme->text);
    } else {
        SDL_snprintf(string, sizeof(string), "Best %d", app->record_at_start);
        ui_label(app, string, center_x(app), top + 66, 1, ALIGN_CENTER, theme->text_dim);
    }

    ui_menu(app);
}

static void draw_toast(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const char *message = toasts_current(&app->toasts);

    if (message == nullptr) {
        return;
    }

    const int width = text_width(&app->text, message, 1) + 20;
    const int y = pick_y(app, 250, 396);

    draw_panel(app->renderer, (SDL_Rect){center_x(app) - width / 2, y, width, 15}, theme->panel, theme->accent,
               theme->shadow);
    ui_label(app, message, center_x(app), y + 2, 1, ALIGN_CENTER, theme->text);
}

static void draw_countdown(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const int number = (app->countdown_ms + 599) / 600;
    char string[4];

    SDL_snprintf(string, sizeof(string), "%d", number);
    const int top = app->layout.height / 2 - 27;

    draw_panel(app->renderer, (SDL_Rect){center_x(app) - 24, top, 48, 48}, theme->panel, theme->accent, theme->shadow);
    ui_label(app, string, center_x(app) + 2, top + 4, 4, ALIGN_CENTER, theme->accent);
}

static void draw_keys_screen(struct app *app)
{
    const struct theme *theme = ui_theme(app);

    ui_label(app, "KEY BINDINGS", center_x(app), pick_y(app, 18, 40), 3, ALIGN_CENTER, theme->text);
    ui_menu(app);
    centered_text(app, "Arrows, Enter, Space, Esc and F11 are fixed.", pick_y(app, 214, 330), theme->text_dim);
    centered_text(app, app->rebinding >= 0 ? "Esc: cancel" : "Select an action to change its key.",
                  pick_y(app, 232, 366), theme->accent);
}

void ui_draw(struct app *app)
{
    render_background(app->renderer, ui_theme(app));

    switch (app->screen) {
    case SCREEN_MENU:
        draw_main_screen(app);
        break;
    case SCREEN_MORE:
        draw_list_screen(app, "MORE");
        break;
    case SCREEN_SETUP:
        draw_list_screen(app, "GAME SETUP");
        break;
    case SCREEN_SETTINGS:
        draw_settings_screen(app);
        break;
    case SCREEN_HELP:
        draw_help_screen(app);
        break;
    case SCREEN_PLAYING:
        draw_game(app);

        if (app->waiting_for_input) {
            draw_waiting_hint(app);
        } else if (app->countdown_ms > 0) {
            draw_countdown(app);
        }
        break;
    case SCREEN_PAUSE:
        draw_game(app);
        draw_pause_screen(app);
        break;
    case SCREEN_OVER:
        draw_game(app);
        draw_over_screen(app);
        break;
    case SCREEN_PROGRESS:
        ui_progress(app);
        break;
    case SCREEN_CAMPAIGN:
        ui_campaign(app);
        break;
    case SCREEN_KEYS:
        draw_keys_screen(app);
        break;
    }

    draw_toast(app);
}
