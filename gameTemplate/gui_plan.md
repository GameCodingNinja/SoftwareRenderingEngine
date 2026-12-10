# GUI Port Plan

Port the Vulkan engine's menu GUI (`library/gui/`, about 9,300 lines) into
`library/gui/`. Take the C++ structure and behavior from Vulkan, the bug fixes
and load-time checks from the JavaScript engine, and fix the hot paths that
are too slow for a software renderer. The port runs in ten phases. **Each
phase ends with a stop for Howard's review**, and no phase starts until the
one before it is approved.

The GUI cannot be the first thing built. It sits on five systems this engine
does not have yet: text rendering, alpha-blended and tinted 2D quads (including
9-slice frames and solid quads), a stencil buffer for masking, an input action
manager, and per-sprite scripts. Phase 1 lays groundwork (removes the
fixed-function renderer and switches the engine to Y up). Phases 2 to 5 build
the missing systems. Phase 6 builds the GUI core and a loading bar under the
startup logo. Phases 7 and 8 bring up the pause menu in the game. Phase 9 adds
the large controls, the settings and key-binding menus, and the game save
file. Phase 10 tidies up.

All new code uses 4 spaces (no tabs), the `//` header style, single exit
points, and C++26, per `library/AGENTS.md`. Nothing is committed; Howard
reviews and commits each phase.

---

## What exists today

| Area | State in this engine |
|---|---|
| Textured 2D quads | Work. Letterboxed display rect, threaded strips, tint via game-side shader. |
| Alpha blend with tint | Missing. `alphaBlend` ignores the tint; `colorAlphaBlend` ignores texel alpha. |
| Untextured (solid) quads | Crash: `render2D` reads the texture size with no null check. |
| 9-slice scaled frames | Vertex data is built, but `CVisualComponent2d::render` only draws `EGT_QUAD`. |
| Sprite sheets, `.2dm` file meshes | Missing. |
| Stencil buffer (masking) | Missing. No stencil buffer, no mask write or test, no clipping of any kind. |
| Fonts and text | Missing. Only an `EGT_FONT` enum and a stub font IBO. |
| Keyboard, mouse | Keys and three mouse buttons. No wheel on Wayland or Windows, no modifiers. |
| Gamepad, touch | Missing. Both stay out of this plan. |
| Action manager (key bindings) | Missing. |
| User events | Work. `NGenFunc::DispatchEvent` pushes onto a thread-safe queue. |
| AngelScript | Manager, component, and base bindings exist. Nothing initializes them. No sprite or GUI bindings. |
| `CUIControl` | Empty stub, used only as a `CNode` `UI_CONTROL` payload. |
| Mouse to GUI coordinates | `CCamera::toOrthoCoord` ignores the letterbox offset and goes wrong after a resize. |
| Fixed-function renderer | Exists only for speed comparisons. Phase 1 removes it. |

**All menu and GUI XML comes from Vulkan, and the engine switches to Y up.**
The JavaScript engine shows recent direction (bug fixes, load-time checks,
behavior such as starting paused behind the pause menu); it is not a data
source. Today +Y points down the screen in both 2D and 3D, as in Vulkan.
Phase 1 flips the whole engine to +Y up, as in the JavaScript engine. Vulkan
data is then ported with its Y values negated, once, when each file is
copied, so the files in this repository read natively as Y up:

- `<position>` Y in `.menu` and `.ctrl` files (menus, controls, sprites,
  subcontrols, and the scroll box's initial offset).
- The `.2dm` file mesh, whose vertices are top-left-origin pixels. The
  JavaScript engine uses the identical file with Y up; follow how its loader
  handles it, in the loader or the data, whichever it does.
- `dynamicOffset` keeps its `top`/`bottom` names; the code applies them for
  Y up.
- Vulkan's `|` line breaks become real newlines (`&#10;`), per decision 15.
- Vulkan `pipeline` IDs in object data become this engine's shader names
  plus a stencil state (`2d_solid_stencil` writes, `*_stencilTest` tests).

Every other part of the files (names, script keys, attributes, list tables,
`menu_action.list`, `font.lst`, `controllerMapping.cfg`, sprite sheet XML,
`.fnt`, menu sound) ports as Vulkan has it.

---

## Design decisions

These choices apply to every phase. Each one names the problem it fixes.

1. **One concrete control base.** Fold Vulkan's `iControl` into `CUIControl`
   and drop its 25 no-op virtuals (meter, slider, check box calls on every
   control). Type-specific calls go through `getType()` and `static_cast` in
   the script bindings. This is the JavaScript `ControlBase` design.
2. **Keep the `CNode` payload contract.** `CUIControl` keeps
   `loadFromNode`, `init`, `update`, and `render(const CCamera &)` so strategy
   nodes can still hold meters and progress bars.
3. **Scripts indexed by state, not by string.** At load, resolve each
   control's and sprite's script names into a fixed array indexed by
   `EControlState`, caching the `asIScriptFunction *`. Vulkan builds a
   `std::string` and does a `std::map` lookup for every control on every event,
   mouse motion included.
4. **Skip the `event` script unless it exists.** A `bool` checked before any
   work. Most controls have none.
5. **Action names resolved once.** The 10 menu action names in
   `menu_action.list` become integer action IDs at load. The action manager
   answers "which actions did this event hit" once per event as a bitmask,
   instead of Vulkan's 10 string-map lookups per input event.
6. **The menu tracks its active control.** A state change touches the old and
   new control directly. Vulkan broadcasts `CONTROL_STATE_CHANGE` and every
   other control deactivates itself.
7. **Follow Vulkan's event protocol.** Every step (select, execute, change
   menu, transition) stays a queued event, with the same names and values as
   Vulkan's `uidefs.h` and `uidefs.as`, so the Vulkan scripts port as written.
   Menu events start at `EVENT_USER` (0x8000). Game state events move to
   0x9000 (`ESE_USER_EVENTS`) as in Vulkan, so `ESE_THREAD_LOAD_COMPLETE`
   leaves 0x8000.
8. **Event payloads carry no raw string pointers.** Vulkan queues
   `&m_executionAction`, which dangles if the group is freed first. Carry the
   target as a CRC16 name (as nodes do) or a resolved index. The event types
   and order stay Vulkan's; only the payload changes.
9. **Transition events carry their menu** (from JavaScript), so two trees
   transitioning at once do not react to each other's events.
10. **Keep Vulkan's transition fallback.** A menu with no `transIn` or
    `transOut` script shows or hides itself and sends `END` at once, instead
    of hanging its tree as it does in JavaScript.
11. **Scroll repeat runs in `CMenuMgr::update()`** from elapsed frame time.
    Vulkan's `SDL_AddTimer` callback races with the main thread and outlives a
    freed group.
12. **Only process what is drawn.** Update and transform only the top menu of
    a tree path plus any menu that is visible or transitioning, and only the
    visible rows of a scroll box. Vulkan updates every menu in the path every
    frame.
13. **A software stencil buffer, with a clip rectangle fast path.** An 8-bit
    stencil buffer the size of the framebuffer lets a sprite write a mask
    shape and later draws keep only the pixels inside (or outside) it. This
    covers Vulkan's `2d_solid_stencil` (write) and `*_stencilTest` (test)
    pipelines and any non-rectangular mask. When the mask is an axis-aligned
    rectangle, as the key-binding scroll box's is, the draw uses a clip rect
    instead: the rasterizer clamps each span and touches no stencil memory.
    Draws without a mask take the existing loops unchanged, so they pay
    nothing for either feature. The stencil is for 2D draws only; 3D gets it
    when a game needs it.
14. **Batched 2D drawing.** Today every sprite pays a thread-pool dispatch and
    a wait. A menu is roughly 100 to 300 small quads plus glyph quads, so the
    GUI collects its triangles and dispatches the strips once per layer.
15. **Text built once, cached.** A font string is rebuilt only when its text
    changes, into reused storage. Glyph lookup is a flat array indexed by
    character, not a map. A real newline (`&#10;` in XML) breaks a line, as in
    JavaScript; `|` is an ordinary character.
16. **Vulkan's printf-style slider labels** (`"GPad Deadzone: %d%%"`),
    formatted with `snprintf` into a fixed buffer only when the shown value
    changes. The format is checked at load (exactly one `%d` or `%f`
    conversion; `%%` for a literal percent sign) so bad data cannot reach
    `snprintf`.
17. **Load-time validation** (from JavaScript): unique names, root and default
    menus exist, `to_menu` targets exist (skipped for disabled controls),
    button lists have two subcontrols, sliders have travel distance and a
    range, and so on. Errors throw `NExcept::CCriticalException` naming the
    file, menu, and control.
18. **Owning containers.** `std::vector<std::unique_ptr<...>>` or values in
    place of raw owning pointers and `DeleteVectorPointers`. No boost:
    `= delete` for `noncopyable`.
19. **No phone or touch support.** Drop the mobile menu variants, the
    mobile list-table extension, and every `isMobileDevice` check.
20. **No interface (HUD) trees for now.** Nothing in the template uses one.
    The loading bar is a standalone control owned by the startup state, not
    a tree. Interface trees get ported, with Vulkan's bug fixed, when a game
    needs one.

### Vulkan bugs the port fixes rather than copies

- `m_defaultState` is never initialized (`uicontrol.cpp:34`).
- Navigation links are indexed by XML position, but only named controls get a
  nav node, so one unnamed control shifts every link.
- Clicking a non-active control tests the wrong pointer (`menu.cpp:661`).
- Subcontrol navigation checks the wrong node for disabled and can loop
  forever; it also fires on key press and release.
- `CUISlider::init` skips `CUISubControl::init`, so the slider button never
  runs its init scripts. Slider and progress bar can divide by zero.
- Progress bar setters never redraw the bar.
- Check box sprite count underflows with no sprites.
- Meter speed depends on frame rate and never finishes counting down.
- Scroll box alpha and events reach only visible rows, so rows scrolled into
  view keep a stale fade.
- The mouse wheel scrolls every scroll box, not the one under the cursor.
- `m_active` is set in `update()` but gates `handleEvent()`, so the first
  input after a menu opens is dropped.
- Script bindings return possibly null controls as references
  (`getActiveControl`, `findControl`, `getScrollBoxControl`); they become
  handles (`uiControl@`).
- (For later) interface trees are pushed into the menu-tree vector
  (`menumanager.cpp:412`, `481`); fix this when interface trees are ported.

---

## Phase 1: Groundwork

**Goal:** a smaller renderer with Y up, before anything builds on either.

Remove the fixed-function renderer first, so the Y-up switch has fewer places
to change:

- Delete the fixed-function 2D and 3D render functions and rasterizers in
  `CSoftwareRender`, their callers in the visual components, the
  `fixedFunction` object data parsing, and any setting that selects them.
  Find every caller before deleting; the build must stay clean.
- Remove the "Fixed-Function Pipeline" section from `library/AGENTS.md`.

Then switch to Y up:

- Flip the screen mapping to `-y * half + half` in the 2D and 3D paths
  (today `softwareRender.cpp` L385, L762, L884). Vertices are already
  transformed, so there is no cost per pixel.
- Flip what depends on it: quad UV `v` in `CVertBufMgr::createQuadVBO`, the
  OBJ loader's `v` (standard `1 - v`), the triangle edge walk in
  `CTriangleSlope` that gives 3D its back-face culling, and the 2D winding
  check that pairs with it. The scaled frame builder is already Y up and the
  2D `Cull()` tests only screen bounds; neither changes.
- Negate the four 2D `setPos` calls in `CRunState` and check the 3D logo and
  cube still look right. If the 3D logo is upright today, find what in its
  data compensates for Y down and flip that too.
- Record Y up in `library/AGENTS.md` (Window Resize and Projection section).
- Later phases port Y-dependent GUI math from the JavaScript engine, not
  Vulkan: vertical slider direction (`-pos`), scroll box offsets, and
  collision quads (no `invertY`).

**Check:** the game builds with no fixed-function code left. Screenshots of
the startup and run states before and after, with 2D sprites above and below
center, and the 3D objects upright and lit from the same side. Frame time
unchanged.

**Stop: Howard reviews the removal and the flip.**

## Phase 2: 2D rendering for the GUI

**Goal:** draw everything a menu is made of, fast.

- An alpha-blend-with-tint shader: texel alpha × tint × fade alpha, SSE, no
  per-pixel divide. GUI text and buttons all need it.
- Solid-color quads with no texture (no null dereference in `render2D`).
- Draw 9-slice scaled frames, which already have vertex data.
- `sprite_sheet` mesh type with the `<spriteSheet>` glyph XML, and `.2dm`
  file meshes.
- A software stencil buffer (decision 13):
    - An 8-bit buffer owned by `CSoftwareRender`, sized with the framebuffer
      and resized only in `CDevice::HandleResolutionChange()`.
    - Stencil state per draw: off, write a reference value, or test equal or
      not equal to a reference value. Object data selects it, replacing
      Vulkan's stencil pipeline IDs.
    - Write and test as separate span loops, chosen once per triangle, so
      unmasked draws keep today's inner loop. The test loop compares 16
      stencil bytes at a time with SSE (`_mm_cmpeq_epi8`) and blends only
      passing pixels; the write loop stores with `_mm_storeu_si128`.
    - Clear only the rectangle a mask wrote (its screen bounds), not the whole
      buffer every frame, and only on frames that use a mask.
    - The strip threads already own disjoint rows, so stencil writes need no
      locking.
- A clip rectangle on 2D draws, applied per span in the rasterizer, as the
  fast path for rectangular masks.
- Batch 2D draws so a group of sprites costs one strip dispatch.
- A correct window-to-GUI coordinate conversion that accounts for the
  letterbox offset, resizes, and Y up; fix `CCamera::toOrthoCoord` to use it.
- Apply object data `<scale>` in `CSprite`, and add a frame setter.
- Copy the menu art (`menu_spriteSheet.png`, `menu.xml`, `.2dm`) and the
  Vulkan `menuBackgrounds.lst`, `menuButtonFrames.lst`, `menuMisc.lst`
  object data, translating `pipeline` IDs to shader names and stencil states.

**Check:** a test screen in `CRunState` shows a menu background, button
frames, solid fills, a rectangle-clipped region, and a stencil-masked region
using a non-rectangular mask (a circle or rounded frame), at native and
non-native aspect and after a resize. Frame time before and after batching,
and with and without masks, with screenshots.

**Stop: Howard reviews the rendering and the frame times.**

## Phase 3: Fonts and text

- `CFontMgr` (loads Vulkan's `font.lst` directly, as Vulkan does), `CFont` (BMFont XML:
  padding, line height, base, per-glyph rect, offsets, advance), and
  `CVisualComponentFont`.
- Font properties from `<font fontName>`: horizontal and vertical alignment,
  kerning, space kerning, line wrap width and height.
- One glyph-quad mesh per string, rebuilt only when the text changes. A real
  newline breaks the line (decision 15).
- Copy all 31 Vulkan fonts so games made from the template can choose any;
  `font.lst` lists only the eleven the menus use.

**Check:** a test screen of several fonts, alignments, a multi-line string,
and a string changed every frame, with timings.

**Stop: Howard reviews text quality and the font API.**

## Phase 4: Input and the action manager

- Mouse wheel events on X11, Wayland, and Windows as a real event type.
- `CActionMgr`: loads the keyboard and mouse sections of
  `controllerMapping.cfg` (`playerHidden` and `playerVisible`,
  `configurable`, `defaultId`), maps events to integer action IDs, tracks the
  last device used, ignores OS key repeat for actions, and supports rebinding
  and reset to defaults in memory. The gamepad section is read only for its
  action names (`menu_back` is gamepad-only) until gamepad support is added.
- Key names for display and rebinding ("LEFT SHIFT", "RETURN").
- No gamepad and no saving yet. Saving rebound keys waits for the save file
  in phase 9.

**Check:** a debug print of actions for every key, mouse button, and wheel
event on X11 and Wayland, and on Windows if a build machine is available.

**Stop: Howard reviews input on each platform.**

## Phase 5: Sprite scripts

- Initialize `CScriptMgr` and register the add-ons and existing bindings in
  `CStartUpState`, per `library/AGENTS.md`.
- Give `CSprite` (and later controls and menus) a script component and the
  state-indexed script table from decision 3, loaded from `<scriptList>`.
- `CSprite` bindings the menu scripts use: color, default color, alpha,
  visibility, frame count and frame, `createFontString`. Add
  `CColor.transformHSV` if missing.
- Port `shared_utilities.as` and `shared_sprite_utilities.as`.

**Check:** a sprite fades and changes color from a script in the run state.

**Stop: Howard reviews the script wiring.**

## Phase 6: GUI core and the loading bar

- `uidefs.h` with the Vulkan enum names and values, and the event ranges from
  decision 7 (game state events move to 0x9000).
- `CUIControl`, `CUILabel`, `CUIButton`, `CUICheckBox`, `CUISubControl`,
  `CUIButtonList`, `CUISlider`, `CUIProgressBar`, the control factory (a
  name-to-creator table), nav nodes, and `CScrollParam` as a four-entry
  array.
- `CMenu`, `CMenuTree`, `CMenuMgr`: list table, menu tree files, `.menu` and
  `.ctrl` loading, `menu_action.list`, activate and deactivate trees, toggle
  and escape, transitions, `allow()`, modal menus, dynamic offsets, resize
  handling, and a name index for trees and menus.
- Every design decision and bug fix above, plus load-time validation.
- Replaces the `CUIControl` stub; `CNode` keeps working. `CUIProgressBar`
  takes its camera as a parameter, not from the menu manager, so it also
  works as a strategy `UI_CONTROL` payload.
- **Loading bar under the startup logo:** `CStartUpState` creates a
  `CUIProgressBar` from the `(startup)` group (the commented-out
  `progress_frame` and `progress_solid` objects in `startupDataList.lst`
  become its frame and fill) and draws it under the logo while the load
  thread runs. The load thread counts finished load steps in a
  `std::atomic<int>`; the main thread reads it each frame and sets the bar.
  Nothing else crosses threads. The bar fills by scaling its fill sprite, so
  it needs no mask.

**Check:** the loading bar fills from empty to full during startup, at native
and non-native aspect. A small test menu (labels, buttons, check box, slider,
button list) driven from C++, navigated by keyboard and mouse, with
screenshots of each control state. No scripts yet beyond phase 5's sprite
scripts.

**Stop: Howard reviews the core classes and the loading bar before scripts
bind to them.**

## Phase 7: GUI script bindings and menu scripts

- Bindings for `uiControl`, `CMenu`, and `CMenuMgr` with Vulkan's names,
  handles where a control can be missing, and no binding for Vulkan-only
  calls (`setCommandBuffer`).
- Port `defs.as`, `uidefs.as`, `menu.as`, and `confirmbtn.as`, fixing
  `KEYCODE_RETURN = 27` (which is Escape).

**Check:** menus fade in and out, buttons animate and play the menu sounds,
and the confirmation menu sets its message from script.

**Stop: Howard reviews the script API.**

## Phase 8: Pause menu in the game

- Load order on the load thread, during the logo: fonts, `(menu)` scripts,
  `(menu)` object data, then `(menu)` menus. Menu sound stays on the main
  thread at `ESE_THREAD_LOAD_COMPLETE`, as now. Each step advances the
  loading bar.
- **The run state starts paused behind the pause menu**, as in
  `gameTemplateSimple`'s `runstate.js`: on entry `CRunState` activates
  `pause_tree` and transitions it in. Gameplay updates stop while a menu is
  up and start when the last menu closes. The run state forwards events to
  `CMenuMgr` and renders menus after the 3D pass.
- `CGame` reopens the pause menu on focus loss.
- Data from Vulkan: `pause.menu`, `confirmation.menu`, the button and label
  `.ctrl` files, `menu_action.list`, and `main_menu.cfg` with only
  `pause_tree` (no `title_screen_menu` or `title_screen_tree`). The pause
  menu keeps close, resume, settings, key bindings, and exit (through the
  confirmation menu). Its main menu button is removed, since there is no
  title screen state for `game_state_change` to go to. Settings and key
  bindings stay disabled until phase 9 adds their menus.

**Check:** run the game; it starts behind the pause menu, and resume starts
play. Open and close the pause menu by key, mouse, and focus loss, and resize
the window while it is open. Screenshots and a short recording.

**Stop: Howard plays it and reviews.**

## Phase 9: Large controls, settings, key bindings, and the save file

- The game save file (roadmap item 2): player choices go here, never in
  `settings.cfg`. It holds screen size, full screen, dead zone, and key
  bindings. Bind the save call for scripts.
- `CUIScrollBox` with its `stencilMask` (clip rect fast path when the mask
  is a rectangle), smooth scroll, paging, and a wheel that scrolls only the
  box under the cursor.
- `CUIMeter`, also usable as a strategy `UI_CONTROL` payload, taking its
  camera as a parameter.
- **Settings menu following Vulkan, without V-Sync:** resolution button
  list, full screen check box, dead-zone slider, and Apply, from Vulkan's
  `settings.menu` with the `v-sync_check_box` removed and the navigation
  links around it rejoined. Bind
  `Settings.setFullScreen`, `Device.changeResolution`, and
  `GetScreenResolutions`; port `resolutionbtn.as`, `fullscreencheckbox.as`,
  `deadzoneslider.as`, and `applybtn.as`. The dead-zone value is saved but
  has no effect until gamepad support exists.
- Key-bindings menu with its scroll box, `ActionMgr` bindings, and
  `keybindbtn.as`, from Vulkan's `key_bindings.menu` and its `.ctrl` files.
  The scroll box rows must match the `playerVisible` actions in this
  engine's `controllerMapping.cfg`. Rebound keys save to the save file.
- Enable the pause menu's settings and key-binding buttons.

**Check:** change resolution and full screen, rebind a key, restart the game,
and see both kept. Screenshots of each menu.

**Stop: Howard reviews.**

## Phase 10: Cleanup and documentation

- Remove the phase test screens.
- Add a GUI section to `library/AGENTS.md` and update `gameTemplate/AGENTS.md`
  and `roadmap.md` (the save file item is done; gamepad support, interface
  trees, and 3D stencil are deferred).
- Run the menus under a memory checker and record frame time with a menu
  open.

**Stop: Howard reviews the final state.**

---

## Answered questions

No questions remain open.

| # | Question | Answer |
|---|---|---|
| 1 | First target? | The pause menu (phase 8). Settings and key bindings follow in phase 9, with their own review. |
| 2 | Gamepad now or later? | Later. Out of this plan. |
| 3 | Save file timing? | Later, with the settings menu (phase 9). Key bindings save then too. |
| 4 | Load menus and scripts on the load thread? | Yes, during the logo. |
| 5 | Queued event hops or direct calls? | Follow Vulkan: queued events (decision 7). |
| 6 | Event numbers? | Follow Vulkan: game state events move to 0x9000. |
| 7 | Main menu button with no title screen? | The run state starts behind the pause menu, as in `gameTemplateSimple`. The Vulkan pause menu loses its main menu button and keeps exit. |
| 8 | Line breaks in text? | A real newline. |
| 9 | Slider text format? | Vulkan's printf style (decision 16). |
| 10 | Settings menu contents? | Follow Vulkan, drop V-Sync. |
| 11 | Phone and touch? | Drop them (decision 19). |
| 12 | Interface trees? | Add a loading bar under the logo during startup (phase 6). Interface trees wait until a game needs one (decision 20). |
| 13 | Stencil in 3D? | Wait until a game needs it. |
| 14 | Fixed-function path? | Remove the fixed-function renderer (phase 1). |
