# 0002. Share a fixed-step simulation and replay its inputs

**Status** Accepted

## Context

A terminal redraw, an SDL frame and a simulation step run on different
schedules. A player can hold a direction across many steps or choose an
upgrade while the world is stopped. Playback needs to reproduce both cases.

## Decision

Both front ends call `Game.tick` at 60 Hz. During play, the game resolves
input to a `Steer` and advances the same `World` in integer cell fractions.
The window interpolates between steps for display. Gameplay and cosmetic
effects draw from separate seeded random streams.

`Recorder` records changes in steering, bombs, resizes and upgrade choices
just before they reach the world. The [campaign update](0006-campaign-overdrive-direction.md)
replaced `SFR3` with `SFR4`. Its header carries the seed, initial dimensions,
step count, optional difficulty and starting Act. Event delays count world
steps. `Playback.advance` applies all events due at a step in order, including
events after the final movement.

## Consequences

Holding a direction costs one event. Reproducing a run depends on the rules
that interpret it. A new action that changes the world needs a recording and
playback path. When rule changes would make an existing recording diverge,
bump `VERSION` in [`replay.blood`](../../src/game/replay.blood) and update the encoded fixtures.

## Verification

[`profile_replay_tests.blood`](../../tests/profile_replay_tests.blood) compares a recorded run with its decoded playback across
six seeds and checks difficulty, upgrades and malformed input.
[`world_tests.blood`](../../tests/world_tests.blood) checks that effects leave gameplay unchanged. For a new
action, include a case with two events at the same step to exercise ordering.
