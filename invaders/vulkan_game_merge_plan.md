# Merge Vulkan Invaders Game Code into the Software Invaders Workspace

## Goal and Rules

Merge the game code from
`Vulkan-Game-Engine/invaders/source` and reuse
`Vulkan-Game-Engine/invaders/data` in this workspace, keeping the software
renderer and the software library.

- **No refactoring.** Copy Vulkan game files as they are and change only the
  renderer/API boundary, or class-name spellings where the software library
  already uses a different C++ name.
- **Ask before logic changes.** No gameplay logic changes are planned. The
  items that are not straight copies are listed under Open Questions.
- **Reuse Vulkan data.** Copy the converted data and adapt only the
  software-renderer conventions it needs.
- **Phases.** Each phase ends with building, testing, Howard's review, and a
  commit before the next phase starts. Documentation updates belong in the
  phase that adds or changes the documented behavior.
- **No deletions without approval.** Files proposed for cleanup are named in
  Open Questions and are not removed until Howard approves.

## Important Finding: the Libraries Have Drifted

The two workspaces are not identical outside the renderer. The software
library is missing renderer-independent changes that the Vulkan Invaders code
and scripts already use. Copying only `invaders/source` and `invaders/data`
would not compile or load. The missing pieces are:

- The AI behavior-tree system (`library/ai/`) and its script bindings
  (`script/scriptai.*`) plus the script cleanup callback used by the updated
  script manager.
- Script manager cross-group/method/object calls and its thread-safety
  changes.
- The newer timer, high-resolution timer time scale/restart, sound switches in
  settings/save data, and sound manager startup restore.
- Script/gameplay bindings and model changes used by the run scripts:
  `CNode::getUniqueId`, `getRadius`, dynamic `prepare` overloads, sprite
  prepare/`getSize`/`transformPoint`, collision filter masks and polygon
  getters, camera wrap/reset and `inView*` bindings, strategy active-list
  accessors and rendering.
- Menu/UI support: modal menus, menu-targeted transition events, action event
  and script execute control actions, slider/progress bar behavior, menu
  script bindings, and CRC16.
- A 2D viewport in the software renderer for the HUD radar strip.

These library pieces are renderer-independent copies from the Vulkan library.
The software renderer files remain software-only. Where a Vulkan library file
has only a renderer class-name change, do not copy that part; adapt the copy
to the software renderer names.

---

## Phase 1: Script Runtime, AI, Time, Settings, and Sound Support

Add the renderer-independent runtime pieces needed by the new scripts and
`runstate.cpp`.

- Copy the AI behavior-tree library:
  - `library/ai/aimanager.{h,cpp}`
  - `library/ai/ainode.{h,cpp}`
  - `library/ai/ainodedata.{h,cpp}`
  - `library/ai/ainodedatalist.{h,cpp}`
  - `library/ai/ainodef.h`
  - `library/ai/aitree.h`
  - `library/script/scriptai.{h,cpp}`
- Copy the updated script manager pieces:
  - `library/script/scriptmanager.{h,cpp}`
  - `library/script/scriptcleanup.{h,cpp}` (the updated manager clears it
    during shutdown)
  - `library/script/scriptscriptmanager.cpp` (group `call`/`callBool`
    bindings)
- Copy the newer time APIs:
  - `library/utilities/timer.{h,cpp}`
  - `library/utilities/highresolutiontimer.{h,cpp}`
  - `library/script/scripttimer.cpp`
  - `library/script/scripthighresolutiontimer.cpp`
- Copy the sound-switch settings support:
  - `library/utilities/settings.{h,cpp}`: add only the saved sound switches
    (getters/setters and save/load fields). Leave out the Vulkan-only MSAA
    `antiAliasing` setting because the software renderer has no MSAA.
  - `library/script/scriptsettings.cpp`
  - `library/sound/soundmanager.cpp` (restore the saved switches on startup)
- Add the new AI and script-cleanup source files to
  `library/CMakeLists.txt`.

Do not copy any renderer-specific library files. Keep the existing software
CMake and renderer sources.

**Tests**

- Build Debug for `invaders`, `gameTemplate`, and `scriptGameTemplate`.
- Run the existing `invaders` startup/menu and `gameTemplate` smoke tests to
  verify no regression.
- Run `scriptGameTemplate` to exercise the script manager, timers, settings,
  and sound paths.
- Update the matching `library/AGENTS.md` sections for AI, timers, script
  manager, and settings.
- Howard reviews and commits.

---

## Phase 2: Gameplay Object, Collision, Camera, and Script Bindings

Copy the renderer-independent gameplay model and script-binding changes that
the run scripts and `runstate.cpp` call.

- Object/node changes:
  - `library/common/object.{h,cpp}`: virtual position methods, prepare calls
    with parameters, and `transformPoint`.
  - `library/node/node.{h,cpp}` and `library/node/nodedata.cpp`: unique runtime
    node IDs and the quiet node-data message.
- Collision changes:
  - `library/collision/collisioncomponent2d.{h,cpp}`: runtime filter mask and
    polygon accessors.
  - `library/objectdata/objectcollisiondata2d.cpp`: bool cast fix.
- Camera changes:
  - `library/common/camera.{h,cpp}`: projection height setter,
    `inViewWrapped`, initial-state capture, and reset. Keep the software
    renderer display-rect calls (`CSoftwareRender`), not Vulkan's renderer.
  - `library/managers/cameramanager.{h,cpp}`: capture loaded camera state and
    reset all cameras.
- Script bindings:
  - `library/script/scriptobject.h`
  - `library/script/scriptsprite.{h,cpp}`
  - `library/script/scriptstrategy.cpp`
  - `library/script/scriptcollision.cpp`
  - `library/script/scriptcamera.cpp`

Keep the software library's existing C++ method naming (PascalCase on
`CDevice` and similar classes); do not rename APIs as a refactor. Copy only
the behavior listed above.

**Tests**

- Build all three projects; run `gameTemplate` and `scriptGameTemplate` smoke
  tests.
- Verify the current `invaders` template still loads and runs.
- Update the affected `library/AGENTS.md` sections (node IDs, collision mask,
  camera reset/wrap, script bindings).
- Howard reviews and commits.

---

## Phase 3: Menu and UI Support

Copy the renderer-independent menu/UI changes required by the new game menus
(`game_start`, `game_over`, sound settings, and the revised controls).

- Menu model/manager:
  - `library/gui/menu.{h,cpp}`: modal menu type and active-control re-send
    behavior.
  - `library/gui/menutree.cpp`: modal Escape/Toggle/Back guard.
  - `library/gui/uidefs.h`: action event state/actions and menu event IDs.
  - `library/gui/menumanager.cpp`: accept the new menu-event range; keep the
    software renderer's batch call (`begin2DBatch`/`end2DBatch`) and the
    software device method names.
- Controls:
  - `library/gui/uicontrol.{h,cpp}`: inline sprite lists, `action_event` and
    `script_execute`, sprite script preparation.
  - `library/gui/uiprogressbar.cpp`: clamp values.
  - `library/gui/uislider.{h,cpp}`: drag/reset execute behavior.
- Script bindings/helpers:
  - `library/script/scriptmenu.cpp`: menu name and menu-targeted
    `DispatchEvent`.
  - `library/script/scriptmenumanager.cpp`: `render()` binding.
  - `library/script/scriptuicontrol.cpp`: `prepareSpriteScript` binding.
  - `library/script/scriptglobals.cpp`: `CalcCRC16`.

**Tests**

- Build all three projects and run the existing template menus, settings, and
  key-binding flows.
- Update the affected `library/AGENTS.md` menu/UI sections.
- Howard reviews and commits.

---

## Phase 4: Software Renderer Interface for Invaders

Add only the renderer feature the ported game needs: a 2D viewport for the
radar strip. The viewport must behave like Vulkan's 2D display-rect viewport;
do not change existing full-screen rendering when no viewport is active.

- In `library/softwareRender/softwareRender.{h,cpp}`:
  - Add a viewport rect (screen pixels) and `setViewport`/`clearViewport`
    state. The default is the full aspect-locked display rect.
  - In `render2D()`, map projected coordinates into the viewport rect instead
    of always into the full display rect.
  - Clip rasterization to the viewport, intersecting it with the existing
    clip rect; preserve the current behavior when the viewport is the full
    display.
  - Reset to the full display viewport on frame/surface reset as appropriate
    so the next frame cannot inherit a stale viewport.
- In `library/system/device.{h,cpp}`:
  - Add `SetViewport(float x, float y, float width, float height)` and
    `ClearViewport()`, using the same design-space-to-window mapping as
    Vulkan's `CDevice::setViewport()` (through `getHalfDisplay()` and
    `getDisplayOffset()`).
- In `library/script/scriptdevice.cpp`, add the lowercase script bindings
  `setViewport`/`clearViewport` (approved as OQ6 item 4). Do not add
  `beginFrame`/`endFrame` bindings; software `Device.render()` keeps its
  existing full-frame implementation.
- Do not copy Vulkan shaders or Vulkan renderer files. Data texture filtering
  is handled in Phase 5 with the existing software shader convention; no
  general `filter` attribute feature is required.

**Tests**

- Build all three projects; verify template rendering is unchanged with the
  default viewport.
- Exercise a sub-viewport with a temporary script/data check and confirm it
  maps to the requested rectangle, clips outside the rectangle, and restores
  the full display with `clearViewport`.
- Update the renderer/device section of `library/AGENTS.md`.
- Howard reviews and commits.

---

## Phase 5: Merge Invaders Game Source and Data

This is the main copy phase: the game source and the converted data must both
land together so the project remains runnable at the phase boundary.

### Data

Reuse `Vulkan-Game-Engine/invaders/data`:

- Copy the new/replaced data under:
  - `data/objects/` (AI trees, run controls/strategies/loaders, object data
    lists, menu controls, `game_start.menu`, `game_over.menu`, `main_menu.cfg`,
    `settings.menu`, `menuListTable.json`, `dataListTable.json`, loaders and
    strategy lists)
  - `data/scripts/` (new `utilityscripts.as`, `menusettings.as`, all
    `data/scripts/run/*`, updated `scriptListTable.lst`, `state_defs.as`,
    `menu.as`, `confirmbtn.as`, `keybindbtn.as`, `shared_utilities.as`,
    `controllerMapping`-matching scripts)
  - `data/sound/` (new run sound lists, effects, music)
  - `data/textures/` (new character, enemy, explosion, player, run assets)
  - `data/settings/controllerMapping.json` and
    `data/settings/gamecontrollerdb.txt`
  - `data/objects/camera.lst`, `data/objects/2d/mesh/run/run.xml`
- Do **not** copy `data/shaders/` or any `.spv` files; the software renderer
  has no Vulkan shader pipeline. Keep the existing `CShaderMgr` registrations
  in `source/game/game.cpp`; the new object data uses only shader names already
  registered there (`default`, `alphaBlend`, `tintAlphaBlend`,
  `solidAlphaBlend`).
- Adapt data at the renderer boundary:
  - Strip the Vulkan `<texture ... filter="linear|nearest">` attributes from
    the copied object lists. The software object-data loader does not use
    that attribute; its existing converted data omits it.
  - Preserve the software data's existing font convention: give the new font
    objects (`label_font`, `control_font`, `keybinding_font`, `meter_font`,
    and the new HUD `run_font`) the existing
    `tintAlphaBlendBilinear` filter shader so text keeps the current software
    look. Keep menu backgrounds/button frames on the software data's existing
    nearest-style shader behavior unless Howard chooses otherwise in the Open
    Questions.
- Keep the current, Howard-updated `data/settings/settings.json` as the base;
  do not overwrite it with the Vulkan file. Merge only what the new data
  requires: set the `sound.channels.dialog` count to 4 (the new run sound
  lists load six dialog sounds; a count of 0 throws). Keep the current
  resolution, dead zone, VSync, and cursor choices. Do not add the
  Vulkan-only `antiAliasing` setting.
- `data/settings/usersettings.json` was deleted by Howard and stays absent;
  do not copy the Vulkan save.
- Leave obsolete software-only data files in place until Phase 6 cleanup
  (their deletion is approved there).

### Game source

Copy the Vulkan game source and adapt only the renderer/library boundary:

- Add `source/state/gamedefs.h` and update `source/state/statedefs.h` with the
  new state events.
- Copy `source/state/igamestate.h` (`cleanUp`, `physics`, and removal of the
  unused template hooks as in Vulkan).
- Copy `source/state/startupstate.{h,cpp}`:
  - Include/register `NScriptAI`, construct `CAIMgr` before the load thread,
    register the math add-on, and load the `(menu)` and `(run)` script groups
    with `loadGroupLst`.
  - Use `ScreenFade` with the fade-type parameter.
  - Keep the Vulkan cleanup/lifecycle behavior and the real loaded-file count.
    Set `LOAD_FILE_COUNT` to the count logged by the software build after the
    first successful load (Vulkan uses 185; do not assume the same count).
  - Load the `(run)` sound group on the main thread.
- Copy `source/state/runstate.{h,cpp}` (the full Vulkan Invaders game state):
  - Keep its game logic unchanged.
  - Change only the software renderer boundary: call the software device's
    PascalCase viewport methods (`SetViewport`/`ClearViewport`) for the radar
    strip, and adapt any other C++ name that differs only by the software
    library's existing naming.
- Copy `source/game/game.{h,cpp}`:
  - Keep the Vulkan state-change/cleanup/timer-reset/physics/resize structure
    (approved as OQ5): coalesced pending resize, initial `PollEvents()` before
    the black frame, `cleanUp()` before state replacement, early return from
    the loop on state change, high-resolution timer restart, and the
    `physics()` hook.
  - Replace Vulkan includes/rendering calls with the software path:
    `CSoftwareRender::Instance().setSurface(m_pFrameBuffer)`, framebuffer
    clear, `clearStencilBuffer()`, state render, `applyAdditiveColor()`, and
    framebuffer `Flip()`; keep `softshader.h` and the shader registrations in
    `Create()`.
  - Use the software `CDevice` method names (`Create`, `ShowWindow`,
    `GetNativeWindow`, `GetFrameBuffer`, `HandleResolutionChange`).
  - After applying a pending resize, refresh `m_pFrameBuffer` to the current
    framebuffer; keep the null-state guard when handling events before the
    first state exists.
  - Keep the Vulkan game loop's behavior: early return on state change,
    `cleanUp()` before replacing the state, `m_restartTimer` restarting the
    high-resolution timer, and `physics()` before update. No gameplay logic
    changes.
- Leave `source/game/main.cpp` unchanged.
- Update `invaders/AGENTS.md` for the merged architecture, load count, data
  groups, AI, menus, and software renderer adaptations.

**Tests**

- Clean Debug build on Linux.
- Run from startup: logo/loading bar completes without script or data errors,
  check the logged file count and `LOAD_FILE_COUNT`.
- Check startup → game start menu → run → pause → settings (including sound
  toggles and dead zone) → key bindings → confirmation → game over/restart.
- Smoke-test movement, shooting, collision, enemy spawning, radar strip
  alignment, HUD bars/fonts, music rotation, and pause/focus handling.
- Verify all new sound groups load and play; verify resizing updates the
  software framebuffer and keeps the display aspect rect correct.
- Howard reviews and commits.

---

## Phase 6: Parity Audit, Cleanup, and Full Playtests

The final phase, as requested.

### Parity audit

Compare this workspace against `Vulkan-Game-Engine/invaders` and the
JavaScript reference behavior:

- Game source: state events, load order, load thread rules, update/transform/
  render order, collisions, AI registration, game start/over/restart flow,
  music/sound switches, focus/pause behavior, input bindings, and timers are
  all accounted for.
- Script API: every member/method the copied data uses is registered and works.
- Data: all referenced files exist; no missing texture/sound/script/strategy;
  no leftover template references; key-binding rows match
  `controllerMapping.json`; `scriptListTable` groups and loaders match.
- Renderer: default viewport restored outside the radar pass; text/font
  filtering matches the chosen data convention; image orientation/colors and
  additive fades match the software renderer's design; no stale framebuffer or
  viewport state after resize/focus.
- Sound: all four sound types load with the configured channel counts; dialog
  type is configured; sound switches persist through `usersettings.json`.

### Cleanup and documentation

- Update the remaining current-state docs: `invaders/AGENTS.md`,
  `library/AGENTS.md`, and `invaders/roadmap.md` (only current facts, folded
  into this phase's changes).
- Remove the approved obsolete software-only data files (OQ4):
  - `data/objects/2d/menu/control/button_list.ctrl`
  - `data/objects/2d/objectDataList/runData.lst`
  - `data/scripts/shared_visual_utilities.as`
  - `data/scripts/state.as`
  - `data/textures/run/title_background-1600x900.jpg`

  These are template leftovers absent from the Vulkan workspace and become
  unreferenced after the merge.
- Do not delete anything else, and do not refactor surviving code.

### Full playtests

Run complete playtests on Linux (X11 and Wayland) and Windows (MinGW/Proton
smoke plus MSVC where available):

- Startup and loading bar timing/count.
- All menus, settings, sound toggles, key binding capture/reset, confirmation.
- Full gameplay session: player movement/boost/shield, shooting, collisions,
  buildings, health character, wrecks, mini-bosses, pests, boss fight, death,
  game over, restart, long-run music rotation and spawn timers.
- Pause/resume, focus loss/gain, window resize/full-screen, gamepad and
  keyboard/mouse input, audio pause/resume, and missing/resume sound state.
- Soak/long play for leaks or script errors; verify no regressions in
  `gameTemplate` and `scriptGameTemplate`.
- Howard reviews and commits the final phase.

---

## Suggestions

- Keep the library prerequisite phases separate from the game/data merge so
  each change is reviewable and the template projects stay green.
- Copy Vulkan library files as-is where possible; only adapt renderer class
  names and the software renderer's existing C++ naming. Do not import Vulkan
  renderer headers or shader files.
- Keep the existing software method names on `CDevice` instead of renaming the
  device API to match Vulkan; that avoids a refactor and keeps current
  `gameTemplate`/`scriptGameTemplate` code untouched.
- Implement the viewport as a general 2D render-rect state in
  `CSoftwareRender`; it is small and mirrors Vulkan's display-rect mapping,
  rather than special-casing radar drawing in `runstate.cpp`.
- Preserve the existing software data's font bilinear shader convention when
  copying Vulkan data; this is the only visual adaptation the current software
  menus already rely on.
- Use the real load count logged after copying data when setting
  `LOAD_FILE_COUNT`, rather than copying Vulkan's 185 blindly.
- Keep `invaders/AGENTS.md` and `library/AGENTS.md` current in each phase so
  the final audit only needs to update the merged-game sections.

---

## Decisions

- **OQ1 (approved):** Copy the listed renderer-independent Vulkan library
  updates into `library/` as prerequisite phases.
- **OQ2:** Keep the existing software texture-filtering convention: strip
  Vulkan `filter` attributes, use `tintAlphaBlendBilinear` for font objects,
  and keep menu backgrounds/button frames on the current software shader
  behavior. Do not add general linear filtering for menu backgrounds/buttons.
- **OQ3 (resolved):** `data/settings/usersettings.json` was deleted and stays
  absent; keep the Howard-updated `settings.json` and merge only the required
  run sound channel count (`dialog: 4`).
- **OQ4 (approved):** Delete the five obsolete template data files listed in
  Phase 6 cleanup.
- **OQ5 (approved):** Keep the copied Vulkan game-loop behavior (coalesced
  pending resize, initial `PollEvents()` before the black frame,
  `cleanUp()` on state change, timer restart, and `physics()` hook).
- **OQ6 (resolved):** Include OQ6 item 4 (`Device.setViewport`/
  `clearViewport` script bindings). Leave out MSAA settings, NEON mixer paths,
  and `Device.beginFrame`/`endFrame` bindings. `scriptcleanup` is included
  with the script manager copy.

## Open Questions

None. Clarify if OQ2 meant adding general linear filtering instead of keeping
the existing software convention.
