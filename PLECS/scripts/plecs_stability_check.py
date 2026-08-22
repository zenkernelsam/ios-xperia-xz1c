#!/usr/bin/env python3
"""PLECS stability monitor — checks every 10s for 5 minutes.

Usage:
    python3 plecs_stability_check.py [path_to_PLECS.app]

    If no path given, auto-detects PLECS 5.0 or 4.9 in /Applications.
    Watches for the 57-second demo kill timer exit.
"""

import subprocess, time, sys, os, glob
from datetime import datetime

DURATION = 300   # 5 minutes
INTERVAL = 10

def find_plecs_app(arg=None):
    """Find PLECS app path from arg or auto-detect"""
    if arg:
        return arg
    for candidate in [
        "/Applications/PLECS 5.0.app",
        "/Applications/PLECS 4.9.app",
    ]:
        if os.path.isdir(candidate):
            return candidate
    return None

def get_pids(app_path):
    """Get all PLECS PIDs for the given app"""
    pattern = f"{app_path}/Contents/MacOS/PLECS"
    try:
        out = subprocess.check_output(
            ["pgrep", "-f", pattern],
            text=True
        ).strip().split()
        return [int(p) for p in out if p]
    except subprocess.CalledProcessError:
        return []

def get_info(pid):
    """Get CPU/MEM for a PID"""
    try:
        out = subprocess.check_output(
            ["ps", "-p", str(pid), "-o", "%cpu=,%mem=,rss="],
            text=True
        ).strip().split()
        return {
            "cpu": float(out[0]) if len(out) > 0 else 0,
            "mem": float(out[1]) if len(out) > 1 else 0,
            "rss": int(out[2]) * 1024 if len(out) > 2 else 0  # KB→bytes
        }
    except Exception:
        return {"cpu": -1, "mem": -1, "rss": 0}

def ts():
    return datetime.now().strftime("%H:%M:%S")

APP_PATH = find_plecs_app(sys.argv[1] if len(sys.argv) > 1 else None)
if not APP_PATH:
    print("❌ Could not find PLECS app. Usage: python3 plecs_stability_check.py [path]")
    sys.exit(1)

APP_NAME = os.path.basename(APP_PATH)

print("=" * 60)
print(f"  PLECS Stability Monitor — {APP_NAME}")
print(f"  Started: {ts()} | Duration: {DURATION}s | Interval: {INTERVAL}s")
print(f"  Watching for demo kill timer (fires at ~57s)")
print("=" * 60)
print()

start = time.time()
elapsed = 0
died = False

while elapsed < DURATION:
    pids = get_pids(APP_PATH)
    now = ts()

    if not pids:
        print(f"[{now}] t+{elapsed:>3d}s  ❌ PLECS DIED!")
        died = True
        break

    # Get info for the main process (highest CPU or the one with -crashmodefd)
    main_pid = pids[0]
    for p in pids:
        info = get_info(p)
        if info["cpu"] > 0:
            main_pid = p
            break

    info = get_info(main_pid)
    marker = " ⚠️  57s mark" if 50 <= elapsed <= 70 else ""

    if elapsed % 30 == 0 or elapsed < 25 or marker:
        print(f"[{now}] t+{elapsed:>3d}s  ✅  "
              f"PID={main_pid}  CPU={info['cpu']:5.1f}%  "
              f"MEM={info['mem']:4.1f}%  RSS={info['rss']//1024//1024:>4}MB"
              f"{marker}")

    time.sleep(INTERVAL)
    elapsed = int(time.time() - start)

print()
actual = int(time.time() - start)
if died:
    print(f"❌ RESULT: PLECS died after ~{elapsed}s")
    print(f"   Demo kill timer may NOT be bypassed!")
    sys.exit(1)
else:
    print(f"✅ RESULT: {APP_NAME} survived {actual}s — stable!")
    print(f"   Both patches confirmed working.")
    sys.exit(0)
