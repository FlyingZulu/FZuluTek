#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
p=$1; reader=$2; rec=$3; ms=$4; frag=$5
S="$(realpath r07/sdk/fm1-base)"
mkdir -p "r12/$p"; cp -R r11/hostcompact/witness "r12/$p/witness"; rm -rf "r12/$p/witness/build"
python3 r12/resize.py "r12/$p/witness" "$reader" "$rec"
python3 r12/finish_guard.py "r12/$p/witness"
cp r12/pressure/pressure.h "r12/$p/witness/port/"
python3 r12/pressure.py "r12/$p/witness"
cp r11/hostcompact/run-profile.sh "r12/$p/"
if [[ "$frag" == 1 ]]; then cp r11/hostcompactfrag/fixture.c "r12/$p/"; else cp r11/hostcompact/fixture.c "r12/$p/"; fi
# Do not inadvertently build the host-only memory fixture as a native app.
sed -i '1i#ifndef PLAT_HOST\n#error host-only fixture\n#endif' "r12/$p/witness/app.c"
python3 r12/host-recovery.py "r12/$p"
cc -std=c99 -O2 -DPLAT_HOST -DFF_USE_MKFS=1 -I"$S/include" -I"$S/lib" -I"$S/tests" "r12/$p/fixture.c" -o "r12/$p/fixture"
python3 "$S/tools/build.py" "r12/$p/witness" --host > "r12/$p/build.log" 2>&1
(cd "r12/$p"; ZS_DURATION_MS="$ms" sh run-profile.sh simultaneous4 4 4ka 1 > profile.log)
grep -qx 'exit=0' "r12/$p/simultaneous4-run.log"; grep -qx 'fixture errors=0' "r12/$p/simultaneous4-verify.log"
rm "r12/$p/simultaneous4.img"
