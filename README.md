# Starfall

An arcade space shooter for Linux, written in [Blood](https://github.com/anomalyco/blood). Fly through three sectors, hunt supply ships and survive a three-phase boss at the end of each sector.

![Starfall title screen with a twin-engine ship above a ringed planet](screenshot.png)

## Play

Launch **Starfall** or run `./starfall` for fullscreen. Use `./starfall --windowed` for a resizable window or `./starfall --terminal` for the terminal edition. Both use the same rules and music.

Press **Space** to launch. Your ship fires automatically. Keep moving, line up shots, and save a bomb for a tight spot.

| Control | Action |
| --- | --- |
| WASD, arrows or mouse | Steer |
| Space, Enter or left click | Launch, resume or retry. In flight, spend a bomb to clear enemies and shots and damage the boss |
| P or Esc | Pause or resume during a run |
| M | Cycle through full audio, effects only and silent |
| 1 / 2 | Turn music down / up |
| 3 / 4 | Turn effects down / up |
| V | Cycle through shaded ASCII, clean 3D and dense ASCII |
| − / + / 0 | Shrink, enlarge or reset the ASCII characters |
| F or F11 | Toggle fullscreen |
| F3 | Show frame rate and output resolution |
| Q | Quit |

In the terminal, **V** switches between rendered and plain characters. Use your terminal's font size and fullscreen shortcuts for scaling. The minimum size is 60 columns by 22 rows. A terminal with the Kitty keyboard protocol supports continuous steering. Try the mouse if your terminal does not report key releases.

## Flying the sectors

Each sector has 45 seconds of scripted waves before the boss arrives. The top bar tracks wave progress, then switches to boss health. Each boss changes attacks twice. After Iron Veil the game loops, mixing and mirroring the formations.

- **Ember Reach** starts with scout formations. Find the opening in the wall and watch for the pincer before the Warden arrives.
- **Shard Belt** brings rock showers and diving darts. Red dashed lines warn of incoming dives. The Lasher guards the exit.
- **Iron Veil** opens with a gun line. Watch for the green **GAP** marker to slip through a curtain of fire when fighting the Bastion.

An amber marker flags a guaranteed supply drop. Green upgrades your gun, blue adds a shield and gold gives you a bomb. Clear an entire wave or finish a sector without taking a hit to earn bonus points. Extra ships come at 5,000 points, then 10,000, 20,000 and so on, up to five at once. Your best score lasts until you quit.

## Rendering and sound

Blood runs the simulation at 60 ticks per second. The native window targets the display refresh rate up to 144 Hz and interpolates movement. The game fits the arena when you start a run. Resizing mid-flight preserves its shape and collision boundaries. Change character size independently with **−** and **+**.

The GPU lights the ship models and draws the skies, exhaust, explosions and shields. A shader samples each cell on a 2 by 4 grid and selects a character from a table of 65,536 patterns. The scene buffer fits within 1536 by 960 pixels to keep the workload bounded on high-DPI displays. Final compositing, characters and gauges use the full output resolution.

The game synthesizes five original synthwave themes and 19 stereo effects in a separate process. Audio uses PipeWire's `pw-cat` at 48 kHz. Without it, the game runs silently.

## Build and install

Use Blood 0.0.19, a C23 compiler with `#embed` support, SDL3 and OpenGL 3.3 or later. The build embeds its shaders. Run these commands in the project directory with `blood` on your path.

```sh
blood test --release
blood build starfall.main --release -o ./starfall
./starfall --windowed
```

Install the executable, icon and desktop launcher for the current user. The optional terminal launcher uses Ghostty.

```sh
install -Dm755 starfall "$HOME/.local/bin/starfall"
install -Dm644 icon.png "$HOME/.local/share/icons/hicolor/256x256/apps/starfall.png"
mkdir -p "$HOME/.local/share/applications"
sed "s|/home/frueh/.local/bin/starfall|$HOME/.local/bin/starfall|g" Starfall.desktop > "$HOME/.local/share/applications/Starfall.desktop"
```

After rebuilding, repeat the executable install command.

## Benchmark

Run a silent, scripted flight on the OpenGL driver without display pacing. The report includes simulation and rendering time and waits for the GPU each frame. It does not measure live display FPS. Use **F3** during play for that.

```sh
SDL_VIDEO_DRIVER=offscreen STARFALL_SIZE=1920x1080 STARFALL_SECTOR=1 \
  STARFALL_STEP=3050 STARFALL_FRAMES=240 ./starfall --benchmark
```

Set `STARFALL_STEP=0` for the title screen. Set `STARFALL_CAPTURE=/tmp/starfall.png` to save the last frame.

## Source guide

- `world.blood`, `levels.blood` and `game.blood` handle combat, waves, bosses and input.
- `video.blood` sends models, particles and display data to the SDL3 and OpenGL code in `gpu/`.
- `models.blood`, `shapes.blood` and `glyphs.blood` supply geometry and character matching to both renderers.
- `music.blood`, `sound.blood`, `synth_audio.blood` and `sound_player.blood` cover composition, mixing, synthesis and playback.
- `view.blood`, `scene.blood` and `canvas.blood` drive the terminal renderer. `sprites.blood` and `sky.blood` supply its plain view.
