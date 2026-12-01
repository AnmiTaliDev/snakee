// SPDX-License-Identifier: GPL-3.0-only
#include "input.h"

static constexpr int STICK_THRESHOLD = 18000;
static constexpr int STICK_NEUTRAL = -1;

static void go_back_within_game(struct app *app)
{
    if (app->screen != SCREEN_MENU) {
        app_command(app, COMMAND_BACK);
    }
}

static bool key_command(SDL_Scancode scancode, enum command *command)
{
    switch (scancode) {
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_W:
        *command = COMMAND_UP;
        return true;
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_D:
        *command = COMMAND_RIGHT;
        return true;
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_S:
        *command = COMMAND_DOWN;
        return true;
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_A:
        *command = COMMAND_LEFT;
        return true;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_SPACE:
        *command = COMMAND_CONFIRM;
        return true;
    case SDL_SCANCODE_ESCAPE:
    case SDL_SCANCODE_BACKSPACE:
        *command = COMMAND_BACK;
        return true;
    case SDL_SCANCODE_P:
        *command = COMMAND_PAUSE;
        return true;
    case SDL_SCANCODE_R:
        *command = COMMAND_RESTART;
        return true;
    default:
        return false;
    }
}

static bool button_command(Uint8 button, enum command *command)
{
    switch (button) {
    case SDL_GAMEPAD_BUTTON_DPAD_UP:
        *command = COMMAND_UP;
        return true;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
        *command = COMMAND_RIGHT;
        return true;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        *command = COMMAND_DOWN;
        return true;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
        *command = COMMAND_LEFT;
        return true;
    case SDL_GAMEPAD_BUTTON_SOUTH:
        *command = COMMAND_CONFIRM;
        return true;
    case SDL_GAMEPAD_BUTTON_EAST:
        *command = COMMAND_BACK;
        return true;
    case SDL_GAMEPAD_BUTTON_START:
        *command = COMMAND_PAUSE;
        return true;
    case SDL_GAMEPAD_BUTTON_NORTH:
        *command = COMMAND_RESTART;
        return true;
    default:
        return false;
    }
}

static void handle_key(struct app *app, const SDL_KeyboardEvent *key)
{
    if (key->scancode == SDL_SCANCODE_F11) {
        if (!key->repeat) {
            app_toggle_fullscreen(app);
        }
        return;
    }

    enum command command;

    if (!key_command(key->scancode, &command)) {
        return;
    }

    const bool repeatable = command <= COMMAND_LEFT && app->screen != SCREEN_PLAYING;

    if (!key->repeat || repeatable) {
        SDL_HideCursor();
        app_command(app, command);
    }
}

static void handle_stick(struct app *app)
{
    const int x = SDL_GetGamepadAxis(app->gamepad, SDL_GAMEPAD_AXIS_LEFTX);
    const int y = SDL_GetGamepadAxis(app->gamepad, SDL_GAMEPAD_AXIS_LEFTY);
    int direction = STICK_NEUTRAL;

    if (SDL_abs(x) > STICK_THRESHOLD && SDL_abs(x) >= SDL_abs(y)) {
        direction = x > 0 ? COMMAND_RIGHT : COMMAND_LEFT;
    } else if (SDL_abs(y) > STICK_THRESHOLD) {
        direction = y > 0 ? COMMAND_DOWN : COMMAND_UP;
    }

    if (direction != app->stick_direction) {
        app->stick_direction = direction;

        if (direction != STICK_NEUTRAL) {
            app_command(app, (enum command)direction);
        }
    }
}

static void add_gamepad(struct app *app, SDL_JoystickID id)
{
    if (app->gamepad != nullptr) {
        return;
    }

    app->gamepad = SDL_OpenGamepad(id);
    app->stick_direction = STICK_NEUTRAL;

    if (app->gamepad == nullptr) {
        SDL_Log("Failed to open gamepad: %s", SDL_GetError());
    }
}

static void remove_gamepad(struct app *app, SDL_JoystickID id)
{
    if (app->gamepad != nullptr && SDL_GetGamepadID(app->gamepad) == id) {
        SDL_CloseGamepad(app->gamepad);
        app->gamepad = nullptr;
        app_focus_lost(app);
    }
}

static void handle_mouse_button(struct app *app, SDL_Event *event)
{
    SDL_ConvertEventToRenderCoordinates(app->renderer, event);

    if (event->button.button == SDL_BUTTON_LEFT) {
        app_pointer_click(app, (int)event->button.x, (int)event->button.y);
    } else if (event->button.button == SDL_BUTTON_RIGHT) {
        go_back_within_game(app);
    }
}

void input_handle_event(struct app *app, SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
        handle_key(app, &event->key);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        SDL_ShowCursor();
        SDL_ConvertEventToRenderCoordinates(app->renderer, event);
        app_pointer_move(app, (int)event->motion.x, (int)event->motion.y);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        handle_mouse_button(app, event);
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        add_gamepad(app, event->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        remove_gamepad(app, event->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
        enum command command;

        if (!button_command(event->gbutton.button, &command)) {
            break;
        }

        if (command == COMMAND_BACK) {
            go_back_within_game(app);
        } else {
            app_command(app, command);
        }
        break;
    }
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        if (app->gamepad != nullptr && event->gaxis.which == SDL_GetGamepadID(app->gamepad)) {
            handle_stick(app);
        }
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
    case SDL_EVENT_WINDOW_MINIMIZED:
        app_focus_lost(app);
        break;
    default:
        break;
    }
}
