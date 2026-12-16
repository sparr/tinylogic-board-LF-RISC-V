#!/bin/sh
# Build Frotz's dumb front end (dfrotz) for the guide's CPU with one Big Memory and the multiplier
# (PLAN.md), on the shared runtime (../common/README.md). Run fetch.sh first, and
# ../elite/fetch.sh for compiler-rt.
#
#   ./build.sh [NAME] [extra C flags]
#
# NAME (default "game") names the build directory, build/NAME/, which gets:
#   dfrotz.elf  the program, for the emulator
#   image.bin   the program, then a file archive of the story files in data/: the file the board
#               loads into its Big Memory at address 0, four bytes a word, low byte first
# -DTL_STORY='"zork2.z3"' picks the story (default zork1.z3), -DTL_COLUMNS='"64"' the width.
set -e
cd "$(dirname "$0")"
[ -d src ] || { echo "run fetch.sh first" >&2; exit 1; }
. ../common/rt.sh
NAME=${1:-game}
[ $# -gt 0 ] && shift
B=build/$NAME
mkdir -p "$B/obj"
tl_rt

S=src/src
COMMON="buffer err fastmem files getopt hotkey input main math missing object process quetzal
random redirect screen sound stream table text variable"
DUMB="dblorb dinit dinput doutput dpic"
FLAGS="-Iplatform -I$S/common -I../common/tl $*"
for f in $COMMON; do tl_cc $FLAGS -w "$S/common/$f.c" -o "$B/obj/common_$f.o"; done
for f in $DUMB; do tl_cc $FLAGS -w "$S/dumb/$f.c" -o "$B/obj/dumb_$f.o"; done
tl_cc $FLAGS -Wall platform/tl_dumb.c -o "$B/obj/tl_dumb.o"

tl_link "$B/dfrotz.elf" "$B"/obj/*.o
tl_image "$B/dfrotz.elf" "$B/image.bin" data/
