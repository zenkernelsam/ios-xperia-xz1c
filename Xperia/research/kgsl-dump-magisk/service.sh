#!/system/bin/sh
# Runs as root at late_start. Read-only; writes only to /sdcard/kgsl-dump.
(
  sleep 90
  D=/sdcard/kgsl-dump
  mkdir -p "$D"
  exec > "$D/log.txt" 2>&1
  echo "sweet kgsl dump $(date)"
  echo "== id"; id
  echo "== props"
  getprop ro.build.version.release
  getprop ro.product.device
  getprop ro.bootloader

  D0=/sys/kernel/debug/kgsl/kgsl-3d0
  mount -t debugfs none /sys/kernel/debug 2>/dev/null
  echo "== debugfs ls"; ls -l "$D0" 2>&1
  for f in registers mmu dev preempt ringbuffer; do
    if [ -f "$D0/$f" ]; then
      echo "== $f"
      cat "$D0/$f" 2>&1 | head -400
    fi
  done

  echo "== kgsl sysfs"
  for f in gpu_model gpu_busy_percentage devfreq/cur_freq devfreq/max_freq devfreq/governor; do
    echo "-- $f"; cat "/sys/class/kgsl/kgsl-3d0/$f" 2>&1
  done

  echo "== dmesg (kgsl/zap/smmu)"
  dmesg 2>&1 | grep -iE 'kgsl|zap|gpmu|smmu|a5xx|secure|hyp' | tail -250

  echo "== raw GPU regs (devmem)"
  for r in 0x05000043 0x05000f00 0x05000f40 \
           0x05000800 0x05000801 0x05000802 0x05000804 \
           0x05000806 0x05000807 0x05000832 0x05000835 0x05000838 \
           0x05046000 0x05048000 0x05048010 0x05048048; do
    echo -n "$r = "
    busybox devmem "$r" 32 2>&1
  done

  echo "== done"
) &
