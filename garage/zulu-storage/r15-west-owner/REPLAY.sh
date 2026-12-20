#!/bin/bash
set -eu
cd "$(dirname "$0")"
ROOT="$(cd .. && pwd)"; I="$ROOT/boost-r15-input"; SDK="$ROOT/east-boost-r03-input/sdk-link"
test ! -e "$I/sdk-probe" && cp -RL "$SDK" "$I/sdk-probe"
test ! -e "$I/sdk-coop" && cp -RL "$SDK" "$I/sdk-coop"
python3 verify-donors.py
python3 sdk_probe.py "$I/sdk-probe" 0
python3 sdk_probe.py "$I/sdk-coop" 1
python3 test-usb.py "$I/sdk-coop"
./master-oracle.sh
pick(){ [[ "$1" =~ ${SELECT_CASES:-usb-probe|usb-coop-ref|musical-mac12} ]]; }
if pick coop-alt1;then FAST=2 HOT=0 ALT=1 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-alt1 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick coop-alt2;then FAST=2 HOT=0 ALT=2 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-alt2 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick coop-alt3;then FAST=2 HOT=0 ALT=3 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-alt3 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick coop-alt4;then FAST=2 HOT=0 ALT=4 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-alt4 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick coop-alt5;then FAST=2 HOT=0 ALT=5 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-alt5 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick coop-alt6;then FAST=2 HOT=0 ALT=6 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-alt6 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick coop-mac-0;then FAST=5 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-mac-0 2048 2048 256 0 900 12 0 -1 0 0 0 0 0;fi
if pick coop-mac-1;then FAST=5 HOT=7 ALT=1 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-mac-1 2048 2048 256 0 900 12 0 -1 0 0 0 0 0;fi
if pick coop-mac-2;then FAST=5 HOT=7 ALT=2 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-mac-2 2048 2048 256 0 900 12 0 -1 0 0 0 0 0;fi
if pick coop-mac-4;then FAST=5 HOT=7 ALT=4 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-mac-4 2048 2048 256 0 900 12 0 -1 0 0 0 0 0;fi
if pick coop-mac12-0;then FAST=5 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-mac12-0 2048 2048 256 0 900 12000 0 -1 0 0 0 0 0;fi
if pick coop-mac12-1;then FAST=5 HOT=7 ALT=1 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-mac12-1 2048 2048 256 0 900 12000 0 -1 0 0 0 0 0;fi
if pick coop-mac12-2;then FAST=5 HOT=7 ALT=2 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-mac12-2 2048 2048 256 0 900 12000 0 -1 0 0 0 0 0;fi
if pick coop-mac12-4;then FAST=5 HOT=7 ALT=4 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-mac12-4 2048 2048 256 0 900 12000 0 -1 0 0 0 0 0;fi
if pick coop-sched-0-4-36000-128;then FAST=2 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-sched-0-4-36000-128 2048 2048 128 0 900 12000 0 0 4 36000 0 0 1;fi
if pick coop-sched-0-8-60000-256;then FAST=2 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-sched-0-8-60000-256 2048 2048 256 0 900 12000 0 0 8 60000 0 0 1;fi
if pick coop-sched-1-10-90000-256;then FAST=2 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-sched-1-10-90000-256 2048 2048 256 0 900 12000 0 1 10 90000 0 0 1;fi
if pick coop-sched-1-8-36000-256;then FAST=2 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-sched-1-8-36000-256 2048 2048 256 0 900 12000 0 1 8 36000 0 0 1;fi
if pick coop-sched-1-8-60000-128;then FAST=2 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh coop-sched-1-8-60000-128 2048 2048 128 0 900 12000 0 1 8 60000 0 0 1;fi
if pick hot-4096;then FAST=2 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 bash run.sh hot-4096 4096 4096 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick hot-direct;then FAST=2 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 bash run.sh hot-direct 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick hot-sched;then FAST=2 HOT=7 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 bash run.sh hot-sched 2048 2048 128 0 900 12000 0 1 12 90000 0 0 1;fi
if pick musical-mac;then FAST=5 HOT=0 ALT=0 RAMFIR=0 TRACE=0 MASTER=1 SDKCOPY="$I/sdk-coop" bash run.sh musical-mac 2048 2048 256 0 900 12 0 -1 0 0 0 0 0;fi
if pick musical-mac12;then FAST=5 HOT=0 ALT=0 RAMFIR=0 TRACE=0 MASTER=1 SDKCOPY="$I/sdk-coop" bash run.sh musical-mac12 2048 2048 256 0 900 12000 0 -1 0 0 0 0 0;fi
if pick ram-4096;then FAST=2 HOT=0 ALT=0 RAMFIR=1 TRACE=0 MASTER=0 bash run.sh ram-4096 4096 4096 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick ram-direct;then FAST=2 HOT=0 ALT=0 RAMFIR=1 TRACE=0 MASTER=0 bash run.sh ram-direct 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick ram-sched;then FAST=2 HOT=0 ALT=0 RAMFIR=1 TRACE=0 MASTER=0 bash run.sh ram-sched 2048 2048 256 0 900 12000 0 1 12 90000 0 0 1;fi
if pick schedA;then FAST=2 HOT=0 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 bash run.sh schedA 2048 2048 256 0 900 12000 0 0 8 36000 0 0 1;fi
if pick trace2048;then FAST=2 HOT=0 ALT=0 RAMFIR=0 TRACE=1 MASTER=0 bash run.sh trace2048 2048 2048 256 0 900 6000 0 -1 0 0 0 0 1;fi
if pick trace4096;then FAST=2 HOT=0 ALT=0 RAMFIR=0 TRACE=1 MASTER=0 bash run.sh trace4096 4096 4096 256 0 900 6000 0 -1 0 0 0 0 1;fi
if pick usb-coop-ref;then FAST=2 HOT=0 ALT=0 RAMFIR=0 TRACE=0 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh usb-coop-ref 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick usb-coop-trace;then FAST=2 HOT=0 ALT=0 RAMFIR=0 TRACE=1 MASTER=0 SDKCOPY="$I/sdk-coop" bash run.sh usb-coop-trace 2048 2048 256 0 900 12000 0 -1 0 0 0 0 1;fi
if pick usb-probe;then FAST=2 HOT=0 ALT=0 RAMFIR=0 TRACE=1 MASTER=0 SDKCOPY="$I/sdk-probe" bash run.sh usb-probe 2048 2048 256 0 900 6000 0 -1 0 0 0 0 1;fi
# The original full voice and the F32 reader with identical host masters remain refused.
if pick full-west-native; then bash owner-build.sh && { echo "unexpected acceptance"; exit 1; } || true; fi
if pick full-west-f32-reader; then bash reader-f32-test.sh; OWNER_CASE=full-west-f32-reader READER="$I/reader-f32/reader.c" bash owner-build.sh && { echo "unexpected acceptance"; exit 1; } || true; fi
python3 collect.py
