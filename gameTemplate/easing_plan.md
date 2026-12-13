# Easing Functions Plan

Port the Vulkan engine's easing functions and `CEasing` tween class into
`library/utilities/`, add the easing curves only the JavaScript engine has,
bind them to AngelScript, and add eased versions of the shared `ColorTo`
script helpers. This plan stands on its own; it was approved with every
decision below settled.

## Before starting

- Read `library/AGENTS.md` and `gameTemplate/AGENTS.md` first and follow
  them. The rules that matter most here: **never commit** (Howard commits
  each phase), never delete or install anything without asking, and each
  phase ends with testing and Howard's code review before the next starts.
- Reference code (read only, never edit):
  - Vulkan: `~/Development/SDL2-Vulkan-Game-Engine/library/utilities/easing.h`
    and `easing.cpp` (C++, `NEasing` functions and `CEasing`). Its only
    user is `invaders/source/state/level1state.cpp`; it has no script binding.
  - JavaScript: `~/Development/javajcript-webgl-game-engine/library/utilities/easingfunc.js`
    (curve getters and the `ValueTo` class, the same API as `CEasing`).
    Game scripts in `invaders/source/scripts/` use it.
- Build: `cmake -S gameTemplate -B gameTemplate/build -DCMAKE_BUILD_TYPE=Debug`
  then `cmake --build gameTemplate/build`. Run from `gameTemplate/`:
  `./build/source/gametemplate`.

## Decisions

1. **Correct curves.** Vulkan's `inSine` and `outSine` are swapped (its
   `inSine` is `sin(πt/2)`, an ease out), and its circle curves
   (`1 - √(1-t)`, `√t`) aren't circular arcs. Use the JavaScript formulas
   under Vulkan's names.
2. **JavaScript's bounce.** Use Penner's standard bounce from
   `easingfunc.js`, not Vulkan's decaying-sine bounce.
3. **Eased helpers.** Add eased `ColorTo` helpers to the shared scripts
   (Phase 3).
4. **Script name `CEasing`**, the Vulkan C++ name.

## Curve list

Every curve maps t in [0, 1] to a value that is 0 at t = 0 and 1 at t = 1
(back and elastic overshoot in between). Names follow Vulkan's style.
Formulas come from `easingfunc.js` unless noted.

| Name | Formula | Source |
|---|---|---|
| `linear` | t | both |
| `inQuad` / `outQuad` / `inOutQuad` | t²; t(2 − t); t < 0.5 ? 2t² : −1 + (4 − 2t)t | both |
| `inCubic` / `outCubic` / `inOutCubic` | t³; (t − 1)³ + 1; t < 0.5 ? 4t³ : (t − 1)(2t − 2)² + 1 | both (see note) |
| `inQuart` / `outQuart` / `inOutQuart` | t⁴; 1 − (t − 1)⁴; t < 0.5 ? 8t⁴ : 1 − 8(t − 1)⁴ | both |
| `inSine` / `outSine` / `inOutSine` | 1 − cos(πt/2); sin(πt/2); −0.5(cos(πt) − 1) | JavaScript |
| `inCirc` / `outCirc` / `inOutCirc` | 1 − √(1 − t²); √(1 − (t − 1)²); see `CIRCLE_IN_OUT` | JavaScript |
| `inBack` / `outBack` / `inOutBack` (a = amount, default 1.7) | see `getBackIn/Out/InOut`; in-out multiplies a by 1.525 | JavaScript (Vulkan's is fixed at 1.70158) |
| `inBounce` / `outBounce` / `inOutBounce` | `bounce()` (7.5625, 2.75 breakpoints); in = 1 − bounce(1 − t); see `BOUNCE_IN_OUT` | JavaScript |
| `inElastic` / `outElastic` / `inOutElastic` (a = amplitude, default 1; b = period, default 0.3) | see `getElasticIn/Out/InOut`; return t at t = 0 or 1 | JavaScript (Vulkan's is fixed) |
| `inPow` / `outPow` / `inOutPow` (a = power) | tᵃ; 1 − (1 − t)ᵃ; see `getPowInOut` | JavaScript only |

Note: Vulkan's `inOutCubic` writes `(--t) * (2 * (--t)) * (2 * t)`, which
changes `t` twice in one expression (undefined order in C++). Use the
JavaScript form in the table.

Elastic clamps an amplitude below 1 to 1, as JavaScript does (otherwise
`asin(1 / amplitude)` is NaN and so is every point).

## Phase 1: C++ easing library

- Add `library/utilities/easing.h` and `easing.cpp`, listed in
  `library/CMakeLists.txt` with the other `utilities/` files. Use the
  engine's `//` file and function header style (see `library/AGENTS.md`
  Code Style) and single exit points.
- One function type for every curve, so tunable curves need no lambdas or
  closures: `typedef float (*EasingFunc)( float t, float a, float b );`.
  Plain curves ignore `a` and `b`. The curves live in `namespace NEasing`.
- Back and elastic constants (back in-out's `a * 1.525`, elastic's
  `s = b / 2π * asin(1 / a)`) are cheap; compute them in the curve, or
  precompute in `CEasing::init()` if that stays simple.
- `CEasing`, a small value type with no singleton calls in its constructor:
  - `init( float start, float end, float seconds, EasingFunc func, float a = 0, float b = 0, bool resetCurrent = false )`
  - `execute()` adds `CHighResTimer::Instance().getElapsedTime()`
    (milliseconds; `init()` converts seconds × 1000), and sets
    `current = (end − start) * func( time / totalTime, a, b ) + start`
    until time reaches the total, then finishes.
  - `getValue()` (returns `end` once finished), `finish()`,
    `clear( bool clearFunc = false )`, `isFinished()`, `isInitialized()`
    (a function is set). Same behavior as Vulkan's `CEasing` and
    JavaScript's `ValueTo`.

**Testing:** a scratch program under `.amp/in/` (deleted afterward) checks
every curve gives 0 at t = 0 and 1 at t = 1, and compares sample points
(t = 0.1, 0.25, 0.5, 0.75, 0.9) with `easingfunc.js` run in Node, including
non-default back, elastic, and power parameters. A scratch `CEasing` run
checks it reaches `end`, reports finished, and that `finish()` jumps to
`end`. The game builds. Then Howard's review and commit.

## Phase 2: AngelScript binding

- Add `library/script/scripteasing.h/.cpp` with `NScriptEasing::Register()`,
  following the other `script*.cpp` files (`Throw()` from
  `NScriptGlobals`, `WRAP_MFN`/generic calls).
- Register `CEasing` as a value type with `asGetTypeTraits<CEasing>()`.
- Scripts pick a curve by enum, because AngelScript can't take a C++
  function pointer as a handle: `enum EEasing` in namespace `NEasing`, one
  value per curve in the table, same names. `init` takes the enum:
  `void init( float start, float end, float seconds, NEasing::EEasing type, float a = 0, float b = 0, bool resetCurrent = false )`.
  It has more than four arguments, so write it as a generic call (see
  `scriptsound.cpp`); the autowrapper handles at most four. The enum maps
  to the function pointer once, through a table indexed by the enum.
  An enum value out of range throws a script exception.
- Bind `execute`, `getValue`, `finish`, `clear`, `isFinished`,
  `isInitialized`, and a global
  `float NEasing::ease( NEasing::EEasing type, float t, float a = 0, float b = 0 )`
  for scripts that drive their own time.
- **Register it in `CStartUpState::Init()`** (`gameTemplate/source/state/startupstate.cpp`),
  right after `NScriptHighResolutionTimer::Register()`, not on the load
  thread: Phase 3's eased `NVisualUtils::ColorTo` lives in
  `shared_visual_utilities.as`, which the `(state)` script group compiles
  during `Init()`. Update the registration order described in
  `library/AGENTS.md` (AngelScript section) to match.

**Testing:** a temporary script on the run state's cube (`run.as`,
`(run)` group) tweens its position with a few curves (one plain, back,
elastic, bounce); watch it in the running game, then remove the temporary
script. Then review and commit.

## Phase 3: Eased helpers and documentation

- In `gameTemplate/data/objects/scripts/shared_sprite_utilities.as`
  (`namespace NSpriteUtils`, `(menu)` group) and
  `shared_visual_utilities.as` (`namespace NVisualUtils`, `(state)` group),
  add eased overloads next to the existing linear `ColorTo( float time, CColor &in final, ... )`
  helpers, for example
  `shared void ColorTo( float time, CColor &in final, CSprite & sprite, NEasing::EEasing type, float a = 0, float b = 0 )`.
  Each frame it eases from the start color to `final` with
  `NEasing::ease()` on elapsed / time, sets the color, and `Suspend()`s,
  like the linear versions. Keep the helpers' time in milliseconds, as the
  linear ones take it. Leave the linear helpers and their callers
  unchanged, so the menu animations and state fades look the same.
- Add an Easing section to `library/AGENTS.md`: the curve names and
  formula sources, the `EasingFunc` type and its two parameters, units
  (`init()` in seconds, `execute()` by the frame time in milliseconds),
  the script enum and binding, and where it registers.
- In `gameTemplate/roadmap.md`, move the easing item from "Deferred until
  needed" to "Done".

**Testing:** the state fades and menu animations look the same as before;
a temporary eased `ColorTo` call on a sprite works (then remove it). Then
review and commit.

## Suggestions

- Don't change the menu select animation; it already matches Vulkan.
- No new third-party code or software installs are needed.
