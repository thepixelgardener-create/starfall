# 0005. Play synthesized PCM through an SDL3 audio stream in the mixer child

**Status** Accepted

## Context

[ADR 0004](0004-audio-process.md) isolates synthesis and device I/O in a
forked child process so a stalled or missing audio backend cannot block the
60 Hz simulation loop. That child previously spawned `pw-cat`, which works
only on Linux systems running PipeWire with the CLI tool installed and adds
a second subprocess hop.

Starfall already links SDL3 for the native window host, and SDL3 provides a
portable `SDL_AudioStream` playback API across PipeWire, PulseAudio, ALSA,
CoreAudio, WASAPI and headless `dummy` backends.

## Decision

Add a minimal C23 SDL3 audio stream bridge in [`gpu/audio.c`](../../gpu/audio.c)
exposing `sf_audio_open`, `sf_audio_start`, `sf_audio_write`, `sf_audio_queued`, `sf_audio_delay`
and `sf_audio_close`, bound on `AudioSys` in
[`sound_player.blood`](../../src/audio/sound_player.blood).

`Player.open` still forks before SDL video or the terminal host initializes,
and `Player.pump` keeps its nonblocking `SOCK_SEQPACKET` wire format. Inside
the isolated mixer child, `run_mixer` tries `AudioSys.audio_open` first,
initializing only `SDL_INIT_AUDIO` and opening the default playback device for
48 kHz signed 16-bit stereo PCM. Both backends start silent until the first
control packet supplies the player's preferences. The shared loop renders
256-frame blocks. SDL starts once the queue holds at least 32 ms or one device
period plus two blocks, whichever is longer. The child drains control packets
between 4 ms waits and closes the stream on exit.

If `STARFALL_AUDIO=pw-cat` is set or SDL3 audio initialization fails,
`run_mixer` falls back to the existing `pw-cat` subprocess path without
affecting gameplay.

## Consequences

Playback now works across SDL3-supported audio backends (including PulseAudio,
ALSA and `SDL_AUDIO_DRIVER=dummy` in CI) without requiring `pw-cat`, while
preserving ADR 0004's process isolation and nonblocking game loop. Because
`SDL_INIT_AUDIO` runs only inside the post-fork mixer child, SDL audio threads
never coexist with `fork()` in the parent process and video teardown stays
independent of audio shutdown.

Keeping `pw-cat` as a fallback retains a small Linux-specific code path in
`sound_player.blood` and the `STARFALL_AUDIO=pw-cat` escape hatch for
debugging.

## Verification

[`sound_tests.blood`](../../tests/sound_tests.blood) verifies the native
`sf_audio_*` stream lifecycle under `SDL_AUDIO_DRIVER=dummy`, 256- vs 800-frame
block-size invariance, zero-allocation rendering and packet compatibility.
Run:

```sh
SDL_AUDIO_DRIVER=dummy blood test tests/sound_tests.blood --release
```
