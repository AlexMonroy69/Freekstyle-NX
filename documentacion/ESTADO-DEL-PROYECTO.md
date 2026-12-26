# Freekstyle para Switch: qué estamos haciendo, cuánto llevamos y qué falta

Estado a 28-10-2026. Este documento explica el proyecto entero en lenguaje llano: cómo funciona el port, qué parte del juego está traducida, qué está emulado, cómo va en la Switch, qué se ha probado y qué queda por hacer. Para el detalle técnico de cada cambio están `README.md` y `NOTAS-PORT.md`.

---

## 1. Qué es este proyecto, en una frase

Convertir el **ejecutable de PS2** de Freekstyle (`SLES_507.53`, versión PAL europea) en un **programa nativo** para PC y para Nintendo Switch, **traduciendo su código** a C++ y compilándolo, en vez de ejecutarlo dentro de un emulador.

El repositorio **no contiene nada del juego**: ni el ejecutable, ni los datos del disco, ni el código traducido. Cada uno pone los archivos de su propio disco y el proceso de compilación los usa.

---

## 2. ¿Cuánto llevamos "descompilado"?

Primero una aclaración importante, porque es fácil confundirlo:

| | **Descompilar** | **Recompilar** (lo que hacemos) |
|---|---|---|
| Qué es | Reconstruir a mano un código fuente legible (C), función por función, que haga lo mismo que el original | Traducir **automáticamente** cada instrucción de la CPU de la PS2 (MIPS R5900) a código C++ equivalente |
| Resultado | Código que una persona entiende y puede modificar | Código correcto pero ilegible para una persona (es la traducción literal, instrucción a instrucción) |
| Cuánto cuesta | Meses o años por juego | Automático, una vez configurado bien |
| Ejemplos | Los proyectos de "decomp" de Mario 64, Zelda OoT... | Este proyecto, los ports de Xbox 360 con ReXGlue |

Este proyecto **no descompila**: **recompila**. Así que la respuesta a "cuánto llevamos" tiene dos partes:

**Código de la CPU principal (EE): está traducido el 100 %.**

| Dato | Cifra |
|---|---|
| Tamaño del ejecutable | 1.354.088 bytes, sin símbolos (sin nombres de funciones) |
| Zona de código | `0x100000`–`0x22314C` (unos 1,15 MB de instrucciones) |
| Funciones del juego localizadas | **3.692** (con sus límites exactos, en `recomp/funcmap.csv`) |
| Archivos C++ generados | 3.714 |
| Líneas de C++ generadas | **≈ 1,47 millones** (67 MB) |
| Errores de traducción al compilar | **0** |
| Entradas extra para saltos indirectos | 335 (direcciones a las que el juego salta calculando la dirección en tiempo de ejecución; el traductor no las ve solo y hay que dárselas) |
| Funciones descartadas | 9 (código muerto o datos que parecían código) |

**Funciones de las bibliotecas de Sony sustituidas por código propio: 181.** Son las funciones del kit de desarrollo de la PS2 que el juego trae dentro (gráficos `sceGs*`, núcleo del sistema, depuración `sceDeci2*`, entrada/salida...). En lugar de traducirlas, se reemplazan por una implementación en C++ que hace lo mismo en la máquina de destino (esto se llama **HLE**, *high-level emulation*). Ejemplo: `sceGsSwapDBuffDc` (cambiar el búfer de pantalla) no se traduce: se llama a nuestra función, que hace el cambio en el dibujador.

**Funciones del juego identificadas a mano: unas 30** (bucle de la carrera en `0x15D000`, máquina de estados de la carrera, reproductor de películas, analizador del audio en streaming, reloj del juego...). Solo hace falta entender a mano lo que da problemas; el resto funciona sin saber qué hace.

**Microcódigo de las unidades vectoriales (VU0/VU1): traducido casi entero.** Las VU son dos procesadores vectoriales que ejecutan programas pequeños escritos aparte (transformar vértices, iluminación, recorte). Esos programas también se traducen a C++ al compilar:

| Dato | Cifra |
|---|---|
| Bloques traducidos de VU1 | 300 |
| Bloques traducidos de VU0 | 35 |
| Pares de instrucciones traducidos | 2.943 |
| Lo que no se traduce | Instrucciones raras (función exponencial/trigonométrica de la EFU y algunas de control): van por un **intérprete** que comparte el mismo estado |

**Lo que no se traduce sino que se emula** (ver la sección 3): el chip gráfico (GS), el decodificador de vídeo (IPU), el procesador de entrada/salida (IOP) con el chip de sonido (SPU2), y los canales DMA que mueven datos entre todos ellos.

**Trabajo propio sobre PS2Recomp** (la herramienta base, de código abierto): unas 19.300 líneas añadidas en 95 archivos, guardadas como tres parches en `runtime-patches/`. Las piezas más grandes: el dibujador por GPU (3.444 líneas), el traductor de microcódigo de VU (2.033), el núcleo de la VU1 (2.304), el decodificador de vídeo (1.524), la capa de la Switch (1.114) y la SPU2 (874).

---

## 3. Cómo funciona por dentro: cada pieza de la PS2 y qué hacemos con ella

La PS2 no es "una CPU": son varios procesadores trabajando a la vez y pasándose datos. Esto es lo que hay y qué hace el port con cada uno:

| Pieza de la PS2 | Para qué la usa el juego | Qué hacemos | Cómo de rápido es |
|---|---|---|---|
| **EE** (CPU principal, MIPS R5900, 294 MHz) | Toda la lógica: física, IA, menús, cámara, preparar qué dibujar | **Traducido a C++** y compilado para ARM | Rápido (código nativo) |
| **VU0** (unidad vectorial pequeña) | Matemáticas de los esqueletos de los pilotos (animación) | Microcódigo **traducido a C++**; las instrucciones de VU0 dentro del código del EE, traducidas con él | Bien |
| **VU1** (unidad vectorial grande) | Transformar **todos los vértices** de la escena (pista, motos, pilotos, gradas) y generar los paquetes para el chip gráfico | Microcódigo **traducido a C++**, con un modelo exacto de los ciclos de la VU (esperas entre instrucciones, banderas, división...) | **Es el cuello de botella** (sección 5) |
| **VIF1** (desempaquetador de datos para la VU1) | Descomprimir los vértices al cargarlos en la memoria de la VU1 | Emulado | Pesa ≈ 12 % del hilo de VU1 |
| **GIF** (puerta de entrada al chip gráfico) | Ordenar los paquetes que van al GS | Emulado, en su propio hilo | Bien |
| **GS** (chip gráfico) | Dibujar triángulos con texturas, transparencias, niebla | **Emulado con OpenGL** en la GPU de la Switch (Mesa, controlador nouveau). Hay además un rasterizador por CPU, exacto, de referencia | Bien, salvo al presentar el cuadro (sección 5) |
| **IPU** (decodificador de vídeo MPEG-2) | Películas (`.FLM`) y pantallas (`.LSC`) | Emulado, con partes en NEON (instrucciones vectoriales del ARM) | Las películas van al ≈ 40 % |
| **IOP** (procesador de entrada/salida, otro MIPS) | Disco, mandos, tarjeta de memoria, controlador de sonido | Los **módulos originales del disco** (`MODULES/*.IRX`) corren en un IOP **emulado (intérprete)**; su sistema operativo está reimplementado en C++ | ≈ 13 % del hilo del EE |
| **SPU2** (chip de sonido) | 48 voces ADPCM, reverberación | **Emulado**, sale a 48 kHz por el altavoz de la Switch | Genera el sonido al ritmo del juego emulado |
| **DMAC, temporizadores, SIF** | Mover datos entre las piezas, medir tiempo, hablar con el IOP | Emulados en el runtime | Bien |
| **Núcleo del sistema** (hilos, semáforos, interrupciones) | Lo que el juego pide al sistema operativo de la PS2 | Reimplementado en C++ (HLE) | Bien |

**En la Switch, cada parte va en un hilo y cada hilo en un núcleo de la CPU** (la Switch deja usar 3 de sus 4 núcleos):

| Núcleo | Hilos |
|---|---|
| 0 | EE (código del juego + IOP + VU0) y, desde la última versión, el hilo GIF |
| 1 | VIF1 + VU1 + preparación de paquetes GIF |
| 2 | GS (dibujar con OpenGL y presentar en pantalla) |

La CPU se sube a 1785 MHz mientras el juego está abierto (de serie va a 1020).

---

## 4. Qué funciona hoy

**En PC y en Switch:**

- Arranque completo desde los archivos del disco, sonido incluido.
- Películas (logo de EA Sports BIG, intro) con sonido.
- Todos los menús: idioma, *PRESS START*, menú principal, crear usuario con el teclado en pantalla, elegir piloto (modelo 3D animado), moto y pista (con vídeo de vista previa).
- **La carrera completa**: pista en 3D, cielo, gradas, HUD (posición, vuelta, puntos, velocidad), rivales de la IA, pilotos animados y texturizados, saltos, "BIG AIR!".
- Sonido por altavoz: música, voces, efectos y reverberación.
- Mandos (en PC, teclado y mando a la vez; en Switch, mando).
- Texturas correctas en la Switch (resuelto el 23-10: el compilador de shaders de Mesa nouveau fallaba con las paletas).
- Capturas (L3 + R3) y grabaciones para analizar fuera de la consola (R/ZR + L3 + R3).
- Registro de cada partida (`logs/<fecha>_<hora>.log`), archivo de fallo al lado (`<mismo nombre>-fallo.txt`) y perfil por muestreo (`perfil.bin`) en la microSD.

**Todo lo que se optimiza se comprueba bit a bit:** cada cambio de velocidad debe dar exactamente el mismo resultado que antes (mismos píxeles, mismos registros, mismos ciclos). Hay bancos de pruebas para cada pieza en `tools/`. Si no da lo mismo, no entra.

---

## 5. Rendimiento en la Switch: dónde estamos y por qué va lento

### Cómo se mide

El juego es PAL: la consola refresca 50 veces por segundo. Cada refresco es un **vsync**, y para ir a velocidad real **cada vsync debe costar 20 ms o menos**. El registro lo dice cada 100 vsyncs en la línea `[fk-prof] ... total=`.

### Cómo va (última partida, 24-10)

| Parte | ms por vsync | Velocidad |
|---|---|---|
| Menús | ≈ 20 | 100 % |
| Carrera | **30–52** | **≈ 40–65 %** |
| Películas | 47–50 | ≈ 40 % |

### Evolución en la consola

| Fecha | Carrera (ms por vsync) | Qué cambió |
|---|---|---|
| 23-10, primeras pruebas | 56–100 | — |
| 23-10, texturas arregladas | 82–235 | Las paletas iban en una textura y cada una nueva se subía a la GPU |
| 23-10 | 50–105 | Reutilizar paletas con el mismo contenido |
| 24-10, 02:33 | 27–48 | Código del EE más ligero en ARM; el GIF sin copias por paquete |
| 24-10, 03:29 | 27–52 | Temporizadores perezosos, IPU con NEON |
| 24-10, 04:55 | 30–52 | Ruta rápida del microcódigo de VU1: **sin mejora en la consola** |

Las mejoras grandes llegaron al principio. Las tres últimas rondas no se notaron (ver más abajo por qué).

### El cuello de botella: el hilo de VU1

En carrera, el tiempo total de cada vsync es casi exactamente lo que tarda el hilo de VU1 (total ≈ hilo de VU1 + 2–4 ms). Los demás hilos le esperan:

| Hilo | ms de CPU por vsync en carrera |
|---|---|
| VU1 (con VIF1 y paquetes GIF) | **20–47** |
| GS | 17–35 |
| EE | 18–25 (la mitad del tiempo, esperando a la VU1) |
| GIF | 4–13 |

**Por qué la VU1 pesa tanto:** cada vsync de carrera el juego lanza unas 1.100 llamadas a programas de VU1, que suman del orden de un millón de ciclos de VU. En la PS2, la VU1 es un chip dedicado que hace 4 multiplicaciones y sumas por ciclo. En la Switch lo tiene que hacer la CPU, y además hay que reproducir exactamente el comportamiento del chip: cuándo cada resultado está listo, las banderas, la división que tarda 7 ciclos... Si no, la geometría sale mal. Cuantos más pilotos hay en pantalla, más trabajo (cada piloto con su moto es mucho microcódigo).

Dentro del hilo de VU1 (perfil de la consola): bloques de microcódigo traducido ≈ 45 %, desempaquetado VIF ≈ 12 %, colas de banderas y división ≈ 8 %, bucle de despacho ≈ 6 %, el resto esperando o en copias.

### Por qué las últimas mejoras no se notaron (y qué cambia ahora)

Se medía en el PC y en un emulador de ARM contando instrucciones. Eso no predice bien el procesador de la Switch (Cortex-A57). La ruta rápida de la VU1 hace un 27–30 % menos de instrucciones, pero en la consola tarda lo mismo. Reproduciendo la grabación real de carrera, el ahorro es de solo un 3,5 %. Además, en el código máquina de la consola apareció un problema propio del A57: el compilador pasaba los vectores por registros enteros, y cada paso entre los dos tipos de registro cuesta varios ciclos. Ya está corregido.

**Para no volver a equivocarse:** el último `.nro` trae un **banco de pruebas que se ejecuta en la propia consola** (`FK_BANCO_VU=1` en `opciones.txt`). Al arrancar reproduce las grabaciones de carrera hechas con el botón y mide en el Cortex-A57 cuánto tarda cada variante, si el resultado es idéntico y qué bloques gastan más. A partir de ahora cada cambio en la VU1 se decide con esas cifras.

### El hilo del GS

No es el cuello de botella hoy, pero lo será cuando la VU1 baje. Casi la mitad de su tiempo se va en **presentar el cuadro**: espera a que la GPU termine, baja la imagen a la memoria de la CPU, la convierte y la vuelve a subir para mostrarla. Se puede presentar directamente desde la GPU.

---

## 6. Errores conocidos

| Error | Qué se sabe |
|---|---|
| **Motos y ruedas de los rivales que desaparecen** | Casi seguro **no es un fallo de la traducción, sino la lentitud**. El juego mide con su reloj (`COP0 Count`) cuánto tarda cada cuadro. Si va lento, baja el nivel de detalle de los modelos (función `0x1E68B0` → `0x1F0280`, nivel en el byte `0x88` de cada objeto), y en el nivel bajo la moto no se dibuja. En PC se comprobó con `FK_COUNT_VSYNC=1`: el reloj avanza con los vsync emulados, el juego cree que va a tiempo y la moto sale siempre entera. A cambio, todo va a cámara lenta si no se llega a 20 ms por vsync. En la Switch se confirma poniendo `FK_COUNT_VSYNC=1` en `opciones.txt`. Se arreglará solo al llegar a velocidad completa |
| **Sonido lento y desfasado** | La SPU2 genera el sonido al ritmo del juego emulado: al 50 % de velocidad salen ≈ 24.000 muestras por segundo de las 48.000 necesarias, y la salida las estira sin cambiar el tono. No es un fallo del sonido: mejora a la vez que el rendimiento |
| **Pantalla de carga con franjas** (la de los controles, 640×448) | Franjas de 32 líneas desplazadas, como una imagen leída con otro ancho de búfer. Solo en la Switch. Sin investigar todavía |
| **Tirones al empezar la carrera** (PC) | VU1 ≈ 24 ms en los primeros cuadros |
| **Desfase de audio en la intro** (PC, a veces) | Pendiente |

---

## 7. Qué falta, en orden

### 1. Rendimiento de la VU1 (lo que más importa)

1. **Medir en la consola** con el banco de pruebas (`FK_BANCO_VU=1`) y decidir cada optimización con esas cifras.
2. **Repartir el trabajo del hilo de VU1:** el núcleo del EE está medio parado en carrera. El desempaquetado VIF (≈ 12 %) se puede preparar en otro hilo antes de que la VU1 lo necesite.
3. **Traducir el microcódigo por regiones enteras** (todo un bucle de vértices en una función, con los registros de la VU en registros de la CPU de bloque a bloque) en lugar de bloque a bloque. Es la forma de bajar el coste por instrucción de VU de verdad.
4. Las colas de banderas y de división (≈ 8 %) y el bucle de despacho (≈ 6 %).

### 2. GS: presentar desde la GPU

Quita casi la mitad del trabajo del hilo del GS: la espera a la GPU, la descarga, la conversión y la nueva subida. El registro ya apunta qué configuración de pantalla usa el juego en cada momento (`[fk-gs] present ...`), que es lo que hace falta para replicarla en la GPU.

### 3. EE

- **IOP:** ≈ 13 % del hilo del EE, en el intérprete de los módulos de sonido. Opciones: un intérprete más rápido o el IOP en su propio hilo (con riesgo de desincronizar sonido y disco).
- **VU0:** ≈ 10 % del EE.
- **Películas:** el IPU podría decodificar en otro núcleo mientras el juego sigue (hasta ≈ 25 % del EE en las películas).

### 4. Errores

- Comprobar en la Switch que las motos salen con `FK_COUNT_VSYNC=1` (sección 6).
- Pantalla de carga con franjas.

### 5. Lo demás

- Comprobar los Joy-Con (botones y stick).
- Decidir el vsync en pantalla (`FK_VSYNC`) cuando el juego llegue a velocidad completa.
- **Instalador:** una herramienta que lea el ISO del usuario, compruebe que es la versión correcta, recompile y deje la carpeta lista para la microSD.

---

## 8. Cómo se compila (resumen)

1. `build.sh` (PC/Linux): descarga PS2Recomp en la versión base, aplica los parches de `runtime-patches/` y traduce `SLES_507.53` a C++ (≈ 1,47 millones de líneas). Compila la versión de PC y la herramienta que traduce el microcódigo de VU.
2. `build-switch.sh`: con devkitPro (o su imagen de Docker), compila lo mismo para la Switch y genera `freekstyle.nro`. La primera vez tarda ≈ 30 minutos.
3. En la microSD, carpeta `switch/freekstyle/`: `freekstyle.nro`, `SLES_507.53`, `SYSTEM.CNF`, `FREEKDAT.PS2`, `MODULES/`, `SXDATA/`.
4. Se abre **manteniendo R al lanzar un juego** (modo aplicación; en modo applet no hay memoria).

---

## 9. Cómo ayudar a probar

1. Copiar el `.nro` nuevo a `switch/freekstyle/`.
2. Opcional: `switch/freekstyle/opciones.txt`, con una opción por línea:
   - `FK_BANCO_VU=1`: banco de pruebas de VU1 al arrancar (necesita las grabaciones en `switch/freekstyle/grabaciones/`).
   - `FK_COUNT_VSYNC=1`: detalle completo siempre (para comprobar lo de las motos; el juego irá a cámara lenta).
   - `FK_VU_AOT_RUTA=0`: desactiva la ruta rápida de la VU1 (por si algo se ve raro).
3. Jugar una carrera.
4. Mandar el registro de esa partida (`logs/<fecha>_<hora>.log`) y `perfil.bin`. Si hay fallos de imagen, también una captura (L3 + R3). Si se cierra solo, el `-fallo.txt` que queda al lado.

---

## 10. Glosario

| Término | Qué es |
|---|---|
| **Recompilación estática** | Traducir el código máquina de un programa a otro lenguaje antes de ejecutarlo, una sola vez |
| **Emulación** | Imitar un chip con un programa que hace lo mismo que él, instrucción a instrucción o registro a registro |
| **HLE** | Sustituir una función del sistema o de una biblioteca por una equivalente escrita a mano, sin emular lo que hay debajo |
| **AOT** | *Ahead of time*: traducir antes de ejecutar (aquí, el microcódigo de VU, al compilar) |
| **Intérprete** | Ejecutar instrucción a instrucción sin traducir; más lento, pero vale para todo |
| **EE, VU0, VU1, GS, IPU, IOP, SPU2** | Los procesadores de la PS2 (ver la sección 3) |
| **vsync** | Cada refresco de pantalla: 50 por segundo en PAL, es decir, 20 ms |
| **Microcódigo** | Los programas que ejecutan las unidades vectoriales VU0 y VU1 |
| **NEON** | Las instrucciones vectoriales de la CPU ARM de la Switch (4 operaciones a la vez) |
| **Cortex-A57** | El procesador de la Switch (4 núcleos, el juego usa 3) |
| **Bit a bit** | Que el resultado de una optimización sea exactamente igual al de antes, sin un solo bit distinto |
