#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); BASE=$(realpath "$1"); SDK=$(realpath "$2"); RT=$(realpath "$3"); R=$(realpath -m "$4"); shift 4
(cd "$BASE"; sha256sum -c "$D/R39-PINS.sha256" >/dev/null)
mkdir -p "$R"
for name in "$@"; do
 line=$(awk -F, -v n="$name" '$1==n{print}' "$D/cases.csv")
 [[ -n "$line" ]] || { echo "Unknown case $name" >&2; exit 1; }
 IFS=, read -r nm kind blocks phase stall cap rounds slice strict ms <<< "$line"
 P="$R/$name"; [[ ! -e "$P" ]] || { echo "Refuse overwrite $P" >&2; exit 1; }; mkdir -p "$P"
 if [[ "$name" == long-*-jit ]]; then
   S="$R/${name%-jit}-strict"; [[ -f "$S/witness/build/boosttest.fwsc" ]] || { echo "Run strict pair first" >&2; exit 1; }
   cp -a "$S/witness" "$P/"; cp "$S/build.log" "$P/"
 else
   python3 "$D/prepare.py" "$BASE" "$P/witness" "$kind" "$blocks" "$phase" "$stall" "$cap" "$rounds" "$slice"
 fi
 bash "$D/run-prepared.sh" "$SDK" "$RT" "$P" "$strict" "$ms"
done
bash "$D/collect.sh" "$R"
