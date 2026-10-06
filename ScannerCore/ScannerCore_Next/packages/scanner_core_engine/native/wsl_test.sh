#!/bin/bash
# WSL testbench build+run+png helper. Usage: bash wsl_test.sh [native_dir]
set -e
cd "${1:-$(dirname "$0")}"
T=/tmp/scn_test
mkdir -p "$T"
g++ -O2 -std=c++17 -o "$T/testbench" testbench.cpp scanner_core.cpp detect.cpp \
    warp.cpp planarize.cpp shadow.cpp enhance.cpp noisecrop.cpp rotation.cpp inpaint.cpp -lpthread
gcc -O2 -o "$T/ppm2png" ppm2png.c
"$T/testbench"
for f in "$T"/*.ppm; do
  "$T/ppm2png" "$f" "${f%.ppm}.png" >/dev/null
done
cp "$T"/*.png .
echo "PNGs copied to native/"
