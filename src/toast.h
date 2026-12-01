// SPDX-License-Identifier: GPL-3.0-only
#pragma once

static constexpr int TOAST_CAPACITY = 6;
static constexpr int TOAST_LENGTH = 48;

struct toasts {
    char messages[TOAST_CAPACITY][TOAST_LENGTH];
    int count;
    int left_ms;
};

void toasts_push(struct toasts *toasts, const char *message);
void toasts_update(struct toasts *toasts, int elapsed_ms);
const char *toasts_current(const struct toasts *toasts);
