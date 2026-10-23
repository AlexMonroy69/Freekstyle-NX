#!/usr/bin/env bash
# Ejecuta el port bajo Xvfb siguiendo un guion de teclas y capturas.
# Uso: tools/run_seq.sh <carpeta_juego> <dir_salida> "<paso> <paso> ..."
#   Cada paso es  esperaN  (espera N segundos),  shot  (captura) o una tecla de xdotool (x, Return, Down, ...).
#   Ejemplo: tools/run_seq.sh work/game capturas "espera40 shot x espera6 shot Return espera8 shot"
# El juego se cierra al terminar el guion. Variables de entorno FK_* se pasan tal cual al runtime.
set -u
GAME="$1"; OUT="$2"; SCRIPT="$3"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/work/PS2Recomp/build-game/ps2xRuntime/ps2EntryRunner"
mkdir -p "$OUT"
pgrep -x Xvfb >/dev/null || (Xvfb :99 -screen 0 1280x720x24 >/dev/null 2>&1 &)
sleep 1
export DISPLAY=:99
(cd "$GAME" && exec "$BIN" ./SLES_507.53 > "$OUT/run.log" 2>&1) &
PID=$!
n=0
for step in $SCRIPT; do
  kill -0 $PID 2>/dev/null || break
  case "$step" in
    espera*) sleep "${step#espera}" ;;
    shot) n=$((n+1)); import -window root "$OUT/shot_$(printf %03d $n).png" 2>/dev/null ;;
    *) xdotool mousemove 640 360 2>/dev/null
       xdotool keydown "$step" 2>/dev/null; sleep 0.4; xdotool keyup "$step" 2>/dev/null ;;
  esac
done
kill $PID 2>/dev/null; sleep 1; kill -9 $PID 2>/dev/null
wait $PID 2>/dev/null
echo "terminado; capturas en $OUT"
