# Starfall documentation

| I want to… | Start here |
| --- | --- |
| Work with an agent | [Agent guide](../AGENTS.md) |
| Check the review bar | [Invariants](invariants.md) |
| Follow input from host to screen | [Architecture](architecture.md) |
| Understand design & product direction | [Decisions](decisions/README.md) |
| Run tests, captures or benchmarks | [Testing](testing.md) |
| Build from a clean checkout | [Development](development.md) |
| Fly a run, controls & scoring | [Player guide](playing.md) |
| Catch up on 0.25 | [Release notes](playing.md#new-in-025) · [Blender pipeline](blender-pipeline.md) |
| Explore Blood ecosystem ideas | [Research](research/blood-games.md) |
| Submit a change | [Contributing](../CONTRIBUTING.md) |

## Where to make a change

| Task | Owner | Tests |
| --- | --- | --- |
| Waves, campaign, boss specials | [levels.blood](../src/game/levels.blood) | [levels_tests.blood](../tests/levels_tests.blood) |
| Flight, hits, graze, overdrive | [world.blood](../src/game/world.blood), [sprites.blood](../src/game/sprites.blood) | [world_tests.blood](../tests/world_tests.blood) |
| Controls, pause, menus | [game.blood](../src/game/game.blood), [window.c](../gpu/window.c) | [game_tests.blood](../tests/game_tests.blood), [video_tests.blood](../tests/video_tests.blood) |
| Profile saves or replays | [profile.blood](../src/game/profile.blood), [replay.blood](../src/game/replay.blood) | [profile_replay_tests.blood](../tests/profile_replay_tests.blood) |
| 3D models, Blender, GPU, HUD | [models.blood](../src/render/models.blood), [blender-pipeline](blender-pipeline.md), [gpu/](../gpu/) | [video_tests.blood](../tests/video_tests.blood) |
| Terminal view or ASCII | [view.blood](../src/terminal/view.blood), [scene.blood](../src/terminal/scene.blood) | [game_tests.blood](../tests/game_tests.blood) |
| Music, synths, cues | [src/audio/](../src/audio/), [audio.c](../gpu/audio.c) | [sound_tests.blood](../tests/sound_tests.blood) |
