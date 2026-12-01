// SPDX-License-Identifier: GPL-3.0-only
#include "vibration.h"

static const char *const PHONE_VIBRATOR_NAME = "VIBRATOR_SERVICE";

static SDL_Haptic *open_phone_vibrator(void)
{
    int count = 0;
    SDL_HapticID *ids = SDL_GetHaptics(&count);
    SDL_Haptic *haptic = nullptr;

    for (int i = 0; ids != nullptr && i < count && haptic == nullptr; i++) {
        const char *name = SDL_GetHapticNameForID(ids[i]);

        if (name != nullptr && SDL_strcmp(name, PHONE_VIBRATOR_NAME) == 0) {
            haptic = SDL_OpenHaptic(ids[i]);
        }
    }

    SDL_free(ids);
    return haptic;
}

void vibration_init(struct vibration *vibration)
{
    if (!SDL_InitSubSystem(SDL_INIT_HAPTIC)) {
        SDL_Log("Vibration is unavailable: %s", SDL_GetError());
        return;
    }

    vibration->haptic = open_phone_vibrator();

    if (vibration->haptic != nullptr && !SDL_InitHapticRumble(vibration->haptic)) {
        SDL_Log("Vibration is unavailable: %s", SDL_GetError());
        SDL_CloseHaptic(vibration->haptic);
        vibration->haptic = nullptr;
    }
}

void vibration_quit(struct vibration *vibration)
{
    if (vibration->haptic != nullptr) {
        SDL_CloseHaptic(vibration->haptic);
        vibration->haptic = nullptr;
    }
}

void vibration_play(const struct vibration *vibration, float strength, Uint32 duration_ms)
{
    if (vibration->haptic != nullptr && !SDL_PlayHapticRumble(vibration->haptic, strength, duration_ms)) {
        SDL_Log("Failed to vibrate: %s", SDL_GetError());
    }
}
