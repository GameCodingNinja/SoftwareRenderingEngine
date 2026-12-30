# Software Rendering . - Game Template

**Before doing anything, read and follow `../library/AGENTS.md`.**

## Project Overview

This repository contains the game executable, states, strategies, and runtime
assets for a C++26 software-rendering game template. The shared engine lives in
`../library/`, in the same repository.

## Architecture

- **`source/game/`** — Main loop, entry point (`main.cpp`), `CGame`, and
  `softshader.h`.
- **`source/state/`** — `iGameState`, `CStartUpState`, and `CRunState`. State
  events are in `statedefs.h` and `state_defs.as` (user events start at 0x9000);
  there is no CommonState, and startup-to-run is the only state change.
- **Startup** — `CStartUpState::Init()` loads `(startup)` objects and `_startup_`
  (logo and loading bar), strategy/loader list tables, the script engine with
  fade bindings (std string, globals, color, visual, high-res timer, easing),
  `(state)` scripts, and `state/startup.loader`. It sets `loading_bar` max to
  `LOAD_FILE_COUNT`, disables actions, records `NGenFunc::GetLoadCount()`, and
  prepares `State_StartUpFadeIn` (250 ms black, 500 ms fade in). Main thread
  updates the bar each frame. `ESE_FADE_IN_COMPLETE` (0x9001) starts the load
  thread.
- **Load thread** — `AssetLoad()` loads `font.json`,
  `controllerMapping.json`, remaining bindings in dependency order, menu list
  table, `(menu)`/`(run)` scripts, `CRunState::Load()`, `menu_action.json`, and
  `(menu)` menus. Errors are caught and rethrown on the main thread;
  `ESE_THREAD_LOAD_COMPLETE` (0x9003) ends it. Main thread logs the real file
  count, loads `soundListTable.json` and groups `(menu)`/`(music)` (`playOnLoad`
  starts music), enables actions, and schedules fade-out after a 500 ms
  finished-bar hold and at least 1500 ms (`MIN_LOAD_TIME`) from `AssetLoad`
  start. `State_FadeOut` sends `ESE_FADE_OUT_COMPLETE` (0x9002);
  `CGame::DoStateChange()` swaps to `CRunState`, whose `Init()` prepares
  `State_FadeIn`. Update `LOAD_FILE_COUNT` when assets change. Fades live in
  `(state)` `state.as` and set `CVisual` additive color.
- **Load rules** — Load only data the main thread doesn't read during loading;
  sound loads on the main thread (`CSoundMgr::update()` walks groups each
  frame). A `prepareOnInit` + `forceUpdate` script runs on the load thread and
  must not play sounds or touch main-thread state. No script runs on the main
  thread while the thread loads (fade in ends before it starts, fade out starts
  after it ends). Load-thread loaders can't use `activate="true"`, and startup
  must not activate/deactivate/delete strategies meanwhile.
- **`CRunState`** — Starts paused behind the pause menu. `Load()` (load thread)
  loads object groups `(run)`/`(menu)` and `-run-` loader (backgrounds, no
  template). `Init()` activates `_run_`, runs one strategy update behind the
  menu, activates/transitions `pause_tree`, allows menus, and prepares
  `State_FadeIn`. `Update()` runs fade and menu update, with strategy updates
  only while `!CMenuMgr::isActive()`. Transform/render run strategies then
  menus; events go to `CMenuMgr`; focus loss reopens `pause_tree` when no menu
  is active.
- **Menus** — `data/objects/2d/menu/` holds `menuListTable.json`,
  `main_menu.cfg` (tree `pause_tree` with pause, settings, key-binding, and
  confirmation menus; default `pause_menu`), `.menu`/`.ctrl` files, and
  `menu_action.json`. `(menu)` scripts hold menu, confirmation, settings, and
  key-binding behavior. Key-binding scroll box rows must match `playerVisible`
  actions in `controllerMapping.json`; player choices go in `usersettings.json`,
  never `settings.json`.
- **Strategies and data** — XML sprites live under `data/objects/strategy/`;
  `strategyListTable.json` maps strategies to `.strategy`, `loaderListTable.json`
  maps groups to `.loader`. `state/startup.loader` runs on the main thread and
  is the only loader with `activate="true"`; `run/run.loader` loads on the load
  thread (`_run_`, no template). `(run)` script group (`run.as`) holds run
  sprite scripts; a script that shouldn't act on its activation update behind
  the menu calls `Suspend()` first. Runtime assets live in
  `data/{objects,scripts,settings,sound,textures}/`.
- **Physics** — No physics scene is loaded. `data/objects/2d/physics/` has
  example `physicsListTable.json` and `gamePhysics.cfg`; the default in
  `runData.lst` shows every `<physics>` member. A physics state loads its world
  group, steps it before strategy updates, and creates sprites after the world
  loads.

## Build

- CMake ≥ 3.25; C++26 on GCC/Clang, C++23 with `/std:c++latest` on MSVC;
  Linux (X11 + Wayland) and Windows.
- Debug: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build`.
  Release: same with `-DCMAKE_BUILD_TYPE=Release` in a release dir.
- Windows smoke test from `gameTemplate/` (MinGW-w64 cross-build, run under
  Steam Proton):

  ```bash
  cmake -S . -B mingw -DCMAKE_TOOLCHAIN_FILE=mingw-w64.cmake -DCMAKE_BUILD_TYPE=Debug
  cmake --build mingw
  WINEPREFIX=$HOME/.local/share/wineprefixes/gametemplate WINEPATH='Z:\usr\x86_64-w64-mingw32\bin' \
      "$HOME/.steam/steam/steamapps/common/Proton - Experimental/files/bin/wine" \
      mingw/source/gametemplate.exe
  ```

  `WINEPATH` finds MinGW runtime DLLs; keep the Wine prefix outside the
  workspace (its `z:` link points at `/`). Wine is only a smoke test; also test
  with MSVC on Windows. GCC ignores `#pragma comment(lib, ...)`, so list every
  Windows library in `source/CMakeLists.txt`.

## Engine Integration

- `CGame::Create()` loads `data/settings/settings.json`, registers shaders and
  filter shaders, loads cameras, initializes sound and the thread pool, creates
  the window, and initializes `CGamepadMgr` with `gamecontrollerdb.txt`.
  `~CGame()` frees state, strategies, menus, and physics worlds before
  `CScriptMgr::cleanup()`, then cleans up `CSoundMgr` and `CGamepadMgr`.
- `CGame` polls the window and `CGamepadMgr::poll()`, handles events (defer
  resize to `CDevice::HandleResolutionChange()`, pause/resume sound and gamepad
  focus on focus changes, call `CActionMgr::handleEvent()` before the state),
  updates sound/scripts/state, transforms, renders (clear, clear stencil masks,
  state render, additive color, flip), and counts cycles. The load thread loads
  controller mappings; startup disables actions until it completes.
- Sounds load on the main thread after the load thread ends; load a group before
  playlists using its sounds and free in reverse order (`freeGroup()` throws
  otherwise). Runtime sound data is in `data/sound/`. `settings.json`
  `<sound><channels>` sets mixer channels per type; ambient/dialog are 0
  (unused), raise before adding sounds. `CGame` calls `CGamepadMgr::init()`
  after window creation, `poll()`, `setFocus()`, and `cleanup()`;
  `CSoundMgr::update()` runs once per frame.
