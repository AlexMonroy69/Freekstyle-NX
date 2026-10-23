#!/usr/bin/env bash
# Compila el port de Freekstyle para Nintendo Switch (homebrew .nro, libnx).
# Antes hay que haber ejecutado ./build.sh una vez: deja el runtime parcheado, el código del juego
# recompilado y la herramienta vu1aot_gen del PC, que esta compilación usa.
#
# Requisitos: devkitPro con switch-dev, switch-sdl2, switch-mesa, switch-glad y switch-cmake
#   (sudo dkp-pacman -S switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake)
# Uso: ./build-switch.sh [carpeta de la microSD]
#   Si se da la carpeta (p. ej. /mnt/d), copia freekstyle.nro a <carpeta>/switch/freekstyle/.
# Variables opcionales:
#   SSE2NEON_DIR=/ruta/con/sse2neon.h   (si no hay internet para descargarlo)
#   JOBS=n                              (hilos de compilación; por defecto todos)
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
WORK="$ROOT/work"
SRC="$WORK/PS2Recomp"
export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"

[ -d "$DEVKITPRO/libnx" ] || { echo "No encuentro devkitPro en $DEVKITPRO"; exit 1; }
[ -x "$SRC/build-game/ps2xRuntime/vu1aot_gen" ] || { echo "Falta build-game/ps2xRuntime/vu1aot_gen: ejecuta antes ./build.sh"; exit 1; }
[ -f "$WORK/recomp/SLES_507.53" ] || { echo "Falta work/recomp/SLES_507.53: ejecuta antes ./build.sh"; exit 1; }

EXTRA=()
if [ -d "$SRC/build-game/_deps/raylib-src" ]; then
  EXTRA+=("-DFETCHCONTENT_SOURCE_DIR_RAYLIB=$SRC/build-game/_deps/raylib-src")
fi
if [ -n "${SSE2NEON_DIR:-}" ]; then
  EXTRA+=("-DFETCHCONTENT_SOURCE_DIR_SSE2NEON=$SSE2NEON_DIR")
fi

cd "$SRC"
cmake -S . -B build-switch -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/Switch.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DPS2X_BUILD_RECOMP=OFF -DPS2X_BUILD_ANALYZER=OFF -DPS2X_BUILD_TEST=OFF -DPS2X_BUILD_STUDIO=OFF \
  -DPS2X_ENABLE_DEBUG_UI=OFF -DPS2X_ENABLE_FFMPEG=OFF -DPS2X_ENABLE_AGRESSIVE_LOGS=OFF \
  -DPS2X_DISABLE_IPO=ON -DPS2X_ENABLE_SCCACHE=OFF \
  -DFK_VU_AOT_ELF="$WORK/recomp/SLES_507.53" \
  -DFK_VU_AOT_GEN="$SRC/build-game/ps2xRuntime/vu1aot_gen" \
  "${EXTRA[@]}"
cmake --build build-switch -j "${JOBS:-$(nproc)}"

NRO="$SRC/build-switch/ps2xRuntime/freekstyle.nro"
echo "Listo: $NRO"
if [ -n "${1:-}" ]; then
  mkdir -p "$1/switch/freekstyle"
  cp "$NRO" "$1/switch/freekstyle/freekstyle.nro"
  echo "Copiado a $1/switch/freekstyle/freekstyle.nro"
fi
