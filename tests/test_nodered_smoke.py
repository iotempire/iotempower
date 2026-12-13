import shutil
import socket
import subprocess
import time

import pytest

NODE_RED = shutil.which("node-red")

pytestmark = pytest.mark.skipif(NODE_RED is None, reason="node-red is not installed")


def _free_port() -> int:
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def _port_open(port: int) -> bool:
    with socket.socket() as sock:
        sock.settimeout(0.5)
        return sock.connect_ex(("127.0.0.1", port)) == 0


def test_node_red_starts_with_userdir(tmp_path) -> None:
    userdir = tmp_path / "node-red"
    userdir.mkdir()
    port = _free_port()
    (userdir / "settings.js").write_text(
        f"module.exports = {{ uiPort: {port}, uiHost: '127.0.0.1' }};\n"
    )

    process = subprocess.Popen(
        [NODE_RED, "--userDir", str(userdir)],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    try:
        deadline = time.monotonic() + 45
        while time.monotonic() < deadline:
            if _port_open(port):
                return
            if process.poll() is not None:
                pytest.fail(f"node-red exited with {process.returncode}")
            time.sleep(0.5)
        pytest.fail("node-red did not start listening within 45s")
    finally:
        process.terminate()
        try:
            process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            process.kill()
