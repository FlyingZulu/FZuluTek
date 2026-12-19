#!/bin/sh
set -eu
TC=$(realpath "${1:?toolchain dir}"); EMU=$(realpath "${2:?fm1-emu}")
cd "$(dirname "$0")"
o=$(mktemp -d)
trap 'rm -rf "$o"' EXIT
CC="$TC/pi32v2/bin/clang"; LD="$TC/pi32v2/bin/ld"; OB="$TC/common/bin/objdump"; COPY="$TC/common/bin/objcopy"
"$CC" -target pi32v2 -mcpu=r3 -c target_start.S -o "$o/start.o"
FLAGS="-target pi32v2 -mcpu=r3 -mfprev1 -ffp-contract=off -O2 -ffreestanding -fno-builtin -I$TC/pi32v2/include"
SRC=pb24.c; REAL=""
if test "${R34_FLOAT:-0}" = 1;then
 python3 gen_float.py pb24.c "$o/pb24-float.c"; SRC="$o/pb24-float.c"; REAL="-DPB_REAL=float"
fi
"$CC" $FLAGS $REAL -I. -std=c11 -c "$SRC" -o "$o/pb24.o"
echo "type_rate_shimmer,status,pool_B,state_B,real_bytes,steps256,steps_per_frame,exact_float32_of512,max_delta,rms_delta"
for rate in ${PB_RATES:-44100 48000};do
 for type in ${PB_TYPES:-0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23};do
  shims=0;test "$type" != 14 || shims="0 1 2"
  for shim in $shims;do
   tag="$type-$rate-$shim"
   cc -std=c11 -O2 -ffp-contract=off $REAL -I. -DHOST_TEST -DPB_TYPE="$type" -DPB_RATE="$rate" -DPB_SHIMMER="$shim" native_probe.c "$SRC" -lm -o "$o/host"
   "$o/host" >"$o/host.txt"
   "$CC" $FLAGS $REAL -std=c11 -DPB_TYPE="$type" -DPB_RATE="$rate" -DPB_SHIMMER="$shim" -c native_probe.c -o "$o/probe.o"
   "$LD" -T target.ld "$o/start.o" "$o/probe.o" "$o/pb24.o" "$TC/pi32v2/lib/r3/libm.a" "$TC/pi32v2/lib/r3/libc.a" "$TC/pi32v2/lib/r3/libcompiler-rt.a" -o "$o/probe.elf"
   "$COPY" -O binary -j .text "$o/probe.elf" "$o/probe.bin"
   pc1=$("$OB" -t "$o/probe.elf"|awk '$NF=="mark_start"{print $1}')
   pc2=$("$OB" -t "$o/probe.elf"|awk '$NF=="mark_stop"{print $1}')
   test -n "$pc1";test -n "$pc2"
   for when in start stop;do
    pc="$pc1";test "$when" != stop || pc="$pc2"
    "$EMU" --bin "$o/probe.bin" --entry 0x02000000 --steps 35000000 --dump 0x01c10000 520 --break-pc "$pc" >"$o/$when.log" 2>&1
   done
   python3 native_compare.py "$o/start.log" "$o/stop.log" "$o/host.txt" "$tag"
  done
 done
done
"$OB" -h "$o/probe.elf" >&2
