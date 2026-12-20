#!/bin/sh
# Linux, verified SDK / BSP and recovered R22 toolchain. Never flashes.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SDK=$(realpath "${FM1_SDK:?exact verified fm1-base SDK required}")
OUT=${1:?new local output directory required}
test ! -e "$OUT"; mkdir -p "$OUT"; OUT=$(realpath "$OUT")
cp -R "$ROOT/witness" "$OUT/witness"
cp "$ROOT/fixture.c" "$ROOT/run-profile.sh" "$OUT/"
cc -std=c99 -O2 -DPLAT_HOST -DFF_USE_MKFS=1 -I"$SDK/include" -I"$SDK/lib" -I"$SDK/tests" "$OUT/fixture.c" -o "$OUT/fixture"
cp "$OUT/witness/fm1.toml" "$OUT/aligned.toml"
cp "$OUT/witness/fm1-unpadded.toml" "$OUT/witness/fm1.toml"
python3 "$SDK/tools/build.py" "$OUT/witness" --host
sh "$OUT/run-profile.sh" logical4 4 '' 0
sh "$OUT/run-profile.sh" timed1 1 '' 1
sh "$OUT/run-profile.sh" timed2 2 '' 1
sh "$OUT/run-profile.sh" timed4 4 '' 1
sh "$OUT/run-profile.sh" timed4k4 4 4k 1
cp "$OUT/aligned.toml" "$OUT/witness/fm1.toml"
python3 "$SDK/tools/build.py" "$OUT/witness" --host
sh "$OUT/run-profile.sh" aligned4k2 2 4ka 1
sh "$OUT/run-profile.sh" aligned4k4 4 4ka 1
ZS_DURATION_MS=60000 sh "$OUT/run-profile.sh" aligned-long2 2 4ka 1
for n in logical4 timed1 aligned4k2 aligned-long2; do grep -qx 'exit=0' "$OUT/$n-run.log"; grep -qx 'fixture errors=0' "$OUT/$n-verify.log"; done
for n in timed2 timed4 timed4k4 aligned4k4; do grep -qx 'exit=1' "$OUT/$n-run.log"; done
# Native build only if explicitly asked; use exact recovered compiler and AC79 binaries.
if [ "${ZS_NATIVE:-0}" = 1 ]; then
    : "${JIELI_TOOLCHAIN:?}" "${AC79_SDK:?}"
    export C_INCLUDE_PATH="$JIELI_TOOLCHAIN/pi32v2/include" LIBRARY_PATH="$JIELI_TOOLCHAIN/pi32v2/lib"
    python3 "$SDK/tools/build.py" "$OUT/witness"
    sha256sum "$OUT/witness/build/boosttest.fwsc"
fi
