i2s_player
==========

..  code-block:: cpp

    i2s_player(name, bclk, lrck, data);

Pure I2S output for 16 bit PCM audio. The player owns the I2S bus and the
playback task. The samples come from a separate source device, so the player
does not know about files or storage media.

Sources
-------

- ``i2s_tone(name, frequency)``: test tone, default 440 Hz.
- ``sd_audio(name, IN(sd))``: WAV file from an SD card. See
  `sd_card <sd_card.rst>`_ and `sd_audio <sd_audio.rst>`_.

Declare the source before the player.

..  code-block:: cpp

    sd_card(sd, 2, 4, 6, 8);          // CS, SCK, MOSI, MISO
    sd_audio(quelle, IN(sd));
    i2s_player(player, 40, 36, 38);   // BCLK, LRCK, DATA

Topics
------

With the device name ``player``:

- ``<node>/player/set``: command topic
- ``<node>/player/volume``: current volume 0 - 100, retained
- ``<node>/player/status``: ``idle``, ``playing <file>``, or
  ``error: <reason>``, retained

Commands
--------

..  list-table::
   :header-rows: 1

   * - Payload
     - Action
   * - ``play <argument>``
     - Start the source. A tone source expects a frequency, for example
       ``play 440``. An SD source expects a file name, for example
       ``play ding.wav``.
   * - ``play <file>:left``
     - Play only the left channel. Also ``:right``, ``:both``, ``:l``,
       ``:r``, ``:b``.
   * - ``stop``
     - Stop playback.
   * - ``volume <0-100>``
     - Set the volume in percent.

Examples
--------

..  code-block:: bash

    mosquitto_pub -t "lab/player/set" -m "volume 40"
    mosquitto_pub -t "lab/player/set" -m "play 440"
    mosquitto_pub -t "lab/player/set" -m "play ding.wav:left"
    mosquitto_pub -t "lab/player/set" -m "stop"

Errors are published on the status topic, not only written to the serial log.

Platform
--------

I2S playback exists on ESP32. On other platforms the device stays
compilable and inactive.
