#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p out
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic zulu_ui_common.c test_common.c -o out/test_common
./out/test_common
cc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror zulu_ui_common.c test_common.c -o out/test_asan
# LeakSanitizer cannot run under the current executor's ptrace; renderer allocates nothing.
ASAN_OPTIONS=detect_leaks=0 ./out/test_asan
size out/test_common
