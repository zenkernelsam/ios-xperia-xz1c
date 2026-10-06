"""Real Shadowsocks-AEAD UDP relay for local test nodes.

The Go interop peer's `-ss-udp` mode only *echoes* decrypted datagrams —
it never forwards to the embedded target address. For DNS/UDP probes that
need a genuine answer through the tunnel, this forwarder implements the
SIP022 AEAD datagram relay:

  packet = salt(keyLen) || AEAD_seal(zero_nonce, target_addr || payload)

  target_addr = ATYP(1) | IPv4(4)+port(2) | len(1)+domain+port | IPv6(16)+port

master key = EVP_BytesToKey(MD5, password); subkey = HKDF-SHA1(master,
salt, "ss-subkey"); nonce = keyLen... no — aead.NonceSize() zero bytes,
matching the Go peer (`make([]byte, aead.NonceSize())`).

Semantics: decrypt -> forward payload to embedded target -> the reply is
sealed as responder_addr || reply_payload under a fresh salt and sent to
the originating client. Per (client,target) an upstream socket is kept so
bursts are not serialised through per-packet sockets.
"""

from __future__ import annotations

import hashlib
import socket
import struct
import threading
import time

try:
    from cryptography.hazmat.primitives import hashes
    from cryptography.hazmat.primitives.ciphers.aead import AESGCM
    from cryptography.hazmat.primitives.kdf.hkdf import HKDF
    HAS_CRYPTO = True
except ImportError:  # mock-only dependency; runner degrades honestly
    HAS_CRYPTO = False
    AESGCM = HKDF = None
    hashes = None

ATYP_V4, ATYP_DOMAIN, ATYP_V6 = 1, 3, 4


def evp_bytes_to_key(password: bytes, key_len: int) -> bytes:
    out = b""
    prev = b""
    while len(out) < key_len:
        prev = hashlib.md5(prev + password).digest()
        out += prev
    return out[:key_len]


def _subkey(master: bytes, salt: bytes, key_len: int) -> bytes:
    return HKDF(algorithm=hashes.SHA1(), length=key_len, salt=salt,
                info=b"ss-subkey").derive(master)


def _seal(master: bytes, key_len: int, nonce_len: int,
          plaintext: bytes) -> bytes:
    import os
    salt = os.urandom(key_len)
    aead = AESGCM(_subkey(master, salt, key_len))
    return salt + aead.encrypt(bytes(nonce_len), plaintext, None)


def _open(master: bytes, key_len: int, nonce_len: int,
          packet: bytes) -> bytes | None:
    if len(packet) <= key_len + 16:
        return None
    aead = AESGCM(_subkey(master, packet[:key_len], key_len))
    try:
        return aead.decrypt(bytes(nonce_len), packet[key_len:], None)
    except Exception:
        return None


def decode_addr(buf: bytes, off: int = 0) -> tuple[str, int, int]:
    """SOCKS5-style address at buf[off:] -> (host, port, next_off)."""
    atyp = buf[off]
    off += 1
    if atyp == ATYP_V4:
        host = socket.inet_ntoa(buf[off:off + 4]); off += 4
    elif atyp == ATYP_V6:
        host = socket.inet_ntop(socket.AF_INET6, buf[off:off + 16])
        off += 16
    elif atyp == ATYP_DOMAIN:
        ln = buf[off]; off += 1
        host = buf[off:off + ln].decode("utf-8", "replace"); off += ln
    else:
        raise ValueError(f"bad_atyp:{atyp}")
    port = struct.unpack("!H", buf[off:off + 2])[0]
    return host, port, off + 2


def encode_addr(host: str, port: int) -> bytes:
    try:
        return bytes([ATYP_V4]) + socket.inet_aton(host) + \
            struct.pack("!H", port)
    except OSError:
        pass
    try:
        return bytes([ATYP_V6]) + \
            socket.inet_pton(socket.AF_INET6, host) + struct.pack("!H", port)
    except OSError:
        pass
    h = host.encode("idna")[:255]
    return bytes([ATYP_DOMAIN, len(h)]) + h + struct.pack("!H", port)


class SsUdpForwarder:
    """Listens on 127.0.0.1:port/udp, relays SS-AEAD datagrams to real
    targets. `method`: aes-256-gcm (keyLen=32, tag=16)."""

    def __init__(self, port: int, password: bytes | str,
                 method: str = "aes-256-gcm", reply_timeout: float = 5.0):
        if not HAS_CRYPTO:
            raise RuntimeError("cryptography package required for "
                               "SsUdpForwarder")
        if method != "aes-256-gcm":
            raise ValueError(f"unsupported method {method}")
        self.port = port
        self.master = evp_bytes_to_key(
            password.encode() if isinstance(password, str) else password, 32)
        self.key_len = 32
        self.nonce_len = 12
        self.reply_timeout = reply_timeout
        self.packets_in = 0
        self.packets_fwd = 0
        self.replies = 0
        self.errors = 0
        self._stop = threading.Event()
        self._sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._sock.bind(("127.0.0.1", port))
        self._sock.settimeout(0.25)
        self.port = self._sock.getsockname()[1]
        self._ups: dict[tuple, socket.socket] = {}
        self._lock = threading.Lock()
        self._threads: list[threading.Thread] = []

    # ----------------------------------------------------------
    def _upstream(self, client, target) -> socket.socket:
        key = (client, target)
        with self._lock:
            s = self._ups.get(key)
            if s is None:
                s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                s.settimeout(0.25)
                self._ups[key] = s
                t = threading.Thread(target=self._up_reader,
                                     args=(s, client, target), daemon=True)
                t.start()
                self._threads.append(t)
            return s

    def _up_reader(self, up: socket.socket, client, target) -> None:
        while not self._stop.is_set():
            try:
                data, srv = up.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                return
            try:
                out = _seal(self.master, self.key_len, self.nonce_len,
                            encode_addr(srv[0], srv[1]) + data)
                self._sock.sendto(out, client)
                self.replies += 1
            except OSError:
                self.errors += 1

    # ----------------------------------------------------------
    def _loop(self) -> None:
        while not self._stop.is_set():
            try:
                pkt, src = self._sock.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                return
            self.packets_in += 1
            plain = _open(self.master, self.key_len, self.nonce_len, pkt)
            if plain is None:
                self.errors += 1
                continue
            try:
                host, port, off = decode_addr(plain)
            except (ValueError, IndexError, struct.error):
                self.errors += 1
                continue
            try:
                self._upstream(src, (host, port)).sendto(
                    plain[off:], (host, port))
                self.packets_fwd += 1
            except OSError:
                self.errors += 1

    # ----------------------------------------------------------
    def start(self) -> "SsUdpForwarder":
        t = threading.Thread(target=self._loop, daemon=True,
                             name="ss-udp-fwd")
        t.start()
        self._threads.append(t)
        # readiness: UDP has no listen handshake — the socket is bound in
        # __init__ so by the time start() returns packets cannot be lost
        # into the void; still sleep 0 for the thread to be scheduled.
        time.sleep(0)
        return self

    def stop(self) -> None:
        self._stop.set()
        try:
            self._sock.close()
        except OSError:
            pass
        with self._lock:
            ups = list(self._ups.values())
            self._ups.clear()
        for s in ups:
            try:
                s.close()
            except OSError:
                pass
        for t in self._threads:
            t.join(timeout=2)
