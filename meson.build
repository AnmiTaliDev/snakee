# SPDX-License-Identifier: GPL-3.0-only
project(
  'snakee',
  'c',
  version: '0.1.0',
  license: 'GPL-3.0-only',
  meson_version: '>=1.4.0',
  default_options: ['c_std=c23', 'warning_level=3', 'buildtype=debugoptimized'],
)

sdl3 = dependency('sdl3', version: '>=3.2.0')
sdl3_ttf = dependency('sdl3-ttf', version: '>=3.2.0')
math = meson.get_compiler('c').find_library('m', required: false)

core = static_library(
  'snakee-core',
  files('src/campaign.c', 'src/game.c', 'src/goals.c', 'src/hazards.c', 'src/keys.c', 'src/level.c', 'src/progress.c', 'src/rules.c', 'src/storage.c', 'src/theme.c'),
  dependencies: sdl3,
)

executable(
  'snakee',
  files(
    'src/app.c',
    'src/app_goals.c',
    'src/audio.c',
    'src/draw.c',
    'src/effects.c',
    'src/gamepad.c',
    'src/input.c',
    'src/layout.c',
    'src/main.c',
    'src/menu.c',
    'src/music.c',
    'src/render.c',
    'src/text.c',
    'src/toast.c',
    'src/touch.c',
    'src/ui.c',
    'src/ui_campaign.c',
    'src/ui_progress.c',
    'src/ui_widgets.c',
    'src/vibration.c',
  ),
  c_args: '-DSNAKEE_VERSION="' + meson.project_version() + '"',
  link_with: core,
  dependencies: [sdl3, sdl3_ttf, math],
  install: true,
)

install_data(
  'data/dev.anmitali.snakee.desktop',
  install_dir: get_option('datadir') / 'applications',
)
install_data(
  'data/dev.anmitali.snakee.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps',
)
install_data(
  'LICENSE',
  'assets/fonts/OFL.txt',
  rename: ['LICENSE', 'Silkscreen-OFL.txt'],
  install_dir: get_option('datadir') / 'licenses' / 'snakee',
)

test_game = executable(
  'test_game',
  files('tests/test_game.c'),
  include_directories: include_directories('src'),
  link_with: core,
  dependencies: sdl3,
)

test('game', test_game, workdir: meson.current_build_dir())
