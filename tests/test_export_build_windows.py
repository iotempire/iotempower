import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "bin" / "export_build_windows"


def _make_src(tmp_path: Path, firmware: bytes, with_bootloader: bool = True) -> Path:
    src = tmp_path / "build"
    (src / "src").mkdir(parents=True)
    (src / "lib").mkdir()
    board_build = src / ".pio" / "build" / "board1"
    board_build.mkdir(parents=True)
    (src / "src" / "generated.h").write_text("// generated\n")

    real = tmp_path / "real"
    real.mkdir()
    real_driver = real / "driver.h"
    real_driver.write_text("// driver\n")
    real_ini = real / "platformio.ini"
    real_ini.write_text("[platformio]\nextra_configs = platformio-libs.ini\n")
    (src / "src" / "driver.h").symlink_to(real_driver)
    (src / "platformio.ini").symlink_to(real_ini)
    (board_build / "firmware.bin").write_bytes(firmware)
    if with_bootloader:
        (board_build / "bootloader.bin").write_bytes(b"bootloader")
        (board_build / "partitions.bin").write_bytes(b"partitions")
    (tmp_path / "key.txt").write_text("k" * 64 + "\n")
    return src


def _run_export(
    src: Path, dest_root: Path, tmp_path: Path, extra_env: dict | None = None
) -> subprocess.CompletedProcess:
    empty_core = tmp_path / "pio-core"
    intelhex = empty_core / "packages" / "tool-esptoolpy" / "_contrib" / "intelhex"
    intelhex.mkdir(parents=True, exist_ok=True)
    (intelhex / "__init__.py").write_text("# intelhex\n")
    (intelhex / "compat.py").write_text("# compat\n")
    env = os.environ.copy()
    env["IOTEMPOWER_WINDOWS_FLASH_DIR"] = str(dest_root)
    env["PLATFORMIO_CORE_DIR"] = str(empty_core)
    env["IOTEMPOWER_EXPORT_NODE_IP"] = "192.0.2.10"
    if extra_env:
        env.update(extra_env)
    return subprocess.run(
        ["bash", str(SCRIPT), str(src), "node1", "board1"],
        env=env,
        capture_output=True,
        text=True,
    )


def test_export_resolves_symlinks_and_writes_scripts(tmp_path: Path) -> None:
    # Image header: magic 0xE9 and chip id 9 (ESP32-S3) at offset 12.
    firmware = bytes([0xE9]) + b"\x00" * 11 + bytes([9]) + b"\x00\x00\x00"
    src = _make_src(tmp_path, firmware, with_bootloader=True)
    dest_root = tmp_path / "win"

    result = _run_export(src, dest_root, tmp_path)
    assert result.returncode == 0, result.stderr

    dest = dest_root / "node1"
    driver = dest / "src" / "driver.h"
    assert driver.is_file() and not driver.is_symlink()
    assert driver.read_text() == "// driver\n"
    ini = dest / "platformio.ini"
    assert ini.is_file() and not ini.is_symlink()
    assert "platformio-libs.ini" in ini.read_text()
    assert not (dest / ".pio").exists()
    assert (dest / "firmware.bin").read_bytes() == firmware
    assert (dest / "bootloader.bin").read_bytes() == b"bootloader"
    assert (dest / "partitions.bin").read_bytes() == b"partitions"
    assert (dest / "key.txt").read_bytes() == (b"k" * 64 + b"\r\n")
    assert (dest / ".esptool-deps" / "intelhex" / "__init__.py").is_file()

    bat_bytes = (dest / "flash.bat").read_bytes()
    assert b"\r\n" in bat_bytes
    bat = bat_bytes.decode()
    assert "esptool" in bat
    assert "--chip esp32s3" in bat
    assert "write_flash" in bat
    assert "0x0 bootloader.bin" in bat
    assert "0x8000 partitions.bin" in bat
    assert "0x10000 firmware.bin" in bat
    assert ".esptool-deps" in bat
    assert "intelhex~=2.3.0" in bat
    assert "pio run" not in bat

    serial = (dest / "deploy_serial.bat").read_text()
    assert "%PIO%" in serial
    assert "run -e board1 -t upload" in serial

    ota = (dest / "deploy.bat").read_text()
    assert "espota.py" in ota
    assert "--host_port=8266" in ota
    assert 'set "IP=192.0.2.10"' in ota
    assert '"%KEY%"' in ota
    assert "--file=\"firmware.bin\"" in ota

    readme = (dest / "README.txt").read_text()
    assert "esptool" in readme
    assert "node1" in readme
    assert "0x10000 firmware.bin" in readme
    assert "deploy.bat" in readme
    assert "192.0.2.10" in readme


def test_export_esp8266_flashes_single_image(tmp_path: Path) -> None:
    src = _make_src(tmp_path, b"\xE9" + b"\x00" * 15, with_bootloader=False)
    dest_root = tmp_path / "win"

    result = _run_export(src, dest_root, tmp_path)
    assert result.returncode == 0, result.stderr

    dest = dest_root / "node1"
    bat = (dest / "flash.bat").read_text()
    assert "--chip esp8266" in bat
    assert "0x0 firmware.bin" in bat


def test_export_resolves_ip_from_get_ip(tmp_path: Path) -> None:
    src = _make_src(tmp_path, b"\xE9" + b"\x00" * 15, with_bootloader=False)
    (tmp_path / "node.conf").write_text("topic=\"node1\"\n")
    fake_bin = tmp_path / "fake-bin"
    fake_bin.mkdir()
    get_ip = fake_bin / "get_ip"
    get_ip.write_text("#!/usr/bin/env bash\necho 198.51.100.5\n")
    get_ip.chmod(0o755)
    dest_root = tmp_path / "win"

    env = {
        "PATH": str(fake_bin) + os.pathsep + os.environ.get("PATH", ""),
        "IOTEMPOWER_EXPORT_NODE_IP": "",
    }
    result = _run_export(src, dest_root, tmp_path, env)
    assert result.returncode == 0, result.stderr

    ota = (dest_root / "node1" / "deploy.bat").read_text()
    assert 'set "IP=198.51.100.5"' in ota
