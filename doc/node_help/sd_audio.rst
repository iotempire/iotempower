sd_audio
========

..  code-block:: cpp

    sd_audio(name, IN(sd));

SD card as the audio source of the `i2s_player <i2s_player.rst>`_. The card
itself is the `sd_card <sd_card.rst>`_ device; this device adds WAV decoding
and the ``/audio/`` path convention. Declare it before the player.

Files live in ``/audio/`` on the card. The ``play`` payload of the player is
the file name, so ``play ding.wav`` reads ``/audio/ding.wav``. Names are case
sensitive.

The device has no MQTT topics of its own.

Example
-------

..  code-block:: cpp

    sd_card(sd, 2, 4, 6, 8);          // CS, SCK, MOSI, MISO
    sd_audio(quelle, IN(sd));
    i2s_player(player, 40, 36, 38);   // BCLK, LRCK, DATA

..  code-block:: bash

    mosquitto_pub -t "lab/player/set" -m "play ding.wav"
