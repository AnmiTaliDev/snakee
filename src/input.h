// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL.h>

#include "app.h"

void input_handle_event(struct app *app, SDL_Event *event);
