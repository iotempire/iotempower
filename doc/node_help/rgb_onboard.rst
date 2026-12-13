rgb_onboard
===========

..  code-block:: cpp

    rgb_onboard(name/*, pin is by default RGBLED*/);

Create a new rgb device object for a single WS2812 rgb led that is mounted
on the board itself (ESP32 boards only), for example on the M5Stack NanoC6
(``m5nanoc6``) or the M5Stack AtomS3 Lite (``m5atoms3_lite``).
Name will be appended to the mqtt topic.

The led is driven by the rgb led support of the arduino-esp32 core, so no
extra library is needed and it works on all ESP32 variants (incl. C3, C6, S3).
If the board needs a separate pin to power the led (``RGBLED_POWER``, e.g. on
the NanoC6), it is switched on automatically.

Topics
------

Under the resulting topic will be the following subtopics:

- ``set``: turn on or off

- ``brightness/status``, ``brightness/set``: read and set brightness (0-255)

- ``rgb/status``, ``rgb/set``: read and set color as colorname, 6-digit hexcode (rrggbb)
  or comma separated triplet (r,g,b)

Parameters
----------

- ``name``: the name it can be addressed via MQTT in the network. Inside the code
  it can be addressed via IN(name).

- ``pin``: (optional) data pin of the led, defaults to ``RGBLED`` defined in
  the board's ``pins.h``. Must be given on boards without ``RGBLED``.

Example
-------

**node name:** ``lab/nano1`` (board: ``m5nanoc6``)

..  code-block:: cpp

    rgb_onboard(rgb);

Now the onboard led can be switched to red by sending ``red`` to the topic
``lab/nano1/rgb/rgb/set``.
