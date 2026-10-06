#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""A small relay for an already-running Devin CLI console.

This module deliberately reuses the tested Win32 console primitives from
``devin_terminal_watch.py``.  It never starts Devin, opens the desktop ACP
agent, or touches Devin's sessions database; it only reads the selected
console and injects one user message when that console is idle.

Examples::

    python devin_relay.py send --text "read the next relay file"
    python devin_relay.py wait --sentinel "(handover to codex now)" --timeout 3600

The send command stores the pre-send sentinel counts in a small UTF-8 state
file next to this script.  ``wait`` requires the count to increase and then
requires the terminal to become idle, which prevents a stale sentinel in the
scrollback buffer from completing a later round.
"""

from __future__ import annotations

# Reuse the tested Win32 primitives from the shared watchdog directory.
import sys as _sys
_sys.path.insert(0, r"C:\Users\Cisco He\Desktop\Git\Patch\anyrouter-squeeze\DevinWatchdog")

import argparse
import json
import os
from pathlib import Path
import sys
import time
from typing import Iterable

from devin_terminal_watch import (
    discover_targets,
    find_cli_devin_pids,
    is_working,
    read_console,
    send_message,
    setup_encoding,
)


DEFAULT_SENTINEL = "(handover to codex now)"
DEFAULT_LINES = 80
DEFAULT_POLL = 2.0
STATE_FILE = Path(__file__).with_name("devin_relay_state.json")


def _screen(pid: int, lines: int = DEFAULT_LINES) -> list[str] | None:
    return read_console(pid, lines)


def _text(screen: Iterable[str] | None) -> str:
    return "\n".join(screen or [])


def _count(screen: Iterable[str] | None, sentinel: str) -> int:
    return _text(screen).count(sentinel)


def _tail(screen: Iterable[str] | None, lines: int = 40) -> str:
    return "\n".join((list(screen or []))[-lines:])


def _single_line(value: str, label: str) -> str:
    # A final editor newline is harmless for --text-file, but any remaining
    # newline would be interpreted by the TUI as an early submit.
    value = value.rstrip("\r\n")
    if "\r" in value or "\n" in value:
        raise ValueError(f"{label} must contain exactly one line")
    if not value:
        raise ValueError(f"{label} must not be empty")
    return value


def _load_state() -> dict:
    try:
        return json.loads(STATE_FILE.read_text(encoding="utf-8"))
    except FileNotFoundError:
        return {}
    except (OSError, ValueError) as exc:
        raise RuntimeError(f"cannot read relay state {STATE_FILE}: {exc}") from exc


def _save_state(state: dict) -> None:
    STATE_FILE.write_text(
        json.dumps(state, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )


def _targets(explicit: list[int] | None) -> list[int]:
    # discover_targets delegates to find_cli_devin_pids and therefore excludes
    # the Desktop executable and command lines containing `acp`.
    return list(dict.fromkeys(discover_targets(explicit)))


def cmd_send(args: argparse.Namespace) -> int:
    if args.text is not None and args.text_file is not None:
        print("choose only --text or --text-file", file=sys.stderr)
        return 2
    try:
        if args.text_file is not None:
            body = Path(args.text_file).read_text(encoding="utf-8")
            body = _single_line(body, "--text-file")
        elif args.text is not None:
            body = _single_line(args.text, "--text")
        else:
            raise ValueError("one of --text or --text-file is required")
    except (OSError, UnicodeError, ValueError) as exc:
        print(f"send refused: {exc}", file=sys.stderr)
        return 2

    pids = _targets(args.pid)
    if not pids:
        print("no Devin CLI console found", file=sys.stderr)
        return 1

    # Never inject into a live response.  If several consoles exist, select
    # the first readable idle CLI target and save all pre-send counts so wait
    # can detect a genuine increase on that exact console.
    idle: list[tuple[int, list[str]]] = []
    counts: dict[str, int] = {}
    for pid in pids:
        screen = _screen(pid, args.lines)
        if screen is None:
            continue
        counts[str(pid)] = _count(screen, args.sentinel)
        if not is_working(_text(screen)):
            idle.append((pid, screen))
    if not idle:
        print("all discovered Devin CLI consoles are working or unreadable", file=sys.stderr)
        return 3

    pid, before = idle[0]
    ok, msg = send_message(pid, body, enter_delay=args.enter_delay)
    if not ok:
        print(f"send failed for pid {pid}: {msg}", file=sys.stderr)
        return 1
    _save_state(
        {
            "pid": pid,
            "sentinel": args.sentinel,
            "counts": counts,
            "sent_at": time.time(),
            "body_sha256": __import__("hashlib").sha256(body.encode("utf-8")).hexdigest(),
        }
    )
    print(f"sent to pid {pid}: {msg}")
    print(f"sentinel baseline={counts.get(str(pid), 0)}")
    return 0


def cmd_wait(args: argparse.Namespace) -> int:
    try:
        state = _load_state()
    except RuntimeError as exc:
        print(str(exc), file=sys.stderr)
        return 2
    if not state:
        print("no send state; run send first", file=sys.stderr)
        return 2
    if state.get("sentinel") != args.sentinel:
        print("sentinel differs from the preceding send; resend with the same sentinel", file=sys.stderr)
        return 2

    explicit = args.pid if args.pid else None
    baseline = state.get("counts", {})
    deadline = time.monotonic() + max(args.timeout, 0.0)
    last_screen: list[str] | None = None
    last_pid: int | None = None
    while time.monotonic() <= deadline:
        pids = _targets(explicit)
        for pid in pids:
            screen = _screen(pid, args.lines)
            if screen is None:
                continue
            last_pid, last_screen = pid, screen
            # A newly discovered PID has no trustworthy pre-send baseline;
            # require a resend rather than accepting stale scrollback.
            if str(pid) not in baseline:
                continue
            count = _count(screen, args.sentinel)
            if count <= int(baseline[str(pid)]):
                continue
            if is_working(_text(screen)):
                continue
            print(f"sentinel increased on idle pid {pid}; completion confirmed")
            print(_tail(screen))
            return 0
        remaining = max(0.0, deadline - time.monotonic())
        if remaining <= 0:
            break
        time.sleep(min(max(args.poll, 0.2), remaining))

    print(f"timeout waiting for sentinel increase and idle state (last_pid={last_pid})", file=sys.stderr)
    print(_tail(last_screen))
    return 2


def main() -> int:
    setup_encoding()
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)

    send = sub.add_parser("send", help="send one single-line message to an idle Devin CLI")
    group = send.add_mutually_exclusive_group(required=True)
    group.add_argument("--text")
    group.add_argument("--text-file")
    send.add_argument("--sentinel", default=DEFAULT_SENTINEL)
    send.add_argument("--pid", type=int, action="append")
    send.add_argument("--lines", type=int, default=DEFAULT_LINES)
    send.add_argument("--enter-delay", type=float, default=0.6)
    send.set_defaults(func=cmd_send)

    wait = sub.add_parser("wait", help="wait for a new sentinel and an idle console")
    wait.add_argument("--sentinel", default=DEFAULT_SENTINEL)
    wait.add_argument("--timeout", type=float, default=3600.0)
    wait.add_argument("--poll", type=float, default=DEFAULT_POLL)
    wait.add_argument("--pid", type=int, action="append")
    wait.add_argument("--lines", type=int, default=DEFAULT_LINES)
    wait.set_defaults(func=cmd_wait)

    args = parser.parse_args()
    return args.func(args)


if __name__ == "__main__":
    raise SystemExit(main())
