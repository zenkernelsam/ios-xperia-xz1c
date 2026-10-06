#!/bin/bash
cd /tmp/scn_test
gcc -O2 '/mnt/c/Users/Cisco He/Desktop/Git/Patch/ScannerCore/ScannerCore_Next/packages/scanner_core_engine/native/ppm2png.c' -o ppm2png || exit 1
for f in *.ppm; do
  ./ppm2png "$f" "${f%.ppm}.png"
done
