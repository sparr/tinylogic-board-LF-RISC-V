#!/bin/sh
# Fetch Frotz (GPL v2 or later) into src/, and the story files of Zork I, II, and III (MIT, from
# Infocom's source as Microsoft released it) into data/.
set -e
cd "$(dirname "$0")"
FROTZ=042d7bcadc1e2a8090cf737c841d8b7fc14b6eff
if [ ! -d src ]; then
    git clone -q https://gitlab.com/DavidGriffith/frotz.git src
    git -C src checkout -q "$FROTZ"
fi
mkdir -p data
for z in zork1:97b7b3d68c075dd9af7da499c3e9690ada3471fd zork2:3da9661098809788a99cef00f00c865c6c204f96 zork3:3ec9ed412b5f3cafe65d83c727d07db1fe4a86a8; do
    name=${z%%:*} commit=${z#*:}
    [ -f "data/$name.z3" ] || curl -sSfL -o "data/$name.z3" \
        "https://raw.githubusercontent.com/historicalsource/$name/$commit/COMPILED/$name.z3"
done
