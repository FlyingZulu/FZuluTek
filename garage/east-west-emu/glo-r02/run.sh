#!/bin/sh
set -eu
cd "$(dirname "$0")"
O=$(realpath -m "${1:-out}");mkdir -p "$O"
for mode in O2 sanitize; do
 case "$mode" in O2) flags="-O2";;sanitize) flags="-O1 -fsanitize=address,undefined -fno-pie -no-pie";;esac
 cc -std=c99 -DHOST_TEST -Wall -Wextra -Werror $flags glo_r02.c test_glo.c -o "$O/$mode"
 ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 "$O/$mode" > "$O/$mode.txt"
done
cmp "$O/O2.txt" "$O/sanitize.txt"
cat "$O/O2.txt"
