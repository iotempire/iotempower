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

## P2: Windows deploy follow-ups

First evaluate how much work is left for a native Windows IoTempower
(no WSL), ignoring optional midnight commander (`mc`) support and deferring
the other items below. A rewrite of most bash scripts to Python is a
candidate step to consider before committing to either a native Windows
port or a Windows test rig.

### Inspection report 1: Bash orchestration to Python and uv

Scope: move essentially all orchestration to Python; keep the firmware C++
and PlatformIO build untouched. Assume one experienced developer with an
AI-assisted stack: DeepSeek V4.1 Flash for bulk edits and analysis, local
Qwen 4 35B for cheap/offline loops, Claude Code for larger cross-file
changes, and Brave/Tavily search access. Estimates are focused integration
days, not raw typing days; each feature should land in a few days or less.
Existing Linux/macOS/Termux behavior is preserved, and small OS-specific
shell calls are allowed behind Python adapters if cheaper than a rewrite.

Inventory (2026-12-18): ~111 entries in `bin/`; about 150 shell scripts and
~7.2k shell lines (about 6.8k in `bin/`, about 0.9k in platform installers
plus `run` and `lib/shell_starter`). Already Python: about 3.2k lines across
the Textual menu, `ap_configurator`, dongle tools, `command_checker.py`, and
`docserver.py`, plus a pytest suite. Many scripts are thin wrappers around
`tmux` (45 references), `systemctl`, `caddy` (14 files), node/npm (52 files),
and per-OS package managers (35 files).

| Work item | Estimate |
|---|---|
| Package/CLI skeleton, config and env model, `iot`/`run`/`shebang_run` replacement | 1-2 dev days |
| Core build/deploy/compile/serial/OTA/adopt/WiFi-export paths (~12 scripts) | 2-3 dev days |
| Services wrappers: MQTT, Caddy, menu, Node-RED, tmux/process control (~20 scripts) | 1-2 dev days |
| Installer, per-OS package adapters, virtualenv -> `uv` migration and lockfiles | 1-2 dev days |
| WiFi/AP/OpenWrt/access-point wrappers | 1-1.5 dev days |
| Tests, CI, mocks, docs, dual-run transition and cleanup | 1-2 dev days |
| **Total** | **7-12 dev days (1.5-2.5 weeks)** |

MVP for `uv` plus Python on a Linux host (config, compile/deploy, serial/OTA,
Windows export, installer/core requirements) is about 2-4 focused dev days.

Main risks: shell-sourced environment variables and `PATH` are used by every
script, so the Python config model must be defined first; `uv` must replace
`python -m venv`/`pip` in `iot_install`, `iot_upgrade`, and the shell starter;
many wrappers depend on Linux services or tmux and need explicit capability
checks instead of pretending to be portable; tests and docs must move with
the CLI. Do not rewrite OS package managers beyond `subprocess` calls.

### Inspection report 2: Native Windows 11 after the Python conversion

Assumption: report 1 is done, `uv` installs Python dependencies, native
PlatformIO runs (already known to work well on Windows), and the same
AI-assisted stack is available. Git Bash may be present but should not be
required for the core path. Access point and Linux gateway services are out
of scope for the first native version.

| Work item | Estimate |
|---|---|
| `uv`-managed Python, entry points and small `.cmd`/PowerShell shims; no shell sourcing | 0.5-1 dev day |
| Replace symlink-based build tree in `prepare_build_dir` with copy/junction handling; Windows paths and CRLF | 1-2 dev days |
| COM-port discovery, PlatformIO serial upload, `console_serial`, esptool/dongle paths | 1-2 dev days |
| `deploy`/OTA port using `espota.py` and MQTT IP lookup (already proven by `deploy.bat`) | 0.5-1 dev day |
| Process/service management without `tmux`/`systemd`: MQTT, Caddy, browser menu, Node-RED | 2-3 dev days |
| Windows installer/bootstrap (uv, PlatformIO, optional Node-RED, PATH, shortcuts) | 1-2 dev days |
| Menus/TUI, editor detection, shell escape and terminal behavior | 0.5-1 dev day |
| Tests with mocks plus GitHub Actions `windows-latest` and one real Windows 11 laptop | 1-2 dev days |
| **Core MVP total** (compile, serial, OTA, config, export, menu basics, uv install) | **4-7 dev days (about 1-1.5 weeks)** |
| **Full non-AP total** (with MQTT/web/menu/Node-RED services) | **8-13 dev days (about 2-3 weeks)** |

Biggest risks: the build-tree symlinks (needs a tested copy or junction
strategy and care with PlatformIO cache), Windows path quoting and process
spawning, COM port reset behavior, UAC elevation for firewall rules, and
replacing `tmux`/`systemd` service lifecycles. Access point, WiFi routing,
OpenWrt and Termux/macOS installer parity should remain Linux/macOS-only or
be deferred.

Recommendation: the Python/`uv` conversion makes a native Windows 11 version
realistic, and with the AI-assisted stack a core MVP is a short multi-day
sprint, clearly cheaper than building and debugging a nested Windows test
rig. Do the Python conversion first, keep POSIX-only features behind
capability checks, validate Windows with GitHub Actions plus one real laptop,
and keep WSL as an alternate until the native path passes the same deploy
tests. Elapsed calendar time may still be longer for hardware, UAC, driver,
and one-real-laptop validation waiting periods.

- [ ] **Verify `flash.bat` on Windows and make it the default.**
      `deploy windows` now exports `deploy_serial.bat` (PlatformIO compile and
      upload) as the default for initial flashing. `flash.bat` (esptool on the
      prebuilt images) is experimental and untested. Test it on a clean Windows
      machine for ESP32 and ESP8266, verify the bundled intelhex fallback and
      image offsets, then switch the docs/README defaults to `flash.bat`.
- [ ] **Test `deploy.bat` as the Windows network deploy workaround.**
      The exported `deploy.bat` runs `espota.py` from Windows instead of WSL.
      Verify preconfigured/argument node IP, `key.txt`, `--port=8266` and
      `--host_port`, the Windows firewall rule, and retry behavior. Document it
      as the workaround when WSL NAT or mirrored networking fails.
- [ ] **Allow running the exported Windows `.bat` files from WSL.** If
      `deploy_serial.bat`, `deploy.bat`, or `flash.bat` is called from inside
      WSL (for example from the node folder or exported folder), detect WSL and
      forward the call to Windows via `cmd.exe /c` by default, or at least
      provide a permanent opt-in/wrapper option. Verify it works from both the
      exported folder and the node directory, with arguments (port/IP) passed
      through and output shown in the WSL terminal.
- [ ] **Evaluate Windows-native IoTempower instead of WSL-only testing.**
      PlatformIO already runs well natively on Windows. Compare two paths:
      (1) build a Windows-test rig on Linux (WinBoat or a QEMU/KVM Windows 11
      VM with nested virtualization for WSL2) to validate the `.bat` files, or
      (2) rewrite/adapt IoTempower to run fully on Windows with Git Bash plus a
      local Python managed by `uv` (and native PlatformIO), removing the WSL
      dependency. Estimate porting effort, which scripts/bin tools are
      POSIX-only, and whether native Windows becomes the simpler long-term
      path for the course.
- [ ] **Revisit WSL mirrored networking failures.** Mirrored networking left
      WSL without network access on student Windows 11 laptops in course
      tests. Keep the warning and the NAT portproxy/`deploy.bat` fallbacks;
      retest with newer Windows/WSL builds before offering it again.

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

### LLM-friendly hardware testbed

Goal: let an agent run compile, flash, deploy, capture logs, and assert
behavior without a human touching wires or pressing buttons for the normal
path. Native Linux host; no WSL, usbipd, or desktop sleep in the loop.

- **Host:** dedicated always-on mini PC (Debian/Ubuntu) with SSH, IoTempower
  installed normally for a `test` user in `dialout`, no sleep/suspend. Agent
  gets narrow sudoers entries only for testbed commands (not broad sudo).
- **USB and serial:** powered USB hub with per-port power switching
  (`uhubctl`-compatible model, or a USB HID relay board switching 5V per
  board). Prefer boards with USB-UART bridges that have unique serial numbers
  (CP2102/FTDI); avoid no-serial CH340 clones. Map stable udev symlinks such
  as `/dev/iot-wemos` and `/dev/iot-esp32` by `ID_SERIAL`/`ID_PATH` so
  `/dev/ttyUSB0` renumbering never matters.
- **Boards:** start with a Wemos D1 Mini (ESP8266) plus button/LED shield and
  a plain ESP32 DevKit with USB-UART (both have reliable DTR/RTS auto-reset).
  Keep one ESP32-C3 or C6 and an M5StickS3 for compile/OTA/manual checks.
  M5StickS3 needs a physical power/button dance; either keep it manual or
  wire a relay/optocoupler to its power and buttons before expecting full
  unattended runs.
- **Network:** isolated lab SSID/VLAN on a dedicated travel/router (static
  DHCP leases, no client isolation, 2.4GHz) with the MQTT broker on the test
  host. Test OTA reverse connections on the native Linux host, not WSL.
  Firewall either off on the isolated lab segment or explicit allow for TCP
  8266; place the broker at a fixed `IOTEMPOWER_MQTT_HOST`.
- **Test devices and fixtures:** GPIO loopback jumpers (output pin wired back
  to input), known LED/button pins, an I2C sensor/display at fixed addresses,
  and known resistor dividers for analog inputs. For ultrasonic sensors use a
  fixed rail with hard targets at 25 cm, 50 cm, 1 m, and 2 m, proper 5V supply
  and ECHO dividers for both a plain HC-SR04 and the SR04-M2. Add an 8-channel
  cheap fx2lafw logic analyzer on the hub and `sigrok-cli` so the agent can
  capture and assert TRIG/ECHO, PWM, and I2C timing from the host.
- **Testbed wrapper:** maintain `testbed.yaml` (board IDs, serial symlinks,
  power port, board type, MAC/IP, MQTT topics) and small commands:
  `testbed reset|power-cycle`, `testbed flash-serial`, `testbed deploy-ota`,
  `testbed capture-serial --seconds`, `testbed mqtt-wait`, `testbed health`.
  Commands must be non-interactive (`IOTEMPOWER_NO_PROMPT=1`), save timestamped
  logs, time out, and retry with a power cycle on failure.
- **Automation coverage:** compile matrix in CI, then hardware serial flash,
  OTA deploy, MQTT publish/subscribe, button/LED loopback, analog/I2C and
  ultrasonic readings, sleep/wake where controllable, and recovery after a
  forced power cycle. Windows `.bat` export tests stay on a Windows runner or
  one manual laptop until a Windows test rig exists.
- **First milestone:** one Wemos D1 Mini and one ESP32 DevKit with stable
  serial symlinks, per-port power control, shared MQTT broker, and wrapper
  scripts for flash/capture/deploy. Add the M5StickS3 and sensors after the
  unattended baseline works.
- **Rough budget:** mini PC (~120-200 EUR), switchable USB hub or relay
  (~40-80 EUR), boards/sensors (~100-150 EUR), logic analyzer (~15-40 EUR),
  router (~30-60 EUR), target rail/fixtures (~20-50 EUR): about 350-550 EUR.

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
