#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); SDK=$(realpath "${1:?SDK copy}"); RT=$(realpath "${2:?runtime}"); BASE=$(realpath "${3:?R35 fast4 witness}"); P=$(realpath "${4:?out}"); PHASE=$5; STALL=$6; MS=$7; STRICT=${8:-0}
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" C_INCLUDE_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/include" LIBRARY_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/lib"
if [[ ! -e "$P/witness" ]];then
 cp -a "$BASE" "$P/witness"; rm -rf "$P/witness/build"
 python3 - "$P/witness/app.c" "$PHASE" "$STALL" <<'PY'
import sys,pathlib
p=pathlib.Path(sys.argv[1]);phase,stall=map(int,sys.argv[2:])
assert phase>=0 and stall>=0 and phase+stall<3000
s=p.read_text();assert s.count('#define R11_STALL 180u')==1 and s.count('phase>=900u && phase<900u+R11_STALL')==1
s=s.replace('#define R11_STALL 180u',f'#define R11_STALL {stall}u').replace('phase>=900u && phase<900u+R11_STALL',f'phase>={phase}u && phase<{phase}u+R11_STALL')
p.write_text(s)
PY
 python3 "$SDK/tools/build.py" "$P/witness" > "$P/build.log" 2>&1
fi
if [[ "$STRICT" == 1 ]]; then export FM1_STRICT=1; else unset FM1_STRICT; fi
env FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$P/ram.bin" FM1_BENCH_JSON="$P/bench.json" "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$P/witness/build/boosttest.fwsc" --mhz 240 --bench "$MS" > "$P/emulator.log" 2>&1
