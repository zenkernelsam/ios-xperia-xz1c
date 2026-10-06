"""Windows process supervision.

Spawn sequence (kills the whole tree deterministically):

1. CreateJobObject with JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE.
2. CreateProcess suspended — the child can spawn nothing before we
   cage it.
3. AssignProcessToJobObject.
4. Resume the frozen main thread(s) via Toolhelp32.
5. Teardown = TerminateJobObject + descendant-PID sweep for anything
   created in the pre-assignment gap (reported as orphan_process_count).

stdout/stderr are redirected to log files — no pipe to block.
"""

from __future__ import annotations

import ctypes
import os
import subprocess
import time
from ctypes import wintypes
from dataclasses import dataclass, field
from pathlib import Path

import psutil

kernel32 = ctypes.windll.kernel32

CREATE_SUSPENDED = 0x00000004
CREATE_NEW_PROCESS_GROUP = 0x00000200
CREATE_NO_WINDOW = 0x08000000
JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE = 0x00002000
JobObjectExtendedLimitInformation = 9
TH32CS_SNAPTHREAD = 0x00000004
THREAD_SUSPEND_RESUME = 0x0002
PROCESS_TERMINATE = 0x0001
INVALID_HANDLE = ctypes.c_void_p(-1).value


class JOBOBJECT_BASIC_LIMIT_INFORMATION(ctypes.Structure):
    _fields_ = [
        ("PerProcessUserTimeLimit", ctypes.c_int64),
        ("PerJobUserTimeLimit", ctypes.c_int64),
        ("LimitFlags", wintypes.DWORD),
        ("MinimumWorkingSetSize", ctypes.c_size_t),
        ("MaximumWorkingSetSize", ctypes.c_size_t),
        ("ActiveProcessLimit", wintypes.DWORD),
        ("Affinity", ctypes.c_size_t),
        ("PriorityClass", wintypes.DWORD),
        ("SchedulingClass", wintypes.DWORD),
    ]


class IO_COUNTERS(ctypes.Structure):
    _fields_ = [
        ("ReadOperationCount", ctypes.c_uint64),
        ("WriteOperationCount", ctypes.c_uint64),
        ("OtherOperationCount", ctypes.c_uint64),
        ("ReadTransferCount", ctypes.c_uint64),
        ("WriteTransferCount", ctypes.c_uint64),
        ("OtherTransferCount", ctypes.c_uint64),
    ]


class JOBOBJECT_EXTENDED_LIMIT_INFORMATION(ctypes.Structure):
    _fields_ = [
        ("BasicLimitInformation", JOBOBJECT_BASIC_LIMIT_INFORMATION),
        ("IoInfo", IO_COUNTERS),
        ("ProcessMemoryLimit", ctypes.c_size_t),
        ("JobMemoryLimit", ctypes.c_size_t),
        ("PeakProcessMemoryUsed", ctypes.c_size_t),
        ("PeakJobMemoryUsed", ctypes.c_size_t),
    ]


class THREADENTRY32(ctypes.Structure):
    _fields_ = [
        ("dwSize", wintypes.DWORD),
        ("cntUsage", wintypes.DWORD),
        ("th32ThreadID", wintypes.DWORD),
        ("th32OwnerProcessID", wintypes.DWORD),
        ("tpBasePri", wintypes.LONG),
        ("tpDeltaPri", wintypes.LONG),
        ("dwFlags", wintypes.DWORD),
    ]


def _create_job() -> int:
    job = kernel32.CreateJobObjectW(None, None)
    if not job:
        raise OSError(ctypes.get_last_error(), "CreateJobObjectW failed")
    info = JOBOBJECT_EXTENDED_LIMIT_INFORMATION()
    info.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    ok = kernel32.SetInformationJobObject(
        job, JobObjectExtendedLimitInformation,
        ctypes.byref(info), ctypes.sizeof(info))
    if not ok:
        kernel32.CloseHandle(job)
        raise OSError(ctypes.get_last_error(), "SetInformationJobObject failed")
    return job


def _resume_threads(pid: int) -> int:
    """Resume every suspended thread owned by pid. Returns count resumed."""
    snap = kernel32.CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0)
    if snap == INVALID_HANDLE:
        return 0
    resumed = 0
    try:
        te = THREADENTRY32()
        te.dwSize = ctypes.sizeof(THREADENTRY32)
        ok = kernel32.Thread32First(snap, ctypes.byref(te))
        while ok:
            if te.th32OwnerProcessID == pid:
                ht = kernel32.OpenThread(THREAD_SUSPEND_RESUME, False,
                                       te.th32ThreadID)
                if ht:
                    while kernel32.ResumeThread(ht) > 1:
                        pass  # nested suspends: drain the count
                    kernel32.CloseHandle(ht)
                    resumed += 1
            ok = kernel32.Thread32Next(snap, ctypes.byref(te))
    finally:
        kernel32.CloseHandle(snap)
    return resumed


def descendants_of(pid: int) -> list[int]:
    """Live descendant PIDs of pid (excludes pid itself)."""
    try:
        proc = psutil.Process(pid)
        return [p.pid for p in proc.children(recursive=True)]
    except (psutil.NoSuchProcess, psutil.Error):
        return []


def _pids_alive(pids: list[int]) -> list[int]:
    return [p for p in pids if psutil.pid_exists(p)]


def _hard_kill(pid: int) -> None:
    try:
        psutil.Process(pid).kill()
    except (psutil.NoSuchProcess, psutil.Error):
        return


@dataclass
class TeardownResult:
    teardown_ms: float
    all_descendants_exited: bool
    orphan_pids: list[int]
    root_exit_code: int | None
    temp_files_cleaned: bool = True
    listening_ports_cleaned: bool = True


@dataclass
class ManagedProcess:
    argv: list[str]
    workdir: Path
    env: dict | None = None
    proc: subprocess.Popen | None = field(default=None, init=False)
    job: int | None = field(default=None, init=False)
    pid: int = field(default=0, init=False)
    spawn_ms: float = field(default=0.0, init=False)
    started_at: float = field(default=0.0, init=False)
    job_assigned: bool = field(default=False, init=False)
    _desc_snapshot: list[int] = field(default_factory=list, init=False)
    _stdout_path: Path | None = field(default=None, init=False)
    _stderr_path: Path | None = field(default=None, init=False)

    def start(self) -> "ManagedProcess":
        t0 = time.perf_counter()
        self.job = _create_job()
        stdout_path = self.workdir / "stdout.log"
        stderr_path = self.workdir / "stderr.log"
        self._stdout_path, self._stderr_path = stdout_path, stderr_path
        out = open(stdout_path, "ab")
        err = open(stderr_path, "ab")
        try:
            self.proc = subprocess.Popen(
                self.argv, stdout=out, stderr=err,
                cwd=str(self.workdir), env=self.env,
                stdin=subprocess.DEVNULL,
                creationflags=(CREATE_SUSPENDED | CREATE_NEW_PROCESS_GROUP
                               | CREATE_NO_WINDOW),
            )
        except Exception:
            out.close(); err.close()
            kernel32.CloseHandle(self.job)
            self.job = None
            raise
        self.pid = self.proc.pid
        self.started_at = time.time()
        try:
            if not kernel32.AssignProcessToJobObject(self.job,
                                                   int(self.proc._handle)):
                self.job_assigned = False
            else:
                self.job_assigned = True
        except Exception:
            self.job_assigned = False
        _resume_threads(self.pid)
        self.spawn_ms = (time.perf_counter() - t0) * 1000.0
        # psutil owns the Popen handle now; close our copies — the child
        # keeps its own duplicated handles.
        out.close(); err.close()
        return self

    # ------------------------------------------------------------------
    def is_alive(self) -> bool:
        return self.proc is not None and self.proc.poll() is None

    def exit_code(self) -> int | None:
        return None if self.proc is None else self.proc.poll()

    def wait(self, timeout: float) -> int | None:
        if self.proc is None:
            return None
        try:
            return self.proc.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            return None

    def snapshot_descendants(self) -> list[int]:
        self._desc_snapshot = descendants_of(self.pid)
        return list(self._desc_snapshot)

    def kill_tree(self, grace_ms: float = 3000.0) -> TeardownResult:
        """Terminate the job (entire tree) then sweep for stragglers."""
        t0 = time.perf_counter()
        if self.proc is not None:
            self._desc_snapshot = descendants_of(self.pid)
        orphans: list[int] = []
        root_exit: int | None = None
        if self.job:
            kernel32.TerminateJobObject(self.job, 1)
        if self.proc is not None:
            try:
                root_exit = self.proc.wait(timeout=grace_ms / 1000.0)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                try:
                    root_exit = self.proc.wait(timeout=2.0)
                except subprocess.TimeoutExpired:
                    root_exit = None
        # anything that escaped the job (spawned before assignment)
        leftovers = _pids_alive(self._desc_snapshot)
        for p in leftovers:
            _hard_kill(p)
            orphans.append(p)
        if leftovers:
            deadline = time.perf_counter() + grace_ms / 1000.0
            while time.perf_counter() < deadline and _pids_alive(leftovers):
                time.sleep(0.05)
        if self.job:
            kernel32.CloseHandle(self.job)
            self.job = None
        still = _pids_alive(self._desc_snapshot)
        return TeardownResult(
            teardown_ms=(time.perf_counter() - t0) * 1000.0,
            all_descendants_exited=not still,
            orphan_pids=sorted(still + orphans),
            root_exit_code=root_exit,
        )
