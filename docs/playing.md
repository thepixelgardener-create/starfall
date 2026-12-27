# Playing Starfall

Run `./starfall` for fullscreen. Use `./starfall --windowed` for a resizable window or `./starfall --terminal` for the terminal edition. Both editions share the same 60 Hz simulation, **100-level four-faction campaign**, **Graze → Slipstream Overdrive** combat hook, destructible boss parts, persistent profile, and synthwave soundtrack over native SDL3 audio (with automatic `pw-cat` fallback, or set `STARFALL_AUDIO=pw-cat`). `./starfall --help` lists every option.

Press **Space** (or **A** / **RT** on a gamepad) to launch. Your ship fires automatically. Tap to make a small correction, or hold forward/back to build thrust for a dash. Skim enemy fire with your outer wingtips to **Graze** for bonus score, combo sustain, and **Overdrive** charge. Target glowing boss wing turrets and pods, chain kills for up to **×4** (**×8** during Overdrive), and save a bomb for tight spots. A bomb is never spent on an empty sky.

**Try this on your first launch.** Start in Act I and hold your line. Let the first two cyan pairs skim your wings. Slide across when the gap moves and line up your nose between the next two lights. A clean double graze adds up to 24% charge. The cyan practice shots dissolve on contact with your nose. The red shots that flank the fourth pair are live. If you land the opening kill and all four pairs, your first Break can wipe out those red shots.

Leave the title alone for 20 seconds and the autopilot shows a **demo** cycling across the four faction fronts. Press Space or click to launch straight from the demo. A steering key takes you back to the title.

## Controls

| Control | Action |
| --- | --- |
| WASD, arrows, mouse, or left stick / D-pad | Steer (or select Hangar upgrade card) |
| Space, Enter, left click, or gamepad A / B / RB / RT | Launch, resume, retry, confirm upgrade, or detonate bomb |
| C, `[` / `]` (Title & Game Over), or gamepad LB | Jump starting Act (**I: Machines L1**, **II: Space Aliens L26**, **III: The Tau L51**, **IV: Space SI L76**) |
| Tab / G (Title & Game Over) or gamepad Back | Cycle difficulty (**Easy** / **Normal** / **Hard**) |
| 1 / 2 / 3 (Boss Clear Hangar) | Install **Rapid Fire**, **Aegis Hull**, or **Thrusters** ship upgrade |
| Space, Enter, click or gamepad A on victory | Keep the ship, score and upgrades for the next loop. Choose a hangar card to continue |
| T or gamepad Back on victory | Finish the run and return to the title |
| P, Esc, or gamepad Start | Pause or resume (Start also launches and retries) |
| T or gamepad Back while paused, T or Esc after game over | Leave for the title. The run still counts |
| 1 / 2 outside the hangar | Turn **music** volume down / up (0–100%) |
| 3 / 4 outside the hangar | Turn **SFX** volume down / up (0–100%) |
| M or gamepad X | Cycle through all audio, SFX only, and muted |
| R | Toggle **reduced motion** (calms screen shake, bomb flashes, space warp, and rapid strobes while keeping gameplay and rumble intact) |
| V or gamepad Y | In the window, cycle through **Shaded ASCII**, **Clean 3D**, **Ultra 3D**, **Dense ASCII**, **Retro Low**. In the terminal, V switches between rendered and classic ASCII. |
| − / + / 0, or gamepad LB / Back in flight | Adjust ASCII detail (**−5 Ultra-Fine** to **+7 Low-Res**) or reset |
| F or F11 | Toggle fullscreen |
| F3 | Show FPS, GPU frame time (ms), resolution, and OpenGL 4.5 status |
| Q | Quit |

Fullscreen, display density, gamepad support, and the F3 overlay belong to the native window.

## Graze → Slipstream Overdrive

Your fighter's outer wingtips are high-risk, high-reward **graze zones**. A wing spark marks contact. Keep your nose clear until the shot passes the tail. The chime and **GRAZE** tag confirm the reward. A shot that hits your core before clearing the tail earns nothing.

- Each grazed shot awards **+25 × multiplier** points, extends your active chain timer, and charges the **Overdrive Core** (`+12%`). Kills (`+4%`), wave sweeps (`+12%`), boss hardpoints (`+18%`), and armor shatters (`+25%`) also feed the core.
- At **100%**, **Slipstream Overdrive Break** ignites automatically for **6 seconds**:
  - Nearby enemy bullets vaporize into golden score sparks (**+30 × multiplier** each).
  - Your ship enters **Hyper-Stream** fire rate (3-tick reload), doubles boss/part damage, and doubles your active score multiplier up to **×8**.
  - Each faction triggers a unique **Faction Resonance** during Overdrive:

| Act | Faction | Overdrive Resonance | Effect during Break |
| --- | --- | --- | --- |
| I | **The Machines** | `ARMOR SHRED` | Overdrive bolts rip **3×** damage through heavy boss armor plating |
| II | **The Space Aliens** | `SWARM FEED` | Every kill during Overdrive extends the Break timer (`+8` ticks) |
| III | **The Tau** | `PULSE AEGIS` | Every **6** wingtip grazes during Overdrive restores **+1 shield** |
| IV | **The Space SI** | `BULLET TIME` | Wider bullet-cancel radius (`13` cells) + **25% bullet-time slowdown** on enemy fire |

The timer pauses during level celebrations, warp and the wait for an offscreen boss. Taking a hit breaks the chain, ends Overdrive early and halves stored charge. Listen for a falling double hit when a shield breaks.

## 100-level campaign and four factions

The campaign spans **100 levels** across **4 factions** (25 levels each), divided into 20 named zones. Regular levels run 20 seconds of escalating formations; every **5th level** culminates in a named three-phase dreadnought with destructible turrets and pods. Levels **25**, **50**, **75**, and **100** are **Act Finale** boss battles.

| Act | Levels | Faction | Zones (5 levels each) | Act Finale Boss |
| --- | --- | --- | --- | --- |
| I | 1–25 | **The Machines** | Iron Perimeter, Slag Foundry, Steel Bastion, Kestrel Trench, Core Reactor | **Foundry Lord** (L25) |
| II | 26–50 | **The Space Aliens** | Spore Drift, Chitin Belt, Venom Nebula, Crimson Nest, Overmind Maw | **Star Devourer** (L50) |
| III | 51–75 | **The Tau** | Pulse Frontier, Cryo Cadre, Manta Corridor, Sept Canyon, Greater Citadel | **Tau Commander** (L75, Manta-class railgun carrier) |
| IV | 76–100 | **The Space SI** | Axiom Gate, Event Horizon, Fractal Vault, Paradox Rift, Singularity | **The Architect** (L100, Singularity engine) |

Pick off boss wing turrets to cut flanking fire (shattering any hardpoint vaporizes nearby enemy shots), break shield generators to strip armor protection, and destroy plasma pods to weaken volleys and shock the hull. Each of the 20 bosses has a named special. Watch for the charge warning, then dodge the pattern. Foundry Lord opens Meltdown with accelerating rockets. Rail Lord fires Rail Salvo down alternating locked columns. Paradox Core sends fast shots through a slower wave in Time Slip. When **Core Exposed** appears, you have 1.5 seconds to deal double hull damage. Finish a level without taking a hit to earn a **Flawless** bonus. Defeating **The Architect** on Level 100 opens a victory report. Return to the title or press **Space** to continue into the next loop. A last shot that kills The Architect after losing your final ship still counts as a win. In that case you can retry from the beginning of your selected Act.

## Heavy enemy classes

Beyond scouts, weavers, darts, gunners, cruisers, strikers, and surface turrets, two heavy specialist classes reshape corridor movement across all four factions:

- **Bulwark (`SHIELD WALL`)**: Wide heavy blockade ships that anchor in mid-arena behind a glowing frontal energy barrier. The barrier physically blocks forward flight and absorbs straight-ahead fire — flank around the corridor gaps or shatter its shield for an Overdrive surge.
- **Rocket Gunship (`ROCKET WING`)**: Heavy retro-rocket ships outfitted with twin independent wing-mounted turrets and underslung missile bays that fire aimed turret crossfire plus accelerating guided rocket salvos.

## Hangar upgrades

After every 5th-level boss fight, pick one of three upgrades. Each has four levels. The hangar waits 0.4 seconds before accepting a choice so a late bomb press cannot select a card.

| Key | Upgrade | Effect |
| --- | --- | --- |
| 1 | Rapid Fire | Improve the gun and fire rate, up to a five-way shot |
| 2 | Aegis Hull | Repair one ship, refill shields, and extend protection after a hit |
| 3 | Thrusters | Gain speed and two bombs |

## Scoring and medals

Chain three kills for **×2**, six for **×3**, and ten for **×4** — or **×2 / ×4 / ×6 / ×8** during Slipstream Overdrive. Watch the meter beside the playfield to see how long you have to land the next kill or wingtip graze. Extra ships start at 5,000 points and the threshold doubles each time (up to five lives).

| Medal | How to earn it |
| --- | --- |
| Untouchable Sector | Clear a level without taking a hit |
| Armor Breaker | Shatter a boss's armor |
| Full Wave Sweep | Destroy every enemy in one wave |
| 4x Chain | Chain ten kills |
| Iron Veil Victor | Clear three levels in one run, starting in any Act |
| Ace Pilot 25k | Score 25,000 points in one run |
| Wing Walker | Rack up 25 wingtip grazes in one run |
| Overdrive Ace | Trigger 3 Slipstream Overdrive Breaks in one run |
| Faction Bane | Defeat an Act Finale boss (Level 25, 50, 75, or 100) |
| Architect Slayer | Conquer Level 100 and defeat The Architect |

The flight report shows how close you came to defeating a boss, beating your personal best or earning a medal. Progress toward a single-run medal starts over on retry. Earned medals stay unlocked. Press **Space** to try again, or switch the starting Act and difficulty first.

## Saved progress

Starfall saves records, runs, medals, audio levels, difficulty, reduced-motion preference, and window settings in `$XDG_STATE_HOME/starfall/profile.txt` or, by default, `~/.local/state/starfall/profile.txt`. Each combination of starting Act and difficulty has its own best score and furthest level. Older saves keep their medals, settings and all-time totals. Their scores had no starting Act or difficulty attached, so the new categories start empty. A run counts once even if you continue through several loops or quit in the middle.
