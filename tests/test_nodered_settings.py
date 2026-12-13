import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "bin" / "nodered_config"
TEMPLATE = "module.exports = {};\n"


def run(userdir: Path, template: Path) -> subprocess.CompletedProcess:
    return subprocess.run(
        ["bash", str(SCRIPT), str(userdir), str(template)],
        capture_output=True,
        text=True,
    )


def test_creates_settings_from_template(tmp_path: Path) -> None:
    template = tmp_path / "settings.js"
    template.write_text(TEMPLATE)
    userdir = tmp_path / "user"

    result = run(userdir, template)

    assert result.returncode == 0
    settings = (userdir / "settings.js").read_text()
    assert settings.startswith(TEMPLATE)
    assert "httpAdminRoot = '/nodered'" in settings


def test_keeps_existing_settings(tmp_path: Path) -> None:
    template = tmp_path / "settings.js"
    template.write_text(TEMPLATE)
    userdir = tmp_path / "user"
    userdir.mkdir()
    custom = "// my custom settings\nmodule.exports = { flowFile: 'mine.json' };\n"
    (userdir / "settings.js").write_text(custom)

    result = run(userdir, template)

    assert result.returncode == 0
    settings = (userdir / "settings.js").read_text()
    assert settings.startswith(custom)
    assert "httpAdminRoot = '/nodered'" in settings


def test_is_idempotent(tmp_path: Path) -> None:
    template = tmp_path / "settings.js"
    template.write_text(TEMPLATE)
    userdir = tmp_path / "user"

    run(userdir, template)
    first = (userdir / "settings.js").read_text()
    run(userdir, template)
    second = (userdir / "settings.js").read_text()

    assert first == second
    assert second.count("httpAdminRoot = '/nodered'") == 1


def test_fails_without_settings_or_template(tmp_path: Path) -> None:
    userdir = tmp_path / "user"

    result = run(userdir, tmp_path / "missing.js")

    assert result.returncode != 0
    assert not (userdir / "settings.js").exists()
