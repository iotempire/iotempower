M5StickS3 wired DMX to Art-Net
================================

Forward a wired DMX universe to a unicast Art-Net destination over Wi-Fi.
The node sends all 512 channels from each complete lighting frame. It does
not send RDM or short frames. If DMX input stops, Art-Net output stops; the
destination decides what to do with its last values.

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

Install the pinned ``esp_dmx`` library using the example's dependency-only
PlatformIO manifest. Then use IoTempower to compile and deploy the node:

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
