// SPDX-License-Identifier: GPL-3.0-only
#include "touch.h"

#include "app.h"

static constexpr float SWIPE_DISTANCE = 12.0f;
static constexpr int PAUSE_BUTTON_REACH = 8;

static void press(struct app *app, const SDL_TouchFingerEvent *finger)
{
    if (app->touch.active) {
        return;
    }

    app->touch = (struct touch){
        .active = true,
        .screen = app->screen,
        .finger = finger->fingerID,
        .anchor = {finger->x, finger->y},
    };

    if (app->screen != SCREEN_PLAYING) {
        app_pointer_move(app, (int)finger->x, (int)finger->y);
    }
}

static void drag(struct app *app, const SDL_TouchFingerEvent *finger)
{
    const float x = finger->x - app->touch.anchor.x;
    const float y = finger->y - app->touch.anchor.y;

    if (SDL_fabsf(x) < SWIPE_DISTANCE && SDL_fabsf(y) < SWIPE_DISTANCE) {
        return;
    }

    app->touch.moved = true;
    app->touch.anchor = (SDL_FPoint){finger->x, finger->y};

    if (app->screen != SCREEN_PLAYING || app->touch.screen != SCREEN_PLAYING) {
        return;
    }

    if (SDL_fabsf(x) > SDL_fabsf(y)) {
        app_command(app, x > 0.0f ? COMMAND_RIGHT : COMMAND_LEFT);
    } else {
        app_command(app, y > 0.0f ? COMMAND_DOWN : COMMAND_UP);
    }
}

static bool on_pause_button(const struct app *app, int x, int y)
{
    const SDL_Rect button = layout_pause_button(&app->layout);
    const SDL_Rect reach = {
        button.x - PAUSE_BUTTON_REACH,
        button.y - PAUSE_BUTTON_REACH,
        button.w + PAUSE_BUTTON_REACH * 2,
        button.h + PAUSE_BUTTON_REACH * 2,
    };
    const SDL_Point point = {x, y};

    return SDL_PointInRect(&point, &reach);
}

static void tap(struct app *app, int x, int y)
{
    if (app->screen != SCREEN_PLAYING) {
        app_pointer_click(app, x, y);
    } else if (on_pause_button(app, x, y)) {
        app_command(app, COMMAND_PAUSE);
    } else if (app->waiting_for_input) {
        app_command(app, COMMAND_CONFIRM);
    }
}

static void release(struct app *app, const SDL_TouchFingerEvent *finger)
{
    app->touch.active = false;

    if (!app->touch.moved && app->touch.screen == (int)app->screen) {
        tap(app, (int)finger->x, (int)finger->y);
    }
}

void touch_handle_event(struct app *app, SDL_Event *event)
{
    app->layout.touch = true;
    app->using_gamepad = false;
    SDL_ConvertEventToRenderCoordinates(app->renderer, event);

    if (event->type == SDL_EVENT_FINGER_DOWN) {
        press(app, &event->tfinger);
        return;
    }

    if (!app->touch.active || event->tfinger.fingerID != app->touch.finger) {
        return;
    }

    if (event->type == SDL_EVENT_FINGER_MOTION) {
        drag(app, &event->tfinger);
    } else if (event->type == SDL_EVENT_FINGER_UP) {
        release(app, &event->tfinger);
    } else {
        app->touch.active = false;
    }
}
