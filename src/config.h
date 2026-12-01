// SPDX-License-Identifier: GPL-3.0-only
#pragma once

constexpr int SCREEN_WIDTH = 480;
constexpr int SCREEN_HEIGHT = 270;
constexpr int WINDOW_SCALE = 3;

constexpr int CELL_SIZE = 12;
constexpr int FIELD_COLUMNS = 32;
constexpr int FIELD_ROWS = 20;
constexpr int FIELD_CELLS = FIELD_COLUMNS * FIELD_ROWS;
constexpr int FIELD_WIDTH = FIELD_COLUMNS * CELL_SIZE;
constexpr int FIELD_HEIGHT = FIELD_ROWS * CELL_SIZE;
constexpr int FIELD_X = (SCREEN_WIDTH - FIELD_WIDTH) / 2;
constexpr int FIELD_Y = 22;

constexpr int START_COLUMN = 8;
constexpr int START_ROW = 10;
constexpr int START_LENGTH = 4;
