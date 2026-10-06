"""Wrapper for the project's local SS interop peer (ss_server.exe /
interop-peer.exe). Provides a REAL Shadowsocks endpoint on loopback so
proxied traffic is verifiably encrypted end-to-end — no public internet.

Peer modes used:
  echo  (default)  answers SHADOWCORE-SS-OK + echoes records: the
                   proxy-confirmation cell — a correct reply is only
                   possible through the SS cipher path.
  relay (-relay)   dials the requested target: real HTTP fetch through
                   the tunnel to the mock origin.
"""

from __future__ import annotations

import subprocess
import tempfile
import time
from pathlib import Path


class SsPeer:
    PASSWORD = "shadowcore-interop"

    #: extra mode flags understood by interop ss_server
    MODES = {"relay": "-relay", "ss_udp": "-ss-udp",
             "udp_echo": "-udp-echo", "dns": "-dns"}

    def __init__(self, bin_path: str | Path, port: int,
                 relay: bool = False, method: str = "aes-256-gcm",
                 mode: str | None = None):
        self.bin_path = Path(bin_path)
        self.port = port
        self.relay = relay
        self.method = method
        self.mode = mode
        self.proc: subprocess.Popen | None = None
        self._workdir = Path(tempfile.mkdtemp(prefix="cb-sspeer-"))

    def start(self, timeout: float = 5.0) -> "SsPeer":
        argv = [str(self.bin_path)]
        if self.mode:
            argv.append(self.MODES[self.mode])
        elif self.relay:
            argv.append("-relay")
        if self.method != "aes-256-gcm":
            argv += ["-method", self.method]
        argv.append(str(self.port))
        self.proc = subprocess.Popen(
            argv, cwd=str(self._workdir),
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        deadline = time.time() + timeout
        import socket
        udp_mode = self.mode in ("ss_udp", "udp_echo")
        probe = None
        if udp_mode:
            probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            probe.settimeout(0.2)
            if self.mode == "udp_echo":
                hello = b"cb-ping"          # plain echo answers verbatim
            else:
                hello = None                # ss-udp needs encryption — just
                # check the process is alive; real cells verify datagrams
        while time.time() < deadline:
            if self.proc.poll() is not None:
                raise RuntimeError(f"ss peer exited {self.proc.returncode}")
            try:
                if not udp_mode:
                    with socket.create_connection(("127.0.0.1", self.port),
                                                  0.2):
                        return self
                elif hello is not None:
                    probe.sendto(hello, ("127.0.0.1", self.port))
                    data, _ = probe.recvfrom(1024)
                    if data == hello:
                        return self
                else:
                    return self           # ss_udp: process alive is enough
            except (OSError, socket.timeout):
                time.sleep(0.05)
        raise TimeoutError("ss peer did not listen")

    def stop(self) -> None:
        if self.proc:
            self.proc.kill()
            self.proc.wait(timeout=3)
        import shutil
        shutil.rmtree(self._workdir, ignore_errors=True)
