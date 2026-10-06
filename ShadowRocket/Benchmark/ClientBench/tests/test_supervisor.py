"""ManagedProcess + sampler: spawn, job assignment, tree kill, orphans."""

from __future__ import annotations

import tempfile
import time
from pathlib import Path

import psutil
import pytest

from clientbench.proc.sampler import ProcessTreeSampler
from clientbench.proc.supervisor import (ManagedProcess, descendants_of)
from clientbench.util import free_tcp_port, tcp_listen_ok

from conftest import FAKE_CORE
import sys


def _workdir():
    return Path(tempfile.mkdtemp(prefix="cb-sv-"))


def _mp(argv, workdir=None):
    return ManagedProcess(argv=argv, workdir=workdir or _workdir())


def _fake(port, behavior="ok", extra=None):
    argv = [sys.executable, str(FAKE_CORE), "--port", str(port),
            "--behavior", behavior]
    if extra:
        argv += extra
    return argv


def test_spawn_and_version_of_spawn():
    port = free_tcp_port()
    mp = _mp(_fake(port)).start()
    try:
        assert mp.is_alive()
        assert mp.pid > 0
        assert mp.spawn_ms >= 0
        assert mp.job_assigned, "job object assignment failed"
        assert tcp_listen_ok("127.0.0.1", port, 2)
    finally:
        td = mp.kill_tree()
    assert td.root_exit_code is not None
    assert td.all_descendants_exited
    assert not psutil.pid_exists(mp.pid)


def test_kill_tree_kills_children():
    port = free_tcp_port()
    mp = _mp(_fake(port, "spawn-child")).start()
    try:
        deadline = time.time() + 5
        kids = []
        while time.time() < deadline:
            kids = descendants_of(mp.pid)
            if kids:
                break
            time.sleep(0.05)
        assert kids, "fake core spawned no child"
        child = kids[0]
        assert psutil.pid_exists(child)
    finally:
        td = mp.kill_tree()
    assert td.all_descendants_exited
    assert not psutil.pid_exists(mp.pid)
    assert not psutil.pid_exists(child), "child escaped the job object"


def test_exit1_detected():
    mp = _mp(_fake(free_tcp_port(), "exit1")).start()
    code = mp.wait(timeout=5)
    assert code == 1
    assert not mp.is_alive()
    td = mp.kill_tree()
    assert td.root_exit_code == 1


def test_hang_killed():
    mp = _mp(_fake(free_tcp_port(), "hang")).start()
    assert mp.is_alive()
    td = mp.kill_tree()
    assert td.all_descendants_exited


def test_stdout_stderr_logged():
    wd = _workdir()
    mp = _mp(_fake(free_tcp_port()), workdir=wd).start()
    time.sleep(0.3)
    mp.kill_tree()
    assert (wd / "stdout.log").exists()
    assert (wd / "stderr.log").exists()
    text = (wd / "stdout.log").read_text()
    assert "fake-core ready" in text


def test_sampler_counts_samples():
    port = free_tcp_port()
    mp = _mp(_fake(port)).start()
    smp = ProcessTreeSampler(mp.pid, interval_ms=50).start()
    time.sleep(0.3)
    smp.set_phase("test")
    time.sleep(0.3)
    summary = smp.stop()
    mp.kill_tree()
    assert summary.samples >= 3
    assert summary.peak_rss and summary.peak_rss > 0
    assert summary.peak_threads and summary.peak_threads >= 1
    assert summary.steady_rss is not None
    assert summary.idle_rss is not None


def test_sampler_on_dead_process_is_honest():
    mp = _mp(_fake(free_tcp_port(), "exit1")).start()
    mp.wait(timeout=5)
    smp = ProcessTreeSampler(mp.pid, interval_ms=50).start()
    time.sleep(0.15)
    summary = smp.stop()
    # dead process -> no pids -> still returns a summary without crashing
    assert summary.samples >= 0
    mp.kill_tree()


def test_descendants_of_dead_pid():
    assert descendants_of(0) == [] or isinstance(descendants_of(0), list)
    mp = _mp(_fake(free_tcp_port(), "exit1")).start()
    mp.wait(timeout=5)
    mp.kill_tree()
    assert descendants_of(mp.pid) == []
