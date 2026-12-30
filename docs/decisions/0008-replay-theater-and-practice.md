# 0008. Replay Theater, Boss Practice and Seeded Retry with unranked isolation

**Status** Accepted

## Context

The [fixed-step input replay](0002-fixed-step-replays.md) contract already
recorded deterministic flights in memory, and the [defeat debrief](0007-flight-feedback.md)
named the fatal hazard, yet players could not scrub back through the decisive
frames, save or verify `.sfr` replays, or drill a boss or tricky seed without
replaying an entire Act. Replay playback APIs also remained unwired from
`main`, keeping `blood lint` from exiting cleanly.

## Decision

Wire an interactive **Replay Theater** (`Phase.Replay`, `ReplayDeck`) into both
the OpenGL window and terminal front ends, paired with **Boss Practice** and
**Seeded Retry** under explicit `RunMode` isolation:

- **Replay format (`SFR11`) and persistence.** Advance `VERSION` to `SFR11` in
  [`replay.blood`](../../src/game/replay.blood) to carry `CancelUpgrade` and
  updated bare-ship/combat rules. Bound `Replay.decode` and `Replay.load_file`
  by byte size (`MAX_REPLAY_BYTES`), event count, per-step event cap, step
  count, and arena size, and reject out-of-dock or unresolved dock actions in
  `Playback.advance`. Persist the latest ranked flight automatically to
  `last.sfr` under a sibling `.lock` via `write_atomic`, and export user-saved
  `.sfr` files to `replays/`.
- **Interactive Replay Theater & CLI verification.** `ReplayDeck` scans
  `Start`, `Boss`, `Break`, `Hit`, `Kill`, and `End` bookmarks, drives
  deterministic seeking, `0.25x`–`4x` playback, single-step inspection, and
  impact crosshair markers in both displays. Entering from Game Over seeks 3s
  before the final impact; `./starfall --replay FILE` opens standalone playback
  and `./starfall --replay-check FILE` verifies replays headlessly.
- **Boss Practice & Seeded Retry.** Capture exact loadout, upgrades, Credits,
  Overdrive state, and RNG on boss arrival in `BossSnapshot`
  ([`game.blood`](../../src/game/game.blood)) for instant `B` boss rematches
  (`PRACTICE CLEAR!` on clear, `Space` rematch), and offer `E` exact same-seed
  retries from `last_replay`.
- **Strict `RunMode` isolation & `world_epoch`.** Classify every run as
  `Ranked`, `SeededRetry`, or `BossPractice`. Non-`Ranked` runs display an
  unranked badge and never mutate persistent profile records, medals, bests,
  loop milestones, or `last.sfr`. Increment `Game.world_epoch` on launches,
  retries, practice restarts, replay opens, and seeks so both displays reset
  interpolation, trails, hitstop, and gamepad rumble cleanly.

Alternatives considered: storing full per-frame world snapshots on disk (large
files and fragile serialization) or letting practice runs update profile stats
(would let players farm boss medals and records). Replaying bounded `SFR11`
input tapes and gating all profile/`last.sfr` writes on `RunMode.Ranked` keeps
files compact, deterministic, and leaderboard-fair.

## Consequences

- `SFR11` supersedes earlier `SFR10` recordings; older payloads fail decode
  safely without crashing.
- All `Replay` exports are now wired into `main`, so `blood lint src/ tests/`
  exits `0` with zero warnings.
- `FrameData` grows to 300 bytes in [`engine.h`](../../gpu/engine.h) and
  [`video.blood`](../../src/render/video.blood) to pass Hangar, `RunMode`,
  Game Over action flags, and Replay Theater HUD metadata across the C ABI.
- Backward seeks replay from step `0`; bounding `MAX_STEPS` keeps seeks snappy.

## Verification

- [`replay.blood`](../../src/game/replay.blood),
  [`game.blood`](../../src/game/game.blood),
  [`main.blood`](../../src/main.blood),
  [`video.blood`](../../src/render/video.blood),
  [`view.blood`](../../src/terminal/view.blood),
  [`hud.c`](../../gpu/hud.c), and [`window.c`](../../gpu/window.c) implement the
  contract.
- [`profile_replay_tests.blood`](../../tests/profile_replay_tests.blood),
  [`game_tests.blood`](../../tests/game_tests.blood), and
  [`video_tests.blood`](../../tests/video_tests.blood) verify `SFR11` bounds,
  `last.sfr` round trips, bookmark/seek determinism, `RunMode` isolation,
  `world_epoch` resets, 300-byte ABI lockstep, and Replay/Over hit-testing.
- Run the [release checks](../testing.md#release-checks) (including
  `blood lint src/ tests/`), `--replay-check FILE`, and offscreen captures for
  `replay`, `title_replay`, `over_boss`, `practice`, `practice_clear`, and
  `seeded`.
