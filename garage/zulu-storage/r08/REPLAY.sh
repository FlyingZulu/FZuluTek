#!/bin/sh
# Garage only. Never flash. Inputs from R07/R39 checked out and R22 archive.
set -eu
HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SDK=$(realpath "${FM1_SDK:?exact R07 SDK}")
R39=$(realpath "${R08_DONORS:?directory containing r34/ and r36/ and r39/ pinned sources}")
HIST=$(realpath "${R08_HIST:?checkout of WEST-0021 bundle}")
WEST=$(realpath "${R08_WEST:?R22 west-c-parity directory}")
test "$(git -C "$HIST" rev-parse HEAD)" = bdcdda80c76409e88b4e7ea0bba4d4166d82813a
git -C "$HIST" fsck --full
OUT=${1:?new output directory}
test ! -e "$OUT"; mkdir -p "$OUT"; OUT=$(realpath "$OUT")
for p in host0 host3 native0 native3; do
 mkdir -p "$OUT/$p"
 cp -R "$HERE/../r04/witness" "$OUT/$p/"
 cp "$HERE/../r04/fixture.c" "$HERE/../r04/run-profile.sh" "$OUT/$p/"
 (cd "$OUT/$p"; patch -p1 < "$HERE/../r07/boundary.patch"; patch -p1 < "$HERE/stress.patch")
 W="$OUT/$p/witness"; D="$W/dsp"
 python3 "$R39/r34/gen_float.py" "$R39/r34/pb24.c" "$OUT/$p/float.c"
 python3 "$R39/r39/gen_stable.py" "$OUT/$p/float.c" "$OUT/$p/stable.c"
 python3 "$R39/r39/gen_compensated.py" "$OUT/$p/stable.c" "$OUT/$p/comp.c" "$R39/r34/pb24.h" "$D/pb24.h"
 python3 "$R39/r39/gen_pulse_opt.py" "$OUT/$p/comp.c" "$D/pb24.c"
 cp "$R39/r36/modfx.c" "$R39/r36/modfx.h" "$D/"
 (cd "$D"; sha256sum -c <<'HASH'
2227aca845a66db814c8211a498ee7c487c7a70de6603e5c3e25c986ee8edc36  pb24.c
aa92784537e565f01695a19e62facc6f371efd8f586f8e5984d16f50b043da4a  pb24.h
fb80e9f1ee8882ac088cae1d802ddd8851b85fa9f22515770c2e074bf588e2f6  modfx.c
bd2ece4e40a266ca16c4524d30d94714c941d102b490a5f1e9710a60def484ad  modfx.h
HASH
 )
 case "$p" in *0) sed -i 's/R08_FX 3/R08_FX 0/;s/R08_OWNERS 1/R08_OWNERS 0/' "$W/profile.h";; esac
 case "$p" in
 host*)
 cp "$HIST/app/src/main/cpp/east_bench/east/atek_voice.c" "$HIST/app/src/main/cpp/east_bench/east/atek_voice.h" "$HIST/app/src/main/cpp/east/fastmath.h" "$WEST/west_voice.c" "$WEST/west_voice.h" "$W/owners/"
 (cd "$W/owners"; sha256sum -c <<'HASH'
a64137eeb2fe6a1bdc8804485fe4be947ae9345ffd0eab5342749d405eba7887  atek_voice.c
27144b71e6871646ae77a8e9f6a4b35d0f91145b1cb085ed48a7b42572e0ff5e  atek_voice.h
7a9162c51bb8533fa280dc304d32a8c7883439810cd5e8c90eb4c39f1728376f  fastmath.h
19d340c148b09da90186aa03300b8dc9ac43d2ce27687a928922ce24613de939  west_voice.c
58943c7d716849865e728263da4cf21d493e4b939dd83b6b7367496f7ac4ce68  west_voice.h
HASH
 )
 cc -std=c99 -O2 -DPLAT_HOST -DFF_USE_MKFS=1 -I"$SDK/include" -I"$SDK/lib" -I"$SDK/tests" "$OUT/$p/fixture.c" -o "$OUT/$p/fixture"
 python3 "$SDK/tools/build.py" "$W" --host
 (cd "$OUT/$p"; ZS_DURATION_MS=60000 sh run-profile.sh simultaneous4 4 4ka 1)
 grep -qx 'exit=0' "$OUT/$p/simultaneous4-run.log"
 grep -qx 'fixture errors=0' "$OUT/$p/simultaneous4-verify.log"
 grep -q 'r08_over == 0' "$OUT/$p/simultaneous4-run.log"
 ;;
 native*) (cd "$OUT/$p"; patch -p1 < "$HERE/native.patch");;
 esac
done
# Native diagnostics reproducing both negative attempts, optional.
if [ "${R08_NATIVE:-0}" = 1 ]; then
 : "${JIELI_TOOLCHAIN:?}" "${AC79_SDK:?}" "${R08_EMU:?fm1-live}"
 export C_INCLUDE_PATH="$JIELI_TOOLCHAIN/pi32v2/include" LIBRARY_PATH="$JIELI_TOOLCHAIN/pi32v2/lib"
 cp -a "$SDK" "$OUT/sdk-link"
 python3 - "$OUT/sdk-link/tools/build.py" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1]);s=p.read_text();a='*b_libs, "-o", elf)';b='*b_libs, "--start-group", str(toolchain() / "pi32v2/lib/r3/libm.a"), str(toolchain() / "pi32v2/lib/r3/libc.a"), str(toolchain() / "pi32v2/lib/r3/libcompiler-rt.a"), "--end-group", "-o", elf)'
assert s.count(a)==1;p.write_text(s.replace(a,b))
PY
 for p in native0 native3; do
  for stage in 1 2; do
   if [ "$stage" = 2 ]; then (cd "$OUT/$p"; patch -p1 < "$HERE/native-refill.patch"); fi
   python3 "$OUT/sdk-link/tools/build.py" "$OUT/$p/witness" > "$OUT/$p/build$stage.log" 2>&1
   cp "$OUT/$p/witness/build/sizes.json" "$OUT/$p/sizes$stage.json"
   readelf -sW "$OUT/$p/witness/build/boosttest.elf" > "$OUT/$p/symbols$stage.txt"
   FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$OUT/$p/ram$stage.bin" FM1_BENCH_JSON="$OUT/$p/bench$stage.json" "$R08_EMU" --fwsc "$OUT/$p/witness/build/boosttest.fwsc" --mhz 240 --bench 8000 > "$OUT/$p/jit$stage.log" 2>&1
  done
 done
fi
