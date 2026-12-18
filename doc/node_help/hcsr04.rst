hcsr04/rcwl-1601
================

..  code-block:: cpp

    hcsr04(name, trigger_pin, echo_pin/*, timeout_us, interval_ms*/);

Create a new HC-SR04 (or RCWL-1601) ultrasonic distance measuring device.
It reads the distance in mm.

Defaults: ``timeout_us`` is 60000 (60ms), ``interval_ms`` is 60ms. The
timeout is how long to wait for an echo before giving up; the interval is the
minimum time between trigger pulses.

**other names**: ultra_sonic_distance

Parameters
----------

- ``name``: the name it can be addressed via MQTT in the network. Inside the code
  it can be addressed via IN(name).

- ``trigger_pin``: where the trigger pin is connected to

- ``echo_pin``: where the echo pin is connected to

- ``timeout_us``: how long to max wait for a return signal. Usually no need to
  change it for an HC-SR04. For a waterproof SR04-M2 / JSN-SR04T, try a longer
  timeout such as 80000 (80ms); some clones also need a longer interval such as
  80-100ms.

- ``interval_ms``: minimum time between trigger pulses. Waterproof
  single-transducer modules need at least 50-60ms between measurements.

- ``.with_timeout_us(timeout_us)`` / ``.with_interval_ms(interval_ms)``:
  change those values after construction instead of passing them to the
  constructor.

- ``.with_trigger_pulse_us(pulse_us)``: trigger pulse width, default 20us.
  Waterproof modules often need a bit more than the 10us HC-SR04 minimum.
  Some low-power variants need a longer pulse (about 1000-1200us) to wake up.
  Only use that when the module is configured for that mode.

- ``.with_trigger_active_low()``: some JSN-SR04T-2.0 clones idle HIGH on the
  trigger input and need a negative pulse instead of a positive one. If the
  module LED never follows the trigger rate, measure the TRIG/RX pin without
  the ESP attached: about 0V means the normal active-high mode; close to VCC
  suggests trying this option.

- ``.with_precision(precision)``: can be used to only react for changes in
  measuring that are bigger or equal to this value

Example
-------

..  code-block:: cpp

    hcsr04(distance, D5, D6).with_precision(10);

    // waterproof SR04-M2 / JSN-SR04T with longer timeout and cycle
    hcsr04(distance, D5, D6, 80000, 100).with_precision(10);


Wiring
------

**WARNING:**
The HCSR04 usually needs 5V input voltage (some though also work with 3.3V,
test first on 3.3V, if it does not work build the voltage divider and
try with 5V). To read the Echo Pin with a 3.3V
device like the esp8266 or a Raspberry Pi zero, you must use a level shifter 
or setup a voltage divider for the echo-pin (for example echo pin via 1kOhm to 
the GPIO-Echo-Input and 2kOhm to ground).

The RCWL-1601 is specified for 3.3V and does not need the voltage
divider, do not connect it to 5V!

Waterproof SR04-M2 / JSN-SR04T modules have a separate control board and
probe. Check that the mode resistor leaves the module in trigger/echo (pulse
width) mode rather than UART mode; in UART or low-power modes the board expects
different signals and produces timeouts or random readings.

**Pin labels on waterproof boards:** the control board is often labeled
``RX`` and ``TX``. These names are from the module's UART perspective. In
trigger/echo mode:

- ``RX`` is the trigger input -> connect it to the ``trigger_pin`` (``TRIG``)
- ``TX`` is the echo output -> connect it to the ``echo_pin`` (``ECHO``)

Do not swap RX and TX when wiring the sensor as an HC-SR04 replacement.

They usually need 5V supply, have a blind zone of about 20-30cm, and can keep
ECHO high for 40-60ms when there is no echo. Use a longer timeout and cycle
time (see above) and keep the probe perpendicular to the surface. The 5V ECHO
output still needs a level divider when connected to a 3.3V board such as an
ESP32 or ESP8266 (for example 1kOhm to the GPIO and 2kOhm to ground), and the
sensor and microcontroller must share GND. When the module is powered from 5V,
some clones also need a 5V-level trigger signal; a 3.3V GPIO may not reliably
trigger them (use a level shifter or power the module from 3.3V if it is rated
for 3.3V).

If ECHO stays low or the readings are very unreliable, check these hardware
points: most waterproof boards have an LED that flashes when a trigger is
accepted (if it never flashes, TRIG is not reaching the module or the mode is
wrong); the probe cable is seated; some clones want a 4.7k-10kOhm pull-up
between ECHO and the supply; and the sensitivity trim pot needs a hard target
at about 1m, not the 25cm blind zone. A plain HC-SR04 on the same pins is a
quick way to rule out the driver or the GPIO.

If you want to know more about voltage dividers,
check https://learn.sparkfun.com/tutorials/voltage-dividers.

**Attention:**
Be careful running this on D1, D2 on the 
Wemos D1 Mini (probably also NodeMCU) -
there seems to be an internal
resistor interfering, better use D5, D6, or D7.
