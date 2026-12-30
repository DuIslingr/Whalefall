#!/usr/bin/env bash
# Builds the port from your own copy of Xenoblade Chronicles X: Definitive Edition.
#   ./build.sh <game.nup>     unpacks the package into dump/ first
#   ./build.sh                uses dump/exefs and dump/romfs (and dump/dlc)
# Run it again after an update: only what changed is made anew.
#   MERIDIAN_DIR=<folder>     a Meridian of your own instead of meridian/        JOBS=<n>   how much runs at a time
set -euo pipefail
cd "$(dirname "$0")"
. ./game.sh
export MERIDIAN_DIR=${MERIDIAN_DIR:-$PWD/meridian}
stop() { echo "ERROR: $*" >&2; exit 1; }

[ -f "$MERIDIAN_DIR/tools/port/needs.sh" ] || stop "Meridian is missing: git submodule update --init"
CONVERTER=${SHADER_CONVERTER:-$MERIDIAN_DIR/tools/shader-converter/bin/spirv_harness} "$MERIDIAN_DIR/tools/port/needs.sh" || exit 1
# A release brings what the build would fetch.
[ ! -d deps ] || export NXRT_DEPS_DIR=$PWD/deps
[ ! -d python ] || export PYTHONPATH=$PWD/python${PYTHONPATH:+:$PYTHONPATH}
if [ -z "${NX_PYTHON:-}" ]; then
  if python3 -c 'import capstone, lz4, elftools' 2>/dev/null; then NX_PYTHON=$(command -v python3)
  elif [ -x .venv/bin/python ]; then NX_PYTHON=$PWD/.venv/bin/python
  else stop "Python packages are missing: python3 -m venv .venv && .venv/bin/pip install -r $MERIDIAN_DIR/recomp/requirements.txt"; fi
fi
export NX_PYTHON

[ $# = 0 ] || { echo "== Unpacking"; "$NX_PYTHON" -B "$MERIDIAN_DIR/tools/unpack_nup.py" "$1" --out dump; }
[ -f dump/exefs/main ] || stop "dump/exefs/main is missing: put your own copy of the game into dump/, or give its .nup file"
[ -d dump/romfs ] || stop "dump/romfs is missing"
id=$(od -An -v -tx1 -j64 -N20 dump/exefs/main | tr -d ' \n')
[ "$id" = "$BUILD_ID" ] || stop "this is another version of the game (build id $id): README.md names the one this port is made for"

echo "== Translating the game's program"; scripts/lift.sh
echo "== Compiling it"; scripts/compile.sh
echo "== Building the port"; scripts/link.sh
echo "== Converting the game's shaders"; scripts/shaders.sh
echo "Done. Start it with ./play.sh"
