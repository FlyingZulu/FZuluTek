#!/bin/sh
# Garage only. R09 replay already built. No flash.
set -eu
H=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
B=$(realpath "${R09_OUT:?R09 output}")
R=$(realpath "${R08_OUT:?R08 output with patched sdk-link}")
S=$(realpath "${FM1_SDK:?verified R07 SDK}")
E=$(realpath "${R08_EMU:?fm1-live 0.6.0}")
D=$(realpath "${R10_DONORS:?see README and DONORS.sha256}")
ZIP=$(realpath "${BRIBRI_WEB_ZIP:?original R03 archive}")
: "${JIELI_TOOLCHAIN:?}" "${AC79_SDK:?}"
export C_INCLUDE_PATH="$JIELI_TOOLCHAIN/pi32v2/include" LIBRARY_PATH="$JIELI_TOOLCHAIN/pi32v2/lib"
O=$1; test ! -e "$O"; mkdir -p "$O"; O=$(realpath "$O")
(cd "$D"; sha256sum -c "$H/DONORS.sha256")
echo "2ee6808681d5509b993424ae1a54de6dc573123587734a207c03260371b29703  $ZIP" | sha256sum -c -
copy() { mkdir -p "$O/$1"; cp -R "$2" "$O/$1/witness"; rm -rf "$O/$1/witness/build"; }
apply() { (cd "$O/$1/witness"; patch -p1 < "$H/$2.patch"); }
small() { sed -i 's/#define ZB_REC_PROFILE 1/#define ZB_REC_PROFILE 0/' "$O/$1/witness/port/boost.h"; }
copy n32 "$B/arbsmall-screen3/witness"
python3 "$H/layout.py" "$O/n32/witness"
for p in n16stall n32stall urg32 urg70 urg110; do
 copy "$p" "$O/n32/witness"
 case $p in n16stall) small "$p"; apply "$p" stall110;; n32stall) apply "$p" stall110;; urg32) apply "$p" urgency;; urg70) apply "$p" urgency; apply "$p" stall70;; urg110) apply "$p" urgency; apply "$p" stall110-urg;; esac
done
P="$O/n32/witness/port"
for flags in '-O2' '-O1 -g -fsanitize=address,undefined'; do
 # shellcheck disable=SC2086
 cc -std=c11 $flags -DPLAT_HOST -ffunction-sections -fdata-sections -I"$P" -I"$S/include" -I"$S/lib" "$H/test-layout.c" "$P/boost.c" "$P/boost_worker.c" -Wl,--gc-sections -o "$O/unit"
 "$O/unit"
done
for p in n32 n16stall n32stall urg32 urg70 urg110; do
 python3 "$R/sdk-link/tools/build.py" "$O/$p/witness" > "$O/$p/build.log" 2>&1
 case $p in n32|urg32) ms=60000;; *) ms=12000;; esac
 FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$O/$p/ram.bin" FM1_BENCH_JSON="$O/$p/bench.json" "$E" --fwsc "$O/$p/witness/build/boosttest.fwsc" --mhz 240 --bench "$ms" > "$O/$p/jit.log" 2>&1
 if python3 "$H/verify.py" "$O/$p/witness/build/boosttest.elf" "$O/$p/ram.bin" > "$O/$p/verify.json"; then
   case $p in n16stall|n32stall|urg110) echo "Unexpected negative-control pass: inspect $p"; exit 1;; esac
 else
   case $p in n16stall|n32stall|urg110) echo "Negative control: $p rejected";; *) exit 1;; esac
 fi
done
for p in h32 hwest16 hwest32 hfrag; do
 copy "$p" "$B/host3/witness"; python3 "$H/layout.py" "$O/$p/witness"
 cp "$B/host3/run-profile.sh" "$B/host3/fixture.c" "$O/$p/"
 if [ "$p" = h32 ]; then patch -d "$O/$p" -p1 < "$H/host-monitor-basic.patch"; else
  patch -d "$O/$p" -p1 < "$H/host-monitor.patch"; apply "$p" west-host
  cp "$H/west-owners.c" "$O/$p/witness/owners/owners.c"
  cp "$D"/r28/bank_route.[ch] "$D"/pcm/*.[ch] "$D"/bank/*.[ch] "$O/$p/witness/owners/"
 fi
 if [ "$p" = hwest16 ]; then small "$p"; fi
 if [ "$p" = hfrag ]; then cp "$B/frag3/fixture.c" "$O/$p/"; fi
 cc -std=c99 -O2 -DPLAT_HOST -DFF_USE_MKFS=1 -I"$S/include" -I"$S/lib" -I"$S/tests" "$O/$p/fixture.c" -o "$O/$p/fixture"
 python3 "$S/tools/build.py" "$O/$p/witness" --host > "$O/$p/build.log" 2>&1
 case $p in h32) n=600000;; *) n=60000;; esac
 (cd "$O/$p"; ZS_DURATION_MS="$n" sh run-profile.sh simultaneous4 4 4ka 1)
 grep -qx 'exit=0' "$O/$p/simultaneous4-run.log"
 grep -qx 'fixture errors=0' "$O/$p/simultaneous4-verify.log"
 if [ "$p" = hwest32 ]; then for k in 1 2; do (cd "$O/$p"; ZS_DURATION_MS=60000 sh run-profile.sh "track$k" "$k" 4ka 1); done; fi
done
mkdir -p "$O/bb" "$O/donors"; ln -s "$D/bb" "$O/donors/bb"
cp "$H/bb-replay.cjs" "$O/bb/replay.cjs"
cc -std=c11 -O2 -pthread -I"$D/bb" "$D/bb/bb_rec_pool.c" "$D/bb/test-rec.c" -o "$O/bb/r06b-test"
"$O/bb/r06b-test"
cc -std=c11 -O2 -I"$D/bb" "$D/bb/bb_rec_pool.c" "$H/bb-relay.c" -o "$O/bb/relay"
for rate in 44100 48000; do
 node "$O/bb/replay.cjs" "$ZIP" "$rate" "$O/bb/$rate.raw"
 for ms in 800 1700; do "$O/bb/relay" "$O/bb/$rate.raw" "$rate" "$ms"; done
done
