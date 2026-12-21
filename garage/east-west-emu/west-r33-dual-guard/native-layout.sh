#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); TC=$(realpath "${1:?pi32v2 root}"); FX=$(realpath "${2:?copied exact donors}"); OUT=$(realpath "${3:?out}")
"$TC/bin/clang" -target pi32v2 -mcpu=r3 -mfprev1 -O2 -std=c11 -ffreestanding -DPB_REAL=float -I"$TC/include" -I"$FX" -c "$D/layout.c" -o "$OUT/layout.o"
readelf -sW "$OUT/layout.o" | grep 'OBJECT.*probe_'
for s in nibble byte; do
 flags=(); [[ "$s" != byte ]] || flags+=(-DR33_BYTE_CRC)
 "$TC/bin/clang" -target pi32v2 -mcpu=r3 -mfprev1 -O2 -std=c11 -ffreestanding -DPB_REAL=float -ffp-contract=off -I"$TC/include" -I"$FX" "${flags[@]}" -c "$D/guard.c" -o "$OUT/guard-$s.o"
 echo "$s"; readelf -SW "$OUT/guard-$s.o" | grep -E '\.(text|rodata|bss|data)'
done
