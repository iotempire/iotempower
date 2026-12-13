Menus and Terminal UIs
======================

IoTempower has several terminal menus. ``iot menu`` is the single entry point
(the roof): it starts the Textual menu when available and keeps the older
menus reachable until their flows are ported.

.. code-block:: bash

   iot menu              # Textual menu, falls back to the classic menu
   iot menu textual      # Textual menu from lib/iot_menu_new
   iot menu classic      # Original Node.js menu from bin/user_menu.js
   iot menu ap           # Standalone AP configurator
   iot menu server       # Serve the Textual menu over HTTP (iot_server)
   iot menu list         # List the menus and their state

Set ``IOTEMPOWER_MENU=classic`` to force the classic menu when no subcommand is
given.

Menus
-----

.. list-table::
   :widths: 20 32 48
   :header-rows: 1

   * - Entry
     - Location
     - State
   * - Textual menu
     - ``lib/iot_menu_new`` (``iot menu textual``)
     - Future default. Deploy, adopt, WiFi/OpenWRT setup, MQTT, web starter,
       AP configurator, and more.
   * - Classic menu
     - ``bin/user_menu.js`` (``iot menu classic``)
     - Original Node.js TUI. Reachable from the Textual menu and the
       subcommand; to be retired once all flows are ported.
   * - AP configurator
     - ``lib/ap_configurator`` (``iot menu ap``)
     - Textual AP/WiFi configurator; also embedded in the Textual menu.
   * - Web menu
     - ``bin/iot_server`` (``iot menu server``)
     - Serves the Textual menu in a browser via ``textual-serve``. Caddy
       serves it at ``/menu/``; ``bin/menu_starter`` runs the backend.
   * - Legacy Python menu
     - ``bin/user_menu-python.py``
     - Old ``prompt_toolkit`` menu; deprecated and not started by ``iot menu``.
   * - Setup prompts
     - ``bin/wifi_setup_*``, ``bin/wifi_openwrt_*``, ``bin/setup_*conf``
     - Interactive shell prompts used by the menus; being folded into Textual
       screens.

The web menu is also a service. ``iot service start --web`` (and the default
``iot service start``) starts it behind Caddy, at ``https://<gateway>/menu/``
(``http://localhost:40080/menu/`` with the local Caddy config).
``iot service start --menu`` runs the menu alone on ``localhost:8000``.

Testing actions without a TUI
-----------------------------

``iot menu --test`` runs the same actions without starting the Textual UI, so
you can check what a menu entry does and see the result from a terminal:

.. code-block:: bash

   iot menu --test --list
   iot menu --test deploy --path ~/iot-systems/demo
   iot menu --test wifi-update --path ~/iot-systems/demo --ssid lab --password secret
   iot menu --test shutdown                 # dry run
   iot menu --test shutdown --run --force   # actually power off

By default it prints the working directory, the command, and the stdin it
would send (passwords are hidden). Add ``--run`` to execute; destructive
actions also need ``--force``.

The Textual menu
----------------

Start it with ``iot menu textual`` (or plain ``iot menu``). It provides:

- Deploy and adopt screens, with streamed output.
- WiFi system credentials and OpenWRT router setup.
- System and node folder creation, pre-flash, initialize serial, and upgrade.
- MQTT listen and publish consoles.
- The web starter log viewer.
- The AP configurator, embedded.
- Shutdown/poweroff, WiFi update, and gateway setup, through the shared action
  screen.
- A "Classic (Node.js) menu" button, so the old menu stays reachable.

Keyboard shortcuts
~~~~~~~~~~~~~~~~~~

The menu accepts single-key shortcuts, like the classic menu; the key is shown
in parentheses on each button. The basic menu keeps deploy, new folder, MQTT,
and exit; the other actions are under Advanced.

- Basic: ``D`` deploy, ``N`` new folder, ``V`` advanced, ``M`` MQTT,
  ``X`` exit.
- Advanced: ``A`` adopt, ``C`` WiFi setup, ``W`` web starter,
  ``G`` AP configurator, ``J`` classic menu, ``P`` pre-flash,
  ``I`` initialize serial, ``U`` upgrade, ``Y`` new system, ``S`` shell,
  ``O`` shutdown, ``B``/``X`` back.
- WiFi: ``W`` system.conf credentials, ``R`` OpenWRT setup, ``U`` update
  OpenWRT credentials, ``P`` Pi gateway WiFi, ``B``/``X`` back.
- MQTT: ``L`` listen, ``P`` publish, ``B``/``X`` back.

``E`` opens the selected file in an external editor; ``Enter`` uses the
built-in editor.

Editing files
~~~~~~~~~~~~~

``iot edit <file>`` (and ``E`` in the menu) opens a file with ``$EDITOR`` when
set, otherwise the first of ``fresh``, ``micro``, ``nano``. The TUI suspends
while the editor runs. ``iot_edit --print`` shows which editor would be used.

Run it directly during development with the repository virtual environment:

.. code-block:: bash

   cd "$IOTEMPOWER_ROOT/lib/iot_menu_new"
   "$IOTEMPOWER_LOCAL/vp/bin/python" app.py

Dependencies are installed from ``lib/iot_installs/requirements.txt`` by
``iot_install``: ``textual`` for the TUI and ``textual-serve`` for the web
server. ``iot upgrade`` reinstalls them with ``--upgrade`` when those
requirement files change in a pull.

See `tool-support.rst <tool-support.rst>`_ for the full command list.
