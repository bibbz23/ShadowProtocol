# Shadow Protocol

Games Engineering (SET09121). A top-down stealth prototype built on the university Lab 9 engine. This source archive includes SFML 2.6.2 and Box2D 3.1.1 at the versions present in the supplied project. It does not include Git history, generated build files or a Windows installer.

## Build from a fresh extraction

Open the `shadow-protocol` directory in VS Code. Use the Microsoft C/C++ and CMake Tools extensions if desired. CMake 3.22 or later is required by the bundled Box2D; CMake 3.31 is a suitable choice. For a Git clone rather than this ZIP, run `git submodule update --init --recursive` first.

### macOS

Install Apple's command line tools (`xcode-select --install`) and CMake. Run in the project root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/bin/shadow_protocol
```

### Windows 11 x64

Install Visual Studio 2022 Build Tools with the Desktop development with C++ workload and CMake. Use a Developer PowerShell or the VS Code terminal:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
.\build\bin\Release\shadow_protocol.exe
```

Keep the `shadow_levels` and `shadow_assets` folders and any runtime DLLs beside the executable. CMake copies the game maps and font when building. The original lab demo is retained but disabled by default; use `-DSHADOW_BUILD_LAB_DEMO=ON` if needed for reference. Do not delete engine or dependency directories.

### Headless tests (no graphics dependencies)

```sh
cmake -S shadow_protocol/tests -B build-world -DCMAKE_BUILD_TYPE=Release
cmake --build build-world --config Release --parallel 4
ctest --test-dir build-world -C Release --output-on-failure
```

### Windows installer

Install NSIS (https://nsis.sourceforge.io), build Release, then run from the project root:

```powershell
cpack --config build/CPackConfig.cmake -C Release -G NSIS
```

This gives `build/installer/ShadowProtocol-1.0.0-win64.exe`. It installs the game, adds Start menu and desktop shortcuts, and writes `Uninstall.exe` plus an Add/Remove Programs entry. Use `-G ZIP` for a portable archive instead.

SFML and Box2D are linked statically on Windows, so the only dll the game needs is `openal32.dll`, which SFML uses for audio. The build copies it beside the exe and the installer includes it, along with the MSVC runtime. Only the game is packaged, not the SFML and Box2D development files.

`.github/workflows/windows.yml` builds, tests and packages on Windows for every push, and uploads the installer and zip as a build artifact.

## Play

Use arrow keys and Enter in the menu. Loading Bay unlocks Server Wing after a successful extraction. The settings menu supports keyboard rebinding, reset, three resolutions and windowed/fullscreen modes. Escape returns from a mission to the menu. Default controls: WASD move, Shift sprint, C crouch, E interact, right mouse or F throw, P pause, R restart. Default controller mapping (device 0) uses left stick movement, buttons 5/4 sprint/crouch, 0 interact, 2 throw, 3 restart, 7 pause, 1 return to menu; U/R axes aim where available, otherwise use movement direction. Device mappings vary and need physical testing. Options are saved to `~/ShadowProtocol/settings.txt` on macOS or `%APPDATA%/ShadowProtocol/settings.txt` on Windows. Settings are not stored in the source archive. For direct mission testing, append `server-wing` or `loading-bay` to the launch command.

## Integration notes

The supplied snapshot did not include the completed teammate AI and interface systems. This revision includes a standalone implementation in `Security.hpp/.cpp` plus a small menu, HUD and input settings layer. These are integration candidates, not a replacement for teammates' contributions without their review. Existing WorldScene callbacks, mission and feedback APIs remain available. If integrating a separate AI system, disable the standalone security updates and noise subscription together; do not run two competing guard controllers. Review changes to `engine/game_system.*` (event forwarding, scene lifetime and frame cap) with the team. Existing original lab code remains available.

## Credits and validation

The engine comes from ENU Games Engineering Lab 9, https://github.com/ENU-Games-Engineering/lab_9. SFML and Box2D retain their bundled licenses (`lib/SFML/license.md`, `lib/box2d/LICENSE`). The Roboto Mono font was already supplied with the lab resources; verify the original font distribution and include its appropriate licence/credit for release. The sound effects and music in `resources/audio` came from Pixabay and are used under the Pixabay content licence, which asks for no attribution. The project has been developed with AI assistance; declare actual use in accordance with the coursework rules. See `VERIFICATION.md` for checks performed and remaining work. This is a development source archive, not a certified finished submission.
