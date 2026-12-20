#!/bin/sh
# Local Garage only, no flashing, prerequisite R08 replay (R08_NATIVE=1).
set -eu
HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
BASE=$(realpath "${R08_OUT:?R08 replay output, stage2 native completed}")
SDK=$(realpath "${FM1_SDK:?verified R07 SDK}")
HIST=$(realpath "${R08_HIST:?historical bundle checked out at bdcdda80}")
EMU=$(realpath "${R08_EMU:?fm1-live 0.6.0}")
: "${JIELI_TOOLCHAIN:?}" "${AC79_SDK:?}"
export C_INCLUDE_PATH="$JIELI_TOOLCHAIN/pi32v2/include" LIBRARY_PATH="$JIELI_TOOLCHAIN/pi32v2/lib"
OUT=${1:?new output directory}
test ! -e "$OUT"; mkdir -p "$OUT"; OUT=$(realpath "$OUT")
copy() { mkdir -p "$OUT/$1"; cp -R "$2" "$OUT/$1/witness"; rm -rf "$OUT/$1/witness/build"; }
apply() { (cd "$OUT/$1/witness"; patch -p1 < "$HERE/$2.patch"); }
build() { python3 "$BASE/sdk-link/tools/build.py" "$OUT/$1/witness" > "$OUT/$1/build.log" 2>&1; }
run() {
 p=$1; n=$2
 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$OUT/$p/ram$n.bin" FM1_BENCH_JSON="$OUT/$p/bench$n.json" "$EMU" --fwsc "$OUT/$p/witness/build/boosttest.fwsc" --mhz 240 --bench "$((1000*n))" > "$OUT/$p/jit$n.log" 2>&1
 python3 "$HERE/verify.py" "$OUT/$p/witness/build/boosttest.elf" "$OUT/$p/ram$n.bin" > "$OUT/$p/verify$n.json" && python3 -c 'import json,sys; assert json.load(open(sys.argv[1]))["starvedHalves"]==0' "$OUT/$p/bench$n.json"
}
# Marker isolates repeated output heuristic, not candidate.
copy repeated "$BASE/native0/witness"; build repeated; run repeated 8 || echo "repeated: preserved R08 alert"
copy marker "$BASE/native0/witness"; apply marker marker; build marker; run marker 8
for i in 0 3; do
 copy native$i "$BASE/native$i/witness"; apply native$i variable-isr; build native$i
 # Negative: SDK 1 xrun observed even with emulator zero.
 run native$i 8 || echo "native$i: see logs; candidate NOT admitted"
 run native$i 60 || echo "native$i: see logs; candidate NOT admitted"
 copy worker$i "$OUT/native$i/witness"; apply worker$i worker; build worker$i; run worker$i 8; run worker$i 60
 copy east$i "$OUT/worker$i/witness"; apply east$i east
 cp "$HIST/app/src/main/cpp/east_bench/east/atek_voice.c" "$HIST/app/src/main/cpp/east_bench/east/atek_voice.h" "$OUT/east$i/witness/east/"
 (cd "$OUT/east$i/witness/east"; sha256sum -c <<'HASH'
a64137eeb2fe6a1bdc8804485fe4be947ae9345ffd0eab5342749d405eba7887  atek_voice.c
27144b71e6871646ae77a8e9f6a4b35d0f91145b1cb085ed48a7b42572e0ff5e  atek_voice.h
HASH
 )
 build east$i
 if [ "$i" = 0 ]; then run east$i 8; run east$i 60 || echo "east0: no admission at 60s"; else run east$i 8 || echo "east3: capture overflow diagnostic"; fi
done
copy screen3 "$OUT/worker3/witness"; apply screen3 screen; build screen3; FM1_LCD_TIMED=1 run screen3 60
copy arb3 "$OUT/east3/witness"; apply arb3 arb4k; build arb3; run arb3 8 || echo "arb3: capture overflow diagnostic"
copy arbsmall3 "$OUT/arb3/witness"; apply arbsmall3 arb1k; build arbsmall3; run arbsmall3 8; run arbsmall3 60 || echo "arbsmall3: no admission at 60s"
copy arbsmall-screen3 "$OUT/arbsmall3/witness"; apply arbsmall-screen3 arb-screen; build arbsmall-screen3; FM1_LCD_TIMED=1 run arbsmall-screen3 60
for p in host3 frag3; do
 copy "$p" "$BASE/host3/witness"; cp "$BASE/host3/fixture.c" "$BASE/host3/run-profile.sh" "$OUT/$p/"
 (cd "$OUT/$p"; patch -p1 < "$HERE/host-long.patch"; if [ "$p" = frag3 ]; then patch -p1 < "$HERE/../r07/fragmented.patch"; fi)
 cc -std=c99 -O2 -DPLAT_HOST -DFF_USE_MKFS=1 -I"$SDK/include" -I"$SDK/lib" -I"$SDK/tests" "$OUT/$p/fixture.c" -o "$OUT/$p/fixture"
 python3 "$SDK/tools/build.py" "$OUT/$p/witness" --host > "$OUT/$p/build.log" 2>&1
 if [ "$p" = host3 ]; then n=600000; name=simultaneous10m4; else n=60000; name=simultaneousfrag4; fi
 (cd "$OUT/$p"; ZS_DURATION_MS="$n" sh run-profile.sh "$name" 4 4ka 1)
 grep -qx 'exit=0' "$OUT/$p/$name-run.log"
 grep -qx 'fixture errors=0' "$OUT/$p/$name-verify.log"
 grep -q 'r08_over == 0' "$OUT/$p/$name-run.log"
done
