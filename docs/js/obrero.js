// Lee el ISO, comprueba que es la versión buena, abre el port con una clave que sale de tu disco y arma el ZIP.
// Corre en segundo plano dentro del navegador: el ISO no sale de tu equipo.
'use strict';
try { importScripts('icono.js'); } catch (e) { /* sin él, el .nro se queda con el icono del proyecto */ }

const SECTOR = 2048;
const EXE = 'SLES_507.53';
const EXE_TAM = 1354088;
const EXE_SHA256 = '4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd';
const CARPETA = 'freekstyle/';
const TROZO = 8 * 1024 * 1024;

class Fallo extends Error {
  constructor(codigo, datos) { super(codigo); this.codigo = codigo; this.datos = datos || {}; }
}
const avisa = (paso, datos) => postMessage(Object.assign({ tipo: 'paso', paso }, datos));
const bytes = async (archivo, desde, tam) => new Uint8Array(await archivo.slice(desde, desde + tam).arrayBuffer());
const texto = (b) => String.fromCharCode(...b);
const hex = (b) => Array.from(new Uint8Array(b), (v) => v.toString(16).padStart(2, '0')).join('');
const sha256 = async (b) => hex(await crypto.subtle.digest('SHA-256', b));

// ---------- CRC-32 (16 tablas: unos cientos de MB por segundo) ----------
const TABLA = new Uint32Array(16 * 256);
for (let i = 0; i < 256; i++) {
  let c = i;
  for (let k = 0; k < 8; k++) c = c & 1 ? (c >>> 1) ^ 0xEDB88320 : c >>> 1;
  TABLA[i] = c;
}
for (let i = 0; i < 256; i++) {
  let c = TABLA[i];
  for (let t = 1; t < 16; t++) { c = (c >>> 8) ^ TABLA[c & 255]; TABLA[t * 256 + i] = c; }
}
function crc(c, b) {
  const T = TABLA, n = b.length;
  let i = 0;
  if (b.byteOffset % 4 === 0) {
    const w = new Uint32Array(b.buffer, b.byteOffset, n >>> 2), fin = (n >>> 4) * 4;
    for (let j = 0; j < fin; j += 4) {
      const p = w[j] ^ c, q = w[j + 1], r = w[j + 2], s = w[j + 3];
      c = T[3840 + (p & 255)] ^ T[3584 + (p >>> 8 & 255)] ^ T[3328 + (p >>> 16 & 255)] ^ T[3072 + (p >>> 24)] ^
          T[2816 + (q & 255)] ^ T[2560 + (q >>> 8 & 255)] ^ T[2304 + (q >>> 16 & 255)] ^ T[2048 + (q >>> 24)] ^
          T[1792 + (r & 255)] ^ T[1536 + (r >>> 8 & 255)] ^ T[1280 + (r >>> 16 & 255)] ^ T[1024 + (r >>> 24)] ^
          T[768 + (s & 255)] ^ T[512 + (s >>> 8 & 255)] ^ T[256 + (s >>> 16 & 255)] ^ T[s >>> 24];
    }
    i = fin * 4;
  }
  for (; i < n; i++) c = (c >>> 8) ^ T[(c ^ b[i]) & 255];
  return c;
}

// ---------- ISO 9660 ----------
function registros(b) {
  const lista = [], v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  for (let p = 0; p < b.length;) {
    const largo = b[p];
    if (largo === 0) { p = (Math.floor(p / SECTOR) + 1) * SECTOR; continue; } // un registro no cruza de sector
    const nombre = texto(b.subarray(p + 33, p + 33 + b[p + 32]));
    if (nombre !== '\0' && nombre !== '\x01')
      lista.push({ nombre: nombre.replace(/;\d+$/, '').replace(/\.$/, '').toUpperCase(), sector: v.getUint32(p + 2, true), tam: v.getUint32(p + 10, true), carpeta: (b[p + 25] & 2) !== 0 });
    p += largo;
  }
  return lista;
}
async function abreIso(iso) {
  const cabeza = await bytes(iso, 0, 16);
  if (cabeza[0] === 0x37 && cabeza[1] === 0x7A || texto(cabeza.subarray(0, 4)) === 'Rar!' || cabeza[0] === 0x50 && cabeza[1] === 0x4B || cabeza[0] === 0x1F && cabeza[1] === 0x8B)
    throw new Fallo('comprimido');
  if (/^(CISO|ZISO|MCom)/.test(texto(cabeza.subarray(0, 4)))) throw new Fallo('otroFormato');
  const pvd = await bytes(iso, 16 * SECTOR, SECTOR);
  if (pvd.length < SECTOR || pvd[0] !== 1 || texto(pvd.subarray(1, 6)) !== 'CD001') throw new Fallo('noEsIso');
  const v = new DataView(pvd.buffer);
  return registros(await bytes(iso, v.getUint32(158, true) * SECTOR, v.getUint32(166, true)));
}
async function recorre(iso, reg, ruta, lista) {
  if (!reg.carpeta) { lista.push({ ruta: ruta + reg.nombre, desde: reg.sector * SECTOR, tam: reg.tam }); return; }
  for (const h of registros(await bytes(iso, reg.sector * SECTOR, reg.tam))) await recorre(iso, h, ruta + reg.nombre + '/', lista);
}

// ---------- El port ----------
async function clave(exe) {
  const sal = new TextEncoder().encode('Freekstyle-NX port v1\n'), t = new Uint8Array(sal.length + exe.length);
  t.set(sal); t.set(exe, sal.length);
  return crypto.subtle.importKey('raw', await crypto.subtle.digest('SHA-256', t), 'AES-GCM', false, ['decrypt']);
}
async function traePort(base, ficha, exe) {
  const r = await fetch(new URL(ficha.archivo, base));
  if (!r.ok) throw new Fallo('sinRed');
  const trozos = [];
  let van = 0;
  for (const lector = r.body.getReader(); ;) {
    const { done, value } = await lector.read();
    if (done) break;
    trozos.push(value); van += value.length;
    avisa('port', { parte: Math.min(1, van / ficha.cerrado) });
  }
  const todo = new Uint8Array(await new Blob(trozos).arrayBuffer());
  let abierto;
  try { abierto = await crypto.subtle.decrypt({ name: 'AES-GCM', iv: todo.subarray(8, 20) }, await clave(exe), todo.subarray(20)); } catch (e) { throw new Fallo('portRoto'); }
  const nro = new Uint8Array(await new Response(new Blob([abierto]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer());
  if (nro.length !== ficha.tam || await sha256(nro) !== ficha.sha256) throw new Fallo('portRoto');
  return nro;
}

// ---------- ZIP sin comprimir: los datos del ISO se enlazan, no se copian en memoria ----------
const FECHA = ((2026 - 1980) << 9) | (12 << 5) | 23;
function cabeceraZip(e, central, donde) {
  const nombre = new TextEncoder().encode(e.ruta), b = new Uint8Array((central ? 46 : 30) + nombre.length), v = new DataView(b.buffer);
  let p = 0;
  const w4 = (x) => { v.setUint32(p, x >>> 0, true); p += 4; }, w2 = (x) => { v.setUint16(p, x, true); p += 2; };
  w4(central ? 0x02014B50 : 0x04034B50);
  if (central) w2(20);
  w2(20); w2(0x0800); w2(0); w2(0); w2(FECHA); w4(e.crc); w4(e.tam); w4(e.tam); w2(nombre.length); w2(0);
  if (central) { w2(0); w2(0); w2(0); w4(0); w4(donde); }
  b.set(nombre, p);
  return b;
}
async function armaZip(lista, callado) {
  const total = lista.reduce((s, e) => s + e.tam, 0);
  let van = 0;
  for (const e of lista) {
    if (e.crc !== undefined) continue; // ya está sumado: solo se cambió el icono
    let c = -1;
    for (let p = 0; p < e.tam; p += TROZO) {
      const b = new Uint8Array(await e.datos.slice(p, Math.min(e.tam, p + TROZO)).arrayBuffer());
      if (b.length !== Math.min(TROZO, e.tam - p)) throw new Fallo('noSeLee', { archivo: e.ruta });
      c = crc(c, b); van += b.length;
      if (!callado) avisa('zip', { parte: van / total });
    }
    e.crc = ~c >>> 0;
  }
  const partes = [], indice = [];
  let donde = 0, tamIndice = 0;
  for (const e of lista) {
    const h = cabeceraZip(e, false);
    partes.push(h, e.datos);
    const i = cabeceraZip(e, true, donde);
    indice.push(i); tamIndice += i.length;
    donde += h.length + e.tam;
  }
  const fin = new DataView(new ArrayBuffer(22));
  fin.setUint32(0, 0x06054B50, true); fin.setUint16(8, lista.length, true); fin.setUint16(10, lista.length, true);
  fin.setUint32(12, tamIndice, true); fin.setUint32(16, donde, true);
  return new Blob([...partes, ...indice, fin.buffer], { type: 'application/zip' });
}

// ---------- El icono: hecho con los dibujos del disco, o la imagen que elija cada quien ----------
let hecho = null; // lo que hace falta para volver a entregar el archivo con otro icono
const suelto = (ruta, d) => { const b = d instanceof Uint8Array ? new Blob([d]) : d; return { ruta, tam: b.size, datos: b }; };
async function dibujaIcono(iso, hay, base) {
  try {
    const lee = (ruta, desde = 0, tam = hay.get(ruta).tam) => bytes(iso, hay.get(ruta).desde + desde, tam);
    const r = await fetch(new URL('port/recorte.png', base));
    return await Icono.delDisco(lee, await createImageBitmap(await r.blob()));
  } catch (e) { return null; } // navegador sin lienzos en segundo plano, o sin red: se queda el icono del proyecto
}
async function entrega(jpg, callado) {
  const { solo, version, lista } = hecho, nro = jpg ? await Icono.enElNro(hecho.nro, jpg) : hecho.nro, icono = jpg && new Blob([jpg], { type: 'image/jpeg' });
  if (solo) { postMessage({ tipo: 'listo', solo, version, icono, nombre: 'freekstyle.nro', blob: new Blob([nro], { type: 'application/octet-stream' }) }); return; }
  lista[0] = suelto(CARPETA + 'freekstyle.nro', nro);
  postMessage({ tipo: 'listo', version, icono, archivos: lista.length, nombre: 'Freekstyle-NX.zip', blob: await armaZip(lista, callado) });
}
async function otroIcono(imagen) {
  let jpg;
  try { jpg = await Icono.deImagen(imagen); } catch (e) { postMessage({ tipo: 'iconoMal' }); return; }
  await entrega(jpg, true);
}

// ---------- Todo seguido ----------
async function empieza({ archivo, base }) {
  const ficha = await (await fetch(new URL('port/version.json', base), { cache: 'no-cache' })).json();
  avisa('disco', { parte: 0 });
  // Con solo el ejecutable (está en la microSD de quien ya lo tiene instalado) basta para actualizar el port
  if (archivo.size === EXE_TAM && texto(await bytes(archivo, 1, 3)) === 'ELF') {
    const exe = await bytes(archivo, 0, EXE_TAM);
    if (await sha256(exe) !== EXE_SHA256) throw new Fallo('modificado');
    avisa('disco', { parte: 1, region: 'PAL' });
    if (!ficha.archivo) throw new Fallo('sinPort');
    const nro = await traePort(base, ficha, exe);
    avisa('port', { parte: 1, version: ficha.version });
    hecho = { solo: true, version: ficha.version, nro };
    await entrega(null);
    return;
  }
  const raiz = await abreIso(archivo);
  const cnf = raiz.find((r) => r.nombre === 'SYSTEM.CNF');
  if (!cnf) throw new Fallo('noEsDePs2');
  const arranque = /BOOT2\s*=\s*cdrom0:\\?([A-Z]{4}_\d{3}\.\d{2})/i.exec(texto(await bytes(archivo, cnf.sector * SECTOR, cnf.tam)));
  const cual = arranque ? arranque[1].toUpperCase() : '';
  const reg = raiz.find((r) => r.nombre === EXE);
  if (cual !== EXE || !reg) throw new Fallo('otraVersion', { cual: cual.replace(/^([A-Z]{4})_(\d{3})\.(\d{2})$/, '$1-$2$3') || '?' });
  const exe = await bytes(archivo, reg.sector * SECTOR, reg.tam);
  if (await sha256(exe) !== EXE_SHA256) throw new Fallo('modificado');
  // Lo que usa el juego, y que esté entero
  const lista = [];
  for (const n of ['SYSTEM.CNF', EXE, 'FREEKDAT.PS2', 'MODULES', 'SXDATA']) {
    const r = raiz.find((x) => x.nombre === n);
    if (r) await recorre(archivo, r, '', lista);
  }
  const hay = new Map(lista.map((e) => [e.ruta, e])), cabe = (e) => e && e.desde + e.tam <= archivo.size;
  const faltan = (await (await fetch(new URL('port/disco.json', base))).json()).filter((ruta) => !cabe(hay.get(ruta)));
  if (faltan.length) throw new Fallo('incompleto', { faltan });
  avisa('disco', { parte: 1, region: 'PAL', archivos: lista.length });
  const icono = await dibujaIcono(archivo, hay, base);
  if (!ficha.archivo) throw new Fallo('sinPort', { archivos: lista.length, icono: icono && new Blob([icono], { type: 'image/jpeg' }) });
  const nro = await traePort(base, ficha, exe);
  avisa('port', { parte: 1, version: ficha.version });
  for (const e of lista) e.datos = archivo.slice(e.desde, e.desde + e.tam);
  const todo = [suelto('freekstyle.nro', nro)];
  for (const n of ['opciones.txt', 'LEEME.txt']) {
    const r = await fetch(new URL('port/' + n, base));
    if (r.ok) todo.push(suelto(n, await r.blob()));
  }
  todo.push(...lista);
  for (const e of todo) e.ruta = CARPETA + e.ruta;
  hecho = { version: ficha.version, nro, lista: todo };
  await entrega(icono);
}
onmessage = async ({ data }) => {
  try { await (data.imagen ? otroIcono(data.imagen) : empieza(data)); } catch (e) {
    const codigo = e instanceof Fallo ? e.codigo : e instanceof TypeError && /fetch|network/i.test(e.message) ? 'sinRed' : e.name === 'NotReadableError' ? 'noSeLee' : 'otro';
    postMessage({ tipo: 'fallo', codigo, datos: e.datos || {}, detalle: String(e && e.message || e) });
  }
};
