#!/bin/bash
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
I="$ROOT/boost-r15-input";D="$I/donors/r30"; O="$I/master-oracle"
mkdir -p "$O"
python3 "$ROOT/boost-r15-west-owner/master_fixture.py" "$I/west-replay/o2" "$D/golden.sha256" "$O"
python3 "$D/make_src.py" "$O/cadence_table.h"
sed '1i#include "master48.h"' "$ROOT/boost-r14-west-queue/src-oracle.c" | sed 's@input\[i\]=(int16_t)(((in+i)%96u)\*400-19000)@input[i]=master48[(in+i)\&32767u]@' > "$O/oracle.c"
cc -O2 -I"$D" -I"$O" "$D/cadence.c" "$O/oracle.c" -o "$O/oracle"
"$O/oracle" 493568
