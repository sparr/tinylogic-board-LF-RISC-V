#!/bin/sh
# Fetch xu4 (GPL v2) as of its last C version into src/. The game's data is
# not fetched: put Ultima IV for DOS's files in data/ (PLAN.md).
set -e
cd "$(dirname "$0")"
COMMIT=85b179b564c08a905e8aed47a0742a3cae2f8589
if [ ! -d src ]; then
    git clone -q https://codeberg.org/xu4/xu4.git src
    git -C src checkout -q "$COMMIT"
fi
mkdir -p data
