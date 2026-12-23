// El taller: enseña cómo va el trabajo que hace obrero.js (tu ISO + el port = tu ZIP) y entrega el resultado.
'use strict';
(function () {
  const $ = (id) => document.getElementById(id);
  const taller = $('zip'), titulo = $('titulo-zip'), aviso = $('aviso'), elegir = $('elegir'), guardar = $('guardar'), otro = $('otro'), archivo = $('archivo');
  const icono = $('icono'), verIcono = $('ver-icono'), cambiarIcono = $('cambiar-icono'), imagen = $('imagen');
  const piezas = {};
  for (const p of document.querySelectorAll('[data-pieza]')) piezas[p.dataset.pieza] = p;
  const raton = matchMedia('(hover: hover) and (pointer: fine)'); // en el móvil no se arrastran archivos
  let publicada = null; // versión del port que hay en la página; '' si todavía no hay ninguna

  // En inglés; los demás idiomas están en idiomas/XX.js, en «taller», con las mismas claves
  const TEXTOS = {
    gb: 'GB', mb: 'MB',
    titulo: 'Make your ZIP', tituloVa: 'Making your ZIP', tituloListo: 'Your ZIP is ready', tituloPort: 'Your update is ready', tituloBien: 'Your disc works', tituloFallo: 'That file won’t work',
    disco: 'Your ISO', port: 'The port', zip: 'Your ZIP', nro: 'The .nro', pronto: 'Soon', mirando: 'Checking…', noSirve: 'Won’t work',
    elegir: 'Choose the ISO', comprobar: 'Check my ISO', otro: 'Choose another file', cancelar: 'Cancel',
    nada: 'Choose the ISO of your disc. This page checks it, adds the port and gives you the ZIP for the microSD card.',
    nadaRaton: 'Choose the ISO of your disc or drop it here. This page checks it, adds the port and gives you the ZIP for the microSD card.',
    nadaSinPort: 'Downloads open once the last test on the console is done. In the meantime you can check whether your ISO works.',
    suelta: 'Drop the ISO here.',
    icono: 'This is the icon you’ll see on the console, with the original logo from your disc.', iconoPort: 'This is the icon you’ll see on the console.', iconoMal: 'That picture can’t be used. Try a JPG or a PNG.', cambiarIcono: 'Change the icon',
    pasoDisco: 'Checking which disc this is.', pasoPort: 'Downloading the port and opening it with your disc.', pasoZip: 'Putting the game files together. Don’t close this page.',
    fin: (d) => `${d.nombre}, with ${d.archivos} files. Save it and unzip it in the switch folder of your microSD card.`,
    finSolo: (d) => `This is version ${d.version}. Copy ${d.nombre} over the one in switch/freekstyle.`,
    guardar: (d) => `Save ${d.solo ? d.nombre : 'the ZIP'} (${d.tam})`,
    sinPort: 'It is European Freekstyle, and it is complete. Once the port is published, your ZIP will come out right here.',
    comprimido: 'It is compressed. Extract it and choose the .iso inside.',
    otroFormato: 'It is a CSO, ZSO or CHD image. Convert it to ISO and choose it again.',
    noEsIso: 'It is not the ISO image of a disc. If yours is a .bin and .cue pair, convert it to .iso.',
    noEsDePs2: 'It is an ISO, but not of a PS2 game.',
    otraVersion: (d) => `That disc is ${d.cual}. The port only works with European (PAL) Freekstyle, SLES-50753.`,
    modificado: 'It is European Freekstyle, but its executable is modified or damaged. Dump your disc again, without patches.',
    incompleto: (d) => `The ISO is missing ${d.faltan.length} game files, starting with ${d.faltan[0]}. Dump your disc again.`,
    tituloRed: 'It could not be finished',
    sinRed: 'The port could not be downloaded. Check your connection and choose the ISO again.',
    portRoto: 'The port did not download correctly. Reload the page and choose the ISO again.',
    noSeLee: 'The browser could not read the whole file. If it is on an external drive, copy it to your device and choose it from there.',
    otroFallo: (d) => `Something failed, and it does not look like your disc: ${d}. Please open an issue on GitHub with that text.`
  };
  const idioma = () => document.documentElement.lang;
  const t = (clave, datos) => { const d = IDIOMAS[document.documentElement.dataset.idioma], v = d && d.taller && d.taller[clave] || TEXTOS[clave]; return typeof v === 'function' ? v(datos) : v; };
  const numero = (v, dec) => v.toLocaleString(idioma(), { minimumFractionDigits: dec, maximumFractionDigits: dec });
  const pesa = (n) => n >= 1e9 ? numero(n / 1e9, 2) + '\u00a0' + t('gb') : numero(n / 1e6, 1) + '\u00a0' + t('mb');

  // ---------- pintar ----------
  // Cada pieza: espera (todavía no toca), ahora (con el aro del progreso), bien, mal o lista (está, sin más)
  function pieza(cual, modo, dato, parte) {
    const p = piezas[cual];
    for (const m of ['espera', 'ahora', 'bien', 'mal']) p.classList.toggle(m, m === modo);
    p.querySelector('small').textContent = dato || '';
    p.style.setProperty('--p', parte === undefined ? 0 : Math.max(0.02, parte));
  }
  let obrero = null, estado = { fase: 'nada' }, enlace = '', dentro = 0;
  function pinta() {
    const e = estado, fase = e.fase, trabaja = fase === 'disco' || fase === 'port' || fase === 'zip';
    const discoBien = !!e.region, soloFaltaElPort = fase === 'fallo' && e.codigo === 'sinPort';
    const ajeno = fase === 'fallo' && !soloFaltaElPort && (discoBien && e.codigo !== 'incompleto' || ['sinRed', 'portRoto', 'noSeLee', 'otro'].includes(e.codigo) || !TEXTOS[e.codigo]);
    const parte = (p) => (Math.floor((p || 0) * 100) / 100).toLocaleString(idioma(), { style: 'percent' });
    taller.dataset.estado = soloFaltaElPort ? 'bien' : fase;
    taller.setAttribute('aria-busy', trabaja);
    for (const c of ['disco', 'port', 'zip']) piezas[c].querySelector('b').textContent = t(c === 'zip' && e.solo ? 'nro' : c);

    if (fase === 'nada') pieza('disco', 'espera', '');
    else if (fase === 'disco') pieza('disco', 'ahora', t('mirando'));
    else if (fase === 'fallo' && !soloFaltaElPort && !ajeno) pieza('disco', 'mal', t('noSirve'));
    else pieza('disco', discoBien ? 'bien' : 'lista', e.region || '');

    if (fase === 'port') pieza('port', 'ahora', parte(e.partePort), e.partePort || 0);
    else if (fase === 'zip' || fase === 'listo') pieza('port', 'bien', e.version);
    else if (soloFaltaElPort || publicada === '') pieza('port', 'espera', t('pronto'));
    else if (ajeno && (e.codigo === 'sinRed' || e.codigo === 'portRoto')) pieza('port', 'mal', '');
    else pieza('port', 'lista', publicada || '');

    if (fase === 'zip') pieza('zip', 'ahora', parte(e.parteZip), e.parteZip || 0);
    else if (fase === 'listo') pieza('zip', 'bien', pesa(e.pesa));
    else pieza('zip', 'espera', '');

    titulo.textContent = t(fase === 'listo' ? (e.solo ? 'tituloPort' : 'tituloListo') : soloFaltaElPort ? 'tituloBien' : fase === 'fallo' ? (ajeno ? 'tituloRed' : 'tituloFallo') : trabaja ? 'tituloVa' : 'titulo');
    const texto = dentro > 0 && !trabaja ? t('suelta')
      : fase === 'listo' ? t(e.solo ? 'finSolo' : 'fin', e)
      : fase === 'nada' ? t(publicada === '' ? 'nadaSinPort' : raton.matches ? 'nadaRaton' : 'nada')
      : trabaja ? t({ disco: 'pasoDisco', port: 'pasoPort', zip: 'pasoZip' }[fase])
      : TEXTOS[e.codigo] ? t(e.codigo, e.datos) : t('otroFallo', e.detalle);
    if (aviso.textContent !== texto) aviso.textContent = texto;

    elegir.hidden = trabaja || fase === 'listo' || soloFaltaElPort;
    elegir.textContent = t(fase === 'fallo' ? 'otro' : publicada === '' ? 'comprobar' : 'elegir');
    otro.hidden = !elegir.hidden;
    otro.textContent = t(trabaja ? 'cancelar' : 'otro');
    icono.hidden = fase !== 'listo' && !(soloFaltaElPort && e.icono);
    if (!icono.hidden) { const src = e.icono || 'img/icono.jpg'; if (verIcono.getAttribute('src') !== src) verIcono.src = src; icono.querySelector('span').textContent = t(e.iconoMal ? 'iconoMal' : e.icono && !e.tuyo ? 'icono' : 'iconoPort'); }
    cambiarIcono.hidden = fase !== 'listo';
    cambiarIcono.textContent = t('cambiarIcono');
    for (const i of document.querySelectorAll('.fila img')) { const src = e.icono || 'img/icono.jpg'; if (i.getAttribute('src') !== src) i.src = src; } // y así saldrá en el menú de la consola
    guardar.hidden = fase !== 'listo';
    if (fase === 'listo') { guardar.href = enlace; guardar.download = e.nombre; guardar.textContent = t('guardar', { solo: e.solo, nombre: e.nombre, tam: pesa(e.pesa) }); }
  }

  // ---------- trabajar ----------
  function para() {
    if (obrero) obrero.terminate();
    obrero = null;
    if (enlace) URL.revokeObjectURL(enlace);
    enlace = '';
    if (estado.icono) URL.revokeObjectURL(estado.icono);
    estado.icono = '';
  }
  function empieza(f) {
    if (!f) return;
    para();
    const c = taller.getBoundingClientRect(); // que se vea cómo va
    if (c.top < 70 || c.bottom > innerHeight) taller.scrollIntoView({ block: c.height > innerHeight - 90 ? 'start' : 'center' });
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
      } else if (m.tipo === 'iconoMal') {
        estado.iconoMal = true;
      } else if (m.tipo === 'listo') {
        const tuyo = estado.fase === 'listo'; // ya estaba: vuelve con la imagen que se eligió
        for (const u of [enlace, estado.icono]) if (u) URL.revokeObjectURL(u);
        enlace = URL.createObjectURL(m.blob);
        estado = { fase: 'listo', region: 'PAL', version: m.version, solo: m.solo, nombre: m.nombre, archivos: m.archivos, pesa: m.blob.size, blob: m.blob, tuyo, icono: m.icono ? URL.createObjectURL(m.icono) : '' };
      } else {
        const ic = m.datos && m.datos.icono;
        estado = { fase: 'fallo', region: estado.region, version: estado.version, codigo: m.codigo, datos: m.datos, detalle: m.detalle, icono: ic ? URL.createObjectURL(ic) : '' };
      }
      pinta();
    };
    obrero.onerror = (e) => { estado = { fase: 'fallo', codigo: 'otro', detalle: e.message || 'worker' }; pinta(); };
    obrero.postMessage({ archivo: f, base: new URL('./', location.href).href });
  }

  // ---------- botones, arrastrar y soltar, idioma ----------
  const pide = () => { archivo.value = ''; archivo.click(); };
  elegir.addEventListener('click', pide);
  piezas.disco.addEventListener('click', () => { if (estado.fase === 'nada') pide(); }); // el hueco del disco también abre el selector
  archivo.addEventListener('change', () => empieza(archivo.files[0]));
  otro.addEventListener('click', () => { const trabajaba = !!obrero && estado.fase !== 'listo' && estado.fase !== 'fallo'; para(); estado = { fase: 'nada' }; pinta(); if (trabajaba) elegir.focus(); else pide(); });
  const ponImagen = (f) => { if (f && obrero && estado.fase === 'listo') { estado.iconoMal = false; obrero.postMessage({ imagen: f }); } };
  cambiarIcono.addEventListener('click', () => { imagen.value = ''; imagen.click(); });
  imagen.addEventListener('change', () => ponImagen(imagen.files[0]));
  const trae = (e) => e.dataTransfer && Array.from(e.dataTransfer.types).includes('Files');
  const encima = (n) => { const antes = dentro > 0; dentro = Math.max(0, n); if (dentro > 0 !== antes) { taller.classList.toggle('encima', dentro > 0); pinta(); } };
  addEventListener('dragenter', (e) => { if (trae(e)) { e.preventDefault(); encima(dentro + 1); } });
  addEventListener('dragover', (e) => { if (trae(e)) { e.preventDefault(); e.dataTransfer.dropEffect = 'copy'; } });
  addEventListener('dragleave', (e) => { if (trae(e)) encima(dentro - 1); });
  addEventListener('drop', (e) => { if (trae(e)) { e.preventDefault(); encima(0); const f = e.dataTransfer.files[0]; if (f && estado.fase === 'listo' && f.type.startsWith('image/')) ponImagen(f); else empieza(f); } });
  addEventListener('idioma', pinta);
  fetch('port/version.json').then((r) => r.json()).then((v) => { publicada = v.version || ''; pinta(); }).catch(() => {});
  pinta();
})();
