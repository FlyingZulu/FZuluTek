#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); ROOT=$(realpath "${1:?R15 root}"); BASE=$(realpath "${2:?R31 witness}"); P=$(realpath "${3:?empty output folder}"); MODE=$4; MS=$5
RT="$ROOT/east-charge-input/runtime"; SDK="$ROOT/boost-r15-input/sdk-coop"
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" C_INCLUDE_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/include" LIBRARY_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/lib"
if [[ ! -e "$P/witness" ]];then
 cp -a "$BASE" "$P/witness"; rm -rf "$P/witness/build"
 python3 "$D/prepare32.py" "$P/witness" "$MODE" "${6:-0}" "${7:-0}" "${8:-900}" "${9:-0}"
 python3 "$SDK/tools/build.py" "$P/witness" > "$P/build.log" 2>&1
fi
FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$P/ram.bin" FM1_BENCH_JSON="$P/bench.json" "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$P/witness/build/boosttest.fwsc" --mhz 240 --bench "$MS" > "$P/jit.log" 2>&1
python3 "$ROOT/boost-r14-input/r13/publish/verify.py" "$P/witness/build/boosttest.elf" "$P/ram.bin" > "$P/verify.json" 2>"$P/verify.err" || true
if [[ "${9:-0}" == 1 ]]; then python3 "$D/inspect32.py" "$ROOT" "$P" --oracle > "$P/metrics.json"; else python3 "$D/inspect32.py" "$ROOT" "$P" > "$P/metrics.json"; fi
