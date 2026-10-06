"""CoreSession — one cell's process lifecycle:

build config -> write workdir -> spawn (job, suspended) -> wait socks ->
run probes -> teardown -> resource/process summary.

The runner owns workdir cleanup so logs can be copied out first.
"""

from __future__ import annotations

import shutil
import socket
import time
from dataclasses import dataclass, field
from pathlib import Path

from . import errors
from .canonical import json_hash
from .cores.base import PreparedCore
from .models import Node
from .proc.sampler import ProcessTreeSampler, TreeSummary
from .proc.supervisor import ManagedProcess, TeardownResult
from .secrets import Redactor


@dataclass
class SessionResult:
    spawn_ms: float = 0.0
    socks_ready_ms: float | None = None
    ready: bool = False
    ready_error_class: str | None = None
    ready_detail: str = ""
    teardown: TeardownResult | None = None
    tree: TreeSummary | None = None
    process_record: dict = field(default_factory=dict)


class CoreSession:
    def __init__(self, prepared: PreparedCore, node: Node, workdir: Path,
                 redactor: Redactor, sampler_interval_ms: float = 150.0):
        self.prepared = prepared
        self.node = node
        self.workdir = workdir
        self.redactor = redactor
        self.sampler_interval_ms = sampler_interval_ms
        self.mp: ManagedProcess | None = None
        self.sampler: ProcessTreeSampler | None = None
        self.result = SessionResult()
        self._spawned = False

    # ------------------------------------------------------------------
    def start(self, env: dict | None = None) -> None:
        self.workdir.mkdir(parents=True, exist_ok=True)
        cfg_path = self.workdir / self.prepared.config_filename
        cfg_path.write_text(self.prepared.config_text, encoding="utf-8")
        self.mp = ManagedProcess(argv=self.prepared.argv,
                                 workdir=self.workdir, env=env)
        self.mp.start()
        self._spawned = True
        self.result.spawn_ms = self.mp.spawn_ms
        self.sampler = ProcessTreeSampler(
            self.mp.pid, interval_ms=self.sampler_interval_ms).start()

    # ------------------------------------------------------------------
    def wait_ready(self, timeout_s: float = 8.0,
                   poll_s: float = 0.05) -> bool:
        """Wait for the SOCKS5 listener to accept a TCP connection."""
        if not self._spawned or self.mp is None:
            return False
        t0 = time.perf_counter()
        deadline = t0 + timeout_s
        last_err = "no_process"
        while time.perf_counter() < deadline:
            if not self.mp.is_alive():
                self.result.ready_error_class = errors.CORE_EXITED_EARLY
                self.result.ready_detail = f"exit={self.mp.exit_code()}"
                return False
            try:
                with socket.create_connection(
                        (self.prepared.socks_host, self.prepared.socks_port),
                        timeout=0.3):
                    self.result.socks_ready_ms = (time.perf_counter() - t0) * 1000.0
                    self.result.ready = True
                    return True
            except ConnectionRefusedError:
                last_err = "refused"
            except OSError as e:
                last_err = type(e).__name__
            time.sleep(poll_s)
        self.result.ready_error_class = errors.SOCKS_NOT_LISTENING
        self.result.ready_detail = f"deadline:{last_err}"
        return False

    def set_phase(self, phase: str) -> None:
        if self.sampler:
            self.sampler.set_phase(phase)

    def config_removed(self) -> bool:
        try:
            (self.workdir / self.prepared.config_filename).unlink(missing_ok=True)
            return True
        except OSError:
            return False

    # ------------------------------------------------------------------
    def teardown(self) -> SessionResult:
        td = None
        if self.mp is not None:
            td = self.mp.kill_tree()
            self.result.teardown = td
        if self.sampler:
            self.result.tree = self.sampler.stop()
        cleaned = self.config_removed()
        if td is not None:
            td.temp_files_cleaned = cleaned
            from .proc.ports import port_free, release_port
            td.listening_ports_cleaned = port_free(
                self.prepared.socks_host, self.prepared.socks_port)
            release_port(self.prepared.socks_port)
        self._fill_process_record()
        return self.result

    def finalize_workdir(self, keep: bool = False) -> bool:
        """Delete the workdir (runner already copied the logs it wanted)."""
        if keep:
            return True
        try:
            shutil.rmtree(self.workdir, ignore_errors=False)
            return True
        except OSError:
            return False

    # ------------------------------------------------------------------
    def _fill_process_record(self) -> None:
        mp, td = self.mp, self.result.teardown
        rec: dict = {
            "root_pid": mp.pid if mp else None,
            "argv_digest": json_hash(" ".join(
                a.split("\\")[-1].split("/")[-1] for a in self.prepared.argv)),
            "command": [self.prepared.argv[0].split("\\")[-1].split("/")[-1],
                        *self.prepared.argv[1:]],
            "config_hash": self.prepared.config_hash,
            "socks_port": self.prepared.socks_port,
            "spawn_ms": self.result.spawn_ms,
            "socks_ready_ms": self.result.socks_ready_ms,
            "job_assigned": mp.job_assigned if mp else None,
        }
        if td:
            rec.update({
                "teardown_ms": td.teardown_ms,
                "all_descendants_exited": td.all_descendants_exited,
                "orphan_pids": td.orphan_pids,
                "root_exit_code": td.root_exit_code,
                "temp_files_cleaned": td.temp_files_cleaned,
                "listening_ports_cleaned": td.listening_ports_cleaned,
            })
        if self.result.tree:
            ts = self.result.tree
            rec.update({
                "samples": ts.samples,
                "peak_rss_bytes": ts.peak_rss,
                "peak_private_bytes": ts.peak_private,
                "total_cpu_ms": ts.total_cpu_ms,
                "peak_threads": ts.peak_threads,
                "peak_handles": ts.peak_handles,
                "peak_conns": ts.peak_conns,
                "final_rss_bytes": ts.final_rss,
                "final_handles": ts.final_handles,
                "sampler_limitations": ts.limitations,
            })
        self.result.process_record = self.redactor.redact_obj(rec)
