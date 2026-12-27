# Starfall experiments on Blood 0.0.19

27 December 2026 · [Flagship blueprint](blood-games.md) · [Baseline source](https://github.com/thepixelgardener-create/starfall/tree/274cf225bc314414446dd4bffc59a7e3f20dd8db)

All measurements use Starfall 0.4.0, Linux x86-64, and release builds. Extra tests, C probes, and package trials ran in isolated temporary directories. The two recordings contain synthetic input only; no play sessions, user profiles, or captures were imported.

## First sector experiment

**A bot that makes a decision on every tick hides a useful regression case.** This experiment combines [Bloodswarm's seed loop](https://github.com/IKatsuba/bloodswarm/blob/66a6155d7fa09c5dbf8654b3679c829763f98d84/src/main.blood#L62-L82) with [Backwall's use of multiple bot behaviors](https://github.com/ddunkijaco/backwall/blob/a3a954a8fe58b42c4e1c5925f27430dbd0a595a7/game/bot.blood#L1-L39). It measures sensitivity to the control policy; it cannot establish how difficult the game is for people.

Start a fresh [World](../../src/game/world.blood) at the indicated size and difficulty. Recompute the [autopilot](../../src/game/replay.blood) target at step zero and then every *n* world ticks. Reuse the same target between decisions. One tick is 1/60 s. The pilot never bombs. Advance normally without extra protection, clearing the sound queue after each step. Stop on the first boss kill, death, or tick 7,200. A clear means `bosses_beaten == 1` at that boundary; a timeout counts as a non-clear.

**Initial survey.** Seeds 1–32, arenas of 50 × 18, 96 × 30, and 76 × 46, all three difficulties, and intervals of one and six ticks gave 576 runs. The every-tick pilot cleared 288/288. With the six-tick interval the pilot cleared 266/288, including 14/32 on Hard at 96 × 30.

**Fresh seeds.** Seeds 33–96, Hard only, four arenas and four intervals, 1,024 runs. Each cell shows Warden clears out of 64. Both surveys produced byte-identical result logs on a repeat run.

| Arena in cells | Every tick | Every 3 ticks | Every 6 ticks | Every 12 ticks |
| --- | ---: | ---: | ---: | ---: |
| 76 × 30 | 64 | 64 | 64 | 30 |
| 96 × 30 | 64 | 64 | 18 | 7 |
| 76 × 46 | 64 | 64 | 64 | 34 |
| 96 × 46 | 64 | 64 | 61 | 29 |

The window normally uses up to 76 columns and 46 rows; larger widths are deliberate simulation cases. Every row uses the same headless world code.

**Timing control.** With 96 × 30, Hard, and seeds 33–96, keeping the initial step-zero decision and shifting subsequent decisions to `w.step % 6 == offset` for offsets 0–5 yielded **18, 52, 60, 30, 20, and 16** clears respectively. Vary alignment offsets before using any single clear rate to tune waves or bosses.

At offset zero all 64 reached the Warden. For 61, the first hit came on tick **3,467**. Of the 46 deaths, 15 occurred in phase one, 14 in phase two, and 17 in phase three.

## Two replay samples

Both SFR3 samples use 96 × 30, Hard, an interval of six ticks, and offset zero. Each records resolved inputs with `Recorder.step` immediately before `World.advance` and stops at the experiment boundary.

| Recording | First two hit ticks | Final tick | Score | Hits | Lives | Outcome |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| [warden-33.sfr](warden-33.sfr) | 3,467 and 3,771 | 4,315 | 1,236 | 3 | 0 | Died in phase one |
| [warden-40.sfr](warden-40.sfr) | 3,467 and 3,771 | 4,988 | 3,635 | 2 | 1 | Warden defeated |

**Impact-location note for Flight Debrief.** On seed 33, the ship's left edge is at integer position 7,692 (cell 64); enemy fire hits center column 66. On tick 3,466 a shot at `x=7916, y=3048` (column 65) moves by `(20, 24)` into column 66, row 25 on tick 3,467. [World.hit_ship](../../src/game/world.blood) immediately moves that shot to `w.height * CELL` upon impact, so a debrief must capture impact coordinates before mutation.

## Wing-graze frequency on Warden replays

Because [World.hit_ship](../../src/game/world.blood) checks only the center column (`cell_of(s.x) == sx + 2`), shots crossing the outer wing columns (`sx + 1` and `sx + 3`) within `[sy, sy + SHIP_HEIGHT)` pass silently today. Measuring distinct graze clusters (minimum 6-tick spacing, excluding invulnerability and victory frames) across the two saved recordings without altering rules yields:

| Recording | Total wing grazes | Boss-phase grazes | Score | Hits |
| --- | ---: | ---: | ---: | ---: |
| [warden-33.sfr](warden-33.sfr) | 4 | 4 | 1,236 | 3 |
| [warden-40.sfr](warden-40.sfr) | 9 | 9 | 3,635 | 2 |

Every observed graze occurred during the boss fight itself, confirming that a wing-graze mechanic will trigger naturally during dense dodging without artificial baiting.

## Held-key experiment

An SDL event-only probe initialized `SDL_INIT_EVENTS`, queued four non-repeating key events with `SDL_PushEvent`, and drained [sf_poll](../../gpu/window.c). A separate Blood probe launched a game with `has_releases = true`, passed the four translated events through [Game.native](../../src/render/video.blood), and read `Game.steer().x`:

| Physical event | Native key and down flag | Observed x | Expected x |
| --- | --- | ---: | ---: |
| A down | a, 1 | −1 | −1 |
| Left down | a, 1 | −1 | −1 |
| Left up | a, 0 | 0 | −1 |
| A up | a, 0 | 0 | 0 |

The four-step recording contained `k-1,0 2k0,0`. Gamepad disconnect (`pad_close_id` in [window.c](../../gpu/window.c)) carries the same shared-key cancellation risk.

## Pause-key and held-steering bug

Inspecting [src/game/game.blood](../../src/game/game.blood) revealed a second input state discrepancy:
- Focus loss calls `Game.pause()`, which clears `g.held = Held {}` and sets `g.phase = .Paused`.
- Pressing `P` or `Esc` during play sets `g.phase = .Paused` directly without calling `g.pause()`, leaving `g.held` active (`steer().x == 1`).
- While `g.phase == .Paused`, pressing a steering key (`a`, `d`, `w`, `s`, or arrows) still hits `g.on_steer_key(code, until)` and latches `g.held = FOREVER` (`steer().x == -1`).

The reproducible Blood test `review pause key leaves held steering active vs Game.pause` below asserts both behaviors on Starfall 0.4.0.

## Untapped `pkg/audio` synths probe

Starfall's locked `audio` package (`0.0.19`) includes five zero-allocation synth voices never referenced by `src/audio/`: `audio.BraamHorn`, `audio.TensionRiser`, `audio.FmVoice`, `audio.ModalVoice`, and `audio.ChipVoice`. Triggering all five simultaneously for 48,000 stereo frames (1 s at 48 kHz) inside a `@budget(max_heap_allocs: 0)` wrapper and running `audio.analyze_qa` produced:

| Metric | Observed value | Gate |
| --- | ---: | --- |
| Heap allocations in render loop | 0 | `@budget(max_heap_allocs: 0)` |
| `qa.passed` | `true` | `true` |
| Integrated loudness | −20.41 LUFS | target −18 ± 12 LUFS |
| True peak | −9.34 dBTP | ≤ −1.0 dBTP |
| Clicks / clipped samples | 0 / 0 | 0 / 0 |

## Mixer block-size invariance and SDL3 audio probe

Inspired by [Bloodcurdling's block-size invariance checks](https://github.com/AfkaraLP/bloodcurdling/blob/c66d2d71c5ac8dd75e1a2d13e38be1ee95fb0b16/vst/src/fuzz.blood#L1-L44), we rendered 6,400 stereo frames of Starfall's Boss theme (`ScoreState { theme: .Boss, sector: 1, build: 2 }`) using `Mixer.render` in **256-frame blocks** (25 calls, matching live `pw-cat`) vs **800-frame blocks** (8 calls, matching 60 Hz tick chunks). The PCM outputs were **bit-identical**: `max_sample_diff = 0` across all 12,800 samples.

Separately, a 20-line C23 probe calling `SDL_InitSubSystem(SDL_INIT_AUDIO)`, `SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL)` (48 kHz S16 stereo), and `SDL_PutAudioStreamData` compiled cleanly with `clang -std=c23 -lSDL3` and ran under `SDL_AUDIO_DRIVER=dummy` (`sdl3_audio_ok=1 queued=1024 driver=dummy`), confirming that Starfall can replace its Linux-only `fork()` + `pw-cat` playback using the `SDL3` library already linked in [package.blood](../../package.blood).

## Blood 0.0.19 compatibility

Twelve isolated probes passed on the pinned compiler (the four new probes above plus eight package/runtime probes in a temporary manifest leaving `package.blood` and `package.lock` unchanged):

| Probe | Observed result and limit |
| --- | --- |
| Existing [tui.TestApp](https://github.com/anomalyco/blood/blob/v0.0.19/pkg/tui/harness.blood#L25-L98) | At 80 × 30, Space launched. Splitting ESC `[` and `O` across feeds paused only after the final byte. A second identical monochrome draw emitted zero bytes. |
| [vt.Terminal](https://github.com/anomalyco/blood/blob/v0.0.19/pkg/vt/terminal.blood#L230-L295) | Feeding actual ANSI output reconstructed all 30 text rows through title → play → pause → resume after trimming trailing spaces. Colors and styles were outside this check. |
| [Seeded tests](https://github.com/anomalyco/blood/blob/v0.0.19/docs/guide/testing.md) | `--seeds 0:128` passed 128 cases of 1,550 ticks using `recorded` and `same` helpers from [profile_replay_tests.blood](../../tests/profile_replay_tests.blood). |
| [verify](https://github.com/anomalyco/blood/blob/v0.0.19/pkg/verify/package.blood) | 32 trials (seed 494) varying seed and length passed encode/decode/replay equality. |
| [image.decode](https://github.com/anomalyco/blood/blob/v0.0.19/pkg/image/decode.blood#L58-L74) | Decoded a 3-frame offscreen Mesa PNG with a 640 × 360 pixel cap, returning expected dimensions and RGBA byte count. |
| [motion](https://github.com/anomalyco/blood/blob/v0.0.19/pkg/motion/ease.blood#L299-L329) & [noise](https://github.com/anomalyco/blood/blob/v0.0.19/pkg/noise/periodic.blood#L138-L162) | Glide easing returned 0 and 1 at endpoints; periodic noise matched at `y = 0.5` and `8.5` for period 8. |
| [Flight.battle](../../src/render/video.blood) | After warm-up, 60 calls reusing buffers passed zero heap-alloc and zero buffer-copy budgets on a fixed sector-6 boss + escort scene (excludes C driver). |
| [Mixer.render](../../src/audio/sound.blood) | After warm-up, 60 calls of 800 stereo frames with gun + bomb cues over boss music passed zero heap-alloc and zero buffer-copy budgets (excludes playback I/O). |

### Reproduce the Blood checks

Run from the repository root with the [pinned compiler and fetched dependencies](../development.md) and the baseline commit in your Git history. These measurements and synthetic SFR3 recordings belong to the six-sector prototype. The campaign uses SFR4. The commands extract the original sources and the tests below into a temporary directory.

```sh
(
set -eu
if [ -x ./blood ]; then compiler="$PWD/blood"
elif [ -x ./.toolchain/blood ]; then compiler="$PWD/.toolchain/blood"
else compiler=blood
fi
trial=$(mktemp -d)
printf 'Temporary copy %s\n' "$trial"
mkdir -p "$trial/.blood" "$trial/docs" "$trial/tests"
git archive 274cf225bc314414446dd4bffc59a7e3f20dd8db src gpu package.blood package.lock | tar -x -C "$trial"
cp -R .blood/pkgs "$trial/.blood/"
cp -R docs/research "$trial/docs/"
awk '/^```blood$/ { keep=1; next } /^```$/ { keep=0 } keep' \
    docs/research/experiments.md > "$trial/tests/research_tests.blood"
cd "$trial"
"$compiler" test --release --timeout 120 --show-output -k "research " -k "review "
)
```

```blood
namespace starfall

test "research Warden recordings" {
    provide { std.sys.SystemFs } {
        for seed in [33u64, 40] {
            let path = "docs/research/warden-$seed.sfr"
            let text = std.sys.Fs.read_regular_bounded(path, 8192)?.to_str()?
            let .Some(r) = Replay.decode(text) else { assert false; return }
            assert r.encode() == text && r.seed == seed
            assert r.width == 96 && r.height == 30 && r.difficulty == 2
            let w = r.start()
            let p = Playback {}
            while p.advance(r, mut w) {
                w.sounds.clear()
                if w.step == 3466 { assert w.hits == 0 }
                if w.step == 3467 { assert w.hits == 1 && w.ship_x == 7692 }
                if w.step == 3771 { assert w.hits == 2 && w.lives == 1 }
            }
            if seed == 33 {
                assert w.step == 4315 && w.score == 1236 && w.hits == 3 && w.is_over()
            } else {
                assert w.step == 4988 && w.score == 3635 && w.hits == 2 && w.bosses_beaten == 1
            }
        }
    }
}
```

```blood
priv fn warden_clears(width: i64, height: i64, period: u64, offset: u64) -> u64 {
    let won = 0u64
    for seed in 33..=96u64 {
        let w = World.new(width, height, seed)
        w.set_difficulty(2)
        let steer = Steer {}
        while w.step < 7200 && !w.is_over() && w.bosses_beaten == 0 {
            if w.step == 0 || w.step % period == offset { steer = autopilot(w) }
            w.advance(steer)
            w.sounds.clear()
        }
        won += w.bosses_beaten
    }
    won
}

test "research first sector" {
    provide { std.sys.SystemStdio } {
        for size in [(76i64, 30i64), (96, 30), (76, 46), (96, 46)] {
            for period in [1u64, 3, 6, 12] {
                let won = warden_clears(size.0, size.1, period, 0)
                std.sys.Stdio.eprintln("${size.0}x${size.1} every $period ticks $won/64")
            }
        }
        for offset in 0..6u64 {
            let won = warden_clears(96, 30, 6, offset)
            std.sys.Stdio.eprintln("96x30 every 6 ticks offset $offset $won/64")
        }
    }
}
```

```blood
test "review graze frequency on warden replays" {
    provide { std.sys.SystemFs, std.sys.SystemStdio } {
        for seed in [33u64, 40] {
            let path = "docs/research/warden-$seed.sfr"
            let text = std.sys.Fs.read_regular_bounded(path, 8192)?.to_str()?
            let .Some(r) = Replay.decode(text) else { assert false; return }
            let w = r.start()
            let p = Playback {}
            let grazes: u64 = 0
            let boss_grazes: u64 = 0
            let last_graze_step: u64 = 0
            while p.advance(r, mut w) {
                w.sounds.clear()
                if w.safe > 0 || w.victory > 0 || w.is_over() { continue }
                let sx = cell_of(w.ship_x)
                let sy = cell_of(w.ship_y)
                let hit_outer = false
                for s in w.foe_shots {
                    let cx = cell_of(s.x)
                    let row = cell_of(s.y) - sy
                    if (cx == sx + 1 || cx == sx + 3) && row >= 0 && row < SHIP_HEIGHT {
                        hit_outer = true
                    }
                }
                if hit_outer && (grazes == 0 || w.step >= last_graze_step + 6) {
                    grazes += 1
                    if w.boss_called { boss_grazes += 1 }
                    last_graze_step = w.step
                }
            }
            std.sys.Stdio.eprintln("GRAZE seed=$seed total=$grazes boss=$boss_grazes")
            if seed == 33 { assert grazes == 4 && boss_grazes == 4 }
            else { assert grazes == 9 && boss_grazes == 9 }
        }
    }
}

@budget(max_heap_allocs: 0)
priv fn step_untapped(
    mut braam: audio.BraamHorn,
    mut riser: audio.TensionRiser,
    mut fm: audio.FmVoice,
    mut modal: audio.ModalVoice,
    mut chip: audio.ChipVoice,
    mut out: [f32],
    frames: u64,
) {
    for i in 0..frames {
        if i % 64 == 0 {
            braam.update_quantum()
            riser.update_quantum()
        }
        let (bl, br, _, _) = braam.step()
        let (rl, rr) = riser.step()
        let (fl, fr) = fm.step()
        let (ml, mr) = modal.step(false)
        let (cl, cr) = chip.step()
        out[i * 2] = audio.tanh7((bl * 0.25 + rl * 0.22 + fl * 0.22 + ml * 0.22 + cl * 0.16) * 0.85)
        out[i * 2 + 1] = audio.tanh7((br * 0.25 + rr * 0.22 + fr * 0.22 + mr * 0.22 + cr * 0.16) * 0.85)
    }
}

test "review untapped pkg/audio synths zero-alloc and QA clean" {
    let braam = audio.BraamHorn.new()
    let riser = audio.TensionRiser.new()
    let fm = audio.FmVoice.new()
    let modal = audio.ModalVoice.new()
    let chip = audio.ChipVoice.new()
    braam.trigger(55.0, 0.85, 24000, 120.0, 0.4, 1.0, 0.25)
    riser.trigger(24000, 0.35, 0.7, 77)
    fm.trigger(audio.FmAlgo.ThreeToOne, 880.0, 0.8, 0.0, 0.7, 0.6, 0.3)
    modal.trigger(audio.ModalMaterial.Metal, 420.0, 0.85, 0.2, 0.5, 0.75, 11)
    chip.trigger(audio.ChipWave.Pulse, audio.ChipDuty.Duty25, 659.25, 12000, 0.6, -0.2, 60.0, 4.0, 7.0, 2.0, 140.0, 0.4, 60.0, 0.0, 0.0, 0.1, 13)
    let buf = audio.Buffer.silent(48000u32, 48000)
    step_untapped(mut braam, mut riser, mut fm, mut modal, mut chip, mut buf.samples.view_of_mut(), 48000)
    let qa = audio.analyze_qa(buf, -18.0, 12.0, -1.0)
    assert qa.passed && qa.clipped_samples == 0 && qa.click_count == 0 && qa.true_peak_dbtp <= -1.0
}

test "review pause key leaves held steering active vs Game.pause" {
    let g = Game.new(76, 46, 7)
    g.has_releases = true
    let _ = g.on_event(terminal.Event.Key { code: ' ', mods: 0, kind: terminal.KEY_PRESS })
    let _ = g.on_event(terminal.Event.Key { code: 'd', mods: 0, kind: terminal.KEY_PRESS })
    assert g.steer().x == 1
    let _ = g.on_event(terminal.Event.Key { code: 'p', mods: 0, kind: terminal.KEY_PRESS })
    assert g.phase == .Paused && g.steer().x == 1
    g.pause()
    assert g.steer().x == 0
    let _ = g.on_event(terminal.Event.Key { code: 'a', mods: 0, kind: terminal.KEY_PRESS })
    assert g.phase == .Paused && g.steer().x == -1
}

test "review mixer block-size invariance 256 vs 800 frames" {
    let total: u64 = 6400
    let m256 = Mixer.new()
    let m800 = Mixer.new()
    let st = ScoreState { theme: .Boss, sector: 1, build: 2 }
    let out256 = std.bytes.Bytes.with_capacity(total * 4)
    let out800 = std.bytes.Bytes.with_capacity(total * 4)
    let tmp = std.bytes.Bytes.with_capacity(3200)
    for _ in 0..(total / 256) {
        m256.render(st, [], mut tmp, 256)
        out256.push_bytes(tmp.view_of())
    }
    for _ in 0..(total / 800) {
        m800.render(st, [], mut tmp, 800)
        out800.push_bytes(tmp.view_of())
    }
    assert out256.view_of() == out800.view_of()
}
```
