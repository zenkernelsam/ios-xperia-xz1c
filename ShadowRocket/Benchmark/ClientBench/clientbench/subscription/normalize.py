"""Normalize + deduplicate + classify parsed nodes.

Dedup key = canonical config hash (protocol/address/port/auth/transport/
tls). Display names never participate. Duplicates keep provenance: their
``sources`` entries merge onto the surviving node.
"""

from __future__ import annotations

from ..models import Node, SourceRef


def finalize_nodes(nodes: list[Node], subscription_id: str, fmt: str) -> list[Node]:
    """Attach source refs, finalize hashes, dedup preserving provenance."""
    for i, n in enumerate(nodes):
        n.sources.append(SourceRef(subscription_id=subscription_id, index=i, format=fmt))
        n.finalize()
    return nodes


def deduplicate(all_nodes: list[Node]) -> list[Node]:
    """Merge nodes with identical canonical hash across all sources."""
    by_hash: dict[str, Node] = {}
    order: list[str] = []
    for n in all_nodes:
        key = n.canonical_hash or n.node_id
        prev = by_hash.get(key)
        if prev is None:
            by_hash[key] = n
            order.append(key)
            continue
        prev.sources.extend(n.sources)
        if n.name and not prev.name:
            prev.name = n.name
        for w in n.warnings:
            if w not in prev.warnings:
                prev.warnings.append(w)
        # a parse_error dup against an ok dup: keep ok
        if prev.status == "parse_error" and n.status != "parse_error":
            keep_sources = prev.sources
            by_hash[key] = n
            n.sources = keep_sources
    return [by_hash[k] for k in order]


def node_inventory(nodes: list[Node]) -> dict:
    """Summary counts used in subscriptions.json / summary.json."""
    by_proto: dict[str, int] = {}
    by_status: dict[str, int] = {}
    for n in nodes:
        by_proto[n.protocol] = by_proto.get(n.protocol, 0) + 1
        by_status[n.status] = by_status.get(n.status, 0) + 1
    return {"total": len(nodes), "by_protocol": by_proto, "by_status": by_status}
