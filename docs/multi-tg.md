# Experimental multitimbral M0SS-416

This is alternate firmware, not a new limit for stock firmware. On Zero 2 W / CM0
(`RPI=3`), leave `ToneGenerators` unset for stock single-TG startup. To test,
put `ToneGenerators=4` in the SD card's `minidexed.ini`; try 5 and 6 separately.
Start with `Polyphony=16`; lower to 12 or 8 to test less demanding profiles.
No changes are made to the contents or format of the user-voice slot files.

## Panel

In play mode, hold **ALT** and click the encoder to select the next part (wraps
at the configured count). **ALT + hold encoder for 450 ms** toggles the selected
part once, without changing selection. The modifier is captured on encoder
press. The labeled ALT-buttons are already assigned, including ALT+F MODE for
a SysEx dump, so neither gesture takes a labeled function. Ordinary encoder
audition, save/load buttons and MIDI learn still work outside the gesture.

For about 1.5 seconds, the bottom digit row shows parts at positions 1–6:
bright green = selected/on; bright red = selected/off; dim green = other/on;
dim red = other/off. Unavailable positions are dark. Turning the encoder or
editing another control returns to the normal parameter display.

- TG1 starts enabled; the other parts start off. On/off is session-only.
  Turning a part off stops its voices and skips DSP; it retains its patch,
  volume and MIDI assignment. The shared reverb can still ring out.
- The panel edits and previews the selected part, including patch load/save
  and SysEx dump. The 100 user slots remain shared, not a separate bank per part.
- With stock settings in multi-TG mode, the parts use MIDI channels 1–6;
  explicit performance channel assignments and a saved TG1 MIDI choice take
  precedence. A previously saved Omni setting on TG1 can make it layer with
  another part; set it explicitly to channel 1 for isolated testing.
- Legacy boot-patch/boot-MIDI persistence remains TG1-only. Save voices to user
  slots if you want to keep edits elsewhere. Reverb and Scala tuning are shared.
- Mix level is divided by enabled-part count (when >1) for conservative
  headroom. Expect the remaining parts to change level as you toggle layers.
  This is not a limiter or a crossfade.

## Why this core split?

| TGs | Core 0 | Core 1 | Core 2 | Core 3 |
| --- | --- | --- | --- | --- |
| 4 | I/O + panel | 1 TG + mix/FX/output | 2 TGs | 1 TG |
| 5 | I/O + panel | 1 TG + mix/FX/output | 2 TGs | 2 TGs |
| 6 | I/O + panel | 2 TGs + mix/FX/output | 2 TGs | 2 TGs |

Putting USB, storage and panel work on core 0 keeps unpredictable I/O out of the
render deadline. Render workers see one enable-mask snapshot per block. The
mix and reverb send both skip muted parts. Core 1 is the likely bottleneck at
six parts; compare against 1/3/2 only if its extra mix/FX work proves more costly
than the third TG on a worker.

[Upstream MiniDexed scheduling](https://github.com/probonopd/MiniDexed/wiki/Development#minidexed-scheduling-and-architecture)
is precedent for eight TGs on the multicore platform, not proof of headroom on
this firmware. **4 TGs is the first hardware target, 5 is plausible, and 6 at
16 voices/part is experimental.** CPU frequency, patch complexity and actual
audio deadline matter more than the nominal number of parts.

## Verify before using

1. Use a spare SD image or backup. Build `RPI=3` as described in the repository
   README (including the WS28XX addon). Copy the resulting `src/kernel8.img` to
   the card. Power-cycle between settings. First try the untouched single-TG
   configuration and check MIDI, audio, encoder audition, ALT and save/load.
2. Configure four parts; tap through 1 → 2 → 3 → 4 → 1. Check the two brightness
   levels and the two colors. Hold to enable each part, and verify that holding
   longer does not double-toggle. Select and edit each part while another plays.
   Test MIDI channels independently, including muting a part with notes held
   and confirming they do not reappear when re-enabled. Check shared reverb tails.
3. Set `ProfileEnabled=1` in `minidexed.ini`. Use a console that can actually
   carry firmware output; with UART logging, verify the board wiring and use USB
   MIDI for the test, not the UART MIDI port. Prefer a serial/display capture
   rather than enabling a second user-facing MIDI path while benchmarking.
4. At the shipping clock and with reverb on, load sustained six-operator patches,
   enable all configured parts, and send 16 notes/channel. From a machine with
   Python `mido` and `python-rtmidi` installed:
   `python3 tests/tg-midi-load.py --list`, then
   `python3 tests/tg-midi-load.py --port 'exact port name' --parts 4 --seconds 120`.
   Turn the encoder, change parameters, and repeat at the actual 600 MHz and
   1 GHz modes where supported by the board. Repeat at 5/6 only after 4 passes.
5. Capture peak `GetChunk` and over-budget block counts after warmup, and check
   for **Sound data dropped** or audible clicks. The I²S default (48 kHz, 256
   interleaved samples) gives 128 frames or about **2,667 µs per block**. Target
   zero deadline misses, zero dropped audio and an observed peak around **2,130
   µs or less** for 20% margin. Reboot between runs: peak and over-budget count
   are cumulative. If the measured clock, sample rate, or chunk size differs,
   record it and recalculate the deadline. A clean host run is not a pass.

## Host checks and emulation

```sh
c++ -std=c++17 -Wall -Wextra -Werror -Isrc tests/m0sstg-test.cpp -o /tmp/m0sstg-test
/tmp/m0sstg-test
node tests/benchmark-wasm.mjs /path/to/M0SS-416-web-emulator/dist/engine
```

On x86-64, six independent copies of the browser DSP ran sequentially at
48 kHz with 16 requested notes per instance and independent presets. For
1/4/5/6 parts, one run yielded median **67 / 286 / 400 / 494 µs** and p99
**343 / 745 / 1001 / 2182 µs** for 128 frames. Host outliers exceeded the
hardware deadline. The benchmark has one reverb per WASM engine and excludes
the firmware's SMP, I²S/DMA, panel and USB. It tests scaling/nonzero audio,
not CM0 throughput or a count of guaranteed active voices.

[QEMU's Raspberry Pi machine list](https://www.qemu.org/docs/master/system/arm/raspi.html)
includes `raspi3ap` (four Cortex-A53s), a closer functional surrogate than
the single-core `raspi0`. It does not model the exact CM0 or Zero 2 W board,
nor guarantee I²S/SMI/panel parity; QEMU instruction counting isn't
cycle-accurate. Even an emulated boot cannot establish a real-time limit.

The `RPI=3` firmware linked with Arm GNU 13.3.1. In QEMU 10.0.13,
`raspi3ap` booted Circle and detected an MBR/FAT SD image configured for
each of 4/5/6 parts. It did not reach the runtime TG log or audio loop in
these runs, so there are no QEMU DSP timing results. Preserve the port,
toolchain and exact firmware image when comparing physical runs.
