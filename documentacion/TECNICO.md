# Documento técnico

Port nativo de **Freekstyle** (EA, 2002) mediante recompilación estática del ejecutable de PS2 con [PS2Recomp](https://github.com/ran-j/PS2Recomp). No es un emulador: el código MIPS del juego se traduce a C++ y se compila para la plataforma destino.

Este repositorio **no contiene ningún archivo del juego**. Cada usuario debe aportar los archivos de su propio disco original.

## Versión soportada

| Campo | Valor |
|---|---|
| Ejecutable | `SLES_507.53` (PAL Europa, v1.00) |
| Compilador original | Metrowerks CodeWarrior MIPS 2.4.1 |
| Tamaño | 1.354.088 bytes, sin símbolos |

## Contenido

| Ruta | Qué es |
|---|---|
| `recomp/config.toml` | Configuración de PS2Recomp: funciones de Sony ubicadas por dirección, puntos de entrada indirectos y parches |
| `recomp/funcmap.csv` | Mapa de 3.692 funciones con sus límites correctos |
| `runtime-patches/0001-*.patch` | DMAC y comandos SIF entre EE e IOP |
| `runtime-patches/0002-*.patch` | IPU, DMA del IPU y del scratchpad, heap del IOP, reloj COP0, CD asíncrono, ramas de 64 bits y trazas de depuración |
| `runtime-patches/0003-*.patch` | Subida de texturas (`sceGsExecLoadImage` con el paquete real de la libgraph), doble búfer en modo de campos, presentación 4:3 sin parpadeo, `cvt.w.s`, **arreglos del recompilador** (macros de VU0 que acceden a su memoria, instrucciones MMI de intercambio/desplazamiento, `VRSQRT`/`VDIV`/`VCLIPw`), `UNPACK V4-5`, entrada por guion, trazas de depuración, la **traducción del microcódigo de VU0/VU1 a C++** (ver *Rendimiento*) y la **SPU2 emulada** con salida de sonido |
| `build.sh` | Reconstruye todo desde cero en Linux |
| `build-switch.sh` | Compila el `.nro` para Nintendo Switch (después de `build.sh`) y, si se le da la carpeta de la microSD, lo copia a `switch/freekstyle/` |
| `ESTADO-DEL-PROYECTO.md` | Explicación general en lenguaje llano: qué es el port, cuánto código está traducido, qué se emula, cómo va en la Switch y qué falta |
| `NOTAS-PORT.md` | Estado del trabajo, decisiones tomadas, lo probado y lo que falta (para retomar el proyecto) |
| `tools/regen.sh` | Recompila el ELF tras cambiar `config.toml` y copia sólo los archivos que cambiaron |
| `tools/prepare_game_dir.sh` | Copia la carpeta del disco con los nombres en MAYÚSCULAS y crea `SYSTEM.CNF` si falta |
| `tools/run_xvfb.sh` | Ejecuta el port sin pantalla (Xvfb), toma capturas y puede pulsar teclas |
| `tools/run_seq.sh` | Igual, pero sigue un guion de teclas/esperas/capturas (p. ej. para llegar a un menú concreto) |
| `tools/scan_entries.py` | Busca destinos de llamadas indirectas que faltan en `config.toml` (`entry_points`) |
| `tools/vudis.py` | Desensamblador de microcódigo VU0/VU1 (para los volcados de `FK_DUMP_VU0`) |
| `tools/vu1_replay.cpp` | Reproduce fuera del juego las llamadas a VU1 de un vsync (`FK_DUMP_VU1`) y saca un hash por llamada y por paquete `XGKICK`: banco de pruebas del intérprete y del AOT |
| `tools/gs_replay.cpp` | Reproduce un vsync del GS grabado con `FK_GS_RECORD` (VRAM inicial + todas las órdenes) sobre el rasterizador, mide el tiempo y saca un hash de la VRAM: banco de pruebas para acelerar el GS sin cambiar ni un píxel |
| `tools/gs_gpu_compare.cpp` | Reproduce un vsync grabado con el rasterizador por CPU y con el **dibujador por GPU** y compara los búferes (color, alfa y Z): imagen con los dos resultados y la diferencia, y tiempos |
| `jugar.sh` | Abre el juego con la tarjeta gráfica y manda lo que imprime a `logs/<fecha>_<hora>.log` (la consola de Windows frena el juego). `FK_PROF=1 ./jugar.sh` muestra los tiempos al cerrar |
| `tools/probar_gpu.sh` | Llega a la carrera sola con cada forma de subir datos a la GPU (`FK_GS_GPU_UPLOAD`, por defecto los modos 4 y 1) y resume los tiempos de `[fk-gpu]` y `[fk-prof]` de cada una |
| `tools/comparar.sh` | Corre la misma carrera con varias configuraciones (variables de entorno) y resume la media de `[fk-prof]` de cada una: `tools/comparar.sh 200 "-" "FK_GS_FRONTEND_THREAD=1"` |
| `tools/gen_fkgl.py` | Regenera `fk_gl.h`/`fk_gl.cpp` (cargador mínimo de OpenGL del dibujador por GPU) con las funciones y constantes que usan sus fuentes |
| `tools/vu_aotdiff.cpp` | Reproduce una diferencia entre AOT e intérprete guardada por `FK_VU_AOT_CHECK=/carpeta` |
| `tools/vu1_grabacion.py` | Separa una grabación de VU1 hecha con el botón (`grabaciones/vu1NNNN.bin`) en los archivos de `FK_DUMP_VU1` para `tools/vu1_replay.cpp` |
| `tools/gs_quien_pinta.cpp` | Reproduce una grabación del GS con el rasterizador por CPU y dice qué primitivas cambian un rectángulo del búfer de color, con todo su estado (textura, prueba alfa, mezcla, Z), y a qué búferes dibuja el vsync |
| `tools/pruebas/` | Pruebas de equivalencia de las optimizaciones (cada archivo dice cómo compilarlo): tabla de clases de dirección del EE con las 2^32 direcciones, árbitro GIF, desempaquetado VIF con máscara, IDCT y conversión de color del IPU con NEON (estas dos en ARM, con qemu) |
| `tools/perfil_switch.py` | Lee el `perfil.bin` del perfil por muestreo de la Switch (`FK_PERFIL`) con el `.elf` de esa compilación: por ventana de 20 s y por hilo, las funciones donde está (propio), las del juego con lo que llaman y quién llama a las del runtime |
| `tools/vu_aot_bench.cpp` | Banco de pruebas del AOT de VU sin los datos del juego: casos aleatorios con el microcódigo real, hash de todo el estado que toca el AOT y tiempo. Para validar un cambio del generador: misma salida con el AOT antiguo y el nuevo. Compilado para ARM (`-DBANCO_SOLO_VU`) corre con qemu |
| `tools/ipu_lsc_test.cpp` | Prueba aislada del IPU: decodifica una imagen `.LSC` |
| `tools/ipu_mpeg_test.cpp` | Prueba aislada del IPU con MPEG-2 real (imagen I comparada con una referencia) |
| `notas/ultimo-arranque.log` | Salida del último arranque |

## Cómo compilar (Linux)

```bash
./build.sh /ruta/a/la/carpeta/del/disco          # versión final (con LTO, el enlace tarda ~10 min)
FAST=1 ./build.sh /ruta/a/la/carpeta/del/disco   # sin LTO, para depurar
```

La carpeta del disco debe tener `SLES_507.53`, `FREEKDAT.PS2`, `MODULES/` y `SXDATA/` (da igual si están en mayúsculas o minúsculas: `build.sh` crea `work/game/` con los nombres como en el disco). Si falta `SXDATA/AV/ALL.AV`, `prepare_game_dir.sh` crea uno "mudo" del mismo tamaño (solo bloques de relleno `LLIF`): los menús funcionan, pero la carrera parece necesitar el archivo real.

Para ejecutar sin monitor: `tools/run_xvfb.sh work/game 120 capturas 10 Return` (120 s, una captura cada 10 s y pulsa Start).

Teclado: flechas/WASD = cruceta y stick izquierdo, X/Espacio = ✕, C/Retroceso = ○, Z = □, V = △, Q/E = L1/R1, 1 o Mayús izq./3 o Mayús der. = L2/R2, Intro = Start, Tab = Select, Ctrl izq./der. = L3/R3. Esc cierra el juego.
Mando del PC (distribución de Xbox): A = ✕, B = ○, X = □, Y = △, LB/RB = L1/R1, gatillos = L2/R2, sticks y cruceta como en la PS2. Teclado y mando funcionan a la vez. El mando emulado arranca en **modo analógico** (como un DualShock 2 con el botón ANALOG encendido): con el stick se gira de forma progresiva.

## Nintendo Switch (homebrew)

```bash
./build.sh /ruta/a/la/carpeta/del/disco      # una vez: runtime parcheado, juego recompilado, vu1aot_gen
./build-switch.sh /mnt/d                      # .nro; con la ruta de la microSD lo copia a switch/freekstyle/
```

Hace falta devkitPro con `switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake`. En la microSD, la carpeta `switch/freekstyle/` lleva `freekstyle.nro`, `SLES_507.53`, `SYSTEM.CNF`, `FREEKDAT.PS2`, `MODULES/` y `SXDATA/` (nombres en mayúsculas). Se abre desde el menú homebrew **manteniendo R al lanzar un juego** (modo aplicación: ~3,2 GB de memoria; en modo applet no llega).

En la Switch el runtime usa raylib sobre SDL2 + EGL/OpenGL de Mesa (nouveau). Lo propio de la plataforma está en `ps2xRuntime/src/lib/fk_platform.cpp`:
- un registro por partida en `switch/freekstyle/logs/AAAA-MM-DD_HH-MM-SS.log`, con la fecha y la hora de la consola (se confirma en la microSD cada medio segundo). No se borra ninguno; dos partidas en el mismo segundo llevan `-2`, `-3`... Si el programa se cae, al lado queda `<mismo nombre>-fallo.txt` con registros y pila relativos al `.nro`. Hasta la 1.1.0 había un solo `ultima-partida.log`, que se pisaba al abrir el juego;
- `opciones.txt` en la misma carpeta: una variable por línea (`FK_PROF=1`, `FK_VSYNC=1`...);
- hilos con pila de 8 MB (`--wrap=pthread_create`), EE en el núcleo 0, VU1 en el 1, GS y paquetes GIF en el 2, con prioridades 56, 57, 58 y 59 en ese orden (`FK_PRIORIDADES`);
- CPU a 1785 MHz y GPU a 460 como mínimo mientras el juego está abierto (`FK_CPU_MHZ=0` y `FK_GPU_MHZ=0` las dejan como estén);
- un solo hilo usa OpenGL: el del GS dibuja y presenta en pantalla (Mesa nouveau no aguanta dos hilos con contextos a la vez); `FK_SWITCH_PRESENTAR=principal` vuelve al sistema anterior;
- sonido por SDL2 (miniaudio no tiene salida para la Switch);
- L3 + R3 guarda una captura del cuadro en `switch/freekstyle/capturas/` (la captura del sistema no funciona con homebrew).
- **R (o ZR) + L3 + R3**: además de la captura, graba ese vsync para reproducirlo fuera del juego: `grabaciones/gsNNNN.bin` (VRAM + órdenes del GS, para `tools/gs_gpu_compare.cpp` y `tools/gs_replay.cpp`) y `grabaciones/vu1NNNN.bin` (todas las llamadas de VU1 del vsync; `tools/vu1_grabacion.py` las separa para `tools/vu1_replay.cpp`).

| Opción (Switch) | Por defecto | Qué hace |
|---|---|---|
| `FK_ASPECT` | `16:9` | `4:3` para la proporción original |
| `FK_VSYNC` | `0` | `1` espera al refresco de la pantalla (sin cortes, pero frena el GS) |
| `FK_CPU_MHZ` | `1785` | `0` = frecuencia de serie |
| `FK_GPU_MHZ` | `460` | Mínimo de la GPU; `0` = la del sistema |
| `FK_ESCALA` | `auto` | Resolución en portátil, en puntos por cada punto de la PS2: `2x3`, `2x2`, `1x3`, `1x2`; `0` = la original |
| `FK_ESCALA_TV` | `auto` | Lo mismo en el dock, hasta `3x4` |
| `FK_PROGRAMAS` | `2` al agrandar, `1` si no | `0` = el shader general para todo |
| `FK_BOTONES` | `1` | `0` = los botones de PlayStation |
| `FK_GS_FRONTEND_THREAD` | `1` | Paquetes GIF en su propio hilo (núcleo del GS) |
| `FK_PROF` | `1` | Tiempos cada 100 vsyncs en el registro |
| `FK_SWITCH_PRESENTAR` | — | `principal` = presentar desde el hilo principal (sistema antiguo) |
| `FK_SWITCH_PANTALLA_GPU` | `1` | `0` = el cuadro siempre por la CPU; `comprobar` = compara uno de cada 30 cuadros sacados de la GPU con la CPU |
| `FK_VIF_EN_EE` | `1` | `0` = el VIF1 se decodifica en el hilo de VU1, como antes |
| `FK_VU_RAPIDO` | `1` en Switch, `0` en PC | `1` = microcódigo de VU traducido en **modo rápido**: sin la normalización de floats de la PS2 hecha a mano (los desnormales los pone a cero la FPU y el exponente 255 se sigue corrigiendo). ≈ 20 % menos instrucciones en la VU; solo cambia el resultado en casos límite de MADD/MSUB (ver `VU1AotMath` en `ps2_vu1_aot.h`). Con `FK_VU_AOT_CHECK` saldrán esas diferencias |
| `FK_PERFIL_VU` | `0` | `1` = en cada informe de `FK_PROF`, los bloques traducidos de VU1/VU0 que más tiempo gastan (`[fk-perfil-vu]`: pc, ms/vsync, llamadas, ns por llamada) |
| `FK_PERFIL` | `0` | Perfil por muestreo de los hilos de trabajo: cada milisegundo se para un instante uno (EE, VU1, GS, GIF) y se apunta dónde está (pc, lr y los marcos de la pila). Cada 20 s se añade a `perfil.bin` en la carpeta del juego; `tools/perfil_switch.py perfil.bin ps2EntryRunner.elf` dice por ventana qué funciones gastan el tiempo (hace falta el `.elf` de la misma compilación). `0` lo apaga |
| `FK_NUCLEOS` | `0,1,2,2` | Núcleo de cada hilo de trabajo: EE, VU1, GS y paquetes GIF. Su tiempo de CPU sale en `[fk-hilos]` |

## Estado actual

**Funciona:**
- Recompilación completa con **0 errores** (zona de código `0x100000`–`0x22314C`).
- Arranque, IRX reales en el IOP emulado, lectura del disco, audio EE ↔ `AUDIO.IRX`.
- **Sonido por altavoz:** SPU2 emulada en el IOP (2 núcleos × 24 voces ADPCM, ADSR, bucles, `ENDX`, interrupción por dirección `IRQA`, DMA a la RAM de sonido, mezcla de núcleos y reverberación) que sale a 48 kHz por el dispositivo de audio del PC. Suenan la música y voces de las películas, la música de los menús y los efectos de la carrera. La pista de la intro sale idéntica a decodificar el `.FLM` directamente (correlación 0,99, sin deriva).
- IPU completo: pantallas `.LSC` y películas `.FLM` (logo EA Sports BIG, intro).
- **Pantalla de título completa** con logo 3D y textos, estable y en 4:3.
- **Todos los menús del front-end**: selección de idioma → *PRESS START* → menú principal (CIRCUIT, SINGLE RACE, FREESTYLE, FREERIDE, RECORD BOOK, OPTIONS) → 1/2 jugadores → categoría → crear usuario con el teclado en pantalla → elegir piloto y moto → elegir pista (con vídeo de vista previa).
- Carga de la pista (`L02.TRK` para Monumental Motoplex) y entrada en el bucle de la carrera (`0x15D000`).

- **¡La carrera arranca y se corre!** Pantalla *RACE LINE-UP* → carga → *PRESS ✕ TO CONTINUE* → presentación con cámara → carrera en Monumental Motoplex: pista en 3D, cielo, gradas, HUD (posición, vuelta, puntos, velocidad), los rivales de la IA y **los pilotos en 3D** (texturizados y animados, también el propio en postura de conducción). Con ✕ se acelera, se salta y aparece "BIG AIR!". Capturas en `notas/carrera-salida.png` y `notas/carrera.png`.
- **Selección de piloto con el modelo 3D** girando y animado (`notas/seleccion-piloto.png`).

**La moto que desaparece (resuelto el misterio):** el juego mide con `COP0 Count` cuánto tarda cada cuadro y, si va lento, baja el nivel de detalle de los modelos (`0x1E68B0` → `0x1F0280`, nivel en el byte `0x88` del objeto). En el nivel 1 la moto del jugador no se ve (y en el 0 se dibujan además las piezas cromadas con el programa `0xC60` de VU1). Con el PC aún por encima de 20 ms por cuadro, el juego cambia de nivel a ratos. No es un fallo de la traducción: con `FK_COUNT_VSYNC=1` (el juego cree que va a tiempo) la moto sale siempre completa. Se arreglará solo al llegar a velocidad completa. Falta probar trucos/boost y el sonido por altavoz.

**Cómo llegar a la carrera sin manos** (mando por guion, ver `FK_INPUT` en Depuración):

```bash
IN="450:x 400:x 300:start 150:down 60:x 150:x 150:x 150:x 150:x 200:x 60:down 30:down 30:down 30:down 30:right 30:right 60:x 470:x 200:x 200:x"
for i in $(seq 14); do IN="$IN 200:x"; done; IN="$IN 100:x*3000"
cd work/game && FK_INPUT="$IN" FK_SNAP="4400,4800:/tmp" ../PS2Recomp/build-game/ps2xRuntime/ps2EntryRunner ./SLES_507.53
```
(Salta la intro, idioma, PRESS START, SINGLE RACE, 1 jugador, crea el usuario "A", elige Mike Metzger, moto y pista, pulsa ✕ en *PRESS ✕ TO CONTINUE* y luego mantiene ✕ para acelerar. Hace falta el `SXDATA/AV/ALL.AV` real.)

**Rendimiento (medido con `FK_PROF=1`):** en el PC de referencia (Ryzen 5 7535HS, 6 núcleos) la carrera pasó de ≈ 400–550 ms por vsync a ≈ 52–72 ms con el GS en su hilo y el rasterizado en 6 hilos; los menús van a ≈ 11–21 ms. Lo que más pesaba entonces era el hilo del juego (columna `vu1` ≈ 30–47 ms: microcódigo de VU1 + conversión de los paquetes GIF). En esta ronda, medido en el contenedor (2 núcleos), el tiempo de CPU del hilo del juego por vsync en carrera bajó de ≈ 64 ms a ≈ 33 ms: banderas MAC/STATUS solo donde un programa las lee y FMAC vectoriales (4 carriles a la vez) en el AOT, XGKICK copiado de una vez salvo que una escritura pise lo que falta por copiar, `UNPACK` con y sin máscara por la vía rápida, el IOP avanzando en tandas de 1024 ciclos, el estado de dibujo enviado al hilo del GS solo cuando cambia, y la conversión del cuadro para la pantalla en el hilo del GS (el EE ya no espera a que el GS termine cada cuadro). Banco de pruebas de VU1 (`tools/vu1_replay.cpp`, carrera): 28 → 8 ms. Todo comprobado bit a bit (`FK_VU_AOT_CHECK`: 13 millones de llamadas reales de VU0/VU1 sin diferencias; `UNPACK` contra el bucle general en 20 000 casos aleatorios). Con eso la carrera quedó en ≈ 33–40 ms en el PC de referencia. Después, **VIF1 + VU1 + conversión GIF pasaron a su propio hilo** (como en la consola, en paralelo al EE): los datos de cada DMA se copian al lanzarla y el hilo los procesa en orden; el EE solo espera a ese hilo cuando mira o toca algo de ese lado (registros de VIF1/GIF, memoria de VU1, cambio de búfer de pantalla, funciones `sceGs*`), ≈ 1–2 veces por vsync en carrera. En el contenedor, el hilo del juego pasó de ≈ 33 a ≈ 14 ms de CPU por vsync. Para la Switch seguirá haciendo falta un backend del GS por GPU. **Películas (IPU):** la intro gastaba en el hilo del juego ≈ 15–17 ms por vsync en el PC de referencia (con tirones de hasta 40 ms que desincronizaban el sonido). El lector de bits del IPU sacaba los bits de uno en uno, la conversión de color y la salida de `BDEC` escribían byte a byte, la IDCT hacía todas las multiplicaciones aunque casi todos los coeficientes fueran cero, los registros de E/S iban en un `unordered_map` y las copias con el scratchpad eran byte a byte. Rehecho con las mismas cuentas: en el contenedor, 32 → 23 ms por vsync en la intro, con la salida del IPU idéntica byte a byte (`FK_IPU_HASH`: 1,6 millones de órdenes, 3 GB). Nota para compilar en ARM: usar `-ffp-contract=off` (el AOT y el intérprete de las VU dependen de que `a*b+c` no se fusione).

**Con el dibujador por GPU** (RTX 3050 por D3D12 en WSL) el GS baja a ≈ 5–14 ms por cuadro y lo que limita es el hilo de VIF1/VU1: ≈ 12–24 ms por cuadro en carrera según cuántos pilotos haya en pantalla (cada piloto con su moto es mucho microcódigo de VU1). Para bajarlo: las FMAC con algún carril no normal ya no repiten los 4 carriles por el camino lento, los bloqueos (`advanceTo`) van en línea, las primitivas del mismo estado se pasan al hilo del GS en grupo (`SubmitMany`, un bloqueo y una orden por grupo en vez de una por primitiva), los UNPACK con máscara no dividen por elemento y se quitaron los registros de depuración por vértice (`PS2X_ENABLE_AGRESSIVE_LOGS=OFF`). En la reproducción de 3 cuadros de carrera (`tools/vu1_replay.cpp`) el VU1 hace exactamente lo mismo que el intérprete y tarda ≈ 25–30 % menos. Para comparar configuraciones en tu PC: `tools/comparar.sh`.

## Dibujador por GPU (por defecto; `FK_GS_GPU=0` lo apaga)

Con el rasterizador por CPU la carrera a todo detalle cuesta ≈ 160 ms de CPU por cuadro (≈ 55 000 triángulos texturizados con filtro bilineal), así que ni con 6 hilos baja de ≈ 40 ms. El dibujador por GPU (`ps2xRuntime/src/lib/gs/gs_gpu_backend.cpp`) hace lo mismo con OpenGL 3.3 en el mismo hilo del GS:

- **Búferes en la GPU.** Cada búfer de color o de Z que el juego usa como destino es una textura de GL (RGBA8 o profundidad de 32 bits). La VRAM de la PS2 sigue en la CPU; cada página de 8 KB tiene como mucho un dueño en la GPU. Lo que se dibuja deja el búfer "sucio" y solo se descarga a la VRAM la parte que alguien lee (presentar, la lectura de Z de 8×5 para los destellos del sol, copias...). Lo que la CPU escribe en páginas de un búfer (subidas de imagen) se vuelve a subir.
- **Búferes que comparten páginas.** El juego dibuja en la misma zona de la VRAM con distintas anchuras (p. ej. la página 0 como búfer de 512, 256 o 128 de ancho). Antes, cada cambio echaba al otro búfer: lo bajaba entero a la VRAM con `glReadPixels` (que en D3D12 espera a la GPU) y lo volvía a subir, varias veces por cuadro al empezar la carrera (tirones de 40–60 ms y la música ralentizada). Ahora, si los dos guardan los píxeles igual (mismo formato), la página se pasa de uno a otro copiándola en la propia GPU (`glCopyImageSubData`) y cada búfer solo baja a la VRAM las páginas de las que sigue siendo dueño. Lo mismo al leerlas como textura con otra anchura (la máscara de sombras reducida a 256 y 128 se lee como `T8H` de la imagen de 512): se copian a un búfer con la forma de la textura y se leen de ahí, sin bajar nada ni decodificar. `FK_GS_GPU_NOSTEAL=1` vuelve a lo de antes.
- **Texturas.** Las de la VRAM se decodifican una vez (índices en `R8UI` + paleta, o RGBA ya con TEXA) y se guardan hasta que se escriban sus páginas. Las que el juego lee de un búfer que acaba de dibujar (el cuadro anterior para el desenfoque de movimiento, la máscara de sombras guardada en el alfa y leída como `T8H`, la reducción a 16 bits) se leen directamente de la textura de GL, sin pasar por la CPU.
- **Shader único** con las reglas del GS copiadas del rasterizador por CPU: TFX/TCC, niebla, filtro bilineal y modos de repetición/recorte hechos a mano (`texelFetch`), prueba de alfa con AFAIL (dos pasadas cuando hace falta), FBA, Z de 24 bits sin pérdidas (`glClipControl`). La mezcla `(A−B)·C>>7+D` se hace con la mezcla de la GPU (dos salidas, *dual source*) cuando se puede; si no (alfa de destino, máscaras de bits sueltos como la de las sombras `0xBFFFFFFF`, DATE), el shader lee el destino y calcula el píxel exacto, partiendo la tanda cuando dos primitivas se pisan. Con `GL_ARB_texture_barrier` (OpenGL 4.5) lo lee directamente del búfer con una barrera entre tandas; sin ella, de una copia. Las texturas que leen el mismo búfer en el que se dibuja usan una foto que solo se rehace cuando el búfer cambia por otra cosa (la selección de moto hacía cientos de copias del búfer entero por cuadro).
- **Comprobado contra el rasterizador por CPU** con `tools/gs_gpu_compare.cpp` sobre cuadros grabados de la carrera: el alfa (sombras, DATE) sale idéntico, la Z idéntica salvo bordes, y el color difiere en > 8 niveles en el 0,02 % de los píxeles (redondeos de la interpolación); en el juego, menús, película de la intro y carrera se ven igual.
- Si no hay OpenGL 3.3 (o no se puede crear el contexto) avisa con `[fk-gpu]` y sigue por CPU. Si el OpenGL que hay es por software (`llvmpipe`) también sigue por CPU, que con varios hilos va más rápido (`FK_GS_GPU=forzar` lo usa igualmente).
- **WSL2:** Mesa puede quedarse en `llvmpipe` aunque exista `/dev/dxg`. Para usar la tarjeta: `GALLIUM_DRIVER=d3d12 MESA_D3D12_DEFAULT_ADAPTER_NAME=NVIDIA` delante del comando (en portátiles con gráfica integrada, el nombre elige la NVIDIA). Se comprueba con `glxinfo -B` (paquete `mesa-utils`).
- Los vértices y los uniformes van a búferes en anillo que se escriben con `glMapBufferRange(..., UNSYNCHRONIZED)`: con `glBufferSubData` el controlador esperaba a la GPU antes de cada dibujo (en `llvmpipe`, 26 → 0,1 ms por cuadro solo en uniformes).

## Diciembre de 2026: 50 cuadros por segundo y más resolución

La versión de octubre iba en la Switch a 12–18 cuadros por segundo en carrera. Esta ronda la llevó a los 50 de la versión PAL y subió la resolución. Los cambios van por caminos nuevos al lado de los de siempre: lo que un camino nuevo no conoce lo sigue haciendo el viejo, y casi todos se pueden apagar con una variable para comparar los dos.

| Parte | Qué cambia | Archivos | Para volver a lo de antes |
|---|---|---|---|
| Programas de VU1 | Las regiones con bucles se traducen con los tiempos de las tuberías ya resueltos: dentro no quedan marcas, condiciones ni despachador | `tools/vu1aot_estatico.inc`, `ps2_vu1_aot.h` | `FK_VU_ESTATICAS=0` |
| Programas de VU0 | Cada programa que llama el EE es una función que trabaja sobre los registros del contexto, sin copiarlos de ida y vuelta | `ps2_vu0_directo.h`, `vu/ps2_vu0_directo.cpp` | `FK_VU0_DIRECTO=0` |
| VIF1 | El hilo de la VU1 recibe los datos tal como llegan y los descomprime en su sitio | `ps2_vif1_directo.cpp` | `FK_VIF_DIRECTO=0` |
| Paquetes GIF | Cada vértice se convierte una vez y pasa al GS en bloques de 64 KB ya listos para la GPU | `gs/fk_gif_directo.cpp`, `gs/fk_tandas.h` | `FK_GIF_RAPIDO=0` |
| Dibujo | Triángulos por índices, paletas recordadas por su contenido y tandas que solo se cortan cuando los triángulos se pisan de verdad | `gs/fk_gs_directo.inc`, `gs/fk_solapes.h` | `FK_GS_INDICES=0`, `FK_GS_PALETAS=0`, `FK_GS_SOLAPES=0`, `FK_GS_UNIFORMES=0` |
| Lecturas de la Z | Se copian con un shader de cálculo y se recogen después, sin parar a la GPU | `gs/gs_gpu_backend.cpp` | `FK_GS_GPU_ZCALC=0` |
| Shaders | Un programa a medida por cada tipo de dibujo, en lugar de uno que lo pregunta todo en cada punto | `gs/fk_programas.inc`, `gs/fk_claves.h` | `FK_PROGRAMAS=0` |
| Resolución | Los búferes del juego se hacen más grandes por debajo del dibujador, y la escala sube o baja según lo que trabaja la GPU | `gs/fk_escala.cpp`, `gs/fk_escala_auto.inc`, `gs/fk_ritmo.h` | `FK_ESCALA=0` |
| Películas | Las órdenes de la IPU que salen miles de veces por cuadro se hacen de una vez, y mientras dura una película el tiempo del juego va con el reloj real: así el sonido no se corta | `ps2_ipu_directa.cpp`, `fk_peli_nucleo.h` | `FK_PELI_DIRECTA=0`, `FK_PELI_RELOJ=0` |
| Botones | Iconos de la Switch en los menús y en la carrera, y una consola con sus controles en la pantalla de carga. Los dibujos son del proyecto; los del juego se reconocen por su huella | `gs/fk_botones.cpp`, `gs/fk_consola.inc` | `FK_BOTONES=0` |
| Vibración | `scePadSetActAlign` y `scePadSetActDirect` llegan a los Joy-Con y al Pro Controller: el motor grande va a la frecuencia grave y el pequeño a la aguda. `scePadInfoAct` da el tamaño de cada motor, que es como el juego los distingue. El ajuste del menú del juego empieza apagado (`0x16EEC0`, en `[patches]` de `recomp/config.toml`) y se guarda con la partida | `Kernel/Stubs/Pad.cpp`, `fk_platform.cpp` | En el menú del juego |
| IOP y sonido | Ráfagas de instrucciones que solo tocan registros y RAM, y mezcla de la SPU2 por lotes | `ps2xIOP/src/emulator/core/iop_rafaga.h`, `iop_spu2_lotes.*` | — |
| Consola | EE en el núcleo 0, VU1 en el 1, GS y paquetes GIF en el 2, cada uno con su prioridad; la GPU no baja de 460 MHz | `fk_platform.cpp` | `FK_NUCLEOS`, `FK_PRIORIDADES`, `FK_GPU_MHZ=0` |

- **El mismo código en el PC y en la consola.** Los caminos nuevos están escritos con NEON, que es lo que tiene la Switch. En el PC se usa `include/runtime/fk_neon.h`, que hace las mismas operaciones con los vectores de GCC y da los mismos resultados: lo que se prueba en el PC es lo que corre en la consola.
- **Escalas.** El juego dibuja 512×256. En portátil se llega a 2×3 (1024×768) y en el dock a 3×4 (1536×1024). Con `auto` se empieza por la más alta; si la GPU se pasa del tiempo de un cuadro se baja al escalón en el que cabe, y se vuelve a subir cuando lleva un rato holgada.
- **Lo que no es exacto.** Al agrandar se usan los programas rápidos (`FK_PROGRAMAS=2`), en los que el color puede diferir en un nivel o dos de 255. A la resolución original se usan los exactos.
- **Registro.** El de cada partida (`logs/<fecha>_<hora>.log`) lleva cada diez segundos la escala, lo que tarda la GPU, lo ocupado que está cada núcleo y lo que han hecho los caminos directos. Es lo que hay que adjuntar en un aviso.

## Versión 1.1.1: los congelamientos

Eran tres fallos distintos que se veían igual: la imagen quieta y los mandos sin responder. Los tres venían de la 1.0.

### 1. Al salir de una carrera o al cargar su segunda parte

**Lo que se veía.** De vez en cuando la imagen se quedaba quieta, con la música sonando.

**Lo que pasaba.** La música y los bancos de sonidos llegan a la memoria de la SPU con copias que `AUDIO.IRX` apunta en una cola de 11 (`+159C` las apunta, `+17FC` las arranca, `+16C4` es la interrupción que avisa de que una terminó y arranca la siguiente). El hilo de música mira si hay alguna en marcha y, si la hay, apunta la suya y se va: ya la arrancará el final de la otra. El IOP emulado entregaba las interrupciones en cualquier instrucción, incluso dentro de ese hueco de unas 25 instrucciones: el final de la copia encontraba la cola vacía, el hilo apuntaba la suya un instante después y ya nadie la arrancaba. La canción siguiente se quedaba en «empezando» y, en el siguiente cambio de pantalla, el chip esperaba para siempre (`+7198`) a que empezara para poder pararla; el juego, a su vez, esperaba al chip en `0x1936E0`.

Se comprobó forzando el choque: la 1.1.0 se congelaba en el mismo sitio en 2 a 4 entradas y salidas, y la cuenta de trabajo del IOP que quedaba en el registro (sube a casi el doble) es la misma que en los registros de quien lo encontró jugando. Con el arreglo, 80 entradas y salidas seguidas con el choque forzado y otras 80 sin forzarlo, sin un solo congelamiento, y el sonido sale igual.

**El arreglo** (`ps2xIOP/src/emulator/iop_emulator.cpp`):
- las interrupciones se atienden de una en una, por orden de llegada, y ninguna mientras el hilo en marcha las tenga cerradas (`CpuSuspendIntr`); el permiso va con cada hilo;
- además, a un hilo solo se le interrumpe en un punto tranquilo: antes de una llamada, de una vuelta o de un salto hacia atrás. Lo mismo vale para los temporizadores, para el cambio a un hilo de más prioridad y para las funciones que llama el EE. Si alguno no llega a ese punto, pasado un rato se atiende igual;
- cada orden que manda el EE se copia al búfer del IOP justo antes de atenderla, no al llegar (dos seguidas se pisaban);
- `fk_chip.cpp` mira la cola en cada vsync: si se quedara con copias apuntadas y ninguna en marcha por cualquier otro motivo, la arranca y lo escribe en el registro (`[fk-chip]`).

### 2. En la película del circuito

**Lo que se veía.** Al entrar en Circuit después de haber corrido, la imagen de la película no aparecía o se quedaba quieta, con el sonido de la película siguiendo hasta el final.

**Lo que pasaba.** En las películas y las pantallas de carga no presenta la imagen el juego, sino el hilo principal, una vez por vsync. Antes de hacerlo esperaba a que la cola de paquetes GIF quedara vacía (`feSync`). Una película manda 1 MB por cuadro sin parar: si se dibuja más despacio de lo que llega, la cola no se vacía nunca y no se presenta nada.

Se dibujaba más despacio porque cada cuadro llega en 1024 trozos de 16×16 y, si caían sobre un búfer de la GPU que había quedado de la carrera anterior, se volvía a subir ese búfer entero con casi cada trozo: 56 veces por cuadro.

**El arreglo:**
- `GS::latchHostPresentationFrame` (`gs/gs_frontend.cpp`): si no presenta el propio juego, solo espera a los paquetes que había al llegar, y como mucho 60 ms (`feSyncHastaAhora`);
- `GSGpuBackend::BeginTransfer` (`gs/gs_gpu_backend.cpp`): lo que la CPU escribe encima de un búfer de la GPU se sube una vez, antes de dibujar con él, y no con cada trozo. Solo corre prisa si ese búfer tiene algo sin bajar (`m_refreshDirty`). En la película del circuito queda en una subida por cuadro.

Se comprobó haciendo el mismo camino (freestyle, salir al menú, Circuit) con la imagen presentada como en la Switch: antes, 650 vsync seguidos sin imagen; con el arreglo, la película se ve hasta el final y pasa a elegir piloto.

### 3. Al salir después de reiniciar una carrera, o al terminar la demostración del menú

**Lo que se veía.** Pausa, Restart, seguir jugando y salir al menú: el juego se paraba. Lo mismo al dejar quieto el menú principal, cuando acababa la carrera de demostración. Pasaba siempre.

**Lo que pasaba.** Una carrera que empieza sin presentación (un reinicio o la demostración) vacía las lecturas de música pendientes justo antes de arrancar (`jal 0x129590` en `0x15EAB8`). En la PS2, el índice de `ALL.AV` tarda en llegar del disco y a esas alturas no hay ninguna. Aquí las lecturas son instantáneas: la canción ya había empezado y se tiraba su primer bloque, el que dice cuántas pistas tiene. El juego contaba 2 parejas de canales en vez de 3, `AUDIO.IRX` escribía en los canales −1 y −2, encima de sus propios datos, y la canción se quedaba en «empezando» para siempre. Al pararla, el chip no volvía a contestar.

**El arreglo.** Esa llamada se quita en `recomp/config.toml` (`0x15EAB8` = `nop`). Las otras cinco siguen igual: en una carrera con presentación, cuando llegan la canción ya está parada o se para justo después. Comprobado con reinicios y salidas en circuito, carrera simple y freestyle, y con dos demostraciones seguidas: la canción arranca siempre con sus 3 parejas.

### Lo que se arregló de paso

- **Avisos del chip al juego.** Se guardaban con `malloc` en la memoria del juego: con ella llena se perdían sin decir nada. Ahora van en huecos propios (`ps2_reserva.h`) y, si alguno se perdiera, sale en el registro (`[fk-sif]`).
- **Interrupciones cerradas en el EE.** Un aviso podía entrar en mitad de un `malloc` o un `free` del juego, que se protegen con `DI`/`EI`. Ahora espera al `EI`.
- **Memoria.** El juego se queda con toda la memoria que encuentra, y el port le quitaba 900 KB. En Crust Belt llegaban a quedar 5 KB libres. Lo que el port guarda en la memoria del juego va ahora en los últimos 160 KB, y el bloque del juego mide lo que en la PS2 (mínimo libre en Crust Belt: unos 800 KB).
- **La línea del borde de abajo.** Al pintar el cuadro en la pantalla, el suavizado mezclaba la última línea con la que hay debajo en la textura, que es de otra imagen. Se notaba con la resolución reducida: tras bajarla, debajo quedaba un trozo del cuadro anterior, más grande. Ahora no se lee fuera de lo que se ve (`GSGpuBackend::ensureScreenProg`, `gs/fk_escala.cpp`).

### Si volviera a pasar

`fk_vigila.cpp` cuenta los vsync que lleva el juego sin mandar nada a dibujar. A los 200 (4 s) escribe en el registro dónde está cada hilo del juego y del chip de sonido, por qué funciones ha llegado hasta ahí y qué espera (`[fk-parado]`). Si el juego sigue pero la imagen no cambia, el aviso es `[fk-cuelgue]`: dice por qué vsync va el juego, cuál fue el último que se vio y a qué espera quien presenta.

## Problemas resueltos

| Síntoma | Causa | Arreglo |
|---|---|---|
| Controles raros | Con un mando conectado (o cualquier dispositivo que el sistema vea como joystick) se ignoraba el teclado; el stick no hacía nada porque el mando emulado se anunciaba solo con modo digital y el juego nunca pasaba a analógico; Esc era ○ y a la vez cerraba el juego; sin zona muerta | Teclado y mando a la vez, solo dispositivos con mapeo de mando, zona muerta, el mando emulado anuncia sus dos modos y arranca en analógico (giro progresivo con el stick; con teclado, las flechas mueven cruceta y stick), ○ pasa a C/Retroceso. Comprobado en carrera: girar con la cruceta y con el stick |
| Se congelaba al mostrar la primera pantalla (`0x192B6C`) | El runtime no emulaba el IPU | `ps2_ipu.cpp`: IPU completo + canales DMA 3/4 |
| La cola de audio nunca transmitía (`0x1AA350`) | `AUDIO.IRX` pide 1 MB y el heap del IOP sólo tenía 832 KB → respondía "fallo" | Heap del IOP desde `0x80000` |
| El driver de audio del EE también fallaba | El juego sondea el heap y se queda con todo; el runtime reserva `0x1F00000+` | Al principio, un parche en `config.toml` (`0x122BE0`) para que el sondeo empezara 1 MB más abajo. Desde la 1.1.1 no hace falta: el runtime solo reserva los últimos 160 KB (`ps2_reserva.h`) y el sondeo es el original |
| Las lecturas asíncronas del CD nunca terminaban | `sceCdCallback` se ignoraba | Se llama al callback del juego tras cada `sceCdRead` |
| Las películas no avanzaban | `COP0 Count` no corría (el juego mide el tiempo entre fotogramas con él) | `mfc0 Count` lee un reloj de 294,912 MHz derivado del host |
| La libmpeg no encontraba los códigos de inicio | El recompilador comparaba `bgez/bltz/blez/bgtz` con 32 bits; tras un `ld` del IPU el valor tenía el bit 31 puesto | Ramas con 64 bits como el R5900 |
| La libmpeg perdía datos del bitstream | `sceIpuStopDMA/RestartDMA` necesitan MADR/QWC/TADR reales | DMA toIPU incremental (tag a tag) |
| Películas con macrobloques verdes | DMA toSPR en modo cadena no implementado (compensación de movimiento) | Modo cadena e intercalado para el scratchpad |
| Películas en pantalla magenta | `sceGsSetDefDispEnv` (HLE) dejaba PMODE = 0 | Se inicializan PMODE y SMODE2 como la libgraph |
| Título alternando con cuadros negros | La HLE de `sceGsSetDefDBuffDc` ponía el 2.º búfer de pantalla en `FBP=128`, que es el Z-buffer | Como la libgraph original: `zbuf/2` (=64) en modo de campos |
| "Start no avanza" en el título; sin logo ni textos | La HLE de `sceGsExecLoadImage` multiplicaba la dirección de VRAM por 8 y trataba T4HL/T4HH/T8H como 32 bits → texturas y paletas fuera de sitio | Dirección en bloques tal cual (como `BITBLTBUF.DBP`) y tamaños reales de 4/8 bits. Resultado: aparece el menú de idioma, que esperaba **✕**, no Start |
| Menús invisibles a ratos | Se capturaba la VRAM en cada vsync, a veces a medio dibujar | Captura al intercambiar búferes (`sceGsSwapDBuffDc`), con respaldo por vsync |
| Imagen aplastada y con la mitad de líneas | Se escalaba con la proporción del búfer (512×256) y se descartaban líneas alternas | Salida 4:3 (o 16:9 con `FK_ASPECT=16:9`); en búferes de altura de campo no se descartan líneas |
| Al cargar la carrera: salto a `0x1F1920` sin función | Destino de llamada indirecta calculado con `lui/addiu` dentro de una función mal delimitada | `tools/scan_entries.py` + 9 `entry_points` nuevos |
| La carrera se colgaba buscando `ALL.AV` | Faltaba el archivo | Archivo "mudo" con bloques `LLIF` (provisional) |
| La carrera se quedaba en "LOADING" | El stream de `ALL.AV` faltaba (ya se usa el real) y además `cvt.w.s` redondeaba al más cercano: la cuenta atrás `(int)(120 - 0.04)` daba siempre 120 | `cvt.w.s` trunca hacia cero y satura, como la FPU del R5900 |
| La intro se colgaba casi al final (y antes de terminar se paraba la lectura del disco) | El IOP no emulaba la SPU2: `AUDIO.IRX` reproduce el audio de la película con dos voces en bucle sobre un anillo en la RAM de sonido y pide el bloque siguiente cuando la voz pasa por `IRQA`. Sin voces ni IRQ nunca pedía más, el juego se quedaba con todos los búferes del CD llenos de bloques de audio sin consumir y el vídeo se quedaba sin datos | SPU2 emulada (`ps2xIOP/src/emulator/core/iop_spu2.cpp`) |
| ~1 GB de log por partida | Traza de entrada/salida de cada función con `flush` | Solo con `-DPS2X_FUNC_TRACE` |
| Piloto invisible en la selección (y luego negro y en pose de T) | El recompilador traducía `vsqi/vlqi/vsqd/vlqd/vilwr/viswr` (modo macro de VU0) contra la RAM principal en vez de la memoria de datos de VU0, y en `vsqi/vsqd` intercambiaba el registro VF con el VI: las matrices de los huesos nunca llegaban a VU0 y el *skinning* daba ceros | Acceso a la memoria de datos de VU0 (4 KB, índice de 8 bits) con los campos correctos |
| Piloto en pose de T (sin animación) | `pexch`/`pexcw` (y `pexeh`, `pexew`, `prot3w`, `prevh`) barajaban mal las medias palabras/palabras: el cuaternión comprimido de cada hueso se guardaba corrupto | Barajados según el manual del EE |
| Textura del piloto como "ruido" | `sceGsExecLoadImage` armaba el paquete en el heap del juego y con 256 KB fallaba sin avisar; además el juego retoca `TRXPOS.DSAY` dentro del paquete para subir la 2.ª mitad (1024×512) y la HLE usaba un formato propio | Paquete en memoria del host, troceado en tags IMAGE de ≤ 0x7FFF qw, y formato real `sceGsLoadImage` en `sceGsSetDefLoadImage` |
| Otras instrucciones mal traducidas | `vrsqrt` ignoraba el numerador; `vdiv`/`vrsqrt` entre 0 daban 0 (el VU satura a ±MAX); `vclipw` invertía los bits +/- y no usaba \|w\|; `pabsw/pabsh` leían `rs`; `padduh/psubuh` sin saturar; `psllvw/psrlvw/psravw` con operandos cruzados; `pinth/pinteh`; `pmfhi/pmflo/pmthi/pmtlo` de solo 64 bits | Corregidas en el generador de código |
| En la carrera el piloto propio era un "borrón" gigante con la textura de los tatuajes | `sqrt.s fd, ft` se traducía leyendo el campo `fs` (siempre `$f0`): la interpolación esférica de cuaterniones al mezclar animaciones daba basura | El operando de `SQRT.S` es `ft` |
| Colores de 16 bits apagados | `UNPACK V4-5` no expandía a 8 bits por canal | `RGB << 3`, `A << 7` |
| VU1 lento (≈ 150 ms de cada cuadro de carrera solo en microcódigo) | El intérprete simulaba cada ciclo: colas de escrituras diferidas recorridas ciclo a ciclo, decodificación por instrucción y banderas calculadas por la vía lenta | Modelo "perezoso" equivalente (escrituras al emitir, banderas/Q/P aplicadas solo al leerlas, XGKICK puesto al día solo cuando una escritura cae en la parte del paquete aún sin copiar) y **AOT**: el microcódigo de VU0/VU1 del ELF se traduce a C++ al compilar, con los bloqueos ya resueltos al traducir cuando se puede, FMAC vectoriales y banderas MAC/STATUS solo donde se leen. Mismos resultados bit a bit (comprobado con `vu1_replay` y con `FK_VU_AOT_CHECK` en 13 millones de llamadas reales), ~20 veces más rápido que el intérprete original |
| GS lento (≈ 70–130 ms por cuadro) | Rasterizador por software de un solo hilo que leía cada texel desde la VRAM con su formato, CLUT y TEXA en cada píxel | GS en su propio hilo; texturas decodificadas una vez a RGBA (bloques de 8×8, invalidadas al escribir en sus páginas; las de paleta guardan el índice); filtrado bilineal con los 4 canales a la vez; y rasterizado repartido en varios hilos por franjas de filas, con esperas solo cuando una primitiva lee o escribe páginas que otras en vuelo usan. Resultado idéntico bit a bit (comprobado con `gs_replay`) |
| EFU de VU1 con códigos cambiados | `ERSQRT`, `ESIN`, `EATAN`, `EEXP` decodificados con los códigos de otras operaciones | Tabla de códigos según el manual |

## Funciones identificadas a mano

| Dirección | Función |
|---|---|
| `0x1144C0` | `sceCdDiskReady` |
| `0x10B6E8` | `sceSifGetSreg` (tabla en `0x253600`) |
| `0x10B700` | `sceSifSetSreg` |
| `0x10BA70` | `_sceSifSendCmd` |
| `0x1AA070` | Inicialización del driver de audio de EA (handshake de sreg `0x1E`/`0x1F`) |
| `0x1AA210` / `0x1AA350` | Encolar y transmitir comandos de audio |
| `0x1920D0` | Envoltorio de `sceSifSendCmd` del audio |
| `0x1936C0` / `0x1938A0` | Espera y envío del bloque de audio por cuadro |
| `0x193C00` | Manejador EE de las respuestas de `AUDIO.IRX` |
| `0x122320` / `0x122BB0` | `memalign` del juego / sondeo del heap |
| `0x124330` | Callback de fin de lectura del CD |
| `0x158E90` | Reloj del juego (COP0 Count de 64 bits) |
| `0x192A30` | Carga de imágenes `.LSC` ("ipum") con IDEC |
| `0x1ACFA0` / `0x1AC800` | Bucle de reproducción de películas `.FLM` / un fotograma |
| `0x1ABC60` | Callback "sin datos" de la libmpeg (entrega bloques `MPG2`) |
| `0x16DC50` | Bucle por cuadro del front-end |
| `0x15D000` | Bucle por cuadro de la carrera |
| `0x124A40` | Fin de cuadro: `sceGsSyncPath` + `SyncV` + medio píxel por campo + `sceGsSwapDBuffDc` |
| `0x12C830` / `0x12EC40` | Carga de fuentes `.SFN` / reserva de VRAM en los bits altos del Z-buffer (T4HL/T4HH) |
| `0x12F5C0` | Carga de paletas `RED130*.PAL` y fuentes `GLYPHC16/20.SFN` |
| `0x126A80` | Analizador del stream de `ALL.AV` (bloques de 0x6000 bytes) |
| `0x15C430` / `0x15CED0` | Carrera: escena por cuadro / posproceso + fin de cuadro |
| `0x15E3C0` | Máquina de estados de la carrera (estado en `gp-0xCB0` = `0x24C1C0`; 0x0E = presentación, 0x0F = cuenta atrás, 0x10…) |
| `0x203140` / `0x203C60` / `0x203BD0` | Presentación: cuenta atrás en `gp+0x34F0`, subestado en `gp+0x34C4`, "¿pulsó ✕/Start?" |
| `0x107410`…`0x108FD0` | libmpeg y libipu de Sony (ya no se sustituyen: corren recompiladas) |

## Formatos del disco

- `.LSC`: imagen "ipum" (`ipum`, tamaño, ancho, alto, nº de imágenes) + bitstream IDEC.
- `FREEKDAT.PS2` y `.TRK`: bloques de 0x6000 bytes con trozos seguidos, cada uno con su etiqueta (cuatro letras, al revés) y su tamaño, cabecera incluida: `CTRL`, `SHOC` y `FILL`, que rellena hasta el final del bloque. Un recurso empieza con un `SHOC` de clase `SHDR` (tipo, número y tamaño ya abierto) y sigue con otros de clase `SDAT` (tal cual) o `Rdat` (comprimido: tamaño abierto y datos; lo abre la función `0x1266B0`).
- Texturas (`TXF`): cabeceras de 0x48 bytes en `TXHE`, paletas en `CLHE` y `CLDA`, y los puntos en `TXDA`, de 4 u 8 bits y sin entrelazar. En `SXDATA/FEND/FE4.TRK` están las de los menús: los pilotos, las motos y las fotos de los trucos (`ttxf`) y de los combos (`ctxf`).
- `.FLM`: bloques de 0x6000/0x1000 bytes: `MGAV` (audio), `MPG2` (vídeo MPEG-2 512×512, cabecera de 0x40 bytes) y `LLIF` (relleno).
- `SXDATA/AV/*.AV`: audio/vídeo en streaming (342 MB; uno por idioma).

El icono que la página pone en el `.nro` sale de ahí, para no publicar ningún dibujo del juego: `docs/js/icono.js` lee en el navegador el logo de `SXDATA/FEND/FE.LSC` (con los mismos bytes que da el IPU del port) y el piloto y el fuego de `FE4.TRK`, los recorta y los junta. `docs/port/recorte.png` es la máscara que separa al piloto del cielo.

## Depuración

Variables de entorno del runtime parcheado:

| Variable | Efecto |
|---|---|
| `FK_TRACE_FUNCS=1abc60,107940` | Imprime argumentos, `ra` y la pila al entrar en esas funciones recompiladas |
| `FK_WATCH=24e174,24dbe0` | Imprime esas palabras de RAM en cada tick |
| `FK_TRACE_IPU=1` | Comandos, registros y DMA del IPU |
| `FK_IPU_HASH=1` | Imprime cada 20 000 órdenes una suma de control de todo lo que ha sacado el IPU (para comprobar que un cambio en el decodificador no altera nada) |
| `FK_GS_SINDIBUJAR=1` | Solo para medir: el GS recibe todo pero no dibuja nada (para ver lo que cuestan el juego, VU1 y la conversión GIF sin la tarjeta) |
| `FK_TRACE_SIF=1` | Paquetes SIF entre EE e IOP |
| `FK_TRACE_CD=1` | Lecturas `sceCdRead` |
| `FK_TRACE_SPR=1` | DMA del scratchpad |
| `FK_TRACE_GS=1` | Registros de pantalla (PMODE, DISPFB, DISPLAY) |
| `FK_TRACE_MALLOC=1` | `malloc` del juego |
| `FK_TRACE_DMA=1` | Resumen de arranques DMA por canal |
| `FK_TRACE_VIF=1` | Resumen de VIFcodes de VIF1 y `XGKICK` de VU1 |
| `FK_TRACE_PRIM=3000` | Imprime una primitiva del GS de cada 3000 |
| `FK_DUMP_FB=/carpeta` | Guarda en PPM los búferes con FBP 0, 64, 128 y 192 (cada `FK_DUMP_EVERY` presentaciones, 120 por defecto) |
| `FK_DUMP_TEX="N:tbp,tbw,psm,w,h;..."` | En la presentación N vuelca esas texturas de la VRAM (a `FK_DUMP_FB`) |
| `FK_DUMP_RAM=tick:ruta` | Vuelca la RAM del EE (32 MB) y la VRAM (`ruta.vram`) en ese vsync |
| `FK_GSLOG=desde:hasta` | Lista por cuadro cada cambio de estado del GS, nº de primitivas, cajas de vértices/UV, `TEX0` en bruto y transferencias (`FK_GSLOG_XFER_ONLY=1`: solo transferencias) |
| `FK_TRACE_PAD=1` | Llamadas a `scePad*` |
| `FK_TRACE_P3=1` | Paquetes PATH3 y recuento por camino GIF |
| `FK_WWATCH=inicio-fin` | Punto de observación: imprime cada escritura del juego en ese rango (pc y ra) |
| `FK_ASPECT=16:9` | Salida panorámica en lugar de 4:3 |
| `FK_GS_GPU=0` | Usa el rasterizador por CPU en lugar del **dibujador del GS por GPU** (OpenGL 3.3), que va por defecto (si OpenGL es por software se vuelve solo al de CPU). En WSL, si no se dice otra cosa, se pone `GALLIUM_DRIVER=d3d12` y `MESA_D3D12_DEFAULT_ADAPTER_NAME=NVIDIA` para usar la tarjeta de Windows. Ver *Dibujador por GPU* más arriba |
| `FK_PROF=1` (GPU) | `[fk-gpu]` cada 2 s, por cuadro: primitivas, dibujos enviados a la GPU, copias del búfer (mezclas que la GPU no hace sola), descargas GPU→VRAM y subidas VRAM→GPU (con píxeles), texturas decodificadas, paletas nuevas, primitivas que tuvo que hacer la CPU y ms del hilo del GS (de ellos: enviar los dibujos, decodificar texturas, descargar) |
| `FK_GS_GPU_TRACE=1..4` | Trazas del dibujador por GPU: 1 cada tanda de dibujo con su estado, 2 cada primitiva, 3 cada descarga GPU→VRAM, cada transferencia y cada búfer creado o echado (con la línea del código que pidió la descarga), 4 cada presentación |
| `FK_GS_GPU=forzar` | Como `FK_GS_GPU=1`, pero usa la GPU aunque OpenGL sea por software (`llvmpipe`) |
| `FK_GS_GPU_UPLOAD=0..4` | Cómo se suben vértices y uniformes: 4 búfer mapeado de forma persistente, se escribe directamente en la memoria que lee la GPU (por defecto; si el controlador no tiene `glBufferStorage` se usa el 1), 1 anillo con mapeo sin sincronizar, 0 anillo con `glBufferSubData`, 2 búfer nuevo cada vez, 3 vértices dentro de bloques de uniformes que lee el shader de vértices (en D3D12/WSL los modos 0–3 costaban ≈ 450 ms por cuadro en carrera). `[fk-gpu]` muestra al final cuánto tarda cada parte del envío (vértices, uniformes, estado, dibujos, copias) |
| `FK_GS_GPU_PRESENT_SYNC=1` | Con la GPU, lee la imagen que se muestra en el mismo cuadro (por defecto se pide por adelantado y se recoge en el siguiente, sin esperar a la tarjeta: un cuadro de retraso en pantalla) |
| `FK_GS_GPU_NOSTEAL=1` | Con la GPU, cuando dos búferes del mismo formato usan las mismas páginas de la VRAM, echa al anterior (bajándolo a la VRAM) en vez de pasarle las páginas copiándolas en la GPU (solo para comparar) |
| `FK_GS_GPU_ZREAD=sync` | Con la GPU, las copias pequeñas que el juego hace desde el búfer de profundidad (8x5 píxeles alrededor del sol, para el destello) se sirven con lo leído en el cuadro anterior para no parar la tarjeta; con `sync` se leen en el momento |
| `FK_GS_GPU_NOBARRIER=1` | No usar `glTextureBarrier` (copias del búfer en su lugar): para probar controladores |
| `FK_GS_RECORD_TICKS=n` | Con `FK_GS_RECORD`: graba n vsyncs seguidos (por defecto 1); la grabación empieza en el primer vsync ≥ el pedido |
| `FK_GS_GPU_NOCLIP=1` | No usar `glClipControl` (la Z se escribe desde el shader; más lento): para probar controladores sin esa extensión |
| `FK_INPUT="450:x 400:x 300:start 150:down ..."` | Mando por guion sincronizado con los vsync: cada paso es `espera:botón` (espera relativa al anterior; `x*600` = mantener 600 vsyncs; `x+r1` = varios a la vez). Botones: `x o cuadrado triangulo start select up down left right l1 r1 l2 r2`; stick izquierdo a fondo: `sl sr su sd` |
| `FK_PAD_DIGITAL=1` | El mando emulado arranca en modo digital (solo cruceta; el stick de un mando del PC hace de cruceta) |
| `FK_PAD_DEADZONE=0.25` | Zona muerta de los sticks del mando del PC (0–0.9) |
| `FK_TRACE_PAD=1` | Llamadas a la librería del mando y cada cambio en lo que lee el juego (modo, botones, stick) |
| `FK_SNAP="2620,2700:/carpeta"` | Guarda la imagen presentada (PPM) en esos vsyncs |
| `FK_TRACE_FUNCS=...` + `FK_TRACE_DEREF=1` | Además de los argumentos, 8 palabras en `[a0]`; `FK_TRACE_MAX=N` limita las líneas por función (400) |
| `FK_TRACE_LOADIMAGE=1` | Llamadas a `sceGsSetDefLoadImage`/`sceGsExecLoadImage` |
| `FK_TRACE_VU0=1` / `FK_DUMP_VU0=/carpeta` | Microprogramas de VU0 nuevos (pc, ciclos, tick) / volcado de registros antes/después, código y memoria de datos de las 3 primeras llamadas a cada programa |
| `FK_VU0_BUDGET`, `FK_VU1_BUDGET` | Límite de ciclos por microprograma (por defecto 4 M y 65536) |
| `FK_TRACE_CHAIN=1` | Cadenas DMA largas |
| `FK_PROF=1` | Cada 100 vsyncs: ms por vsync en total, en VU1, en el GS (tiempo de rasterizado, en su hilo), `espera` (lo que el juego esperó al GS) y en VU0, y nº de llamadas |
| `FK_GS_THREAD=0` | El GS se ejecuta en el hilo del juego (por defecto va en su propio hilo) |
| `FK_GS_THREADS=N` | Hilos de rasterizado en paralelo por franjas de filas (por defecto: núcleos − 2, hasta 6). Mismo resultado que con 1 |
| `FK_GS_TEXCACHE=0` | Desactiva la caché de texturas decodificadas |
| `FK_GS_WATCHDOG=0` | Desactiva el vigilante que, si los vsync se paran 6 s, imprime `[fk-cuelgue]` con el estado del hilo del GS y de los hilos de rasterizado |
| `FK_GS_RECORD=vsync:archivo` | Graba la VRAM y todas las órdenes del GS de ese vsync (para `tools/gs_replay.cpp`) |
| `FK_VU_AOT=0` | Desactiva el microcódigo traducido (todo por el intérprete) |
| `FK_VU_AOT_RUTA=0` | Desactiva la ruta rápida de los bloques traducidos (registros de la VU en variables locales y ciclos calculados al traducir; ver `emitFastPath` en `tools/vu1aot_gen.cpp`). Mismo resultado con y sin ella |
| `FK_VU_AOT_SIN_RUTA=1` (al compilar) | El traductor no genera la ruta rápida (para comparar) |
| `FK_BANCO_VU=1` | Al arrancar, banco de pruebas de VU1 en la propia máquina: reproduce las grabaciones `grabaciones/vu1*.bin` (L3 + R3 + ZR en carrera) con y sin la ruta rápida y escribe en el registro (`[fk-banco]`) el tiempo, si el resultado es idéntico y lo que tarda cada bloque. Luego sigue el juego normal |
| `FK_VU_AOT_NONORM=1` (al compilar) | El traductor de VU1 normaliza siempre las entradas de las FMAC (por defecto se lo salta cuando sabe que el carril lo escribió otra FMAC del mismo bloque); solo para comparar |
| `FK_VU_AOT_FLAGS=1` (al compilar) | Calcula las banderas MAC/STATUS en todas las FMAC traducidas. Por defecto solo en las que algún `FMAND/FMEQ/FMOR` puede llegar a leer (el resto va por la vía vectorial, 4 carriles a la vez) |
| `FK_IOP_BATCH=n` | Ciclos del EE que se acumulan antes de hacer avanzar al IOP (por defecto 1024, ~3,5 µs; `8` = como antes, en cada llamada entre funciones) |
| `FK_PROF=1` (columnas) | Al empezar dice cuántos bloques de microcódigo traducido hay (si sale "SIN AOT", las VU van por el intérprete). Luego, cada 100 vsyncs: `vu1` = ms en el microcódigo de VU1 (incluye `gif`, la conversión de paquetes GIF; los dos en el hilo de VU1), `gs` = rasterizado en su hilo, `espera` = esperas al GS, `espera_vu` = el juego esperando al hilo de VU1, `vu0`, y por vsync: `aot`/`interp` = bloques traducidos y pares interpretados, `sinc` = veces que el juego tuvo que esperar a que el hilo de VU1 terminara |
| `FK_TRACE_UNPACK=1` | Cuenta los `UNPACK` que van por el bucle general (no por la vía rápida), por formato, máscara, modo y CL/WL |
| `FK_VU_THREAD=0` | VIF1, el microcódigo de VU1 y la conversión de paquetes GIF vuelven al hilo del juego (por defecto van en su propio hilo, en paralelo al EE, como en la consola) |
| `FK_GS_FRONTEND_THREAD=1` | La conversión de paquetes GIF en primitivas va en un hilo aparte en vez de en el de VIF1/VU1 (experimental: en WSL fue más lento, por eso está apagado) |
| `FK_VU_LEAD=1` | Cuántos cuadros puede ir el EE por delante del hilo de VIF1/VU1 (1 por defecto, como la consola con sus dos búferes de DMA). Antes solo lo frenaba la cola llena (32 MB, unos 10 cuadros): el juego respondía al mando con ese retraso |
| `FK_TIRONES=35` | Cada vsync o cuadro del GS que tarda más de esos ms imprime una línea `[fk-tiron]` con lo que pasó (trabajo de los hilos del juego y de VU1; en el GS texturas, búferes nuevos, descargas...). Va solo con `FK_PROF=1` (35 ms); `./jugar.sh` resume los peores al cerrar |
| `FK_GS_PRESENT_SYNC=1` | Presentación síncrona: el EE espera a que el GS termine cada cuadro (por defecto lo convierte el hilo del GS y el EE puede ir un cuadro por delante) |
| `FK_VU_AOT_CHECK=1` (o `=/carpeta`) | Ejecuta cada llamada a VU0/VU1 también con el intérprete sobre una copia y compara registros, memoria y ciclos (MAC/STATUS no, ver `FK_VU_AOT_FLAGS`); cuenta las diferencias cada 20000 llamadas. Con carpeta guarda las 3 primeras diferencias para `tools/vu_aotdiff.cpp` |
| `FK_TRACE_VU_AOT=1` | Cada vez que cambia el microcódigo cargado: cuántos bloques traducidos coinciden |
| `FK_DUMP_VU1=vsync:/carpeta` (o `desde-hasta:/carpeta`) | Vuelca el estado, la memoria de datos y el código de cada llamada a VU1 de esos vsync (para `tools/vu1_replay.cpp`) |
| `FK_TRACE_XGKICK=vsync` (o `desde-hasta`) | Resumen de cada paquete PATH1 (`XGKICK`): programa de VU1 que lo lanzó, vértices, caja en pantalla, rango de Z, PRIM y hash |
| `FK_TRACE_MSCAL=c60` | Dirección en RAM de cada `MSCAL` a ese programa de VU1 dentro de las cadenas DMA de VIF1 (para encontrar qué modelo lo dibuja) |
| `FK_WWATCH_VAL=inicio-fin` | Con `FK_WWATCH`: solo las escrituras que contienen alguna palabra de 32 bits en ese rango (p. ej. un puntero a un modelo) |
| `FK_COUNT_VSYNC=1` | `COP0 Count` avanza con los vsync emulados en lugar del reloj real: el juego cree que va a velocidad completa. **Detalle completo** (la moto con todas sus piezas siempre) a cambio de ir en cámara lenta si el PC no llega a 20 ms por cuadro |
| `FK_VSYNC_CYCLES=1` | Los vsync siguen solo a los ciclos del EE, sin esperar al reloj real (pruebas). Con `2`, tampoco se espera cuando el juego no tiene nada que hacer: con `FK_GS_SINDIBUJAR` va varias veces más rápido que en la consola |
| `FK_GS_SINDIBUJAR=2` | En el PC, ni dibuja ni presenta (para dar muchas vueltas a los menús y a las carreras). Con `3`, ni siquiera procesa lo que se manda a dibujar |
| `FK_CONTROL=/carpeta` | En el PC, mando a distancia: el juego lee órdenes de `/carpeta/orden` y contesta en `/carpeta/respuesta` (pulsar botones, avanzar vsyncs, leer y escribir memoria, ver los hilos, hacer una foto). Ver `fk_control.cpp` |
| `FK_VIGILA=n` | Vsyncs sin mandar nada a dibujar a partir de los que se da el juego por parado y se escribe `[fk-parado]` (200 por defecto; `0` lo apaga) |
| `FK_LOGS=1` | En el PC, el registro va a `logs/`, con fecha y hora, como en la Switch |
| `FK_COUNT_ESCALA=n` | En el PC, el reloj del juego corre n veces más deprisa, como si la máquina fuera n veces más lenta |
| `FK_MALLOC_MAX=0x...` | Rechaza los `malloc` del juego mayores que eso: sirve para darle un bloque de memoria más pequeño |
| `FK_XGKICK_DROP=1` | No manda los paquetes de VU1 al GS (para medir el VU aislado) |
| `FK_TRACE_CHAIN2=vsync` | Cada cadena DMA de VIF1/GIF de ese vsync, con el motivo de fin y sus `MSCAL` |
| `FK_PROF=1` (sonido) | Línea `[fk-audio]`: muestras por segundo que generó la SPU2 (48000 = velocidad completa), las que sonaron, huecos (el altavoz se quedó sin datos) y descartadas (sobraban más de 400 ms) |
| `FK_GS_AHEAD=0` | El EE vuelve a esperar al final de cada cuadro (`sceGsSyncPath`, cambio de búfer y la lectura de Z de 8×5 píxeles que hace la carrera). Por defecto no espera: el cambio de búfer y el borrado se encolan detrás del dibujo y la lectura de Z devuelve la del cuadro anterior, así EE, VU1 y GS trabajan a la vez |
| `FK_PROF=1` (rasterizado) | `[fk-raster]`: hilos de rasterizado, ms por vsync que cada uno pasa dibujando (media y el más cargado), barreras por vsync (todos los hilos tienen que terminar, p. ej. al leer una textura que se acaba de pintar) y lo que el hilo del GS esperó en ellas o por hueco en la cola de trabajos |
| `FK_GS_BAND=8` | Alto (en filas) de las franjas que reparten la pantalla entre los hilos de rasterizado: 1–64, potencia de 2; por defecto 4 (con 8 la carrera fue más lenta). No cambia la imagen, solo el reparto |
| `FK_GS_BARRIER_TRACE=1` | Cada 20000 esperas a los hilos de rasterizado, cuántas provocó cada punto del código (desplazamiento en el ejecutable, para `addr2line -f -e ps2EntryRunner`) |
| `FK_PROF=1` (esperas) | `[fk-gswait]`: ms por vsync esperando al GS según el motivo (cola llena, presentar, borrar, leer VRAM, GS→EE...). `[fk-sinc]`: veces y ms por vsync que el EE esperó al hilo de VU1, por función o registro |
| `FK_VSYNC_HZ=60` | Frecuencia de vsync del EE y del IOP. Por defecto 50 (PAL, como este disco); antes iba a 60 y la película de la intro se adelantaba al sonido |
| `FK_VSYNC_CATCHUP=3` | Cuántos cuadros como mucho se recuperan si el PC se queda atrás (3 por defecto: un tirón corto no deja el juego más lento, pero tras un tramo largo los vsync atrasados no salen todos seguidos, que aceleraba el juego y el audio). 0 = no recuperar nada |
| `FK_IOP_REALTIME=1` | Experimental, no usar: el IOP y la SPU2 avanzan con el reloj real aunque el EE vaya lento. El IOP se adelanta al EE y el hilo de música de `AUDIO.IRX` espera la respuesta del EE en un bucle que, si llega tarde, ya no termina: el juego se queda en la pantalla de la tarjeta de memoria sin leer el mando |
| `FK_AUDIO=0` | Sin salida de sonido por el altavoz (la SPU2 sigue emulándose: el juego la necesita para avanzar) |
| `FK_AUDIO_MS=60` | Colchón del sonido en ms (por defecto 60; antes 100). Es también lo que el sonido va por detrás de la imagen: menos = mejor sincronía en las películas, más = menos riesgo de cortes si el PC va a tirones |
| `FK_AUDIO_DUMP=archivo.raw` | Guarda todo lo que sale de la SPU2 (PCM 16 bits, estéreo, 48 kHz) para escucharlo o compararlo |
| `FK_TRACE_SPU2=1` | Cada segundo de audio: voces sonando por núcleo, `KON` e IRQ acumulados, `ATTR`/`MMIX` de los dos núcleos, volumen de reverberación, pico de salida y CPU gastada por la SPU2 |
| `FK_CD_DELAY=ciclos` | Retrasa ese número de ciclos del EE el callback de fin de lectura del CD (por defecto 0 = inmediato) |
| `FK_TRACE_INVOC=1` | Llamadas pendientes bloqueadas en el planificador del EE (cada 20000) |

## Hoja de ruta

1. ~~Front-end / menú~~ (hecho, con el piloto en 3D animado y texturizado en la selección).
2. ~~**Carrera completa**~~ (hecho). Falta comprobar todas las pistas y pilotos.
3. ~~**Audio por altavoz**~~ (hecho: SPU2 emulada con reverberación). La SPU2 genera las muestras al ritmo del juego emulado; si el PC no llega a 20 ms por cuadro salen menos de 48000 por segundo y la salida **estira el audio sin cambiar el tono** (WSOLA, como el SoundTouch de PCSX2) según el ritmo al que llegan las muestras, para no dejar huecos (probado sin cortes hasta el 40 % de velocidad; a esa velocidad la música suena más lenta). En WSL2 hace falta el cliente de PulseAudio (`sudo apt install libpulse0`); al arrancar, `[fk-audio]` dice si hay dispositivo.
4. **Rendimiento:** ~~traducción estática del microcódigo VU1/VU0 a C++~~ (hecha y validada contra el intérprete); ~~GS en su hilo con rasterizado en varios hilos~~; **dibujador del GS por GPU** hecho (`FK_GS_GPU=1`, en pruebas). Falta medirlo en PC reales y, si va bien, dejarlo por defecto; después, presentar el cuadro sin pasar por la CPU.
5. ~~**Switch**~~ (hecho: 50 cuadros por segundo en carrera en portátil, ver «Diciembre de 2026»). Falta comprobar el modo dock.
6. ~~**Instalador**~~ (hecho: la página de `docs/` lee el ISO en el navegador, comprueba `SLES_507.53` y arma la carpeta `freekstyle` para la microSD).

## Ejemplo: llegar a la selección de pista sin manos

```bash
tools/run_seq.sh work/game capturas "espera10 x espera30 x espera15 x espera15 Return espera15 Return espera25 Down espera4 x espera8 x espera8 x espera8 x espera8 x espera10 x espera3 Down espera2 Down espera2 Down espera2 Down espera2 Right espera2 Right espera2 x espera10 x espera10 x espera10 x espera10 shot"
```
(Los tiempos están pensados para un PC lento; en uno rápido se pueden acortar.)
