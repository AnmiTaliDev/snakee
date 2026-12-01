// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

struct app;

struct touch {
    bool active;
    bool moved;
    int screen;
    SDL_FingerID finger;
    SDL_FPoint anchor;
};

void touch_handle_event(struct app *app, SDL_Event *event);
