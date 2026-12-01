# Verification and remaining checks

## Changes in this revision

- Clean source archive, excluding Git metadata, generated builds, Mac ZIP metadata and the superseded P1 test log. Original lab demo sources are retained behind a CMake option.
- Autonomous guard patrol, line-of-sight/field-of-view detection, noise investigation, pursuit/search and collision-based catch. Tile-centre routing avoids solid obstacles. Rotating security cameras build awareness and alert guards.
- In-game HUD with mission objective, timer, inventory, cooldown, feedback, alert meter and outcome. Menu with mission selection, progress, quit, remappable keys, controller input and saved settings. No competing teammate modules were present in the supplied snapshot.
- Default 1920 x 1080 rendering with 60 FPS cap and aspect-preserving world viewport; no measured FPS claim.
- Source build instructions and a dedicated security test suite.

## Verified in this environment

The five headless CTest suites (world, mission, level, feedback and security) were built and passed using the bundled project source. Security tests cover movement during patrol, collision avoidance, vision direction, noise response, camera rotation, catch and reset. Changed graphics and engine files and the scene-test translation unit pass C++17 syntax checks with the bundled SFML and Box2D headers.

## Not verified / not included

The full graphical build is blocked in the testing environment because OpenGL development headers/libraries are unavailable. Consequently the scene test executable, actual rendering, menu interaction, controller hardware, both missions with live guards, measured 1080p performance, and macOS/Windows binaries must be tested locally. The team should verify AI difficulty and playability before submission. Audio, score/best-score persistence, the promotional website, actual Windows installer/uninstaller and teammate-specific modules are not delivered by this revision. No remote Git branch or merge status has been verified. Do not replace the team repository or discard Git history with this ZIP.
