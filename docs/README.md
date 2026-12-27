# Starfall documentation

| I want to… | Start here |
| --- | --- |
| Fly a run, change input devices or understand scoring | [Player guide](playing.md) |
| Build from a clean checkout or install the launcher | [Development setup](development.md) |
| Follow an input from the keyboard to the screen | [Architecture](architecture.md) |
| Run a test, capture a boss fight or compare frame times | [Testing and benchmarking](testing.md) |
| Understand why a subsystem is designed this way | [Architecture decisions](decisions/README.md) |
| Submit a change | [Contributing](../CONTRIBUTING.md) |
| Work on Starfall with a coding agent | [Blood agent guide](../AGENTS.md) |

## Where to make a change

| Task | Implementation | Start testing in |
| --- | --- | --- |
| Change a wave or boss phase | [levels.blood](../src/game/levels.blood) | [levels_tests.blood](../tests/levels_tests.blood) |
| Change thrust, hits or rewards | [world.blood](../src/game/world.blood) and [sprites.blood](../src/game/sprites.blood) | [world_tests.blood](../tests/world_tests.blood) |
| Add a control or menu state | [game.blood](../src/game/game.blood) and [window.c](../gpu/window.c) | [game_tests.blood](../tests/game_tests.blood) and [video_tests.blood](../tests/video_tests.blood) |
| Change a save field or recorded action | [profile.blood](../src/game/profile.blood) or [replay.blood](../src/game/replay.blood) | [profile_replay_tests.blood](../tests/profile_replay_tests.blood) |
| Change the HUD | [hud.c](../gpu/hud.c) and [view.blood](../src/terminal/view.blood) | [video_tests.blood](../tests/video_tests.blood) and [game_tests.blood](../tests/game_tests.blood) |
| Add a sound cue | [sound.blood](../src/audio/sound.blood) and [sound_player.blood](../src/audio/sound_player.blood) | [sound_tests.blood](../tests/sound_tests.blood) |

Keep instructions beside the feature they explain. When an architectural choice changes, link the new record from the [decision index](decisions/README.md).
