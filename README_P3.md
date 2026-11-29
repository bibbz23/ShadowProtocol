# Shadow Protocol P3

## Run the mission

From the repository root on macOS, build and run the game and tests.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target shadow_protocol shadow_world_tests shadow_mission_tests
ctest --test-dir build --output-on-failure
./build/bin/shadow_protocol
```

For Visual Studio 2022 on Windows 11 x64, use a Developer PowerShell.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug --target shadow_protocol shadow_world_tests shadow_mission_tests
ctest --test-dir build -C Debug --output-on-failure
.\build\bin\Debug\shadow_protocol.exe
```

The executable loads the copied greybox by default. To load the latest source map after editing it, pass `shadow_protocol/levels/greybox.txt` as an argument.

## Manual checks

1. Move the cyan player with WASD. Walk onto the dark green extraction tile, one tile down and right of spawn. The mission should stay active.
2. Leave the yellow keycard on the floor for now. Approach the pink door in the centre wall, one row below the brown pair of crates on your side. Press E. The title should say a keycard is required, and the closed door should stop movement.
3. Return to the top corridor. Approach the yellow square and press E. The square should disappear and the title should change to the drive objective.
4. Return to the door and press E to unlock and open it. Stand in the doorway and press E again to check that it stays open. The arrow keys still move the placeholder guard, which you can also place in the doorway to check the same rule.
5. Cross the door and approach the purple square to the east. Press E to take the encrypted drive. Extraction should turn bright green and the title should say to reach it.
6. Press P and try moving. Press P again to resume. Return through the door and step onto the bright green tile near spawn. The title should read “Mission complete” and movement and interaction should stop.
7. Press R. Check that the player and guard return to spawn, the door is closed and pink again, both pickups are back, and extraction is dark green. R can also restart a paused run.

The automated tests exercise the timer and the catch-to-loss transition. The guard in the greybox is still a manual placeholder. A live loss occurs when an AI entity calls the catch interface.

## Level and integration interfaces

- **Level setup.** The loader accepts `K` for a keycard, `L` for an initially locked door, `V` for an encrypted drive and `X` for one extraction zone. `D` remains a regular door. Each pickup type present is required by default. Pass `shadow::MissionRequirements{true, false}` as the second argument to `WorldScene` for a keycard-only objective. A single reusable keycard credential opens the locked doors in a level. Extraction triggers when the player body overlaps the zone and all required pickups have been acquired.
- **Michael.** Call `WorldScene::reportPlayerCaught()` from the enemy update. Update the guard rectangles returned by `guardBodies()` so that door occupancy checks use live bodies. Register a callback via `setEnemyResetCallback()` to clear AI state or resynchronise enemy entities after restart. The scene restores guard bodies before invoking the callback. Read the bodies again after restart because rebuilding the vector can invalidate references to its elements.
- **Anthony.** Read `WorldScene::missionStatus()` for the objective enum, elapsed seconds, inventory, extraction readiness, outcome and pause flag. Extraction readiness means the required pickups have been collected and an extraction zone exists. Use the outcome to determine whether the run can still finish. `lastInteraction()` reports the latest E-action result, including the reason a door refused to open or close. Use `setMissionPaused(bool)` and `restartMission()` for pause and retry actions. The window title and coloured shapes provide greybox feedback.

The mission clock counts focused, unpaused active frame time, including elapsed time beyond the movement catch-up cap. Movement still runs at 60 Hz. The scene skips movement and entity updates after a terminal outcome and continues rendering so the last state stays visible. Mission rules and timer tests run without SFML or Box2D via the standalone CMake project in `shadow_protocol/tests`.
