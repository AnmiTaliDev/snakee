// SPDX-License-Identifier: GPL-3.0-only
#include "keys.h"

void keys_reset(struct key_bindings *bindings)
{
    *bindings = (struct key_bindings){{
        SDL_SCANCODE_W,
        SDL_SCANCODE_D,
        SDL_SCANCODE_S,
        SDL_SCANCODE_A,
        SDL_SCANCODE_P,
        SDL_SCANCODE_R,
    }};
}

bool keys_reserved(SDL_Scancode key)
{
    switch (key) {
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_SPACE:
    case SDL_SCANCODE_ESCAPE:
    case SDL_SCANCODE_BACKSPACE:
    case SDL_SCANCODE_F11:
        return true;
    default:
        return false;
    }
}

int keys_action(const struct key_bindings *bindings, SDL_Scancode key)
{
    for (int action = 0; action < KEY_ACTION_COUNT; action++) {
        if (bindings->keys[action] == key) {
            return action;
        }
    }

    return -1;
}

bool keys_valid(const struct key_bindings *bindings)
{
    for (int action = 0; action < KEY_ACTION_COUNT; action++) {
        const SDL_Scancode key = bindings->keys[action];

        if (key <= SDL_SCANCODE_UNKNOWN || key >= SDL_SCANCODE_COUNT || keys_reserved(key)
            || keys_action(bindings, key) != action) {
            return false;
        }
    }

    return true;
}

bool keys_assign(struct key_bindings *bindings, enum key_action action, SDL_Scancode key)
{
    if (key == SDL_SCANCODE_UNKNOWN || keys_reserved(key)) {
        return false;
    }

    const int owner = keys_action(bindings, key);

    if (owner >= 0) {
        bindings->keys[owner] = bindings->keys[action];
    }

    bindings->keys[action] = key;
    return true;
}

const char *key_action_name(enum key_action action)
{
    static const char *const names[KEY_ACTION_COUNT] = {"Up", "Right", "Down", "Left", "Pause", "Restart"};

    return names[action];
}
