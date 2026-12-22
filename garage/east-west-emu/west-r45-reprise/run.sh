#!/bin/bash
set -euo pipefail
D=$(dirname "$0")
phase=${2:-p900}
o=runs/$1-$phase
test ! -e "$o"
mkdir -p "$o"
(cd sdk; sha256sum -c ../g/parents/r42/SDK-COOP-CONTENT.sha256 >/dev/null)
(cd rt; sha256sum -c ../g/parents/r42/RUNTIME-PINS.sha256 >/dev/null)
python "$D/prepare.py" g "cases/$phase" "$o/witness" "bounded2048-s2-$phase" "$1" > "$o/prepare.log"
bash g/parents/r42/run-prepared.sh sdk rt "$o" 1 12000
(cd "$o/witness"; sha256sum app.c build/*.elf build/*.fwsc) > "$o/build.sha256"
