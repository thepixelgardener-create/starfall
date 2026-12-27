# Contributing to Starfall

Start with the [Linux setup](docs/development.md) and [source map](docs/README.md). The [architecture guide](docs/architecture.md) explains what the two display modes share.

## Making a change

1. Reproduce the issue or describe the new behavior. For a simulation bug, capture the seed, arena size and input sequence when possible.
2. Add a focused test under [tests/](tests/). Put gameplay rules in [src/game/](src/game/) so both the window and terminal follow them.
3. Run the relevant tests while editing. Before submitting, run the [release checks](docs/testing.md) from the root and review `git diff --check`.
4. Update the [player guide](docs/playing.md) for visible changes. Record significant design choices in [docs/decisions/](docs/decisions/README.md).

Keep dependency updates separate from unrelated gameplay changes. Commit `package.lock` with intentional dependency changes and review new capabilities or FFI permissions in [package.blood](package.blood). Leave compiler downloads, build output, profiles and personal recordings out of Git.

## Submitting

Describe the behavior before and after, how you verified it and any effect on replays or saved profiles. For a renderer change, use the same scene settings for both captures. For audio, mention the cue or music transition you exercised. Report any checks you could not run.

If you add third-party material, check its license and update the [notices](THIRD_PARTY_NOTICES.md) where applicable.
