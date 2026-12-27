# Architecture decision records

These records explain choices that affect more than one file or constrain future changes. The first record covers the repository layout. The other three document behavior already present in Starfall 0.4.0.

| ID | Decision | Status |
| --- | --- | --- |
| [0001](0001-blood-package.md) | Organize one Blood package by subsystem | Accepted |
| [0002](0002-fixed-step-replays.md) | Share a fixed-step simulation and replay its inputs | Accepted |
| [0003](0003-opengl-host.md) | Exchange render records with a native OpenGL host | Accepted |
| [0004](0004-audio-process.md) | Isolate audio synthesis and playback from the game loop | Accepted |

## Adding a decision

Use a record for changes such as splitting a package, choosing a new renderer, changing the replay contract or moving an operating system service across a process boundary. A routine fix can be explained in its commit or pull request.

1. Copy the [template](template.md) to the next four-digit number and a short descriptive filename.
2. Describe the constraint, options considered, chosen approach and trade-offs. Link to the implementation and a test or command that demonstrates the decision.
3. Add it to the table and link it from the affected guide. Use **Proposed** while discussing it and **Accepted** when adopted.
4. When replacing an accepted decision, add a new record and link both directions. Mark the older one **Superseded by** the new record so earlier reasoning stays available.
