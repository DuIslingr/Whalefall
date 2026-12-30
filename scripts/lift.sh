#!/usr/bin/env bash
# Translates the game's modules to C++: build/lift/<module>. Without arguments all of them.
set -euo pipefail
cd "$(dirname "$0")/.."
. ./game.sh
MERIDIAN=${MERIDIAN_DIR:-$PWD/meridian}
export PYTHONPATH=$MERIDIAN/recomp${PYTHONPATH:+:$PYTHONPATH}
J=${JOBS:-$(($(nproc) > 1 ? $(nproc) - 1 : 1))}
if [ -z "${JOBS:-}" ]; then      # with little memory: fewer at a time
  G=$(awk '/^MemTotal:/{print int($2/1048576)}' /proc/meminfo)
  if [ "$G" -lt 20 ]; then C=$((G * 2 / 5)); [ "$C" -lt 2 ] && C=2; [ "$J" -gt "$C" ] && J=$C; fi
fi
# Again when the module, the translator or the module's list of hook places changed: an update brings hooks an old translation lacks.
TOOL=$(find "$MERIDIAN/recomp/nxrecomp" lift -name '*.py' -print0 | LC_ALL=C sort -z | xargs -0 cat | md5sum | cut -c1-12)
MISSED=$(find build/boot -maxdepth 1 -name '*_missed.txt' 2>/dev/null | head -n 1) || true      # none before the first build. Functions a run called that no translation had: the program writes them there
for m in ${*:-$MODULES}; do
  case $m in main) b=0x7100000000;; sdk) b=0x7500000000;; subsdk0) b=0x7600000000;; subsdk1) b=0x7640000000;;
             subsdk2) b=0x7680000000;; subsdk3) b=0x76C0000000;; rtld) b=0x7700000000;; *) echo "unknown module $m" >&2; exit 1;; esac
  s=sites/sites-$m.txt; [ -f "$s" ] || s=
  [ -f "dump/exefs/$m" ] || { echo "ERROR: dump/exefs/$m is missing" >&2; exit 1; }
  SIG="$TOOL $(cat ${s:+"$s"} ${MISSED:+"$MISSED"} </dev/null | md5sum | cut -c1-12) $(md5sum < "dump/exefs/$m" | cut -c1-12)"
  if [ -f "build/lift/$m/module_$m.cpp" ] && [ "$(cat "build/lift/$m/.sig" 2>/dev/null)" = "$SIG" ]; then echo "$m: up to date"; continue; fi
  echo "$m"
  "${NX_PYTHON:-python3}" -B -u -c "
import sys; from nxrecomp.program import lift_module
spec={'kind':'nso','path':sys.argv[1],'base':int(sys.argv[2],16),'name':sys.argv[3],'game':'lift/config.py','patches':None,
      'sites':sys.argv[4] or None,'census':None,'counters':None,'fps_sites':None,'index':None,'missed':sys.argv[7] or None}
lift_module(spec, sys.argv[5], jobs=int(sys.argv[6]), bucket=0x40000)
" "dump/exefs/$m" $b "$m" "$s" "build/lift/$m" "$J" "$MISSED"
  echo "$SIG" > "build/lift/$m/.sig"
done
