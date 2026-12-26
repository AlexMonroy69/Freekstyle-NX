<p align="center"><img src="documentacion/cartel.jpg" alt="Freekstyle NX"></p>

<p align="center"><a href="README.md">English</a> | <b>Español</b> | <a href="README.pt-BR.md">Português</a> | <a href="README.fr.md">Français</a> | <a href="README.de.md">Deutsch</a> | <a href="README.it.md">Italiano</a></p>

# Freekstyle NX

Port nativo para Nintendo Switch de **Freekstyle**, el juego de motocross de PlayStation 2 de 2002. No es un emulador: el programa del juego se traduce antes a C++ con [PS2Recomp](https://github.com/ran-j/PS2Recomp), se compila para el procesador ARM de la Switch y corre sobre un runtime rehecho que dibuja con la GPU de la consola.

Tú pones tu copia del juego. En este repositorio no hay nada del disco.

| ![La salida, con la luz en verde](docs/img/salida.webp) | ![La pantalla de inicio](docs/img/titulo.webp) | ![Elegir piloto](docs/img/piloto.webp) |
|---|---|---|
| La salida, con la luz en verde | La pantalla de inicio | Elegir piloto |
| ![La primera bajada](docs/img/bajada.webp) | ![Un Big Air](docs/img/salto.webp) | ![El despegue](docs/img/vuelo.webp) |
| La primera bajada | Un Big Air | El despegue |

## Estado

**Última versión: 1.1.1, 25 de diciembre de 2026.** Corrige varios congelamientos que dejaban la imagen quieta, a veces con la música sonando: al salir de una carrera, mientras cargaba su siguiente parte, en la cinemática del circuito y al terminar la carrera de demostración que sale si no se toca el menú principal. También quita una línea blanca que parpadeaba en el borde de abajo de la pantalla. Cada partida guarda ahora su propio registro, con fecha y hora, en la carpeta `logs`. Antes de publicarla se probó en una consola. Su código está en este repositorio.

| Versión | Fecha | Qué trae |
|---|---|---|
| **1.1.1** (la última) | 25 de diciembre de 2026 | • Corrige los congelamientos al salir de una carrera, al cargar su siguiente parte, en la cinemática del circuito y al dejar quieto el menú principal<br>• Quita la línea blanca que parpadeaba en el borde de abajo<br>• Un registro por partida, en `logs` |
| 1.1.0 | 24 de diciembre de 2026 | • Los Joy-Con vibran. Viene apagado y se enciende en las opciones del propio juego<br>• Consola nueva en la pantalla de carga |
| 1.0.0 | 23 de diciembre de 2026 | • Primera versión |

| Probado en la consola, en portátil | Sin probar todavía | Fallos conocidos |
|---|---|---|
| • Menús, carreras y videos<br>• 50 cuadros por segundo en carrera, a 1024×768<br>• Música, efectos y sonido de los videos<br>• Botones de la Switch en los menús y en la pantalla de carga | • El dock, en una tele<br>• Todas las pistas y todos los pilotos | • El suelo se puede ver raro un momento en algunos tramos<br>• Dos jugadores: el port lee un solo mando |

## Cómo jugarlo

1. **Crea tu ZIP.** Abre **[alexmonroy69.github.io/Freekstyle-NX](https://alexmonroy69.github.io/Freekstyle-NX/?lang=es)** y elige el ISO de tu disco. La página lo comprueba, le junta el port y te da un ZIP. Todo pasa en tu navegador; el ISO no se sube a ningún sitio.
2. **Descomprime el ZIP en la carpeta switch.** Es la carpeta `switch` de la microSD. Tiene que quedar `switch/freekstyle/freekstyle.nro`.
3. **Mantén R y abre cualquier juego.** Así se abre el menú homebrew con toda la memoria. Desde el álbum no arranca, porque ahí no alcanza.
4. **Abre Freekstyle.** Al arrancar eliges el idioma. Tus partidas se guardan en esa misma carpeta, dentro de `mc0`.

### Ponlo en el menú de la consola

Con [Sphaira](https://github.com/NaGaa95/sphaira), un menú homebrew gratuito, Freekstyle sale con su icono junto a tus demás juegos. Se abre directo, sin mantener **R**. El icono lleva el logo original del juego, que la página saca de tu ISO; si prefieres otra imagen, cámbiala al crear el ZIP.

1. Descarga [`sphaira.zip`](https://github.com/NaGaa95/sphaira/releases/latest) y copia `sphaira.nro` en la carpeta `switch` de la microSD.
2. Abre el menú homebrew manteniendo **R**, como siempre, y entra en Sphaira.
3. En la lista, ponte sobre Freekstyle, pulsa **X** y elige **Instalar Forwarder**.
4. Si dice que la instalación está deshabilitada, elige **Habilitar**.
5. Ahí puedes cambiar el icono por una imagen tuya. Cuando esté, elige **Crear forwarder**.

> [!WARNING]
> Sphaira avisa de que instalar apps puede terminar en un bloqueo de Nintendo (ban). Este paso es opcional: el juego funciona igual desde el menú homebrew.

No muevas la carpeta después: el icono busca el juego en `switch/freekstyle`. Para actualizar, reemplaza `freekstyle.nro` ahí mismo. En Switch 2, Sphaira no deja instalarlo.

## Qué te hace falta

- **Una Switch que abra homebrew.** Con custom firmware. Está probado con Atmosphère.
- **Tu copia europea del juego.** En un archivo ISO. Es la SLES-50753; la de Estados Unidos no sirve.
- **1,4 GB libres.** En la microSD, y otro tanto en el equipo donde guardes el ZIP.

### Por qué solo esa versión

La traducción va atada, dirección por dirección, a un ejecutable concreto. Las demás ediciones, incluida la de Estados Unidos, tienen el código colocado de otra forma y no sirven.

| Ejecutable | `SLES_507.53` |
|---|---|
| Tamaño | 1.354.088 bytes |
| SHA-256 | `4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd` |

El juego está en español, inglés, alemán, francés e italiano, los cinco idiomas del disco europeo. Lo eliges al arrancar.

## Qué cambia frente a la PS2

| | PS2 | Freekstyle NX |
|---|---|---|
| Resolución | 512×256 | Hasta 1024×768 en portátil y 1536×1024 en el dock |
| Velocidad en carrera | Hasta 50 cuadros por segundo | 50 cuadros por segundo, medidos en portátil |
| Imagen | 4:3 | Llena la pantalla de 16:9, o se queda en 4:3 si lo prefieres |
| Botones en pantalla | PlayStation | Switch |
| Partidas | Memory Card | La carpeta `mc0` de la microSD |
| Capturas | No | Sí, pulsando las dos palancas |
| Jugadores | 1 o 2 | 1 por ahora |
| Vibración | Sí | Sí, apagada hasta que la enciendas en las opciones del juego |

## Controles

| Switch | Qué hace |
|---|---|
| Palanca izquierda o cruceta | Girar, y moverte por los menús |
| B | Acelerar, y aceptar en los menús |
| Y | Turbo en el suelo; en el aire, retocar el truco |
| L, R, ZL, ZR | Trucos en el aire, con una dirección |
| X | Volver atrás en los menús |
| + | Pausa |
| Pulsar las dos palancas | Guardar una captura en `switch/freekstyle/capturas` |

## Opciones

Van en `switch/freekstyle/opciones.txt`, una por línea. Para jugar no te hace falta ninguna.

| Opción | Qué hace |
|---|---|
| `FK_ASPECT=4:3` | La proporción original de la tele |
| `FK_ESCALA=2x2` | Resolución fija en portátil: `2x3`, `2x2`, `1x3`, `1x2` o `0`, la original. Sin esta línea, el port la elige según lo cargada que vaya la gráfica |
| `FK_ESCALA_TV=2x3` | Lo mismo en el dock, hasta `3x4` |
| `FK_BOTONES=0` | Botones de PlayStation en pantalla |
| `FK_CPU_MHZ=0` | Deja el procesador a la velocidad del sistema. El port lo sube a 1785 MHz mientras el juego está abierto y al cerrarlo lo devuelve |
| `FK_GPU_MHZ=0` | Lo mismo con la gráfica, que el port mantiene en 460 MHz o más |

La lista completa, con las opciones de depuración, está en [`documentacion/TECNICO.md`](documentacion/TECNICO.md).

## Qué hay en la carpeta

| Archivo | Qué es |
|---|---|
| `freekstyle.nro` | El port |
| `SLES_507.53` | El ejecutable del juego, de tu disco |
| `FREEKDAT.PS2`, `SXDATA/` | Pistas, pilotos, música y videos, de tu disco |
| `MODULES/` | Los módulos de sonido y de mandos de la PS2, de tu disco |
| `opciones.txt` | Las opciones |
| `mc0/` | Tus partidas |
| `capturas/` | Tus capturas |
| `logs/` | El registro de cada partida, con su fecha y hora en el nombre. Adjunta el de esa partida si avisas de un fallo |

## Cómo está hecho

No es un emulador. El programa del juego se traduce antes a C++, una sola vez, y se compila para el procesador de la Switch. Lo que en la PS2 hacían chips aparte, ahora lo hace el port.

| Parte de la PS2 | Qué hace el port con ella |
|---|---|
| Procesador principal | Las 3.692 funciones del juego pasan a ser alrededor de 1,47 millones de líneas de C++ con [PS2Recomp](https://github.com/ran-j/PS2Recomp). Salen del ejecutable de tu disco y nunca se publican |
| Unidades vectoriales | Los programas pequeños que colocan cada vértice de la pista y animan a los pilotos también se traducen a C++ |
| Chip gráfico | El port recibe las mismas órdenes de dibujo y las hace con la gráfica de la Switch, a más resolución |
| Chip de sonido | Está emulado entero, con sus 48 voces y su reverberación, y hace funcionar los módulos de sonido de tu disco |
| Decodificador de video | Está escrito de nuevo para la Switch. Mientras se ve un video, el juego va con el reloj real, y así el sonido no se corta |
| Bibliotecas de Sony | 181 funciones del kit de desarrollo de la PS2 que el juego lleva dentro se reemplazan por código escrito para el port |

Cada parte tiene su núcleo: el código del juego y el procesador de entrada y salida van en el primero, la unidad vectorial 1 en el segundo y los gráficos en el tercero. La Switch deja a los juegos tres de sus cuatro núcleos.

### Cómo llegó a 50 cuadros por segundo

En octubre, una carrera iba en la Switch a 12–18 cuadros por segundo. En diciembre llegó a 50, y con más resolución. Cada mejora de velocidad se compara con la versión lenta y exacta antes de entrar.

- Los bucles de la unidad vectorial se traducen en bloques enteros, con sus tiempos ya resueltos.
- Cada vértice se convierte una sola vez y llega a la GPU en bloques ya preparados.
- Cada tipo de dibujo tiene un shader a medida, en lugar de uno que lo pregunta todo en cada punto.
- La resolución sube o baja sola, según lo que tarda la GPU con cada cuadro.
- Leer la profundidad de la imagen ya no detiene a la GPU.

Al agrandar la imagen, un color puede diferir en uno o dos niveles de 255 de la versión exacta. A la resolución original se usan los programas exactos.

## Algo se ve mal o se cierra

Abre un [aviso en GitHub](https://github.com/AlexMonroy69/Freekstyle-NX/issues) y adjunta el registro de esa partida. Los registros están en `switch/freekstyle/logs`, y cada uno se llama como la fecha y la hora a la que abriste el juego. Si hay otro archivo con el mismo nombre que acaba en `-fallo.txt`, adjúntalo también. Cuenta en qué pista ibas y si estabas en portátil o en el dock.

## Compilarlo tú

Hace falta Linux (o WSL2) con `git`, `cmake` 3.21 o posterior, `ninja`, `g++` 13 o posterior y los paquetes de desarrollo de X11 y OpenGL.

```bash
git clone https://github.com/AlexMonroy69/Freekstyle-NX.git
cd Freekstyle-NX

# Versión de PC. La carpeta es la que tiene los archivos de tu disco:
# SLES_507.53, FREEKDAT.PS2, MODULES y SXDATA
./build.sh /ruta/al/disco
./jugar.sh

# Versión de Switch, después de build.sh. Necesita devkitPro con
# switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake
./build-switch.sh /ruta/a/la/microsd
```

`build.sh` baja PS2Recomp en una versión fija, aplica los parches de `runtime-patches/`, traduce tu ejecutable y compila el resultado. La primera compilación completa tarda alrededor de media hora con dos núcleos.

| Ruta | Qué hay |
|---|---|
| `recomp/` | Configuración del traductor: mapa de funciones, saltos indirectos y funciones de la biblioteca de Sony |
| `runtime-patches/` | Todos los cambios hechos al runtime de PS2Recomp |
| `tools/` | Bancos de pruebas, perfiladores y desensambladores |
| `docs/` | La página web |
| `documentacion/` | Notas técnicas |

### Traducir la página

Cada idioma es un archivo de `docs/idiomas/`. Para añadir otro, copia uno, traduce sus textos sin tocar las claves y agrega su código a la lista y a los botones del principio de `docs/index.html`. También sirven las correcciones a los que ya están.

## Licencia y aviso legal

El código de este repositorio es software libre con la **[Licencia Pública General de GNU, versión 3](LICENSE)**.

**Esa licencia cubre únicamente el código fuente propio de este proyecto y las modificaciones del runtime de PS2Recomp.** Los archivos, el código, la música, los videos, el arte y las marcas del juego original siguen siendo propiedad de **Electronic Arts** y **Page 44 Studios**. Aquí no se incluye ni se reparte ninguno, y cada usuario debe aportar su propia copia legal del juego.

El ejecutable del port lleva el código del juego traducido, por eso se publica cerrado con una clave que se calcula a partir del ejecutable del propio disco. Sin el disco no se puede abrir.

Es un proyecto de un fan, sin ánimo de lucro. No tiene relación con Electronic Arts, Page 44 Studios, Sony ni Nintendo, ni cuenta con su respaldo. Freekstyle y EA SPORTS BIG son marcas de Electronic Arts; PlayStation es una marca de Sony; Nintendo Switch es una marca de Nintendo.

## Créditos

Hecho por **Alex Monroy**. Sigue el proyecto en **[TikTok, @alex_monroy699](https://www.tiktok.com/@alex_monroy699)**.

Se apoya en [PS2Recomp](https://github.com/ran-j/PS2Recomp), de ran-j y colaboradores (GPL-3.0), [raylib](https://github.com/raysan5/raylib), [SDL2](https://github.com/libsdl-org/SDL), [sse2neon](https://github.com/DLTcollab/sse2neon), [Mesa](https://www.mesa3d.org/) y devkitA64 y libnx, de [devkitPro](https://devkitpro.org/). La página usa la letra [Archivo](https://github.com/Omnibus-Type/Archivo). El logo y los títulos usan Filo NX, recortada a partir de Archivo para este proyecto (las dos, OFL).
