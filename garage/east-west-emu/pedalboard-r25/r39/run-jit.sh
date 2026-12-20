#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
RT=$(realpath "${1:?prepared R22 toolchain}")
OUT=$(realpath "${2:?fresh output directory}")
ROOT=$(realpath "${3:?root with r34 and r36}")
SDK="$OUT/fm1-base"
test ! -e "$SDK"
cp -a "$RT/fm1-base" "$SDK"
cp -a "$HERE/diagnostic" "$SDK/r39diagnostic"
DSP="$SDK/r39diagnostic/dsp"
python3 "$ROOT/r34/gen_float.py" "$ROOT/r34/pb24.c" "$OUT/float.c"
python3 "$HERE/gen_stable.py" "$OUT/float.c" "$OUT/stable.c"
python3 "$HERE/gen_compensated.py" "$OUT/stable.c" "$OUT/comp.c" "$ROOT/r34/pb24.h" "$DSP/pb24.h"
python3 "$HERE/gen_pulse_opt.py" "$OUT/comp.c" "$DSP/pb24.c"
cp "$ROOT/r36/modfx.c" "$ROOT/r36/modfx.h" "$DSP/"
# Link the single-precision libm, no weakening stock SDK guards.
python3 - "$SDK/tools/build.py" <<'PY'
import sys,pathlib
p=pathlib.Path(sys.argv[1]);s=p.read_text()
a='*b_libs, "-o", elf)'
b='*b_libs, "--start-group", str(toolchain() / "pi32v2/lib/r3/libm.a"), str(toolchain() / "pi32v2/lib/r3/libc.a"), str(toolchain() / "pi32v2/lib/r3/libcompiler-rt.a"), "--end-group", "-o", elf)'
assert s.count(a)==1
p.write_text(s.replace(a,b))
PY
cd "$SDK"
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" X0X_FONTSET=terminus
python3 tools/build.py r39diagnostic >"$OUT/build.log" 2>&1
FW="$SDK/r39diagnostic/build/r39diagnostic.fwsc"
cd "$OUT"
sha256sum "$FW" > package.sha256
FM1_BENCH_WAV=out.raw FM1_BENCH_PANEL=panel.ppm FM1_BENCH_JSON=mesures.json "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$FW" --bench 14000 --midi none >run.log 2>&1
cat run.log mesures.json
