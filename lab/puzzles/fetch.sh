#!/bin/sh
# Fetch Simon Tatham's Portable Puzzle Collection (MIT) into src/, and apply patches/.
set -e
cd "$(dirname "$0")"
PUZZLES=8291b0109dbc5d67042dea5b280dbb9905466bc1
if [ ! -d src ]; then
    git clone -q https://git.tartarus.org/simon/puzzles.git src
    git -C src checkout -q "$PUZZLES"
    for p in patches/*.patch; do [ -f "$p" ] && git -C src apply "../$p"; done
fi
