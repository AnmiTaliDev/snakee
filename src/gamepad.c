// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad.h"

#include "vibration.h"

static constexpr int STICK_PRESS_THRESHOLD = 18000;
static constexpr int STICK_RELEASE_THRESHOLD = 12000;
static constexpr int STICK_NEUTRAL = -1;
static constexpr int HOLD_NONE = -1;
static constexpr int HOLD_DELAY_MS = 400;
static constexpr int HOLD_INTERVAL_MS = 110;

struct pulse {
    Uint16 low;
    Uint16 high;
    Uint32 duration_ms;
};

static const struct pulse PULSES[RUMBLE_COUNT] = {
    [RUMBLE_EAT] = {0x0000, 0x3000, 40},
    [RUMBLE_BONUS] = {0x3000, 0x5000, 90},
    [RUMBLE_BITE] = {0x6000, 0x4000, 150},
    [RUMBLE_DIE] = {0xc000, 0x8000, 350},
};

void gamepad_rumble(const struct app *app, enum rumble rumble)
{
    const struct pulse *pulse = &PULSES[rumble];

    if (!app->profile.settings.rumble) {
        return;
    }

    if (app->using_gamepad) {
        SDL_RumbleGamepad(app->gamepad, pulse->low, pulse->high, pulse->duration_ms);
    } else {
        vibration_play(&app->vibration, (float)SDL_max(pulse->low, pulse->high) / (float)SDL_MAX_UINT16,
                       pulse->duration_ms);
    }
}

static const char *position_name(SDL_GamepadButton button)
{
    switch (button) {
    case SDL_GAMEPAD_BUTTON_SOUTH:
        return "South";
    case SDL_GAMEPAD_BUTTON_EAST:
        return "East";
    case SDL_GAMEPAD_BUTTON_NORTH:
        return "North";
    default:
        return "West";
    }
}

const char *gamepad_button_name(const struct app *app, SDL_GamepadButton button)
{
    switch (SDL_GetGamepadButtonLabel(app->gamepad, button)) {
    case SDL_GAMEPAD_BUTTON_LABEL_A:
        return "A";
    case SDL_GAMEPAD_BUTTON_LABEL_B:
        return "B";
    case SDL_GAMEPAD_BUTTON_LABEL_X:
        return "X";
    case SDL_GAMEPAD_BUTTON_LABEL_Y:
        return "Y";
    case SDL_GAMEPAD_BUTTON_LABEL_CROSS:
        return "Cross";
    case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE:
        return "Circle";
    case SDL_GAMEPAD_BUTTON_LABEL_SQUARE:
        return "Square";
    case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE:
        return "Triangle";
    case SDL_GAMEPAD_BUTTON_LABEL_UNKNOWN:
        break;
    }

    return position_name(button);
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

static void hold(struct app *app, int command)
{
    app->held_command = command;
    app->held_ms = 0;
}

void gamepad_update(struct app *app, int elapsed_ms)
{
    if (app->held_command == HOLD_NONE) {
        return;
    }

    app->held_ms += elapsed_ms;

    if (app->held_ms >= HOLD_DELAY_MS) {
        app->held_ms -= HOLD_INTERVAL_MS;

        if (app->screen != SCREEN_PLAYING) {
            app_command(app, (enum command)app->held_command);
        }
    }
}

static void use_gamepad(struct app *app, SDL_JoystickID id)
{
    SDL_Gamepad *gamepad = SDL_GetGamepadFromID(id);

    if (gamepad != app->gamepad) {
        app->gamepad = gamepad;
        app->stick_direction = STICK_NEUTRAL;
    }

    app->using_gamepad = true;
    SDL_HideCursor();
}

static void add_gamepad(struct app *app, SDL_JoystickID id)
{
    SDL_Gamepad *gamepad = SDL_OpenGamepad(id);

    if (gamepad == nullptr) {
        SDL_Log("Failed to open gamepad: %s", SDL_GetError());
        return;
    }

    if (app->gamepad == nullptr) {
        app->gamepad = gamepad;
        app->stick_direction = STICK_NEUTRAL;
    }
}

static void remove_gamepad(struct app *app, SDL_JoystickID id)
{
    SDL_Gamepad *gamepad = SDL_GetGamepadFromID(id);

    if (gamepad == nullptr) {
        return;
    }

    if (gamepad == app->gamepad) {
        if (app->using_gamepad) {
            app_focus_lost(app);
        }

        app->gamepad = nullptr;
        app->using_gamepad = false;
        hold(app, HOLD_NONE);
    }

    SDL_CloseGamepad(gamepad);
}

static void handle_button(struct app *app, const SDL_GamepadButtonEvent *button)
{
    enum command command;

    use_gamepad(app, button->which);

    if (!button_command(button->button, &command)) {
        return;
    }

    if (command <= COMMAND_LEFT) {
        hold(app, command);
    }

    if (command != COMMAND_BACK || app->screen != SCREEN_MENU) {
        app_command(app, command);
    }
}

static void handle_button_release(struct app *app, const SDL_GamepadButtonEvent *button)
{
    enum command command;

    if (button_command(button->button, &command) && (int)command == app->held_command) {
        hold(app, HOLD_NONE);
    }
}

static int stick_direction(int x, int y, int previous)
{
    if (previous != STICK_NEUTRAL) {
        const struct cell offset = direction_offset((enum direction)previous);
        const int along = x * offset.x + y * offset.y;
        const int across = SDL_abs(x * offset.y) + SDL_abs(y * offset.x);

        if (along > STICK_RELEASE_THRESHOLD && across * 4 <= along * 5) {
            return previous;
        }
    }

    if (SDL_abs(x) >= SDL_abs(y)) {
        if (SDL_abs(x) <= STICK_PRESS_THRESHOLD) {
            return STICK_NEUTRAL;
        }

        return x > 0 ? DIRECTION_RIGHT : DIRECTION_LEFT;
    }

    if (SDL_abs(y) <= STICK_PRESS_THRESHOLD) {
        return STICK_NEUTRAL;
    }

    return y > 0 ? DIRECTION_DOWN : DIRECTION_UP;
}

static void handle_axis(struct app *app, const SDL_GamepadAxisEvent *axis)
{
    if (axis->axis != SDL_GAMEPAD_AXIS_LEFTX && axis->axis != SDL_GAMEPAD_AXIS_LEFTY) {
        return;
    }

    SDL_Gamepad *gamepad = SDL_GetGamepadFromID(axis->which);

    if (gamepad == nullptr) {
        return;
    }

    const bool active = gamepad == app->gamepad;
    const int previous = active ? app->stick_direction : STICK_NEUTRAL;
    const int direction = stick_direction(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX),
                                          SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY), previous);

    if (direction == previous) {
        return;
    }

    if (direction == STICK_NEUTRAL) {
        app->stick_direction = STICK_NEUTRAL;
        hold(app, HOLD_NONE);
        return;
    }

    use_gamepad(app, axis->which);
    app->stick_direction = direction;
    hold(app, COMMAND_UP + direction);
    app_command(app, (enum command)(COMMAND_UP + direction));
}

void gamepad_handle_event(struct app *app, const SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_GAMEPAD_ADDED:
        add_gamepad(app, event->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        remove_gamepad(app, event->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        handle_button(app, &event->gbutton);
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        handle_button_release(app, &event->gbutton);
        break;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        handle_axis(app, &event->gaxis);
        break;
    default:
        break;
    }
}
