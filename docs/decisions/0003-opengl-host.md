# 0003. Exchange render records with a native OpenGL host

**Status** Accepted

## Context

The windowed game needs SDL3 input, an OpenGL context and GPU resources.
The terminal edition shares the game rules. An installed executable must
also find its shaders when launched outside the checkout.

## Decision

Blood builds meshes and frame data. The `Video` service in [`video.blood`](../../src/render/video.blood)
binds to C functions named `sf_*` through [`package.blood`](../../package.blood). The host returns
input events and accepts frame metadata, instances, particles, markers and
text. Blood declares the shared records with `@repr(C)`. The matching C
layouts live in [`engine.h`](../../gpu/engine.h).

[`window.c`](../../gpu/window.c) requests an OpenGL 4.5 core context. [`video.c`](../../gpu/video.c) embeds the GLSL
sources with C23 `#embed` and compiles them on the graphics driver at
startup. The rendering passes include compute shaders for bloom and ASCII
cell selection.

## Consequences

The executable carries its shaders. Changing a shader requires rebuilding
the executable. A layout change can silently alter the picture even when
record sizes match. Keep field order, scalar types and shader reads in sync
across Blood, C and GLSL.

## Verification

Check the size assertions in [`engine.h`](../../gpu/engine.h) and the render command test in
[`video_tests.blood`](../../tests/video_tests.blood). After a release build, run a short offscreen pass on
an OpenGL 4.5 capable host to exercise driver compilation and drawing.

```sh
SDL_VIDEO_DRIVER=offscreen STARFALL_SIZE=640x360 STARFALL_FRAMES=3 ./starfall --benchmark
```
