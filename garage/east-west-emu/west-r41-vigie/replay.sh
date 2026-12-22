#!/bin/bash
# Isolated diagnostic only. No firmware flash. Source and env pins mandatory.
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd)
W=$(realpath "$1"); SDK=$(realpath "$2"); RT=$(realpath "$3"); OUT=$(realpath -m "$4"); MODE=$5; CASE=$6
python3 "$D/preflight.py" "$SDK" "$RT"
[[ ! -e "$OUT" ]] || { echo "Refuse overwrite $OUT" >&2; exit 1; }
[[ "$CASE" != *-jit ]] || { echo "Start with strict, same-binary JIT after." >&2; exit 1; }
line=$(awk -F, -v n="$CASE" '$1==n{print}' "$D/cases.csv")
[[ -n "$line" ]] || exit 1
IFS=, read -r nm kind blocks phase stall cap rounds slice strict ms <<< "$line"
# Generate before build; reject case/witness pin mismatches.
mkdir -p "$OUT"
python3 "$D/prepare.py" "$W" "$OUT/witness" "$CASE" --mode "$MODE"
bash "$D/run-prepared.sh" "$SDK" "$RT" "$OUT" "$strict" "$ms"
(cd "$OUT/witness"; sha256sum app.c build/*.elf build/*.fwsc) > "$OUT/build.sha256"
if [[ "$CASE" == long-*-strict ]]; then
    JIT="${OUT}-jit"
    [[ ! -e "$JIT" ]] || exit 1
    mkdir "$JIT";cp -a "$OUT/witness" "$JIT/";cp "$OUT/build.log" "$JIT/"
    bash "$D/run-prepared.sh" "$SDK" "$RT" "$JIT" 0 "$ms"
    (cd "$JIT/witness"; sha256sum app.c build/*.elf build/*.fwsc) > "$JIT/build.sha256"
    cmp "$OUT/build.sha256" "$JIT/build.sha256"
fi
