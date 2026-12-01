// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "game.h"

void hazards_place(struct game *game);
void hazards_update(struct game *game, int elapsed_ms);
bool hazards_portal_exit(const struct game *game, struct cell entry, struct cell *exit_portal);
bool hazards_portal_at(const struct game *game, struct cell cell);
bool hazards_mover_at(const struct game *game, struct cell cell);
