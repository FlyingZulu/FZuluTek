#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); SDK=$(realpath "${1:?SDK copy}"); RT=$(realpath "${2:?runtime}"); BASE=$(realpath "${3:?R37 witness}"); P=$(realpath "${4:?out}"); shift 4
SQ=$1; MQ=$2; POLICY=$3; TRACE=$4; STRICT=$5; MS=${6:-12000}
mkdir -p "$P"
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" C_INCLUDE_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/include" LIBRARY_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/lib"
if [[ ! -e "$P/witness" ]];then
 python3 "$D/prepare.py" "$BASE" "$P/witness" "$SQ" "$MQ" "$POLICY" "$TRACE"
 python3 "$SDK/tools/build.py" "$P/witness" > "$P/build.log" 2>&1 || { tail -50 "$P/build.log"; exit 1; }
fi
if [[ "$STRICT" == 1 ]]; then export FM1_STRICT=1; else unset FM1_STRICT; fi
env FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$P/ram.bin" FM1_BENCH_JSON="$P/bench.json" "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$P/witness/build/boosttest.fwsc" --mhz 240 --bench "$MS" > "$P/emulator.log" 2>&1
python3 "$D/read.py" "$P" > "$P/read.json"
