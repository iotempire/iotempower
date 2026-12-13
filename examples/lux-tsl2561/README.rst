TSL2561
=======

Minimal node that reads a TSL2561 ambient light sensor over I2C and
publishes the light level in lux.

Wiring
------

- VCC to 3.3V
- GND to GND
- SDA to the default I2C SDA pin (D2 on a Wemos D1 Mini)
- SCL to the default I2C SCL pin (D1 on a Wemos D1 Mini)

The sensor uses I2C address ``0x29``. Use ``tsl2561(lux, true)`` for the
high gain range in very low light.

Topics
------

- ``<node>/lux``: light level in lux (integer).

See `tsl2561 <../../doc/node_help/tsl2561.rst>`_ for details.
