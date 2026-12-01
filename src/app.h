// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

#include "audio.h"
#include "effects.h"
#include "game.h"
#include "layout.h"
#include "menu.h"
#include "music.h"
#include "storage.h"
#include "text.h"
#include "toast.h"
#include "touch.h"
#include "vibration.h"

enum command {
    COMMAND_UP,
    COMMAND_RIGHT,
    COMMAND_DOWN,
    COMMAND_LEFT,
    COMMAND_CONFIRM,
    COMMAND_BACK,
    COMMAND_PAUSE,
    COMMAND_RESTART,
};

enum launch {
    LAUNCH_FREE,
    LAUNCH_DAILY,
    LAUNCH_CAMPAIGN,
};

struct app {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Gamepad *gamepad;
    int stick_direction;
    bool using_gamepad;
    struct layout layout;
    struct touch touch;
    struct vibration vibration;

    struct text text;
    struct audio audio;
    struct music music;
    struct effects effects;
    struct profile profile;
    char save_path[4096];

    enum screen screen;
    int selected;
    int page;
    bool quit_requested;

    struct game game;
    enum launch launch;
    int run_day;
    int campaign_level;
    bool waiting_for_input;
    int countdown_ms;
    int rebinding;
    int held_command;
    int held_ms;
    int over_elapsed_ms;
    int record_at_start;
    bool run_recorded;
    bool mission_locked[MISSION_SLOTS];
    struct toasts toasts;
    Uint64 time_ms;
};

void app_init(struct app *app);
void app_quit(struct app *app);
void app_update(struct app *app, int elapsed_ms);
void app_command(struct app *app, enum command command);
void app_pointer_move(struct app *app, int x, int y);
void app_pointer_click(struct app *app, int x, int y);
void app_focus_lost(struct app *app);
void app_focus_gained(struct app *app);
void app_enter_background(struct app *app);
void app_resize(struct app *app);
void app_bind_key(struct app *app, SDL_Scancode key);
void app_toggle_fullscreen(struct app *app);
void app_build_menu(const struct app *app, struct menu *menu);
int app_today(void);
