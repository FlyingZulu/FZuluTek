#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
RT=$(realpath "${1:?prepared R22 toolchain}")
OUT=$(realpath "${2:?fresh output directory}")
SDK="$OUT/fm1-base"
test ! -e "$SDK"
cp -a "$RT/fm1-base" "$SDK"
cp -a "$HERE/diagnostic" "$SDK/r34diagnostic"
cp "$HERE/pb24.c" "$HERE/pb24.h" "$SDK/r34diagnostic/dsp/"
if test "${R34_FLOAT:-0}" = 1;then
 python3 "$HERE/gen_float.py" "$HERE/pb24.c" "$SDK/r34diagnostic/dsp/pb24.c"
 sed -i '1i #define PB_REAL float' "$SDK/r34diagnostic/app.h"
 if test "${R34_ELIGIBLE_FULL:-0}" = 1;then
  sed -i '1i #define R34_ELIGIBLE_FULL 1' "$SDK/r34diagnostic/app.h"
 fi
 printf '\no2_cflags = ["-DPB_REAL=float"]\n' >> "$SDK/r34diagnostic/fm1.toml"
fi
# Only isolated SDK copy: include target toolchain's libm and compiler-rt
# for JS-compatible double math. No production SDK source altered.
python3 - "$SDK/tools/build.py" <<'PY'
import sys,pathlib,os
p=pathlib.Path(sys.argv[1]);s=p.read_text()
a='*b_libs, "-o", elf)'
b='*b_libs, "--start-group", str(toolchain() / "pi32v2/lib/r3/libm.a"), str(toolchain() / "pi32v2/lib/r3/libc.a"), str(toolchain() / "pi32v2/lib/r3/libcompiler-rt.a"), "--end-group", "-o", elf)'
assert s.count(a)==1
s=s.replace(a,b)
if os.environ.get("R34_DIAGNOSTIC_SOFTDOUBLE")=="1":
    a='errors.append(f"soft-double routines linked: {soft[:6]} (a double in the code)")'
    b='notes.append(f"DIAGNOSTIC ONLY - soft-double deliberately measured: {soft[:6]}")'
    assert s.count(a)==1
    s=s.replace(a,b)
p.write_text(s)
PY
cd "$SDK"
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" X0X_FONTSET=terminus
python3 tools/build.py r34diagnostic >"$OUT/build.log" 2>&1
FW="$SDK/r34diagnostic/build/r34diagnostic.fwsc"
mkdir -p "$OUT/work"
cd "$OUT"
sha256sum "$FW" > package.sha256
FM1_BENCH_WAV=out.raw FM1_BENCH_PANEL=panel.ppm FM1_BENCH_JSON=mesures.json "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$FW" --bench 14000 --midi none >run.log 2>&1
cat run.log mesures.json
