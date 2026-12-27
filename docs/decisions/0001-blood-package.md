# 0001. Organize one Blood package by subsystem

**Status** Accepted

## Context

Starfall has one executable. The terminal and OpenGL front ends share game
state, models, audio and profile handling. Putting every source file at the
repository root made it difficult to find related code. Splitting each folder
into a new package would also require explicit dependencies and visibility
changes across those shared types.

## Decision

Keep the root [manifest](../../package.blood), [lockfile](../../package.lock),
`starfall.main` entry point and `namespace starfall`. Group production Blood
files under [src/](../../src/) by responsibility. Group test files under
[tests/](../../tests/) using Blood's `*_tests.blood` convention.

Keep the SDL/OpenGL C sources in [gpu/](../../gpu/) with their embedded
[shaders](../../gpu/shaders/). Icons, desktop packaging and documentation
live outside the compiler inputs. Pin the compiler release in the manifest
because Blood's syntax and package behavior can change between releases.

## Consequences

Folders are navigation aids. They do not enforce separate APIs. We retain
one dependency graph, one set of FFI permissions and one release build.
A new package would make sense if a component gained an independent consumer,
needed a separate capability boundary or became an optional dependency.

Run Blood commands from the root. When moving a test away from its source,
use its explicit path for focused checks. Update any C `#embed` paths when
moving shaders and any desktop or documentation links when moving assets.

## Verification

The move preserved all 166 test names in `blood test --list` for version
0.4.0. Use the [release checks](../testing.md#release-checks) and an
[offscreen render](../testing.md#offscreen-rendering) to verify discovery,
linking and shader loading from a fresh checkout.
