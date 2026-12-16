#!/bin/sh
set -eu
cd "$(dirname "$0")"
E=${EAST_SOURCE_DIR:-../recovered/west0021/app/src/main/cpp/east_bench/east}
F=${EAST_FASTMATH_DIR:-../recovered/west0021/app/src/main/cpp/east}
W=${WEST_REFERENCE_DIR:-../west-c-parity}
[ -f "$W/west_voice.c" ] || W=../west-port
CFLAGS="-std=c99 -O2 -Wall -Wextra -I../pcm-compact -I$E -I$F -I."
gcc $CFLAGS ${SANITIZE:-} test_routes.c east_pcm.c pcm_source.c west_voice.c ../pcm-compact/zulu_pcm.c "$E/atek_voice.c" -lm -o test_routes
./test_routes > route-rms.csv
gcc $CFLAGS ${SANITIZE:-} test_legacy.c pcm_source.c west_voice.c ../pcm-compact/zulu_pcm.c -lm -o parity
./parity rerouted.pcm
gcc -std=c99 -O2 -I"$W" "$W/west_parity.c" "$W/west_voice.c" -lm -o parity_ref
./parity_ref reference.pcm
cmp rerouted.pcm reference.pcm
sha256sum rerouted.pcm reference.pcm
echo "PASS old WEST witness identical (bytewise)"
