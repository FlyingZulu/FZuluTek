#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")" && pwd); I=$(realpath "${1:?inputs}"); O=$(realpath "${2:?results}")
W=$I/west; G=$I/generated; F=$I/fly08; N=$I/fly09; T=$I/fly10; X=$I/fx; L=$I/glo
base=(-std=c11 -ffp-contract=off -DR29_CUBIC -DR29_SOFT -DPB_REAL=float -I"$W/pcm-integration" -I"$W/pcm-compact" -I"$W/r26" -I"$W/r28" -I"$W/r30" -I"$G" -I"$F" -I"$F/control" -I"$N" -I"$T" -iquote "$X" -I"$L")
src=("$D/assembly_probe.c" "$W/pcm-integration/west_voice.c" "$G/voice.c" "$G/reader.c" "$W/pcm-compact/zulu_pcm.c" "$W/r28/bank_route.c" "$W/r30/scoped.c" "$W/r30/cadence.c" "$X/pb24.c" "$X/modfx.c" "$N/zulu_fly.c" "$N/r09.c" "$T/r10.c" "$F/control/bridge.c" "$F/control/legacy/morph.c" "$F/control/legacy/reference/raccord.c" "$L/glo_r02.c")
cc "${base[@]}" -O2 -Wall -Wextra -Werror "${src[@]}" -lm -o "$O/probe"
cc "${base[@]}" -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie "${src[@]}" -lm -o "$O/probe-san"
for m in 0 1 2;do time "$O/probe" "$m" 10336 "$O/m$m.raw" > "$O/m$m.log" 2> "$O/m$m.time"; done
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 "$O/probe-san" 2 10336 "$O/san.raw" > "$O/san.log"
sha256sum "$O"/{m0,m1,m2,san}.raw
cmp "$O/m1.raw" "$O/m2.raw"
cmp "$O/m2.raw" "$O/san.raw"
