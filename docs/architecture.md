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
  analog stick) so releasing one source never cancels another held control;
  `pad_select` transfers active-pad ownership cleanly, disconnecting the active
  pad in flight pauses via `pad_release`, and per-pad `pad_rt_suppressed`
  requires a neutral right-trigger release after focus loss. `Game.native`
  handles focus loss, hit-tested pointer actions (`sf_title_slot`,
  `sf_hangar_slot`, `sf_over_slot`, `sf_replay_slot`, `sf_catalog_slot`), and
  separates bare clicks (`key = -3`) from pointer motion (`key = -2`) so
  bomb clicks never hijack keyboard steering, routing keys into
  `Game.on_event`. A fixed-step accumulator drives `Flight.tick` at 60 Hz and
  feeds leftover fraction into visual interpolation.
- **Terminal.** `play` in [`main.blood`](../src/main.blood) polls the TUI host
  until the next tick. When a terminal reports key releases, brief directional
  taps buffer in `Taps` so they apply on the next simulation step and clear on
  pause or focus loss; terminals without release events glide briefly. Both
  loops cap catch-up after a stall and coalesce simultaneous bomb bindings on
  the same step.

`Game.tick` in [`game.blood`](../src/game/game.blood) advances the menu clock
even while paused and drives `.Replay` playback via `ReplayDeck.step_frame`.
`P` and `Esc` route through `Game.pause()`, clearing held steering and pending
taps while ignoring latches in `.Paused` (and pausing an active `.Replay` deck
on focus loss). Active runs freeze their logical arena dimensions at launch so
view switches or window resizes never shift gameplay geometry (pausing
automatically if a terminal can no longer fit the field). A monotonic
`world_epoch` counter increments on every launch, retry, Boss Practice start,
replay open, or seek so both displays flush stale ship smoothing, trails,
damage flashes, hitstop, and gamepad rumble (`sf_reset_rumble`). The hangar
overlays play, freezes the world during its input lock, and hit-tests clicks
against the drawn card rectangles in both displays. Title demo mode runs an
`autopilot` session across the faction fronts. After game over, shots already
in flight can still score; `Game.over_ready()` gates Game Over actions until
in-flight shots and sparks settle.

## One simulation step

`World.advance` in [`world.blood`](../src/game/world.blood) owns step ordering:
age effects and timers (`boss_expose`, `overdrive_left`, `combo_left`), move and
fire the ship (resetting `run_x`/`run_y` on directional reversals via
`last_steer_x`/`last_steer_y`, applying `repel_bulwarks` with sideways fallback
when a `Bulwark` barrier would pin the ship at the bottom edge, and pacing
shots with a monotonic `fire_cd` countdown so reload shifts stay smooth), then
advance player shots. Hits are checked both before and after foes move so fast
enemies cannot tunnel past shots. Enemy shots move next (including accelerating
guided rocket missiles and Space SI bullet-time holds), followed during play by
pickups, ship hits/wingtip grazes and sector direction.

- Coordinates use 120 integer units per cell; use `cell_of` for positions above
  or left of the playfield.
- Sprite silhouettes in [`sprites.blood`](../src/game/sprites.blood) drive
  collision in both displays across `FoeKind` and `BOSS_MASKS`. Ship-vs-shot
  hits use exact integer swept-time core checks (`shot_hits_core`) across actual
  step displacement so fast dodges cannot skip bullets, muzzle spawns suppress
  birth-tick core hits, spent shots retire immediately before the next bomb
  request, and fatal impacts record the offending `Hazard` for the defeat
  debrief.
- `World.roll` consumes gameplay randomness (`rng`); cosmetic effects use `fx`.
- **Graze -> Slipstream Overdrive.** Outer wing columns (`x + 1`, `x + 3`) graze
  shots provisionally; a core crossing wins over a provisional wing pass. A clean
  pass beyond the tail retires the shot, sustains `combo_left` and charges
  `overdrive`. All payouts settle before ignition can remove nearby shots. The
  [opening drill](decisions/0007-flight-feedback.md) uses the same path for the
  cyan training pairs. At full charge, Slipstream Overdrive Break cancels nearby
  fire, accelerates reload, doubles boss/part damage and multiplier ceiling, and
  triggers the active faction's Resonance. See
  [ADR 0006](decisions/0006-campaign-overdrive-direction.md).

### Campaign, waves and bosses

[`levels.blood`](../src/game/levels.blood) organizes the 100-level campaign into
four 25-level faction Acts (`The Machines`, `The Space Aliens`, `The Tau`,
`The Space SI`) across 20 named zones and 20 named bosses. `World.lay_out`
builds non-repeating wave scripts from `level_script(level)` across 12-pattern
faction pools (including `Crossfire`, `Gauntlet`, `Ambush`, `Vortex`, `Convoy`,
`Blockade` and `Gunships`) plus rotating `SectorEvent` twists (`BountyHunt`,
`MeteorStorm`, `IonSurge`, `Siege`, `SwarmRush`), with every fifth level calling
a three-phase dreadnought and Act Finales culminating in *The Architect*.

`World.herald` queues the arrival tick and edge in `Pending`. A squadron shares
one warning, then its fighters follow the first ship at fixed intervals.
`World.arrive` starts the approach, and `entry_x_after` supplies the horizontal
position to both the simulation and demo pilot. See
[ADR 0009](decisions/0009-flank-warnings.md).

Boss attack choreography (`boss_fire`, `step_special`, `unleash`, beam lock-on
sightlines), pending-drop-aware pickup selection (`World.needed`, counting live
uncollected Shield/Nova drops in flight alongside `drop_cycle`), and hardpoint
placement live in [`levels.blood`](../src/game/levels.blood), with
`emit_foe_shot` keeping escort fire out of active boss safe-lane corridors and
`watch_boss` carrying any active `boss_expose` punish window across phase
transitions. Hardpoint damage, bullet-clearing part shatters, armor,
`boss_expose` (`2x` hull damage punish windows), `charge_overdrive` ramming
guard (`w.ramming`), Bulwark repulsion, tactical localized Nova Bombs
(`bomb_radius`, LV4 `bomb_full_screen()`, `bomb_damage`, `bomb_cd`, and
`foe_on_screen` filtering so off-screen enemies cannot be bombed), throttled
drops (`DROP_COOLDOWN`), bare-ship progression (`max_shield`, `max_bombs`,
`effective_gun`, timed field `gun_boost` power-ups, combo weapon boosts,
1-upgrade-per-dock `hangar_bought` enforcement), earned Credit Ship Upgrade Bay
progression (`buy_upgrade`, `cancel_upgrade`, `leave_hangar`), post-pickup
change readouts (`note_change`) and immediate victory settlement
(`settle_victory`, keeping the victory countdown purely for presentation) live
in [`world.blood`](../src/game/world.blood). Each named boss pairs one of six
hulls with a distinct barrage. The hull owns regular volleys and lock geometry.
The barrage schedules the special attack. After every cleared level and boss
celebration, `World.next_sector` docks the Ship Upgrade Bay (`upgrade_pending`)
where players spend Credits on one upgrade per dock (which can be canceled and
refunded before launch, alongside optional maxed repair/recharge services on
previously maxed slots) across six systems before launching. At a loop boundary,
`Game.summary` holds the world still before the bay opens. Displayed level
numbers wrap while simulation levels continue to increase.

## Replays, practice and profiles

[`replay.blood`](../src/game/replay.blood) records runs in `SFR12` (carrying
optional difficulty and starting-Act tags with fixed launch dimensions).
`Recorder` records steering changes, bombs, bay upgrades (`0..=5`), bay upgrade
cancellations (`CancelUpgrade`) and bay launches before they mutate `World`.
`Replay.decode` enforces strict payload, event, per-step, step-count, and arena
(`200×100`) bounds, while `Playback.advance` replays events in step order and
rejects out-of-dock hangar actions or unresolved docks (`invalid`).
`Replay.save_file` persists `last.sfr` and exported `replays/*.sfr` files
atomically under a sibling `.lock` (`with_lock` + `write_atomic`), and
`Replay.load_file` reads through `read_regular_bounded`. `ReplayDeck` owns an
isolated playback `World`, scans `Start`/`Boss`/`Break`/`Hit`/`Kill`/`End`
bookmarks, supports deterministic `seek_to`, `0.25x`–`4x` `step_frame`, and
`active_hit_marker` impact coordinates, driving `Phase.Replay` (opened from
Title, Game Over, or `--replay FILE`, and verified headless by
`--replay-check FILE`).

`RunMode` (`Ranked`, `SeededRetry`, `BossPractice`) in
[`game.blood`](../src/game/game.blood) classifies every run. On boss arrival in
non-practice runs, `BossSnapshot.from_world` captures the exact loadout,
upgrades, Credits, Overdrive state, and RNG so `BossSnapshot.build_world` can
launch instant Boss Practice rematches (`B`), while `retry_same_seed` (`E`)
restarts from `last_replay`'s exact seed, arena, Act, and difficulty. Non-`Ranked`
modes are strictly isolated: `finish_run`, `note_best`, `watch_medals`, loop
`summary` milestones, and `last.sfr` saves all skip unranked flights. See
[ADR 0002](decisions/0002-fixed-step-replays.md) and
[ADR 0008](decisions/0008-replay-theater-and-practice.md).

[`profile.blood`](../src/game/profile.blood) persists bounded settings
(including `reduced_motion`), medals and records by starting Act and difficulty.
`Game.load` distinguishes missing profiles from unreadable files, preserving
unreadable files and raising a nonblocking warning. The victory summary banks
milestones. `Game.finish_run` uses `counted` to record each run once, including
mid-run quits. `Game.save` skips unchanged sessions and otherwise locks a stable
sibling `profile.txt.lock` file across reread, delta merge (unsaved run/boss
totals, category max records, medal union and locally changed preferences), and
atomic replacement to `$XDG_STATE_HOME/starfall/profile.txt` (or
`~/.local/state/starfall/profile.txt`), retrying failed writes with exponential
backoff. Benchmark mode skips profile I/O.

## Drawing a frame

**Window.** `geometry` uploads procedural 3D meshes from
[`models.blood`](../src/render/models.blood) (fleet hulls, faction dreadnoughts,
`Bulwark`, `Gunship`, and distinct Gun/Shield/Bomb power-up capsules) and glyph
strokes once. `Flight.render` packs `VideoFrame`, instances (interpolating enemy
shots by actual step displacement `went_x`/`went_y` so held Bullet Time shots
stay still between frames), particles and markers (safe corridors and boss beam
sightlines) for `sf_frame` in [`video.c`](../gpu/video.c). Shaders are embedded
at build time via C23 `#embed`:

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
- [`hud.c`](../gpu/hud.c) draws the header, Overdrive card with off-playfield
  Graze badge, Credits, Gun Boost & Nova cooldown gauges, right-wing Boss Parts
  panel and `BackOut`-eased post-pickup change pill, Core Exposed banner,
  bracket-free 3D pickups, beam sightlines, the full-window 3D Ship Upgrade Bay
  (`Flight.hangar_bay`, shared `sf_hangar_is_portrait` orientation with
  `Video.bay_size`, live 3D hardware part viewports via `sf_hangar_part_boxes`,
  and `sf_hangar_slot` `0..=7`), clickable Title (`sf_title_slot`) and Game Over
  (`sf_over_slot`) post-flight actions, Replay Theater transport/scrub HUD
  (`sf_replay_slot`) with impact crosshairs, defeat-cause debriefs and
  non-stalling `GL_TIME_ELAPSED` GPU telemetry (`F3`).

Every `@repr(C)` record boundary (300-byte `FrameData`, `Instance`, `Particle`,
`Marker`, `Input`) is checked by compile-time `static_assert`s in
[`engine.h`](../gpu/engine.h) and field-order round trips in `sf_test_abi`
([`video_tests.blood`](../tests/video_tests.blood)). See
[ADR 0003](decisions/0003-opengl-host.md).

**Terminal.** `Stage.draw` in [`view.blood`](../src/terminal/view.blood) fits
the arena to the terminal grid (freezing logical dimensions mid-run and during
`.Replay`, pausing if the field cannot fit) and mirrors window combat cues
(chain, Overdrive with tucked Graze readout, unranked mode badges, top-band
medal toasts clear of hazards, boss armor, exposed core, boss warning, beam
sightlines, steady curtain brackets, clickable Hangar cards, defeat-cause
debriefs, Replay Theater status/scrub bars and impact crosshairs). Under
`reduced_motion`, both classic `draw_ship` and rendered `Scene.draw_ship`
replace invulnerability flicker with a steady cyan protection outline. Classic
mode draws ASCII directly (drawing live hazards and ship over pickups);
rendered mode rasterizes [`scene.blood`](../src/terminal/scene.blood) onto a
`Canvas` sharing [`models.blood`](../src/render/models.blood) and
[`stance.blood`](../src/render/stance.blood), resetting ship smoothing on
`world_epoch` discontinuities (`epoch_seen`).

## Audio

`World.cue` in [`sound.blood`](../src/audio/sound.blood) records stereo pan for
each gameplay event (`CUES`). `Mixer.trigger` scales music ducking by the live
SFX gain (`fx_target`) and skips triggering cues when SFX volume is `0`, so
muted SFX never ducks the soundtrack. `Player.pump` in
[`sound_player.blood`](../src/audio/sound_player.blood) sends music state and
cues over a nonblocking `SOCK_SEQPACKET` socket within its 64-byte receive
buffer. Inside the forked mixer child, `run_mixer` opens an SDL3 audio stream
via [`gpu/audio.c`](../gpu/audio.c) (falling back to `pw-cat` if unavailable or
when `STARFALL_AUDIO=pw-cat` is set). See
[ADR 0004](decisions/0004-audio-process.md) and
[ADR 0005](decisions/0005-sdl3-audio-stream.md).

[`music.blood`](../src/audio/music.blood) sequences the title, contrasted sector
routes, Replay Theater playback (`score_state`) and Boss Phase 1–3 themes at
125 BPM.
[`synth_audio.blood`](../src/audio/synth_audio.blood) combines sculpted voices
with preallocated zero-allocation `pkg/audio` instruments (`ModalVoice`,
`BraamHorn`, `TensionRiser`, `FmVoice`), verified for zero heap allocations,
block-size invariance and automated QA/Critic thresholds in
[`sound_tests.blood`](../tests/sound_tests.blood).
