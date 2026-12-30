# Script Game Template Script Parity Plan

Goal: bring the generic scripts in
`SoftwareRenderingEngine/scriptGameTemplate/data/scripts/` and
`Vulkan-Game-Engine/scriptGameTemplate/data/scripts/` up to date with the
non-Invaders changes in `Vulkan-Game-Engine/invaders/data/scripts/`, without
changing game data.

Scope decisions:

- Scripts only. The software-rendering library lacks the `DispatchEvent(int,
  int, CMenu @)` overload and the `Settings` sound toggle APIs used by some
  upstream scripts, so the workspace copy keeps the compatible script parts
  and its `menu.as` keeps the two-argument calls. The
  `Vulkan-Game-Engine/scriptGameTemplate` copy already runs on the Vulkan
  library with that overload, so its `menu.as` keeps passing `menu`.
- Invaders gameplay and game-flow code is excluded: the whole `run/`
  directory, `GameOver_Ok_execute` / `EGE_RESTART`, and Invaders-only
  state events.
- Neither `scriptListTable.lst` changes; no new script files are added, so
  neither load count changes.

## Differences reviewed

| File | Upstream change | Action |
|---|---|---|
| `applybtn.as`, `deadzoneslider.as`, `defs.as`, `fullscreencheckbox.as`, `resolutionbtn.as`, `shared_sprite_utilities.as`, `uidefs.as` | Identical | None |
| `confirmbtn.as` | Removes unused `continue_btn` and `main_menu_btn` branches | Port to both templates |
| `keybindbtn.as` | Enter (`KEYCODE_RETURN`) also cancels key capture | Port to both templates |
| `shared_utilities.as` | Adds `WrapDelta`, `RandomArbitrary`, `ClampValue`, `ShuffleIntArray` | Port to both templates |
| `menu.as` | Adds `Menu_Show` / `Menu_Hide`; passes `CMenu` in transition events; adds Invaders `GameOver_Ok_execute` | Workspace: add `Menu_Show` / `Menu_Hide` with the existing 2-argument `DispatchEvent`. Vulkan template: add the same helpers using its existing `DispatchEvent(..., menu)` call. Skip `GameOver_Ok_execute` in both |
| `state_defs.as` | Adds fade/state events for the Invaders C++ state flow | Leave unchanged in both; unused and partly game-specific |
| `menusettings.as`, `utilityscripts.as` | New generic-looking scripts | Not added in either: `menusettings.as` needs missing menu controls/APIs; `utilityscripts.as` is unused by the template state flow |
| `run/*` | Invaders gameplay scripts | Excluded |
| Template-only state/run scripts (`game.as`, `igamestate.as`, `main.as`, `runstate.as`, `run.as`, `startupstate.as`, `state.as`, `shared_visual_utilities.as`) | Host/state structure specific to each script template | Leave unchanged |

## Phase 1: Workspace script updates

- `data/scripts/confirmbtn.as`: remove the `continue_btn` and
  `main_menu_btn` branches, leaving the `exit_btn` and
  `Key_Binding_reset_btn` cases.
- `data/scripts/keybindbtn.as`: ignore both `NKeyCodes::KEYCODE_ESCAPE`
  and `NKeyCodes::KEYCODE_RETURN` in `KeyBindBtn_bindButtonPress()`, with
  the comment matching upstream.
- `data/scripts/shared_utilities.as`: append the four shared helper
  functions from upstream, preserving the file's existing CRLF line
  endings and formatting:
  - `WrapDelta( float delta, float span )`
  - `RandomArbitrary( float minValue, float maxValue )`
  - `ClampValue( float value, float minValue, float maxValue )`
  - `ShuffleIntArray( array<int> @values, bool noRepeat = false )`
- `data/scripts/menu.as`: add `Menu_Show` and `Menu_Hide` from upstream,
  setting alpha/visibility immediately and calling the existing
  `DispatchEvent( NMenuEvent::TRANS_IN/OUT, NTransCode::END )` overload.
  Keep `Menu_TransIn` and `Menu_TransOut` as they are.
- Do not change `state_defs.as`, `scriptListTable.lst`, menu XML, or any
  library or C++ source.

Testing:

- Confirm the workspace builds (`cmake --build scriptGameTemplate/build`)
  even though only scripts changed.
- Run `scriptGameTemplate` and verify the scripts compile and load with no
  script errors, the startup screen finishes loading, and the pause menu
  plus settings and key bindings menus open.
- Open a key binding capture: Escape and Enter cancel without rebinding;
  another key or button binds normally; reset confirmation still works.
- Confirm the startup log still reports the same file count (no new files
  loaded).
- Howard reviews and commits.

## Phase 2: Vulkan script template updates

Apply the same generic updates to
`Vulkan-Game-Engine/scriptGameTemplate/data/scripts/`:

- `confirmbtn.as`: remove the `continue_btn` and `main_menu_btn` branches.
- `keybindbtn.as`: cancel key capture on both `KEYCODE_ESCAPE` and
  `KEYCODE_RETURN`.
- `shared_utilities.as`: append `WrapDelta`, `RandomArbitrary`,
  `ClampValue`, and `ShuffleIntArray`.
- `menu.as`: add `Menu_Show` and `Menu_Hide`, keeping the existing
  `DispatchEvent( NMenuEvent::TRANS_IN/OUT, NTransCode::END, menu )` calls
  and `Menu_TransIn` / `Menu_TransOut` behavior. Skip
  `GameOver_Ok_execute`.
- Leave `state_defs.as`, `scriptListTable.lst`, `run.as`, menu data, and
  the template-only state scripts unchanged.

Testing:

- Build and run `Vulkan-Game-Engine/scriptGameTemplate` using its normal
  Vulkan build setup, and verify the scripts compile and load with no
  script errors.
- Check the pause, settings, and key bindings menus; verify Enter and
  Escape cancel key capture while other inputs bind normally, and reset
  confirmation still works.
- Confirm the load count is unchanged.
- Howard reviews and commits.

## Suggestions

- If the workspace template later needs multiple active menu trees with
  targeted transition events, port the library's `CMenu.getName()` and
  `DispatchEvent(int, int, CMenu @)` binding, then switch its menu
  transitions to pass `menu` like the Vulkan template.
- If sound toggles are added to the templates' settings menus, port the
  library's `Settings` sound toggle bindings and `menusettings.as`
  together with the menu controls and sound data they need.
- If `utilityscripts.as` (`FadeTo`, `ColorTo`, `ScreenFade`) is wanted,
  add the generic fade start events to `state_defs.as` and load the script
  in the state group in the same phase.

## Open questions

- None blocking for the phases above. The excluded items stay out until
  their library or menu-data support is added.
