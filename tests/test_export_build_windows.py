import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "bin" / "export_build_windows"


def test_export_resolves_symlinks_and_writes_flash_bat(tmp_path: Path) -> None:
    src = tmp_path / "build"
    (src / "src").mkdir(parents=True)
    (src / "lib").mkdir()
    (src / ".pio" / "build" / "board1").mkdir(parents=True)
    (src / "src" / "generated.h").write_text("// generated\n")

    real = tmp_path / "real"
    real.mkdir()
    real_driver = real / "driver.h"
    real_driver.write_text("// driver\n")
    real_ini = real / "platformio.ini"
    real_ini.write_text("[platformio]\nextra_configs = platformio-libs.ini\n")
    (src / "src" / "driver.h").symlink_to(real_driver)
    (src / "platformio.ini").symlink_to(real_ini)
    (src / ".pio" / "build" / "board1" / "firmware.bin").write_bytes(b"firmware")

    dest_root = tmp_path / "win"
    env = os.environ.copy()
    env["IOTEMPOWER_WINDOWS_FLASH_DIR"] = str(dest_root)
    result = subprocess.run(
        ["bash", str(SCRIPT), str(src), "node1", "board1"],
        env=env,
        capture_output=True,
        text=True,
    )
    assert result.returncode == 0, result.stderr

    dest = dest_root / "node1"
    driver = dest / "src" / "driver.h"
    assert driver.is_file() and not driver.is_symlink()
    assert driver.read_text() == "// driver\n"
    ini = dest / "platformio.ini"
    assert ini.is_file() and not ini.is_symlink()
    assert "platformio-libs.ini" in ini.read_text()
    assert not (dest / ".pio").exists()
    assert (dest / "firmware.bin").read_bytes() == b"firmware"

    bat_bytes = (dest / "flash.bat").read_bytes()
    assert b"\r\n" in bat_bytes
    bat = bat_bytes.decode()
    assert "run -e board1 -t upload" in bat
    assert "%PIO%" in bat
    assert "%USERPROFILE%" in bat

    readme = (dest / "README.txt").read_text()
    assert "pio run -e board1 -t upload" in readme
    assert "node1" in readme
