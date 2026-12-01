// SPDX-License-Identifier: GPL-3.0-only
#include "input.h"

#include "gamepad.h"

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
        app->using_gamepad = false;
        SDL_HideCursor();
        app_command(app, command);
    }
}

static void handle_mouse_button(struct app *app, SDL_Event *event)
{
    app->using_gamepad = false;
    SDL_ConvertEventToRenderCoordinates(app->renderer, event);

    if (event->button.button == SDL_BUTTON_LEFT) {
        app_pointer_click(app, (int)event->button.x, (int)event->button.y);
    } else if (event->button.button == SDL_BUTTON_RIGHT && app->screen != SCREEN_MENU) {
        app_command(app, COMMAND_BACK);
    }
}

void input_handle_event(struct app *app, SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_KEY_DOWN:
        handle_key(app, &event->key);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        app->using_gamepad = false;
        SDL_ShowCursor();
        SDL_ConvertEventToRenderCoordinates(app->renderer, event);
        app_pointer_move(app, (int)event->motion.x, (int)event->motion.y);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        handle_mouse_button(app, event);
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
    case SDL_EVENT_WINDOW_MINIMIZED:
        app_focus_lost(app);
        break;
    default:
        gamepad_handle_event(app, event);
        break;
    }
}
