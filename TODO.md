# TODO

Next actions for the repository. One item, one owner, one acceptance check.
Design rationale lives in `doc/architecture-decisions.rst`; this file does not
repeat it.

Priority: **P0** breaks a common build or a documented promise. **P1** open
upstream bug. **P2** recently merged work that needs a follow-up. **P3**
cleanup and documentation.

Upstream issues were reviewed on 2026-12-13. Items labeled duplicate are
skipped; the rest of the open bug reports are below.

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

## P3: documentation and cleanup

- [ ] **Finish the I2S audio docs.** The new pages cover syntax, topics, and
      commands. Add wiring photos and a WAV format note (sample rate, bit
      depth, channels).
- [ ] **Check the MQTT TLS example against the current broker config.** The
      guide is from May 2026; verify ports, certificate paths, and node
      flags before the next course run.
- [ ] **CloudCmd is documented as removed but still wired.** `doc/quickstart.rst`
      says CloudCmd was removed, but `etc/caddyfile.local` still proxies
      `/cloudcmd` and several pages still mention it (`legacy.rst`,
      `resources.rst`, `first-node-pi-dongle.rst`,
      `installation-raspberry-pi.rst`, `projects_help/recap_IoT_Forest.rst`,
      `node_help/setup.cpp.rst`). Remove the proxy and the stale mentions, or
      restore the feature.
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
