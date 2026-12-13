"""Menu actions shared by the Textual menu and the headless test runner.

The headless runner (``headless.py``) prints what an action would run without
starting a TUI; the Textual menu uses the same definitions through
``screens/action_screen.py``. Keep one home for the command and stdin logic.
"""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Callable

BIN = Path(__file__).resolve().parents[2] / "bin"


def _bash(name: str, *args) -> list[str]:
    return ["bash", str(BIN / name), *map(str, args)]


def _lines(*values) -> str:
    return "\n".join(str(v) for v in values) + "\n"


def _deploy(opts) -> tuple[list[str], str | None]:
    return _bash("deploy"), None


def _compile(opts) -> tuple[list[str], str | None]:
    return _bash("compile"), None


def _adopt(opts) -> tuple[list[str], str | None]:
    if opts.get("node"):
        return _bash("adopt", opts["node"]), None
    if opts.get("port"):
        return _bash("adopt", "serial", opts["port"]), None
    return _bash("dongle", "scan"), None


def _new_node(opts) -> tuple[list[str], str | None]:
    return _bash("create_node_template"), None


def _new_system(opts) -> tuple[list[str], str | None]:
    return _bash("create_system_template"), None


def _pre_flash(opts) -> tuple[list[str], str | None]:
    return _bash("pre_flash_wemos"), None


def _initialize(opts) -> tuple[list[str], str | None]:
    return _bash("initialize", "serial"), None


def _upgrade(opts) -> tuple[list[str], str | None]:
    return _bash("iot_upgrade"), None


def _wifi_lines(opts, router_check: bool) -> list[str]:
    ssid = opts.get("ssid", "")
    password = opts.get("password", "")
    gateway = opts.get("gateway") or "192.168.14.1"
    mqtt = opts.get("mqtt") or gateway
    values: list[str] = []
    if router_check:
        values.append("yes")  # check_router_ip: the detected router IP is correct
    values += [ssid, password, password, "yes", gateway, mqtt]
    return values


def _wifi_systemconf(opts) -> tuple[list[str], str | None]:
    return _bash("wifi_setup_systemconf"), _lines(*_wifi_lines(opts, False))


def _wifi_openwrt(opts) -> tuple[list[str], str | None]:
    return _bash("wifi_setup_openwrt"), _lines(*_wifi_lines(opts, True))


def _wifi_update(opts) -> tuple[list[str], str | None]:
    return _bash("wifi_update_openwrt"), _lines(*_wifi_lines(opts, True))


def _wifi_gateway(opts) -> tuple[list[str], str | None]:
    # Same as the classic menu: edit the WiFi config of the Raspberry Pi image.
    return ["sudo", "/usr/bin/mcedit", "/boot/wifi.txt"], None


def _mqtt_publish(opts) -> tuple[list[str], str | None]:
    topic = opts.get("topic") or "test"
    message = opts.get("message") or "hello"
    return _bash("mqtt_publish", topic, message), None


def _shutdown(opts) -> tuple[list[str], str | None]:
    return ["sudo", "/usr/bin/poweroff"], None


@dataclass(frozen=True)
class Action:
    key: str
    description: str
    inputs: tuple[str, ...]
    build: Callable[[dict], tuple[list[str], str | None]]
    destructive: bool = False
    interactive: bool = False


ACTIONS: dict[str, Action] = {
    "deploy": Action("deploy", "Deploy from the current path", (), _deploy),
    "compile": Action("compile", "Compile without uploading", (), _compile),
    "adopt": Action("adopt", "Adopt a node (scan, or --node / --port)", ("node", "port"), _adopt),
    "new-node": Action("new-node", "Create a new node folder", (), _new_node),
    "new-system": Action("new-system", "Create a new system folder", (), _new_system),
    "pre-flash": Action("pre-flash", "Pre-flash a Wemos D1 Mini", (), _pre_flash),
    "initialize": Action("initialize", "Initialize a locally connected node over serial", (), _initialize),
    "upgrade": Action("upgrade", "Upgrade IoTempower", (), _upgrade),
    "wifi-systemconf": Action(
        "wifi-systemconf", "Write WiFi credentials to system.conf",
        ("ssid", "password", "gateway", "mqtt"), _wifi_systemconf,
    ),
    "wifi-openwrt": Action(
        "wifi-openwrt", "Set up WiFi on an OpenWRT router",
        ("ssid", "password", "gateway", "mqtt"), _wifi_openwrt,
    ),
    "wifi-update": Action(
        "wifi-update", "Update WiFi credentials on an OpenWRT router",
        ("ssid", "password", "gateway", "mqtt"), _wifi_update,
    ),
    "wifi-gateway": Action(
        "wifi-gateway", "Edit /boot/wifi.txt (Raspberry Pi image WiFi config)",
        (), _wifi_gateway, interactive=True,
    ),
    "mqtt-publish": Action("mqtt-publish", "Publish an MQTT message", ("topic", "message"), _mqtt_publish),
    "shutdown": Action("shutdown", "Shut down and power off the gateway", (), _shutdown, destructive=True),
}
