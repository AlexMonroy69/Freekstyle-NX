#!/usr/bin/env python3
# Lee el perfil por muestreo de la Switch (perfil.bin, ver fkplat::startProfiler en fk_platform.cpp) y
# dice, por ventana de 20 s y por hilo, en qué funciones se va el tiempo.
#   perfil_switch.py perfil.bin ps2EntryRunner.elf [ventanas] [--top N]
# ventanas: "3" o "2-5" (por defecto todas, cada una por separado). Hace falta el .elf de la MISMA
# compilación que el .nro con que se jugó (las direcciones son relativas a su principio).
# Para cada hilo:
#   propio:  la función donde estaba (pc)
#   juego:   la primera función del juego traducida (sub_/entry_) en la pila: dónde se va el tiempo del EE
#            contando lo que esa función llama del runtime
#   llamada: para las funciones propias más calientes que son del runtime, quién las llama
import bisect
import collections
import struct
import subprocess
import sys

HILOS = ['ee', 'vu', 'gs', 'gif']
FUERA = 0xFFFFFFFF


def simbolos(elf):
    out = subprocess.run(['aarch64-linux-gnu-nm', '-n', '-C', '--defined-only', elf],
                         capture_output=True, text=True, check=True).stdout
    dirs, nombres = [], []
    start = None
    for line in out.splitlines():
        parts = line.split(' ', 2)
        if len(parts) < 3 or parts[1] not in 'tTwW':
            if len(parts) == 3 and parts[2] == '__start__':
                start = int(parts[0], 16)
            continue
        a = int(parts[0], 16)
        if parts[2] == '__start__':
            start = a
        dirs.append(a)
        nombres.append(parts[2])
    if start is None:
        start = 0
    return dirs, nombres, start


class Nombres:
    def __init__(self, elf):
        self.dirs, self.nombres, self.base = simbolos(elf)
        self.cache = {}

    def __call__(self, off):
        if off == FUERA:
            return '(fuera del .nro)'
        n = self.cache.get(off)
        if n is None:
            a = self.base + off
            i = bisect.bisect_right(self.dirs, a) - 1
            n = self.nombres[i] if i >= 0 else '?'
            # sin los argumentos (más corto)
            p = n.find('(')
            if p > 0:
                n = n[:p]
            self.cache[off] = n
        return n


def es_juego(n):
    return n.startswith('sub_') or n.startswith('entry_') or n.startswith('FUN_')


def leer(path):
    raw = open(path, 'rb').read()
    pos = 0
    ventanas = []
    while pos + 12 <= len(raw):
        magic, num, ms = struct.unpack_from('<III', raw, pos)
        if magic != 0x31504B46:
            break
        pos += 12
        hilos = []
        for h in range(4):
            muestras, perdidas, fallos, n = struct.unpack_from('<IIII', raw, pos)
            pos += 16
            pilas = []
            for _ in range(n):
                veces, prof = struct.unpack_from('<IB', raw, pos)
                pos += 5
                dirs = struct.unpack_from('<%dI' % prof, raw, pos)
                pos += 4 * prof
                pilas.append((veces, dirs))
            hilos.append((muestras, perdidas, fallos, pilas))
        ventanas.append((num, ms, hilos))
    return ventanas


def informe(nombre, hilos, ms, top):
    print('=== %s (%.1f s) ===' % (nombre, ms / 1000.0))
    for h, (muestras, perdidas, fallos, pilas) in enumerate(hilos):
        if not muestras:
            continue
        print('-- hilo %s: %d muestras (%d sin sitio, %d fallos)' % (HILOS[h], muestras, perdidas, fallos))
        propio = collections.Counter()
        juego = collections.Counter()
        llamador = collections.defaultdict(collections.Counter)
        for veces, dirs in pilas:
            fn = [nombre_de(d) for d in dirs]
            propio[fn[0]] += veces
            g = next((x for x in fn if es_juego(x)), None)
            if g:
                juego[g] += veces
            # quién llama: lr si es otra función, si no el primer marco que no sea la misma
            c = next((x for x in fn[1:] if x != fn[0]), '?')
            llamador[fn[0]][c] += veces
        tot = float(muestras)
        print('   propio:')
        for n, v in propio.most_common(top):
            print('     %5.1f%%  %s' % (100 * v / tot, n))
            if not es_juego(n):
                for c, cv in llamador[n].most_common(3):
                    print('              %5.1f%% desde %s' % (100 * cv / tot, c))
        if juego:
            print('   juego (con lo que llama):')
            for n, v in juego.most_common(top):
                print('     %5.1f%%  %s' % (100 * v / tot, n))


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    top = 25
    if '--top' in sys.argv:
        top = int(sys.argv[sys.argv.index('--top') + 1])
        args = [a for a in args if a != str(top)]
    path, elf = args[0], args[1]
    sel = args[2] if len(args) > 2 else None
    global nombre_de
    nombre_de = Nombres(elf)
    ventanas = leer(path)
    if sel:
        if '-' in sel:
            a, b = map(int, sel.split('-'))
        else:
            a = b = int(sel)
        juntas = [v for v in ventanas if a <= v[0] <= b]
        hilos = []
        for h in range(4):
            m = sum(v[2][h][0] for v in juntas)
            p = sum(v[2][h][1] for v in juntas)
            f = sum(v[2][h][2] for v in juntas)
            pilas = [x for v in juntas for x in v[2][h][3]]
            hilos.append((m, p, f, pilas))
        informe('ventanas %s' % sel, hilos, sum(v[1] for v in juntas), top)
    else:
        for num, ms, hilos in ventanas:
            informe('ventana %d' % num, hilos, ms, top)


if __name__ == '__main__':
    main()
