#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
p=$1; reader=$2; rec=$3; stall=$4; phase=$5; ms=$6; pressure=$7
mkdir -p "r12/$p"; cp -R r11/compact180long/witness "r12/$p/witness"; rm -rf "r12/$p/witness/build"
python3 r12/resize.py "r12/$p/witness" "$reader" "$rec"
sed -i -e "s/^#define R11_STALL 180u/#define R11_STALL ${stall}u/" -e "s/phase>=900u/phase>=${phase}u/" -e "s/phase<900u+R11_STALL/phase<${phase}u+R11_STALL/" "r12/$p/witness/app.c"
if [[ "$pressure" == 1 ]]; then cp r12/pressure/pressure.h "r12/$p/witness/port/"; python3 r12/pressure.py "r12/$p/witness"; fi
bash r12/build-native.sh "r12/$p/witness" > "r12/$p/build.log" 2>&1
FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$(realpath "r12/$p")/ram.bin" FM1_BENCH_JSON="$(realpath "r12/$p")/bench.json" r07/native-tools/fm1-emu-0.6.0-linux-x86_64/fm1-live --fwsc "r12/$p/witness/build/boosttest.fwsc" --mhz 240 --bench "$ms" > "r12/$p/jit.log" 2>&1
