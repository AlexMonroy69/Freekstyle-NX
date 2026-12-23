<p align="center"><img src="docs/img/placa.svg" width="132" alt="Freekstyle NX"></p>

# Freekstyle NX

**[Leer en español](README.es.md)**

A native Nintendo Switch port of **Freekstyle**, the 2002 PlayStation 2 motocross game. It is not an emulator: the game's MIPS code is translated to C++ ahead of time with [PS2Recomp](https://github.com/ran-j/PS2Recomp), compiled for the Switch's ARM processor and run on a rewritten runtime that draws with the console's GPU.

You bring your own copy of the game. Nothing from the disc is in this repository.

![A race drawn at 1024×768](documentacion/carrera.jpg)

## Get it running

1. Open **[alexmonroy69.github.io/Freekstyle-NX](https://alexmonroy69.github.io/Freekstyle-NX/?lang=en)** and choose the ISO of your disc. The page checks it, adds the port and gives you a ZIP. It all happens in your browser; the ISO is not uploaded anywhere.
2. Unzip it inside the `switch` folder of your microSD card. You should end up with `switch/freekstyle/freekstyle.nro`.
3. On the console, hold **R** while you open any game. That opens the homebrew menu with all the memory available. Then open **Freekstyle**.

> **Status, December 2026:** the page already checks discs. The ZIP download opens with the first public build, which is being tested on hardware. The December code (higher resolution, Switch buttons, faster sound and graphics) is pushed together with it.

It will not start from the album (applet mode): there is not enough memory there.

### Put it on the HOME menu

With [Sphaira](https://github.com/NaGaa95/sphaira), a free homebrew menu, Freekstyle gets its own icon next to your other games and opens directly, with no need to hold R.

1. Download [`sphaira.zip`](https://github.com/NaGaa95/sphaira/releases/latest) and copy `sphaira.nro` into the `switch` folder of the microSD card.
2. Open the homebrew menu holding R, as usual, and go into Sphaira.
3. In the list, highlight Freekstyle, press **X** and choose **Install Forwarder**.
4. If it says that installing is disabled, choose **Enable**.
5. Choose **Create Forwarder**. The icon is now on the HOME menu.

> [!WARNING]
> Sphaira warns that installing apps can lead to a ban from Nintendo. This step is optional: the game works just the same from the homebrew menu.

Don't move the folder afterwards, because the icon looks for the game in `switch/freekstyle`. To update, replace `freekstyle.nro` in place. On Switch 2, Sphaira won't install it.

## What you need

| | |
|---|---|
| Console | A Switch with custom firmware that already runs homebrew. Tested on Atmosphère |
| Game | **Freekstyle, European version (PAL), `SLES-50753`**, as an ISO file dumped from your own disc |
| Space | About 1.4 GB on the microSD card |

### Why only that version

The translation is tied, address by address, to one exact executable. Any other release, including the North American one, has its code laid out differently and will not work.

| File | Value |
|---|---|
| Executable | `SLES_507.53` |
| Size | 1,354,088 bytes |
| SHA-256 | `4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd` |

The game is in English, French, German, Spanish and Italian.

## Controls

| Switch | Action |
|---|---|
| Left stick or D-pad | Steer, move through menus |
| B | Accelerate, accept |
| Y | Boost, tweak the trick |
| L, R, ZL, ZR | Tricks in the air, with a direction |
| + | Pause |
| L3 + R3 | Save a screenshot in `switch/freekstyle/capturas` |

The menus and the loading screen show the Switch's own buttons instead of PlayStation's.

## What it does

- **Full speed.** PAL games run at 50 frames per second, and that is the target in menus and races.
- **Higher resolution.** The original draws 512×256 points per field. The port draws up to 1024×768 in handheld mode and up to 1536×1024 docked, and lowers it by itself if the GPU falls behind.
- **16:9 picture**, with the original 4:3 available as an option.
- **Real sound.** The PS2's sound chip is emulated in full and stays in step with the picture, videos included.
- **Same results as the console.** Every speed-up in the runtime is compared against the slow, exact version before it goes in.

Not verified yet: docked mode, and every track and rider. If something looks wrong, open an issue and attach `switch/freekstyle/ultima-partida.log`.

## Options

Create or edit `switch/freekstyle/opciones.txt`, one option per line. Everything has a sensible default, so the file is optional.

| Option | Default | What it does |
|---|---|---|
| `FK_ASPECT` | `16:9` | `4:3` for the original shape |
| `FK_ESCALA` | `auto` | Handheld resolution as horizontal × vertical multiples of the original: `2x3`, `2x2`, `1x3`, `1x2`, or `0` for the original |
| `FK_ESCALA_TV` | `auto` | The same for docked mode, up to `3x4` |
| `FK_BOTONES` | `1` | `0` keeps the PlayStation buttons on screen |
| `FK_CPU_MHZ` | `1785` | CPU clock while the game is open; `0` leaves the system's |
| `FK_GPU_MHZ` | `460` | Minimum GPU clock in handheld mode; `0` leaves the system's |

The clocks go back to normal when you close the game. The full list, including the debugging ones, is in [`documentacion/TECNICO.md`](documentacion/TECNICO.md) (Spanish).

## How it works

| PS2 part | What the port does |
|---|---|
| Main processor (EE) | Translated to C++ ahead of time: 3,692 functions, about 1.5 million lines generated on your machine and never published |
| Vector units (VU0, VU1) | Their microcode is translated to C++ too, block by block |
| Graphics (GS) | Redrawn with OpenGL from the same commands the game sends |
| Sound and I/O (IOP, SPU2) | Emulated, running the disc's own modules |
| Videos (IPU) | Decoded by the port, matching the original bit for bit |

## Build it yourself

You need Linux (or WSL2) with `git`, `cmake` 3.21 or later, `ninja`, `g++` 13 or later, and the X11 and OpenGL development packages.

```bash
git clone https://github.com/AlexMonroy69/Freekstyle-NX.git
cd Freekstyle-NX

# PC version. The folder is the one with your disc's files:
# SLES_507.53, FREEKDAT.PS2, MODULES and SXDATA
./build.sh /path/to/disc
./jugar.sh

# Switch version, after build.sh. It needs devkitPro with
# switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake
./build-switch.sh /path/to/microsd
```

`build.sh` downloads PS2Recomp at a fixed commit, applies the patches in `runtime-patches/`, translates your executable and compiles the result. The first full build takes about half an hour on two cores.

| Path | Contents |
|---|---|
| `recomp/` | Translator settings: function map, indirect jumps and Sony's library functions |
| `runtime-patches/` | All the changes made to PS2Recomp's runtime |
| `tools/` | Test benches, profilers and disassemblers |
| `docs/` | The web page |
| `documentacion/` | Technical notes (Spanish) |

## Licence and disclaimer

The code in this repository is free software under the **[GNU General Public License v3.0](LICENSE)**.

**That licence covers only this project's own source code and its changes to the PS2Recomp runtime.** The original game's files, code, music, videos, art and trademarks remain the property of **Electronic Arts** and **Page 44 Studios**. None of them are included or distributed here, and every user must supply their own legal copy of the game.

The port's executable contains the game's code in translated form, so it is published locked with a key derived from the disc's own executable. Without the disc it cannot be opened.

This is a non-commercial fan project. It is not affiliated with or endorsed by Electronic Arts, Page 44 Studios, Sony or Nintendo. Freekstyle and EA SPORTS BIG are trademarks of Electronic Arts; PlayStation is a trademark of Sony; Nintendo Switch is a trademark of Nintendo.

## Credits

Made by **Alex Monroy**. Follow the project on **[TikTok, @alex_monroy699](https://www.tiktok.com/@alex_monroy699)**.

It stands on [PS2Recomp](https://github.com/ran-j/PS2Recomp) by ran-j and contributors (GPL-3.0), [raylib](https://github.com/raysan5/raylib), [SDL2](https://github.com/libsdl-org/SDL), [sse2neon](https://github.com/DLTcollab/sse2neon), [Mesa](https://www.mesa3d.org/) and [devkitPro](https://devkitpro.org/)'s devkitA64 and libnx. The page is set in [Archivo](https://github.com/Omnibus-Type/Archivo) (OFL).
