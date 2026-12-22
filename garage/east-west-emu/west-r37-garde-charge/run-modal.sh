#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); SDK=$(realpath "${1:?SDK copy}"); RT=$(realpath "${2:?runtime}"); COMP=$(realpath "${3:?local-precise generated source}"); P=$(realpath "${4:?out}"); MS=${5:-16000}; STRICT=${6:-0}
(cd "$COMP"; sha256sum -c "$D/COMPENSATED-PINS.sha256")
if [[ ! -e "$P/witness" ]];then
 mkdir -p "$P/witness/probe"
 cp "$D"/{app.c,app.h,fm1.toml,words.tsv} "$P/witness/"
 cp "${MODAL_SOURCE:-$D/modal-probe.c}" "$P/witness/probe/modal-probe.c"
 cp "$COMP"/{west_voice.h,local_math.h,modal.inc,tables.h} "$P/witness/probe/"
 export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" C_INCLUDE_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/include" LIBRARY_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/lib"
 python3 "$SDK/tools/build.py" "$P/witness" > "$P/build.log" 2>&1 || { tail -40 "$P/build.log"; exit 1; }
fi
if [[ "$STRICT" == 1 ]]; then export FM1_STRICT=1; else unset FM1_STRICT; fi
env FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$P/ram.bin" FM1_BENCH_JSON="$P/bench.json" "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$P/witness/build/modalprobe.fwsc" --mhz 240 --bench "$MS" > "$P/emulator.log" 2>&1
