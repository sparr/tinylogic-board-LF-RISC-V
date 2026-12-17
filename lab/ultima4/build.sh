#!/bin/sh
# Build xu4 as of 2004-05-07 for the guide's CPU with one Big Memory and the multiplier (PLAN.md), on the shared
# runtime (../common/README.md). Run fetch.sh first, and ../elite/fetch.sh for compiler-rt.
#
#   ./build.sh [NAME] [extra C flags]
#
# NAME (default "game") names the build directory, build/NAME/, which gets:
#   u4.elf      the program, for the emulator
#   image.bin   the program, then a file archive: xu4's conf/ and EGA graphics, the settings
#               (platform/xu4rc as .xu4rc), and the game's files from data/ (ultima4.zip there
#               is unpacked first); the file the board loads into its Big Memory at address 0
set -e
cd "$(dirname "$0")"
[ -d src ] || { echo "run fetch.sh first" >&2; exit 1; }
. ../common/rt.sh
NAME=${1:-game}
[ $# -gt 0 ] && shift
B=build/$NAME
mkdir -p "$B/obj"
tl_rt

# xu4's files, with platform/ in place of SDL, SDL_mixer, libxml2, zlib, and event_sdl.c
GAME="annotation armor camp codex combat death debug direction dngview dungeon error event game io
      image_sdl intro item list location map maploader mapmgr menu monster moongate movement music
      names person player portal rle savegame scale screen screen_sdl settings shrine sound spell
      stats tile tileanim tileset u4 u4_sdl u4file utils vendor weapon xml lzw/hash lzw/lzw
      lzw/u4decode"
FLAGS="-DVERSION=\"1.0cvs\" -Iplatform -I../common/tl -Isrc/src $*"
for f in $GAME; do tl_cc $FLAGS -w "src/src/$f.c" -o "$B/obj/$(echo "$f" | tr / _).o"; done
for f in sdl_tl event_tl minixml unzip_none; do tl_cc $FLAGS -Wall "platform/$f.c" -o "$B/obj/$f.o"; done

tl_link "$B/u4.elf" "$B"/obj/*.o

# The game's files: data/, with any ultima4.zip in it unpacked
rm -rf "$B/data" && mkdir -p "$B/data"
for f in data/*; do
    [ -f "$f" ] || continue
    case "$f" in
    *.zip|*.ZIP) python3 -I -c 'import sys, zipfile, os
z = zipfile.ZipFile(sys.argv[1])
for i in z.infolist():
    if not i.is_dir():
        open(os.path.join(sys.argv[2], os.path.basename(i.filename)), "wb").write(z.read(i))' "$f" "$B/data" ;;
    *) cp "$f" "$B/data/" ;;
    esac
done
tl_image "$B/u4.elf" "$B/image.bin" conf=src/conf graphics/ega=src/graphics/ega .xu4rc=platform/xu4rc "$B/data"
