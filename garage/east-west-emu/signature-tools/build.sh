#!/bin/sh
set -eu
base=$(realpath "$1"); here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
for side in east west; do
 dest="$here/build-$side"; mkdir -p "$dest"; for f in app.c app.h tools.c tools.h words.tsv fm1.toml; do cp "$here/$f" "$dest/$f"; done
 if [ "$side" = west ]; then sed -i '1i#define ZULU_WEST 1' "$dest/app.h"; sed -i 's/EAST/WEST/g;s/FM-1_91/FM-1_92/' "$dest/fm1.toml"; fi
 python3 "$base/tools/build.py" "$dest" --host > "$here/$side-host-build.log" 2>&1
 python3 "$base/tools/build.py" "$dest" --no-ble > "$here/$side-target-build.log" 2>&1
done
