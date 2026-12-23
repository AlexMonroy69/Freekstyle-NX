// El menú (marcador de la sección en la que estás y panel del móvil), el idioma y la comparación de imágenes.
'use strict';
(function () {
  const raiz = document.documentElement, menu = document.getElementById('menu'), abre = document.getElementById('abre');
  const enlaces = Array.from(menu.querySelectorAll('a[href^="#"]'));
  const secciones = enlaces.map((a) => document.querySelector(a.getAttribute('href')));
  const ancho = matchMedia('(min-width: 1121px)');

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
  const TITULOS = { es: 'Freekstyle NX: el juego de PS2, nativo en tu Switch', en: 'Freekstyle NX: the PS2 game, native on your Switch' };
  const botones = Array.from(document.querySelectorAll('[data-idioma]'));
  function textos() {
    const i = raiz.lang;
    document.title = TITULOS[i];
    for (const b of botones) b.setAttribute('aria-pressed', b.dataset.idioma === i);
    for (const e of document.querySelectorAll('[data-aria-es]')) e.setAttribute('aria-label', e.getAttribute('data-aria-' + i));
    for (const e of document.querySelectorAll('[data-alt-es]')) e.alt = e.getAttribute('data-alt-' + i);
  }
  for (const b of botones) b.addEventListener('click', () => {
    if (raiz.lang === b.dataset.idioma) return;
    raiz.lang = b.dataset.idioma;
    try { localStorage.setItem('idioma', raiz.lang); } catch (e) {}
    textos();
    marca(true);
    dispatchEvent(new Event('idioma')); // pagina.js vuelve a escribir la pizarra
  });

  // ---------- comparación ----------
  const compara = document.getElementById('compara'), rango = compara.querySelector('input');
  rango.addEventListener('input', () => compara.style.setProperty('--x', rango.value + '%'));

  textos();
  marca(true);
})();
