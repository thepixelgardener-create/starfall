# 0006. Four-faction 100-level campaign and Overdrive combat direction

**Status** Accepted

## Context

Starfall began as a 6-sector prototype with linear hangar stat bumps, a single
reused dreadnought hull across late sectors, opaque letter-box pickup labels
and flat background lighting. Live playtests showed strong response to the
banking flight feel, regeneration phases, combo flow and **Slipstream
Overdrive**, while exposing weak boss pacing, repetitive fodder waves, flat
planets and unreadable power-up silhouettes.

We need a clear product and subsystem direction that guides future features
without drifting away from Starfall's deterministic 60 Hz simulation, dual
OpenGL/terminal displays and pinned Blood 0.0.19 toolchain.

## Decision

Adopt the following design pillars across simulation, rendering and audio:

1. **Core arcade loop — `GRAZE -> SLIPSTREAM OVERDRIVE -> CORE EXPOSE`.**
   Skimming enemy shots with the outer ship wing columns (`x + 1`, `x + 3`)
   sustains combos and charges `overdrive`. Reaching full charge triggers
   Slipstream Overdrive Break: a bullet-canceling shockwave, accelerated fire,
   doubled boss/part damage and multiplier ceiling, and the active faction's
   Resonance (`ARMOR SHRED`, `SWARM FEED`, `PULSE AEGIS`, `BULLET TIME`).
   Surviving a boss's telegraphed special opens a **Core Exposed (`2x` damage)**
   punish window.
2. **100-level four-faction campaign.**
   Structure progression into four 25-level Acts (`The Machines`, `The Space
   Aliens`, `The Tau`, `The Space SI`) across 20 named zones and 20 named
   bosses culminating in *The Architect*, with direct Act selection from Title
   and Game Over (`C` / `[` / `]`).
3. **Space-shaping enemies and choreographed bosses.**
   Pair classic wave formations with geometry-shaping heavy classes (`Bulwark`
   frontal-barrier blockade ships that repel forward flight until flanked or
   shattered; `Gunship` twin-turret rocket ships firing accelerating guided
   missiles). Give every boss archetype distinct faction projectiles, vertical
   swooping, readable safe-lane or lock-on beam telegraphs, and destructible
   hardpoints that clear nearby shots and trigger brief visual hitstop.
4. **Silhouettes, spherical depth and dynamic synthwave.**
   Favor readable 3D models unobstructed by opaque overlays (distinct 3D
   capsules for Gun, Shield and Bomb framed by open corner reticles), 3D
   spherical planets with front-3/4 terminator lighting and eclipse shadows in
   a multi-layer parallax stack, and escalating synthwave music plus zero-alloc
   `pkg/audio` synthesis (`ModalVoice`, `BraamHorn`, `TensionRiser`, `FmVoice`).
5. **Next planned milestones** (from [the ecosystem blueprint](../research/blood-games.md)):
   - **Replay Theater & Flight Debrief** (wires the existing `Replay` / `Playback`
     engine with scrubbing, single-step and auto-bookmarks).
   - **Arcade Modes** (Boss Rush, Daily Seeded Challenge, Boss Practice, Sector Dares).
   - **Pure-Blood PNG Flight Cards** and **Chiptune (`ChipVoice`) / Kitty pixel** options.

## Consequences

- `Replay` bumped to `SFR4` to carry optional starting-Act headers (`f0..f3`),
  and `Profile` gained `reduced_motion` plus campaign/Overdrive medals while
  staying backward-readable.
- Every new enemy class, boss pattern, mesh, shader uniform or sound cue must
  satisfy the cross-subsystem contracts recorded in
  [`docs/invariants.md`](../invariants.md) (the single owner for engineering
  guardrails and review checks).

## Verification

Full release verification (`./blood check`, `SDL_AUDIO_DRIVER=dummy ./blood test --release`,
`./blood build starfall.main --release -o ./starfall`, C23 `-Werror` check,
`./blood lint src/ tests/`) plus offscreen OpenGL PNG captures across Title,
heavy-enemy waves and faction bosses. See [`docs/testing.md`](../testing.md).
