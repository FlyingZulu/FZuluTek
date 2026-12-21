#!/bin/bash
set -euo pipefail
D=$(cd "$(dirname "$0")"&&pwd); R=$(realpath "${1:?R15 original root}"); P=$(realpath "${2:?empty output folder}"); G=$(realpath "${3:?GLO R02 sources}")
I="$R/boost-r15-input"; B="$I/runs/usb-coop-ref/witness"; RT="$R/east-charge-input/runtime"; SDK="$I/sdk-coop"
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" C_INCLUDE_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/include" LIBRARY_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/lib"
test ! -e "$P/witness"; cp -a "$B" "$P/witness"; rm -rf "$P/witness/build"
cp "$D/native_glo.c" "$G/glo_r02.c" "$G/glo_r02.h" "$P/witness/east/"
python3 - "$P/witness/app.c" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1]);s=p.read_text()
a='void app_init(void){'; b='r11_service();if(r14_service()){r11_service();}'
assert s.count(a)==1 and s.count(b)>=1
s=s.replace(a,'void r31_control_init(void);void r31_control_tick(unsigned);\n'+a+'r31_control_init();',1)
s=s.replace(b,b+'r31_control_tick(za_load(&blocks));',1)
p.write_text(s)
PY
python3 "$SDK/tools/build.py" "$P/witness" > "$P/build.log" 2>&1
FM1_LCD_TIMED=1 FM1_BENCH_NOKEYS=1 FM1_DUMPRAM="$P/ram.bin" FM1_BENCH_JSON="$P/bench.json" "$RT/fm1-emu-0.6.0-linux-x86_64/fm1-live" --fwsc "$P/witness/build/boosttest.fwsc" --mhz 240 --bench 12000 > "$P/jit.log" 2>&1
python3 "$R/boost-r14-input/r13/publish/verify.py" "$P/witness/build/boosttest.elf" "$P/ram.bin" > "$P/verify.json" 2>"$P/verify.err" || true
python3 "$D/native-inspect.py" "$R" "$P" > "$P/metrics.json"
