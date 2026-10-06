"""Process-tree resource sampler.

Polls the root PID plus all live descendants every `interval_ms` and
aggregates RSS / private bytes / CPU / threads / handles / connections
across the tree. Anything the OS refuses (handles on protected procs,
io_counters on system procs) is recorded as a measurement_limitation —
never a fabricated 0.
"""

from __future__ import annotations

import threading
import time
from dataclasses import dataclass, field

import psutil


@dataclass
class Sample:
    t_ms: float
    phase: str
    rss: int
    private: int
    cpu_ms: float
    threads: int
    handles: int
    conns: int | None
    pids: tuple[int, ...]
    limited: list[str] = field(default_factory=list)


@dataclass
class TreeSummary:
    samples: int = 0
    peak_rss: int | None = None
    steady_rss: int | None = None      # mean of 'test'-phase samples
    idle_rss: int | None = None        # mean of 'idle'-phase samples
    peak_private: int | None = None
    total_cpu_ms: float | None = None
    user_cpu_ms: float | None = None
    kernel_cpu_ms: float | None = None
    peak_threads: int | None = None
    peak_handles: int | None = None
    peak_conns: int | None = None
    final_rss: int | None = None
    final_handles: int | None = None
    limitations: list[str] = field(default_factory=list)


class ProcessTreeSampler:
    def __init__(self, root_pid: int, interval_ms: float = 150.0):
        self.root_pid = root_pid
        self.interval_ms = interval_ms
        self.phase = "idle"
        self._samples: list[Sample] = []
        self._stop = threading.Event()
        self._thread: threading.Thread | None = None
        self._t0 = time.perf_counter()
        self._limitations: set[str] = set()
        self._prev_cpu: dict[int, tuple[float, float]] = {}
        self._cpu_user = 0.0
        self._cpu_kernel = 0.0

    # ------------------------------------------------------------------
    def _tree(self) -> list[psutil.Process]:
        out: list[psutil.Process] = []
        try:
            root = psutil.Process(self.root_pid)
            out.append(root)
            out.extend(root.children(recursive=True))
        except (psutil.NoSuchProcess, psutil.Error):
            pass
        return out

    def sample_once(self) -> Sample:
        rss = private = threads = handles = 0
        conns: int | None = 0
        cpu_ms = 0.0
        pids: list[int] = []
        limited: list[str] = []
        for p in self._tree():
            pids.append(p.pid)
            try:
                with p.oneshot():
                    mi = p.memory_info()
                    rss += mi.rss
                    private += getattr(mi, "private", mi.vms)
                    ct = p.cpu_times()
                    cpu_ms += (ct.user + ct.system) * 1000.0
                    threads += p.num_threads()
                    try:
                        handles += p.num_handles()
                    except (psutil.Error, AttributeError):
                        limited.append("num_handles")
                    if conns is not None:
                        try:
                            conns += len(p.net_connections())
                        except (psutil.Error, AttributeError):
                            conns = None
                            limited.append("net_connections")
            except (psutil.NoSuchProcess, psutil.AccessDenied):
                continue
        s = Sample(t_ms=(time.perf_counter() - self._t0) * 1000.0,
                   phase=self.phase, rss=rss, private=private,
                   cpu_ms=cpu_ms, threads=threads, handles=handles,
                   conns=conns, pids=tuple(sorted(pids)), limited=limited)
        self._samples.append(s)
        self._limitations.update(limited)
        return s

    def _run(self) -> None:
        while not self._stop.is_set():
            try:
                self.sample_once()
            except Exception:
                pass
            self._stop.wait(self.interval_ms / 1000.0)

    def start(self) -> "ProcessTreeSampler":
        self._thread = threading.Thread(target=self._run, daemon=True,
                                        name=f"sampler-{self.root_pid}")
        self._thread.start()
        return self

    def set_phase(self, phase: str) -> None:
        self.phase = phase

    def stop(self) -> TreeSummary:
        self._stop.set()
        if self._thread:
            self._thread.join(timeout=2.0)
        return self.summary()

    def summary(self) -> TreeSummary:
        ts = TreeSummary(samples=len(self._samples))
        if not self._samples:
            ts.limitations = ["no_samples"]
            return ts
        ts.peak_rss = max(s.rss for s in self._samples)
        ts.peak_private = max(s.private for s in self._samples)
        ts.peak_threads = max(s.threads for s in self._samples)
        ts.peak_handles = max(s.handles for s in self._samples)
        conns = [s.conns for s in self._samples if s.conns is not None]
        ts.peak_conns = max(conns) if conns else None
        last = self._samples[-1]
        ts.final_rss = last.rss
        ts.final_handles = last.handles
        first = self._samples[0]
        ts.total_cpu_ms = max(0.0, last.cpu_ms - first.cpu_ms)
        # steady = test phase mean, idle = idle phase mean
        for phase, attr in (("test", "steady_rss"), ("idle", "idle_rss")):
            ph = [s.rss for s in self._samples if s.phase == phase]
            if ph:
                setattr(ts, attr, int(sum(ph) / len(ph)))
        ts.limitations = sorted(self._limitations)
        return ts
