import os
import subprocess
from pathlib import Path


def test_deploy_lock_warning(tmp_path):
    """A locked deploy must print a warning instead of failing silently."""
    repo = Path(__file__).resolve().parents[1]
    node = tmp_path / "node"
    fake_bin = tmp_path / "bin"
    node.mkdir()
    fake_bin.mkdir()
    (node / "node.conf").write_text('board="esp32minikit"\n')

    flock = fake_bin / "flock"
    flock.write_text("#!/usr/bin/env bash\nexit 50\n")
    flock.chmod(0o755)

    deploy_single = fake_bin / "deploy_single"
    deploy_single.write_text("#!/usr/bin/env bash\nexit 0\n")
    deploy_single.chmod(0o755)

    env = os.environ.copy()
    env["PATH"] = f"{fake_bin}:{env['PATH']}"
    env["IOTEMPOWER_ACTIVE"] = "yes"
    env["TMPDIR"] = str(tmp_path)

    result = subprocess.run(
        ["bash", str(repo / "bin" / "deploy")],
        cwd=node,
        env=env,
        capture_output=True,
        text=True,
    )

    assert result.returncode == 1
    assert "Only one deploy process can be run at the same time" in result.stdout
