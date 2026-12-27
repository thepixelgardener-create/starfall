# How Starfall runs

Starfall has one deterministic 60 Hz simulation and two display loops. Trace a
bug by following one input from the host to `Game`, then comparing `World`
against what each display draws. For engineering rules and canonical module
owners, see [`invariants.md`](invariants.md). Query live signatures with
`./blood map --sig` and `./blood show --docs`.

```text
SDL3 events → Game.native ─┐
                           ├→ Game.on_event → Game.tick → World.advance → World.direct
terminal events ───────────┘       │              │             │
                                   └── Recorder ──┘             └→ positional cues

Game + World → Flight.render → Video.frame → OpenGL 4.5 window (procedural 3D + shaders)
             → Stage.draw    → Stage.blit  → terminal grid (rendered or classic ASCII)
             → Player.pump   → mixer child → SDL3 audio stream (pw-cat fallback)
```

## Input and time

[`main.blood`](../src/main.blood) provides host services, parses launch flags
and starts the host. With no flags it tries the fullscreen window first and
falls back to the terminal when both stdin and stdout are TTYs.

- **Window.** `fly` in [`video.blood`](../src/render/video.blood) polls SDL
  through `Video`. [`window.c`](../gpu/window.c) tracks independent physical
  source bitmasks per direction (`WASD`, arrows, gamepad D-pad, radial-hysteresis
  analog stick) so releasing one source or disconnecting a pad never cancels
  another held control. `Game.native` handles focus loss and pointer input,
  routing keys into `Game.on_event`. A fixed-step accumulator drives
  `Flight.tick` at 60 Hz and feeds leftover fraction into visual interpolation.
- **Terminal.** `play` in [`main.blood`](../src/main.blood) polls the TUI host
  until the next tick. When a terminal cannot report key releases, steering
  expires after a short glide. Both loops cap catch-up after a stall.

`Game.tick` in [`game.blood`](../src/game/game.blood) advances the menu clock
even while paused. `P` and `Esc` route through `Game.pause()`, clearing held
steering and ignoring steering latches while `.Paused`. The hangar overlays play
and freezes the world during its input lock. Title demo mode runs an `autopilot`
session across the faction fronts. After game over, shots already in flight can
still score.

## One simulation step

`World.advance` in [`world.blood`](../src/game/world.blood) owns step ordering:
age effects and timers (`boss_expose`, `overdrive_left`, `combo_left`), move and
fire the ship (applying `repel_bulwarks` against active `Bulwark` barriers),
then advance player shots. Hits are checked both before and after foes move so
fast enemies cannot tunnel past shots. Enemy shots move next (including
accelerating guided rocket missiles and Space SI bullet-time holds), followed
during play by pickups, ship hits/wingtip grazes and sector direction.

- Coordinates use 120 integer units per cell; use `cell_of` for positions above
  or left of the playfield.
- Sprite silhouettes in [`sprites.blood`](../src/game/sprites.blood) drive
  collision in both displays across `FoeKind` and `BOSS_MASKS`.
- `World.roll` consumes gameplay randomness (`rng`); cosmetic effects use `fx`.
- **Graze -> Slipstream Overdrive.** Outer wing columns (`x + 1`, `x + 3`) graze
  shots provisionally. A clean pass beyond the tail retires the shot, sustains
  `combo_left` and charges `overdrive`. All payouts settle before ignition can
  remove nearby shots. The [opening drill](decisions/0007-flight-feedback.md)
  uses the same path for the cyan training pairs. At full charge, Slipstream Overdrive Break cancels nearby fire,
  accelerates reload, doubles boss/part damage and multiplier ceiling, and
  triggers the active faction's Resonance. See
  [ADR 0006](decisions/0006-campaign-overdrive-direction.md).

### Campaign, waves and bosses

[`levels.blood`](../src/game/levels.blood) organizes the 100-level campaign into
four 25-level faction Acts (`The Machines`, `The Space Aliens`, `The Tau`,
`The Space SI`) across 20 named zones and 20 named bosses. `World.lay_out`
builds each level from `level_script(level)` using faction wave pools
(including `Blockade` shield-wall and `Gunships` rocket-wing waves), with every
fifth level calling a three-phase dreadnought and Act Finales culminating in
*The Architect*.

Boss attack choreography (`boss_fire`, `step_special`, `unleash`, beam lock-on
sightlines) and hardpoint placement live in
[`levels.blood`](../src/game/levels.blood). Hardpoint damage, bullet-clearing
part shatters, armor, `boss_expose` (`2x` hull damage punish windows), Bulwark
repulsion and victory countdown live in [`world.blood`](../src/game/world.blood).
Each named boss pairs one of six hulls with a distinct barrage. The hull owns
regular volleys and lock geometry. The barrage schedules the special attack.
After a boss celebration, `World.next_sector` prepares the hangar
(`upgrade_pending`). At a loop boundary, `Game.summary` holds the world still
before the upgrade choice. Displayed level numbers wrap while simulation
levels continue to increase.

## Replays and profiles

[`replay.blood`](../src/game/replay.blood) records runs in memory (`SFR5`,
carrying optional difficulty and starting-Act tags). `Recorder` records steering
changes, bombs, resizes and upgrades before they mutate `World`, and
`Playback.advance` replays events in step order. See
[ADR 0002](decisions/0002-fixed-step-replays.md).

[`profile.blood`](../src/game/profile.blood) persists bounded settings
(including `reduced_motion`), medals and records by starting Act and difficulty.
The victory summary banks milestones. `Game.finish_run` uses
`counted` to record each run once, including mid-run quits. `Game.save` syncs
display settings and writes atomically to `$XDG_STATE_HOME/starfall/profile.txt`
(or `~/.local/state/starfall/profile.txt`). Benchmark mode skips profile I/O.

## Drawing a frame

**Window.** `geometry` uploads procedural 3D meshes from
[`models.blood`](../src/render/models.blood) (fleet hulls, faction dreadnoughts,
`Bulwark`, `Gunship`, and distinct Gun/Shield/Bomb power-up capsules) and glyph
strokes once. `Flight.render` packs `VideoFrame`, instances, particles and
markers (safe corridors and boss beam sightlines) for `sf_frame` in
[`video.c`](../gpu/video.c). Shaders are embedded at build time via C23 `#embed`:

- [`sky.frag`](../gpu/shaders/sky.frag) renders 3D spherical lit planets
  (ringed gas giant with eclipse shadows, volcanic forge world, glacial ice
  world, Dyson megastructure, canyon surface, lensed black hole) in a
  multi-layer depth parallax stack.
- [`mesh.frag`](../gpu/shaders/mesh.frag) shades faceted 3D hulls with faction
  rim lighting and full-spectrum RGB dynamic point lights (`GpuLamp` SSBO).
- [`blur.comp`](../gpu/shaders/blur.comp),
  [`cells.comp`](../gpu/shaders/cells.comp) and
  [`finish.frag`](../gpu/shaders/finish.frag) run HDR bloom, ASCII cell shading,
  reduced-motion damping and post-fx.
- [`hud.c`](../gpu/hud.c) draws the header, Overdrive/Graze card, right-wing
  Boss Parts panel, Core Exposed banner, open power-up reticles, beam sightlines
  and non-stalling `GL_TIME_ELAPSED` GPU telemetry (`F3`).

Every `@repr(C)` record boundary (`FrameData`, `Instance`, `Particle`, `Marker`,
`Input`) is checked by compile-time `static_assert`s in
[`engine.h`](../gpu/engine.h) and field-order round trips in `sf_test_abi`
([`video_tests.blood`](../tests/video_tests.blood)). See
[ADR 0003](decisions/0003-opengl-host.md).

**Terminal.** `Stage.draw` in [`view.blood`](../src/terminal/view.blood) fits
the arena to the terminal grid and mirrors window combat cues (chain,
Overdrive/Graze, boss armor, exposed core, boss warning, beam sightlines, steady
curtain brackets). Classic mode draws ASCII directly; rendered mode rasterizes
[`scene.blood`](../src/terminal/scene.blood) onto a `Canvas` sharing
[`models.blood`](../src/render/models.blood) and
[`stance.blood`](../src/render/stance.blood).

## Audio

`World.cue` in [`sound.blood`](../src/audio/sound.blood) records stereo pan for
each gameplay event (`CUES`). `Player.pump` in
[`sound_player.blood`](../src/audio/sound_player.blood) sends music state and
cues over a nonblocking `SOCK_SEQPACKET` socket within its 64-byte receive
buffer. Inside the forked mixer child, `run_mixer` opens an SDL3 audio stream
via [`gpu/audio.c`](../gpu/audio.c) (falling back to `pw-cat` if unavailable or
when `STARFALL_AUDIO=pw-cat` is set). See
[ADR 0004](decisions/0004-audio-process.md) and
[ADR 0005](decisions/0005-sdl3-audio-stream.md).

[`music.blood`](../src/audio/music.blood) sequences the title, contrasted sector
routes and Boss Phase 1–3 themes at 125 BPM.
[`synth_audio.blood`](../src/audio/synth_audio.blood) combines sculpted voices
with preallocated zero-allocation `pkg/audio` instruments (`ModalVoice`,
`BraamHorn`, `TensionRiser`, `FmVoice`), verified for zero heap allocations,
block-size invariance and automated QA/Critic thresholds in
[`sound_tests.blood`](../tests/sound_tests.blood).
