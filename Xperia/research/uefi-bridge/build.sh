#!/usr/bin/env bash
# Build the ABL UEFI-stage probe stub (linked at LinuxLoader code cave 0xE6C28).
set -euo pipefail
cd "$(dirname "$0")"
CC=aarch64-linux-gnu-gcc
OBJCOPY=aarch64-linux-gnu-objcopy
$CC -c abl_stub.S -o abl_stub.o
$CC -nostdlib -Wl,-Ttext=0xe6c28 -Wl,--build-id=none -o abl_stub.elf abl_stub.o
$OBJCOPY -O binary --only-section=.text --change-section-vma .text=0 abl_stub.elf abl_stub.bin
sz=$(stat -c%s abl_stub.bin)
echo "stub size=$sz (cave 0xE6C28..0xE7000 = 984 bytes)"
if [ "$sz" -gt 984 ]; then echo "STUB TOO BIG FOR CAVE"; exit 1; fi
python3 - <<'PY'
import struct
rva = 0x0e6c28 + len(open("abl_stub.bin","rb").read()) - 4
target = 0x28200
disp = target - rva
insn = 0x14000000 | ((disp >> 2) & 0x3ffffff)
b = bytearray(open("abl_stub.bin","rb").read())
b[-4:] = struct.pack("<I", insn)
open("abl_stub.bin","wb").write(b)
# decode back
imm = insn & 0x3ffffff
if imm & 0x2000000: imm -= 0x4000000
print("tail branch rva=%#x insn=%#x target=%#x" % (rva, insn, rva + (imm << 2)))
PY
python3 - <<'PY'
off = (0x0e6c28 - 0x281fc) >> 2
insn = 0x14000000 | (off & 0x3ffffff)
print("hook 0x281FC insn = %#x bytes = %s" % (insn, insn.to_bytes(4, "little").hex()))
off2 = (0x28200 - 0x0e6c28) >> 2
insn2 = 0x14000000 | (off2 & 0x3ffffff)
print("stub tail b 0x28200 = %#x" % insn2)
PY
aarch64-linux-gnu-objdump -d abl_stub.elf | tail -8
