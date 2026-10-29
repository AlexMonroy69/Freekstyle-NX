# Notas del port: estado, decisiones y lo que falta

Documento para retomar el trabajo. Léelo entero antes de tocar nada: dice cómo está montado el proyecto, qué se probó (y qué se descartó) y en qué orden seguir. Fecha de este estado: 23-10-2026.

## Reglas del proyecto

- **Idioma:** comentarios, mensajes del registro y documentación en español (como el resto del código propio).
- **Nada del juego en el repositorio:** ni `SLES_507.53`, ni `FREEKDAT.PS2`, ni `MODULES/`, ni `SXDATA/`, ni el código generado del juego (`work/`).
- **Cambios del runtime = parches:** se edita en `work/PS2Recomp/` y después se rehace el parche con `tools/regen-parche.sh` (comprueba solo que los parches reproducen el árbol de trabajo). Lo que se sube al repositorio son `runtime-patches/*.patch`, no `work/`.
- **Exactitud antes que velocidad:** toda optimización del runtime se compara bit a bit con la versión anterior (hay bancos de pruebas en `tools/`: `vu1_replay`, `vu_aot_bench`, `gs_replay`, `gs_gpu_compare`, `FK_IPU_HASH`, `FK_VU_AOT_CHECK`). Si no da lo mismo, no entra.

## Cómo está montado

| Ruta | Qué es |
|---|---|
| `build.sh` | PC/Linux: clona PS2Recomp en la versión base (`eb8688b`), aplica `runtime-patches/`, recompila `SLES_507.53` a C++ y compila el juego en `work/PS2Recomp/build-game` |
| `build-switch.sh` | Switch: compila `work/PS2Recomp/build-switch` con devkitPro y genera `freekstyle.nro` (necesita haber pasado `build.sh` antes) |
| `jugar.sh` | Abre la versión de PC y guarda el registro en `ultima-partida.log` |
| `tools/regen-parche.sh` | Rehace `runtime-patches/0003-*.patch` desde `work/PS2Recomp` y lo comprueba |
| `recomp/config.toml`, `recomp/funcmap.csv` | Configuración de la recompilación (funciones de Sony por dirección, entradas indirectas, límites de 3.692 funciones) |
| `README.md` | Documentación general: estado del PC, variables `FK_*`, funciones identificadas, depuración |

Archivos propios del port dentro del runtime (todos en `work/PS2Recomp/ps2xRuntime/`):

| Archivo | Qué hace |
|---|---|
| `src/lib/fk_platform.cpp`, `include/runtime/fk_platform.h` | Capa de plataforma. En Switch: registro en la microSD, `opciones.txt`, manejador de fallos (`fallo.txt`), pilas de 8 MB, fijar hilos a núcleos, frecuencia de CPU, contexto EGL para el GS, cambio de búfer, capturas (L3+R3), sonido de raylib sobre SDL2, cerrojo de OpenGL |
| `src/lib/gs/gs_gpu_backend.cpp`, `gs_gpu_shaders.inc`, `fk_gl.*` | Dibujador del GS por OpenGL 3.3 (por defecto). En Switch también presenta en pantalla (`presentToScreen`) |
| `src/lib/gs/gs_threaded_backend.cpp` | Hilo del GS (cola de órdenes, presentación asíncrona, vigilante de cuelgues `[fk-cuelgue]`) |
| `src/lib/gs/gs_cpu_backend.cpp` | Rasterizador por CPU (referencia exacta) y conversión del cuadro presentado |
| `src/lib/gs/ps2_gs_memory.cpp` | Memoria del GS (swizzle); `ReadTextureRect`/`ReadVramRect` leen rectángulos enteros (comprobados bit a bit contra la lectura píxel a píxel) |
| `tools/vu1aot_gen.cpp`, `include/runtime/ps2_vu1_aot.h` | Traducción del microcódigo de VU0/VU1 a C++ en tiempo de compilación (`fk_vu1aot.cpp` en la carpeta de compilación) |
| `src/lib/ps2_ipu.cpp` | IPU (películas), optimizado y comprobado con `FK_IPU_HASH` |
| `src/lib/fk_audio_stream.cpp` | Salida de sonido con estiramiento sin cambiar el tono (WSOLA) |
| `switch/icon.jpg` | Icono del `.nro` |

## Compilar y probar

### PC (WSL2 Ubuntu)

```bash
./build.sh /ruta/a/la/carpeta/del/disco
./jugar.sh                      # FK_PROF=1 ./jugar.sh para tiempos
```

### Switch

```bash
./build-switch.sh /mnt/d        # /mnt/d = microSD vista desde WSL; copia el .nro a switch/freekstyle/
```

- devkitPro: `sudo dkp-pacman -S switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake` (en `/opt/devkitpro`).
- Sin devkitPro instalado (p. ej. en una máquina en la nube): la imagen oficial `devkitpro/devkita64` trae todo (Mesa 20.1.0, igual que la consola). Hay que ejecutar antes `build.sh` (o al menos recompilar el juego y compilar el objetivo `vu1aot_gen` de `build-game`) y, si el anfitrión tiene un glibc más nuevo que la imagen, enlazar `vu1aot_gen` con `-static` (sin `libGL.so`). Luego: `docker run --rm -v "$PWD:$PWD" -w "$PWD" -e SSE2NEON_DIR=... devkitpro/devkita64 bash ./build-switch.sh`.
- La primera compilación completa tarda (unos 30 min con 2 núcleos); después solo recompila lo que cambia.
- En la microSD: `switch/freekstyle/` con `freekstyle.nro`, `SLES_507.53`, `SYSTEM.CNF`, `FREEKDAT.PS2`, `MODULES/`, `SXDATA/`.
- Abrir **manteniendo R al lanzar un juego** (modo aplicación). En modo applet no hay memoria suficiente.
- Al terminar de probar: apagar la consola bien antes de sacar la microSD (si no, los archivos del registro pueden quedar dañados).

### Qué mirar después de cada prueba en la consola

- `switch/freekstyle/ultima-partida.log`: todo lo que imprime el runtime. Líneas útiles:
  - `[fk-prof] tick=… ms/vsync: total=… vu1=… gif=… gs=… espera_vu=…`: tiempos por vsync (cada 100 vsyncs). `total` 20 ms = velocidad real (PAL, 50 Hz).
  - `[fk-gpu] por cuadro: …`: coste del dibujador (primitivas, dibujos, texturas, descargas…).
  - `[fk-audio] por segundo: generadas=… sonaron=…`: si `generadas` < 48000 el juego va lento.
  - `[fk-switch] opengl ms/s: …`: quién tiene el cerrojo de OpenGL.
  - `[fk-cuelgue] vsync N sin avanzar … opengl: <paso>`: el juego se paró; dice en qué paso estaba el dibujador.
- `switch/freekstyle/fallo.txt`: si el programa se cae. Trae `pc`/`lr` como `nro+0x…` y la cadena de marcos. Para traducirlas: `aarch64-none-elf-addr2line -f -C -e work/PS2Recomp/build-switch/ps2xRuntime/ps2EntryRunner.elf 0x…` (las direcciones `nro+X` son direcciones del ELF).
- `switch/freekstyle/capturas/capturaNNNN.bmp`: capturas del cuadro tal cual lo genera el juego (L3 + R3 a la vez).
- `switch/freekstyle/perfil.bin` (perfil por muestreo, `FK_PERFIL=1`, por defecto en la Switch): `python3 tools/perfil_switch.py perfil.bin work/PS2Recomp/build-switch/ps2xRuntime/ps2EntryRunner.elf [ventanas]`. Hay que guardar el `.elf` de cada `.nro` que se manda a probar: con otro las direcciones no valen. En el registro, `[fk-perfil] ventana N: ee=… vu=… gs=… gif=…` (muestras de cada hilo) dice qué ventana es cada parte de la partida.
- `switch/freekstyle/opciones.txt` (opcional): una variable por línea, por ejemplo `FK_VSYNC=1`.

## Historia de la Switch (qué falló y cómo se arregló)

1. **miniaudio no tiene salida para la Switch:** raylib se compila sin su módulo de audio y la API de `AudioStream` que usa el juego se implementa sobre SDL2 en `fk_platform.cpp`.
2. **Caída al arrancar sin registro:** `std::thread::detach()` no existe en libnx (lanza `std::system_error`, código 88). Se quitaron todos los `detach()` en Switch (los hilos que viven siempre se crean con `new std::thread`). Además `PS2Runtime` ocupaba 640 KB de pila en `main`: ahora va en el heap. Las pilas de los hilos son de 8 MB (`-Wl,--wrap=pthread_create`; libnx da 128 KB).
3. **`fallo.txt` vacío:** el manejador leía 32 KB de pila sin mirar si la memoria existía y se caía él mismo. Ahora consulta `svcQueryMemory`, escribe con un búfer fijo y `write()`.
4. **Pantalla rosa y cierre:** la rosa es solo el cuadro vacío antes del primer cuadro del juego. El cierre venía de usar OpenGL desde dos hilos a la vez (el del GS y el principal): **Mesa nouveau no aguanta dos contextos usados en paralelo** (comparten el canal de la GPU). Primero se puso un cerrojo; luego…
5. **Bloqueo en el logo de EA:** el hilo principal cogía el cerrojo de OpenGL y esperaba al GS, que esperaba el cerrojo. Arreglado; y después:
6. **Un solo hilo de OpenGL:** el contexto de la ventana pasa al hilo del GS, que dibuja **y presenta** (`presentToScreen` + `eglSwapBuffers`). El hilo principal solo lee los mandos y lleva el ritmo. Quitó todas las esperas entre hilos.
7. **Rendimiento:** CPU a 1785 MHz (`clkrst`, se reaplica cada 2 s y se restaura al salir); lectura de texturas y del cuadro por rectángulos; paquetes GIF en el núcleo 2 (`FK_GS_FRONTEND_THREAD=1` por defecto en Switch); `-fno-semantic-interposition` en el runtime.
8. **Pantalla 16:9** por defecto (`FK_ASPECT=16:9`).
9. **Texturas desordenadas** (colores bien, texels revueltos en fondos, moto, carteles y pista): la búsqueda en la paleta del shader (`uPal[idx >> 2][idx & 3]`, índice variable sobre un `uvec4` de un bloque de uniformes) sale mal con el compilador de shaders de Mesa 20.1 nouveau. Las paletas pasaron a una textura `R32UI` (256 × 8192, una fila por paleta) que se lee con `texelFetch`. **Confirmado en la consola (23-10): las texturas se ven bien.** Regla: en los shaders, nada de índices variables sobre arrays de bloques de uniformes. Ojo: el modo `FK_GS_GPU_UPLOAD=3` (vértices leídos de un bloque de uniformes, `uV[gl_VertexID * 2]`) hace justo eso; no usarlo en la Switch.

Datos de libnx útiles: la prioridad 0x3B es la única con reparto de turnos; los hilos nacen en el núcleo de quien los crea (de ahí `fkplat::pinCurrentThread`); la aplicación tiene los núcleos 0–2; para cerrar hay que usar `__nx_applet_exit_mode = 1` + `__libnx_exit` (si no, el menú homebrew se cuelga).

## Lo que falta, en orden

### ~~Texturas desordenadas en la Switch~~ — resuelto (23-10)

Ver el punto 9 de la historia. Lo que se descartó por el camino, por si vuelve a salir algo parecido: las instrucciones MMI/SSE del EE con `sse2neon` (x86 frente a ARM con qemu: idénticas; solo `min`/`max` con NaN difieren), la lectura de texturas por rectángulos (idéntica bit a bit) y el alineamiento de subida (`GL_UNPACK_ALIGNMENT` es 1).

### 1. Rendimiento en la Switch (prioridad alta)

**Medido de nuevo con las texturas ya arregladas** (23-10, en carrera): `total` 82–235 ms por vsync, VU1 45–93, **GS 67–187** (antes 22–30, y ahora con menos primitivas: 15–35 mil por cuadro). En `[fk-gpu] por cuadro`: `prims` 33–59 ms, pero `dibujar` solo 3–5 ms; `paletas` 35–67 nuevas por cuadro. Los picos de `gif` (135–209 ms, `cola=` alta) son el EE esperando a que el GS vacíe su cola.

- **Primer paso: las paletas.** Desde que van en una textura, cada paleta nueva es una subida a una textura que la GPU está usando, y salen decenas por cuadro porque la clave incluye `ClutGeneration`: el juego vuelve a cargar las mismas paletas en cada cuadro y cada carga cuenta como nueva (además, al llegar a 8192 se vacía la caché, cada pocos segundos). **Hecho y probado en la consola (23-10):** en `GSGpuBackend::paletteId`, si la clave no está, se construye la paleta, se busca una existente con **el mismo contenido** (hash de los 1024 bytes + `memcmp`) y se reutiliza su id sin subir nada; el índice de claves se vacía solo si pasa de 65 536 entradas (las filas siguen valiendo). La imagen es idéntica por construcción (el shader solo lee el contenido). `[fk-gpu]` ahora dice `paletas=N (M reutilizadas, X ms)`. Comparar `prims`, `paletas` y `gs` con las cifras de arriba.
- **Resultado:** 0 paletas nuevas por cuadro (90–230 reutilizadas), GS 20–57 ms por vsync (antes 67–187), `total` 50–105 (antes 82–235). **Ahora el cuello de botella es la VU1** (44–93 ms por vsync; los demás hilos la esperan, `espera_vu`): emula del orden de 2 millones de pares por vsync y tendría que ir unas 3 veces más rápida.
- `fallo.txt` estaba vacío en esa prueba: solo se escribe al caerse, y el registro termina sin caída; era un resto de una versión antigua.

Medidas anteriores (23-10, antes de arreglar las texturas; CPU a 1785 MHz): `total` 56–100 ms por vsync (≈ 10–18 cuadros/s, hace falta 20 ms). Por hilos:

- **VU1: 50–90 ms por vsync. Es el cuello de botella.** El AOT simula la VU1 ciclo a ciclo (por cada par de instrucciones: comprobar disponibilidad de registros, avanzar el reloj, anotar escrituras para las banderas). En el PC sobra potencia; en el Cortex-A57 no. Ideas, de más a menos impacto:
  - ~~generar en el AOT una versión de cada bloque **sin contabilidad de ciclos**~~: **medido (23-10) con `tools/vu_aot_bench.cpp`: quitar TODO el modelo de tiempos (bloqueos y marcas de disponibilidad) solo acelera un 0–12 %** en el PC. El coste está en el cálculo en sí (FMAC con normalización, accesos al estado) y en las ayudas del intérprete (banderas, CLIP, normalización exacta); no merece la pena por ahí. Siguiente paso: perfilar con llamadas reales (`FK_DUMP_VU1` de una carrera + `vu1_replay`), no con datos aleatorios;
  - LTO solo del runtime + AOT (no del código del juego, que es enorme);
  - perfilar en la consola qué bloques consumen más (contadores por bloque en `[fk-prof]`).
- **GS: 22–30 ms por vsync** (40–75 mil primitivas por cuadro; unos 10 ms solo en sacar el cuadro de la GPU, convertirlo y volver a subirlo). Siguiente paso: **presentar directamente desde el búfer de la GPU** sin pasar por la CPU (hay que replicar en GPU la selección del búfer de `PresentFromLocalMemory`; hacerlo solo para el caso de un circuito y caer al camino actual en el resto).
- **EE:** no medido por separado en Switch (falta el tiempo de CPU por hilo).

**24-10: el código del juego traducido (EE).** Medido en la consola con `[fk-hilos]`: en las películas el EE gasta 40–81 ms por vsync (el IPU solo 4–18 y el IOP unos 2: el resto es código del juego) y en carrera 35–50. Mirando el ARM que sale de las macros de `ps2_runtime_macros.h`:
- cada escritura de un registro del EE leía los 128 bits, cambiaba la mitad baja con instrucciones vectoriales y volvía a escribir los 128: ahora `SET_GPR_*` y `GPR_*` leen y escriben la mitad baja como un entero de 64 bits (un `ldr`/`str`). Mismo resultado por construcción (la mitad alta no se toca, como antes con `_mm_move_sd`); la única diferencia es que una carga a `$zero` ahora sí hace la lectura (antes ni se evaluaba), como la consola;
- cada acceso a memoria hacía todas las comparaciones de `Ps2IsSpecialAddress` (unas 9 instrucciones) y el scratchpad iba por `PS2Runtime::Load*`/`Store*` (una llamada, excepciones y, en `Store32`, el cerrojo de los fines de DMA). Ahora una tabla de 4096 entradas (`g_ps2AddrClass`, una por MB, en `ps2_memory.cpp`) dice si el MB es RAM normal (3 instrucciones: `lsr`, `ldrb`, `cbnz`), especial, mezcla o scratchpad; lo que no es RAM va a funciones fuera de línea (`Ps2ReadOther`/`Ps2WriteOther`), y el scratchpad alineado se lee y escribe directo. Las escrituras de 32 bits al scratchpad siguen pasando por `Store32` mientras haya fines de DMA sin entregar (`g_ps2DmacCausePending`), porque es ahí donde se entregan. **Comprobado con las 2^32 direcciones y los 5 tamaños** (`tools/pruebas/ee_clases.cpp`): cada acceso va al mismo sitio que antes. Los accesos que cruzan el final de los 32 MB y el punto de observación (`FK_WWATCH`, ahora solo en PC) también van fuera de línea.
- Resultado en tamaño de código ARM de funciones de muestra: entre 37 % y 63 % menos (p. ej. 13,6 → 5,0 KB y 186 → 101 KB). Falta medirlo en la consola: `[fk-hilos] ee=` en películas y carrera.
- Probado y descartado: `__restrict` en `rdram`/`ctx` de las funciones traducidas no cambia nada con GCC.
- **Medido en la consola (24-10, nro de las 02:02):** el EE bajó: en películas `total` 68 → 49 ms por vsync con la misma carga del IPU (EE 59 → 41) y en carrera el hilo del EE 42–49 → 25–33. Pero en carrera manda el hilo de VU1 (40–60 ms) y no se nota.
- **Primer `perfil.bin` (carrera, 60 s):** las direcciones salieron absolutas (`&__start__` es un símbolo absoluto, 0); `tools/perfil_switch.py` recupera la base buscando la que pone las vueltas de los marcos detrás de un `bl`/`blr` (449 de 449). Ya se calcula bien con `svcQueryMemory` (también en `fallo.txt`). Hilo de VU1: bloques del AOT ~35 % (1c48 9,6 %, 1a70 7,2 %, 1de0 3,5 %, 0580 3,5 %, 1ab8 3,2 %); **XGKICK → `GifArbiter::submit` reservaba, copiaba, ordenaba y liberaba cada paquete (~15 %)**; cerrojo del frontal GIF por paquete, que también toma el hilo GIF (~5 %; el hilo GIF, 12 % esperándolo); `unpackMasked` V2/V3-32 6 %; bucle de `run` 7 % (con los cronómetros de `FK_PERFIL_VU`). Hilo del GS: 17 % esperando trabajo, **10,7 % esperando a la GPU para descargar el cuadro** y ~11 % presentándolo por CPU (`PresentFromLocalMemory`), 9,3 % en un `memcmp` del `Setup` por primitiva. Hilo del EE en carrera: 48 % esperando; 9 % haciendo crecer el vector de cada cadena DMA.
- **Arreglado (exacto) tras ese perfil:** `GifArbiter` reutiliza los búferes de los paquetes y, con la cola vacía, procesa el paquete sin copiarlo (`submitAndDrain`; mismo orden que antes en 200 000 secuencias aleatorias con reentradas); el frontal GIF junta los paquetes en bloques de 16 KB con su propio cerrojo (`m_feStage`; `feSync` y el final de cada tanda del hilo de VU1 los pasan); `unpackMasked` con la selección de campos calculada antes por posición del ciclo (igual en 260 000 casos de los 13 formatos); el GS solo compara el `Setup` cuando `prepare` lo ha rellenado; la cadena DMA reserva de entrada lo que ocupó la mayor; `FK_PROF` mide con `cntpct_el0` y `fkProfEnabled` sin `static` con guarda (cada guarda es un `ldar`). `FK_PERFIL_VU` ya no va por defecto.
- **Siguiente, según el perfil:** presentar el cuadro desde la GPU sin descargarlo (≈ 20 % del hilo del GS) y los bloques calientes del AOT.
- **Medido (24-10, nro de las 02:33):** carrera `total` 27–48 ms por vsync (antes 38–66), hilo de VU1 15–46 (antes 40–60). Película larga: EE 52–57 ms por vsync, todo ocupado; el sonido se genera a 16 000 muestras/s (hacen falta 48 000: el IOP y la SPU2 avanzan con los ciclos del EE), por eso va lento y desfasado. En carrera, 20 000–40 000.
- **Perfil de la película (EE):** IPU ~30 % (IDCT 8,6 %, conversión de color 6,1 %, VLC ~5 %, el resto en lectura de bits y registros); el punto de control del planificador ~11 % (lo más caro: tres cargas atómicas con adquisición, `ldar`, en cada vuelta de cada bucle del juego; luego los cuatro temporizadores con divisiones de 64 bits y el reloj del IOP); el bucle de compensación de movimiento del juego (`sub_00102D68`, `paddh`/`pminh`/`pmaxh`/`ppacb`, 24 vueltas por bloque) 9,5 %; lecturas del disco 5 %.
- **Arreglado (exacto):** `checkpointDue` con cargas relajadas (la barrera solo si hay algo que hacer); temporizadores del EE perezosos (`m_eeTimerLag`/`m_eeTimerRoom`: se juntan ciclos mientras ninguno pueda cambiar más que su cuenta, y se ponen al día antes de leer o escribir sus registros; adelantar N ciclos de una vez da lo mismo porque el resto se arrastra); IDCT con los acumuladores en registros NEON (mismas operaciones y orden, `-ffp-contract=off`; igual en 2 millones de bloques); conversión de color RGB32 con NEON (igual en 300 000 macrobloques con umbrales); `fkTraceIpu` y el cronómetro del IPU sin `static` con guarda.
- **Motos y ruedas que desaparecen:** en la grabación del vsync 4102 (gs0002/vu10002) los corredores lejanos salen sin moto tanto en el cuadro anterior que dibujó la consola como en la reproducción de las órdenes de este vsync: **la moto no llega al GS**. No es el dibujador ni el driver. El microcódigo traducido (exacto y rápido) y el intérprete dan lo mismo en las 1065 llamadas de ese vsync, así que o es un fallo que comparten o se pierde antes (EE/DMA). Hipótesis: las cadenas DMA de VIF1 se copian al lanzarlas; si el juego termina de escribir datos después (o usa el control de parada del DMAC, `D_CTRL.STS/STD`, que no está emulado), la copia lleva datos a medio escribir. El registro dice ahora `[fk-dmac] D_CTRL=…` cuando el juego lo cambia.
- Lo que más ganaron otros ports con recompilación estática (Metal Gear Rising y Mass Effect para Switch, con ReXGlue) fue tener los registros del juego en variables locales de C++ en vez de en `ctx` (−10 % del hilo principal) y no guardar `ctx->pc`/`lr` antes de cada instrucción. Aquí sería un cambio del generador de PS2Recomp; antes, ver en `perfil.bin` cuánto pesa.
- **Perfil de carrera (nro de las 03:29, ventanas 12–25):** el EE pasa el 34 % del tiempo esperando: **manda el hilo de VU1**. En ese hilo: bloques del AOT ~45 % (1c48 14,8 %, 1a70 6,8 %, 1de0 5 %, 0580 4,1 %), cola de banderas y de Q (`commitReadyPipelinesSlow`, `allocFlagEntry`, `queueQ`) ~8 %, `UNPACK` ~11 %, el cerrojo del frontal GIF 5,4 %, `run` 4,9 % y la copia del cuadro presentado (1,3 MB por cuadro que nadie lee en la Switch) 1,3 %. Hilo del GS: casi la mitad es presentar (15,8 % esperando a la GPU para descargar el cuadro, ~10 % en llamadas al núcleo de nvmap por cada mapeo, ~15 % convirtiendo el cuadro por CPU). EE: IOP ~13 %, VU0 ~10 % (parte por el intérprete).
- **Arreglado (exacto) tras ese perfil (24-10, nro de las 04:55):**
  - **Ruta rápida en los bloques del AOT** (`emitFastPath` en `tools/vu1aot_gen.cpp`): al entrar en un bloque se comprueba una vez que cabe en el presupuesto, que ningún registro que lee de fuera está pendiente (marcas de los tres primeros ciclos una a una y el resto con `m_lastWriteReady`, que las acota todas) y que la tubería de Q no hace esperar. Si se cumple, los ciclos de cada par son constantes calculadas al traducir, los registros VF/VI/ACC van en variables locales (registros NEON) y al salir se guardan junto con las marcas finales; si no, va por la ruta de siempre. 302 de 334 bloques la tienen. Las operaciones (FMAC, MAX/MINI, FTOI, CLIP, DIV...) se pasaron a versiones por valores que también usa la ruta normal, y la cola de banderas, `CLIP`, `FC*`/`FM*` y `DIV`/`SQRT`/`RSQRT` van en línea (antes cada una era una llamada que obligaba a guardar los registros en la pila). Banco ARM (qemu, instrucciones por ciclo de VU): 68,3 → 56,7; bloques calientes: 1c48 773 → 567 instrucciones por llamada, 1a70 657 → 451, 0580 1159 → 814. **Comprobado:** `vu_aot_bench` idéntico caso a caso (80 000 casos en x86 y 24 000 en ARM contra el banco anterior, modos exacto y rápido, con y sin marcas pendientes) y las 1065 llamadas reales de VU1 de la grabación de carrera (`vu1_replay`) con el mismo estado, paquetes GIF, banderas y ciclos. `FK_VU_AOT_RUTA=0` la desactiva en la consola; `FK_VU_AOT_SIN_RUTA=1` al traducir genera los bloques sin ella.
  - `unpackMasked` con vectores de 16 bytes (igual en 260 000 casos, x86 y ARM).
  - En la Switch, `GSThreadedBackend::Present` ya no devuelve los píxeles del cuadro (los pinta el hilo del GS).
  - Pendientes de la ronda anterior que van en este nro: el frontal GIF con anillos sin cerrojo entre el hilo de VU1 y el del GIF, el hilo GIF en el núcleo 3 si el sistema lo deja (`FK_NUCLEOS`), lecturas del disco con el archivo abierto en caché, la entrega de fines de DMA solo si hay alguno, el scratchpad en línea en los accesos del EE y la IDCT con atajo para bloques solo-DC.
  - `vu1aot_gen` se enlaza estático en Linux: la compilación para Switch lo ejecuta dentro del contenedor de devkitPro, con otra glibc.
- **Siguiente:** presentar desde la GPU (casi la mitad del hilo del GS), el IOP (13 % del EE) y la VU0 que aún va por el intérprete en el EE.
- **Medido en la consola (nro de las 04:55): sin mejora.** Con la misma carga (≈ 1100 llamadas de VU1 por vsync) el hilo de VU1 tarda lo mismo que antes (≈ 30 ms) y el total sigue ≈ hilo de VU1 + 2–4 ms. El perfil muestra que la ruta rápida sí se ejecuta (casi todas las muestras del bloque 1c48 caen en ella), pero el bloque no tarda menos. **Lo que falló en la forma de medir:** el banco con casos aleatorios (`vu_aot_bench`) y la cuenta de instrucciones con qemu exageran: reproduciendo la grabación de carrera real en el PC, la ruta rápida solo ahorra un 3,5 % de la VU1 (un 16 % en la otra grabación), y `llvm-mca` con el modelo del A57 tampoco ve lo que pasa en la consola. Se vio además en el código ARM que GCC llevaba los vectores cargados de la memoria de datos por registros enteros (`ldp x` + `fmov d, x` + `mov v.d[1], x`), que en el A57 cuesta varios ciclos por paso: ahora `ldv`/`stv` cargan y escriben directamente (`ldr`/`str q`), `SQ` con los cuatro carriles es una sola escritura de 16 bytes y `LQ` con los cuatro carriles en la ruta normal también.
- **Banco de pruebas en la consola (`FK_BANCO_VU=1`, `src/lib/fk_banco.cpp`):** al arrancar reproduce las grabaciones de VU1 de `grabaciones/` (las de L3 + R3 + ZR) con y sin la ruta rápida, en el núcleo y con la prioridad del hilo de VU1, y dice en el registro el tiempo de la mejor de 5 pasadas, si el resultado es idéntico y el tiempo por llamada de los bloques que más gastan. A partir de ahora cada cambio en la VU se mide así en el Cortex-A57, no solo en el PC.
- **Reparto de núcleos:** el sistema solo deja los núcleos 0–2 (`núcleos permitidos 0x7`), así que el hilo GIF compartía el 2 con el GS, y los dos juntos llenan ese núcleo en carrera (GS + GIF ≈ total). Ahora el GIF va por defecto al núcleo del EE, que en carrera tiene la mitad libre.
- **Peticiones que no aplican (24-10):** caché de texturas (ya existe: `GpuTex` con la última decodificación y generaciones por página; el registro dice ≈ 0,2 texturas decodificadas por cuadro), agrupar dibujos (ya va: ≈ 27 000 primitivas en ≈ 160 dibujos por cuadro, con el búfer de vértices persistente) y `-O3` (se compila con `-O2 -mtune=cortex-a57`; `-O3` solo agranda el código).

- **28-10, línea base con la compilación propia** (`.elf` guardado; el del `.nro` del 24-10 se perdió y su `perfil.bin` no se puede leer): carrera 33–44 ms por vsync, hilo de VU1 30–42 ms de CPU, el EE espera 15–24 ms a la VU1; sonido 21–27 mil muestras/s. Perfil de carrera (ventanas 3–6), hilo de VU1: bucle `1c48→1ca0→1da0/1de0` ≈ 28 %, bucle `1a70→1ab0→1ab8` ≈ 10 %, `0580` 5 %, VIF (`processVIF1Data` + `unpack*`) ≈ 13 %, `commitReadyPipelinesSlow` 5 %. Las grabaciones del banco no representan bien la carrera (en ellas `1c48` casi no pesa).
- **28-10: regiones de VU1** (`emitRegion` en `tools/vu1aot_gen.cpp`): los bucles de bloques con ruta rápida (componentes fuertemente conexas del grafo de bloques, hasta 32 bloques; 40 regiones con 144 bloques) se encadenan en una función: los registros de la VU van en variables locales toda la región (se cargan al entrar y se guardan al salir), cada bloque sigue comprobando su condición de entrada y escribiendo sus marcas y su `S.pc`, y si la condición falla se guardan los registros y se llama al bloque normal. Solo se instala una región si todos sus bloques son los de la tabla (mismo código y misma variante). `FK_VU_REGIONES=0` la apaga; `FK_VU_AOT_SIN_REGIONES=1` no la genera. Comprobado: `vu_aot_bench` (150 000 casos aleatorios, tres semillas, todo el estado que el AOT toca) idéntico con y sin regiones; las dos grabaciones, mismo estado en las tres variantes. En el PC (x86, contenedor con ruido): de −7 % a +20 % frente a la ruta rápida, no concluyente; el banco de la consola mide las tres variantes (regiones, ruta rápida, normal). **Pendiente de medir en la consola.**

- **29-10, medido en la consola con las regiones:** banco −3,0 % y −3,8 % frente a la ruta rápida (mismo estado en las tres variantes); en carrera `total` 26–44 ms por vsync (mediana ≈ 33; antes 33–44), hilo de VU1 20–40 ms; sonido 25–33 mil muestras/s (antes 21–27). Perfil por líneas de la región caliente (`reg_..._1b90`, 27 % del hilo de VU1, con `tools/perfil_lineas.py`): **el 16 % era guardar y recuperar de la pila los registros alrededor de la llamada a `commitReadyPipelinesSlow`** cada vez que vencía una división (Q), y otro poco alrededor de `catchUpXgkickForStore` en las escrituras con un XGKICK en curso; ~5 % la normalización de operandos (`nrmv`).
- **Arreglado (exacto):** `commitInline` resuelve en línea el caso de Q que vence sin la EFU (las mismas dos vueltas de `commitReadyPipelinesSlow`), y `storeW`/`storeV` miran en línea si la escritura cae en lo que falta por copiar del XGKICK antes de llamar. `vu_aot_bench` (150 000 casos, tres semillas) y las dos grabaciones del banco dan exactamente lo mismo que antes. Pendiente de medir en la consola.
- **Sonido:** no tiene un fallo propio: va a la velocidad del juego (la SPU2 y el IOP avanzan con los ciclos del EE). Ponerlo en tiempo real exigiría el IOP en su propio hilo con su reloj (riesgo de cuelgues: el `AUDIO.IRX` espera en bucle a cosas del EE). Decidido seguir con el rendimiento, que lo arregla de verdad.

- **29-10 (segunda prueba, nro con Q en línea):** carrera 30–38 ms por vsync casi siempre (picos de 45–64). Perfil de la carrera (ventanas 11–16): **el hilo de VU1 pasaba un 17 % esperando a que el hilo del GS presentara el cuadro anterior** (`GSThreadedBackend::Present` desde `swapDBuffDcApply`), y el hilo del GS va lleno: un ~30 % en sacar el cuadro de la GPU, convertirlo en la CPU (`PresentFromLocalMemory`, `readRectT`, `memmove`, `countNonBlackPixels`) y volver a subirlo, más un 18 % esperando a la GPU.
- **Hecho: pantalla directamente desde la GPU (Switch)** (`presentFromGpu` en `gs_gpu_backend.cpp`): si la configuración de pantalla es un rectángulo de un búfer de 32/24 bits (un circuito, o los dos leyendo el mismo rectángulo del mismo búfer; con la fuente preferida como hace la CPU), todas sus páginas son de un mismo búfer de color de la GPU que empieza en esa página con ese ancho, no hay campos separados y, si es el búfer 0, tiene algo dibujado, se pinta ese rectángulo de la textura del búfer en la pantalla, sin descargarlo ni convertirlo. Si no, el camino de la CPU de siempre (tras un cuadro de la GPU, con la descarga síncrona). `FK_SWITCH_PANTALLA_GPU=0` lo apaga; `=comprobar` compara uno de cada 30 cuadros con la conversión de la CPU (`[fk-pantalla]` en el registro). `[fk-gpu] por cuadro: pantalla_gpu=` dice qué parte de los cuadros salió de la GPU. Diferencia conocida: con el búfer 0 todo dibujado en negro, la CPU buscaba otro búfer; la GPU lo enseña negro. Además el cuadro sale un vsync antes (la CPU enseñaba la descarga del cuadro anterior).
- **Montaña que desaparece a veces** (captura 0047 del 29-10): probablemente lo mismo que las motos (el juego baja el detalle cuando va lento). Pendiente de comprobar con `FK_COUNT_VSYNC=1`.

- **Preparado para el siguiente `.nro` (no va en el del 29-10 por la tarde):** `GS::processGIFPacket` añade los paquetes al bloque con `insert` en vez de `resize` + `memcpy` (el `resize` ponía a cero lo que luego se pisaba: 1,2 % del hilo de VU1 en carrera). Mismo contenido por construcción. Otros costes pequeños vistos en ese hilo alrededor de los paquetes GIF del XGKICK: el cerrojo de `m_feStageMutex` (1,5 %) y la espera con el anillo del hilo GIF lleno (2,6 %).

### 2. Sonido

Lento y entrecortado porque sale al ritmo del juego emulado (SPU2 a la velocidad del EE): con el juego al 30–35 % se generan ~10–17 mil muestras por segundo de 48 000. Mejorará con el rendimiento; no hay un fallo propio del sonido (confirmado el 23-10: en los menús, a `total=20.0`, salen 48 000 muestras/s sin huecos; en carrera, 4–20 mil). En PC: a veces se desincroniza en la intro (pendiente).

### 3. Ruedas de la moto que desaparecen

Pasa en PC y en Switch. Sin investigar todavía. En la Switch, además, la **pantalla de carga** (640×448, la de los controles) sale con franjas de 32 líneas desplazadas, como una imagen de la VRAM leída con otro ancho de búfer (no viene de la reutilización de paletas: ya salía en la captura 0021, anterior). Pruebas pedidas en la consola: `FK_GS_GPU=0` (¿se arreglan la pantalla de carga y la rueda con el rasterizador por CPU?) y, si la rueda sigue sin salir, `FK_VU_AOT=0`. Empezar por grabar un vsync con `FK_GS_RECORD` cuando pase y compararlo CPU contra GPU con `tools/gs_gpu_compare.cpp`; si también falla con `FK_GS_GPU=0`, mirar la VU1 (`FK_DUMP_VU1` + `tools/vu1_replay.cpp`).

### 4. Otros pendientes

- Joy-Con: comprobar el mapeo de botones y el stick analógico en la consola.
- Opción de vsync en pantalla: `FK_VSYNC=1` existe pero frena el GS; cuando el juego llegue a 50 cuadros/s habrá que decidir el valor por defecto.
- PC: tirones que quedan al empezar la carrera (VU1, ~24 ms) y desfase de audio en la intro.
- Instalador: herramienta (estilo la del port de NFS Most Wanted para Switch, que es web) que lea el ISO del usuario, verifique el hash de `SLES_507.53`, recompile y prepare la carpeta para la microSD.

## Referencias

- PS2Recomp: https://github.com/ran-j/PS2Recomp (versión base `eb8688b2fd191129f103a39543002c005b33409c`).
- Port de NFS Most Wanted para Switch (nfsmw-nx), útil como referencia: relojes de serie (3 núcleos a 1020 MHz; GPU 768 MHz en el dock, 307–460 MHz en portátil), LTO + PGO + orden de funciones para rendimiento, hilos no fijados a un solo núcleo, Vulkan sobre NVK (aquí se usa OpenGL sobre nouveau).
