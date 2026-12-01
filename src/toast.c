// SPDX-License-Identifier: GPL-3.0-only
#include "toast.h"

#include <SDL3/SDL_stdinc.h>

static constexpr int TOAST_DURATION_MS = 2200;

void toasts_push(struct toasts *toasts, const char *message)
{
    if (toasts->count == TOAST_CAPACITY) {
        return;
    }

    if (toasts->count == 0) {
        toasts->left_ms = TOAST_DURATION_MS;
    }

    SDL_strlcpy(toasts->messages[toasts->count++], message, TOAST_LENGTH);
}

void toasts_update(struct toasts *toasts, int elapsed_ms)
{
    if (toasts->count == 0) {
        return;
    }

    toasts->left_ms -= elapsed_ms;

    if (toasts->left_ms <= 0) {
        toasts->count--;
        SDL_memmove(toasts->messages[0], toasts->messages[1], sizeof(toasts->messages[0]) * (size_t)toasts->count);
        toasts->left_ms = TOAST_DURATION_MS;
    }
}

const char *toasts_current(const struct toasts *toasts)
{
    return toasts->count > 0 ? toasts->messages[0] : nullptr;
}
