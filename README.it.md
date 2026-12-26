<p align="center"><img src="documentacion/cartel.jpg" alt="Freekstyle NX"></p>

<p align="center"><a href="README.md">English</a> | <a href="README.es.md">Español</a> | <a href="README.pt-BR.md">Português</a> | <a href="README.fr.md">Français</a> | <a href="README.de.md">Deutsch</a> | <b>Italiano</b></p>

# Freekstyle NX

Port nativo per Nintendo Switch di **Freekstyle**, il gioco di motocross uscito su PlayStation 2 nel 2002. Non è un emulatore: il programma del gioco viene tradotto prima in C++ con [PS2Recomp](https://github.com/ran-j/PS2Recomp), compilato per il processore ARM della Switch ed eseguito su un runtime riscritto che disegna con la GPU della console.

La copia del gioco la metti tu. In questo repository non c’è niente del disco.

| ![La partenza, con la luce verde](docs/img/salida.webp) | ![La schermata iniziale](docs/img/titulo.webp) | ![Scegliere il pilota](docs/img/piloto.webp) |
|---|---|---|
| La partenza, con la luce verde | La schermata iniziale | Scegliere il pilota |
| ![La prima discesa](docs/img/bajada.webp) | ![Un Big Air](docs/img/salto.webp) | ![Il decollo](docs/img/vuelo.webp) |
| La prima discesa | Un Big Air | Il decollo |

## Stato

**Ultima versione: 1.1.1, 25 dicembre 2026.** Corregge diversi blocchi che lasciavano l’immagine ferma, a volte con la musica che continuava: uscendo da una gara, mentre si caricava la parte successiva, durante il filmato del circuito e alla fine della gara dimostrativa che parte se non si tocca il menu principale. Toglie anche una linea bianca che sfarfallava sul bordo inferiore dello schermo. Ogni partita ora ha il proprio registro, con data e ora, nella cartella `logs`. Prima di uscire è stata provata su una console. Il suo codice è in questo repository.

| Versione | Data | Novità |
|---|---|---|
| **1.1.1** (l’ultima) | 25 dicembre 2026 | • Corregge i blocchi uscendo da una gara, caricando la parte successiva, durante il filmato del circuito e lasciando fermo il menu principale<br>• Toglie la linea bianca che sfarfallava sul bordo inferiore<br>• Un registro per ogni partita, in `logs` |
| 1.1.0 | 24 dicembre 2026 | • I Joy-Con vibrano. È disattivato in partenza e si attiva nelle opzioni del gioco<br>• Nuova console nella schermata di caricamento |
| 1.0.0 | 23 dicembre 2026 | • Prima versione |

| Provato sulla console, in modalità portatile | Non ancora provato | Problemi noti |
|---|---|---|
| • Menu, gare e video<br>• 50 fotogrammi al secondo in gara, a 1024×768<br>• Musica, effetti e audio dei video<br>• Pulsanti della Switch nei menu e nella schermata di caricamento | • Il dock, su un televisore<br>• Tutte le piste e tutti i piloti | • In alcuni tratti il terreno può apparire strano per un momento<br>• Due giocatori: il port legge un solo controller |

## Come giocarci

1. **Crea il tuo ZIP.** Apri **[alexmonroy69.github.io/Freekstyle-NX](https://alexmonroy69.github.io/Freekstyle-NX/?lang=it)** e scegli la ISO del tuo disco. La pagina la controlla, aggiunge il port e ti dà uno ZIP. Succede tutto nel tuo browser; la ISO non viene caricata da nessuna parte.
2. **Estrai lo ZIP nella cartella switch.** È la cartella `switch` della scheda microSD. Deve risultare `switch/freekstyle/freekstyle.nro`.
3. **Tieni premuto R e apri un gioco qualsiasi.** Così il menu homebrew si apre con tutta la memoria. Dall’album non parte, perché lì non basta.
4. **Apri Freekstyle.** All’avvio scegli la lingua. I salvataggi restano in quella stessa cartella, dentro `mc0`.

### Mettilo nel menu HOME

Con [Sphaira](https://github.com/NaGaa95/sphaira), un menu homebrew gratuito, Freekstyle ha la sua icona accanto agli altri giochi. Si apre direttamente, senza tenere premuto **R**. L’icona porta il logo originale del gioco, che la pagina prende dalla tua ISO; se preferisci un’altra immagine, cambiala quando crei lo ZIP.

1. Scarica [`sphaira.zip`](https://github.com/NaGaa95/sphaira/releases/latest) e copia `sphaira.nro` nella cartella `switch` della scheda microSD.
2. Apri il menu homebrew tenendo premuto **R**, come sempre, ed entra in Sphaira.
3. Nell’elenco, seleziona Freekstyle, premi **X** e scegli **Installa forwarder**.
4. Se dice che l’installazione è disabilitata, scegli **Abilita**.
5. Lì puoi sostituire l’icona con un’immagine tua. Quando è pronta, scegli **Crea forwarder**.

> [!WARNING]
> Sphaira avverte che installare app può portare a un ban da parte di Nintendo. Questo passaggio è facoltativo: il gioco funziona allo stesso modo dal menu homebrew.

Non spostare la cartella dopo: l’icona cerca il gioco in `switch/freekstyle`. Per aggiornare, sostituisci `freekstyle.nro` nello stesso posto. Su Switch 2, Sphaira non permette di installarlo.

## Che cosa ti serve

- **Una Switch che apra gli homebrew.** Con custom firmware. Provato con Atmosphère.
- **La tua copia europea del gioco.** In un file ISO. È la SLES-50753; la versione americana non va bene.
- **1,4 GB liberi.** Sulla scheda microSD, e altrettanti sul dispositivo in cui salvi lo ZIP.

### Perché solo quella versione

La traduzione è legata, indirizzo per indirizzo, a un eseguibile preciso. Le altre edizioni, compresa quella americana, hanno il codice disposto in modo diverso e non vanno bene.

| Eseguibile | `SLES_507.53` |
|---|---|
| Dimensione | 1.354.088 byte |
| SHA-256 | `4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd` |

Il gioco è in italiano, inglese, francese, tedesco e spagnolo, le cinque lingue del disco europeo. La scegli all’avvio.

## Che cosa cambia rispetto alla PS2

| | PS2 | Freekstyle NX |
|---|---|---|
| Risoluzione | 512×256 | Fino a 1024×768 in modalità portatile e 1536×1024 nel dock |
| Velocità in gara | Fino a 50 fotogrammi al secondo | 50 fotogrammi al secondo, misurati in modalità portatile |
| Immagine | 4:3 | Riempie lo schermo 16:9, o resta in 4:3 se preferisci |
| Pulsanti a schermo | PlayStation | Switch |
| Salvataggi | Memory Card | La cartella `mc0` della scheda microSD |
| Schermate | No | Sì, premendo le due levette |
| Giocatori | 1 o 2 | 1 per ora |
| Vibrazione | Sì | Sì, disattivata finché non la attivi nelle opzioni del gioco |

## Comandi

| Switch | Che cosa fa |
|---|---|
| Levetta sinistra o croce direzionale | Sterzare, e muoversi nei menu |
| B | Accelerare, e confermare nei menu |
| Y | Turbo a terra; in aria, ritoccare l’acrobazia |
| L, R, ZL, ZR | Acrobazie in aria, con una direzione |
| X | Tornare indietro nei menu |
| + | Pausa |
| Premere le due levette | Salvare una schermata in `switch/freekstyle/capturas` |

## Opzioni

Vanno in `switch/freekstyle/opciones.txt`, una per riga. Per giocare non te ne serve nessuna.

| Opzione | Che cosa fa |
|---|---|
| `FK_ASPECT=4:3` | Il formato originale del televisore |
| `FK_ESCALA=2x2` | Risoluzione fissa in modalità portatile: `2x3`, `2x2`, `1x3`, `1x2` o `0`, quella originale. Senza questa riga, il port la sceglie in base a quanto è carico il chip grafico |
| `FK_ESCALA_TV=2x3` | Lo stesso nel dock, fino a `3x4` |
| `FK_BOTONES=0` | Pulsanti PlayStation a schermo |
| `FK_CPU_MHZ=0` | Lascia il processore alla velocità del sistema. Il port lo porta a 1785 MHz mentre il gioco è aperto e lo ripristina quando lo chiudi |
| `FK_GPU_MHZ=0` | Lo stesso per il chip grafico, che il port tiene a 460 MHz o più |

L’elenco completo, con le opzioni di debug, è in [`documentacion/TECNICO.md`](documentacion/TECNICO.md) (in spagnolo).

## Che cosa c’è nella cartella

| File | Che cos’è |
|---|---|
| `freekstyle.nro` | Il port |
| `SLES_507.53` | L’eseguibile del gioco, dal tuo disco |
| `FREEKDAT.PS2`, `SXDATA/` | Piste, piloti, musica e video, dal tuo disco |
| `MODULES/` | I moduli audio e dei controller della PS2, dal tuo disco |
| `opciones.txt` | Le opzioni |
| `mc0/` | I tuoi salvataggi |
| `capturas/` | Le tue schermate |
| `logs/` | Il registro di ogni partita, con data e ora nel nome. Allega quello giusto se segnali un problema |

## Com’è fatto

Non è un emulatore. Il programma del gioco viene tradotto in C++ in anticipo, una sola volta, e compilato per il processore della Switch. Quello che sulla PS2 facevano chip separati, ora lo fa il port.

| Parte della PS2 | Che cosa ne fa il port |
|---|---|
| Processore principale | Le 3.692 funzioni del gioco diventano circa 1,47 milioni di righe di C++ con [PS2Recomp](https://github.com/ran-j/PS2Recomp). Nascono dall’eseguibile del tuo disco e non vengono mai pubblicate |
| Unità vettoriali | Anche i piccoli programmi che posizionano ogni vertice della pista e animano i piloti vengono tradotti in C++ |
| Chip grafico | Il port riceve gli stessi ordini di disegno e li esegue con il chip grafico della Switch, a risoluzione più alta |
| Chip audio | È emulato per intero, con le sue 48 voci e il riverbero, e fa girare i moduli audio del tuo disco |
| Decodificatore video | È riscritto per la Switch. Durante un video il gioco segue l’orologio reale, così l’audio non si interrompe |
| Librerie di Sony | 181 funzioni del kit di sviluppo PS2 contenute nel gioco sono sostituite da codice scritto per il port |

Ogni parte ha il suo core: il codice del gioco e il processore di ingresso e uscita sul primo, l’unità vettoriale 1 sul secondo e la grafica sul terzo. La Switch lascia ai giochi tre dei suoi quattro core.

### Come è arrivato a 50 fotogrammi al secondo

A ottobre una gara girava sulla Switch a 12–18 fotogrammi al secondo. A dicembre è arrivata a 50, e con più risoluzione. Ogni miglioramento di velocità viene confrontato con la versione lenta ed esatta prima di entrare.

- I cicli dell’unità vettoriale vengono tradotti in blocchi interi, con i tempi già risolti.
- Ogni vertice viene convertito una sola volta e arriva alla GPU in blocchi già pronti.
- Ogni tipo di disegno ha uno shader su misura, invece di uno solo che controlla tutto a ogni punto.
- La risoluzione sale o scende da sola, secondo il tempo che la GPU impiega per ogni fotogramma.
- Leggere la profondità dell’immagine non ferma più la GPU.

Quando l’immagine viene ingrandita, un colore può differire dalla versione esatta di uno o due livelli su 255. Alla risoluzione originale si usano i programmi esatti.

## Qualcosa si vede male, o il gioco si chiude

Apri una [segnalazione su GitHub](https://github.com/AlexMonroy69/Freekstyle-NX/issues) e allega il registro di quella partita. I registri sono in `switch/freekstyle/logs`, e ognuno ha nel nome la data e l’ora in cui hai aperto il gioco. Se c’è un altro file con lo stesso nome che finisce in `-fallo.txt`, allega anche quello. Scrivi su che pista eri e se giocavi in modalità portatile o nel dock.

## Compilarlo da te

Serve Linux (o WSL2) con `git`, `cmake` 3.21 o successivo, `ninja`, `g++` 13 o successivo e i pacchetti di sviluppo di X11 e OpenGL.

```bash
git clone https://github.com/AlexMonroy69/Freekstyle-NX.git
cd Freekstyle-NX

# Versione PC. La cartella è quella con i file del tuo disco:
# SLES_507.53, FREEKDAT.PS2, MODULES e SXDATA
./build.sh /percorso/del/disco
./jugar.sh

# Versione Switch, dopo build.sh. Serve devkitPro con
# switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake
./build-switch.sh /percorso/della/microsd
```

`build.sh` scarica una versione fissa di PS2Recomp, applica le patch di `runtime-patches/`, traduce il tuo eseguibile e compila il risultato. La prima compilazione completa richiede circa mezz’ora con due core.

| Percorso | Che cosa c’è |
|---|---|
| `recomp/` | Configurazione del traduttore: mappa delle funzioni, salti indiretti e funzioni della libreria di Sony |
| `runtime-patches/` | Tutte le modifiche fatte al runtime di PS2Recomp |
| `tools/` | Banchi di prova, profiler e disassemblatori |
| `docs/` | La pagina web |
| `documentacion/` | Note tecniche, in spagnolo |

### Tradurre la pagina

Ogni lingua è un file in `docs/idiomas/`. Per aggiungerne un’altra, copiane uno, traduci i testi senza toccare le chiavi e aggiungi il suo codice all’elenco e ai pulsanti all’inizio di `docs/index.html`. Sono benvenute anche le correzioni a quelle esistenti.

## Licenza e note legali

Il codice di questo repository è software libero con la **[GNU General Public License, versione 3](LICENSE)**.

**La licenza copre solo il codice sorgente proprio di questo progetto e le modifiche al runtime di PS2Recomp.** I file, il codice, la musica, i video, la grafica e i marchi del gioco originale restano di proprietà di **Electronic Arts** e **Page 44 Studios**. Nessuno di essi è incluso o distribuito qui, e ogni utente deve usare la propria copia legale del gioco.

L’eseguibile del port contiene il codice tradotto del gioco, perciò viene pubblicato chiuso con una chiave calcolata dall’eseguibile del tuo disco. Senza il disco non si può aprire.

È il progetto di un fan, senza scopo di lucro. Non ha legami con Electronic Arts, Page 44 Studios, Sony o Nintendo, né il loro sostegno. Freekstyle ed EA SPORTS BIG sono marchi di Electronic Arts; PlayStation è un marchio di Sony; Nintendo Switch è un marchio di Nintendo.

## Ringraziamenti

Fatto da **Alex Monroy**. Segui il progetto su **[TikTok, @alex_monroy699](https://www.tiktok.com/@alex_monroy699)**.

Si basa su [PS2Recomp](https://github.com/ran-j/PS2Recomp), di ran-j e collaboratori (GPL-3.0), [raylib](https://github.com/raysan5/raylib), [SDL2](https://github.com/libsdl-org/SDL), [sse2neon](https://github.com/DLTcollab/sse2neon), [Mesa](https://www.mesa3d.org/) e devkitA64 e libnx, di [devkitPro](https://devkitpro.org/). La pagina usa il carattere [Archivo](https://github.com/Omnibus-Type/Archivo). Il logo e i titoli usano Filo NX, ricavato da Archivo per questo progetto (entrambi OFL).
