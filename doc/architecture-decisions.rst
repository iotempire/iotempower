Architecture Decisions
======================

One record per decision, newest first. Status is ``accepted``,
``provisional``, or ``open``. A record explains why; the code and the task
documentation explain how. Add a new record instead of rewriting an old one.

ADR-022: Export the build for Windows serial flashing
-----------------------------------------------------
Status: provisional
Date: 2026-12-13
Context: WSL2 may not have the serial board attached (usbipd unavailable), but
Windows can flash it. The node build uses symlinks into the repository, which
Windows cannot follow across the WSL filesystem.
Decision: ``deploy windows [dest-root]`` compiles the node, copies the build
with symlinks resolved to
``%USERPROFILE%\Documents\iotempower-flash\<node>`` (override with
``IOTEMPOWER_WINDOWS_FLASH_DIR``), excludes ``.pio``, exports ``firmware.bin``
and for ESP32 the ``bootloader.bin``, ``partitions.bin``, and ``boot_app0.bin``
images, copies ``key.txt``, and writes a README plus three scripts:
``deploy_serial.bat`` compiles and uploads over USB with Windows PlatformIO
and is the default initial flashing path; ``deploy.bat`` runs ``espota.py``
over OTA from Windows with the node IP resolved during export (the normal
deploy lookup) and the OTA key from ``key.txt``; ``flash.bat`` flashes the
prebuilt images over USB with esptool (from PATH or the copy bundled with
PlatformIO) and is experimental/untested until verified. The chip name and
bootloader offset are derived from the firmware image header.
Consequences: Serial flashing and OTA deployment are possible without USB
passthrough into WSL. ``deploy_serial.bat`` avoids both usbipd-win and WSL
networking for initial flashing; ``deploy.bat`` avoids WSL networking for
network deploys from Windows. The exported folder contains WiFi credentials
and the OTA key, so it is not shared. ``deploy_serial.bat`` needs PlatformIO on
Windows; ``flash.bat`` needs esptool (or PlatformIO, which bundles it) and is
not yet the default; OTA deploy needs PlatformIO's ``espota.py`` and Python.
Related: ``doc/deployment-process.rst``, ``bin/export_build_windows``,
``bin/deploy_single``.

ADR-021: WSL helper configures mirrored networking and the OTA firewall
----------------------------------------------------------------------
Status: provisional
Date: 2026-12-13
Context: OTA on WSL2 needs mirrored networking and inbound TCP 8266 allowed in
Windows Firewall and the Hyper-V firewall. Doing this by hand from the docs is
error-prone.
Decision: Add ``bin/iot_wsl_setup`` and ``lib/iot_installs/wsl_setup.ps1``.
The PowerShell script merges ``networkingMode=mirrored`` and ``firewall=true``
into ``%USERPROFILE%\.wslconfig`` and adds idempotent firewall rules for TCP
8266. ``iot_wsl_setup`` detects WSL2 and runs the script elevated through
``powershell.exe`` (UAC). ``iot install`` offers it on WSL2 and accepts
``--wsl-setup``/``--no-wsl-setup``.
Consequences: One prompt and one UAC confirmation enable OTA on WSL2. Both the
installer and ``iot wsl_setup`` offer to restart WSL (``wsl --shutdown``) since
mirrored networking activates only after a full restart; ``--restart`` and
``--no-restart`` skip the prompt. The user still sets the WiFi profile to
Private. Warning from course testing: mirrored networking left WSL without
network access on student Windows 11 laptops, so it is offered as
opt-in/experimental with a warning; USB flashing uses ``deploy_serial.bat``
from Windows and does not need it, and network deploys can use NAT port
forwarding or Windows-side ``deploy.bat``. The manual commands remain in the
docs.
Related: ADR-020, ``doc/installation.rst``, ``bin/iot_wsl_setup``.

ADR-020: Pin the OTA reverse-connection port
--------------------------------------------
Status: provisional
Date: 2026-12-13
Context: ArduinoOTA sends a UDP invitation to the node on 8266 and the node
connects back to the gateway on a random TCP port (10000-60000), which makes
firewall rules impractical, especially on WSL2.
Decision: Pass ``--host_port=8266`` to ``espota.py`` (override with
``IOTEMPOWER_OTA_PORT``) and document the single inbound TCP port. The node
still listens on UDP 8266. ``IOTEMPOWER_OTA_HOST_IP`` binds the OTA listener
to a specific host address.
Consequences: A gateway firewall only needs inbound TCP 8266 from the node
network. Uploads are serialized by the deploy lock, so one port does not
collide. The firmware listens on UDP 8266 for ESP8266 and ESP32.
Related: ``doc/installation.rst``, ``doc/deployment-process.rst``,
``bin/deploy_single``.

ADR-019: Node-RED state is local to the installation
----------------------------------------------------
Status: provisional
Date: 2026-12-13
Context: Node-RED settings and flows lived in ``$HOME/.node-red``, shared by
every IoTempower installation on the account. The installer also overwrote an
existing ``settings.js`` on every run.
Decision: Default the Node-RED user directory to
``$IOTEMPOWER_LOCAL/node-red`` (override with ``IOTEMPOWER_NODERED_DIR``) and
start Node-RED with ``--userDir``. Migrate user files from ``$HOME/.node-red``
once, by copy. ``bin/nodered_config`` creates ``settings.js`` only when missing
and appends the ``/nodered`` paths and admin login once.
Consequences: Installation state no longer mixes in the home directory, and
re-running ``iot_install --node-red`` is non-destructive. Existing
``$HOME/.node-red`` is left in place. Node.js stays one version per user via
the ``iotempower-node`` nvm alias.
Related: ``doc/installation.rst``, ``bin/nodered_config``.

ADR-018: One editor resolver, $EDITOR first
------------------------------------------
Status: provisional
Date: 2026-12-13
Context: The menu opened files in a built-in editor, and some scripts picked
their own editor (for example ``mcedit`` for WiFi on the Pi image).
Decision: Add ``bin/iot_edit`` as the single terminal-editor entry point. It
uses ``$EDITOR`` when set, otherwise the first of ``fresh``, ``micro``,
``nano``. The Textual menu's ``E`` key suspends the TUI and calls it;
``Enter`` keeps the built-in editor for browser use.
Consequences: Local editing follows the user's ``$EDITOR``. The web menu keeps
the in-browser editor because a suspended terminal editor cannot render there.
Related: ``doc/menus.rst``, ``doc/tool-support.rst``.

ADR-017: The browser menu replaces CloudCmd behind Caddy
--------------------------------------------------------
Status: provisional
Date: 2026-12-13
Context: CloudCmd was retired in the web starter but its Caddy proxy stayed.
The Textual menu can now be served in a browser via ``textual-serve``.
Decision: Serve the browser menu at ``/menu/`` through Caddy with
``handle_path`` (which strips the prefix) and ``X-Forwarded-Prefix``, and
derive the public URL from the request so the websocket and static URLs work
on any hostname. ``iot service`` gains a ``menu`` service; the ``web`` service
starts it too, so the default ``iot service start`` exposes it. The homepage
links to ``/menu/`` instead of CloudCmd.
Consequences: ``--menu`` runs the menu alone on localhost:8000 (local only);
``--web`` and the default start it behind Caddy. Port 8000 is the menu backend,
so ``iot doc serve`` should not run at the same time.
Related: ADR-015, ADR-016, ``doc/menus.rst``, ``doc/tool-support.rst``.

ADR-016: Installer owns dependencies; upgrade refreshes them
------------------------------------------------------------
Status: accepted
Date: 2026-12-13
Context: ``iot_install`` installed Python dependencies from
``lib/iot_installs/requirements*.txt``, but ``iot upgrade`` only pulled code.
A new requirement (``textual-serve``) or a raised minimum version reached
users only after a full reinstall. ``iot menu server`` also started with the
system ``python3``, which lacks ``textual-serve``.
Decision: Keep one dependency source, ``lib/iot_installs/requirements*.txt``.
After ``git pull``, ``iot upgrade`` reinstalls them with ``--upgrade`` when a
requirement file changed in the pull, and clears the PlatformIO library cache
when the board configuration changed. ``bin/iot_server`` runs from the
IoTempower venv and ``serve.py`` starts the app with ``sys.executable``.
Consequences: New and raised dependencies arrive with ``iot upgrade``. A pull
that changes requirements upgrades all packages in the file to the newest
allowed version. ``iot menu server`` works without a manual pip install.
Related: ADR-015, ``doc/menus.rst``, TODO menu consolidation.

ADR-015: One entry point for the terminal menus
----------------------------------------------
Status: provisional
Date: 2026-12-13
Context: Menu code was scattered: the Node.js ``bin/user_menu.js`` behind
``iot menu``, a newer Textual menu in ``lib/iot_menu_new``, a Textual AP
configurator in ``lib/ap_configurator``, a ``textual-serve`` wrapper in
``bin/iot_server``, an old ``prompt_toolkit`` menu, and interactive
WiFi/setup prompts in ``bin/``.
Decision: Make ``iot menu`` the single entry point. It starts the Textual menu
when available and falls back to the classic Node.js menu. Subcommands reach
the classic menu (``classic``), the AP configurator (``ap``), and the web
server (``server``). The Textual menu carries a "Classic (Node.js) menu"
button so the old menu stays reachable while flows are ported.
Consequences: ``iot menu`` looks different for users with ``textual``
installed; ``IOTEMPOWER_MENU=classic`` and ``iot menu classic`` keep the old
behavior. Flows still need porting before the Node.js and ``prompt_toolkit``
menus can be removed.
Related: ``doc/menus.rst``, TODO menu consolidation.

ADR-014: M5StickS3 timed sleep uses the ESP32 timer, not Power.timerSleep
------------------------------------------------------------------------
Status: accepted
Date: 2026-12-13
Context: The StickS3 has no RTC chip. M5Unified maps ``board_M5StickS3`` to an
RX8130, so ``M5.Rtc`` stays disabled. ``Power.timerSleep(seconds)`` then calls
``_powerOff(false)``, which powers off M5PM1 with no wake source, so the board
stays off until the power button is pressed. Verified on hardware with a timed
``sleep 8000``.
Decision: In ``enter_deep_sleep``, use the ESP32-S3 native timer deep sleep
(``esp_sleep_enable_timer_wakeup`` + ``esp_deep_sleep_start``) for
``ENV_M5STICKS3``. Keep ``StickCP2.Power.timerSleep`` for the Plus2, which has
an RTC. Indefinite sleep and shutdown still use ``Power.deepSleep`` /
``powerOff`` and wake on the power button.
Consequences: Timed sleep wakes and reconnects on the StickS3. Plus2 behavior is
unchanged.
Related: ADR-010, ADR-012, m5stack/M5Unified issue #417.

ADR-013: Correct the moving median filter fill phase
----------------------------------------------------
Status: accepted
Date: 2026-12-13
Context: ``Filter_Moving_Median`` kept an uninitialized ``sorted`` buffer. The
fill phase never placed the last carried value in
``sorted[samples_filled-1]``, and the switch to the full-window branch ran one
sample too early, so ``samples[samples_position]`` was unread. The median became
``NaN``; the battery level published ``-2147483648`` (``(int)NaN``) and then
``0``.
Decision: Rewrite ``call()`` with an explicit fill phase that inserts each
sample into ``sorted`` and switches to replacement only once the window is
full. Replace the oldest sample and re-insert on every later call.
Consequences: The moving median returns valid values from the first full
window. The M5 sleep manager reports a real battery percentage. One file,
``lib/node_types/esp/src/filter.h``, covers every board.
Related: ADR-012, ``doc/node_help/filter.rst``, TODO P2 M5StickS3.

ADR-012: One sleep manager driver with board-guarded power code
---------------------------------------------------------------
Status: accepted
Date: 2026-12-13
Context: The generic and M5 sleep manager drivers were full copies. The M5
copy also hand-rolled a 20-sample median and a report throttle.
Decision: Keep one driver in ``lib/node_types/esp/src``. Guard M5 battery,
charging, USB, and shutdown with ``IOTEMPOWER_M5_POWER`` and
``ENV_M5STICKS3``. Use ``Filter_Moving_Median`` for the battery level
instead of a local sample buffer.
Consequences: One sleep path for every ESP board. The M5 code compiles only
for m5stickc_plus2 and m5sticks3. Battery smoothing uses the same filter as
other devices.
Related: ADR-002, ``doc/node_help/sleep_mgr.rst``.

ADR-011: Rename the tone command to melody
------------------------------------------
Status: accepted
Date: 2026-12-13
Context: The generated device command ``tone`` defined a function-like macro
that rewrote the global Arduino/ESP32Servo ``tone()`` declaration in
``ESP32Tone.h`` and any ``M5.Speaker.tone()`` call (issue #242).
Decision: Rename the command to ``melody``. Keep ``rtttl`` as an alias. Keep
the driver file and class as ``tone``/``Tone``. Do not keep ``tone`` as an
alias, because the macro would reintroduce the collision.
Consequences: Existing setups must rename ``tone(...)`` to ``melody(...)``.
The M5StickS3 example no longer needs the ``BEEP`` wrapper. A device command
must not share a name with a library function.
Related: issue #242, ADR-004, ``doc/node_help/melody.rst``.

ADR-010: M5 boards share one driver chain
-----------------------------------------
Status: accepted
Date: 2026-12-13
Context: M5StickS3 needs the Plus2 display, IMU, audio, and power drivers.
AtomS3 Lite and NanoC6 are smaller boards that mainly need a shared onboard
RGB driver and correct pins.
Decision: Add ``m5sticks3``, ``m5atoms3_lite``, and ``m5nanoc6`` as node
types. Inherit through ``base`` symlinks. ``m5sticks3`` inherits
``m5stickc_plus2`` and maps ``StickCP2`` to ``M5`` so the Plus2 drivers can
run on M5Unified. Board files own only pins and early platform setup.
Consequences: One driver fix reaches every M5 board. A board that needs a
new library adds it in ``platformio.ini`` and the platform include, not by
copying a driver. ``m5stickc_plus2`` remains the shared implementation.
Related: PR #252, commit 61961d6.

ADR-009: Pin pioarduino and isolate its packages
------------------------------------------------
Status: accepted
Date: 2026-12-13
Context: ESP32-C3/C6 boards need arduino-esp32 core 3.x from pioarduino.
The floating ``stable`` release moved to core 4.x/ESP-IDF 6 and dropped
``driver/i2s.h``. pioarduino and espressif32 6.x also delete or move each
other's framework package when they share a PlatformIO packages directory.
Decision: Pin pioarduino to release ``55.03.313`` in ``platformio.ini``.
``bin/deploy_single`` gives pioarduino boards a separate
``packages-pioarduino`` directory.
Consequences: C3/C6 builds are reproducible and can be mixed with ESP8266
and older ESP32 boards on one gateway. Upgrading the platform is a tested
change, not an automatic one.
Related: commit 61961d6.

ADR-008: Onboard RGB uses the core, not NeoPixelBus
---------------------------------------------------
Status: accepted
Date: 2026-12-13
Context: Onboard WS2812 LEDs exist on the NanoC6 and AtomS3 Lite. NeoPixelBus
has no I2S path on the S3 and only bit-banging on the C6.
Decision: Add the ``rgb_onboard`` device. Drive the LED through the
arduino-esp32 core RGB LED support. Switch ``RGBLED_POWER`` when the board
defines it.
Consequences: No extra library and one implementation for every ESP32
variant. Boards without ``RGBLED`` must pass the data pin explicitly.
Related: commit 61961d6, ``doc/node_help/rgb_onboard.rst``.

ADR-007: Split the audio stack into transport, storage, and source
------------------------------------------------------------------
Status: accepted
Date: 2026-11-10
Context: WAV playback from an SD card started as one large player.
Decision: Keep three layers. ``i2s_player`` owns the I2S output and the
playback task. ``sd_card`` owns the SPI bus and the mount. ``sd_audio`` adds
WAV decoding and the ``/audio/`` convention. Sources are pluggable; the
player knows nothing about files.
Consequences: A new source does not touch the player. One value per topic;
retain is set per subdevice. Errors are published on the status topic, not
only logged.
Related: commits 38f37d5, 0caed64, 7e55652, 53fc2ee, 09b4524;
``doc/node_help/i2s_player.rst``.

ADR-006: Optional config values must not break a build
------------------------------------------------------
Status: accepted
Date: 2026-11-25
Context: ``IOTEMPOWER_AP_NAME_FULL`` was derived from ``accesspoint show``
during activation. The call failed silently, and ``prepare_build_dir`` then
refused to build.
Decision: A configuration value is optional unless the feature that needs it
is enabled. Commands parse their arguments before checking runtime
preconditions. ``prepare_build_dir`` falls back to ``IOTEMPOWER_AP_NAME``.
Consequences: A missing optional value degrades the feature, it does not
block firmware compilation.
Related: commit a74f0bb.

ADR-005: Software-defined devices use the virtual device
--------------------------------------------------------
Status: accepted
Date: 2026-05-29
Context: Users need MQTT commands, status values, and a timed loop without a
new C++ driver.
Decision: Add ``virtual``. It receives commands, reports values, and runs a
frame loop in ``setup.cpp`` through ``with_command_handler``,
``with_loop``, and ``report``.
Consequences: Small logic stays in the node configuration. Shared or
performance-critical logic still belongs in a driver.
Related: commit 85baf40, PR #239, ``doc/node_help/virtual.rst``.

ADR-004: Tone playback is non-blocking RTTTL
--------------------------------------------
Status: accepted
Date: 2026-05-29
Context: A buzzer melody must not block the main loop.
Decision: Add ``tone``. It parses RTTTL-style melodies and schedules notes
through the device poll instead of calling ``delay()``.
Consequences: Playback coexists with sensors and MQTT. The command name
collides with the global Arduino/ESP32Servo ``tone()``; ADR-011 renamed it
to ``melody``.
Related: commit d67d1da, PR #238, ``doc/node_help/melody.rst``, ADR-011.

ADR-003: MQTT TLS is a supported transport
------------------------------------------
Status: accepted
Date: 2026-05-14
Context: Deployments outside a trusted LAN need an encrypted broker link.
Decision: Support MQTT over TLS and document the broker and node setup in
one place.
Consequences: Certificates and broker configuration are documented, not
improvised per project.
Related: commit 26e3cad, ``doc/mqtt-with-tls.rst``.

ADR-002: Filters are the only place for signal cleanup
------------------------------------------------------
Status: accepted
Date: 2026-12-13 (recorded; rule predates the record)
Context: Drivers and examples have hand-rolled ring buffers, medians, and
rate limiters. The framework already provides them.
Decision: Smoothing, precision, range limiting, and rate limiting belong to
the filter chain. A driver reads a raw value and publishes it; it does not
keep its own sample window.
Consequences: One tested implementation per behavior. A driver that needs
special treatment exposes a raw value and lets ``setup.cpp`` attach a
filter. Existing duplication is removed as the driver is next touched.
Related: ``doc/node_help/filter.rst``, ``TODO.md``.

ADR-001: Documentation and agent rules
--------------------------------------
Status: accepted
Date: 2026-12-13
Context: The repository had agent instructions in one file and design
knowledge spread across commits.
Decision: Keep the working agreement in ``AGENTS.md``, decisions in this
file, and next actions in ``TODO.md``. Write short and crisp. One fact, one
home. Do not duplicate text, documentation, or functionality. Do not use em
dashes as sentence connectors.
Consequences: New material is smaller and easier to review. Cross-links
replace copies. Copilot instructions point to ``AGENTS.md`` instead of
repeating it.
Related: ``AGENTS.md``, ``TODO.md``.
