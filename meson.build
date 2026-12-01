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

executable(
  'snakee',
  files('src/main.c', 'src/render.c'),
  dependencies: sdl3,
  c_args: '-DSNAKEE_VERSION="' + meson.project_version() + '"',
  install: true,
)
