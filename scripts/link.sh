#!/usr/bin/env bash
# Builds build/boot/<game>_boot from the port's own code, the translated modules (build/lib) and Meridian (CMakeLists.txt).
#   MERIDIAN_CMAKE_ARGS: more options for cmake, e.g. "-DNXRT_DEPS_DIR=/path"
set -euo pipefail
cd "$(dirname "$0")/.."
. ./game.sh
M=${MERIDIAN_DIR:-$PWD/meridian}
OPT=(-DMERIDIAN_DIR="$M" -DNXRT_FFMPEG_SYSTEM=ON -DNXRT_BUILD_TESTS=OFF)
[ -z "${NX_PYTHON:-}" ] || OPT+=(-DNX_PYTHON="$NX_PYTHON")
read -ra MORE <<< "${MERIDIAN_CMAKE_ARGS:-}" || true
# A hook put into one of the blocks that are switched off (#if 0) would build and never run.
awk '/^#if 0/{d=1} d&&/^#(endif|else)/{d=0} d&&/::install\(/{print FILENAME": "FNR": this hook is in a block that is not compiled:"$0; bad=1} END{exit bad}' "src/${GAME}_boot.cpp" >&2
# A build folder that was made in another place does not work any more.
was=$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' build/meridian/CMakeCache.txt 2>/dev/null) || was=
[ -z "$was" ] || [ "$was" -ef "$PWD" ] || rm -rf build/meridian
cmake -S . -B build/meridian -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ "${OPT[@]}" "${MORE[@]}"
cmake --build build/meridian -j "${JOBS:-$(($(nproc) > 1 ? $(nproc) - 1 : 1))}" --target "${GAME}_boot"
mkdir -p build/boot
cp -f "build/meridian/${GAME}_boot" "build/meridian/${GAME}_boot.map" build/boot/
cp -rf "$M/runtime/assets/fonts" "$M/runtime/assets/prompts" build/boot/       # the menu's letters and button pictures
