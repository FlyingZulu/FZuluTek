#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
# Fresh workspace: reconstruct R07–R12 first and place these files in r13/publish.
test -d r12/p26nom/witness; test -d r10/donors/bb
python3 r13/donors/make_src.py r13/donors/cadence_table.h
sha256sum -c r13/publish/DONORS.sha256
for spec in 'active0 1 0 900' 'active110 1 110 900' 'active180 1 180 1337' 'dry180 0 180 1337' 'active180b 1 180 900' 'active180tail 1 180 1337 62000' 'drain180 1 180 1337 63000 0 1' 'srcdry 0 0 900 60000 1' 'srcwet 1 0 900 60000 1'; do bash r13/publish/run-native.sh $spec; done
cc -std=c99 -O2 -I r13/donors r13/publish/src-oracle.c r13/donors/cadence.c -o r13/src-oracle
for p in active0 active110 active180 dry180 active180b active180tail drain180 srcdry srcwet; do
 if python3 r13/publish/verify.py r13/"$p"/witness/build/boosttest.elf r13/"$p"/ram.bin > r13/"$p"/result.json; then
   case "$p" in src*) echo "Unexpected SRC admission"; exit 1;; esac
 else
   case "$p" in active180|active180tail|src*) echo "Guard rejects: inspect reason $p";; *) exit 1;; esac
 fi
done
python3 - <<'PY'
import json,subprocess
for p in ('srcdry','srcwet'):
 d=json.load(open(f'r13/{p}/result.json')); oracle=subprocess.check_output(['r13/src-oracle',str(d['r13_src_out'])],text=True).strip()
 assert oracle==f"src_in={d['r13_src_in']} src_out={d['r13_src_out']} clips={d['r13_src_clips']} hash={d['r13_src_hash']}"
 assert d['empty_blocks']>0 and d['r13_src_errors']==0
d=json.load(open('r13/drain180/result.json'));assert d['bytes_pending']==0 and d['r09_drained']==10485760 and d['r13_errors']==0
PY
cc -std=c11 -O2 -Wall -Wextra -pthread -I r10/donors/bb r13/publish/relay-thread.c r10/donors/bb/bb_rec_pool.c -o r13/relay-thread
for rate in 44100 48000; do
 for gap in 800 1600; do r13/relay-thread r10/bb/"$rate".raw "$rate" "$gap"; done
 node r13/publish/live-web.cjs "${BRIBRI_WEB_ZIP:?exact R03 archive}" "$rate" | r13/relay-thread r10/bb/"$rate".raw "$rate" 800 stream
done
