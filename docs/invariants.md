# Starfall invariants and review bar

Status: normative

Enforce rules with types, `blood lint` ([`blood-lint.json`](../blood-lint.json)),
tests, C ABI asserts and captures first; keep prose here to locate owners and
guide review.

## Where each rule lives

Edit each rule in its single owner; never duplicate.

| Topic | Owner |
| --- | --- |
| Agent route, compiler, workflow, finish gate | [`AGENTS.md`](../AGENTS.md) |
| Blood syntax, ownership, traps, `std` | Installed `blood` skill & `./blood guide` |
| Invariants, canonical owners, review bar | This page |
| Subsystem architecture and frame flow | [`architecture.md`](architecture.md) |
| Design and product decisions | [`decisions/README.md`](decisions/README.md) |
| Tests, benchmarks, offscreen captures | [`testing.md`](testing.md) |
| Build prerequisites and packaging | [`development.md`](development.md) |

## Core invariants

- **One canonical owner.** Keep rules in `src/game/`, rendering in `src/render/`
  or `gpu/`, terminal in `src/terminal/` and audio in `src/audio/`. Never mirror
  collision, boss geometry, input resolution or codecs; delete dead wrappers.
- **Deterministic 60 Hz integer sim.** Use 120 units/cell (`cell_of` for
  negatives). Gameplay uses `World.roll` (`rng`); visuals use `fx` so FX never
  alter replays.
- **Record before applying; isolate unranked runs.** Record actions in
  `Recorder`, round-trip in `Replay` (`replay.blood`), bound decoding
  (`MAX_REPLAY_BYTES`, event/arena/step caps) and validate dock state in
  `Playback.advance`. Bump `VERSION` and fixtures on rule changes. Persist
  `Profile` and `last.sfr` under `.lock` (`with_lock` + `write_atomic`), keeping
  `Profile` backward-readable, clamped by `bounded()`, and preserving unreadable
  files. Non-`Ranked` `RunMode` (`SeededRetry`, `BossPractice`) must never
  mutate profile records, medals, bests or `last.sfr`.
- **Borrow-safe loops (Blood 0.0.28).**
  - Never shrink a `Vec` (e.g. `charge_overdrive` -> `foe_shots.retain`) inside
    an indexed loop over it; accumulate and shrink after.
  - Never mutate another `World` field inside `for elem in mut w.vec`; defer
    to a second pass (or copy small `Copy` state like `w.fx` out and back).
  - Avoid `Vec.remove(0)` in infallible paths (`remove` fails `NotFound`);
    shift in place or cap queues explicitly.
- **Combat, control and display fairness.**
  - Track held steering per physical source (`SRC_LETTER`, `SRC_ARROW`,
    `SRC_PAD_DPAD`, `SRC_PAD_STICK`) in `gpu/window.c`; route `P`/`Esc`/active
    pad disconnect through `Game.pause()`, never latch steering in `.Paused`,
    and require neutral RT release after focus loss.
  - Keep `FoeKind.solid_at` and `BOSS_MASKS` bit-exact with `sprites.blood`;
    register every `FoeKind`/`Pattern` in `FOES`, `PATTERNS` and `Foe.x_after`.
  - Reserve `armors_broken` for bosses (`Bulwark` uses `shatter_bulwark`). Keep
    notices `<= 23` chars, `.Squadron` `>= 300` steps, boss parts `hp > 18`,
    and faction pools covering `.Dive`, `.Belt`, `.Wall`.
  - Fair boss curtains: delay vertical swoops past `boss_alarm == 0`, return to
    `y = 0` for telegraphs/fires, hold `design == 0` fans one charge before
    curtains, keep escort fire out of safe lanes, keep `boss_phase == 0` on
    base cadence.
  - Honest hits/arenas: swept core hits (`shot_hits_core`), muzzle birth-tick
    safety, immediate spent-shot retirement, off-screen bomb target filtering,
    immediate post-damage victory settlement, frozen run sizes.
  - Keep cues clear of HUD rows and hazards, HUD text 7-bit ASCII, hit tests
    matched to drawn rects, smoothing flushed on `world_epoch`, and
    `reduced_motion` honored.
- **GPU, C ABI and shader lockstep.**
  - Sync Blood `@repr(C)` structs (`video.blood`), C layouts/`static_assert`s
    (`gpu/engine.h`), `sf_test_abi` (`gpu/window.c`, `tests/video_tests.blood`),
    mesh IDs (`geometry()`, `MODELS`, `mesh.frag`) and embedded GLSL together.
  - Inspect offscreen PNG captures after HUD, mesh or shader edits.
- **Nonblocking, zero-allocation audio.**
  - Keep `Player.pump` nonblocking over `SOCK_SEQPACKET` and `encode_tick` /
    `decode_tick` in sync within 64 B (`7 + N * 2 <= 64`).
  - Preallocate synth voices in `SfxSynth`/`Mixer`; keep cues and tracks passing
    `@budget(max_heap_allocs: 0)`, 256/800 invariance, `audio.analyze_qa` and
    `audio.analyze_critic`.
- **Toolchain, lint and doc discipline.**
  - Pin Blood **0.0.28**; never run concurrent `./blood` commands against one
    workspace cache slot; keep `package.lock` stable outside deliberate
    dependency/toolchain updates and keep build artifacts untracked.
  - Use explicit `catch { E => ... }`, `pub`/`priv`, `.len()`, no needless
    `.clone()`. Query symbols via `./blood map`/`show` (no counts or `file:line`
    in Markdown; `AGENTS.md`/`invariants.md` `<= 8 KiB`, `README.md` `<= 2 KiB`).

## Canonical owners

Query live signatures via `./blood map --sig` / `./blood show --docs`.

| Concern | Owner | Entry points |
| --- | --- | --- |
| Entry, CLI, terminal loop | `src/main.blood` | `main`, `play`, `GAME_VERSION` |
| Phase, `RunMode`, pause, demo | `src/game/game.blood` | `Game.on_event`, `Game.pause`, `Game.tick`, `BossSnapshot` |
| 60 Hz sim, hits, graze, overdrive | `src/game/world.blood` | `World.advance`, `World.hit_ship`, `World.repel_bulwarks`, `World.drift` |
| Campaign, waves, boss specials | `src/game/levels.blood` | `level_script`, `World.lay_out`, `boss_fire`, `step_special`, `unleash` |
| Sprites, hitboxes, boss bitmasks | `src/game/sprites.blood` | `FoeKind.size`, `FoeKind.solid_at`, `BOSS_MASKS`, `ship_solid` |
| Replays, Theater & autopilot | `src/game/replay.blood` | `Recorder`, `Replay.decode`, `Playback.advance`, `ReplayDeck` |
| Profile and medals | `src/game/profile.blood` | `Profile.encode`, `Profile.decode`, `read_profile`, `Game.load`, `Game.save` |
| Flight springs and 3D stance | `src/render/stance.blood` | `Flying.step`, `Flying.stance`, `Stance.at` |
| 3D meshes and primitives | `src/render/models.blood`, `shapes.blood` | `Models.build`, `Model.hull`, `Model.spun` |
| Window loop, frame pack, GPU FFI | `src/render/video.blood` | `fly`, `Game.native`, `Flight.render`, `geometry`, `Video` |
| C ABI, SDL window, GL, HUD | `gpu/{engine.h,window.c,video.c,hud.c}` | `sf_open`, `sf_poll`, `sf_frame`, `sf_*_slot`, `sf_test_abi` |
| Embedded GLSL shaders | `gpu/shaders/` | `sky.frag`, `mesh.frag`, `blur.comp`, `cells.comp`, `finish.frag` |
| Terminal stage & ASCII | `src/terminal/{view,scene,canvas,glyphs,sky}.blood` | `Stage.draw`, `Stage.blit`, `Glyphs.ensure_built` |
| Cues, wire codec, mixer | `src/audio/{sound,sound_player}.blood`, `gpu/audio.c` | `CUES`, `Player.open`, `Player.pump`, `encode_tick`, `sf_audio_*` |
| Soundtrack & zero-alloc synths | `src/audio/{music,synth_audio}.blood` | `Music`, `Mixer.render`, `SfxSynth` |

## Change review checklist

Judge design and contracts first; leave mechanical checks to `check`, `test`,
C23 `-Werror`, `lint` and offscreen captures.

1. **Canonical owner?** Extends the owner above with no duplicated logic or dead
   `pub` wrappers?
2. **Determinism & replays?** Separate `rng`/`fx`, inputs recorded before apply,
   `RunMode` isolation and replay/profile tests updated?
3. **Controls & fairness?** Overlapping keys, focus loss, pause (`P`/`Esc`),
   boss curtains and `reduced_motion` fair across both displays?
4. **C/Blood/GLSL lockstep?** `@repr(C)` structs, `engine.h` `static_assert`s,
   `sf_test_abi`, mesh IDs and shaders synced, PNG captures inspected?
5. **Audio budget?** Wire `<= 64` B, zero allocs, 256/800 invariance and
   QA/Critic green under `SDL_AUDIO_DRIVER=dummy`?
6. **Fresh docs & clean tree?** No counts or `file:line` refs, sizes in budget,
   `package.lock` untouched and build artifacts untracked?
