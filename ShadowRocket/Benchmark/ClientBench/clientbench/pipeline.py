"""fetch -> decode -> parse -> normalize -> dedup pipeline entry."""

from __future__ import annotations

from .models import Node, Subscription
from .secrets import Redactor
from .subscription.decode import decode_body
from .subscription.fetch import fetch
from .subscription.normalize import deduplicate, finalize_nodes, node_inventory
from .subscription.parse import parse_decoded
from .subscription.sources import Source


def load_nodes(sources: list[Source], redactor: Redactor,
               timeout: float = 20.0
               ) -> tuple[list[Node], list[Subscription], list[str]]:
    """Fetch every source, parse nodes, dedup across subscriptions."""
    warnings: list[str] = []
    subs: list[Subscription] = []
    all_nodes: list[Node] = []
    for src in sources:
        redactor.register(src.locator)
        res = fetch(src, timeout=timeout)
        sub = Subscription(
            subscription_id=src.subscription_id,
            url_sha256=src.subscription_id.split("-", 1)[1],
            masked_host=src.masked_host,
            fetched_at=res.fetched_at,
            http_status=res.http_status,
            content_sha256=res.content_sha256,
            source=src.source_label,
            fetch_ms=(round(res.elapsed_ms, 1)
                      if res.elapsed_ms is not None else None),
            final_url_masked=res.final_url_masked,
        )
        if not res.ok:
            sub.warnings.append(res.error_class or "fetch_failed")
            if res.detail:
                sub.warnings.append(f"detail:{res.detail}")
            subs.append(sub)
            warnings.append(f"{src.subscription_id}:{res.error_class}")
            continue
        sub.warnings.extend(res.warnings)
        dec = decode_body(res.body)
        doc = parse_decoded(dec)
        sub.warnings.extend(doc.warnings)
        nodes = finalize_nodes(doc.nodes, src.subscription_id, doc.format)
        for n in nodes:
            _register_node_secrets(n, redactor)
        sub.node_count = len(nodes)
        sub.unsupported_count = sum(1 for n in nodes if n.status != "ok")
        subs.append(sub)
        all_nodes.extend(nodes)
    deduped = deduplicate(all_nodes)
    return deduped, subs, warnings


def _register_node_secrets(node: Node, redactor: Redactor) -> None:
    """Every secret-shaped field gets registered for log scrubbing."""
    redactor.register(node.user)
    redactor.register(node.password)
    redactor.register(node.uuid)
    for k, v in node.extra_auth.items():
        redactor.register(v)
