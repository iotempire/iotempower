Servo control
=============

Drives a hobby servo from MQTT. Send an angle from 0 to 180 to the set
topic.

Wiring
------

- Servo VCC to an external 5V supply (not the board 3.3V)
- Servo GND to GND (common with the board)
- Servo signal to D6

Topics
------

- ``<node>/motor/set``: target angle from 0 to 180.

See `servo <../../doc/node_help/servo.rst>`_ for details.
