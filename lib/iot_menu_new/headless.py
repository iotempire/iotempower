#!/usr/bin/env python3
"""Headless runner for IoTempower menu actions.

Run an action and print what it would do (default) or execute it with
``--run``, without starting the Textual TUI. Passwords are hidden in output.

Examples:
  headless.py --list
  headless.py deploy --path ~/iot-systems/demo
  headless.py wifi-update --path ~/iot-systems/demo --ssid lab --password secret
  headless.py shutdown                 # dry run
  headless.py shutdown --run --force   # actually power off
"""
from __future__ import annotations

import argparse
import shlex
import subprocess
import sys
from pathlib import Path

from actions import ACTIONS

OPTION_FIELDS = ("ssid", "password", "gateway", "mqtt", "node", "port", "topic", "message")


def _mask(value: str, password: str) -> str:
    if password and value == password:
        return "<hidden>"
    return value


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="iot menu --test",
        description="Run a menu action without a TUI (dry run by default).",
    )
    parser.add_argument("feature", nargs="?", help="action key (see --list)")
    parser.add_argument("--list", action="store_true", help="list the actions and exit")
    parser.add_argument("--path", default=".", help="working directory (default: cwd)")
    parser.add_argument("--ssid")
    parser.add_argument("--password")
    parser.add_argument("--gateway")
    parser.add_argument("--mqtt")
    parser.add_argument("--node")
    parser.add_argument("--port")
    parser.add_argument("--topic")
    parser.add_argument("--message")
    parser.add_argument("--run", action="store_true", help="execute (default: dry run)")
    parser.add_argument("--force", action="store_true", help="allow destructive actions with --run")
    parser.add_argument("--timeout", type=float, default=120.0, help="execution timeout in seconds")
    args = parser.parse_args(argv)

    if args.list or not args.feature:
        print("Menu actions:")
        for key in sorted(ACTIONS):
            action = ACTIONS[key]
            suffix = " (destructive)" if action.destructive else ""
            print(f"  {key:16} {action.description}{suffix}")
        return 0

    action = ACTIONS.get(args.feature)
    if action is None:
        print(f"Unknown action '{args.feature}'. Use --list.", file=sys.stderr)
        return 2

    opts = {name: getattr(args, name) for name in OPTION_FIELDS}
    command, stdin = action.build(opts)
    path = Path(args.path).expanduser()

    print(f"action:      {action.key}")
    print(f"description: {action.description}")
    print(f"path:        {path}")
    print(f"command:     {shlex.join(command)}")
    if stdin:
        shown = " | ".join(_mask(line, args.password or "") for line in stdin.splitlines())
        print(f"stdin:       {shown}")
    if action.destructive:
        print("destructive: yes")

    if not args.run:
        print("mode:        dry run (add --run to execute)")
        return 0

    if action.destructive and not args.force:
        print("refusing destructive action without --force", file=sys.stderr)
        return 2

    print("mode:        run")
    try:
        result = subprocess.run(
            command,
            cwd=path,
            input=stdin,
            capture_output=True,
            text=True,
            timeout=args.timeout,
        )
    except Exception as error:  # noqa: BLE001 - report any failure to the caller
        print(f"error: {error}", file=sys.stderr)
        return 1

    if result.stdout:
        print(result.stdout, end="")
    if result.stderr:
        print(result.stderr, end="", file=sys.stderr)
    print(f"exit:        {result.returncode}")
    return result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
