"""Body -> text decoding + format sniffing.

Sniffs: JSON doc (clash-json or sing-box), Clash YAML, whole-blob base64
(v2rayN share format), or a plain line list of URIs.
"""

from __future__ import annotations

import base64
import binascii
import re
from dataclasses import dataclass, field

_B64_CHARSET = re.compile(r"^[A-Za-z0-9+/=\s_-]+$")
_SCHEME = re.compile(r"^[a-zA-Z][a-zA-Z0-9+.-]*://")


@dataclass
class Decoded:
    text: str
    format: str                      # json | yaml | base64-uri-list | uri-list | unknown
    warnings: list[str] = field(default_factory=list)


def _decode_bytes(body: bytes) -> tuple[str, list[str]]:
    warnings: list[str] = []
    if body.startswith(b"\xef\xbb\xbf"):
        body = body[3:]
    try:
        return body.decode("utf-8"), warnings
    except UnicodeDecodeError:
        warnings.append("utf8_replace_used")
        return body.decode("utf-8", "replace"), warnings


def b64_maybe_decode(text: str) -> str | None:
    """Decode a whole-blob base64 subscription body if it looks like one.

    Returns decoded text or None. Accepts urlsafe variants and missing
    padding — subscriptions in the wild use both.
    """
    compact = re.sub(r"\s", "", text)
    if not compact or len(compact) < 8:
        return None
    if not _B64_CHARSET.match(compact):
        return None
    s = compact.replace("-", "+").replace("_", "/")
    s += "=" * (-len(s) % 4)
    try:
        raw = base64.b64decode(s, validate=True)
    except (binascii.Error, ValueError):
        return None
    try:
        out = raw.decode("utf-8")
    except UnicodeDecodeError:
        return None
    # A decoded subscription must carry at least one URI — otherwise the
    # base64 was a coincidence (e.g. a token-like line list).
    if "://" not in out and "proxies:" not in out:
        return None
    return out


def b64_line_decode(text: str) -> str | None:
    """Decode one base64 blob that is allowed to contain any text
    (used for ss:// payloads where the scheme prefix is outside)."""
    compact = re.sub(r"\s", "", text)
    if not compact:
        return None
    s = compact.replace("-", "+").replace("_", "/")
    s += "=" * (-len(s) % 4)
    try:
        raw = base64.b64decode(s, validate=True)
    except (binascii.Error, ValueError):
        return None
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        return None


def decode_body(body: bytes) -> Decoded:
    text, warnings = _decode_bytes(body)
    stripped = text.strip()
    if not stripped:
        return Decoded(text="", format="empty", warnings=warnings + ["empty_body"])

    if stripped[0] in "[{":
        return Decoded(text=stripped, format="json", warnings=warnings)

    # Clash YAML: `proxies:` key at column 0 anywhere in the head.
    head = "\n".join(stripped.splitlines()[:60])
    if re.search(r"(?m)^proxies\s*:", head) or re.search(r"(?m)^Proxy\s*:", head):
        return Decoded(text=stripped, format="yaml", warnings=warnings)

    # Whole-blob base64 share format (v2rayN / airport default).
    decoded = b64_maybe_decode(stripped)
    if decoded is not None:
        warnings.append("base64_body")
        inner = decoded.strip()
        if inner.startswith("{") or inner.startswith("["):
            return Decoded(text=inner, format="json", warnings=warnings)
        if re.search(r"(?m)^proxies\s*:", inner):
            return Decoded(text=inner, format="yaml", warnings=warnings)
        return Decoded(text=inner, format="base64-uri-list", warnings=warnings)

    if _SCHEME.match(stripped) or "://" in stripped:
        return Decoded(text=stripped, format="uri-list", warnings=warnings)

    return Decoded(text=stripped, format="unknown", warnings=warnings + ["unrecognized_format"])
