M5StickS3
=========

The M5StickS3 is an ESP32-S3 board with a color display, IMU, microphone,
speaker, two buttons, IR transmitter and receiver, and a Grove port.
IoTempower supports it through the ``m5sticks3`` node type.

..  code-block:: bash

    board="m5sticks3"

The node type inherits ``m5stickc_plus2``, which inherits ``m5stickc`` and
``esp32``. It uses M5Unified directly and maps ``StickCP2`` to ``M5``, so the
Plus2 display, IMU, microphone, and sleep drivers are reused.

Drivers
-------

..  code-block:: cpp

    m5stickc_display(console, 2, 1);            // font 2, landscape
    m5stickc_imu(imu, true, true, false, true); // gyro, acc, no ypr, temp
    m5stickc_mic(mic);                          // audio over MQTT

The sleep manager is automatic on every ESP board. On the StickS3 it also
reports the battery:

- ``<node>/sleep_mgr``: sleep state and countdown
- ``<node>/sleep_mgr/battery``: level in percent
- ``<node>/sleep_mgr/battery/charging``: ``on``/``off``
- ``<node>/sleep_mgr/battery/usb``: ``on``/``off``

The battery level is smoothed and reported once per second. The raw value
jumps while charging.

Pins
----

..  list-table::
   :header-rows: 1

   * - Name
     - GPIO
     - Note
   * - ``BUTTON_A``
     - 11
     - front key, active low; also ``BUTTON_HOME`` and ``FLASHBUTTON``
   * - ``BUTTON_B``
     - 12
     - side key, active low
   * - ``BACKLIGHT``
     - 38
     - controlled by the display; do not use as a plain output
   * - ``SDA`` / ``SCL``
     - 9 / 10
     - Grove port, default external I2C bus
   * - ``SDA_INTERNAL`` / ``SCL_INTERNAL``
     - 47 / 48
     - internal bus: IMU, power chip, audio codec
   * - ``IR_TX`` / ``IR_RX``
     - 46 / 42
     - IR LED and receiver
   * - ``HAT_G1`` ... ``HAT_G8``
     - 1 ... 8
     - Hat2 header; ``A0`` maps to ``HAT_G1``

There is no GPIO-controlled onboard LED, so ``ONBOARDLED`` and the adoption
blink are not available.

Examples
--------

- ``examples/m5sticks3/basic-with-screen``: IMU, battery, buttons, and
  speaker on the display.
- ``examples/m5sticks3/microphone-level``: display demo that polls the
  microphone directly. It is marked as a warning and is not the recording
  pattern to copy.

Caveats
-------

The speaker method ``M5.Speaker.tone()`` contains the identifier ``tone``,
which is also an IoTempower device command. The device detector matches the
bare identifier, and the generated ``#define tone(...)`` rewrites the
library ``tone()`` function. Until issue #242 renames or guards the device,
keep the call inside a macro as the example does.

Serial output uses the native USB port. There is no USB-UART chip on the
board.
