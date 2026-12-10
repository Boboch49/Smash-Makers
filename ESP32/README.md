# ESP32-S3 — Smash-Makers V15

**Créateur : Cédric Boboch · Projet : Smash-Makers V15**

Ce dossier est destiné **uniquement à la carte Waveshare ESP32-S3 RGB Matrix** (affichage et audio). **Les sources (ESP32-S3 et SKR) sont dans [Smash_Makers_Studio/](../outils/Smash_Makers_Studio/)** : le Studio les compile.

## Organisation

- [`../outils/Smash_Makers_Studio/ESP32/`](../outils/Smash_Makers_Studio/ESP32/) : projet PlatformIO ESP32-S3 actuel (`platformio.ini` et `src/`, ressources intégrées comprises).
- `carte-sd/` : structure de la carte microSD.

## Matériel

- Waveshare ESP32-S3 RGB Matrix, référence 34422, N32R16.
- Deux panneaux HUB75 P2.5 de 64 × 32 pixels, chaînés horizontalement pour une résolution 128 × 32.
- Audio via le codec ES8311, ressources multimédias supplémentaires sur microSD.
- Communication UART avec le contrôleur mécanique (protocole de synchronisation V15, version 9).

## Compilation

Le plus simple : bouton « Compiler le firmware ESP32 » du Studio. Sinon, ouvrir `outils/Smash_Makers_Studio/ESP32/` dans Visual Studio Code + PlatformIO, puis choisir l'environnement `waveshare_game`. Le fichier `platformio.ini` définit la version de la plateforme ESP32, le Framework Arduino, la mémoire PSRAM et les bibliothèques HUB75/Adafruit.

`platformio run -d ../outils/Smash_Makers_Studio/ESP32 -e waveshare_game`

Pour les variantes de diagnostic, voir les environnements secondaires dans `outils/Smash_Makers_Studio/ESP32/platformio.ini`.

## Installation (ESP32-S3 seulement)

**Attention :** un firmware incorrect ou une configuration flash incompatible peut rendre la carte temporairement inutilisable. Vérifier la référence du matériel, le port USB et les options du système avant toute opération.

Aucun firmware précompilé n'est fourni : compiler et téléverser depuis le Studio. **Premier flash obligatoire par USB** (bouton « Téléverser l'ESP32 »), ensuite mise à jour possible par carte SD (variante `waveshare_game_sd`, voir le [LISEZMOI du Studio](../outils/Smash_Makers_Studio/LISEZMOI.txt)). Ne jamais envoyer un firmware ESP32 sur la SKR.

Avant de flasher : débrancher la liaison UART vers la carte mécanique et sauvegarder les contenus nécessaires. La partie jeu intégrée utilise la **version 9 du protocole** : elle doit correspondre au logiciel déjà présent côté contrôleur mécanique, dont les sources sont dans `outils/Smash_Makers_Studio/SKR/`.

La structure de la carte microSD (trois thèmes) est publiée dans [carte-sd/](carte-sd/), **de façon partielle**. Le fonctionnement complet des modes Hockey et Strange requiert aussi des fichiers sur microSD, **non tous diffusés ici**, notamment parce que les droits de certains médias restent à confirmer. Sans la microSD correspondante, certaines séquences ne fonctionneront pas.

## Limites

Ce dossier ne contient plus que la documentation ESP32-S3 et la structure de la carte microSD ; sources et compilation : [outils/Smash_Makers_Studio/](../outils/Smash_Makers_Studio/).

© 2026 Cédric Boboch — parties originales Smash-Makers. Les bibliothèques et médias tiers restent soumis à leurs licences respectives.
