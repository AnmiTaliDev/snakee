// SPDX-License-Identifier: GPL-3.0-only
#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "config.h"
#include "render.h"

struct app {
    SDL_Window *window;
    SDL_Renderer *renderer;
};

static struct app app_state;

static void toggle_fullscreen(SDL_Window *window)
{
    const bool is_fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;

    if (!SDL_SetWindowFullscreen(window, !is_fullscreen)) {
        SDL_Log("Failed to toggle fullscreen: %s", SDL_GetError());
    }
}

static SDL_AppResult handle_key(struct app *app, const SDL_KeyboardEvent *key)
{
    if (key->repeat) {
        return SDL_APP_CONTINUE;
    }

    switch (key->scancode) {
    case SDL_SCANCODE_ESCAPE:
        return SDL_APP_SUCCESS;
    case SDL_SCANCODE_F11:
        toggle_fullscreen(app->window);
        return SDL_APP_CONTINUE;
    default:
        return SDL_APP_CONTINUE;
    }
}

SDL_AppResult SDL_AppInit(void **appstate, [[maybe_unused]] int argc, [[maybe_unused]] char *argv[])
{
    struct app *app = &app_state;

    *appstate = app;
    SDL_SetAppMetadata("snakee", SNAKEE_VERSION, nullptr);

    if (!SDL_Init(SDL_INIT_VIDEO)) {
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

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_QUIT:
        return SDL_APP_SUCCESS;
    case SDL_EVENT_KEY_DOWN:
        return handle_key(appstate, &event->key);
    default:
        return SDL_APP_CONTINUE;
    }
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    struct app *app = appstate;

    render_frame(app->renderer);
    SDL_RenderPresent(app->renderer);

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit([[maybe_unused]] void *appstate, [[maybe_unused]] SDL_AppResult result)
{
}
