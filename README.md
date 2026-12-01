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

W, A, S, D, P, and R can be changed in the settings. The other keys are fixed.

Menus also work with the mouse. The right button goes back.
Gamepads can be connected at any time, and the one used last is active.
On-screen hints follow the last used device.
Vibration can be turned off in the settings.
The game pauses when the window loses focus or the active gamepad is disconnected.
Resuming waits for input, or counts down if enabled in the settings.

## Acknowledgments

- [Silkscreen](https://github.com/googlefonts/silkscreen) font, [SIL Open Font License 1.1](assets/fonts/OFL.txt)

## License

[GNU General Public License v3.0 only](LICENSE)
