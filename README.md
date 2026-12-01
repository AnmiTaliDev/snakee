# snakee

Pixel art snake game with a campaign, daily runs, and bonuses, built with SDL3.

## Dependencies

- C compiler with C23 and `#embed` support (GCC 15 or Clang 19, or newer)
- Meson 1.4 or newer
- Ninja
- SDL3 3.2 or newer
- SDL3_ttf 3.2 or newer

## Build

```sh
meson setup build
meson compile -C build
meson test -C build
./build/snakee
```

## Install

To install for the current user:

```sh
meson setup build --prefix="$HOME/.local" --reconfigure
meson install -C build
```

This installs the binary, the application menu entry, the icon, and the license texts.
The binary directory (`~/.local/bin`) must be in `PATH` for the menu entry to work.

## Android

The APK is built for `arm64-v8a` and runs on Android 8.0 or newer.

Requirements:

- JDK 21
- Gradle 9.9
- Android Gradle Plugin 9.5.2, downloaded by Gradle
- Android SDK platform 36, NDK 28.2.13676358 and CMake 3.22.1
- Source trees of SDL 3.4.18 and SDL3_ttf 3.2.2, including `external/freetype`

Gradle finds the SDK through `ANDROID_HOME`. Build the debug APK and install it on a connected device:

```sh
gradle -p android :app:assembleDebug -Psdl3.dir=/path/to/SDL -Psdl3ttf.dir=/path/to/SDL_ttf
adb install -r android/app/build/outputs/apk/debug/app-debug.apk
```

## Modes

| Mode     | Rules                                                |
|----------|------------------------------------------------------|
| Classic  | Walls kill. No bonuses.                              |
| No walls | The edges wrap around. Bonuses.                      |
| Maze     | Four fixed maps and a random one. Bonuses.           |
| Zen      | No death. Biting yourself cuts the tail.             |
| Sprint   | 60 seconds to score as much as possible. Bonuses.    |
| Chaos    | Portals, patrols, runaway food, and bonuses.         |
| Daily    | A new map and set of mechanics every day.            |
| Campaign | Twelve levels with goals, unlocked one after another.|

Best scores are stored separately for each mode, speed, and maze map.
The daily run also keeps the best score of the current day.

## Arena

| Object        | Effect                                  |
|---------------|-----------------------------------------|
| Portal        | Leads to its twin                       |
| Patrol        | Moving block, deadly to run into        |
| Runaway food  | Moves away from the snake, double points|

## Bonuses

| Bonus  | Effect                              |
|--------|-------------------------------------|
| Gold   | Extra points                        |
| Slow   | Slower snake                        |
| Ghost  | Pass through edges, blocks and tail |
| Cut    | Shorter snake                       |
| Double | Double points                       |

## Progress

Three missions are active at a time. There are also 14 achievements.
Each completed mission or achievement gives a star. Stars unlock themes and snake skins.
Zen runs do not count for missions or single-run achievements.

## Controls

| Action     | Keyboard             | Gamepad            |
|------------|----------------------|--------------------|
| Turn       | Arrows, WASD         | D-pad, left stick  |
| Confirm    | Enter, Space         | South              |
| Pause      | Space, P, Esc        | Start              |
| Back       | Esc, Backspace       | East               |
| Restart    | R                    | North              |
| Fullscreen | F11                  |                    |

On a touch screen, swipe anywhere to turn. One swipe can make several turns while the finger stays down.
The pause button is next to the field, and menu items are chosen with a tap.
On Android, the system back gesture works as Back, and the game pauses when it goes to the background.

When the window is much taller than it is wide, the screens switch to a portrait layout.
The field is shown turned by a quarter turn, so best scores are shared between both layouts.

W, A, S, D, P, and R can be changed in the settings. The other keys are fixed.

Menus also work with the mouse. The right button goes back.
Gamepads can be connected at any time, and the one used last is active.
On-screen hints follow the last used device.
Vibration can be turned off in the settings.
The game pauses when the window loses focus or the active gamepad is disconnected.
Resuming waits for input, or counts down if enabled in the settings.

## Acknowledgments

- [Silkscreen](https://github.com/googlefonts/silkscreen) font, [SIL Open Font License 1.1](assets/fonts/OFL.txt)
- [SDL](https://github.com/libsdl-org/SDL) and [SDL_ttf](https://github.com/libsdl-org/SDL_ttf), zlib license
- The Android APK includes [FreeType](https://freetype.org). Portions of this software are copyright The FreeType Project.

## License

[GNU General Public License v3.0 only](LICENSE)
