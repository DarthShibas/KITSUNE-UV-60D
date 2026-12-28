#!/bin/bash
# Builds the firmware file. Needs clang, lld and llvm (18), make and Python 3.
VERSION=2.20
set -e
cd "$(dirname "$0")"
make -C source clean > /dev/null
make -C source -j4 VERSION=$VERSION > build.log 2>&1 || { tail -20 build.log; exit 1; }
llvm-objcopy -j .text -j .data -O binary source/kitsune kitsune.bin
mkdir -p firmware
python3 tools/pack.py kitsune.bin "firmware/KITSUNE_v${VERSION}_UV60D.bin" "KITSUNE v$VERSION"
