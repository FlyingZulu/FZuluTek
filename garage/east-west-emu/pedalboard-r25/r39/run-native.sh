#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
TC=$(realpath "${1:?toolchain dir}"); EMU=$(realpath "${2:?fm1-emu}")
ROOT=$(realpath "${3:?root with r34/r36}")
o=$(mktemp -d)
trap 'rm -rf "$o"' EXIT
CC="$TC/pi32v2/bin/clang"; LD="$TC/pi32v2/bin/ld"; OB="$TC/common/bin/objdump"; COPY="$TC/common/bin/objcopy"
"$CC" -target pi32v2 -mcpu=r3 -c "$ROOT/r34/target_start.S" -o "$o/start.o"
FLAGS="-target pi32v2 -mcpu=r3 -mfprev1 -ffp-contract=off -O2 -ffreestanding -fno-builtin -I$TC/pi32v2/include"
REAL="-DPB_REAL=float"
python3 "$ROOT/r34/gen_float.py" "$ROOT/r34/pb24.c" "$o/float.c"
python3 "$HERE/gen_stable.py" "$o/float.c" "$o/stable.c"
python3 "$HERE/gen_compensated.py" "$o/stable.c" "$o/comp.c" "$ROOT/r34/pb24.h" "$o/pb24.h"
python3 "$HERE/gen_pulse_opt.py" "$o/comp.c" "$o/pb24.c"
"$CC" $FLAGS $REAL -I"$o" -std=c11 -c "$o/pb24.c" -o "$o/pb24.o"
"$CC" $FLAGS -I"$ROOT/r36" -std=c11 -c "$ROOT/r36/modfx.c" -o "$o/modfx.o"
echo "type_rate_shimmer,status,pool_B,state_B,real_bytes,steps256,steps_per_frame,exact_float32_of512,max_delta,rms_delta"
for rate in 44100 48000;do
 for type in 100 21 16 15 19 20 23;do
   tag="$type-$rate-0"
   cc -std=c11 -O2 -ffp-contract=off $REAL -I"$o" -I"$ROOT/r36" -DHOST_TEST -DPB_TYPE="$type" -DPB_RATE="$rate" "$HERE/native_probe.c" "$o/pb24.c" "$ROOT/r36/modfx.c" -lm -o "$o/host"
   "$o/host" >"$o/host.txt"
   "$CC" $FLAGS $REAL -I"$o" -I"$ROOT/r36" -std=c11 -DPB_TYPE="$type" -DPB_RATE="$rate" -c "$HERE/native_probe.c" -o "$o/probe.o"
   "$LD" -T "$ROOT/r34/target.ld" "$o/start.o" "$o/probe.o" "$o/pb24.o" "$o/modfx.o" "$TC/pi32v2/lib/r3/libm.a" "$TC/pi32v2/lib/r3/libc.a" "$TC/pi32v2/lib/r3/libcompiler-rt.a" -o "$o/probe.elf"
   "$COPY" -O binary -j .text "$o/probe.elf" "$o/probe.bin"
   pc1=$("$OB" -t "$o/probe.elf"|awk '$NF=="mark_start"{print $1}')
   pc2=$("$OB" -t "$o/probe.elf"|awk '$NF=="mark_stop"{print $1}')
   test -n "$pc1";test -n "$pc2"
   for when in start stop;do
    pc="$pc1";test "$when" != stop || pc="$pc2"
    "$EMU" --bin "$o/probe.bin" --entry 0x02000000 --steps 35000000 --dump 0x01c10000 520 --break-pc "$pc" >"$o/$when.log" 2>&1
   done
   python3 "$ROOT/r34/native_compare.py" "$o/start.log" "$o/stop.log" "$o/host.txt" "$tag"
 done
done
"$OB" -h "$o/probe.elf" >&2
