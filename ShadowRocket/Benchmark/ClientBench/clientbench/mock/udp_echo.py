"""Plain UDP echo server for L6 cells — echoes datagrams verbatim.

Deterministic impairment modes (all default off, set at construction):
  drop_every=N   silently drop every Nth datagram
  dup            send every reply twice
  reorder        hold one datagram per client and release it only after the
                 next one arrives (creates out-of-order delivery)

`packets` records (peer, len, ts) so cells can verify traffic arrived.
"""

from __future__ import annotations

import socket
import threading
import time


class UdpEcho:
    def __init__(self, host: str = "127.0.0.1", port: int = 0,
                 drop_every: int = 0, dup: bool = False,
                 reorder: bool = False):
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind((host, port))
        self.host, self.port = self.sock.getsockname()[:2]
        self.drop_every = drop_every
        self.dup = dup
        self.reorder = reorder
        self.packets: list[dict] = []
        self._n = 0
        self._held: dict[tuple, bytes] = {}
        self._stop = threading.Event()
        self._thread: threading.Thread | None = None

    def _loop(self) -> None:
        self.sock.settimeout(0.25)
        while not self._stop.is_set():
            try:
                data, peer = self.sock.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                return
            self._n += 1
            self.packets.append({"peer": f"{peer[0]}:{peer[1]}",
                                 "len": len(data), "ts": time.time()})
            if self.drop_every and self._n % self.drop_every == 0:
                continue
            if self.reorder:
                held = self._held.pop(peer, None)
                self._held[peer] = data
                if held is None:
                    continue            # first packet held back
                self.sock.sendto(data, peer)
                data = held             # now emit the held one after it
            try:
                self.sock.sendto(data, peer)
                if self.dup:
                    self.sock.sendto(data, peer)
            except OSError:
                pass

    def start(self) -> "UdpEcho":
        self._thread = threading.Thread(target=self._loop, daemon=True,
                                        name="udp-echo")
        self._thread.start()
        return self

    def stop(self) -> None:
        self._stop.set()
        self.sock.close()
