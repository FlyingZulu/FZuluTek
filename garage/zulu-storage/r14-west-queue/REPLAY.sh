#!/bin/bash
# New staging dirs only. No flash, product build, SDK changes or download.
set -euo pipefail
H=$(cd "$(dirname "$0")" && pwd)
I=$(realpath "${1:?directory with r13/publish and r13/donors as PINS.tsv}")
B=$(realpath "${2:?exact R12 reconstructed witness, before R13 prepare}")
SDK=$(realpath "${3:?R04 verified SDK R08 link-only copy}")
RT=$(realpath "${4:?R22 runtime tools}")
OUT=${5:?new output directory};test ! -e "$OUT";mkdir "$OUT";OUT=$(realpath "$OUT")
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" C_INCLUDE_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/include" LIBRARY_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/lib"
# Replay R13 donor generation and original hashes; source staging paths per PINS.
(cd "$I"; python3 r13/donors/make_src.py r13/donors/cadence_table.h;sha256sum -c "$H/DONORS-SRC.sha256")
while IFS=$'\t' read -r repo ref blob path;do
 f="$I/r13/donors/${path##*/}";[[ "$path" != garage/zulu-storage/r13/* ]]||f="$I/r13/publish/${path##*/}"
 test "$(git hash-object "$f")" = "$blob"
done < "$H/PINS.tsv"
# O2/sanitizer host; no target timing from host.
for mode in O2 san;do
 flags=-O2;[[ "$mode" != san ]]||flags='-O1 -g -fsanitize=address,undefined -no-pie'
 for k in cadence_fast-v1.c cadence_fast-v2.c cadence_mac.c;do
  cc -std=c11 $flags -DPLAT_HOST -Wall -Wextra -pthread -I"$H" -I"$B/port" -I"$I/r13/donors" "$H/test.c" "$H/$k" "$I/r13/donors/cadence.c" -o "$OUT/test-$mode"
  ASAN_OPTIONS=detect_leaks=0 "$OUT/test-$mode"
 done
done
cc -std=c99 -O2 -I"$I/r13/donors" "$H/src-oracle.c" "$I/r13/donors/cadence.c" -o "$OUT/oracle"
# case profile: ref=-1 (no SRC), ref=-2 (R13 SRC in ISR negative); fast=0..5 bg variants.
# Variant ramcode4096 expected link refusal. Case list retains failed variants.
while read -r p fast q cap target stall phase ms limit fault extra warm mhz;do
 [[ "$p" != name ]]||continue
 # Optional regex selection to avoid replaying the complete matrix.
 if [[ -n "${SELECT_CASES:-}" && ! "$p" =~ $SELECT_CASES ]];then continue;fi
 P="$OUT/$p";mkdir -p "$P";cp -R "$B" "$P/witness"
 sed -i 's/^#define R11_STALL 180u/#define R11_STALL 0u/' "$P/witness/app.c"
 python3 "$I/r13/publish/prepare.py" "$P/witness" "$I/r13/donors" 1 "$stall" "$phase"
 if [[ "$fast" == -2 ]];then python3 "$I/r13/publish/add-cadence.py" "$P/witness" "$I/r13/donors";fi
 if ((fast>=0));then
  python3 "$H/prepare14.py" "$P/witness" "$I/r13/donors" "$fast" "$q" "$cap" "$target" "$limit" "$fault" "$extra"
  if [[ "$warm" == 1 ]];then python3 "$H/warm_display.py" "$P/witness";fi
  if [[ "$warm" == 2 ]];then python3 "$H/lean_oracle.py" "$P/witness";sed -i 's/if(!r14_ready())return;/if(!r14_ready()||plat_ms()<1000u)return;/' "$P/witness/app.c";fi
 elif ((limit>0));then
  sed -i "/if(!za_load(\&running)||n>APP_BLOCK)return;/a\    if(za_load(\&blocks)>=$((limit/256))u)return;" "$P/witness/app.c"
 fi
 if ! python3 "$SDK/tools/build.py" "$P/witness" > "$P/build.log" 2>&1;then
  [[ "$p" == ramcode4096 ]]||{ tail -60 "$P/build.log";exit 1; };echo "Expected link refusal $p";continue
 fi
 FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$P/ram.bin" FM1_BENCH_JSON="$P/bench.json" "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$P/witness/build/boosttest.fwsc" --mhz "$mhz" --bench "$ms" > "$P/jit.log" 2>&1
 python3 "$I/r13/publish/verify.py" "$P/witness/build/boosttest.elf" "$P/ram.bin" > "$P/verify.json"||echo "R13 guard refused $p; inspect full result"
done < "$H/CASES.tsv"
python3 "$H/inspect.py" "$OUT" "$OUT/oracle" > "$OUT/matrix.json"
