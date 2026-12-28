# Starfall 0.21 · Trust the gap

**Proposed milestone** · Baseline [Starfall 0.2.0](../package.blood) at `e5fff3e`. The release tag remains open.

**A pilot who reads the fight correctly should be able to act on it.** Fly into
the Warden’s green gap, hold it through the last row, then punish the exposed
core. Change terminal view halfway through and the same route should still
work. This is the first run to demonstrate at release review.

The [first ten audit findings](research/shmup-pitfalls.md#first-fixes) block
release. Include the closely related save and payout cases #63–65 in the same
work. Numbers below refer to that audit. Keep the [campaign and Overdrive
loop](decisions/0006-campaign-overdrive-direction.md) intact.

## Delivery order

### 1. Turn the failures into tests

Start with the [reproduction notes](research/shmup-pitfalls.md#reproduction-notes).
Pair each failing example with its fix and a nearby case that already works.
Keep hand-placed shots and forced boss phases in focused world tests. A seed
and an input recording alone cannot reconstruct those setups.

Extend the [replay tests](../tests/profile_replay_tests.blood) for runs that
start normally. Record a seeded flight, then compare the same live inputs
against decoded playback at each step. Build display frames on just one side.
Report the seed, first differing step and field. Include core position, hits,
shield, bombs, graze charge, score, lane, victory and simulation sound cues
before draining them. Compare again after the final call, which can still
apply actions. Also check expected outcomes so two equally wrong runs fail.

### 2. Protect progress immediately

**#1, #63, #64** · [Profile](../src/game/profile.blood) and both host exit paths.
This fix can ship independently of combat changes.

- [x] Distinguish a missing profile from a failed read. Preserve unreadable
  files and warn the player. Skip writes from unchanged sessions.
- [x] Lock a stable sibling file across reread, merge and atomic replacement.
  The profile itself changes identity on replacement. Add only unsaved run
  and boss totals, take the best records per category, union medals and apply
  only locally changed preferences. After a successful write, use the merged
  profile as the next baseline. On failure retain the changes, show a warning
  and space out retries.
- [x] Test an idle second copy, two active copies closing in either order,
  a failed write followed by retry and a repeated close. Exercise actual
  process contention in a temporary state directory. Each finished run counts
  once and the 12,345-point record survives. Check older profiles still load.

### 3. Make every bullet accountable

**#3, #4, #9** · [World](../src/game/world.blood) and [combat tests](../tests/world_tests.blood).
Do this before tuning the gap. A skipped collision can make a bad route pass.

- [x] Compare ship and shot positions at the same instants through each tick,
  using their actual integer movement. Respect separate cell rounding, shot
  birth time and stationary Bullet Time ticks. A core crossing wins over a
  provisional [wing pass](decisions/0007-flight-feedback.md).
- [x] Check each muzzle. Delay or suppress a shot that would hit on its birth
  tick. Retire spent shots before the next bomb request.
- [x] Cross column 13 from 12 to 14 and back with pointer and digital controls.
  Require one hit and zero graze credit per unprotected crossing. Cover
  diagonals, every Thrusters rank, harmless training shots and a clean skim.
  Recheck the close Gunner and Turret. After a shield hit the lone spent
  bullet costs zero bombs. A second live threat still costs one.

### 4. Keep the promises made during combat

The existing [curtain test](../tests/levels_tests.blood) allows one hit while
the guide is active. Add a stricter case that measures hits **inside the marked
opening**. A separate timing test grants protection, so keep it for timing only.

| Audit | Work in [encounters](../src/game/levels.blood) and [combat](../src/game/world.blood) | Acceptance |
| --- | --- | --- |
| #5 | Keep escort fire out of the indicated opening from warning through the trailing curtain row. Delay conflicting fire and leave the pilot vulnerable. | With phase-three Warden escorts alive, check the corridor each tick. Fly it on narrow and wide fields using ordinary directional inputs. Require zero hits inside, no bomb and no granted protection. Repeat with Bullet Time in Act IV. A pilot outside the gap can still be hit. |
| #7 | Try a center shot plus one alternating side shot for Gun 2. Preserve two shots per volley. | Every rank hits a centered target and stops the approaching Dart before contact. Check Easy Act I and direct Act II. Compare boss damage at ranks 1–3 before keeping the pattern. |
| #2 | Show `LAST ENEMIES` after the schedule ends while survivors remain. Drive `CLEAR` from the actual win transition. | In the level 3 case the HUD stays live past step 1,200. Once it says `CLEAR`, no further hit can register in that level. |
| #10, #65 | Settle Act, campaign and Flawless credit once after all damage in the clearing action, before saving the run. Keep the fanfare for presentation. | Match the surviving and last-shot Architect victories at 70,000 in the Normal fixture with one prior hit. Zero lives stays zero. Check all difficulties and quit before, during and after the fanfare. Score, medals and saved records agree. |

Preserve the [boss ramming test](../tests/world_tests.blood). The current
collision path destroys the boss before charging the ship for the impact.
Paying Flawless inside boss destruction would reward a damaging ram. Include
the case where a bomb clears the level and the player quits before another tick.

### 5. Keep the arena and the controls aligned

**#6, #8** · [Game](../src/game/game.blood), [terminal](../src/terminal/view.blood)
and [window](../gpu/hud.c). Start in parallel with combat, then repeat #5.

- [x] Freeze the run’s logical dimensions at launch. Fit the view and pointer
  mapping together. Pause if the field cannot fit. At 100×50 switch views
  with the gap at column 80, then resize during a dive and a wall. No ship,
  enemy or lane moves just because the display changed.
- [x] Use the visible rectangles for hover and selection. At 80×24, column
  40 on rows 11–13 must pick three different upgrades. Check centers, corners
  and gaps in both terminal views and portrait and landscape windows. Empty
  space does nothing. Update the [hangar click test](../tests/game_tests.blood)
  to click within a drawn card. Keep the 24-tick lock and record the choice once.

## What to borrow from Orc Blood

Read-only review of [TheOrcDev/orc-blood at 74fb286](https://github.com/TheOrcDev/orc-blood/tree/74fb2864e41f7bc8638a23244b26b90e474b6eac).
Use these methods in Starfall’s existing tests and game loop.

| Upstream example | Starfall adaptation |
| --- | --- |
| [Slipstream flight](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/starters/space/game/flight.blood) tests the segment between poses. [Sweep tests](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/kit/sweep_tests.blood) vary speed and obstacle thickness. | Use that crossing test for #3. Keep the integer ship mask and test objects whose paths cross at different times as a near miss. |
| [Flight tests](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/starters/space/game/flight_tests.blood) check route geometry and fly a whole course. | Test both advertised clearance and reachability for #5. An unrestricted autopilot can leave the lane and hide the bug. |
| [Orc’s runner](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/cli/lib/run.mjs) draws one of two simulations. [Rock play](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/starters/space/plays/rock.play) checks damage and later recovery. | Use the step comparison in stage 1. Assert the hit, the subsequent bomb decision and recovery separately. Keep the current replay codec and Blood test runner. |
| [Orc’s frame strips](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/cli/lib/see.mjs) show a sequence around a disputed moment. | Compare adjacent [pilot captures](testing.md#reproduce-a-scene) by eye. For #24 start at steps 890, 891 and 892 in level 100, shaded ASCII, 1280×720, one measured frame each. Follow the live shot under the graze label. |

Orc’s [workspace](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/workspace.blood)
targets Blood 0.0.23 and its [browser host](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/cli/web/main.js)
uses WebAssembly and WebGPU. Keep Starfall on 0.0.19, SDL/OpenGL and terminal.
Skip the runtime, floating-point flight physics, auto-centering and asset imports.
Orc’s [licence](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/README.md#licence)
offers MIT or Apache 2.0 for its own code. Check [third-party notices](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/THIRD-PARTY-NOTICES.md)
and preserve applicable credits in [our notices](../THIRD_PARTY_NOTICES.md) if code is adopted later.

## Release decision

- [x] Integrate the simulation changes as one rules update from `SFR5` to
  `SFR6` under the [replay decision](decisions/0002-fixed-step-replays.md).
  Update fixtures, reject older recordings explicitly and keep existing saves.
- [ ] Update the [player guide](playing.md), run the [release checks](testing.md#release-checks)
  and inspect both displays. Ask a pilot to follow the gap without coaching,
  pick an upgrade by clicking it and explain when the level became safe.
  Record any disagreement with the game’s outcome.
- [ ] Ship when the required cases pass. If time is tight, cut the extras below first.

## Extras in priority order

1. **Keep the next shot visible (#24, #30).** Move reward text off threats and
   the ship. Use [previous and current poses](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/starters/space/game/game.blood)
   so a held Bullet Time shot stays still between frames. Repeat the frame
   sequence above and check the medal at 80×24.
2. **Preserve quick taps (#11, #35).** Borrow the [pending tap set](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/cli/web/main.js)
   for inputs with release reporting. Consume a tap once on the next step.
   Clear it on pause or focus loss. Space and Enter together spend one bomb.
   Separate presses on consecutive ticks still work.
3. **Explain the last hit (#57).** Follow [Sun Court’s final-tick test](https://github.com/TheOrcDev/orc-blood/blob/74fb2864e41f7bc8638a23244b26b90e474b6eac/starters/arena/game/court_tests.blood).
   Capture the hazard at impact and check the defeat report names it. A
   posthumous win still gets the victory report.

Leave Replay Theater, new modes and campaign expansion for later. Revisit
[bomb supply](research/shmup-pitfalls.md#weapons-bombs-and-recovery) with human
routes after the collision fixes. The automated Warden run alone cannot tell
us how often players hoard bombs or whether doing so is fun.
