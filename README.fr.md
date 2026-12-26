<p align="center"><img src="documentacion/cartel.jpg" alt="Freekstyle NX"></p>

<p align="center"><a href="README.md">English</a> | <a href="README.es.md">Español</a> | <a href="README.pt-BR.md">Português</a> | <b>Français</b> | <a href="README.de.md">Deutsch</a> | <a href="README.it.md">Italiano</a></p>

# Freekstyle NX

Portage natif sur Nintendo Switch de **Freekstyle**, le jeu de motocross sorti sur PlayStation 2 en 2002. Ce n’est pas un émulateur : le programme du jeu est traduit à l’avance en C++ avec [PS2Recomp](https://github.com/ran-j/PS2Recomp), compilé pour le processeur ARM de la Switch, puis exécuté sur un runtime réécrit qui dessine avec le GPU de la console.

Vous fournissez votre copie du jeu. Ce dépôt ne contient rien du disque.

| ![Le départ, au feu vert](docs/img/salida.webp) | ![L’écran d’accueil](docs/img/titulo.webp) | ![Choisir le pilote](docs/img/piloto.webp) |
|---|---|---|
| Le départ, au feu vert | L’écran d’accueil | Choisir le pilote |
| ![La première descente](docs/img/bajada.webp) | ![Un Big Air](docs/img/salto.webp) | ![Le décollage](docs/img/vuelo.webp) |
| La première descente | Un Big Air | Le décollage |

## État du projet

**Dernière version : 1.1.1, 25 décembre 2026.** Elle corrige plusieurs blocages qui figeaient l’image, parfois avec la musique qui continuait : en quittant une course, pendant le chargement de la partie suivante, pendant la cinématique du circuit et à la fin de la course de démonstration qui se lance quand on ne touche pas au menu principal. Elle supprime aussi une ligne blanche qui clignotait au bord inférieur de l’écran. Chaque partie garde désormais son propre journal, avec la date et l’heure, dans le dossier `logs`. Avant sa sortie, elle a été essayée sur une console. Son code se trouve dans ce dépôt.

| Version | Date | Nouveautés |
|---|---|---|
| **1.1.1** (la dernière) | 25 décembre 2026 | • Corrige les blocages en quittant une course, en chargeant la partie suivante, pendant la cinématique du circuit et quand on ne touche pas au menu principal<br>• Supprime la ligne blanche qui clignotait au bord inférieur<br>• Un journal par partie, dans `logs` |
| 1.1.0 | 24 décembre 2026 | • Les Joy-Con vibrent. C’est désactivé au départ et s’active dans les options du jeu<br>• Nouvelle console sur l’écran de chargement |
| 1.0.0 | 23 décembre 2026 | • Première version |

| Testé sur la console, en mode portable | Pas encore testé | Problèmes connus |
|---|---|---|
| • Menus, courses et vidéos<br>• 50 images par seconde en course, en 1024×768<br>• Musique, effets et son des vidéos<br>• Boutons de la Switch dans les menus et sur l’écran de chargement | • La station d’accueil, sur un téléviseur<br>• Toutes les pistes et tous les pilotes | • Le sol peut s’afficher bizarrement un instant à certains endroits<br>• Deux joueurs : le portage ne lit qu’une manette |

## Comment y jouer

1. **Créez votre ZIP.** Ouvrez **[alexmonroy69.github.io/Freekstyle-NX](https://alexmonroy69.github.io/Freekstyle-NX/?lang=fr)** et choisissez l’ISO de votre disque. La page le vérifie, y ajoute le portage et vous donne un ZIP. Tout se passe dans votre navigateur ; l’ISO n’est envoyé nulle part.
2. **Décompressez le ZIP dans le dossier switch.** C’est le dossier `switch` de la carte microSD. Vous devez obtenir `switch/freekstyle/freekstyle.nro`.
3. **Maintenez R et lancez n’importe quel jeu.** Le menu homebrew s’ouvre alors avec toute la mémoire. Depuis l’album, le jeu ne démarre pas : il n’y en a pas assez.
4. **Lancez Freekstyle.** Au démarrage, vous choisissez la langue. Vos sauvegardes restent dans ce même dossier, dans `mc0`.

### Ajoutez-le au menu HOME

Avec [Sphaira](https://github.com/NaGaa95/sphaira), un menu homebrew gratuit, Freekstyle a sa propre icône à côté de vos autres jeux. Il se lance directement, sans maintenir **R**. L’icône porte le logo original du jeu, que la page prend dans votre ISO ; si vous préférez une autre image, changez-la au moment de créer le ZIP.

1. Téléchargez [`sphaira.zip`](https://github.com/NaGaa95/sphaira/releases/latest) et copiez `sphaira.nro` dans le dossier `switch` de la carte microSD.
2. Ouvrez le menu homebrew en maintenant **R**, comme d’habitude, et entrez dans Sphaira.
3. Dans la liste, placez-vous sur Freekstyle, appuyez sur **X** et choisissez **Installer un forwarder**.
4. S’il indique que l’installation est désactivée, choisissez **Activer**.
5. Vous pouvez y remplacer l’icône par une image à vous. Quand c’est prêt, choisissez **Créer le forwarder**.

> [!WARNING]
> Sphaira prévient qu’installer des applications peut entraîner un bannissement par Nintendo. Cette étape est facultative : le jeu fonctionne tout aussi bien depuis le menu homebrew.

Ne déplacez pas le dossier ensuite : l’icône cherche le jeu dans `switch/freekstyle`. Pour mettre à jour, remplacez `freekstyle.nro` au même endroit. Sur Switch 2, Sphaira ne permet pas de l’installer.

## Ce qu’il vous faut

- **Une Switch qui lance des homebrews.** Avec un custom firmware. Testé avec Atmosphère.
- **Votre copie européenne du jeu.** Dans un fichier ISO. C’est la SLES-50753 ; la version américaine ne convient pas.
- **1,4 Go d’espace libre.** Sur la carte microSD, et autant sur l’appareil où vous enregistrez le ZIP.

### Pourquoi seulement cette version

La traduction est liée, adresse par adresse, à un exécutable précis. Dans les autres éditions, y compris l’américaine, le code est disposé autrement et ne convient pas.

| Exécutable | `SLES_507.53` |
|---|---|
| Taille | 1 354 088 octets |
| SHA-256 | `4f12189b803fa650a08c9137fa369b64662bac2f75dacf37e37a4563768a11fd` |

Le jeu est en français, anglais, allemand, espagnol et italien, les cinq langues du disque européen. Vous choisissez au démarrage.

## Ce qui change par rapport à la PS2

| | PS2 | Freekstyle NX |
|---|---|---|
| Résolution | 512×256 | Jusqu’à 1024×768 en mode portable et 1536×1024 sur la station d’accueil |
| Vitesse en course | Jusqu’à 50 images par seconde | 50 images par seconde, mesurées en mode portable |
| Image | 4:3 | Remplit l’écran 16:9, ou reste en 4:3 si vous préférez |
| Boutons à l’écran | PlayStation | Switch |
| Sauvegardes | Memory Card | Le dossier `mc0` de la carte microSD |
| Captures d’écran | Non | Oui, en appuyant sur les deux sticks |
| Joueurs | 1 ou 2 | 1 pour l’instant |
| Vibrations | Oui | Oui, désactivées tant qu’on ne les active pas dans les options du jeu |

## Commandes

| Switch | Action |
|---|---|
| Stick gauche ou croix | Tourner, et se déplacer dans les menus |
| B | Accélérer, et valider dans les menus |
| Y | Turbo au sol ; en l’air, styliser la figure |
| L, R, ZL, ZR | Figures en l’air, avec une direction |
| X | Revenir en arrière dans les menus |
| + | Pause |
| Appuyer sur les deux sticks | Enregistrer une capture dans `switch/freekstyle/capturas` |

## Options

Elles vont dans `switch/freekstyle/opciones.txt`, une par ligne. Aucune n’est nécessaire pour jouer.

| Option | Action |
|---|---|
| `FK_ASPECT=4:3` | Le format d’origine du téléviseur |
| `FK_ESCALA=2x2` | Résolution fixe en mode portable : `2x3`, `2x2`, `1x3`, `1x2` ou `0`, celle d’origine. Sans cette ligne, le portage la choisit selon la charge de la puce graphique |
| `FK_ESCALA_TV=2x3` | Pareil sur la station d’accueil, jusqu’à `3x4` |
| `FK_BOTONES=0` | Boutons PlayStation à l’écran |
| `FK_CPU_MHZ=0` | Laisse le processeur à la vitesse du système. Le portage le monte à 1785 MHz tant que le jeu est ouvert, puis le rétablit à la fermeture |
| `FK_GPU_MHZ=0` | Pareil pour la puce graphique, que le portage maintient à 460 MHz ou plus |

La liste complète, avec les options de débogage, est dans [`documentacion/TECNICO.md`](documentacion/TECNICO.md) (en espagnol).

## Ce que contient le dossier

| Fichier | Ce que c’est |
|---|---|
| `freekstyle.nro` | Le portage |
| `SLES_507.53` | L’exécutable du jeu, tiré de votre disque |
| `FREEKDAT.PS2`, `SXDATA/` | Pistes, pilotes, musique et vidéos, tirés de votre disque |
| `MODULES/` | Les modules de son et de manettes de la PS2, tirés de votre disque |
| `opciones.txt` | Les options |
| `mc0/` | Vos sauvegardes |
| `capturas/` | Vos captures |
| `logs/` | Le journal de chaque partie, avec sa date et son heure dans le nom. Joignez celui de la partie concernée si vous signalez un problème |

## Comment c’est fait

Ce n’est pas un émulateur. Le programme du jeu est traduit en C++ à l’avance, une seule fois, puis compilé pour le processeur de la Switch. Ce que des puces séparées faisaient sur la PS2, c’est le portage qui s’en charge.

| Élément de la PS2 | Ce qu’en fait le portage |
|---|---|
| Processeur principal | Les 3 692 fonctions du jeu deviennent environ 1,47 million de lignes de C++ grâce à [PS2Recomp](https://github.com/ran-j/PS2Recomp). Elles sont tirées de l’exécutable de votre disque et ne sont jamais publiées |
| Unités vectorielles | Les petits programmes qui placent chaque sommet de la piste et animent les pilotes sont aussi traduits en C++ |
| Puce graphique | Le portage reçoit les mêmes ordres de dessin et les exécute avec la puce graphique de la Switch, en plus haute résolution |
| Puce sonore | Elle est émulée en entier, avec ses 48 voix et sa réverbération, et fait tourner les modules sonores de votre disque |
| Décodeur vidéo | Il est réécrit pour la Switch. Pendant une vidéo, le jeu suit l’horloge réelle, et le son ne se coupe pas |
| Bibliothèques de Sony | 181 fonctions du kit de développement PS2 contenues dans le jeu sont remplacées par du code écrit pour le portage |

Chaque partie a son cœur : le code du jeu et le processeur d’entrées-sorties sur le premier, l’unité vectorielle 1 sur le deuxième et les graphismes sur le troisième. La Switch laisse aux jeux trois de ses quatre cœurs.

### Comment il a atteint 50 images par seconde

En octobre, une course tournait sur la Switch à 12–18 images par seconde. En décembre, elle a atteint les 50, avec une meilleure résolution. Chaque gain de vitesse est comparé à la version lente et exacte avant d’être retenu.

- Les boucles de l’unité vectorielle sont traduites en blocs entiers, avec leurs temps déjà résolus.
- Chaque sommet est converti une seule fois et arrive au GPU en blocs déjà prêts.
- Chaque type de dessin a son shader sur mesure, au lieu d’un seul qui vérifie tout à chaque point.
- La résolution monte ou descend toute seule, selon le temps que le GPU met pour chaque image.
- Lire la profondeur de l’image n’arrête plus le GPU.

Quand l’image est agrandie, une couleur peut différer de la version exacte d’un ou deux niveaux sur 255. À la résolution d’origine, ce sont les programmes exacts qui servent.

## L’image est bizarre, ou le jeu se ferme

Ouvrez une [issue sur GitHub](https://github.com/AlexMonroy69/Freekstyle-NX/issues) et joignez le journal de cette partie. Les journaux sont dans `switch/freekstyle/logs`, et chacun porte la date et l’heure auxquelles vous avez ouvert le jeu. S’il y a un autre fichier du même nom qui finit par `-fallo.txt`, joignez-le aussi. Précisez la piste, et si vous étiez en mode portable ou sur la station d’accueil.

## Le compiler vous-même

Il faut Linux (ou WSL2) avec `git`, `cmake` 3.21 ou plus récent, `ninja`, `g++` 13 ou plus récent et les paquets de développement X11 et OpenGL.

```bash
git clone https://github.com/AlexMonroy69/Freekstyle-NX.git
cd Freekstyle-NX

# Version PC. Le dossier est celui qui contient les fichiers de votre disque :
# SLES_507.53, FREEKDAT.PS2, MODULES et SXDATA
./build.sh /chemin/du/disque
./jugar.sh

# Version Switch, après build.sh. Il faut devkitPro avec
# switch-dev switch-sdl2 switch-mesa switch-glad switch-cmake
./build-switch.sh /chemin/de/la/microsd
```

`build.sh` télécharge une version fixe de PS2Recomp, applique les correctifs de `runtime-patches/`, traduit votre exécutable et compile le résultat. La première compilation complète prend environ une demi-heure avec deux cœurs.

| Chemin | Contenu |
|---|---|
| `recomp/` | Configuration du traducteur : carte des fonctions, sauts indirects et fonctions de la bibliothèque de Sony |
| `runtime-patches/` | Toutes les modifications apportées au runtime de PS2Recomp |
| `tools/` | Bancs d’essai, profileurs et désassembleurs |
| `docs/` | La page web |
| `documentacion/` | Notes techniques, en espagnol |

### Traduire la page

Chaque langue est un fichier de `docs/idiomas/`. Pour en ajouter une, copiez l’un d’eux, traduisez ses textes sans toucher aux clés, puis ajoutez son code à la liste et aux boutons au début de `docs/index.html`. Les corrections des langues existantes sont aussi les bienvenues.

## Licence et mentions légales

Le code de ce dépôt est un logiciel libre sous **[licence publique générale GNU, version 3](LICENSE)**.

**Cette licence couvre uniquement le code source propre à ce projet et ses modifications du runtime de PS2Recomp.** Les fichiers, le code, la musique, les vidéos, les graphismes et les marques du jeu d’origine restent la propriété d’**Electronic Arts** et de **Page 44 Studios**. Rien de tout cela n’est inclus ni distribué ici, et chaque utilisateur doit fournir sa propre copie légale du jeu.

L’exécutable du portage contient le code traduit du jeu ; il est donc publié verrouillé par une clé calculée à partir de l’exécutable de votre propre disque. Sans le disque, il est impossible de l’ouvrir.

C’est un projet de fan, à but non lucratif. Il n’a aucun lien avec Electronic Arts, Page 44 Studios, Sony ou Nintendo, ni leur soutien. Freekstyle et EA SPORTS BIG sont des marques d’Electronic Arts ; PlayStation est une marque de Sony ; Nintendo Switch est une marque de Nintendo.

## Crédits

Créé par **Alex Monroy**. Suivez le projet sur **[TikTok, @alex_monroy699](https://www.tiktok.com/@alex_monroy699)**.

Il s’appuie sur [PS2Recomp](https://github.com/ran-j/PS2Recomp), de ran-j et ses contributeurs (GPL-3.0), [raylib](https://github.com/raysan5/raylib), [SDL2](https://github.com/libsdl-org/SDL), [sse2neon](https://github.com/DLTcollab/sse2neon), [Mesa](https://www.mesa3d.org/) et devkitA64 et libnx, de [devkitPro](https://devkitpro.org/). La page utilise la police [Archivo](https://github.com/Omnibus-Type/Archivo). Le logo et les titres utilisent Filo NX, taillée dans Archivo pour ce projet (les deux sous OFL).
