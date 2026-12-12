# Smash Makers Studio

**Créateur : Cédric Boboch.** Logiciel Windows (PowerShell) qui règle, teste et compile les firmwares de Smash Makers. Ce dossier contient **toutes les sources** du projet :

- `SKR/` : jeu de la carte **SKR Mini E3 V3** (PlatformIO, STM32G0). Environnement du jeu : `skr_smash`.
- `ESP32/` : affichage et son de la carte **Waveshare ESP32-S3 RGB Matrix** (PlatformIO). Environnement : `waveshare_game` (ou `waveshare_game_sd` pour la mise à jour par carte SD).
- `SmashMakersStudio.ps1`, `Lancer_Studio.bat`, `langues/` (10 langues) : le Studio. Mode d'emploi dans [LISEZMOI.txt](LISEZMOI.txt).

## Lancer

Double-clic sur `Lancer_Studio.bat`. Au premier lancement, PlatformIO est installé si besoin (Internet requis). Les réglages sont enregistrés dans `studio_reglages.json` (créé au premier lancement) et les firmwares compilés dans `Sorties/`.

## Onglets

- **Réglages SKR** : codeurs, vitesses (jusqu'à 50000 pas/s), longueurs de table, partie, courants, recul de la ligne de frappe J1 / J2, difficulté de l'IA proposée au menu (Easy / Medium / Hard : visée, temps de réaction et vitesse de la raquette), vitesse et accélération du retour de la balle après un point, accélération et réactivité des raquettes, recentrage des raquettes après un point (désactivable pour les essais).
- **Son / ESP32** : volumes.
- **Couleurs LED** : pour Smash Makers, Smash Hockey et Strange Makers, fond (thème d'origine, couleur fixe, respiration, vague), couleurs des frappes J1 / J2 et des rebonds, effet à chaque frappe (vague depuis l'impact, flash, éclat), durée, largeur et effet des points (dont un flash blanc de tout le contour). Le rebond sur un bord part de la vraie position de la balle.
- **Debug** : console série en direct avec la carte pendant le jeu, bouton « Agrandir la console », journal enregistré automatiquement dans `Sorties/journal_debug_<date>.txt`.
- **Calibration codeurs** : sens et sensibilité en temps réel.
- **Test vitesse** (firmware `skr_speed`) : vitesse maximale par axe avec contrôle des pas perdus.
- **Test rebonds** (firmware `skr_rebond`) : la balle rebondit sur Y et Z en même temps, chaque axe freinant puis repartant à sa propre accélération.
- **Test course** (firmware du jeu) : mesure la course réelle de chaque axe, de la butée MIN à la butée MAX (StallGuard), et la recopie dans Réglages SKR en un clic. Les raquettes vont d'abord au centre et le pont en butée basse, pour que la balle ne les croise jamais. Réglage du placement balle / raquette **en direct** : la balle se place devant J1 ou J2, le recul de chaque côté s'ajuste et la balle bouge tout de suite, puis les valeurs sont enregistrées dans Réglages SKR.
- **Jeu final** : jeu SKR (`skr_smash`), firmware ESP32, et firmware FILM IA contre IA (`skr_film`, partie en 3 points, choix du jeu).

Les firmwares de test ne modifient pas le jeu : après les essais, recompiler le jeu depuis l'onglet « Jeu final ».

## Effet de point

Quand une raquette est ratée, la balle file jusqu'au fond du terrain derrière la raquette, reste posée un instant, puis revient devant la raquette qui sert. Si le raté est certain avant même que la balle commence à freiner, elle passe la raquette sans s'arrêter sur la ligne de frappe. Les raquettes s'arrêtent net. Par sécurité, la sortie n'a lieu que si la balle ne peut pas toucher le flanc d'une raquette ; sinon la balle reste sur la ligne. Plus il y a de place entre la ligne de frappe et les butées Y, plus l'effet est visible (régler alors le recul J1 / J2 de la même valeur et mesurer la course Y dans *Test course*).

## Difficulté au menu

En solo contre l'IA, après le choix SOLO J1 / SOLO J2, l'afficheur propose **EASY / MEDIUM / HARD** : le joueur tourne son codeur (ou MODE) pour changer de niveau, puis appuie sur son bouton pour lancer la partie. Nécessite le jeu SKR **et** le firmware ESP32 à jour (le niveau passe dans la liaison entre les deux cartes).

## Centre réel du terrain

Le centre de la balle sur Y n'est plus le milieu de la course mais le milieu des deux lignes de frappe : course / 2 + (recul J1 − recul J2) / 2. Il sert au centrage après le HOME, au retour au centre et aux tests.

## Optimisations du firmware SKR (validées en jeu le 11/12/2026)

- **Comptage direct 1/8** : chaque impulsion fait avancer l'axe de 2 pas 1/16 ; l'interruption moteurs tourne à 26 kHz au lieu de 48 (jusqu'à 51 000 pas/s).
- **Interruption moteurs en RAM** et compilation en **-O2** au lieu de -Os.

Mesure en partie (onglet Debug, ligne `VIVANT`) : interruption moteurs 66–73 % → 29–34 % du processeur, boucle principale environ 20 fois plus rapide, plus long blocage 125 ms → 6 ms.

![Charge du processeur de la SKR](../../media/images/Comparaison_charge_processeur_SKR.png)

English version: [SKR_CPU_load_comparison.png](../../media/images/SKR_CPU_load_comparison.png)

## Valeurs validées (11/12/2026)

Raquettes X/E0 et balle Y/Z à **60 cm/s (48 000 pas/s)** en 1/8 SpreadCycle, comptage direct à 26 kHz, accélération de la balle **7,5 m/s²** (rebonds arrondis sur 17 mm), courants X/Y/E0 1000 mA et Z 2000 mA (pont à deux moteurs). Validé par les tests vitesse (verdict sur l'écart au contact de référence le plus proche) et une série de parties IA contre IA (interruption moteurs 28–38 % du processeur, 32 µs au plus).

Code sous licence PolyForm Noncommercial 1.0.0 (usage non commercial). © 2026 Cédric Boboch.
