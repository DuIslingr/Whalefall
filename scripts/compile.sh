#!/usr/bin/env bash
# Compiles the translated modules (build/lift) into build/lib/nxmod_<module>.a, for the processor of this computer.
#   NX_NO_FMA=1   for any x86-64 processor: slower
set -euo pipefail
cd "$(dirname "$0")/.."
. ./game.sh
export INC=${MERIDIAN_DIR:-$PWD/meridian}/recomp/include
if [ -z "${CXXC:-}" ]; then command -v ccache >/dev/null && CXXC="ccache clang++" || CXXC=clang++; fi
export CXXC
J=${JOBS:-$(($(nproc) > 1 ? $(nproc) - 1 : 1))}
if [ -z "${JOBS:-}" ]; then      # with little memory: fewer at a time
  G=$(awk '/^MemTotal:/{print int($2/1048576)}' /proc/meminfo)
  if [ "$G" -lt 20 ]; then C=$((G * 2 / 5)); [ "$C" -lt 2 ] && C=2; [ "$J" -gt "$C" ] && J=$C; fi
fi
mkdir -p build/obj build/lib
ARCHF=
[ -n "${NX_NO_FMA:-}" ] || for f in sse4_2:sse4.2 popcnt:popcnt avx2:avx2 fma:fma f16c:f16c bmi2:bmi2; do
  ! grep -qw "${f%:*}" /proc/cpuinfo || ARCHF="$ARCHF -m${f#*:}"
done
export ARCHF
SIG="$CXXC $(${CXXC#ccache } --version | head -1) O2 inline-indirect no-finite-loops dynamic-denormals$ARCHF $(cat "$INC"/nxrecomp/*.h | md5sum | cut -c1-12)"
[ "$(cat build/obj/.flags 2>/dev/null)" = "$SIG" ] || rm -f build/obj/*/*.o
: > build/obj/todo.txt
for m in $MODULES; do
  mkdir -p "build/obj/$m"
  for s in build/lift/$m/*.cpp; do
    o=build/obj/$m/$(basename "${s%.cpp}").o
    [ "$o" -nt "$s" ] || echo "$s $o" >> build/obj/todo.txt
  done
done
echo "$(wc -l < build/obj/todo.txt) files to compile"
one() {
  set -- $1
  $CXXC -std=c++20 -O2 -w -fno-exceptions -fno-rtti -fno-stack-protector -fno-strict-aliasing -fno-finite-loops -ffp-contract=off -fno-math-errno -fdenormal-fp-math=dynamic \
    -mcx16 -DNX_INLINE_INDIRECT $ARCHF -I "$INC" -I "$(dirname "$1")" -c "$1" -o "$2" 2> "$2.err" || { echo "FAILED: $1"; head -20 "$2.err"; return 255; }
  rm -f "$2.err"
}
export -f one
xargs -a build/obj/todo.txt -d '\n' -P "$J" -I{} bash -c 'one "$@"' _ {}
echo "$SIG" > build/obj/.flags
for m in $MODULES; do
  rm -f "build/lib/nxmod_$m.a"
  ar rcs "build/lib/nxmod_$m.a" build/obj/$m/*.o
done
