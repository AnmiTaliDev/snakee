# SPDX-License-Identifier: GPL-3.0-only
cmake_minimum_required(VERSION 3.22)
project(snakee LANGUAGES C)

set(SNAKEE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")

set(SDL_SHARED ON)
set(SDL_STATIC OFF)
set(SDL_TEST_LIBRARY OFF)
add_subdirectory("${SNAKEE_SDL3_SOURCE}" sdl3 EXCLUDE_FROM_ALL)

set(BUILD_SHARED_LIBS OFF)
set(SDLTTF_VENDORED ON)
set(SDLTTF_HARFBUZZ OFF)
set(SDLTTF_PLUTOSVG OFF)
set(SDLTTF_SAMPLES OFF)
set(SDLTTF_INSTALL OFF)
add_subdirectory("${SNAKEE_SDL3_TTF_SOURCE}" sdl3_ttf EXCLUDE_FROM_ALL)

set(font "${SNAKEE_ROOT}/assets/fonts/Silkscreen-Regular.ttf")
set(generated "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(READ "${font}" font_hex HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," font_bytes "${font_hex}")
file(WRITE "${generated}/font_data.inc" "${font_bytes}\n")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${font}")

set(sources
    app.c
    app_goals.c
    audio.c
    campaign.c
    draw.c
    effects.c
    game.c
    gamepad.c
    goals.c
    hazards.c
    input.c
    keys.c
    layout.c
    level.c
    main.c
    menu.c
    music.c
    progress.c
    render.c
    rules.c
    storage.c
    text.c
    theme.c
    toast.c
    touch.c
    ui.c
    ui_campaign.c
    ui_progress.c
    ui_widgets.c
    vibration.c
)
list(TRANSFORM sources PREPEND "${SNAKEE_ROOT}/src/")

add_library(main SHARED ${sources})
target_compile_options(main PRIVATE -std=c23 -Wall -Wextra)
target_compile_definitions(main PRIVATE SNAKEE_VERSION="${SNAKEE_VERSION}" SNAKEE_GENERATED_FONT)
target_include_directories(main PRIVATE "${generated}")
target_link_libraries(main PRIVATE SDL3_ttf::SDL3_ttf SDL3::SDL3 m)
