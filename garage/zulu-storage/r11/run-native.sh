#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
p=$1; slice=$2; stall=$3; policy=$4; ms=$5
mkdir -p "r11/$p"; cp -R r10/n32/witness "r11/$p/witness"; rm -rf "r11/$p/witness/build"
python3 r11/panel.py "r11/$p/witness"
sed -i "1i#define R11_SLICE ${slice}u\n#define R11_STALL ${stall}u\n#define R11_POLICY ${policy}u" "r11/$p/witness/app.c"
bash r11/build-native.sh "r11/$p/witness" > "r11/$p/build.log" 2>&1
FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$(realpath "r11/$p")/ram.bin" FM1_BENCH_JSON="$(realpath "r11/$p")/bench.json" r07/native-tools/fm1-emu-0.6.0-linux-x86_64/fm1-live --fwsc "r11/$p/witness/build/boosttest.fwsc" --mhz 240 --bench "$ms" > "r11/$p/jit.log" 2>&1
