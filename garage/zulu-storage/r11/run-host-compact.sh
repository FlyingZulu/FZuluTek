#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
p=$1; capture=$2; ms=$3; frag=$4
S="$(realpath r07/sdk/fm1-base)"
mkdir -p "r11/$p"; cp -R r10/hwest32/witness "r11/$p/witness"; rm -rf "r11/$p/witness/build"
python3 r11/reserve.py "r11/$p/witness"; python3 r11/compact.py "r11/$p/witness"
sed -i '1i#ifndef PLAT_HOST\n#error host-only fixture; use run-compact.sh for native\n#endif' "r11/$p/witness/app.c"
sed -i "1i#define R11_READER_BYTES 24576u\n#define R11_CAPTURE4_BYTES ${capture}u" "r11/$p/witness/port/boost.h"
cp r10/hwest32/run-profile.sh "r11/$p/"
if [[ "$frag" == 1 ]]; then cp r10/hfrag/fixture.c "r11/$p/"; else cp r10/hwest32/fixture.c "r11/$p/"; fi
cc -std=c99 -O2 -DPLAT_HOST -DFF_USE_MKFS=1 -I"$S/include" -I"$S/lib" -I"$S/tests" "r11/$p/fixture.c" -o "r11/$p/fixture"
python3 "$S/tools/build.py" "r11/$p/witness" --host > "r11/$p/build.log" 2>&1
(cd "r11/$p"; ZS_DURATION_MS="$ms" sh run-profile.sh simultaneous4 4 4ka 1 > profile.log)
if [[ "$frag" == 0 && "$ms" == 60000 ]]; then
 (cd "r11/$p"; for n in 1 2; do ZS_DURATION_MS=60000 sh run-profile.sh "tracks$n" "$n" 4ka 1 > "profile$n.log"; done)
fi
