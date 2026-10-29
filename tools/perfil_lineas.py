#!/usr/bin/env python3
# Dónde se va el tiempo DENTRO de una función: reparte las muestras de perfil.bin de un hilo por líneas
# de código (addr2line con el .elf de la misma compilación).
#   perfil_lineas.py perfil.bin ps2EntryRunner.elf <función> <ventanas a-b> [n] [hilo: ee|vu|gs|gif]
# Ejemplo: perfil_lineas.py perfil.bin ps2EntryRunner.elf reg_e22318c_u1_1b90 4-12 40 vu
import collections
import os
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import perfil_switch as P  # noqa: E402
ventanas = P.leer(sys.argv[1]); elf = sys.argv[2]; func = sys.argv[3]; w0, w1 = map(int, sys.argv[4].split('-'))
hilo = P.HILOS.index(sys.argv[6]) if len(sys.argv) > 6 else 1
addr2line = os.environ.get('ADDR2LINE', '/opt/devkitpro/devkitA64/bin/aarch64-none-elf-addr2line')
N = P.Nombres(elf)
cnt = collections.Counter(); tot = 0
for num, ms, hilos in ventanas:
    if not (w0 <= num <= w1): continue
    muestras, perd, fal, pilas = hilos[hilo]
    for veces, dirs in pilas:
        if not dirs: continue
        pc = dirs[0]; tot += veces
        if func in N(pc): cnt[pc] += veces
print('muestras en', func, sum(cnt.values()), 'de', tot, '(hilo %s)' % P.HILOS[hilo])
pcs = sorted(cnt)
out = subprocess.run([addr2line, '-e', elf] + [hex(N.base + p) for p in pcs], capture_output=True, text=True).stdout.split('\n')
lin = collections.Counter()
for p, l in zip(pcs, out):
    lin[l.split(' ')[0]] += cnt[p]
for l, c in lin.most_common(int(sys.argv[5]) if len(sys.argv) > 5 else 40):
    print('%5.1f%% %s' % (100.0 * c / max(1, sum(cnt.values())), l))
