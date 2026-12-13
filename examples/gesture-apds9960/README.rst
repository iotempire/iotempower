APDS-9960
=========

Minimal node that reads proximity and gestures from an APDS-9960 over I2C.

Wiring
------

- VCC to 3.3V (or 5V on modules with a regulator)
- GND to GND
- SDA to the default I2C SDA pin (D2 on a Wemos D1 Mini)
- SCL to the default I2C SCL pin (D1 on a Wemos D1 Mini)
- Add a 100 uF capacitor between GND and VCC near the sensor for stable
  gestures

The sensor uses I2C address ``0x39``.

Topics
------

- ``<node>/gesture/proximity``: proximity 0 to 255.
- ``<node>/gesture/gesture``: up, down, left, right, near, far, or none.

See `gesture_apds9960 <../../doc/node_help/gesture_apds9960.rst>`_ for details.
