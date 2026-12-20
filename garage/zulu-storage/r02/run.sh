#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 verify_upstream.py
CC=${CC:-cc}
CFLAGS="-DPLAT_HOST -DFF_USE_MKFS=1 -Iupstream/include -Iupstream/lib -Iupstream/tests"
mkdir -p logs
$CC --version | head -1 > logs/compiler.txt
for opt in O0 O1 O2 O3 Os; do
  $CC -std=c99 -"$opt" $CFLAGS upstream/tests/usbdisk_test.c -o upstream_test
  rc=0; ./upstream_test > "logs/upstream-$opt.log" 2>&1 || rc=$?
  printf 'exit=%s\n' "$rc" >> "logs/upstream-$opt.log"
done
$CC -std=c99 -DFM1B_SD_PROF=1 $CFLAGS upstream/tests/usbdisk_test.c -o upstream_test
./upstream_test > logs/upstream-prof.log
$CC -std=c99 -O1 -fno-ipa-pure-const $CFLAGS upstream/tests/usbdisk_test.c -o upstream_test
./upstream_test > logs/upstream-O1-no-ipa-pure-const.log
$CC -std=c11 -O2 -Wall -Wextra -Werror $CFLAGS -c boost.c boost_mode.c
python3 make_fat32_model.py
for variant in default fat32; do
  extra=""
  if [ "$variant" = fat32 ]; then extra="-DZB_FAT32"; fi
  if [ "$variant" = fat32 ]; then
    $CC -std=c11 -D_POSIX_C_SOURCE=200809L $CFLAGS -O2 $extra '-DUPSTREAM_MODEL="upstream/tests/zulu_capacity_model.c"' boost.c boost_mode.c boost_test.c -o boost_test
  else
    $CC -std=c11 -D_POSIX_C_SOURCE=200809L $CFLAGS -O2 boost.c boost_mode.c boost_test.c -o boost_test
  fi
  ./boost_test > "logs/boost-$variant.log"
done
$CC -std=c11 -D_POSIX_C_SOURCE=200809L $CFLAGS -O2 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie boost.c boost_mode.c boost_test.c -o boost_san
ASAN_OPTIONS=detect_leaks=0 ./boost_san > logs/boost-sanitized.log 2>&1
