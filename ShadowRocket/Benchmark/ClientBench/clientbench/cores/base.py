"""Core adapter contract.

An adapter turns a normalized Node + inbound parameters into:

* a config file a core binary understands,
* the argv to launch it,
* a redacted copy for artifacts (secrets stripped),
* the local SOCKS5 endpoint parameters the probes dial.

Binaries are always supplied via --*-bin flags; nothing is hardcoded or
copied into the source tree.
"""

from __future__ import annotations

import json
import os
import subprocess
from dataclasses import dataclass, field
from pathlib import Path

from .. import errors
from ..canonical import canonical_hash, json_hash
from ..models import Node
from ..secrets import Redactor
from . import matrix


@dataclass
class PreparedCore:
    argv: list[str]
    config_text: str                      # contains secrets — workdir only
    config_filename: str
    config_redacted: object
    config_hash: str
    socks_host: str
    socks_port: int
    socks_user: str
    socks_pass: str
    auth_required: bool                   # whether inbound auth is enforced
    limitations: list[str] = field(default_factory=list)


class CoreAdapter:
    name = "base"
    # cores that enforce SOCKS5 user/pass on loopback clients
    inbound_auth = True

    def __init__(self, bin_path: str | Path,
                 env_extra: dict | None = None):
        self.bin_path = Path(bin_path)
        # extra environment for every spawned core process; recorded in
        # the manifest so an augmented run is never indistinguishable
        # from a stock-environment run.
        self.env_extra: dict[str, str] = dict(env_extra or {})
        self.env_path_extra: list[str] = []

    def add_path_extra(self, dirs: list[str]) -> None:
        """Prepend dirs to the child's PATH (runtime DLL discovery)."""
        if not dirs:
            return
        cur = os.environ.get("PATH", "")
        self.env_extra["PATH"] = os.pathsep.join(
            list(dirs) + ([cur] if cur else []))
        for d in dirs:
            if d not in self.env_path_extra:
                self.env_path_extra.append(d)

    def child_env(self) -> dict | None:
        if not self.env_extra:
            return None
        env = dict(os.environ)
        env.update(self.env_extra)
        return env

    # -- info -----------------------------------------------------------
    def version(self, timeout: float = 10.0) -> str:
        argv = self._version_argv()
        try:
            out = subprocess.run(argv, capture_output=True, timeout=timeout,
                                 encoding="utf-8", errors="replace",
                                 env=self.child_env())
            line = (out.stdout or out.stderr or "").strip().splitlines()
            return line[0].strip() if line else f"exit_{out.returncode}"
        except Exception as e:
            return f"version_error:{type(e).__name__}"

    def _version_argv(self) -> list[str]:
        return [str(self.bin_path), "version"]

    def preflight(self, timeout: float = 10.0) -> dict:
        """Launchability check, run before any cell work.

        Executes the version argv once. An NTSTATUS loader failure —
        Windows exit code >= 0xC0000000 (e.g. 0xC0000135
        STATUS_DLL_NOT_FOUND) or a negative signal-style returncode —
        proves the binary cannot start on this machine. Other non-zero
        exits are reported but NOT treated as fatal: a core may
        legitimately reject the version flag while still running."""
        try:
            p = subprocess.run(self._version_argv(), capture_output=True,
                               timeout=timeout, encoding="utf-8",
                               errors="replace", env=self.child_env())
        except OSError as e:
            return {"ok": False, "exit_code": None,
                    "error_class": errors.CORE_UNLAUNCHABLE,
                    "detail": f"spawn:{type(e).__name__}:{e}"}
        except subprocess.TimeoutExpired:
            return {"ok": False, "exit_code": None,
                    "error_class": errors.CORE_UNLAUNCHABLE,
                    "detail": "version_probe_timeout"}
        rc = p.returncode
        if isinstance(rc, int) and (rc < 0 or rc >= 0xC0000000):
            from ..peinspect import unresolved_imports
            missing = unresolved_imports(self.bin_path,
                                         self.env_path_extra) \
                if self.bin_path.exists() else []
            return {"ok": False, "exit_code": rc,
                    "winstatus": f"0x{(rc & 0xFFFFFFFF):08X}",
                    "error_class": errors.CORE_UNLAUNCHABLE,
                    "missing_dlls": missing,
                    "detail": (p.stderr or p.stdout or "").strip()[:200]
                              or "loader_exit"}
        return {"ok": True, "exit_code": rc}

    def validate_argv(self, config_path: Path) -> list[str] | None:
        """A config-check command, if the core has one."""
        return None

    # -- capability -----------------------------------------------------
    def supports(self, node: Node) -> tuple[bool, str]:
        return matrix.supports(self.name, node)

    # -- build ----------------------------------------------------------
    def build(self, node: Node, socks_port: int,
              socks_user: str, socks_pass: str,
              redactor: Redactor) -> PreparedCore:
        raise NotImplementedError

    # helpers -------------------------------------------------------------
    def _ready(self, argv: list[str], cfg_text: str, filename: str,
               port: int, user: str, pw: str,
               limitations: list[str] | None = None) -> PreparedCore:
        return PreparedCore(
            argv=argv, config_text=cfg_text, config_filename=filename,
            config_redacted=None, config_hash=json_hash(cfg_text),
            socks_host="127.0.0.1", socks_port=port,
            socks_user=user, socks_pass=pw,
            auth_required=self.inbound_auth,
            limitations=limitations or [])


def dumps_pretty(obj) -> str:
    return json.dumps(obj, ensure_ascii=False, indent=2, sort_keys=False)
