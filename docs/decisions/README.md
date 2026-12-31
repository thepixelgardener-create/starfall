# Architecture decision records

These records explain choices that affect more than one subsystem or set
long-term product direction. Engineering guardrails and canonical module owners
live in [`docs/invariants.md`](../invariants.md).

| ID | Decision | Status |
| --- | --- | --- |
| [0001](0001-blood-package.md) | Organize one Blood package by subsystem | Accepted |
| [0002](0002-fixed-step-replays.md) | Share a fixed-step simulation and replay its inputs | Accepted |
| [0003](0003-opengl-host.md) | Exchange render records with a native OpenGL host | Accepted |
| [0004](0004-audio-process.md) | Isolate audio synthesis and playback from the game loop | Accepted |
| [0005](0005-sdl3-audio-stream.md) | Play audio via SDL3 stream inside the isolated mixer child | Accepted |
| [0006](0006-campaign-overdrive-direction.md) | Four-faction 100-level campaign and Overdrive combat direction | Accepted |
| [0007](0007-flight-feedback.md) | Teach wing passes in flight and separate campaign records | Accepted |
| [0008](0008-replay-theater-and-practice.md) | Replay Theater, Boss Practice and Seeded Retry with unranked isolation | Accepted |
| [0009](0009-flank-warnings.md) | Show the same flank warnings in live play and replays | Accepted |

## Adding a decision

Add a record for changes such as splitting a package, changing the replay
contract, shifting a host boundary or adopting a new campaign/subsystem
direction. Routine fixes belong in commits.

1. Copy [`template.md`](template.md) to the next four-digit number and short
   descriptive filename.
2. State the context, decision, consequences and verification. Link canonical
   owners instead of copying symbol lists.
3. Add it to this table and link it from affected docs. Mark replaced records
   **Superseded by** the new record.
