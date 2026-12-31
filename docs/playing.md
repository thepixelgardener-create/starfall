# Playing Starfall

Run `./starfall` for fullscreen. Use `./starfall --windowed` for a resizable window or `./starfall --terminal` for the terminal edition. Both editions share the same 60 Hz simulation, **100-level four-faction campaign**, **Graze → Slipstream Overdrive** combat hook, destructible boss parts, persistent profile, and a dual switchable **Amiga Cruise / Chillwave** soundtrack over native SDL3 audio (with automatic `pw-cat` fallback, or set `STARFALL_AUDIO=pw-cat`). `./starfall --help` lists every option.

Press **Space** (or **A** / **RT** on a gamepad) to launch. In Act I, your stock fighter starts with a single nose cannon and one Hull point on Normal or Hard, two on Easy. Later Acts give you a stronger starting loadout. Your ship fires automatically. Tap to make small corrections or hold forward or back to dash. Skim enemy fire with your wingtips to **Graze** and charge **Overdrive**. Chain kills for up to **×4** score, or **×8** during Overdrive.

Unlock Shield and Nova bays in the hangar, then catch cyan **Shield** pods and amber **Nova** charges to fill them. A Nova Bomb starts with a 16-cell radius. You keep the charge if the bomb is cooling down or there are no targets in range. Pressing two bomb keys together spends only one.

Switching display modes or resizing the window mid-flight never shifts your ship, enemies or safe lanes; in the terminal, shrinking the window too small for the active field automatically pauses the run until it fits again.

**Try this on your first launch.** Start in Act I and hold your line. Let the first two cyan pairs skim your wings. Slide across when the gap moves and line up your nose between the next two lights. A clean double graze adds up to 24% charge. The cyan practice shots dissolve on contact with your nose. Watch for the **`LIVE FIRE NEXT`** cue before the red shots flank the fourth pair — those are live. If you land the opening kill and all four pairs, your first Break can wipe out those red shots.

Leave the title alone for 20 seconds and the autopilot shows a **demo** cycling across the four faction fronts. Press Space or click to launch straight from the demo. A steering key takes you back to the title.

## New in 0.25

- **Complete 3D visual overhaul.** Every one of Starfall's 41 3D meshes—player fighter, all 10 modular hangar upgrades, field pickups, enemies, asteroids, crystal ore, destructible boss hardpoints and all six campaign dreadnoughts—is now a custom watertight Blender model baked into both the OpenGL and rendered terminal displays.
- **Sharper Hangar & Apex readability.** Upgraded 3D part cards in the Ship Upgrade Bay stand out clearly against the dock lighting, `VALKYRIE-IX APEX MK.V` keeps its cockpit and hardpoints crisp without central bloom whiteout, crystal ore spires contrast cleanly against dark obsidian rock, and wide bosses fit cleanly inside the Asset Catalog viewport.
- **Full 0.24 replay compatibility.** Simulation rules are unchanged, so 0.25 keeps the `SFR12` replay format and plays 0.24 recordings directly alongside your existing profile, medals and settings.

## New in 0.24

- **Watch the edges.** `>!` and `!<` mark the row where enemies will sweep in. Move clear of that row. A `^!` at the bottom warns of an interceptor climbing along the near wall. Steer inward far enough to clear your wings. Interceptors hold fire during the climb, but a collision can still cost you a ship. Replay Theater shows the same warnings.
- **Gun Boost lasts five seconds.** A green pickup or a six-kill chain raises your weapon by one tier, up to 5-Way Barrage. With both active you fire faster, up to the normal rate limit, and keep the same tier. Another pickup refreshes the timer and pays 40 CR.
- **Explosions vary between kills.** Listen for a sharp crack, a plasma burst, tearing metal or a double pop. Press **K** on the title screen to audition them in the Sounds tab.
- **Replays use SFR12.** Your profile, settings and medals carry over. The new flight paths and gun timing change the outcome of recorded inputs, so use Starfall 0.23 to play SFR11 files. To keep an old Last Flight, copy [`last.sfr`](#saved-progress) before completing another ranked run.

## Controls

| Control | Action |
| --- | --- |
| WASD, arrows, mouse, or left stick / D-pad | Steer (or select Hangar upgrade card) |
| Space, Enter, left click, or gamepad A / B / RB / RT | Launch, resume, retry, confirm upgrade, or detonate bomb |
| C, `[` / `]` (Title & Game Over), or gamepad LB | Jump starting Act (**I: Machines L1**, **II: Space Aliens L26**, **III: The Tau L51**, **IV: Space SI L76**) |
| K or click **CATALOG** (Title) | Open the interactive **Asset Catalog** (**Ship** & upgrades, **Enemies** & bosses, 24 live **Sounds**, and live **Soundtrack** jukebox) |
| L or click **WATCH REPLAY** (Title & Game Over) | Open **Replay Theater** on your last ranked run (from Game Over, auto-seeks 3s before the final impact) |
| B or click **PRACTICE BOSS** (Game Over) | Launch an unranked **Boss Practice** rematch with the exact loadout captured on boss arrival |
| E or click **RETRY SEED** (Game Over) | Relaunch an unranked **Seeded Retry** with the exact seed, arena, Act, and difficulty of your last ranked run |
| X or click **SAVE .SFR** (Game Over & Replay Theater) | Export the replay as a `.sfr` file in your state `replays/` folder |
| Tab / G (Title & Game Over) or gamepad Back | Cycle difficulty (**Easy** / **Normal** / **Hard**) |
| 1–6 / Space / X / L (Ship Upgrade Bay) | Buy **Weapons**, **Shield Cap**, **Hull Armor**, **Nova Stock**, **Nova Blast**, or **Thrusters** (`1–6` or click installs; **Space** / **Enter** buys or confirms the highlighted card or button); **X** / **U** / **Backspace** / **right-click** / **Cancel** (or clicking/confirming the installed card again, even if newly maxed to LV4) refunds your choice before launch; **L** launches |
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

In Act I you launch in a completely bare stock **MK.I** fighter (`1` Hull on Normal/Hard or `2` on Easy, `0` Shields, `0` Nova Bombs, `1` single nose cannon, `0` upgrades) and build it step by step into an apex warbird over your run; direct Act II–IV launches begin with scaled rank `1–3` upgrades, matching Hull, Shields, Nova Bombs, and bonus Credits (`+140`/`+280`/`+420` CR) so you are combat-ready for that front. Your ship docks at the **Ship Upgrade Bay** after every cleared level. Earn **Credits (`CR`)** from kills, wave sweeps, mission clear payouts, armor shatters, flawless clears, bounty cruisers, and capped-pickup salvage, then choose **one upgrade per stage dock** across six ship systems while inspecting your rotating 3D `VALKYRIE-IX` in the dry dock. Each upgrade card shows a live rotating 3D preview of its hardware part right beside the selection, while hovering or installing an upgrade projects a glowing **holographic blueprint**, hardpoint ring, and callout directly onto that mount on your fighter (bolting permanent 3D hardware modules and energized emitters onto your hull across all four tiers in both the hangar and live flight). Press **Space** / **Enter** to buy or confirm the highlighted card or action button, or press **L** (or click **Launch**) to depart. Before launching, press **X** / **U** / **Backspace**, right-click, click **Cancel**, or click/confirm the installed card again to undo your choice for a full Credit refund — even when that purchase just maxed a system to LV4. Shield and Nova upgrades unlock empty capacity slots (`0 -> 4`) that you charge by collecting field Shield and Nova pickups in flight; paid recharge, repair, and restock services remain available on slots already maxed on an earlier dock without using your dock upgrade. The bay waits 0.4 seconds on entry so a late bomb press cannot accidentally buy a module.

| Key | System | Progression (4 ranks) & visible airframe hardware |
| --- | --- | --- |
| 1 | **Weapons** | Advances permanent gun tier stage by stage (**Single -> Rapid Single -> Twin -> Tri-Shot at LV3 -> 5-Way Barrage at LV4**); bolts on **Twin Rail-Cannons** & **Quad Blasters + Nose Lance** |
| 2 | **Shield Cap** | Unlocks and expands shield emitter capacity (`0 -> 4` slots to charge via field Shield pickups), adds clear auto-recharge at MAX; bolts on **Aegis Emitter Fins** & **Aegis Projector Rails** |
| 3 | **Hull Armor** | Expands max hull (`+1` per rank up to `5`; Easy starts at `2` Hull and hits the `5`-Hull cap at LV3, so Easy LV4 unlocks boss auto-repair plus `+1` repair), repairs `+1` hull, extends post-hit safety, adds respawn shield (once Shield is unlocked) & boss auto-repair; bolts on **Stealth Canards** & **Twin Ace V-Tails** |
| 4 | **Nova Stock** | Unlocks and expands Nova Bomb bays (`0 -> 4` slots armed via field Nova pickups and boss clears) and shortens bomb cooldown (`7s -> 4s`); bolts on **Wing Nova Pods** |
| 5 | **Nova Blast** | Unlocked once **Nova Stock LV1** is installed; expands blast radius (`16 -> 24 -> 34 -> 46 -> Full-Screen`) and raises blast damage (`12 -> 28`); bolts on **Dorsal Supernova Core** |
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

## Replay Theater, Boss Practice & Seeded Retry

Every completed ranked flight is automatically saved as your **Last Flight** (`last.sfr`) so you can review mistakes, share `.sfr` replays, or drill tough encounters right from Game Over.

- **Replay Theater & Flight Debrief (`L` from Title or Game Over):** Opens an interactive playback deck in both the OpenGL window and terminal. Entering from Game Over automatically seeks 3 seconds before the final impact so you can inspect what hit you; an animated **impact crosshair** pinpoints the exact hit location around `Hit` bookmarks. In the OpenGL window, use the clickable transport bar and draggable timeline scrub strip with color-coded bookmark ticks (`Start`, `Boss`, `Break`, `Hit`, `Kill`, `End`).

| Replay Control | Action |
| --- | --- |
| `Space` / `Enter` (or click `PLAY`/`PAUSE`) | Pause or resume playback (rewinds from step 0 when at the end) |
| `A` / `D` or `Left` / `Right` (or `-5S` / `+5S`) | Scrub backward / forward 5 seconds |
| `,` / `.` (or `-15` / `+1`) | Step `-15` / `+1` simulation ticks (auto-pauses for frame inspection) |
| `[` / `]` (or `<<` / `>>`) | Jump to previous / next automatic bookmark |
| `W` / `S` or `Up` / `Down` (or speed button) | Cycle playback speed (`0.25x`, `0.5x`, `1x`, `2x`, `4x`) |
| `Backspace` (or `\|<`) | Rewind to step 0 |
| `X` (or `SAVE`) | Export the replay as a `.sfr` file into `replays/` |
| `Esc` / `T` (or `EXIT`) | Return to Title or Game Over (or exit when opened via `--replay`) |

You can also inspect or verify saved `.sfr` files from the command line:

- `./starfall --replay FILE` opens `FILE` directly in Replay Theater (works with `--windowed` or `--terminal`).
- `./starfall --replay-check FILE` deterministically simulates `FILE` headless and prints its summary (`SFR12 | seed ... | act ... | level ... | score ... | grazes ... | bosses ... | hazard ...`), exiting nonzero on invalid or corrupted replays.

- **Boss Practice (`B` from Game Over):** Once you reach a boss in a run, press **B** (or click **PRACTICE BOSS**) to jump straight into that boss fight with the exact ship upgrades, Hull, Shields, Nova Bombs, Credits, Overdrive charge, and RNG captured at boss arrival. Defeating the boss displays **`PRACTICE CLEAR!`**, and pressing **Space** launches an instant rematch.
- **Retry Same Seed (`E` from Game Over):** Press **E** (or click **RETRY SEED**) to fly the exact seed, logical arena size, difficulty, and starting Act of your last ranked run again (`Space` repeats the same seed from its Game Over screen).
- **Strict unranked isolation:** Both Boss Practice and Seeded Retry display an unranked badge (`PRACTICE` / `SEEDED`) and never modify your saved profile records, best scores, medals, run counts, or `last.sfr`.

## Saved progress

Starfall saves records, runs, medals, audio levels, soundtrack choice, difficulty, reduced-motion preference, and window settings in `$XDG_STATE_HOME/starfall/profile.txt` (or `~/.local/state/starfall/profile.txt`), stores your latest ranked run in sibling `last.sfr`, and exports saved `.sfr` replays into `replays/`. Unranked Boss Practice and Seeded Retry runs never modify `profile.txt` or `last.sfr`. Each combination of starting Act and difficulty has its own best score and furthest level. Older saves keep their medals, settings and all-time totals. Their scores had no starting Act or difficulty attached, so the new categories start empty. A run counts once even if you continue through several loops or quit in the middle. Multiple open sessions merge runs, boss totals, category bests, medals and locally changed preferences safely through a lock file so closing an idle copy never erases progress. Unreadable profile files are preserved untouched with an on-screen warning, and failed writes retry automatically.
