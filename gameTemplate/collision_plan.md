# Collision System Plan

Port the JavaScript engine's 2D collision component into `library/`, so a
sprite whose object data has a `<collision>` shape can test itself against
the sprites of a strategy, from C++ or from AngelScript. The XML, shapes,
math, and broad phase follow the JavaScript engine, including its fixes
(segment-clamped line to circle, polygon inside test, scaled radius).

## Before starting

- Read `library/AGENTS.md` and `gameTemplate/AGENTS.md` first and follow
  them. The rules that matter most here: **never commit** (Howard commits
  each phase), never delete or install anything without asking, and each
  phase ends with testing and Howard's code review before the next starts.
- Reference code (read only, never edit), all under
  `~/Development/javajcript-webgl-game-engine/`:
  - `library/collision/collisioncomponent.js`: the component, every shape
    pair test, `checkForCollision`, `sweepForCollision`, `offsetTransform`.
  - `library/objectdatamanager/objectcollision2d.js`: the `<collision>`
    loader and its errors.
  - `library/sprite/sprite.js` (lines 47, 84, 156, 245): the sprite owns
    the component and transforms it.
  - `library/managers/signalmanager.js`: the collision signal.
  - `library/AGENTS.md`, "Collision": the documented behavior.
  - Users: `invaders/source/scripts/*scripts.js` (checks and sweeps) and
    `invaders/source/state/level1state.js` (`collisionCallBack`).
- The Vulkan engine has no 2D collision component (it uses Box2D), so the
  JavaScript engine is the only reference and its names apply.
- 3D collision is not part of this port: the JavaScript
  `ObjectCollisionData3D` is an empty stub.
- Build: `cmake -S gameTemplate -B gameTemplate/build -DCMAKE_BUILD_TYPE=Debug`
  then `cmake --build gameTemplate/build`. Run from `gameTemplate/`:
  `./build/source/gametemplate`.

## How it works (JavaScript, kept as is)

- Object data takes one `<collision filterCategoryBits filterMaskBits
  collisionSignal>` element holding exactly one shape element:
  `pointList`, `circle`, `lineList`, `rectList`, or `polygonList`. An
  object's `<collision>` replaces the `<default>`'s entirely.
- Each shape element can set the broad phase radius: `radius`,
  `radiusFromVisual` (half the art's diagonal), and `radiusModifier` (added
  to the unsquared radius, clamped at 0). Shape options:
  `pointsToModelView` (points given in art pixels from the top left,
  converted to centered, Y up), `optionalPointCheck` (also test whether one
  shape is inside a polygon), and for rects `rectFromVisual`,
  `rectAsSizeModifier`, `rectToModelView`.
- The component keeps the shapes in model space and a transformed copy.
  The sprite's transform transforms them with the sprite's matrix, which
  includes its parents, and scales the squared radius by the matrix scale.
- A check walks the target nodes. A target counts when it has an enabled
  component and `(checker.categoryBits & target.maskBits) != 0`. Every
  pair test first runs the broad phase circle check
  (`distance² <= 2 × (r1² + r2²)`, never misses, no square root), then the
  narrow phase. The first hit stops the walk and is returned.
- Pairs supported (the rest return no hit, as in JavaScript):

  | Checker \ Target | point | circle | line | rect | polygon |
  |---|---|---|---|---|---|
  | point | | yes | | yes | yes |
  | circle | yes | yes (exact) | yes | yes | yes |
  | line | | yes | yes | yes | yes |
  | rect | yes | yes | yes | yes (AABB) | yes |
  | polygon | yes | yes | yes | yes | yes |

- Rects are axis aligned; a rotated sprite should use a polygon. This is a
  documented limit in JavaScript too.
- `sweepForCollision( targets, moveX, moveY, maxStep )` checks along a move
  in steps for fast objects, and `offsetTransform( x, y )` shifts the
  transformed shape until the next transform (for wrap points). Point and
  circle only; other types throw.

## Decisions

Howard approved every decision below.

1. **The sprite owns the component.** `CSprite` holds a
   `std::unique_ptr<CCollisionComponent2D>`, null when its object data has
   no `<collision>`, as in JavaScript. `CObject` and UI controls get none.
2. **Targets are a strategy's active heads.** The JavaScript call takes a
   strategy's `nodeAry`; here it takes a `CStrategy &`. Heads that are
   being deactivated or deleted this frame are skipped, so a shot that
   destroyed an enemy can't hit it again before it's removed. Hidden
   sprites still collide, as in JavaScript.
3. **The check returns the sprite it hit** (`CSprite *`, or null), so a
   script can act on the hit directly. The collision signal is a
   separate, opt-in callback (see phase 3).
4. **One signal slot.** The signal is a single
   `std::function<void( CSprite & checker, CSprite & hit )>` that the game
   sets, not a port of JavaScript's `signalManager` callback list: the
   only JavaScript user (`level1state.js`) connects one callback. A
   `std::function` lets a state point it at its own method
   (`[this]( CSprite & a, CSprite & b ){ onCollision( a, b ); }`), as
   JavaScript's `this.collisionCallBack.bind(this)` does. The AGENTS ban
   on lambdas covers node payload dispatch, not this.
5. **Transform only what moved.** JavaScript transforms the shapes every
   frame. Here `CSprite::transform()` transforms them only when the
   sprite's matrix changed (`wasTranformed()`), and only while enabled.
   Enabling a component forces the next transform.
6. **Shape storage without variants.** One `ECollisionType` enum and a
   switch over the pair, like the JavaScript if chain. Shapes are kept as
   flat point vectors per type (a line is two points, a polygon a run of
   points with an offset table), allocated once at load. Checks allocate
   nothing.
7. **A missing radius throws.** JavaScript only warns; every shape needs
   the broad phase radius, so this is a load error.
8. **Scripts call collision on `CSprite`.** The script `CSprite` type gets
   the collision calls (`checkForCollision`, `sweepForCollision`,
   `offsetCollision`, `setCollisionEnable`, `isCollisionEnabled`,
   `hasCollision`); the component is not a script type. The forwarding
   functions live in the binding file, not on the C++ `CSprite`; C++ code
   calls the component through `CSprite::getCollisionComponent()`.
9. **The script signal comes now.** It is built in phase 3 with the C++
   one, not deferred to the fully scripted game work.
10. **Debug draw later.** The shape debug draw in Suggestions is not part
    of this plan.

## Phase 1: collision data

- Add `objectdata/objectcollisiondata2d.h/.cpp`: `CObjectCollisionData2D`
  with the type, filter bits, signal flag, radius fields, shape options,
  and the shape lists, ported from `objectcollision2d.js`.
  `loadFromXML( xmlNode, context )` replaces the data when the object has
  a `<collision>`. `createFromData( size, context )` then converts the
  shapes to model space (`pointsToModelView`, the rect options) and sets
  the final squared radius (`radiusFromVisual`, `radiusModifier`) once
  per object, since every sprite of the object shares them. Points, line
  ends, and polygon points share one point vector, with a polygon end
  table; rects have their own.
- Add `ECollisionType` (`ECT_NULL`, `ECT_POINT`, `ECT_CIRCLE`, `ECT_LINE`,
  `ECT_RECT`, `ECT_POLYGON`, JavaScript's names) to `common/defs.h`
  beside the other `NDefs` enums.
- `CObjectData2D` holds it, copies it from the default, loads it in
  `loadFromXML()`, converts it in `createFromData()`, and returns it from
  `getCollisionData()`.
- Load errors throw `NExcept::CCriticalException` naming the object
  (`Object (group, name)`): no shape, two shape elements, an unknown
  element or attribute (`NParseHelper::checkAttributes`), a polygon under
  three points, a line without exactly two points, an empty point, line,
  rect, or polygon list, and a bad filter value. JavaScript only warns
  when no radius is defined; this throws, since every shape needs the
  broad phase radius. Setting both `radius` and `radiusFromVisual`
  throws, as do rect options that conflict (`rectAsSizeModifier` without
  `rectFromVisual`, `rectToModelView` with it, `<rect>`s on a plain
  `rectFromVisual`) and a rect that ends up inside out (x1 right of x2 or
  y1 below y2), which the rect tests can't handle.
- Filter bits accept decimal or hex (`0x00000006`) as in the invaders
  data, through a new `NParseHelper::loadBits()`.
- Test: a scratch program (deleted afterward) loads an object data list
  with every shape and option, checks the loaded values, and checks that
  each bad case throws with the object's name. The game builds and runs
  with no change.

## Phase 2: collision component

- Add `collision/collisioncomponent2d.h/.cpp`: `CCollisionComponent2D`,
  built from the object data in `CSprite::CSprite()`. It reads the
  model-space shapes from the object data and keeps only the transformed
  copies, sized once.
- `transform( const CMatrix & )` transforms the shapes with
  `CMatrix::transform()` and scales the radius, as JavaScript does.
  `CSprite` overrides both `transform()` overloads: `CObject`'s transform,
  then the component's when the matrix changed and it's enabled.
- Port every pair test and helper (`pointToCircleCheck`,
  `lineToCircleCheck`, `lineToLineCheck`, `lineToRectCheck`,
  `pointToPolygonCheck`, the broad phase, exact circle to circle) into the
  component as private functions. Count each narrow phase test with
  `CStatCounter::IncCollisionCounter()`, which exists unused.
- Public calls on `CCollisionComponent2D`, reached through
  `CSprite::getCollisionComponent()` (null when the sprite has none):
  - `CSprite * checkForCollision( CStrategy &, bool checkChildren = false )`
  - `CSprite * sweepForCollision( CStrategy &, float moveX, float moveY, float maxStep, bool checkChildren = false )`
  - `void offsetTransform( float x, float y = 0 )`
  - `setEnable( bool )`, `isEnabled()`, `getType()`
- `CStrategy` gets `std::span<const std::unique_ptr<CCompositeNode>> getActiveNodes() const`
  for the walk. `checkChildren` recurses into each node's children
  through `CNode::getChildren()`.
- The component keeps its own transformed center (the matrix's origin)
  for the circle and broad phase tests, so `offsetTransform()` and a
  sweep shift the component, never the sprite's position. An offset marks
  the shapes stale, so the next transform puts them back even when the
  sprite didn't move. A sweep checks the start and each step before the
  end of the move, as in JavaScript; the end is next frame's start.
- A sprite never hits itself, so a sprite can check its own strategy.
  JavaScript relies on the filter bits for that.
- Test: a scratch program (deleted afterward) places pairs of sprites for
  every supported pair at positions just touching and just apart, with
  expected answers worked out by hand, including scaled, rotated (polygon),
  and child sprites, filter bits that block, and a sweep that a plain
  check would miss. Run it under AddressSanitizer.

## Phase 3: collision signal and script bindings

- **Signal.** No manager class: `CCollisionComponent2D` gets static
  `setSignal( std::function<void( CSprite & checker, CSprite & hit )> )`
  and `clearSignal()`. A hit by a component whose data sets
  `collisionSignal="true"` calls it at once, before the check returns, as
  JavaScript's `broadcast_collisionSignal` does. An empty slot means no
  signal. A C++ state sets it in `Init()` and clears it in its
  destructor, so it never calls a freed state.
- **Script signal**, for games written in script, built in this phase:
  the same slot, filled by the script layer instead of a state.
  - `funcdef void CollisionSignal(CSprite &, CSprite &)` and a global
    `void SetCollisionSignal(CollisionSignal @)` (null clears it). The
    binding keeps a reference to the script function and sets the slot to
    a call that runs it.
  - The call runs the function synchronously, as in JavaScript, on its
    own pooled context through a new `CScriptMgr::call()`, whether or not
    a script is running (a check usually runs inside a sprite's script).
    A separate context, not `PushState()` on the active one, so a signal
    that suspends can be aborted without leaving abort flags on the
    script that made the check.
  - The function must finish without `Suspend()`; a suspend, or a script
    exception inside it, throws with the call stack like any script
    error.
  - `CScriptMgr::cleanup()` clears the slot and releases the function
    before the engine shuts down. Setting a C++ signal replaces a script
    one and the other way round; there is only one slot.
  - A script game connects it once, the way `level1state.js` connects its
    callback:

    ```
    void OnCollision( CSprite & checker, CSprite & hit ) { ... }
    SetCollisionSignal( @OnCollision );
    ```
- **Script bindings**, in a new `script/scriptcollision.cpp`
  (`NScriptCollision::Register()`), as methods on the script `CSprite`
  type. Each is a small generic function that gets the sprite's
  component and forwards the call:
  - `CSprite@ checkForCollision(CStrategy &, bool checkChildren = false)`
  - `CSprite@ sweepForCollision(CStrategy &, float moveX, float moveY, float maxStep, bool checkChildren = false)`
  - `void offsetCollision(float x, float y = 0)`
  - `void setCollisionEnable(bool)`, `bool isCollisionEnabled() const`
  - `bool hasCollision() const`
  - the `CollisionSignal` funcdef and `SetCollisionSignal` above

  Every call but `hasCollision()` throws a script exception on a sprite
  with no collision data; sweep and offset on a type other than point or
  circle throw too, as the C++ calls do. `CSprite` and `CStrategy` must
  be registered first, so `NScriptCollision::Register()` runs right after
  the strategy bindings on the load thread. Add it to the registration
  order in `library/AGENTS.md`.
- Test: a scratch program (deleted afterward) builds a script group and
  runs real scripts that check, sweep, offset, and enable through the
  bindings, connect `OnCollision` with `SetCollisionSignal`, and check
  the signal from a script and from C++ with no script running, its
  reference count, clearing with null, one slot shared with a C++
  signal, a signal that clears itself, one that suspends or throws, and
  `CScriptMgr::cleanup()` with a signal connected. The game template
  itself gets its test scene in phase 4.

## Phase 4: test scene and documentation

- Temporary test scene, not kept in the game template: in the run state, a
  small sprite moved by the left stick or arrow keys turns red while it
  touches any of three targets (circle, rect, rotating polygon), each in
  its own strategy and defined only in XML and `run.as`. Howard tries it,
  then it comes out. Before removing it, ask Howard and name every file
  and section that goes (the test object data, strategy and loader
  entries, `run.as` scripts, and any `LOAD_FILE_COUNT` change), so the
  game template ends exactly as it was.
- Document collision in `library/AGENTS.md` (a "Collision" section: the
  XML, the pairs table, squared radius, transform rule, the rect limit,
  sweep and offset, the signal, and the bindings). `gameTemplate/AGENTS.md`
  needs no change, since the template keeps no collision data. Move
  "Collision" from Deferred to Completed in `gameTemplate/roadmap.md` and
  add this thread to Related Amp threads.

## Suggestions

- A debug draw of the transformed shapes (lines through
  `solidAlphaBlend`) would make tuning polygon points much easier. Not in
  JavaScript; deferred to a later small plan.
- `mathfunc.cpp`'s header still says `collisionfunc2d.cpp`. Unrelated to
  this port; fix only if you want it.
- Collision against a strategy is a linear walk, as in JavaScript. Fine
  for invaders-sized scenes; a grid or sort can come later if a game needs
  it.

## Open questions

None. Every question is settled under Decisions.
