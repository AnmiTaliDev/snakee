// SPDX-License-Identifier: GPL-3.0-only
#include "storage.h"

#include <SDL3/SDL.h>

#include "theme.h"

void profile_reset(struct profile *profile)
{
    SDL_zerop(profile);
    profile->settings = (struct settings){
        .volume = 6,
        .smooth = true,
        .shake = true,
        .rumble = true,
        .mode = MODE_WRAP,
        .speed = SPEED_NORMAL,
    };
}

int *profile_record(struct profile *profile, enum game_mode mode, enum map_id map, enum game_speed speed)
{
    return &profile->records[mode][mode == MODE_MAZE ? map : 0][speed];
}

static bool in_range(int value, int count)
{
    return value >= 0 && value < count;
}

static void apply_setting(struct settings *settings, const char *key, int value)
{
    if (SDL_strcmp(key, "theme") == 0 && in_range(value, THEME_COUNT)) {
        settings->theme = value;
    } else if (SDL_strcmp(key, "volume") == 0 && in_range(value, VOLUME_MAX + 1)) {
        settings->volume = value;
    } else if (SDL_strcmp(key, "smooth") == 0) {
        settings->smooth = value != 0;
    } else if (SDL_strcmp(key, "shake") == 0) {
        settings->shake = value != 0;
    } else if (SDL_strcmp(key, "rumble") == 0) {
        settings->rumble = value != 0;
    } else if (SDL_strcmp(key, "fullscreen") == 0) {
        settings->fullscreen = value != 0;
    } else if (SDL_strcmp(key, "mode") == 0 && in_range(value, MODE_COUNT)) {
        settings->mode = (enum game_mode)value;
    } else if (SDL_strcmp(key, "map") == 0 && in_range(value, MAP_COUNT)) {
        settings->map = (enum map_id)value;
    } else if (SDL_strcmp(key, "speed") == 0 && in_range(value, SPEED_COUNT)) {
        settings->speed = (enum game_speed)value;
    }
}

static void apply_line(struct profile *profile, const char *line)
{
    int mode = 0;
    int map = 0;
    int speed = 0;
    int value = 0;
    char key[16];

    if (SDL_sscanf(line, "record %d %d %d %d", &mode, &map, &speed, &value) == 4) {
        if (in_range(mode, MODE_COUNT) && in_range(map, MAP_COUNT) && in_range(speed, SPEED_COUNT) && value > 0) {
            profile->records[mode][map][speed] = value;
        }
    } else if (SDL_sscanf(line, "%15s %d", key, &value) == 2) {
        apply_setting(&profile->settings, key, value);
    }
}

void profile_load(struct profile *profile, const char *path)
{
    profile_reset(profile);

    char *data = SDL_LoadFile(path, nullptr);

    if (data == nullptr) {
        return;
    }

    char *state = nullptr;

    for (char *line = SDL_strtok_r(data, "\n", &state); line != nullptr; line = SDL_strtok_r(nullptr, "\n", &state)) {
        apply_line(profile, line);
    }

    SDL_free(data);
}

static void write_profile(const struct profile *profile, SDL_IOStream *stream)
{
    const struct settings *settings = &profile->settings;

    SDL_IOprintf(stream, "theme %d\nvolume %d\n", settings->theme, settings->volume);
    SDL_IOprintf(stream, "smooth %d\nshake %d\nfullscreen %d\n", settings->smooth, settings->shake,
                 settings->fullscreen);
    SDL_IOprintf(stream, "rumble %d\n", settings->rumble);
    SDL_IOprintf(stream, "mode %d\nmap %d\nspeed %d\n", (int)settings->mode, (int)settings->map,
                 (int)settings->speed);

    for (int mode = 0; mode < MODE_COUNT; mode++) {
        for (int map = 0; map < MAP_COUNT; map++) {
            for (int speed = 0; speed < SPEED_COUNT; speed++) {
                if (profile->records[mode][map][speed] > 0) {
                    SDL_IOprintf(stream, "record %d %d %d %d\n", mode, map, speed,
                                 profile->records[mode][map][speed]);
                }
            }
        }
    }
}

bool profile_save(const struct profile *profile, const char *path)
{
    char temporary_path[4096];

    SDL_snprintf(temporary_path, sizeof(temporary_path), "%s.tmp", path);

    SDL_IOStream *stream = SDL_IOFromFile(temporary_path, "w");

    if (stream == nullptr) {
        return false;
    }

    write_profile(profile, stream);

    const bool written = SDL_GetIOStatus(stream) != SDL_IO_STATUS_ERROR;

    if (!SDL_CloseIO(stream) || !written) {
        return false;
    }

    return SDL_RenamePath(temporary_path, path);
}
