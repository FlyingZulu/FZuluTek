#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); FX=$(realpath "${1:?R32 witness dsp}"); OUT=$(realpath "${2:?output dir}")
(cd "$FX"; sha256sum -c "$D/FX-PINS.sha256")
mkdir -p "$OUT/donors"
cp "$FX"/{pb24.c,pb24.h,modfx.c,modfx.h} "$OUT/donors/"
for mode in O2-nibble O2-byte san-nibble san-byte; do
 flags=(-O2)
 if [[ $mode == san-* ]];then flags=(-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer);fi
 if [[ $mode == *-byte ]];then flags+=(-DR33_BYTE_CRC);fi
 cc -std=c11 -D_POSIX_C_SOURCE=200809L -DPB_REAL=float -ffp-contract=off -Wall -Wextra "${flags[@]}" -I"$OUT/donors" "$D/guard.c" "$D/test.c" "$OUT/donors/pb24.c" "$OUT/donors/modfx.c" -lm -o "$OUT/$mode"
 ASAN_OPTIONS=detect_leaks=0 "$OUT/$mode" | tee "$OUT/$mode.log"
done
