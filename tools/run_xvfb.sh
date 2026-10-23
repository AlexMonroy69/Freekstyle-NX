#!/usr/bin/env bash
# Ejecuta el port bajo Xvfb, toma capturas cada N segundos y opcionalmente pulsa teclas.
# Uso: tools/run_xvfb.sh <carpeta_juego> <segundos> <dir_capturas> [intervalo] [tecla_cada_captura]
set -u
GAME="$1"; SECS="$2"; OUT="$3"; STEP="${4:-10}"; KEY="${5:-}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/work/PS2Recomp/build-game/ps2xRuntime/ps2EntryRunner"
mkdir -p "$OUT"
pgrep -x Xvfb >/dev/null || (Xvfb :99 -screen 0 1280x720x24 >/dev/null 2>&1 &)
sleep 1
export DISPLAY=:99
(cd "$GAME" && timeout "$SECS" "$BIN" ./SLES_507.53 > "$OUT/run.log" 2>&1) &
PID=$!
t=0
while kill -0 $PID 2>/dev/null; do
  sleep "$STEP"; t=$((t+STEP))
  import -window root "$OUT/shot_$(printf %04d $t).png" 2>/dev/null
  if [ -n "$KEY" ]; then
    # Mantener la tecla pulsada unos fotogramas (raylib lee el estado una vez por cuadro).
    xdotool mousemove 640 360 2>/dev/null
    xdotool keydown "$KEY" 2>/dev/null; sleep 0.4; xdotool keyup "$KEY" 2>/dev/null
  fi
done
wait $PID 2>/dev/null
echo "terminado; capturas en $OUT"
