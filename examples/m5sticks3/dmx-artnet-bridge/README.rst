M5StickS3 DMX bridge and latency rig
===================================

Forward a wired DMX universe to a unicast Art-Net destination over Wi-Fi.
The node sends all 512 channels from each complete lighting frame. It does
not send RDM or short frames. If DMX input stops, Art-Net output stops; the
destination decides what to do with its last values.

The bridge works by itself with any compatible Art-Net destination. This
example also includes a DMX receiver, a timing sender, and an optical
sensor for comparing HTTP, Art-Net, MQTT, and ESP-NOW. The four-protocol
comparison uses the timing sender, not the wired bridge.

Wiring
------

Use an RS-485 receiver with 3.3 V logic, such as the Elecrow CIA00485T.
With power off, connect its RXD output to StickS3 G44 (Hat2 pin 12) and
connect the logic grounds. Use a regulated 3.3 V supply and leave TXD
disconnected. On the bus side, connect Data+ to A+, Data- to B-, and DMX
common to bus common. Terminate the bus at the end of the line. Do not
connect the DMX data pair directly to the StickS3.

Configure and deploy
--------------------

Use an IoTempower installation that preserves the board inheritance
symlinks. On WSL, clone with Linux Git on the Linux filesystem.

From this directory, copy ``system.conf.example`` to ``system.conf`` and
set the Wi-Fi and broker settings for your IoTempower system. Copy
``bridge/target.example.h`` to ``bridge/target.h`` and set the Art-Net
destination's IPv4 address and universe. Use a trusted local network.

Install the pinned libraries using the example's dependency-only PlatformIO
manifest. Then use IoTempower to compile and deploy the bridge:

.. code-block:: sh

   iot exec iot_platformio pkg install
   (cd bridge && iot exec compile)
   (cd bridge && iot exec deploy serial /dev/ttyACM0)

Replace the serial port as needed. Keep the node's generated ``key.txt``
for later OTA deployment. The destination must already be listening for
Art-Net on UDP port 6454; no vendor-specific HTTP control is used.

Test
----

Send a full universe from a lighting controller. Change channels 1 and
512 and confirm both reach the destination. The display shows the bridge
status and the battery level reported by IoTempower's sleep manager.
Stop the DMX source and confirm that Art-Net packets stop.

To check the packet format without hardware:

.. code-block:: sh

   c++ -std=c++11 -Wall -Wextra -Werror tests/artdmx_test.cpp -o /tmp/artdmx_test
   /tmp/artdmx_test

Receiver and latency test
-------------------------

The three timing nodes use the same ``system.conf``. Use a broker reachable
on TCP port 1883 for MQTT trials and keep the nodes on the same 2.4 GHz
Wi-Fi channel for ESP-NOW.

* **Receiver:** Connect a separate RS-485 transceiver's TXD input to G43
  (Hat2 pin 10), with shared logic ground and a regulated 3.3 V supply.
  Leave RXD disconnected for transmit-only operation. Wire its DMX output
  to the fixture. The front button cycles receiver modes; to use the
  standalone bridge with it, select Art-Net and universe 0.
* **Light sensor:** Connect a KY-018 signal to G5 (Hat2 pin 2), 3.3 V
  to Hat2 pin 13, and ground to Hat2 pin 1. Position the sensor so its ADC
  reads above 600 when dark and at or below 600 when lit.
* **Timing sender:** With power off, connect its G6 (Hat2 pin 6) to G6
  on the sensor and receiver. Tie their grounds together, not their power
  rails. The wired bridge does not use this trigger.

Flash one StickS3 at a time from the corresponding node directory, using
the serial command above. Flash the receiver first, then copy
``sender/targets.example.h`` to ``sender/targets.h``. Set the receiver's
actual IP, the fixture's DMX channel, and the ON/OFF levels before flashing
the sender. The timing sender selects the receiver mode before each trial.
Do not run the bridge and the benchmark against the same receiver at the
same time.

Run this smoke test with Node.js 20 or newer. Substitute the current IPs
shown on the displays and use a fresh trace path:

.. code-block:: sh

   mkdir -p measurements
   node tools/http_trials.mjs --sender 192.0.2.20 \
       --sensor 192.0.2.21 --receiver 192.0.2.22 --protocol espnow \
       --trials 3 --trace measurements/espnow.log > measurements/espnow.csv

The sensor measures trigger-to-light time. For ESP-NOW, the receiver also
logs trigger-to-packet time and the first DMX frame attempt. The runner
downloads both timing logs over Wi-Fi. Repeat with ``http``, ``artnet``,
and ``mqtt`` or run the rotating four-protocol benchmark:

.. code-block:: sh

   node tools/protocol_benchmark.mjs --sender 192.0.2.20 \
       --sensor 192.0.2.21 --receiver 192.0.2.22 --output measurements/benchmark
   node --test tools/http_trials.test.mjs
