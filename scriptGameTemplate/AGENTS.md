# Software Rendering . - Script Game Template

**Before doing anything, read and follow `../library/AGENTS.md`.**

## Project Overview

This repository holds a C++26 software-rendering game written entirely in
AngelScript: a small C++ host, game scripts, and runtime assets. It mirrors
`../gameTemplate` (startup screen with load thread, then run state behind the
pause menu) and exercises the library's script-only game support. The shared
engine lives in `../library/`, in the same repository.

## Architecture

- **`source/game/`** — The C++ host: `main.cpp`, `CGame`, and `softshader.h`.
  There are no C++ states.
- **`CGame::Create()`** — Loads `data/settings/settings.json`, registers soft
  shaders/filter shaders, loads cameras, initializes sound and the thread pool,
  creates the window, initializes `CGamepadMgr` with `gamecontrollerdb.txt`,
  shows the window and a black frame, calls `CActionMgr::enableEventQueue()`,
  creates the script engine, registers bindings in dependency order
  (`RegisterScripts()`), loads `scriptListTable.lst`, builds `(main)`, and
  prepares `main()` in its own context list.
- **Host loop and teardown** — `PollEvents()` is bound to script. It clears the
  action queue, polls the window and gamepads, handles each event (resize calls
  `CDevice::HandleResolutionChange()`; focus loss/gain pause/resume sound and
  set gamepad focus; `CActionMgr::handleEvent()` queues the event and
  `CMenuMgr::handleEvent()` passes it to menus in order), then calls
  `CSoundMgr::update()` once. Menus ignore raw input until the run state calls
  `MenuMgr.allow()`; `MenuMgr.handleEvent` and `SoundMgr.update` aren't bound,
  so scripts must not duplicate them. `GameLoop()` runs
  `CScriptMgr::update()` (spawned scripts; rethrows load-thread errors), then
  `CScriptMgr::update(mainContexts)` to run `main()` up to its next `Suspend()`;
  it ends when `main()`'s context list empties even while spawned scripts run.
  `~CGame()` calls `CScriptMgr::waitForThreads()`, aborts/recycles main
  contexts, frees strategies/menus/physics worlds before
  `CScriptMgr::cleanup()`, then cleans up sound and gamepads. Scripts free only
  what their states loaded.
- **Scripts (`data/scripts/`)** — `scriptListTable.lst` defines `(main)`
  (`state_defs.as`, `shared_utilities.as`, `shared_visual_utilities.as`,
  `state.as`, `igamestate.as`, `startupstate.as`, `runstate.as`, `game.as`,
  `main.as`) and `(menu)` (menu, settings controls, confirm, resolution/
  fullscreen/dead-zone, apply, key-binding scripts).
  - `main.as` creates script `CGame`, calls `init()`, loops `gameLoop()` with one
    `Suspend()` per frame, then `destroy()`.
  - `game.as` manages the current `iGameState`. Each frame it changes state,
    calls `PollEvents()`, reads `ActionMgr.pollEvent()` (quit hides the window
    and stops; later events are ignored), calls `HighResTimer.calcElapsedTime()`,
    updates/transforms the state, `Device.render()`, and
    `StatCounter.incCycle()`. `Device.render()` clears the buffer and stencil
    masks, renders strategies then menus, applies additive color, and flips.
  - `igamestate.as` defines `init`, `destroy`, `handleEvent`, `update`,
    `transform`, `doStateChange`, and `getNextState`; startup-to-run is the only
    state change.
- **Startup (`startupstate.as`)** — `CStartUpState.init()` loads
  `dataListTable.json`, `(startup)`, strategy/loader list tables, and
  `state/startup.loader` (`_startup_` logo and loading bar), sets
  `loading_bar` max to `LOAD_FILE_COUNT`, disables actions, records
  `GetLoadCount()`, and spawns `State_StartUpFadeIn` (250 ms black, 500 ms fade
  in). `ESE_FADE_IN_COMPLETE` records load start and spawns
  `LoadStartUpAssets()` with `SpawnByThread()`. Each frame sets the bar to files
  loaded since `init()` out of `LOAD_FILE_COUNT` and updates strategies; the
  load logs the real count, so update `LOAD_FILE_COUNT` when assets change.
  `LoadStartUpAssets()` loads `font.json`, `controllerMapping.json`, the menu
  list table, builds `(menu)` scripts, calls `LoadRunAssets()`, then loads
  `menu_action.json` and `(menu)` menus, and dispatches
  `ESE_THREAD_LOAD_COMPLETE` (0x9003). On that event the main thread loads
  `soundListTable.json` and groups `(menu)`/`(music)`, enables actions, and
  schedules fade-out for max(now + 500 ms, load start + 1500 ms `MIN_LOAD_TIME`).
  `update()` spawns `State_FadeOut` when ready; `ESE_FADE_OUT_COMPLETE` (0x9002)
  selects `CRunState`. State event IDs are in `state_defs.as` (user events start
  at 0x9000). A quit during loading skips state `destroy()` frees because
  `~CGame()` waits for the load thread before freeing managers.
- **Load rules** — The load thread loads only data the main thread doesn't read:
  object data, textures, lights, script groups, menus, and inactive strategies.
  Sound loads on the main thread (`CSoundMgr::update()` walks groups each
  frame). Errors rethrow on the next host `CScriptMgr::update()`. While the
  thread loads, the main thread must not `Spawn()`, prepare scripts, or
  activate/deactivate/delete strategies; `main()` and the startup state keep
  running. A `prepareOnInit` + `forceUpdate` script runs on the load thread and
  must not play sounds or touch main-thread state.
- **Run (`runstate.as`)** — `CRunState.init()` activates `_run_`, runs one
  strategy update behind the menu, activates/transitions `pause_tree`, calls
  `MenuMgr.allow()`, and spawns `State_FadeIn`. `update()` updates menus and
  strategies only while `!MenuMgr.isActive()`; `transform()` runs strategies
  then menus. It reopens `pause_tree` on `EVENT_WINDOW_FOCUS_LOST` when no menu
  is active. `LoadRunAssets()` loads object groups `(run)`/`(menu)` and
  `-run-` loader (backgrounds, no template).
- **Menus, strategies, physics** — `data/objects/2d/menu/` holds
  `menuListTable.json`, `main_menu.cfg` (tree `pause_tree` with pause, settings,
  key-binding, and confirmation menus; default `pause_menu`), `.menu`/`.ctrl`
  files, and `menu_action.json`. Menu key-binding rows must match
  `playerVisible` actions in `controllerMapping.json`; player choices go in
  `usersettings.json`, never `settings.json`. XML sprites live under
  `data/objects/strategy/` (`strategyListTable.json`, `loaderListTable.json`);
  `state/startup.loader` is main-thread and the only loader with
  `activate="true"`, while `run/run.loader` loads on the thread without
  activating. Runtime assets live in
  `data/{objects,scripts,settings,sound,textures}/`. No physics scene is
  loaded; `data/objects/2d/physics/` has example `physicsListTable.json` and
  `gamePhysics.cfg`, and `runData.lst` shows every `<physics>` member.

## Build

- CMake ≥ 3.25; C++26 on GCC/Clang, C++23 with `/std:c++latest` on MSVC;
  Linux (X11 + Wayland) and Windows.
- Debug: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build`.
  Release: same with `-DCMAKE_BUILD_TYPE=Release` in a release dir. Scripts load
  at startup, so script changes need no rebuild.
- Windows smoke test from `scriptGameTemplate/` (MinGW-w64 cross-build, run
  under Steam Proton):

  ```bash
  cmake -S . -B mingw -DCMAKE_TOOLCHAIN_FILE=mingw-w64.cmake -DCMAKE_BUILD_TYPE=Debug
  cmake --build mingw
  WINEPREFIX=$HOME/.local/share/wineprefixes/scriptgametemplate WINEPATH='Z:\usr\x86_64-w64-mingw32\bin' \
      "$HOME/.steam/steam/steamapps/common/Proton - Experimental/files/bin/wine" \
      mingw/source/scriptgametemplate.exe
  ```

  `WINEPATH` finds MinGW runtime DLLs; keep the Wine prefix outside the
  workspace (its `z:` link points at `/`). Wine is only a smoke test; also test
  with MSVC on Windows. GCC ignores `#pragma comment(lib, ...)`, so list every
  Windows library in `source/CMakeLists.txt`.

## Engine Integration

- The load thread loads `controllerMapping.json` into `CActionMgr`; startup
  disables actions with `ActionMgr.enableAction(false)` until loading completes
  because `CActionMgr::handleEvent()` runs on the main thread for every event
  and only reads bindings while actions are on.
- Runtime sound data lives in `data/sound/`. Startup loads the sound list table
  and `(menu)`/`(music)` groups after loading finishes. Load a group before
  playlists using its sounds and free in reverse order (`freeGroup()` throws
  otherwise). `settings.json` `<sound><channels>` sets mixer channels per type;
  ambient/dialog are 0 (unused), raise before adding sounds of those types.
- `CGame` calls `CGamepadMgr::init()` after window creation, `poll()` in
  `PollEvents()`, `setFocus()` on focus changes, and `cleanup()` in `~CGame()`.
  `CSoundMgr::update()` runs once per frame in `PollEvents()`, and focus
  loss/gain calls `pauseAll()`/`resumeAll()`.
