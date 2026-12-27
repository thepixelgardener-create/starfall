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
blood test --release
blood build starfall.main --release -o ./starfall
./starfall --version
git diff --exit-code -- package.lock
```

Tests cover the paths they reach. The executable build also exercises the entry point and native link. When you need every test to execute again, use `BLOOD_NO_VERDICT_CACHE=1 blood test --release`.

Run `blood lint` separately. The existing code reports warnings about unused exports, fallback handlers and clones in test loops, so Blood 0.0.19 returns a nonzero status. Compare diagnostics with the starting revision and investigate new ones. The [CI workflow](../.github/workflows/ci.yml) checks the package, desktop entry, release tests, build, lockfile and software rendering.

## Offscreen rendering

Run this after changing the scene, native host or shaders. It creates a hidden SDL context, compiles the shaders and draws three frames. A successful run prints the renderer and frame timing and exits with status zero. Benchmark mode skips audio and profile writes.

```sh
SDL_VIDEO_DRIVER=offscreen STARFALL_SIZE=640x360 STARFALL_FRAMES=3 ./starfall --benchmark
```

For software rendering on Mesa, add `LIBGL_ALWAYS_SOFTWARE=1` to the command. An offscreen run still needs a working OpenGL 4.5 implementation.

## Reproduce a scene

This example starts in Kestrel Canyon and writes the final frame to a temporary directory.

```sh
capture_dir=$(mktemp -d)
SDL_VIDEO_DRIVER=offscreen STARFALL_SIZE=1920x1080 STARFALL_SECTOR=4 \
  STARFALL_STEP=480 STARFALL_FRAMES=240 STARFALL_CAPTURE="$capture_dir/canyon.png" \
  ./starfall --benchmark
printf '%s\n' "$capture_dir/canyon.png"
```

| Variable | Meaning in benchmark mode |
| --- | --- |
| `STARFALL_SIZE` | Drawable size, for example `1280x720` |
| `STARFALL_STEP` | Initial simulation steps, default 480. Set 0 for the title |
| `STARFALL_FRAMES` | Measured frames, 1–10,000, default 240 |
| `STARFALL_SECTOR` | Sectors 1–6, or 7–12 for the next loop. Use a positive start step |
| `STARFALL_STYLE` | 0 shaded ASCII, 1 clean 3D, 2 ultra 3D, 3 dense ASCII, 4 retro low |
| `STARFALL_DENSITY` | ASCII density from −5 to +7 |
| `STARFALL_SCREEN` | `pause`, `hangar`, `medal`, `demo`, `victory` or `over` |
| `STARFALL_CAPTURE` | Output PNG path. Use a new path for each capture |

To compare frame times, omit `STARFALL_CAPTURE`, use a release build, and hold the driver, scene, resolution, style and frame count constant. Record the reported microseconds per frame and renderer. Software and hardware timings are not directly comparable.

## Interactive checks

To protect your normal profile, launch both modes with a temporary state directory.

```sh
state=$(mktemp -d)
XDG_STATE_HOME="$state" ./starfall --windowed
XDG_STATE_HOME="$state" ./starfall --terminal
```

Launch, steer, pause, resume, return to the title and quit. Change a volume setting and confirm the next launch restores it. Check terminal resizing and window focus loss when changing input. For audio work, listen across a transition between title and gameplay. For window diagnostics, use `STARFALL_STATS=1` or press **F3**. `STARFALL_MUTE=1` silences the window without replacing the saved sound preference.
