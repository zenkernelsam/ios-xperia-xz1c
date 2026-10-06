#!/bin/bash
cd /tmp/scn_test || exit 1
gcc -O2 "/mnt/c/Users/Cisco He/Desktop/Git/Patch/ScannerCore/ScannerCore_Next/packages/scanner_core_engine/native/ppm2png.c" -o ppm2png || exit 1
for f in "$@"; do
  ./ppm2png "$f.ppm" "$f.png" && echo "OK $f.png"
done
ls -la *.png 2>/dev/null
