#!/usr/bin/env bash
# Crea una copia (con enlaces duros si se puede) de la carpeta del disco con todos los nombres
# en MAYÚSCULAS, como los devuelve el ISO9660 del juego. Añade SYSTEM.CNF si falta.
# Uso: tools/prepare_game_dir.sh <carpeta_origen> <carpeta_destino>
set -euo pipefail
SRC="$1"; DST="$2"
mkdir -p "$DST"
python3 - "$SRC" "$DST" <<'PY'
import os, shutil, sys
src, dst = sys.argv[1], sys.argv[2]
for root, dirs, files in os.walk(src):
    rel = os.path.relpath(root, src)
    for f in files:
        r = f if rel == '.' else os.path.join(rel, f)
        out = os.path.join(dst, r.upper())
        if os.path.exists(out):
            continue
        os.makedirs(os.path.dirname(out), exist_ok=True)
        try:
            os.link(os.path.join(root, f), out)
        except OSError:
            shutil.copy2(os.path.join(root, f), out)
# Sin SXDATA/AV/ALL.AV (música y voces en streaming) la carrera se queda esperando el stream.
# Si falta, se crea uno "mudo" del mismo tamaño hecho solo de bloques de relleno (LLIF), que el juego salta.
av = os.path.join(dst, 'SXDATA', 'AV', 'ALL.AV')
if not os.path.exists(av):
    import struct
    os.makedirs(os.path.dirname(av), exist_ok=True)
    size = 342491136
    with open(av, 'wb') as f:
        f.truncate(size)
        for off in range(0, size, 0x6000):
            f.seek(off); f.write(b'LLIF' + struct.pack('<I', 0x6000))
    print('Aviso: falta SXDATA/AV/ALL.AV; se creó uno sin sonido para poder correr')
cnf = os.path.join(dst, 'SYSTEM.CNF')
if not os.path.exists(cnf):
    open(cnf, 'w', newline='\r\n').write('BOOT2 = cdrom0:\\SLES_507.53;1\nVER = 1.00\nVIDEO = PAL\n')
PY
echo "Carpeta del juego lista en $DST"
