#!/usr/bin/env bash
# Reconstruye el port nativo de Freekstyle (SLES-50753, PAL) para PC/Linux.
# Requisitos: git, cmake >= 3.21, ninja, g++ 13+, libs de X11/OpenGL (raylib).
# Uso: ./build.sh /ruta/a/carpeta_del_disco   (la que tiene SLES_507.53, FREEKDAT.PS2, MODULES, SXDATA)
# Variables opcionales: FAST=1 compila sin LTO (enlaza en segundos; útil para depurar).
set -euo pipefail

GAME_DIR="${1:?Indica la carpeta con los archivos del disco}"
ROOT="$(cd "$(dirname "$0")" && pwd)"
WORK="$ROOT/work"
PS2RECOMP_COMMIT="eb8688b2fd191129f103a39543002c005b33409c"

mkdir -p "$WORK"
cd "$WORK"

# 1. PS2Recomp en la versión usada
if [ ! -d PS2Recomp ]; then
  git clone --recurse-submodules https://github.com/ran-j/PS2Recomp.git
fi
cd PS2Recomp
if [ "$(git rev-parse HEAD)" != "$(git rev-parse "$PS2RECOMP_COMMIT^{commit}")" ]; then
  git checkout -q -f "$PS2RECOMP_COMMIT"
fi
git submodule update --init --recursive
# Los parches se aplican en un árbol aparte y solo se copian los archivos cuyo contenido cambió:
# así una versión nueva de los parches se aplica entera, y una recompilación posterior solo
# recompila lo que de verdad cambió (las carpetas build-* se conservan).
PATCHED="$WORK/.ps2recomp-parcheado"
rm -rf "$PATCHED"; git worktree prune
git worktree add -f -q --detach "$PATCHED" "$PS2RECOMP_COMMIT"
for p in "$ROOT"/runtime-patches/*.patch; do
  (cd "$PATCHED" && git apply "$p") && echo "Parche aplicado: $(basename "$p")"
done
CHANGED=$( { (cd "$PATCHED" && git add -A >/dev/null && git diff --cached --name-only HEAD);
             git diff --name-only HEAD; git ls-files --others --exclude-standard; } |
           grep -v '^build-' | grep -v '^ps2xRuntime/src/runner/' | grep -v '^ps2xRuntime/include/ps2_recompiled' | sort -u)
n=0
for f in $CHANGED; do
  if [ -f "$PATCHED/$f" ]; then
    if ! cmp -s "$PATCHED/$f" "$f"; then mkdir -p "$(dirname "$f")"; cp "$PATCHED/$f" "$f"; n=$((n+1)); fi
  elif [ -e "$f" ]; then
    rm -f "$f"; n=$((n+1))
  fi
done
git worktree remove --force "$PATCHED"
echo "Archivos del runtime actualizados: $n"

# 2. Herramientas (analizador y recompilador)
cmake -S . -B build-tools -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DPS2X_BUILD_RUNTIME=OFF -DPS2X_BUILD_TEST=OFF -DPS2X_BUILD_STUDIO=OFF
cmake --build build-tools

# 3. Recompilar el ejecutable del juego a C++
REC="$WORK/recomp"
rm -rf "$REC" && mkdir -p "$REC/output"
ELF="$(find "$GAME_DIR" -maxdepth 1 -iname 'SLES_507.53' | head -1)"
cp "$ELF" "$REC/SLES_507.53"
cp "$ROOT/recomp/config.toml" "$ROOT/recomp/funcmap.csv" "$REC/"
(cd "$REC" && "$WORK/PS2Recomp/build-tools/ps2xRecomp/ps2_recomp" config.toml > recomp.log 2>&1)
echo "Errores de recompilación: $(grep -c '\[error\]' "$REC/recomp.log" || true)"

# 4. Integrar el código generado en el runtime
RUNNER="$WORK/PS2Recomp/ps2xRuntime/src/runner"
INC="$WORK/PS2Recomp/ps2xRuntime/include"
# Solo se copian los que cambiaron (si no, cada compilación recompilaría los 3700 archivos)
for f in "$REC"/output/*.cpp; do b=$(basename "$f"); cmp -s "$f" "$RUNNER/$b" || cp "$f" "$RUNNER/$b"; done
for f in "$REC"/output/*.h; do b=$(basename "$f"); cmp -s "$f" "$INC/$b" || cp "$f" "$INC/$b"; done
for f in "$RUNNER"/sub_*.cpp "$RUNNER"/entry_*.cpp; do [ -e "$REC/output/$(basename "$f")" ] || rm -f "$f"; done

# 5. Compilar el runtime con el juego
cmake -S . -B build-game -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-msse4.1" \
  -DPS2X_BUILD_RECOMP=OFF -DPS2X_BUILD_ANALYZER=OFF -DPS2X_BUILD_TEST=OFF \
  -DPS2X_BUILD_STUDIO=OFF -DPS2X_ENABLE_DEBUG_UI=OFF -DPS2X_ENABLE_FFMPEG=OFF \
  -DPS2X_ENABLE_AGRESSIVE_LOGS=OFF \
  -DPS2X_DISABLE_IPO=$([ "${FAST:-0}" = 1 ] && echo ON || echo OFF) \
  -DFK_VU_AOT_ELF="$REC/SLES_507.53"
cmake --build build-game

# 6. Carpeta del juego con nombres en mayúsculas (como en el ISO9660 del disco)
"$ROOT/tools/prepare_game_dir.sh" "$GAME_DIR" "$WORK/game"

echo
echo "Listo. Para jugar:  ./jugar.sh"
echo "  (o a mano: cd \"$WORK/game\" && \"$WORK/PS2Recomp/build-game/ps2xRuntime/ps2EntryRunner\" ./SLES_507.53)"
