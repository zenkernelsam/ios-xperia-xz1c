"""Canonical JSON + hashing for nodes and generated configs.

canonical() produces a deterministic JSON rendering (sorted keys, tight
separators, NFC-normalised strings) so hash comparisons are stable across
runs and machines. Secrets participate in the hash through a domain-
separated digest — never in the serialised form itself.
"""

from __future__ import annotations

import hashlib
import json
import unicodedata
from typing import Any

from .secrets import Secret, sha256_text

_DOMAIN = b"clientbench-canonical-v1|"


def _norm(obj: Any, for_hash: bool) -> Any:
    if isinstance(obj, Secret):
        if for_hash:
            return {"__secret__": obj.digest(32)}
        return "***"
    if isinstance(obj, str):
        return unicodedata.normalize("NFC", obj)
    if isinstance(obj, dict):
        return {str(k): _norm(v, for_hash) for k, v in sorted(obj.items(), key=lambda kv: str(kv[0]))}
    if isinstance(obj, (list, tuple)):
        return [_norm(v, for_hash) for v in obj]
    if isinstance(obj, float) and obj.is_integer():
        return int(obj)
    return obj


def canonical(obj: Any) -> str:
    """Deterministic JSON text with secrets masked."""
    return json.dumps(_norm(obj, False), ensure_ascii=False, sort_keys=True,
                      separators=(",", ":"))


def canonical_hash(obj: Any, n: int = 16) -> str:
    """SHA-256 prefix over the canonical form INCLUDING secret digests."""
    plain = json.dumps(_norm(obj, True), ensure_ascii=False, sort_keys=True,
                       separators=(",", ":"))
    h = hashlib.sha256()
    h.update(_DOMAIN)
    h.update(plain.encode("utf-8", "surrogatepass"))
    return h.hexdigest()[:n]


def json_hash(text: str, n: int = 16) -> str:
    return sha256_text(text)[:n]
