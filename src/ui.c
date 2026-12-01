// SPDX-License-Identifier: GPL-3.0-only
#include "ui.h"

#include "config.h"
#include "draw.h"
#include "gamepad.h"
#include "render.h"
#include "theme.h"

static constexpr int HUD_Y = 6;
static constexpr int BAR_HEIGHT = 2;
static constexpr int BADGE_WIDTH = 64;
static constexpr int BADGE_HEIGHT = 15;
static constexpr int SPRINT_WARNING_MS = 10000;
static constexpr int OVERLAY_ALPHA = 170;
static constexpr int CENTER_X = SCREEN_WIDTH / 2;

static const struct theme *current_theme(const struct app *app)
{
    return theme_get(app->profile.settings.theme);
}

static void draw_label(const struct app *app, const char *string, int x, int y, int scale, enum text_align align,
                       SDL_Color color)
{
    const struct theme *theme = current_theme(app);

    text_draw(&app->text, string, x + scale, y + scale, scale, align, theme->shadow);
    text_draw(&app->text, string, x, y, scale, align, color);
}

static void draw_menu(struct app *app)
{
    const struct theme *theme = current_theme(app);
    struct menu menu;

    menu_build(&menu, app->screen, &app->profile.settings);

    for (int i = 0; i < menu.count; i++) {
        const struct menu_item *item = &menu.items[i];
        const bool selected = i == app->selected;
        const SDL_Color color = selected ? theme->accent : theme->text;
        const int text_y = item->rect.y + 3;

        if (selected) {
            draw_rect(app->renderer, item->rect.x, item->rect.y, item->rect.w, item->rect.h, theme->panel);
            draw_frame(app->renderer, item->rect.x, item->rect.y, item->rect.w, item->rect.h, 1, theme->accent);
        }

        if (menu_item_is_option(item)) {
            const int value_x = item->rect.x + item->rect.w * 3 / 4;

            draw_label(app, item->label, item->rect.x + 8, text_y, 1, ALIGN_LEFT, color);
            draw_label(app, item->value, value_x, text_y, 1, ALIGN_CENTER, color);

            if (selected) {
                draw_label(app, "<", item->rect.x + item->rect.w / 2 + 4, text_y, 1, ALIGN_LEFT, color);
                draw_label(app, ">", item->rect.x + item->rect.w - 4, text_y, 1, ALIGN_RIGHT, color);
            }
        } else {
            draw_label(app, item->label, item->rect.x + item->rect.w / 2, text_y, 1, ALIGN_CENTER, color);
        }
    }
}

static void draw_title_snake(const struct app *app, int y)
{
    const struct theme *theme = current_theme(app);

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

static void draw_main_screen(struct app *app)
{
    const struct theme *theme = current_theme(app);
    const struct settings *settings = &app->profile.settings;
    char best[48];

    SDL_snprintf(best, sizeof(best), "Best: %d",
                 *profile_record(&app->profile, settings->mode, settings->map, settings->speed));
    draw_label(app, "SNAKEE", CENTER_X, 18, 4, ALIGN_CENTER, theme->snake_light);
    draw_title_snake(app, 62);
    draw_menu(app);
    draw_label(app, game_mode_description(settings->mode), CENTER_X, 220, 1, ALIGN_CENTER, theme->text);
    draw_label(app, best, CENTER_X, 236, 1, ALIGN_CENTER, theme->accent);
    char hint[64];

    if (app->using_gamepad) {
        SDL_snprintf(hint, sizeof(hint), "D-pad or stick: choose.  %s: confirm.",
                     gamepad_button_name(app, SDL_GAMEPAD_BUTTON_SOUTH));
    } else {
        SDL_strlcpy(hint, "Arrows or mouse: choose.  Enter: confirm.", sizeof(hint));
    }

    draw_label(app, hint, CENTER_X, 255, 1, ALIGN_CENTER, theme->text_dim);
}

static void draw_settings_screen(struct app *app)
{
    const struct theme *theme = current_theme(app);

    draw_label(app, "SETTINGS", CENTER_X, 36, 3, ALIGN_CENTER, theme->text);
    draw_menu(app);
    char hint[64];

    if (app->using_gamepad) {
        SDL_snprintf(hint, sizeof(hint), "%s: back", gamepad_button_name(app, SDL_GAMEPAD_BUTTON_EAST));
    } else {
        SDL_strlcpy(hint, "F11: fullscreen at any time", sizeof(hint));
    }

    draw_label(app, hint, CENTER_X, 236, 1, ALIGN_CENTER, theme->text_dim);
}

static void draw_controls_help(const struct app *app)
{
    const struct theme *theme = current_theme(app);
    char lines[4][64] = {
        "Arrows / WASD: turn",
        "Space / P: pause",
        "R: restart    Esc: back",
        "Eat quickly to build a combo up to x5",
    };

    if (app->using_gamepad) {
        SDL_strlcpy(lines[0], "D-pad / left stick: turn", sizeof(lines[0]));
        SDL_strlcpy(lines[1], "Start: pause", sizeof(lines[1]));
        SDL_snprintf(lines[2], sizeof(lines[2]), "%s: restart    %s: back",
                     gamepad_button_name(app, SDL_GAMEPAD_BUTTON_NORTH),
                     gamepad_button_name(app, SDL_GAMEPAD_BUTTON_EAST));
    }

    for (int i = 0; i < (int)SDL_arraysize(lines); i++) {
        draw_label(app, lines[i], CENTER_X, 54 + i * 16, 1, ALIGN_CENTER, theme->text);
    }
}

static void draw_help_screen(struct app *app)
{
    static const char *const bonus_descriptions[BONUS_COUNT] = {
        "",
        "Gold: extra points",
        "Slow: slower snake",
        "Ghost: pass through blocks and tail",
        "Cut: shorter snake",
        "Double: double points",
    };
    const struct theme *theme = current_theme(app);

    draw_label(app, "HOW TO PLAY", CENTER_X, 14, 3, ALIGN_CENTER, theme->text);

    draw_controls_help(app);

    for (int bonus = BONUS_GOLD; bonus < BONUS_COUNT; bonus++) {
        const int y = 128 + (bonus - BONUS_GOLD) * 19;

        render_bonus_icon(app->renderer, theme, (enum bonus_kind)bonus, 120, y);
        draw_label(app, bonus_descriptions[bonus], 140, y, 1, ALIGN_LEFT, theme->text);
    }

    draw_menu(app);
}

static void draw_bar(const struct app *app, int x, int y, int width, int value, int maximum, SDL_Color color)
{
    draw_rect(app->renderer, x, y, width * value / maximum, BAR_HEIGHT, color);
}

static void draw_hud(struct app *app)
{
    const struct theme *theme = current_theme(app);
    const struct game *game = &app->game;
    char string[48];

    SDL_snprintf(string, sizeof(string), "Score %d", game->score);
    draw_label(app, string, FIELD_X, HUD_Y, 1, ALIGN_LEFT, theme->text);

    if (game->combo > 1 && game->combo_left_ms > 0) {
        SDL_snprintf(string, sizeof(string), "x%d", game->combo);
        draw_label(app, string, FIELD_X + 100, HUD_Y, 1, ALIGN_LEFT, theme->accent);
        draw_bar(app, FIELD_X + 100, HUD_Y + 11, 24, game->combo_left_ms, COMBO_WINDOW_MS, theme->accent);
    }

    if (game->mode == MODE_SPRINT) {
        const int seconds = (game->time_left_ms + 999) / 1000;

        SDL_snprintf(string, sizeof(string), "%d:%02d", seconds / 60, seconds % 60);
        draw_label(app, string, CENTER_X, HUD_Y, 1, ALIGN_CENTER,
                   game->time_left_ms <= SPRINT_WARNING_MS ? theme->accent : theme->text);
    } else {
        draw_label(app, game_mode_name(game->mode), CENTER_X, HUD_Y, 1, ALIGN_CENTER, theme->text_dim);
    }

    SDL_snprintf(string, sizeof(string), "Best %d", SDL_max(app->record_at_start, game->score));
    draw_label(app, string, FIELD_X + FIELD_WIDTH, HUD_Y, 1, ALIGN_RIGHT, theme->text_dim);
}

static void draw_effect_badges(struct app *app)
{
    const struct theme *theme = current_theme(app);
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
        draw_label(app, bonus_name(badges[i].bonus), x + BADGE_WIDTH / 2, y + 2, 1, ALIGN_CENTER, theme->text);
        draw_bar(app, x, y + BADGE_HEIGHT - BAR_HEIGHT, BADGE_WIDTH, badges[i].left_ms, badges[i].duration_ms,
                 render_bonus_color(badges[i].bonus));
        x -= BADGE_WIDTH + 4;
    }
}

static void draw_game(struct app *app)
{
    const struct theme *theme = current_theme(app);
    const SDL_Point shake = effects_shake_offset(&app->effects);
    const struct playfield_view view = {
        .origin = {FIELD_X + shake.x, FIELD_Y + shake.y},
        .progress = app->profile.settings.smooth ? game_step_progress(&app->game) : 1.0f,
        .time_ms = app->time_ms,
    };

    render_playfield(app->renderer, theme, &app->game, view);
    draw_hud(app);
    draw_effect_badges(app);
    effects_draw(&app->effects, app->renderer, &app->text, theme->shadow);
}

static void draw_overlay(struct app *app, int y, int height)
{
    const struct theme *theme = current_theme(app);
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
    const struct theme *theme = current_theme(app);

    draw_panel(app->renderer, (SDL_Rect){CENTER_X - 100, 214, 200, 28}, theme->panel, theme->border, theme->shadow);
    char hint[64];

    SDL_snprintf(hint, sizeof(hint), "Press a direction or %s",
                 app->using_gamepad ? gamepad_button_name(app, SDL_GAMEPAD_BUTTON_SOUTH) : "Space");
    draw_label(app, hint, CENTER_X, 223, 1, ALIGN_CENTER, theme->accent);
}

static void draw_pause_screen(struct app *app)
{
    draw_overlay(app, 80, 116);
    draw_label(app, "PAUSED", CENTER_X, 90, 3, ALIGN_CENTER, current_theme(app)->text);
    draw_menu(app);
}

static const char *over_title(enum game_status status)
{
    if (status == GAME_TIME_UP) {
        return "TIME IS UP";
    }

    return status == GAME_WON ? "YOU WIN" : "GAME OVER";
}

static void draw_over_screen(struct app *app)
{
    const struct theme *theme = current_theme(app);
    char string[48];

    draw_overlay(app, 62, 136);
    draw_label(app, over_title(app->game.status), CENTER_X, 72, 2, ALIGN_CENTER, theme->text);
    SDL_snprintf(string, sizeof(string), "Score %d    Length %d", app->game.score, app->game.length);
    draw_label(app, string, CENTER_X, 104, 1, ALIGN_CENTER, theme->text);

    if (app->game.score > app->record_at_start) {
        draw_label(app, "NEW BEST!", CENTER_X, 126, 1, ALIGN_CENTER,
                   (app->time_ms / 300) % 2 == 0 ? theme->accent : theme->text);
    } else {
        SDL_snprintf(string, sizeof(string), "Best %d", app->record_at_start);
        draw_label(app, string, CENTER_X, 126, 1, ALIGN_CENTER, theme->text_dim);
    }

    draw_menu(app);
}

void ui_draw(struct app *app)
{
    render_background(app->renderer, current_theme(app));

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
    }
}
