#!/bin/sh
# Fetch OpenDUNE (GPL v2) into src/. The game's data is not fetched: put Dune
# II 1.07's files (DUNE.PAK, ENGLISH.PAK, and the others) in data/ (PLAN.md).
set -e
cd "$(dirname "$0")"
COMMIT=5b3905d59e80c85ef0e0e6d8123b9934b0da29ac
if [ ! -d src ]; then
    git clone -q https://github.com/OpenDUNE/OpenDUNE src
    git -C src checkout -q "$COMMIT"
fi
mkdir -p data
