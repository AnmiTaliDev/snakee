// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <SDL3/SDL_stdinc.h>

#include "rules.h"

static constexpr int CAMPAIGN_LEVEL_COUNT = 12;

struct game_setup setup_campaign(int level);
const char *campaign_level_name(int level);
void campaign_goal_text(const struct rules *rules, char *buffer, size_t size);
