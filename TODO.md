# TODO

Next actions for the repository. One item, one owner, one acceptance check.
Design rationale lives in `doc/architecture-decisions.rst`; this file does not
repeat it.

Priority: **P0** breaks a common build or a documented promise. **P1** open
upstream bug. **P2** recently merged work that needs a follow-up. **P3**
cleanup and documentation.

Upstream issues were reviewed on 2026-12-13. Items labeled duplicate are
skipped; the rest of the open bug reports are below.

## P0: failing compilation tests

Found in a `tests/test_compilation.py` run on 2026-12-16 for `m5core_basic`,
`m5core_fire`, `m5stickc_plus2`, `m5sticks3`, `m5nanoc6`, `m5atoms3_lite`,
and `esp32_c6_devkitm_1` (196 passed, 18 failed). None of them comes from the
M5 boards.

- [ ] **`gmp343` does not compile on ESP32.** `toolbox.h` redefines `F(x)`
      as plain `x` on ESP32, so `send_command(F("SEND"))` in
      `dev_gmp343.cpp` passes a `const char*` to a
      `const __FlashStringHelper*` parameter. Change `send_command()` to
      take `const char*` (or add an overload). Done when `gmp343` compiles on
      all seven boards.
- [ ] **`rgb_strip` does not compile on ESP32.** Fails on all seven boards;
      the error was not analyzed. `devices.ini` marks the FastLED variant as
      deprecated in favor of `rgb_strip_bus`. Fix it or drop it from
      `tests/conf_data.py` and the docs.
- [ ] **`servo` and `melody` do not compile on ESP32-C6.** ESP32Servo
      (`ESP32PWM.cpp`) uses `ledcSetup`, `ledcAttachPin`, and `ledcDetachPin`,
      which arduino-esp32 core 3 (pioarduino) removed. `melody` depends on
      `pwm` and therefore on ESP32Servo. Update ESP32Servo to a core 3
      release or use the new LEDC API on pioarduino boards. Done when both
      compile on `m5nanoc6` and `esp32_c6_devkitm_1`.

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
- [ ] **Verify the M5StickS3 speaker and microphone share the audio codec
      cleanly.** The example calls `M5.Speaker.end()` before recording and
      `M5.Speaker.setVolume()` in `start()`. Document the required order in
      the project page.
- [ ] **Add a hardware photo and pin table for the new boards.** The pin
      definitions are in `lib/node_types/<board>/src/pins.h`; the docs should
      show the Grove, HAT, IR, and button pins.

## P2: sensor follow-ups

- [ ] **Verify the waterproof SR04-M2 on the 5V Atom S3 test board
      (parked 2026-12-18).** The plain HC-SR04 works with the updated
      driver; the SR04-M2 still gets no echo on Atom S3 (G5=TRIG/RX,
      G6=ECHO/TX through the 1k/2k divider, 5V supply). Diagnostics now log
      `echo=... started=...` on timeout and support `.with_trigger_pulse_us()`,
      `.with_trigger_active_low()`, `.with_timeout_us()`, and
      `.with_interval_ms()`. Next: test a second module or separate clean 5V
      supply with common GND, check the module RX idle level (active-low
      clone?), ECHO pull-up (4.7k-10k to VCC), ECHO high level at the GPIO,
      module mode/pot (not UART or low-power mode), and a hard target at
      ~1m. Files: `lib/node_types/esp/src/dev_distance_hcsr04.*`,
      `doc/node_help/hcsr04.rst`.

## P2: M5Stack Core follow-ups

- [ ] **Support the M5Stack Fire microphone.** The analog mic on GPIO 34
      works with `analogRead()`, but `M5.Mic` in ADC mode (M5Unified 0.2.29
      and 0.3.1, arduino core 2.0.17) returns a constant value and blocks for
      200 - 1000 ms per recording, also in a plain sketch without WiFi.
      Report it upstream to M5Unified or add a small ADC sampling driver.
      Done when `m5stickc_mic` streams audio on `m5core_fire`.
      Notes: `lib/node_types/m5core_fire/src/pins.h`.

## P3: documentation and cleanup

- [ ] **Finish the I2S audio docs.** The new pages cover syntax, topics, and
      commands. Add wiring photos and a WAV format note (sample rate, bit
      depth, channels).
- [ ] **Check the MQTT TLS example against the current broker config.** The
      guide is from May 2026; verify ports, certificate paths, and node
      flags before the next course run.
- [ ] **Retire the remaining CloudCmd mentions.** The Caddy proxy now serves
      the browser menu at `/menu/` instead of CloudCmd. Update the pages that
      still present CloudCmd as the web file manager (`quickstart.rst`,
      `installation-raspberry-pi.rst`, `installation-manual-old.rst`,
      `first-node-pi-dongle.rst`, `node_help/setup.cpp.rst`,
      `projects_help/recap_IoT_Forest.rst`) to point at `/menu/`.
- [ ] **Finish the Textual menu migration.** `iot menu` now starts the Textual
      menu with a classic fallback. Port the remaining Node.js-only flows and
      the `bin/wifi_setup_*` / `bin/wifi_openwrt_*` prompts into Textual
      screens, then retire `bin/user_menu.js` and `bin/user_menu-python.py`.
- [x] **Install `textual-serve` in the environment.** Added `textual-serve`
      to `lib/iot_installs/requirements.txt` so `iot_install` and `iot upgrade`
      provide it for `iot menu server`.
- [ ] **Deduplicate the menu requirements.** `lib/iot_menu_new/requirements.txt`
      repeats the `textual`, `textual-serve`, and `paho-mqtt` pins now in
      `lib/iot_installs/requirements.txt`. Keep one source of truth.
- [ ] **Remove the duplicate Textual prototype.** `lib/iot_menu_new/iot_menu_main.py`
      duplicates menus and screens that already exist under `menus/` and
      `screens/`.
- [x] **Fix the WiFi helper scripts.** `setup_iotempowerconf` now writes to
      `$IOTEMPOWER_ROOT/etc/iotempower.conf` and uses the `IOTEMPOWER_AP_*`
      values from `etc/wifi_credentials`; `wifi_credentials_temp` keeps the
      entered MQTT IP and `setup_systemconf` uses it; `wifi_setup_global` drops
      the nonexistent `bin/wifi_credentials` source. `wifi-gateway` edits
      `/boot/wifi.txt` again, like the classic menu. The unused
      `setup_iotempower_config` duplicate now delegates to `setup_iotempowerconf`.

## Testing

- [x] **Run the M5StickS3 hardware check** in `doc/testing.rst` on the
      connected board: display, IMU, buttons, speaker tones, battery, MQTT,
      and OTA deploy pass.
- [x] **M5StickS3 indefinite sleep and shutdown.** `shutdown` and indefinite
      `sleep` both power off and wake on the power button.
- [ ] **M5StickS3 pre-sleep status.** `sleep <ms>` deep-sleeps before
      `sleeping_for_<ms>ms` is delivered. Publish it inline or delay the sleep.
- [ ] **Run the GitHub Actions compilation workflow once** to confirm the new
      `m5sticks3`, `melody`, and `sleep_mgr` PR set.
- [x] **M5Stack Fire hardware check:** display, buttons, speaker, led bars,
      IMU, battery, charging, timed and indefinite sleep, shutdown.
      Unplugging USB restarts the board (IP5306 switchover, hardware).
- [x] **M5Stack Core Basic hardware check:** display, buttons, speaker,
      battery, charging, and over WiFi and MQTT the button and battery topics
      plus a timed `sleep` via `sleep_mgr/set`. OTA deploy not tested.

## Done in this pass (2026-12-16)

- [x] Added the `m5core_basic` and `m5core_fire` node types (M5Unified, the
      `m5stickc_plus2` drivers) with examples; `sleep_mgr` reports battery
      and charging on them.
- [x] Fixed a spurious low phase of debounced `input` devices after start:
      the debouncer was seeded before `pinMode()`, so every debounced button
      reported "pressed" once and fired `on_change`.

## Done in this pass (2026-12-13)

- [x] Moved agent instructions to `AGENTS.md`; Copilot now points there.
- [x] Added `doc/architecture-decisions.rst` and linked it from the docs
      index.
- [x] Added warning and TODO comments to the M5StickS3 microphone example
      and the sleep-manager battery buffer.
- [x] Added `doc/node_help/` pages for the I2S audio stack and linked all
      new commands.
- [x] Linked `sleep_mgr` in the command index and fixed its topic and command
      examples to use milliseconds.
- [x] Listed the new ESP32 and M5 boards in `doc/hardware.rst` and added an
      M5StickS3 project page.
- [x] Fixed the deploy lock warning (#22): `bin/deploy` checked `$resulth`
      instead of `$result`, so the message never printed.
- [x] Corrected the generic sleep manager header to the real status topic,
      `<node>/sleep_mgr`.
- [x] Merged the microphone sample rate into one
      `IOTEMPOWER_MIC_SAMPLE_RATE` constant.
- [x] Removed the double `iotempower_dev_` prefix: `IOTEMPOWER_DEVICE_` now
      uses a `<name>_obj` backing object and keeps the `IN()` reference
      `iotempower_dev_<name>`, so method chaining still works.
- [x] Renamed the `tone` command to `melody` (#242); `rtttl` is the alias.
      Removed the `BEEP` workaround from the M5StickS3 example.
- [x] Consolidated the sleep manager into one driver. M5 battery, charging,
      USB, and shutdown are guarded by `IOTEMPOWER_M5_POWER`.
- [x] Replaced the hand-rolled battery ring buffer and median with
      `Filter_Moving_Median`; the 1 Hz report throttle remains.
- [x] Stopped `test_compilation.py` from wiping the shared PlatformIO cache.
- [x] Removed the unused `tests/data.py`; `doc/testing.rst` now points to
      `conf_data.py` and `test_compilation.py`.
- [x] Added `m5stickc_plus2`, `melody`, `virtual`, `i2s_player`, and
      `sd_audio` to the compilation matrix.
- [x] Added `tests/test_deploy_lock.py` to guard the #22 lock warning.
- [x] Added `m5sticks3`, `melody`, and `sleep_mgr` to the PR CI smoke set.
- [x] Fixed the `Filter_Moving_Median` fill phase; the M5 battery level now
      reports a real percentage instead of `-2147483648` (ADR-013).
- [x] Documented the M5StickS3 flash and boot button sequence in
      `doc/deployment-process.rst`.
- [x] Fixed M5StickS3 timed deep sleep: the board has no RTC chip, so use the
      ESP32 timer instead of `Power.timerSleep`; `sleep 10000` wakes and
      reconnects (ADR-014).
