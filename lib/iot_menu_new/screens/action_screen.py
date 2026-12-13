import asyncio
import os
import shlex
from pathlib import Path

from textual import on
from textual.app import ComposeResult
from textual.screen import Screen
from textual.widgets import Button, Header, Input, Label, RichLog

from actions import ACTIONS


class ActionScreen(Screen):
    """Run one entry from ``actions.ACTIONS`` and show its output.

    Reused by the menu entries that do not have a dedicated form screen
    (shutdown, WiFi update, WiFi gateway).
    """

    def __init__(self, key: str, current_path=None, **kwargs):
        super().__init__(**kwargs)
        self.key = key
        self.current_path = Path(current_path or Path.cwd())
        self.action = ACTIONS[key]

    def compose(self) -> ComposeResult:
        yield Header()
        yield Label(self.action.description, id="action_description")
        for name in self.action.inputs:
            yield Input(placeholder=name, id=f"input_{name}", password=(name == "password"))
        yield RichLog(id="action_log", markup=False, wrap=True)
        yield Button("Run", id="action_run")
        yield Button("Back", id="pop")

    @on(Button.Pressed, "#action_run")
    def run_action(self) -> None:
        opts = {
            name: self.query_one(f"#input_{name}", Input).value
            for name in self.action.inputs
        }
        command, stdin = self.action.build(opts)
        log = self.query_one("#action_log", RichLog)
        log.write("$ " + shlex.join(command))
        if self.action.interactive:
            # Editors and shells need the real terminal; suspend the TUI.
            with self.app.suspend():
                result = os.system(shlex.join(command))
            log.write(f"exit {result}")
            return
        self.run_worker(self._execute(command, stdin, log))

    async def _execute(self, command: list[str], stdin: str | None, log: RichLog) -> None:
        try:
            process = await asyncio.create_subprocess_exec(
                *command,
                cwd=self.current_path,
                stdin=asyncio.subprocess.PIPE if stdin else None,
                stdout=asyncio.subprocess.PIPE,
                stderr=asyncio.subprocess.STDOUT,
            )
            output, _ = await process.communicate(stdin.encode() if stdin else None)
            log.write(output.decode(errors="replace"))
            log.write(f"exit {process.returncode}")
        except Exception as error:  # noqa: BLE001 - surface any error in the log
            log.write(f"error: {error}")
