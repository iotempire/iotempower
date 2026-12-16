import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "lib" / "iot_installs" / "wsl_setup.ps1"
PWSH = shutil.which("pwsh")

pytestmark = pytest.mark.skipif(PWSH is None, reason="pwsh is not installed")


def run_ps1(config: Path, *extra: str) -> subprocess.CompletedProcess:
    return subprocess.run(
        [PWSH, "-NoProfile", "-File", str(SCRIPT), "-ConfigPath", str(config), *extra],
        capture_output=True,
        text=True,
    )


def test_creates_wslconfig_when_missing(tmp_path: Path) -> None:
    config = tmp_path / ".wslconfig"
    result = run_ps1(config, "-NoFirewall")
    assert result.returncode == 0, result.stderr
    text = config.read_text()
    assert "[wsl2]" in text
    assert "networkingMode=mirrored" in text
    assert "firewall=true" in text


def test_updates_existing_values_and_keeps_other_settings(tmp_path: Path) -> None:
    config = tmp_path / ".wslconfig"
    config.write_text(
        "[wsl2]\n"
        "networkingMode=nat\n"
        "memory=8GB\n"
        "\n"
        "[experimental]\n"
        "autoMemoryReclaim=gradual\n"
    )
    result = run_ps1(config, "-NoFirewall")
    assert result.returncode == 0, result.stderr
    text = config.read_text()
    assert "networkingMode=mirrored" in text
    assert "memory=8GB" in text
    assert "firewall=true" in text
    assert "[experimental]" in text
    assert "autoMemoryReclaim=gradual" in text
    assert "networkingMode=nat" not in text
    assert (tmp_path / ".wslconfig.iotempower.bak").exists()


def test_config_update_is_idempotent(tmp_path: Path) -> None:
    config = tmp_path / ".wslconfig"
    run_ps1(config, "-NoFirewall")
    first = config.read_text()
    run_ps1(config, "-NoFirewall")
    second = config.read_text()
    assert first == second
    assert second.count("networkingMode=mirrored") == 1
    assert second.count("firewall=true") == 1


def test_dry_run_does_not_write_and_prints_firewall_commands(tmp_path: Path) -> None:
    config = tmp_path / ".wslconfig"
    result = run_ps1(config, "-DryRun")
    assert result.returncode == 0, result.stderr
    assert not config.exists()
    out = result.stdout
    assert "[dry-run]" in out
    assert "New-NetFirewallRule" in out
    assert "LocalPort 8266" in out
    assert "New-NetFirewallHyperVRule" in out
