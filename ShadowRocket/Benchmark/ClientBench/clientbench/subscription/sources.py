"""Subscription source collection — the ONLY ways a URL enters the run:

1. ``--subscription-url URL``   (repeatable)
2. ``SUBSCRIPTION_URL`` env var (comma-separated for several)
3. ``--secrets-file PATH``      (local git-ignored JSON: {"subscription_urls": [...]})
4. ``--subscription-file PATH`` (raw content file, for fixtures/tests — no URL)

Every returned Source carries a stable id derived from a URL hash; the URL
itself stays inside a Secret until fetch time.
"""

from __future__ import annotations

import json
import os
from dataclasses import dataclass, field
from pathlib import Path
from urllib.parse import urlparse

from ..secrets import Secret, mask_host, sha256_text

ENV_VAR = "SUBSCRIPTION_URL"
SECRETS_KEY = "subscription_urls"


@dataclass
class Source:
    kind: str                    # url | file
    locator: Secret              # URL text or file path
    source_label: str            # cli | env | secrets-file | file
    subscription_id: str = ""
    masked_host: str = ""

    def finalize(self) -> "Source":
        raw = self.locator.reveal()
        if self.kind == "url":
            h = sha256_text(raw)
            self.subscription_id = "sub-" + h[:12]
            host = (urlparse(raw).hostname or "").lower()
            self.masked_host = mask_host(host) + "@" + h[:8] if host else h[:8]
        else:
            h = sha256_text(os.path.abspath(raw))
            self.subscription_id = "file-" + h[:12]
            self.masked_host = "<local-file>"
        return self


def collect(cli_urls: list[str] | None = None,
            secrets_file: str | None = None,
            content_files: list[str] | None = None,
            env: dict | None = None) -> tuple[list[Source], list[str]]:
    env = os.environ if env is None else env
    sources: list[Source] = []
    warnings: list[str] = []

    for u in cli_urls or []:
        sources.append(Source("url", Secret(u.strip()), "cli").finalize())

    env_urls = env.get(ENV_VAR, "")
    for u in [x.strip() for x in env_urls.split(",") if x.strip()]:
        sources.append(Source("url", Secret(u), "env").finalize())

    if secrets_file:
        p = Path(secrets_file)
        try:
            data = json.loads(p.read_text(encoding="utf-8"))
            for u in data.get(SECRETS_KEY, []) or []:
                sources.append(Source("url", Secret(str(u).strip()), "secrets-file").finalize())
        except (OSError, json.JSONDecodeError) as e:
            warnings.append(f"secrets_file_error:{type(e).__name__}")
    for f in content_files or []:
        sources.append(Source("file", Secret(f), "file").finalize())
    return sources, warnings
