"""Deterministic local DNS server (UDP + TCP on one port) for L2 cells.

Records:
  <name>.test            -> A 127.0.0.9            (always answers)
  v6.<name>.test         -> AAAA ::1               (any name under v6.)
  nx.<name> / *.nx.test  -> NXDOMAIN
  drop.<name> / *.drop.test -> no response (timeout path)
  slow.<name> / *.slow.test -> response delayed --delay-ms (timeout tuning)

Every query is appended to `queries` (name, qtype, proto, ts) so the
probe can verify the query actually arrived — the same "hit count =
proxy confirmed" trick the speedtest mock uses.
"""

from __future__ import annotations

import socket
import struct
import threading
import time


def _encode_name(name: str) -> bytes:
    out = b""
    for label in name.rstrip(".").split("."):
        b = label.encode("idna")[:63]
        out += bytes([len(b)]) + b
    return out + b"\x00"


def _decode_name(msg: bytes, off: int) -> tuple[str, int]:
    labels = []
    while True:
        ln = msg[off]
        if ln == 0:
            return ".".join(labels), off + 1
        if ln & 0xC0:  # compression pointer — bail to terminator
            return ".".join(labels), off + 2
        labels.append(msg[off + 1:off + 1 + ln].decode("utf-8", "replace"))
        off += 1 + ln


class DnsServer:
    def __init__(self, host: str = "127.0.0.1", port: int = 0,
                 delay_ms: int = 800):
        self.host = host
        self.delay_ms = delay_ms
        self.queries: list[dict] = []
        self._stop = threading.Event()
        self._threads: list[threading.Thread] = []
        self.udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.udp.bind((host, port))
        self.udp.settimeout(0.25)
        self.port = self.udp.getsockname()[1]
        self.tcp = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.tcp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.tcp.bind((host, self.port))
        self.tcp.listen(16)
        self.tcp.settimeout(0.25)

    # --------------------------------------------------------------
    def _answer(self, q: bytes) -> bytes | None:
        if len(q) < 12:
            return None
        tid = q[:2]
        qd = struct.unpack("!H", q[4:6])[0]
        if qd < 1:
            return None
        try:
            name, off = _decode_name(q, 12)
        except (IndexError, UnicodeDecodeError):
            return None
        qtype, _qclass = struct.unpack("!HH", q[off:off + 4])
        question = q[12:off + 4]
        lname = name.lower()
        self.queries.append({"name": lname, "qtype": qtype,
                             "ts": time.time()})

        flags = 0x8180
        answers = b""
        if ".drop." in lname or lname.startswith("drop."):
            return None                      # no response at all
        if ".slow." in lname or lname.startswith("slow."):
            time.sleep(self.delay_ms / 1000.0)
        if ".nx." in lname or lname.startswith("nx."):
            flags = 0x8183                    # NXDOMAIN
            answers = b""
        elif qtype == 28 or lname.startswith("v6."):
            if qtype == 28:
                answers = (b"\xc0\x0c" + struct.pack("!HHIH", 28, 1, 60, 16)
                           + socket.inet_pton(socket.AF_INET6, "::1"))
        if not answers and flags == 0x8180:
            answers = (b"\xc0\x0c" + struct.pack("!HHIH", 1, 1, 60, 4)
                       + socket.inet_aton("127.0.0.9"))
        return (tid + struct.pack("!HHHHH", flags, 1,
                                  1 if answers else 0, 0, 0)
                + question + answers)

    # --------------------------------------------------------------
    def _udp_loop(self) -> None:
        while not self._stop.is_set():
            try:
                data, peer = self.udp.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                return
            rep = self._answer(data)
            if rep is not None:
                self.udp.sendto(rep, peer)

    def _tcp_loop(self) -> None:
        while not self._stop.is_set():
            try:
                c, _ = self.tcp.accept()
            except socket.timeout:
                continue
            except OSError:
                return
            threading.Thread(target=self._tcp_handle, args=(c,),
                             daemon=True).start()

    def _tcp_handle(self, c: socket.socket) -> None:
        try:
            c.settimeout(5)
            hdr = c.recv(2)
            if len(hdr) < 2:
                return
            n = struct.unpack("!H", hdr)[0]
            buf = b""
            while len(buf) < n:
                d = c.recv(n - len(buf))
                if not d:
                    return
                buf += d
            rep = self._answer(buf)
            if rep is not None:
                c.sendall(struct.pack("!H", len(rep)) + rep)
        except OSError:
            pass
        finally:
            c.close()

    # --------------------------------------------------------------
    def start(self) -> "DnsServer":
        self._threads = [
            threading.Thread(target=self._udp_loop, daemon=True,
                             name="dns-udp"),
            threading.Thread(target=self._tcp_loop, daemon=True,
                             name="dns-tcp"),
        ]
        for t in self._threads:
            t.start()
        return self

    def stop(self) -> None:
        self._stop.set()
        self.udp.close()
        self.tcp.close()
