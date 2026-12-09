# AngelScript Port Inventory

Phase 1 of `angelscript_plan.md`. Every SDL3-Vulkan script file is marked
**copy**, **adapt**, **redesign**, or **defer**, and every binding is checked
method by method against this engine. Nothing here is implemented yet.

Script-visible names stay as the Vulkan engine registers them (Decision 10).
"Omit" means the script method is not registered because this engine has no
counterpart; it is never stubbed.

## Runtime source

- AngelScript **2.39.0**, dated 2026-11-09, from the user's download
  `~/Downloads/angelscript-2.39.0.zip`, in `SoftwareRenderingEngine/angelscript/`.
- The folder matches the zip file for file, with the zip's `sdk/` level
  removed. The only extra file is the top-level `version.txt`.
- Runtime: `angelscript/angelscript/include`, `source`, `projects/cmake`.
- Add-ons compiled: `scriptstdstring`, `scriptarray`, `scriptdictionary`,
  `scriptmath`, plus the header-only `autowrapper`. The other 13 add-ons stay
  on disk, unbuilt.
- No local changes. SDL3's `~CStdStringFactory()` assert edit is not needed in
  2.39.0 (see the plan's Sources Reviewed).

## Baseline builds

Clean configure and build of the unchanged game, GCC 16.2.1, CMake 4.5.0,
out-of-tree build directories:

| Build | Result | Warnings |
| --- | --- | --- |
| Debug | passes | 0 |
| Release | passes | 13 |

All 13 Release warnings already exist and fall outside the AngelScript work:
11 `-Wformat-truncation` false positives from `NGenFunc::FormatString`'s
size-probe `snprintf(nullptr, 0, ...)` (camera manager, 2D visual data, and the
sound codecs and playlists), and 2 `-Wstringop-overflow` in
`library/soil/stb_image_aug.c`.

## Core runtime files

| SDL3 file | Mark | Treatment |
| --- | --- | --- |
| `scriptmanager.*` | adapt | See "Script manager changes" below. |
| `scriptcomponent.*` | adapt | Replace `boost::noncopyable` with deleted copy operations, drop `boost/format`. Logic ports as is. |
| `scriptparam.h` | copy | Needs only `common/defs.h`, which defines `uint`. |
| `scriptglobals.*` | adapt | See "Global functions" below. |
| `scriptscriptmanager.*` | adapt | Keep `loadGroup`, `freeGroup`, `clear`, `setMaxPoolPercentage`, and the `ScriptMgr` global. |
| `bytecodestream.*` | defer | Only the bytecode cache uses it (Decision 8). |
| `scriptpreparefunc.h` | defer | Only SDL3's object data and XML helpers use it, to attach scripts to sprites. Returns with the sprite binding. |
| `scripteventstub.*` | defer | Registers an opaque SDL `CEvent` type for menu and action scripts. Returns with an event binding built on `system/event.h`. |

### Script manager changes

- **Base class:** this engine's `CManagerBase` has `LoadListTable()` and no
  `loadUniqueData()` hook. That hook only saves bytecode, so it goes, along
  with `m_byteCodeFileMap`, `FORCE_LOAD_FROM_SCRIPT`, and the bytecode branch of
  `loadGroup()`.
- **Threads:** `spawnByThread()`, `executeFromThread()`, the thread pool, and
  `m_errorTitle`/`m_errorMsg` rethrow go (Decision 9). `prepareSpawn()` stays;
  it runs the spawned function on the main thread.
- **Engine lifetime:** SDL3 creates the engine in the singleton's constructor
  and frees it during static destruction. This port adds `init()` and
  `cleanup()`, called from `CGame` like `CSoundMgr`, so the engine shuts down at
  a defined point (see Lifecycle). `cleanup()` calls
  `ShutDownAndRelease()`; `NSmart::scoped_com_ptr` only calls `Release()`, so
  the engine is held as a raw pointer owned by `init()`/`cleanup()`.
- **Compiler messages (Decision 11):** `messageCallback()` still posts each
  message with `PostDebugMsg`, and also appends it to a buffer. `buildScript()`
  puts that buffer in the "Script List build Error!" exception, then clears it.
- **File loading:** `NGenFunc::FileToVec(file, TERMINATE)` becomes
  `NGenFunc::FileToBuf(file)`, which already returns a zero-terminated buffer.
- **Formatting:** `boost::format` becomes `NGenFunc::FormatString`.
- **Statistics:** SDL3 calls `CStatCounter::setActiveContexCounter()` and
  `setPoolContexCounter()`; this engine's `CStatCounter` has
  `IncScriptContexCounter()` and `IncActiveScriptContexCounter()`. The
  counters are a debugging aid, so the port calls the existing methods where
  they fit and drops the rest, with no `CStatCounter` change.
- **Kept as is:** context pool and `m_maxPoolPercentage`, the per-group
  function-pointer cache, `getPtrToTypeInfo()`, the three `prepare()`
  overloads, `update()` and its index loop that lets spawns grow the vector,
  `executeScript()` with its call-stack error text, `freeGroup()`.

### Global functions

| Script declaration | Mark | Note |
| --- | --- | --- |
| `int RandInt(int, int)` | copy | Standard `<random>`. |
| `float RandFloat(float, float)` | copy | Standard `<random>`. |
| `void Print(string &in)` | copy | `NGenFunc::PostDebugMsg`. |
| `void Suspend()` | copy | |
| `int DispatchEvent(int type, int code = 0)` | copy | `NGenFunc::DispatchEvent` exists with the same signature. |
| `void Spawn(string &in, string &in = '')` | copy | Main thread, through `prepareSpawn()`. |
| `int UniformRandomInt(int, int, int seed = 0)` | omit | `NGenFunc` has no `UniformRandomInt`. |
| `float UniformRandomFloat(float, float, int seed = 0)` | omit | `NGenFunc` has no `UniformRandomFloat`. |
| `void SpawnByThread(string &in, string &in = '')` | omit | Decision 9. |
| `array<CSize> @ GetScreenResolutions()` | omit | Uses SDL display enumeration; this engine's platform layer has no display-mode query. |

## Lifecycle and ownership

```diagram
CGame::CGame()
  └─ CScriptMgr::init()            create engine, message callback
CStartUpState::CStartUpState()     main thread
  ├─ RegisterStdString, RegisterScriptArray, RegisterScriptDictionary, RegisterScriptMath
  ├─ N*::Register()                value types → utilities → managers → objects
  └─ CScriptMgr::LoadListTable("data/objects/scripts/scriptListTable.lst")
CStartUpState ESE_THREAD_LOAD_COMPLETE (after sounds load)
  └─ CScriptMgr::loadGroup(...)    compile from source, main thread
CGame::Update()  once per frame
  ├─ CSoundMgr::update()
  ├─ CScriptMgr::update()          spawned and manager-owned contexts
  └─ state Update() → CScriptComponent::update()
CGame::~CGame()
  ├─ state destroyed               its CScriptComponents recycle their contexts
  ├─ CScriptMgr::cleanup()         abort and release contexts, discard modules, ShutDownAndRelease
  └─ CSoundMgr::cleanup()          after scripts, so no script holds a CSound
```

- **Main thread only.** The startup load thread never touches `CScriptMgr` or
  the AngelScript engine. Registration, compiling, preparing, executing, and
  shutdown all run on the main thread.
- **Contexts:** each owner holds a `CScriptComponent`; its contexts return to
  the manager's pool when they finish, on `resetAndRecycle()`, and in its
  destructor. The manager releases its pool and active contexts in `clear()`
  and `cleanup()`.
- **Managed objects in scripts:** cameras, sounds, and singletons are
  registered as `asOBJ_REF | asOBJ_NOCOUNT`. Scripts get references into
  manager-owned storage, never copies.
- **Group order:** a script group that holds `CSound` references must be freed
  before the sound group it points into, the same rule `CSoundMgr` already
  enforces between its own groups.
- **Errors:** every failure throws `NExcept::CCriticalException`, which
  `main.cpp` already catches and displays. Errors inside scripts follow
  Vulkan's rethrow path: a bound C++ call that throws becomes a script
  exception carrying the error message, the script stops, and
  `executeScript()` rethrows it as "Error Calling Script!" with the message
  and the script's call stack. SDL3 builds the script exception with a
  try/catch in each wrapper that can throw; this port does the same with one
  `SetTranslateAppExceptionCallback`, so each wrapper needs no try/catch. Our
  method is `GetErrorMsg()`, not SDL3's `getErrorMsg()`.

## Registration order

1. AngelScript add-ons: `string`, `array`, `dictionary`, `math`.
2. Value types: `CSize`, `CPoint`, `CBitmask`, `CColor`.
3. Globals: `NScriptGlobals`.
4. Utilities: timer, high-resolution timer, statistics.
5. Managers and objects: settings, device, camera and camera manager, object
   data manager, sound, script manager.

This is grouped from the order in SDL3's `scriptGameTemplate` `CGame::init()`, which
registers every binding (its `gameTemplate` registers only a subset), with the
deferred bindings removed: event, action manager, sprite, UI control, menu,
menu manager, strategy, font manager, visual, and physics.

## Binding checklist

One row per script method SDL3 registers. **direct** means the wrapper binds
our C++ method unchanged; **adapt** means a wrapper maps the Vulkan script
name onto a different C++ name or signature; **omit** means the method is not
registered. Every binding includes `script/scriptmanager.h` and
`script/scriptglobals.h`, which Phase 3 creates. No binding file includes SDL,
Vulkan, or boost.

### Bindings and their marks

| SDL3 file | Mark | Summary |
| --- | --- | --- |
| `scriptsize.*` | adapt | All 28 rows direct over `CSize<float>`. Only the includes change. |
| `scriptpoint.*` | adapt | All 53 rows direct over `CPoint<float>`. `invertX/Y/Z` bind their own methods; SDL3 bound all three to `invert()`. |
| `scriptcolor.*` | adapt | Our `CColor` is a template: bind `CColor<float>`. Constructors call `convert()` as Vulkan's did. |
| `scriptbitmask.*` | adapt | Every method renamed to our PascalCase; `isEmpty` omitted. Include moves to `common/bitmask.h`. |
| `scripttimer.*` | adapt | Renames; `setDisableValue` omitted. |
| `scripthighresolutiontimer.*` | adapt | Renames; `timerStart`/`timerStop` omitted. |
| `scriptstatcounter.*` | adapt | `incCycle` passes the device's window to `IncCycle()`. |
| `scriptsettings.*` | adapt | 8 getters kept; setters and 12 Vulkan-only or missing methods omitted. |
| `scriptdevice.*` | adapt | `showWindow` and `setFullScreen` kept; the rest are Vulkan-only. |
| `scriptobjectdatamanager.*` | adapt | Renames; array variants loop over `LoadGroup`/`FreeGroup`. |
| `scriptcamera.*` | adapt | All 18 rows direct. Drops SDL3's namespace-global `CPoint` return buffer. |
| `scriptcameramanager.*` | adapt | 7 of 8 rows direct; `clear` omitted. |
| `scriptsound.*` | redesign | Rebuilt on our sound API: `bool loop`, 0–1 float volumes, plus the API Vulkan never had. |
| `scriptscriptmanager.*` | adapt | See Core runtime files. |

### Value types

`CSize`, `CPoint`, and `CColor` stay `asOBJ_VALUE | asOBJ_POD |
asGetTypeTraits<T>() | asOBJ_APP_CLASS_ALLFLOATS`. For our classes the traits
resolve to `asOBJ_APP_CLASS_C`: a user-provided default constructor, trivial
copy and destructor, plain floats with no `alignas` or SSE members. Use
`asGetTypeTraits` rather than hard-coded flags: SDL3's `CColor` had a
user-written copy constructor (traits `CK`), and copying those flags would make
native calls pass our `CColor` in memory instead of registers. 2.39.0 widened
the flags argument to `asQWORD`, which changes nothing here.

**CSize, CPoint (direct):** constructors, `opAssign`, `opAdd/Sub/Mul/Div` and
their `Assign` forms with a value or a `float`, the `x y z` / `w h` properties,
`clear*`, `isEmpty`, `isXEmpty`/`isYEmpty`/`isZEmpty`, `isWEmpty`/`isHEmpty`,
`round`, `invert`, `getInvert`, `normalize`, `normalize2D`, `getLength*`,
`getLengthSquared*`, `isEquilEnough`, `getDotProduct`, `getDotProduct2D`,
`getCrossProduct`, `cap`. Our `point.h` and `size.h` match SDL3's line for
line.

**CColor:**

| Script declaration | Mark | Note |
| --- | --- | --- |
| type `CColor` | adapt | `sizeof(CColor<float>)`, `asGetTypeTraits<CColor<float>>()`. |
| `void f()` | direct | 1, 1, 1, 1. |
| `void f(const CColor & in)` | adapt | Wrapper calls `convert()`, as SDL3's copy constructor did. |
| `void f(float, float, float, float)` | adapt | Wrapper calls `convert()`, as SDL3's constructor did, so `CColor(255, 0, 0, 255)` still gives 0–1. Our `convert()` only scales channels above 1.5. |
| `opAssign`, arithmetic operators, `r g b a` | direct | |
| `set`, `transformHSV`, `convert` | direct | |

**CBitmask** (`asOBJ_REF | asOBJ_NOCOUNT`; reached only through sprite
parameters, so it waits for the sprite binding to be useful):

| Script declaration | Mark | C++ |
| --- | --- | --- |
| `void add(uint)` | adapt | `Add` |
| `void remove(uint)` | adapt | `Remove` |
| `void removeAllExcept(uint)` | adapt | `RemoveAllExcept` |
| `void clear()` | adapt | `Clear` |
| `bool isEmpty()` | omit | No counterpart. |
| `bool isSet(uint)` | adapt | `IsSet` |
| `bool areAllSet(uint)` | adapt | `AreAllSet` |
| `int getIncluding(uint)` | adapt | `GetIncluding`, returns `uint`; wrapper returns `int`. |
| `int getExcluding(uint)` | adapt | `GetExcluding`, same. |

### Utilities

**CTimer** (script-owned value type, not copyable, like our `CTimer`):

| Script declaration | Mark | C++ |
| --- | --- | --- |
| constructors `()`, `(double, bool s = false)`, destructor | direct | |
| `void setExpired()` | adapt | `SetExpired` |
| `bool expired(bool resetOnExpire = false)` | adapt | `Expired` |
| `void reset()` | adapt | `Reset` |
| `void set(double)` | adapt | `Set` |
| `void disable(bool disabled = true)` | adapt | `Disable` |
| `void setDisableValue(bool)` | omit | No counterpart. |

**CHighResTimer** (global `HighResTimer`):

| Script declaration | Mark | Note |
| --- | --- | --- |
| `double getElapsedTime()` | adapt | `GetElapsedTime`, which now returns `double` as in SDL3. |
| `double getTime()` | adapt | `GetTime` |
| `void calcElapsedTime()` | omit | `CGame` calls it once per frame; a script call would corrupt the frame time. |
| `void timerStart()`, `float timerStop()` | omit | No counterpart. |

**CStatCounter** (global `StatCounter`, a debugging aid):

| Script declaration | Mark | Note |
| --- | --- | --- |
| `void incCycle()` | adapt | Wrapper calls `IncCycle(CDevice::Instance().GetNativeWindow())`. |

### Managers

**CSettings** (global `Settings`, read-only to scripts):

| Script declaration | Mark | Note |
| --- | --- | --- |
| `getSize`, `getDefaultSize`, `getSizeHalf`, `getDefaultSizeHalf`, `getScreenAspectRatio`, `getOrthoAspectRatio` | direct | References into the singleton. |
| `getVSync`, `getFullScreen` | direct | |
| `setVSync`, `setFullScreen`, `calcRatio`, `saveSettings` | omit | `CSettings` is a static set of startup values, not game save data, so scripts only read it. |
| `void setSize(const CSize & in)` | omit | Sets `m_size` without the half size or framebuffer, bypassing `HandleResolutionChange()`. |
| `getNativeSize` | omit | We have only `getNativeAspectRatio()`. |
| `getSectorSize`, `getSectorSizeHalf`, `getAnisotropicLevel`, `setAnisotropicLevel`, `isDebugMode`, `isDebugAsMobile`, `isAutoplay`, `isMobileDevice`, `getGamePadStickDeadZone`, `setGamePadStickDeadZone` | omit | No counterpart. |

**CDevice** (global `Device`):

| Script declaration | Mark | Note |
| --- | --- | --- |
| `void showWindow(bool visible = true)` | adapt | `ShowWindow` |
| `void setFullScreen(bool)` | adapt | `SetFullScreen`. Safe: the window manager answers with `EVENT_WINDOW_RESIZE`. |
| `void create(string &in)` | omit | `CGame` creates the device; a second call would replace the window. |
| `void changeResolution(CSize & in, bool)` | omit | Would resize directly, which the resize rule forbids. |
| `destroy`, `deleteCommandPoolGroup`, `waitForIdle`, `render`, `setClearColor` | omit | Vulkan only, or no counterpart. |

**CObjectDataMgr** (global `ObjectDataMgr`):

| Script declaration | Mark | C++ |
| --- | --- | --- |
| `void loadListTable(string &in)` | adapt | `LoadListTable` |
| `void loadGroup(string &in)` | adapt | `LoadGroup` |
| `void freeGroup(string &in)` | adapt | `FreeGroup` |
| `void loadGroupAry(array<string> &in)` | adapt | Loops over `LoadGroup`, exactly as SDL3's C++ does. |
| `void freeGroupAry(array<string> &in)` | adapt | Loops over `FreeGroup`. |

Object data loads on the startup thread, so scripts may call these only after
`ESE_THREAD_LOAD_COMPLETE`. Scripts don't run before that point (see
Lifecycle).

**CCamera** (`asOBJ_REF | asOBJ_NOCOUNT`, no factory: scripts only reach
manager-owned cameras): `setPos`, `incPos`, `getPos`, `setRot`, `incRot`,
`getRot`, `setScale`, `incScale`, `getScale`, `toOrthoCoord` (both forms),
`transform` — all direct, in every overload SDL3 registers.

**CCameraMgr** (global `CameraMgr`):

| Script declaration | Mark | Note |
| --- | --- | --- |
| `CCamera & getDefault()` | direct | Manager-owned. |
| `CCamera & get(string &in)` | direct | Reference into the manager's map. |
| `addToTransList`, `removeFromTransList`, `transform`, `clearTransList` | direct | |
| `void rebuildProjectionMatrix()` | direct | Already part of `HandleResolutionChange()`; harmless outside render. |
| `void clear()` | omit | Erases every camera, leaving C++ `CCamera &` members and script handles dangling. |

### Sound

Volumes become 0–1 `float` and `loop` becomes `bool`, per the plan. An old
call such as `play(-1, 2)` fails to compile, because AngelScript has no
implicit int→bool conversion. Old int volumes still compile through int→float
but clamp above 1. No SDL3 script except the skipped
`shared_sound_utilities.as` uses the changed signatures.

**CSoundMgr** (global `SoundMgr`):

| Script declaration | Mark | Note |
| --- | --- | --- |
| `void loadListTable(string &in)` | adapt | `LoadListTable` |
| `void loadGroup(string &in)`, `void freeGroup(string &in)` | direct | |
| `void stopAllSound()` | direct | |
| `void play(string &in, string &in, bool loop = false, bool resetVolume = false)` | adapt | Was `int loopCount = 0`. Every SDL3 caller passes two arguments. |
| `pause`, `resume`, `stop`, `isPlaying`, `isPaused` (group, id) | direct | |
| `void setVolume(string &in, string &in, float)`, `float getVolume(string &in, string &in)` | adapt | Was `int` 0–128. |
| `CSound & getSound(string &in, string &in)` | direct | Throws on a script playlist ID. On a random or sequential playlist it advances the order. |
| `CPlayList & getPlayList(string &in, string &in)` | direct | |
| `void init()`, `void cleanup()` | omit | `CGame` owns them; a script `cleanup()` frees every sound. |

New, from the plan's Sound API list:
`fadeTo(string &in, string &in, float, uint, NDefs::ESoundFadeEnd = NDefs::ESND_FADE_NONE)`,
`isGroupLoaded`, `stopGroup`, `pauseLoopingSounds`, `resumeLoopingSounds`,
`playOnChannel(string &in, CSound &, uint = 0, NDefs::ESoundFadeEnd = NDefs::ESND_FADE_STOP, bool loop = true, bool reset = false)`,
`CSound @ getChannelSound(string &in)`, `setChannelSound(string &in, CSound @)`,
`clearChannelMemory()` and `clearChannelMemory(string &in)`,
`crossfade(CSound @, CSound @, uint, NDefs::ESoundFadeEnd = NDefs::ESND_FADE_STOP, bool loop = true)`,
`setEnabled`, `isEnabled`, `setTypeEnabled`, `isTypeEnabled`, `pauseType`,
`resumeType`, `stopType`, `isStreamPlaying`, `isStreamPaused`, `stopStream`,
`pauseStream`, `resumeStream`. `pauseAll`/`resumeAll` are left out: `CGame`
drives them from window focus, and a script `resumeAll()` would unmute an
unfocused game.

**CSound** (`asOBJ_REF | asOBJ_NOCOUNT`; a handle is valid until its group is freed, see risk 3):

| Script declaration | Mark | Note |
| --- | --- | --- |
| `void play(bool loop = false, bool resetVolume = false)` | adapt | Was `(int channel = -1, int loopCount = 0)`; our mixer picks channels. |
| `stop`, `pause`, `resume`, `isPlaying`, `isPaused` | direct | |
| `void setVolume(float)`, `float getVolume()` | adapt | Was `int` 0–128. |
| new: `playOrResume(bool loop = false, bool resetVolume = false)`, `fadeTo(float, uint, NDefs::ESoundFadeEnd = NDefs::ESND_FADE_NONE)`, `getDefaultVolume`, `isLooping` | direct | |

**CPlayList** (`asOBJ_REF | asOBJ_NOCOUNT`): the same changes as `CSound` for
`play`, `setVolume`, and `getVolume`; `stop`, `pause`, `resume`, `isPlaying`,
`isPaused` direct; new `fadeTo`. On a script playlist, `setVolume`,
`getVolume`, and `fadeTo` throw, which the exception callback turns into a
script exception.

**Enums** (new; SDL3 kept its enums in `.as` files): `NDefs::EMixBus`
(`MUSIC`, `AMBIENT`, `DIALOG`, `EFFECT`) and `NDefs::ESoundFadeEnd`
(`ESND_FADE_NONE`, `ESND_FADE_PAUSE`, `ESND_FADE_STOP`), through
`RegisterEnum` in the `NDefs` namespace. Our enums are `uint8_t` and
AngelScript enums are 32-bit, so their wrappers take `int` and cast.

## Script assets

| SDL3 file | Mark | Note |
| --- | --- | --- |
| `defs.as` | adapt | Uses no engine bindings. SDL2's copy is identical to SDL3's. Event and key values come from SDL2's codes, which our `event.h` mirrors: `KEYCODE_RETURN` becomes `0x0D` (27 is Escape), and `NEvents` keeps only the events `event.h` has (quit, window, key, mouse, user). Drops `NTimeFormat`, `NActionPress`, `PHYSICS_TRANSFORM`, and `STATE1-7`. |
| `shared_sound_utilities.as` | defer | Nothing in SDL3 calls it. Its `VolumeTo` fade assumes 0–128 volumes and holds a `CSound &` across `Suspend()`; `CSound::fadeTo()` already does the job on the audio thread. |
| `scriptListTable.lst` | defer | Its groups are menu, sprite, and state scripts. A new list table uses the same `<listTable>` / `<groupList groupName="...">` / `<file path="..."/>` format, which our `CManagerBase::LoadListTable()` already parses. |
| other 13 `.as` files | defer | Menu, state, and level scripts that need the GUI, sprite, or strategy bindings. |
| new `smoke.as` | new | Phase 5: proves loading, preparing, `Suspend()`/resume, and one engine binding. |

## Risks

| # | Risk | Status |
| --- | --- | --- |
| 1 | AngelScript 2.39.0 hasn't been compiled with GCC 16 and C++26. | Resolved in Phase 2: it builds in Debug and Release with `-fno-strict-aliasing`, as its docs require for GCC and Clang. |
| 2 | Wrong value-type flags would silently corrupt `CSize`, `CPoint`, or `CColor` arguments and returns. | Fix: register them with `asGetTypeTraits<T>()`, never SDL3's resolved flags. Phase 4 adds a round-trip test per type through a native (`asCALL_CDECL`) function that takes and returns it by value, because the generic wrappers alone never exercise the flags. |
| 3 | A `CSound@` or `CPlayList@` kept after `freeGroup()` or `cleanup()` points at freed memory. | Accepted and documented, as in C++ and SDL3. Only SDL3's script-only games manage sounds this way; most scripts use the `SoundMgr` string calls, which are safe. |
| 4 | Script groups holding sounds must be freed before those sound groups, and `CScriptMgr::cleanup()` must run before `CSoundMgr::cleanup()`. | Accepted, for the same reason as 3. The lifecycle above sets the shutdown order. |
| 5 | Scripts calling `ObjectDataMgr` while the startup thread loads would race on its map. | Accepted, for the same reason as 3–4. Scripts also start after `ESE_THREAD_LOAD_COMPLETE`. |
| 6 | Contexts could leak or be released twice. | Mitigated: component recycling, `cleanup()`, sanitizers in Phase 6. |
| 7 | A C++ exception thrown inside a script must reach the error dialog with the script's call stack. | Resolved: Vulkan's rethrow path (see Lifecycle). |
| 8 | Ported SDL3 scripts that use `bool loop`, omitted methods, or `CBitmask.isEmpty` fail to compile. | Resolved: anything that depends on SDL3, boost, or other removed systems is not ported. Only scripts that compile against this engine's API come over. |
| 9 | Old 0–128 integer volumes compile against the float API and clamp at full volume. | Resolved: the sound system follows the JavaScript `gameTemplateSimple`, which uses 0–1 float volumes, and no Vulkan scripts are ported. |
| 10 | `CColor`'s script constructors only convert channels above 1.5, so a mistaken value between 1 and 1.5 stays out of range. | Accepted: the threshold decides whether a value is 0–255 and needs converting. A separate `int` constructor would make `CColor(1, 1, 1, 1)` near-black. |
| 11 | `defs.as` has SDL2 event IDs, and its `KEYCODE_RETURN` is our Escape key. | Resolved: values come from SDL2's codes as mirrored in `event.h` (see Script assets). |
| 12 | `Settings.setVSync()`/`setFullScreen()` only store values; `Device.setFullScreen()` doesn't update `CSettings`. | Resolved: `CSettings` is static startup data, so its binding is read-only. |
| 13 | `SoundMgr.getSound()` on a random or sequential playlist advances its order. | Accepted: a load that didn't throw guarantees the sound exists. |
| 14 | Our sound enums are `uint8_t`; AngelScript enums are 32-bit. | Open. Wrappers take `int` and cast. |
| 15 | The `double` `GetElapsedTime()` change is only build-tested. | Open. |
| 16 | Windows is untested; MSVC x64 needs MASM for AngelScript's calling-convention code. | Open. |
| 17 | Compiling scripts blocks the main thread during load. | Accepted. |
| 18 | Menu behavior could leak into nodes or UI controls. | Deferred: tested when the GUI controls are added. Their bindings stay deferred until then. |
| 19 | A script calling `StatCounter.incCycle()` double-counts FPS. | Accepted: the counter is a debugging aid. |

## Questions

1. **Approve Phase 1?** Phase 2 adds the CMake targets.

Answered: `invertX/Y/Z` bind their own C++ methods, fixing SDL3's copy-paste
registrations that all call `invert()`; the safety omissions stay unbound, `loadGroupAry`/`freeGroupAry`
loop over `LoadGroup`/`FreeGroup`, `CColor` keeps Vulkan's automatic
conversion, and `GetScreenResolutions()` waits for a display-mode query in the
platform layer.
