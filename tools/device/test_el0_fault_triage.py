#!/usr/bin/env python3
"""Unit tests for tools/device/el0_fault_triage.py."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from el0_fault_triage import decode_esr_el1, main, triage_log


class TestEl0FaultTriage(unittest.TestCase):
    def test_decode_esr_data_abort_el0(self) -> None:
        # EC=0x24 (Data Abort EL0), IL=1, WnR=1 (write), DFSC=0x07 (Translation L3)
        esr = (0x24 << 26) | (1 << 25) | (1 << 6) | 0x07
        dec = decode_esr_el1(esr)
        self.assertEqual(dec["ec"], "0x24")
        self.assertEqual(dec["ec_name"], "DATA_ABORT_EL0")
        self.assertEqual(dec["fsc"], "0x07")
        self.assertEqual(dec["fsc_name"], "TRANSLATION_L3")
        self.assertTrue(dec["write_not_read"])
        self.assertTrue(dec["il32"])

    def test_lilac_fault_exit_null_deref_and_high_far(self) -> None:
        log = "\n".join(
            [
                "LILAC_FAULT_EXIT p42 SpringBoard sig11 PC1a2b3c4d0 LR1a2b3c400 E92000047 F10 +10000000 bt 1a2b3c100 1a2b3c000",
                "LILAC_FAULT_EXIT p43 backboardd sig11 PC1b0001000 LR1b0000f00 E9200000f F16f004000 +20000000 bt 1b0000e00",
                "ELDEN_FAULT_EXIT p44 PosterBoard sig5 PC1c0002000 LR1c0001f00 Ef2000001 F0 +30000000 bt",
            ]
        )
        rep = triage_log(log)
        self.assertEqual(rep["total_events"], 3)
        self.assertEqual(
            rep["bucket_counts"],
            {"el0_brk_trap": 1, "el0_data_abort": 1, "el0_null_deref": 1},
        )
        self.assertEqual(rep["events"][0]["procname"], "SpringBoard")
        self.assertEqual(rep["events"][0]["backtrace"], ["0x1a2b3c100", "0x1a2b3c000"])
        self.assertEqual(rep["events"][1]["esr_decoded"]["fsc_name"], "PERMISSION_L3")
        self.assertEqual(rep["events"][2]["source_kind"], "elden_fault_exit")

    def test_lilac_fault_reason_and_throw_pairing(self) -> None:
        log = "\n".join(
            [
                "LILAC_FAULT_EXIT p77 AegirPoster sig6 PC180010000 LR18000fff0 E0 F0 +1000 bt 18000fe00",
                "LILAC_FAULT_REASON p77 *** Terminating app due to uncaught exception 'NSInvalidArgumentException', reason: '-[SweetMTLDevice newFence]: unrecognized selector sent to instance'",
                "LILAC_FAULT_THROW p77 LILACTHROW NSInvalidArgumentException",
            ]
        )
        rep = triage_log(log)
        self.assertEqual(rep["total_events"], 1)
        ev = rep["events"][0]
        self.assertEqual(ev["bucket"], "objc_unrecognized_selector")
        self.assertIn("unrecognized selector", ev["reason"])
        self.assertEqual(ev["throw_text"], "LILACTHROW NSInvalidArgumentException")

    def test_sweet_exception_dyld_jetsam_amfi_crash_buckets(self) -> None:
        log = "\n".join(
            [
                '|AegirPoster| SWEET EXCEPTION begin call=1 class=NSException name="NSInvalidArgumentException" observational=1',
                'SWEET EXCEPTION detail call=1 reason="-[SweetMTLTexture foo]: unrecognized selector" observational=1',
                "SWEET METAL missing class=SweetMTLDevice selector=newHeapWithDescriptor: original_exception=1",
                "CRASH AegirPoster reason ns 7 code 0x3: extension check-in timeout",
                "dyld[88]: Library not loaded: /System/Library/Frameworks/Metal.framework/Metal",
                "memorystatus: killing_highwater_process pid 91 [MobileSafari] (highwater 120MB)",
                "AMFI: kill pid=92 FooApp[92] CS_KILL",
                "ESR_EL1=0x82000007 FAR_EL1=0xdeadbeef0000 PC=0xdeadbeef0000 LR=0x100004000",
                "Camera[99] crashed with EXC_BAD_ACCESS",
            ]
        )
        rep = triage_log(log)
        self.assertEqual(rep["total_events"], 8)
        self.assertEqual(rep["bucket_counts"]["objc_unrecognized_selector"], 2)
        self.assertEqual(rep["bucket_counts"]["xpc_extension_timeout"], 1)
        self.assertEqual(rep["bucket_counts"]["dyld_link_failure"], 1)
        self.assertEqual(rep["bucket_counts"]["jetsam_memory_kill"], 1)
        self.assertEqual(rep["bucket_counts"]["codesign_amfi_kill"], 1)
        self.assertEqual(rep["bucket_counts"]["el0_insn_abort"], 1)
        self.assertEqual(rep["bucket_counts"]["posix_signal_crash"], 1)

    def test_token_scoping_ignores_out_of_window_faults(self) -> None:
        tok = "23bf9a41637b1d5f"
        log = "\n".join(
            [
                "dyld[10]: Library not loaded: /before/live.dylib",
                f"SWEET LOOP LIVE proto=1 token={tok}",
                "CRASH AegirPoster reason ns 7 code 0x3: extension check-in timeout",
                f"SWEET LOOP ACK FASTBOOT token={tok}",
                "dyld[11]: Library not loaded: /after/ack.dylib",
            ]
        )
        rep = triage_log(log, token=tok)
        self.assertTrue(rep["scoped_by_token"])
        self.assertEqual(rep["total_events"], 1)
        self.assertEqual(rep["events"][0]["bucket"], "xpc_extension_timeout")
        self.assertEqual(rep["events"][0]["line_no"], 3)

    def test_clean_log_and_cli_output(self) -> None:
        rep = triage_log("SWEET LOOP LIVE proto=1 token=aaaaaaaaaaaaaaaa\nSWEET PERIPH V740B: fgmemif=1\n")
        self.assertEqual(rep["total_events"], 0)
        self.assertEqual(rep["bucket_counts"], {})
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "serial.raw.log"
            out_p = Path(td) / "triage.json"
            log_p.write_text(
                "LILAC_FAULT_EXIT p12 Preferences sig11 PC1000 LR2000 E92000007 F8 +0 bt 2000\n",
                encoding="ascii",
            )
            rc = main(["--log", str(log_p), "--output", str(out_p)])
            self.assertEqual(rc, 0)
            loaded = json.loads(out_p.read_text(encoding="utf-8"))
            self.assertEqual(loaded["total_events"], 1)
            self.assertEqual(loaded["bucket_counts"], {"el0_null_deref": 1})


if __name__ == "__main__":
    unittest.main()
