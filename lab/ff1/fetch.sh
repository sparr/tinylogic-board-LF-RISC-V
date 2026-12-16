#!/bin/sh
# Fetch ff1-recomp (MIT) into src/, with patches/*.patch applied. The game's data is not
# fetched: put a ROM of Final Fantasy (USA) for the NES in data/ (PLAN.md).
set -e
cd "$(dirname "$0")"
COMMIT=0363a853f594625bbb5832f355f6f422e72f05f5
if [ ! -d src ]; then
    git clone -q https://github.com/dr-pepper-408/ff1-recomp src
    git -C src checkout -q "$COMMIT"
    for p in patches/*.patch; do git -C src apply "../$p"; done
fi
mkdir -p data
