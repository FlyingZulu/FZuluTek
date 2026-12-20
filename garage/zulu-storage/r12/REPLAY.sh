#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
# Place R12 files in new r12/ beside verified R07..R11 outputs.
test -d r11/compact180long/witness; test -d r11/hostcompact/witness
for spec in 'b1 1 48000 180 900 4 12000' 'b2 2 48000 180 900 4 12000' 'b4 4 96000 180 900 4 12000' 'b4phase 4 96000 180 1337 4 12000' 'b4slice1 4 96000 180 900 1 12000' 'b4slice2 4 96000 180 900 2 12000'; do bash r12/run.sh $spec; done
for spec in 'u160 4 96000 180 900 4 60000 14112' 'u200 4 96000 180 900 4 60000 17640' 'u160phase 4 96000 180 1337 4 60000 14112' 'u160normal 4 96000 0 900 4 60000 14112' 'u160hard 4 96000 210 900 4 12000 14112'; do bash r12/run-urgent.sh $spec; done
for spec in 'p24 24576 49152 180 900 60000 1' 'p26 26624 53248 180 900 60000 1' 'p28 28672 57344 180 900 60000 1' 'p26alt 26624 53248 180 1337 60000 1' 'p28alt 28672 57344 210 1337 60000 1' 'p26nom 26624 53248 0 900 60000 1' 'p26hard 26624 53248 210 1337 60000 1' 'p26limit 26624 53248 240 900 12000 1' 'p28limit 28672 57344 240 900 12000 1' 'p26reject 26624 53248 300 900 12000 1'; do bash r12/run-resize.sh $spec; done
for p in r12/*/ram.bin; do
 d=$(dirname "$p"); n=$(basename "$d")
 if python3 r12/verify.py "$d/witness/build/boosttest.elf" "$p" > "$d/verify.json"; then
   case "$n" in u*|p26reject) echo "Unexpected negative-control pass, inspect $d"; exit 1;; esac
 else
   case "$n" in u*|p26reject) echo "Negative-control rejection $d";; *) exit 1;; esac
 fi
done
S=r07/sdk/fm1-base
for f in o2 san; do
 if [[ "$f" == san ]]; then flags='-O1 -g -fsanitize=address,undefined -no-pie'; else flags=-O2; fi
 cc -std=c11 $flags r12/pressure/test.c -o "r12/pressure/$f"; ASAN_OPTIONS=detect_leaks=0 "r12/pressure/$f"
 for q in p26 p28; do P="r12/$q/witness/port"; cc -std=c11 $flags -DPLAT_HOST -ffunction-sections -fdata-sections -I"$P" -I"$S/include" -I"$S/lib" r12/unit/test-layout.c "$P/boost.c" "$P/boost_worker.c" -Wl,--gc-sections -o "r12/unit/$q-$f"; ASAN_OPTIONS=detect_leaks=0 "r12/unit/$q-$f"; done
 P=r12/p26/witness/port
 cc -std=c11 $flags -pthread -DPLAT_HOST -ffunction-sections -fdata-sections -I"$P" -I"$S/include" -I"$S/lib" r12/unit/test-spsc.c -Wl,--gc-sections -o "r12/unit/spsc-$f"; ASAN_OPTIONS=detect_leaks=0 "r12/unit/spsc-$f"
done
mkdir -p r12/finish/witness; cp -R r12/p26/witness/port r12/finish/witness/
python3 r12/finish_guard.py r12/finish/witness
P=r12/finish/witness/port
for f in o2 san; do
 if [[ "$f" == san ]]; then flags='-O1 -g -fsanitize=address,undefined -no-pie'; else flags=-O2; fi
 cc -std=c11 $flags -DPLAT_HOST -DFF_USE_MKFS=1 -DZB_CAPTURE_HEADER=512 -ffunction-sections -fdata-sections -I"$P" -I"$S/include" -I"$S/lib" -I"$S/tests" r12/rec/test-fat.c "$P/boost.c" -Wl,--gc-sections -o "r12/rec/finish-$f"
 ASAN_OPTIONS=detect_leaks=0 "r12/rec/finish-$f"
done
for spec in 'host26 26624 53248 600000 0' 'host26frag 26624 53248 60000 1' 'host28 28672 57344 60000 0'; do bash r12/run-host.sh $spec; done
for n in 1 2; do (cd r12/host26; ZS_DURATION_MS=60000 sh run-profile.sh "track$n" "$n" 4ka 1 > "profile$n.log"; grep -qx 'fixture errors=0' "track$n-verify.log"; rm -f "track$n.img"); done
bash r12/run-host-guard.sh hostguard 26624 53248 60000 1
sha256sum -c r12/BRIBRI-PCM.sha256
D=r10/donors/bb; cc -std=c11 -O2 -I"$D" -Ir12/pressure "$D/bb_rec_pool.c" r12/bb/relay-pressure.c -o r12/bb/relay-pressure
for spec in '44100 800 0' '44100 1400 0' '44100 1450 1' '48000 800 0' '48000 1200 0' '48000 1300 1'; do read -r rate ms fail <<< "$spec"; r12/bb/relay-pressure "r10/bb/$rate.raw" "$rate" "$ms" "$fail"; done
