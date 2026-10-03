#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Local-copy decryption driver for frida-ios-dump.

Upstream dump.py does everything in one shot: it SCPs the whole .app off the
device, dumps decrypted modules into device files, then zips an IPA.  We
already have a byte-identical extraction of the app locally, so this driver
only does the "second half":

  1. stage a working copy of the locally-extracted .app
  2. attach/spawn the target on the device over a *network* frida-server
  3. receive the still-encrypted byte ranges straight out of process memory
     (see dump_local.js) -- nothing is written on the device
  4. splice those bytes into the staged copy, zero every cryptid and drop
     SC_Info, then repackage a TrollStore-style .tipa

Usage:
  dump_local.py -a /path/to/ScannerPro.app -o ScannerPro_8.27.2_砸壳.tipa \
      -F 192.168.64.1:27042 -b com.readdle.Scanner
"""
import os
import sys
import time
import struct
import shutil
import zipfile
import argparse

HERE = os.path.dirname(os.path.abspath(__file__))
AGENT = os.path.join(HERE, "dump_local.js")

MH_MAGIC = 0xfeedface
MH_CIGAM = 0xcefaedfe
MH_MAGIC_64 = 0xfeedfacf
MH_CIGAM_64 = 0xcffaedfe
LC_ENCRYPTION_INFO = 0x21
LC_ENCRYPTION_INFO_64 = 0x2c


def macho_crypt(path):
    """Return (crypt_off, crypt_size, cryptid) for a Mach-O, or None."""
    with open(path, "rb") as f:
        magic = struct.unpack("<I", f.read(4))[0]
    if magic not in (MH_MAGIC, MH_CIGAM, MH_MAGIC_64, MH_CIGAM_64):
        return None
    with open(path, "rb") as f:
        data = f.read()
    is64 = magic in (MH_MAGIC_64, MH_CIGAM_64)
    off = 32 if is64 else 28
    ncmds = struct.unpack_from("<I", data, 16)[0]
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack_from("<II", data, off)
        if cmd in (LC_ENCRYPTION_INFO, LC_ENCRYPTION_INFO_64):
            return (struct.unpack_from("<I", data, off + 8)[0],
                    struct.unpack_from("<I", data, off + 12)[0],
                    struct.unpack_from("<I", data, off + 16)[0])
        off += cmdsize
    return None


def zero_cryptid(path):
    with open(path, "r+b") as f:
        data = bytearray(f.read())
    magic = struct.unpack_from("<I", data, 0)[0]
    if magic not in (MH_MAGIC, MH_CIGAM, MH_MAGIC_64, MH_CIGAM_64):
        return False
    is64 = magic in (MH_MAGIC_64, MH_CIGAM_64)
    off = 32 if is64 else 28
    ncmds = struct.unpack_from("<I", data, 16)[0]
    hit = False
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack_from("<II", data, off)
        if cmd in (LC_ENCRYPTION_INFO, LC_ENCRYPTION_INFO_64):
            if struct.unpack_from("<I", data, off + 16)[0] != 0:
                struct.pack_into("<I", data, off + 16, 0)
                hit = True
        off += cmdsize
    if hit:
        with open(path, "wb") as f:
            f.write(data)
    return hit


def patch_range(path, off, blob):
    with open(path, "r+b") as f:
        f.seek(off)
        f.write(blob)


def collect(dev, session, timeout=180):
    results = []
    done = []

    def on_message(msg, data):
        if msg.get("type") == "error":
            print("  [agent error]", msg.get("description") or msg)
            if msg.get("stack"):
                print(msg["stack"])
            return
        p = msg.get("payload", {})
        if p.get("done"):
            done.append(True)
            return
        blob = bytes(data) if data is not None else None
        print("  module %-46s cryptid=%s off=%-8s size=%-6s bytes=%s" % (
            p.get("name", "?"), p.get("cryptid"),
            p.get("crypt_off"), p.get("crypt_size"),
            len(blob) if blob else 0))
        results.append((p, blob))

    script = session.create_script(open(AGENT, "r").read())
    script.on("message", on_message)
    script.load()
    script.post("go")
    t0 = time.time()
    while not done and time.time() - t0 < timeout:
        time.sleep(0.2)
    if not done:
        print("  [warn] agent timed out")
    return results


def dump_target(dev, target):
    """target: bundle id, or absolute path to an executable to spawn."""
    spawned = False
    if target.startswith("/"):
        pid = dev.spawn([target])
        spawned = True
    else:
        pid = 0
        for a in dev.enumerate_applications():
            if a.identifier == target:
                pid = a.pid
        if pid:
            print("  attaching to running pid", pid)
            session = dev.attach(pid)
            return collect(dev, session), False
        print("  spawning", target)
        pid = dev.spawn([target])
        spawned = True
    session = dev.attach(pid)
    dev.resume(pid)
    try:
        time.sleep(2.0)  # let dyld fault pages / finish FairPlay decryption
        return collect(dev, session), spawned
    finally:
        if spawned:
            try:
                dev.kill(pid)
            except Exception:
                pass


def rel_from_device_path(dev_path, app_name):
    marker = "/" + app_name + "/"
    i = dev_path.find(marker)
    if i == -1:
        return None
    return dev_path[i + len(marker):]


def make_tipa(stage, out):
    if os.path.exists(out):
        os.remove(out)
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for root, _dirs, files in os.walk(stage):
            for fn in files:
                full = os.path.join(root, fn)
                z.write(full, os.path.relpath(full, stage))
    return os.path.getsize(out)


def main():
    ap = argparse.ArgumentParser(description="local-copy decryptor (second half of frida-ios-dump)")
    ap.add_argument("-F", "--frida-host", default="192.168.64.1:27042")
    ap.add_argument("-b", "--bundle", default="com.readdle.Scanner")
    ap.add_argument("-a", "--app", required=True, help="locally extracted .app path")
    ap.add_argument("-o", "--output", required=True, help="output .tipa path")
    ap.add_argument("--stage", default="/tmp/scanpro_stage", help="staging dir (removed first)")
    args = ap.parse_args()

    import frida

    app_dir = os.path.abspath(args.app.rstrip("/"))
    app_name = os.path.basename(app_dir)
    print("app dir :", app_dir)
    print("app name:", app_name)

    # 1. stage a working copy
    if os.path.exists(args.stage):
        shutil.rmtree(args.stage)
    payload = os.path.join(args.stage, "Payload")
    os.makedirs(payload)
    stage_app = os.path.join(payload, app_name)
    print("staging ->", stage_app)
    shutil.copytree(app_dir, stage_app, symlinks=True)

    dev = frida.get_device_manager().add_remote_device(args.frida_host)
    print("frida device:", dev.name, dev.type)

    # 2. dump the main app
    print("=== dumping %s ===" % args.bundle)
    results, _ = dump_target(dev, args.bundle)

    # 3. splice
    print("=== splicing into staged copy ===")
    for p, blob in results:
        if not blob:
            continue
        rel = rel_from_device_path(p["path"], app_name)
        if rel is None:
            print("  ! cannot map device path:", p["path"])
            continue
        local = os.path.join(stage_app, rel)
        if not os.path.exists(local):
            print("  ! missing local file:", local)
            continue
        before = open(local, "rb").read(16 + 0)
        old = macho_crypt(local)
        patch_range(local, p["crypt_off"], blob)
        zero_cryptid(local)
        new = open(local, "rb").read(16 + 0)
        print("  patched %s  off=%s len=%s  crypt(before)=%s" % (
            rel, p["crypt_off"], len(blob), old))

    # 4. zero cryptid on every remaining Mach-O (appex/frameworks) + drop SC_Info
    print("=== finalising staged app ===")
    zeroed, sc_info = 0, 0
    for root, dirs, files in os.walk(stage_app):
        if "SC_Info" in dirs:
            shutil.rmtree(os.path.join(root, "SC_Info"))
            dirs.remove("SC_Info")
            sc_info += 1
        for fn in files:
            fp = os.path.join(root, fn)
            try:
                if zero_cryptid(fp):
                    zeroed += 1
            except Exception:
                pass
    print("  additional cryptid zeroed:", zeroed, " SC_Info removed:", sc_info)

    # 5. package
    print("=== packaging ===")
    size = make_tipa(args.stage, args.output)
    print("wrote %s (%d bytes)" % (args.output, size))

    shutil.rmtree(args.stage)
    print("stage removed")


if __name__ == "__main__":
    main()
