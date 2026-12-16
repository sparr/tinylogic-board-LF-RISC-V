#!/usr/bin/env bash
# Assembles iotest.s and runs it on a copy of a project with the mod in mod/, printing the mod's log.
# Usage: TINYLOGIC_DIR=<install dir> TL_TOOLS=<Tiny Logic tools dir> run.sh <project.tlc> <parts.json>
# parts.json names the board's part ids (see README.md). Needs clang and llvm-objcopy.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
project=${1:?usage: run.sh <project.tlc> <parts.json>}
parts=${2:?usage: run.sh <project.tlc> <parts.json>}
: "${TINYLOGIC_DIR:?set TINYLOGIC_DIR to the game's install directory}"
: "${TL_TOOLS:?set TL_TOOLS to the directory holding run-mod.sh}"
out=$here/build
mkdir -p "$out"
clang --target=riscv32-unknown-elf -march=rv32i -mno-relax -c "$here/iotest.s" -o "$out/iotest.o"
llvm-objcopy -O binary -j .text "$out/iotest.o" "$out/iotest.bin"
python3 - "$out/iotest.bin" "$parts" "$out/config.json" <<'PY'
import json, struct, sys
data = open(sys.argv[1], 'rb').read()
cfg = json.load(open(sys.argv[2]))
cfg['program'] = list(struct.unpack('<%dI' % (len(data) // 4), data))
json.dump({'config': cfg}, open(sys.argv[3], 'w'))
PY
"$TL_TOOLS/run-mod.sh" "$here/mod" "$project" "$out/config.json" > "$out/store.json"
python3 -c 'import json, sys; print("\n".join(json.load(open(sys.argv[1]))["log"]))' "$out/store.json"
