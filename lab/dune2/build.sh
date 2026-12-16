#!/bin/sh
# Build OpenDUNE for the guide's CPU with one Big Memory and the multiplier (PLAN.md), on the
# shared runtime (../common/README.md). Run fetch.sh first, and ../elite/fetch.sh for compiler-rt.
#
#   ./build.sh [NAME] [extra C flags]
#
# NAME (default "game") names the build directory, build/NAME/, which gets:
#   dune2.elf   the program, for the emulator
#   image.bin   the program, then a file archive of platform/opendune.ini and, under DATA/,
#               everything in data/: the file the board loads into its Big Memory at address 0,
#               four bytes a word, low byte first
set -e
cd "$(dirname "$0")"
[ -d src ] || { echo "run fetch.sh first" >&2; exit 1; }
. ../common/rt.sh
NAME=${1:-game}
[ $# -gt 0 ] && shift
B=build/$NAME
mkdir -p "$B/obj"
tl_rt

# OpenDUNE's files as source.list picks them for DOS with no sound drivers, with
# platform/video_tl.c in place of video/video_dos.c and platform/rev.c in place of the generated
# rev.c. DOS makes the timer polled.
GAME="animation audio/driver audio/dsp_none audio/midi_none audio/mt32mpu audio/sound
      codec/format40 codec/format80 config crashlog/crashlog crashlog/crashlog_none cutscene
      explosion file gfx gui/editbox gui/font gui/gui gui/mentat gui/security gui/viewport
      gui/widget gui/widget_click gui/widget_draw house ini inifile input/input input/mouse load
      map object opendune os/endian os/error os/readdir pool/house pool/structure pool/team
      pool/unit save saveload/house saveload/info saveload/map saveload/object saveload/saveload
      saveload/scenario saveload/scriptengine saveload/structure saveload/team saveload/unit
      scenario script/general script/script script/structure script/team script/unit sprites
      string structure table/actioninfo table/animation table/explosion table/houseanimation
      table/houseinfo table/landscapeinfo table/movementtype table/selectiontype table/sound
      table/structureinfo table/teamaction table/tilediff table/unitinfo table/widget
      table/widgetinfo table/windowdesc team tile timer tools unit video/video_fps wsa"
FLAGS="-DDOS -D__THROW= -Isrc/include -I../common/tl $*"
for f in $GAME; do
    o=$B/obj/$(echo "$f" | tr / _).o
    tl_cc $FLAGS -w "src/src/$f.c" -o "$o"
done
tl_cc $FLAGS -iquote src/src/video -Wall platform/video_tl.c -o "$B/obj/video_tl.o"
tl_cc $FLAGS -iquote src/src -w platform/rev.c -o "$B/obj/rev.o"

tl_link "$B/dune2.elf" "$B"/obj/*.o
tl_image "$B/dune2.elf" "$B/image.bin" platform/opendune.ini DATA=data/
