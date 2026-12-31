# 0009. Show the same flank warnings in live play and replays

**Status** Accepted

## Context

A ship entering from the side can reach a pilot hugging the wall on its
first movement tick. An explosion or a brief flash at the edge can be hard
to see with reduced motion, and a replay seek can skip the flash entirely.

## Decision

Schedule the attack before the ship enters. Draw the warning from the pending
arrivals in the world being displayed. The cue lasts until the approach begins
even when playback pauses. A rear attacker starts on an outer flank and holds
fire during the climb. Its hull can still collide with a wing.

## Consequences

The [input replay contract](0002-fixed-step-replays.md) advances from SFR11
to SFR12 for Starfall 0.24. The changed waves and weapon timing make earlier
recordings diverge. The [Theater and practice controls](0008-replay-theater-and-practice.md)
and profile format are unchanged. Seeking reconstructs the warning without
adding display events to the recording.

## Verification

Run the [flank checks](../testing.md#flank-attacks). Compare a stationary ship
with one that responds to the warning, and check both wings in the demo
pilot's avoidance tests.
