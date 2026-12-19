#!/bin/sh
set -eu
SRC=$(realpath "${1:?R33 host-source}")
cd "$(dirname "$0")"
HERE=$(pwd)
(cd "$SRC";sha256sum -c "$HERE/donors.sha256")
o=$(mktemp -d)
trap 'rm -rf "$o"' EXIT
node gen_ref.cjs "$SRC" "$o/ref"
python3 gen_float.py pb24.c "$o/float.c"
cc -std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off -DPB_REAL=float -I. "$o/float.c" test_host.c -lm -o "$o/test"
# Exit code 2 is expected: rejected experiments, not a passing build.
"$o/test" 128 "$o"/ref/*.bin
