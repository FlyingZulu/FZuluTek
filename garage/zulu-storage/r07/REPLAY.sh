#!/bin/sh
# R07 reproduction from checked out repository, exact SDK verified by R04 script.
# Local fixture images ONLY. No flash.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SDK=$(realpath "${FM1_SDK:?verified exact fm1-base SDK required}")
OUT=${1:?new output directory}
test ! -e "$OUT"; mkdir -p "$OUT"; OUT=$(realpath "$OUT")
for p in fixed boundary nonperiodic legacy; do
 mkdir -p "$OUT/$p"
 cp -R "$ROOT/../r04/witness" "$OUT/$p/"
 cp "$ROOT/../r04/fixture.c" "$ROOT/../r04/run-profile.sh" "$OUT/$p/"
 if [ "$p" != fixed ]; then (cd "$OUT/$p"; patch -p1 < "$ROOT/boundary.patch"); fi
 if [ "$p" = nonperiodic ]; then (cd "$OUT/$p"; patch -p1 < "$ROOT/nonperiodic.patch"); fi
 if [ "$p" = legacy ]; then sed -i 's/ZB_CAPTURE_HEADER=512/ZB_CAPTURE_HEADER=44/' "$OUT/$p/witness/fm1.toml"; fi
 cc -std=c99 -O2 -DPLAT_HOST -DFF_USE_MKFS=1 -I"$SDK/include" -I"$SDK/lib" -I"$SDK/tests" "$OUT/$p/fixture.c" -o "$OUT/$p/fixture"
 python3 "$SDK/tools/build.py" "$OUT/$p/witness" --host
done
(cd "$OUT/fixed"; sh run-profile.sh short4 4 4ka 1; sh run-profile.sh logical4 4 4ka 0; ZS_DURATION_MS=60000 sh run-profile.sh long2 2 4ka 1; ZS_DURATION_MS=60000 sh run-profile.sh long4 4 4ka 1)
(cd "$OUT/boundary"; sh run-profile.sh short4b 4 4ka 1; sh run-profile.sh logical4b 4 4ka 0; ZS_DURATION_MS=60000 sh run-profile.sh long2b 2 4ka 1; ZS_DURATION_MS=60000 sh run-profile.sh long4b 4 4ka 1)
(cd "$OUT/nonperiodic"; ZS_DURATION_MS=600000 sh run-profile.sh long10m4 4 4ka 1)
(cd "$OUT/legacy"; sh run-profile.sh legacy1 1 '' 1; sh run-profile.sh legacy4 4 '' 0)
mkdir -p "$OUT/fragmented/witness/build/host"
cp "$OUT/nonperiodic/fixture.c" "$OUT/nonperiodic/run-profile.sh" "$OUT/fragmented/"
cp "$OUT/nonperiodic/witness/build/host/boosttest_host" "$OUT/fragmented/witness/build/host/"
(cd "$OUT/fragmented"; patch -p1 < "$ROOT/fragmented.patch")
cc -std=c99 -O2 -DPLAT_HOST -DFF_USE_MKFS=1 -I"$SDK/include" -I"$SDK/lib" -I"$SDK/tests" "$OUT/fragmented/fixture.c" -o "$OUT/fragmented/fixture"
(cd "$OUT/fragmented"; ZS_DURATION_MS=60000 sh run-profile.sh fragmented4 4 4ka 1)
for f in fixed/short4 fixed/long4; do grep -qx 'exit=1' "$OUT/$f-run.log"; done
for f in fixed/logical4 fixed/long2 boundary/short4b boundary/logical4b boundary/long2b boundary/long4b nonperiodic/long10m4 legacy/legacy1 legacy/legacy4 fragmented/fragmented4; do
 grep -qx 'exit=0' "$OUT/$f-run.log"; grep -qx 'fixture errors=0' "$OUT/$f-verify.log"
done
if [ "${ZS_NATIVE:-0}" = 1 ]; then
 : "${JIELI_TOOLCHAIN:?}" "${AC79_SDK:?}"
 export C_INCLUDE_PATH="$JIELI_TOOLCHAIN/pi32v2/include" LIBRARY_PATH="$JIELI_TOOLCHAIN/pi32v2/lib"
 python3 "$SDK/tools/build.py" "$OUT/boundary/witness"
 sha256sum "$OUT/boundary/witness/build/boosttest.fwsc"
fi
