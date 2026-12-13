BH1750
======

Minimal node that reads a BH1750 ambient light sensor over I2C and
publishes the light level in lux.

Wiring
------

- VCC to 3.3V
- GND to GND
- SDA to the default I2C SDA pin (D2 on a Wemos D1 Mini)
- SCL to the default I2C SCL pin (D1 on a Wemos D1 Mini)

The sensor uses I2C address ``0x23``.

Topics
------

- ``<node>/lux``: light level in lux (integer).

See `bh1750 <../../doc/node_help/bh1750.rst>`_ for details.
