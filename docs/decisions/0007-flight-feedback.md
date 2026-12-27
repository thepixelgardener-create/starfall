# 0007. Teach wing passes in flight and separate campaign records

**Status** Accepted

## Context

The [campaign](0006-campaign-overdrive-direction.md) rewards risky flying,
yet ordinary kills could trigger the first Break before a pilot saw a graze.
One shot could award points and hit the shield three ticks later. The previous
score table also compared full campaigns with runs launched in later Acts.

## Decision

Open the first Act with a repeatable pair of wing targets. Move the gap after
two passes and bring live rounds close enough for a successful Break to clear
them. The cyan training rounds share the normal graze rules and dissipate on
a nose hit. The player retains steering and fire throughout.

Treat wing contact as provisional. Retire a shot and award the graze when it
passes the tail. A core hit takes priority. Freeze the Break timer through
noncombat transitions. Give each named boss its own attack schedule while
keeping the shared hull geometry, lock cues and escape lanes.

Use the existing hangar pause to offer another loop after The Architect.
Show the nearest relevant goal on defeat. Compare a run only to records from
the same starting Act and difficulty.

## Consequences

The [input replay](0002-fixed-step-replays.md) format advances to `SFR5`.
Earlier recordings would diverge under the new rules. The summary consumes
no world steps and only the eventual upgrade affects playback. Existing
profiles retain aggregate records and medals. Their historical results
cannot be attributed to individual categories.

## Verification

The [release checks](../testing.md) cover clean and interrupted passes, the
opening lane change, escape routes across arena sizes, replay equality, legacy
saves, last-shot victories and loop choices. Use the pilot capture for the
opening. To assess discovery, give new players an uncoached first run and
watch whether they pursue the shifted pair and retry voluntarily.
