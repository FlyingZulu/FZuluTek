#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd)
W=$(realpath "$1"); SDK=$(realpath "$2"); RT=$(realpath "$3"); OUT=$(realpath -m "$4"); MODE="$5"; CASE="$6"; MS="$7"
[[ ! -e "$OUT" ]] || { echo "Refuse overwrite $OUT" >&2; exit 1; }
(cd "$SDK"; sha256sum -c "$D/SDK-COOP-CONTENT.sha256" >/dev/null)
(cd "$RT"; sha256sum -c "$D/RUNTIME-PINS.sha256" >/dev/null)
# No change to full SDK guards. No product or flash.
mkdir -p "$OUT"
python3 "$D/prepare.py" "$W" "$OUT/witness" "$CASE" "$MODE"
bash "$D/run-prepared.sh" "$SDK" "$RT" "$OUT" 1 "$MS"
(cd "$OUT/witness"; sha256sum app.c build/*.elf build/*.fwsc) > "$OUT/build.sha256"
if [[ "$MS" == 64000 ]];then
 J="$OUT-jit";test ! -e "$J";mkdir "$J";cp -a "$OUT/witness" "$J/";cp "$OUT/build.log" "$J/"
 (cd "$J/witness";sha256sum app.c build/*.elf build/*.fwsc) > "$J/build.sha256"
 cmp "$OUT/build.sha256" "$J/build.sha256"
 bash "$D/run-prepared.sh" "$SDK" "$RT" "$J" 0 "$MS"
fi
