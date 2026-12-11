# Strategy System Plan

Build the strategy layer on top of this engine's `CNode`. A strategy owns
node trees made from `.strategy` templates, creates and removes them while
the game runs, gives them a parent transform, a camera, and lights, and
updates, transforms, and draws them. Take the C++ structure, XML formats,
and script names from Vulkan, the bug fixes and load-time checks from the
JavaScript engine, and keep every per-frame path free of string lookups,
allocations, and per-node searches. The work runs in six phases. **Each phase ends with a stop for Howard's review**, and no phase
starts until the one before it is approved.

Phase 1 fixes the node system the strategy builds on. Phase 2 builds
`CStrategy` and `CStrategyMgr`. Phase 3 adds `.loader` files. Phase 4 binds
strategies and nodes for scripts. Phase 5 moves the run state's content
into a strategy, with a health bar sample that finally runs `CUIMeter`.
Phase 6 tidies up and measures.

All new code uses 4 spaces (no tabs), the `//` header style, single exit
points, and C++26, per `library/AGENTS.md`. Nothing is committed; Howard
reviews and commits each phase.

---

## Before you start

This plan is meant to be executed in a thread that has not seen how it was
written. Everything needed is here or in the files it names.

- **Get the open questions answered first.** The last section lists 11
  numbered questions with recommendations. Ask Howard for his answers
  before phase 1, then rewrite the phases to match and turn the section
  into an answered-questions table, as `gui_plan.md` does.
- **Read the guidance files.** `gameTemplate/AGENTS.md` and
  `library/AGENTS.md` (its Node and Strategy Architecture, 2D Rendering,
  GUI, and AngelScript sections matter most). Every rule there applies.
- **Howard's working rules,** from the GUI and node work:
    - Never commit. Howard commits each phase himself and asks for a
      commit message.
    - Stop after each phase and report: what changed, what was verified
      (with screenshots for anything visible), behavior changes, and what
      couldn't be tested.
    - Speed first: nothing extra in render or update paths. A draw or node
      that needs something different gets its own code path, never a flag
      the common path checks.
    - No `std::variant`, `std::visit`, or lambdas for node payload
      dispatch. Raw `CObject *` payload cast by `m_type`, as `CNode` does.
    - Prefer a single exit point; `getSprite()`/`getControl()` keep their
      early returns.
    - Not every file follows the same pattern; don't force one onto data
      that has its own format.
    - All loading happens on the load thread after the logo shows
      (`CStartUpState::AssetLoad()`), never in a state's constructor.
    - Strategy is where position, rotation, scale, and scripts live;
      object data keeps texture, mesh, color, and shader. `UI_CONTROL`
      nodes are for in-game controls such as health bars, never the menu
      system.
    - Render order is insertion order. Lights and cameras are passed down
      by the strategy. Physics waits until a game needs it.
- **Builds,** from `gameTemplate/`: `cmake --build release -j16` and
  `cmake --build build -j16` (debug). Both must build with no warnings.
- **Run from `gameTemplate/`**, since data paths are relative:
  `./release/source/gametemplate`.

---

## What exists today

| Area | State in this engine |
|---|---|
| `CNode` | One class, raw `CObject *` payload cast by `m_type`, CRC16 names, lazily allocated `SBranch` for children. Nothing creates a node yet. |
| Node factory | Builds sprite, object, and UI control (meter, progress bar) nodes from `CNodeDataList`. Sprites load only their transforms: no scripts, no `prepareOnInit`. |
| `CNodeDataList` | Flattens a `<node>` tree. Holds a reference into its own vector while it grows (`nodedatalist.cpp` `loadNode`), so the parent ID it reads can come from freed memory. The 255-node limit is checked once, before any node is counted. |
| `CNodeData` | Takes the first child element as the payload XML, while the type comes from scanning every child, so a child `<node>` written before `<sprite>` gives the wrong XML. |
| Size and radius | `calcSize` reads only branch sizes, so a sprite never adds to its tree's size and the radius used for culling is wrong. |
| Strategy, strategy manager, loader | Missing. |
| Camera culling | `CCamera::inView`, `inViewX`, and `inViewY` and the cull type exist; nothing calls them. |
| 2D batching | `begin2DBatch()`/`end2DBatch()` work. A 3D draw inside a batch renders at once, ahead of the batched 2D draws. |
| Lights | `CLightMgr` groups; `CSprite::setLights()` keeps a raw pointer. The run state sets them by hand. |
| Sprite scripts | `loadScriptFromNode`, `prepareOnInit`, `prepare`, `stopAndRecycle`, `resetAndRecycle`, script pooling, and sprite bindings work. |
| Physics, AI behavior trees | None. Both stay out of this plan. |
| Run state content | Three backgrounds, an enemy, a 3D logo, and a cube, built by hand in `CRunState`. |

---

## Design decisions

These choices apply to every phase. Each one names the problem it fixes.

1. **The strategy owns its nodes.** `std::vector<std::unique_ptr<CNode>>`
   for active heads, and owning containers for pending and inactive named
   heads. No `CNodeMgr`, as decided in the node work. Vulkan's raw
   pointers leak a node on `destroy` of a pending or inactive instance and
   on a throw in `create`.
2. **The strategy is a `CObject`.** Its transform is the parent of every
   head node, as in both engines. This replaces Vulkan's `CWorldValue`
   `setPos`/`incPos` (whose `incPos` adds the running total) and
   `incActiveVecPos`: move the strategy instead.
3. **Changes during a frame are queued.** `create`, `activateNode`,
   `deactivateNode`, `destroy`, and `clear` only queue. After the node
   update loop the strategy drains the queues in one fixed order:
   deactivate, delete, activate. The activate loop walks by index
   and rereads the size each pass, so a node created by an activating node's
   first update activates the same frame without invalidating anything
   (Vulkan's range-for over a vector it pushes to is undefined behavior).
4. **Activation runs one transform and one update** (JavaScript fix), so a
   new node's first script runs with a real position.
5. **Each queue holds a node once.** A node carries a small state
   (pending, active, inactive, queued for delete).
   Double `activateNode`, `deactivateNode` then `destroy`, or `clear` then
   `destroy` in one frame are no-ops instead of Vulkan's double entries,
   dangling pointer, and use-after-free.
6. **Removal is one pass per frame.** Removed heads are marked, then the
   active vector is compacted once, keeping insertion order (Howard's
   render-order decision). Vulkan and JavaScript erase one node at a time,
   each an O(n) search plus an O(n) shift.
7. **Strategy-level changes during the frame are queued too.**
   `activateStrategy`, `deactivateStrategy`, and `deleteStrategy` called
   while the manager updates, transforms, or renders take effect after that
   pass. Vulkan changes the vector it is iterating and can delete the
   strategy whose script is running.
8. **Names resolve outside the frame.** Templates and instances are found
   by name only in `create`, `getNode`, and the loader. Game code and
   scripts keep the returned `CNode *` (or handle). A named instance knows
   its own map entry, so destroying it never scans the name map (JavaScript
   scans every name on every delete).
9. **Nodes are referenced, not handled.** Script and C++ calls take the node
   itself, as in JavaScript. Vulkan's 16-bit handles wrap after 65,536
   creations, children included, and a stale handle can destroy the wrong
   node; finding a node by handle is also an O(n) search.
10. **A strategy draws its 2D nodes in one batch.** When the strategy's
    camera is orthographic, its render wraps the nodes in
    `begin2DBatch()`/`end2DBatch()`, one strip dispatch per strategy
    instead of one per sprite. Perspective strategies draw unbatched, so 3D
    draw order never changes.
11. **Cull only heads, and only when the camera asks.** Per the camera's
    cull type, test the head's transformed position and radius; skip the
    test for `CULL_NULL`. A hidden node skips its children (JavaScript).
12. **One radius model, from JavaScript.** A head's radius covers its own
    object plus every child marked `useSizeForRadiusCalc`, counting a child
    at offset x with width w as `2|x| + w`, times the head's scale. It is
    computed at creation and again after loader overrides, never per frame.
13. **One prepare per script.** Node creation runs `prepareOnInit` once,
    after loader overrides are applied. Vulkan's override path calls
    `init()` again and starts a second copy of every `prepareOnInit`
    script.
14. **Load-time validation** (from JavaScript), each a
    `NExcept::CCriticalException` naming the file, strategy, and node:
    duplicate strategy, node template, or instance names; two nodes in one
    template with the same name CRC; a node with no payload element or with
    two; a non-number `id`; ids outside 16 bits; more than 255 nodes in a
    template; an unknown parent; a loader `active` other than true or false;
    a loader child override with no payload; an unknown camera or light
    group; an unknown strategy in `get` or `activateStrategy`.
15. **Data is XML, as in Vulkan.** List tables are `<listTable>` files read
    by `CManagerBase::LoadListTable`; `.strategy` and `.loader` keep
    Vulkan's elements and attributes. The loader reads the `id` attribute
    (Vulkan ignores it) and applies it to the head and its children
    (JavaScript fix). Vulkan-only parts are dropped: `cmdBufPool`, command
    buffers, the extra camera, and `type="uiControlNode"`.
16. **The load thread may load strategies but never activates them.**
    `CRunState::Load()` already runs on the load thread. Loading a strategy
    builds its nodes and prepares their `prepareOnInit` scripts, which is
    safe because no script runs on the main thread until the load completes
    (the rule the menus already follow). Only the main thread activates a
    strategy, so the manager's active list is never touched by two threads.
    Vulkan inserts into the manager and prepares scripts from its load
    thread with no locking.
17. **One update order for every node.** Node update runs
    the payload's scripts, then its children, in one order for every node
    type. Vulkan updates leaf sprites and branch sprites in different
    orders and never runs the scripts it loads on object nodes.
18. **No physics, no AI, and no object pool.** No physics update in the
    node loop and no behavior trees. No pool of removed trees for reuse:
    the JavaScript engine pools to avoid garbage collection, which C++
    doesn't have, and a spawn here costs microseconds against a 2 to 3 ms
    frame. A game that spawns in bulk can add a pool later without
    changing `create` and `destroy`. Both engines' physics coupling sits in the sprite, so
    it can be added later without changing the strategy's shape.

### Vulkan bugs the port fixes rather than copies

- `addToActiveList` range-for while scripts push to the same vector
  (`strategy.cpp:463`).
- Double `activateNode` puts a node in the active list twice; a later
  `destroy` leaves a dangling entry (`strategy.cpp:279`, `514`).
- `removeFromActiveList` reads a node freed earlier the same frame
  (`strategy.cpp:487`).
- `destroy` leaks pending and inactive nodes (`strategy.cpp:514-540`).
- `clear()` then `create()` in one frame deletes the new node; `clear()`
  de-duplicates in O(n²) (`strategy.cpp:50-77`).
- Strategy activate, deactivate, and delete change the vector being
  iterated (`strategymanager.cpp:94`, `134`, `172`).
- Grandchildren are transformed twice (`rendernode.cpp:96-103`).
- Object-node scripts are loaded but never run (`objectnode.cpp:36`).
- Loader overrides prepare `prepareOnInit` scripts a second time
  (`sprite.cpp:103-112`).
- The payload XML is the first child element, not the typed one
  (`nodedata.cpp:31`); the same bug is in this engine.
- The 255-node limit is checked before counting (`nodedatalist.cpp:51`);
  the same bug is in this engine.
- `create` leaks on a throw and queues a node before its duplicate-name
  check throws (`strategy.cpp:236-264`).
- `find<T>` returns `*nullptr` (`strategymanager.h:86`).
- Script binding `iNode & next()` reads a parameter it never gets, and
  `loadStrategy` is bound with the wrong `this` (`scriptstrategy.cpp:163`,
  `207`).
- Loader `id` attributes are ignored.
- The radius ignores child offsets and scale (`spritenode.cpp:44-58`).

### JavaScript bugs the port avoids

- `deactivateNode` twice in a frame, or `clear()` twice, queues a node
  twice and throws on the second removal (decision 5 covers it).
- `deactivateNode` on a node created this frame only warns and the node
  activates anyway.
- `UIControlNode.render()` draws its children when the control is hidden.
- `deleteStrategy(strategyObject)` warns and never deletes.
- An unknown camera id silently falls back to the default camera.

---

## Phase 1: Node fixes and groundwork

**Goal:** a node system the strategy can trust.

- Fix `CNodeDataList::loadNode`: pass the parent's node ID by value, not a
  reference into the vector that grows.
- Check the 255-node limit for every node added, not once before counting.
- `CNodeData` takes the `<object>`, `<sprite>`, `<uiMeter>`, or
  `<uiProgressBar>` element as the payload XML, and throws on two payload
  elements.
- Sprite nodes load their scripts (`loadScriptFromNode`) along with their
  transforms. `prepareOnInit` is not run by the factory; `CNode::init()`
  runs it once for the whole tree, so the loader in phase 3 can apply
  overrides first (decision 13).
- Object nodes: answer question 2 (run their scripts, or reject a
  `<scriptList>` on an object at load).
- Replace `calcSize` with the radius model (decision 12), reading the
  sprite's drawn size, a font sprite's string size, and a control's size.
  Read `useSizeForRadiusCalc` from the payload element.
- A hidden node skips its children in `render()` (decision 11).
- Throw at load when two nodes in one template share a name CRC.
- Node handles: answer question 8.

**Check:** a scratch test builds a three-level tree with a child `<node>`
written before its `<sprite>`, a template of 256 nodes (throws), and
sprites with scripts and `prepareOnInit`, and prints radii for asymmetric
child offsets against values worked out by hand. The scratch test is
deleted afterwards. Release and debug build clean.

**Stop: Howard reviews the node fixes.**

## Phase 2: `CStrategy` and `CStrategyMgr`

**Goal:** strategies that hold, update, and draw node trees, made in code.

- `library/strategy/strategy.h/.cpp`: `CStrategy : public CObject`.
    - `loadFromFile()` reads a `.strategy` file into a template map
      (`defaultGroup`, `defaultObjectName`, `defaultId`, `defaultCamera`,
      `lights`, and a root `<object>` for the strategy's own transform).
    - `create(dataName, instanceName = "", makeActive = true, group = "")`
      returns the new head `CNode *`. A name with no template builds a
      single-sprite node from object data when a group is given (question
      6).
    - `activateNode`, `deactivateNode`, `destroy(CNode *)`, `clear()`,
      `getNode(instanceName)`, `setCamera`, `getCamera`.
    - `update()`, `transform()`, `render()` and `render(const CCamera &)`
      for an extra pass with another camera (question 7).
    - Queues, node states, one-pass removal (decisions 3 to 6).
    - Culling (decision 11) and 2D batching (decision 10).
    - Lights (question 4) are set on 3D sprite nodes at creation, captured
      with `const auto &` from `CLightMgr`.
- `library/strategy/strategymanager.h/.cpp`: `CStrategyMgr : CManagerBase`.
    - `LoadListTable`, `addStrategy(name)` (loads the files the list table
      gives that name; a name with no files makes an empty strategy, which
      `create` fills at run time), `activateStrategy`,
      `deactivateStrategy`, `deleteStrategy`, `getStrategy`, `clear`.
    - `update()`, `transform()`, `render()` over active strategies in
      activation order, with strategy-level changes queued during a pass
      (decision 7).
    - The strategies are owned in the manager's map; the active list holds
      pointers into it.
- Add both to CMake and `library/AGENTS.md`.

**Check:** a scratch strategy in the run state creates and destroys nodes
from a script every frame (including creating from a node's own first
update, double activate, deactivate then destroy, and clear then create),
with no leak under AddressSanitizer and the active count matching what was
expected each frame. Frame time with 500 2D nodes batched and unbatched, and
with half of them culled. The scratch strategy is removed afterwards.

**Stop: Howard reviews the strategy core and the frame times.**

## Phase 3: Loader files

**Goal:** strategies and their instances built from data.

- `library/strategy/strategyloader.h/.cpp`: `CStrategyLoader : CManagerBase`
  with `load(file)`, `loadGroup(group)`, and the loader list table
  (question 11).
- `<strategy name camera defaultName defaultGroup defaultId lights
  activate>` and `<node name group instance active id>`, with head
  overrides (a payload element in the loader `<node>`) and child overrides
  (a child `<node name>` with its own payload element), as in Vulkan.
- Overrides reload transforms, visibility, frame, and `<script prepare>`
  entries without running `init()` a second time; the radius is
  recalculated after them (decisions 12 and 13).
- `id` applies to the head and its children (decision 15).
- All load checks from decision 14 that concern loaders.

**Check:** a loader with head and child overrides, an inactive named
instance, repeated nodes, an `id`, and an override script; screenshots of
the result and a print of each node's position and id. Malformed loaders
each throw with the file and node named.

**Stop: Howard reviews loading.**

## Phase 4: Script bindings

**Goal:** scripts can spawn, find, and remove nodes.

- Bind `CNode` (`getSprite`, `getObject`, `getControl`, `getType`,
  `getId`, `getParent`, `findChild(string)`), `CStrategy` (`create`,
  `destroy`, `activateNode`, `deactivateNode`, `getNode`,
  `setCamera`, `clear`, and the `CObject` transform calls), and
  `CStrategyMgr` as the `StrategyMgr` global (`getStrategy`,
  `activateStrategy`, `deactivateStrategy`, `deleteStrategy`), with
  Vulkan's names.
- Calls that can find nothing return handles (`CNode@`), as the GUI
  bindings do. Name lookups exist but scripts are expected to keep the
  handle.
- A sprite's script reaching its own node: answer question 3.
- Register after the sprite and UI control bindings in the startup state.

**Check:** a scratch script spawns shots from a sprite, moves them, and
destroys them from their own scripts; a bad name throws a
script exception naming it. Removed afterwards.

**Stop: Howard reviews the bindings.**

## Phase 5: The run state as a strategy

**Goal:** the game template uses strategies the way `gameTemplateSimple`
does.

- `data/objects/strategy/`: the strategy list table, a `run.strategy` with
  the backgrounds, enemy, 3D logo and cube (with the lights), and a
  `run.loader` that creates them, all Y up.
- `CRunState::Load()` loads the run strategies on the load thread;
  the constructor activates them and runs one strategy update so the
  nodes exist behind the pause menu. Update skips the strategies while a
  menu is up; transform always runs; render draws strategies, then menus.
- `CRunState` loses its hand-built sprites.
- Sample content per question 9 (a health bar tree: a sprite with a
  `uiProgressBar` and a `uiMeter` child), which is also the first run of
  `CUIMeter`.
- The startup screen per question 1.
- Update `gameTemplate/AGENTS.md`.

**Check:** the run state looks as it does today (before and after
screenshots), the 3D objects are lit the same way, the pause menu still
pauses the strategy, and frame time is no worse with the menu open or
closed.

**Stop: Howard reviews the template.**

## Phase 6: Cleanup and documentation

- Add a Strategy section to `library/AGENTS.md`; update
  `gameTemplate/AGENTS.md` and `roadmap.md` (strategies done; physics, AI,
  and anything deferred by the answers listed).
- Run the node stress test the roadmap has never run (500+ nodes, deep and
  wide trees) under AddressSanitizer, and record frame times.

**Stop: Howard reviews the final state.**

---

## Reference

### Reference engines (read-only)

Both live under `~/Development/`. Never edit them unless Howard asks for a
fix there too.

**Vulkan, `SDL2-Vulkan-Game-Engine` (commit `35dc5a3`).** The source of
structure, XML, and script names. The `file:line` references in this plan
are to this commit.

| File | Lines | What it holds |
|---|---|---|
| `library/strategy/strategy.cpp/.h` | 576 / 159 | Templates, create, queues, update, transform, render |
| `library/strategy/strategymanager.cpp/.h` | 253 / 119 | Strategy map, active list, activate, delete |
| `library/strategy/strategyloader.cpp/.h` | 250 / 50 | `.loader` parsing and overrides |
| `library/node/*` | about 2,100 | The class-per-type node hierarchy this engine replaced with one `CNode` |
| `library/script/scriptstrategy.cpp` | about 212 | Script bindings (`iNode`, `Strategy`, `StrategyMgr`) |
| `gameTemplate/data/objects/strategy/` | | List table, `.strategy`, `.loader` examples |
| `invaders/data/objects/strategy/` | | Larger examples, including the loader list table |

Vulkan's Y axis points down: negate Y in any position copied from it.

**JavaScript, `javajcript-webgl-game-engine` (commit `57a1feb`).** The source
of fixes and checks. Its list tables are JSON; its `.strategy`
and `.loader` files are XML, the same as Vulkan's.

| File | What to take from it |
|---|---|
| `library/strategy/strategy.js` | Queue drain order and `addToActiveList` (activation transform and update), `getData` auto-generation (141–173), load checks (57–105) |
| `library/strategy/strategyloader.js` | Loader parsing, `id` applied to children, radius recalculated after overrides (about line 200) |
| `library/strategy/strategymanager.js` | Manager API |
| `library/node/rendernode.js` | Radius model (163–197), hidden node skips children (140–157) |
| `library/node/inode.js` | Child radius (91–115) |
| `library/AGENTS.md` | Scene Graph (182–186) and Strategies (188–191) |
| `gameTemplateSimple/source/state/runstate.js` | Run state use: activate, one update in the constructor, update skipped while a menu is up |
| `invaders/data/objects/strategy/level1/playerShip.strategy` | Howard's model tree: sprites, an object node, and UI bars with scripts |

Useful commits there for intent: `0e8aef9` (lifecycle fixes; skip its
pool parts), `f6899df` (radius model, tree walk fixes), `3d2e771` (UI
control visibility), `a0da3a3` (loop counters), `20d304b`
(activation transform).

### This engine's files to start from

- `library/node/` (`node`, `nodedata`, `nodedatalist`, `nodefactory`,
  `nodedefs`)
- `library/sprite/sprite.h/.cpp`, `library/common/object.h/.cpp`
- `library/gui/uicontrol.h`, `uimeter`, `uiprogressbar`,
  `uicontrolfactory` (the node factory creates meters and progress bars
  through it)
- `library/managers/managerbase.h` (`LoadListTable`), `cameramanager`,
  `lightmanager`
- `library/common/camera.h` (`inView`, `inViewX`, `inViewY`, cull type)
- `library/softwareRender/softwareRender.h` (`begin2DBatch`, `end2DBatch`)
- `library/script/scriptsprite.cpp`, `scriptuicontrol.cpp`,
  `scriptmanager` (binding patterns; `Throw()` on every registration)
- `gameTemplate/source/state/startupstate.cpp` (load thread, binding
  registration order) and `runstate.cpp`

### XML formats

Strategy list table (read by `CManagerBase::LoadListTable`; a strategy
name maps to one or more `.strategy` files):

```xml
<listTable>
    <groupList groupName="_run_">
        <file path="data/objects/strategy/run.strategy"/>
    </groupList>
</listTable>
```

`.strategy` file (node templates; trimmed from Invaders'
`playerShip.strategy`, Y already up):

```xml
<strategy defaultGroup="(level_1)" defaultCamera="levelCamera">
    <object><position z="-70"/></object>          <!-- the strategy's own transform -->
    <node name="player_ship" id="0">              <!-- name: template key and CRC name; id: user id -->
        <sprite objectName="null_player_ship">    <!-- payload: sprite | object | uiMeter | uiProgressBar -->
            <scale x="2" y="2"/>
            <scriptList>
                <script die="PlayerShip_Die"/>
                <script ai="AI" prepareOnInit="true"/>
            </scriptList>
        </sprite>
        <node name="playerShip_object">           <!-- child: nesting gives parent and child -->
            <object/>
            <node name="player_fire_tail">
                <sprite visible="false"><position x="-60"/></sprite>
            </node>
        </node>
    </node>
</strategy>
```

- Root attributes: `defaultGroup`, `defaultObjectName`, `defaultId`,
  `defaultCamera`, and this plan's `lights` (question 4).
- `<node>`: `name` (required, unique), `id`, `defaultGroup`,
  `defaultObjectName`, `defaultId`.
- Payload: `group`, `objectName` (defaults to `defaultObjectName`, then the
  node name), `visible`, `useSizeForRadiusCalc`, transforms, `<scriptList>`.
  A UI control payload is read by `CUIControl::loadFromNode`.

`.loader` file (creates instances):

```xml
<loader>
    <strategy name="_stage_" defaultName="peg" defaultGroup="(level_1)" camera="cubeCamera" activate="true">
        <node/>                                          <!-- uses defaultName -->
        <node name="peg" instance="peg_1" active="false" id="3">
            <sprite>                                     <!-- override of the head -->
                <position x="-800" y="320"/>
                <script prepare="rotate"/>               <!-- prepare a script from its scriptList -->
            </sprite>
            <node name="childName"><sprite>...</sprite></node>   <!-- override of a descendant -->
        </node>
    </strategy>
</loader>
```

- `<strategy>`: `name` (required), `defaultName`, `defaultGroup`,
  `defaultId`, `camera`, `activate`, `lights`.
- `<node>`: `name`, `group`, `instance`, `active` (read only with
  `instance`), `id`.
- A strategy with no `<node>`s is legal; it is filled at run time with
  `create`.
- The loader list table has the same shape as the strategy list table and
  maps a load group such as `-level1-` to `.loader` files.

### Testing recipes

These worked during the GUI port.

- **Memory check.** Valgrind isn't installed. Configure a scratch build
  under `.amp/in/asan` (ignored by git) with
  `-DCMAKE_BUILD_TYPE=RelWithDebInfo` and
  `-fsanitize=address,undefined -fno-omit-frame-pointer` on the C, C++,
  and linker flags, run it with `ASAN_OPTIONS=detect_leaks=1`, and close
  the window normally so LeakSanitizer reports. Known noise: about 3.7 KB
  of leaks inside PipeWire's ALSA plugin, UBSan misaligned-address reports
  from AngelScript's 4-byte script stack, and a shift warning in
  `stb_image`. Anything in `library/` or `gameTemplate/source/` is real.
  Delete the scratch build afterwards.
- **Frame time.** The window title shows `fps:`; read it with `xprop -id
  <window> WM_NAME` once a second for several seconds per state, with
  nothing else compiling.
- **Driving the game on X11.** Run with `env -u WAYLAND_DISPLAY` to force
  the X11 backend, find the window with `xwininfo -root -tree`, and send
  key, click, wheel, and close events with a small C program using
  `XSendEvent` (the X11 window reads synthetic events normally). Capture
  with `xwd -id <window>` and convert with `magick`.
- **Driving the game on Wayland** (Howard's desktop is Wayland). Ask
  Howard first, since the keys are real: a small C program creates a
  virtual keyboard through `/dev/uinput` (his account can write it) and
  taps keys into the focused game window. Capture with
  `spectacle -b -n -a -o <file>` (active window) or `-f` (whole screen).
- **Inspect every screenshot** before reporting, and embed the ones that
  show the result in the phase report.
- The player's save file is `data/saves/save.xml`. Back it up before a
  test that changes settings and restore it afterwards.

---

## Open questions

1. **Startup screen as a strategy?** `gameTemplateSimple` draws its logo
   and loading bar as a `_startup_` strategy. Doing that here means the
   main thread loads a list table and a strategy before the logo shows.
   Recommendation: keep the startup screen as it is; only the run state
   moves to strategies.
2. **Scripts on object nodes?** Vulkan loads them and never runs them.
   Recommendation: run them, in the same update order as sprites; an object
   node is how a tree groups behavior that isn't one sprite's.
3. **How does a sprite's script reach its node** (to remove itself, as
   Invaders and Pachinko do)? (a) a node pointer on `CObject`, set by the
   factory, 8 bytes per object; (b) scripts only get nodes from `create`
   and `getNode`. Recommendation: (a).
4. **How does a strategy pass lights?** Neither engine does it.
   Recommendation: a `lights="(default)"` attribute on the `.strategy` root
   or the loader `<strategy>`, set on every 3D sprite node at creation.
5. **Sort strategies by z?** Both engines have `sort()`; only Invaders
   calls it. Recommendation: wait until a game needs it; render order stays
   activation order.
6. **Nodes with no template?** Both engines build a one-sprite node from
   object data when a name has no template. This engine has no
   `findGroup`, so the group must be given. Recommendation: keep it,
   requiring a group (attribute or default), and throw otherwise.
7. **Extra camera pass?** Vulkan's extra camera and JavaScript's
   `render(overrideCamera)` draw a strategy again with another camera
   (wrap-around, radar). Recommendation: keep `render(const CCamera &)`; it
   costs nothing when unused.
8. **Node handles?** With nodes referenced directly (decision 9),
   `CNode::m_handle` and its atomic counter have no use. Recommendation:
   remove them.
9. **Sample content in the template?** Recommendation: a health bar tree
    (sprite, progress bar, meter) next to the enemy, like the fonts the
    template keeps for choice; it also tests `CUIMeter`.
10. **Script bindings: how much?** Recommendation: what sprite scripts
    need to spawn and remove nodes (phase 4), not the manager's load and
    update calls, which the C++ states own.
11. **Loader list table and load groups?** Invaders uses them to reload a
    level. Recommendation: include them (phase 3); they are small and use
    `CManagerBase`.
