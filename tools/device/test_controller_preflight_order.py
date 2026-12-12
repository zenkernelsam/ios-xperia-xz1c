"""Offline unit tests for controller.py / procguard.py preflight order & post-test4 teardown grace.

Applies controller-preflight-order-fix.patch into an isolated temporary copy of tools/device
(leaving Git-tracked files untouched) if the repository does not already contain the patch.
"""
import importlib.util
import json
import os
import shutil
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
TOOLS_DEVICE = REPO / "tools" / "device"
PATCH_FILE = HERE / "controller-preflight-order-fix.patch"


def _load_patched_modules():
    """Return (controller_mod, procguard_mod, policy_mod, tmpdir_obj)."""
    tmpdir = tempfile.TemporaryDirectory(prefix="ctrl-guard-test-")
    tmp_root = Path(tmpdir.name)
    tmp_tools = tmp_root / "tools" / "device"
    tmp_tools.mkdir(parents=True, exist_ok=True)
    for src in TOOLS_DEVICE.glob("*.py"):
        shutil.copy2(src, tmp_tools / src.name)
    # Apply patch inside isolated temp copy if not already applied in repo
    ctrl_text = (tmp_tools / "controller.py").read_text(encoding="utf-8")
    if "POST_PATCH_TOOL_GRACE_SECONDS" not in ctrl_text:
        res = subprocess.run(
            ["git", "apply", "--directory", ".", str(PATCH_FILE)],
            cwd=tmp_root,
            capture_output=True,
            text=True,
        )
        if res.returncode != 0:
            tmpdir.cleanup()
            raise RuntimeError(f"git apply failed in temp copy: {res.stderr} | {res.stdout}")

    # Load isolated modules under unique names so repo modules are never polluted
    orig_sys_path = list(sys.path)
    sys.path.insert(0, str(tmp_tools))
    sys.path.insert(1, str(REPO / "tools"))
    # Clear any cached device modules to ensure imports resolve to tmp_tools
    for mod_name in ("procguard", "policy", "controller", "host_idle_gate"):
        sys.modules.pop(mod_name, None)
    try:
        import policy as policy_mod
        import procguard as procguard_mod
        import controller as controller_mod
    finally:
        sys.path[:] = orig_sys_path
    return controller_mod, procguard_mod, policy_mod, tmpdir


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


class ControllerPreflightOrderTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.controller, cls.procguard, cls.policy, cls._tmpdir = _load_patched_modules()
        cls.Refuse = cls.policy.Refuse
        cls.LiveOps = cls.controller.LiveOps

    @classmethod
    def tearDownClass(cls):
        cls._tmpdir.cleanup()

    def setUp(self):
        self.procguard._RECENT_OWNED_PIDS.clear()

    def _make_ops(self, root):
        journal = _MemoryJournal(root)
        ops = self.LiveOps(journal)
        ops.check_stop = Mock()
        return ops, journal

    def _run_execute_with_live_ops(self, ops, journal, artifact_data):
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
        with patch.object(self.controller, "Artifact", return_value=fake_artifact),              patch.dict(sys.modules, {"serial_worker": fake_serial_worker}):
            return self.controller.execute(plan, artifacts, ops, journal)

    def test_01_pre_patch_external_fastboot_refuses_before_test4(self):
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            ops.command = Mock()
            ops.assert_fastboot = Mock()
            ops.patch = Mock()
            ops.boot = Mock()
            ext = [{"pid": 55555, "exe": "fastboot.exe", "parent": 1000}]
            with patch.object(self.controller, "active_tool_processes", return_value=ext),                  patch.object(ops, "_assert_no_debug_cdc"):
                with self.assertRaisesRegex(self.Refuse, "Another fastboot/xperable process is running"):
                    self._run_execute_with_live_ops(ops, journal, _minimal_artifact_data())
            self.assertEqual(ops.assert_fastboot.call_count, 0)
            self.assertEqual(ops.patch.call_count, 0)
            self.assertEqual(ops.boot.call_count, 0)
            self.assertEqual(ops.command.call_count, 0)
            self.assertEqual(journal.rows[-1]["boot_dispatches"], 0)
            self.assertTrue(any(e["state"] == "PRE_PATCH_TOOL_CONFLICT" for e in journal.events))

    def test_02_pre_patch_external_xperable_refuses_before_test4(self):
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            ops.command = Mock()
            ops.assert_fastboot = Mock()
            ops.patch = Mock()
            ext = [{"pid": 66666, "exe": "xperable.exe", "parent": 1001}]
            with patch.object(self.controller, "active_tool_processes", return_value=ext),                  patch.object(ops, "_assert_no_debug_cdc"):
                with self.assertRaisesRegex(self.Refuse, "Another fastboot/xperable process is running"):
                    self._run_execute_with_live_ops(ops, journal, _minimal_artifact_data())
            self.assertEqual(ops.assert_fastboot.call_count, 0)
            self.assertEqual(ops.patch.call_count, 0)
            self.assertEqual(ops.command.call_count, 0)

    def test_03_pre_patch_debug_cdc_refuses_before_test4(self):
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            ops.command = Mock()
            ops.assert_fastboot = Mock()
            ops.patch = Mock()
            fake_port = SimpleNamespace(vid=0x1209, pid=1)
            fake_list_ports = SimpleNamespace(comports=lambda: [fake_port])
            fake_serial_tools = types.ModuleType("serial.tools")
            fake_serial_tools.list_ports = fake_list_ports
            fake_serial = types.ModuleType("serial")
            fake_serial.tools = fake_serial_tools
            with patch.dict(sys.modules, {"serial": fake_serial, "serial.tools": fake_serial_tools}),                  patch.object(self.controller, "active_tool_processes", return_value=[]):
                with self.assertRaisesRegex(self.Refuse, "Pre-existing debug CDC"):
                    self._run_execute_with_live_ops(ops, journal, _minimal_artifact_data())
            self.assertEqual(ops.assert_fastboot.call_count, 0)
            self.assertEqual(ops.patch.call_count, 0)
            self.assertEqual(ops.command.call_count, 0)

    def test_04_pre_patch_legacy_loop_refuses_before_test4(self):
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            ops.command = Mock(return_value='[{"pid": 7777, "reason": "conflicting_test_or_capture_process"}]')
            ops.assert_fastboot = Mock()
            ops.patch = Mock()
            with patch.object(self.controller, "active_tool_processes", return_value=[]),                  patch.object(ops, "_assert_no_debug_cdc"):
                with self.assertRaisesRegex(self.Refuse, "legacy boot/capture loop"):
                    self._run_execute_with_live_ops(ops, journal, _minimal_artifact_data())
            self.assertEqual(ops.assert_fastboot.call_count, 0)
            self.assertEqual(ops.patch.call_count, 0)
            self.assertEqual(ops.command.call_count, 1)
            self.assertEqual(ops.command.call_args.args[2], "host_process_preflight")

    def test_05_post_test4_transient_xperable_clears_within_grace_and_boots(self):
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            now = [100.0]
            # Transient orphaned xperable.exe clears after 5 polls (0.25s < 2.0s)
            polls = {"n": 0}
            def fake_active():
                polls["n"] += 1
                if polls["n"] <= 5:
                    return [{"pid": 44444, "exe": "xperable.exe", "parent": 33333}]
                return []
            def fake_sleep(sec):
                now[0] += sec
            boot_dir = Path(d) / "cycle-01"
            boot_dir.mkdir()
            art = SimpleNamespace(
                data=_minimal_artifact_data(),
                image=Path(d) / "dummy.img",
                token="0123456789abcdef",
                validate=Mock(),
            )
            fake_serial_worker = types.ModuleType("serial_worker")
            fake_serial_worker.capture_binding = lambda tok: {"stub": tok, "worker_sha256": "b" * 64}
            ops.command = Mock(return_value="OK")
            with patch.object(self.controller, "active_tool_processes", side_effect=fake_active),                  patch.object(ops, "_assert_no_debug_cdc"),                  patch.object(self.controller.time, "monotonic", side_effect=lambda: now[0]),                  patch.object(self.controller.time, "sleep", side_effect=fake_sleep),                  patch.object(self.controller, "OwnedProcess", return_value=Mock()),                  patch.dict(sys.modules, {"serial_worker": fake_serial_worker}):
                try:
                    ops.boot(art, boot_dir)
                finally:
                    ops.close()
            self.assertTrue(ops.boot_attempted)
            self.assertEqual(ops.command.call_count, 1)
            self.assertEqual(ops.command.call_args.args[2], "boot_once")
            cleared = [e for e in journal.events if e["state"] == "PRE_BOOT_TOOL_TEARDOWN_CLEARED"]
            self.assertEqual(len(cleared), 1)
            self.assertAlmostEqual(cleared[0]["elapsed_seconds"], 0.25, places=3)

    def test_06_post_test4_transient_fastboot_clears_near_grace_boundary(self):
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            now = [0.0]
            def fake_active():
                if now[0] < 1.85:
                    return [{"pid": 44445, "exe": "fastboot.EXE", "parent": 33334}]
                return []
            def fake_sleep(sec):
                now[0] += sec
            with patch.object(self.controller, "active_tool_processes", side_effect=fake_active),                  patch.object(self.controller.time, "monotonic", side_effect=lambda: now[0]),                  patch.object(self.controller.time, "sleep", side_effect=fake_sleep):
                ops._assert_no_external_tool_processes(
                    message="Another fastboot/xperable process is running before boot",
                    grace_seconds=self.controller.POST_PATCH_TOOL_GRACE_SECONDS,
                    poll_interval=self.controller.POST_PATCH_TOOL_POLL_SECONDS,
                    event_prefix="PRE_BOOT_TOOL",
                )
            self.assertGreaterEqual(now[0], 1.85)
            self.assertLessEqual(now[0], 2.0)
            self.assertTrue(any(e["state"] == "PRE_BOOT_TOOL_TEARDOWN_CLEARED" for e in journal.events))

    def test_07_post_test4_persistent_external_fastboot_refuses_after_grace(self):
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            now = [10.0]
            ext = [{"pid": 77777, "exe": "fastboot.exe", "parent": 1000}]
            def fake_sleep(sec):
                now[0] += sec
            boot_dir = Path(d) / "cycle-01"
            boot_dir.mkdir()
            art = SimpleNamespace(
                data=_minimal_artifact_data(),
                image=Path(d) / "dummy.img",
                token="0123456789abcdef",
                validate=Mock(),
            )
            ops.command = Mock()
            with patch.object(self.controller, "active_tool_processes", return_value=ext),                  patch.object(ops, "_assert_no_debug_cdc"),                  patch.object(self.controller.time, "monotonic", side_effect=lambda: now[0]),                  patch.object(self.controller.time, "sleep", side_effect=fake_sleep):
                with self.assertRaisesRegex(self.Refuse, "Another fastboot/xperable process is running before boot"):
                    ops.boot(art, boot_dir)
            self.assertFalse(ops.boot_attempted)
            self.assertEqual(ops.command.call_count, 0)
            self.assertGreaterEqual(now[0] - 10.0, 2.0)
            conflicts = [e for e in journal.events if e["state"] == "PRE_BOOT_TOOL_CONFLICT"]
            self.assertEqual(len(conflicts), 1)
            self.assertEqual(conflicts[0]["conflicts"][0]["pid"], 77777)

    def test_08_post_test4_stop_file_aborts_grace_wait_immediately(self):
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            ops.check_stop = Mock(side_effect=self.Refuse("Operator stop requested"))
            ext = [{"pid": 77778, "exe": "fastboot.exe", "parent": 1000}]
            sleep_mock = Mock()
            with patch.object(self.controller, "active_tool_processes", return_value=ext),                  patch.object(self.controller.time, "sleep", sleep_mock):
                with self.assertRaisesRegex(self.Refuse, "Operator stop requested"):
                    ops._assert_no_external_tool_processes(
                        message="Another fastboot/xperable process is running before boot",
                        grace_seconds=2.0,
                        poll_interval=0.05,
                        event_prefix="PRE_BOOT_TOOL",
                    )
            self.assertEqual(sleep_mock.call_count, 0)

    def test_09_self_pid_tree_direct_and_grandchild_excluded(self):
        self_pid = 90000
        entries = [
            {"pid": self_pid, "parent": 1000, "exe": "python.exe", "threads": 4},
            {"pid": 90001, "parent": self_pid, "exe": "fastboot.EXE", "threads": 0},
            {"pid": 90002, "parent": self_pid, "exe": "bash.exe", "threads": 1},
            {"pid": 90003, "parent": 90002, "exe": "xperable.exe", "threads": 0},
            {"pid": 88888, "parent": 2000, "exe": "fastboot.exe", "threads": 2},
        ]
        external = self.procguard.filter_external_tool_processes(entries, self_pid=self_pid)
        self.assertEqual([r["pid"] for r in external], [88888])

    def test_10_orphaned_grandchild_via_recent_owned_pid_excluded(self):
        self_pid = 90000
        # bash.exe (pid 90002) already exited and disappeared from snapshot,
        # but was recorded in recent_owned_pids() when OwnedProcess spawned it.
        self.procguard.record_owned_pid(90002, now=50.0)
        entries = [
            {"pid": self_pid, "parent": 1000, "exe": "python.exe", "threads": 4},
            {"pid": 90003, "parent": 90002, "exe": "xperable.exe", "threads": 0},
            {"pid": 88889, "parent": 2001, "exe": "xperable.exe", "threads": 1},
        ]
        tracked = self.procguard.recent_owned_pids(now=51.0)
        external = self.procguard.filter_external_tool_processes(entries, self_pid=self_pid, owned_pids=tracked)
        self.assertEqual([r["pid"] for r in external], [88889])

    def test_11_recent_owned_pid_ttl_expiry_and_cycle_safety(self):
        self.procguard.record_owned_pid(42424, now=10.0)
        self.assertIn(42424, self.procguard.recent_owned_pids(now=20.0))
        self.assertNotIn(42424, self.procguard.recent_owned_pids(now=30.0))
        # Cycle in parent map must not hang
        entries = [
            {"pid": 111, "parent": 222, "exe": "fastboot.exe"},
            {"pid": 222, "parent": 111, "exe": "bash.exe"},
        ]
        external = self.procguard.filter_external_tool_processes(entries, self_pid=99999)
        self.assertEqual([r["pid"] for r in external], [111])

    def test_12_preflight_order_single_powershell_and_direct_patch_compat(self):
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            calls = []
            def fake_cmd(argv, timeout=15, label="command"):
                calls.append(label)
                if label == "host_process_preflight":
                    return "[]"
                if label == "patch":
                    return "LinuxLoader patched successfully\nVerifiedBootDxe patched successfully\n"
                return ""
            ops.command = fake_cmd
            with patch("sony_usb_guard.validate_inputs"),                  patch.object(self.controller, "active_tool_processes", return_value=[]),                  patch.object(ops, "_assert_no_debug_cdc"):
                ops.preflight_before_patch()
                ops.patch()
            # PowerShell host_process_preflight runs ONCE before patch, not twice
            self.assertEqual(calls, ["host_process_preflight", "patch"])

            # Direct ops.patch() without prior preflight_before_patch() still runs preflight
            calls.clear()
            with patch("sony_usb_guard.validate_inputs"),                  patch.object(self.controller, "active_tool_processes", return_value=[]):
                ops.patch()
            self.assertEqual(calls, ["host_process_preflight", "patch"])

    def test_13_existing_test_current_transport_passes_on_patched_tree(self):
        # Load and run tools/device/test_current_transport.py against the patched modules
        tmp_tools = Path(self._tmpdir.name) / "tools" / "device"
        spec = importlib.util.spec_from_file_location(
            "patched_test_current_transport",
            tmp_tools / "test_current_transport.py",
        )
        mod = importlib.util.module_from_spec(spec)
        orig_path = list(sys.path)
        sys.path.insert(0, str(tmp_tools))
        sys.modules["controller"] = self.controller
        sys.modules["procguard"] = self.procguard
        sys.modules["policy"] = self.policy
        try:
            spec.loader.exec_module(mod)
            suite = unittest.defaultTestLoader.loadTestsFromModule(mod)
            result = unittest.TestResult()
            suite.run(result)
            self.assertTrue(result.wasSuccessful(), f"failures={result.failures} errors={result.errors}")
            self.assertGreaterEqual(result.testsRun, 7)
        finally:
            sys.path[:] = orig_path

    def test_14_request_reset_prefers_bound_session_and_falls_back_to_token(self):
        tok = "0123456789abcdef"
        sess = "fedcba9876543210"
        # Case A: session observed from LIVE line -> sends fastboot <session>
        with tempfile.TemporaryDirectory() as d:
            ops, journal = self._make_ops(d)
            ops.directory = Path(d)
            ops.capture_process = SimpleNamespace(process=SimpleNamespace(poll=lambda: None))
            art = SimpleNamespace(token=tok)
            ops._observe_session_line(
                tok, f"SWEET LOOP LIVE proto=1 token={tok} session={sess} mode=graceful pon=0x06"
            )
            self.assertEqual(ops.bound_session, sess)
            self.assertTrue(any(e["state"] == "SESSION_BOUND" and e["session"] == sess for e in journal.events))
            ops.request_reset(art)
            cmds = [json.loads(line)["command"] for line in (Path(d) / "serial-commands.jsonl").read_text().splitlines()]
            self.assertEqual(cmds, [f"fastboot {sess}"])

        # Case B: session loaded from serial-events.jsonl -> sends fastboot <session>
        with tempfile.TemporaryDirectory() as d:
            ops, _ = self._make_ops(d)
            ops.directory = Path(d)
            ops.capture_process = SimpleNamespace(process=SimpleNamespace(poll=lambda: None))
            (Path(d) / "serial-events.jsonl").write_text(
                json.dumps({"event": "session_bound", "token": tok, "session": sess}) + "\n",
                encoding="utf-8",
            )
            ops.request_reset(SimpleNamespace(token=tok))
            cmds = [json.loads(line)["command"] for line in (Path(d) / "serial-commands.jsonl").read_text().splitlines()]
            self.assertEqual(cmds, [f"fastboot {sess}"])

        # Case C: legacy kernel without session= -> falls back to fastboot <token>
        with tempfile.TemporaryDirectory() as d:
            ops, _ = self._make_ops(d)
            ops.directory = Path(d)
            ops.capture_process = SimpleNamespace(process=SimpleNamespace(poll=lambda: None))
            ops.request_reset(SimpleNamespace(token=tok))
            cmds = [json.loads(line)["command"] for line in (Path(d) / "serial-commands.jsonl").read_text().splitlines()]
            self.assertEqual(cmds, [f"fastboot {tok}"])

    def test_15_wait_return_validates_ack_session_and_rejects_session_mismatch(self):
        tok = "0123456789abcdef"
        sess = "fedcba9876543210"
        wrong_sess = "aaaaaaaaaaaaaaaa"
        art = SimpleNamespace(token=tok)

        # Case A: valid session ACK + stable fastboot -> (True, True)
        with tempfile.TemporaryDirectory() as d:
            ops, _ = self._make_ops(d)
            ops.directory = Path(d)
            ops.bound_session = sess
            (Path(d) / "serial.raw.log").write_text(
                f"SWEET LOOP ACK FASTBOOT token={tok} session={sess} mode=graceful pon=0x06\n",
                encoding="utf-8",
            )
            now = [0.0]
            def fake_sleep(s): now[0] += 5.0
            def fake_cmd(argv, timeout=15, label="command"):
                if label == "return_inventory":
                    return "BH905ND69G\tfastboot\n"
                return "version-bootloader: 1306-5035\n"
            ops.command = fake_cmd
            with patch.object(self.controller.time, "monotonic", side_effect=lambda: now[0]),                  patch.object(self.controller.time, "sleep", side_effect=fake_sleep):
                returned, ack, _ = ops.wait_return(art, 60)
            self.assertTrue(returned)
            self.assertTrue(ack)

        # Case B: ACK with mismatched session -> immediately rejected (False, False)
        with tempfile.TemporaryDirectory() as d:
            ops, _ = self._make_ops(d)
            ops.directory = Path(d)
            ops.bound_session = sess
            (Path(d) / "serial.raw.log").write_text(
                f"SWEET LOOP ACK FASTBOOT token={tok} session={wrong_sess} mode=graceful pon=0x06\n",
                encoding="utf-8",
            )
            ops.command = Mock()
            returned, ack, _ = ops.wait_return(art, 10)
            self.assertFalse(returned)
            self.assertFalse(ack)
            self.assertEqual(ops.command.call_count, 0)

        # Case C: ACK missing session when session was bound -> immediately rejected (False, False)
        with tempfile.TemporaryDirectory() as d:
            ops, _ = self._make_ops(d)
            ops.directory = Path(d)
            ops.bound_session = sess
            (Path(d) / "serial.raw.log").write_text(
                f"SWEET LOOP ACK FASTBOOT token={tok} mode=graceful pon=0x06\n",
                encoding="utf-8",
            )
            ops.command = Mock()
            returned, ack, _ = ops.wait_return(art, 10)
            self.assertFalse(returned)
            self.assertFalse(ack)
            self.assertEqual(ops.command.call_count, 0)

        # Case D: SWEET LOOP REJECT reason=session -> immediately rejected (False, False)
        with tempfile.TemporaryDirectory() as d:
            ops, _ = self._make_ops(d)
            ops.directory = Path(d)
            ops.bound_session = sess
            (Path(d) / "serial.raw.log").write_text(
                "SWEET LOOP REJECT reason=session\n",
                encoding="utf-8",
            )
            ops.command = Mock()
            returned, ack, _ = ops.wait_return(art, 10)
            self.assertFalse(returned)
            self.assertFalse(ack)
            self.assertEqual(ops.command.call_count, 0)

        # Case E: legacy kernel (no bound_session) + legacy ACK -> (True, True)
        with tempfile.TemporaryDirectory() as d:
            ops, _ = self._make_ops(d)
            ops.directory = Path(d)
            ops.bound_session = None
            (Path(d) / "serial.raw.log").write_text(
                f"SWEET LOOP ACK FASTBOOT token={tok} mode=graceful pon=0x06\n",
                encoding="utf-8",
            )
            now = [0.0]
            def fake_sleep(s): now[0] += 5.0
            def fake_cmd(argv, timeout=15, label="command"):
                if label == "return_inventory":
                    return "BH905ND69G\tfastboot\n"
                return "version-bootloader: 1306-5035\n"
            ops.command = fake_cmd
            with patch.object(self.controller.time, "monotonic", side_effect=lambda: now[0]),                  patch.object(self.controller.time, "sleep", side_effect=fake_sleep):
                returned, ack, _ = ops.wait_return(art, 60)
            self.assertTrue(returned)
            self.assertTrue(ack)


if __name__ == "__main__":
    unittest.main(verbosity=2)
