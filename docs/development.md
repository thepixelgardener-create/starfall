# Building Starfall on Linux

Run the following commands in the directory containing [package.blood](../package.blood). Use the same directory for tests. The version test reads the manifest from the current directory.

## Prerequisites

- **Linux x86-64** with an x86-64-v3 capable CPU for the supplied Blood archive.
- **Blood 0.0.19** and the matching `std-store`. Keep them together.
- **Git** for fetching the dependencies pinned in [package.lock](../package.lock).
- **Clang** with C23 `#embed` and `-std=c23` support, system development headers, SDL3 and OpenGL development files. The [manifest](../package.blood) links SDL3, GL and libm into one executable, including for terminal play.
- **OpenGL 4.5 Core** for the window and offscreen benchmark. A real terminal is sufficient to play with `--terminal`.
- **SDL3 audio** for playback in the isolated mixer child (with **PipeWire** `pw-cat` fallback on Linux; the game also runs silently).

On Arch Linux, use the following command to install the build and rendering packages.

```sh
sudo pacman -S --needed base-devel git curl clang sdl3 libglvnd mesa
```

Use the driver appropriate for your GPU. Other distributions may package SDL3 and OpenGL headers separately from the runtime libraries.

## Set up Blood

If `blood --version` already reports 0.0.19, continue to the build. Otherwise, on Linux x86-64 run

```sh
./scripts/setup-blood.sh
export PATH="$PWD/.toolchain:$PATH"
blood --version
```

The [setup script](../scripts/setup-blood.sh) downloads the [0.0.19 release archive](https://github.com/anomalyco/blood/releases/tag/v0.0.19) with curl and checks its SHA-256 digest before extracting it into `.toolchain/`. It leaves an existing installation in place. The PATH change lasts for this shell. On an existing checkout with a local `./blood` wrapper, use `./blood` in place of `blood` throughout.

## Build and run

```sh
blood pkg fetch
blood check
blood build starfall.main --release -o ./starfall
./starfall --version
./starfall --windowed
```

The first fetch uses the network. With dependencies already cached, `blood pkg fetch --offline` checks local availability. See [testing](testing.md) for the release suite and GPU checks.

The compiler reads the Blood sources and builds [four C files](../gpu/) (`video.c`, `window.c`, `hud.c`, `audio.c`). The C preprocessor embeds [the shaders](../gpu/shaders/) at build time. You can run the resulting executable outside the repository. Rebuild whenever the Blood, native code or shaders change.

## Optional desktop installation

These commands install the built game and [launcher](../packaging/linux/Starfall.desktop) for the current user. They replace any existing Starfall files at the same destinations.

```sh
install -Dm755 starfall "$HOME/.local/bin/starfall"
install -Dm644 assets/icon.png "$HOME/.local/share/icons/hicolor/256x256/apps/starfall.png"
install -Dm644 packaging/linux/Starfall.desktop "$HOME/.local/share/applications/Starfall.desktop"
```

The desktop session must have `$HOME/.local/bin` on its PATH. The optional **Play in Ghostty** action requires Ghostty. The command `./starfall --terminal` works from other terminals.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Missing standard library | Keep the downloaded `blood` executable beside its own `std-store` directory. |
| Unknown `#embed` directive | Check `clang --version`. Select a compiler that supports C23 embedding with `BLOOD_CC=/path/to/clang`. |
| SDL3 header or link error | Check `pkg-config --modversion sdl3` and the OpenGL development package. |
| Black window or context error | Use `STARFALL_STATS=1 ./starfall --windowed` to inspect the driver or try the [software renderer](testing.md#offscreen-rendering). |
| No audio | Check SDL3 audio device availability or test fallback with `STARFALL_AUDIO=pw-cat ./starfall --windowed` (verify `command -v pw-cat`). Press **M** to cycle audio modes. |
| Terminal says it needs a TTY | Run the executable directly in an interactive terminal with both input and output attached. |
