# Sourced by a port's build.sh (README.md): the compilers and flags for the guide's CPU with the
# multiplier, the runtime libraries (built once into ../common/build/), and helpers to link and
# make the board's image. Needs ../elite/fetch.sh run first, for compiler-rt.
#
#   tl_cc file.c -o file.o [flags]      compile C (TL_CFLAGS apply)
#   tl_cxx file.cpp -o file.o [flags]   compile C++ (no exceptions, no RTTI)
#   tl_link out.elf objects...          link with the runtime (TL_LDFLAGS apply)
#   tl_image out.elf image.bin files... the board's image: the program, then a file archive
#   TL_EMU                              the emulator, ../elite/emu/rvemu.c built for this machine
TL_COMMON=$(cd "${TL_COMMON:-$(dirname "$0")/../common}" && pwd)
TL_LAB=$(dirname "$TL_COMMON")
TL_B=$TL_COMMON/build
TL_TARGET="--target=riscv32-unknown-elf -march=rv32i_zmmul -mabi=ilp32"
TL_INC="-isystem $TL_COMMON/rt/include -isystem $(clang -print-resource-dir)/include"
TL_CFLAGS=${TL_CFLAGS:-"-O2"}
TL_LDFLAGS=${TL_LDFLAGS:-}
TL_EMU=$TL_B/rvemu
[ -d "$TL_LAB/elite/compiler-rt" ] || { echo "run ../elite/fetch.sh first (for compiler-rt)" >&2; exit 1; }

tl_cc() { clang $TL_TARGET -ffreestanding -nostdlibinc $TL_INC -ffunction-sections -fdata-sections $TL_CFLAGS -c "$@"; }
tl_cxx() {
    clang++ $TL_TARGET -nostdlibinc -nostdinc++ $TL_INC -ffunction-sections \
        -fdata-sections -fno-exceptions -fno-rtti -fno-threadsafe-statics -std=c++17 $TL_CFLAGS -c "$@"
}

# The runtime, rebuilt when any of its sources is newer than the library.
tl_rt() {
    mkdir -p "$TL_B/obj"
    local stamp=$TL_B/librt.a newer=0 f
    for f in "$TL_COMMON"/rt/*.c "$TL_COMMON"/rt/*.S "$TL_COMMON"/rt/*.cpp "$TL_COMMON"/rt/include/*.h \
             "$TL_COMMON"/rt/include/sys/*.h "$TL_COMMON"/tl/*.c "$TL_COMMON"/tl/*.h "$TL_COMMON/rt.sh"; do
        [ "$f" -nt "$stamp" ] && newer=1
    done
    if [ ! -f "$stamp" ] || [ $newer = 1 ]; then
        local O=$TL_B/obj
        for f in libc malloc stdio math; do
            clang $TL_TARGET -ffreestanding -nostdlibinc $TL_INC -ffunction-sections -fdata-sections -O2 \
                -Wall -c "$TL_COMMON/rt/$f.c" -o "$O/$f.o"
        done
        clang $TL_TARGET -ffreestanding -nostdlibinc $TL_INC -ffunction-sections -fdata-sections -O2 -Wall \
            -c "$TL_COMMON/tl/keys.c" -o "$O/keys.o"
        clang $TL_TARGET -ffreestanding -nostdlibinc $TL_INC -ffunction-sections -fdata-sections -O2 -Wall \
            -c "$TL_COMMON/tl/screen.c" -o "$O/screen.o"
        clang $TL_TARGET -c "$TL_COMMON/rt/setjmp.S" -o "$O/setjmp.o"
        clang $TL_TARGET -c "$TL_COMMON/rt/crt0.S" -o "$TL_B/crt0.o"
        clang $TL_TARGET -c "$TL_LAB/elite/rt/udivsi3.S" -o "$O/udivsi3.o"
        clang++ $TL_TARGET -ffreestanding -nostdlibinc -nostdinc++ $TL_INC -ffunction-sections -fdata-sections \
            -fno-exceptions -fno-rtti -O2 -c "$TL_COMMON/rt/cxxrt.cpp" -o "$O/cxxrt.o"
        # compiler-rt: integer division, 64-bit shifts and counts, and software floating point
        local R=$TL_LAB/elite/compiler-rt/compiler-rt/lib/builtins
        for f in divsi3 modsi3 umodsi3 divdi3 udivdi3 moddi3 umoddi3 udivmoddi4 ashldi3 ashrdi3 lshrdi3 \
                 clzsi2 ctzsi2 clzdi2 ctzdi2 popcountsi2 popcountdi2 bswapsi2 bswapdi2 cmpdi2 ucmpdi2 negdi2 \
                 muldi3 adddf3 subdf3 muldf3 divdf3 negdf2 comparedf2 floatsidf floatunsidf floatdidf \
                 floatundidf fixdfsi fixunsdfsi fixdfdi fixunsdfdi addsf3 subsf3 mulsf3 divsf3 negsf2 \
                 comparesf2 floatsisf floatunsisf floatdisf floatundisf fixsfsi fixunssfsi fixsfdi \
                 fixunssfdi extendsfdf2 truncdfsf2 powidf2 powisf2 fp_mode; do
            clang $TL_TARGET -ffreestanding -nostdlibinc $TL_INC -O2 -w -c "$R/$f.c" -o "$O/crt_$f.o"
        done
        rm -f "$TL_B/librt.a"
        llvm-ar rcs "$TL_B/librt.a" "$O"/*.o
    fi
    [ "$TL_EMU" -nt "$TL_LAB/elite/emu/rvemu.c" ] || \
        cc -O2 -Wall -Wno-misleading-indentation -o "$TL_EMU" "$TL_LAB/elite/emu/rvemu.c"
}

tl_link() {
    local out=$1; shift
    ld.lld -T "$TL_COMMON/rt/link.ld" --gc-sections $TL_LDFLAGS -o "$out" "$TL_B/crt0.o" "$@" \
        --start-group "$TL_B/librt.a" --end-group
    llvm-size -A "$out" | awk '/^\.(text|rodata|data|bss|init_array)/ { printf "%s %d  ", $1, $2 } END { print "" }'
}

tl_image() {
    local elf=$1 img=$2; shift 2
    llvm-objcopy -O binary "$elf" "${img%.bin}.prog"
    python3 "$TL_COMMON/mkimage.py" "$elf" "${img%.bin}.prog" "$img" "$@"
    rm -f "${img%.bin}.prog"
}
