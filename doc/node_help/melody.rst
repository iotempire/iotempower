melody
======

..  code-block:: cpp

    melody(name, pin/*, pwm frequency is by default 1000*/);

**Other names:** ``rtttl``

Create a buzzer melody device based on PWM.

..  note::

   This command was called ``tone`` before issue #242. It was renamed to
   ``melody`` because the generated ``tone`` macro collided with the
   Arduino and ESP32Servo ``tone()`` function. Update existing setups to
   ``melody(...)``.

It subscribes to:

- ``[nodename]/[name]/play`` for melody strings

It publishes:

- ``[nodename]/[name]/status`` with ``playing`` and ``stopped``

Send ``stop`` to ``.../play`` to stop playback immediately.

Setup
-----

..  code-block:: cpp

    melody(buzzer, D5);

Melody format
-------------

The melody device uses RTTTL-style strings:

``name:d=<duration>,o=<octave>,b=<bpm>,k=<key>:<notes>``

- ``d``: default note duration denominator (for example ``4`` = quarter note)
- ``o``: default octave
- ``b``: tempo in bpm
- ``k``: optional key with major/minor marker (for example ``cmaj``, ``am``, ``dmin``)
- ``notes``: comma-separated notes, for example ``8c,8d,8e,2p,8g#6``

Notes support:

- ``a``..``g`` and ``p`` (pause)
- optional ``#``
- optional octave digit
- optional ``.`` for dotted note
- optional leading duration (uses ``d`` if omitted)

Example
-------

..  code-block:: text

    test:d=4,o=5,b=140,k=am:8a,8b,8c6,8b,4a,4p,8e,8f,8e,2d
