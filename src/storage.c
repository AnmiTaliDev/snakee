// SPDX-License-Identifier: GPL-3.0-only
#include "storage.h"

#include <SDL3/SDL.h>

#include "theme.h"

void profile_reset(struct profile *profile)
{
    SDL_zerop(profile);
    profile->settings = (struct settings){
        .volume = 6,
        .music = 4,
        .smooth = true,
        .shake = true,
        .rumble = true,
        .mode = MODE_WRAP,
        .speed = SPEED_NORMAL,
    };
    goals_reset(&profile->goals);
    keys_reset(&profile->settings.bindings);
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
    } else if (SDL_strcmp(key, "skin") == 0 && in_range(value, SKIN_COUNT)) {
        settings->skin = value;
    } else if (SDL_strcmp(key, "volume") == 0 && in_range(value, VOLUME_MAX + 1)) {
        settings->volume = value;
    } else if (SDL_strcmp(key, "music") == 0 && in_range(value, VOLUME_MAX + 1)) {
        settings->music = value;
    } else if (SDL_strcmp(key, "smooth") == 0) {
        settings->smooth = value != 0;
    } else if (SDL_strcmp(key, "shake") == 0) {
        settings->shake = value != 0;
    } else if (SDL_strcmp(key, "rumble") == 0) {
        settings->rumble = value != 0;
    } else if (SDL_strcmp(key, "countdown") == 0) {
        settings->countdown = value != 0;
    } else if (SDL_strcmp(key, "fullscreen") == 0) {
        settings->fullscreen = value != 0;
    } else if (SDL_strcmp(key, "mode") == 0 && in_range(value, MODE_FREE_COUNT)) {
        settings->mode = (enum game_mode)value;
    } else if (SDL_strcmp(key, "map") == 0 && in_range(value, MAP_COUNT)) {
        settings->map = (enum map_id)value;
    } else if (SDL_strcmp(key, "speed") == 0 && in_range(value, SPEED_COUNT)) {
        settings->speed = (enum game_speed)value;
    }
}

static Uint64 *stats_field(struct stats *stats, const char *key)
{
    if (SDL_strcmp(key, "play_time_ms") == 0) {
        return &stats->play_time_ms;
    }

    if (SDL_strcmp(key, "foods") == 0) {
        return &stats->foods;
    }

    if (SDL_strcmp(key, "bonuses") == 0) {
        return &stats->bonuses;
    }

    if (SDL_strcmp(key, "portals") == 0) {
        return &stats->portals;
    }

    if (SDL_strcmp(key, "runners") == 0) {
        return &stats->runners;
    }

    if (SDL_strcmp(key, "total_score") == 0) {
        return &stats->total_score;
    }

    if (SDL_strcmp(key, "longest") == 0) {
        return &stats->longest;
    }

    return SDL_strcmp(key, "best_combo") == 0 ? &stats->best_combo : nullptr;
}

static bool apply_stat(struct stats *stats, const char *line)
{
    int mode = 0;
    unsigned long long value = 0;
    char key[16];

    if (SDL_sscanf(line, "runs %d %llu", &mode, &value) == 2) {
        if (in_range(mode, MODE_COUNT)) {
            stats->runs[mode] = value;
        }

        return true;
    }

    if (SDL_sscanf(line, "stat %15s %llu", key, &value) == 2) {
        Uint64 *field = stats_field(stats, key);

        if (field != nullptr) {
            *field = value;
        }

        return true;
    }

    return false;
}

static bool apply_goals(struct goals *goals, const char *line)
{
    struct goals parsed = *goals;
    struct mission *missions = parsed.missions;
    unsigned int achievements = 0;

    if (SDL_sscanf(line, "achievements %u", &achievements) == 1) {
        goals->achievements = achievements & ((1u << ACHIEVEMENT_COUNT) - 1);
        return true;
    }

    if (SDL_sscanf(line, "missions %d %d %d %d %d %d %d %d", &parsed.missions_completed, &parsed.next_mission,
                   &missions[0].index, &missions[0].tier, &missions[1].index, &missions[1].tier, &missions[2].index,
                   &missions[2].tier)
        == 8) {
        if (goals_valid(&parsed)) {
            *goals = parsed;
        }

        return true;
    }

    return false;
}

static bool apply_binding(struct key_bindings *bindings, const char *line)
{
    int action = 0;
    int key = 0;

    if (SDL_sscanf(line, "key %d %d", &action, &key) != 2) {
        return false;
    }

    if (in_range(action, KEY_ACTION_COUNT) && in_range(key, SDL_SCANCODE_COUNT)) {
        bindings->keys[action] = (SDL_Scancode)key;
    }

    return true;
}

static void apply_line(struct profile *profile, const char *line)
{
    int mode = 0;
    int map = 0;
    int speed = 0;
    int value = 0;
    char key[16];

    if (apply_stat(&profile->stats, line) || apply_goals(&profile->goals, line)
        || apply_binding(&profile->settings.bindings, line)) {
        return;
    }

    if (SDL_sscanf(line, "campaign %d", &value) == 1) {
        if (in_range(value, CAMPAIGN_LEVEL_COUNT + 1)) {
            profile->campaign_completed = value;
        }

        return;
    }

    struct daily daily = {};

    if (SDL_sscanf(line, "daily %d %d %d", &daily.day, &daily.best, &daily.days_played) == 3) {
        profile->daily = daily;
        return;
    }

    if (SDL_sscanf(line, "record %d %d %d %d", &mode, &map, &speed, &value) == 4) {
        if (in_range(mode, MODE_COUNT) && in_range(map, MAP_COUNT) && in_range(speed, SPEED_COUNT) && value > 0) {
            profile->records[mode][map][speed] = value;
        }
    } else if (SDL_sscanf(line, "%15s %d", key, &value) == 2) {
        apply_setting(&profile->settings, key, value);
    }
}

static void lock_unearned_rewards(struct profile *profile)
{
    const int stars = goals_stars(&profile->goals);

    if (theme_stars(profile->settings.theme) > stars) {
        profile->settings.theme = 0;
    }

    if (skin_stars(profile->settings.skin) > stars) {
        profile->settings.skin = SKIN_PLAIN;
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
    lock_unearned_rewards(profile);

    if (!keys_valid(&profile->settings.bindings)) {
        keys_reset(&profile->settings.bindings);
    }
}

static void write_profile(const struct profile *profile, SDL_IOStream *stream)
{
    const struct settings *settings = &profile->settings;

    SDL_IOprintf(stream, "theme %d\nskin %d\nvolume %d\n", settings->theme, settings->skin, settings->volume);
    SDL_IOprintf(stream, "smooth %d\nshake %d\nfullscreen %d\n", settings->smooth, settings->shake,
                 settings->fullscreen);
    SDL_IOprintf(stream, "music %d\n", settings->music);
    SDL_IOprintf(stream, "rumble %d\ncountdown %d\n", settings->rumble, settings->countdown);

    for (int action = 0; action < KEY_ACTION_COUNT; action++) {
        SDL_IOprintf(stream, "key %d %d\n", action, (int)settings->bindings.keys[action]);
    }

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

static void write_goals(const struct goals *goals, SDL_IOStream *stream)
{
    const struct mission *missions = goals->missions;

    SDL_IOprintf(stream, "achievements %u\n", (unsigned int)goals->achievements);
    SDL_IOprintf(stream, "missions %d %d %d %d %d %d %d %d\n", goals->missions_completed, goals->next_mission,
                 missions[0].index, missions[0].tier, missions[1].index, missions[1].tier, missions[2].index,
                 missions[2].tier);
}

static void write_stats(const struct stats *stats, SDL_IOStream *stream)
{
    const struct {
        const char *key;
        Uint64 value;
    } fields[] = {
        {"play_time_ms", stats->play_time_ms}, {"foods", stats->foods},     {"bonuses", stats->bonuses},
        {"total_score", stats->total_score},   {"longest", stats->longest}, {"best_combo", stats->best_combo},
        {"portals", stats->portals},           {"runners", stats->runners},
    };

    for (int i = 0; i < (int)SDL_arraysize(fields); i++) {
        SDL_IOprintf(stream, "stat %s %" SDL_PRIu64 "\n", fields[i].key, fields[i].value);
    }

    for (int mode = 0; mode < MODE_COUNT; mode++) {
        SDL_IOprintf(stream, "runs %d %" SDL_PRIu64 "\n", mode, stats->runs[mode]);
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
    write_stats(&profile->stats, stream);
    write_goals(&profile->goals, stream);
    SDL_IOprintf(stream, "campaign %d\n", profile->campaign_completed);
    SDL_IOprintf(stream, "daily %d %d %d\n", profile->daily.day, profile->daily.best, profile->daily.days_played);

    const bool written = SDL_GetIOStatus(stream) != SDL_IO_STATUS_ERROR;

    if (!SDL_CloseIO(stream) || !written) {
        return false;
    }

    return SDL_RenamePath(temporary_path, path);
}
