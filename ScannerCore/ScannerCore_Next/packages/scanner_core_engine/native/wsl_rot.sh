#!/bin/bash
set -e
cd "/mnt/c/Users/Cisco He/Desktop/Git/Patch/ScannerCore/ScannerCore_Next/packages/scanner_core_engine/native"
T=/tmp/scn_test
mkdir -p "$T"
g++ -O2 -std=c++17 -o "$T/testbench" testbench.cpp scanner_core.cpp detect.cpp \
    warp.cpp planarize.cpp shadow.cpp enhance.cpp noisecrop.cpp rotation.cpp inpaint.cpp -lpthread
B=/mnt/c/Users/"Cisco He"/Desktop/Git/Patch/ScannerCore
for f in port_doc port_doc_up land_doc cap_test_exif cap_test_land land_photo; do
  echo "=== $f ==="
  SC_DEBUG_ROT=1 "$T/testbench" --rotation "$B/$f.ppm" 2>&1 | grep -v engine
done
