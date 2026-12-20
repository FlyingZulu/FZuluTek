#!/bin/bash
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"; I="$ROOT/boost-r15-input";D="$I/donors";G="$I/west-replay/generated"; O="$I/reader-f32"
mkdir -p "$O"/{o2,partition,san}
python3 - "$G/reader.c" "$O/reader.c" <<'PY'
from pathlib import Path
import sys
a,b=map(Path,sys.argv[1:]);s=a.read_text()
old='static int jround(float x){return (int)floor((double)x+0.5);}'
assert s.count(old)==1
# Exact half-up for valid finite float arguments in int range.
# No half addition in float: that would round near a half-integer.
b.write_text(s.replace(old,'static int jround(float x){int i=(int)x; float d=x-(float)i;return i+(d>=0.5f)-(d< -0.5f);}'))
PY
cd "$D/r30"
build(){ cc -std=c99 -Wall -Wextra -Werror -ffp-contract=off -DR29_CUBIC -DR29_SOFT "$@" -I. -I"$D/r28" -I"$D/pcm-compact" -I"$D/pcm-integration" -I"$D/r26" "$G/scoped_fixture.c" scoped.c "$D/r28/bank_route.c" "$D/pcm-integration/west_voice.c" "$G/voice.c" "$O/reader.c" "$D/pcm-compact/zulu_pcm.c" -lm -o "$O/render"; }
build -O2
"$O/render" "$O/o2" 128
"$O/render" "$O/partition" 37
build -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 "$O/render" "$O/san" 37
GOLD="$(realpath golden.sha256)"
for d in o2 partition san;do (cd "$O/$d" && sha256sum -c "$GOLD");done
