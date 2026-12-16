#!/bin/sh
# Build Simon Tatham's Puzzles, every puzzle in one program, for the guide's CPU with one Big
# Memory and the multiplier (PLAN.md), on the shared runtime (../common/README.md). Run fetch.sh
# first, and ../elite/fetch.sh for compiler-rt. Needs Python with Pillow, and a TrueType font:
# TL_FONT, or else the bold sans serif font fc-match finds.
#
#   ./build.sh [NAME] [extra C flags]
#
# NAME (default "game") names the build directory, build/NAME/, which gets:
#   puzzles.elf  the program, for the emulator
#   image.bin    the program and an empty file archive: the file the board loads into its Big
#                Memory at address 0, four bytes a word, low byte first
set -e
cd "$(dirname "$0")"
[ -d src ] || { echo "run fetch.sh first" >&2; exit 1; }
. ../common/rt.sh
NAME=${1:-game}
[ $# -gt 0 ] && shift
B=build/$NAME
mkdir -p "$B/obj" "$B/gen"
tl_rt

FONT=${TL_FONT:-$(fc-match -f '%{file}' 'sans:bold' 2>/dev/null || true)}
[ -f "$FONT" ] || { echo "set TL_FONT to a TrueType font" >&2; exit 1; }
[ "$B/gen/font.h" -nt mkfont.py ] || python3 mkfont.py "$FONT" "$B/gen/font.h"

# the puzzles as CMakeLists.txt lists them, less the template nullgame
GAMES=$(sed -n 's/^puzzle(\([a-z]*\).*/\1/p' src/CMakeLists.txt | grep -vx nullgame)
for g in $GAMES; do echo "GAME($g)"; done > "$B/gen/generated-games.h"

S=src
CORE="combi divvy draw-poly drawing dsf findloop grid latin laydomino loopgen malloc matching
midend misc penrose penrose-legacy random sort tdq tree234 version hat spectre list"
FLAGS="-DCOMBINED -DNO_TGMATH_H -DTINYLOGIC -I$B/gen -I$S -I../common/tl $*"
for f in $CORE; do tl_cc $FLAGS -w "$S/$f.c" -o "$B/obj/core_$f.o"; done
for g in $GAMES; do tl_cc $FLAGS -w "$S/$g.c" -o "$B/obj/game_$g.o"; done
tl_cc $FLAGS -Wall platform/tl_front.c -o "$B/obj/tl_front.o"

tl_link "$B/puzzles.elf" "$B"/obj/*.o
tl_image "$B/puzzles.elf" "$B/image.bin"
