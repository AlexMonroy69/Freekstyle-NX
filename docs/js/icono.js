// El icono del juego. La página no trae el logo original: lo saca de tu disco (la pantalla de carga SXDATA/FEND/FE.LSC),
// lo recorta, lo pone sobre una foto del port y lo guarda dentro del .nro. También sirve para poner una imagen tuya.
'use strict';

const Icono = (function () {
  // ---------- La pantalla de carga: una imagen del IPU de la PS2 (macrobloques intra de MPEG-2) ----------
  // Códigos de longitud variable de ISO/IEC 13818-2, tablas B.12, B.13 y B.14: código:valor. F = fin del bloque, E = escape
  const arbol = (tabla) => {
    const raiz = [];
    for (const par of tabla.split(' ')) {
      const [codigo, valor] = par.split(':');
      let n = raiz;
      for (const c of codigo) n = n[c] || (n[c] = []);
      n.v = valor.includes('.') ? valor.split('.').map(Number) : /\d/.test(valor) ? +valor : valor;
    }
    return raiz;
  };
  const DC_Y = '100:0 00:1 01:2 101:3 110:4 1110:5 11110:6 111110:7 1111110:8 11111110:9 111111110:10 111111111:11';
  const DC_C = '00:0 01:1 10:2 110:3 1110:4 11110:5 111110:6 1111110:7 11111110:8 111111110:9 1111111110:10 1111111111:11';
  const AC = '10:F 11:0.1 011:1.1 0100:0.2 0101:2.1 00101:0.3 00111:3.1 00110:4.1 000110:1.2 000111:5.1 000101:6.1 000100:7.1 0000110:0.4 0000100:2.2 0000111:8.1 ' +
    '0000101:9.1 000001:E 00100110:0.5 00100001:0.6 00100101:1.3 00100100:3.2 00100111:10.1 00100011:11.1 00100010:12.1 00100000:13.1 0000001010:0.7 ' +
    '0000001100:1.4 0000001011:2.3 0000001111:4.2 0000001001:5.2 0000001110:14.1 0000001101:15.1 0000001000:16.1 000000011101:0.8 000000011000:0.9 ' +
    '000000010011:0.10 000000010000:0.11 000000011011:1.5 000000010100:2.4 000000011100:3.3 000000010010:4.3 000000011110:6.2 000000010101:7.2 ' +
    '000000010001:8.2 000000011111:17.1 000000011010:18.1 000000011001:19.1 000000010111:20.1 000000010110:21.1 0000000011010:0.12 0000000011001:0.13 ' +
    '0000000011000:0.14 0000000010111:0.15 0000000010110:1.6 0000000010101:1.7 0000000010100:2.5 0000000010011:3.4 0000000010010:5.3 0000000010001:9.2 ' +
    '0000000010000:10.2 0000000011111:22.1 0000000011110:23.1 0000000011101:24.1 0000000011100:25.1 0000000011011:26.1 00000000011111:0.16 ' +
    '00000000011110:0.17 00000000011101:0.18 00000000011100:0.19 00000000011011:0.20 00000000011010:0.21 00000000011001:0.22 00000000011000:0.23 ' +
    '00000000010111:0.24 00000000010110:0.25 00000000010101:0.26 00000000010100:0.27 00000000010011:0.28 00000000010010:0.29 00000000010001:0.30 ' +
    '00000000010000:0.31 000000000011000:0.32 000000000010111:0.33 000000000010110:0.34 000000000010101:0.35 000000000010100:0.36 000000000010011:0.37 ' +
    '000000000010010:0.38 000000000010001:0.39 000000000010000:0.40 000000000011111:1.8 000000000011110:1.9 000000000011101:1.10 000000000011100:1.11 ' +
    '000000000011011:1.12 000000000011010:1.13 000000000011001:1.14 0000000000010011:1.15 0000000000010010:1.16 0000000000010001:1.17 0000000000010000:1.18 ' +
    '0000000000010100:6.3 0000000000011010:11.2 0000000000011001:12.2 0000000000011000:13.2 0000000000010111:14.2 0000000000010110:15.2 ' +
    '0000000000010101:16.2 0000000000011111:27.1 0000000000011110:28.1 0000000000011101:29.1 0000000000011100:30.1 0000000000011011:31.1';
  const CUANT = [8, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27, 27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29, 29, 29, 27, 27, 29, 29, 32, 32,
    34, 34, 37, 38, 37, 35, 35, 34, 35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83]; // en zigzag, como llega en la imagen
  const ZIGZAG = [];
  for (let s = 0; s < 15; s++) for (let k = 0; k <= s; k++) { const f = s % 2 ? k : s - k, c = s - f; if (f < 8 && c < 8) ZIGZAG.push(f * 8 + c); }
  const COS = Array.from({ length: 64 }, (_, i) => ((i >> 3) ? .5 : Math.sqrt(.125)) * Math.cos((2 * (i & 7) + 1) * (i >> 3) * Math.PI / 16));
  const entre = (v, a, b) => v < a ? a : v > b ? b : v;

  // Devuelve las primeras filas de la imagen, en RGBA
  function pantalla(d, filas) {
    if (String.fromCharCode(...d.subarray(0, 4)) !== 'ipum' || d[16] !== 0) throw new Error('LSC');
    const ancho = d[8] | d[9] << 8, alto = Math.min(filas, d[10] | d[11] << 8), salida = new Uint8ClampedArray(ancho * alto * 4);
    const dcY = arbol(DC_Y), dcC = arbol(DC_C), ac = arbol(AC);
    let p = 17 * 8;
    const bit = () => d[p >> 3] >> (7 - (p++ & 7)) & 1;
    const bits = (n) => { let v = 0; while (n--) v = v << 1 | bit(); return v; };
    const lee = (n) => { while (n.v === undefined) { n = n[bit()]; if (!n) throw new Error('LSC'); } return n.v; };
    const previo = [128, 128, 128], b = new Float64Array(64), medio = new Float64Array(64), mb = new Uint8Array(384);
    let escala = 2;
    function bloque(comp, donde, paso) {
      b.fill(0);
      const n = lee(comp ? dcC : dcY);
      if (n) { const v = bits(n); previo[comp] += v < 1 << (n - 1) ? v - (1 << n) + 1 : v; }
      b[0] = previo[comp] * 8;
      let suma = b[0];
      for (let i = 0; ;) {
        const v = lee(ac);
        if (v === 'F') break;
        let salto, nivel;
        if (v === 'E') { salto = bits(6); nivel = bits(12) << 20 >> 20; } else { salto = v[0]; nivel = bit() ? -v[1] : v[1]; }
        i += salto + 1;
        if (i > 63) throw new Error('LSC');
        const c = entre(nivel * escala * CUANT[i] >> 4, -2048, 2047);
        b[ZIGZAG[i]] = c; suma ^= c;
      }
      if (!(suma & 1)) b[63] ^= 1;
      medio.fill(0);
      for (let y = 0; y < 8; y++) for (let u = 0; u < 8; u++) { const c = b[y * 8 + u]; if (c) for (let x = 0; x < 8; x++) medio[y * 8 + x] += c * COS[u * 8 + x]; }
      for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) {
        let s = 0;
        for (let v = 0; v < 8; v++) s += COS[v * 8 + y] * medio[v * 8 + x];
        mb[donde + y * paso + x] = entre(Math.floor(s + .5), 0, 255);
      }
    }
    for (let m = 0, total = ancho / 16 * Math.ceil(alto / 16); m < total; m++) {
      if (m && !bit()) throw new Error('LSC');
      if (!bit()) { if (!bit()) throw new Error('LSC'); escala = bits(5) * 2; }
      bloque(0, 0, 16); bloque(0, 8, 16); bloque(0, 128, 16); bloque(0, 136, 16); bloque(1, 256, 8); bloque(2, 320, 8);
      const x0 = m % (ancho / 16) * 16, y0 = Math.floor(m / (ancho / 16)) * 16;
      for (let y = 0; y < 16 && y0 + y < alto; y++) for (let x = 0; x < 16; x++) {
        const c = (y >> 1) * 8 + (x >> 1), l = 0x95 * Math.max(0, mb[y * 16 + x] - 16) >> 6, cb = mb[256 + c] - 128, cr = mb[320 + c] - 128, o = ((y0 + y) * ancho + x0 + x) * 4;
        salida[o] = l + (0xCC * cr >> 6) + 1 >> 1; salida[o + 1] = l + (-0x68 * cr >> 6) + (-0x32 * cb >> 6) + 1 >> 1; salida[o + 2] = l + (0x102 * cb >> 6) + 1 >> 1; salida[o + 3] = 255;
      }
    }
    return { ancho, alto, datos: salida };
  }

  // ---------- Recortar el logo: lo que queda dentro de su contorno rojo vivo ----------
  function recorta({ ancho: W, alto: H, datos: d }) {
    const zona = new Uint8Array(W * H), pila = []; // 0 = sin mirar, 1 = fondo, 2 en adelante = manchas
    const fondo = (i) => { if (!zona[i] && d[i * 4] < 165) { zona[i] = 1; pila.push(i); } };
    for (let x = 0; x < W; x++) { fondo(x); fondo((H - 1) * W + x); }
    for (let y = 0; y < H; y++) { fondo(y * W); fondo(y * W + W - 1); }
    while (pila.length) { const i = pila.pop(), x = i % W; if (x) fondo(i - 1); if (x < W - 1) fondo(i + 1); if (i >= W) fondo(i - W); if (i < W * (H - 1)) fondo(i + W); }
    let mejor = 0, cuanto = 0, n = 1;
    for (let s = 0; s < W * H; s++) {
      if (zona[s] || n > 250) continue;
      let area = 0;
      zona[s] = ++n; pila.push(s);
      while (pila.length) {
        const i = pila.pop(), x = i % W;
        area++;
        for (let dy = -W; dy <= W; dy += W) for (let dx = -1; dx < 2; dx++) { const j = i + dy + dx; if (j >= 0 && j < W * H && x + dx >= 0 && x + dx < W && !zona[j]) { zona[j] = n; pila.push(j); } }
      }
      if (area > cuanto) { cuanto = area; mejor = n; }
    }
    if (cuanto < W * H * .25 || cuanto > W * H * .45) throw new Error('logo');
    for (let i = 0; i < W * H; i++) if (zona[i] !== mejor) d[i * 4 + 3] = 0;
    return new ImageData(d, W, H);
  }

  // ---------- Componer ----------
  const LADO = 256, S = 512; // se dibuja al doble y se reduce
  const lienzo = (w, h) => { const c = new OffscreenCanvas(w, h).getContext('2d', { willReadFrequently: true }); c.imageSmoothingQuality = 'high'; return c; };
  function silueta(img) { const c = lienzo(img.width, img.height); c.drawImage(img, 0, 0); c.globalCompositeOperation = 'source-in'; c.fillRect(0, 0, img.width, img.height); return c.canvas; }
  function contorno(c, negro, radio, ...sitio) { for (let k = 0; k < 24; k++) { const a = k * Math.PI / 12; c.drawImage(negro, sitio[0] + radio * Math.cos(a), sitio[1] + radio * Math.sin(a), ...sitio.slice(2)); } }
  async function delDisco(lsc, capas) { // capas: 512×1024, arriba la foto y abajo el piloto recortado
    const recorte = lienzo(512, 300), piloto = lienzo(S, S), logo = lienzo(S, S), todo = lienzo(S, S);
    recorte.putImageData(recorta(pantalla(lsc, 300)), 0, 0);
    piloto.drawImage(capas, 0, S, S, S, 0, 0, S, S);
    const sitio = [-14, -56, 536, 269]; // con la proporción de la tele: los píxeles de la PS2 no son cuadrados
    contorno(logo, silueta(recorte.canvas), 7.5, ...sitio);
    logo.drawImage(recorte.canvas, ...sitio);
    logo.globalCompositeOperation = 'source-atop'; // el contorno del piloto solo se nota sobre el logo
    contorno(logo, silueta(piloto.canvas), 4.5, 0, 0);
    todo.drawImage(capas, 0, 0, S, S, 0, 0, S, S); todo.drawImage(logo.canvas, 0, 0); todo.drawImage(piloto.canvas, 0, 0);
    const g = todo.getImageData(0, 0, S, S).data, r = new ImageData(LADO, LADO);
    for (let y = 0; y < LADO; y++) for (let x = 0; x < LADO; x++) for (let k = 0; k < 4; k++) { const i = (y * S + x) * 8 + k; r.data[(y * LADO + x) * 4 + k] = (g[i] + g[i + 4] + g[i + S * 4] + g[i + S * 4 + 4] + 2) >> 2; }
    const c = lienzo(LADO, LADO);
    c.putImageData(r, 0, 0);
    return jpeg(c);
  }
  async function deImagen(archivo) { // cuadrada, por el centro
    const img = await createImageBitmap(archivo), l = Math.min(img.width, img.height), c = lienzo(LADO, LADO);
    if (l < 32) throw new Error('imagen');
    c.fillRect(0, 0, LADO, LADO);
    let de = img, x = (img.width - l) / 2, y = (img.height - l) / 2, lado = l;
    while (lado >= LADO * 2) { const m = lienzo(lado >> 1, lado >> 1); m.drawImage(de, x, y, lado, lado, 0, 0, lado >> 1, lado >> 1); de = m.canvas; x = y = 0; lado >>= 1; } // a mitades, para que no salga con dientes
    c.drawImage(de, x, y, lado, lado, 0, 0, LADO, LADO);
    return jpeg(c);
  }
  // JPEG corriente y sin metadatos: es lo que leen el menú homebrew y el de la consola
  async function jpeg(c) {
    const j = new Uint8Array(await (await c.canvas.convertToBlob({ type: 'image/jpeg', quality: .93 })).arrayBuffer()), partes = [j.subarray(0, 2)];
    if (j[0] !== 0xFF || j[1] !== 0xD8) throw new Error('JPEG');
    for (let p = 2; ;) {
      const m = j[p + 1], n = 2 + (j[p + 2] << 8 | j[p + 3]);
      if (j[p] !== 0xFF || m === 0xC2 || !(n > 2)) throw new Error('JPEG');
      if (m === 0xDA) { partes.push(j.subarray(p)); break; }
      if (m < 0xE1 || m === 0xFF || m > 0xEF && m < 0xFE) partes.push(j.subarray(p, p + n));
      p += n;
    }
    const r = new Uint8Array(await new Blob(partes).arrayBuffer());
    if (r.length > 0x20000) throw new Error('JPEG');
    return r;
  }

  // ---------- Cambiarlo dentro del .nro: el programa no se toca ----------
  async function enElNro(nro, jpg) {
    const v = new DataView(nro.buffer, nro.byteOffset, nro.byteLength), n = v.getUint32(0x18, true), lee = (k) => v.getUint32(n + k, true);
    if (String.fromCharCode(...nro.subarray(n, n + 4)) !== 'ASET') throw new Error('NRO');
    const trozo = (k) => nro.subarray(n + lee(k), n + lee(k) + lee(k + 8)), nacp = trozo(24), romfs = trozo(40), cab = nro.slice(n, n + 56), w = new DataView(cab.buffer);
    let p = 56;
    [jpg, nacp, romfs].forEach((t, i) => { w.setBigUint64(8 + 16 * i, BigInt(p), true); w.setBigUint64(16 + 16 * i, BigInt(t.length), true); p += t.length; });
    return new Uint8Array(await new Blob([nro.subarray(0, n), cab, jpg, nacp, romfs]).arrayBuffer());
  }
  return { delDisco, deImagen, enElNro, pantalla };
})();
