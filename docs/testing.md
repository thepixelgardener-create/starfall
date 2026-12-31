# Testing and benchmarking

Use [the pinned compiler](development.md) from the repository root. The examples use `blood`. Substitute `./blood` if you use the local wrapper.

## Focused tests

```sh
blood test --list
blood test tests/levels_tests.blood --release
blood test --release -k "a replay plays"
```

A file target selects that suite. A name filter matches test descriptions. Use the [source map](README.md#where-to-make-a-change) to choose tests. For a simulation regression, start with a small seeded `World`, apply a known sequence of `Steer` inputs, and check the first incorrect step.

## Release checks

```sh
blood check
SDL_AUDIO_DRIVER=dummy blood test --release
blood build starfall.main --release -o ./starfall
./starfall --version
cc -std=c23 -Wall -Wextra -Werror -fsyntax-only gpu/audio.c gpu/video.c gpu/window.c gpu/hud.c
blood lint src/ tests/
git diff --exit-code -- package.lock
```

Tests cover the paths they reach. `SDL_AUDIO_DRIVER=dummy` lets the native SDL3 audio stream tests run cleanly on headless hosts and CI. The executable build also exercises the entry point and native link. When you need every test to execute again, use `BLOOD_NO_VERDICT_CACHE=1 blood test --release`.

`blood lint src/ tests/` (configured by [`blood-lint.json`](../blood-lint.json) with `{"lexicon": true}`) must exit `0` with zero warnings now that Replay Theater wires all `Replay` exports into `main`; inspect any new advice. To verify a saved `.sfr` replay headlessly, run `./starfall --replay-check FILE` (prints the deterministic `SFR12` run summary and exits `0`, or exits `1` on malformed/out-of-dock replays), or inspect it interactively with `./starfall --replay FILE`. See [`invariants.md`](invariants.md) for the review bar and the [CI workflow](../.github/workflows/ci.yml) for automated gates.

## Offscreen rendering

Run this after changing the scene, native host or shaders. It creates a hidden SDL context, compiles the shaders and draws three frames. A successful run prints the renderer and frame timing and exits with status zero. Benchmark mode skips audio and profile writes.

```sh
SDL_VIDEO_DRIVER=offscreen STARFALL_SIZE=640x360 STARFALL_FRAMES=3 ./starfall --benchmark
```

For software rendering on Mesa, add `LIBGL_ALWAYS_SOFTWARE=1` to the command. An offscreen run still needs a working OpenGL 4.5 implementation.

## Reproduce a scene

This example starts in Kestrel Trench and writes the final frame to a temporary directory.

```sh
capture_dir=$(mktemp -d)
SDL_VIDEO_DRIVER=offscreen STARFALL_SIZE=1920x1080 STARFALL_SECTOR=16 \
  STARFALL_STEP=480 STARFALL_FRAMES=240 STARFALL_CAPTURE="$capture_dir/canyon.png" \
  ./starfall --benchmark
printf '%s\n' "$capture_dir/canyon.png"
```

| Variable | Meaning in benchmark mode |
| --- | --- |
| `STARFALL_SIZE` | Drawable size, for example `1280x720` |
| `STARFALL_STEP` | Initial simulation steps, default 480. Set 0 for the title |
| `STARFALL_FRAMES` | Measured frames, 1–10,000, default 240 |
| `STARFALL_SECTOR` | Starting level 1–100. Use a positive start step |
| `STARFALL_STYLE` | 0 shaded ASCII, 1 clean 3D, 2 ultra 3D, 3 dense ASCII, 4 retro low |
| `STARFALL_DENSITY` | ASCII density from −5 to +7 |
| `STARFALL_SCREEN` | `pilot`, `pause`, `hangar`, `hangar_bought`, `catalog`, `medal`, `demo`, `victory`, `over`, `over_boss`, `boost`, `flank`, `replay`, `title_replay`, `seeded`, `practice` or `practice_clear` |
| `STARFALL_CAT_TAB` / `STARFALL_CAT_ITEM` | Catalog tab (`0–3`) and item index when `STARFALL_SCREEN=catalog` |
| `STARFALL_CAPTURE` | Output PNG path. Use a new path for each capture |

Use `STARFALL_SCREEN=pilot` for the real autopilot with normal collision and scoring during warmup and measurement. The default benchmark instead grants continuous protection and steers a fixed sweep. Keep the input mode consistent for comparisons. `STARFALL_SCREEN=title_replay` needs a positive `STARFALL_STEP` so a warmup run finishes into `last_replay` before returning to Title. `STARFALL_SCREEN=replay` records a reproducible flight and pauses on the first impact crosshair.

For the first Break, use `STARFALL_STEP=412 STARFALL_FRAMES=1 STARFALL_SCREEN=pilot` at 1280×720. For the victory report, use `STARFALL_SECTOR=100 STARFALL_STEP=1660 STARFALL_SCREEN=victory STARFALL_FRAMES=240`. The latter stages the final kill, so the report counts only the level played.

To compare frame times, omit `STARFALL_CAPTURE`, use a release build, and hold the driver, scene, resolution, style and frame count constant. Record the reported microseconds per frame and renderer. Software and hardware timings are not directly comparable.

## Flank attacks

Use `STARFALL_SCREEN=flank STARFALL_STEP=480 STARFALL_FRAMES=1` with the [capture command](#reproduce-a-scene). Check both side badges, the lower-left warning, the Viper sweeping in from the left and the Striker climbing on the right. Repeat with `STARFALL_SCREEN=boost` to check the full timer and pickup message.

For a playable check, fly the first Flank Raid in Act I. Dodge by moving out of the marked row. In level 3, move off the right wall when the rear warning appears. Open Last Flight, pause, and step across the arrival. Check the warning disappears as the ship arrives in the window and both terminal looks. Repeat with reduced motion. The seeded dodge tests run without shields or launch protection.

## Interactive checks

To protect your normal profile, launch both modes with a temporary state directory.

```sh
state=$(mktemp -d)
XDG_STATE_HOME="$state" ./starfall --windowed
XDG_STATE_HOME="$state" ./starfall --terminal
```

Launch, steer, pause, resume, return to the title and quit. Change a volume setting and confirm the next launch restores it. Check terminal resizing and window focus loss when changing input. For audio work, listen across a transition between title and gameplay. For window diagnostics, use `STARFALL_STATS=1` or press **F3**. `STARFALL_MUTE=1` silences the window without replacing the saved sound preference.
