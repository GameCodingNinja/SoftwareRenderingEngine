# AngelScript Integration Plan

## Purpose

Add the AngelScript runtime as its own static library and port only the Vulkan
engine script support that has a real counterpart in the software-rendering
engine. The open questions are answered (see Decisions). Phase 1's inventory is
in `angelscript_inventory.md`. No later phase begins until the user approves
the previous one.

Every phase ends with a mandatory review stop. Approval of one phase does not
approve later phases.

## Sources Reviewed

- Software renderer game instructions: `gameTemplate/AGENTS.md`
- Software renderer library instructions: `library/AGENTS.md`
- Software renderer build files:
  - `gameTemplate/CMakeLists.txt`
  - `gameTemplate/source/CMakeLists.txt`
  - `library/CMakeLists.txt`
- Vulkan reference for code examples (chosen by the user):
  - `SDL3-Vulkan-Game-Engine/angelscript/`
  - `SDL3-Vulkan-Game-Engine/library/script/`
  - `SDL3-Vulkan-Game-Engine/gameTemplate/CMakeLists.txt`
  - `SDL3-Vulkan-Game-Engine/gameTemplate/source/state/startupstate.cpp`
  - `SDL3-Vulkan-Game-Engine/gameTemplate/data/objects/scripts/`
- `SDL2-Vulkan-Game-Engine` for event and key codes, which this engine's
  `system/event.h` mirrors
- JavaScript reference for script behavior patterns and the sound API:
  `javajcript-webgl-game-engine/gameTemplateSimple/`
- AngelScript 2.39.0 (2026-11-09), already placed by the user in
  `SoftwareRenderingEngine/angelscript/`

The SDL3 reference uses AngelScript 2.33.0 with a local change that comments
out the assert in `~CStdStringFactory()`. This engine uses 2.39.0 instead, and
does not need that change: 2.39.0's `CStdStringFactoryCleaner` deletes the
factory only when its string cache is empty, so the assert cannot fire at
shutdown.

## Decisions

1. **Reference engine:** `SDL3-Vulkan-Game-Engine` for bindings and scripts;
   `SDL2-Vulkan-Game-Engine` for event and key codes; the JavaScript
   `gameTemplateSimple` for script behavior and the sound system, including
   its 0–1 float volumes. Nothing that depends on SDL3, boost, or other
   systems removed from this engine is ported.
2. **Runtime version:** AngelScript 2.39.0, as downloaded, unmodified.
3. **Runtime location:** the sibling `SoftwareRenderingEngine/angelscript/`,
   laid out like the upstream zip without its `sdk/` level: runtime in
   `angelscript/angelscript/` (`include/`, `source/`, `projects/`, `lib/`),
   add-ons in `angelscript/add_on/`.
4. **Build method:** edit the CMake files. `add_subdirectory` upstream's
   `angelscript/angelscript/projects/cmake/CMakeLists.txt` (static by
   default), and compile the add-ons we use in a small target of our own.
   No `ExternalProject`, no hard-coded archive path.
5. **Third-party fidelity:** keep the full download unchanged, including
   docs, samples, tests, project files, and unused add-ons, so an upgrade is
   a straight replacement. Only the add-ons we use get compiled.
6. **Initial bindings:** the ones SDL3's C++ `gameTemplate` registers that
   don't need the GUI: value types, globals, timers, settings, device, and
   sound. Bindings only SDL3's script-only `scriptGameTemplate` registers
   (camera, camera manager, object data manager, script manager, stat
   counter, and the dictionary and math add-ons) are not ported: this
   engine's games are C++ with scripts. Sprite, events, UI control, and
   visual wait for the GUI.
7. **Script assets:** a new minimal smoke script, plus SDL3's `defs.as` with
   its event and key values taken from SDL2's codes. `shared_sound_utilities.as`
   is not ported; `CSound::fadeTo()` replaces it.
8. **Bytecode cache:** none. Scripts compile from source at load.
9. **Threads:** script execution stays on the main thread. `SpawnByThread`
   is not ported.
10. **Script API names:** keep the Vulkan engine's script names, so SDL3 `.as`
    files port unchanged. C++ wrappers map them onto this engine's names.
11. **Errors:** abort like Vulkan with `NExcept::CCriticalException`, and
    rethrow C++ errors raised inside scripts with the script's call stack. The
    build exception also carries every compiler message (section, row,
    column, type, text), so the error dialog names the failing script and
    line. `PostDebugMsg` only reaches stdout or `OutputDebugString`, which
    nobody sees when the game runs without a terminal or debugger.
12. **Platforms:** Linux Debug and Release validate each phase. Windows is
    checked when a Windows machine is available.
13. **Method-level choices:** the binding checklist, risks, and remaining
    questions live in `angelscript_inventory.md`. In short: `CSettings` is
    read-only to scripts (static startup values, not save data);
    `invertX/Y/Z` bind their own methods, fixing SDL3's registrations;
    methods that would bypass `CGame` (`Device.create`, `Settings.setSize`,
    `calcElapsedTime`, `SoundMgr.init`/`cleanup`,
    `pauseAll`/`resumeAll`) stay unbound; `CHighResTimer::GetElapsedTime()`
    returns `double`, as in SDL3.

## Planning Rules

1. The first integration exposes only APIs already implemented in the
   software renderer. It does not add missing engine systems merely to
   satisfy an old binding.
2. New or substantially rewritten project code uses four spaces and no tabs.
   Third-party AngelScript files stay byte-for-byte unchanged unless a C++26
   or platform fix is separately reviewed.

## Scope Analysis

The reference script folder is not directly buildable in this engine. It uses
SDL events and display enumeration, and it binds several classes that do not
exist in the current library. The port must therefore be selective.

### Runtime library

The complete AngelScript 2.39.0 download is already in
`SoftwareRenderingEngine/angelscript/` and stays unchanged. Upstream's
`angelscript/angelscript/projects/cmake/CMakeLists.txt` builds the runtime as
a static library, picks the calling-convention sources per platform (x86-64
MSVC assembly, ARM, AArch64, RISC-V), builds out of tree, and exports its
`include/` directory as a public include path. It needs only
`AS_DISABLE_INSTALL` set, so its `install()` rules stay out of this project.

Upstream's CMake file does not build add-ons. The first release compiles
these in a small target of our own:

- `scriptstdstring`
- `scriptarray`

The `autowrapper` header is also required by the existing binding style.

### Script files to port as the core

These files provide the runtime-management foundation and should be ported
first, with C++26 cleanup and software-renderer adaptations:

| Reference file | Planned treatment |
| --- | --- |
| `scriptmanager.*` | Port the engine, module, function, and context lifecycle; remove unavailable settings and unsafe threaded spawning initially. |
| `scriptcomponent.*` | Port as the per-owner prepared-script wrapper after its context ownership is verified. |
| `bytecodestream.*` | Defer. Only the bytecode cache uses it, and the first release compiles from source. |
| `scriptglobals.*` | Keep random, print, suspend, spawn, and event dispatch helpers. Omit `SpawnByThread`, `UniformRandom*`, and `GetScreenResolutions` (no display-mode query yet). |
| `scriptscriptmanager.*` | Defer. Only SDL3's script-only game registers it. |
| `scriptparam.h` | Port only parameter types supported by the revised prepare/execute API. |
| `scriptpreparefunc.h` | Defer. Only sprite script attachment uses it. |
| `scripteventstub.*` | Defer. Returns with an event binding built on `system/event.h`. |

### Bindings with strong current counterparts

These bindings have corresponding software-renderer types, but method names,
signatures, templates, ownership, or namespaces differ and must be audited
method by method:

| Binding | Current counterpart | Important adaptation |
| --- | --- | --- |
| `scriptpoint.*` | `common/point.h` | Bind the concrete `CPoint<float>` script value safely. |
| `scriptsize.*` | `common/size.h` | Bind the concrete size type used by settings and display data. |
| `scriptcolor.*` | `common/color.h` | Bind the concrete float color type and verify AngelScript value-type flags for its actual layout. |
| `scriptbitmask.*` | `common/bitmask.*` | Update the include path and preserve the current capitalized C++ API. |
| `scripttimer.*` | `utilities/timer.*` | Adapt to current `SetExpired`, `Expired`, `Reset`, `Set`, and `Disable` names; remove the nonexistent `setDisableValue`. |
| `scripthighresolutiontimer.*` | `utilities/highresolutiontimer.*` | Adapt to current method capitalization and singleton lifetime. |
| `scriptsettings.*` | `utilities/settings.*` | Read-only: bind the getters for settings present now. |
| `scriptdevice.*` | `system/device.*` | Bind supported window operations; resolution changes must still flow through the event loop. |
| `scriptsound.*` | `sound/sound.*`, `sound/playlist.*`, `sound/soundmanager.*` | Rebuild against the finished sound API below: `bool loop`, 0–1 volumes, sound types, and manager-owned object lifetimes. |
| `scriptstatcounter.*` | `utilities/statcounter.*` | Defer. Only SDL3's script-only game registers it. |

`angelscript_inventory.md` has the method-by-method checklist for each.

#### Sound API to bind

The sound system is finished (see the Sound System section of
`library/AGENTS.md`). Bind this API, not the SDL3-Vulkan engine's:

- `CSoundMgr` by group and ID: `play(group, id, loop, resetVolume)`, `pause`,
  `resume`, `stop`, `setVolume`, `getVolume`, `fadeTo(group, id, volume, ms,
  endAction)`, `isPlaying`, `isPaused`. On a playlist ID they act on the sound
  it played last; `play()` plays its next sound. On a script playlist
  (`together`/`inOrder`), `play`, `pause`, `resume`, `stop`, `isPlaying`, and
  `isPaused` act on the script, and `setVolume`, `getVolume`, and `fadeTo`
  throw.
- `CSoundMgr` groups: `loadGroup`, `freeGroup`, `isGroupLoaded`, `stopGroup`,
  `pauseLoopingSounds`, `resumeLoopingSounds`.
- `CSoundMgr` channels: `playOnChannel(channel, sound, ms, fromEndAction,
  loop, reset)`, `getChannelSound`, `setChannelSound`, `clearChannelMemory`,
  and `crossfade(from, to, ms, fromEndAction, loop)`.
- `CSoundMgr` switches and global control: `setEnabled`/`isEnabled`,
  `setTypeEnabled`/`isTypeEnabled`, `pauseType`, `resumeType`, `stopType`,
  `stopAllSound`, and the music stream controls
  `isStreamPlaying`, `isStreamPaused`, `stopStream`, `pauseStream`,
  `resumeStream`. `pauseAll`/`resumeAll` stay unbound because `CGame` drives
  them from window focus.
- `CSound` handles from `getSound(group, id)`: `play`, `playOrResume`,
  `fadeTo`, `stop`, `pause`, `resume`, `setVolume`, `getVolume`,
  `getDefaultVolume`, `isPlaying`, `isPaused`, `isLooping`.
- Enums: `NDefs::EMixBus` (music, ambient, dialog, effect) and
  `NDefs::ESoundFadeEnd` (none, pause, stop).
- Volumes are 0–1 floats and times are milliseconds. `CSound` references
  point into manager-owned group maps and become invalid after `freeGroup()`.

### Bindings that may be useful but need a narrower redesign

| Binding | Reason it cannot be copied directly |
| --- | --- |
| `scriptsprite.*` | The current sprite has no physics component, uses a different visual interface, is non-copyable, and is normally owned through nodes. A reduced binding may safely expose transforms, visibility, update, color, and texture on an engine-owned sprite handle. |
| `scriptevent.*` / `scripteventstub.*` | The reference binds SDL event structures. This engine has its own `EEventType`, key, mouse, and resize structures. Any binding must be designed around `system/event.h`, not SDL compatibility types. |
| `scriptuicontrol.*` | The current `CUIControl` is only a minimal in-game control stub. A narrow transform/visibility binding is possible, but the old menu-control methods do not exist. |
| `scriptvisual.*` | The reference `CVisual` value type does not exist. A smaller interface around `iVisualComponent` may be created only if it provides a safe benefit and does not expose unstable ownership. |

These redesigned bindings should be individually approved during the binding
phase. They must not cause the node/strategy system to be used as the menu
system.

### Bindings deferred because their systems do not exist

Do not copy or compile these files in the first integration:

- `scriptactionmanager.*` (`CActionMgr` and sensors are absent)
- `scriptfontmanager.*` (font manager is absent)
- `scriptmenu.*` (full menu class is absent)
- `scriptmenumanager.*` (menu manager is absent)
- `scriptphysics2d.*` (Box2D physics world is absent)
- `scriptstrategy.*` (strategy classes and manager are absent)
- `scripttime.*` (`CTimePoint` and `CTimeDuration` are absent)

These names can be revisited when their engine systems are implemented. No
placeholder registrations should be created because placeholders would make
scripts compile against behavior the engine cannot provide.

### Bindings not ported because only script-only games use them

SDL3's `scriptGameTemplate` builds a whole game from scripts; this engine's
games are C++ with scripts, like SDL3's `gameTemplate`. These bindings are
registered only by the script-only template, so they are not ported:

- `scriptcamera.*` and `scriptcameramanager.*`
- `scriptobjectdatamanager.*`
- `scriptscriptmanager.*`
- `scriptstatcounter.*`
- the `scriptdictionary` and `scriptmath` add-ons

## Phase 1 - Confirm Baseline and Freeze the Port Inventory

### Work

1. Record the answers to the open questions (see Decisions).
2. Record the exact source and version of the AngelScript runtime.
3. Produce a final file inventory for the runtime copy and for
   `library/script/`.
4. Produce a method-level compatibility checklist for every included binding.
5. Identify the initial script-facing API names and ownership rules.
6. Define which game state owns initialization, registration, list loading,
   updating, and shutdown.
7. Capture clean Debug and Release build results before any implementation.
8. Confirm that existing user changes in both repositories remain untouched.

### Deliverable

A reviewed scope checklist that marks every reference file as copy, adapt,
redesign, or defer, plus baseline build results.

### Acceptance criteria

- The source engine and AngelScript version are unambiguous.
- The runtime destination is writable and approved.
- No binding refers to a missing engine subsystem.
- Ownership and threading rules are written down.
- The existing game and library build before integration starts.

### Mandatory review stop

**STOP AFTER PHASE 1. Ask the user to review the inventory, public API, and
recorded decisions. Do not start Phase 2 without explicit approval.**

## Phase 2 - Add the Separate AngelScript Library

### Work

1. Set `AS_DISABLE_INSTALL` and `add_subdirectory` upstream's
   `angelscript/angelscript/projects/cmake/` from `gameTemplate/CMakeLists.txt`,
   with a binary directory under the game's build directory. Do not edit any
   file under `angelscript/`.
2. Add a small static target for the two add-ons above, linked to
   `angelscript`, with `angelscript/add_on/` as its public include path.
3. Link the add-on target into `library`, so the angelscript include path and
   library flow through target properties.
4. Keep the engine's `library` target separate from the third-party
   `angelscript` target.
5. On GCC and Clang, compile both third-party targets with
   `-fno-strict-aliasing`, which AngelScript's docs require because it
   type-puns pointers (upstream's CMake file doesn't add it), and silence the
   `-Wall` warnings in their unmodified source.
6. Build the AngelScript target alone, then build the unchanged game in Debug
   and Release.

### Expected build files

- `gameTemplate/CMakeLists.txt`
- `library/CMakeLists.txt` for target-level linkage

### Acceptance criteria

- AngelScript is built from source as a separate static library.
- No generated files or prebuilt archive are tracked.
- Include directories and linking are target-scoped.
- Debug and Release builds work on Linux.
- The design retains a valid Windows source selection even if Windows cannot
  be tested locally.

### Mandatory review stop

**STOP AFTER PHASE 2. Ask the user to review the third-party copy, CMake
integration, and build logs. Do not start Phase 3 without explicit approval.**

## Phase 3 - Port the Core Script Runtime

### Work

1. Create `library/script/` with the approved core files only.
2. Port script-engine creation, diagnostics, module loading, registration,
   context pooling, preparation, execution, suspension, update, group release,
   and shutdown.
3. Give `CScriptMgr` `init()` and `cleanup()`, called from `CGame` like
   `CSoundMgr`; `cleanup()` releases every context and calls
   `ShutDownAndRelease()` on the engine.
4. Replace Boost formatting and SDL file operations with current project
   utilities or standard C++ where practical.
5. Throw `NExcept::CCriticalException` on every failure. The build
   exception carries all compiler messages, and one
   `SetTranslateAppExceptionCallback` turns C++ errors raised inside scripts
   into script exceptions that `executeScript()` rethrows.
6. Keep script-engine operations on the main thread for the initial version.
7. Register the string and array add-ons.
8. Load scripts from source only.
9. Add only the new core `.cpp` files to `library/CMakeLists.txt`.
10. Add a small runtime smoke test that creates the engine, compiles a trivial
    in-memory module, executes it, and releases all resources.

### Acceptance criteria

- A trivial AngelScript function compiles and executes.
- Compiler errors include section, row, column, and message.
- Suspended contexts resume through explicit updates.
- Group release and complete shutdown do not leak or double-release contexts.
- The core has no SDL, Vulkan, Box2D, Bullet, menu, or strategy dependency.
- Debug and Release builds pass.

### Mandatory review stop

**STOP AFTER PHASE 3. Ask the user to review runtime ownership, diagnostics,
threading, and the smoke-test result. Do not start Phase 4 without explicit
approval.**

## Phase 4 - Add Approved Software-Renderer Bindings

### Work

Add bindings in dependency order so a failed registration is easy to isolate:

1. Value types: size, point, color, and bitmask.
2. Utilities: timer and high-resolution timer.
3. Engine singletons: settings, device, and sound manager.
4. Engine objects: sound.
5. Add registration tests that check every returned AngelScript status code.
6. Add behavior tests for constructors, operators, methods, default arguments,
   const references, and manager-owned handles.
7. Add a round-trip test for `CSize`, `CPoint`, and `CColor` through a native
   (`asCALL_CDECL`) function that takes and returns each by value, so a wrong
   value-type flag fails a test.

### Binding safety rules

- Register the actual concrete template specialization and correct
  AngelScript ABI flags for each value type.
- Do not expose dangling pointers or references.
- Sprite and visual handles never outlive their owning node/object data.
- Sound wrappers respect the custom mixer, the `bool loop` meaning, and
  audio-data lifetime: a `CSound` reference dies with its group.
- Device bindings do not perform resize work during rendering.
- Scripts cannot use the node/strategy system as a replacement for menus.
- A missing method is omitted instead of being silently stubbed.
- Script API declarations and C++ wrapper signatures must match exactly.

### Acceptance criteria

- Each included binding has a focused compile-and-execute test.
- Deferred bindings are not compiled or registered.
- The script layer adds no dependency on a system absent from the software
  renderer.
- Registration order is deterministic and documented.
- Debug and Release builds pass after each binding group.

### Mandatory review stop

**STOP AFTER PHASE 4. Ask the user to review the exposed scripting API and
every redesigned or omitted binding. Do not start Phase 5 without explicit
approval.**

## Phase 5 - Wire Scripting into the Game Lifecycle

### Work

1. Register add-ons and engine bindings in `CStartUpState` in the order in
   `angelscript_inventory.md`, on the main thread.
2. Load the script list table there, and load script groups after
   `ESE_THREAD_LOAD_COMPLETE`, once the sounds are loaded.
3. Call `CScriptMgr::update()` once per frame in `CGame::Update()`, and have
   states update their own `CScriptComponent`s, never during rendering.
4. Route only approved custom engine events to scripts.
5. Release state-specific groups when states end.
6. In `CGame::~CGame()`, call `CScriptMgr::cleanup()` before
   `CSoundMgr::cleanup()`.
7. Add one minimal script asset that proves startup loading, function
   preparation, suspension/resumption, and a safe engine binding.
8. Keep menus in the established GUI architecture and use scripting only as
   behavior attached through supported menu interfaces when those interfaces
   exist.

### Likely files

- `source/state/startupstate.*`
- `source/state/runstate.*`
- `source/game/game.*`
- approved files under `data/objects/scripts/`
- a script list table under the approved runtime-data location

### Acceptance criteria

- The game starts, loads an approved script group, and executes a known
  function.
- A suspended script resumes on a later update.
- State transitions release only their own script groups.
- Shutdown is clean with no script calls after manager destruction.
- Rendering and window-resize paths remain unchanged except for explicitly
  approved event routing.

### Mandatory review stop

**STOP AFTER PHASE 5. Ask the user to run and review the integrated smoke
script and lifecycle behavior. Do not start Phase 6 without explicit
approval.**

## Phase 6 - Verification and Documentation

### Work

1. Run clean Debug and Release configure/build/test cycles.
2. Run sanitizer builds for address, undefined behavior, and leaks where the
   toolchain supports them.
3. Test script compile errors, missing files, missing functions, runtime
   exceptions, suspension, group reload, group release, and shutdown.
4. Test the approved bindings, especially reference lifetimes for
   sprites, visuals, sounds, and manager-owned objects.
5. Verify Linux behavior on the available X11 and Wayland paths.
6. Verify Windows compilation and runtime when a Windows environment is
   available.
7. Document:
   - how AngelScript is built
   - how bindings are registered
   - how script list/group files work
   - script ownership and threading rules
   - supported script-facing types and methods
   - deferred Vulkan bindings and the reason for each deferral
8. Confirm all newly created project code uses four spaces and no tabs.

### Acceptance criteria

- Clean builds and available tests pass.
- Sanitizers report no integration-owned memory errors.
- Failure messages tell a developer which script and line failed.
- Documentation matches the implemented API.
- The deferred list remains visible for future additions.

### Mandatory review stop

**STOP AFTER PHASE 6. Present the final test evidence and ask the user for
acceptance. No deferred binding or follow-up feature begins automatically.**

## Risks

The numbered risk list, with each risk's status, is in
`angelscript_inventory.md`.

## Definition of Done

The overall effort is complete only when the approved AngelScript runtime is a
separate reproducible target, the selected `library/script/` bindings compile
against real software-renderer APIs, a script runs through the game lifecycle,
ownership and shutdown are safe, Debug and Release builds pass, documentation
matches the exposed API, and the user has reviewed and accepted every phase.

