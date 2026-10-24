#!/usr/bin/env python3
# Separa una grabación de VU1 hecha con el botón (grabaciones/vu1NNNN.bin, ver fkVu1RecordVsync en
# ps2_runtime.cpp) en los archivos sueltos de FK_DUMP_VU1, para tools/vu1_replay.cpp:
#   vu1_code.bin y vu1_t000000_NNNNN_pc.bin (cabecera de 64 bytes + VU1State + 16 KB de datos).
# Uso: vu1_grabacion.py vu1NNNN.bin carpeta_de_salida
import os
import struct
import sys

DATA = 0x4000


def main():
    src, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    with open(src, 'rb') as f:
        raw = f.read()
    magic, code_size = struct.unpack_from('<II', raw, 0)
    if magic != 0x31564B46:
        sys.exit('no es una grabación de VU1 (falta FKV1)')
    pos = 8
    with open(os.path.join(out, 'vu1_code.bin'), 'wb') as f:
        f.write(raw[pos:pos + code_size])
    pos += code_size
    n = 0
    while pos + 64 <= len(raw):
        hdr = struct.unpack_from('<16I', raw, pos)
        size = 64 + hdr[5] + DATA
        if pos + size > len(raw):
            break
        with open(os.path.join(out, 'vu1_t000000_%05u_%04x.bin' % (n, hdr[0])), 'wb') as f:
            f.write(raw[pos:pos + size])
        pos += size
        n += 1
    print('%d llamadas de VU1 en %s' % (n, out))


if __name__ == '__main__':
    main()
