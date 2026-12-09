# Sound System Plan 2 — Finishing Sound and Adding the JavaScript Features

## Summary

The custom sound engine from `sound_plan.md` (devices, codecs, 4-bus mixer,
`CSound`, `CPlayList`, `CSoundMgr`) works, but the game data has moved ahead of
it. `music.lst` and `menuSound.lst` already use the JavaScript engine's
attributes (`stream`, `defaultVolume`, `initVolume`, `type`, `playOnLoad`,
`loop`), and our loader ignores all of them. This plan does three things:

1. Fills the gaps against `SDL3-Vulkan-Game-Engine` (settings-driven audio
   setup, stream/music controls).
2. Adds the JavaScript engine's sound features (`javajcript-webgl-game-engine`
   `library/sound/` and `invaders/data/sound/`).
3. Fixes the existing defects found while comparing.

**Goal across engines:** the engines are meant to share the same sound features
and XML files so games port easily between them. This plan only changes this
workspace; the SDL3-Vulkan and JavaScript engines are references and are not
edited. Where this engine differs from them (such as the `ambient` type), the
difference is accepted.

Every phase ends with a review stop. No phase starts until Howard approves the
previous one and the open questions that affect it are answered.

## Where We Are Today

| Area | Current state |
| --- | --- |
| `<load stream="true">` | Ignored. Only a `<stream>` tag is treated as a stream, and even then the whole file is decoded into memory. Nothing streams. |
| `defaultVolume`, `initVolume` | Ignored. The loader only reads `volume` as an int 0–128, so every menu sound plays at full volume. |
| `type="music"` | Ignored. Music tracks load as `EST_LOADED` on the SFX bus. |
| `playOnLoad`, `loop` | Ignored. |
| `(music)` group | Defined in `soundListTable.lst` but never loaded. |
| Settings | `CSettings` and `settings.cfg` have no sound section. `CMixEngine::init()` runs with hard-coded 44100 Hz / 2 ch / 1024 frames and fixed pool sizes (4/4/4/16). |
| Bus, fade, master controls | `CMixEngine` has `setBusVolume`, `setBusEnabled`, `fadeInChannel`, `fadeOutChannel`, `setMasterVolume`, but `CSound` and `CSoundMgr` expose none of them. |
| Stream controls (SDL3) | `isStreamPlaying`, `isStreamPaused`, `stopStream`, `pauseStream` are missing. |
| Per-frame update | `CSoundMgr` has no `update()`; nothing time-based (delays, scripts) is possible. |
| Callers | Nothing in the game or engine calls `play()`. |

### Defects to fix along the way

- **Stale channel index.** `CSound::m_channel` is a raw mixer channel index.
  When the mixer's round-robin hands that channel to another sound, `stop()`,
  `pause()`, `setVolume()`, and `isPlaying()` on the first sound act on the
  second one. The SDL3 engine has the same bug.
- **Fade-out stops the channel** at the end instead of supporting pause or
  "keep playing at the new volume".
- **`CSound()` copy shares `m_channel`.** Playlist entries are copies of the
  group's `CSound`, so the copy and the original track different channels for
  the same data.

## Feature Inventory

### From the JavaScript engine

| Feature | XML / API | What it does |
| --- | --- | --- |
| Volume as 0–1 float | `defaultVolume` (default 1) | The sound's normal volume. Fade targets of `"default"` and playlist `volume="default"` use it. |
| Starting volume | `initVolume` (default = `defaultVolume`) | Volume the sound starts at. Music uses `0` so it fades in. |
| Sound type | `type` = `effect` \| `music` \| `dialog` (default `effect`) | Volume category plus an on/off gate. When the type is disabled, `play()` and `resume()` do nothing. |
| Auto-play | `playOnLoad`, `loop` | Plays the sound when it finishes loading; `loop` applies only to this auto-play. |
| Voices | `maxVoices` (default 1) | How many plays of one sound can overlap. When all are busy, the oldest voice is stolen. Playing with loop stops all other voices of that sound first. This engine allows up to the type's channel count in `settings.cfg` `<channels>`. |
| Random pitch | `pitchRange` (cents, default 0) | Each play picks a rate in ±`pitchRange` cents (pitch and speed change together). This engine allows up to 4800 (4 octaves). |
| Random volume | `volumeRange` (0–1, default 0) | Each play is quieter by a random fraction up to this value. |
| Streaming | `stream="true"` | Decodes as it plays instead of decoding up front. Not allowed with `maxVoices`≠1, `pitchRange`, or `volumeRange`. |
| Fades | `fadeTo(volume, ms, endAction)` with end `none` \| `pause` \| `stop` | Linear fade from the current volume. A new fade replaces the running one; `play()` and `stop()` cancel it. |
| Crossfade | `crossfade(from, to, ms, fromEndAction, loop)` | Fades one sound out and another in to its `defaultVolume`. |
| Named channels | `playOnChannel`, `getChannelSound`, `setChannelSound`, `clearChannelMemory` | A named slot (such as `"music"`) holding the one sound playing for a purpose, plus sounds remembered by name. Playing a new sound on a busy channel crossfades. |
| Script playlists | `playtype` = `together` \| `inOrder` | Timed steps: `<sound>`, `<fade>`, `<stop>` with `delay`, `hold`, `loop`, `reset`, `volume`, `channel`, `group`, `rememberAs`, `restoreTo`, and nested `<fade delay to duration end>` points. Used for the boss music swap in invaders. |
| Group helpers | `stopGroup`, `pauseLoopingSounds`, `resumeLoopingSounds` | Pause-menu helpers that pause only looping sounds and freeze a group's scripts. |
| Cross-group safety | — | A playlist may reference another loaded group; freeing a referenced group fails loudly. |
| Strict XML | — | Unknown attributes, bad numbers, out-of-range volumes, and illegal combinations raise a load error. |
| Per-frame update | `CSoundMgr::update()` | Advances script playlists and their timers once per frame. |

### From the SDL3-Vulkan engine

| Feature | Plan |
| --- | --- |
| `<sound frequency sound_channels mix_channels chunksize>` in `settings.cfg` with `CSettings` getters | Add `frequency`, `sound_channels`, and `chunksize`, and use them in `CMixEngine::init()`. Replace `mix_channels` with a `<channels>` child tag giving a channel count per type (`music`, `ambient`, `dialog`, `effect`). |
| `isStreamPlaying`, `isStreamPaused`, `stopStream`, `pauseStream` | Add as music-type controls on `CSoundMgr`, plus the missing `resumeStream`. |
| `getNextChannel()` / `setOpenChannel()` | **Do not port.** Voice allocation lives in the mixer; the SDL3 versions exist only to feed SDL_mixer channel numbers. |
| `CSound::play(channel, loop)` signature | **Do not port** the channel argument, for the same reason. |
| Menu "active"/"select" sounds | Deferred. The SDL3 engine plays them from AngelScript menu callbacks; we have neither the menu system nor scripting yet. |
| Script bindings (`scriptsound.cpp`) | Deferred to the AngelScript plan. The API from this plan is what gets bound. |

### Explicitly out of scope

- Editing the SDL3-Vulkan or JavaScript engines.
- Per-type and master volume settings, and the `setCategoryVolume` /
  `setMasterVolume` API. JavaScript has them but never uses them.
- Saving the on/off switches. A separate game save file, not part of this plan,
  will do that.
- The JavaScript limiter/compressor on the master bus and the browser-only
  `setPlatformMuted`. (Pausing on focus loss is in scope, in Phase 2.)
- `GroupPlayer` (a JavaScript convenience that only drops the group argument).
- Positional / 3D audio.
- A PulseAudio backend (still optional from `sound_plan.md`).

## Design Decisions

Decisions 1, 2, 5, 7, and 8, and the `play(bool loop)` change in Phase 1, are
confirmed by Howard. Decisions 3, 4, and 6 are implementation choices.

1. **`type` replaces `bus`** (confirmed; more readable). `type` maps to our
   mixer buses: `effect`→EFFECT, `music`→MUSIC, `dialog`→DIALOG, plus a new
   `ambient`→AMBIENT value. Default is `effect`. The `EMixBus` values are renamed
   from `SFX`/`VOICE` to `EFFECT`/`DIALOG` so code and XML use the same words;
   "bus" stays as the mixer's internal term. No data file uses `bus` today, so it
   is removed rather than kept as an alias. The `<stream>` tag is also removed in
   favor of `<load stream="true">`. `ambient` exists only in this engine; the
   other engines are not changed to match.
2. **Volume is a 0–1 float in XML and in the API** (confirmed). `CSound`,
   `CPlayList`, and `CSoundMgr` volume methods take and return `float`.
   A backend that needs a 0–128 int scale would convert when parsing. Our mixer
   already works in floats, so ours needs no conversion, and `MAX_SOUND_VOLUME`
   and the 0–128 int path go away.
   Final gain stays
   `voice_random_vol × sound_vol × fade × bus_vol × master_vol × bus_enabled`.
3. **Channel handles replace raw indices.** `CMixEngine::playSound()` returns a
   `SoundHandle` (channel index + generation counter). Every per-channel call
   checks the generation, so acting on a reused channel is a harmless no-op.
   This fixes the stale-channel defect and is the basis for `maxVoices`.
4. **Fades run on the audio thread.** The mixer already ramps per buffer; it is
   generalized to `fadeTo(target, ms, endAction)` with end actions none, pause,
   and stop. Audio-thread fades stay smooth when the frame rate drops. Script
   playlist timing (delays, holds, fade-point scheduling) runs on the main thread
   in `CSoundMgr::update()` using `CHighResTimer` elapsed time, as in JavaScript.
5. **Streams decode from memory** (confirmed). Loading a `stream="true"` sound
   reads the whole compressed file into memory, as JavaScript does; it is
   decoded as it plays, so there is no disk access during playback. The audio
   thread never decodes or allocates; it only reads from a preallocated float
   ring buffer per stream. One stream-decoder thread (owned by `CMixEngine`)
   refills the buffers, handles loop restarts by seeking, and resamples to the
   device rate with the same linear interpolation as `NAudioResample`. Codecs
   gain an open/read/seek/close streaming interface over a memory buffer:
   stb_vorbis (`stb_vorbis_open_memory`, `get_samples_float_interleaved`),
   dr_flac (`drflac_open_memory`, `drflac_read_pcm_frames_f32`), minimp3
   (`mp3dec_ex_open_buf`, `mp3dec_ex_read`), and WAV by reading PCM from the
   buffer.
6. **Pitch uses a per-voice playback rate in the mixer.** Rate 1.0 keeps today's
   SSE fast path untouched. Other rates use a 16.16 fixed-point position with
   linear interpolation, following the library's rasterizer rules: no division,
   no allocation, no function calls in the inner loop.
7. **`settings.cfg` holds only static settings** (confirmed): the sound device
   values. Nothing is written back to it. The on/off switches, one for all
   sound and one per type as in JavaScript, live in memory on `CSoundMgr`, all
   on at startup; a separate game save file will restore them later. Per-type
   and master volume are not exposed; the mixer's bus and master volumes stay
   at 1.0.
8. **Strict loading** (confirmed). Each node type has an allowed-attribute list, and loading
   throws `NExcept::CCriticalException` with file, group, and id on any bad
   attribute or value, matching how the rest of the engine reports data errors.

## Phases

### Phase 1 — Loader and core `CSound` changes

**Goal:** the existing data files load as written, and `CSound` no longer
controls the wrong channel.

- Add `SoundHandle` with generation checks to `CMixEngine`; switch `CSound` to it.
- Volume to 0–1 floats across `CSound`, `CPlayList`, `CSoundMgr`, `CMixEngine`.
- Parse `defaultVolume`, `initVolume`, `type`, `stream`, `playOnLoad`, `loop`;
  add `ESoundType` `ambient`; remove `bus` and `<stream>`.
- Add an allowed-attribute check and value validation (throw on bad data).
- Implement `playOnLoad` (fires per sound at the end of loading, after the type
  gate). Until Phase 3, `stream="true"` sounds still decode up front but are
  routed and controlled as streams.
- `play(bool loop = false)` replaces `play(int loopCount)` on `CSound`,
  `CPlayList`, and `CSoundMgr`, matching the XML and JavaScript. The mixer may
  keep its internal loop counter, but the only public values are once and
  loop forever.
- Add `CSoundMgr::update()` (empty for now) and call it once per frame from
  `CGame::Update()` before the state update.
- Load `(music)` in `CStartUpState::Load()` so the title music starts through
  `playOnLoad`.

**Verify:** Debug build; title screen plays `LOOP_Synthetic_Humanity` looping at
0.3 on the music bus; a scratch test plays one sound past the channel pool size
and confirms stopping the original sound leaves the new one playing.

**Review stop.**

### Phase 2 — Settings, type gating, and manager controls

**Goal:** audio setup comes from `settings.cfg`, `CSoundMgr` exposes on/off
switches plus type and stream controls, and audio pauses when the window loses
focus.

- New static `settings.cfg` section, read by `CSettings` getters:

  ```xml
  <sound frequency="44100" sound_channels="2" chunksize="1024">
      <channels music="4" ambient="0" dialog="0" effect="16"/>
  </sound>
  ```

- A channel count of 0 means the game doesn't use that type: nothing is
  allocated for it, and loading a sound of that type throws. Ambient and
  dialog default to 0 because they are rare.

- `CMixEngine::init()` takes the spec and the channel count per type from
  settings, and sizes its channel list once before the audio thread starts.
- Type gate as in JavaScript: when a type (or all sound) is disabled, `play()`
  and `resume()` do nothing. Disabling a type does not stop sounds already
  playing; the caller stops them if needed (the JavaScript menu stops the music
  itself).
- `CSoundMgr` gains `setEnabled`/`isEnabled`, `setTypeEnabled`/`isTypeEnabled`,
  `pauseType`, `resumeType`, `stopType`, `isStreamPlaying`, `isStreamPaused`,
  `stopStream`, `pauseStream`, `resumeStream` (stream calls act on the music
  type). The switches are in memory and all start on. Nothing calls them yet;
  the menus will turn sound types and all sound on and off once they exist.
- Focus loss: add focus-lost and focus-gained events to `system/event.h` and
  push them from the X11, Wayland, and Windows windows. `CGame::HandleEvent()`
  calls `CSoundMgr::pauseAll()` on focus loss and `resumeAll()` on focus gain;
  `resumeAll()` already leaves individually paused sounds paused.

**Verify:** change values in `settings.cfg` and confirm they take effect on
launch; switching a type off blocks new plays and resumes;
switching to another window pauses the title music and switching back resumes
it from the same place, on X11 and Wayland (Windows build compiles).

**Review stop.**

### Phase 3 — Real streaming

**Goal:** `stream="true"` sounds decode as they play.

- Load the compressed file into memory once per sound; streaming interface
  (`IStreamDecoder` in `istreamdecoder.h`) on the OGG, MP3, and FLAC codecs
  over that buffer (open, read F32 frames, rewind). WAV is uncompressed, so it
  does not stream; `stream="true"` on a WAV throws.
- `CMixEngine` stream decoder thread, fixed-size ring buffer per channel
  (allocated the first time a stream plays on that channel, never on the audio
  thread), refill every 10 ms, loop restarts by rewind, on-the-fly resampling.
- Stream channels pause, resume, fade, and stop like loaded ones. Underrun
  plays silence and posts a debug message rather than glitching.
- Shutdown order: stop channels under the mutex, stop and join the decoder
  thread, then close the device (extends the rule in `library/AGENTS.md`).
- Update `library/AGENTS.md` sound section for streaming and the new rules.

**Verify:** memory use for the five music tracks drops from fully decoded PCM to
compressed file size plus ring buffers; long loops restart seamlessly; no underruns while the renderer
is under heavy load; clean shutdown under ASan.

**Review stop.**

### Phase 4 — Voices, random pitch, random volume

**Goal:** `maxVoices`, `pitchRange`, and `volumeRange` behave as in JavaScript.

- `CSound` holds up to `maxVoices` handles. `play()` uses a free voice, else
  steals the oldest; playing with loop, or while a voice is paused or looping,
  stops all voices first. `stop`, `pause`, `resume`, `setVolume`, `isPlaying`
  apply to all voices of the sound.
- Per-voice rate (`2^(cents/1200)`, random in ±`pitchRange`) and random volume
  picked per `play()`, kept on resume.
- Mixer rate-stepping path as in design decision 6.
- Throw on `stream="true"` combined with any of these attributes, checked by
  value as in JavaScript (`maxVoices="1"` on a stream is allowed).
- As in JavaScript, a play while the type is off still stops the voices it
  would replace; it just doesn't start a new one.

**Verify:** a scratch harness renders the mixer offline (a null audio device
that captures buffers) to confirm voice stealing order, that rate 1.0 output is
bit-identical to before, and that pitched output has the expected length; listen
test with the menu sounds.

**Review stop.**

### Phase 5 — Fades, crossfades, and named channels

**Goal:** fades with end actions and the music channel workflow.

- `CSound::fadeTo(volume, ms, endAction)`, `CSoundMgr::fadeTo(group, id, …)`;
  `"default"` resolves to `defaultVolume`. `play()` and `stop()` cancel fades.
- `CSoundMgr::crossfade(from, to, ms, fromEndAction, loop)` taking `CSound *`
  (either may be null).
- Named channels owned by `CSoundMgr`: `playOnChannel`, `getChannelSound`,
  `setChannelSound`, `clearChannelMemory`, plus remember/take memory used by
  Phase 6. `freeGroup` removes the group's sounds from every channel.
- `playOrResume(loop, resetVolume)`, `isLooping`, `play(…, resetVolume)`.

- Add a temporary `CSoundTestState` in `gameTemplate/source/state/` with key
  bindings that drive the Phase 5 and 6 features. It is removed in Phase 7.
  The title screen opens it with the T key; that hook is removed with it.
- `CSoundMgr` calls on a playlist ID act on the sound it played last instead
  of advancing the playlist, matching JavaScript's `getSoundOrPlayList`.
- Differences from JavaScript, from running fades on the audio thread: a
  paused voice holds its fade until resumed (a paused voice given a new fade
  takes its result at once), a fade on a sound with no voice playing sets the
  volume at once, and `setVolume()` cancels a running fade. `"default"` as a
  volume is parsed with the playlist XML in Phase 6.

**Verify:** the sound test state switches music tracks on the `"music"` channel with a 500 ms crossfade and pauses one
track via fade-to-pause, then resumes it from the same position.

**Review stop.**

### Phase 6 — Script playlists and group helpers

**Goal:** `together` and `inOrder` playlists, as used by `boss_battle_start` /
`boss_battle_end`.

- `CPlayList` gains the script types and the `<sound>` (plain, in, restore, out
  forms), `<fade>`, and `<stop>` steps with every attribute in the inventory,
  including nested fade points and their "held" rules.
- `CSoundMgr::update()` advances running scripts first, then their fade points.
  Script `pause`/`resume` freeze the script clock.
- Cross-group references: a playlist can name `group="(music)"`; the referenced
  group must already be loaded, and `freeGroup` on it throws while referenced.
- `stopGroup`, `pauseLoopingSounds(group)`, `resumeLoopingSounds(group)`.
- Port the invaders boss swap into `gameTemplate/data/sound/` as a sample
  playlist to exercise every step type.

- Implementation notes:
  - Script steps hold `CSound *` into the group maps, found with
    `CSoundMgr::findSound()`. Random and sequential playlists still copy their
    sounds, and also take a `group` attribute.
  - `CSoundMgr::update()` advances every running script with the frame's
    elapsed time; the game calls it once per frame.
  - `freeGroup` throws while another group's playlist uses the group, and
    stops the group's own scripts before freeing.
  - On a script ID, `play`, `pause`, `resume`, `stop`, `isPlaying`, and
    `isPaused` act on the script; `setVolume`, `getVolume`, and `fadeTo`
    throw.
  - A script runs until every step started and it holds no sound. As in
    JavaScript, a sound it brought in on a channel stays held while it is the
    channel's sound, so `boss_battle_start` runs until `boss_battle_end`
    takes the boss track off the channel, and `boss_battle_end` keeps holding
    the restored track. Stopping, pausing, or `pauseLoopingSounds` on that
    group then also acts on the held track.
  - Fades run on the audio thread, so a sound paused by a frozen script holds
    its fade. This replaces JavaScript's `fadeHold` and `loopPaused`; the
    restore form's `fading=false` maps to `CSound::cancelFade()`.
- Sample data: `gameTemplate/data/sound/enemySound.lst` in group `(level_1)`
  holds the invaders `boss_alarm`, `boss_battle_start`, and
  `boss_battle_end`, plus an `inOrder` sample `script_test` that uses the menu
  sounds with delay, hold, loop, `<fade>`, and `<stop>` steps.

**Verify:** in the sound test state, the boss start/end sample reproduces the JavaScript timing (alarm
stops at about 7 s, previous track resumes where it paused and fades back in);
freeing a referenced group throws; pause/resume during a script keeps timing.

**Review stop.**

### Phase 7 — Integration, cleanup, documentation

- Remove `CSoundTestState` and its hookup.
- Valgrind/ASan run of load, play, stream, free, and shutdown.
- Linux and Windows builds (WASAPI path compiles and streams).
- Mark `sound_plan.md` as superseded where it now disagrees (for example the
  0–128 volume and `bus` attribute) or fold it into this plan.
- Update `library/AGENTS.md` and `gameTemplate/AGENTS.md` sound sections.
- Leave a short note for the AngelScript plan listing the final API to bind.
- Results:
  - The sound test state, its `EGS_SOUND_TEST` state, and the title screen's
    T key are gone. `(level_1)` stays as sample data that nothing loads.
  - Valgrind isn't installed, so the check used ASan, UBSan, and
    LeakSanitizer: the game itself (startup, title music streaming, window
    close), and a harness on the real device that runs init, load, stream
    crossfades, voices, scripts, free while playing, reload, and shutdown
    twice. No reports from sound code; the only leaks are inside PipeWire's
    ALSA plugin under `snd_pcm_open`.
  - Linux builds. Howard built and ran Phase 5 on Windows and heard the
    sounds through WASAPI. Phases 6 and 7 add only portable code (playlists,
    the manager, and docs) and are not yet built on Windows.
  - The AngelScript note is the "Sound API to bind" section in
    `gameTemplate/angelscript_plan.md`.

**Review stop.**

## Open Questions

None. Howard's answers, all reflected above:

- `type` replaces `bus` (more readable).
- Volumes are 0–1 floats.
- `play()` takes `bool loop`.
- Bad XML throws.
- `ambient` stays, for this engine only.
- `settings.cfg` holds only static settings. The on/off switches are in memory,
  all on at startup; a separate game save file will handle them. Per-type
  volume is not needed.
- The channel count per type comes from `settings.cfg` (defaults: music 4,
  ambient 0, dialog 0, effect 16). A type with 0 channels is unused, and
  loading a sound of it throws.
- Streams decode from memory.
- Audio pauses on focus loss.
- Phases 5 and 6 use a separate sound test state, removed in Phase 7.
- The other engines are not edited.
