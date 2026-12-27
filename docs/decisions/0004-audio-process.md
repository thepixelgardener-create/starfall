# 0004. Isolate audio synthesis and playback from the game loop

**Status** Accepted. [ADR 0005](0005-sdl3-audio-stream.md) updates the playback backend. The `pw-cat` path below remains available as a fallback.

## Context

The simulation runs at 60 Hz. PipeWire consumes stereo samples at 48 kHz
and may block a writer while its buffer is full. A stalled or unavailable
audio device must leave input and simulation responsive.

## Decision

On Linux, `Player.open` in [`sound_player.blood`](../../src/audio/sound_player.blood) starts the mixer before SDL
creates threads or the terminal host opens. Each tick, `Player.pump` sends a
nonblocking Unix `SOCK_SEQPACKET` message with music state, volume settings
and positional cues. Explicit lookup tables define the byte values.

The mixer renders blocks of 256 stereo frames and writes signed 16-bit PCM
to a separate `pw-cat` process. That write can block, letting the audio device
pace the mixer. After roughly 350 ms without a control packet, the mixer
fades to silence.

## Consequences

The game clears cues after each send attempt. A full socket can drop a
one-shot effect, while the next packet restores the current music state.
Changes to cues or packet layout must account for both `encode_tick` and
`decode_tick` and the mixer's 64-byte receive buffer. Playback also depends
on Linux process cleanup and a working PipeWire session.

## Verification

[`sound_tests.blood`](../../tests/sound_tests.blood) exercises a closed playback socket, packet round trips,
malformed packets, heartbeat recovery and offline mix quality. For changes
to the process or device path, play a run with `pw-cat` available, then try
without it and confirm the game still responds and quits.
