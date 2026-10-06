"""Document dispatch: Decoded -> nodes, choosing the right parser family."""

from __future__ import annotations

import json
from dataclasses import dataclass, field

from ..models import Node
from . import clash, singbox, uri
from .decode import Decoded


@dataclass
class ParsedDoc:
    format: str
    nodes: list[Node] = field(default_factory=list)
    warnings: list[str] = field(default_factory=list)


def _parse_uri_list(text: str, fmt: str, warnings: list) -> ParsedDoc:
    nodes: list[Node] = []
    for line in text.splitlines():
        node = uri.parse_uri(line, warnings)
        if node is not None:
            node.extras["source_format"] = fmt
            nodes.append(node)
    return ParsedDoc(format=fmt, nodes=nodes, warnings=warnings)


def parse_decoded(dec: Decoded) -> ParsedDoc:
    warnings = list(dec.warnings)
    if dec.format in ("uri-list", "base64-uri-list"):
        return _parse_uri_list(dec.text, dec.format, warnings)
    if dec.format == "json":
        try:
            doc = json.loads(dec.text)
        except json.JSONDecodeError as e:
            warnings.append(f"json_parse_error:{e.lineno}")
            return ParsedDoc(format="json", nodes=[], warnings=warnings)
        if isinstance(doc, list):
            # a bare list of clash proxies is unusual but occurs
            doc = {"proxies": doc}
        if not isinstance(doc, dict):
            warnings.append("json_not_object")
            return ParsedDoc(format="json", nodes=[], warnings=warnings)
        if "outbounds" in doc:
            nodes = singbox.parse_document(doc, warnings)
            for n in nodes:
                n.extras["source_format"] = "sing-box"
            return ParsedDoc(format="sing-box", nodes=nodes, warnings=warnings)
        if "proxies" in doc or "Proxy" in doc:
            nodes = clash.parse_document(doc, warnings)
            for n in nodes:
                n.extras["source_format"] = "clash-json"
            return ParsedDoc(format="clash-json", nodes=nodes, warnings=warnings)
        # a single JSON node? try vmess-style
        warnings.append("json_unrecognized_doc")
        return ParsedDoc(format="json", nodes=[], warnings=warnings)
    if dec.format == "yaml":
        try:
            import yaml
            doc = yaml.safe_load(dec.text)
        except Exception as e:
            warnings.append(f"yaml_parse_error:{type(e).__name__}")
            return ParsedDoc(format="yaml", nodes=[], warnings=warnings)
        if not isinstance(doc, dict):
            warnings.append("yaml_not_mapping")
            return ParsedDoc(format="yaml", nodes=[], warnings=warnings)
        nodes = clash.parse_document(doc, warnings)
        for n in nodes:
            n.extras["source_format"] = "clash"
        return ParsedDoc(format="clash", nodes=nodes, warnings=warnings)
    if dec.format == "empty":
        return ParsedDoc(format="empty", nodes=[], warnings=warnings)
    return ParsedDoc(format=dec.format, nodes=[], warnings=warnings + ["no_parser"])
