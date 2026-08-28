#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
pd_ucsi_tool.py - Direct UCSI mailbox command injection via WMI + WinRing0
============================================================================
Path:
  WMI -> write CTL/MGI/MGO in EC MMIO (0xFED50xxx)
  WinRing0 -> write 0x93 to IO port 0x66 (ECMD trigger)

This is a low-level tool.  Use with caution and only on the target machine.

Usage (admin):
  python pd_ucsi_tool.py status                 # read current UCSI mailbox
  python pd_ucsi_tool.py probe [conn...]        # GET_CONNECTOR_STATUS on connectors
  python pd_ucsi_tool.py set45 <conn> [watts]   # SET_POWER_LEVEL sink cap
"""
import ctypes
import ctypes.wintypes as wt
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uniwill_ec import EcChannel

# ---------------------------------------------------------------------------
# WinRing0 IO port access
# ---------------------------------------------------------------------------
DEV = r"\\.\WinRing0_1_2_0"


def CTL_CODE(dev, func, method, access):
    return (dev << 16) | (access << 14) | (func << 2) | method


IOCTL_READ_PORT_BYTE = CTL_CODE(40000, 0x833, 0, 1)
IOCTL_WRITE_PORT_BYTE = CTL_CODE(40000, 0x836, 0, 2)


class WinRing0:
    def __init__(self):
        self.h = ctypes.WinDLL("kernel32", use_last_error=True).CreateFileW(
            DEV, 0xC0000000, 0, None, 3, 0, None)
        if self.h == -1:
            raise OSError(f"WinRing0 open failed: {ctypes.get_last_error()}")

    def close(self):
        if self.h != -1:
            ctypes.WinDLL("kernel32", use_last_error=True).CloseHandle(self.h)
            self.h = -1

    def read_port(self, port):
        k32 = ctypes.WinDLL("kernel32", use_last_error=True)
        inp = (ctypes.c_uint32 * 1)(port)
        out = ctypes.create_string_buffer(4)
        ret = wt.DWORD()
        ok = k32.DeviceIoControl(self.h, IOCTL_READ_PORT_BYTE,
                                 ctypes.byref(inp), 4, ctypes.byref(out), 4,
                                 ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"read port {port:#x} failed {ctypes.get_last_error()}")
        return out.raw[0]

    def write_port(self, port, val):
        k32 = ctypes.WinDLL("kernel32", use_last_error=True)
        buf = ctypes.create_string_buffer(8)
        (ctypes.c_uint32 * 1).from_buffer(buf)[0] = port
        (ctypes.c_uint8 * 1).from_buffer(buf, 4)[0] = val
        ret = wt.DWORD()
        ok = k32.DeviceIoControl(self.h, IOCTL_WRITE_PORT_BYTE,
                                 ctypes.byref(buf), 8, ctypes.byref(buf), 8,
                                 ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"write port {port:#x} failed {ctypes.get_last_error()}")

    def ecmd_trigger(self, cmd=0x93, timeout=0.5):
        """Wait IBF clear, then write command to EC command port 0x66."""
        t0 = time.time()
        while time.time() - t0 < timeout:
            if not (self.read_port(0x66) & 0x02):
                break
            time.sleep(0.001)
        else:
            raise TimeoutError("EC IBF stuck before ECMD trigger")
        self.write_port(0x66, cmd)
        return True


# ---------------------------------------------------------------------------
# UCSI mailbox addresses (EC MMIO via WMI)
# ---------------------------------------------------------------------------
A_CCI = 0x0EA4
A_CTL = 0x0EA8
A_MGI = 0x0EB0
A_MGO = 0x0EC0


def read_block(ec, addr, n):
    out = bytearray()
    for i in range(n):
        v = ec.read_reg(addr + i)
        if v is None:
            return None
        out.append(v)
        time.sleep(0.003)
    return bytes(out)


def write_block(ec, addr, data):
    for i, b in enumerate(data):
        if not ec.write_reg(addr + i, b):
            return False
        time.sleep(0.003)
    return True


def cci_info(cci):
    v = int.from_bytes(cci, "little") if cci else 0
    ln = (v >> 8) & 0xFF
    flags = []
    if v & (1 << 31):
        flags.append("CMD_COMPLETE")
    if v & (1 << 30):
        flags.append("ERROR")
    if v & (1 << 29):
        flags.append("ACK_COMPLETE")
    if v & (1 << 28):
        flags.append("BUSY")
    if v & (1 << 25):
        flags.append("NOT_SUPPORTED")
    if v & (1 << 26):
        flags.append("CANCEL_COMPLETE")
    if v & (1 << 27):
        flags.append("RESET_COMPLETE")
    conn = (v >> 1) & 0x3F
    return v, ln, flags, conn


def wait_idle(ec, timeout=10.0, interval=0.25):
    t0 = time.time()
    while time.time() - t0 < timeout:
        cci = read_block(ec, A_CCI, 4)
        if cci is None:
            time.sleep(interval)
            continue
        v, ln, flags, conn = cci_info(cci)
        # Idle means no command in flight.  A pending ACK_COMPLETE is normal
        # on this EC and does not block a new command.
        busy = (v & (1 << 31)) or (v & (1 << 30)) or (v & (1 << 28))
        if not busy:
            return True
        time.sleep(interval)
    return False


def ack_cc_ci(ec, wr, command_complete=True, connector_change=False,
              wait_timeout=5.0):
    """Send ACK_CC_CI to clear CCI after a command/event."""
    ctl = bytearray(8)
    ctl[0] = 0x04
    ctl[1] = 0x00
    ctl[2] = (1 if connector_change else 0) | (2 if command_complete else 0)
    print(f"[*] ack ctl={ctl.hex(' ')}")
    if not write_block(ec, A_CTL, bytes(ctl)):
        print("[!] ACK CTL write failed")
        return False
    try:
        wr.ecmd_trigger(0x93)
    except Exception as e:
        print(f"[!] ACK ECMD trigger failed: {e}")
        return False
    t0 = time.time()
    while time.time() - t0 < wait_timeout:
        cci = read_block(ec, A_CCI, 4)
        if cci is None:
            time.sleep(0.25)
            continue
        v, ln, flags, conn = cci_info(cci)
        if v & (1 << 29):  # ACK_COMPLETE
            print(f"[*] ack done cci={cci.hex(' ')}")
            return True
        time.sleep(0.25)
    print("[!] ack timeout")
    return False


def send_ucsi_command(ec, wr, command, connector, data=None,
                      wait_timeout=10.0, poll_interval=0.25):
    """Send a UCSI command through direct mailbox + EC trigger."""
    if not wait_idle(ec, timeout=5.0):
        print("[!] mailbox not idle; abort send")
        return None

    # Build CTL (8 bytes)
    ctl = bytearray(8)
    ctl[0] = command & 0xFF
    ctl[1] = 0  # Data Length; set below if data present
    ctl[2] = connector & 0x7F
    if data is not None:
        ctl[1] = len(data)

    print(f"[*] send cmd=0x{command:02X} conn={connector} ctl={ctl.hex(' ')}")
    if not write_block(ec, A_CTL, bytes(ctl)):
        print("[!] CTL write failed")
        return None

    if data is not None:
        # UCSI message out is MGO (0xEC0) for command data
        if not write_block(ec, A_MGO, data):
            print("[!] MGO write failed")
            return None

    # Trigger EC command via IO port 0x66
    try:
        wr.ecmd_trigger(0x93)
    except Exception as e:
        print(f"[!] ECMD trigger failed: {e}")
        return None

    # Poll for completion
    t0 = time.time()
    while time.time() - t0 < wait_timeout:
        cci = read_block(ec, A_CCI, 4)
        if cci is None:
            time.sleep(poll_interval)
            continue
        v, ln, flags, conn = cci_info(cci)
        if v & (1 << 31) or v & (1 << 30):
            resp = None
            if ln:
                resp = read_block(ec, A_MGI, ln)
            mgo = read_block(ec, A_MGO, 16)
            print(f"[*] complete cci={cci.hex(' ')} v=0x{v:08X} len={ln} "
                  f"flags={','.join(flags) or 'none'}")
            if resp is not None:
                print(f"[*] MGI({ln}B) = {resp.hex(' ')}")
            if mgo is not None:
                print(f"[*] MGO(16B)  = {mgo.hex(' ')}")
            # Clear the completion so we don't wedge the mailbox.
            ack_cc_ci(ec, wr, command_complete=True, connector_change=False)
            return {"cci": cci, "v": v, "len": ln, "flags": flags,
                    "mgi": resp, "mgo": mgo}
        time.sleep(poll_interval)
    print("[!] timeout waiting for command completion")
    return None


def cmd_status(ec, wr):
    print("=== Current UCSI mailbox ===")
    for name, addr, n in [("UVER", 0x0EA0, 2), ("CCI", A_CCI, 4),
                          ("CTL", A_CTL, 8), ("MGI", A_MGI, 16),
                          ("MGO", A_MGO, 16)]:
        b = read_block(ec, addr, n)
        print(f"{name:4s} @0x{addr:04X} = {b.hex(' ') if b else 'read fail'}")
    cci = read_block(ec, A_CCI, 4)
    if cci:
        v, ln, flags, conn = cci_info(cci)
        print(f"decoded: v=0x{v:08X} len={ln} conn_change={conn} flags={flags}")


def cmd_probe(ec, wr, conns):
    for conn in conns:
        print(f"\n=== GET_CONNECTOR_STATUS connector {conn} ===")
        res = send_ucsi_command(ec, wr, 0x12, conn)
        if res:
            # Decode basic fields from response (UCSI connector status)
            b = res["mgi"]
            if b and len(b) >= 16:
                change = int.from_bytes(b[0:2], "little")
                flags = int.from_bytes(b[2:4], "little")
                rdo = int.from_bytes(b[6:10], "little")
                print(f"  change=0x{change:04X} flags=0x{flags:04X} rdo=0x{rdo:08X}")
        time.sleep(0.5)


def cmd_set45(ec, wr, conn, watts=45.0):
    max_power_500mw = int(round(watts * 2))  # 0.5W units
    # SET_POWER_LEVEL command (UCSI 1.2/2.0)
    ctl_val = (0x14
               | (0 << 8)          # DataLength
               | ((conn & 0x7F) << 16)
               | (0 << 23)         # SourceOrSink = 0 (sink)
               | ((max_power_500mw & 0xFF) << 24)
               | (0 << 32))        # UsbTypeCCurrent = PPM default
    ctl = ctl_val.to_bytes(8, "little")
    print(f"[*] SET_POWER_LEVEL conn={conn} max={watts}W "
          f"({max_power_500mw}*0.5W) ctl={ctl.hex(' ')}")
    if not wait_idle(ec, timeout=5.0):
        print("[!] mailbox not idle; abort")
        return None
    if not write_block(ec, A_CTL, ctl):
        print("[!] CTL write failed")
        return None
    try:
        wr.ecmd_trigger(0x93)
    except Exception as e:
        print(f"[!] ECMD trigger failed: {e}")
        return None
    # Poll result
    t0 = time.time()
    while time.time() - t0 < 10.0:
        cci = read_block(ec, A_CCI, 4)
        if cci:
            v, ln, flags, conn2 = cci_info(cci)
            if v & (1 << 31) or v & (1 << 30):
                print(f"[*] result cci={cci.hex(' ')} v=0x{v:08X} "
                      f"flags={','.join(flags) or 'none'} len={ln}")
                if v & (1 << 30):
                    print("[!] CCI ERROR bit set")
                ack_cc_ci(ec, wr, command_complete=True, connector_change=False)
                return {"v": v, "flags": flags}
        time.sleep(0.25)
    print("[!] timeout waiting SET_POWER_LEVEL completion")
    return None


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return
    cmd = sys.argv[1].lower()
    ec = EcChannel()
    wr = WinRing0()
    try:
        if cmd == "status":
            cmd_status(ec, wr)
        elif cmd == "ack":
            # Force-clear CCI (both command-complete and connector-change)
            ok = ack_cc_ci(ec, wr, command_complete=True, connector_change=True)
            print("ack ok" if ok else "ack fail")
        elif cmd == "probe":
            conns = [int(x) for x in sys.argv[2:]] or [1, 2, 3]
            # If a previous injected command left CMD_COMPLETE, clear it first.
            cci = read_block(ec, A_CCI, 4)
            if cci:
                v, ln, flags, conn = cci_info(cci)
                if v & (1 << 31):
                    print("[*] clearing stale CMD_COMPLETE before probe")
                    ack_cc_ci(ec, wr, command_complete=True,
                              connector_change=False)
            cmd_probe(ec, wr, conns)
        elif cmd == "set45":
            if len(sys.argv) < 3:
                print("usage: pd_ucsi_tool.py set45 <conn> [watts]")
                return
            conn = int(sys.argv[2])
            watts = float(sys.argv[3]) if len(sys.argv) > 3 else 45.0
            cmd_set45(ec, wr, conn, watts)
        elif cmd == "raw":
            # raw <cmd_hex> <conn> [data_hex]
            if len(sys.argv) < 4:
                print("usage: pd_ucsi_tool.py raw <cmd_hex> <conn> [data_hex]")
                return
            cmd_code = int(sys.argv[2], 16)
            conn = int(sys.argv[3])
            data = None
            if len(sys.argv) > 4:
                data = bytes.fromhex(sys.argv[4])
            res = send_ucsi_command(ec, wr, cmd_code, conn, data=data)
            if res is None:
                print("(no result)")
            else:
                print(f"raw result: v=0x{res['v']:08X} len={res['len']} "
                      f"flags={res['flags']} mgi={res['mgi'].hex(' ') if res['mgi'] else ''}")
        else:
            print("unknown command:", cmd)
    finally:
        wr.close()


if __name__ == "__main__":
    main()
