sd_card
=======

..  code-block:: cpp

    sd_card(name, cs, sck, mosi, miso/*, frequency is 4000000 by default*/);

Generic SD card device over SPI. It owns the SPI bus and the card mount, so
other devices can read and write files. Declare it before the devices that
use it and pass it with ``IN()``.

Topic
-----

- ``<node>/<name>/status``: ``unmounted``, ``mounted``, or
  ``error: sd mount`` (retained)

File access
-----------

..  code-block:: cpp

    File log = IN(sd).open("/log/data.csv", FILE_APPEND);
    if (log) log.println("temperature,humidity");

Other calls: ``exists(path)``, ``remove(path)``, ``mkdir(path)``, ``size()``,
``used()``, ``free()``. Paths start at the card root (``/audio/x.wav``); the
Arduino SD layer adds its mount point internally.

Mounting
--------

The card is mounted in ``start()`` and retried on every ``open()``. A node
without a card still boots and recovers as soon as the card appears.

Platform
--------

The card exists on ESP32. On other platforms the device stays compilable and
inactive.
