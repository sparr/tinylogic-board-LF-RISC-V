#!/bin/sh
# Build ff1-recomp for the guide's CPU with one Big Memory and the multiplier (PLAN.md), on the
# shared runtime (../common/README.md). Run fetch.sh first, and ../elite/fetch.sh for compiler-rt.
#
#   ./build.sh [NAME] [extra C flags]
#
# NAME (default "game") names the build directory, build/NAME/, which gets:
#   ff1.elf     the program, for the emulator
#   image.bin   the program, then a file archive holding the ROM (the first *.nes in data/, as
#               FinalFantasy.nes): the file the board loads into its Big Memory at address 0
# Extra flags, for example:
#   ./build.sh bench -DTL_NEW -DTL_EVERY_FRAME   no title, one logic frame a picture
set -e
cd "$(dirname "$0")"
[ -d src ] || { echo "run fetch.sh first" >&2; exit 1; }
. ../common/rt.sh
NAME=${1:-game}
[ $# -gt 0 ] && shift
B=build/$NAME
mkdir -p "$B/obj"
tl_rt

# ff1-recomp's SOURCES from CMakeLists.txt, with platform/tl_main.c for main.c, input.c, and
# audio.c
GAME="romdata_storage romdata ppu overworld_map render_overworld game party text ui menu shop title
      ptygen intro lineup story minimap minigame apu music sfx save rom battle battle_draw rng
      screen_fx mapobj btl_core talk sm_map render_sm"
FLAGS="-DTINYLOGIC -Isrc/src -Isrc/data/generated -I../common/tl $*"
for f in $GAME; do tl_cc $FLAGS -w "src/src/$f.c" -o "$B/obj/$f.o"; done
tl_cc $FLAGS -Wall platform/tl_main.c -o "$B/obj/tl_main.o"

tl_link "$B/ff1.elf" "$B"/obj/*.o
ROM=$(ls data/*.nes data/*.NES 2>/dev/null | head -1 || true)
tl_image "$B/ff1.elf" "$B/image.bin" ${ROM:+FinalFantasy.nes="$ROM"}
