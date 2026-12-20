#!/bin/sh
set -eu
TC=$(realpath "${1:?JieLi toolchains 20260730.1}");EMU=$(realpath "${2:?fm1-emu 0.6.0}"); O=$(realpath -m "${3:-native-out}")
cd "$(dirname "$0")";mkdir -p "$O"
CC="$TC/pi32v2/bin/clang"; LD="$TC/pi32v2/bin/ld"; OB="$TC/common/bin/objdump"; COPY="$TC/common/bin/objcopy"
"$CC" -target pi32v2 -mcpu=r3 -c native_start.S -o "$O/start.o"
for x in glo_r02.c test_glo.c; do
 "$CC" -target pi32v2 -mcpu=r3 -mfprev1 -O2 -ffreestanding -fno-builtin -Wall -Wextra -Werror -I. -I"$TC/pi32v2/include" -c "$x" -o "$O/${x%.c}.o"
done
"$LD" -T native.ld "$O/start.o" "$O/glo_r02.o" "$O/test_glo.o" "$TC/pi32v2/lib/r3/libc.a" "$TC/pi32v2/lib/r3/libcompiler-rt.a" -o "$O/probe.elf"
"$COPY" -O binary -j .text "$O/probe.elf" "$O/probe.bin"
pc=$("$OB" -t "$O/probe.elf" | awk '$NF=="probe_done"{print $1}')
"$EMU" --bin "$O/probe.bin" --entry 0x02000000 --steps 30000000 --dump 0x01c10000 9 --break-pc "$pc" > "$O/native-emu.log" 2>&1
"$OB" -h "$O/probe.elf" > "$O/native-sections.txt"
"$OB" -h "$O/glo_r02.o" > "$O/gate-sections.txt"
python3 - "$O/native-emu.log" <<'PY'
import re,sys
s=open(sys.argv[1]).read()
assert 'break c0 pc=' in s, s[-2000:]
words=[]
for line in s.splitlines():
    if re.match(r'^  0x01c100[0-9a-f]{2}:',line):
        words.extend(line.split(':',1)[1].split())
assert len(words)==9 and words[0]=='474c4f32' and words[2]=='00000000',words
print('\n'.join(words))
PY
