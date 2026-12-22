#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); R=$(realpath "$1")
mkdir -p "$D/proofs"
for p in "$R"/*; do
 [[ -f "$p/read.json" && -f "$p/ram.bin" ]] || continue
 name=$(basename "$p")
 python3 "$D/read.py" "$p" > "$D/proofs/$name.json"
 cp "$p/emulator.log" "$D/proofs/$name.emulator.log"
 cp "$p/build.log" "$D/proofs/$name.build.log"
 (cd "$p/witness"; sha256sum app.c) > "$D/proofs/$name.app.sha256"
 (cd "$p/witness/build"; sha256sum *.elf *.fwsc) > "$D/proofs/$name.build.sha256"
done

python3 "$D/audit.py" "$D/proofs" > "$D/proofs/audit.csv"
printf 'variant,status\n' > "$D/proofs/incomplete.csv"
for p in "$R"/*/; do
 [[ -f "$p/read.json" && -f "$p/ram.bin" ]] && continue
 printf '%s,%s\n' "$(basename "$p")" 'NON_QUALIFIE_INCOMPLET' >> "$D/proofs/incomplete.csv"
done
