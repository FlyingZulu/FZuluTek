#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
p=$1; active=$2; stall=$3; phase=$4
mkdir -p r13/"$p"
test ! -e r13/"$p"/witness
cp -R r12/p26nom/witness r13/"$p"/witness
rm -rf r13/"$p"/witness/build
python3 r13/publish/prepare.py r13/"$p"/witness r13/donors "$active" "$stall" "$phase"
if [[ "${6:-0}" == 1 ]]; then python3 r13/publish/add-cadence.py r13/"$p"/witness r13/donors; fi
if [[ "${7:-0}" == 1 ]]; then sed -i "/if(!za_load(&running)||n>APP_BLOCK)return;/a    if(za_load(&blocks)>=10240u)return;" r13/"$p"/witness/app.c; fi
bash r09/build.sh r13/"$p"/witness > r13/"$p"/build.log 2>&1
FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$(realpath r13/"$p")/ram.bin" FM1_BENCH_JSON="$(realpath r13/"$p")/bench.json" r07/native-tools/fm1-emu-0.6.0-linux-x86_64/fm1-live --fwsc r13/"$p"/witness/build/boosttest.fwsc --mhz 240 --bench "${5:-60000}" > r13/"$p"/jit.log 2>&1
