// SPDX-License-Identifier: GPL-3.0-only
#include "input.h"

#include "gamepad.h"

static bool fixed_command(SDL_Scancode scancode, enum command *command)
{
    switch (scancode) {
    case SDL_SCANCODE_UP:
        *command = COMMAND_UP;
        return true;
    case SDL_SCANCODE_RIGHT:
        *command = COMMAND_RIGHT;
        return true;
    case SDL_SCANCODE_DOWN:
        *command = COMMAND_DOWN;
        return true;
    case SDL_SCANCODE_LEFT:
        *command = COMMAND_LEFT;
        return true;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_SPACE:
        *command = COMMAND_CONFIRM;
        return true;
    case SDL_SCANCODE_ESCAPE:
    case SDL_SCANCODE_BACKSPACE:
    case SDL_SCANCODE_AC_BACK:
        *command = COMMAND_BACK;
        return true;
    default:
        return false;
    }
}

static bool key_command(const struct key_bindings *bindings, SDL_Scancode scancode, enum command *command)
{
    static const enum command commands[KEY_ACTION_COUNT] = {
        COMMAND_UP, COMMAND_RIGHT, COMMAND_DOWN, COMMAND_LEFT, COMMAND_PAUSE, COMMAND_RESTART,
    };

    if (fixed_command(scancode, command)) {
        return true;
    }

    const int action = keys_action(bindings, scancode);

    if (action < 0) {
        return false;
    }

    *command = commands[action];
    return true;
}

static void handle_key(struct app *app, const SDL_KeyboardEvent *key)
{
    if (key->scancode == SDL_SCANCODE_F11) {
        if (!key->repeat) {
            app_toggle_fullscreen(app);
        }
        return;
    }

    app->using_gamepad = false;

    if (app->rebinding >= 0) {
        if (!key->repeat) {
            app_bind_key(app, key->scancode);
        }
        return;
    }

    enum command command;

    if (!key_command(&app->profile.settings.bindings, key->scancode, &command)) {
        return;
    }

    const bool repeatable = command <= COMMAND_LEFT && app->screen != SCREEN_PLAYING;

    if (!key->repeat || repeatable) {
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
        if (event->motion.which == SDL_TOUCH_MOUSEID) {
            break;
        }

        app->using_gamepad = false;
        SDL_ShowCursor();
        SDL_ConvertEventToRenderCoordinates(app->renderer, event);
        app_pointer_move(app, (int)event->motion.x, (int)event->motion.y);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event->button.which != SDL_TOUCH_MOUSEID) {
            handle_mouse_button(app, event);
        }
        break;
    case SDL_EVENT_FINGER_DOWN:
    case SDL_EVENT_FINGER_MOTION:
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
        touch_handle_event(app, event);
        break;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        app_resize(app);
        break;
    case SDL_EVENT_WILL_ENTER_BACKGROUND:
    case SDL_EVENT_TERMINATING:
        app_enter_background(app);
        break;
    case SDL_EVENT_DID_ENTER_FOREGROUND:
        app_focus_gained(app);
        break;
    case SDL_EVENT_RENDER_DEVICE_RESET:
        text_quit(&app->text);

        if (!text_init(&app->text, app->renderer)) {
            SDL_Log("Failed to reload font: %s", SDL_GetError());
        }
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
    case SDL_EVENT_WINDOW_MINIMIZED:
        music_set_active(&app->music, false);
        app_focus_lost(app);
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        app_focus_gained(app);
        break;
    default:
        gamepad_handle_event(app, event);
        break;
    }
}
