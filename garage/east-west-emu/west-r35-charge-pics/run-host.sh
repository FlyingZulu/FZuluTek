#!/bin/bash
set -euo pipefail
P=$(cd "$(dirname "$0")"&&pwd); R34=$(realpath "${1:?R34 delivery}"); D=$(realpath "${2:?R32 native donor dsp}"); W=$(realpath "${3:?R31 inputs/west}"); O=$(realpath "${4:?output root containing generated witnesses fast4 fast8}")
(cd "$D"; sha256sum -c "$P/FX-PINS.sha256")
(cd "$W"; sha256sum -c "$P/MODAL-PINS.sha256")
for V in fast4 fast8 modal; do
 for S in opt san; do
 flags="-O2"; if [ "$S" = san ]; then flags="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie";fi
 {
 if [ "$V" = modal ];then
  cc $flags -ffp-contract=off -I"$W/pcm-integration" -I"$W/pcm-compact" "$P/modal-probe.c" "$W/pcm-integration/pcm_source.c" "$W/pcm-compact/zulu_pcm.c" -lm -o "$O/modal-$S"
  ASAN_OPTIONS=detect_leaks=0 "$O/modal-$S"
 else
  G="$O/$V/witness/dsp"
  cc $flags -D_POSIX_C_SOURCE=200809L -DPB_REAL=float -DR34_CRC_TEST -I"$D" -I"$R34" "$R34/crc-test.c" "$G/guard.c" "$D/pb24.c" "$D/modfx.c" -lm -o "$O/crc-$V-$S"
  ASAN_OPTIONS=detect_leaks=0 "$O/crc-$V-$S"
  cc $flags -D_POSIX_C_SOURCE=200809L -DPB_REAL=float -I"$D" -I"$R34" "$R34/test.c" "$G/guard.c" "$D/pb24.c" "$D/modfx.c" -lm -o "$O/test-$V-$S"
  ASAN_OPTIONS=detect_leaks=0 "$O/test-$V-$S"
 fi
 } > "$O/host-$V-$S.log" 2>&1 || { cat "$O/host-$V-$S.log";exit 1; }
 done
done
