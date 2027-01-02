# Software Rendering Engine Library

## Rules for Working With Howard

These rules come first and apply to all work in the library and in every
project that uses it. Follow them before any other guidance.

- **Never commit.** Leave all changes uncommitted. Only Howard commits.
- **Never delete without asking.** Ask Howard before deleting any file,
  folder, or section, and name exactly what will go.
- **Never install software without asking.** Never install, update, or remove
  software on Howard's computer (system packages, toolchains, libraries, or
  tools, with or without sudo) until he says yes. When a task needs software
  that isn't installed, stop and ask.
- **Ask before implementing.** Before implementing anything Howard asks
  about, ask him whether to develop a plan first. Never start implementing on
  your own.
- **Plans:** a plan has phases, suggestions, and open questions. Write it to a
  Markdown (`.md`) file, with a summary in plain language in a `.txt` file, in
  the project folder root unless Howard names another place.
- **Phases:** each phase ends with testing and Howard's code review. He
  commits the phase before work on the next one starts. A phase can't be only
  doc updates; fold doc work into the phase whose changes it describes.

## Project Overview

This directory is the shared C++26 software-rendering engine library for the
games in this repository (`gameTemplate/`, `scriptGameTemplate/`, and
`invaders/`). All rendering is software; do not introduce GPU APIs. Every rule
here also applies to any project that uses the library, including work in that
project's own files. Read-only reference engines:
`~/Development/SDL/`, `~/Development/javajcript-webgl-game-engine/gameTemplate/`.
Only change files in this repository.

## Architecture

- `2d/`, `3d/`: visual components; `softwareRender/`: rasterizer and hot loops.
- `ai/`: AI behavior-tree system and `script/scriptai.cpp` script bindings.
- `common/`: math, geometry, cameras, lighting, render types.
- `sprite/`, `node/`, `objectdata/`: scene composition and object creation data.
- `managers/`: singleton resource managers; `gui/`: controls, menus, `CMenuMgr`.
- `collision/`, `physics/`: 2D collision and Box2D worlds/components.
- `system/`: windows, framebuffers, devices, events, gamepads.
- `sound/`: custom audio engine, codecs, backends.
- `script/`: AngelScript manager and bindings.
- `utilities/`: settings, timing, threading, XML/JSON, helpers.

## Build, Style, and Performance

- CMake 3.25+ and C++26 (MSVC uses C++23 with `/std:c++latest`); Linux (X11
  and Wayland) and Windows. MSVC builds use the static runtime (`/MT`, `/MTd`
  for Debug) so the game needs no VC++ redistributable. A game's CMake builds
  `../angelscript/` (2.39.0,
  unmodified) with add-ons (`scriptstdstring`, `scriptstdstring_utils`,
  `scriptarray`, `scriptdictionary`, `scriptmath`, `-fno-strict-aliasing`) and
  Box2D 3.2.0 from `../box2d/` (static library only). Build with
  `cmake -S <game> -B <game>/build -DCMAKE_BUILD_TYPE=Debug` then
  `cmake --build <game>/build`. Windows libraries such as `xinput9_1_0` and
  `hid` belong in the game's `source/CMakeLists.txt`. Do not add SDL, Boost,
  or other removed dependencies.
- Use `foo.h`/`foo.cpp`. Constructors initialize members and generally don't
  call singletons or load files; put that in `Create()`, `init()`, or `load()`
  called by the owner (`CGame::Create()` runs inside `main()`'s `try`).
  Exceptions: a reference member bound at construction (such as a game state's
  camera) and `CCameraMgr::getDefault()`, built in code.
- File/function headers use `//` lines opening and closing with a bare `//`.
  File headers use two spaces after `FILE:` and `DESC:`; function headers one
  after `DESC:`, `PARAM:`, `RET:`, `NOTE:`; continuations align under the
  text. `../tools/convert_headers.py FILE...` converts old headers:
  ```cpp
  //
  //  FILE:  game.cpp
  //  DESC:  CGame class
  //

  //
  //  DESC: Handle events
  //  PARAM: const CEvent & rEvent - event to handle
  //
  ```
- Leave third-party code alone (`sound/dr_libs`, `sound/minimp3`, `sound/stb`,
  `utilities/stb_image.h`, `utilities/xmlParser.*`, `utilities/json.hpp`). In
  `utilities/xmlParser.*`, keep `XMLNode::openFileHelper()` throwing
  `NExcept::CCriticalException` with parser message (file, error, line, column)
  instead of printing and calling `exit(255)`.
- Name `XMLNode` parameters/variables `xmlNode` (or `childXMLNode` etc.),
  never `node` (a `CNode`). XML loaders end `FromXML`, JSON loaders `FromJSON`.
  Prefer one exit point and positive blocks to guard clauses/early returns;
  prefer `if (ptr != nullptr) { ... }` over returning on null. Preserve public
  interfaces and cross-platform behavior unless a task requires an API change.
- Rasterizer/hot loops: use bit shifts for powers-of-two division; minimize
  branching and memory access; use threading and SSE intrinsics
  (`__m128`/`__m128i`, `_mm_*`) on critical paths; keep inner loops free of
  function calls, virtual dispatch, and heap allocation.

## AngelScript

AngelScript 2.39.0 is unmodified in `../angelscript/`; the game's CMake builds
it and add-ons, and the library links `angelscript_addons`. Scripts add
behavior to GUI controls, menus, sprites, and object nodes; games can also be
written entirely in script. Script-visible names follow the Vulkan API.

- `CScriptMgr` creates the engine (`init()`), loads groups as modules
  (`loadGroup`/`loadGroupLst`), updates contexts, and shuts down (`cleanup()`).
  Register bindings explicitly in dependency order before building scripts that
  use them. There is no bytecode cache.
- Scripts run on the main thread except menu `prepareOnInit` + `forceUpdate`
  scripts during load-thread menu init (no sounds or main-thread state), and
  `SpawnByThread(func, group = '')`, which runs a function to completion on its
  own thread/context; its error or `Suspend()` is rethrown by the next main
  update. A game calls `waitForThreads()` before freeing managers at shutdown;
  `cleanup()` clears the collision signal and script cleanup callback, joins
  leftover threads, calls `CAIMgr::cleanup()`, then shuts down. Script engine
  access uses a shared/exclusive lock: script execution shares it, while
  building/freeing groups and cleanup are exclusive; function/type maps and
  the context pool have a data mutex. A load thread may build script groups
  before objects name them, but main-thread scripts must not touch objects
  being loaded.
- Cross-group calls run to completion on pooled contexts and throw if the
  script fails or suspends: `CScriptMgr::call(group, func)`/
  `callBool`, `callMethod`/`callIntMethod`/`callBoolMethod` on a script object,
  and `createScriptObject` for a class constructor. `ScriptMgr.call`/
  `callBool` are bound. `CScriptCleanup` (`scriptcleanup.*`) is one optional
  zero-argument `ScriptCleanupFunc` callback from another group; `cleanup()`
  clears it.
- Objects use `<scriptList>` of `<script key="Function">` with optional
  `group`, `prepareOnInit`, `forceUpdate`. `CScriptTable` resolves pointers at
  load and throws on bad data; fixed keys use index position, other keys file
  order. `CObject` owns the table and a `CScriptComponent`, prepares by index
  or key (passing itself, event type, code; the span-parameter forms pass
  itself followed by up to 15 extra parameters, throwing above that), and
  `update()` runs it. `transformPoint(point)` transforms a point by the
  object's matrix. `CSprite`, `CUIControl`, and `CMenu` inherit it; scripts
  receive `CSprite &`, `uiControl &`, `CMenu &`, or `CObject &` for object
  nodes.
- `scriptstrategy.cpp` binds `CNode` (including `getUniqueId()`,
  `getRadius()`, `findChild`, payload accessors), `CStrategy`
  (create/destroy/activate/deactivate/getNode/setCamera/getCamera/clear/
  sortActive/transforms/update/render/getActiveCount/getActiveNode, and
  `render(camera)`), and `StrategyMgr` (`getStrategy`, `activateStrategy`,
  `deactivateStrategy`, `deleteStrategy`, `*Lst` forms, `sort`, `render`).
  Missing lookups return possibly null handles; bad names throw. A load-thread
  `prepareOnInit` + `forceUpdate` node script must not activate strategies.
  `scriptsprite.cpp` binds dynamic `prepare` overloads with extra sprite,
  strategy, and float parameters (the strategy overload is registered after
  `CStrategy`), `stopAndRecycle`/`stopAndRestart`/`resetAndRecycle`, and
  `getSize()`; `scriptobject.h` binds `transform`, `forceTransform`,
  `getTransPos`, and `transformPoint` for objects and sprites.
- Manager bindings cover list tables, groups, and file loads for
  `ObjectDataMgr`, `LightMgr`, `FontMgr`, `ScriptMgr`, `StrategyMgr`,
  `StrategyLoader`, `MenuMgr`, and `ActionMgr` (XML/JSON where supported).
  `ScriptMgr.clear()` and `CameraMgr.clear()` are not bound.
- Script-only-game loop calls: `StrategyMgr.update`/`transform`/`render`/
  `clear`, `MenuMgr.update`/`transform`, `Device.render()`,
  `HighResTimer.calcElapsedTime`, `StatCounter.incCycle()`; don't duplicate
  them in a game's C++ loop. StrategyMgr update/transform/render/clear and
  `Device.render()` throw during a strategy pass (`CStrategyMgr::isInPass()`).
  `NScriptCamera` binds `CCamera` (view tests, projection size, reset) and
  the `CameraMgr` global (including `reset()`); register after `CPoint` with
  `NScriptStatCounter`.
- Event queue is off by default. `CActionMgr::enableEventQueue()` retains each
  event with the actions it hit; clear it before polling each frame. Scripts
  get `CEvent` (value type, type-checked getters), `EEventType`,
  `EActionPress`, and `ActionMgr` event/query methods (`pollEvent`,
  `isQueueEmpty`, `clearQueue`, `getActionId`, `wasAction`, `wasActionEvent`,
  `wasEvent`, `wasGameEvent`, `wasKeyboardEvent`/`MouseBtn`/`GamepadBtn` by
  mapping names with unknown names throwing and OS repeats ignored, mouse
  positions, `resetLastUsedDevice`). `CSprite`/`CObject` share
  visibility/transform calls via `NScriptObject::Register()`.
- `CNode`, `CObject`, `CSprite`, `CStrategy`, and `uiControl` handles are
  counted proxies (`CScriptRef<T>`, `script/scriptref.h`), never objects; they
  don't keep objects alive, and use after free throws except
  `CStrategy::destroy()` (warns, does nothing). Bindings use
  `NScriptObject::Get<T>()`, `ToRef()`, `WRAP_REF()`, `RegisterCountedType()`,
  `Register(..., true)`; returning adds a ref, taking `@` releases. Counts
  aren't atomic. `CObject::getScriptArg()` returns the proxy; `CMenu` and
  manager globals are uncounted (`CMenu` returns itself).
- Errors abort with `NExcept::CCriticalException`; script builds list every
  compiler message. C++ exceptions inside scripts translate to script
  exceptions and rethrow with call stack from `executeScript()`, so bindings
  need no try/catch. Register value types with `asGetTypeTraits<T>()`, never
  manual flags. The autowrapper takes at most four arguments; longer calls use
  generic calls (see `scriptsound.cpp`).

## AI

- `library/ai/` is a behavior-tree system; `scriptai.cpp` binds it with
  Vulkan names. `CAIMgr` (`AIMgr` global) owns registered script classes,
  loaded trees, head instances, and shared group script objects.
- Scripts register classes from the current module with
  `AIMgr.registerHead/registerLeaf/registerCondition/registerGroup(name,
  className = '')`. Head/leaf/condition constructors take `AINodeData@`
  (leaves/conditions also allow `AIHead@` and `CSprite@`); leaves implement
  `int evaluate()`, conditions `bool check()`, groups implement `IAIGroup`
  (`update()`, `clear()`). Scripts can use `AIHead.execute()`, `recycle()`,
  `resetTree()`, `getGroup()`, `getNodeData()`, `getSprite()`, `getInstanceId()`,
  debug calls, and `AINodeData` getters.
- `<ai>` XML holds named behavior trees; each `<node>` has one behavior
  element: `head`, `composite` (`until_success`, `until_failure`,
  `all_success`, `all_failure`, or `parallel` with `main`/`all`/`any` policy;
  optional `order`/`reactive`), `decorator` (`repeater`, `inverter`,
  `always_succeed`, `always_fail`, `timeout`, `cooldown`, `guard`), `wait`,
  `leaf`, or `condition`. Bad attributes, missing scripts, wrong child
  counts/conditions, and duplicate names throw naming the tree/file.
  `loadFromXML` validates against registered scripts and may run on the load
  thread after registration; construct `CAIMgr` on the main thread first
  because it records the main thread ID. Create, destroy, getGroup,
  clearGroups, clear, and tick are main-thread only.
- The AI clock advances once per frame from `CHighResTimer::GetFrameCount()`
  and elapsed time; each tree's group `update()` runs at most once per frame.
  `CScriptMgr::cleanup()` calls `CAIMgr::cleanup()` before engine shutdown to
  release script objects and references. Debug tracing is controlled with
  `AIMgr.setDebug()` (`treeName` or `CSprite`) and `getActivePath(sprite)`.

## Timers

- `CHighResTimer::CalcElapsedTime()` clamps elapsed time to 0.0001..100 ms,
  updates FPS, increments the frame count, and sets `GetTimeScale()` to
  elapsed / target frame time. Target frame time starts at 60 fps, calibrates
  from the median of the first 60 frames snapped to known refresh rates, and
  never assumes faster than 60 fps. `Restart()` backdates the last time by one
  target frame after a pause/load; `GetFrameCount()` counts updates. Scripts
  bind `getElapsedTime`, `getTimeScale`, `getTime`, `calcElapsedTime`, and
  `restart`.
- `CTimer` matches the JavaScript timer: `Expired(resetOnExpire = false,
  disableOnExpire = false)` accumulates time from `CHighResTimer::GetTime()`;
  `Reset(interval = -1)` keeps the current interval when negative; `Set`,
  `Disable`, `Pause`, `Resume`, `GetElapsedTime` (capped at interval),
  `SetDisableValue`, `GetInterval`/`SetInterval`, `IsDisabled`, and `IsPaused`.
  It is not copyable; all methods are bound to AngelScript.

## Load Count

`NGenFunc::IncLoadCount()` counts each finished file load; `GetLoadCount()`
reads it from any thread for loading bars. XML uses `NParseHelper::openFile()`
(never `XMLNode::openFileHelper()` directly), JSON uses
`NJsonParseHelper::openFile()`, and textures, OBJ meshes, sounds
(`NCodecFactory`), and `NGenFunc::FileToBuf()` (scripts) count where they read
the file. New load kinds must count too. Scripts read the global
`GetLoadCount()`.

## Easing

`utilities/easing.h` has `NEasing` curves and `CEasing`: `linear` and
`in`/`out`/`inOut` of `Quad`, `Cubic`, `Quart`, `Sine`, `Circ`, `Back`,
`Bounce`, `Elastic`, `Pow`, all `EasingFunc(float t, float a, float b)` mapping
t in [0, 1] to 0..1. Back uses amount in `a` (1.7 usual); elastic uses
amplitude `a` (below 1 acts as 1) and period `b` (1, 0.3 usual); pow uses
power `a`. `CEasing::init()` takes seconds, `execute()` advances by frame ms,
and `a`/`b` default to 0. `scripteasing.cpp` binds `CEasing`,
`NEasing::EEasing`, and `NEasing::ease(type, t, a = 0, b = 0)`; invalid types
and non-positive elastic period/pow power throw.

## GUI

- `CUIControl` is the control base; label, button, sub control, button list,
  check box, slider, progress bar, scroll box, and meter derive from it.
  `NUIControlFactory::create()` builds from `controlType`, throwing on unknown
  types. A meter/progress bar can be a node `UI_CONTROL` payload. Controls use
  fixed script keys `CUIControl::SCRIPT_KEYS` in `EControlState` order. A
  control without a `.ctrl` file can load sprites inline from the menu node's
  `<spriteList>`; `prepareSpriteScript(key)` prepares that key on all its
  sprites. Control action `action_event` dispatches `NMenuEvent::ACTION_EVENT`
  (code: CRC16 of `executionAction`, data1: control); `script_execute`
  prepares `executionAction` as a control script.
- Sliders execute their script when a drag ends or the control is
  deactivated/reset; progress bar values are clamped to their min/max.
- Menu events (`NMenuEvent`, from 0x8000 in `gui/uidefs.h`) carry no string
  pointers: tree/menu targets use name CRC16, transition events carry
  `CMenu *` (null from script means any), control events carry the control
  pointer (compared only). `USER_FOCUS_LOST`/`USER_FOCUS_GAINED` are 0x8019/
  0x801A and `ACTION_EVENT` is 0x801B. Game state events start at 0x9000,
  gameplay events at 0x9100. `CONTROL_STATE_CHANGE` routes to
  `onStateChange()` (sub controls forward). Collision quads are world coords
  Y up; hit tests use menu camera `toOrthoCoord(p) - camera.getPos()`.
- `<menu type="modal">` marks a modal menu (unknown types throw). A modal menu
  can't be closed by the user's Escape, Toggle, or Back while idle; a
  control's own action still closes it. Navigate re-sends ACTIVE even when it
  points at the current control, so a one-control menu reactivates after
  focus/mouse deactivation.
- `CMenuMgr` loads list tables and menu actions, resolving action names to
  `CActionMgr` IDs. Call `handleEvent()` after `CActionMgr::handleEvent()`.
  Scroll repeat runs in `update()` from frame time; only top/visible menus
  update/transform; trees render in one 2D batch. `update()` applies developer
  cursor settings from `settings.json`: hide during gameplay, stay hidden in
  menus for gamepad input, lock to window while windowed and hidden. If
  `CDevice::CanLockMouse()` is false (Wayland without pointer constraints),
  hiding only happens in full screen; device calls happen only on state change.
- Load errors throw naming menu/file/control: unknown types/actions/states,
  duplicate names, missing targets/root/default, bad slider/progress values or
  label formats. Scroll boxes only process rows in view; an untextured
  unrotated quad `<stencilMask>` becomes a clip rect, other masks use stencil
  and rows must test it; the wheel only scrolls the box under the mouse.
- While `CActionMgr::isAction()` is false (key capture), `CMenuMgr` sends only
  raw key/mouse/gamepad button releases to trees; control event scripts get the
  key/button code. Interface (HUD) trees are unsupported and throw on
  `interfaceTree="true"`.
- Script bindings (`uiControl`, `CMenu`, `MenuMgr`) follow Vulkan names;
  `findControl()`/`getActiveControl()` return possibly null handles and
  type-specific calls throw on wrong type. `MenuMgr` binds `render()` and
  menu management calls; C++ games load/update/draw menus, script games can
  render them too. `CMenu.getName()` returns the name; the three-argument
  `DispatchEvent(type, code, CMenu @)` carries a specific menu (others use the
  two-argument form); two-argument `DispatchEvent(NMenuEvent::TRANS_IN,
  NTransCode::END)` ends every tree's top transition.
  `uiControl.prepareSpriteScript(key)` prepares a script on all control
  sprites; `CalcCRC16(string)` is a global helper.

## Node Architecture

- `CNode` is a generic tree with parent, children span, CRC16 name, ids, and
  one owned payload (`CObject`, `CSprite`, or `CUIControl`) held via raw
  `CObject *` cast by `m_type` and freed in the destructor. `~CNode()` is
  virtual only so children owned as `CNode` delete correctly. Children live in
  a lazily allocated `SBranch`; names are only `uint16_t m_crcName` via
  `NGenFunc::CalcCRC16()`, with no `getName()`. Each node also gets a unique
  runtime `uint32_t` id from an atomic counter (never reused while the process
  runs), returned by `getUniqueId()` and bound to scripts.
- `CCompositeNode : CNode` groups payloads and runs `init()`, `update()`,
  `transform()`, `render()`, and `calcRadius()`; one non-virtual class handles
  one object or many. Every node in a composite tree is a `CCompositeNode`, so
  walks `static_cast`. C++ uses pointers, scripts counted proxies. Avoid
  `std::variant`, `std::visit`, and lambdas for payload dispatch.
- `setPayload()` sets the payload's `getNode()` back pointer on payloads only.
  Object nodes carry plain `CObject`; scripts receive `CObject &`; `update()`
  runs payload scripts then children. The factory loads payloads (visibility,
  transforms, scripts, font sprite's font) but prepares nothing; `init()` runs
  once on a head after overrides, creating disabled physics bodies, preparing
  `prepareOnInit` scripts, and initializing UI controls.
- `calcRadius()` covers head payload plus children with
  `useSizeForRadiusCalc` (default true); child at offset x with width w counts
  `2|x| + w`, scaled by ancestor scales. Radius lives on `CCompositeNode`.
  Node id is index in `CNodeDataList`.
- `CNodeData` takes exactly one payload element (`<object>`, `<sprite>`,
  `<uiMeter>`, `<uiProgressBar>`) anywhere among child `<node>`s; none or two
  throws. Max 256 nodes per tree (8-bit ids); duplicate name CRC throws.
  `render()` skips hidden nodes and children.

## Strategy

- `CStrategy : CObject` owns head nodes as `unique_ptr<CCompositeNode>`; its
  transform is parent of every head. `loadFromFile()` reads `.strategy`
  templates; `create()` without a template builds a single-sprite node from
  object data using the given group or `defaultGroup` (none throws).
  Create/activate/deactivate/destroy/clear queue changes; `update()` runs
  active heads, activates pending ones (one transform and update, same frame),
  then compacts removals preserving order.
- `sortActive(order = Z_DESCENDING, type = STD_SORT)` records a request (last
  wins); sorting runs at the end of the next `update()` after changes.
  `Z_DESCENDING` sorts by `getPos().z` highest first (lowest z draws on top in
  2D); `Z_ASCENDING` draws highest on top. `NEAR_FIRST`/`FAR_FIRST` sort 3D
  heads by camera depth from the last transform (one frame old); near for
  opaque, far for blended. Only heads sort; children draw tree order.
  `STD_SORT` (`std::sort`) may reorder equal heads, so overlapping equal-z 2D
  heads need `STABLE_SORT`. Later activations go last until next sort. Scripts
  name `ESortOrder`/`ESortType`. Destroying a named head frees its name at
  once; only heads can be destroyed (child throws).
- `render()` uses the strategy camera; `render(camera)` wraps orthographic
  draws in `begin2DBatch()`/`end2DBatch()` and culls heads by position/radius
  per camera cull type. Scripts can read active heads with
  `getActiveCount()`/`getActiveNode(index)` (possibly null when out of range),
  update/render the strategy directly, and get the camera.
- `CStrategyMgr : CManagerBase` owns strategies by name. `addStrategy` loads
  list-table files or makes an empty strategy. Active strategies run in
  activation order until `sort()` orders once by `getPos().z` highest first
  (`std::sort`, equal z may change order); later activations go last until the
  next sort. Activate/deactivate/delete/sort during a pass are queued and
  applied after it (sort last), so a script can delete its own strategy.
  `clear()` is immediate and not during a pass. Only the main thread changes
  strategies; the manager records the thread that first uses it and throws on
  any other.
- `CStrategyLoader : CManagerBase` loads `.loader` files; its list table maps
  groups (e.g. `-run-`) to files and unknown groups throw. Each `<strategy>`
  calls `addStrategy` (duplicates throw), sets camera/lights/transform, creates
  `<node>` instances, and activates only for `activate="true"` (main thread).
- A loader `<node>` passes XML to `create()`: a payload element overrides the
  head; child `<node name>` with one payload element overrides that descendant.
  Overrides set visibility, transforms, sprite `frameIndex`, `<script
  prepare="key">`; payload type must match or it throws. Preparing a
  `prepareOnInit` script throws (init prepares it). Radius is computed after
  overrides. Object data holds reusable creation data; strategies hold
  instance behavior. `UI_CONTROL` is for in-game sprite controls, not menus.

## Cameras

- `CCamera` checks view bounds with `inView`/`inViewX`/`inViewY` and
  `inViewWrapped(pos, radius, wrapSpan)`, which also tests the position shifted
  by `±wrapSpan` on X. `setProjHeight()` updates the orthographic projection
  width/height (positive values only).
- `CCameraMgr::load()` saves each camera's loaded transform/visibility with
  `CCamera::captureInitialState()`; `CCameraMgr::reset()` restores every
  camera to that state (`CCamera::reset()`), so level restarts recover camera
  motion. Scripts bind the `inView*` methods, `getProjSize()`, `reset()`, and
  `CameraMgr.reset()`, plus `CStrategy.render(camera)` and `getCamera()`.

## Collision

- 2D only. Object data has `<collision filterCategoryBits filterMaskBits
  collisionSignal>` with one shape: `pointList`, `circle`, `lineList`,
  `rectList`, or `polygonList`. Each shape sets broad radius with `radius` or
  `radiusFromVisual` (one, not both; `radiusModifier` adds to unsquared
  radius), plus shape options (`pointsToModelView`, `optionalPointCheck`,
  `rectFromVisual`, `rectAsSizeModifier`, `rectToModelView`). Filter bits are
  decimal or `0x` hex (`NParseHelper::loadBits()`). Object collision replaces
  default; bad data throws naming the object.
  `CObjectCollisionData2D::createFromData()` converts to centered Y-up model
  space and sets final squared radius once.
- `CSprite` owns `CCollisionComponent2D` when 2D data has collision
  (`getCollisionComponent()`). `transform()` updates shapes only when matrix
  changed or stale after enable/offset; radius scales with matrix including
  parents. Checks allocate nothing and count pairs in `CStatCounter`. Each
  component keeps its filter mask bits from data and allows runtime
  `setFilterMaskBits()`/`getFilterMaskBits()` (other objects' checks use the
  target's current mask). `getPolygonCount()`, `getPolygonPointCount()`, and
  `getPolygonPoint()` expose model-space polygons with range checks; scripts
  bind these and the filter mask calls on `CSprite`.
- `checkForCollision(strategy, checkChildren = false)` checks active heads
  (skipping deactivation/deletion), optionally children; returns first hit,
  never self. Targets need enabled component and checker category bits sharing
  target mask bits. Uses last transform (scripts run before transform); check
  each strategy separately, nearest first.
- Pairs: circle/rect/polygon hit all shapes; point hits circle/rect/polygon;
  line hits circle/line/rect/polygon; point-point and point-line never hit.
  Broad phase uses squared distance vs `2 * (r1² + r2²)`; circle-circle exact;
  line-circle uses clamped segment. Rects are axis-aligned (rotating sprites
  need polygons). A line/rect wholly inside another shape hits only with
  `optionalPointCheck`.
- `sweepForCollision(strategy, moveX, moveY, maxStep, checkChildren = false)`
  checks start and each step before end, stopping at first hit; point/circle
  only, `maxStep > 0`, finite move, max `MAX_SWEEP_STEPS` (256), else throws.
  `offsetTransform()` shifts component shape/center (not sprite) until next
  transform; point/circle only.
- Collision signal is one static slot (`setSignal`/`clearSignal`), called
  before return when checker data sets `collisionSignal`; shared_ptr copy, no
  allocation; empty clears. A state sets it in `Init()` and clears before
  freed. `scriptcollision.cpp` binds sprite collision calls (all but
  `hasCollision` throw without data) and `SetCollisionSignal(@func)`
  (funcdef `CollisionSignal`, holds reference, null clears); the script
  function runs to completion on a pooled context and must not `Suspend()`.
  Cleanup clears the slot.

## Physics

- Box2D 3.2.0 is unmodified in `../box2d/` (C API ids, fixtures are shapes).
  Physics is Y up (negate downward values). Object data `<physics world>` has
  optional `<body type linearDamping angularDamping fixedRotation>` and
  `<fixtureList>` of `<fixture shape radius chainLoop friction density
  restitution sensor>` with optional `<collisionFilter>`, `<vertList>`, and
  `<sizeMod>`. Shapes: circle (radius px), polygon (3–8 verts or object rect
  with size mods), edge (2 verts), chain (2+ verts, 3 for loop, one-sided, not
  sensor). Verts are art pixels top-left. Body overrides defaults; fixtures
  update defaults in order. `CObjectPhysicsData2D::createFromData()` converts
  to centered Y-up model space; bad data throws naming object.
- `CPhysicsWorld2D` loads `<physics2d>`: `<settings active threaded>`,
  `<gravity>`, `<stepping velocity position fps>`, `<conversion
  pixelsPerMeter>`, optional `<beginContactListener>`/`<endContactListener
  group script>`. Sub steps = `(velocity + position) / 2`. `fixedTimeStep()`
  runs at most 5 steps/frame and drops rest after a stall; `getTimeRatio()` is
  leftover fraction; `variableTimeStep()` steps frame time. Worlds step only
  while active; serial on main thread unless `threaded="true"`, which runs
  solver tasks on `CThreadPool` during update, before rendering uses the pool.
- `CPhysicsWorldMgr2D : CManagerBase` loads one world per list table group
  (`LoadGroup`, `FreeGroup`, `getWorld`, `clear`). Game states step worlds
  before strategy updates.
- `CPhysicsComponent2D` gives a sprite its body in pixels/radians.
  `CSprite::initPhysics()` creates it in the object-data world (must be
  loaded); `CCompositeNode::init()` creates bodies disabled after overrides.
  Only node-tree sprites get bodies; any sprite node may have one in strategy
  space, child pose combines ancestors, shapes scale with sprite; unequal
  parent X/Y scale throws. Moving strategy/parent doesn't move bodies. After
  each step moved bodies get poses; after scripts, `CCompositeNode::update()`
  blends last two poses by time ratio converted to parent space; stopped head
  left alone. `setTransform()` jumps sprite and wakes body; angles use exact
  cos/sin (`makeRot()`), not `b2MakeRot()`. Strategy enables head bodies on
  activation, disables on leave; node free destroys body. Components check
  `b2World_IsValid()` before body (`b2Body_IsValid()` can pass for reused
  world slot).
- After each step worlds send begin/end contact/sensor events to C++ signals
  (`setBeginContactSignal`/`setEndContactSignal`, empty clears) then contact
  scripts with both sprites (sensor first); destroyed shapes skipped. Scripts
  run via `CScriptMgr::call()` outside the step; may move bodies, create/
  destroy nodes, delete strategies, not `Suspend()`. A contact whose sprite
  C++ freed skips script; listeners stepping/freeing their world throw.
  Listeners resolve at load and must match funcdef `ContactListener`
  (`void f(CSprite &, CSprite &)`), so register `NScriptPhysics` and build the
  script group before loading worlds.
- Box2D isn't thread safe: don't touch a world on the main thread while the
  load thread creates bodies.
- `scriptphysics.cpp` binds sprite calls (`setPhysicsTransform`,
  `setLinearVelocity`, `getLinearVelocity`, `setAngularVelocity`,
  `getAngularVelocity`, `applyLinearImpulse`, `applyForce`, `applyTorque`,
  `applyAngularImpulse`, `setPhysicsAwake`, `isPhysicsAwake`,
  `isPhysicsEnabled`, `hasPhysics`; all but `hasPhysics` throw without body)
  in pixels/radians (torque/angular impulse Box2D units), world calls
  (`fixedTimeStep`, `variableTimeStep`, `setActive`, `isActive`), and
  `PhysicsWorldManager2D` load/list/create/destroy/get/clear methods. World
  handles are valid only until their group is destroyed.

## 2D Rendering

- No per-draw option flags: use a separate shader (registered in
  `CShaderMgr`) or templated span loop. Texture shaders use the `text` prefix
  (`textTintAlphaBlend` for GUI, `textColorModAlphaTest` for tinted cutouts),
  solid shaders use the `solid` prefix (`solidAlphaBlend` for solid fills,
  `solidNoAlphaTest` for opaque untextured boxes, and `solidAlphaTest` for
  unblended full-alpha-tested boxes). Filter
  shaders (`FilterShaderFunc`, registered with
  `CShaderMgr::registerFilterShader()`) get the texture and 32.32 fixed-point
  texel position instead of one texel; object data names them and span loop
  `FILTER` template parameter calls them without per-texel checks.
  `textTintAlphaBlendBilinear` is premultiplied bilinear for scaled/rotated art.
- Object data `mesh genType="null"` makes an inactive visual component (no
  draw, but its size/collision data still works).
- `CVisualComponent2d::setShaderOverride()` sets a temporary fragment shader
  for the sprite; `nullptr` restores the object data's shader (used by
  Invaders' battle-time crossfade).
- `CTextureMgr` uses stb_image for JPEG (baseline/progressive), PNG, TGA, HDR
  (to 8-bit), and BMP; adding a format needs its `STBI_ONLY_*` define. Null
  texture is a solid draw sampling a 1×1 white texel.
- `<stencil mode="write|test_equal|test_not_equal" ref="1"/>` selects stencil
  state; solid write fills spans, textured write marks nonzero alpha, writes
  don't draw color. `RenderTriStrip2d` is templated on stencil op so unmasked
  draws stay plain. `clearStencilBuffer()` clears only rects masks wrote.
- Global additive color lives in `CSoftwareRender`; scripts set it via
  `CVisual` (registered after `CColor`), `applyAdditiveColor()` multiplies the
  finished frame (threaded SSE) unless white. A game render clears stencil
  masks before drawing and applies additive color before flip.
- `setClipRect()` (window pixels, x2/y2 exclusive) clips until
  `clearClipRect()`. `setViewport(CRect<float>)` maps 2D NDC into a rect in
  window pixels and clips 2D draws to it; `clearViewport()` restores the
  aspect-locked display rect, and `setSurface()` resets to it. `CDevice::
  SetViewport(x, y, width, height)` maps a design-space rect through the
  display rect; `CDevice::ClearViewport()` restores the full view; the script
  bindings are lowercase `setViewport`/`clearViewport`. Wrap draw groups in
  `begin2DBatch()`/`end2DBatch()` for one strip dispatch; order is kept within
  strips. 2D positions/UVs snap to 1/256; UV is a plane per triangle sampled at
  each span's first pixel center nudged 1/1024 inward. `toOrthoCoord()`/
  `toScreenCoord()` map via the aspect-locked display rect.
- Text: `CFontMgr` loads `font.json` (BMFont `.fnt` + `.png`); genType `font`
  becomes `CVisualComponentFont`, driven with `setFontProperties()` or
  `loadFontPropFromXML()`, then `createFontString()`. Glyph quads are one mesh
  in reused storage rebuilt only on change; all strings share one dynamic font
  IBO (`CVertBufMgr::CreateDynamicFontIBO()`) that grows to longest string and
  can move, so fonts reacquire it before each draw. `\n` breaks a line; `|` is
  ordinary.

## Lighting

Gouraud (per-vertex) and Phong (per-pixel) are exclusive compile-time
selections in `common/lightdefs.h`. Ambient, Directional, Point, and Spot
lights live in `common/light.h`; spot cones store cosines of half-angles
(`m_innerCone`, `m_outerCone`). Transform normals with the model matrix only.
Gouraud runs per vertex in `render3D()`, perspective-divides color, and
interpolates via `CTriangleSlope` (16-pixel affine runs, 8.16 fixed point).
Phong interpolates world normal/W, recovers/normalizes per pixel, and calls
`computeVertexLighting()`; it currently passes zero world position, so
point/spot lights evaluate at (0, 0, 0). Do not change `CVertex` layout between
models; Phong per-triangle data belongs on `CRender3d`. `CSprite::render()`
passes model matrix/camera to `CVisualComponent3d`, which builds MVP/world
matrices. `CLightMgr` uses list-table/group loading (`<lightList>` root);
`CSprite::setLights()` stores a raw pointer, so the vector must outlive the
sprite (capture manager results with `const auto &`).

## Input

- Windows push key, mouse button, motion, and `EVENT_MOUSE_WHEEL` events (one
  notch 1.0; +y up, +x right; wheel maps to no actions). `CWindowsWindow`
  drops mouse motion events whose screen position is unchanged, since
  `ClipCursor` emits those for cursor locking and they would otherwise switch
  the active device back from the gamepad.
- Cursor control: `CDevice::SetMouseVisible(bool)`, `SetMouseLocked(bool)`
  (windowed and full screen), `CanLockMouse()`; `IWindow` mirrors them.
  `CMenuMgr::update()` applies settings; no script bindings. X11 uses blank cursor and
  `XGrabPointer(confine_to=window)`; Windows uses `WM_SETCURSOR`/`SetCursor`
  and `ClipCursor`; Wayland uses `wl_pointer_set_cursor`, cursor-shape or
  cursor-theme fallback, and `zwp_pointer_constraints_v1.confine_pointer`.
  Without pointer constraints, locking is a no-op and hiding only happens in
  full screen. Focus loss releases lock/shows default, focus regain reapplies;
  `Show(false)`/`Destroy()` reset; same-state calls do nothing. Leaving full
  screen for windowed mode in the Windows, X11, and Wayland windows shows and
  unlocks the cursor and clears the last-used device so the player can use the
  mouse; the next mouse or gamepad input reapplies the normal cursor state.
  Generated Wayland protocols live in `system/`.
- `CGamepadMgr` uses no SDL: Linux evdev `/dev/input` + inotify; Windows XInput
  (empty slots checked once a second) + Raw Input for other pads. Pads use SDL
  joystick numbering and `gamecontrollerdb.txt` mappings (`platform:Linux`/
  `Windows`, last line wins, crc then ignore version), with SDL's guessed Linux
  fallback (Sony swaps BTN_X/BTN_Y) and node-open rules (DB match or
  BTN_GAMEPAD, excluding sensor/touchpad/mouse). Steam virtual pad (28de:11ff)
  is skipped unless `SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD` is set;
  `SDL_GAMECONTROLLER_IGNORE_DEVICES` and `_EXCEPT` (including `@file`) are
  read once in `init()`. Raw Input reads HID joysticks/gamepads (usage page 1,
  usages 4/5) via message-only window; `IG_` paths are XInput; numbering
  follows DirectInput; GUIDs match SDL/PIDVID forms; unlisted pads ignored.
  Windows links `hid` and `xinput9_1_0`; the DB counts as a load via
  `FileToBuf()`.
- Gamepad events: `EVENT_GAMEPAD_ADDED`/`REMOVED`, `BUTTON_DOWN`/`UP`, `AXIS`;
  sticks ±32767 +y up, triggers 0..32767. Triggers past half and sticks past
  20000 also act as buttons (`L STICK UP` binds normally). Without focus pads
  read idle; pad IDs reuse lowest free. Game loop calls `init(path)` after
  window creation, `poll()` after window `PollEvents()`, `setFocus()` on focus
  changes, `cleanup()` in destructor.
- `CActionMgr` loads keyboard/mouse/gamepad bindings from
  `controllerMapping.json` with Vulkan gamepad names; every pad drives all
  actions. `getControllerPosLeft()`/`Right()` give -1..1, +y up, past circular
  dead zone (`CSettings` percentage) from furthest pad; dead-zone stick doesn't
  set last device. Game loop calls `handleEvent()` before state; states use
  `wasAction(id, press)` with ID from `getActionId()` (max 64 actions). OS key
  repeats hit no actions.
- Rebinding (`resetAction()`) changes memory; `saveToFile()` saves and
  `resetKeyBindingsToDefault()` saves reset. Only configurable player-visible
  bindings go in the save file; `loadFromSaveFile()` copies them so mapping
  changes still load. Groups: exclusive (toggle/escape, checked every input),
  menu (other `menu_action` actions, only while a menu is open), gameplay
  (rest); `loadMenuActionFromXML/JSON()` sets them. Menu and gameplay actions
  may share a key; two in one group can't. Binding a configurable key moves it
  from another same-group action, setting that action to `---` (named in
  `unboundAction`); exclusive/group-hidden conflicts are refused (empty result,
  `configurable` false, no change).

## Window Resize and Projection

X11, Wayland, and Windows are resizable; windows push `EVENT_WINDOW_RESIZE`,
but resize work is deferred to `CDevice::HandleResolutionChange()` from the
game event loop. Never resize the framebuffer or rebuild projection while
rendering. 3D framebuffer matches the window; perspective uses fixed vertical
FOV with aspect-adjusted horizontal FOV. 2D uses an aspect-locked centered
display rect; `CSoftwareRender` derives `m_halfDisplay`/`m_displayOffset` from
`CSettings::getNativeAspectRatio()`, leaving extra space black. In
`settings.json`, `device.resolution` is the 2D design size (`getDeviceSize()`)
and alone sets `m_nativeAspectRatio`; `display.resolution` is only the starting
window size; resize/save must not change design size or aspect ratio.
Windows presents software-rendered frames through a DXGI flip-model swap
chain (`DXGI_SWAP_EFFECT_FLIP_DISCARD`, `Present(1, 0)` when VSync is enabled):
rendering stays in software CPU buffers, and D3D11 is only used to upload the
finished frame and present it. Each game links `d3d11`, `dxgi`, and `dxguid`,
and embeds `source/app.rc`/`app.manifest` (Windows 10 `supportedOS`; MSVC uses
`/MANIFEST:NO` to avoid a duplicate manifest).

+Y is up in 2D/3D (screen mapping negates Y); UV y1 is texture top row, OBJ
stores `1 - v`, data from Vulkan (Y down) negates Y. `CTriangleSlope::EST_LEFT`
walks to next vertex because screen Y is inverted; `render2D()` picks slopes
from winding, 3D does not (back faces get negative span width and skip). Matrix
builders initialize themselves and perspective sets `m_33 = 0`. Consumers keep
camera references, not copies, so `rebuildProjectionMatrix()` stays visible.

## Sound System

- `sound/` has no SDL/SDL_mixer dependency; XML groups use `<load>` elements,
  script playlists use `<sound>`, `<fade>`, `<stop>` steps.
- `CMixEngine` owns an `IAudioDevice`, audio thread, and one channel pool per
  type (`music`, `ambient`, `dialog`, `effect`), plus type/master volume and
  enable. `CSoundMgr` leaves master at 1/on and uses its own switches.
- `audiodevicefactory.cpp` selects ALSA on Linux (order `pipewire`, `pulse`,
  `default`, `plughw:0,0`) and WASAPI on Windows. Devices own the audio thread:
  ALSA wait/mix/write (`snd_pcm_wait` 100 ms, tries `SCHED_FIFO`); WASAPI
  event-driven `WaitForSingleObject` + MMCSS `"Pro Audio"`. Mix F32; ALSA
  S16LE, WASAPI F32 AUTOCONVERTPCM; hot loops use SSE.
- WAV built in; OGG (stb_vorbis), MP3 (minimp3), FLAC (dr_flac) bundled
  header-only. `NCodecFactory::load()` detects magic bytes and decodes whole
  file; streams use `loadStreamData()`/`openStream()`. `shutdown()` clears play
  state under mutex, stops/joins stream thread and frees stream slots, then
  closes device and joins it. Null sound data before owners die.
- `stream="true"` keeps compressed bytes in `CStreamData` and decodes through
  `IStreamDecoder`; only OGG/MP3/FLAC stream (WAV throws), mono/stereo. Stream
  thread keeps a ring per streaming channel, resamples, rewinds loops, frees
  stopped decoders. Audio thread only reads rings (no decode/alloc/free/lock);
  empty ring plays silence and logs debug.
- Every `SWavData` passed to `CMixEngine::playSound()` must outlive playback;
  final volume is `sound_volume * bus_volume * master_volume * bus_enabled`;
  volumes 0..1; `play()` takes `loop`. `playSound()` returns `SSoundHandle`
  (channel + generation); stale handles ignored, never use raw channel indices.
  Channels prefer free ones, then replace oldest active non-looping, unpaused
  channel (loops/paused not stolen).
- Sound XML `<load>` attrs: `type`, `stream`, `defaultVolume`, `initVolume`,
  `playOnLoad`, `loop`, `maxVoices`, `pitchRange`, `volumeRange`; bad/unknown
  throws. `CSound` has voices up to type channel count in `settings.json`,
  uses free/oldest voice; looping play or play while paused/looping stops every
  voice first; each play picks random rate/volume once, `setVolume()` scales by
  voice random volume.
- Channels use 16.16 fixed-point rate; rate 1.0 stays on original SSE
  `mixChannel` path bit-identical to unpitched, others use `mixChannelPitched`
  with linear interpolation (no alloc/calls/division in inner loop). Streams
  play at rate 1.0.
- Fades run on audio thread (`fadeChannelTo()` per buffer, then none/pause/
  stop); `CSound::fadeTo()` scales target by random volume; paused voice takes
  result immediately; `play()`/`stop()`/`setVolume()` cancel; `getVolume()`
  reads live mid-fade.
- `CSoundMgr` owns named channels holding `CSound *` into group maps;
  `freeGroup()` forgets freed sounds, including playlist copies, in channels
  and script playlists (`forgetSound()`). Group/ID calls check playlists first
  (act on last played, except `play()` plays next). Random/sequential
  `CPlayList`s hold sound copies with own voices; `CSound` isn't assignable;
  random playlist shuffles order not sounds. `stopGroup()`,
  `pauseLoopingSounds()`, `resumeLoopingSounds()` cover copies.
- `pauseAll()` silences mix and script clocks until `resumeAll()`, leaving
  channel pause flags and `isPlaying()` true. Script playlists
  (`playtype` `together`/`inOrder`) hold `CSound *` into group maps, possibly
  another group via `group=` (must be loaded); `freeGroup()` throws if another
  group's playlist uses it. `update()` advances scripts once per frame; scripts
  run until all steps started and no sound held; `pause()` freezes clock; script
  IDs throw on `setVolume`/`getVolume`/`fadeTo`; group stop/pause/resume also
  act on scripts.
- `settings.json` `sound` has `frequency`, `sound_channels`, `chunksize`, and
  `channels` per type; `CMixEngine` sizes pools once in `init()`. Count 0
  (default ambient/dialog) means unused and loading that type throws.
  `CSoundMgr` has in-memory on/off switches (all on by default; `init()`
  restores saved values from `CSettings`); off blocks new plays/resumes but
  playing sounds continue; `play()` still stops looping/paused plays and
  replaces oldest first. Focus loss/gain calls
  `CSoundMgr::pauseAll()`/`resumeAll()`.

## Settings and Save File

`settings.json` holds static startup settings; never write player choices to
it. `CUserSettings` stores choices in `data/settings/usersettings.json` on all
platforms; missing/unreadable/wrong-version saves start empty, save failures
are reported without throwing. `CSettings::loadFromJSON()` reads `settings.json`
then the save. Choices: windowed resolution (`getResolution()`), full screen,
gamepad dead zone (saved as a 0–1 fraction like `settings.json`; older
whole-percentage saves are still accepted), master sound and per-type sound
switches (`enabled`, `music`, `ambient`, `dialog`, `effect`), and key bindings. Full screen fills
desktop; native aspect ratio comes only from `settings.json`
`device.resolution`. Scripts change full screen, dead zone, and sound switches
via `Settings` and window size via `Device.changeResolution()`;
`Settings.saveSettings()` and `ActionMgr.saveToFile()` write
`usersettings.json`.

Developer-only cursor flags under `device.cursor` in `settings.json`:
`hideDuringGamePlay`, `lockToWindow` (default false), applied by
`CMenuMgr::update()`; never saved, shown in settings menus, or cleared by save
version resets. Hiding and locking are independent; locking runs during
gameplay in windowed and full screen mode when `CDevice::CanLockMouse()` is
true. Hiding is limited to full screen when `CDevice::CanLockMouse()` is false.
