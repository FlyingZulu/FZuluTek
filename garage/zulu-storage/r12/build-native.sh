#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
TC=$(realpath r07/native-tools/jieli-linux-toolchains-20260730.1)
export JIELI_TOOLCHAIN="$TC" AC79_SDK="$(realpath r07/native-tools/ac79-sdk)" C_INCLUDE_PATH="$TC/pi32v2/include" LIBRARY_PATH="$TC/pi32v2/lib"
python3 r08/sdk-link/tools/build.py "$1"
