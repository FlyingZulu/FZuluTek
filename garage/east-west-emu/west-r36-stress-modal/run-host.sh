#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); COMP=$(realpath "${1:?generated local-precise source}"); P=$(realpath "${2:?fresh output}")
(cd "$COMP"; sha256sum -c "$D/COMPENSATED-PINS.sha256")
python3 "$D/prepare-block.py" "$D/modal-probe.c" "$P/block-probe.c"
python3 "$D/fix-chunk.py" "$P/block-probe.c" "$P/block64-unpaired.c" 64 unpaired
python3 "$D/fix-chunk.py" "$P/block-probe.c" "$P/block64-paired.c" 64
for V in modal block block64-unpaired block64-paired; do
 case "$V" in modal) SRC="$D/modal-probe.c";; block) SRC="$P/block-probe.c";; *) SRC="$P/$V.c";;esac
 for S in opt san; do
  flags="-O2"; if [ "$S" = san ];then flags="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie";fi
  cc $flags -std=c11 -D_POSIX_C_SOURCE=200809L -DR36_HOST -ffp-contract=off -I"$COMP" "$SRC" -lm -o "$P/$V-$S"
  ASAN_OPTIONS=detect_leaks=0 "$P/$V-$S" > "$P/$V-$S.log"
 done
done
