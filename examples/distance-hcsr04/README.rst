HC-SR04 distance
================

Reads distance from an HC-SR04 (or RCWL-1601) ultrasonic sensor and
publishes it in mm.

Wiring
------

- VCC to 5V
- GND to GND
- TRIG to D5
- ECHO to D6 (the HC-SR04 ECHO is 5V; use a level divider or a
  5V-tolerant module such as the RCWL-1601)

Topics
------

- ``<node>/distance``: distance in mm (integer).

See `hcsr04 <../../doc/node_help/hcsr04.rst>`_ for details.
