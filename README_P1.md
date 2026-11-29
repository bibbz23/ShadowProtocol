# Shadow Protocol – P1 (Lab 9 / VS Code)

This package is an overlay for the ENU Games Engineering Lab 9 repository, not a replacement for the practical engine. The original lab code and dependency submodules are not included. The new scene uses the lab's GameSystem, Scene and Renderer; its own AABB world handles collision. The original AI example remains available as a separate CMake executable. The lab's A* and AI examples are retained for Michael to adapt, but are not wired into the new scene yet.

## 1. Install tools

Windows: install Git, VS Code, Microsoft C/C++ and CMake Tools extensions, Visual Studio 2022 Build Tools (Desktop development with C++, MSVC x64 and Windows SDK), and CMake 3.x (3.31 is a reasonable choice because older lab dependencies may not configure under CMake 4). On macOS, install Git, CMake 3.x and Xcode Command Line Tools (`xcode-select --install`). Windows 11 x64 remains the assessed delivery platform; test there even if you develop on macOS.

## 2. Create a private group repository

Create an empty **private** repository named `shadow-protocol` on GitHub. Do not initialize it with a README or license. Invite Michael and Anthony under Settings > Collaborators. Do not use a public fork. Follow the module's rules on sharing the coursework and practical source only with authorized group members.

Clone the university project using a terminal:

```sh
 git clone --recurse-submodules https://github.com/ENU-Games-Engineering/lab_9.git shadow-protocol
 cd shadow-protocol
 git remote rename origin upstream
 git remote add origin https://github.com/YOUR-USERNAME/shadow-protocol.git
 git push -u origin main
```

Replace `YOUR-USERNAME` with the owner of the new private repository. This preserves the university history and pinned SFML and Box2D versions. If you already have a group repo, use it instead of creating another and agree how to add the lab baseline.

## 3. Apply the P1 overlay

From the cloned `shadow-protocol` folder, run `git switch -c luke/p1-world`.

Extract this ZIP in a separate directory. Copy its `shadow_protocol/`, `.vscode/`, and `README_P1.md` into the cloned repo root. If a `.vscode/` folder already exists, merge the settings rather than overwrite teammates' work. Append the two lines from `APPEND_TO_ROOT_CMAKELISTS.txt` to the original Lab 9 root `CMakeLists.txt` (do not replace the lab's original file). Add the entries in `GITIGNORE_ADDITIONS.txt` to a root `.gitignore` file. Do not copy the ZIP or the two instruction-only text files into the repo.

The root should contain both `engine/` and `shadow_protocol/`, as well as `lib/`, `tile_level_loader/`, `CMakeLists.txt`, `.gitmodules`, and the lab's other source files.

## 4. Build in VS Code

Open the cloned root folder in VS Code. Install the recommended extensions. On Windows, open the Developer PowerShell for VS 2022 (or launch VS Code from it). In VS Code's terminal at the repository root:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug --target shadow_protocol shadow_world_tests shadow_mission_tests
ctest --test-dir build -C Debug --output-on-failure
.\build\bin\Debug\shadow_protocol.exe
```

On macOS (compiler and platform dependencies permitting):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target shadow_protocol shadow_world_tests shadow_mission_tests
ctest --test-dir build --output-on-failure
./build/bin/shadow_protocol
```

Alternatively use CMake Tools: CMake: Select a Kit, CMake: Configure, choose `shadow_protocol` as the launch target, then CMake: Build and CMake: Run Without Debugging. Do not choose the original `ai_decision` target for the new game. If the dependencies are missing, run `git submodule update --init --recursive`. If CMake reports an incompatible old minimum version, use CMake 3.31 instead of 4.x; do not randomly upgrade the pinned libraries. The exact runtime directory depends on your generator. The build copies `greybox.txt` beside the executable in `shadow_levels/` when linking; after map-only edits, pass the source map explicitly (e.g. `./build/bin/shadow_protocol shadow_protocol/levels/greybox.txt`).

## 5. Check movement and collision in the running game

The default greybox now exercises P3. See [the P3 mission guide](README_P3.md) for that route. To reproduce the original world checks below, pass `shadow_protocol/tests/p1_world.txt` to the executable.

- WASD moves the player. Hold Shift to sprint or Ctrl to crouch. Ctrl takes precedence when both are held. Arrow keys move the first guard placeholder.
- Press E near the door to open or close it. The player must be within 24 world pixels of the door's bounds with a clear path to the door's centre. Holding E performs one interaction.
- R: reset actors and close doors; Esc: exit using the lab's existing window loop.
- Grey walls, brown crates and yellow closed door block movement. Green open door allows passage.
- Guard becomes orange if its center-to-center line of sight to the player is unobstructed; red otherwise. This is NOT full guard detection or AI.
- Try to close a door while an actor overlaps it; it should remain open. Try movement against each obstacle and along a wall; both actors should stop or slide correctly.

The map is a text greybox, 20 x 11 tiles, 32 pixels each. `#` wall, `C` crate, `D` door, `.` floor, `P` player spawn, `G` guard spawn. Positions are in world pixels and spawn positions are centres. The scene simulates movement at 60 Hz.

## 6. Publish your branch after testing

```sh
 git status
 git add CMakeLists.txt .gitignore .vscode shadow_protocol README_P1.md
 git diff --cached --stat
 git commit -m "Add Shadow Protocol P1 world and lab scene"
 git push -u origin luke/p1-world
```

Open a pull request on GitHub from `luke/p1-world` to `main`. Describe AI assistance and the actual test results. Ask Michael and Anthony to review, then merge once the integrated build and manual checks pass. Do not commit build folders or change submodule pins without agreement.

After accepting invitations and once the pull request has been merged, both colleagues can run:

```sh
 git clone --recurse-submodules https://github.com/YOUR-USERNAME/shadow-protocol.git
 cd shadow-protocol
```

Michael: `git switch -c michael/a1-guards`. Anthony: `git switch -c anthony/u1-menus`. Use separate branches and pull requests. Before creating later branches, update main (`git switch main` then `git pull --ff-only`).

## 7. Technical handoff

`shadow_protocol/include/shadow/World.hpp` is the common API. `WorldScene` owns the active `shadow::World`, player AABB and guard AABBs. `world.move()` clips motion on X then Y; `world.blocked()` tests occupancy; `world.clearSight()` tests geometric obstruction. `WorldScene::step()` is the temporary input and movement hook. Michael should use the shared world, guard bodies and the lab's AI examples, adapting the temporary guard input to guard AI. Anthony should use the lab's existing scene system to add menus, and replace temporary keyboard polling with the final input system in coordination with Luke. Agree interfaces before modifying the scene. For any additional map, use equal row lengths and exactly one P. Do not close a door without supplying all actor AABBs. There is no actor-vs-actor collision or full vision cone yet.

## Verification and source credits

The existing world module was retested with GCC and CMake on Linux; 31 checks passed (see `shadow_protocol/test-results.txt`). The newly written Lab 9 scene and integrated CMake build are **not compiled or run against the actual lab dependencies here**: GitHub cloning is blocked in the authoring environment. The source was written against the public Lab 9 `game_system.hpp/.cpp`, `renderer.hpp/.cpp`, `CMakeLists.txt` and `.gitmodules` interfaces. Source: https://github.com/ENU-Games-Engineering/lab_9 . The code in this overlay was produced with ChatGPT; record assistance accurately in your coursework declaration. The team must review and understand it, run the real build on Windows 11 and complete the manual checks before treating P1 as fully finished. The separate world unit tests can run without SFML or Box2D via `cmake -S shadow_protocol/tests -B build-world`, `cmake --build build-world --config Debug`, `ctest --test-dir build-world -C Debug --output-on-failure`.
