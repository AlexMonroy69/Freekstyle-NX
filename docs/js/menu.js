// El menú (marcador de la sección en la que estás y panel del móvil), el idioma y la comparación de imágenes.
'use strict';
(function () {
  const raiz = document.documentElement, menu = document.getElementById('menu'), abre = document.getElementById('abre');
  const enlaces = Array.from(menu.querySelectorAll('a[href^="#"]'));
  const secciones = enlaces.map((a) => document.querySelector(a.getAttribute('href')));
  const ancho = matchMedia('(min-width: 1240px)');

  // ---------- marcador ----------
  let actual = -2;
  function marca(forzar) {
    const linea = innerHeight * 0.38, fin = innerHeight + scrollY >= document.body.scrollHeight - 4;
    let i = -1;
    secciones.forEach((s, k) => { if (s.getBoundingClientRect().top <= linea) i = k; });
    if (fin) i = secciones.length - 1;
    if (i === actual && !forzar) return;
    actual = i;
    enlaces.forEach((a, k) => { if (k === i) a.setAttribute('aria-current', 'true'); else a.removeAttribute('aria-current'); });
    const a = enlaces[i];
    menu.style.setProperty('--ancho', a && a.offsetWidth ? a.offsetWidth - 27 + 'px' : 0); // 27: el margen de los lados del enlace
    if (a) menu.style.setProperty('--x', a.offsetLeft + 13.5 + 'px');
  }
  let pendiente = false;
  addEventListener('scroll', () => { if (!pendiente) { pendiente = true; requestAnimationFrame(() => { pendiente = false; marca(); }); } }, { passive: true });
  addEventListener('resize', () => marca(true));
  if (document.fonts) document.fonts.ready.then(() => marca(true));

  // ---------- panel del móvil ----------
  function panel(si) {
    if (abre.getAttribute('aria-expanded') === String(si)) return;
    abre.setAttribute('aria-expanded', si);
    menu.style.setProperty('--techo', abre.closest('.barra').getBoundingClientRect().bottom + 'px'); // la franja de idiomas queda a la vista
    menu.classList.toggle('abierto', si);
    document.body.classList.toggle('quieto', si);
    for (const e of [document.querySelector('main'), document.querySelector('footer')]) e.inert = si;
  }
  abre.addEventListener('click', () => panel(abre.getAttribute('aria-expanded') !== 'true'));
  menu.addEventListener('click', (e) => { if (e.target.closest('a')) panel(false); });
  addEventListener('keydown', (e) => { if (e.key === 'Escape' && menu.classList.contains('abierto')) { panel(false); abre.focus(); } });
  ancho.addEventListener('change', () => panel(false));

  // ---------- idioma ----------
  // El inglés viene escrito en la página y se guarda antes de traducir; los demás están en idiomas/XX.js
  const botones = Array.from(document.querySelectorAll('[data-idioma]')).filter((b) => b !== raiz);
  const SITIOS = [['t', (e) => e.innerHTML, (e, v) => { e.innerHTML = v; }], ['alt', (e) => e.alt, (e, v) => { e.alt = v; }], ['aria', (e) => e.getAttribute('aria-label'), (e, v) => e.setAttribute('aria-label', v)]];
  const ingles = { codigo: 'en', titulo: document.title, descripcion: document.querySelector('meta[name=description]').content, pagina: {} };
  for (const [dato, lee] of SITIOS) for (const e of document.querySelectorAll('[data-' + dato + ']')) ingles.pagina[e.dataset[dato]] = lee(e);
  function textos() {
    const i = raiz.dataset.idioma, d = i === 'en' ? ingles : IDIOMAS[i];
    if (!d) { raiz.dataset.idioma = 'en'; return textos(); } // no llegó: se queda en inglés
    raiz.lang = d.codigo;
    document.title = d.titulo;
    document.querySelector('meta[name=description]').content = d.descripcion;
    for (const [dato, , pon] of SITIOS) for (const e of document.querySelectorAll('[data-' + dato + ']')) { const v = d.pagina[e.dataset[dato]]; pon(e, v === undefined ? ingles.pagina[e.dataset[dato]] : v); }
    for (const b of botones) b.setAttribute('aria-pressed', b.dataset.idioma === i);
    raiz.classList.remove('traduce');
    marca(true);
    dispatchEvent(new Event('idioma')); // pagina.js vuelve a escribir el taller
  }
  for (const b of botones) b.addEventListener('click', () => {
    const i = b.dataset.idioma;
    if (raiz.dataset.idioma === i) return;
    try { localStorage.setItem('idioma', i); } catch (e) {}
    traeIdioma(i, () => { raiz.dataset.idioma = i; textos(); });
  });

  // ---------- comparación ----------
  const compara = document.getElementById('compara'), rango = compara.querySelector('input');
  rango.addEventListener('input', () => compara.style.setProperty('--x', rango.value + '%'));

  if (raiz.dataset.idioma === 'en' || IDIOMAS[raiz.dataset.idioma]) textos();
  else { marca(true); traeIdioma(raiz.dataset.idioma, textos); } // todavía viene de camino
})();
