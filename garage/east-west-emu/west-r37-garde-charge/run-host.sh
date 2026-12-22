#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); COMP=$(realpath "${1:?generated local-precise source}"); P=$(realpath "${2:?fresh out dir}")
(cd "$COMP";sha256sum -c "$D/COMPENSATED-PINS.sha256")
python3 "$D/prepare-lanes.py" "$D/modal-probe.c" "$P/lanes.c" lanes
python3 "$D/prepare-lanes.py" "$D/modal-probe.c" "$P/inline.c" inline
for n in 128 279;do python3 "$D/prepare-chunk.py" "$P/inline.c" "$P/inline$n.c" "$n";done
for v in base lanes inline inline128 inline279; do
 SRC="$P/$v.c"; [ "$v" = base ] && SRC="$D/modal-probe.c"
 for p in opt san; do
 flags=(-O2); [ "$p" = san ] && flags=(-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie)
 cc "${flags[@]}" -std=c11 -D_POSIX_C_SOURCE=200809L -DR37_HOST -ffp-contract=off -I"$COMP" "$SRC" -lm -o "$P/$v-$p"
 ASAN_OPTIONS=detect_leaks=0 "$P/$v-$p" > "$P/$v-$p.log"
 done
done
