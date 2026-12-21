# Smash Makers Studio

**Créateur : Cédric Boboch.** Logiciel Windows (PowerShell) qui règle, teste et compile les firmwares de Smash Makers. Ce dossier contient **toutes les sources** du projet :

- `SKR/` : jeu de la carte **SKR Mini E3 V3** (PlatformIO, STM32G0). Environnement du jeu : `skr_smash`.
- `ESP32/` : affichage et son de la carte **Waveshare ESP32-S3 RGB Matrix** (PlatformIO). Environnement : `waveshare_game` (ou `waveshare_game_sd` pour la mise à jour par carte SD).
- `SmashMakersStudio.ps1`, `langues/` (10 langues), `Lancer_SmashMakersStudio.vbs`, `logo_arcade_makers.ico` : le Studio. Mode d'emploi dans [LISEZMOI.txt](LISEZMOI.txt).
- `SmashMakersStudio.iss` : script Inno Setup de l'installateur Windows (`Compiler_Installateur.bat` le compile dans `Sorties/Installateur/`).

## Installer et lancer

**Le plus simple** : télécharger `SmashMakersStudio_Setup_2026.12.21.exe` dans les [Releases](https://github.com/Boboch49/Smash-Makers/releases) et le lancer. L'installateur propose 10 langues, installe le Studio avec les sources SKR / ESP32, crée un raccourci (icône Arcade Makers) et règle le Studio dans la langue choisie.

Depuis les sources : double-clic sur `Lancer_SmashMakersStudio.vbs` (sans fenêtre noire) ou `Lancer_Studio.bat`. Au premier lancement, PlatformIO est installé si besoin (Internet requis). Les réglages sont enregistrés dans `studio_reglages.json` et les firmwares compilés dans `Sorties/`.

## Onglets

- **Tableau de bord** (en direct) : un seul port COM pour toute l'application, choisi en haut (carte SKR détectée automatiquement) ; état de la SKR et de l'ESP32, référence HOME, pause / reprise, défauts. Les états sont écrits en texte et en symboles (✓ / ✗ / ⚠), pas seulement en couleur.
- **Mécanique et moteurs**
  - *Réglages SKR* : six cartes (codeurs et menu, courses et sécurité du terrain, règles du jeu et raquettes, vitesses et accélérations, moteurs TMC et StallGuard, intelligence artificielle Easy / Medium / Hard), avec une bulle d'aide « i » sur les réglages sensibles.
  - *Calibration codeurs* : sens et sensibilité en temps réel.
  - *Test course* : mesure la course réelle de chaque axe, de la butée MIN à la butée MAX (StallGuard), et la recopie dans Réglages SKR en un clic. Réglage **en direct** du placement balle / raquette devant J1 ou J2.
  - *Plan du terrain* : cotes du terrain visible, du contour LED, des bandes blanches à découper en vinyle et marge avec la fenêtre du meuble (calcul seul, rien n'est envoyé à la carte).
- **LED et son**
  - *Thèmes et effets* : pour Smash Makers, Smash Hockey et Strange Makers, fond (thème d'origine, couleur fixe, respiration, vague, arc-en-ciel), couleurs des frappes J1 / J2 et des rebonds, effet à chaque frappe (vague Smash Makers qui passe les coins, flash, éclat), durée et effet des points.
  - *Bandeaux LED* : position, nombre de LED et sens de branchement de chacun des 4 bandeaux, test bandeau par bandeau (enregistrement automatique).
  - *Banc de test* : en direct par USB, table en PAUSE : simulation des effets du jeu, intensité, flashs d'impact réglables et rebond en boucle, validation de l'effet pour le jeu choisi.
  - *Son / ESP32* : volumes.
- **Diagnostic et compilation**
  - *Jeu final* : jeu SKR (`skr_smash`), firmware ESP32 (upload USB ou variante mise à jour par carte SD), firmware FILM IA contre IA (`skr_film`), copie automatique du `.bin` sur la carte SD, console de compilation et panneau d'erreurs (double-clic = fichier à la bonne ligne).
  - *Mode debug* : console série en direct pendant le jeu (lecture seule, défauts en rouge), envoi de commandes, export du journal.

La langue se change à tout moment en haut à droite de la fenêtre.

Après une modification des réglages ou des LED, recompiler le jeu depuis « Jeu final ».

## Effet de point

Quand une raquette est ratée, la balle file jusqu'au fond du terrain derrière la raquette, reste posée un instant, puis revient devant la raquette qui sert. Si le raté est certain avant même que la balle commence à freiner, elle passe la raquette sans s'arrêter sur la ligne de frappe. Les raquettes s'arrêtent net. Par sécurité, la sortie n'a lieu que si la balle ne peut pas toucher le flanc d'une raquette ; sinon la balle reste sur la ligne. Plus il y a de place entre la ligne de frappe et les butées Y, plus l'effet est visible (régler alors le recul J1 / J2 de la même valeur et mesurer la course Y dans *Test course*).

## Difficulté au menu

En solo contre l'IA, après le choix SOLO J1 / SOLO J2, l'afficheur propose **EASY / MEDIUM / HARD** : le joueur tourne son codeur (ou MODE) pour changer de niveau, puis appuie sur son bouton pour lancer la partie. Nécessite le jeu SKR **et** le firmware ESP32 à jour (le niveau passe dans la liaison entre les deux cartes).

## Centre réel du terrain

Le centre de la balle sur Y est le milieu des deux lignes de frappe : course / 2 + (recul J1 − recul J2) / 2. Il sert au centrage après le HOME, au retour au centre et aux tests.

## Firmware SKR

- **Comptage direct 1/8** : chaque impulsion fait avancer l'axe de 2 pas 1/16 ; l'interruption moteurs tourne à 26 kHz (jusqu'à 51 000 pas/s), en RAM, compilation en -O2.
- En partie (onglet Mode debug, ligne `VIVANT`) : interruption moteurs environ 30 % du processeur, plus long blocage de la boucle principale environ 6 ms.

## Valeurs de référence

Raquettes X/E0 et balle Y/Z à **60 cm/s (48 000 pas/s)** en 1/8 SpreadCycle, comptage direct à 26 kHz, accélération de la balle **7,5 m/s²** (rebonds arrondis sur 17 mm), courants X/Y/E0 1000 mA et Z 2000 mA (pont à deux moteurs).

Code sous licence PolyForm Noncommercial 1.0.0 (usage non commercial). © 2026 Cédric Boboch.
