// SPDX-License-Identifier: GPL-3.0-only
#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "app.h"
#include "config.h"
#include "gamepad.h"
#include "input.h"
#include "ui.h"

static constexpr int MAXIMUM_FRAME_MS = 50;
static constexpr int HIDDEN_DELAY_MS = 50;

static struct app app_state;
static Uint64 last_ticks;

SDL_AppResult SDL_AppInit(void **appstate, [[maybe_unused]] int argc, [[maybe_unused]] char *argv[])
{
    struct app *app = &app_state;

    *appstate = app;
    SDL_SetAppMetadata("snakee", SNAKEE_VERSION, "dev.anmitali.snakee");

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("snakee", SCREEN_WIDTH * WINDOW_SCALE, SCREEN_HEIGHT * WINDOW_SCALE,
                                     SDL_WINDOW_RESIZABLE, &app->window, &app->renderer)) {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_SetRenderLogicalPresentation(app->renderer, SCREEN_WIDTH, SCREEN_HEIGHT,
                                          SDL_LOGICAL_PRESENTATION_INTEGER_SCALE)) {
        SDL_Log("Failed to set logical presentation: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_SetWindowMinimumSize(app->window, SCREEN_WIDTH, SCREEN_HEIGHT);

    if (!SDL_SetRenderVSync(app->renderer, 1)) {
        SDL_Log("Failed to enable vsync: %s", SDL_GetError());
    }

    if (!text_init(&app->text, app->renderer)) {
        SDL_Log("Failed to load font: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    app_init(app);
    last_ticks = SDL_GetTicks();

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    struct app *app = appstate;

    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }

    input_handle_event(app, event);

    return app->quit_requested ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    struct app *app = appstate;
    const Uint64 now = SDL_GetTicks();
    const int elapsed_ms = (int)SDL_min(now - last_ticks, (Uint64)MAXIMUM_FRAME_MS);

    last_ticks = now;
    gamepad_update(app, elapsed_ms);
    app_update(app, elapsed_ms);
    ui_draw(app);
    SDL_RenderPresent(app->renderer);

    if ((SDL_GetWindowFlags(app->window) & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN)) != 0) {
        SDL_Delay(HIDDEN_DELAY_MS);
    }

    return app->quit_requested ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, [[maybe_unused]] SDL_AppResult result)
{
    struct app *app = appstate;

    app_quit(app);
    text_quit(&app->text);
}
