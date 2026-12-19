#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
R34=$(realpath "${1:?R34 source}")
R33=$(realpath "${2:?R33 archive extracted}")
R25=$(realpath "${3:?R25 archive}")
OUT=$(realpath "${4:?output dir}")
mkdir -p "$OUT/raw"
(cd "$R34"; sha256sum -c "$HERE/r34-donors.sha256")
(cd "$R33/diagnostic/dsp"; sha256sum -c "$HERE/r33-c-donors.sha256")
(cd "$R33/host-source";sha256sum -c "$R34/donors.sha256")
python3 "$HERE/prepare.py" "$R25" "$OUT/raw"
node "$HERE/render_ref.cjs" "$R33/host-source" "$OUT/raw"
python3 "$R34/gen_float.py" "$R34/pb24.c" "$OUT/pb24_float.c"
# -iquote rather than -I for SDK diagnostic headers, retain system math/string.
DSP="$R33/diagnostic/dsp"
for mode in double float;do
 real=""; src="$R34/pb24.c"
 if [ "$mode" = float ];then real="-DPB_REAL=float";src="$OUT/pb24_float.c";fi
 cc -std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off $real -iquote "$R34" -iquote "$DSP" "$HERE/render.c" "$src" "$DSP/echo.c" "$DSP/echo_live.c" "$DSP/fv_live.c" -lm -o "$OUT/render-$mode"
done
# retain real catalogue IDs only as isolated selector, not runtime ABI
ids="0:od 1:rat 2:fuzz 3:mojo 4:chorus 5:flanger 6:trem 7:pan 8:bbd 9:tempo 10:ping 11:plate 12:black 13:gate 15:deci 16:crush 19:feed 20:matiere 21:multi 22:espace 23:pulse 24:freeverb 25:echo"
printf 'type,pool_B,real_bytes,block\n' >"$OUT/render.csv"
for item in $ids;do
 id=${item%:*};name=${item#*:}
 for mode in double float;do
  "$OUT/render-$mode" "$id" "$OUT/raw/dry.f32" "$OUT/raw/$name-$mode.f32" 256 >>"$OUT/render.csv"
  "$OUT/render-$mode" "$id" "$OUT/raw/dry.f32" "$OUT/partition.f32" 37 >>"$OUT/render.csv"
  cmp "$OUT/raw/$name-$mode.f32" "$OUT/partition.f32"
 done
done
rm "$OUT/partition.f32"
echo "PASS 46 C renders, block 256 vs 37 bit-identical"
