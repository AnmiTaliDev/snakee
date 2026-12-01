# snakee

Pixel art snake game with several modes and bonuses, built with SDL3.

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

## Modes

| Mode     | Rules                                       |
|----------|---------------------------------------------|
| Classic  | Walls kill. No bonuses.                     |
| No walls | The edges wrap around.                      |
| Maze     | Four fixed maps and a random one.           |
| Zen      | No death. Biting yourself cuts the tail.    |
| Sprint   | 60 seconds to score as much as possible.    |

Best scores are stored separately for each mode, speed, and maze map.

## Bonuses

Bonuses appear in No walls, Maze, and Sprint.

| Bonus  | Effect                              |
|--------|-------------------------------------|
| Gold   | Extra points                        |
| Slow   | Slower snake                        |
| Ghost  | Pass through edges, blocks and tail |
| Cut    | Shorter snake                       |
| Double | Double points                       |

## Controls

| Action     | Keyboard         | Gamepad            |
|------------|------------------|--------------------|
| Turn       | Arrows, WASD     | D-pad, left stick  |
| Confirm    | Enter, Space     | South              |
| Pause      | Space, P, Esc    | Start              |
| Back       | Esc, Backspace   | East               |
| Restart    | R                | North              |
| Fullscreen | F11              |                    |

Menus also work with the mouse. The right button goes back.
Gamepads can be connected at any time, and the one used last is active.
On-screen hints follow the last used device.
Vibration can be turned off in the settings.
The game pauses when the active gamepad is disconnected.
The game pauses when the window loses focus.

## Acknowledgments

- [Silkscreen](https://github.com/googlefonts/silkscreen) font, [SIL Open Font License 1.1](assets/fonts/OFL.txt)

## License

[GNU General Public License v3.0 only](LICENSE)
