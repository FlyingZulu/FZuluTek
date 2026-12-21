#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); SDK=$(realpath "${1:?SDK coop copy}"); RT=$(realpath "${2:?R15-compatible runtime}"); BASE=$(realpath "${3:?R32 long-stall900 witness}"); P=$(realpath "${4:?out}"); MODE=$5; FAULT=$6; MS=$7; STRICT=${8:-0}
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" C_INCLUDE_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/include" LIBRARY_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/lib"
if [[ ! -e "$P/witness" ]];then
 cp -a "$BASE" "$P/witness"; rm -rf "$P/witness/build"
 if [[ "$MODE" != base ]]; then python3 "$D/prepare.py" "$P/witness" "$MODE" "$FAULT"; fi
 python3 "$SDK/tools/build.py" "$P/witness" > "$P/build.log" 2>&1
fi
if [[ "$STRICT" == 1 ]]; then export FM1_STRICT=1; else unset FM1_STRICT; fi
env FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$P/ram.bin" FM1_BENCH_JSON="$P/bench.json" "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$P/witness/build/boosttest.fwsc" --mhz 240 --bench "$MS" > "$P/emulator.log" 2>&1
