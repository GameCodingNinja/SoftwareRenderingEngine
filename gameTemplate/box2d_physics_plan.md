# Box2D 2D Physics for Nodes

Add 2D rigid body physics to sprites in node trees, using the Box2D 3.2.0 in
`../box2d/`, with the JavaScript engine's physics XML so games port between
engines. Each phase ends with testing and Howard's code review, and Howard
commits it before the next phase starts.

## What the reference engines do

- Both engines use the same three parts: a world (`CPhysicsWorld2D`), a world
  manager loaded from a list table (one `.cfg` per world group, such as
  `(game)`), and a component on the sprite (`CPhysicsComponent2D`) that owns
  one body and its fixtures, built from the object data's `<physics>`.
- Object data XML (JavaScript `objectphysicsdata2d.js`):
  `<physics world="(game)">` holding `<body type linearDamping angularDamping
  fixedRotation>` and `<fixtureLst>` of `<fixture shape radius chainLoop
  friction density restitution sensor>`, each with optional
  `<collisionFilter categoryBits maskBits groupIndex>`, `<vertLst>` of
  `<vert x y>` (art pixels, at most 8 for a polygon), and `<sizeMod top bottom
  left right>`. A polygon with no verts is the sprite's rect adjusted by the
  size mods. Without a body type the object has no body. Fixtures update the
  default's fixtures in order.
- World XML: `<physics2d>` with `<settings active>` (this engine adds
  `threaded`), `<gravity x y>`,
  `<stepping velocity position fps>`, and `<conversion pixelsPerMeter>`.
- The component creates the body once the sprite has its start transform,
  and after each step copies the body's position and angle to the sprite
  (dynamic and kinematic bodies that are awake). JavaScript steps with a
  fixed step (at most 5 per frame) or a variable step, and only while no menu
  is open. The JavaScript world is Y down: the component negates Y and the
  angle, so the data's `gravity y="40"` falls.
- Vulkan's contact listeners prepare a named script per begin and end
  contact; JavaScript has none.

## Box2D 3.2 differs from the 2.x the references use

- C API with handles (`b2WorldId`, `b2BodyId`, `b2ShapeId`) instead of
  classes and pointers. Fixtures are now shapes; a body can hold several.
- Contacts arrive as event arrays read after the step
  (`b2World_GetContactEvents()`, `b2World_GetSensorEvents()`), not callbacks
  during it. That suits scripts: no script runs inside the step.
- Accuracy is one sub step count (default 4) instead of velocity and
  position iterations.
- Chains are their own objects (`b2CreateChain`), one-sided, and need at
  least 2 points (3 for a loop). Polygons go through `b2ComputeHull()` (at most 8 points).
- Filter bits are 64-bit. "Active" is now "enabled" (`b2Body_Enable()`).
- The world can run its solver on our threads through
  `b2WorldDef::enqueueTask`/`finishTask`. Its solver tolerates fewer
  threads than workers, since the calling thread also does the work.

## Phases

### Phase 1: Build Box2D

- In `gameTemplate/CMakeLists.txt`, `add_subdirectory( ../box2d )` with its
  samples, unit tests, benchmarks, and docs off, as AngelScript is added.
  Link `box2d` to the library. Box2D stays unmodified, like AngelScript.
- Check the Linux Debug and Release builds. Windows is checked by Howard.
- Test: the game builds and runs unchanged.

### Phase 2: Physics object data

- `objectdata/objectphysicsdata2d.*` loads the JavaScript XML above, with
  Vulkan's list names: `<fixtureList>` and `<vertList>`, matching the
  engine's other lists (`pointList`, `scriptList`). JavaScript's
  `<fixtureLst>` and `<vertLst>` throw, so ported data renames them.
- The old stub (`file`, `genType`, `<size>`, the old `<body>` attributes,
  color) and the old empty `<physics file="" world="" type="static">`
  blocks in `startupDataList.lst` and both `runDataList.lst` (now `runData.lst`) are removed.
  The `menuMisc.lst` default is in the new format, with no body type.
- Physics is Y up, like the rest of this engine, with no Y negation in the
  component. Verts stay in art pixels from the top left, as in JavaScript
  and `<collision pointsToModelView>`, and convert to centered, Y up model
  space (`x - w/2`, `h/2 - y`), so vert lists port unchanged. Only world
  values flip sign when porting, such as `gravity y="40"` to `y="-40"`.
  A polygon without verts gets its sized rect's corners, counter clockwise.
- The data stores Box2D's `b2BodyType` and its own `EShape` (circle,
  polygon, edge, chain), since a chain isn't a Box2D shape type. The body
  overrides the default's attributes and the fixtures update the default's
  in order, as in JavaScript.
- Bad data throws naming the object, as `<collision>` does: unknown
  attributes, elements, body types, or shapes; a body with no world or no
  fixtures; a fixture with no shape; a circle with no radius; an edge
  without 2 verts; a polygon with other than 3 to 8 verts, or verts on one
  line; an open chain under 2 verts or a loop under 3 (Box2D 3.2's limits), or a
  chain that's a sensor;
  a `<sizeMod>` on anything but a polygon without verts; a sized rect that
  is empty or inside out. Filter bits use `NParseHelper::loadBits()`.
- Test: every bad case throws with a clear message; good data loads.

### Phase 3: Worlds and the world manager

- `physics/physicsworld2d.*` owns one `b2WorldId` and loads the world XML,
  Y up (`gravity y="-40"` falls).
- `<stepping velocity position>` maps to Box2D's sub step count:
  `max( 1, (velocity + position) / 2 )`, so JavaScript's usual 6 and 2 give
  Box2D's default of 4. Both must be at least 1, and `fps` above 1.
- `fixedTimeStep()` and `variableTimeStep()` follow JavaScript, with at most
  5 steps per frame. `setActive()` pauses it. After a fixed step the world
  keeps the time ratio, the fraction of a step left over (0 to 1), for
  smoothing; a variable step sets it to 1.
- The game state steps its worlds, as in Vulkan and JavaScript: a state
  that uses physics calls `fixedTimeStep()` before its strategy update. The
  template's `CRunState` has no physics, so it doesn't step any.
- `data/objects/2d/physics/` holds an example, `physicsListTable.lst` with
  a `(game)` group and `gamePhysics.cfg`, with every setting commented. The
  template loads neither.
- `physics/physicsworldmanager2d.*` (`CPhysicsWorldMgr2D : CManagerBase`)
  loads world groups from a list table, one file per group, as JavaScript
  does (`LoadGroup`, `FreeGroup`, `getWorld`, `clear`), like `CLightMgr`.
- `<settings threaded="true">` splits Box2D's solver across the library's
  `CThreadPool` through `enqueueTask`/`finishTask`, with the main thread
  taking part. The step runs in the update, while the pool is idle, so
  rendering still gets every pool thread. The default is serial, on the main
  thread alone: handing tasks to the pool costs about 0.1 ms a step, which
  pays off only from a few thousand bodies (20,000 boxes: 5.1 ms serial,
  2.9 ms threaded). With fewer than 2 pool threads Box2D runs serially.
- Test: a world loads, steps, and frees; bad world XML throws.

### Phase 4: The physics component on sprites and nodes

- `physics/physicscomponent2d.*`: `CSprite::initPhysics()` creates one when
  its 2D object data has a body, in the world it names, which must be
  loaded (`getPhysicsComponent()`, else null). It isn't made in the
  constructor, which can't call the world manager. Sprites outside nodes
  get no body.
- `CCompositeNode::init()` creates the body after the loader's overrides,
  from the sprite's start position, angle, and scale, so overrides apply.
  The body starts disabled.
- Any sprite node may hold a body, heads and children, as in Vulkan.
  Bodies live in the strategy's space, the parent of every head.
- A head's body starts at the head's position, angle, and scale. A child's
  body starts at the child's pose in strategy space, combined from its
  ancestors' transforms, with its shapes sized by the combined scale. Vulkan
  uses a child's position relative to its parent, so a child under a moved
  parent starts in the wrong place; this plan fixes that.
- Each update writes a child's body pose back as a pose relative to its
  parent (the inverse of the parent's strategy space transform), so the
  child draws where its body is. The body owns the child's motion: moving
  the parent doesn't drag the body.
- An ancestor with unequal X and Y scale can't map a rotating body's pose
  back, so a body under one throws at `init()`, naming the object and
  node id.
- Smoothing: after each step the world reads Box2D's body move events and
  gives each moved body its new pose; the pose before it is the last one
  recorded. `CCompositeNode::update()`, after the scripts run, sets each
  sprite to its body's previous pose blended toward the current one by the
  world's time ratio (position lerp, rotation by `b2NLerp`). A body that
  didn't move in the last step shows where it stopped, and then a head's
  sprite is left alone until the body moves again. `setTransform()` sets
  both poses so the sprite jumps cleanly, and wakes a sleeping body.
- Rotations from sprite angles use exact `cos` and `sin`
  (`CPhysicsComponent2D::makeRot()`); Box2D's `b2MakeRot()` approximates
  them, which moved angles by up to 0.04 degrees.
- Strategy states drive the body: a head joining the active list enables
  its tree's bodies, a deactivated head disables them when it leaves the
  list at the end of that frame's update (so they take that frame's step),
  and freeing a node destroys its body. A body whose world was freed first
  is skipped: the component checks `b2World_IsValid()`, since
  `b2Body_IsValid()` passes for a body of a new world in the freed world's
  slot.
- `setTransform()`, `setLinearVelocity()`, `setAngularVelocity()`,
  impulses, forces, torque, awake, and `isEnabled()`, in pixels and
  radians; torque and angular impulse stay in Box2D's units, as in Vulkan.
  Enabling follows the head's state only.
- Applying poses allocates nothing per frame (a threaded step's pool posts
  do allocate). `CStatCounter::IncPhysicsCounter()` counts bodies applied
  to sprites, for debugging, and is shown only when needed.
- Test: falling and bouncing bodies, blending between steps, a child body
  under a moved, rotated, and scaled parent starting and drawing where its
  body is, and heads created and destroyed every frame, under
  AddressSanitizer.

### Phase 5: Contact events, script bindings, and docs

- One contact function per world, as in Vulkan. The world XML names it with
  Vulkan's `<beginContactListener group script>` and
  `<endContactListener group script>`; the functions resolve once at load,
  and a missing group, function, or attribute, or a function that doesn't
  match the funcdef `ContactListener`, throws. The world holds a reference
  to each, so the game frees its worlds before `CScriptMgr::cleanup()`.
- After each step the world reads Box2D's begin and end contact events and
  calls the function with both sprites (`void f( CSprite & a, CSprite &
  b )`) through `CScriptMgr::call()`, so it runs to its end before the next
  event, outside the step, and may move bodies or destroy nodes. Sensor
  shapes report through the same functions, sensor sprite first. Events
  whose shapes were destroyed are skipped (`b2Shape_IsValid()`).
- Vulkan's `deleteFixtureListener` and `deleteJointListener` aren't ported:
  Box2D 3 has no destruction callbacks, and joints are out of scope. Those
  elements throw.
- A listener may move bodies, create or destroy nodes, and delete
  strategies. A contact whose sprite the C++ signal freed skips the script.
  A listener that steps or frees its world throws.
- C++ gets the same events first, through `setBeginContactSignal()` and
  `setEndContactSignal()` on the world, like the collision signal. Every
  shape reports contacts and is seen by sensors.
- `script/scriptphysics.cpp` binds Vulkan's names: `setPhysicsTransform`,
  `setLinearVelocity`, `setAngularVelocity`, `applyAngularImpulse`, and
  `setPhysicsAwake` on `CSprite`, with Vulkan's defaults (`resetVelocity =
  true`, `wake = false`, which the C++ calls share), plus this engine's
  getters, impulse, force, and torque calls; `CPhysicsWorld2D`; and the
  `PhysicsWorldManager2D` global (`loadListTable`, `createWorld`,
  `destroyWorld`, `getWorld`, `clear`). Calls on a sprite with no body
  throw a script exception. Vulkan's `setPhysicsActive`,
  `setPhysicsContactFilter`, `destroyPhysics`, and `physicsUpdate` aren't
  ported: enabling follows the head's state, filters come from object data,
  a body lives as long as its node, and `update()` applies poses.
- Test: every Box2D begin and end reaches the signal and the script once,
  with the right sprites; sensors; destroyed shapes; script calls; load
  errors.
- Update `library/AGENTS.md`, `gameTemplate/AGENTS.md`, and `roadmap.md`.


## Testing

- The game template gets no physics scene, only the example world files
  and the object data example. Each phase is tested with a
  temporary test state, list table, world file, and object data that step
  bodies, check their results, and print them. They aren't kept: when the
  phase passes I'll ask before removing them, naming each file.
- The final test runs everything together under AddressSanitizer.

## Suggestions

- Keep the JavaScript XML attribute names and, apart from `fixtureList` and
  `vertList`, its element names, so physics data ports with those two
  renames and its world Y values (gravity, velocities) negated.
- Put no Box2D types in public headers beyond the data and component, so
  games include Box2D only where they use it.
- Leave joints, ray casts, and 3D physics out until a game needs them.
- Keep the existing 2D collision. It suits games without physics; physics
  bodies report contacts through Box2D.

## Decisions

1. Y up, with no negation; ported world data flips the sign of Y values.
2. Heads and child nodes hold bodies, as in Vulkan, placed in strategy
   space.
3. The game state steps the worlds.
4. `<stepping velocity position>` maps to the sub step count.
5. Sprites interpolate between steps, starting in Phase 4.
6. One begin and one end contact function per world, as in Vulkan.
7. No demo scene; physics is tested only, with temporary test files.
