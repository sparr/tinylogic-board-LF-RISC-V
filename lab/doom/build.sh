#!/bin/sh
# Build Doom8088 for the guide's CPU with one Big Memory and the multiplier (PLAN.md), on the
# shared runtime (../common/README.md). Run fetch.sh first, and ../elite/fetch.sh for compiler-rt.
#
#   ./build.sh [NAME] [extra C flags]
#
# NAME (default "game") names the build directory, build/NAME/, which gets:
#   doom.elf    the program, for the emulator
#   image.bin   the program, then a file archive holding DOOM1.WAD: the file the board loads into
#               its Big Memory at address 0, four bytes a word, low byte first
# Extra flags pick the view, the timing, and the command line, for example:
#   ./build.sh w120 -DVIEWWINDOWWIDTH=120
#   ./build.sh demo120 -DVIEWWINDOWWIDTH=120 '-DDOOM_ARGS="-timedemo","demo3",'
#   ./build.sh frames -DTL_FRAME_TICS       one tic each frame, with no clock device
set -e
cd "$(dirname "$0")"
[ -d doom8088 ] && [ -f wad/DOOM1.WAD ] || { echo "run fetch.sh first" >&2; exit 1; }
# The stack's top at 4 MB: the program, the WAD, and the 640 KB zone fit below it.
TL_LDFLAGS="--defsym=__stack_top=0x00400000 $TL_LDFLAGS"
. ../common/rt.sh
NAME=${1:-game}
[ $# -gt 0 ] && shift
B=build/$NAME
mkdir -p "$B/obj"
tl_rt

# The game: Doom8088's own files, with its VGA mode 13h video (patched for the memory screen) and
# platform/i_tl.c in place of its DOS system, sound, and timer files. -D_M_I386 picks its 32-bit
# code; C_ONLY leaves out its x86 assembly; FLAT_SPAN draws floors and ceilings in one colour.
# platform/dos/ stands in for the DOS headers it includes.
GAME="am_map d_items d_main f_finale f_lib g_game hu_stuff i_vvga13 info m_cheat m_menu m_random
      p_doors p_enemy p_enemy2 p_floor p_inter p_lights p_map p_maputl p_mobj p_plats p_pspr p_setup
      p_sight p_spec p_switch p_telept p_tick p_user r_data r_draw r_plane r_sky r_things s_sound
      sounds st_pal st_stuff tables v_video w_wad wi_lib wi_stuff z_bmallo z_zone"
FLAGS="-DTINYLOGIC -D_M_I386 -DC_ONLY -DFLAT_SPAN -Iplatform -Iplatform/dos -Idoom8088 $*"
for f in $GAME; do tl_cc $FLAGS -w "doom8088/$f.c" -o "$B/obj/$f.o"; done
tl_cc $FLAGS -Wall platform/i_tl.c -o "$B/obj/i_tl.o"

tl_link "$B/doom.elf" "$B"/obj/*.o
tl_image "$B/doom.elf" "$B/image.bin" wad/DOOM1.WAD
