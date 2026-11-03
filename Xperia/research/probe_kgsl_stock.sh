#!/usr/bin/env bash
# Stock-Android kgsl ground truth for lilac — run AFTER enabling USB debugging
# and authorizing this PC. Uses Magisk root when available; otherwise collects
# what a normal shell can read. Read-only; the only device action is an
# optional return to fastboot at the end.
#
# usage: bash research/probe_kgsl_stock.sh [--reboot-fastboot]
set -u
S=BH905ND69G
OUT="${TEMP:-C:/Users/Cisco He/AppData/Local/Temp}/kgsl-stock"
mkdir -p "$OUT"

if ! adb -s "$S" get-state 2>/dev/null | grep -q device; then
	echo "REFUSE: adb device $S not present/authorized (enable USB debugging)"
	exit 1
fi

echo "== identity"
adb -s "$S" shell 'getprop ro.build.version.release; getprop ro.product.device; getprop ro.bootloader; id' \
	> "$OUT/ident.txt" 2>&1
cat "$OUT/ident.txt"

echo "== root check"
ROOT=""
if adb -s "$S" shell 'su -c id' 2>/dev/null | grep -q 'uid=0'; then
	ROOT="su -c"
	echo "magisk root: yes"
else
	echo "magisk root: no (su denied/absent); collecting unprivileged only"
fi

run_root() { # run_root <outfile> <shell command>
	if [ -n "$ROOT" ]; then
		adb -s "$S" exec-out $ROOT "$1" > "$2" 2>&1
	else
		adb -s "$S" exec-out "$1" > "$2" 2>&1
	fi
}

echo "== dmesg (kgsl/zap/smmu)"
run_root 'dmesg' "$OUT/dmesg.txt"
grep -aiE 'kgsl|zap|gpmu|a5xx|smmu|secure|hyp' "$OUT/dmesg.txt" | tail -60 > "$OUT/dmesg-kgsl.txt" 2>/dev/null

echo "== sysfs"
run_root 'ls -l /sys/class/kgsl/kgsl-3d0' "$OUT/sysfs.txt"
for f in gpu_model gpu_busy_percentage devfreq/cur_freq devfreq/max_freq \
	devfreq/min_freq devfreq/governor; do
	echo "== $f"
	adb -s "$S" shell "cat /sys/class/kgsl/kgsl-3d0/$f" 2>&1 | head -5
done > "$OUT/kgsl.txt" 2>&1

echo "== debugfs (root)"
if [ -n "$ROOT" ]; then
	adb -s "$S" shell 'mount -t debugfs none /sys/kernel/debug 2>/dev/null' >/dev/null 2>&1
	run_root 'ls -l /sys/kernel/debug/kgsl/kgsl-3d0' "$OUT/debugfs-ls.txt"
	for f in registers mmu dev preempt ringbuffer; do
		echo "===== $f"
		adb -s "$S" exec-out sh -c "su -c 'cat /sys/kernel/debug/kgsl/kgsl-3d0/$f' 2>/dev/null | head -200" \
			>> "$OUT/debugfs.txt" 2>&1
	done
fi

echo "== SMMU/GMU raw regs (root, devmem if present)"
if [ -n "$ROOT" ]; then
	{
		adb -s "$S" shell 'which devmem busybox' 2>&1
		# CB5 (0x5048d000+) is TZ-owned and was observed to hang HLOS reads
		# (v402/v408); do NOT touch it. CB0/SMR/S2CR/SCR0 are safe.
		for r in 0x5044000 0x5044010 0x5046000 0x5048000 0x504c000 0x05000000 \
			0x5040000 0x5040008 0x5040048 \
			0x5040800 0x5040804 0x5040808 0x504080c \
			0x5040c00 0x5040c04 0x5040c08 0x5040c0c \
			0x5048058 0x05000043 0x05000f00 0x05000f40; do
			echo "== $r"
			adb -s "$S" exec-out sh -c "su -c 'devmem $r 32' 2>&1 || su -c 'busybox devmem $r 32' 2>&1"
		done
	} > "$OUT/regs.txt" 2>&1
fi

echo "== screencap (UI proof; works unprivileged)"
adb -s "$S" exec-out screencap -p > "$OUT/screen.png" 2>/dev/null
file "$OUT/screen.png" 2>/dev/null || ls -la "$OUT/screen.png"

echo "== kgsl key lines"
tail -40 "$OUT/dmesg-kgsl.txt" 2>/dev/null
echo "logs: $OUT"

if [ "${1:-}" = "--reboot-fastboot" ]; then
	echo "== reboot to bootloader"
	if [ -n "$ROOT" ]; then
		adb -s "$S" exec-out $ROOT 'reboot bootloader' >/dev/null 2>&1 || \
			adb -s "$S" reboot bootloader >/dev/null 2>&1
	else
		adb -s "$S" reboot bootloader >/dev/null 2>&1
	fi
	for i in $(seq 1 40); do
		if fastboot devices 2>/dev/null | grep -q "$S"; then
			echo "fastboot restored"; break
		fi
		sleep 1
	done
fi
