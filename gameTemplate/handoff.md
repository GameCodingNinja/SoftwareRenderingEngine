# Handoff — Software Rendering Engine

Snapshot taken 2026-10-31. Covers both `gameTemplate/` and `../library/`.

## TL;DR

Work stopped on **2026-07-26** after committing the finished CNode system
(`3dc69e0`). Later that day a GUI planning prompt and an AngelScript planning
prompt were written. Only the AngelScript plan was produced, and it is waiting
on answers to its open questions before Phase 1 can begin. The Debug build
compiles and links cleanly.

## Guidance Files

- `gameTemplate/AGENTS.md` — game-side rules: states, strategy/menu usage,
  engine integration (camera references, resize handling, light binding, sound
  init/cleanup), code style (C++26, single exit point).
- `library/AGENTS.md` — engine rules: architecture, node/strategy design,
  rasterizer performance rules, lighting, resize/projection, sound system,
  code style.
- On 2026-07-26 the engine-specific rules were moved out of
  `gameTemplate/AGENTS.md` into the new `library/AGENTS.md`. Both changes are
  **uncommitted** (`library/AGENTS.md` is untracked).

## Completed Work (committed)

| Area | Commits / Notes |
| --- | --- |
| Software rasterizer, 3D meshes, unique-vertex transform | `4e2178f` … `bc3ae7e` |
| Gouraud and Phong shading, world-space normals | `62d263a`, `b1d4910`, `7418969` |
| Camera, spot light, lights and `CLightMgr` | `31762a9`, `c90c9bb`, `ba54143` |
| Window resizing and 2D aspect-locked projection | `3a4e6f8`, `8652ff5` |
| Custom sound system (ALSA/WASAPI, mixer, codecs, `CSoundMgr`) | `75f34af` … `d44b39a` (plan: `library/sound_plan.md`) |
| Node system (`library/node/`, `CUIControl` stub) | `260bb24`, `9dd7892`, `3dc69e0` |

### Node system details

From the node thread
(https://ampcode.com/threads/T-019e7ea2-2534-7510-85cb-c3981e089fca):

- `node_plan2.md` phases 1, 2, 3, and 5 are complete. Phase 4 (game
  integration) was **skipped on purpose**: the future strategy system will own
  and wire nodes, so no standalone `CNodeMgr` is planned.
- Post-plan design changes requested by Howard:
  - `std::variant` / `std::visit` / lambdas replaced by a plain `CObject*`
    payload that is `static_cast` by `m_type` (starts `nullptr`).
  - Names stored as `uint16_t m_crcName` using `NGenFunc::CalcCRC16()`
    (CRC-16/ARC); `findChild()` takes the CRC; `getName()` removed.
  - Children, radius, and size moved into `SBranch`, allocated only when a
    node gets its first child. `m_parent` stays on every node.
  - Single-exit-point style applied to `init()`, `calcSize()`, `findParent()`,
    `findChild()`.
- Valgrind/ASan and the 50+ node stress test listed in Phase 5 have no record
  of being run.

## Uncommitted Files (from 2026-07-26)

| File | State |
| --- | --- |
| `gameTemplate/AGENTS.md` | Modified — engine rules moved to library |
| `library/AGENTS.md` | New, untracked |
| `gameTemplate/gui_prompt.txt` | Prompt written; **never executed** (no `gui_plan.md` / `gui_summary.txt`) |
| `gameTemplate/anglescript_prompt.txt` | Prompt written |
| `gameTemplate/angelscript_plan.md` | Plan produced; no implementation started |
| `gameTemplate/angelscript_summary.txt` | Plain-language summary of the plan |

No Amp thread was found for the July 26 AngelScript planning work; it was
likely done in a different tool.

## Where We Left Off

### 1. AngelScript integration — blocked on open questions

`angelscript_plan.md` has six phases, each with a mandatory review stop:

1. Confirm source, version, file list, public API, ownership rules.
2. Copy and build AngelScript as a separate static library.
3. Port the core script manager, contexts, loading, execution, add-ons.
4. Add only approved bindings for systems that exist.
5. Wire scripts into startup, update, events, state cleanup, shutdown.
6. Clean builds, safety tests, platform checks, documentation.

Phase 1 cannot start until the 12 open questions (plan lines ~393–436) are
answered. The most consequential:

1. Reference engine: `SDL2-Vulkan-Game-Engine` (assumed) or
   `SDL3-Vulkan-Game-Engine`?
2. Keep the locally modified AngelScript 2.33.0 exactly, or upgrade?
3. Runtime location: sibling `SoftwareRenderingEngine/angelscript/` built via
   `add_subdirectory`?
4. Initial binding breadth (value types/managers/cameras/sound only, or also
   reduced sprite, events, UI control, visual component)?
5. Main-thread-only script execution for the first release?
6. Error policy: abort via `CCriticalException` or log and continue?

The plan defers bindings for systems that do not exist yet: action manager,
font manager, full menu classes, Box2D, strategy manager, time points, and SDL
events.

### 2. GUI / menu port — prompt not yet run

`gui_prompt.txt` asks to merge the Vulkan engine's GUI (menus, menu tree,
buttons, sliders, scroll boxes, etc. in
`~/Development/SDL2-Vulkan-Game-Engine/library/gui/`) into `library/gui/`,
with game-side code and XML, and to write `gui_plan.md` and `gui_summary.txt`
as a multiphase plan with open questions. `library/gui/` currently contains
only the minimal `CUIControl` stub used by nodes.

Decision on record: menus stay on the established GUI architecture used by the
other engines, **not** on CNode/strategy.

### 3. Strategy system — not started

Will pick up node Phase 4: own node trees, propagate lights and cameras, and
handle instance behavior (position, rotation, scale, scripts), modeled on the
WebGL/Vulkan `.strategy` design. Node XML is intended for
`data/objects/strategy/`. Because strategies run scripts, AngelScript is a
natural prerequisite.

### 4. Housekeeping

- `node_plan2.md` is stale: it still describes the `std::variant` design
  (16 mentions of `variant`/`std::visit`), `std::string m_name`, and
  per-node children/radius/size. Options: update it, add a "deviations from
  plan" section, or delete it. Undecided.
- Commit the AGENTS.md split and the planning files when ready.

## Deferred Items (from the node thread)

- Physics: none for now; would follow the other engines' Box2D approach.
- Runtime reparenting, child removal, payload swapping: add when needed.
- Render order: insertion order for now.
- Phong path: point-light positions not yet wired (uses zero position).

## Suggested Order

1. Commit the AGENTS.md split and planning files.
2. Run `gui_prompt.txt` to produce the GUI plan (so script bindings for menus
   have a target later).
3. Answer the AngelScript open questions and approve Phase 1.
4. Build the strategy system on top of nodes and scripts.

## Build

```
cmake -S gameTemplate -B gameTemplate/build -DCMAKE_BUILD_TYPE=Debug
cmake --build gameTemplate/build
```

Verified on 2026-10-31: Debug build of `library` and `gametemplate` succeeds.

## Related Amp Threads

- Node system: https://ampcode.com/threads/T-019e7ea2-2534-7510-85cb-c3981e089fca
- Sound system: https://ampcode.com/threads/T-019e7968-91d3-7414-abbc-4efd2dfa272b
- Initial window / engine setup: https://ampcode.com/threads/T-019e2984-b888-72d3-9afc-504a301e9821
- Build/launch setup: https://ampcode.com/threads/T-019e28b5-4fba-72ab-a524-221cd301ea12
- Windows build: https://ampcode.com/threads/T-019e2e58-c542-7436-bc41-3a51b4e128f3
- This handoff: https://ampcode.com/threads/T-01a1925f-1c11-70dc-8cc3-80f545b63070
