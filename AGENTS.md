# Working on Starfall in Blood

Run commands from the repository root. Keep `package.blood` and `package.lock`
at the root; every `.blood` file declares `namespace starfall`.

## Route

Read the installed `blood` skill (or `./blood guide`) and
[`docs/invariants.md`](docs/invariants.md) before editing. Edit each rule in
its single owner; never duplicate prose across docs.

- **Blood language, idioms, traps & `std`:** installed `blood` skill &
  `./blood guide <topic>` (`list`, `ownership`, `effects`, `style`, `naming`,
  `traps`, `ffi`, `packages`, `testing`, `perf`)
- **Starfall invariants, canonical owners & review bar:**
  [`docs/invariants.md`](docs/invariants.md) (`Status: normative`)
- **Subsystem architecture & frame flow:** [`docs/architecture.md`](docs/architecture.md)
- **Why major choices & campaign direction exist:**
  [`docs/decisions/README.md`](docs/decisions/README.md) (see
  [ADR 0006](docs/decisions/0006-campaign-overdrive-direction.md) for active
  product direction)
- **Source map & player docs:** [`docs/README.md`](docs/README.md),
  [`docs/playing.md`](docs/playing.md)
- **Tests, benchmarks & offscreen captures:** [`docs/testing.md`](docs/testing.md)
- **Build prerequisites & troubleshooting:** [`docs/development.md`](docs/development.md)

## Pinned compiler (`0.0.19`)

[`package.blood`](package.blood) pins Blood **0.0.19** and entry `starfall.main`.
Your global `blood` skill may track a newer Blood `dev` snapshot; always confirm
live `0.0.19` signatures and traps with the pinned compiler's `guide`, `map`
and `show`.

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

Prefer `./blood` when present (sets local store/package caches); a fresh clone
uses [`scripts/setup-blood.sh`](scripts/setup-blood.sh). Edit source files on
disk; Blood auto-syncs the store on normal runs. Never run two `./blood`
commands concurrently against the same `.blood/` store. Keep `.toolchain/`,
`.blood/`, `./blood`, captures and `./starfall` out of commits.

## Inspect live symbols first

Query the compiler instead of guessing signatures or copying symbol inventories
into Markdown:

```sh
"$BLOOD" guide ownership
"$BLOOD" map --sig src/game/world.blood
"$BLOOD" show --docs starfall.World.advance
"$BLOOD" show --callers starfall.World.advance
```

## Workflow: inner loop vs. finish gate

- **Inner loop:** edit files on disk and run the focused test suite (skip full
  `check` and `lint` while iterating).
  ```sh
  "$BLOOD" test tests/world_tests.blood --release
  "$BLOOD" test --release -k "a replay plays"
  SDL_AUDIO_DRIVER=dummy "$BLOOD" test tests/sound_tests.blood --release
  ```
- **Finish gate (once at end):** run all applicable gates below.
  ```sh
  "$BLOOD" check
  SDL_AUDIO_DRIVER=dummy "$BLOOD" test --release
  "$BLOOD" build starfall.main --release -o ./starfall
  ./starfall --version
  cc -std=c23 -Wall -Wextra -Werror -fsyntax-only gpu/audio.c gpu/video.c gpu/window.c gpu/hud.c
  "$BLOOD" lint src/ tests/
  git diff --exit-code -- package.lock
  ```
- **Visual gate:** after HUD, model, renderer or shader edits, run the
  [offscreen render](docs/testing.md#offscreen-rendering) and inspect the
  captured PNGs directly.
- **Player/architecture updates:** verify both displays where applicable, keep
  [`docs/playing.md`](docs/playing.md) accurate, and add or supersede an ADR in
  [`docs/decisions/README.md`](docs/decisions/README.md) for architectural shifts.

`./blood lint src/ tests/` enforces [`blood-lint.json`](blood-lint.json)
(`{"lexicon": true}`). Run it separately because intentional `unwired_export`
warnings on `Replay` (pending Replay Theater) currently keep its exit status
nonzero; introduce zero new warnings and inspect new advice.

## Guardrails

- Follow [`docs/invariants.md`](docs/invariants.md) for simulation determinism,
  Blood 0.0.19 borrow safety, control/boss fairness, C/Blood/GLSL lockstep,
  audio zero-allocation/wire bounds and doc freshness (`AGENTS.md` and
  `docs/invariants.md` `<= 8 KiB`; `docs/README.md` `<= 2 KiB`; zero `file:line`
  references or hardcoded symbol counts in Markdown).
- Keep `src/main.blood` `GAME_VERSION` aligned with `package.blood`. Keep external
  FFI symbols and package capabilities narrow; only regenerate `package.lock`
  for an intentional dependency change.
- In isolated worktrees, copy (do not symlink) `.blood/pkgs`, because Blood
  0.0.19 rejects symlinks escaping the checkout root.
