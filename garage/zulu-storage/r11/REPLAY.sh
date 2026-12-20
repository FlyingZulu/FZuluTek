#!/bin/bash
# Replay in isolated workspace arranged as R07/R08/R09/R10, copy this
# directory's files into a NEW r11/ alongside those prior outputs.
set -eu
cd "$(dirname "$0")/.."
for p in r10/n32/witness r10/hwest32/witness r10/hfrag/fixture.c r10/donors/bb/bb_rec_pool.c r10/bb/44100.raw r10/bb/48000.raw r08/sdk-link/tools/build.py; do test -e "$p"; done
for spec in 'slice4 4 0 0 60000' 'slice4stall 4 110 0 12000' 'slice4urg 4 110 1 12000' 'slice2stall 2 110 1 12000' 'control 16 110 0 12000'; do bash r11/run-native.sh $spec; done
for spec in 'reserve32 32768 110 12000' 'reserve64 65536 110 12000' 'reserve64hard 65536 180 12000' 'reserve32long 32768 110 60000' 'reserve64long 65536 180 60000' 'reserve32normal 32768 0 60000' 'reserve64normal 65536 0 60000'; do bash r11/run-reserve.sh $spec; done
for spec in 'compactnormal 0 60000' 'compact110 110 60000' 'compact180 180 12000' 'compact180long 180 60000'; do bash r11/run-compact.sh $spec; done
for p in r11/*/ram.bin; do
 d=$(dirname "$p"); n=$(basename "$d")
 if python3 r11/verify.py "$d/witness/build/boosttest.elf" "$p" > "$d/verify.json"; then
   case "$n" in control|slice4stall|slice4urg|slice2stall) echo "Unexpected negative-control pass, inspect $d"; exit 1;; esac
 else
   case "$n" in control|slice4stall|slice4urg|slice2stall) echo "Negative-control rejection $d";; *) exit 1;; esac
 fi
done
S=r07/sdk/fm1-base
for q in reserve32 reserve64 compact110; do
 P="r11/$q/witness/port"; testfile=test-layout.c
 if [[ "$q" == compact110 ]]; then testfile=test-compact.c; fi
 for f in o2 san; do
  if [[ "$f" == san ]]; then flags='-O1 -g -fsanitize=address,undefined -no-pie'; else flags=-O2; fi
  cc -std=c11 $flags -DPLAT_HOST -ffunction-sections -fdata-sections -I"$P" -I"$S/include" -I"$S/lib" "r11/$testfile" "$P/boost.c" "$P/boost_worker.c" -Wl,--gc-sections -o "r11/$q-$f"
  ASAN_OPTIONS=detect_leaks=0 "r11/$q-$f"
 done
done
P=r11/compact110/witness/port
for f in o2 san; do
 if [[ "$f" == san ]]; then flags='-O1 -g -fsanitize=address,undefined -no-pie'; else flags=-O2; fi
 cc -std=c11 $flags -pthread -DPLAT_HOST -ffunction-sections -fdata-sections -I"$P" -I"$S/include" -I"$S/lib" r11/test-spsc.c -Wl,--gc-sections -o "r11/spsc-$f"
 ASAN_OPTIONS=detect_leaks=0 "r11/spsc-$f"
done
# FAT images temporary, 512 MiB each. Verify before releasing them.
for spec in 'host32 32768 60000 0' 'host64 65536 600000 0' 'hostfrag 32768 60000 1' 'hostcompact 49152 60000 0' 'hostcompactlong 49152 600000 0' 'hostcompactfrag 49152 60000 1'; do
 read -r p capture ms frag <<< "$spec"
 script=run-host.sh; [[ "$p" == hostcompact* ]] && script=run-host-compact.sh
 bash "r11/$script" "$p" "$capture" "$ms" "$frag"
 for log in "r11/$p"/*-verify.log; do grep -qx 'fixture errors=0' "$log"; done
 for log in "r11/$p"/*-run.log; do grep -qx 'exit=0' "$log"; grep -q 'r10_east_hash == 665956101' "$log"; grep -q 'r10_west_hash == 632304177' "$log"; done
 rm -f "r11/$p"/*.img
done
sha256sum -c r11/BRIBRI-PCM.sha256
D=r10/donors/bb; cc -std=c11 -O2 -I"$D" "$D/bb_rec_pool.c" r11/bb-relay.c -o r11/bb-relay
for spec in '44100 1200 0' '44100 1400 0' '44100 1450 1' '44100 1500 1' '48000 1100 0' '48000 1200 0' '48000 1300 1' '48000 1350 1' '48000 1400 1'; do
 read -r rate ms fail <<< "$spec"; r11/bb-relay "r10/bb/$rate.raw" "$rate" "$ms" "$fail"
done
