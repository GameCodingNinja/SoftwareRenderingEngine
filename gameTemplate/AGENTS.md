# Software Rendering . - Game Template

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
- **`source/state/`** — Two states, like the JavaScript `gameTemplateSimple`:
  `CStartUpState` loads the `(startup)` group and the `_startup_` strategy
  (its logo and loading bar), then loads the fonts, bindings, the other
  script groups and list tables, the run state's assets
  (`CRunState::Load()`) and the menus on a thread while the game loop keeps
  drawing. As in Vulkan, its `Init()` also creates the script engine,
  registers only the bindings the fades use (string, globals, color,
  `CVisual`, high resolution timer; the thread registers the rest), loads the `(state)` script group, and prepares
  `State_StartUpFadeIn` (250 ms black, 500 ms fade in); the thread starts
  when that script sends `ESE_FADE_IN_COMPLETE`.
  States set up members in the constructor and do their loading and manager
  calls in `Init()`, which `CGame` calls right after creating the state. As in
  the JavaScript engine, the bar counts files: each frame the main thread
  sets it, through the control it finds once, to the library's file load
  count (`NGenFunc::GetLoadCount()`) since the end of `Init()`, out of
  `LOAD_FILE_COUNT`. The load logs the real count ("StartUp State load
  complete!: N files"); update `LOAD_FILE_COUNT` when assets change. When the thread's `ESE_THREAD_LOAD_COMPLETE`
  (0x9003) event arrives, it loads the sounds and prepares the
  `State_FadeOut` script, as Vulkan does. When the script sends
  `ESE_FADE_OUT_COMPLETE`, `CGame::DoStateChange()` swaps to `CRunState`,
  which runs for the rest of the session. `CRunState::Init()` prepares
  `State_FadeIn`. The fades are in the `(state)` script group (`state.as`),
  run by each state's `CScriptComponent`, and set the `CVisual` additive
  color; state event IDs are in `source/state/statedefs.h` and
  `state_defs.as`. That is the
  only state change. `iGameState` is the base; there is no CommonState. Add
  run state assets to `CRunState::Load()` and its sprites to its strategies
  in XML, not to `CRunState`.
- The load thread must only load what the main thread doesn't read while it
  runs: object data, textures, and lights. Sound loads on the main thread
  because `CSoundMgr::update()` walks the sound groups every frame. Errors on
  the thread are caught and rethrown from the main thread.
- Menus load and init on the thread. Init prepares the controls' scripts,
  which is safe because no script runs on the main thread until the load
  completes. A `prepareOnInit` script with `forceUpdate` runs on the load
  thread, so it must not play sounds or touch other main-thread state.
  `data/objects/2d/menu/` holds the menu list table, tree files, `.menu` and
  `.ctrl` files, and `menu_action.lst`. `main_menu.cfg` has one tree,
  `pause_tree`, with the pause, settings, key bindings, and confirmation
  menus. The `(menu)` script group holds `defs.as`, `uidefs.as`, `menu.as`,
  `confirmbtn.as`, and the settings and key binding control scripts.
  The key binding scroll box rows must match the `playerVisible` actions in
  `controllerMapping.cfg`. Player choices go in the save file
  `data/saves/save.xml`, never in `settings.cfg`.
- `CRunState` starts paused behind the pause menu: its `Init()` activates
  `_run_` and `_run3d_`, runs one strategy update so their nodes show behind
  the menu, then activates `pause_tree` and transitions it in. Its strategy
  updates stop while `CMenuMgr::isActive()` and start when the last menu
  closes; transform and render always run, strategies before menus. It reopens the
  pause menu on `EVENT_WINDOW_FOCUS_LOST`. It forwards events to `CMenuMgr`
  and renders the menus last.
- **`data/`** — Runtime assets: `objects/`, `settings/`, `textures/`.

## Strategy and Menu Usage
- The game's sprites are defined in XML under `data/objects/strategy/`.
  `strategyListTable.lst` maps a strategy to its `.strategy` templates and
  `loaderListTable.lst` maps a load group to `.loader` files.
  `state/startup.loader` (loaded by file on the main thread, and the only
  loader that activates) builds `_startup_`. The `-run-` group's
  `run/run.loader`, loaded on the load thread by `CRunState::Load()`, builds
  `_run_` (the backgrounds, which need no template) and `_run3d_` (the lit
  cube from `run/run3d.strategy`, camera `3d`). A loader on the
  load thread must not
  use `activate="true"`, and the startup state must not activate, deactivate,
  or delete strategies while the thread runs, because the thread adds them
  to the strategy manager.
- The `(run)` script group (`run.as`) holds the run state's sprite scripts.
  The cube's spin script `Suspend()`s once first, so the update that
  activates its node behind the pause menu doesn't turn it.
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
- Initialize `CSoundMgr` in `CGame::Create()` and call its `cleanup()` in
  `CGame::~CGame()`. `~CGame()` frees the state, the strategies, and the
  menus before `CScriptMgr::cleanup()`, so their scripts' contexts are
  recycled before the engine shuts down.
- Everything else that can load on the load thread does. It builds the
  `(menu)` and `(run)` script groups before the run state's assets. No
  script runs on the main thread while it runs: the fade in ends before it
  starts and the fade out starts after it ends. Script files live in
  `data/objects/scripts/`.
- The load thread loads `data/settings/controllerMapping.cfg` into
  `CActionMgr`. `CStartUpState` turns actions off with `enableAction(false)`
  until the load completes, because `CActionMgr::handleEvent()` runs on the
  main thread for every event and only reads the bindings while actions are on.
- Load the sound list table and required groups in `CStartUpState` when the
  load thread finishes (`ESE_THREAD_LOAD_COMPLETE`).
  Runtime sound data lives in `data/sound/`.
- `CGame` calls `CGamepadMgr::init( "data/settings/gamecontrollerdb.txt" )`
  after the window is created,
  `poll()` right after the window's `PollEvents()`, `setFocus()` on window
  focus loss and gain, and `cleanup()` in `~CGame()`.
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
