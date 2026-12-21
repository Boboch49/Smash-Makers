# 🎮 Smash-Makers

**Un jeu d'arcade électromécanique imaginé par un grand enfant… qui a grandi sans perdre l'envie de jouer.** ❤️

**Projet — 18 novembre 2026** · *Prototype en développement*

**Créateur, concepteur et développeur : Cédric Boboch**

> ⬇️ **Installer Smash Makers Studio en 1 clic (Windows)** : téléchargez `SmashMakersStudio_Setup_2026.12.21.exe` dans la section [**Releases**](https://github.com/Boboch49/Smash-Makers/releases) de ce dépôt, puis lancez-le. L'installateur propose **10 langues** (français, anglais, espagnol, allemand, italien, portugais, néerlandais, polonais, turc, russe) et installe tout le Studio avec les sources SKR et ESP32 prêtes à compiler.

**Communauté Facebook :** [Rejoindre le groupe Arcade Makers](https://www.facebook.com/groups/1484894498495619)

Smash-Makers mêle la passion du jeu d'arcade, la mécanique motorisée, l'impression 3D, l'électronique et les animations LED. Deux raquettes mobiles, une balle guidée, des moteurs pas à pas et deux matrices RGB transforment une idée de gamin en machine bien réelle.

> 🔓 **Le code source et les firmwares de l'ESP32-S3 sont partagés.** **Le code source du jeu de la carte SKR Mini E3 V3 est aussi partagé.** Toutes les sources (ESP32-S3 et SKR) sont réunies dans le logiciel [**Smash Makers Studio**](outils/Smash_Makers_Studio/), qui les compile et prépare les firmwares.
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

🎥 **Partie IA contre IA** (partie rapide en 2 points, rebonds arrondis à 50 cm/s), filmée le 10/12/2026 sur la mécanique, sans le meuble : [voir la vidéo plus bas](#️-principe-mécanique) ou [télécharger le fichier (54 s)](media/videos/Smash_Makers_IA_contre_IA_2026-12-10.mp4)

### 2. Smash Hockey — Match chronométré

![Smash Hockey V15](media/animations/02_smash_hockey_v15.gif)

🎥 Smash Hockey, filmé sur la matrice LED :

https://github.com/user-attachments/assets/0019db14-9e8d-4878-83f0-d3cd28cd84c9

Une ambiance hockey avec un **chrono de 3 minutes** par défaut (réglable dans le Studio, affiché sur la matrice, qui tourne aussi quand la balle n'est pas lancée), un **but au centre** de largeur réglable, engagements, tirs, parades, scores et animations des personnages.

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

Smash-Makers est un jeu d'arcade électromécanique avec des raquettes et une balle pilotées par des moteurs. **Cédric Boboch indique avoir entièrement repris et redessiné la conception mécanique actuelle de A à Z.** Les plans mécaniques détaillés de cette version ne sont pas encore tous remis en ligne ; les pièces du système magnétique (raquettes et balle) sont publiées, à valider par essai.

### 🧲 Système magnétique (29/11/2026)

Les raquettes et la balle glissent **sur une plaque d'aluminium composite de 3 mm** (validée par Márk Polák, à la place du verre de 4 mm) et sont entraînées par des **aimants néodyme placés dessous**, qui s'attirent à travers la plaque.

| Côté | Aimants | Poche |
|---|---|---|
| Raquettes (par côté de table) | 2 × bloc 15×8×5 mm dans le porte-aimant (AM18/AM20) + 2 dans la raquette (AM19/AM21), côte à côte, **pôles alternés** → 8 au total | 30,4 × 8,3 mm |
| Balle | 4 × bloc 8×8×4 mm en damier 2×2 dans le coulisseau (AM24) + 4 dans la balle (AM22), pôles alternés → 8 au total | 16,4 × 16,4 × 4,2 mm |

Côté plaque : feutre adhésif de 1 mm ou ruban PTFE de 0,13 mm. Calcul simplifié fait avec l'ancien verre de 4 mm (entrefer ≈ 8 mm) : environ 7,4 N d'attraction par raquette et 3,8 N pour la balle ; avec la plaque de 3 mm, l'entrefer diminue d'environ 1 mm et l'attraction est un peu plus forte.

### Références et où acheter les aimants

| Usage | Aimant | Quantité | Où acheter | Prix indicatif |
|---|---|---|---|---|
| Raquettes | Bloc néodyme **15×8×5 mm**, 4,1 kg annoncés (réf. 123-magnet « bloc15x8x5 ») | 8 mini, 10-12 conseillés | [123-magnet.com](https://www.123-magnet.com/produit/aimant-neodyme-bloc-15x8x5mm-puissance-4-1kg/) | 0,85 € HT / pièce (de 5 à 29) |
| Balle | Bloc néodyme **8×8×4 mm**, N45, 1,5 kg annoncés (réf. 123-magnet « bloc8x8x4 ») | 4 mini, 10 conseillés | [123-magnet.com](https://www.123-magnet.com/produit/aimant-neodyme-bloc-8x8x4mm-puissance-1-5kg/) | 0,49 € HT / pièce (de 10 à 39) |

Prix relevés le 29/11/2026, susceptibles de changer.

**À vérifier avant de commander ou de coller** : grade (la page du 15×8×5 ne le précise pas), sens d'aimantation dans l'épaisseur, tolérance. Pour le reste : feutre de laine adhésif de 1 mm et/ou ruban PTFE sur fibre de verre 25 mm × 10 m, 0,13 mm.

> ⚠️ **À valider** : pièces modélisées mais pas encore imprimées ni essayées ; grade et sens d'aimantation des blocs à confirmer, test de traction à faire avant collage.

![Poches des raquettes](mecanique/aimants-neodyme/images/raquettes_poches_2x15x8x5.png)

![Cavités de la balle](mecanique/aimants-neodyme/images/balle_cavites_4x8x8x4.png)

### Variante conseillée par Márk Polák

Márk Polák (qui a aidé pour le code de trajectoire) utilise sur sa table un principe différent : **un gros aimant dessous, un aimant fin dessus**.

| Emplacement | Aimant | Grade |
|---|---|---|
| Sous la surface de jeu (chariot) | **10 × 10 × 10 mm** | N38 |
| Sur la surface de jeu (balle) | **10 × 10 × 2 mm** | N38 |

Ses explications : les éléments du dessus doivent rester **légers** ; il utilise du N38 parce que le N52 n'était pas disponible dans ces dimensions.

Intérêt : la force d'attraction vient surtout du gros aimant du dessous, ce qui permet un aimant fin et léger dans la balle (moins d'inertie dans les rebonds et les accélérations, moins de frottement). Non encore essayé sur Smash Makers : test de traction à l'entrefer réel avant de coller.

➡️ [Fichiers STEP/STL, images et détails](mecanique/aimants-neodyme/)

**Meuble :** la table basse en MDF est usinée à la CNC. Schémas cotés, liste de coupe, notice de montage, plans de perçage, macro FreeCAD, fichiers DXF et STL du boîtier de l'écran sont dans [`meuble-table-basse/`](meuble-table-basse/) (pas encore fabriquée ; points à confirmer listés dans le dossier).

**Moteurs :** les moteurs pas à pas sont des NEMA de référence **42SHD0801-25B**. Caractéristiques indiquées par le fabricant (Casun, moteur pas à pas hybride 42SHD0801-25B) :

| Caractéristique | Valeur |
|---|---|
| Angle de pas | 1,8° |
| Nombre de phases | 2 |
| Tension nominale | 2,7 V DC |
| Courant nominal | 1,5 A |
| Résistance par phase | 1,8 Ω ±10 % |
| Inductance par phase | 3,2 mH ±20 % |
| Couple de maintien | 600 mN·m |
| Couple de détente | 20 mN·m |
| Inertie du rotor | 102 g·cm² |
| Masse | 0,45 kg |
| Résistance d'isolement | 100 MΩ min. (500 V DC) |
| Classe d'isolation | Classe B |

🎥 **Partie IA contre IA sur la mécanique** (54 s, 10/12/2026) : le châssis sans le meuble, les raquettes et la balle à **50 cm/s** avec les **rebonds arrondis** (5 m/s²), l'afficheur LED et le son. Partie rapide en 2 points avec le firmware de démonstration `skr_film`.

https://github.com/user-attachments/assets/851dd8ce-2bb9-41d3-9e59-05efdbf1923e

## 🪑 Meuble table basse

Une table basse en MDF noir de 1320 × 842 × 540 mm accueille la mécanique, à la manière des tables de jeu de salon. Une caisse intérieure tient debout toute seule et les deux grands côtés se boulonnent dessus avec 8 vis chacun. L'écran LED est logé à fleur dans un grand côté et se relève à 45° pour jouer, sur des rosaces à crans imprimées en 3D. Un ruban LED derrière un diffuseur dépoli entoure le terrain, et des caches articulés ferment les commandes aux deux bouts.

![La table dans un salon, écran relevé pour jouer](meuble-table-basse/images/table_dans_le_salon.jpg)

![Table avec l'écran rangé, puis relevé à 45°](meuble-table-basse/images/table_matrice_rangee_et_relevee.jpg)

*Images de synthèse générées avec l'aide de l'IA à partir des plans : la table n'est pas encore fabriquée.*

| Vue de dessus cotée | Coupe transversale |
|---|---|
| ![Vue de dessus cotée](meuble-table-basse/plans/01_vue_de_dessus.png) | ![Coupe transversale](meuble-table-basse/plans/02_coupe_transversale.png) |

| Vue éclatée du meuble | Boîtier de l'écran |
|---|---|
| ![Vue éclatée du meuble](meuble-table-basse/fabrication/vue_eclatee.png) | ![Boîtier de l'écran](meuble-table-basse/fabrication/boitier_matrice.png) |

➡️ [Dossier du meuble](meuble-table-basse/)

📋 **Nomenclature du matériel** (électronique, moteurs, châssis, visserie, plateau, aimants, éclairage) : [documentation/NOMENCLATURE.md](documentation/NOMENCLATURE.md) — version Word modifiable : [Nomenclature_Smash_Makers.docx](documentation/Nomenclature_Smash_Makers.docx).

## 🌈 Matrices LED et électronique

- **Deux matrices LED HUB75 P2.5 de 64 × 32**, disposées horizontalement : affichage **128 × 32 pixels**.
- **BTT SKR Mini E3 V3** pour la commande mécanique.
  - Microcontrôleur : **STM32G0B1RET6** (ARM Cortex-M0+, famille STM32G0), selon le fabricant BIGTREETECH. Certains revendeurs indiquent aussi des cartes livrées avec un STM32G0B0RET6 : vérifie la référence inscrite sur ta puce avant de flasher.
  - Driver moteur : TMC2209 intégré (mode UART).
- **Waveshare ESP32-S3 RGB Matrix** pour les animations, l'audio, le menu, les règles et l'IA.
- Communication entre les deux cartes par liaison série **UART à 921 600 bauds** (voir [la refonte du 17/12/2026](#-liaison-skr--esp32-s3--refonte-du-17122026)).
- **Carte fille EXP1** : V12 traversante montée et validée le 04/12/2026, V13 validée le 11/12/2026 (voir plus bas).

### Bibliothèques et composants logiciels utilisés

- **PlatformIO**, plateforme `espressif32` 6.12.0 (Espressif), framework **Arduino**, carte `esp32-s3-devkitc-1`.
- **ESP32 HUB75 LED MATRIX PANEL DMA Display** 3.0.12 (mrfaptastic) : pilotage des matrices HUB75.
- **Adafruit GFX Library** 1.12.1 : dessin et texte sur les matrices.
- **FreeRTOS** et pilotes **ESP-IDF** (I2S, SD_MMC, Wi-Fi/Bluetooth coupés) fournis avec le cœur Arduino ESP32.
- **ES8311** : codec audio de la carte Waveshare.
- **SKR Mini E3 V3** : cœur **Arduino STM32** (STMicroelectronics), variante `SKR_MINI_E3_V3`, drivers **TMC2209** en UART.

Ces bibliothèques conservent leurs propres licences, indépendantes de celles du projet.

## 📚 Documentation et partage

- [Notice complète (PDF, 52 pages, 29/11/2026)](documentation/Notice_complete_Smash_Makers_2026-11-29.pdf)
- [Histoire du projet](documentation/LE_GRAND_ENFANT_DERRIERE_SMASH_MAKERS.md)
- [État du projet et matériel](documentation/PRESENTATION_V15.md)
- [Règles de partage et fichiers exclus](documentation/CONTENU_ET_EXCLUSIONS.md)
- [Droits et précautions](documentation/DROITS_ET_PRECAUTIONS.md)
- [Auteur et crédits](AUTEUR_ET_CREDITS.md)

Les **trois GIF de démonstration**, la vidéo de l'horloge, les aperçus électroniques et les fichiers de fabrication des cartes filles V12 et V13 sont accessibles ici. Les plans de la version mécanique actuelle restent à remettre en ligne après vérification des fichiers.

## 📐 Carte fille EXP1 V13 (traversante, 1 couche — 11/12/2026)

Évolution de la V12 : même schéma, même taille (95,25 × 50,8 mm) et mêmes trous de fixation.
- **Borniers à vis** pour les deux encodeurs (2 borniers 2 points pas 5,00 mm par encodeur, avec un espace pour le montage) et pour l'alimentation de l'ESP32, tous **côte à côte sur le bord du haut**, fils vers l'extérieur.
- Connecteur **EXP1 descendu de 3 mm** pour libérer le centre ; **C4 dégagé** du corps de EXP1 ; trous du **bouton RESET agrandis** (1,2 mm).
- Pistes 5V / GND à **1 mm**, **remplissage de masse** sur la couche cuivre (pastilles GND à rayons pour la soudure).

✅ **Validée le 11/12/2026.**
- [Dossier de la carte EXP1 V13 THT](electronique/carte-fille-exp1-v13-tht/)
- [Archive Gerber V13](electronique/carte-fille-exp1-v13-tht/CARTE_EXP1_V13_THT_GERBER.zip)
- [Fichier KiCad V13](electronique/carte-fille-exp1-v13-tht/CARTE_EXP1_V13_THT.kicad_pcb)

![Implantation de la carte fille EXP1 V13](electronique/carte-fille-exp1-v13-tht/01_Implantation_V13.png)

*V13 : une couche de cuivre (dessous) avec remplissage de masse, sérigraphie blanche, vue du dessus.*

## 📐 Fichiers de la carte fille V12 (traversante, 1 couche — 28/11/2026)

Commandée chez JLCPCB, **montée et validée le 04/12/2026** (version utilisée actuellement).
- [Dossier de la carte EXP1 V12 THT](electronique/carte-fille-exp1-v12-tht/)
- [Archive Gerber V12](electronique/carte-fille-exp1-v12-tht/CARTE_EXP1_V12_THT_GERBER.zip)
- [Fichier KiCad V12](electronique/carte-fille-exp1-v12-tht/CARTE_EXP1_V12_THT.kicad_pcb)

![Carte fille EXP1 V12 avec composants (rendu, vue du dessus)](electronique/carte-fille-exp1-v12-tht/02_PCB_avec_composants.png)

*Carte fille EXP1 V12, rendu avec les composants traversants (vue du dessus).*

![Implantation de la carte fille EXP1 V12](electronique/carte-fille-exp1-v12-tht/01_Implantation.png)

*Plan d'implantation : une couche de cuivre (rouge), sérigraphie blanche, vue du dessus.*

Les autres médias et les fichiers STEP/STL de la version mécanique actuelle ne sont pas tous publiés. **Le code de l'ESP32-S3 et celui de la SKR Mini E3 V3 sont publics, dans le dossier [`outils/Smash_Makers_Studio/`](outils/Smash_Makers_Studio/).**

## 🧠 ESP32-S3 — code source et firmware V15

**Créateur : Cédric Boboch.** Le programme du contrôleur **Waveshare ESP32-S3 RGB Matrix** gère l'affichage LED HUB75, les animations et la partie audio.

- [Documentation ESP32-S3 et instructions de compilation](ESP32/README.md)
- [Projet PlatformIO et fichiers source ESP32-S3 (dans le Studio)](outils/Smash_Makers_Studio/ESP32/)
- [Carte microSD des trois thèmes (partielle : animations, structure et sons HOCKEY ; sans sons ni intro Strange)](ESP32/carte-sd/)

Code sous licence PolyForm Noncommercial 1.0.0 (usage non commercial). Les ressources audio et graphiques de tiers gardent leurs propres droits, y compris lorsqu'elles sont intégrées dans un fichier source ESP32.

**Aucun firmware précompilé n'est fourni** : le firmware ESP32-S3 se compile et se téléverse depuis le Studio (premier flash par USB, ensuite mise à jour possible par carte SD).

**Précaution :** images prévues exclusivement pour la carte ESP32-S3 indiquée dans la documentation. Vérifier la version du matériel et sauvegarder les données avant flashage. La présence d'un firmware ne prouve pas qu'il a été testé sur le matériel réel.

## 🎛️ SKR Mini E3 V3 — code source et firmware du jeu

- **Sources PlatformIO complètes** : [outils/Smash_Makers_Studio/SKR/](outils/Smash_Makers_Studio/SKR/) — `platformio.ini`, carte `skr_mini_e3_v3`, variante `SKR_MINI_E3_V3`, scripts de compilation et code du jeu (`src/`). Environnement principal : `pio run -e skr_smash` (ou bouton « Jeu final » du Studio).
- **Mouvement** : raquettes et balle validées à **60 cm/s**, accélération de la balle **7,5 m/s²**, **rebonds arrondis** (chaque axe freine puis repart, plus aucun demi-tour instantané), comptage direct 1/8 avec l'interruption moteurs en RAM : **29–34 %** du processeur au lieu de 66–73 % au départ (graphique ci-dessous).
- **Depuis le 17/12/2026** : la SKR est le contrôleur temps réel (moteurs, codeurs, sécurités, homing, watchdog) ; menu, règles, scores, IA et préparation des rebonds sont sur l'ESP32-S3 (voir la section suivante).
- **Firmware du jeu** : aucun firmware précompilé ; le Studio compile le `.bin` (famille **STM32G0**) et le copie sur la carte SD de la SKR.
- Notes de développement : [correctif encodeur](outils/Smash_Makers_Studio/SKR/CORRECTIF_ENCODEUR.md), [homing au démarrage](outils/Smash_Makers_Studio/SKR/HOMING_AU_DEMARRAGE.md), [banc J1 contre IA](outils/Smash_Makers_Studio/SKR/BANC_J1_CONTRE_IA.md), [profil mécanique](outils/Smash_Makers_Studio/SKR/PROFIL_MECANIQUE.md).

![Charge du processeur de la SKR, du départ des essais à maintenant](media/images/Comparaison_charge_processeur_SKR.png)

*Mesures pendant de vraies parties, ligne `VIVANT` de l'onglet Debug (11/12/2026). English version: [SKR_CPU_load_comparison.png](media/images/SKR_CPU_load_comparison.png).*

## 🔗 Liaison SKR ↔ ESP32-S3 — refonte du 17/12/2026

La SKR devient un contrôleur temps réel (moteurs, codeurs, sécurités) et l'ESP32-S3 porte le menu, les règles, les scores, l'IA et la préparation des rebonds. Six étapes, chacune validée sur la table avant la suivante :

| Étape | Contenu |
|---|---|
| 1 | Protocole commun `link_protocol.h` (CRC-16, numéro de séquence), **921 600 bauds**, réception DMA circulaire sur la SKR, tâche de liaison sur le cœur 1 de l'ESP32-S3 |
| 2 | Télémétrie SKR → ESP32 à **100 Hz** et événements (balle, boutons, défauts, HELLO), mesure de charge des deux cœurs |
| 3 | Battement de cœur toutes les 20 ms et **watchdog 150 ms** sur la SKR (freinage de la balle, raquettes figées, défaut « LIEN ESP32 ») |
| 4 | **IA des raquettes sur l'ESP32-S3** (consignes `AI_PADDLE`) |
| 5 | Menu, règles, scores, service, chrono HOCKEY et effets LED décidés par l'ESP32-S3 |
| 6 | **`ARM_IMPACT`** : loi de renvoi préparée avant l'arrivée de la balle, appliquée par la SKR au choc sans attente |

| Mesure | Avant | Après |
|---|---|---|
| Liaison | 115 200 bauds, trame d'état 9,4 ms | 921 600 bauds en DMA, 0,3 ms, **0 erreur CRC** |
| Renvoi de la balle au choc | ~15 ms si l'ESP32 décidait sans anticipation | **0 ms** (`ARM_IMPACT` pré-chargé, table de 17 points) |
| Cœur 0 de l'ESP32-S3 (matrice HUB75 + son) | — | 37 % |
| Cœur 1 de l'ESP32-S3 (jeu + IA + liaison) | — | **1 %** (99 % de marge) |

![Refonte de la liaison SKR / ESP32-S3 : latences et charge des cœurs](media/images/UART_offload_CPU_comparison.png)

*Mesures pendant de vraies parties, ligne `VIVANT` de l'onglet Debug (17/12/2026). English version: [UART_offload_CPU_comparison_EN.png](media/images/UART_offload_CPU_comparison_EN.png).*

## 🧰 Smash Makers Studio — outil de compilation et de mise à jour

Pour éviter d'installer PlatformIO et de taper des commandes, un outil Windows (PowerShell, pas d'installation) réunit réglages, compilation et mise à jour des deux cartes : [outils/Smash_Makers_Studio/](outils/Smash_Makers_Studio/).

- **Réglages SKR** : sensibilité des raquettes, vitesses, accélération, points par set, recul de la ligne de frappe J1 / J2, difficulté de l'IA (Easy / Medium / Hard, aussi choisie au menu avant chaque partie solo), retour de la balle, réactivité des raquettes — sans toucher au code.
- **Couleurs LED** : fond, couleurs des frappes et des rebonds, effets et durées pour Smash Makers, Smash Hockey et Strange Makers.
- **Debug** : console série en direct pendant le jeu (agrandissable), journal enregistré automatiquement.
- **Jeu final** : jeu SKR, firmware ESP32 et firmware FILM IA contre IA (partie en 3 points, choix du jeu).
- **ESP32-S3** : compilation et upload USB, avec une variante *mise à jour par carte SD* (voir ci-dessous).
- **Carte SD** : récupère les médias du jeu (dossier `carte_sd` local, sinon téléchargés depuis ce dépôt) et peut réécrire la SD automatiquement après chaque compilation ESP32 (option à cocher, réservée aux lecteurs amovibles).
- **Interface en 10 langues** (fr, en, es, de, it, pt, nl, pl, tr, ru).
- **Panneau d'erreurs** : repère les lignes en cause dans les messages du compilateur et propose une piste de correction.
- **Test course** : mesure de la course réelle de chaque axe (butée MIN → butée MAX) et report dans les réglages.
- **Onglets de test** : *Test vitesse* et *Test rebonds* (firmwares de test séparés, le jeu n'est pas modifié) pour mesurer la vitesse et l'accélération maximales de chaque axe avec contrôle des pas perdus.

⚠️ **Premier flash de l'ESP32-S3 obligatoire par USB.** La mise à jour par carte SD ne fait que remplacer le programme : elle suppose que la table de partitions (variante `waveshare_game_sd`) est déjà en place. Sur une carte neuve ou déjà flashée avec la variante USB normale, le premier flash doit passer par USB (bouton *Compiler et uploader* du Studio) ; ensuite seulement la mise à jour par SD peut être utilisée. Le Studio signale cette variante par un bandeau orange tant que la case correspondante est cochée.

L'outil ne fournit aucun firmware précompilé : il compile à partir des sources de ce dépôt, avec les mêmes réserves que les sections ci-dessus (pas de garantie de test sur le matériel réel). Code sous licence PolyForm Noncommercial 1.0.0.

## 📜 Licence

Projet partagé pour un **usage non commercial uniquement** : **toute vente est interdite sans accord écrit de l'auteur.**
- Cartes, plans, documentation et images : **CC BY-NC-SA 4.0**.
- Code ESP32-S3 et firmwares : **PolyForm Noncommercial 1.0.0**.

➡️ [Détails et textes complets des licences](LICENSE.md)

## ⚖️ Crédits et droits

**Smash-Makers est le projet de Cédric Boboch, inspiré du travail de Márk Polák.**

🙏 **Merci à Márk Polák** pour son aide sur le code de trajectoire ([projet ping](https://github.com/TheOnlyBeardedBeast/ping)) : son approche — chaque axe de la balle piloté séparément, avec des rebonds arrondis comme sur la table d'arcade Atari — a inspiré la trajectoire de la balle de Smash-Makers (rebonds arrondis, 10/12/2026).

**© 2026 Cédric Boboch — Création, conception et développement de Smash-Makers.** Ses créations originales sont partagées sous les licences non commerciales décrites dans [LICENSE.md](LICENSE.md). Les composants, musiques, personnages ou documents provenant de tiers conservent leurs licences et droits respectifs. Ce dépôt ne donne pas d'autorisation générale de redistribution d'œuvres tierces.

---

*« Imaginé avec un cœur d'enfant, construit avec des mains d'adulte, développé avec une passion sans limites. »* ❤️
