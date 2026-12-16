#!/bin/sh
# Build and run the runtime's tests in the emulator.
set -e
cd "$(dirname "$0")"
TL_COMMON=.. . ../rt.sh
tl_rt
mkdir -p build
tl_cc -Wall test.c -o build/test.o
tl_link build/test.elf build/test.o
tl_image build/test.elf build/image.bin files
"$TL_EMU" -U 0x400000 -L build/image.bin@0 build/test.elf
