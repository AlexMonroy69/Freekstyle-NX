#!/usr/bin/env python3
# cierra_port.py: deja un .nro listo para publicarlo en la página (docs/port/).
#
# El .nro lleva el código del juego traducido, así que no se publica tal cual: se comprime y se cifra (AES-256-GCM) con una
# clave que se calcula a partir del ejecutable del disco. Quien no tenga su copia del juego no lo puede abrir.
# La página (docs/js/obrero.js) hace lo contrario con el SLES_507.53 que saca del ISO de cada persona.
#
# Uso: tools/cierra_port.py freekstyle.nro /ruta/a/SLES_507.53 1.0.0
import datetime, gzip, hashlib, json, os, re, sys
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

if len(sys.argv) != 4:
    sys.exit("Uso: tools/cierra_port.py freekstyle.nro SLES_507.53 VERSION")
nro, exe, version = open(sys.argv[1], "rb").read(), open(sys.argv[2], "rb").read(), sys.argv[3]
if hashlib.sha256(exe).hexdigest() != "4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd":
    sys.exit("Ese SLES_507.53 no es el de la versión europea (PAL)")
if nro[16:20] != b"NRO0":
    sys.exit("Eso no es un .nro")
clave = hashlib.sha256(b"Freekstyle-NX port v1\n" + exe).digest()
iv = os.urandom(12)
cerrado = b"FKNXPORT" + iv + AESGCM(clave).encrypt(iv, gzip.compress(nro, 9, mtime=0), None)
aqui = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "port")
nombre = "freekstyle-%s.nx" % version
for viejo in os.listdir(aqui):
    if viejo.endswith(".nx"):
        os.remove(os.path.join(aqui, viejo))
open(os.path.join(aqui, nombre), "wb").write(cerrado)
ficha = {"version": version, "archivo": "port/" + nombre, "cerrado": len(cerrado), "tam": len(nro), "sha256": hashlib.sha256(nro).hexdigest()}
open(os.path.join(aqui, "version.json"), "w").write(json.dumps(ficha, indent=2) + "\n")
# La versión va escrita también en la página: es lo que leen los buscadores
pagina = os.path.join(aqui, "..", "index.html")
texto = open(pagina, encoding="utf-8").read()
hoy = datetime.date.today().isoformat()
for patron, valor in ((r'("softwareVersion": ")[^"]+', version), (r'("dateModified": ")[^"]+', hoy), (r"(Latest version: )\d+(?:\.\d+)+", version)):
    texto, veces = re.subn(patron, lambda m: m[1] + valor, texto)
    if veces != 1:
        sys.exit("No encuentro dónde poner la versión en docs/index.html: " + patron)
open(pagina, "w", encoding="utf-8", newline="\n").write(texto)
print("docs/port/%s: %.1f MB (el .nro ocupa %.1f MB)" % (nombre, len(cerrado) / 1e6, len(nro) / 1e6))
print("Falta poner la versión en los README (estado y tabla de versiones) y en la pregunta «¿Cuál es la última versión?» de la página")
