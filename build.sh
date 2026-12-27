#!/bin/bash
# Builds firmware/KITSUNE_v2.17_UV60D.bin. Needs clang, lld and llvm (18), make and Python 3.
set -e
cd "$(dirname "$0")"; T="$PWD/tools"
clang --target=thumbv6m-none-eabi -mcpu=cortex-m0 -mfloat-abi=soft -isystem "$T/include" -ffreestanding -Oz -fomit-frame-pointer -ffunction-sections -c "$T/mini.c" -o "$T/mini.o"
cd source; find . -name '*.o' -delete; find . -name '*.d' -delete
make -j4 CC="$T/cc" LD="$T/cc" AS="$T/cc" OBJCOPY="llvm-objcopy -j .text -j .data" SIZE=llvm-size MY_PYTHON=true f4hwn > ../build.log 2>&1 || { tail -20 ../build.log; exit 1; }
llvm-objcopy -j .text -j .data -O binary f4hwn ../kitsune.bin
cd ..; mkdir -p firmware; python3 tools/pack.py kitsune.bin firmware/KITSUNE_v2.17_UV60D.bin 'KITSUNE v2.17'
