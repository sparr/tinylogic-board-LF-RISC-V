#!/bin/sh
# Fetch rawgl (Gregory Montoir's Another World engine; no license given) into src/, and apply
# patches/.
# The game's data is not fetched: put the DOS files (MEMLIST.BIN and BANK01 to BANK0D, or the DOS
# demo's MEMLIST.BIN, DEMO01 and up, and DEMO3.JOY) in data/ (PLAN.md).
set -e
cd "$(dirname "$0")"
COMMIT=049e4ade49543a12414f68a7838a94ec0a6c149d
if [ ! -d src ]; then
    git clone -q https://github.com/cyxx/rawgl src
    git -C src checkout -q "$COMMIT"
    for p in patches/*.patch; do [ -f "$p" ] && git -C src apply "../$p"; done
fi
mkdir -p data
