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
static constexpr int BAR_HEIGHT = 2;
static constexpr int BADGE_WIDTH = 64;
static constexpr int BADGE_HEIGHT = 15;
static constexpr int SPRINT_WARNING_MS = 10000;
static constexpr int OVERLAY_ALPHA = 170;
static constexpr int CENTER_X = SCREEN_WIDTH / 2;

static void draw_title_snake(const struct app *app, int y)
{
    const struct theme *theme = ui_theme(app);

    for (int i = 0; i < 14; i++) {
        const int wave = (int)SDL_roundf(SDL_sinf((float)(app->time_ms % 6283) / 220.0f + (float)i * 0.6f) * 2.0f);
        const int x = CENTER_X - 56 + i * 8;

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

    if (menu.items[app->selected].action == ITEM_CAMPAIGN) {
        SDL_strlcpy(description, game_mode_description(MODE_CAMPAIGN), sizeof(description));
        SDL_snprintf(best, sizeof(best), "Completed %d of %d", app->profile.campaign_completed,
                     CAMPAIGN_LEVEL_COUNT);
    } else if (menu.items[app->selected].action == ITEM_DAILY) {
        const int today = app_today();
        const struct game_setup setup = setup_daily(today);

        SDL_snprintf(description, sizeof(description), "%s, %s%s%s%s", level_name(setup.rules.map),
                     setup.rules.wraps ? "open edges" : "walls",
                     setup.rules.portal_pairs > 0 ? ", portals" : "", setup.rules.mover_count > 0 ? ", patrols" : "",
                     setup.rules.flee_every > 0 ? ", runners" : "");
        SDL_snprintf(best, sizeof(best), "Today's best: %d", daily_best(&app->profile.daily, today));
    } else {
        SDL_strlcpy(description, game_mode_description(settings->mode), sizeof(description));
        SDL_snprintf(best, sizeof(best), "Best: %d",
                     *profile_record(&app->profile, settings->mode, settings->map, settings->speed));
    }

    ui_label(app, description, CENTER_X, 220, 1, ALIGN_CENTER, theme->text);
    ui_label(app, best, CENTER_X, 236, 1, ALIGN_CENTER, theme->accent);
}

static void draw_main_screen(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    ui_label(app, "SNAKEE", CENTER_X, 12, 4, ALIGN_CENTER, theme->snake_light);
    draw_title_snake(app, 52);
    ui_menu(app);
    draw_selection_info(app);
    char hint[64];

    if (app->using_gamepad) {
        SDL_snprintf(hint, sizeof(hint), "D-pad or stick: choose.  %s: confirm.",
                     gamepad_button_name(app, SDL_GAMEPAD_BUTTON_SOUTH));
    } else {
        SDL_strlcpy(hint, "Arrows or mouse: choose.  Enter: confirm.", sizeof(hint));
    }

    ui_label(app, hint, CENTER_X, 255, 1, ALIGN_CENTER, theme->text_dim);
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

    ui_label(app, string, CENTER_X, y, 1, ALIGN_CENTER, ui_theme(app)->accent);
}

static void draw_settings_screen(struct app *app)
{
    const struct theme *theme = ui_theme(app);

    ui_label(app, "SETTINGS", CENTER_X, 18, 3, ALIGN_CENTER, theme->text);
    ui_menu(app);
    char hint[64];

    if (app->using_gamepad) {
        SDL_snprintf(hint, sizeof(hint), "%s: back", gamepad_button_name(app, SDL_GAMEPAD_BUTTON_EAST));
    } else {
        SDL_strlcpy(hint, "F11: fullscreen at any time", sizeof(hint));
    }

    draw_next_unlock(app, 224);
    ui_label(app, hint, CENTER_X, 244, 1, ALIGN_CENTER, theme->text_dim);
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
    }

    for (int i = 0; i < (int)SDL_arraysize(lines); i++) {
        ui_label(app, lines[i], CENTER_X, 70 + i * 28, 1, ALIGN_CENTER, theme->text);
    }
}

static void draw_help_row(const struct app *app, int row, const char *string)
{
    ui_label(app, string, 140, 64 + row * 28, 1, ALIGN_LEFT, ui_theme(app)->text);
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

        render_bonus_icon(app->renderer, ui_theme(app), (enum bonus_kind)bonus, 120, 63 + row * 28);
        draw_help_row(app, row, descriptions[bonus]);
    }
}

static void draw_arena_help(struct app *app)
{
    const struct theme *theme = ui_theme(app);

    render_portal_icon(app->renderer, 0, 119, 62, app->time_ms);
    draw_help_row(app, 0, "Portal: leads to its twin");
    render_mover_icon(app->renderer, theme, 120, 91);
    draw_help_row(app, 1, "Patrol: moving block, deadly");
    render_runner_icon(app->renderer, theme, 120, 119);
    draw_help_row(app, 2, "Runaway food: double points");
}

static void draw_help_screen(struct app *app)
{
    ui_label(app, "HOW TO PLAY", CENTER_X, 14, 3, ALIGN_CENTER, ui_theme(app)->text);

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

static void draw_hud_center(struct app *app)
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

    ui_label(app, string, CENTER_X, HUD_Y, 1, ALIGN_CENTER, urgent ? theme->accent : theme->text);
}

static void draw_hud(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const struct game *game = &app->game;
    char string[48];

    SDL_snprintf(string, sizeof(string), "Score %d", game->score);
    ui_label(app, string, FIELD_X, HUD_Y, 1, ALIGN_LEFT, theme->text);

    if (game->combo > 1 && game->combo_left_ms > 0) {
        SDL_snprintf(string, sizeof(string), "x%d", game->combo);
        ui_label(app, string, FIELD_X + 100, HUD_Y, 1, ALIGN_LEFT, theme->accent);
        draw_bar(app, FIELD_X + 100, HUD_Y + 11, 24, game->combo_left_ms, COMBO_WINDOW_MS, theme->accent);
    }

    draw_hud_center(app);

    if (game->mode == MODE_CAMPAIGN) {
        SDL_snprintf(string, sizeof(string), "Level %d", app->campaign_level + 1);
    } else {
        SDL_snprintf(string, sizeof(string), "Best %d", SDL_max(app->record_at_start, game->score));
    }

    ui_label(app, string, FIELD_X + FIELD_WIDTH, HUD_Y, 1, ALIGN_RIGHT, theme->text_dim);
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
    int x = FIELD_X + FIELD_WIDTH - BADGE_WIDTH - 2;

    for (int i = 0; i < (int)SDL_arraysize(badges); i++) {
        if (badges[i].left_ms == 0) {
            continue;
        }

        const int y = FIELD_Y + 2;

        draw_rect(app->renderer, x, y, BADGE_WIDTH, BADGE_HEIGHT, theme->panel);
        ui_label(app, bonus_name(badges[i].bonus), x + BADGE_WIDTH / 2, y + 2, 1, ALIGN_CENTER, theme->text);
        draw_bar(app, x, y + BADGE_HEIGHT - BAR_HEIGHT, BADGE_WIDTH, badges[i].left_ms, badges[i].duration_ms,
                 render_bonus_color(badges[i].bonus));
        x -= BADGE_WIDTH + 4;
    }
}

static void draw_game(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const SDL_Point shake = effects_shake_offset(&app->effects);
    const struct playfield_view view = {
        .origin = {FIELD_X + shake.x, FIELD_Y + shake.y},
        .progress = app->profile.settings.smooth ? game_step_progress(&app->game) : 1.0f,
        .time_ms = app->time_ms,
        .skin = app->profile.settings.skin,
    };

    render_playfield(app->renderer, theme, &app->game, view);
    draw_hud(app);
    draw_effect_badges(app);
    effects_draw(&app->effects, app->renderer, &app->text, theme->shadow);
}

static void draw_overlay(struct app *app, int y, int height)
{
    const struct theme *theme = ui_theme(app);
    SDL_Color veil = theme->shadow;

    veil.a = OVERLAY_ALPHA;
    SDL_SetRenderDrawBlendMode(app->renderer, SDL_BLENDMODE_BLEND);
    draw_rect(app->renderer, FIELD_X, FIELD_Y, FIELD_WIDTH, FIELD_HEIGHT, veil);
    SDL_SetRenderDrawBlendMode(app->renderer, SDL_BLENDMODE_NONE);
    draw_panel(app->renderer, (SDL_Rect){CENTER_X - 110, y, 220, height}, theme->background, theme->border,
               theme->shadow);
}

static void draw_waiting_hint(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const bool has_goal = app->game.rules.goal != GOAL_NONE;
    const int top = has_goal ? 198 : 214;
    char hint[64];

    draw_panel(app->renderer, (SDL_Rect){CENTER_X - 110, top, 220, has_goal ? 44 : 28}, theme->panel, theme->border,
               theme->shadow);

    if (has_goal) {
        campaign_goal_text(&app->game.rules, hint, sizeof(hint));
        ui_label(app, hint, CENTER_X, top + 9, 1, ALIGN_CENTER, theme->text);
    }

    SDL_snprintf(hint, sizeof(hint), "Press a direction or %s",
                 app->using_gamepad ? gamepad_button_name(app, SDL_GAMEPAD_BUTTON_SOUTH) : "Space");
    ui_label(app, hint, CENTER_X, top + (has_goal ? 25 : 9), 1, ALIGN_CENTER, theme->accent);
}

static void draw_pause_screen(struct app *app)
{
    draw_overlay(app, 80, 116);
    ui_label(app, "PAUSED", CENTER_X, 90, 3, ALIGN_CENTER, ui_theme(app)->text);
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
    char string[48];

    draw_overlay(app, 60, 148);
    ui_label(app, over_title(app->game.status), CENTER_X, 72, 2, ALIGN_CENTER, theme->text);
    SDL_snprintf(string, sizeof(string), "Score %d    Length %d", app->game.score, app->game.length);
    ui_label(app, string, CENTER_X, 104, 1, ALIGN_CENTER, theme->text);

    if (app->game.mode == MODE_CAMPAIGN) {
        ui_label(app, campaign_level_name(app->campaign_level), CENTER_X, 126, 1, ALIGN_CENTER, theme->accent);
    } else if (app->game.score > app->record_at_start) {
        ui_label(app, "NEW BEST!", CENTER_X, 126, 1, ALIGN_CENTER,
                   (app->time_ms / 300) % 2 == 0 ? theme->accent : theme->text);
    } else {
        SDL_snprintf(string, sizeof(string), "Best %d", app->record_at_start);
        ui_label(app, string, CENTER_X, 126, 1, ALIGN_CENTER, theme->text_dim);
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

    draw_panel(app->renderer, (SDL_Rect){CENTER_X - width / 2, 250, width, 15}, theme->panel, theme->accent,
               theme->shadow);
    ui_label(app, message, CENTER_X, 252, 1, ALIGN_CENTER, theme->text);
}

static void draw_countdown(struct app *app)
{
    const struct theme *theme = ui_theme(app);
    const int number = (app->countdown_ms + 599) / 600;
    char string[4];

    SDL_snprintf(string, sizeof(string), "%d", number);
    draw_panel(app->renderer, (SDL_Rect){CENTER_X - 24, 108, 48, 48}, theme->panel, theme->accent, theme->shadow);
    ui_label(app, string, CENTER_X + 2, 112, 4, ALIGN_CENTER, theme->accent);
}

static void draw_keys_screen(struct app *app)
{
    const struct theme *theme = ui_theme(app);

    ui_label(app, "KEY BINDINGS", CENTER_X, 18, 3, ALIGN_CENTER, theme->text);
    ui_menu(app);
    ui_label(app, "Arrows, Enter, Space, Esc and F11 are fixed.", CENTER_X, 214, 1, ALIGN_CENTER, theme->text_dim);
    ui_label(app, app->rebinding >= 0 ? "Esc: cancel" : "Select an action to change its key.", CENTER_X, 232, 1,
             ALIGN_CENTER, theme->accent);
}

void ui_draw(struct app *app)
{
    render_background(app->renderer, ui_theme(app));

    switch (app->screen) {
    case SCREEN_MENU:
        draw_main_screen(app);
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
