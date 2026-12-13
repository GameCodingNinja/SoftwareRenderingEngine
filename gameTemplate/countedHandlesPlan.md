# Counted Script Handles: Plan

## Goal

When a script keeps a handle to a node, strategy, sprite, object, or UI
control after C++ frees it, using that handle should throw a script
exception that names the problem. Today it reads freed memory. `CNode`,
`CStrategy`, `CObject`, `CSprite`, and `uiControl` are all registered
`asOBJ_REF|asOBJ_NOCOUNT`, and the header of `script/scriptstrategy.cpp`
only warns script writers about this.

The script names stay the same as in Vulkan. C++ still owns every object:
`CStrategy` holds its heads as `unique_ptr`, a node owns its payload, and
`CStrategyMgr` and the menus own the rest. A script handle never keeps an
object alive.

## Current state

- `script/scriptstrategy.cpp` binds `CNode`, `CStrategy`, and
  `CStrategyMgr`. `script/scriptsprite.cpp` binds `CObject` and `CSprite`,
  and `script/scriptuicontrol.cpp` binds `uiControl`. Calls such as
  `create`, `getNode`, `findChild`, `getSprite`, `getControl`, and
  `findControl` return raw pointers.
- Every script gets its owner as its first argument (`CSprite &`,
  `uiControl &`, `CObject &`, `CMenu &`) through `CScriptMgr`'s argument
  list (`SetArgObject`).
- Nodes are freed in `CStrategy::removeMarked()`, in `destroy()` for an
  inactive head, in `clear()`, and when a strategy is freed. A node frees
  its payload. Strategies are freed in `CStrategyMgr`'s deferred delete and
  in `clear()`.
- No game script uses `CNode` or `CStrategy` handles yet. The menu scripts
  keep `uiControl@` members and locals (`applybtn.as`, `keybindbtn.as`,
  `confirmbtn.as`, and others); they read the same after the change.

## Design: a small counted proxy

Scripts get a handle to a small counted object that points at the real
object, instead of the object itself.

```diagram
 script handles ──▶ ┌────────────────────┐          ┌─────────────────┐
 (AddRef/Release)   │ CScriptRef<T>      │────────▶ │ CNode, or       │
                    │  count, pointer    │ ◀────────│ CObject and its │
                    └────────────────────┘ m_pRef   │ derived classes │
                                                    └─────────────────┘
```

- `CScriptRef<T>` (one small template in `script/`) holds a plain,
  non-atomic reference count and a `T *`. The object makes it the first
  time a script needs it, keeps a pointer to it, and holds one reference
  itself.
- Every later request returns the same proxy, so `@a is @b` compares the
  same object, as it does now.
- When C++ frees the object, its destructor sets the proxy's pointer to
  null and drops its reference. The proxy lives on until the last script
  handle lets go.
- Every bound method checks the pointer and throws a script exception such
  as "CNode handle used after its node was destroyed" when it's null. The
  existing exception translation adds the call stack.
- Two homes for the proxy pointer cover every type. `CNode` gets one.
  `CObject` gets one, which covers `CStrategy`, `CSprite`, `CUIControl`,
  and a node's plain `CObject` payload, since all of them derive from it.
- An object no script ever touches costs one null pointer (8 bytes) and no
  allocation. A scripted object makes its proxy when it prepares its first
  script, because the script receives its owner through the proxy.
- `CStrategy::destroy()` given a dead handle posts a warning to the
  console (`NGenFunc::PostDebugMsg()`) and does nothing, since the node is
  already gone and the game stays stable. Destroying null still does
  nothing. Every other use of a dead handle throws, because a call such as
  `getPos()` has nothing safe to return.

### Why not the alternatives

- **Counting the object itself and deferring its delete** would fight
  `unique_ptr` ownership. A node a script still held would keep its
  payload, children, and script contexts alive after the strategy removed
  it.
- **AngelScript's `weakref<T>` add-on** would change how scripts are
  written and drift from Vulkan's names.
- **Ids or generation numbers** would need a lookup on every call and
  change the script API.

## Phases

### Phase 1: the proxy and `CNode` handles

- Add `CScriptRef<T>` with AddRef, Release, a get that throws when the
  pointer is null, and a detach for the owner to call.
- Add a lazy `CScriptRef<CNode> *` to `CNode`; `~CNode()` detaches it.
- Register `CNode` as a counted ref type (`asOBJ_REF` with `asBEH_ADDREF`
  and `asBEH_RELEASE`). Every `CNode` method becomes a small wrapper that
  takes the proxy and forwards. Every call that returns `CNode@` returns
  the proxy, or null when it finds nothing. `CStrategy::destroy( CNode@ )`
  takes the proxy.
- Test: a script that keeps a node's handle, destroys the node, waits a
  frame, and calls `getId()` gets a script exception, not a crash.
  Destroying the same handle twice posts one warning and keeps running. Run under
  AddressSanitizer, and rerun the 1,000+ node stress test from the strategy
  work to check the cost.
- Testing and Howard's code review; Howard commits.

### Phase 2: `CObject`, `CSprite`, and `CStrategy` handles

- Add the lazy proxy to `CObject`, detached in `~CObject()`.
- Register `CObject`, `CSprite`, and `CStrategy` as counted. Change
  `NScriptObject::Register()` and the sprite, collision, and strategy
  bindings to go through the proxy. `getStrategy` and `activateStrategy`
  return `CStrategy@` instead of `CStrategy &`; script calls such as
  `StrategyMgr.getStrategy( "_run_" ).create( ... )` read the same.
- `CObject` passes its proxy as the first argument when it prepares a
  script, and the collision signal passes the checker's and hit sprite's
  proxies.
- Test: held handles to a destroyed sprite and to a deleted strategy throw
  on the next frame. The startup screen, run state, and collision still
  behave as before. Run under AddressSanitizer and the stress test.
- Testing and Howard's code review; Howard commits.

### Phase 3: `uiControl` handles

- Register `uiControl` as counted; its bindings go through the proxy, and
  `findControl`, `getActiveControl`, `getControl`, and
  `getScrollBoxControl` return proxies.
- Test the pause, settings, key binding, and confirmation menus by hand,
  including rebinding a key and applying a resolution. Test a held handle
  to a node's UI control after the node is destroyed. Run under
  AddressSanitizer.
- Testing and Howard's code review; Howard commits.

### Phase 4: docs

- Replace the "Handles aren't counted" notes in `scriptstrategy.cpp` and
  `library/AGENTS.md` with a description of the counted handles.
- Move the item from "Deferred until needed" to "Completed features" in
  `gameTemplate/roadmap.md`.
- Howard's review; Howard commits.

## Suggestions

- Leave `CMenu` and the manager globals (`StrategyMgr`, `MenuMgr`, and the
  rest) uncounted. Menus and managers live for the whole session.
- Put the object's name in the error when it's cheap: the node's CRC and
  the strategy's name.
- Shutdown already frees the state, strategies, and menus before
  `CScriptMgr::cleanup()`. The proxies outlive their objects safely, since
  they touch only their own count when the script engine releases them.

## Decisions

- Sprites, objects, and UI controls get counted handles too.
- The count is not atomic. No object is shared between threads while a
  script uses it.
- Destroying a dead node posts a console warning and does nothing;
  destroying null does nothing. Other uses of a dead handle throw.
- 8 extra bytes per node and per object is fine.
