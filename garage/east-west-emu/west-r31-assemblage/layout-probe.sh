#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); I=$(realpath "${1:?inputs}"); TC=$(realpath "${2:?pi32v2 toolchain}"); O=$(realpath "${3:?output directory}")
W=$I/west; G=$I/generated; F=$I/fly08; N=$I/fly09; T=$I/fly10; X=$I/fx; L=$I/glo
# Derive declarations verbatim from actual probe, no audio code linked.
python3 - "$D/assembly_probe.c" "$O/layout-probe.c" <<'PY'
import pathlib,sys
s=pathlib.Path(sys.argv[1]).read_text()
a=s.index('#include "scoped.h"');b=s.index('static assembly a;')
lines=[x for x in s[a:b].splitlines() if not x.startswith('void west_render_r26(')]
lines+=['unsigned char probe_assembly[sizeof(assembly)];','unsigned char probe_lane[sizeof(lane)];','unsigned char probe_glo[sizeof(control)];','unsigned char probe_west[sizeof(west_voice)];','unsigned char probe_fly[sizeof(zf_state)];','unsigned char probe_pb[sizeof(pb24)];','unsigned char probe_src[sizeof(west_r30_src)];']
pathlib.Path(sys.argv[2]).write_text('\n'.join(lines)+'\n')
PY
"$TC/bin/clang" -target pi32v2 -mcpu=r3 -mfprev1 -O2 -std=c11 -ffreestanding -DPB_REAL=float -I"$TC/include" -I"$W/pcm-integration" -I"$W/pcm-compact" -I"$W/r26" -I"$W/r28" -I"$W/r30" -I"$G" -I"$F" -I"$F/control" -I"$N" -I"$T" -iquote "$X" -I"$L" -c "$O/layout-probe.c" -o "$O/layout-probe.o"
readelf -sW "$O/layout-probe.o" | grep 'OBJECT.*probe_'
