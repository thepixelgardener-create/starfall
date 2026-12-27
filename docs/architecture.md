# How Starfall runs

Starfall has one simulation and two display loops. A good way to trace a bug is to
follow a single input from the host to `Game`, then compare the resulting `World`
with what each display shows.

```text
SDL3 events → Game.native ─┐
                           ├→ Game.on_event → Game.tick → World.advance → World.direct
terminal events ───────────┘       │              │             │
                                   └── Recorder ──┘             └→ sound cues

Game + World → Flight.render → Video.frame → OpenGL window
             → Stage.draw    → Stage.blit  → terminal grid
             → Player.pump   → mixer child → pw-cat
```

## Input and time

[`main.blood`](../src/main.blood) provides the system services, parses the launch mode and starts the
host. With no flags it tries the fullscreen window first. If the window cannot
open, it can fall back to a terminal with a TTY on both input and output.

- **Window.** In [`video.blood`](../src/render/video.blood), `fly` polls SDL through the `Video` service.
  `Game.native` handles focus and pointer input and translates keys into the
  events used by `Game.on_event`. An accumulator drives `Flight.tick` at 60 Hz.
  The fraction of a tick left over drives visual interpolation.
- **Terminal.** In [`main.blood`](../src/main.blood), `play` polls the TUI host until the next tick.
  When a terminal cannot report key releases, steering expires after a short
  glide. Both loops limit catch-up after a stall.

`Game.tick` in [`game.blood`](../src/game/game.blood) advances the menu clock even while paused. The
hangar is an overlay on the playing phase. It freezes the world while the menu
clock runs down the input lock. A title demo advances a separate run with
`autopilot`. After game over, shots still in flight can score.

## One simulation step

`World.advance` in [`world.blood`](../src/game/world.blood) owns the order of operations. It ages effects
and timers, moves and fires the ship, then moves shots. It checks hits both
before and after foes move so a foe cannot cross a shot undetected. Enemy
shots move next, followed during play by pickups, damage and sector direction.

- Coordinates use integers with 120 units per cell. Use `cell_of` for positions
  above or left of the playfield, where rounding toward zero gives the wrong cell.
- Sprite silhouettes in [`sprites.blood`](../src/game/sprites.blood) affect combat in both displays. Keep
  the collision masks in `FoeKind.solid_at` and `ship_solid` aligned with the art.
- `World.roll` consumes the gameplay random stream. Cosmetic effects use the
  separate `fx` stream so a change to sparks cannot alter the next drop.

### Waves and bosses

In [`levels.blood`](../src/game/levels.blood), `World.lay_out` builds the wave plan from `script`. The first
six sectors use the authored waves. Later loops use the run seed to remix and
mirror them. `World.direct` advances the plan, releases announced foes and
settles wave bonuses. At 2,700 sector steps it waits for both the enemy list
and pending queue to empty before calling the boss.

Boss attacks and part placement live in [`levels.blood`](../src/game/levels.blood). Part damage, armor,
destruction and the victory countdown live in [`world.blood`](../src/game/world.blood). After the
celebration, `World.next_sector` prepares the new plan and sets
`upgrade_pending`. The next playing tick opens the hangar.

## Replays and profiles

[`replay.blood`](../src/game/replay.blood) records a run in memory. `Recorder` starts with the seed, arena
size and difficulty. It counts steps and records steering changes, bombs,
resizes and upgrade choices **before** they affect the world. `Playback.advance`
applies events in order, including events after the last movement step. If a
rule change alters playback, bump the replay `VERSION` and update its tests. See [the replay decision](decisions/0002-fixed-step-replays.md).

[`profile.blood`](../src/game/profile.blood) persists settings, medals and records. `Game.finish_run` uses
`counted` to record a run exactly once, including a mid-run quit. `Game.save`
syncs settings and writes the profile atomically. `profile_path` checks
`$XDG_STATE_HOME/starfall/profile.txt` first, then
`$HOME/.local/state/starfall/profile.txt`. A benchmark skips the profile entirely.

## Drawing a frame

**Window.** `geometry` uploads models and glyph data once. `Flight.render` packs
the current frame, instances, particles and markers for `sf_frame` in [`video.c`](../gpu/video.c).
The renderer draws the sky, effects and meshes, applies post-processing, then
draws the HUD. Shaders are embedded at build time. For a new HUD field, update
`VideoFrame` in [`video.blood`](../src/render/video.blood), `FrameData` and the size assertion in [`engine.h`](../gpu/engine.h),
then read it in [`hud.c`](../gpu/hud.c). Field order and widths must agree across the boundary.

The host streams instances, particles and up to 64 dynamic lights through
three persistently mapped buffer slots. A fence protects each slot until the
GPU finishes reading it. A 64 × 36 spring grid displaces the background near
explosions. For glow and glyph selection, start with
[`blur.comp`](../gpu/shaders/blur.comp) and [`cells.comp`](../gpu/shaders/cells.comp).
See [the OpenGL decision](decisions/0003-opengl-host.md) for the interface contract.

**Terminal.** `Stage.draw` in [`view.blood`](../src/terminal/view.blood) fits the arena to the grid. Classic
mode draws characters directly. The rendered mode draws a scene in
[`scene.blood`](../src/terminal/scene.blood) onto a `Canvas` with 2 × 4 pixels per cell and maps it to glyphs.
Both paths add gauges and messages. The rendered terminal and window share
models and ship pose logic from [`models.blood`](../src/render/models.blood) and [`stance.blood`](../src/render/stance.blood).

## Audio

`World.cue` in [`sound.blood`](../src/audio/sound.blood) captures the stereo position when an event occurs.
`Player.pump` in [`sound_player.blood`](../src/audio/sound_player.blood) sends the music state and cues over a
nonblocking socket and clears the queue. The host starts the mixer child before
opening SDL or the terminal. The child renders 48 kHz stereo samples and feeds
`pw-cat`, so a stalled audio device cannot block the simulation.

For a new cue, trace its identifier through the packet encoder and decoder in
[`sound_player.blood`](../src/audio/sound_player.blood), then the mixer in [`sound.blood`](../src/audio/sound.blood). Theme sequencing lives
in [`music.blood`](../src/audio/music.blood) and instrument and effect synthesis in [`synth_audio.blood`](../src/audio/synth_audio.blood).

The title, six sectors and boss have distinct themes at 125 BPM. For a change
to mixer timing or the control packet, see [the audio decision](decisions/0004-audio-process.md).
