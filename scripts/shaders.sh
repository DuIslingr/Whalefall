#!/usr/bin/env bash
# Converts the shaders in your copy of the game for Vulkan: run/shader_cache. They belong to the game's owners: never share them.
#   SHADER_CONVERTER=<file>   a spirv_harness you built elsewhere
set -euo pipefail
cd "$(dirname "$0")/.."
M=${MERIDIAN_DIR:-$PWD/meridian}
C=${SHADER_CONVERTER:-$M/tools/shader-converter/bin/spirv_harness}
[ -x "$C" ] || { command -v dotnet >/dev/null || { echo "ERROR: the .NET SDK is missing: README.md, \"What you need\"" >&2; exit 1; }; "$M/tools/shader-converter/build.sh"; }
mkdir -p build/boot run/shader_cache
[ "$C" -ef build/boot/spirv_harness ] || cp -f "$C" build/boot/spirv_harness      # the game uses it too, for shaders it makes while running
# Again when the converter, the program or the add-ons changed.
SIG="$("$C" --version) $(md5sum < dump/exefs/main | cut -c1-12) $({ find -L dump/dlc -type f -printf '%P %s %T@\n' 2>/dev/null || true; } | LC_ALL=C sort | md5sum | cut -c1-12)"
[ "$(cat run/shader_cache/made_from.txt 2>/dev/null)" != "$SIG" ] || [ -z "$(ls -A run/shader_cache/spirv 2>/dev/null)" ] || { echo "up to date"; exit 0; }
"${NX_PYTHON:-python3}" -B "$M/addons/monolith/tools/shaders_from_dump.py" --dump dump --cache run/shader_cache/spirv --converter "$C" ${JOBS:+--jobs "$JOBS"}
echo "$SIG" > run/shader_cache/made_from.txt
