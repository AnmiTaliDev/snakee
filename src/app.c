// SPDX-License-Identifier: GPL-3.0-only
#include "app.h"

#include "app_goals.h"

#include "campaign.h"
#include "config.h"
#include "gamepad.h"
#include "render.h"
#include "theme.h"

static constexpr int OVER_DELAY_MS = 700;
static constexpr int COUNTDOWN_MS = 1800;
static constexpr int OVER_INPUT_LOCK_MS = 450;
static constexpr int EAT_PARTICLES = 12;
static constexpr int BONUS_PARTICLES = 24;
static constexpr int DEATH_PARTICLES = 40;

static void play(struct app *app, enum sound sound, int semitones)
{
    audio_play(&app->audio, sound, semitones, app->profile.settings.volume);
}

static void save(const struct app *app)
{
    if (app->save_path[0] != '\0' && !profile_save(&app->profile, app->save_path)) {
        SDL_Log("Failed to save profile: %s", SDL_GetError());
    }
}

static void open_screen(struct app *app, enum screen screen)
{
    app->screen = screen;
    app->selected = 0;
    app->page = 0;
    app->rebinding = -1;
}

static void select_action(struct app *app, enum menu_action action)
{
    struct menu menu;

    app_build_menu(app, &menu);

    for (int i = 0; i < menu.count; i++) {
        if (menu.items[i].action == action) {
            app->selected = i;
            return;
        }
    }
}

static bool game_in_progress(const struct app *app)
{
    return app->screen == SCREEN_PLAYING || app->screen == SCREEN_PAUSE || app->screen == SCREEN_OVER;
}

static void submit_score(struct app *app)
{
    if (app->game.mode == MODE_CAMPAIGN) {
        return;
    }

    int *record = profile_record(&app->profile, app->game.mode, app->game.rules.map, app->game.speed);

    if (app->game.score > *record) {
        *record = app->game.score;
    }
}

static void keep_scores(struct app *app)
{
    submit_score(app);

    if (app->game.mode == MODE_DAILY && app->game.played_ms > 0) {
        daily_submit(&app->profile.daily, app->run_day, app->game.score);
    }
}

static void end_run(struct app *app)
{
    keep_scores(app);

    if (!app->run_recorded && app->game.played_ms > 0) {
        stats_add_run(&app->profile.stats, &app->game);
        app->run_recorded = true;
    }

    app_check_goals(app);
}

void app_build_menu(const struct app *app, struct menu *menu)
{
    const bool has_next_level = app->game.status == GAME_COMPLETED && app->campaign_level + 1 < CAMPAIGN_LEVEL_COUNT;

    menu_build(menu, app->screen, (struct menu_context){
        .settings = &app->profile.settings,
        .page = app->page,
        .campaign_level = app->campaign_level,
        .has_next_level = has_next_level,
        .rebinding = app->rebinding,
        .layout = &app->layout,
    });
}

int app_today(void)
{
    SDL_Time now = 0;
    SDL_DateTime date = {};

    if (!SDL_GetCurrentTime(&now) || !SDL_TimeToDateTime(now, &date, true)) {
        SDL_Log("Failed to read the current date: %s", SDL_GetError());
    }

    return date.year * 10000 + date.month * 100 + date.day;
}

static struct game_setup next_setup(struct app *app)
{
    const struct settings *settings = &app->profile.settings;

    if (app->launch == LAUNCH_DAILY) {
        app->run_day = app_today();
        return setup_daily(app->run_day);
    }

    if (app->launch == LAUNCH_CAMPAIGN) {
        return setup_campaign(app->campaign_level);
    }

    return setup_free(settings->mode, settings->map, settings->speed, SDL_GetTicksNS());
}

static void start_game(struct app *app)
{
    const struct game_setup setup = next_setup(app);

    game_start(&app->game, &setup);
    effects_reset(&app->effects);

    if (setup.mode == MODE_DAILY) {
        app->record_at_start = daily_best(&app->profile.daily, app->run_day);
    } else {
        app->record_at_start = *profile_record(&app->profile, setup.mode, setup.rules.map, setup.speed);
    }

    app->waiting_for_input = true;
    app->countdown_ms = 0;
    app->over_elapsed_ms = 0;
    app->run_recorded = false;
    SDL_zeroa(app->mission_locked);
    open_screen(app, SCREEN_PLAYING);
    save(app);
}

static void launch_game(struct app *app, enum launch launch)
{
    app->launch = launch;
    start_game(app);
}

static void restart_game(struct app *app)
{
    end_run(app);
    start_game(app);
}

static void leave_game(struct app *app)
{
    end_run(app);
    save(app);
    effects_reset(&app->effects);
    open_screen(app, SCREEN_MENU);
}

static void pause_game(struct app *app)
{
    if (app->screen == SCREEN_PLAYING && app->game.status == GAME_RUNNING) {
        open_screen(app, SCREEN_PAUSE);
    }
}

static void resume_game(struct app *app)
{
    const bool counts_down = app->profile.settings.countdown && app->game.played_ms > 0;

    app->countdown_ms = counts_down ? COUNTDOWN_MS : 0;
    app->waiting_for_input = !counts_down;
    open_screen(app, SCREEN_PLAYING);
}

static void load_profile(struct app *app)
{
    char *directory = SDL_GetPrefPath("", "snakee");

    if (directory == nullptr) {
        SDL_Log("Progress will not be saved: %s", SDL_GetError());
        profile_reset(&app->profile);
        return;
    }

    SDL_snprintf(app->save_path, sizeof(app->save_path), "%sprofile.txt", directory);
    SDL_free(directory);
    profile_load(&app->profile, app->save_path);
}

static void apply_fullscreen(struct app *app)
{
    if (!SDL_SetWindowFullscreen(app->window, app->profile.settings.fullscreen)) {
        SDL_Log("Failed to change fullscreen mode: %s", SDL_GetError());
    }
}

void app_init(struct app *app)
{
    load_profile(app);
    audio_init(&app->audio);
    music_init(&app->music);
    app->held_command = -1;
    app->effects.random_state = SDL_GetTicksNS();
    layout_set_orientation(&app->layout, false);
    open_screen(app, SCREEN_MENU);

    if (app->layout.mobile) {
        vibration_init(&app->vibration);
    } else if (app->profile.settings.fullscreen) {
        apply_fullscreen(app);
    }
}

void app_resize(struct app *app)
{
    int width = 0;
    int height = 0;

    if (!SDL_GetWindowSize(app->window, &width, &height)) {
        SDL_Log("Failed to read the window size: %s", SDL_GetError());
        return;
    }

    const bool portrait = layout_wants_portrait(width, height);

    if (portrait != app->layout.portrait) {
        pause_game(app);
        effects_reset(&app->effects);
        app->touch.active = false;
    }

    layout_set_orientation(&app->layout, portrait);

    if (!SDL_SetRenderLogicalPresentation(app->renderer, app->layout.width, app->layout.height,
                                          SDL_LOGICAL_PRESENTATION_INTEGER_SCALE)) {
        SDL_Log("Failed to set logical presentation: %s", SDL_GetError());
    }

    if (!app->layout.mobile) {
        SDL_SetWindowMinimumSize(app->window, app->layout.width, app->layout.height);
    }
}

void app_quit(struct app *app)
{
    if (game_in_progress(app)) {
        end_run(app);
    }

    save(app);
    vibration_quit(&app->vibration);
    audio_quit(&app->audio);
    music_quit(&app->music);
}

void app_toggle_fullscreen(struct app *app)
{
    app->profile.settings.fullscreen = !app->profile.settings.fullscreen;
    apply_fullscreen(app);
    save(app);
}

static SDL_Point cell_center(const struct app *app, struct cell cell)
{
    const SDL_Point origin = {app->layout.field.x, app->layout.field.y};
    const SDL_Point corner = render_cell_position(origin, app->layout.portrait, cell);

    return (SDL_Point){corner.x + CELL_SIZE / 2, corner.y + CELL_SIZE / 2};
}

static void handle_eat(struct app *app, const struct game_event *event)
{
    const struct theme *theme = theme_get(app->profile.settings.theme);
    const SDL_Point center = cell_center(app, event->cell);
    char string[POPUP_LENGTH];

    SDL_snprintf(string, sizeof(string), "+%d", event->points);
    effects_burst(&app->effects, center.x, center.y, EAT_PARTICLES, theme->food);
    effects_popup(&app->effects, center.x, center.y - CELL_SIZE, string, theme->text);
    play(app, SOUND_EAT, SDL_max(event->combo - 1, 0) * 2);
    gamepad_rumble(app, RUMBLE_EAT);
}

static void handle_bonus_take(struct app *app, const struct game_event *event)
{
    const SDL_Point center = cell_center(app, event->cell);
    const SDL_Color color = render_bonus_color(event->bonus);
    char string[POPUP_LENGTH];

    if (event->points > 0) {
        SDL_snprintf(string, sizeof(string), "+%d", event->points);
    } else {
        SDL_strlcpy(string, bonus_name(event->bonus), sizeof(string));
    }

    effects_burst(&app->effects, center.x, center.y, BONUS_PARTICLES, color);
    effects_popup(&app->effects, center.x, center.y - CELL_SIZE * 2, string, color);
    play(app, SOUND_BONUS_TAKE, 0);
    gamepad_rumble(app, RUMBLE_BONUS);
}

static void handle_impact(struct app *app, const struct game_event *event, enum sound sound, enum rumble rumble,
                          int shake_ms)
{
    const struct theme *theme = theme_get(app->profile.settings.theme);
    const SDL_Point center = cell_center(app, event->cell);

    effects_burst(&app->effects, center.x, center.y, DEATH_PARTICLES, theme->snake_light);

    if (app->profile.settings.shake) {
        effects_shake(&app->effects, shake_ms);
    }

    play(app, sound, 0);
    gamepad_rumble(app, rumble);
}

static void finish_game(struct app *app)
{
    end_run(app);
    save(app);
}

static void handle_event(struct app *app, const struct game_event *event)
{
    switch (event->kind) {
    case EVENT_EAT:
        handle_eat(app, event);
        break;
    case EVENT_BONUS_SPAWN:
        play(app, SOUND_BONUS_SPAWN, 0);
        break;
    case EVENT_BONUS_TAKE:
        handle_bonus_take(app, event);
        break;
    case EVENT_PORTAL:
        play(app, SOUND_PORTAL, 0);
        break;
    case EVENT_BITE:
        handle_impact(app, event, SOUND_BITE, RUMBLE_BITE, 180);
        break;
    case EVENT_DIE:
        handle_impact(app, event, SOUND_DIE, RUMBLE_DIE, 360);
        finish_game(app);
        break;
    case EVENT_COMPLETE:
        app->profile.campaign_completed = SDL_max(app->profile.campaign_completed, app->campaign_level + 1);
        play(app, SOUND_FINISH, 0);
        finish_game(app);
        break;
    case EVENT_TIME_UP:
    case EVENT_WIN:
        play(app, SOUND_FINISH, 0);
        finish_game(app);
        break;
    }
}

static void drain_events(struct app *app)
{
    for (int i = 0; i < app->game.event_count; i++) {
        handle_event(app, &app->game.events[i]);
    }

    app->game.event_count = 0;
}

void app_update(struct app *app, int elapsed_ms)
{
    app->time_ms += (Uint64)elapsed_ms;

    effects_update(&app->effects, elapsed_ms);
    toasts_update(&app->toasts, elapsed_ms);
    music_update(&app->music, app->profile.settings.music, app->screen == SCREEN_PAUSE);

    if (app->screen == SCREEN_PLAYING && app->countdown_ms > 0) {
        app->countdown_ms = SDL_max(app->countdown_ms - elapsed_ms, 0);
    } else if (app->screen == SCREEN_PLAYING && !app->waiting_for_input) {
        game_update(&app->game, elapsed_ms);
        drain_events(app);
        app_check_goals(app);
    }

    if (app->screen == SCREEN_PLAYING && app->game.status != GAME_RUNNING) {
        app->over_elapsed_ms += elapsed_ms;

        if (app->over_elapsed_ms >= OVER_DELAY_MS) {
            app->over_elapsed_ms = 0;
            open_screen(app, SCREEN_OVER);
        }
    } else if (app->screen == SCREEN_OVER) {
        app->over_elapsed_ms = SDL_min(app->over_elapsed_ms + elapsed_ms, OVER_INPUT_LOCK_MS);
    }
}

static int cycle(int value, int delta, int count)
{
    return (value + delta + count) % count;
}

static int cycle_theme(const struct app *app, int theme, int delta)
{
    const int stars = goals_stars(&app->profile.goals);

    do {
        theme = cycle(theme, delta, THEME_COUNT);
    } while (theme_stars(theme) > stars);

    return theme;
}

static int cycle_skin(const struct app *app, int skin, int delta)
{
    const int stars = goals_stars(&app->profile.goals);

    do {
        skin = cycle(skin, delta, SKIN_COUNT);
    } while (skin_stars(skin) > stars);

    return skin;
}

static void change_option(struct app *app, enum menu_action action, int delta)
{
    struct settings *settings = &app->profile.settings;

    switch (action) {
    case ITEM_MODE:
        settings->mode = (enum game_mode)cycle(settings->mode, delta, MODE_FREE_COUNT);
        break;
    case ITEM_PAGE:
        app->page = cycle(app->page, delta, app->screen == SCREEN_HELP ? HELP_COUNT : PAGE_COUNT);
        break;
    case ITEM_LEVEL:
        app->campaign_level = cycle(app->campaign_level, delta,
                                    SDL_min(app->profile.campaign_completed + 1, CAMPAIGN_LEVEL_COUNT));
        break;
    case ITEM_MAP:
        settings->map = (enum map_id)cycle(settings->map, delta, MAP_COUNT);
        break;
    case ITEM_SPEED:
        settings->speed = (enum game_speed)cycle(settings->speed, delta, SPEED_COUNT);
        break;
    case ITEM_THEME:
        settings->theme = cycle_theme(app, settings->theme, delta);
        break;
    case ITEM_SKIN:
        settings->skin = cycle_skin(app, settings->skin, delta);
        break;
    case ITEM_VOLUME:
        settings->volume = SDL_clamp(settings->volume + delta, 0, VOLUME_MAX);
        break;
    case ITEM_MUSIC:
        settings->music = SDL_clamp(settings->music + delta, 0, VOLUME_MAX);
        break;
    case ITEM_SMOOTH:
        settings->smooth = !settings->smooth;
        break;
    case ITEM_SHAKE:
        settings->shake = !settings->shake;
        break;
    case ITEM_RUMBLE:
        settings->rumble = !settings->rumble;
        gamepad_rumble(app, RUMBLE_BONUS);
        break;
    case ITEM_COUNTDOWN:
        settings->countdown = !settings->countdown;
        break;
    case ITEM_FULLSCREEN:
        app_toggle_fullscreen(app);
        break;
    default:
        return;
    }

    play(app, SOUND_MOVE, delta * 2);
}

static void go_back(struct app *app)
{
    switch (app->screen) {
    case SCREEN_MENU:
        app->quit_requested = true;
        break;
    case SCREEN_CAMPAIGN:
        save(app);
        open_screen(app, SCREEN_MENU);
        select_action(app, ITEM_CAMPAIGN);
        break;
    case SCREEN_MORE:
        open_screen(app, SCREEN_MENU);
        select_action(app, ITEM_MORE);
        break;
    case SCREEN_SETUP:
        save(app);
        open_screen(app, SCREEN_MORE);
        select_action(app, ITEM_SETUP);
        break;
    case SCREEN_PROGRESS:
        save(app);
        open_screen(app, SCREEN_MORE);
        select_action(app, ITEM_PROGRESS);
        break;
    case SCREEN_HELP:
        open_screen(app, SCREEN_MORE);
        select_action(app, ITEM_HELP);
        break;
    case SCREEN_SETTINGS:
        save(app);
        open_screen(app, SCREEN_MORE);
        select_action(app, ITEM_SETTINGS);
        break;
    case SCREEN_KEYS:
        save(app);
        open_screen(app, SCREEN_SETTINGS);
        select_action(app, ITEM_KEYS);
        break;
    case SCREEN_PAUSE:
        resume_game(app);
        break;
    case SCREEN_OVER:
        leave_game(app);
        break;
    case SCREEN_PLAYING:
        pause_game(app);
        break;
    }
}

static void activate(struct app *app, const struct menu_item *item)
{
    const enum menu_action action = item->action;

    play(app, SOUND_SELECT, 0);

    switch (action) {
    case ITEM_KEYS:
        open_screen(app, SCREEN_KEYS);
        break;
    case ITEM_BINDING:
        app->rebinding = item->binding;
        break;
    case ITEM_RESET_KEYS:
        keys_reset(&app->profile.settings.bindings);
        break;
    case ITEM_PLAY:
        launch_game(app, LAUNCH_FREE);
        break;
    case ITEM_CAMPAIGN:
        app->campaign_level = SDL_min(app->profile.campaign_completed, CAMPAIGN_LEVEL_COUNT - 1);
        open_screen(app, SCREEN_CAMPAIGN);
        break;
    case ITEM_START_LEVEL:
        launch_game(app, LAUNCH_CAMPAIGN);
        break;
    case ITEM_NEXT_LEVEL:
        app->campaign_level++;
        launch_game(app, LAUNCH_CAMPAIGN);
        break;
    case ITEM_DAILY:
        launch_game(app, LAUNCH_DAILY);
        break;
    case ITEM_MORE:
        open_screen(app, SCREEN_MORE);
        break;
    case ITEM_SETUP:
        open_screen(app, SCREEN_SETUP);
        break;
    case ITEM_PROGRESS:
        open_screen(app, SCREEN_PROGRESS);
        break;
    case ITEM_HELP:
        open_screen(app, SCREEN_HELP);
        break;
    case ITEM_SETTINGS:
        open_screen(app, SCREEN_SETTINGS);
        break;
    case ITEM_QUIT:
        app->quit_requested = true;
        break;
    case ITEM_BACK:
        go_back(app);
        break;
    case ITEM_RESUME:
        resume_game(app);
        break;
    case ITEM_RESTART:
        restart_game(app);
        break;
    case ITEM_MAIN_MENU:
        leave_game(app);
        break;
    default:
        change_option(app, action, 1);
        break;
    }
}

static void playing_command(struct app *app, enum command command)
{
    if (app->game.status != GAME_RUNNING) {
        return;
    }

    switch (command) {
    case COMMAND_UP:
    case COMMAND_RIGHT:
    case COMMAND_DOWN:
    case COMMAND_LEFT: {
        const int quarter_turns = app->layout.portrait ? 1 : 0;
        const enum direction direction = (enum direction)((command - COMMAND_UP + quarter_turns) % 4);

        if (direction != direction_opposite(app->game.direction) || app->game.turn_count > 0) {
            game_turn(&app->game, direction);
            app->waiting_for_input = false;
        }
        break;
    }
    case COMMAND_CONFIRM:
        if (app->waiting_for_input) {
            app->waiting_for_input = false;
        } else {
            pause_game(app);
        }
        break;
    case COMMAND_BACK:
    case COMMAND_PAUSE:
        pause_game(app);
        break;
    case COMMAND_RESTART:
        restart_game(app);
        break;
    }
}

static void menu_command(struct app *app, enum command command)
{
    struct menu menu;

    app_build_menu(app, &menu);

    const struct menu_item *item = &menu.items[app->selected];

    switch (command) {
    case COMMAND_UP:
        app->selected = cycle(app->selected, -1, menu.count);
        play(app, SOUND_MOVE, 0);
        break;
    case COMMAND_DOWN:
        app->selected = cycle(app->selected, 1, menu.count);
        play(app, SOUND_MOVE, 0);
        break;
    case COMMAND_LEFT:
    case COMMAND_RIGHT:
        if (item->adjustable) {
            change_option(app, item->action, command == COMMAND_LEFT ? -1 : 1);
        }
        break;
    case COMMAND_CONFIRM:
        activate(app, item);
        break;
    case COMMAND_BACK:
        go_back(app);
        break;
    case COMMAND_PAUSE:
        if (app->screen == SCREEN_PAUSE) {
            resume_game(app);
        }
        break;
    case COMMAND_RESTART:
        if (app->screen == SCREEN_PAUSE || app->screen == SCREEN_OVER) {
            restart_game(app);
        }
        break;
    }
}

static bool input_locked(const struct app *app)
{
    return app->screen == SCREEN_OVER && app->over_elapsed_ms < OVER_INPUT_LOCK_MS;
}

void app_command(struct app *app, enum command command)
{
    if (input_locked(app)) {
        return;
    }

    if (app->rebinding >= 0) {
        app->rebinding = -1;
        return;
    }

    if (app->screen == SCREEN_PLAYING) {
        playing_command(app, command);
    } else {
        menu_command(app, command);
    }
}

static int item_at(const struct menu *menu, int x, int y)
{
    const SDL_Point point = {x, y};

    for (int i = 0; i < menu->count; i++) {
        if (SDL_PointInRect(&point, &menu->items[i].rect)) {
            return i;
        }
    }

    return -1;
}

void app_pointer_move(struct app *app, int x, int y)
{
    struct menu menu;

    app_build_menu(app, &menu);

    const int index = item_at(&menu, x, y);

    if (index >= 0) {
        app->selected = index;
    }
}

void app_pointer_click(struct app *app, int x, int y)
{
    if (input_locked(app)) {
        return;
    }

    app->rebinding = -1;

    struct menu menu;

    app_build_menu(app, &menu);

    const int index = item_at(&menu, x, y);

    if (index < 0) {
        return;
    }

    const struct menu_item *item = &menu.items[index];

    app->selected = index;

    if (item->adjustable) {
        const bool left_half_of_value = x >= item->rect.x + item->rect.w / 2 && x < item->rect.x + item->rect.w * 3 / 4;

        change_option(app, item->action, left_half_of_value ? -1 : 1);
    } else {
        activate(app, item);
    }
}

void app_bind_key(struct app *app, SDL_Scancode key)
{
    if (key == SDL_SCANCODE_ESCAPE) {
        app->rebinding = -1;
        return;
    }

    if (!keys_assign(&app->profile.settings.bindings, (enum key_action)app->rebinding, key)) {
        toasts_push(&app->toasts, "This key cannot be changed");
        return;
    }

    app->rebinding = -1;
    play(app, SOUND_SELECT, 0);
    save(app);
}

void app_focus_lost(struct app *app)
{
    pause_game(app);
}

void app_focus_gained(struct app *app)
{
    music_set_active(&app->music, true);
}

void app_enter_background(struct app *app)
{
    music_set_active(&app->music, false);
    pause_game(app);
    app->touch.active = false;

    if (game_in_progress(app)) {
        keep_scores(app);
    }

    save(app);
}
