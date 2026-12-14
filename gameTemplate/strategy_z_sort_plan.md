# Strategy Z Sorting

Let games choose draw order by z: sort the active strategies by their z
position, and sort a strategy's active head nodes by theirs, from C++ and
from scripts. Today both lists draw in activation order only. Nothing
sorts on its own: each call sorts once, and the order holds until the next
call. Each phase
ends with testing and Howard's code review, and Howard commits it before
the next phase starts.

## What the reference engines do

- Vulkan has only `CStrategyMgr::sort()`: `std::sort` of the active
  strategies by `getPos().z`, descending. It isn't bound to script and
  nothing in the Vulkan games calls it.
- JavaScript has `strategyManager.sort( sortFunc = null )` for strategies
  and, on `Strategy`, `sortActive( sortFunc = null )` for the active heads
  and `sortPending( sortFunc = null )` for heads waiting to activate. With
  no function they sort by `transPos.z`, descending. `Array.sort` is
  stable, so equal z keeps activation order.
- Only `invaders` uses it: `level1state.js` calls `strategyManager.sort()`
  once, after loading. Its strategies set z in their `<object>` transform:
  background -10, back buildings -20, front buildings -30, train and
  foreground -50, enemies -60, ship and enemy shots -70, lower HUD -80,
  upper HUD -90. Descending z draws the background first and the HUD last,
  so a more negative z draws on top. No game calls `sortActive` or
  `sortPending`.

## How this engine differs

- `CStrategyMgr::m_activeVec` (strategy pointers) and
  `CStrategy::m_activeVec` (head `unique_ptr`s) are the render order.
  `removeMarked()` already keeps that order when it compacts.
- Scripts run inside `CStrategyMgr::update()` and `CStrategy::update()`,
  which walk those vectors with range-for loops. Reordering either vector
  mid-walk would skip or repeat entries, so a sort requested during a pass
  must wait until the pass ends, as strategy activation already does
  (`m_inPass`, `applyQueued()`).
- `CStrategy::update()` activates queued heads itself (`activateQueued()`),
  so a sort applied at the end of `update()` already covers them. JavaScript
  needs `sortPending()` only because its pending list is separate.
- The orthographic camera ignores z, so z is free to use as a draw key in
  2D. In 3D the z-buffer decides visibility; sorting there only changes the
  draw order of overlapping blended sprites.

## Phase 1: Sort the strategies

- Add `CStrategyMgr::sort()`: a `std::stable_sort` of `m_activeVec` by the
  strategy's `getPos().z`, descending (the reference order). Stable, so
  strategies with the same z (every one today, at 0) keep activation order.
  `getPos()` instead of `getTransPos()`, since a strategy has no parent and
  its transformed position is stale until the next `transform()`.
- Called outside a pass, it sorts at once. Called during a pass, it sets a
  flag, and `applyQueued()` sorts once after the queued changes and clears
  the flag, so a strategy activated in the same pass is sorted too.
- Bind it as `StrategyMgr.sort()` in `scriptstrategy.cpp`.
- Docs: the Strategy section of `library/AGENTS.md`, and the
  `strategymanager.h` file header ("in activation order").
- Testing: a temporary run state setup with three overlapping strategies
  at different z, activated out of order; screenshots before and after
  `sort()`, and with equal z to show activation order is kept. A script
  that calls `StrategyMgr.sort()` from a sprite's update every frame, while
  strategies activate and deactivate, runs clean under AddressSanitizer.
  The temporary setup is removed afterwards.

## Phase 2: Sort a strategy's head nodes

- Add `CStrategy::sortActive()`: a `std::stable_sort` of `m_activeVec` by
  each head's `getObject()->getPos().z`, descending. The head's own z, for
  the same staleness reason; heads share the strategy as parent, so it
  orders them as their world z does. A head being deactivated or deleted
  this frame sorts like any other and is removed afterwards.
- It sets a flag. The next `update()` sorts once at its end, after
  `activateQueued()` and `removeMarked()`, and clears the flag, so nodes
  created or activated that frame are in place before the render. A call
  from C++ outside `update()` waits for the next one. No `sortPending()`.
- Bind it as `CStrategy::sortActive()`.
- Docs: the Strategy section of `library/AGENTS.md` ("keeps render order"
  becomes "keeps render order until a sort") and the `strategy.h` comments.
- Testing: a temporary strategy whose heads overlap, created out of z
  order, plus a head created by a script in the same frame it calls
  `sortActive()`; screenshots of the order. The existing stress test (1,000+
  heads created and destroyed each frame) with `sortActive()` called every
  frame from a script runs clean under AddressSanitizer, and its frame time
  is reported with and without the sort.

## Phase 3: Sort 3D head nodes by distance from the camera

- World z stops matching depth once the camera moves or turns, so 3D sorts
  use each head's depth from the strategy's camera: the z of the head's
  `getTransPos()` after the camera's `getMatrix()`, which is its view
  matrix (the camera inverts its own position and rotation).
- `sortActive()` takes the order: `sortActive( ESortOrder order =
  ESortOrder::Z_DESCENDING )`, with `NEAR_FIRST` and `FAR_FIRST`. One call
  with the same deferral as phase 2; the last request before `update()`
  wins.
  - `NEAR_FIRST` is for opaque 3D. The 3D span loop tests the z-buffer
    before it samples the texture or runs the shader, so heads drawn
    behind nearer ones skip that work for every hidden pixel.
  - `FAR_FIRST` is for 3D sprites whose shader blends, which need what's
    behind them already drawn.
- The sort runs at the end of `update()`, so it uses the head and camera
  positions from the last `transform()`, one frame old. For draw order that
  lag doesn't show; a newly activated head has its transform from
  `activateQueued()`.
- Only heads sort; children draw in tree order under their head, as in 2D.
- Bind the enum to script as `ESortOrder` with the same value names, and
  `CStrategy::sortActive( ESortOrder order = Z_DESCENDING )`.
- Docs: the Strategy section of `library/AGENTS.md`, the `strategy.h`
  comments, and the roadmap: move z sorting to Completed, drop "Strategy z
  sorting" from Deferred, and reword the Obsolete line "Render order beyond
  insertion order", which this feature contradicts.
- Testing: a temporary 3D strategy with overlapping meshes at several
  depths and a camera that moves and turns; screenshots show `NEAR_FIRST`
  draws the same image as unsorted (the z-buffer decides), with the count
  of pixels that pass the depth test reported for unsorted, `NEAR_FIRST`,
  and `FAR_FIRST`. A blended sprite in front of an opaque mesh draws right
  with `FAR_FIRST`, and the screenshot for unsorted shows why it's needed.
  Frame time is reported for each order.

## Suggestions

- 2D sorts keep the reference direction (higher z draws first) so
  `invaders` data ports unchanged; 3D sorts use camera depth instead
  (phase 3), so neither has to bend to the other.
- Use `std::stable_sort` over Vulkan's `std::sort`; with z at 0 everywhere
  an unstable sort would shuffle today's draw order.
- `std::stable_sort` may allocate a buffer each call. If the phase 2 timing
  shows that matters for a sort every frame, an insertion sort is stable,
  allocates nothing, and is near linear on lists that are mostly sorted
  from the frame before.
- Leave out JavaScript's custom comparator (`sortFunc`) until a game needs
  one, such as sorting by y for a top-down game; a script funcdef can add
  it later without changing these calls.

## Decisions

- Sorting is manual, as in both references: only `StrategyMgr.sort()` and
  `sortActive()` sort. A strategy or head activated after a sort draws last
  until the next call.
- No XML attribute sorts heads every frame; a game that needs it calls
  `sortActive()` each frame.
- The game template stays as it is; the feature goes unused there. Phase
  testing uses temporary setups that are removed afterwards.
- `StrategyMgr.sort()` sorts by z only. Strategies can have different
  cameras, so there's no single camera to measure distance from.

## Open questions

None.
