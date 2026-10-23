#!/usr/bin/env bash
# Prueba el dibujador por GPU con las distintas formas de subir los datos (FK_GS_GPU_UPLOAD) y
# resume cuánto tarda cada una en carrera. Llega a la carrera solo (mando por guion), deja correr
# el juego unos segundos y lo cierra. Uso: tools/probar_gpu.sh [segundos_por_prueba] [modos]
#   p. ej.  tools/probar_gpu.sh 240 "4 1 3"
# En WSL usa la tarjeta con GALLIUM_DRIVER=d3d12 (se puede cambiar con la variable de entorno).
set -u
SECS="${1:-240}"
MODES="${2:-4}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/work/PS2Recomp/build-game/ps2xRuntime/ps2EntryRunner"
OUT="$ROOT/prueba-gpu"
mkdir -p "$OUT"
export GALLIUM_DRIVER="${GALLIUM_DRIVER:-d3d12}"
export MESA_D3D12_DEFAULT_ADAPTER_NAME="${MESA_D3D12_DEFAULT_ADAPTER_NAME:-NVIDIA}"

IN="450:x 400:x 300:start 150:down 60:x 150:x 150:x 150:x 150:x 200:x 60:down 30:down 30:down 30:down 30:right 30:right 60:x 470:x 200:x 200:x"
for i in $(seq 14); do IN="$IN 200:x"; done
IN="$IN 100:x*30000"

for m in $MODES; do
  echo "=== Probando FK_GS_GPU_UPLOAD=$m durante $SECS s (no toques nada) ==="
  (cd "$ROOT/work/game" && FK_GS_GPU=1 FK_PROF=1 FK_GS_GPU_UPLOAD=$m FK_INPUT="$IN" \
     timeout "$SECS" "$BIN" ./SLES_507.53 > "$OUT/modo$m.log" 2>&1)
done

echo
echo "================ RESUMEN (copia todo esto) ================"
for m in $MODES; do
  echo "--- modo $m"
  grep -a "\[fk-gpu\] OpenGL\|\[fk-gpu\] dibujador\|\[fk-gpu\] AVISO" "$OUT/modo$m.log" | head -3
  grep -a "\[fk-gpu\] por cuadro" "$OUT/modo$m.log" | tail -3
  grep -a "\[fk-prof\]" "$OUT/modo$m.log" | tail -2
  grep -ao "tick=[0-9]*" "$OUT/modo$m.log" | tail -1
done
