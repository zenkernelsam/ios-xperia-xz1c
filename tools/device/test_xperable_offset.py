"""Offline unit tests for zero-drift fastboot offset calculation and controller integration."""
import subprocess
import sys
import unittest
from pathlib import Path
from unittest.mock import Mock, patch

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from controller import LiveOps
from policy import Refuse
from xperable_offset import (
    DEFAULT_DISTANCE,
    DEFAULT_OFFSET,
    LINUXLOADER_CODE_OFFSET,
    MAX_DISTANCE,
    MIN_DISTANCE,
    compute_patch_offset,
    offset_from_distance,
    parse_xperable_output,
    resolve_patch_offset,
)


class XperableOffsetTests(unittest.TestCase):
    def test_compute_patch_offset_default_and_drifted(self):
        self.assertEqual(compute_patch_offset(0x9FA00000, 0x9EABB000), DEFAULT_OFFSET)
        self.assertEqual(compute_patch_offset(0x9FA10000, 0x9EABB000), 0xF59880)
        self.assertEqual(compute_patch_offset(0x9F9E0000, 0x9EABB000), 0xF29880)
        self.assertEqual(offset_from_distance(DEFAULT_DISTANCE), DEFAULT_OFFSET)
        self.assertEqual(offset_from_distance(0x00F55000), 0xF59880)

    def test_compute_patch_offset_bounds_and_alignment(self):
        with self.assertRaises(ValueError):
            compute_patch_offset(0x9EABB000, 0x9FA00000)  # LinuxLoader < usb_buff
        with self.assertRaises(ValueError):
            compute_patch_offset(0x9EABB000, 0x9EABB000)  # equal
        with self.assertRaises(ValueError):
            compute_patch_offset(0x9EB00000, 0x9EABB000)  # distance < MIN_DISTANCE
        with self.assertRaises(ValueError):
            compute_patch_offset(0xAEABB000 + 0x1000, 0x9EABB000)  # distance > MAX_DISTANCE
        with self.assertRaises(ValueError):
            compute_patch_offset(0x9FA00100, 0x9EABB000)  # not 4KB aligned
        self.assertEqual(compute_patch_offset(0x9EABB000 + MIN_DISTANCE, 0x9EABB000), MIN_DISTANCE + LINUXLOADER_CODE_OFFSET)
        self.assertEqual(compute_patch_offset(0x9EABB000 + MAX_DISTANCE, 0x9EABB000), MAX_DISTANCE + LINUXLOADER_CODE_OFFSET)

    def test_parse_xperable_test4_and_probe_outputs(self):
        normal = (
            "[+] Got LinuxLoader base addr 0x9fa00000 (0x9fa00000)\n"
            "[+] LinuxLoader @ 0x9fa00000 patched successfully (usb buff @ 0x9eabb000, distance = 0x00f45000)\n"
            "[+] VerifiedBootDxe @ 0x9fb12000 patched successfully\n"
        )
        p = parse_xperable_output(normal)
        self.assertEqual(p["linux_loader"], "0x9fa00000")
        self.assertEqual(p["usb_buff"], "0x9eabb000")
        self.assertEqual(p["distance"], "0x00f45000")
        self.assertEqual(p["computed_offset"], "0xf49880")
        self.assertFalse(p["drifted"])
        self.assertEqual(p["drift_bytes"], 0)

        drifted = "[+] LinuxLoader @ 0x9fa20000 patched successfully (usb buff @ 0x9eabb000, distance = 0x00f65000)\n"
        d = parse_xperable_output(drifted)
        self.assertTrue(d["drifted"])
        self.assertEqual(d["drift_bytes"], 0x20000)
        self.assertEqual(d["computed_offset"], "0xf69880")

        probe2 = "[+] test2 succeeded: distance = 0x00f55000 + 0x48 (offset was 0x00)\n"
        p2 = parse_xperable_output(probe2)
        self.assertEqual(p2["distance"], "0x00f55000")
        self.assertEqual(p2["computed_offset"], "0xf59880")
        self.assertTrue(p2["drifted"])
        self.assertEqual(p2["drift_bytes"], 0x10000)

        kv = "LinuxLoader=0x9fa00000 usb_buff=0x9eaab000"
        pkv = parse_xperable_output(kv)
        self.assertEqual(pkv["computed_offset"], "0xf59880")
        self.assertTrue(pkv["drifted"])

    def test_resolve_patch_offset_modes(self):
        off, meta = resolve_patch_offset(env={})
        self.assertEqual(off, "0xf49880")
        self.assertEqual(meta["mode"], "default")

        off, meta = resolve_patch_offset(env={"LILAC_XPERABLE_OFFSET": "0xf59880"})
        self.assertEqual(off, "0xf59880")
        self.assertEqual(meta["mode"], "override")
        self.assertTrue(meta["drifted"])

        with self.assertRaises(ValueError):
            resolve_patch_offset(env={"LILAC_XPERABLE_OFFSET": "0x1234"})  # unaligned/out of bounds

        off, meta = resolve_patch_offset(
            probe_text="[+] test2 succeeded: distance = 0x00f65000 + 0x10 (offset was 0x00)",
            env={},
        )
        self.assertEqual(off, "0xf69880")
        self.assertEqual(meta["mode"], "dynamic_probe")

    def test_liveops_patch_default_and_auto_probe_offline(self):
        journal = Mock()
        with patch("sony_usb_guard.validate_inputs"), patch("controller.active_tool_processes", return_value=[]):
            ops = LiveOps(journal)
            ops.env = {}
            ops._host_preflight_completed = True
            ops.command = Mock(
                return_value=(
                    "[+] LinuxLoader @ 0x9fa00000 patched successfully (usb buff @ 0x9eabb000, distance = 0x00f45000)\n"
                    "[+] VerifiedBootDxe @ 0x9fb12000 patched successfully\n"
                )
            )
            ops.patch()
            argv = [str(x) for x in ops.command.call_args.args[0]]
            self.assertIn("0xf49880", argv)
            journal.event.assert_called_with(
                "ABL_PATCH_TELEMETRY",
                offset_used="0xf49880",
                resolution_mode="default",
                linux_loader="0x9fa00000",
                usb_buff="0x9eabb000",
                distance="0x00f45000",
                drifted=False,
                drift_bytes=0,
            )

            journal.reset_mock()
            ops = LiveOps(journal)
            ops.env = {"LILAC_XPERABLE_AUTO_PROBE": "1"}
            ops._host_preflight_completed = True
            ops.command = Mock(
                side_effect=[
                    "[+] test2 succeeded: distance = 0x00f55000 + 0x20 (offset was 0x00)\n",
                    "[+] LinuxLoader @ 0x9fa10000 patched successfully (usb buff @ 0x9eabb000, distance = 0x00f55000)\n"
                    "[+] VerifiedBootDxe @ 0x9fb12000 patched successfully\n",
                ]
            )
            ops.patch()
            self.assertEqual(ops.command.call_count, 2)
            second_argv = [str(x) for x in ops.command.call_args_list[1].args[0]]
            self.assertIn("0xf59880", second_argv)

            ops = LiveOps(Mock())
            ops.env = {"LILAC_XPERABLE_OFFSET": "0x5000"}
            ops._host_preflight_completed = True
            ops.command = Mock()
            with self.assertRaises(Refuse):
                ops.patch()
            ops.command.assert_not_called()

    def test_reset_sony_usb_port_ps1_parses_cleanly(self):
        ps1 = HERE / "reset_sony_usb_port.ps1"
        self.assertTrue(ps1.is_file())
        text = ps1.read_text(encoding="utf-8")
        self.assertIn("USB\\VID_0FCE&PID_0DDE\\BH905ND69G", text)
        self.assertIn("IOCTL_USB_HUB_CYCLE_PORT", text)
        self.assertIn("InstallScheduledTask", text)
        self.assertIn("ResetSonyUsbPort", text)
        proc = subprocess.run(
            [
                "powershell",
                "-NoProfile",
                "-NonInteractive",
                "-Command",
                f"$e=$null; [void][System.Management.Automation.Language.Parser]::ParseFile('{ps1}', [ref]$null, [ref]$e); if ($e.Count -gt 0) {{ $e | ForEach-Object {{ Write-Error $_.Message }}; exit 1 }}",
            ],
            capture_output=True,
            text=True,
            timeout=15,
        )
        self.assertEqual(proc.returncode, 0, proc.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
