#!/usr/bin/env python3
"""Build the file the board loads into its Big Memory at address 0 (README.md): the program's
bytes, padded to the address of its __files symbol, then the file archive. Each file is given as
NAME=PATH, or PATH for its own name; a folder adds every file in it, named by its path below it,
under NAME/ when given as NAME=FOLDER.

  mkimage.py program.elf program.bin image.bin [NAME=PATH | PATH | [NAME=]FOLDER ...]

The archive: "TLFS", count, total size, 0, then 64-byte entries (name of up to 55 bytes and a 0,
offset from the archive's start, size), then each file's bytes at a 4-byte boundary."""
import os, struct, subprocess, sys

def symbol(elf, name):
    out = subprocess.run(["llvm-nm", elf], capture_output=True, text=True, check=True).stdout
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] == name:
            return int(parts[0], 16)
    sys.exit(f"mkimage: {elf} has no {name}")

def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    elf, binpath, out = sys.argv[1:4]
    files = []
    for arg in sys.argv[4:]:
        name, _, path = arg.rpartition("=") if "=" in arg else ("", "", arg)
        if os.path.isdir(path):
            for root, _, names in sorted(os.walk(path)):
                for n in sorted(names):
                    full = os.path.join(root, n)
                    rel = os.path.relpath(full, path).replace(os.sep, "/")
                    files.append((name.rstrip("/") + "/" + rel if name else rel, full))
        else:
            files.append((name or os.path.basename(path), path))
    base = symbol(elf, "__files")
    prog = open(binpath, "rb").read()
    if len(prog) > base:
        sys.exit("mkimage: the program runs past __files")
    count = len(files)
    head = 16 + 64 * count
    entries, blobs, at = [], [], (head + 3) & ~3
    for name, path in files:
        data = open(path, "rb").read()
        if len(name.encode()) > 55:
            sys.exit(f"mkimage: the name {name} is longer than 55 bytes")
        entries.append(struct.pack("<56sII", name.encode(), at, len(data)))
        blobs.append((at, data))
        at = (at + len(data) + 3) & ~3
    arc = bytearray(at)
    arc[0:16] = struct.pack("<4sIII", b"TLFS", count, at, 0)
    for i, e in enumerate(entries):
        arc[16 + 64 * i:16 + 64 * (i + 1)] = e
    for off, data in blobs:
        arc[off:off + len(data)] = data
    image = prog + bytes(base - len(prog)) + bytes(arc)
    image += bytes(-len(image) % 4)
    open(out, "wb").write(image)
    print(f"{out}: {len(image)} bytes, {len(image) // 4} words (program {len(prog)}, "
          f"{count} files {at} bytes at {base:#x}, heap from {base + at:#x})")

main()
