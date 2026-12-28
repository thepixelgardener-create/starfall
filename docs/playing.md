# Playing Starfall

Run `./starfall` for fullscreen. Use `./starfall --windowed` for a resizable window or `./starfall --terminal` for the terminal edition. Both editions share the same 60 Hz simulation, **100-level four-faction campaign**, **Graze → Slipstream Overdrive** combat hook, destructible boss parts, persistent profile, and a dual switchable **Amiga Cruise / Chillwave** soundtrack over native SDL3 audio (with automatic `pw-cat` fallback, or set `STARFALL_AUDIO=pw-cat`). `./starfall --help` lists every option.

Press **Space** (or **A** / **RT** on a gamepad) to launch. Your ship fires automatically, keeping center coverage at every gun rank. Tap to make a small correction (brief taps register even between frames), or hold forward/back to build thrust for a dash. Skim enemy fire with your outer wingtips to **Graze** for bonus score, combo sustain, and **Overdrive** charge. Target glowing boss wing turrets and pods, chain kills for up to **×4** (**×8** during Overdrive), and deploy your **Nova Bomb** tactically: it starts as a compact 16-cell blast with an 8-second cooldown and never wastes a charge while cooling down or when no threats are inside your blast radius. Pressing two bomb keys together spends only one.

Field pickups are intentionally scarce and drawn as clean glowing silhouettes (no brackets or text banners obscuring nearby bullets). The moment you catch a pickup or buy an upgrade, the matching HUD gauge pulses and a clear status pill reports exactly what changed (such as `GUN LV2 - CENTER + SIDE`, `SHIELD 2/2`, or `SHIELD FULL +60 CR`).

Switching display modes or resizing the window mid-flight never shifts your ship, enemies or safe lanes; in the terminal, shrinking the window too small for the active field automatically pauses the run until it fits again.

**Try this on your first launch.** Start in Act I and hold your line. Let the first two cyan pairs skim your wings. Slide across when the gap moves and line up your nose between the next two lights. A clean double graze adds up to 24% charge. The cyan practice shots dissolve on contact with your nose. The red shots that flank the fourth pair are live. If you land the opening kill and all four pairs, your first Break can wipe out those red shots.

Leave the title alone for 20 seconds and the autopilot shows a **demo** cycling across the four faction fronts. Press Space or click to launch straight from the demo. A steering key takes you back to the title.

## Controls

| Control | Action |
| --- | --- |
| WASD, arrows, mouse, or left stick / D-pad | Steer (or select Hangar upgrade card) |
| Space, Enter, left click, or gamepad A / B / RB / RT | Launch, resume, retry, confirm upgrade, or detonate bomb |
| C, `[` / `]` (Title & Game Over), or gamepad LB | Jump starting Act (**I: Machines L1**, **II: Space Aliens L26**, **III: The Tau L51**, **IV: Space SI L76**) |
| K or click **CATALOG** (Title) | Open the interactive **Asset Catalog** (**Ship** & upgrades, **Enemies** & bosses, 24 live **Sounds**, and live **Soundtrack** jukebox) |
| Tab / G (Title & Game Over) or gamepad Back | Cycle difficulty (**Easy** / **Normal** / **Hard**) |
| 1–6 / L (Ship Upgrade Bay) | Buy **Weapons**, **Shield Cap**, **Hull Armor**, **Nova Stock**, **Nova Blast**, or **Thrusters** with Credits (`L` launches) |
| Space, Enter, click or gamepad A on victory | Keep the ship, score and upgrades for the next loop. Choose a hangar card to continue |
| T or gamepad Back on victory | Finish the run and return to the title |
| P, Esc, or gamepad Start | Pause or resume (Start also launches and retries) |
| T or gamepad Back while paused, T or Esc after game over | Leave for the title. The run still counts |
| 1 / 2 outside the hangar | Turn **music** volume down / up (0–100%) |
| 3 / 4 outside the hangar | Turn **SFX** volume down / up (0–100%) |
| M or gamepad X | Cycle through all audio, SFX only, and muted |
| O | Switch soundtrack between **Amiga Cruise** (default) and **Chillwave** |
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

Pick off boss wing turrets to cut flanking fire (shattering any hardpoint vaporizes nearby enemy shots), break shield generators to strip armor protection, and destroy plasma pods to weaken volleys and shock the hull. Each of the 20 bosses has a named special. Watch for the charge warning, then dodge the pattern; when a green safe-lane corridor opens during a boss curtain, escort fire stays clear of that gap until the final row passes. Foundry Lord opens Meltdown with accelerating rockets. Rail Lord fires Rail Salvo down alternating locked columns. Paradox Core sends fast shots through a slower wave in Time Slip. When **Core Exposed** appears, you have 1.5 seconds to deal double hull damage. While stragglers remain after a regular level's wave schedule ends, the HUD shows **LAST ENEMIES**; **CLEAR** appears only once the level is won and safe. Finish a level without taking a hit to earn a **Flawless** bonus, settled immediately on clear alongside Act and campaign rewards. Defeating **The Architect** on Level 100 opens a victory report. Return to the title or press **Space** to continue into the next loop. A last shot that kills The Architect after losing your final ship still counts as a win with full victory credit and the victory report. In that case you can retry from the beginning of your selected Act.

## Campaign variety and heavy enemy classes

Every 25-level Act runs a non-repeating wave schedule across classic formations and encounter archetypes — including **Crossfire**, **Gauntlet**, **Flank Raid**, **Ring Vortex**, **Heavy Convoy**, **Rock Stations**, **Missile Salvo**, and **Viper Wing** — while Cruisers fire distinct faction-specific salvos and rotating **Sector Twists** reshape combat (`BOUNTY HUNT` high-credit cruisers, `METEOR STORM` debris bands, `ION SURGE` faster fire with `+50%` graze charge & Credits, `SIEGE SECTOR` `+25%` Credits, and `SWARM RUSH` faster tempo with chain Credits).

Beyond scouts, weavers, darts, gunners, cruisers, strikers, and surface turrets, specialist classes and fortified stations reshape combat across all four factions:

- **Viper (`VIPER WING`)**: Agile twin-boom flankers that bank sharply across the lane and fire rapid twin spreads.
- **Bomber (`MISSILE SALVO`)**: Heavy armored missile corvettes with twin ordnance bays launching destructible homing warheads.
- **Asteroid Gun Outpost & Rocket Silo (`ROCK STATIONS`)**: Drifting asteroid stations fortified with embedded twin gun turrets or quad rocket launcher batteries.
- **Destructible Homing Missiles**: Targetable warheads launched by Bombers and Rocket Silos that track toward your fighter — shoot them down out of the sky for points and Credits before they close in.
- **Bulwark (`SHIELD WALL`)**: Wide heavy blockade ships that anchor in mid-arena behind a glowing frontal energy barrier. The barrier physically blocks forward flight and absorbs straight-ahead fire — flank around the corridor gaps or shatter its shield for an Overdrive surge.
- **Rocket Gunship (`ROCKET WING`)**: Heavy retro-rocket ships outfitted with twin independent wing-mounted turrets and underslung missile bays that fire aimed turret crossfire plus indestructible accelerating rocket salvos.

## Ship Upgrade Bay

On Normal difficulty you launch in a lean stock **MK.I** fighter (`1` Hull, `1` Shield, `1` Gun, `1` Nova Bomb) and build it into an apex warbird over your run. Your ship docks at the **Ship Upgrade Bay** after every cleared level. Earn **Credits (`CR`)** from kills, wave sweeps, mission clear payouts, armor shatters, flawless clears, bounty cruisers, and capped-pickup salvage, then invest them into six ship systems while inspecting your rotating 3D `VALKYRIE-IX` in the dry dock. Hovering any upgrade projects a glowing **holographic blueprint** or overclock hardpoint preview and callout onto your fighter; installing upgrades bolts permanent 3D hardware modules and energized emitters onto your hull across all four tiers in both the hangar and live flight. You can buy multiple upgrades in one dock — or recharge shields, repair hull, and load Nova stock once maxed — before clicking **Launch** or pressing `L`. The bay waits 0.4 seconds on entry so a late bomb press cannot accidentally buy a module.

| Key | System | Progression (4 ranks) & visible airframe hardware |
| --- | --- | --- |
| 1 | **Weapons** | Raises gun cap (`1 -> 4`), accelerates fire rate, unlocks 5-way barrage at MAX; bolts on **Twin Rail-Cannons** & **Quad Blasters + Nose Lance** |
| 2 | **Shield Cap** | Expands shield capacity (`1 -> 4`), refills shields, auto-recharges on clears at MAX; bolts on **Aegis Emitter Fins** & **Aegis Projector Rails** |
| 3 | **Hull Armor** | Expands max hull (`1 -> 5`), repairs hull, extends post-hit safety, adds respawn shield & boss auto-repair; bolts on **Stealth Canards** & **Twin Ace V-Tails** |
| 4 | **Nova Stock** | Expands Nova Bomb capacity (`1 -> 5`) and shortens bomb cooldown (`8s -> 4s`); bolts on **Wing Nova Pods** |
| 5 | **Nova Blast** | Expands blast radius (`16 -> 24 -> 34 -> 46 -> Full-Screen`) and raises blast damage (`12 -> 28`); bolts on **Dorsal Supernova Core** |
| 6 | **Thrusters** | Boosts flight speed (`+12%` per rank) and Overdrive charge rate (`+15%` per rank); bolts on **Afterburner Shrouds** & **Outboard Mach Boosters** (expanding exhaust nozzles from 2 to 5) |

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

The flight report names what dealt the final hit (and how many bombs remained unused) alongside how close you came to defeating a boss, beating your personal best or earning a medal. Progress toward a single-run medal starts over on retry. Earned medals stay unlocked. Press **Space** to try again, or switch the starting Act and difficulty first.

## Saved progress

Starfall saves records, runs, medals, audio levels, soundtrack choice, difficulty, reduced-motion preference, and window settings in `$XDG_STATE_HOME/starfall/profile.txt` or, by default, `~/.local/state/starfall/profile.txt`. Each combination of starting Act and difficulty has its own best score and furthest level. Older saves keep their medals, settings and all-time totals. Their scores had no starting Act or difficulty attached, so the new categories start empty. A run counts once even if you continue through several loops or quit in the middle. Multiple open sessions merge runs, boss totals, category bests, medals and locally changed preferences safely through a lock file so closing an idle copy never erases progress. Unreadable profile files are preserved untouched with an on-screen warning, and failed writes retry automatically.
