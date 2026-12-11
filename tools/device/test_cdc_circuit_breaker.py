"""Offline unit tests for consecutive no_debug_cdc circuit-breaker & post-watchdog cooldown."""
import json
import os
import subprocess
import sys
import tempfile
import types
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock, patch

sys.dont_write_bytecode = True

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))
if str(REPO / "tools") not in sys.path:
    sys.path.insert(1, str(REPO / "tools"))

import controller
from cdc_circuit_breaker import (
    COOLDOWN_REFUSE_REASON,
    DEFAULT_COOLDOWN_SECONDS,
    DEFAULT_MAX_CONSECUTIVE_NO_DEBUG_CDC,
    HALT_REASON,
    STATE_ENV_VAR,
    CdcCircuitBreaker,
    is_no_debug_cdc_outcome,
)
from policy import Decision, Refuse


class _MemoryJournal:
    def __init__(self, root):
        self.root = Path(root)
        self.root.mkdir(parents=True, exist_ok=True)
        self.events = []
        self.rows = []

    def event(self, state, **data):
        self.events.append({"state": state, **data})

    def result(self, row):
        self.rows.append(row)


def _minimal_plan():
    return {
        "target_serial": "BH905ND69G",
        "pon_route": 6,
        "max_cycles": 1,
        "budget_seconds": 480,
        "camera_required": False,
        "screen_required": False,
        "steps": [{
            "artifact_id": "a1",
            "observe_seconds": 60,
            "return_seconds": 60,
            "return_evidence": "final-drain",
            "goals": ["READY"],
            "on_pass": "stop",
            "on_failure": "stop",
        }],
    }


def _minimal_artifact_data(token="0123456789abcdef"):
    return {
        "id": "a1",
        "sha256": "a" * 64,
        "source_revision": "rev-test",
        "image": str(REPO / "build" / "dummy.img"),
        "token": token,
        "watchdog_seconds": 180,
        "cmdline": f"serial=3 cpus=8 lilac_usbdbg=1 shimponly=1 sweetar=180 sweetloop={token}",
        "serial_capture_binding": {"stub": token, "worker_sha256": "b" * 64},
    }


def _run_execute_live(ops, journal, artifact_data):
    plan = _minimal_plan()
    artifacts = {artifact_data["id"]: artifact_data}
    fake_artifact = SimpleNamespace(
        data=artifact_data,
        image=Path(artifact_data["image"]),
        token=artifact_data["token"],
        watchdog=artifact_data["watchdog_seconds"],
        validate=lambda: fake_artifact,
    )
    fake_serial_worker = types.ModuleType("serial_worker")
    fake_serial_worker.capture_binding = lambda tok: {"stub": tok, "worker_sha256": "b" * 64}
    with patch.object(controller, "Artifact", return_value=fake_artifact), \
         patch.dict(sys.modules, {"serial_worker": fake_serial_worker}):
        return controller.execute(plan, artifacts, ops, journal)


class CdcCircuitBreakerUnitTests(unittest.TestCase):
    def test_01_first_no_debug_cdc_increments_streak_to_1(self):
        with tempfile.TemporaryDirectory() as d:
            state_path = Path(d) / "guard.json"
            cycle_dir = Path(d) / "cycle-01"
            cycle_dir.mkdir()
            (cycle_dir / "serial-events.jsonl").write_text(
                json.dumps({"time": 100.0, "event": "timeout", "reason": "no_debug_cdc"}) + "\n",
                encoding="utf-8",
            )
            breaker = CdcCircuitBreaker(state_path=state_path, now_fn=lambda: 1000.0)
            row = {
                "artifact": {"token": "1111222233334444"},
                "live": False,
                "reason": "SERIAL_WORKER_EXITED",
                "result": "STOP_NO_LIVE_SESSION",
            }
            events = []
            st = breaker.record_outcome(row, cycle_dir=cycle_dir, emit=lambda e, **kw: events.append((e, kw)))
            self.assertEqual(st["consecutive_no_debug_cdc"], 1)
            self.assertEqual(st["last_no_debug_cdc_ts"], 1000.0)
            self.assertEqual(breaker.load()["consecutive_no_debug_cdc"], 1)
            self.assertEqual(events[0][0], "CDC_CIRCUIT_BREAKER_STRIKE")

    def test_02_cooldown_waits_remaining_seconds_after_first_strike(self):
        with tempfile.TemporaryDirectory() as d:
            state_path = Path(d) / "guard.json"
            now = [1000.0]
            slept = []
            breaker = CdcCircuitBreaker(
                state_path=state_path,
                cooldown_seconds=15.0,
                now_fn=lambda: now[0],
                sleep_fn=lambda s: slept.append(s),
            )
            breaker.record_outcome(
                {"live": False, "reason": "SERIAL_WORKER_EXITED", "result": "STOP_NO_LIVE_SESSION"}
            )
            # 6 seconds elapsed -> 9 seconds remaining
            now[0] = 1006.0
            events = []
            breaker.check_before_live(emit=lambda e, **kw: events.append((e, kw)))
            self.assertAlmostEqual(sum(slept), 9.0, places=3)
            self.assertTrue(any(e == "CDC_COOLDOWN_WAIT_START" for e, _ in events))
            self.assertTrue(any(e == "CDC_COOLDOWN_WAIT_DONE" for e, _ in events))

    def test_03_cooldown_refuses_when_no_cooldown_wait_set(self):
        with tempfile.TemporaryDirectory() as d:
            state_path = Path(d) / "guard.json"
            now = [2000.0]
            breaker = CdcCircuitBreaker(
                state_path=state_path,
                cooldown_seconds=15.0,
                now_fn=lambda: now[0],
                sleep_fn=Mock(),
            )
            breaker.record_outcome(
                {"live": False, "reason": "SERIAL_WORKER_EXITED", "result": "STOP_NO_LIVE_SESSION"}
            )
            now[0] = 2005.0
            with self.assertRaisesRegex(Refuse, COOLDOWN_REFUSE_REASON):
                breaker.check_before_live(no_cooldown_wait=True)
            # Once >= 15s elapsed, passes without waiting or refusing
            now[0] = 2016.0
            st = breaker.check_before_live(no_cooldown_wait=True)
            self.assertEqual(st["consecutive_no_debug_cdc"], 1)

    def test_04_second_strike_increments_to_2_and_third_attempt_halts_before_patch(self):
        with tempfile.TemporaryDirectory() as d:
            state_path = Path(d) / "guard.json"
            now = [3000.0]
            breaker = CdcCircuitBreaker(
                state_path=state_path,
                max_streak=DEFAULT_MAX_CONSECUTIVE_NO_DEBUG_CDC,
                cooldown_seconds=DEFAULT_COOLDOWN_SECONDS,
                now_fn=lambda: now[0],
                sleep_fn=lambda _: None,
            )

            def run_no_cdc_cycle(run_idx, ts):
                now[0] = ts
                run_dir = Path(d) / f"run-{run_idx}"
                journal = _MemoryJournal(run_dir)
                ops = controller.LiveOps(journal)
                ops.cdc_breaker = breaker
                ops.check_stop = Mock()
                ops._assert_no_debug_cdc = Mock()
                ops._run_host_preflight = Mock()
                ops.assert_fastboot = Mock()
                ops.patch = Mock()

                def fake_boot(art, cdir):
                    ops.boot_attempted = True
                    ops.directory = cdir
                    (cdir / "serial-events.jsonl").write_text(
                        json.dumps({"time": ts, "event": "timeout", "reason": "no_debug_cdc"}) + "\n",
                        encoding="utf-8",
                    )

                ops.boot = Mock(side_effect=fake_boot)
                ops.observe = Mock(return_value=(Decision("STOP", "SERIAL_WORKER_EXITED"), False))
                rows = _run_execute_live(ops, journal, _minimal_artifact_data())
                return rows, ops, journal

            # 1st no_debug_cdc -> streak=1
            rows1, ops1, _ = run_no_cdc_cycle(1, 3000.0)
            self.assertEqual(rows1[-1]["result"], "STOP_NO_LIVE_SESSION")
            self.assertEqual(breaker.load()["consecutive_no_debug_cdc"], 1)
            self.assertEqual(ops1.patch.call_count, 1)

            # 2nd no_debug_cdc after cooldown -> streak=2
            rows2, ops2, _ = run_no_cdc_cycle(2, 3020.0)
            self.assertEqual(rows2[-1]["result"], "STOP_NO_LIVE_SESSION")
            self.assertEqual(breaker.load()["consecutive_no_debug_cdc"], 2)
            self.assertEqual(ops2.patch.call_count, 1)

            # 3rd attempt -> blocked BEFORE assert_fastboot / patch / boot
            now[0] = 3040.0
            run3_dir = Path(d) / "run-3"
            journal3 = _MemoryJournal(run3_dir)
            ops3 = controller.LiveOps(journal3)
            ops3.cdc_breaker = breaker
            ops3.check_stop = Mock()
            ops3.command = Mock()
            ops3._assert_no_debug_cdc = Mock()
            ops3._run_host_preflight = Mock()
            ops3.assert_fastboot = Mock()
            ops3.patch = Mock()
            ops3.boot = Mock()
            with self.assertRaisesRegex(Refuse, HALT_REASON):
                _run_execute_live(ops3, journal3, _minimal_artifact_data())
            self.assertEqual(ops3.assert_fastboot.call_count, 0)
            self.assertEqual(ops3.patch.call_count, 0)
            self.assertEqual(ops3.boot.call_count, 0)
            self.assertEqual(ops3.command.call_count, 0)
            self.assertEqual(journal3.rows[-1]["boot_dispatches"], 0)
            self.assertTrue(any(e["state"] == "CDC_CIRCUIT_BREAKER_HALT" for e in journal3.events))
            # Refusal itself must not inflate streak beyond 2
            self.assertEqual(breaker.load()["consecutive_no_debug_cdc"], 2)

    def test_05_reset_cli_clears_block(self):
        with tempfile.TemporaryDirectory() as d:
            state_path = Path(d) / "guard.json"
            breaker = CdcCircuitBreaker(state_path=state_path, now_fn=lambda: 4000.0)
            breaker.record_outcome(
                {"live": False, "reason": "SERIAL_WORKER_EXITED", "result": "STOP_NO_LIVE_SESSION"}
            )
            breaker.record_outcome(
                {"live": False, "reason": "SERIAL_WORKER_EXITED", "result": "STOP_NO_LIVE_SESSION"}
            )
            self.assertEqual(breaker.load()["consecutive_no_debug_cdc"], 2)
            with self.assertRaisesRegex(Refuse, HALT_REASON):
                breaker.check_before_live()

            proc = subprocess.run(
                [
                    sys.executable,
                    str(HERE / "run_trial.py"),
                    "--reset-no-debug-cdc-streak",
                    "--cdc-guard-state",
                    str(state_path),
                ],
                cwd=str(HERE),
                capture_output=True,
                text=True,
                timeout=15,
            )
            self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
            payload = json.loads(proc.stdout)
            self.assertTrue(payload["cdc_circuit_breaker_reset"])
            self.assertEqual(payload["state"]["consecutive_no_debug_cdc"], 0)
            # Now allowed again
            st = breaker.check_before_live()
            self.assertEqual(st["consecutive_no_debug_cdc"], 0)

    def test_06_successful_live_session_auto_resets_streak_to_0(self):
        with tempfile.TemporaryDirectory() as d:
            state_path = Path(d) / "guard.json"
            now = [5000.0]
            breaker = CdcCircuitBreaker(
                state_path=state_path,
                now_fn=lambda: now[0],
                sleep_fn=lambda _: None,
            )
            breaker.record_outcome(
                {"live": False, "reason": "SERIAL_WORKER_EXITED", "result": "STOP_NO_LIVE_SESSION"}
            )
            self.assertEqual(breaker.load()["consecutive_no_debug_cdc"], 1)

            now[0] = 5020.0
            run_dir = Path(d) / "run-live-pass"
            journal = _MemoryJournal(run_dir)
            ops = controller.LiveOps(journal)
            ops.cdc_breaker = breaker
            ops.check_stop = Mock()
            ops._assert_no_debug_cdc = Mock()
            ops._run_host_preflight = Mock()
            ops.assert_fastboot = Mock()
            ops.patch = Mock()
            ops.boot = Mock(side_effect=lambda art, cdir: setattr(ops, "boot_attempted", True))
            ops.observe = Mock(return_value=(Decision("PASS", "GOALS_STABLE"), True))
            ops.request_reset = Mock()
            ops.wait_return = Mock(return_value=(True, True, 31.0))

            fake_return = {"complete": True, "final_reset_marker_seen": True, "reason": "OK"}
            with patch("return_evidence.inspect_return", return_value=fake_return):
                rows = _run_execute_live(ops, journal, _minimal_artifact_data())
            self.assertEqual(rows[-1]["result"], "PASS")
            self.assertEqual(breaker.load()["consecutive_no_debug_cdc"], 0)
            self.assertIsNone(breaker.load()["last_no_debug_cdc_ts"])
            self.assertTrue(any(e["state"] == "CDC_CIRCUIT_BREAKER_RESET" for e in journal.events))

    def test_07_simulated_replay_unaffected_even_when_halted(self):
        with tempfile.TemporaryDirectory() as d:
            state_path = Path(d) / "guard.json"
            breaker = CdcCircuitBreaker(state_path=state_path, now_fn=lambda: 6000.0)
            breaker.record_outcome(
                {"live": False, "reason": "SERIAL_WORKER_EXITED", "result": "STOP_NO_LIVE_SESSION"}
            )
            breaker.record_outcome(
                {"live": False, "reason": "SERIAL_WORKER_EXITED", "result": "STOP_NO_LIVE_SESSION"}
            )
            self.assertEqual(breaker.load()["consecutive_no_debug_cdc"], 2)

            scenario = {
                "cycles": [{
                    "log": [
                        {"t": 1, "line": "SWEET LOOP LIVE proto=1 token={token}"},
                        {"t": 2, "line": "READY"},
                        {"t": 15, "line": "SWEET LOOP ACK FASTBOOT token={token}"},
                        {"t": 16, "line": "SWEET LOOP RESET pon=0x06"},
                    ],
                    "end": 15,
                    "returned": True,
                    "ack": True,
                }]
            }
            run_dir = Path(d) / "replay"
            journal = _MemoryJournal(run_dir)
            ops = controller.ReplayOps(scenario, journal)
            fake_return = {"complete": True, "final_reset_marker_seen": True, "reason": "OK"}
            with patch.dict(os.environ, {STATE_ENV_VAR: str(state_path)}), \
                 patch("return_evidence.inspect_return", return_value=fake_return):
                rows = _run_execute_live(ops, journal, _minimal_artifact_data())
            self.assertEqual(rows[-1]["result"], "PASS")
            # Simulated replay must not modify live circuit-breaker state
            self.assertEqual(breaker.load()["consecutive_no_debug_cdc"], 2)

    def test_08_non_no_debug_cdc_serial_exit_does_not_increment(self):
        with tempfile.TemporaryDirectory() as d:
            cycle_dir = Path(d) / "cycle-01"
            cycle_dir.mkdir()
            (cycle_dir / "serial-events.jsonl").write_text(
                json.dumps({"time": 100.0, "event": "attached", "port": "COM17"}) + "\n"
                + json.dumps({"time": 105.0, "event": "disconnected", "reason": "usb unplug"}) + "\n",
                encoding="utf-8",
            )
            row = {
                "live": False,
                "reason": "SERIAL_WORKER_EXITED",
                "result": "STOP_NO_LIVE_SESSION",
            }
            self.assertFalse(is_no_debug_cdc_outcome(row, cycle_dir=cycle_dir))


if __name__ == "__main__":
    unittest.main()
