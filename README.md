# Librio

![Librio cover artwork](assets/artwork/librio-cover.svg)

Librio is a 2D platformer about traversing levels, facing enemies, collecting
coins, and reaching the flag at the end of each course.

## How to Play

Download the package for your operating system and extract the entire ZIP.
Keep the `assets/` folder next to the executable:

- **Windows:** run `librio.exe`.
- **Linux:** run `./librio` from the extracted folder.

## Controls

| Action | Controls |
| --- | --- |
| Navigate menus | Arrow keys or `WASD` |
| Select | `Enter` or `Space` |
| Move | `A`/`D` or Left/Right |
| Jump | `Space`, `W`, or Up |
| Pause or resume | `Esc`; press `Enter` or `Esc` to resume |
| Return to menu | `M` |

After clearing a level, press `Enter` to continue. After the third level,
`Enter` returns to the menu. On game over, press `Enter` to restart or `M` to
return to the menu. To quit, select **QUIT** from the main menu or press `Esc`
while in the menu.

## About the Game

- Three levels with platforms, blocks, pipes, coins, and flags.
- Movement with acceleration, gravity, collision, and variable-height jumps.
- Enemies, lives, damage, respawning, and a mushroom that makes the player grow.
- Score, HUD, horizontal camera, pause, victory, and game-over screens.
- Music and sound effects synthesized at runtime.

The original art and sound effects are procedurally generated. The game does
not require external audio files.

## Development

Librio is made with C11 and raylib. To build it, install CMake 3.16 or later,
a C11 compiler, and raylib available through CMake or `pkg-config`.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/librio
```

To create a ZIP package for distribution, configure a Release build and use
CPack:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build --parallel
cpack --config build/CPackConfig.cmake -B build/packages
```

On Windows with Visual Studio, build with `cmake --build build --config
Release`, then create the package with `cpack --config build/CPackConfig.cmake
-C Release -B build/packages`. Packages are created in `build/packages/`.
Build separately for each operating system you plan to distribute. This
project does not produce a browser version.

The code in this project is licensed under the MIT License. See [LICENSE](LICENSE).

Repository: <https://github.com/KaykeRagoso/Librio>
