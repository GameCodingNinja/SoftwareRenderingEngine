# Software Rendering Engine - Game Template

## Project Overview
This repository contains the game executable, states, strategies, and runtime
assets for a C++26 software-rendering game. The shared engine implementation
lives in the separate `../library/` repository.

Read and follow `../library/AGENTS.md` for all work in this project, not only
when changing files under `../library/`. Every rule there applies here too.
Engine architecture, rasterizer performance rules, lighting, projection
internals, platform systems, audio internals, and version control rules belong
there rather than in this file.

## Architecture
- **`source/game/`** — Main game loop, entry point (`main.cpp`), game class, and soft shader header.
- **`source/state/`** — Game state machine: `IGameState` interface, `CommonState`, `StartupState`, `TitleScreenState`.
- **`data/`** — Runtime assets: `objects/`, `settings/`, `textures/`.

## Strategy and Menu Usage
- Strategies compose engine-provided objects, sprites, nodes, and in-game UI
  controls into game constructs. They own instance behavior such as position,
  rotation, scale, and scripts; reusable mesh, texture, color, and shader
  creation details remain in object data.
- `UI_CONTROL` is for in-game controls attached to sprites, such as health bars.
  Do not use the node/strategy system for the menu system.
- Keep menus separate and use the established GUI architecture.

## Build
- CMake ≥ 3.25, C++26, Linux (X11 + Wayland).
- Debug: `mkdir build && cd build && cmake -DCMAKE_BUILD_TYPE=Debug .. && make`
- Release: `mkdir release && cd release && cmake -DCMAKE_BUILD_TYPE=Release .. && make`

## Engine Integration
- Game states must hold `CCamera &` references to managed cameras, not copies.
  Copies become stale when the engine rebuilds projection matrices after resize.
- Handle `EVENT_WINDOW_RESIZE` in `CGame::HandleEvent()` by calling
  `CDevice::HandleResolutionChange()`. Do not perform resize work during
  rendering.
- Light data lives in `data/objects/lightDataList/`. When binding manager-owned
  lights to a sprite, capture `CLightMgr::get()` using `const auto &` so the
  sprite does not retain a pointer to a temporary vector.
- Initialize `CSoundMgr` in `CGame::CGame()` and call its `cleanup()` in
  `CGame::~CGame()`.
- Load the sound list table and required groups from `CStartUpState::Load()`.
  Runtime sound data lives in `data/sound/`.
- `CGame` calls `CSoundMgr::update()` once per frame to run script playlists,
  and answers window focus loss and gain with `pauseAll()` and `resumeAll()`.
- Load a group before any group whose playlists use its sounds (for example
  `(music)` and `(menu)` before `(level_1)`), and free them in the reverse
  order; `freeGroup()` throws otherwise.
- `data/settings/settings.cfg` `<sound><channels>` sets the mixer channels per
  sound type. Ambient and dialog are 0 (unused); raise them before adding
  sounds of those types.
- `(level_1)` (`enemySound.lst`) holds the invaders boss music scripts as
  sample data. Nothing loads it yet.

## Code Style
- C++26 standard, no exceptions to this.
- Use `pthread` for threading (per CMake flags).
- Header/source pairs: `foo.h` / `foo.cpp`.
- Prefer a single exit point. Avoid early-return guard clauses and mid-function returns; wrap logic in positive conditional blocks (`if (ptr != nullptr) { ... }`) rather than `if (ptr == nullptr) return;`. Only return early when the alternative is genuinely impractical.
