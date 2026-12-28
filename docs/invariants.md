# Starfall invariants and review bar

Status: normative

Enforce rules with types, `blood lint` ([`blood-lint.json`](../blood-lint.json)),
tests, C ABI assertions and offscreen captures first; keep prose here to locate
canonical owners or guide review judgment.

## Where each rule lives

Edit each rule in its single owner; never duplicate.

| Topic | Owner |
| --- | --- |
| Agent route, pinned compiler, workflow, finish gate | [`AGENTS.md`](../AGENTS.md) |
| Blood syntax, ownership, idioms, traps, `std` signatures | Installed `blood` skill & `./blood guide <topic>` |
| Starfall invariants, canonical owners, review checklist | This page |
| Subsystem architecture and frame flow | [`architecture.md`](architecture.md) |
| Why major architecture and product choices exist | [`decisions/README.md`](decisions/README.md) |
| Test commands, benchmark env vars, offscreen captures | [`testing.md`](testing.md) |
| Build prerequisites and Linux packaging | [`development.md`](development.md) |

## Core invariants

- **Extend the owner; keep one canonical path.** Keep rules in `src/game/`,
  rendering in `src/render/` or `gpu/`, terminal views in `src/terminal/` and
  audio in `src/audio/`. Never mirror collision math, boss geometry, input
  resolution or packet codecs across layers; delete superseded wrappers.
- **Deterministic 60 Hz integer simulation.** Steps use 120 integer units/cell
  (`cell_of` for negative coords). Gameplay draws use `World.roll` (`rng`);
  cosmetic particles and stars use `fx` so visuals never alter replays.
- **Record inputs before applying them.** Record gameplay actions in `Recorder`,
  round-trip in `Replay` (`replay.blood`) and apply in `Playback.advance`. Bump
  `VERSION` and fixtures when rules change. Keep `Profile` backward-readable,
  clamped by `bounded()`, merged under a sibling `.lock` (`with_lock`) and
  saved via `write_atomic` without overwriting unreadable files.
- **Borrow-safe simulation loops (Blood 0.0.19).**
  - Never shrink a `Vec` (e.g. `charge_overdrive` -> `foe_shots.retain`) inside
    an indexed loop over that `Vec`; accumulate state and shrink after.
  - Never mutate another `World` field inside `for elem in mut w.vec`; flag
    follow-up work for a second pass (or copy small `Copy` state like `w.fx`
    out and write back).
  - Avoid `Vec.remove(0)` in infallible paths (`remove` fails `std.NotFound`);
    shift in place or cap queues explicitly.
- **Combat, control and display fairness.**
  - Track held steering per physical source (`SRC_LETTER`, `SRC_ARROW`,
    `SRC_PAD_DPAD`, `SRC_PAD_STICK`) in `gpu/window.c`; route `P`/`Esc` through
    `Game.pause()` and never latch steering while `.Paused`.
  - Keep `FoeKind.solid_at` and `BOSS_MASKS` bit-exact with ASCII sprites in
    `sprites.blood`, and register every `FoeKind`/`Pattern` in `FOES`,
    `PATTERNS` and `Foe.x_after`.
  - Reserve `armors_broken` for bosses (non-boss shields such as `Bulwark` use
    `shatter_bulwark`). Keep notices `<= 23` chars, `.Squadron` `>= 300` steps,
    boss parts `hp > 18`, and faction pools covering `.Dive`, `.Belt`, `.Wall`.
  - Keep boss curtains fair: delay vertical swoops past `boss_alarm == 0`,
    return to `y = 0` for curtain telegraphs/fires, hold `design == 0` fans one
    charge before curtains, keep escort fire out of active safe lanes, and keep
    `boss_phase == 0` on base cadence.
  - Keep bullets and arenas honest: swept core hits (`shot_hits_core`), muzzle
    birth-tick safety, immediate spent-shot retirement, immediate post-damage
    victory settlement, and frozen logical run dimensions.
  - Align terminal/window cues clear of HUD rows and live hazards, keep HUD text
    7-bit ASCII, match bay hits to drawn card rects, and honor `reduced_motion`.
- **GPU, C ABI and shader lockstep.**
  - Update Blood `@repr(C)` structs (`video.blood`), C layouts and
    `static_assert`s (`gpu/engine.h`), `sf_test_abi` (`gpu/window.c`,
    `tests/video_tests.blood`), mesh IDs (`geometry()`, `MODELS`, `mesh.frag`)
    and embedded GLSL together.
  - Visually inspect offscreen PNG captures after HUD, mesh or shader edits;
    unit tests miss label overlap, occluded 3D pickups and inverted lighting.
- **Nonblocking, zero-allocation audio.**
  - Keep `Player.pump` nonblocking over `SOCK_SEQPACKET` and `encode_tick` /
    `decode_tick` in sync within 64 bytes (`7 + N * 2 <= 64`).
  - Preallocate synth voices in `SfxSynth`/`Mixer`; keep all cues and tracks
    passing `@budget(max_heap_allocs: 0)`, 256/800-frame invariance,
    `audio.analyze_qa` and `audio.analyze_critic`.
- **Toolchain, lint and doc discipline.**
  - Pin Blood **0.0.19**; never run concurrent `./blood` commands against one
    `.blood/` store; copy (never symlink) `.blood/pkgs` into worktrees; keep
    `package.lock` unchanged and build artifacts untracked.
  - Use explicit `catch { E => ... }`, `pub`/`priv`, `.len()`, no needless
    `.clone()`. Query symbols via `./blood map`/`show` (no counts or `file:line`
    in Markdown; `AGENTS.md`/`invariants.md` `<= 8 KiB`, `README.md` `<= 2 KiB`).

## Canonical owners

Check before adding a helper; query signatures via `./blood map --sig` /
`./blood show --docs`.

| Concern | Owner | Entry points |
| --- | --- | --- |
| Entry, CLI, terminal loop | `src/main.blood` | `main`, `play`, `GAME_VERSION` |
| Phase state, input, pause, demo | `src/game/game.blood` | `Game.on_event`, `Game.pause`, `Game.tick` |
| 60 Hz sim, hits, graze, overdrive | `src/game/world.blood` | `World.advance`, `World.hit_ship`, `World.repel_bulwarks`, `World.drift` |
| Campaign, waves, boss specials | `src/game/levels.blood` | `level_script`, `World.lay_out`, `boss_fire`, `step_special`, `unleash` |
| Sprites, hitboxes, boss bitmasks | `src/game/sprites.blood` | `FoeKind.size`, `FoeKind.solid_at`, `BOSS_MASKS`, `ship_solid` |
| Replays and autopilot | `src/game/replay.blood` | `Recorder`, `Replay.encode`, `Replay.decode`, `Playback.advance` |
| Persistent profile and medals | `src/game/profile.blood` | `Profile.encode`, `Profile.decode`, `read_profile`, `Game.load`, `Game.save` |
| Flight springs and 3D stance | `src/render/stance.blood` | `Flying.step`, `Flying.stance`, `Stance.at` |
| 3D meshes and primitives | `src/render/models.blood`, `shapes.blood` | `Models.build`, `Model.hull`, `Model.spun` |
| Window loop, frame pack, GPU FFI | `src/render/video.blood` | `fly`, `Game.native`, `Flight.render`, `geometry`, `Video` |
| C ABI, SDL window, GL, HUD | `gpu/{engine.h,window.c,video.c,hud.c}` | `sf_open`, `sf_poll`, `sf_frame`, `sf_hangar_slot`, `sf_test_abi`, `sf_test_steer` |
| Embedded GLSL shaders | `gpu/shaders/` | `sky.frag`, `mesh.frag`, `blur.comp`, `cells.comp`, `finish.frag` |
| Terminal stage & rendered ASCII | `src/terminal/{view,scene,canvas,glyphs,sky}.blood` | `Stage.draw`, `Stage.blit`, `Glyphs.ensure_built` |
| Cues, wire codec, mixer process | `src/audio/{sound,sound_player}.blood`, `gpu/audio.c` | `CUES`, `Player.open`, `Player.pump`, `encode_tick`, `sf_audio_*` |
| Soundtrack and zero-alloc synths | `src/audio/{music,synth_audio}.blood` | `Music`, `Mixer.render`, `SfxSynth` |

## Change review checklist

Judge design and contracts first; leave mechanical checks to `./blood check`,
`./blood test --release`, C23 `-Werror`, `./blood lint src/ tests/` and
offscreen captures.

1. **Canonical owner?** Extends the owner above without duplicating logic or
   leaving dead `pub` wrappers behind?
2. **Determinism & replays?** Separate `rng`/`fx` streams, inputs recorded
   before application, replay/profile tests updated?
3. **Controls & fairness?** Overlapping keys, focus loss, pause (`P`/`Esc`),
   boss curtains and `reduced_motion` fair across both displays?
4. **C/Blood/GLSL lockstep?** `@repr(C)` structs, `engine.h` `static_assert`s,
   `sf_test_abi`, mesh IDs and shaders synced, and PNG captures inspected?
5. **Audio budget?** Wire size `<= 64` B, zero heap allocs, 256/800 invariance
   and QA/Critic checks green under `SDL_AUDIO_DRIVER=dummy`?
6. **Fresh docs & clean tree?** No hardcoded counts or `file:line` refs, sizes
   within budget, `package.lock` untouched and build artifacts untracked?
