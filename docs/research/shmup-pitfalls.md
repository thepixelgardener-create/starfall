# Shoot ’em up pitfalls in Starfall

Design review of Starfall 0.2.0 at `e5fff3e` · 27 December 2026

**Start with the moments when a player reads the game correctly and still gets the wrong result.** A pilot can follow the green gap and take a hit, aim dead center and lose a shield after a gun upgrade, or see `CLEAR` while the fight continues. Fix those before raising or lowering difficulty.

[First fixes](#first-fixes) · [Controls](#controls-and-movement) · [Warnings](#what-players-see-and-hear) · [Rewards](#weapons-bombs-and-recovery) · [Campaign](#campaign-and-scoring) · [Learning](#learning-and-keeping-progress) · [Playtests](#questions-for-players) · [Genre checklist](#genre-checklist) · [Reproduction](#reproduction-notes)

Twenty parallel reviews covered genre complaints and the game. **Reproduced** means a release-mode simulation, synthetic input, rendered frame or in-memory save demonstrated the behavior. **Source** means the path exists in code. **Playtest** means the impact or preferred solution is open. The proposed changes are design suggestions. Individual accounts do not establish how common a complaint is. No human sessions, physical controller latency tests or listening tests were conducted.

## First fixes

All ten were reproduced in controlled cases. The order reflects potential loss to a player and how directly the game contradicts its own feedback.

| # | What goes wrong | First change and acceptance test |
|---|---|---|
| 1 | **Another open copy can erase a record.** One session saved 12,345 points and one run. Closing an idle session restored zero for both. | Avoid stale writes on exit. Merge under a lock or use a single writer. Close two sessions in either order and retain both sessions’ earned progress exactly once. |
| 2 | **The level says CLEAR while it can still hurt you.** In a run starting in Act I, level 3 showed CLEAR with seven foes left. The ship took another hit. Actual safety came 523 ticks later, about 8.7 seconds. | Show `LAST ENEMIES` or the remaining count while the field is live. Assert that once CLEAR appears, no further hit can register in that level. |
| 3 | **A fast dodge can cross a bullet for points.** With identical start and finish, a pointer moved the core from column 12 to 14 across a shot at 13 and earned +12% charge. Keyboard movement took a hit. | Check relative motion through the tick. Test both directions, diagonal shots and every Thrusters rank. A core crossing must have one consistent outcome. |
| 4 | **A new shot can hit before its first visible frame.** A Gunner three rows above the nose fired directly into the core. The shield broke that tick without contact damage to the Gunner. | Check each muzzle’s position and time to impact. Suppress or delay shots born inside the vulnerable strip. Retain the close-range Turret protection. |
| 5 | **The marked GAP can take fire.** A phase-three Warden test took a hit centered in the green lane with 50 ticks of the guide left. Escorts can keep firing during the curtain. | Protect the promised corridor through the trailing row or visibly distinguish the curtain opening from escort crossfire. Test with the escorts alive. |
| 6 | **Changing terminal view can remove the escape lane.** At 100×50, pressing V took the arena from 96 columns to 64 and left the gap at 80. A separate shrink put a previously distant Scout on the ship. | Keep combat coordinates stable for the run and scale the view. If the screen cannot fit, pause. Check an in-flight curtain, pending dives and a wall on resize. |
| 7 | **Gun 2 loses the shot you aim with.** Only this rank let a centered Dart hit the ship. Its two barrels fire either side of the three-column target. Easy Act I and direct Act II starts use it. | Preserve center coverage at each rank. Test a stationary target and an approaching Dart. Tune damage separately so the new pattern still has a purpose. |
| 8 | **Clicking a card can install another upgrade.** In an 80×24 terminal, clicking the middle of any of the three rows installed Aegis. Both hosts select by horizontal field position alone. | Hit-test the actual row or card rectangle. Test centers, corners and empty space in portrait, landscape and both terminal looks. Keep the existing input lock. |
| 9 | **A spent shot can eat a bomb.** Hit the shield with the only bullet, then bomb before the next step. The bullet is already below the field. The stock still falls from two to one. | Retire impact shots immediately and check live targets when bombing. Repeat during Bullet Time and with a genuine second threat. |
| 10 | **A last-shot victory loses the campaign bonus.** In matched Normal setups the dying pilot and surviving pilot both beat The Architect. They received 20,000 and 70,000 respectively. | Settle victory rewards once at the kill. Preserve the win without reviving the ship. Verify survival, posthumous victory and exit during fanfare across difficulties. |

See [combat](../../src/game/world.blood), [encounters](../../src/game/levels.blood), [controls](../../src/game/game.blood), [profiles](../../src/game/profile.blood) and the [reproduction notes](#reproduction-notes).

## Controls and movement

Players describe both overshooting narrow gaps and struggling to cross the field. [Ship speed discussion](https://www.reddit.com/r/shmups/comments/1vsj17x/ship_speed_does_anyone_actually_like_playing_slow/) and [one player’s experience with analog dead zones](https://www.reddit.com/r/shmups/comments/1jgth5w/i_feel_like_ive_hit_a_wall_with_analog_joysticks/) make a useful case for testing tiny corrections separately from long dodges.

| # | Evidence | Friction and proposed response |
|---|---|---|
| 11 | Reproduced | **A tap can vanish.** A press and release between steps moved the ship zero cells. Preserve a brief directional tap for one step, with cancellation on pause or focus loss. |
| 12 | Reproduced | **A tap can also move five cells.** Without release reporting a terminal tap falls one cell short of the six-cell tutorial shift. Offer a precise nudge and test the drill through actual key events. |
| 13 | Reproduced | **Clicking to bomb can reverse steering.** Hold right, click far left with no targets. The ship went 20 cells left in ten ticks with both bombs intact. Separate the bomb action from pointer steering and require deliberate motion to switch devices. |
| 14 | Reproduced | **A modified release can stick.** Release D while holding Ctrl in a release-capable terminal. The ship keeps moving. Clear held keys before filtering shortcuts. |
| 15 | Source | **Reversal inherits acceleration.** Switching directly from right to left keeps the running speed. One neutral tick resets it. Compare both routes through a narrow gap and give a predictable fine adjustment. |
| 16 | Source | **One diagonal can skip a card.** Right and down both mean next. Consume one menu move per stick deflection, with a neutral reset. |
| 17 | Source | **A controller disconnect leaves combat live.** Pause on loss of the active controller. Ignore idle noise from a second pad when selecting the active device. |
| 18 | Source | **A held trigger can defeat focus pause.** Focus loss resets trigger state. A later axis event can treat the still-held trigger as a fresh resume press. Require neutral before rearming. Verify on hardware. |
| 19 | Source | **A frame hitch can compress several decisions.** The window can apply one newly sampled direction to six catch-up steps. Trace events around a stall and check whether a dodge is applied before its actual input time. |
| 20 | Source | **The terminal prepares the picture before reading new input.** It flushes that picture before advancing. Measure input to visible motion on slow terminals and compare polling just before simulation and drawing. |

Inspect [window input](../../gpu/window.c), [window loop](../../src/render/video.blood), [terminal loop](../../src/main.blood) and [input resolution](../../src/game/game.blood). The [Cotton publisher’s latency update](https://city-connection.co.jp/cotton/en/topics/) illustrates why frame rate alone is a poor proxy for response.

## What players see and hear

[Players describe losing bullets against pickups, scores and explosions](https://www.reddit.com/r/shmups/comments/1bj4nxa/). [Gradius IV’s designers](https://shmuplations.com/gpg-gradius/) reduced apparent depth to make collision boundaries easier to judge. Starfall can keep its 3D banking and bright Break effects while anchoring the collision cues.

| # | Evidence | Friction and proposed response |
|---|---|---|
| 21 | Source | **The visible tips teach the wrong target.** On the straight classic tail `<=A=>`, the two `=` columns graze. The brackets miss. The entire middle column can take a shot. Mark those three lanes and flash the side that earned the graze. |
| 22 | Source | **Contact follows a different rule.** A wing that can skim a bullet can ram an enemy. Show a short hull outline for contact and a center mark for a bullet hit in the debrief. |
| 23 | Source | **The ship and hitbox can separate visually.** The rendered terminal ship eases 60% toward its position per draw while shots use current coordinates. The window also draws fractional positions against cell-based hits. Anchor a core marker to the gameplay cells and smooth the banking around it. |
| 24 | Reproduced | **A reward hides the next bullet.** In the level 100 pilot capture a red projectile disappears under the graze label. At 80×24 a terminal medal erases the nose. Reserve space outside play or redraw threats and the core last. |
| 25 | Reproduced | **A pickup can erase a boss warning.** Collect a gun on the Rail Lord charge tick. The timer reads 48 while the notice reads `GUN UP`. Give the active attack its own persistent indicator. |
| 26 | Source | **A marked Dart can abandon its lane.** Some mirrored dives in Acts III–IV pursue the player under the same warning as straight dives. Distinguish tracking from a committed line and show when tracking ends. |
| 27 | Source | **Weapon glows can describe the wrong shot.** Gunship wing guns fire independently of rocket windup. Striker blade windup is missing in the window. Drive each muzzle cue from its actual attack schedule. |
| 28 | Source | **Two lit rails imply simultaneous fire.** Rail Salvo alternates emitters and has a pause. Both columns show the firing state together. Mark charge, lock, firing and passing projectiles separately for each side. |
| 29 | Source | **The lock sound leads the lock.** The charge sound schedules its confirmation at 340 ms. Tau tracking stops about 433 ms into charge. Trigger the blip from the lock event and cancel the riser on interruption. These are scheduled times, before device latency. |
| 30 | Source | **Bullet Time can draw a backward step.** Every fourth tick holds the shot still. Window interpolation still subtracts velocity. Interpolate actual displacement and inspect intermediate frames around the hold. |
| 31 | Source | **Reduced motion can still hide the ship.** Both terminal looks blink the hull away for four of twelve protected ticks. Use a steady outline and a clear end-of-protection cue. |
| 32 | Reproduced | **A real shield hit can lose its visual feedback.** Collect a shield from zero and take a hit on the same step. The hit registers, but net shield change and the window damage signal are zero. Emit feedback from the hit event. |
| 33 | Source | **Sounds can imply a reward that never arrived.** A sweep plays shield-up and a medal plays the extra-life cue. Give scoring its own short accent and reserve resource sounds for actual gains. |
| 34 | Source | **Muted effects still lower the music.** The mixer schedules ducking for bombs even at zero effects volume. Compare music-only output with and without a silent bomb and scale ducking with effective volume. |

Inspect [sprite masks](../../src/game/sprites.blood), [window effects](../../src/render/video.blood), [HUD](../../gpu/hud.c), [terminal text](../../src/terminal/view.blood), [terminal rendering](../../src/terminal/scene.blood) and [sound](../../src/audio/sound.blood). [Boghog’s design guide](https://shmups.wiki/library/Boghog%27s_bullet_hell_shmup_101) explains projectile contrast, draw order and suppressing very close fire.

## Weapons, bombs and recovery

[Players disagree on power loss and grazing](https://www.reddit.com/r/shmups/comments/1fu74lf/). A useful target for Starfall is a survivable conservative route with an optional, faster route through deliberate wing passes.

| # | Evidence | Friction and proposed response |
|---|---|---|
| 35 | Reproduced | **Two bindings can spend two bombs in one tick.** Space and Enter against a fresh boss drained both before the next step. Combine simultaneous activation edges and test intentional repeated presses separately. |
| 36 | Reproduced | **An apparently empty sky can accept a bomb.** At level 1 wave tick 43 all three Scouts were wholly above the field and counted as targets. Require visible enemies or live threats, or make preemptive bombing explicit. |
| 37 | Source | **A successful bomb can leave an immediate threat.** Shattered rocks leave pebbles and tough survivors can still fire. Test a brief protection window or delayed rearming against a surviving Gunship. |
| 38 | Source | **A failed bomb is silent.** Empty inventory and no valid target feel identical. Pulse the relevant HUD item or use distinct, quiet feedback without replacing a warning. |
| 39 | Reproduced | **Bomb hoarding can erase the first boss fight.** In 48 seeded runs, the autopilot saved its bombs and then bombed every 12 ticks. The Warden died every time with no enemy shot present at the end of any boss step. Try smaller late supply payouts or diminishing repeated damage to the same hull. Keep the defensive clear reliable. |
| 40 | Reproduced | **A Break can last zero useful ticks.** Ram a one-HP Scout at 96%. Its kill fills the meter and increments the Break count. The same collision immediately ends Break. Resolve contact damage before granting or announcing a usable Break. |
| 41 | Reproduced | **A perfect sweep can waste the reward.** A level 1 sweep at 88% left 211 of 360 Break ticks at clear. The empty lull consumed the rest. Hold a newly earned Break through a scripted empty ending. |
| 42 | Source | **Better armor delays the next rewarded graze.** Aegis lengthens protection, which also disables live grazing. Show when grazing resumes. Avoid awarding risk-free points throughout immunity. |
| 43 | Source | **Recovery drops can duplicate.** With gun 3 and no shield, two pods breaking together can both drop guns. The second can turn into points while the ship stays exposed. Account for uncollected recovery drops. |
| 44 | Source | **Cards can promise the wrong benefit.** Terminal Rapid Fire can advertise five-way before the gun qualifies. A fully stocked Hard cash-out pays 1,500 where the window prints 1,000. Preview the actual outcome from the upgrade rules in both displays. |
| 45 | Reproduced | **A shield wall can push the ship into contact.** An armored Bulwark at row 40 forced the nose from row 42 to 43 on a 46-row field and caused a hit. Resolve bottom and corner overlaps before applying contact damage. |

Inspect [damage, pickups and upgrades](../../src/game/world.blood), [encounter rewards](../../src/game/levels.blood) and [combat tests](../../tests/world_tests.blood).

## Campaign and scoring

[Expert player MON describes the appeal of learning routes](https://shmuplations.com/scorer2/). [Mecha Ritz developer HEY describes changing the game after watching beginners](https://shmuplations.com/mecharitz/). A familiar formation can reward mastery if the next encounter asks the player to make a different choice.

| # | Evidence | Friction and proposed response |
|---|---|---|
| 46 | Reproduced | **Whole wave schedules repeat.** The 80 regular levels use 43 distinct combinations of order, duration and mirroring. Levels 76, 84 and 92 match. Keep a familiar opening and change the target priority or exit route on its return. Enemy stats, drops and actual fights can differ. |
| 47 | Reproduced | **Perfect kills can earn no sweep.** The first V sends three ships at width 69 and five at 70. Zero escaped in either case. Only the wider field paid. Mark eligible waves or reward every complete formation proportionally. |
| 48 | Reproduced | **The same record category has different scoring opportunities.** The same sequence of inputs in the Act IV Hard opening earned 16,320 at width 58, 24,960 at 76 and 40,320 at 96. Use fixed gameplay dimensions for comparable challenges or separate the results by ruleset. |
| 49 | Reproduced | **Hard can refill all lives in its first wave.** The 76-column route in #48 went from two to five lives by the start of the next wave. Check whether bomb kills should grant the same chain growth and extra-life progress as precision kills. |
| 50 | Source | **An extra life can vanish or arrive late.** An award at the life cap spends the threshold. A large score jump processes only one threshold per award. Settle all crossings and explicitly bank or convert excess rewards. |
| 51 | Source | **The chain cannot survive a regular transition.** Celebration and warp outlast the 135-tick chain even after a last-moment kill. Show a deliberate level-end chain payout or preserve the timer until there is another target. |
| 52 | Source | **A glowing exposed core may still be guarded.** On level 15 a live central shield pod intercepts centered shots before the hull bonus applies. Highlight eligible hull sections and distinguish part damage from hull damage. |
| 53 | Source | **The advertised opening can end early.** A boss phase change clears the remaining 90-tick exposure timer. Carry over earned time or show the coming phase boundary on the health bar. |
| 54 | Source | **Permanent upgrades can converge by level 60.** Seven more hangars precede the final victory. Test late sidegrades that change positioning or shot shape, with a way to keep the current build. |
| 55 | Source | **A campaign clear competes with endless loops.** Score keeps growing in the same record slot. Bank the first clear separately and show the loop reached on continued runs. |

Inspect [wave plans and boss phases](../../src/game/levels.blood), [record categories](../../src/game/profile.blood) and [encounter tests](../../tests/levels_tests.blood).

## Learning and keeping progress

A [RefleX player describes loving the combat but feeling too tired to restart](https://www.reddit.com/r/shmups/comments/1379a5b/reflex_is_the_most_tiring_shmup_ive_played_till/). [Sky Force Reloaded players describe retry friction](https://steamcommunity.com/app/667600/discussions/0/1621724915807753284/). [Crimzon Clover’s training mode](https://store.steampowered.com/app/1718160/) and [a Batsugun player’s practice example](https://steamcommunity.com/id/Pache_9/recommended/2023000) suggest a practical alternative for learning a fight.

| # | Evidence | Friction and proposed response |
|---|---|---|
| 56 | Source | **The opening drill changes the stakes silently.** Cyan pairs forgive nose contact. The fourth adds live rounds. Add a brief shape-coded warning before the transition, then let the player discover the cancel. |
| 57 | Source | **The report gives a goal but no cause of death.** Record the last hazard, impact position and bombs remaining before the projectile is retired. Show one actionable detail and offer a short replay. |
| 58 | Source | **Retry does not repeat the mistake.** Launch advances the seed and replaces the recording. Keep the last flight and offer an unranked retry of that exact pattern with the original arena and loadout. |
| 59 | Source | **Practicing one finale requires a long run back.** Even the nearest Act start contains 8 minutes 45 seconds of scheduled waves plus four preceding boss fights and transitions. Offer `Practice last boss` from the report. Restore the actual entry resources. |
| 60 | Source | **The terminal offers retry too soon.** Space appears while sparks can still block it. Display the action when it becomes usable, preserving protection against an accidental late bomb press. |
| 61 | Source | **One stray Q ends a live run.** The full campaign schedules 35 minutes of waves before boss fights and transitions. Require a deliberate quit during play and consider single-use suspend at hangars. |
| 62 | Source | **An announced medal may still be volatile.** Ordinary hangars do not bank newly earned medals. Save milestones at safe boundaries without counting a continued run twice. |
| 63 | Source | **An unreadable profile can be overwritten by defaults.** Invalid UTF-8 or an oversized file takes the fallback path. Preserve the original and distinguish a new player from a failed read. |
| 64 | Source | **A failed save can go unnoticed.** The dirty flag clears before the write and the live loops discard failure. Keep the flag on failure, retry with backoff and show a nonblocking warning. |
| 65 | Source | **An early exit can lose earned Flawless credit.** On regular levels it settles 36 ticks into the celebration. Commit rewards at clear, then play the animations independently. |

Inspect [game phases](../../src/game/game.blood), [replay](../../src/game/replay.blood), [profile persistence](../../src/game/profile.blood), [terminal host](../../src/main.blood) and [window host](../../src/render/video.blood). The [campaign direction](../decisions/0006-campaign-overdrive-direction.md) already anticipates replay review and boss practice.

## Questions for players

These are playtests. Give the first attempt without coaching and ask what the player thought happened before revealing the rules.

| # | Pitfall to investigate | What would change the design |
|---|---|---|
| 66 | **The signature mechanic feels compulsory.** Can cautious pilots trigger Break without chasing every shot? | Compare Break timing, deaths, and voluntary retries between survival-first and graze-first attempts. Keep a rewarding route for each. |
| 67 | **The best score comes from delaying a kill.** [ESP Ra.De. players describe this tradeoff](https://www.reddit.com/r/shmups/comments/1plttuv/). | Compare a quick boss kill with a deliberately prolonged phase including risk and lost lives. If stalling reliably wins, try a clear-speed bonus or diminishing repeat rewards. |
| 68 | **Late bosses repeat a solved pattern or die before showing it.** | Compare typical arrival gear, a depleted ship and a strong build. Count complete attacks, genuine choices and usable exposure time. Adjust phases before adding HP. |
| 69 | **The effects make enemy fire hard to follow.** [Players flag clutter during powerful attacks](https://www.reddit.com/r/shmups/comments/1k4b4ov/). | Follow one live shot through Break, a part explosion and five-way fire in each look, grayscale and reduced motion. Test a darkened background and distinct hostile silhouettes. |
| 70 | **The game assumes everyone can use the same controls.** [Shoot 1UP offers remapping, single-button play and contrast controls](https://mommysbest.blogspot.com/2010/05/shoot-1up-popular-xbox-360-action-game.html). | Let players try remapping, adjustable stick thresholds and hold or toggle precision. Compare accidental actions, small corrections and comfort over a full zone. |

**Keep** automatic fire, the controllable opening drill, delayed graze confirmation, separate Act and difficulty records, focus-loss pause, independent held directions, the hangar input lock and deterministic replays. These already address common frustrations.

## Genre checklist

These are pitfalls to check when adding modes, weapons and stages. Some are already avoided in Starfall.

| # | Pitfall | Design check |
|---|---|---|
| 71 | [Scenery looks lethal](https://www.reddit.com/r/shmups/comments/1bj4nxa/) | Freeze a canyon or asteroid scene. Can a new player point to every solid surface and tell which wrecks are harmless? |
| 72 | [Threats arrive from behind without warning](https://www.reddit.com/r/shmups/comments/1agyf00/) | If a route ever introduces side or rear entries, mark the edge and delay contact until the pilot can move clear. |
| 73 | [Optimal fire requires constant tapping](https://www.reddit.com/r/shmups/comments/1bj4nxa/) | Keep automatic fire competitive. A new charge weapon should work without rapidly alternating two buttons. |
| 74 | [Speed selection requires cycling through unwanted settings](https://www.reddit.com/r/shmups/comments/1vsj17x/ship_speed_does_anyone_actually_like_playing_slow/) | Make both a fine correction and a long escape available from one predictable input. |
| 75 | [The desired pickup changes or flees on approach](https://www.reddit.com/r/shmups/comments/1fu74lf/) | Let pilots commit to a route knowing what they will collect. If a drop offers a choice, give them a deliberate way to choose. |
| 76 | [A checkpoint strips the gear needed to beat it](https://www.reddit.com/r/shmups/comments/1fu74lf/) | If continues arrive, play every restart with the weakest legal ship and verify a recovery route before the first damage check. |
| 77 | [Hidden difficulty rewards avoiding power or dying on purpose](https://shmups.wiki/library/Battle_Garegga) | If adaptive difficulty arrives, expose its rules. Compare two otherwise identical runs with and without a deliberate death. |
| 78 | [A compulsory boss rush repeats solved fights](https://www.reddit.com/r/shmups/comments/1q22kre/) | Keep Boss Rush optional. Let the campaign finale combine familiar skills in a fresh pattern. |
| 79 | [A surprise extra phase punishes spending resources at the apparent finish](https://www.reddit.com/r/shmups/comments/1q22kre/) | Signal remaining forms before the player commits their last bomb. A victory animation should mean the fight has ended. |
| 80 | [Practice starts with gear players never have on arrival](https://www.reddit.com/r/shmups/comments/1hmn7o9/) | Offer the last real entry state beside a customizable setup. Verify the learned route works in a full run. |

## Reproduction notes

Probes used a temporary source copy, Blood 0.0.19 release tests and the existing [offscreen capture path](../testing.md#reproduce-a-scene). Unless specified, the small fixtures start from a 76×46 Normal world with seed 1. One tick is 1/60 second. The probes describe how to reproduce a finding. They cannot establish player success rates.

- **Save collision (#1).** In a memory filesystem, create two games and load the same missing path into each. Launch A, set its score to 12,345, finish and save. Finish and save B from its untouched title. Reload after each write.
- **Late damage (#2).** Use `autopilot` every tick from level 1 until level 3 reaches sector step 700, then hold left. No bombs or added protection. At step 1,200 the hit count was two. At 1,723 it was three and the celebration began.
- **Core crossing and muzzle (#3–4).** Disable starting protection. Place the ship’s left edge at column 10 and a straight shot at column 13 on the nose row moving 24 units per tick. Move right for four ticks or target left edge 12 immediately, then wait through tick 18. Separately, set an age-39 stationary Gunner three rows above the nose with its muzzle centered. Advance once.
- **Warden (#5).** In level 5 set warp to zero, sector step to 1,600 and call the boss. Set alarm to zero, boss top to zero, age to 490, HP to 54 and phase to two. Let the normal phase change summon escorts. Stay still except to target the marked center at the starting height while the guide is active. The hit occurred on tick 411 in column 58. This fixture demonstrates exposure to fire. It does not establish an unavoidable death.
- **Gun coverage (#7).** Spawn a Dart centered above an unprotected ship with the spawn argument for the bottom edge set to row 17. Stay still for 110 ticks. Gun 2 took one hit. All ranks scored for the Dart, so score alone would miss this failure.
- **Terminal and window (#8, #24).** Use zero-based column 40, rows 11–13 after the hangar opens at 80×24. Check a medal at row 17 in play. For the graze overlap capture level 100 at 1280×720, pilot mode, shaded ASCII, one measured frame and initial steps 890 then 892. The projectile remains live underneath the label. The benchmark jumps to a scene without applying a direct Act start’s loadout.
- **Last shot (#10).** Use the [Architect last-shot setup](../../tests/game_tests.blood) with one prior hit to exclude Flawless. Compare zero and one life remaining after 80 advances. Both set campaign victory. With zero lives the celebration countdown stays at 120.
- **Bomb route (#39).** Start fresh in Act I for seeds 1–16 on each difficulty. Run the autopilot every tick with ordinary collisions, no bombs through the opening levels and no granted resources. From 110 ticks after the Warden is called, attempt a bomb every 12 ticks before advancing. Record hostile shots after each advance. Stock on arrival ranged from 11 to 23, with 6–12 bombs used. Two runs of the experiment produced identical logs. Checking after each step cannot rule out a projectile created and removed in that step.
- **Schedules and sweeps (#46–47).** Group each regular `level_script` by pattern, duration and flip for every slot. Separately, advance the director with space for every spawn. At width 76, 42 of 320 non-lull slots sent fewer than four enemies and the opening Patrol is independently excluded. In a live level 1 test, bomb the V at sector step 240 and check the sweep at 421.
- **Act IV score (#48–49).** Set Hard, start directly in Act IV, stay centered and bomb after sector steps 30 and 150. Read the score and lives at 301. Hold height at 46 and vary only the width. The score includes automatic fire, bomb kills and the sweep.
