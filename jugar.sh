#!/usr/bin/env bash
# Abre el juego (con la tarjeta gráfica) y guarda todo lo que imprime en logs/, con fecha y hora: escribir
# en la consola de Windows hace ir el juego más lento. Variables extra delante, p. ej.:
#   FK_PROF=1 ./jugar.sh      (al cerrar muestra los tiempos de [fk-prof])
ROOT="$(cd "$(dirname "$0")" && pwd)"
BIN="$ROOT/work/PS2Recomp/build-game/ps2xRuntime/ps2EntryRunner"
LOG="$ROOT/logs/$(date +%Y-%m-%d_%H-%M-%S).log"
if [ ! -x "$BIN" ]; then
  echo "No está compilado: corre primero ./build.sh <carpeta del disco>"
  exit 1
fi
mkdir -p "$ROOT/logs"
cd "$ROOT/work/game" || exit 1
echo "Jugando... (la salida va a $LOG)"
"$BIN" ./SLES_507.53 > "$LOG" 2>&1
echo
grep -a "\[fk-gpu\] OpenGL\|\[fk-gpu\] dibujador\|\[fk-gpu\] AVISO\|\[fk-gpu\] WSL" "$LOG" | head -4
if grep -aq "\[fk-prof\] tick" "$LOG"; then
  echo "--- últimos tiempos [fk-prof]:"
  grep -a "\[fk-prof\] tick" "$LOG" | tail -4 | cut -d'|' -f1
fi
if grep -aq "\[fk-tiron\]" "$LOG"; then
  echo "--- tirones (vsyncs de más de 35 ms): $(grep -ac '\[fk-tiron\] vsync' "$LOG"); los peores con el juego en marcha:"
  grep -a "\[fk-tiron\] vsync" "$LOG" | awk -F'hilo_vu cpu ' '$2+0 > 3' | sort -t: -k2 -n -r | head -6
  echo "--- cuadros lentos del GS en carrera (más de 2000 primitivas), los que más tardó el GS:"
  grep -a "\[fk-tiron\] gs" "$LOG" | awk 'match($0,/prims=[0-9]+/) && substr($0,RSTART+6,RLENGTH-6)+0 > 2000' \
    | awk '{match($0,/\| gs [0-9.]+/); print substr($0,RSTART+5,RLENGTH-5), $0}' | sort -n -r | cut -d' ' -f2- | head -6 | cut -c1-300
fi
echo
echo "(todo el registro está en $LOG)"
