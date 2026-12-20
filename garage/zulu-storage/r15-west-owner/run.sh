#!/bin/bash
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"; I="$ROOT/boost-r15-input"; P="$I/runs/$1"
B="$ROOT/east-boost-r03-input/reconstructed/witness"; RT="$ROOT/east-charge-input/runtime"; SDK="${SDKCOPY:-$ROOT/east-boost-r03-input/sdk-link}"
R14="$ROOT/boost-r14-west-queue"; R13="$ROOT/boost-r14-input/r13"
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" C_INCLUDE_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/include" LIBRARY_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/lib"
# case cap target quantum stall phase duration limit mode steps budget appO2 lean warm
test ! -e "$P";mkdir -p "$P";cp -R "$B" "$P/witness";sed -i 's/^#define R11_STALL 180u/#define R11_STALL 0u/' "$P/witness/app.c"
python3 "$R13/publish/prepare.py" "$P/witness" "$R13/donors" 1 "$5" "$6"
python3 "$R14/prepare14.py" "$P/witness" "$R13/donors" "${FAST:-2}" "$4" "$2" "$3" "$8" 0 1
if [ "$9" -ge 0 ];then python3 "$ROOT/boost-r15-west-owner/prepare15.py" "$P/witness" "$9" "${10}" "${11}";fi
if [ "${12}" = 1 ];then sed -i 's/o2 = \[/o2 = ["app.c",/' "$P/witness/fm1.toml";fi
if [ "${13}" = 1 ];then python3 "$R14/lean_oracle.py" "$P/witness";fi
if [ "${14}" = 1 ];then python3 "$R14/warm_display.py" "$P/witness";fi
if [ "${RAMFIR:-0}" = 1 ];then python3 "$ROOT/boost-r15-west-owner/ramfir.py" "$P/witness";fi
if [ "${HOT:-0}" != 0 ];then python3 "$ROOT/boost-r15-west-owner/hot.py" "$P/witness" "$HOT";fi
if [ "${ALT:-0}" != 0 ];then python3 "$ROOT/boost-r15-west-owner/alternate.py" "$P/witness" "$ALT";fi
if [ "${TRACE:-0}" = 1 ];then python3 "$ROOT/boost-r15-west-owner/trace.py" "$P/witness";fi
if [ "${MASTER:-0}" = 1 ];then python3 "$ROOT/boost-r15-west-owner/master_fixture.py" "$I/west-replay/o2" "$I/donors/r30/golden.sha256" "$P/witness/east";fi
python3 "$SDK/tools/build.py" "$P/witness" > "$P/build.log" 2>&1 || { tail -35 "$P/build.log"; exit 1; }
FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$P/ram.bin" FM1_BENCH_JSON="$P/bench.json" "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$P/witness/build/boosttest.fwsc" --mhz 240 --bench "$7" > "$P/jit.log" 2>&1
python3 "$R13/publish/verify.py" "$P/witness/build/boosttest.elf" "$P/ram.bin" > "$P/verify.json" || echo "rejected R13 guard $1"
echo "FINISHED $1";cat "$P/verify.json"
