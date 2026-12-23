// La pizarra: enseña cómo va el trabajo que hace obrero.js y entrega el resultado.
'use strict';
(function () {
  const HUECOS = 6;
  const $ = (id) => document.getElementById(id);
  const pizarra = $('pizarra'), aviso = $('aviso'), elegir = $('elegir'), guardar = $('guardar'), otro = $('otro'), archivo = $('archivo');
  const elegidores = Array.from(document.querySelectorAll('[data-elegir]')); // el de la portada y el de la pizarra
  let publicada = null; // versión del port que hay en la página; '' si todavía no hay ninguna
  const filas = {};
  for (const f of document.querySelectorAll('[data-fila]')) filas[f.dataset.fila] = f;

  const TEXTOS = {
    es: {
      elegir: 'Elegir el ISO', otro: 'Elegir otro archivo', cancelar: 'Cancelar', listo: 'LISTO',
      nada: 'Suelta aquí tu ISO o elígelo con el botón.',
      nadaSinPort: 'La descarga se abre con la primera versión pública. Mientras tanto puedes comprobar si tu disco sirve: suéltalo aquí o elígelo con el botón.', comprobar: 'Comprobar mi ISO',
      disco: 'Mirando qué disco es.', port: 'Bajando el port y abriéndolo con tu disco.', zip: 'Juntando los archivos del juego.',
      fin: (d) => `Listo: ${d.nombre}, con ${d.archivos} archivos. Guárdalo y descomprímelo en la carpeta switch de la microSD.`,
      finSolo: (d) => `Listo: la versión ${d.version} del port. Cópiala encima de la que tienes en switch/freekstyle.`,
      guardar: (d) => `Guardar ${d.solo ? d.nombre : 'el ZIP'} (${d.tam})`,
      sinPort: 'Tu disco es el correcto: Freekstyle europeo, y está completo. El port todavía no está publicado; cuando lo esté, el ZIP saldrá aquí mismo.',
      comprimido: 'Ese archivo está comprimido. Descomprímelo y elige el .iso que lleva dentro.',
      otroFormato: 'Es una imagen CSO, ZSO o CHD. Conviértela a ISO y vuelve a elegirla.',
      noEsIso: 'Ese archivo no es la imagen ISO de un disco. Si la tienes en .bin y .cue, conviértela a .iso.',
      noEsDePs2: 'Es un ISO, pero no de un juego de PS2.',
      otraVersion: (d) => `Ese disco es ${d.cual}. El port solo funciona con Freekstyle europeo (PAL), SLES-50753.`,
      modificado: 'Es Freekstyle europeo, pero el ejecutable está modificado o dañado. Vuelve a sacar el ISO de tu disco, sin parches.',
      incompleto: (d) => `Al ISO le faltan ${d.faltan.length} archivos del juego, empezando por ${d.faltan[0]}. Vuelve a sacarlo de tu disco.`,
      sinRed: 'No se pudo bajar el port. Revisa la conexión y vuelve a elegir el ISO.',
      portRoto: 'El port se bajó mal. Recarga la página y vuelve a elegir el ISO.',
      noSeLee: 'El navegador no pudo leer el archivo entero. Si está en una unidad externa, cópialo al PC y elígelo desde ahí.',
      otroFallo: (d) => `Algo falló, y no parece cosa de tu disco: ${d}. Abre un aviso en GitHub con ese texto.`
    },
    en: {
      elegir: 'Choose the ISO', otro: 'Choose another file', cancelar: 'Cancel', listo: 'READY',
      nada: 'Drop your ISO here or choose it with the button.',
      nadaSinPort: 'Downloads open with the first public version. In the meantime you can check whether your disc works: drop it here or choose it with the button.', comprobar: 'Check my ISO',
      disco: 'Checking which disc this is.', port: 'Downloading the port and opening it with your disc.', zip: 'Putting the game files together.',
      fin: (d) => `Done: ${d.nombre}, with ${d.archivos} files. Save it and unzip it in the switch folder of your microSD card.`,
      finSolo: (d) => `Done: version ${d.version} of the port. Copy it over the one in switch/freekstyle.`,
      guardar: (d) => `Save ${d.solo ? d.nombre : 'the ZIP'} (${d.tam})`,
      sinPort: 'This is the right disc: European Freekstyle, and it is complete. The port has not been published yet; once it is, your ZIP will come out right here.',
      comprimido: 'That file is compressed. Extract it and choose the .iso inside.',
      otroFormato: 'That is a CSO, ZSO or CHD image. Convert it to ISO and choose it again.',
      noEsIso: 'That file is not the ISO image of a disc. If yours is a .bin and .cue pair, convert it to .iso.',
      noEsDePs2: 'That is an ISO, but not of a PS2 game.',
      otraVersion: (d) => `That disc is ${d.cual}. The port only works with European (PAL) Freekstyle, SLES-50753.`,
      modificado: 'This is European Freekstyle, but its executable is modified or damaged. Dump your disc again, without patches.',
      incompleto: (d) => `The ISO is missing ${d.faltan.length} game files, starting with ${d.faltan[0]}. Dump your disc again.`,
      sinRed: 'The port could not be downloaded. Check your connection and choose the ISO again.',
      portRoto: 'The port did not download correctly. Reload the page and choose the ISO again.',
      noSeLee: 'The browser could not read the whole file. If it is on an external drive, copy it to your computer and choose it from there.',
      otroFallo: (d) => `Something failed, and it does not look like your disc: ${d}. Please open an issue on GitHub with that text.`
    }
  };
  const idioma = () => document.documentElement.lang === 'es' ? 'es' : 'en';
  const t = (clave, datos) => { const v = TEXTOS[idioma()][clave]; return typeof v === 'function' ? v(datos) : v; };
  const pesa = (n) => {
    const [v, u, dec] = n >= 1e9 ? [n / 1e9, 'GB', 2] : [n / 1e6, 'MB', 1];
    return v.toLocaleString(idioma(), { minimumFractionDigits: dec, maximumFractionDigits: dec }) + ' ' + u;
  };

  // ---------- fichas ----------
  function pon(fila, texto) {
    const dd = filas[fila].querySelector('dd'), letras = Array.from(texto);
    while (dd.children.length < HUECOS) { const s = document.createElement('span'); s.className = 'ficha vacia'; s.setAttribute('aria-hidden', 'true'); dd.append(s); }
    dd.setAttribute('aria-label', texto || '-');
    for (let i = 0; i < HUECOS; i++) {
      const s = dd.children[i], c = letras[i] || '';
      if (s.textContent === c) continue;
      s.textContent = c;
      s.className = 'ficha' + (c ? '' : ' vacia');
      if (c && !(/\d/.test(c) && /%/.test(texto))) { void s.offsetWidth; s.classList.add('nueva'); }
    }
  }

  // ---------- estado ----------
  let obrero = null, estado = { fase: 'nada' }, enlace = '';
  function pinta() {
    const e = estado, fase = e.fase, trabaja = fase === 'disco' || fase === 'port' || fase === 'zip';
    pizarra.dataset.estado = fase;
    const parte = (p) => Math.floor((p || 0) * 100) + '%';
    pon('disco', fase === 'nada' ? 'ISO?' : e.region || (fase === 'fallo' && !e.region && e.codigo !== 'sinRed' && e.codigo !== 'otro' ? 'NO' : ''));
    pon('port', e.version || (fase === 'port' ? parte(e.partePort) : fase === 'nada' ? publicada || '' : ''));
    pon('zip', fase === 'listo' ? t('listo') : fase === 'zip' ? parte(e.parteZip) : '');
    for (const n in filas) {
      filas[n].classList.toggle('ahora', n === fase || fase === 'listo' && n === 'zip');
      filas[n].classList.toggle('mal', fase === 'fallo' && n === 'disco' && !e.region);
    }
    aviso.textContent = fase === 'listo' ? t(e.solo ? 'finSolo' : 'fin', e)
      : fase === 'nada' && publicada === '' ? t('nadaSinPort')
      : fase !== 'fallo' ? t(fase)
      : TEXTOS.es[e.codigo] ? t(e.codigo, e.datos) : t('otroFallo', e.detalle);
    for (const b of elegidores) b.textContent = t(publicada === '' ? 'comprobar' : 'elegir');
    elegir.hidden = fase !== 'nada' && fase !== 'fallo';
    otro.hidden = !(trabaja || fase === 'listo');
    otro.textContent = trabaja ? t('cancelar') : t('otro');
    guardar.hidden = fase !== 'listo';
    if (fase === 'listo') { guardar.href = enlace; guardar.download = e.nombre; guardar.textContent = t('guardar', { solo: e.solo, nombre: e.nombre, tam: pesa(e.pesa) }); }
  }
  function para() {
    if (obrero) obrero.terminate();
    obrero = null;
    if (enlace) URL.revokeObjectURL(enlace);
    enlace = '';
  }
  function empieza(f) {
    if (!f) return;
    para();
    const c = pizarra.getBoundingClientRect(); // que se vea cómo va
    if (c.top < 70 || c.bottom > innerHeight) pizarra.scrollIntoView({ block: c.height > innerHeight - 90 ? 'start' : 'center' });
    estado = { fase: 'disco' };
    pinta();
    obrero = new Worker('js/obrero.js');
    obrero.onmessage = ({ data: m }) => {
      if (m.tipo === 'paso') {
        const igual = estado.fase === m.paso;
        estado.fase = m.paso;
        if (m.region) estado.region = m.region;
        if (m.version) estado.version = m.version;
        if (m.paso === 'port') estado.partePort = m.parte;
        if (m.paso === 'zip') { if (igual && Math.floor(m.parte * 100) === Math.floor((estado.parteZip || 0) * 100)) return; estado.parteZip = m.parte; }
      } else if (m.tipo === 'listo') {
        enlace = URL.createObjectURL(m.blob);
        estado = { fase: 'listo', region: 'PAL', version: m.version, solo: m.solo, nombre: m.nombre, archivos: m.archivos, pesa: m.blob.size, blob: m.blob };
      } else {
        estado = { fase: 'fallo', region: estado.region, version: estado.version, codigo: m.codigo, datos: m.datos, detalle: m.detalle };
      }
      pinta();
    };
    obrero.onerror = (e) => { estado = { fase: 'fallo', codigo: 'otro', detalle: e.message || 'worker' }; pinta(); };
    obrero.postMessage({ archivo: f, base: new URL('./', location.href).href });
  }

  // ---------- botones, arrastrar y soltar, idioma ----------
  for (const b of elegidores) b.addEventListener('click', () => { archivo.value = ''; archivo.click(); });
  archivo.addEventListener('change', () => empieza(archivo.files[0]));
  otro.addEventListener('click', () => { const trabajaba = estado.fase !== 'listo'; para(); estado = { fase: 'nada' }; pinta(); if (trabajaba) elegir.focus(); else { archivo.value = ''; archivo.click(); } });
  let dentro = 0;
  const trae = (e) => e.dataTransfer && Array.from(e.dataTransfer.types).includes('Files');
  addEventListener('dragenter', (e) => { if (trae(e)) { e.preventDefault(); dentro++; pizarra.classList.add('encima'); } });
  addEventListener('dragover', (e) => { if (trae(e)) { e.preventDefault(); e.dataTransfer.dropEffect = 'copy'; } });
  addEventListener('dragleave', (e) => { if (trae(e) && --dentro <= 0) { dentro = 0; pizarra.classList.remove('encima'); } });
  addEventListener('drop', (e) => { if (trae(e)) { e.preventDefault(); dentro = 0; pizarra.classList.remove('encima'); empieza(e.dataTransfer.files[0]); } });
  addEventListener('idioma', pinta);
  fetch('port/version.json').then((r) => r.json()).then((v) => { publicada = v.version || ''; pinta(); }).catch(() => {});
  pinta();
})();
