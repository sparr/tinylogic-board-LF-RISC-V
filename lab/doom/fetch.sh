#!/bin/sh
# Fetch the sources: Doom8088 (GPL v2) at a fixed commit into doom8088/, with patches/*.patch
# applied, and the shareware DOOM1.WAD that jWadUtil preprocessed for Doom8088, from its VGA
# release, into wad/. Both are gitignored. The WAD's format has not changed between the
# release and the commit.
set -e
cd "$(dirname "$0")"
COMMIT=b3073a2eb2811cd14caba6549694fc3bfcd6dd29
RELEASE=v20260304
if [ ! -d doom8088 ]; then
    git clone -q https://github.com/FrenkelS/Doom8088 doom8088
    git -C doom8088 checkout -q "$COMMIT"
    for p in patches/*.patch; do git -C doom8088 apply "../$p"; done
fi
mkdir -p wad
if [ ! -f wad/DOOM1.WAD ]; then
    curl -sSfL -o wad/vga.zip \
        "https://github.com/FrenkelS/Doom8088/releases/download/$RELEASE/DOOM8088-VGA-$RELEASE.zip"
    unzip -q -o -j wad/vga.zip DOOM1.WAD -d wad
    rm wad/vga.zip
fi
