#!/bin/bash
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"; I="$ROOT/boost-r15-input"; P="$I/runs/${OWNER_CASE:-full-west-native}"
B="$ROOT/east-boost-r03-input/reconstructed/witness"; RT="$ROOT/east-charge-input/runtime"; SDK="$ROOT/east-boost-r03-input/sdk-link"
D="$I/donors"; G="$I/west-replay/generated"
export JIELI_TOOLCHAIN="$RT/jieli-linux-toolchains-20260730.1" AC79_SDK="$RT/ac79-sdk" C_INCLUDE_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/include" LIBRARY_PATH="$RT/jieli-linux-toolchains-20260730.1/pi32v2/lib"
mkdir -p "$P";test ! -e "$P/witness";cp -R "$B" "$P/witness"
W="$P/witness/east"; cp "$D/pcm-integration/"{west_voice.c,west_voice.h,pcm_source.h} "$W";cp "$D/r26/"{n2_core.h,n2_table.h} "$W";cp "$D/pcm-compact/"{zulu_pcm.c,zulu_pcm.h} "$W";cp "$D/r28/"{bank_route.c,bank_route.h} "$W";cp "$D/r30/"{scoped.c,scoped.h} "$W";cp "$G/voice.c" "$W";cp "${READER:-$G/reader.c}" "$W/reader.c";cp "$ROOT/boost-r15-west-owner/owner-probe.c" "$W"
# Keep the owner active in the actual native build; no DSP code transformed.
sed -i 's/o2_cflags = \[/o2_cflags = ["-DR29_CUBIC","-DR29_SOFT",/' "$P/witness/fm1.toml"
sed -i '/#include "east\/bench.h"/a void r15_owner_init(void);void r15_owner_render(void);' "$P/witness/app.c"
# R12 helper is separate; call once in app_init and in actual background loop.
sed -i 's/void app_init(void){/void app_init(void){r15_owner_init();/;s/void app_loop(void){/void app_loop(void){r15_owner_render();/' "$P/witness/app.c"
python3 "$SDK/tools/build.py" "$P/witness" > "$P/build.log" 2>&1
