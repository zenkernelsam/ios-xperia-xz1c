"""Secret handling: values that must never reach logs, results or git.

Two mechanisms:

* ``Secret`` — a wrapper whose ``str``/``repr``/JSON encoding never shows the
  payload. Adapters call ``.reveal()`` only when writing the process-local
  config file a core must read (that file lives in the run workdir and is
  deleted after the cell).
* ``Redactor`` — a registry of literal secret strings (subscription URLs,
  tokens, passwords). ``redact(text)`` scrubs every occurrence out of
  stderr/stdout/log text before it is persisted.
"""

from __future__ import annotations

import hashlib
import re
from typing import Any, Iterable


class Secret:
    """A string that is only readable through .reveal()."""

    __slots__ = ("_v",)

    def __init__(self, value: str | None = None):
        self._v = "" if value is None else str(value)

    def reveal(self) -> str:
        return self._v

    def digest(self, n: int = 12) -> str:
        return hashlib.sha256(self._v.encode("utf-8", "surrogatepass")).hexdigest()[:n]

    def __bool__(self) -> bool:
        return bool(self._v)

    def __len__(self) -> int:
        return len(self._v)

    def __repr__(self) -> str:  # never leak through logs
        return "Secret(***)"

    __str__ = __repr__


def _json_default(_: Any) -> Any:
    raise TypeError("Secret is not JSON-serializable; call .reveal() or .digest()")


class Redactor:
    """Collects literal secrets and scrubs them from text before persistence."""

    def __init__(self) -> None:
        self._secrets: set[str] = set()
        self._pattern: re.Pattern[str] | None = None

    def register(self, value: str | Secret | None) -> None:
        v = value.reveal() if isinstance(value, Secret) else value
        # Secrets shorter than 4 chars would over-redact normal text
        # (e.g. password "abc" nuking every "abc" in a log).
        if v and len(v) >= 4:
            self._secrets.add(v)
            self._pattern = None

    def register_all(self, values: Iterable[str | Secret | None]) -> None:
        for v in values:
            self.register(v)

    def _compile(self) -> re.Pattern[str] | None:
        if self._pattern is None:
            if not self._secrets:
                return None
            pats = sorted(self._secrets, key=len, reverse=True)
            self._pattern = re.compile("|".join(re.escape(p) for p in pats))
        return self._pattern

    def redact(self, text: str) -> str:
        pat = self._compile()
        if pat is None or not text:
            return text
        return pat.sub(lambda m: "***" + _short_tag(m.group(0)), text)

    def redact_obj(self, obj: Any) -> Any:
        """Deep-copy a JSON-able object with every registered secret masked."""
        if isinstance(obj, str):
            return self.redact(obj)
        if isinstance(obj, Secret):
            return "***"
        if isinstance(obj, dict):
            return {k: self.redact_obj(v) for k, v in obj.items()}
        if isinstance(obj, (list, tuple)):
            return [self.redact_obj(v) for v in obj]
        return obj


def _short_tag(value: str) -> str:
    """Stable per-secret tag so a log still shows WHICH secret was scrubbed."""
    return hashlib.sha256(value.encode("utf-8", "surrogatepass")).hexdigest()[:6]


def rand_userpass() -> tuple[str, str]:
    """Random SOCKS5 credentials for one inbound."""
    import secrets as _s
    return "cb-" + _s.token_hex(4), _s.token_urlsafe(12)


def sha256_text(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8", "surrogatepass")).hexdigest()


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def mask_host(host: str) -> str:
    """Redacted hostname for results: keeps last two labels only.

    ``proxy.internal.example.com`` -> ``***.example.com``; IP literals and
    short hosts pass through shape only.
    """
    if not host:
        return ""
    if re.fullmatch(r"\d{1,3}(\.\d{1,3}){3}", host) or ":" in host:
        return "<ip>"
    parts = host.split(".")
    if len(parts) <= 2:
        return "***." + host
    return "***." + ".".join(parts[-2:])
