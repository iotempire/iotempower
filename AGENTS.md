# AGENTS.md - working in IoTempower

This is the working agreement for agents. Humans: start with the docs in `doc/`.
Decisions live in `doc/architecture-decisions.rst`; next actions live in
`TODO.md`. If sources disagree: code and tests define behavior, the ADR
explains why, `TODO.md` lists next actions, and this file governs how an agent
works.

## Style: short, crisp, no duplication

- **Short and crisp.** Say the thing once, in the fewest words that still
  change behavior.
- **One fact, one home.** User documentation goes to `doc/`, design rationale
  to the ADR, next actions to `TODO.md`, agent rules here. Link instead of
  copying.
- **Do not duplicate text, documentation, or functionality.** Before adding a
  helper, filter, buffer, or paragraph, look for the existing one. Reuse it.
  If two copies exist, record the cleanup in `TODO.md` and fix the root cause.
- **No em dashes.** Do not use the em dash or en dash as a sentence
  connector, in code, docs, comments, or commit messages. Use a spaced
  hyphen, a colon, or split the sentence. The en dash stays only in ranges
  (`0.5 - 1 A`, `Modules 4-7`).
- English for code, comments, and documentation. Use American English
  spelling: `color`, `behavior`, `center`, `meter` (unit), `labeled`,
  `modeling`, `organize`, `analyze`, `catalog`, `license`, and the
  `-ize`/`-ization` forms.
- Comment non-obvious intent and constraints, not what the line already says.

## Git

- Never run `git commit`, `git commit --amend`, `git rebase`, `git tag`,
  `git reset`, or `git push` unless the user explicitly asks in this
  conversation.
- Leave every change in the working tree for review.
- Never write Git metadata.
- If a commit is explicitly requested, use `<area>: <imperative summary>` as
  the subject and explain why in the body. Do not add attribution the
  repository does not use.

## Change discipline

- Read a file before editing it. Verify the result with a read or a grep, not
  by assuming the edit applied.
- Edit file content with the editor tools, not shell redirection, `sed -i`, or
  `tee`. Those bypass review.
- One logical change per edit. Keep the diff reviewable.
- No mass renames, bulk rewrites, or scripted edits across many files without
  explicit approval.
- Do not fix unrelated problems silently. List them separately in the report
  or in `TODO.md`.
- A behavior change updates the matching `doc/` page, example, and ADR/TODO in
  the same change.

## Dependencies, privilege, and scripts

- Use the library already in the tree for a job. Do not add a second library
  for the same task. A new dependency needs a concrete reason and an update to
  `platformio.ini` and the docs or ADR.
- Do not add a silent `sudo`. Make each privileged action explicit and
  minimal; say why it needs elevation.
- A script that prompts must also run non-interactively (tests, CI). Skip the
  prompt when stdin is not a tty or a no-prompt variable is set.
- Bash: quote expansions and check return codes explicitly.
- Never commit or copy generated or private artifacts into tracked files or
  docs: `build/`, `.local/`, `key.txt`, `system.conf`, `examples/private/`,
  `tmp/`, `*.bin`, `etc/iotempower.conf`, `etc/yaota8266-keys/`,
  `etc/wifi_credentials`.

## What this repository is

IoTempower is a C++ device framework plus a set of Bash/Python gateway tools
for ESP8266/ESP32 nodes. A system is a directory tree:

```
my-system/
├── system.conf          # WiFi, MQTT broker, system-wide settings
└── node-name/
    ├── node.conf        # board="..."
    ├── setup.cpp        # declarative device list
    ├── key.txt          # OTA key
    └── build/           # generated PlatformIO project (never edit)
```

The gateway compiles and deploys nodes. The firmware handles WiFi, MQTT,
OTA, and device polling. The user writes only `setup.cpp`.

## Layout

| Path | Purpose |
|---|---|
| `lib/node_types/esp/src/` | base device framework and drivers |
| `lib/node_types/<board>/` | board `pins.h`, platform hooks, `base` symlink |
| `bin/` | compile, deploy, adopt, gateway scripts |
| `doc/` | reStructuredText user and developer documentation |
| `examples/` | runnable node examples grouped by board/topic |
| `tests/` | mock and compilation tests (pytest) |
| `utils/` | small helper scripts |

Board types inherit through the `base` symlink, and files in a child override
files with the same name in the parent:

```
esp -> esp32 -> m5stickc -> m5stickc_plus2 -> m5sticks3
esp -> esp8266 -> nodemcu -> wemos_d1_mini
```

`lib/node_types/esp/src` is the base for every ESP board. A board folder may
add or override `pins.h`, `platform_includes.h`, `platform_extras.h`,
`testdefs.h`, and drivers.

## Device model

A node's `setup.cpp` is scanned by `bin/command_checker.py`. Every bare
identifier that matches a section in `lib/node_types/esp/devices.ini` pulls in
that device. The generated `devices_generated.h` defines the command macro and
the dependency includes.

Rules for `setup.cpp`:

- Device names are identifiers, not strings: `output(blue_led, D1);` and never
  `output("blue_led", D1);`.
- Access the object later with `IN(blue_led)`.
- MQTT is automatic. The topic is `<folder>/<path>/<node>/<device>`; the set
  topic adds `/set`. A multi-value device adds a subdevice suffix.
- Do not configure WiFi or MQTT in `setup.cpp`; use `system.conf`.
- Do not write a smoothing buffer, a median, or a rate limiter in `setup.cpp`.
  Use the built-in filters.

## Built-in filters are the single place for signal cleanup

The filter chain runs before a value is accepted. Reuse it:

- `filter_moving_median(n)` / `filter_jmc_median()`
- `filter_average(n)`, `filter_sliding_average(n)`, `filter_time_average(ms)`
- `filter_minchange(delta)` (precision)
- `filter_limit_time(ms)` (rate limit)
- `filter_restrict(min, max)`, `filter_binarize(...)`, `filter_interval_map(...)`

See `doc/node_help/filter.rst`. A driver that hand-rolls a ring buffer and a
median is duplicating functionality and must be migrated.

## Build, test, deploy

```bash
cd <node>
compile                 # build only
deploy serial           # flash over USB (auto-detects the port)
deploy                  # OTA when the node is online
adopt                   # adopt an already flashed node
```

Tests:

```bash
pytest -s -v tests/test_compilation.py
iot test compile --boards=wemos_d1_mini,esp32 --devices=laser_distance
```

Use `tests/conf_data.py` to add combinations. Compilation tests use the
`compile` command in a generated node directory. They must not need a
gateway, network, or real hardware; hardware tests are opt-in in
`tests/test_hardware.py`. Do not run tests against a real system directory or
a live node. Mock the environment, not the code under test. Skip with a clear
reason when a toolchain or hardware is missing.

## Adding a device

1. Put the driver in `lib/node_types/esp/src/dev_<name>.h` and `.cpp`.
   Derive from `Device`. Override `start()` and `measure()`. `measure()`
   returns `true` to publish the current value and `false` to skip it.
2. Add a section to `lib/node_types/esp/devices.ini`:
   `aliases`, `filename`, `class`, `depends`, and library fields if needed.
3. Add `doc/node_help/<name>.rst` and an entry in
   `doc/node_help/commands.rst`.
4. Add an example under `examples/` and a combination to `tests/conf_data.py`.
5. Run the compilation tests.

Do not invent a new command name that already exists as a C/C++ or library
function. The generated macro rewrites every occurrence of the token. The
`tone` device is the cautionary example (see `TODO.md` and issue #242).

## Adding a board/node type

1. Create `lib/node_types/<board>/` and link `base` to the closest parent.
2. Add `src/pins.h`. Add `src/platform_includes.h` or
   `src/platform_extras.h` only when the board needs different libraries or
   early initialization.
3. Add an `[env:<board>]` block to `lib/node_types/esp/platformio.ini`.
4. Add `src/testdefs.h` when the generic test pins do not work.
5. Add the board to `tests/conf_data.py`.
6. Document it in `doc/hardware.rst` and, for a full product, in
   `doc/projects_help/`.

ESP32-C3/C6 boards use `pioarduino`; pin the platform release in
`platformio.ini` instead of using floating `stable`. `bin/deploy_single`
automatically gives pioarduino boards a separate PlatformIO packages
directory, because pioarduino and espressif32 delete each other's framework
packages.

## Documentation map

| You changed | Update |
|---|---|
| a device command | `doc/node_help/<name>.rst`, `doc/node_help/commands.rst`, example |
| a board | `doc/hardware.rst`, `doc/projects_help/`, `tests/conf_data.py` |
| the build/deploy flow | `doc/deployment-process.rst`, `AGENTS.md` |
| a design decision | `doc/architecture-decisions.rst` |
| a known limitation or next step | `TODO.md` |

## Validation and done

- Build the docs after editing `doc/`: `make -C doc html` (needs Sphinx and
  `sphinx-bootstrap-theme`; set `IOTEMPOWER_ROOT` and `IOTEMPOWER_LOCAL`).
- Run `pytest -s -v tests/test_compilation.py` (or `iot test compile`) for
  driver changes when the toolchain is available.
- Use the repository's own commands. If a check is missing, add it to the
  repository instead of relying on a one-off shell command.
- Run `git status --short` and confirm only intended files changed. No
  generated or private artifacts.
- Report what changed, what you deliberately did not change, and what you
  could not validate. List unrelated issues separately.
- Do not claim a test passed unless you ran it.

## Known traps

- `build/` in a node is generated. Never edit it.
- `command_checker.py` tokenizes identifiers, including library method names.
  `M5.Speaker.tone(...)` selects the `tone` device, and the generated
  `#define tone(...)` also rewrites `ESP32Tone.h`. Wrap such calls in a macro
  until the device command is renamed (issue #242).
- The M5 drivers are inherited. `m5sticks3` maps `StickCP2` to `M5` and uses
  M5Unified; the display, IMU, microphone, and sleep manager come from
  `m5stickc_plus2`.
- `sleep_mgr` is auto-included on all ESP boards. The generic copy is in
  `lib/node_types/esp/src`; the M5 copy adds battery reporting. The two
  copies should be consolidated (see `TODO.md`).
