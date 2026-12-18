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

For waterproof SR04-M2 / JSN-SR04T boards, the pins are often labeled ``RX``
and ``TX``. In trigger/echo mode ``RX`` is the trigger input (connect to
``trigger_pin`` / D5) and ``TX`` is the echo output (connect to ``echo_pin`` /
D6). They are named from the module's UART perspective - do not swap them.
Keep GND common and level-shift the 5V ECHO output for 3.3V boards.

Topics
------

- ``<node>/distance``: distance in mm (integer).

See `hcsr04 <../../doc/node_help/hcsr04.rst>`_ for details.
