# Working on Starfall in Blood

Run commands from the repository root. Read the [source map](docs/README.md) to find the code and tests for a task. For changes that cross subsystems, check the [architecture](docs/architecture.md) and [decision records](docs/decisions/README.md).

## Use the pinned compiler

[package.blood](package.blood) pins Blood **0.0.19** and the entry point `starfall.main`. Prefer the checkout's `./blood` wrapper when present. It sets local compiler and package caches. A fresh clone can use [the setup script](scripts/setup-blood.sh) or an existing installation. Select one command in the current shell.

```sh
if [ -x ./blood ]; then
    BLOOD=./blood
elif [ -x ./.toolchain/blood ]; then
    BLOOD=./.toolchain/blood
else
    BLOOD=blood
fi
"$BLOOD" --version
```

See [development setup](docs/development.md) if the compiler or native headers are missing. Keep `.toolchain/`, `.blood/`, the local wrapper, captures and the generated `starfall` binary out of commits. Edit source files on disk. Blood synchronizes the store on normal checks and builds.

## Inspect first

The installed compiler knows the syntax and APIs for this release. Use its guides when a construct is unfamiliar.

```sh
"$BLOOD" guide ownership
"$BLOOD" guide effects
"$BLOOD" map --sig src/game/world.blood
"$BLOOD" show --callers starfall.World.advance
```

- Keep one package. Every source and test file declares `namespace starfall`. Subdirectories organize related files. Keep `package.blood` and `package.lock` at the root.
- Follow the surrounding Blood code. Use `let` for local bindings, `pub` or `priv` explicitly on declarations, `@derive(Copy)` for small value types and `.Some(x)` / `.None` for options. A private method belongs to its file.
- Parameters borrow by default. Write `mut` or `move` at explicit argument sites where the signature requires it. Prefer a view to cloning a vector. Reuse buffers in simulation, render and audio loops.
- Declare services after the return type with `needs { ... }`. Use `provide` at the host or test boundary, `?` for propagation and `??` for intentional fallback. Use `std.sys.MemFs` for filesystem tests where possible.
- Keep external symbols and capabilities narrow. Consult `guide ffi` and `guide packages` before editing the manifest. Use `pkg fetch` to restore locked packages. Only regenerate the lockfile for an intentional dependency change.

## Preserve the game contracts

- Keep rules in [src/game/](src/game/). The simulation uses 60 ticks per second and 120 integer units per cell. Preserve the order of collisions and random draws. Use the separate effects stream for cosmetic randomness.
- Record new gameplay inputs before applying them. Check [replay.blood](src/game/replay.blood) and its fixtures if a rules change affects playback. Preserve old profile defaults, bounds and atomic saves.
- Update Blood `@repr(C)` records, [engine.h](gpu/engine.h), C consumers and affected GLSL together. The driver compiles embedded shaders at startup. Rebuild and render after shader edits.
- Keep the audio send path nonblocking. If cues or packet fields change, update both ends of [sound_player.blood](src/audio/sound_player.blood) and test the packet size.
- Keep the game version in [src/main.blood](src/main.blood) aligned with the package version. Leave personal paths and user profiles out of fixtures.

## Verify the change

Add focused `test "…"` cases to [tests/](tests/) in a `*_tests.blood` file. Choose a fixed seed and check observable state. During development, target a suite or a name.

```sh
"$BLOOD" test tests/world_tests.blood --release
"$BLOOD" test --release -k "a replay plays"
```

For code changes, finish with the relevant checks below. Run lint separately because existing warnings give it a nonzero exit status. Report new diagnostics and avoid unrelated mass fixes.

```sh
"$BLOOD" check
"$BLOOD" test --release
"$BLOOD" build starfall.main --release -o ./starfall
"$BLOOD" lint
```

For graphics changes, run the [offscreen check](docs/testing.md#offscreen-rendering) and inspect the affected scene. For player-facing changes, check both displays where applicable and update the [player guide](docs/playing.md). For architectural changes, add or supersede a [decision](docs/decisions/README.md).
