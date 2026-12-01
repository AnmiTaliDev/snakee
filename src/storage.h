// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "campaign.h"
#include "game.h"
#include "goals.h"
#include "keys.h"
#include "progress.h"

static constexpr int VOLUME_MAX = 10;

struct settings {
    int theme;
    int skin;
    int volume;
    int music;
    bool smooth;
    bool shake;
    bool rumble;
    bool fullscreen;
    bool countdown;
    struct key_bindings bindings;
    enum game_mode mode;
    enum map_id map;
    enum game_speed speed;
};

struct profile {
    struct settings settings;
    int records[MODE_COUNT][MAP_COUNT][SPEED_COUNT];
    struct stats stats;
    struct daily daily;
    int campaign_completed;
    struct goals goals;
};

void profile_reset(struct profile *profile);
int *profile_record(struct profile *profile, enum game_mode mode, enum map_id map, enum game_speed speed);
void profile_load(struct profile *profile, const char *path);
bool profile_save(const struct profile *profile, const char *path);
