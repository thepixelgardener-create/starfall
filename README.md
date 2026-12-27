# Starfall

An arcade space shooter for Linux, written in [Blood](https://github.com/anomalyco/blood) with an **OpenGL 4.5 Core Profile** GPU ASCII/3D renderer, six distinct sectors (including a low-orbit planet surface level and black hole core), independently destructible boss parts, SDL3 gamepad + rumble support, persistent profile & medals, and a procedural synthwave soundtrack.

![Starfall title screen with separate Music and SFX bars and a twin-engine interceptor above a ringed planet](screenshot.png)

## Play

Launch **Starfall** or run `./starfall` for fullscreen. Use `./starfall --windowed` for a resizable window or `./starfall --terminal` for the terminal edition. Both editions share the same simulation, six sectors, destructible boss parts, persistent profile, and synthwave soundtrack. `./starfall --help` lists every option.

Press **Space** (or **A** / **RT** on a gamepad) to launch. Your ship fires automatically. A tap moves it a little; held ahead or back, the thrust builds up for a dash. Keep moving, target glowing boss wing turrets and shield pods, chain kills for up to a **×4** score multiplier, and save a bomb for tight spots. A bomb is never spent on an empty sky.

Leave the title alone for 20 seconds and the autopilot shows a **demo** of one of the sectors. Space or a click launches straight out of it, any other key goes back to the title.

| Control | Action |
| --- | --- |
| WASD, arrows, mouse, or left stick / D-pad | Steer (or select Hangar upgrade card) |
| Space, Enter, left click, or gamepad A / B / RB / RT | Launch, resume, retry, confirm upgrade, or detonate bomb |
| Tab / G (Title & Game Over) or gamepad Back | Cycle difficulty (**Easy** / **Normal** / **Hard**) |
| 1 / 2 / 3 (Stage Clear Hangar) | Install **Overdrive**, **Aegis Hull**, or **Thrusters** ship upgrade |
| P, Esc, or gamepad Start | Pause or resume (Start also launches and retries) |
| T, or gamepad Back (Pause); T or Esc (Game Over) | Leave for the title; the run still counts |
| 1 / 2 | Turn **music** volume down / up (0–100%) |
| 3 / 4 | Turn **SFX** volume down / up (0–100%) |
| M or gamepad X | Cycle through all audio, SFX only, and muted |
| V or gamepad Y | Cycle 5 looks: **Shaded ASCII**, **Clean 3D**, **Ultra 3D**, **Dense ASCII**, **Retro Low** |
| − / + / 0, or gamepad LB / Back in flight | Adjust ASCII detail (**−5 Ultra-Fine** to **+7 Low-Res**) or reset |
| F or F11 | Toggle fullscreen |
| F3 | Show FPS, resolution, and OpenGL 4.5 status |
| Q | Quit |

## Six Sectors & Destructible Bosses

Each sector runs 45 seconds of handcrafted waves before a three-phase dreadnought arrives with a destructible armor bar and **2 to 4 independently targetable 3D parts** (wing turrets, shield generators, and plasma pods). Destroying wing turrets removes their flanking fire; shattering a shield pod strips the boss's armor mitigation immediately; destroying plasma pods weakens its volleys. A beaten boss takes two seconds to blow up, during which nothing can hurt you, and a sector without a single hit pays a **FLAWLESS** bonus. After Sector 6 the campaign loops (`II`, `III`, …) with remixed waves.

1. **Ember Reach** — 5-plane parallax nebula & ringed gas giant. Curved scout squadrons, weavers, walls, and **Warden** (2 destructible wing turrets).
2. **Shard Belt** — Cracked magma planet & dense parallax **asteroid fields** with fracturing rocks and glowing **crystal-veined ore asteroids** (guaranteed powerup drops), diving darts, and **Lasher** (2 destructible pincer turrets).
3. **Iron Veil** — Counter-rotating artificial Dyson sun & gliding orbital girders. Gun lines, heavy twin-hull **Cruisers**, and **Bastion** (2 turrets + shield pod).
4. **Kestrel Canyon *(Planet Surface Level)*** — Low-orbit flight over terraced canyons, glowing geothermal rivers, plateau outposts, cloud shadows, and a 2× parallax cumulus cloud deck. Planetary AA **Turrets**, fast **Strikers**, and **Sovereign** (2 turrets + shield pod).
5. **Cryo Drift** — Glacial ice moon, dual-layer aurora curtains, and parallax ice shards. Striker squadrons, crystal asteroid belts, Cruisers, and **Glacier** (2 turrets + shield pod).
6. **Abyssal Core** — Swirling black hole accretion disk with relativistic jets and a beat-pulsing Einstein photon ring. Elite Cruisers, Turrets, Strikers, and **Nexus** (4 destructible parts: 2 wing turrets + shield pod + plasma pod).

After every boss the hangar installs one of three upgrades, each with four levels: **Overdrive** (gun power and fire rate, and at the top level a five-way shot), **Aegis Hull** (repair, full shields, and a longer safe time after a hit) or **Thrusters** (speed and two bombs). It takes no choice for the first 0.4 seconds, so a late bomb press can't pick one for you.

Rapid kills build a **×2 / ×3 / ×4 chain multiplier**; the meter beside the playfield shows the chain and the time left for the next kill. An **extra ship** comes at 5,000 points, then at 10,000, 20,000 and so on. **6 medals** are announced the moment you win them, and the title names one that is still missing. Your best score, runs, medals, separate Music/SFX volumes, audio mode, difficulty, display style and glyph density persist automatically in `~/.local/state/starfall/profile.txt`. A run counts once however it ends, also when you quit in the middle.

## OpenGL 4.5 Renderer & Procedural Audio

- **OpenGL 4.5 Core Profile (`gpu/`):** Direct State Access (DSA), triple-buffered persistent coherent ring SSBOs/VBOs with `GLsync` fences and AVX2 non-temporal streaming writes, bucketed instanced faceted retro-3D ships (including the **Valkyrie-IX** player fighter, which leans into its turns, lifts its nose as the engines flare ahead, drops back on braking jets in its wings, and shows live hull/shield battle damage) with up to **64 scalar-accumulated dynamic lights**, CRT scanlines, a tall vertical arcade corridor (`≤76×92` world units), 5 quality tiers (**Shaded ASCII** / **Clean 3D** / **Ultra 3D** / **Dense ASCII** / **Retro Low**), and **GL 4.5 Compute Shaders** (`blur.comp`, `cells.comp`) delivering about **6 ms/frame at 4K Ultra 3D** and **3 ms/frame at 1080p** on integrated AMD Radeon graphics. Bloom is a true Gaussian in three compute passes, and ships, shots, sparks and blasts are interpolated between the 60 Hz simulation steps for displays that refresh faster.
- **Reactive Space-Time Warp & Beat Sync:** A critically damped 64×36 coupled spring grid adds a crisp shockwave snap around explosions and bombs, while sectors subtly pulse on the 125 BPM synthwave beat.
- **Procedural Synthwave & Retro Combat SFX:** Eight original 125 BPM synthwave themes (Title, 6 distinct sector themes, and Boss) plus 19 overhauled retro combat effects (FM-swept stereo plasma lasers, saturated sub-drop + debris explosions, cinematic brass/drum bomb cascades) synthesized at 48 kHz in an isolated child process via PipeWire (`pw-cat`), using Blood's `AnalogPolySynth`, `ReeseBass`, `CinemaDrum`, `BraamHorn`, `ModalVoice`, `TensionRiser`, and multi-mode damped-sine chimes—verified with both `audio.analyze_qa` and `audio.CriticReport`.

## Build & Install

Requires Blood 0.0.19, a C23 compiler with `#embed` support, SDL3, and an OpenGL 4.5+ driver. Shaders are embedded directly in the binary.

```sh
blood test --release
blood build starfall.main --release -o ./starfall
./starfall --windowed
```

Install the executable, icon, and desktop entry:

```sh
install -Dm755 starfall "$HOME/.local/bin/starfall"
install -Dm644 icon.png "$HOME/.local/share/icons/hicolor/256x256/apps/starfall.png"
mkdir -p "$HOME/.local/share/applications"
sed "s|/home/frueh/.local/bin/starfall|$HOME/.local/bin/starfall|g" Starfall.desktop > "$HOME/.local/share/applications/Starfall.desktop"
```

## Benchmark

```sh
SDL_VIDEO_DRIVER=offscreen STARFALL_SIZE=1920x1080 STARFALL_SECTOR=4 \
  STARFALL_STEP=480 STARFALL_FRAMES=240 ./starfall --benchmark
```

Set `STARFALL_STEP=0` for the title screen, `STARFALL_SECTOR=1..6` for any sector, `STARFALL_STYLE=0..4` and `STARFALL_DENSITY=-5..7` for the look, `STARFALL_SCREEN=pause|hangar|medal|demo|victory|over` for one of the other screens, and `STARFALL_CAPTURE=/tmp/starfall.png` to capture the final frame. A benchmark never touches your profile.

For a real run, `STARFALL_STATS=1` prints the frame rate once a second and `STARFALL_MUTE=1` starts the window without sound.

## License & Credits

Licensed under the [MIT License](LICENSE). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for open-source Blood ecosystem projects whose patterns inspired parts of Starfall.
