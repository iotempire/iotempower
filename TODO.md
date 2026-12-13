# TODO

Next actions for the repository. One item, one owner, one acceptance check.
Design rationale lives in `doc/architecture-decisions.rst`; this file does not
repeat it.

Priority: **P0** breaks a common build or a documented promise. **P1** open
upstream bug. **P2** recently merged work that needs a follow-up. **P3**
cleanup and documentation.

Upstream issues were reviewed on 2026-12-13. Items labeled duplicate are
skipped; the rest of the open bug reports are below.

## P0: tone collides with the library `tone()` function

- [ ] **Rename or guard the `tone` device command.** The generated
      `#define tone(name, ...)` rewrites `void tone(int pin, unsigned int)`
      in `ESP32Tone.h` (a dependency of `servo`/`pwm`). Any node that selects
      `tone` and also uses `tone()` fails to compile.
      Upstream: [#242](https://github.com/iotempire/iotempower/issues/242).
      Evidence: `python3 bin/command_checker.py lib/node_types/esp/devices.ini
      <setup.cpp> <out>` emits `#define tone(...)`.
      Options: rename the device command to `melody`, `rtttl`, or `buzzer`;
      or emit a guarded macro and keep `tone` as an alias only when the
      library symbol is absent.
      Acceptance: a node that uses the device and a library `tone()` call
      compiles; `examples/m5sticks3/basic-with-screen` no longer needs the
      `BEEP` workaround.
      Related: `doc/node_help/tone.rst`, `lib/node_types/esp/src/dev_tone.h`.

## P1: open upstream bugs

- [ ] **#241 analog filter and precision crash.** `.filter_time_average` and
      `.with_precision()` crash the controller on an analog input.
      [#241](https://github.com/iotempire/iotempower/issues/241).
      Reproduce on ESP32 and ESP8266, then fix in the filter chain or in
      `dev_input_analog`.
- [ ] **#40 infrared driver stopped working.** No label, but reported as a
      regression. [#40](https://github.com/iotempire/iotempower/issues/40).
      Check the IR receiver against the current core; see
      `lib/node_types/esp/src/dev_ir_receiver.*`.
- [ ] **#22 deploy lock has no warning.** A stale
      `/tmp/.net.ulno.iotempower.deploy_lock` blocks deploy silently.
      [#22](https://github.com/iotempire/iotempower/issues/22).
      Print the lock path and the remove command.
- [ ] **#17 adoption mode error on PowerShell.** Reproduce the screenshot
      case. [#17](https://github.com/iotempire/iotempower/issues/17).
- [ ] **#71 no default `system.conf` in `iot-systems`.** The installer
      should copy a default.
      [#71](https://github.com/iotempire/iotempower/issues/71).
- [ ] **#105 Termux install cleanup.** glibc and compilation on a phone.
      [#105](https://github.com/iotempire/iotempower/issues/105).
      Lower priority unless a course depends on Termux.

## P2: M5StickS3 follow-ups from the merge review

- [ ] **Add a real microphone recording device.** The
      `examples/m5sticks3/microphone-level` example polls `M5.Mic` directly
      and is only a display demo. It now carries a warning and a TODO.
      Add a recording/streaming API (or extend `m5stickc_mic`), then rewrite
      the example on top of it.
      File: `examples/m5sticks3/microphone-level/setup.cpp`.
- [ ] **Use the built-in filters in `sleep_mgr`.** The M5 copy keeps a
      20-sample ring buffer, an insertion-sort median, and a 1 Hz report
      throttle. This duplicates `filter_moving_median`,
      `filter_jmc_interval_median`, and `filter_limit_time`.
      Move the smoothing into the filter chain; keep only the board read.
      Files: `lib/node_types/m5stickc_plus2/src/dev_sleep_mgr.h` and `.cpp`.
      See ADR-002.
- [ ] **Consolidate the two `dev_sleep_mgr` copies.** The generic driver is
      in `lib/node_types/esp/src`; the M5 version in
      `lib/node_types/m5stickc_plus2/src` adds battery, charging, and USB
      reporting. Keep one driver and put the board differences behind
      `#ifdef` or a small subclass. This is functional duplication and the
      two copies already disagree on the status topic.
- [ ] **Verify the M5StickS3 speaker and microphone share the audio codec
      cleanly.** The example calls `M5.Speaker.end()` before recording and
      `M5.Speaker.setVolume()` in `start()`. Document the required order in
      the project page.
- [ ] **Add a hardware photo and pin table for the new boards.** The pin
      definitions are in `lib/node_types/<board>/src/pins.h`; the docs should
      show the Grove, HAT, IR, and button pins.

## P3: documentation and cleanup

- [ ] **Finish the I2S audio docs.** The new pages cover syntax, topics, and
      commands. Add wiring photos and a WAV format note (sample rate, bit
      depth, channels).
- [ ] **Fix the status topic in the generic sleep manager header.**
      `lib/node_types/esp/src/dev_sleep_mgr.h` still says
      `<node>/sleep_mgr/status`; the main subdevice has no suffix. The task
      doc and the M5 header already use the correct form.
- [ ] **Remove the double `iotempower_dev_` prefix in generated device
      objects.** `command_checker.py` passes a name that already has the
      prefix into `IOTEMPOWER_DEVICE_`, which adds it again. It compiles, but
      the symbol is `iotempower_dev_iotempower_dev_<name>`. Fix the generator
      or the macro once, not per device.
- [ ] **Merge the duplicate sample-rate constant in
      `m5stickc_mic`.** `dev_mic_m5stickc.cpp` has a local `16000` and a TODO
      next to the configured rate.
- [ ] **Check the MQTT TLS example against the current broker config.** The
      guide is from May 2026; verify ports, certificate paths, and node
      flags before the next course run.

## Done in this pass (2026-12-13)

- [x] Moved agent instructions to `AGENTS.md`; Copilot now points there.
- [x] Added `doc/architecture-decisions.rst` and linked it from the docs
      index.
- [x] Added warning and TODO comments to the M5StickS3 microphone example,
      the tone workaround, and the sleep-manager battery buffer.
- [x] Added `doc/node_help/` pages for the I2S audio stack and linked all
      new commands.
- [x] Linked `sleep_mgr` in the command index and fixed its topic and command
      examples to use milliseconds.
- [x] Listed the new ESP32 and M5 boards in `doc/hardware.rst` and added an
      M5StickS3 project page.
