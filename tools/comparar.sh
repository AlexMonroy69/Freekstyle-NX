#!/usr/bin/env bash
# Compara la velocidad de varias configuraciones en la misma carrera (con los demás corredores
# cerca al empezar). Llega solo a la carrera (mando por guion), deja correr el juego y saca la
# media de las líneas [fk-prof] durante la carrera para cada configuración.
# Uso: tools/comparar.sh [segundos_por_prueba] ["config1" "config2" ...]
#   cada config es una lista de variables de entorno ("-" = sin cambios), p. ej.
#   tools/comparar.sh 200 "-" "FK_GS_FRONTEND_THREAD=1"
# En WSL usa la tarjeta con GALLIUM_DRIVER=d3d12 (se puede cambiar con la variable de entorno).
set -u
SECS="${1:-200}"
shift || true
if [ $# -eq 0 ]; then set -- "-" "FK_GS_FRONTEND_THREAD=1"; fi
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/work/PS2Recomp/build-game/ps2xRuntime/ps2EntryRunner"
OUT="$ROOT/prueba-comparar"
mkdir -p "$OUT"
export GALLIUM_DRIVER="${GALLIUM_DRIVER:-d3d12}"
export MESA_D3D12_DEFAULT_ADAPTER_NAME="${MESA_D3D12_DEFAULT_ADAPTER_NAME:-NVIDIA}"

IN="450:x 400:x 300:start 150:down 60:x 150:x 150:x 150:x 150:x 200:x 60:down 30:down 30:down 30:down 30:right 30:right 60:x 470:x 200:x 200:x"
for i in $(seq 14); do IN="$IN 200:x"; done
IN="$IN 100:x*30000"

n=0
for cfg in "$@"; do
  n=$((n + 1))
  echo "=== Prueba $n: ${cfg} durante $SECS s (no toques nada) ==="
  envs=()
  [ "$cfg" != "-" ] && read -r -a envs <<< "$cfg"
  (cd "$ROOT/work/game" && env FK_GS_GPU=1 FK_PROF=1 FK_INPUT="$IN" "${envs[@]}" \
     timeout "$SECS" "$BIN" ./SLES_507.53 > "$OUT/prueba$n.log" 2>&1)
done

echo
echo "================ RESUMEN (copia todo esto) ================"
n=0
for cfg in "$@"; do
  n=$((n + 1))
  echo "--- prueba $n: $cfg"
  grep -a "\[fk-gs\] paquetes\|\[fk-gpu\] dibujador" "$OUT/prueba$n.log" | head -2
  grep -a "\[fk-prof\] tick" "$OUT/prueba$n.log" | awk '
    { match($0,/tick=[0-9]+/); t=substr($0,RSTART+5,RLENGTH-5)+0
      if (t < 4300) next
      match($0,/total=[0-9.]+/); tot=substr($0,RSTART+6,RLENGTH-6)
      match($0,/vu1=[0-9.]+/); vu=substr($0,RSTART+4,RLENGTH-4)
      cpu=0; if (match($0,/hilo_vu cpu [0-9.]+/)) cpu=substr($0,RSTART+12,RLENGTH-12)
      ee=0; if (match($0,/hilo_ee cpu [0-9.]+/)) ee=substr($0,RSTART+12,RLENGTH-12)
      oc=0; if (match($0,/vu_ocioso [0-9.]+/)) oc=substr($0,RSTART+10,RLENGTH-10)
      match($0,/gif=[0-9.]+/); gif=substr($0,RSTART+4,RLENGTH-4)
      match($0,/ gs=[0-9.]+/); gs=substr($0,RSTART+4,RLENGTH-4)
      match($0,/espera=[0-9.]+/); ew=substr($0,RSTART+7,RLENGTH-7)
      match($0,/espera_vu=[0-9.]+/); ev=substr($0,RSTART+10,RLENGTH-10)
      match($0,/vu0=[0-9.]+/); v0=substr($0,RSTART+4,RLENGTH-4)
      if (tot+0 > mx) mx=tot+0
      s+=tot; v+=vu; c+=cpu; e+=ee; o+=oc; g+=gif; q+=gs; w+=ew; wv+=ev; z+=v0; k++ }
    END { if (k == 0) { print "  (no llegó a la carrera)"; exit }
          printf "  carrera (%d muestras): total=%.1f (peor %.1f) vu1=%.1f hilo_vu cpu=%.1f gif=%.1f gs=%.1f ms por cuadro\n", k, s/k, mx, v/k, c/k, g/k, q/k
          printf "  hilo del juego (EE): cpu %.1f ms; esperó al GS %.1f y a VU1 %.1f ms; vu0=%.1f | hilo de VU1 sin trabajo %.1f ms\n", e/k, w/k, wv/k, z/k, o/k }'
  grep -ao "tick=[0-9]*" "$OUT/prueba$n.log" | tail -1
done
