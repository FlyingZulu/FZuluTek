#!/bin/sh
set -eu
cd "$(dirname "$0")"
# R02 and verified upstream are siblings; upstream can be a symlink.
(cd ../r02 && python3 verify_upstream.py && sha256sum --ignore-missing -c SHA256SUMS)
sed 's/^int main(void){$/int r02_reference_main(void){/' ../r02/boost_test.c > r02_helpers.inc
CC=${CC:-cc}
CFLAGS="-std=c11 -D_POSIX_C_SOURCE=200809L -DPLAT_HOST -DFF_USE_MKFS=1 -I../r02 -I../r02/upstream/include -I../r02/upstream/lib -I../r02/upstream/tests -pthread"
mkdir -p logs
trap 'rm -f r02_helpers.inc' EXIT
$CC $CFLAGS -O2 -Wall -Wextra -Werror -c boost_safe.c boost_worker.c
for opt in O0 O2 O3 Os; do
    $CC $CFLAGS -"$opt" ../r02/boost.c ../r02/boost_mode.c boost_safe.c boost_worker.c boost_safe_test.c -o safe_test
    ./safe_test > "logs/$opt.log"
done
$CC $CFLAGS -O2 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie ../r02/boost.c ../r02/boost_mode.c boost_safe.c boost_worker.c boost_safe_test.c -o safe_san
ASAN_OPTIONS=detect_leaks=0 ./safe_san > logs/san.log 2>&1
if [ "${ZS_TSAN:-0}" = 1 ]; then
    $CC $CFLAGS -O2 -g -fsanitize=thread -no-pie ../r02/boost.c ../r02/boost_mode.c boost_safe.c boost_worker.c boost_safe_test.c -o safe_tsan
    rc=0; ./safe_tsan > logs/tsan.log 2>&1 || rc=$?
    printf 'exit=%s\n' "$rc" >> logs/tsan.log
    test "$rc" = 0
fi
