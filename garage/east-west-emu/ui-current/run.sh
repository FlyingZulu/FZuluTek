#!/bin/sh
set -eu
cd "$(dirname "$0")"
python3 prepare.py
cd out/src
sh run.sh
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic zulu_ui_common.c zulu_vu_trace.c test_vu.c -lm -o out/test_vu
./out/test_vu
cc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror zulu_ui_common.c zulu_vu_trace.c test_vu.c -lm -o out/test_vu_asan
ASAN_OPTIONS=detect_leaks=0 ./out/test_vu_asan
