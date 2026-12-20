#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
p=$1; burst=$2; budget=$3; stall=$4; phase=$5; slice=$6; ms=$7
mkdir -p "r12/$p"; cp -R r11/compact180long/witness "r12/$p/witness"; rm -rf "r12/$p/witness/build"
python3 r12/burst.py "r12/$p/witness"
python3 r12/urgent.py "r12/$p/witness"
sed -i "1i#define R12_TRIGGER ${8}u" "r12/$p/witness/app.c"
sed -i -e "s/^#define R11_STALL 180u/#define R11_STALL ${stall}u/" -e "s/^#define R11_SLICE 4u/#define R11_SLICE ${slice}u/" -e "1i#define R12_BURST ${burst}u\n#define R12_BUDGET_TICKS ${budget}u\n#define R12_PHASE ${phase}u" "r12/$p/witness/app.c"
bash r12/build-native.sh "r12/$p/witness" > "r12/$p/build.log" 2>&1
FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$(realpath "r12/$p")/ram.bin" FM1_BENCH_JSON="$(realpath "r12/$p")/bench.json" r07/native-tools/fm1-emu-0.6.0-linux-x86_64/fm1-live --fwsc "r12/$p/witness/build/boosttest.fwsc" --mhz 240 --bench "$ms" > "r12/$p/jit.log" 2>&1
