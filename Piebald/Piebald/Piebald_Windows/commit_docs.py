#!/usr/bin/env python3
"""Commit the git-method doc using the very method it describes (dogfooding)."""
import subprocess
from pathlib import Path

TOP = Path(r"C:\Users\Cisco He\Desktop\Git\Patch")
GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
if not Path(GIT).exists():
    GIT = "git"

MSG = (
    "docs: add GIT_AI_COMMIT_METHOD.md (mojibake-proof commit method for AIs)\n"
    "\n"
    "- Covers: why inline git commit fails here (GBK codepage + shell wrapper\n"
    "  eating quotes/pipes), Python subprocess template, short-path invocation,\n"
    "  .gitignore rules for binaries/IDA db, amend cleanup for one-off scripts,\n"
    "  ASCII message format, pull --rebase on rejected push\n"
    "- Battle-tested across 0.6.0/0.6.2/0.6.3 commit cycles\n"
    "- For other AIs working on this machine/repo\n"
)

def run(*args, show=True):
    r = subprocess.run([GIT, *args], cwd=TOP, capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    if show:
        print(r.stdout.strip())
    if r.returncode != 0 and r.stderr.strip():
        print("STDERR:", r.stderr.strip())
    return r

run("add", "-A", "--", "Piebald/")
run("commit", "-m", MSG)
run("log", "--oneline", "-2")
