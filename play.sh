#!/usr/bin/env bash
# Starts Xenoblade Chronicles X: Definitive Edition. Settings, saves, mods and caches are in run/.
cd "$(dirname "$0")" || exit 1
TOP=$PWD
mkdir -p run && cd run || exit 1
for f in nxrt.ini controls.ini; do [ -e $f ] || { cp "$TOP/defaults/$f" $f.new && mv $f.new $f; } || { echo "ERROR: could not write run/$f" >&2; exit 1; }; done

# MangoHud's Vulkan layer crashes the port. XCX_MANGOHUD=1 tries it anyway.
if [ "${XCX_MANGOHUD:-0}" != 1 ]; then export MANGOHUD=0 DISABLE_MANGOHUD=1; fi
export XC2_301_BOOTPARAM=1 XC2_301_VAMM=1
export NXRT_FS_SAVE_DIR="$PWD/save" NXRT_INI="$PWD/nxrt.ini" NXRT_AUDIO_SINK=${NXRT_AUDIO_SINK:-auto}

exec "$TOP/build/boot/xcx_boot" --exefs "$TOP/dump/exefs" --gfx window "$@"
