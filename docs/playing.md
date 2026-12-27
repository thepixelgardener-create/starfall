# Playing Starfall

Run `./starfall` for fullscreen. Use `./starfall --windowed` for a resizable window or `./starfall --terminal` for the terminal edition. Both editions share the same simulation, six sectors, destructible boss parts, persistent profile, and synthwave soundtrack. `./starfall --help` lists every option.

Press **Space** (or **A** / **RT** on a gamepad) to launch. Your ship fires automatically. Tap to make a small correction. Hold forward or back to build thrust for a dash. Keep moving, target glowing boss wing turrets and shield pods, chain kills for up to a **×4** score multiplier, and save a bomb for tight spots. A bomb is never spent on an empty sky.

Leave the title alone for 20 seconds and the autopilot shows a **demo** of one of the sectors. Press Space or click to launch straight from the demo. A steering key takes you back to the title.

## Controls

| Control | Action |
| --- | --- |
| WASD, arrows, mouse, or left stick / D-pad | Steer (or select Hangar upgrade card) |
| Space, Enter, left click, or gamepad A / B / RB / RT | Launch, resume, retry, confirm upgrade, or detonate bomb |
| Tab / G (Title & Game Over) or gamepad Back | Cycle difficulty (**Easy** / **Normal** / **Hard**) |
| 1 / 2 / 3 (Stage Clear Hangar) | Install **Overdrive**, **Aegis Hull**, or **Thrusters** ship upgrade |
| P, Esc, or gamepad Start | Pause or resume (Start also launches and retries) |
| T or gamepad Back while paused, T or Esc after game over | Leave for the title. The run still counts |
| 1 / 2 outside the hangar | Turn **music** volume down / up (0–100%) |
| 3 / 4 outside the hangar | Turn **SFX** volume down / up (0–100%) |
| M or gamepad X | Cycle through all audio, SFX only, and muted |
| V or gamepad Y | In the window, cycle through **Shaded ASCII**, **Clean 3D**, **Ultra 3D**, **Dense ASCII**, **Retro Low**. In the terminal, V switches between rendered and classic ASCII. |
| − / + / 0, or gamepad LB / Back in flight | Adjust ASCII detail (**−5 Ultra-Fine** to **+7 Low-Res**) or reset |
| F or F11 | Toggle fullscreen |
| F3 | Show FPS, resolution, and OpenGL 4.5 status |
| Q | Quit |

Fullscreen, display density, gamepad support and the F3 overlay belong to the native window.

## Sectors and bosses

Each sector has 45 seconds of waves. Once the remaining enemies are gone, a three-phase dreadnought arrives. Pick off wing turrets to stop flanking fire, break shield generators to strip armor protection and destroy plasma pods to weaken volleys. You are safe during the two-second boss explosion. Finish the sector without a hit to earn a **Flawless** bonus.

| Sector | What to watch for | Boss and targets |
| --- | --- | --- |
| 1 · Ember Reach | Curving scouts, weavers and walls against a ringed gas giant | **Warden** with two wing turrets |
| 2 · Shard Belt | Fracturing rocks and diving darts. Glowing ore asteroids always drop a pickup | **Lasher** with two pincer turrets |
| 3 · Iron Veil | Gun lines and twin-hull cruisers among orbital girders | **Bastion** with two turrets and a shield pod |
| 4 · Kestrel Canyon | Low-altitude flight past canyon walls, ground turrets and fast strikers | **Sovereign** with two turrets and a shield pod |
| 5 · Cryo Drift | Striker squadrons, crystal belts and cruisers over a glacial moon | **Glacier** with two turrets and a shield pod |
| 6 · Abyssal Core | Strikers, cruisers and turrets against a black hole and its jets | **Nexus** with two turrets, a shield pod and a plasma pod |

After Sector 6 the campaign loops with remixed waves. From then on, every boss carries both pods.

## Hangar upgrades

After a boss fight, pick one of three upgrades. Each has four levels. The hangar waits 0.4 seconds before accepting a choice so a late bomb press cannot select a card.

| Key | Upgrade | Effect |
| --- | --- | --- |
| 1 | Overdrive | Improve the gun and fire rate, up to a five-way shot |
| 2 | Aegis Hull | Repair one ship, refill shields and extend protection after a hit |
| 3 | Thrusters | Gain speed and two bombs |

## Scoring and medals

Chain three kills for **×2**, six for **×3** and ten for **×4**. Watch the meter beside the playfield to see how long you have to land the next kill. Extra ships start at 5,000 points and the threshold doubles each time. You can hold up to five lives.

| Medal | How to earn it |
| --- | --- |
| Untouchable Sector | Clear a sector without taking a hit |
| Armor Breaker | Shatter a boss's armor |
| Full Wave Sweep | Destroy every enemy in one wave |
| 4x Chain | Chain ten kills |
| Iron Veil Victor | Beat the boss of Iron Veil |
| Ace Pilot 25k | Score 25,000 points in one run |

## Saved progress

Starfall saves records, runs, medals, audio levels, difficulty and window settings in `$XDG_STATE_HOME/starfall/profile.txt` or, by default, `~/.local/state/starfall/profile.txt`. A run counts once even if you quit in the middle.
