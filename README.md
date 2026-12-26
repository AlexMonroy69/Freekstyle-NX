<p align="center"><img src="documentacion/cartel.jpg" alt="Freekstyle NX"></p>

<p align="center"><b>English</b> | <a href="README.es.md">Español</a> | <a href="README.pt-BR.md">Português</a> | <a href="README.fr.md">Français</a> | <a href="README.de.md">Deutsch</a> | <a href="README.it.md">Italiano</a></p>

# Freekstyle NX

A native Nintendo Switch port of **Freekstyle**, the 2002 PlayStation 2 motocross game. It is not an emulator: the game’s program is translated to C++ ahead of time with [PS2Recomp](https://github.com/ran-j/PS2Recomp), compiled for the Switch’s ARM processor and run on a rewritten runtime that draws with the console’s GPU.

You bring your own copy of the game. Nothing from the disc is in this repository.

| ![The start, on the green light](docs/img/salida.webp) | ![The opening screen](docs/img/titulo.webp) | ![Choosing a rider](docs/img/piloto.webp) |
|---|---|---|
| The start, on the green light | The opening screen | Choosing a rider |
| ![The first drop](docs/img/bajada.webp) | ![A Big Air](docs/img/salto.webp) | ![Take-off](docs/img/vuelo.webp) |
| The first drop | A Big Air | Take-off |

## Status

**Latest version: 1.1.1, December 25, 2026.** It fixes several freezes that left the picture still, sometimes with the music playing: when leaving a race, while its next part was loading, during the Circuit film and at the end of the demo race that plays when the main menu is left alone. It also removes a white line that flickered along the bottom edge of the screen. Each session now keeps its own log, with date and time, in the `logs` folder. Before release it was tried on a console. Its source code is in this repository.

| Version | Date | What’s new |
|---|---|---|
| **1.1.1** (latest) | December 25, 2026 | • Fixes the freezes when leaving a race, loading its next part, watching the Circuit film or leaving the main menu alone<br>• Removes the white line that flickered at the bottom of the screen<br>• One log per session, in `logs` |
| 1.1.0 | December 24, 2026 | • The Joy-Con vibrate. It comes turned off: switch it on under *Vibration*, in the game’s own options<br>• New console on the loading screen |
| 1.0.0 | December 23, 2026 | • First version |

| Tested on the console, in handheld mode | Not tested yet | Known issues |
|---|---|---|
| • Menus, races and videos<br>• 50 frames per second in races, at 1024×768<br>• Music, effects and video sound<br>• Switch buttons in the menus and on the loading screen | • The dock, on a TV<br>• Every track and every rider | • The ground can look odd for a moment on some stretches<br>• Two players: the port only reads one controller |

## Get it running

1. **Make your ZIP.** Open **[alexmonroy69.github.io/Freekstyle-NX](https://alexmonroy69.github.io/Freekstyle-NX/?lang=en)** and choose the ISO of your disc. The page checks it, adds the port and gives you a ZIP. It all happens in your browser; the ISO is not uploaded anywhere.
2. **Unzip it into the switch folder.** That is the `switch` folder on the microSD card. You should end up with `switch/freekstyle/freekstyle.nro`.
3. **Hold R and open any game.** That opens the homebrew menu with all the memory. It won’t start from the album, which has too little.
4. **Open Freekstyle.** Choose your language when it starts. Your saves are kept in that same folder, inside `mc0`.

### Put it on the HOME menu

With [Sphaira](https://github.com/NaGaa95/sphaira), a free homebrew menu, Freekstyle gets its own icon next to your other games. It opens directly, with no need to hold **R**. The icon carries the game’s original logo, which this page takes from your ISO; if you’d rather have another picture, change it when you make the ZIP.

1. Download [`sphaira.zip`](https://github.com/NaGaa95/sphaira/releases/latest) and copy `sphaira.nro` into the `switch` folder of the microSD card.
2. Open the homebrew menu holding **R**, as usual, and go into Sphaira.
3. In the list, highlight Freekstyle, press **X** and choose **Install Forwarder**.
4. If it says that installing is disabled, choose **Enable**.
5. There you can change the icon for any picture of yours. When it’s ready, choose **Create Forwarder**.

> [!WARNING]
> Sphaira warns that installing apps can lead to a ban from Nintendo. This step is optional: the game works just the same from the homebrew menu.

Don’t move the folder afterwards: the icon looks for the game in `switch/freekstyle`. To update, replace `freekstyle.nro` in place. On Switch 2, Sphaira won’t install it.

## What you need

- **A Switch that runs homebrew.** With custom firmware. It is tested on Atmosphère.
- **Your European copy of the game.** As an ISO file. It is SLES-50753; the US version won’t work.
- **1.4 GB free.** On the microSD card, and the same on the device where you save the ZIP.

### Why only that version

The translation is tied, address by address, to one exact executable. Any other release, including the North American one, has its code laid out differently and will not work.

| Executable | `SLES_507.53` |
|---|---|
| Size | 1,354,088 bytes |
| SHA-256 | `4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd` |

The game is in English, Spanish, German, French and Italian, the five languages on the European disc. You choose one when it starts.

## What changes from the PS2

| | PS2 | Freekstyle NX |
|---|---|---|
| Resolution | 512×256 | Up to 1024×768 in handheld mode and 1536×1024 in the dock |
| Speed in races | Up to 50 frames per second | 50 frames per second, measured in handheld mode |
| Picture | 4:3 | Fills the 16:9 screen, or stays in 4:3 if you prefer |
| Buttons on screen | PlayStation | Switch |
| Saves | Memory Card | The `mc0` folder on the microSD card |
| Screenshots | No | Yes, pressing both sticks |
| Players | 1 or 2 | 1 for now |
| Vibration | Yes | Yes, turned off until you enable it in the game’s options |

## Controls

| Switch | Action |
|---|---|
| Left stick or D-pad | Steer, and move through the menus |
| B | Accelerate, and confirm in the menus |
| Y | Boost on the ground; tweak the trick in the air |
| L, R, ZL, ZR | Tricks in the air, with a direction |
| X | Go back in the menus |
| + | Pause |
| Press both sticks | Save a screenshot in `switch/freekstyle/capturas` |

## Options

They go in `switch/freekstyle/opciones.txt`, one per line. You don’t need any of them to play.

| Option | Action |
|---|---|
| `FK_ASPECT=4:3` | The original TV shape |
| `FK_ESCALA=2x2` | A fixed resolution in handheld mode: `2x3`, `2x2`, `1x3`, `1x2` or `0`, the original one. Without this line, the port chooses it according to how busy the graphics chip is |
| `FK_ESCALA_TV=2x3` | The same for the dock, up to `3x4` |
| `FK_BOTONES=0` | PlayStation buttons on screen |
| `FK_CPU_MHZ=0` | Leaves the processor at the system speed. The port raises it to 1785 MHz while the game is open, and puts it back when you close it |
| `FK_GPU_MHZ=0` | The same for the graphics chip, which the port keeps at 460 MHz or more |

The full list, with the debugging options, is in [`documentacion/TECNICO.md`](documentacion/TECNICO.md) (in Spanish).

## What the folder contains

| File | What it is |
|---|---|
| `freekstyle.nro` | The port |
| `SLES_507.53` | The game’s executable, from your disc |
| `FREEKDAT.PS2`, `SXDATA/` | Tracks, riders, music and videos, from your disc |
| `MODULES/` | The PS2’s sound and controller modules, from your disc |
| `opciones.txt` | The options |
| `mc0/` | Your saves |
| `capturas/` | Your screenshots |
| `logs/` | A log of each session, named after its date and time. Attach the right one if you report a problem |

## How it’s made

It is not an emulator. The game’s program is translated to C++ once, beforehand, and compiled for the Switch’s processor. What separate chips did on the PS2 is now the port’s job.

| PS2 part | What the port does with it |
|---|---|
| Main processor | The game’s 3,692 functions become around 1.47 million lines of C++ with [PS2Recomp](https://github.com/ran-j/PS2Recomp). They are generated from your disc’s executable and never published |
| Vector units | The small programs that place every vertex of the track and animate the riders are translated to C++ too |
| Graphics chip | The port receives the same drawing orders and carries them out on the Switch’s graphics chip, at a higher resolution |
| Sound chip | It is emulated in full, with its 48 voices and its reverb, and runs the sound modules on your disc |
| Video decoder | It is written again for the Switch. While a video plays, the game follows the real clock, so the sound doesn’t break up |
| Sony’s libraries | 181 functions of the PS2 development kit that the game carries inside are replaced with code written for the port |

Each part has its own core: the game’s code and the input/output processor run on the first, vector unit 1 on the second and graphics on the third. The Switch leaves three of its four cores to games.

### How it got to 50 frames per second

In October, a race ran at 12 to 18 frames per second on the Switch. By December it had reached 50, with more resolution. Every speed-up is compared with the slow, exact version before it goes in.

- The loops of the vector unit are translated as whole blocks, with their timing already worked out.
- Each vertex is converted once and reaches the GPU in ready-made blocks.
- Each kind of drawing has a shader made to measure, instead of one that asks everything at every point.
- Resolution goes up or down on its own, according to how long the GPU takes with each frame.
- Reading the depth of the picture no longer stops the GPU.

When the picture is enlarged, a colour can differ by one or two levels out of 255 from the exact version. At the original resolution the exact programs are used.

## Something looks wrong, or it closes

Open an [issue on GitHub](https://github.com/AlexMonroy69/Freekstyle-NX/issues) and attach the log of that session. The logs are in `switch/freekstyle/logs`, each named after the date and time you opened the game. If there is another file with the same name ending in `-fallo.txt`, attach it too. Say which track you were on and whether you were in handheld or docked mode.

## Build it yourself

You need Linux (or WSL2) with `git`, `cmake` 3.21 or later, `ninja`, `g++` 13 or later and the X11 and OpenGL development packages.

```bash
git clone https://github.com/AlexMonroy69/Freekstyle-NX.git
cd Freekstyle-NX

# PC version. The folder is the one with the files from your disc:
# SLES_507.53, FREEKDAT.PS2, MODULES and SXDATA
./build.sh /path/to/the/disc
./jugar.sh

# Switch version, after build.sh. It needs devkitPro with
# switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake
./build-switch.sh /path/to/the/microsd
```

`build.sh` downloads a fixed version of PS2Recomp, applies the patches in `runtime-patches/`, translates your executable and compiles the result. The first full build takes about half an hour on two cores.

| Path | What is there |
|---|---|
| `recomp/` | Translator configuration: map of functions, indirect jumps and Sony library functions |
| `runtime-patches/` | Every change made to the PS2Recomp runtime |
| `tools/` | Test benches, profilers and disassemblers |
| `docs/` | The web page |
| `documentacion/` | Technical notes, in Spanish |

### Translating the page

Each language is one file in `docs/idiomas/`. To add another, copy one of them, translate its texts without touching the keys, and add its code to the list and the buttons at the top of `docs/index.html`. Corrections to the existing ones are welcome too.

## Licence and disclaimer

The code in this repository is free software under the **[GNU General Public License, version 3](LICENSE)**.

**That licence covers only this project’s own source code and its modifications to the PS2Recomp runtime.** The files, code, music, videos, art and trademarks of the original game remain the property of **Electronic Arts** and **Page 44 Studios**. None of them is included or shared here, and each user must provide their own legal copy of the game.

The port’s executable carries the translated game code, so it is published locked with a key calculated from the executable on your own disc. Without the disc it cannot be opened.

This is a non-profit fan project. It is not affiliated with, or endorsed by, Electronic Arts, Page 44 Studios, Sony or Nintendo. Freekstyle and EA SPORTS BIG are trademarks of Electronic Arts; PlayStation is a trademark of Sony; Nintendo Switch is a trademark of Nintendo.

## Credits

Made by **Alex Monroy**. Follow the project on **[TikTok, @alex_monroy699](https://www.tiktok.com/@alex_monroy699)**.

It builds on [PS2Recomp](https://github.com/ran-j/PS2Recomp), by ran-j and contributors (GPL-3.0), [raylib](https://github.com/raysan5/raylib), [SDL2](https://github.com/libsdl-org/SDL), [sse2neon](https://github.com/DLTcollab/sse2neon), [Mesa](https://www.mesa3d.org/) and devkitA64 and libnx, from [devkitPro](https://devkitpro.org/). The page uses the [Archivo](https://github.com/Omnibus-Type/Archivo) typeface. The logo and the headings use Filo NX, cut from Archivo for this project (both OFL).
