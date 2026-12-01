// SPDX-License-Identifier: GPL-3.0-only
#pragma once

static constexpr int SCREEN_WIDTH = 480;
static constexpr int SCREEN_HEIGHT = 270;
static constexpr int WINDOW_SCALE = 3;

static constexpr int CELL_SIZE = 12;
static constexpr int FIELD_COLUMNS = 32;
static constexpr int FIELD_ROWS = 20;
static constexpr int FIELD_CELLS = FIELD_COLUMNS * FIELD_ROWS;
static constexpr int FIELD_WIDTH = FIELD_COLUMNS * CELL_SIZE;
static constexpr int FIELD_HEIGHT = FIELD_ROWS * CELL_SIZE;
static constexpr int FIELD_X = (SCREEN_WIDTH - FIELD_WIDTH) / 2;
static constexpr int FIELD_Y = 22;

static constexpr int START_COLUMN = 8;
static constexpr int START_ROW = 10;
static constexpr int START_LENGTH = 4;
