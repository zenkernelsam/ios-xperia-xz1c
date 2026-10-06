"""Small shared helpers — time, io, json lines."""

from __future__ import annotations

import json
import os
import random
import socket
import string
import sys
import tempfile
import time
from pathlib import Path
from typing import Any, Iterator


def utc_iso(ts: float | None = None) -> str:
    t = time.gmtime(ts)
    ms = int(((ts or time.time()) % 1) * 1000)
    return time.strftime("%Y-%m-%dT%H:%M:%S", t) + f".{ms:03d}Z"


def monotonic_ms() -> float:
    return time.perf_counter() * 1000.0


def rand_token(n: int = 12) -> str:
    return "".join(random.SystemRandom().choice(string.ascii_letters + string.digits)
                   for _ in range(n))


def atomic_write_text(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp = tempfile.mkstemp(dir=str(path.parent), suffix=".tmp")
    try:
        with os.fdopen(fd, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        os.replace(tmp, path)
    finally:
        try:
            os.unlink(tmp)
        except OSError:
            pass


def json_dumps(obj: Any) -> str:
    return json.dumps(obj, ensure_ascii=False, sort_keys=False,
                      separators=(",", ":"))


class JsonlWriter:
    def __init__(self, path: Path):
        path.parent.mkdir(parents=True, exist_ok=True)
        self._f = open(path, "a", encoding="utf-8", newline="\n")

    def write(self, obj: dict) -> None:
        self._f.write(json_dumps(obj) + "\n")
        self._f.flush()

    def close(self) -> None:
        self._f.close()

    def __enter__(self) -> "JsonlWriter":
        return self

    def __exit__(self, *exc: Any) -> None:
        self.close()


def file_sha256(path: Path, n: int = 16) -> str:
    import hashlib
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()[:n]


def free_tcp_port(host: str = "127.0.0.1") -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind((host, 0))
        return s.getsockname()[1]


def tcp_listen_ok(host: str, port: int, timeout: float = 0.25) -> bool:
    try:
        with socket.create_connection((host, port), timeout=timeout):
            return True
    except OSError:
        return False


def machine_info() -> dict:
    import platform
    import subprocess
    info = {
        "os": platform.system(),
        "os_release": platform.release(),
        "os_version": platform.version(),
        "machine": platform.machine(),
        "python": sys.version.split()[0],
        "cpu": "", "cpu_cores": None, "ram_bytes": None,
        "power_plan": None, "load_1m": None,
        "cpu_percent_now": None, "boot_time": None,
    }
    try:
        import psutil
        info["cpu"] = platform.processor() or ""
        info["cpu_cores"] = psutil.cpu_count(logical=True)
        info["ram_bytes"] = psutil.virtual_memory().total
        info["cpu_percent_now"] = psutil.cpu_percent(interval=0.1)
        try:
            info["load_1m"] = round(psutil.getloadavg()[0], 2)
        except (AttributeError, OSError):
            info["load_1m"] = None          # Windows: no loadavg
        info["boot_time"] = psutil.boot_time()
    except Exception:
        info["cpu_cores"] = os.cpu_count()
    if platform.system() == "Windows":
        try:
            out = subprocess.run(
                ["powercfg", "/getactivescheme"],
                capture_output=True, encoding="utf-8",
                errors="replace", timeout=5).stdout
            info["power_plan"] = out.strip().split(":")[-1].strip() \
                if out else None
        except Exception:
            info["power_plan"] = None
    return info
