Tool Support
============

*IoTempower* features several scripted tools to simplify IoT development tasks.

**Use** ``<tool> help`` **to access helpful information about using any of these tools.**

The tools are available after starting the ``iot`` command or prefixing an existing command with ``iot x``.
Commands starting with ``iot_`` can always be run as ``iot <command>``.

Core Environment and Help
-------------------------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Command
     - Description
   * - ``iot``
     - Start an IoTempower shell environment, or run one command directly via exec/x.
   * - ``iot exec <command>`` (or ``iot x``)
     - Execute a command inside the IoTempower environment, e.g. ``iot exec deploy``.
   * - ``iot menu`` / ``umenu``
     - Open the terminal menu. Starts the Textual menu and exposes ``classic`` (Node.js), ``ap``, and ``server`` subcommands; see `Menus <menus.rst>`_.
   * - ``iot edit <file>...``
     - Open files with ``$EDITOR``, else the first of ``fresh``, ``micro``, ``nano``. ``iot_edit --print`` shows the choice.
   * - ``iot help [cmd]`` / ``uhelp [cmd]``
     - Show command help and manual pages (``u*`` variants are in-environment shortcuts).
   * - ``iot env [ignore_system|ignore_node]``
     - Print resolved IoTempower environment variables from current config context.

Node and Firmware Workflow
--------------------------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Command
     - Description
   * - ``compile``
     - Compile firmware for the current node (or for all nodes below a system directory).
   * - ``deploy [node-address|compile|adopt|serial|windows]``
     - Build and deploy firmware OTA, compile-only, flash serial/adopt targets, or export the Windows folder (``deploy windows``): default ``deploy_serial.bat`` (PlatformIO), ``deploy.bat`` (espota OTA from Windows), and experimental/untested ``flash.bat`` (esptool).
   * - ``initialize serial [port] [force]``
     - Initialize/reflash a serially connected node (equivalent to ``deploy serial ...``).
   * - ``adopt <uiot-node-id>|serial [port] [force]``
     - Adopt a node wirelessly via dongle by UIOT id (primary mode); also accepts the serial mode equivalent to ``initialize serial``.
   * - ``console_serial [port] [password]``
     - Open a serial monitor for debug output from a locally connected node.
   * - ``create_node_template [name]``
     - Create a new node template in the current IoT system.
   * - ``create_system_template [name]``
     - Create a new IoT system template (from within ``iot-systems``).

Gateway Services and Access Point
---------------------------------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Command
     - Description
   * - ``iot service <start|stop|restart|status|view>``
     - Orchestrate web, Node-RED, MQTT, access point, and browser menu services with selectors (``--web``, ``--menu``, ``--mqtt``, ``--ap``) or ``--all``/``--default``; tmux mode is default, ``--no-tmux`` runs directly, and ``view`` attaches to the tmux session. Web services are then available by default on http://localhost:40080, and the browser menu at /menu/.
   * - ``iot_service_web <start|stop|status> [full]``
     - Start/stop/status for web stack services (Node-RED, Caddy, browser menu).
   * - ``iot_service_menu <start|stop|status>``
     - Start/stop/status for the browser-served Textual menu.
   * - ``iot_service_mqtt <start|stop|status> [interfaces...]``
     - Start/stop/status for local MQTT broker service.
   * - ``iot_service_ap <start|stop|status> [options]``
     - Start/stop/status for access point lifecycle.
   * - ``accesspoint [show] [--wlan ...] [--gateway ...] [--wlan2 ...] [--gateway2 ...]``
     - Start an AP using configured defaults or interface/IP overrides (requires root privileges).

MQTT Tools
----------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Command
     - Description
   * - ``mqtt_broker`` / ``mqtt_start``
     - Start a local Mosquitto broker, optionally on one or two interfaces/IPs.
   * - ``mqtt_stop``
     - Stop the local MQTT broker process.
   * - ``mqtt_listen [topic_or_subtopic]``
     - Subscribe and print MQTT messages (auto-prefixes node topic in node directories).
   * - ``mqtt_send topic_or_subtopic message``
     - Publish a payload to MQTT (auto-prefixes node topic in node directories).
   * - ``mqtt_log [topic_or_subtopic] outfile``
     - Subscribe and append timestamped MQTT messages to a logfile.
   * - ``mqtt_action topic trigger_type trigger_data command``
     - React to MQTT messages and execute commands on trigger conditions.
   * - ``mqtt_generate_certificates``
     - Generate CA/server certificates and key material for MQTT TLS.

Documentation, Testing, and Maintenance
---------------------------------------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Command
     - Description
   * - ``iot doc`` / ``iot doc make``
      - Build manpages and HTML documentation.
   * - ``iot doc clean``
      - Remove generated documentation artifacts.
   * - ``iot doc serve``
      - Build docs and serve them locally for testing (default port: ``8000``, which the browser menu also uses; do not run both at once). For regular gateway web serving use ``iot service web``.
   * - ``iot test [compile|deploy|hardware|install|smoketest|simple|device]``
      - Run pytest-based test subsets including compile, deploy, hardware, install, smoketest, simple, and per-device compilation checks.
   * - ``iot test <device> [pytest-args...]``
      - Run per-device compilation tests on smoke-test boards and forward additional arguments to ``pytest``.
   * - ``iot install [--clean]``
      - Install or reinstall the IoTempower environment and dependencies.
   * - ``iot upgrade``
      - Update IoTempower from git, refresh scripts, and rebuild docs.
   * - ``iot wsl_setup [--print] [--restart|--no-restart]``
      - Configure WSL2 for OTA: mirrored networking in ``.wslconfig`` and inbound TCP 8266 firewall rules. Offers to restart WSL afterwards.
   * - ``iot add_serial_permissions``
      - Add current user to a system serial-access group (for flashing/monitoring devices).
   * - ``update_cache``
      - Recreate the compilation cache and prefetch/build PlatformIO dependencies.
   * - ``iot pio ...`` / ``iot platformio ...``
      - Run PlatformIO through IoTempower's managed Python environment.

Dongle and Advanced Utilities
-----------------------------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Command
     - Description
   * - ``dongle <command> [options]``
      - Manage adoption dongle actions, including ``daemon``, ``flash``, ``scan``, ``probe``, ``display``, ``adopt``, and ``quit``.
   * - ``dongle daemon [port]``
      - Start or restart the dongle daemon and track its active serial port for other dongle commands.
   * - ``dongle flash [port]``
      - Build and upload dongle firmware with PlatformIO on the detected/provided serial port.
   * - ``dongle_starter``
      - Keep restarting ``dongle daemon`` in a loop while a dongle remains available.
   * - ``find_dongle``
      - Scan serial devices and print the first detected dongle port.
   * - ``iot server [args]``
      - Start the IoTempower dongle server process relative to the active installation.


Top: `ToC <index-doc.rst>`_, Previous: `Supported Hardware <hardware.rst>`_,
Next: `Installation <installation.rst>`_
