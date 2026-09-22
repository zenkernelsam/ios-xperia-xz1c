"""Atomic worker handoff with machine-readable status fields."""
import argparse
from datetime import date
import json
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
STATUS = ROOT / "coordination/DEVIN_STATUS.md"


def replace_field(text, key, value):
    pattern = rf"(?m)^{re.escape(key)}:.*$"
    if not re.search(pattern, text):
        raise SystemExit(f"missing status field: {key}")
    return re.sub(pattern, f"{key}: {value}", text, count=1)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("state", choices=("working", "revising", "ready", "blocked"))
    parser.add_argument("--iteration")
    parser.add_argument("--feedback")
    args = parser.parse_args()
    text = STATUS.read_text(encoding="utf-8")
    state = args.state.upper()
    text = replace_field(text, "status", "READY_FOR_REVIEW" if state == "READY" else state)
    if args.iteration:
        text = replace_field(text, "iteration", args.iteration)
    if args.feedback:
        text = replace_field(text, "feedback_seen", args.feedback)
    if state == "READY":
        child_env = dict(os.environ, PYTHONIOENCODING="utf-8")
        result = subprocess.run(
            ["python", str(ROOT / "coordination/probe.py")], cwd=ROOT,
            capture_output=True, env=child_env, check=True)
        stdout = result.stdout.decode("utf-8")
        current = json.loads(stdout)
        text = replace_field(text, "candidate_head", current["git_head"])
        text = replace_field(text, "candidate_fingerprint", current["source_fingerprint"])
    else:
        text = replace_field(text, "candidate_head", "UNSET")
        text = replace_field(text, "candidate_fingerprint", "UNSET")
    text = replace_field(text, "updated_at", date.today().isoformat())
    temporary = STATUS.with_suffix(".tmp")
    temporary.write_text(text, encoding="utf-8")
    temporary.replace(STATUS)
    print(f"DEVIN_STATUS: {state}")


if __name__ == "__main__":
    main()
