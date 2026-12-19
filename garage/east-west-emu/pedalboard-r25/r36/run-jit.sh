#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
RT=$(realpath "${1:?prepared R22 toolchain}")
OUT=$(realpath "${2:?fresh output directory}")
SDK="$OUT/fm1-base"
test ! -e "$SDK"
cp -a "$RT/fm1-base" "$SDK"
cp -a "$HERE/diagnostic" "$SDK/r36diagnostic"
cp "$HERE/modfx.c" "$HERE/modfx.h" "$SDK/r36diagnostic/dsp/"
# Only isolated SDK copy: include target toolchain's libm and compiler-rt
# for single-precision libm. No production SDK source altered; stock guards kept.
python3 - "$SDK/tools/build.py" <<'PY'
import sys,pathlib,os
p=pathlib.Path(sys.argv[1]);s=p.read_text()
a='*b_libs, "-o", elf)'
b='*b_libs, "--start-group", str(toolchain() / "pi32v2/lib/r3/libm.a"), str(toolchain() / "pi32v2/lib/r3/libc.a"), str(toolchain() / "pi32v2/lib/r3/libcompiler-rt.a"), "--end-group", "-o", elf)'
assert s.count(a)==1
s=s.replace(a,b)
p.write_text(s)
PY
cd "$SDK"
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" X0X_FONTSET=terminus
python3 tools/build.py r36diagnostic >"$OUT/build.log" 2>&1
FW="$SDK/r36diagnostic/build/r36diagnostic.fwsc"
mkdir -p "$OUT/work"
cd "$OUT"
sha256sum "$FW" > package.sha256
FM1_BENCH_WAV=out.raw FM1_BENCH_PANEL=panel.ppm FM1_BENCH_JSON=mesures.json "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$FW" --bench 14000 --midi none >run.log 2>&1
cat run.log mesures.json
