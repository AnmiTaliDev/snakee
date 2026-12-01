// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_scancode.h>

enum key_action {
    KEY_ACTION_UP,
    KEY_ACTION_RIGHT,
    KEY_ACTION_DOWN,
    KEY_ACTION_LEFT,
    KEY_ACTION_PAUSE,
    KEY_ACTION_RESTART,
    KEY_ACTION_COUNT,
};

struct key_bindings {
    SDL_Scancode keys[KEY_ACTION_COUNT];
};

void keys_reset(struct key_bindings *bindings);
bool keys_reserved(SDL_Scancode key);
bool keys_valid(const struct key_bindings *bindings);
int keys_action(const struct key_bindings *bindings, SDL_Scancode key);
bool keys_assign(struct key_bindings *bindings, enum key_action action, SDL_Scancode key);
const char *key_action_name(enum key_action action);
