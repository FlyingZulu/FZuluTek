#!/bin/bash
set -euo pipefail
P=$(cd "$(dirname "$0")"&&pwd); D=$(realpath "${1:?original pinned R32 witness/dsp}"); O=$(realpath "${2:?fresh output directory with generated witnesses}")
(cd "$D"; sha256sum -c "$P/FX-PINS.sha256")
for V in nibble-ram byte-ram slice4-ram borrow; do
 G=$O/$V/witness/dsp
 for S in opt san; do
 flags="-O2"; if [ "$S" = san ]; then flags="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie";fi
 { 
 cc $flags -D_POSIX_C_SOURCE=200809L -DPB_REAL=float -DR34_CRC_TEST -I"$D" -I"$P" "$P/crc-test.c" "$G/guard.c" "$D/pb24.c" "$D/modfx.c" -lm -o "$O/crc-$V-$S"
 ASAN_OPTIONS=detect_leaks=0 "$O/crc-$V-$S"
 cc $flags -D_POSIX_C_SOURCE=200809L -DPB_REAL=float -I"$D" -I"$P" "$P/test.c" "$G/guard.c" "$D/pb24.c" "$D/modfx.c" -lm -o "$O/test-$V-$S"
 ASAN_OPTIONS=detect_leaks=0 "$O/test-$V-$S"
 } > "$O/host-$V-$S.log" 2>&1 || { cat "$O/host-$V-$S.log";exit 1; }
 done
done
