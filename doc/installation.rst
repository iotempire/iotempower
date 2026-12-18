============
Installation
============

There are several ways to get the IoTempower configuration management software
up and running. **A native (classic) Linux installation is always preferred**
and offers the best experience, maintainability, and full device access.

   **Transition Notice:** Docker and Raspberry Pi image installations are 
   being deprecated—see notes below. Podman is now the recommended container
   option if containers are needed.


Linux, MacOS, Termux, and WSL2
------------------------------

For all systems, make sure you have **git** and **curl** installed.

* Arch-based system (like vanilla Arch or Manjaro)

  ``sudo pacman -S git curl``

* Debian-based system (like Ubuntu or Mint)

  ``sudo apt-get install git curl``

* Termux-based system (https://termux.dev) can be used on Android

  ``apt-get install git curl``

* MacOS install homebrew (https://brew.sh/) and then run

  ``brew install git curl``

* Windows with WSL2 (Windows 10 version 2004+ or Windows 11):

  In a Windows PowerShell (run as Administrator):

  .. code-block:: powershell

     wsl --install

  Restart as instructed. Then open Ubuntu from the Start menu and run:

  .. code-block:: bash

     sudo apt-get update
     sudo apt-get install git curl

After you have **git** and **curl**, install IoTempower in the terminal with the following:

.. code-block:: bash

   curl -L https://now.iotempower.us | bash -

Hit enter on all questions to use default settings and enable full features (recommended).

Convenience tools are optional, but we recommend them because Midnight Commander is a nicer file
manager in the command line interface and integrates nicely with IoTempower.
Micro is a nicer/easier editor than nano or vim as it supports Windows-like
keyboard shortcuts for select, copy, paste, save, and quit.

*Alternatively, you can install everything directly without the prompt questions by running:*

.. code-block:: bash

   curl -L https://now.iotempower.us | bash -s -- --default

After the installation is finished, open a new terminal, and just run ``iot`` from anywhere
(you can also run ``bash run`` in the iot directory if things go wrong,
but only for debugging purposes).

After successfully entering IoTempower (the prompt
should have changed and started now with IoT),
start configuring your first IoT node,
see `First IoT Node <first-node.rst>`_.


USB Flashing on Windows (WSL2)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

**Default for initial flashing:** compile in WSL and flash from Windows. In the
node directory in WSL run:

.. code-block:: bash

   iot x deploy windows

Then open ``%USERPROFILE%\Documents\iotempower-flash\<node>`` in Windows and run
``deploy_serial.bat`` (add ``--upload-port COM3`` if the port is not detected):

.. code-block:: bat

   deploy_serial.bat --upload-port COM3

This uses PlatformIO on Windows and is the tested default for initial flashing.
The exported folder also contains:

- ``flash.bat``: esptool upload of the prebuilt images. This is experimental and
  currently untested; it may replace ``deploy_serial.bat`` after testing (TODO).
- ``deploy.bat``: OTA upload over the network from Windows with ``espota.py``.
  This bypasses WSL networking and is the preferred network deploy workaround
  on Windows (TODO: full test).

The exported folder contains the node configuration, WiFi credentials, and
``key.txt``, so keep it private. See
`Deployment Process <deployment-process.rst#windows-serial-flashing-from-wsl>`_.

**Alternative (finicky): usbipd-win.**

.. warning::

   Attaching a USB serial device to WSL with usbipd-win is fragile in student
   setups. The attachment is lost on replug, reboot, or WSL restart; the bus ID
   changes between ports and reboots; ``bind`` needs an administrator
   PowerShell; Windows USB power saving, antivirus, or USB filtering can break
   it; and a stale device or permission error sometimes remains until you
   detach and attach again. Prefer ``deploy windows`` + ``deploy_serial.bat``
   above unless you need a live ``console_serial`` inside WSL.

WSL2 does not see USB devices directly. If you still want to use ``usbipd-win``,
install it on Windows and attach the board to WSL. Since usbipd-win 4.0 you do
not install any ``usbip`` client tools inside WSL; the Windows-side commands
are enough. Current WSL2 kernels already include the common USB serial drivers
(CP210x, CH340).

In a Windows PowerShell:

.. code-block:: powershell

   winget install --interactive --exact dorssel.usbipd-win
   usbipd list

In an administrator PowerShell, share the device once (the bus ID is from
``usbipd list``):

.. code-block:: powershell

   usbipd bind --busid <BUSID>

Attach it to WSL (no admin needed):

.. code-block:: powershell

   usbipd attach --wsl --busid <BUSID>

Inside WSL the board appears as ``/dev/ttyUSB0`` or ``/dev/ttyACM0``. If the
device node is not writable, add your user to ``dialout`` and log in again:
``sudo usermod -aG dialout $USER``.

If the board already appears without ``usbipd`` (for example on WSL1 or with an
external serial bridge), skip this step. On WSL2, usbipd-win is the fallback
for live serial access, not the default flashing path.

For a graphical device manager, install **WSL USB GUI** from
https://gitlab.com/alelec/wsl-usb-gui/-/releases and run
**File -> udev: allow all** so devices get the ``dialout`` group.
Do **not** use ``winget install nickbeth.wsl-usb-manager``; it is outdated.

Alternatively, you can flash via the network using the rfc2217 method with
a device like the GL.Inet Mango MT300 v2; see the section on using an
existing router below.


OTA on WSL2: reverse connection and firewall
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

OTA uses the ArduinoOTA protocol. The gateway sends a UDP invitation to the
node on port **8266** (the node listens on UDP 8266). After authentication the
node opens a **TCP connection back to the gateway** on port 8266 (the host
port; override with ``IOTEMPOWER_OTA_PORT``). That reverse connection is what
hangs after ``Authenticating...OK`` when a firewall or WSL networking blocks it.

.. warning::

   Mirrored networking is experimental on current student Windows 11 laptops.
   In course tests it left WSL without network access at all. Back up
   ``%UserProfile%\.wslconfig`` before enabling it and remember that removing
   the mirrored settings and restarting WSL restores the previous networking.
   USB serial flashing does not need mirrored networking. If mirrored mode
   breaks networking, use NAT port forwarding below, or export with
   ``deploy windows`` and run ``deploy.bat`` from Windows: the OTA upload then
   runs on the Windows side and does not depend on WSL networking.

WSL2's default NAT networking cannot receive this reverse connection: the node
sees the Windows host address, not the WSL NAT address. Mirrored networking
(Windows 11 22H2 or later, WSL 2.0.9 or later) can fix that where it works.
On WSL2, ``iot install`` offers to apply the steps below; you can also run
``iot wsl_setup`` later (``iot wsl_setup --print`` previews the changes). It
sets ``networkingMode=mirrored`` and ``firewall=true`` in
``%UserProfile%\.wslconfig`` and adds the firewall rules through an elevated
PowerShell (accept the UAC prompt). Use ``iot install --wsl-setup`` to run it
without a prompt. Both the installer and ``iot wsl_setup`` offer to restart WSL
afterwards; you can also run ``wsl --shutdown`` manually. Pass ``--restart``
to restart without a prompt or ``--no-restart`` to skip the offer.

Manual steps:

1. Edit ``%UserProfile%\.wslconfig``:

   .. code-block:: ini

      [wsl2]
      networkingMode=mirrored
      firewall=true

2. Shut WSL down and start it again: ``wsl --shutdown``. Check the mode with
   ``wslinfo --networking-mode`` (it prints ``mirrored``).

3. Set your WiFi network to **Private** in Windows
   (Settings -> Network & Internet -> Wi-Fi -> your network -> Private network
   profile).

4. Allow inbound TCP 8266 from your local network. In an administrator
   PowerShell, one Windows Firewall rule is usually enough:

   .. code-block:: powershell

      New-NetFirewallRule -DisplayName "IoTempower OTA" -Profile Private `
        -Direction Inbound -Protocol TCP -LocalPort 8266 `
        -RemoteAddress LocalSubnet -Action Allow

   GUI version: open ``wf.msc`` (Windows Defender Firewall with Advanced
   Security, as administrator), select **Inbound Rules** -> **New Rule...**,
   choose **Custom**, keep **All programs**, set **Protocol and Ports** to
   **TCP** and local port ``8266``, on **Scope** set Remote IP address to
   **These IP addresses** -> **Add...** -> **Predefined IP addresses** ->
   **Local subnet** (or enter your WiFi subnet, for example
   ``192.168.1.0/24``), choose **Allow the connection**, check only
   **Private**, and name it ``IoTempower OTA``. A plain **Port** rule works
   too; add the subnet scope later on the rule's **Scope** tab.

   WSL merges eligible 5-tuple host rules into its Hyper-V firewall by default
   (``AllowHostPolicyMerge=True``), so this rule also admits the traffic at the
   WSL layer. If traffic is still blocked (merge disabled, or another WSL rule),
   add the explicit Hyper-V rule (Microsoft exposes these rules through
   PowerShell/CSP, not the Windows Firewall GUI):

   .. code-block:: powershell

      New-NetFirewallHyperVRule -Name "IoTempowerOta" `
        -DisplayName "IoTempower OTA" -Direction Inbound -Profiles Private `
        -VMCreatorId '{40E0AC32-46A5-438A-A0B2-2B479E8F2E90}' `
        -Protocol TCP -LocalPorts 8266 -Action Allow

   To restrict the hypervisor rule to your WiFi subnet, add
   ``-RemoteAddresses 192.168.1.0/24`` with your subnet.

Turning off Windows Defender Firewall for the Private profile is not a full
shortcut: the WSL Hyper-V firewall is a separate layer and still blocks inbound
unless the Hyper-V rule above (or
``Set-NetFirewallHyperVVMSetting -Name '{40E0AC32-46A5-438A-A0B2-2B479E8F2E90}' -DefaultInboundAction Allow``)
is applied. Adding the single Windows Firewall rule is simpler and narrower.

The node must be on the same local network as the Windows host. If the router
has client isolation (AP isolation) enabled, the node cannot reach the host;
disable it for the student network.

NAT mode (default on Windows 10, or when mirrored networking is not enabled or
breaks networking): Windows can port-forward TCP with
``netsh interface portproxy``. Because the OTA host port is now fixed at 8266,
one rule is enough. Allow it in Windows Firewall as above, then forward it into
the current WSL address:

.. code-block:: powershell

   netsh interface portproxy add v4tov4 listenaddress=0.0.0.0 listenport=8266 `
     connectaddress=<WSL_IP> connectport=8266

Replace ``<WSL_IP>`` with the value from ``wsl hostname -I``. The WSL address
changes on restart, so the rule must be refreshed; mirrored networking avoids
this where it works. ``localhostForwarding`` only forwards Windows localhost,
not LAN clients, so it does not replace this rule.

A simpler workaround for network deploys from Windows without relying on WSL
networking: export once with ``deploy windows`` and run ``deploy.bat`` in the
exported folder. It runs ``espota.py`` on Windows, so the node connects back to
the Windows host directly.

If port 8266 is already in use on the gateway, set ``IOTEMPOWER_OTA_PORT`` to
another TCP port and use that port in the rules above. On a host with several
interfaces (for example a VPN), set ``IOTEMPOWER_OTA_HOST_IP`` to the LAN
address to bind the OTA listener there.


WSL2 User Setup
~~~~~~~~~~~~~~~

When you first install WSL2, you will be prompted to create a user account. 
This user should have sudo privileges and be able to access USB devices.

If you need to set or reset your WSL user password (for example, after a 
fresh installation or if you've forgotten it), open the WSL terminal and run:

.. code-block:: bash

   sudo passwd $USER

.. note::
   **For educational environments:** In classroom settings where convenience 
   is prioritized, some instructors use ``iotempire`` as a standard password. 
   
   **Security Warning:** Using a shared, well-known password like this is a 
   significant security tradeoff. Only use this approach in isolated, 
   controlled educational environments where security risks are acceptable 
   and understood by all participants.


Docker (Deprecated) / Podman (Recommended for Containers)
----------------------------------------------------------

.. warning::
   **Docker Desktop is deprecated as a recommended installation method.**

   Docker Desktop's license terms changed significantly in 2024, creating
   uncertainty about eligibility for educational and academic use. Many
   organizations and individuals may no longer be eligible for free use.
   For more information on the licensing controversy, see discussions in
   the community.

   Additionally, Docker on Windows via WSL2 often introduces technical issues,
   and hardware (serial/USB) support is severely limited.

If you need to use containers, **Podman is the recommended option** and works
on Linux, Windows, and MacOS:

.. code-block:: bash

   curl -L podman.iotempower.us | bash -

If you must use Docker (deprecated), in a Linux environment:

.. code-block:: bash

   curl -L docker.iotempower.us | bash -

Be aware that container environments do not have access to the serial ports
(and will never have in Windows),
therefore you will only be able to flash via the network via rfc2217.

.. note::
   **Network Conflict Warning:** Docker and Podman by default use the
   172.17.0.0/16 network range for containers, which may conflict with some
   university or corporate LANs (e.g., University of Tartu uses 172.17.x.x).

   If you experience network conflicts:

   **For Docker:** Create or edit ``/etc/docker/daemon.json`` and add:

   .. code-block:: json

      {
        "default-address-pools": [
          {
            "base": "10.10.0.0/16",
            "size": 24
          }
        ]
      }

   Then restart Docker: ``sudo systemctl restart docker``

   **For Podman:** Edit ``~/.config/containers/containers.conf`` (or
   ``/etc/containers/containers.conf`` for system-wide) and add:

   .. code-block:: toml

      [[network.default_subnet_pools]]
      base = "10.10.0.0/16"
      size = 24

   Then restart any existing containers.

The install script tries to install the container starter script as iot. If this did not
succeed take a look at examples/scripts/iot-docker or iot-podman and take them as
an executable template to enter your iot container environment with the correctly mounted
folder. If you use these scripts, you can use them exactly like the iot script in a
native installation.


Manual Installation
-------------------

If you do not trust the install via curl, execute the following (and verify after
cloning the content of bin/iot_install) to do a manual install:

.. code-block:: bash

   cd # go to home directory
   my_iot_folder=iot
   git clone https://github.com/iotempire/iotempower "$my_iot_folder"
   cd "$my_iot_folder"
   bash run


Node.js, nvm and Node-RED
-------------------------

``iot_install`` installs Node.js through nvm and pins the ``iotempower-node``
alias to a version in the supported range (Node.js 20 to 30). The alias is per
user account, so every IoTempower installation on that account shares one
Node.js version. Node-RED runs as a single gateway service, not per system, so
this is intentional.

Node-RED packages are installed under ``$IOTEMPOWER_LOCAL/nodejs``. Its user
directory (settings and flows) defaults to ``$IOTEMPOWER_LOCAL/node-red`` and
can be overridden with ``IOTEMPOWER_NODERED_DIR``. ``nodered_starter`` starts
Node-RED with ``--userDir`` so it uses that directory.

The installer migrates existing user files from ``$HOME/.node-red`` once, when
the new directory has no ``settings.js``: it copies the flows, credentials,
and settings file, and never moves or deletes the old directory.
``nodered_config`` creates ``settings.js`` from the installed Node-RED template
only when it is missing and appends the ``/nodered`` paths and admin login
once, so re-running ``iot_install --node-red`` does not overwrite local changes.

Existing ``$HOME/.node-red`` keeps working after ``iot upgrade``:
``nodered_starter`` uses the new directory only once it exists. Run
``iot_install --node-red`` to migrate the flows into ``$IOTEMPOWER_LOCAL/node-red``.


Installation on Raspberry Pi (Deprecated)
-----------------------------------------

.. warning::
   **Raspberry Pi images and installation are deprecated.**

   The preferred and best-supported method for IoTempower is a maintained,
   standard Linux PC or VM. Raspberry Pi images will no longer be actively
   maintained and are not recommended for new deployments.

   For gateway and infrastructure setups, consider using Manjaro (see below)
   or another mainstream Linux distribution on standard hardware.

If you still wish to use a Raspberry Pi, we recommend installing 
`Raspberry Pi OS Lite <https://www.raspberrypi.com/software/operating-systems/>`_ 
or `DietPi <https://dietpi.com/>`_ and then performing a standard Linux 
installation as described above.

For the legacy pre-prepared image method (deprecated), please follow the 
instructions in the following link:
`Installation on Raspberry Pi <installation-raspberry-pi.rst>`_


Manjaro gateway setup
---------------------

Instead of a Raspberry Pi, you can use a laptop as an access point for IoT. You can provide the
gateway internet access via phone (tethering)
or cable connected to the router.
We successfully used `Manjaro <https://manjaro.org/>`_ in the IoT class of
spring 2024 at the University of Tartu. It worked well due to its ease of installation
and provided a familiar base for the students with the KDE plasma desktop.
It turned out still performant on the used low-powered laptops.

A guide for Manjaro gateway setup can be found `here <manjaro-gateways-setup.rst>`_


Installation, using existing router
-----------------------------------

Of course, you don't have to activate the gateway function of IoTempower and just use it
locally on your desktop or one of your servers.

In class, we are often using the GL.Inet Mango MT300 v2. We will add some
more information about this system architecture here soon.

Top: `ToC <index-doc.rst>`_, Previous: `Tool Support <tool-support.rst>`_,
Next: `First IoT Node <first-node.rst>`_.
