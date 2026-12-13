Button and LED
==============

Press the button to toggle the onboard LED.

Wiring
------

- Connect a push button between D3 and GND (the internal pull-up keeps D3
  high when the button is open)
- The onboard LED is used as the output

Topics
------

- ``<node>/button``: released or pressed.
- ``<node>/led``: off or on (also accepts ``/set``).

See `input <../../doc/node_help/input.rst>`_ and
`output <../../doc/node_help/output.rst>`_ for details.
