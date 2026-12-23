#!/usr/bin/env bash
# Rehace runtime-patches/0003-*.patch con todo lo cambiado en work/PS2Recomp respecto a la versión
# base de PS2Recomp + los parches 0001 y 0002. Úsalo después de tocar el runtime, antes de hacer commit,
# y comprueba al final que aplicar 0001+0002+0003 sobre la base da exactamente el árbol de trabajo.
# PS2RECOMP=/ruta usa otro árbol en lugar de work/PS2Recomp.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="${PS2RECOMP:-$ROOT/work/PS2Recomp}"
BASE="eb8688b2fd191129f103a39543002c005b33409c"
OUT="$ROOT/runtime-patches/0003-texturas-pantalla-depuracion.patch"
TMP="$(mktemp -d)"
trap 'cd "$SRC"; git worktree remove --force "$TMP/a" 2>/dev/null || true; git worktree remove --force "$TMP/b" 2>/dev/null || true; rm -rf "$TMP"' EXIT

cd "$SRC"
# Archivos cambiados o nuevos (sin carpetas de compilación ni el código generado del juego)
{ git diff --name-only "$BASE"; git ls-files --others --exclude-standard; } | sort -u |
  grep -v '^build-' | grep -v '^ps2xRuntime/src/runner/' | grep -v 'ps2_recompiled' > "$TMP/lista"

git worktree add -f -q --detach "$TMP/a" "$BASE"
cd "$TMP/a"
git apply "$ROOT/runtime-patches/0001-dmac-y-sif-iop.patch"
git apply "$ROOT/runtime-patches/0002-ipu-dma-heap-audio-video.patch"
git add -A
git -c user.name=base -c user.email=base@localhost commit -q -m base
while IFS= read -r f; do
  if [ -e "$SRC/$f" ]; then mkdir -p "$(dirname "$f")"; cp "$SRC/$f" "$f"; else rm -f "$f"; fi
done < "$TMP/lista"
git add -A
git diff --cached --binary HEAD > "$OUT"
echo "Parche rehecho: $OUT ($(wc -c < "$OUT") bytes)"

# Comprobación
cd "$SRC"
git worktree add -f -q --detach "$TMP/b" "$BASE"
cd "$TMP/b"
for p in "$ROOT"/runtime-patches/*.patch; do git apply "$p"; done
bad=0
while IFS= read -r f; do
  if [ -e "$SRC/$f" ] && ! cmp -s "$SRC/$f" "$f"; then echo "DISTINTO: $f"; bad=$((bad+1)); fi
done < "$TMP/lista"
[ "$bad" = 0 ] && echo "Comprobado: los parches reproducen el árbol de trabajo" || { echo "$bad archivos distintos"; exit 1; }
