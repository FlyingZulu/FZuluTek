#!/bin/sh
set -eu
SRC=$(realpath "${1:?R33 host-source}")
cd "$(dirname "$0")"
HERE=$(pwd)
(cd "$SRC";sha256sum -c "$HERE/donors.sha256")
o=$(mktemp -d)
trap 'rm -rf "$o"' EXIT
node gen_ref.cjs "$SRC" "$o/ref"
cc -std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off pb24.c test_host.c -lm -o "$o/test"
"$o/test" 128 "$o"/ref/*.bin > "$o/results";cat "$o/results"
for b in 1 37;do "$o/test" "$b" "$o"/ref/*.bin > "$o/recheck";cmp "$o/results" "$o/recheck";echo "PASS block $b";done
cc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -ffp-contract=off pb24.c test_host.c -lm -o "$o/testsan"
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 "$o/testsan" 37 "$o"/ref/*.bin > "$o/recheck"
cmp "$o/results" "$o/recheck";echo "PASS ASan/UBSan partition 37 identical."
