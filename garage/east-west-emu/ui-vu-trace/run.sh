#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p out
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic ../ui-harmonisation-02/zulu_ui_common.c zulu_vu_trace.c test_vu.c -lm -o out/test_vu
./out/test_vu out/vu.rgb565
cc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror ../ui-harmonisation-02/zulu_ui_common.c zulu_vu_trace.c test_vu.c -lm -o out/test_asan
ASAN_OPTIONS=detect_leaks=0 ./out/test_asan
