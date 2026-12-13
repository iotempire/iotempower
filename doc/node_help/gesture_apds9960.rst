gesture_apds9960
================

..  code-block:: cpp

    gesture_apds9960(name/*, light is false, proximity is true, gesture is true*/);

Create a new APDS-9960 color, proximity, and gesture sensor.

The APDS-9960 is an I2C sensor that can report ambient/red/green/blue light,
proximity, and hand gestures. Choose which values to expose with the three
flags.

Parameters
----------

- ``name``: the name it can be addressed via MQTT in the network. Inside the code
  it can be addressed via IN(name).

- ``light``: optional boolean (default false). Adds a ``color`` subdevice that
  reports ``ambient,red,green,blue``.

- ``proximity``: optional boolean (default true). Adds a ``proximity``
  subdevice.

- ``gesture``: optional boolean (default true). Adds a ``gesture`` subdevice that
  reports ``up``, ``down``, ``left``, ``right``, ``near``, ``far``, or ``none``.

- ``.with_threshold(threshold, high, low)``: turn the proximity subdevice into a
  two-word sensor. A reading at or below ``threshold`` reports ``high``,
  otherwise ``low``. The one-argument form uses ``"object"`` and
  ``"nothing"``.

Subdevices
----------

The subdevice suffixes are added in this order, only for the enabled parts:
``color``, ``proximity``, ``gesture``. For a node ``gesture_sensor``:

- ``gesture_sensor/color`` -> ``ambient,red,green,blue``
- ``gesture_sensor/proximity`` -> ``0`` to ``255`` (or the threshold words)
- ``gesture_sensor/gesture`` -> ``up``, ``down``, ``left``, ``right``,
  ``near``, ``far``, or ``none``

Example
-------

..  code-block:: cpp

    gesture_apds9960(gesture_sensor);  // proximity and gesture

    gesture_apds9960(all, true, true, true);  // color, proximity, gesture

    gesture_apds9960(near, false, true, false)
        .with_threshold(50);  // "object" when close

Wiring
------

The APDS-9960 operates at 3.3V. Most breakout boards include a regulator and
level shifting, so check your module:

- **VCC**: Connect to 3.3V (or 5V on boards with a regulator)
- **GND**: Connect to ground
- **SDA**: Connect to the SDA pin of your microcontroller
- **SCL**: Connect to the SCL pin of your microcontroller

For stable gestures, place a 100 uF capacitor between GND and VCC close to the
sensor.

The sensor uses I2C address ``0x39`` (fixed in the library).

Technical Details
-----------------

- **Interface**: I2C (address 0x39)
- **Supply Voltage**: 3.3V
- **Polling**: 500 ms
- **Gesture Directions**: up, down, left, right, near, far
