#!/bin/sh
set -eu
W=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
name=$1; tracks=$2; geom=$3; timing=$4
img="$W/$name.img"; script="$W/$name.txt"; out="$W/$name-out"
"$W/fixture" "make$geom" "$img" > "$W/$name-make.log"
mkdir -p "$out"
{
 cat <<'SC'
wait 500
expect w_stage 0
tap PLAY
expect w_rejects 1
SC
 if [ "$tracks" = 1 ] || [ "$tracks" = 2 ]; then echo 'tap ENV'; fi
 if [ "$tracks" = 2 ]; then echo 'tap ENV'; fi
 echo "expect w_tracks $tracks"
 cat <<SC
tap SEL
wait 300
expect w_stage 1
usbdrive $img
wait 400
expect w_stage 2
master 4096
tap PLAY
wait ${ZS_DURATION_MS:-1500}
expect w_stage 3
expect w_blocks >200
expect w_empty 0
expect w_wrong 0
expect w_push_fail 0
tap SEL
expect w_stage 3
expect w_rejects 2
tap REC
wait 250
expect w_stage 0
expect w_published 1
tap SEL
wait 300
expect w_stage 2
tap PLAY
wait 300
expect w_stage 3
usbdrive out
wait 200
expect w_stage 4
expect w_empty >0
usbdrive $img
wait 300
expect w_stage 4
tap PLAY
expect w_rejects 3
tap REC
wait 250
expect w_stage 0
expect w_published 1
expect w_push_fail 0
SC
} > "$script"
rc=0
FM1B_HOST_USB_TIMING="$timing" "$W/witness/build/host/boosttest_host" "$script" "$out" > "$W/$name-run.log" 2>&1 || rc=$?
printf 'exit=%s\n' "$rc" >> "$W/$name-run.log"
if [ "$rc" = 0 ]; then
 "$W/fixture" "verify$geom" "$img" "$tracks" > "$W/$name-verify.log" 2>&1
fi
printf '%s tracks=%s geom=%s timing=%s rc=%s\n' "$name" "$tracks" "$geom" "$timing" "$rc"
grep -E 'w_empty|w_wrong|w_push_fail|w_published|exit=' "$W/$name-run.log"
if [ -f "$W/$name-verify.log" ]; then tail -n 2 "$W/$name-verify.log"; fi
