# Software Rendering . - Invaders

**Before doing anything, read and follow `../library/AGENTS.md`.**

## Project Overview

This repository contains the game executable, states, strategies, and runtime
assets for a C++26 software-rendering game ported from Vulkan Invaders. The
shared engine lives in `../library/`, in the same repository.

## Architecture

- **`source/game/`** — Main loop, entry point (`main.cpp`), `CGame`, and
  `softshader.h`. `CGame::Create()` registers the software shaders used by the
  data (`textDefault`, `textColorMod`, `textColorModAlphaTest`,
  `textAlphaTest`, `textColorModulation`, `textGrayscale`, `textAlphaBlend`,
  `textColorAlphaBlend`, `textTintAlphaBlend`, `solidNoAlphaTest`,
  `solidAlphaTest`, `solidAlphaBlend`, and the filter shader
  `textTintAlphaBlendBilinear`) before any data loads.
- **`source/state/`** — `iGameState`, `CStartUpState`, and `CRunState`. State
  events are in `statedefs.h` (user events start at 0x9000), `state_defs.as`,
  and `gamedefs.h` (gameplay events start at 0x9100). There is no CommonState;
  startup-to-run is the only state change.
- **Startup** — `CStartUpState::Init()` loads `(startup)` objects and the
  `_startup_` strategy (logo and loading bar), loads strategy/loader list
  tables, constructs `CAIMgr` on the main thread, creates the script engine and
  registers the fade bindings (std string, array, utilities, globals, color,
  visual, high-res timer, easing), loads `(state)` scripts, and disables
  actions. It sets `loading_bar` max to `LOAD_FILE_COUNT` (185, verified from
  the real load log; update it when assets change), records
  `NGenFunc::GetLoadCount()`, and starts `ScreenFade` with fade event type
  `ESE_FADE_GAME_STATE_CHANGE` (250 ms black hold, 500 ms fade in). Main thread
  updates the bar each frame. `ESE_FADE_IN_COMPLETE` with that fade type starts
  the load thread.
- **Load thread** — `AssetLoad()` loads `font.json`,
  `controllerMapping.json`, registers the remaining script bindings in
  dependency order (including AI, math, menu/control/strategy/camera/
  collision/physics/sound bindings), loads the menu list table, builds the
  `(menu)` and `(run)` script groups, calls `CRunState::Load()`, then loads
  `menu_action.json` and initializes the `(menu)` menus. It catches errors into
  members, calls `asThreadCleanup()`, and dispatches
  `ESE_THREAD_LOAD_COMPLETE` (0x9003). Main thread rethrows errors, logs the
  real file count, loads `soundListTable.json` and sound groups `(menu)`,
  `(music)`, and `(run)` (music starts through `playOnLoad`), enables actions,
  and schedules fade-out after a 500 ms finished-bar hold and at least 1500 ms
  (`MIN_LOAD_TIME`) from `AssetLoad` start. `ScreenFade` sends
  `ESE_FADE_OUT_COMPLETE` (0x9002); `CGame::DoStateChange()` calls the startup
  state's `cleanUp()`, swaps to `CRunState`, calls its `Init()`, and restarts
  the frame timer. Update `LOAD_FILE_COUNT` when assets change.
- **Load rules** — Load only data the main thread doesn't read during loading;
  sound loads on the main thread (`CSoundMgr::update()` walks groups each
  frame). Errors are caught on the thread and rethrown on the main thread. A
  `prepareOnInit` + `forceUpdate` script runs on the load thread and must not
  play sounds or touch main-thread state. No script runs on the main thread
  while the thread loads (fade-in ends before it starts, fade-out starts after
  it ends). Load-thread loaders can't use `activate="true"`, and the startup
  state must not activate/deactivate/delete strategies meanwhile.
- **`CRunState`** — `Load()` (load thread) loads object groups `(run)`/`(menu)`
  and strategy group `-run-`. `Init()` installs the collision signal, starts
  `ScreenFade` (500 ms fade in), clears the event queue, resets the last input
  device, allows menus, activates `pause_tree`, `game_start_tree`, and
  `game_over_tree`, transitions to `game_start_tree` (so gameplay starts paused
  behind the start menu), activates `_background_`, `_buildingsback_`,
  `_buildingsfront_`, `_buildings_`, and `_forground_`, gets the HUD/enemy/
  player strategies, queues `Run_RegisterAndLoadAI` in the `(run)` group,
  initializes cameras/clouds/player/HUD, primes the thrust loop, and resets
  music rotation. `Update()` runs menus and gameplay (including enemy spawning,
  music rotation, boss/restart flow) only while `!CMenuMgr::isActive()`;
  `Transform()` runs menus, cameras, then world strategies. `render()` draws the
  world strategies, uses `CDevice::SetViewport()` for the top radar strip, then
  draws the upper HUD and menus. Restart calls `Run_ClearRunAI` and reloads the
  `-reload-` strategies. State handles the game start/over/reload events.
- **Battle time cycle** — `m_battleTimeTimer` advances `m_battleTimeIndex`
  every 3 minutes: 0 Daytime → 1 Nighttime → 2 Dawn → 0 (fresh runs start
  Daytime; `setupRewards()` applies the game-over `battle_time_btn_lst` picker
  as the next run's starting index). `setBattleTime()` sets the frame and alpha
  of the environment strategies (`_background_`, `_buildingsback_`,
  `_buildingsfront_`, `_buildings_`, `_forground_`, train) and the HUD colors.
  `setEnvironmentShaderOverride()` temporarily overrides the environment
  sprites' shader with `textTintAlphaBlend` while a transition runs (using
  `CVisualComponent2d::setShaderOverride()`) and restores their object-data
  shader afterward; the object data lists are not changed.
  `handleBattleTimeChange()` starts `startBattleTimeTransition()` every
  3 minutes, including during a boss battle; `render()` draws the old theme,
  then the new theme at `m_battleTimeFadeAlpha` via `renderEnvironment()`,
  restores the old frame/alpha 1 before HUD and gameplay, while the radar's
  buildings crossfade the same way and HUD colors lerp
  (`setBattleTimeHudLerp()`). The transition is 2 seconds with a smooth ease
  (`BATTLE_TIME_CROSSFADE_MS`). Menus pause `m_battleTimeTimer` and the
  transition; it resets on each run/restart. The music rotation uses the
  5-minute `m_musicTimer` (`handleMusicChange()`); it is skipped during a boss
  battle and `endBossMusic()` resets only `m_musicTimer`.
- **Data and menus** — `data/objects/2d/menu/` has `menuListTable.json`,
  `main_menu.cfg` (`defaultCamera="menuCamera"`, tree `pause_tree` with pause,
  settings, key-binding, confirmation, and modal `game_start_tree` /
  `game_over_tree` menus), `.menu`/`.ctrl` files, and `menu_action.json`
  (default tree `pause_tree`). `(menu)` scripts include `menusettings.as` for
  the sound switches. Key-binding scroll box rows match `playerVisible` actions
  in `controllerMapping.json`; player choices go in `usersettings.json`, never
  `settings.json`. `usersettings.json` stores the dead zone as a 0–1 fraction
  (older whole-percentage saves still load), and moving its slider saves
  immediately without the Apply button. `settings.json` configures 4 dialog
  channels for run dialog sounds and uses the 0–1
  `device.gamepad.stickDeadZone` fraction.
- **Strategies and data** — XML sprites live under
  `data/objects/2d/objectDataList/` (`runSpriteSheetDataList.lst` for run
  sprites, with `runDataList.lst` mirroring the current run object data using
  original per-texture file paths; menu/startup lists); strategy
  templates/loaders live under
  `data/strategy/`. `strategyListTable.json` maps strategies to
  `.strategy`, `loaderListTable.json` maps `-run-` and `-reload-` groups to
  `.loader` files. `state/startup.loader` is loaded on the main thread and is
  the only loader with `activate="true"` (`_startup_`); run loaders load on the
  load thread and activate from `CRunState::Init()`. AI trees live in
  `data/ai/`, run/enemy scripts in `data/scripts/run/`, and runtime
  assets live in `data/{objects,scripts,settings,sound,textures}/`. Font objects
  use `textTintAlphaBlendBilinear` (the software conversion); Vulkan `filter=`
  attributes and shaders are not used.
- **Physics / collision** — No Box2D physics scene is loaded. Gameplay
  collisions use the library collision signal and per-sprite collision data;
  `CGame::GameLoop()` still calls the state `physics()` hook before updates.

## Build

- CMake ≥ 3.25; C++26 on GCC/Clang, C++23 with `/std:c++latest` on MSVC;
  Linux (X11 + Wayland) and Windows.
- Debug: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build`.
  Release: same with `-DCMAKE_BUILD_TYPE=Release` in a release dir.
- Windows smoke test from `invaders/` (MinGW-w64 cross-build, run under Steam
  Proton):

  ```bash
  cmake -S . -B mingw -DCMAKE_TOOLCHAIN_FILE=mingw-w64.cmake -DCMAKE_BUILD_TYPE=Debug
  cmake --build mingw
  WINEPREFIX=$HOME/.local/share/wineprefixes/invaders WINEPATH='Z:\usr\x86_64-w64-mingw32\bin' \
      "$HOME/.steam/steam/steamapps/common/Proton - Experimental/files/bin/wine" \
      mingw/source/invaders.exe
  ```

  `WINEPATH` finds MinGW runtime DLLs; keep the Wine prefix outside the
  workspace (its `z:` link points at `/`). Wine is only a smoke test; also test
  with MSVC on Windows. GCC ignores `#pragma comment(lib, ...)`, so list every
  Windows library in `source/CMakeLists.txt`.

## Engine Integration

- `CGame::Create()` loads `data/settings/settings.json`, registers the software
  shaders, loads cameras, initializes sound and the thread pool, creates the
  window (and its framebuffer), and initializes `CGamepadMgr` with
  `data/settings/gamecontrollerdb.txt`. `~CGame()` frees state, strategies,
  menus, and physics worlds before `CScriptMgr::cleanup()`, then cleans up
  `CSoundMgr` and `CGamepadMgr`.
- `CGame::Init()` shows the window, polls the first window events (applying an
  initial resize/full-screen size), clears and flips a black frame, creates the
  startup state, and starts the game.
- `CGame::GameLoop()` returns early on a state change; otherwise it polls the
  window and `CGamepadMgr::poll()`, coalesces resize events and applies only the
  newest through `CDevice::HandleResolutionChange()` (refreshing the framebuffer
  pointer), restarts the high-resolution timer after load/state change,
  computes elapsed time, calls the state `physics()` hook, updates
  sound/scripts/state, transforms, renders (set surface, clear, clear stencil
  masks, state, additive color, flip), and counts the cycle. Focus loss/gain
  pauses/resumes sound and toggles gamepad focus. Startup disables actions until
  the load thread finishes `controllerMapping.json`.
- Sounds load after the load thread completes. Load a group before playlists
  using its sounds and free in reverse order (`freeGroup()` throws otherwise);
  runtime sound data is in `data/sound/`. `CGame` calls
  `CGamepadMgr::init()` after window creation, `poll()`, `setFocus()`, and
  `cleanup()`; `CSoundMgr::update()` runs once per frame.
