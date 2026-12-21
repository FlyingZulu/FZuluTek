#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); EMU=$(realpath "${1:?fm1-live 0.6.0}"); BASE=$(realpath "${2:?R32 long-stall900 witness/build}"); OUT=$(realpath "${3:?empty output folder}"); REF=$(realpath "${4:?R32 long-stall900.json}")
# Assert identical R32 firmware and emulator used in R33 (basename map).
python3 - "$D/proofs/strict-long-input.sha256" "$EMU" "$BASE/boosttest.fwsc" <<'PY'
import sys,pathlib,hashlib
expected=pathlib.Path(sys.argv[1]).read_text().splitlines()
for line,fn in zip(expected,sys.argv[2:]):
 assert hashlib.sha256(pathlib.Path(fn).read_bytes()).hexdigest()==line.split()[0],fn
PY
FM1_STRICT=1 FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$OUT/ram.bin" FM1_BENCH_JSON="$OUT/bench.json" "$EMU" --fwsc "$BASE/boosttest.fwsc" --mhz 240 --bench 64000 > "$OUT/emulator.log" 2>&1
python3 "$D/inspect-long.py" "$BASE/boosttest.elf" "$OUT/ram.bin" "$OUT/bench.json" "$REF" > "$OUT/metrics.json"
python3 - "$OUT/metrics.json" <<'PY'
import sys,json
assert json.load(open(sys.argv[1]))['reference_equivalence']
PY
