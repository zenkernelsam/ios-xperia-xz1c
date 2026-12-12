"""Offline unit tests for LiveOps USB port auto-reset recovery in controller.py."""
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.dont_write_bytecode = True

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))
if str(REPO / "tools") not in sys.path:
    sys.path.insert(1, str(REPO / "tools"))

import controller  # noqa: E402
from policy import Refuse  # noqa: E402


class _MemoryJournal:
    def __init__(self, root):
        self.root = Path(root)
        self.root.mkdir(parents=True, exist_ok=True)
        self.events = []

    def event(self, state, **data):
        self.events.append({"state": state, **data})


class UsbAutoResetTests(unittest.TestCase):
    def setUp(self):
        self.tmpdir = tempfile.TemporaryDirectory(prefix="usb-reset-test-")
        self.journal = _MemoryJournal(self.tmpdir.name)
        self.ops = controller.LiveOps(self.journal)
        self.ops.fastboot = Path("fastboot")
        self.ops.env["LILAC_USB_AUTO_RESET"] = "1"

    def tearDown(self):
        self.tmpdir.cleanup()

    def test_assert_fastboot_recovers_via_scheduled_task(self):
        calls = []

        def fake_command(argv, timeout=15, label="command"):
            calls.append(label)
            if label == "inventory":
                if calls.count("inventory") == 1:
                    raise Refuse("inventory failed: empty")
                return "BH905ND69G\tfastboot\n"
            if label == "health":
                return "version-bootloader: 1306-5035_X_Boot_MSM8998_LA2.0_P_114\n"
            raise AssertionError(f"unexpected label {label}")

        def fake_run_process(argv, cwd=None, timeout=15, env=None):
            if argv[:4] == ["schtasks", "/run", "/tn", "ResetSonyUsbPort"]:
                return 0, "SUCCESS", ""
            if "getvar" in argv:
                return 0, "", "version-bootloader: 1306-5035_X_Boot_MSM8998_LA2.0_P_114\n"
            raise AssertionError(f"unexpected run_process {argv}")

        with patch.object(self.ops, "command", side_effect=fake_command), \
             patch.object(controller, "run_process", side_effect=fake_run_process), \
             patch.object(controller.os, "name", "nt"), \
             patch.object(controller.time, "sleep"):
            self.ops.assert_fastboot()

        states = [e["state"] for e in self.journal.events]
        self.assertIn("USB_PORT_RESET_ATTEMPT", states)
        self.assertIn("USB_PORT_RESET_RECOVERED", states)
        self.assertTrue(self.ops._prepatch_health_verified)

    def test_assert_fastboot_does_not_reset_on_duplicate_sony_rows(self):
        def fake_command(argv, timeout=15, label="command"):
            return "BH905ND69G\tfastboot\nBH905ND69G\tfastboot\n"

        with patch.object(self.ops, "command", side_effect=fake_command), \
             patch.object(controller, "run_process") as run_mock:
            with self.assertRaises(Refuse):
                self.ops.assert_fastboot()
        run_mock.assert_not_called()

    def test_patch_resets_once_and_recovers(self):
        patch_calls = 0

        def fake_command(argv, timeout=15, label="command"):
            nonlocal patch_calls
            if label == "host_process_preflight":
                return "[]"
            if label == "patch":
                patch_calls += 1
                if patch_calls == 1:
                    raise Refuse("patch failed: test4")
                return (
                    "LinuxLoader @ 0x98db7000 patched successfully (usb buff @ 0x97e72000, distance = 0x00f45000)\n"
                    "VerifiedBootDxe @ 0x9b2ee000 patched successfully\n"
                )
            raise AssertionError(f"unexpected label {label}")

        with patch("sony_usb_guard.validate_inputs"), \
             patch.object(self.ops, "_assert_no_external_tool_processes"), \
             patch.object(self.ops, "command", side_effect=fake_command), \
             patch.object(self.ops, "_try_usb_port_reset", return_value=True) as reset_mock:
            self.ops.patch()
        reset_mock.assert_called_once_with("xperable_wedge")
        self.assertEqual(patch_calls, 2)

    def test_auto_reset_disabled_via_env(self):
        self.ops.env["LILAC_USB_AUTO_RESET"] = "0"
        with patch.object(controller, "run_process") as run_mock:
            self.assertFalse(self.ops._try_usb_port_reset("fastboot_wedge"))
        run_mock.assert_not_called()


if __name__ == "__main__":
    unittest.main()
