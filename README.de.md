<p align="center"><img src="documentacion/cartel.jpg" alt="Freekstyle NX"></p>

<p align="center"><a href="README.md">English</a> | <a href="README.es.md">Español</a> | <a href="README.pt-BR.md">Português</a> | <a href="README.fr.md">Français</a> | <b>Deutsch</b> | <a href="README.it.md">Italiano</a></p>

# Freekstyle NX

Ein nativer Nintendo-Switch-Port von **Freekstyle**, dem Motocross-Spiel für die PlayStation 2 von 2002. Es ist kein Emulator: Das Programm des Spiels wird vorab mit [PS2Recomp](https://github.com/ran-j/PS2Recomp) in C++ übersetzt, für den ARM-Prozessor der Switch kompiliert und läuft auf einem neu geschriebenen Runtime, das mit der GPU der Konsole zeichnet.

Deine Kopie des Spiels bringst du selbst mit. In diesem Repository liegt nichts von der Disc.

| ![Der Start bei Grün](docs/img/salida.webp) | ![Der Startbildschirm](docs/img/titulo.webp) | ![Fahrerwahl](docs/img/piloto.webp) |
|---|---|---|
| Der Start bei Grün | Der Startbildschirm | Fahrerwahl |
| ![Die erste Abfahrt](docs/img/bajada.webp) | ![Ein Big Air](docs/img/salto.webp) | ![Der Absprung](docs/img/vuelo.webp) |
| Die erste Abfahrt | Ein Big Air | Der Absprung |

## Stand

**Neueste Version: 1.1.1, 25. Dezember 2026.** Sie behebt mehrere Fälle, in denen das Bild stehen blieb, manchmal bei weiterlaufender Musik: beim Verlassen eines Rennens, während der nächste Teil geladen wurde, im Film des Circuit-Modus und am Ende des Demorennens, das startet, wenn man das Hauptmenü nicht anrührt. Außerdem ist die weiße Linie weg, die am unteren Bildrand flackerte. Jede Sitzung hat jetzt ihr eigenes Protokoll mit Datum und Uhrzeit im Ordner `logs`. Vor der Veröffentlichung wurde sie auf einer Konsole ausprobiert. Ihr Quellcode liegt in diesem Repository.

| Version | Datum | Neu |
|---|---|---|
| **1.1.1** (die neueste) | 25. Dezember 2026 | • Behebt das Einfrieren beim Verlassen eines Rennens, beim Laden des nächsten Teils, im Film des Circuit-Modus und bei unberührtem Hauptmenü<br>• Entfernt die weiße Linie, die am unteren Bildrand flackerte<br>• Ein Protokoll pro Sitzung, in `logs` |
| 1.1.0 | 24. Dezember 2026 | • Die Joy-Con vibrieren. Das ist zunächst ausgeschaltet und lässt sich in den Optionen des Spiels einschalten<br>• Neue Konsole auf dem Ladebildschirm |
| 1.0.0 | 23. Dezember 2026 | • Erste Version |

| Auf der Konsole getestet, im Handheld-Modus | Noch nicht getestet | Bekannte Fehler |
|---|---|---|
| • Menüs, Rennen und Videos<br>• 50 Bilder pro Sekunde im Rennen, bei 1024×768<br>• Musik, Effekte und Ton der Videos<br>• Switch-Tasten in den Menüs und auf dem Ladebildschirm | • Das Dock an einem Fernseher<br>• Alle Strecken und alle Fahrer | • Der Boden kann an manchen Stellen kurz seltsam aussehen<br>• Zwei Spieler: Der Port liest nur einen Controller |

## So spielst du es

1. **Erstelle dein ZIP.** Öffne **[alexmonroy69.github.io/Freekstyle-NX](https://alexmonroy69.github.io/Freekstyle-NX/?lang=de)** und wähle das ISO deiner Disc. Die Seite prüft es, fügt den Port hinzu und gibt dir ein ZIP. Alles passiert in deinem Browser; das ISO wird nirgendwohin hochgeladen.
2. **Entpacke das ZIP in den Ordner switch.** Gemeint ist der Ordner `switch` auf der microSD-Karte. Am Ende muss es `switch/freekstyle/freekstyle.nro` geben.
3. **Halte R und starte ein beliebiges Spiel.** So öffnet sich das Homebrew-Menü mit dem ganzen Speicher. Aus dem Album startet es nicht, dort reicht der Speicher nicht.
4. **Öffne Freekstyle.** Beim Start wählst du die Sprache. Deine Spielstände liegen im selben Ordner, in `mc0`.

### Leg es ins HOME-Menü

Mit [Sphaira](https://github.com/NaGaa95/sphaira), einem kostenlosen Homebrew-Menü, bekommt Freekstyle ein eigenes Symbol neben deinen anderen Spielen. Es startet direkt, ohne dass du **R** hältst. Das Symbol trägt das Original-Logo des Spiels, das die Seite aus deiner ISO holt; möchtest du lieber ein anderes Bild, änderst du es beim Erstellen des ZIP.

1. Lade [`sphaira.zip`](https://github.com/NaGaa95/sphaira/releases/latest) herunter und kopiere `sphaira.nro` in den Ordner `switch` der microSD-Karte.
2. Öffne wie immer das Homebrew-Menü, indem du **R** hältst, und geh in Sphaira.
3. Wähle in der Liste Freekstyle aus, drück **X** und nimm **Forwarder installieren**.
4. Wenn dort steht, dass die Installation deaktiviert ist, wähle **Aktivieren**.
5. Dort kannst du das Symbol gegen ein eigenes Bild tauschen. Wenn alles passt, wähle **Forwarder erstellen**.

> [!WARNING]
> Sphaira warnt, dass installierte Apps zu einer Sperre durch Nintendo führen können. Dieser Schritt ist freiwillig: Aus dem Homebrew-Menü läuft das Spiel genauso.

Verschieb den Ordner danach nicht: Das Symbol sucht das Spiel in `switch/freekstyle`. Zum Aktualisieren ersetzt du `freekstyle.nro` an Ort und Stelle. Auf der Switch 2 lässt Sphaira die Installation nicht zu.

## Was du brauchst

- **Eine Switch, die Homebrew startet.** Mit Custom Firmware. Getestet mit Atmosphère.
- **Deine europäische Kopie des Spiels.** Als ISO-Datei. Es ist die SLES-50753; die US-Version funktioniert nicht.
- **1,4 GB freier Platz.** Auf der microSD-Karte und noch einmal so viel auf dem Gerät, auf dem du das ZIP speicherst.

### Warum nur diese Version

Die Übersetzung hängt Adresse für Adresse an genau einer ausführbaren Datei. Bei allen anderen Ausgaben, auch der amerikanischen, liegt der Code an anderen Stellen, deshalb funktionieren sie nicht.

| Ausführbare Datei | `SLES_507.53` |
|---|---|
| Größe | 1.354.088 Bytes |
| SHA-256 | `4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd` |

Das Spiel gibt es auf Deutsch, Englisch, Französisch, Spanisch und Italienisch, den fünf Sprachen der europäischen Disc. Du wählst beim Start.

## Was anders ist als auf der PS2

| | PS2 | Freekstyle NX |
|---|---|---|
| Auflösung | 512×256 | Bis zu 1024×768 im Handheld-Modus und 1536×1024 im Dock |
| Tempo im Rennen | Bis zu 50 Bilder pro Sekunde | 50 Bilder pro Sekunde, gemessen im Handheld-Modus |
| Bild | 4:3 | Füllt den 16:9-Bildschirm oder bleibt auf Wunsch bei 4:3 |
| Tasten im Bild | PlayStation | Switch |
| Spielstände | Memory Card | Der Ordner `mc0` auf der microSD-Karte |
| Screenshots | Nein | Ja, beide Sticks drücken |
| Spieler | 1 oder 2 | Vorerst 1 |
| Vibration | Ja | Ja, ausgeschaltet, bis man sie in den Optionen des Spiels einschaltet |

## Steuerung

| Switch | Funktion |
|---|---|
| Linker Stick oder Steuerkreuz | Lenken und in den Menüs bewegen |
| B | Gas geben und in den Menüs bestätigen |
| Y | Boost am Boden; in der Luft den Trick verfeinern |
| L, R, ZL, ZR | Tricks in der Luft, mit einer Richtung |
| X | In den Menüs zurück |
| + | Pause |
| Beide Sticks drücken | Screenshot speichern in `switch/freekstyle/capturas` |

## Optionen

Sie stehen in `switch/freekstyle/opciones.txt`, eine pro Zeile. Zum Spielen brauchst du keine davon.

| Option | Funktion |
|---|---|
| `FK_ASPECT=4:3` | Das originale Fernsehformat |
| `FK_ESCALA=2x2` | Feste Auflösung im Handheld-Modus: `2x3`, `2x2`, `1x3`, `1x2` oder `0`, das Original. Ohne diese Zeile wählt der Port sie danach, wie ausgelastet der Grafikchip ist |
| `FK_ESCALA_TV=2x3` | Dasselbe im Dock, bis `3x4` |
| `FK_BOTONES=0` | PlayStation-Tasten im Bild |
| `FK_CPU_MHZ=0` | Lässt den Prozessor auf dem Systemtakt. Der Port hebt ihn auf 1785 MHz an, solange das Spiel läuft, und setzt ihn beim Beenden zurück |
| `FK_GPU_MHZ=0` | Dasselbe für den Grafikchip, den der Port bei mindestens 460 MHz hält |

Die vollständige Liste mit den Debug-Optionen steht in [`documentacion/TECNICO.md`](documentacion/TECNICO.md) (auf Spanisch).

## Was im Ordner liegt

| Datei | Was es ist |
|---|---|
| `freekstyle.nro` | Der Port |
| `SLES_507.53` | Das Programm des Spiels, von deiner Disc |
| `FREEKDAT.PS2`, `SXDATA/` | Strecken, Fahrer, Musik und Videos, von deiner Disc |
| `MODULES/` | Die Sound- und Controller-Module der PS2, von deiner Disc |
| `opciones.txt` | Die Optionen |
| `mc0/` | Deine Spielstände |
| `capturas/` | Deine Screenshots |
| `logs/` | Ein Protokoll pro Sitzung, mit Datum und Uhrzeit im Namen. Häng das passende an, wenn du einen Fehler meldest |

## So ist es gemacht

Es ist kein Emulator. Das Programm des Spiels wird vorab ein einziges Mal in C++ übersetzt und für den Prozessor der Switch kompiliert. Was auf der PS2 eigene Chips erledigt haben, übernimmt jetzt der Port.

| Teil der PS2 | Was der Port daraus macht |
|---|---|
| Hauptprozessor | Aus den 3.692 Funktionen des Spiels macht [PS2Recomp](https://github.com/ran-j/PS2Recomp) rund 1,47 Millionen Zeilen C++. Sie entstehen aus der ausführbaren Datei deiner Disc und werden nie veröffentlicht |
| Vektoreinheiten | Auch die kleinen Programme, die jeden Eckpunkt der Strecke setzen und die Fahrer animieren, werden in C++ übersetzt |
| Grafikchip | Der Port bekommt dieselben Zeichenbefehle und führt sie auf dem Grafikchip der Switch aus, in höherer Auflösung |
| Soundchip | Er ist komplett emuliert, mit seinen 48 Stimmen und dem Hall, und lässt die Soundmodule deiner Disc laufen |
| Videodecoder | Er ist für die Switch neu geschrieben. Während ein Video läuft, folgt das Spiel der echten Uhr, damit der Ton nicht abreißt |
| Bibliotheken von Sony | 181 Funktionen aus dem Entwicklungskit der PS2, die im Spiel stecken, sind durch eigens geschriebenen Code ersetzt |

Jeder Teil hat seinen eigenen Kern: Der Code des Spiels und der Ein-/Ausgabeprozessor laufen auf dem ersten, Vektoreinheit 1 auf dem zweiten und die Grafik auf dem dritten. Die Switch überlässt Spielen drei ihrer vier Kerne.

### Wie es auf 50 Bilder pro Sekunde kam

Im Oktober lief ein Rennen auf der Switch mit 12 bis 18 Bildern pro Sekunde. Im Dezember waren es 50, und das bei höherer Auflösung. Jede Beschleunigung wird erst mit der langsamen, exakten Version verglichen.

- Die Schleifen der Vektoreinheit werden als ganze Blöcke übersetzt, ihre Zeiten sind schon ausgerechnet.
- Jeder Eckpunkt wird nur einmal umgewandelt und kommt in fertigen Blöcken bei der GPU an.
- Jede Art zu zeichnen hat einen passenden Shader statt eines einzigen, der an jedem Punkt alles abfragt.
- Die Auflösung steigt oder sinkt von selbst, je nachdem, wie lange die GPU pro Bild braucht.
- Das Auslesen der Bildtiefe hält die GPU nicht mehr an.

Beim Vergrößern kann eine Farbe um ein bis zwei von 255 Stufen von der exakten Version abweichen. In der Originalauflösung laufen die exakten Programme.

## Etwas sieht falsch aus, oder das Spiel stürzt ab

Eröffne ein [Issue auf GitHub](https://github.com/AlexMonroy69/Freekstyle-NX/issues) und häng das Protokoll dieser Sitzung an. Die Protokolle liegen in `switch/freekstyle/logs`, und jedes heißt wie das Datum und die Uhrzeit, zu der du das Spiel geöffnet hast. Gibt es noch eine Datei mit demselben Namen, die auf `-fallo.txt` endet, häng sie auch an. Schreib dazu, auf welcher Strecke du warst und ob im Handheld-Modus oder im Dock.

## Selbst kompilieren

Du brauchst Linux (oder WSL2) mit `git`, `cmake` ab 3.21, `ninja`, `g++` ab 13 und den Entwicklungspaketen für X11 und OpenGL.

```bash
git clone https://github.com/AlexMonroy69/Freekstyle-NX.git
cd Freekstyle-NX

# PC-Version. Der Ordner enthält die Dateien deiner Disc:
# SLES_507.53, FREEKDAT.PS2, MODULES und SXDATA
./build.sh /pfad/zur/disc
./jugar.sh

# Switch-Version, nach build.sh. Sie braucht devkitPro mit
# switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake
./build-switch.sh /pfad/zur/microsd
```

`build.sh` lädt eine feste Version von PS2Recomp, spielt die Patches aus `runtime-patches/` ein, übersetzt deine ausführbare Datei und kompiliert das Ergebnis. Der erste vollständige Durchlauf dauert mit zwei Kernen etwa eine halbe Stunde.

| Pfad | Inhalt |
|---|---|
| `recomp/` | Konfiguration des Übersetzers: Funktionskarte, indirekte Sprünge und Funktionen der Sony-Bibliothek |
| `runtime-patches/` | Alle Änderungen am Runtime von PS2Recomp |
| `tools/` | Prüfstände, Profiler und Disassembler |
| `docs/` | Die Webseite |
| `documentacion/` | Technische Notizen, auf Spanisch |

### Die Seite übersetzen

Jede Sprache ist eine Datei in `docs/idiomas/`. Für eine neue kopierst du eine davon, übersetzt die Texte, ohne die Schlüssel zu ändern, und trägst ihren Code in die Liste und bei den Knöpfen am Anfang von `docs/index.html` ein. Korrekturen an den vorhandenen sind auch willkommen.

## Lizenz und Rechtliches

Der Code in diesem Repository ist freie Software unter der **[GNU General Public License, Version 3](LICENSE)**.

**Diese Lizenz gilt nur für den eigenen Quellcode dieses Projekts und die Änderungen am Runtime von PS2Recomp.** Dateien, Code, Musik, Videos, Grafiken und Marken des Originalspiels bleiben Eigentum von **Electronic Arts** und **Page 44 Studios**. Nichts davon liegt hier oder wird hier verteilt, und alle müssen ihre eigene legale Kopie des Spiels mitbringen.

Die ausführbare Datei des Ports enthält den übersetzten Code des Spiels. Deshalb wird sie gesperrt veröffentlicht, mit einem Schlüssel, der aus der ausführbaren Datei deiner eigenen Disc berechnet wird. Ohne die Disc lässt sie sich nicht öffnen.

Das ist ein nicht kommerzielles Fanprojekt. Es steht in keiner Verbindung zu Electronic Arts, Page 44 Studios, Sony oder Nintendo und wird von ihnen nicht unterstützt. Freekstyle und EA SPORTS BIG sind Marken von Electronic Arts, PlayStation ist eine Marke von Sony, Nintendo Switch eine Marke von Nintendo.

## Danksagung

Gemacht von **Alex Monroy**. Folge dem Projekt auf **[TikTok, @alex_monroy699](https://www.tiktok.com/@alex_monroy699)**.

Grundlage sind [PS2Recomp](https://github.com/ran-j/PS2Recomp), von ran-j und Mitwirkenden (GPL-3.0), [raylib](https://github.com/raysan5/raylib), [SDL2](https://github.com/libsdl-org/SDL), [sse2neon](https://github.com/DLTcollab/sse2neon), [Mesa](https://www.mesa3d.org/) und devkitA64 und libnx, von [devkitPro](https://devkitpro.org/). Die Seite verwendet die Schrift [Archivo](https://github.com/Omnibus-Type/Archivo). Logo und Überschriften verwenden Filo NX, die für dieses Projekt aus Archivo geschnitten wurde (beide OFL).
