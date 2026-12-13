Testing IoTempower
==================

Overview
--------------------------------

IoTempower ships a pytest suite in ``tests/`` and runs it in GitHub Actions.
Compilation tests need no hardware. Deploy and hardware tests need a Raspberry
Pi gateway and connected boards.

Running Tests Locally
--------------------------------

Enter the environment and run the compilation tests (no hardware needed):

.. code-block:: bash

   iot test compile

``iot test`` with no arguments runs every test file, including the deploy and
hardware tests, which need a Raspberry Pi gateway (see `Deploy and Hardware
Tests`_). On a normal laptop, use ``iot test compile``.

Shortcuts:

- ``iot test compile``: ``tests/test_compilation.py``.
- ``iot test smoketest`` (or ``iot test simple``): compile ``input`` and
  ``output`` on ``wemos_d1_mini`` and ``esp32minikit``.
- ``iot test <device>``: compile one device on ``wemos_d1_mini`` and
  ``esp32minikit`` (for example ``iot test bmp280``).
- ``iot test deploy``: ``tests/test_deploy.py`` (needs a Pi gateway).
- ``iot test hardware``: ``tests/test_hardware.py`` (needs a Pi gateway and two
  boards).
- ``iot test install``: ``tests/test_installations.py``.

Any other arguments are forwarded to pytest, so
``iot test compile --boards=wemos_d1_mini,esp32 --devices=bmp280`` works.

Running pytest Directly
--------------------------------

.. code-block:: bash

   iot
   cd "$IOTEMPOWER_ROOT/tests"
   pytest -s -v
   pytest -s -v test_compilation.py --boards=wemos_d1_mini,esp32 --devices=bmp280

Compilation Tests
--------------------------------

``test_compilation.py`` builds node combinations from ``tests/conf_data.py``:

- ``boards``: boards to test (the full list includes ``wemos_d1_mini``,
  ``esp32``, ``esp32minikit``, ``m5stickc_plus2``, ``m5sticks3``, and more).
- ``devices``: device name and example syntax pairs.
- ``isolated_combinations_to_test``: device/board pairs that only build on
  specific boards.

These tests need the PlatformIO toolchain but no gateway, network, or real
hardware. The shared compile cache is kept by default; set
``IOTEMPOWER_TEST_REMOVE_CACHE=true`` to wipe it for a clean run.

To add coverage, add a board or a device entry to ``tests/conf_data.py``.

Deploy and Hardware Tests
--------------------------------

``test_deploy.py`` and ``test_hardware.py`` run against a Raspberry Pi
gateway. Configure these values in ``tests/conf_data.py`` before running:

- ``gateway_host``: the Pi host name (default ``iotgateway``).
- ``default_username``: the SSH user on the Pi.
- ``private_key_file_path``: SSH key for password-less login.
- ``nodes_folder_path``: where the Pi keeps the test system.
- ``mqtt_listen_period`` and ``local_bind_mqtt_port``: the MQTT listen window
  and the local port used to tunnel the Pi broker over SSH.
- ``cases_for_deployment`` and ``cases_for_hardware``: the test cases (board,
  ``setup.cpp`` lines, and expected MQTT topics and payloads).
- ``deploy_device_address``, ``tester_device_address``, and
  ``tested_device_address``: serial device paths on the Pi for hardware tests.

Set up SSH first, for example ``ssh-copy-id <user>@iotgateway``. The hardware
test needs two connected boards (tester and tested).

Installation Tests
--------------------------------

``test_installations.py`` checks that the dependencies selected during
``iot install`` are present. It reads ``installation_options.json`` from
``$IOTEMPOWER_LOCAL``; that file is written by the installer, so the test fails
if the installer was never run. Docker and Raspberry Pi images already contain
the checked dependencies, so this test is not needed there.

``test_install_checks.py`` is a pure unit test for the installer's
check-command builder and needs no hardware.

Deploy Lock Test
--------------------------------

``test_deploy_lock.py`` guards the deploy lock message (issue #22): a second
deploy while the lock is held must print the warning instead of failing
silently.

GitHub Actions
--------------------------------

- ``.github/workflows/compilation-tests.yml``: runs on pull requests and on
  demand with board and device inputs. The PR smoke set is
  ``wemos_d1_mini,esp32minikit,m5sticks3`` and
  ``input,output,analog,rgb_strip_bus,melody,sleep_mgr``.
- ``.github/workflows/extended-compilation-tests.yml``: larger scheduled or
  manual matrix.
- ``.github/workflows/smoke-tests.yml``: quick smoke check.

Docker
--------------------------------

Run the suite in Docker (or Podman) with the repository checked out at
``~/iot``:

.. code-block:: bash

   cat ~/iot/bin/curl_install_docker | IOTEMPOWER_REPO=~/iot bash -s -- test compilation

M5StickS3 Hardware Check
--------------------------------

The M5StickS3 test node lives in
``ulnoiot-configs/testing/testsystem/m5sticks3-test`` (an external checkout,
not part of this repository).

- Flash it with ``deploy serial``, then press the power button once to boot.
- The display shows IMU, battery, charging, USB, and the button counters.
- Buttons A and B should beep high and low.
- MQTT topics: ``m5sticks3-test/sleep_mgr``, ``.../battery``,
  ``.../battery/charging``, ``.../battery/usb``.

Sleep manager checks:

- ``sleep <ms>`` (timed) sleeps and wakes itself; the node reconnects.
- ``sleep`` (indefinite) and ``shutdown`` power off; wake them with a single
  click of the power button.

See `deployment-process.rst <deployment-process.rst>`_ for the M5StickS3 power
and download-button behavior.

Troubleshooting
--------------------------------

- ``iot test`` fails in ``test_deploy`` or ``test_hardware``: these need a Pi
  gateway. Use ``iot test compile``, or configure ``tests/conf_data.py`` and
  SSH as described above.
- ``test_installations`` reports a missing ``installation_options.json``: run
  the installer (``iot install``) first, or use Docker or the Pi image.
- Compilation errors about missing tools: run ``iot install`` to get the
  PlatformIO toolchain.
