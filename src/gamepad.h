// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

#include "app.h"

enum rumble {
    RUMBLE_EAT,
    RUMBLE_BONUS,
    RUMBLE_BITE,
    RUMBLE_DIE,
    RUMBLE_COUNT,
};

void gamepad_handle_event(struct app *app, const SDL_Event *event);
void gamepad_update(struct app *app, int elapsed_ms);
void gamepad_rumble(const struct app *app, enum rumble rumble);
const char *gamepad_button_name(const struct app *app, SDL_GamepadButton button);
