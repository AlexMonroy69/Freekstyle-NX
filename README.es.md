<p align="center"><img src="docs/img/placa.svg" width="132" alt="Freekstyle NX"></p>

# Freekstyle NX

**[Read in English](README.md)**

Port nativo para Nintendo Switch de **Freekstyle**, el juego de motocross de PlayStation 2 de 2002. No es un emulador: el código MIPS del juego se traduce antes a C++ con [PS2Recomp](https://github.com/ran-j/PS2Recomp), se compila para el procesador ARM de la Switch y corre sobre un runtime rehecho que dibuja con la GPU de la consola.

Tú pones tu copia del juego. En este repositorio no hay nada del disco.

![Una carrera dibujada a 1024×768](documentacion/carrera.jpg)

## Cómo jugarlo

1. Abre **[alexmonroy69.github.io/Freekstyle-NX](https://alexmonroy69.github.io/Freekstyle-NX/?lang=es)** y elige el ISO de tu disco. La página lo comprueba, le junta el port y te da un ZIP. Todo pasa en tu navegador; el ISO no se sube a ningún sitio.
2. Descomprímelo dentro de la carpeta `switch` de la microSD. Tiene que quedar `switch/freekstyle/freekstyle.nro`.
3. En la consola, mantén pulsado **R** mientras abres cualquier juego. Así se abre el menú homebrew con toda la memoria. Después abre **Freekstyle**.

> **Estado, diciembre de 2026:** la página ya comprueba discos. La descarga del ZIP se abre con la primera versión pública, que se está probando en la consola. El código de diciembre (más resolución, botones de Switch, sonido y gráficos más rápidos) se sube junto con ella.

Desde el álbum (modo applet) no arranca: ahí no alcanza la memoria.

### Ponlo en el menú de la consola

Con [Sphaira](https://github.com/NaGaa95/sphaira), un menú homebrew gratuito, Freekstyle sale con su icono junto a tus demás juegos y se abre directo, sin mantener R.

1. Descarga [`sphaira.zip`](https://github.com/NaGaa95/sphaira/releases/latest) y copia `sphaira.nro` en la carpeta `switch` de la microSD.
2. Abre el menú homebrew manteniendo R, como siempre, y entra en Sphaira.
3. En la lista, ponte sobre Freekstyle, pulsa **X** y elige **Instalar Forwarder**.
4. Si dice que la instalación está deshabilitada, elige **Habilitar**.
5. Elige **Crear forwarder**. El icono ya queda en el menú de la consola.

> [!WARNING]
> Sphaira avisa de que instalar apps puede terminar en un bloqueo de Nintendo (ban). Este paso es opcional: el juego funciona igual desde el menú homebrew.

No muevas la carpeta después, porque el icono busca el juego en `switch/freekstyle`. Para actualizar, reemplaza `freekstyle.nro` ahí mismo. En Switch 2, Sphaira no deja instalarlo.

## Qué te hace falta

| | |
|---|---|
| Consola | Una Switch con custom firmware que ya abra homebrew. Probado con Atmosphère |
| Juego | **Freekstyle, versión europea (PAL), `SLES-50753`**, en un archivo ISO sacado de tu propio disco |
| Espacio | Unos 1,4 GB en la microSD |

### Por qué solo esa versión

La traducción va atada, dirección por dirección, a un ejecutable concreto. Las demás ediciones, incluida la de Estados Unidos, tienen el código colocado de otra forma y no sirven.

| Dato | Valor |
|---|---|
| Ejecutable | `SLES_507.53` |
| Tamaño | 1.354.088 bytes |
| SHA-256 | `4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd` |

El juego está en español, inglés, francés, alemán e italiano.

## Controles

| Switch | Qué hace |
|---|---|
| Palanca izquierda o cruceta | Girar, moverse por los menús |
| B | Acelerar, aceptar |
| Y | Turbo, retocar el truco |
| L, R, ZL, ZR | Trucos en el aire, con una dirección |
| + | Pausa |
| L3 + R3 | Guardar una captura en `switch/freekstyle/capturas` |

Los menús y la pantalla de carga enseñan los botones de la Switch en lugar de los de PlayStation.

## Qué tiene

- **Velocidad completa.** Los juegos PAL van a 50 cuadros por segundo, y ese es el objetivo en los menús y en las carreras.
- **Más resolución.** El original dibuja 512×256 puntos por campo. El port dibuja hasta 1024×768 en portátil y hasta 1536×1024 en el dock, y la baja solo si la GPU no llega.
- **Imagen en 16:9**, con la opción de volver al 4:3 original.
- **Sonido de verdad.** El chip de sonido de la PS2 está emulado entero y va al paso de la imagen, también en los vídeos.
- **Mismo resultado que la consola.** Cada mejora de velocidad del runtime se compara con la versión lenta y exacta antes de entrar.

Sin comprobar todavía: el modo dock y todas las pistas y pilotos. Si algo se ve mal, abre un aviso y adjunta `switch/freekstyle/ultima-partida.log`.

## Opciones

Crea o edita `switch/freekstyle/opciones.txt`, con una opción por línea. Todo tiene un valor normal, así que el archivo no es obligatorio.

| Opción | Normal | Qué hace |
|---|---|---|
| `FK_ASPECT` | `16:9` | `4:3` para la proporción original |
| `FK_ESCALA` | `auto` | Resolución en portátil, en múltiplos de la original a lo ancho × a lo alto: `2x3`, `2x2`, `1x3`, `1x2`, o `0` para la original |
| `FK_ESCALA_TV` | `auto` | Lo mismo en el dock, hasta `3x4` |
| `FK_BOTONES` | `1` | `0` deja en pantalla los botones de PlayStation |
| `FK_CPU_MHZ` | `1785` | Velocidad de la CPU mientras el juego está abierto; `0` deja la del sistema |
| `FK_GPU_MHZ` | `460` | Velocidad mínima de la GPU en portátil; `0` deja la del sistema |

Al cerrar el juego las velocidades vuelven a lo normal. La lista completa, con las opciones de depuración, está en [`documentacion/TECNICO.md`](documentacion/TECNICO.md).

## Cómo funciona

| Parte de la PS2 | Qué hace el port |
|---|---|
| Procesador principal (EE) | Traducido antes a C++: 3.692 funciones, alrededor de un millón y medio de líneas que se generan en tu equipo y nunca se publican |
| Unidades vectoriales (VU0, VU1) | Su microcódigo también se traduce a C++, bloque a bloque |
| Gráficos (GS) | Se redibujan con OpenGL a partir de las mismas órdenes que manda el juego |
| Sonido y entrada/salida (IOP, SPU2) | Emulados, con los módulos del propio disco |
| Vídeos (IPU) | Los descodifica el port, igual que el original bit a bit |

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

## Licencia y aviso legal

El código de este repositorio es software libre con la **[Licencia Pública General de GNU, versión 3](LICENSE)**.

**Esa licencia cubre únicamente el código fuente propio de este proyecto y las modificaciones del runtime de PS2Recomp.** Los archivos, el código, la música, los vídeos, el arte y las marcas del juego original siguen siendo propiedad de **Electronic Arts** y **Page 44 Studios**. Aquí no se incluye ni se reparte ninguno, y cada usuario debe aportar su propia copia legal del juego.

El ejecutable del port lleva el código del juego traducido, por eso se publica cerrado con una clave que se calcula a partir del ejecutable del propio disco. Sin el disco no se puede abrir.

Es un proyecto de un fan, sin ánimo de lucro. No tiene relación con Electronic Arts, Page 44 Studios, Sony ni Nintendo, ni cuenta con su respaldo. Freekstyle y EA SPORTS BIG son marcas de Electronic Arts; PlayStation es una marca de Sony; Nintendo Switch es una marca de Nintendo.

## Créditos

Hecho por **Alex Monroy**. Sigue el proyecto en **[TikTok, @alex_monroy699](https://www.tiktok.com/@alex_monroy699)**.

Se apoya en [PS2Recomp](https://github.com/ran-j/PS2Recomp), de ran-j y colaboradores (GPL-3.0), [raylib](https://github.com/raysan5/raylib), [SDL2](https://github.com/libsdl-org/SDL), [sse2neon](https://github.com/DLTcollab/sse2neon), [Mesa](https://www.mesa3d.org/) y devkitA64 y libnx, de [devkitPro](https://devkitpro.org/). La página usa la letra [Archivo](https://github.com/Omnibus-Type/Archivo) (OFL).
