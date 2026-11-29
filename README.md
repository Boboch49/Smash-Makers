# 🎮 Smash-Makers

**Un jeu d'arcade électromécanique imaginé par un grand enfant… qui a grandi sans perdre l'envie de jouer.** ❤️

**Projet V15 — 18 novembre 2026** · *Prototype en développement*

**Créateur, concepteur et développeur : Cédric Boboch**

**Communauté Facebook :** [Rejoindre le groupe Arcade Makers](https://www.facebook.com/groups/1484894498495619)

Smash-Makers mêle la passion du jeu d'arcade, la mécanique motorisée, l'impression 3D, l'électronique et les animations LED. Deux raquettes mobiles, une balle guidée, des moteurs pas à pas et deux matrices RGB transforment une idée de gamin en machine bien réelle.

> 🔓 **Le code source et les firmwares de l'ESP32-S3 sont partagés.** **Le code source et les configurations de compilation de la carte SKR Mini E3 V3 restent privés ; seul le firmware compilé du jeu est publié.**
>
> 🧪 **État du projet :** les validations logicielles documentées ne remplacent pas les essais physiques de la V15 complète.

## ❤️ L'histoire du grand enfant derrière la machine

Il paraît qu'en grandissant, on range ses jouets et on devient sérieux…

Eh bien, moi, j'ai dû rater cette étape ! 😁

Je suis adulte, avec les responsabilités qui vont avec. Mais au fond, je suis toujours ce gamin qui s'émerveillait devant les bornes d'arcade, qui voulait comprendre comment les choses fonctionnaient et qui rêvait de construire ses propres machines.

La différence, c'est qu'aujourd'hui, mes jouets ont changé : à la place des petites voitures, je m'amuse avec des moteurs, des courroies, des imprimantes 3D, des cartes électroniques et des matrices LED.

**Je ne me contente plus de jouer aux jeux des autres… je crée les miens !**

Un projet, ce sont des heures à imaginer, dessiner, assembler, tester, parfois recommencer. Et puis une animation s'allume, un mécanisme fonctionne enfin, et le sourire du gamin revient.

**Grandir, oui. Arrêter de rêver et de jouer ? Jamais !** ❤️

➡️ [Lire mon histoire complète](documentation/LE_GRAND_ENFANT_DERRIERE_SMASH_MAKERS.md)

## 🕹️ Trois univers de jeu

### 1. Smash Makers — Raquettes à sets

![Smash Makers V15](media/animations/01_smash_makers_v15.gif)

🎥 Smash Makers, filmé sur la matrice LED :

https://github.com/user-attachments/assets/94a830bf-5a0c-4d13-8850-92a795a30384

Le classique revisité en version mécanique :
- Parties à **11 points**, avec **2 points d'écart**.
- Victoire en **2 sets gagnants**.
- Jeu à un ou deux joueurs.

### 2. Smash Hockey — Match chronométré

![Smash Hockey V15](media/animations/02_smash_hockey_v15.gif)

🎥 Smash Hockey, filmé sur la matrice LED :

https://github.com/user-attachments/assets/0019db14-9e8d-4878-83f0-d3cd28cd84c9

Une ambiance hockey avec **3 minutes de temps de jeu actif**, engagements, tirs, parades, buts, scores et animations des personnages.

### 3. Strange Makers — Ambiance fantastique

Une introduction audiovisuelle d'environ **53,48 secondes**, une horloge et un événement qui provoque une **inversion des commandes pendant 8 secondes**.

![Strange Makers, horloge V15](media/animations/03_strange_makers_horloge_v15.gif)

🎥 Strange Makers, filmé sur la matrice LED (sans le son) :

https://github.com/user-attachments/assets/658b37fc-68d1-474a-ae61-25aba97bb145

[Aperçu vidéo de l'horloge sans musique](media/videos/Strange_Makers_Horloge_V15_sans_audio.mp4). Cet extrait ne montre pas l'introduction complète.

🎥 [Vidéo de la matrice LED Strange Makers sur Facebook](https://www.facebook.com/share/v/1HoWFxZcMD/).

Les trois univers disposent d'animations matricielles distinctes dans la V15, présentées ci-dessus en GIF et en vidéos filmées sur la matrice LED. Les vidéos de Smash Makers et de Smash Hockey sont publiées avec leur son d'origine (bips et effets sonores du jeu, sans musique). La vidéo de Strange Makers est publiée **sans le son** : **la bande-son d'origine de l'introduction n'est pas diffusée ici** (droits sur la musique et les personnages à vérifier).

> 🎞️ Les GIF sont des aperçus des ressources V15, générés à partir des fichiers. Les vidéos « filmé sur la matrice LED » sont de vraies prises de vue de la matrice physique.

## ⚙️ Principe mécanique

Smash-Makers est un jeu d'arcade électromécanique avec des raquettes et une balle pilotées par des moteurs. **Cédric Boboch indique avoir entièrement repris et redessiné la conception mécanique actuelle de A à Z.** Les plans mécaniques détaillés de cette version ne sont pas encore remis en ligne.

🎥 **Essai de la mécanique** (17 s) : le châssis, les moteurs pas à pas et le déplacement de la barre de raquette, **sans les matrices LED ni le jeu complet**.

https://github.com/user-attachments/assets/04fdd2c2-03a1-49e9-82ee-56790de7c4aa

## 🪑 Meuble table basse

Une table basse en MDF accueille la mécanique, à la manière des tables de jeu de salon. Elle a des pupitres à fleur aux deux bouts, et des caches les ferment pour qu'elle redevienne une table basse. Le dossier contient le plan coté, la macro FreeCAD, les DXF pour la CNC et l'imbrication sur plaques.

➡️ [Dossier du meuble](meuble-table-basse/)

## 🌈 Matrices LED et électronique

- **Deux matrices LED HUB75 P2.5 de 64 × 32**, disposées horizontalement : affichage **128 × 32 pixels**.
- **BTT SKR Mini E3 V3** pour la commande mécanique.
- **Waveshare ESP32-S3 RGB Matrix** pour les animations et l'audio.
- Communication entre les deux cartes par liaison série **UART**.
- **Carte fille EXP1 V12 THT** : version une couche à composants traversants (28 novembre 2026), commandée et pas encore testée.

## 📚 Documentation et partage

- [Histoire du projet](documentation/LE_GRAND_ENFANT_DERRIERE_SMASH_MAKERS.md)
- [État du projet et matériel](documentation/PRESENTATION_V15.md)
- [Règles de partage et fichiers exclus](documentation/CONTENU_ET_EXCLUSIONS.md)
- [Droits et précautions](documentation/DROITS_ET_PRECAUTIONS.md)
- [Auteur et crédits](AUTEUR_ET_CREDITS.md)

Les **trois GIF de démonstration**, la vidéo de l'horloge, les aperçus électroniques et les fichiers de fabrication de la carte fille V12 sont accessibles ici. Les plans de la version mécanique actuelle restent à remettre en ligne après vérification des fichiers.

## 📐 Fichiers de la carte fille V12 (traversante, 1 couche — 28/11/2026)

Commandée chez JLCPCB, **pas encore montée ni testée** ; vérifiée géométriquement mais pas avec le DRC officiel de KiCad.
- [Dossier de la carte EXP1 V12 THT](electronique/carte-fille-exp1-v12-tht/)
- [Archive Gerber V12](electronique/carte-fille-exp1-v12-tht/CARTE_EXP1_V12_THT_GERBER.zip)
- [Fichier KiCad V12](electronique/carte-fille-exp1-v12-tht/CARTE_EXP1_V12_THT.kicad_pcb)

Les autres médias et les fichiers STEP/STL de la version mécanique actuelle ne sont pas tous publiés. **Exception à la confidentialité du code : le dossier ESP32-S3 est public ; les sources SKR restent exclues.**

## 🧠 ESP32-S3 — code source et firmware V15

**Créateur : Cédric Boboch.** Le programme du contrôleur **Waveshare ESP32-S3 RGB Matrix** gère l'affichage LED HUB75, les animations et la partie audio.

- [Documentation ESP32-S3 et instructions de compilation](ESP32/README.md)
- [Projet PlatformIO et fichiers source (46 fichiers)](ESP32/source/)
- [Firmwares ESP32-S3 disponibles individuellement (5 fichiers)](ESP32/firmware/)
- [Télécharger le pack complet ESP32-S3 V15 (sources + firmwares)](ESP32/ESP32_V15_SOURCE_ET_FIRMWARE_SANS_SKR.zip)

Le pack contient le **projet ESP32 complet** (`platformio.ini` et sources C/C++) ainsi que **5 images de flashage ESP32-S3** : `flash_complete.bin`, `firmware.bin`, `bootloader.bin`, `partitions.bin` et `boot_app0.bin`. Les sources et les cinq images binaires sont aussi disponibles séparément dans les dossiers ci-dessus.

**Précaution :** images prévues exclusivement pour la carte ESP32-S3 indiquée dans la documentation. Vérifier la version du matériel et sauvegarder les données avant flashage. La présence d'un firmware ne prouve pas qu'il a été testé sur le matériel réel.

## 🔒 SKR Mini E3 V3 — firmware du jeu publié, sources privées

Le **firmware compilé du jeu pour la SKR Mini E3 V3** est disponible ici : [SKR/firmware/firmware.bin](SKR/firmware/firmware.bin). La **logique de commande mécanique SKR**, ses codes sources et ses configurations spécifiques **ne sont pas distribués**. Les mentions de SKR dans les sources ESP32 sont uniquement des références à la liaison UART et au protocole de communication : elles ne contiennent pas le programme SKR. La présence d'un firmware ne prouve pas qu'il a été testé sur le matériel réel.

Les ressources audio et graphiques provenant de tiers restent soumises à leurs propres droits, y compris lorsqu'elles sont intégrées dans un fichier source ESP32.

## 📜 Licence

Projet partagé pour un **usage non commercial uniquement** : **toute vente est interdite sans accord écrit de l'auteur.**
- Cartes, plans, documentation et images : **CC BY-NC-SA 4.0**.
- Code ESP32-S3 et firmwares : **PolyForm Noncommercial 1.0.0**.

➡️ [Détails et textes complets des licences](LICENSE.md)

## ⚖️ Crédits et droits

**Smash-Makers est le projet de Cédric Boboch.**

**© 2026 Cédric Boboch — Création, conception et développement de Smash-Makers.** Ses créations originales sont partagées sous les licences non commerciales décrites dans [LICENSE.md](LICENSE.md). Les composants, musiques, personnages ou documents provenant de tiers conservent leurs licences et droits respectifs. Ce dépôt ne donne pas d'autorisation générale de redistribution d'œuvres tierces.

---

*« Imaginé avec un cœur d'enfant, construit avec des mains d'adulte, développé avec une passion sans limites. »* ❤️
