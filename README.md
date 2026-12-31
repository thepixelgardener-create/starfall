# Starfall

Fly a twin-engine interceptor through 100 levels across four Acts. Graze enemy fire to trigger Slipstream Overdrive, build a ×8 chain and pick apart 20 bosses. Starfall is a Linux arcade shooter written in [Blood](https://github.com/anomalyco/blood). Play in a native OpenGL window or run the same campaign in your terminal.

[New in 0.24](docs/playing.md#new-in-024) · [Player guide](docs/playing.md) · [Build and install](docs/development.md) · [Architecture](docs/architecture.md) · [Decisions](docs/decisions/README.md) · [Contributing](CONTRIBUTING.md)

![Starfall title screen with a twin-engine interceptor above a ringed planet](docs/images/screenshot.png)

## First flight

On Linux x86-64, install Git, curl, Clang with C23 `#embed` support and the SDL3 and OpenGL development files. The window needs an OpenGL 4.5 driver. Audio uses SDL3 with an optional PipeWire `pw-cat` fallback.

```sh
git clone https://github.com/thepixelgardener-create/starfall.git
cd starfall
./scripts/setup-blood.sh
export PATH="$PWD/.toolchain:$PATH"
blood pkg fetch
blood build starfall.main --release -o ./starfall
./starfall --windowed
```

Already have Blood 0.0.28 on your PATH? Skip the setup script and the export. For desktop installation or help with dependencies, see the [Linux setup guide](docs/development.md).

Press **C** to choose a starting Act and **Space** to launch. Steer with **WASD**, the arrows, a mouse or a gamepad. Your ship fires automatically. Press **Space** again to drop a bomb, **P** to pause, **R** for reduced motion or **Q** to quit.

| Command | Mode |
| --- | --- |
| `./starfall` | Fullscreen with a terminal fallback |
| `./starfall --windowed` | Resizable window with five display styles |
| `./starfall --terminal` | Terminal with classic or shaded ASCII |
| `./starfall --help` | All command-line options |

**For your first Overdrive**, start in Act I. Hold steady for two cyan pairs, then follow the moving gap. Each clean wing pass charges the meter. Keep the red shots off your nose.

The [player guide](docs/playing.md) covers controls, destructible boss parts, hangar upgrades, medals and saved progress.

## Inside the repository

| Location | What lives there |
| --- | --- |
| [`package.blood`](package.blood) · [`package.lock`](package.lock) | Compiler pin, dependencies and native linking |
| [`src/main.blood`](src/main.blood) · [`src/game/`](src/game/) | Entry point, controls, fixed-step simulation, sectors, replays and profiles |
| [`src/render/`](src/render/) · [`gpu/`](gpu/) | Models, animation, the Blood/C interface, SDL3 and [GLSL shaders](gpu/shaders/) |
| [`src/terminal/`](src/terminal/) | Software rendering, glyphs and terminal HUD |
| [`src/audio/`](src/audio/) | Procedural soundtrack, effects, mixing and playback |
| [`tests/`](tests/) | Blood test suites, including replay and render checks |
| [`assets/`](assets/) · [`packaging/linux/`](packaging/linux/) | Icons and Linux desktop entry |
| [`scripts/`](scripts/) · [`.github/`](.github/) | Local compiler setup, CI and contribution templates |
| [`docs/`](docs/README.md) · [`AGENTS.md`](AGENTS.md) | Guides, architecture decisions and Blood conventions for agents |

Run `blood test --release` from the repository root. See [testing and benchmarking](docs/testing.md) for focused tests, reproducible scene captures and a headless rendering check.

## License

Starfall is [MIT licensed](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md) for projects that informed the implementation.
