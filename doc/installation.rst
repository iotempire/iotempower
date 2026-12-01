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


USB Flashing in WSL2 with usbipd-win
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

..
  [the follwoing is obsolete]

  To access USB devices (like ESP32/ESP8266) from WSL2 for direct flashing, 
  install ``usbipd-win`` on the Windows host using ``winget``. ``winget`` is 
  pre-installed on Windows 11 and Windows 10 version 2004 and later. 
  If unavailable, update "App Installer" from the Microsoft Store.
  
  In a Windows command prompt or PowerShell (**not** WSL):
  
  .. code-block:: powershell
  
     winget install --interactive --exact dorssel.usbipd-win
  
  After installation, plug in your device and run:
  
  .. code-block:: powershell
  
     usbipd list
     usbipd attach --busid <BUSID_FROM_LIST>


For USB device management with a graphical interface, install 
**WSL USB GUI** by downloading the latest MSI installer from the GitLab releases:

https://gitlab.com/alelec/wsl-usb-gui/-/releases

.. note::
   Do **not** use ``winget install nickbeth.wsl-usb-manager`` as this installs 
   a completely outdated version.

After installing WSL USB GUI:

1. Launch the application from the Start menu.
2. Go to **File → udev: allow all** to ensure USB devices are created with the 
   correct system group (``dialout`` on Debian/Ubuntu) for proper device access 
   with IoTempower.
3. You can now graphically attach and detach connected MCU devices (like 
   ESP32/ESP8266) as needed.

Your device will now appear normally under ``/dev/ttyUSB0`` or similar in WSL2.
Use IoTempower as normal from your WSL2 Linux shell.

Alternatively, you can flash via the network using the rfc2217 method with 
a device like the GL.Inet Mango MT300 v2—see the section on using an 
existing router below.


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


Node.js, nvm and Node-RED (known issue – TODO)
---------------------------------------------

**TODO:** review and clean up the Node.js/nvm/Node-RED installation path.

Current state:

- ``iot_install`` installs Node.js through nvm and pins a *user-wide* alias
  (``iotempower-node``). Every IoTempower system on that account therefore
  shares one Node.js version, even when a system needs an older or newer one.
- Node-RED is installed into ``$IOTEMPOWER_LOCAL/nodejs`` while its settings and
  flows live in ``$HOME/.node-red``. That directory is shared by all systems, so
  different workshops or systems cannot keep independent flows or settings.
- The installer used ``npm install --unsafe-perm node-red``, which fails on
  current npm versions. The flag has been removed locally, but the installer
  path needs a proper fix and a regression test.
- ``iot_install --node-red`` copies ``settings.js`` over the existing file and
  appends ``httpAdminRoot``/``adminAuth``. Running it twice, or on a machine
  with a customized settings file, silently loses local changes.

Desired outcome: per-system Node-RED user directories and flows (for example a
system-local ``.node-red`` or ``$IOTEMPOWER_LOCAL/node-red``), an explicit and
tested Node.js version policy (per system where possible), a non-destructive
settings merge, and a smoke test that starts Node-RED with the installed
version. Until then, treat ``~/.node-red`` as demo-PC state, back it up before
running ``iot_install --node-red``, and install missing flow modules manually.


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
