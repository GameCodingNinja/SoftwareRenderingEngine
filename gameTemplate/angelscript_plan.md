# AngelScript Integration Plan

## Purpose

Add the AngelScript runtime as its own static library and port only the Vulkan
engine script support that has a real counterpart in the software-rendering
engine. This document is a plan only. No implementation phase may begin until
the open questions are answered and Phase 1 is explicitly approved.

Every phase ends with a mandatory review stop. Approval of one phase does not
approve later phases.

## Sources Reviewed

- Software renderer game instructions: `gameTemplate/AGENTS.md`
- Software renderer library instructions: `library/AGENTS.md`
- Software renderer build files:
  - `gameTemplate/CMakeLists.txt`
  - `gameTemplate/source/CMakeLists.txt`
  - `library/CMakeLists.txt`
- Canonical Vulkan reference named by `library/AGENTS.md`:
  - `SDL2-Vulkan-Game-Engine/angelscript/`
  - `SDL2-Vulkan-Game-Engine/library/script/`
  - `SDL2-Vulkan-Game-Engine/gameTemplate/CMakeLists.txt`
  - `SDL2-Vulkan-Game-Engine/gameTemplate/source/state/startupstate.cpp`

The reference contains AngelScript 2.33.0 dated 2018-12-22. It also contains a
local change that disables an assertion in the standard-string factory
destructor. That local change must remain if the runtime is copied exactly.

## Planning Assumptions

1. The phrase "the Vulkan engine" means `SDL2-Vulkan-Game-Engine`, because that
   is the Vulkan reference explicitly named in `library/AGENTS.md`.
2. "Makefiles" means the project's CMake build definitions. Generated
   `Makefile` files and existing `build/` artifacts will not be copied.
3. The proposed runtime location is
   `SoftwareRenderingEngine/angelscript/`, beside `gameTemplate/` and
   `library/`, matching the reference repository layout.
4. The AngelScript source is copied as a third-party library, while engine
   bindings are adapted to C++26 and placed in `library/script/`.
5. The first integration will expose only APIs already implemented in the
   software renderer. It will not add missing engine systems merely to satisfy
   an old binding.
6. New or substantially rewritten project code will use four spaces and no
   tabs. Third-party AngelScript files will remain byte-for-byte copies unless
   a C++26 or platform fix is separately reviewed.
7. Script execution will begin on the main thread. The Vulkan engine's threaded
   spawn path will remain deferred until ownership and thread-safety are
   deliberately designed.

## Scope Analysis

The reference script folder is not directly buildable in this engine. It uses
SDL events and display enumeration, and it binds several classes that do not
exist in the current library. The port must therefore be selective.

### Runtime library

Copy the complete AngelScript 2.33.0 source package needed by the reference,
including:

- `include/`
- `source/`
- `add_on/`
- `version.txt`
- `AngelScript Code Changes.txt`
- a reviewed CMake definition for the separate `angelscript` static target

Do not copy:

- `build/`
- prebuilt `libangelscript.a`
- generated CMake files
- Visual Studio solution/project files unless Windows developers explicitly
  want to retain them
- placeholder output folders such as `lib/delete.me`

The runtime build initially needs the same add-ons used by the reference:

- `scriptstdstring`
- `scriptarray`
- `scriptdictionary`
- `scriptmath`

The `autowrapper` header is also required by the existing binding style.

### Script files to port as the core

These files provide the runtime-management foundation and should be ported
first, with C++26 cleanup and software-renderer adaptations:

| Reference file | Planned treatment |
| --- | --- |
| `scriptmanager.*` | Port the engine, module, function, and context lifecycle; remove unavailable settings and unsafe threaded spawning initially. |
| `scriptcomponent.*` | Port as the per-owner prepared-script wrapper after its context ownership is verified. |
| `bytecodestream.*` | Replace SDL file I/O with standard C++ file I/O; bytecode caching may be staged behind an explicit setting. |
| `scriptglobals.*` | Keep random, print, suspend, and supported event dispatch helpers; replace SDL display enumeration with the software renderer's platform abstraction or omit it until that abstraction exists. |
| `scriptscriptmanager.*` | Port only operations retained by the revised manager. |
| `scriptparam.h` | Port only parameter types supported by the revised prepare/execute API. |
| `scriptpreparefunc.h` | Port only if it is still needed after the manager API is simplified. |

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
| `scriptcamera.*` | `common/camera.*` | Expose only safe camera operations and preserve managed-camera references. |
| `scriptcameramanager.*` | `managers/cameramanager.*` | Return handles/references to manager-owned cameras, never copies. |
| `scriptsettings.*` | `utilities/settings.*` | Bind only settings present now; exclude Vulkan bytecode flags unless intentionally added. |
| `scriptdevice.*` | `system/device.*` | Bind supported window operations; resolution changes must still flow through the event loop. |
| `scriptobjectdatamanager.*` | `objectdata/objectdatamanager.*` | Adapt `LoadGroup`/`FreeGroup` capitalization and current object-data ownership. |
| `scriptsound.*` | `sound/sound.*`, `sound/playlist.*`, `sound/soundmanager.*` | Rebuild against the finished sound API below: `bool loop`, 0–1 volumes, sound types, and manager-owned object lifetimes. |
| `scriptstatcounter.*` | `utilities/statcounter.*` | Port only useful public counters; do not invent access to private statistics. |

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
  `stopAllSound`, `pauseAll`, `resumeAll`, and the music stream controls
  `isStreamPlaying`, `isStreamPaused`, `stopStream`, `pauseStream`,
  `resumeStream`.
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

## Phase 1 - Confirm Baseline and Freeze the Port Inventory

### Work

1. Resolve every item in the Open Questions section.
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
answers to the open questions. Do not start Phase 2 without explicit approval.**

## Phase 2 - Add the Separate AngelScript Library

### Work

1. Copy the approved AngelScript runtime files into the approved sibling
   directory.
2. Preserve the documented standard-string factory change if the exact 2.33.0
   fork is selected.
3. Remove copied build outputs and other generated artifacts from the inventory.
4. Update the AngelScript CMake target for the repository's CMake version and
   C++26 consuming project without reformatting third-party source.
5. Select architecture-specific calling-convention sources correctly for
   x86-64, x86, ARM, AArch64, GCC/Clang, MinGW, and MSVC as applicable.
6. Add the AngelScript target to the top-level build with a normal CMake target
   dependency, include paths, and target linking. Prefer `add_subdirectory`
   and target properties over hard-coded archive paths and an in-source
   `ExternalProject` build.
7. Keep the engine's `library` target separate from the third-party
   `angelscript` target.
8. Build the AngelScript target alone and then build the unchanged game in
   Debug and Release.

### Expected build files

- `angelscript/CMakeLists.txt`
- `gameTemplate/CMakeLists.txt`
- possibly `library/CMakeLists.txt` for target-level linkage/includes

The final location depends on the approved answer to Open Question 3.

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
3. Replace old custom smart pointers with explicit RAII ownership that calls
   the required AngelScript `Release()` operations.
4. Replace Boost formatting and SDL file operations with current project
   utilities or standard C++ where practical.
5. Make failure paths compatible with the library's current exception and
   logging conventions.
6. Keep script-engine operations on the main thread for the initial version.
7. Add standard string and array registration. Add dictionary and math only if
   they are part of the approved first script API.
8. Decide and implement source-only loading or approved bytecode caching.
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
3. Engine singletons: settings, camera manager, object-data manager, device,
   sound manager, and script manager.
4. Engine objects: camera and sound.
5. Individually approved reduced bindings: sprite, custom events, UI control,
   visual component, and statistics.
6. Add registration tests that check every returned AngelScript status code.
7. Add behavior tests for constructors, operators, methods, default arguments,
   const references, and manager-owned handles.

### Binding safety rules

- Register the actual concrete template specialization and correct
  AngelScript ABI flags for each value type.
- Do not expose dangling pointers or references.
- Cameras obtained from `CCameraMgr` remain references to managed cameras.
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

1. Register approved add-ons and engine bindings during startup in dependency
   order.
2. Load the script list table and initial script groups from the startup state,
   if script assets are approved for this phase.
3. Update active script contexts once per game update, not during rendering.
4. Route only approved custom engine events to scripts.
5. Release state-specific groups when states end.
6. Clear script contexts and destroy the script engine in a defined order
   before dependent managers are destroyed.
7. Add one minimal script asset that proves startup loading, function
   preparation, suspension/resumption, and a safe engine binding.
8. Keep menus in the established GUI architecture and use scripting only as
   behavior attached through supported menu interfaces when those interfaces
   exist.

### Likely files

- `source/state/startupstate.*`
- `source/state/commonstate.*` or the single shared update owner
- `source/game/game.*` only if custom event routing requires it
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
4. Test the approved bindings, especially reference lifetimes for cameras,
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

## Open Questions

1. **Reference engine:** Should the exact source be
   `SDL2-Vulkan-Game-Engine`, as directed by `library/AGENTS.md`, or did
   "the Vulkan engine" mean `SDL3-Vulkan-Game-Engine`?
2. **Runtime version:** Should the repository preserve the exact locally
   modified AngelScript 2.33.0 copy, or may the work upgrade to a current
   AngelScript release? The safest interpretation of "straight copy" is the
   exact 2.33.0 copy.
3. **Runtime location:** Should the separate library be the sibling
   `SoftwareRenderingEngine/angelscript/`, matching the Vulkan layout? The
   currently declared writable workspace includes only `gameTemplate/` and
   `library/`, so writing the sibling directory may require workspace or
   permission changes during implementation.
4. **Build method:** Does "add the build instructions to the makefiles" mean
   editing the CMake source files, with CMake continuing to generate platform
   makefiles? The recommended integration is `add_subdirectory`, not the
   reference engine's in-source `ExternalProject` plus hard-coded archive
   path.
5. **Third-party fidelity:** Should old Visual Studio project files and every
   unused add-on be retained for fidelity, or should the copy contain only
   portable source, headers, documentation, and add-ons required by this
   engine?
6. **Initial binding breadth:** Should Phase 4 include the reduced sprite,
   custom-event, minimal UI-control, and visual-component bindings, or should
   the first release stop with value types, managers, cameras, and sound?
7. **Script assets:** Should the first integration also port/adapt any
   `.as` files and script list tables from the Vulkan game template, or should
   it include only a new minimal smoke script?
8. **Bytecode cache:** Should source scripts be compiled on startup initially,
   or should bytecode save/load options be added to `CSettings` in the first
   release?
9. **Threaded scripts:** Is main-thread-only execution acceptable for the
   first release? The reference `SpawnByThread` path needs a separate
   thread-safety review and should not be copied blindly.
10. **Script API naming:** Should script-visible names preserve the old
    Vulkan API even where current C++ methods use different capitalization,
    or should the new script API follow the software renderer's current names?
11. **Error policy:** Should script compile/runtime failures abort startup via
    `CCriticalException`, or should optional script groups log an error and let
    the game continue?
12. **Platform acceptance:** Is Linux Debug/Release validation sufficient for
    each phase, with Windows validation deferred until a Windows environment is
    available?

## Main Risks and Mitigations

| Risk | Mitigation |
| --- | --- |
| AngelScript 2.33.0 may expose C++26 or modern-compiler issues. | Build the isolated runtime first; keep fixes minimal and separately documented. |
| Incorrect value-type flags can corrupt arguments or returns. | Verify concrete layouts and add constructor/operator round-trip tests for every value type. |
| Manager-owned references can dangle in scripts. | Expose non-owning handles only where lifetime is guaranteed and test group/state shutdown order. |
| Blindly copied bindings can reintroduce SDL, GPU, or physics dependencies. | Enforce the approved inventory and scan includes during each phase. |
| Script contexts can leak or be released twice. | Use explicit RAII, lifecycle tests, and sanitizer runs. |
| Threaded script execution can race managers and the AngelScript engine. | Keep first-release execution on the main thread. |
| Bytecode can become incompatible after binding or runtime changes. | Version or disable the cache initially and fall back to source compilation. |
| Full menu behavior could be mixed into nodes or minimal UI controls. | Keep menu bindings deferred until the established GUI/menu architecture supplies matching interfaces. |
| Copying build artifacts can make builds machine-specific. | Copy source only and require clean out-of-source builds. |

## Definition of Done

The overall effort is complete only when the approved AngelScript runtime is a
separate reproducible target, the selected `library/script/` bindings compile
against real software-renderer APIs, a script runs through the game lifecycle,
ownership and shutdown are safe, Debug and Release builds pass, documentation
matches the exposed API, and the user has reviewed and accepted every phase.

