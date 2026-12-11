# Smash Makers Studio

**Créateur : Cédric Boboch.** Logiciel Windows (PowerShell) qui règle, teste et compile les firmwares de Smash Makers. Ce dossier contient **toutes les sources** du projet :

- `SKR/` : jeu de la carte **SKR Mini E3 V3** (PlatformIO, STM32G0). Environnement du jeu : `skr_smash`.
- `ESP32/` : affichage et son de la carte **Waveshare ESP32-S3 RGB Matrix** (PlatformIO). Environnement : `waveshare_game` (ou `waveshare_game_sd` pour la mise à jour par carte SD).
- `SmashMakersStudio.ps1`, `Lancer_Studio.bat`, `langues/` (10 langues) : le Studio. Mode d'emploi dans [LISEZMOI.txt](LISEZMOI.txt).

## Lancer

Double-clic sur `Lancer_Studio.bat`. Au premier lancement, PlatformIO est installé si besoin (Internet requis). Les réglages sont enregistrés dans `studio_reglages.json` (créé au premier lancement) et les firmwares compilés dans `Sorties/`.

## Onglets

- **Réglages SKR** : codeurs, vitesses, longueurs de table, partie, courants. Case d'essai « moteur de pas 56 kHz » pour dépasser 47000 pas/s (jusqu'à 55000), à vérifier avec `ISR_CPU%` dans l'onglet Debug.
- **Son / ESP32** : volumes.
- **Couleurs LED** : pour Smash Makers, Smash Hockey et Strange Makers, fond (thème d'origine, couleur fixe, respiration, vague), couleurs des frappes J1 / J2 et des rebonds, effet à chaque frappe (vague depuis l'impact, flash, éclat), durée, largeur et effet des points. Le rebond sur un bord part de la vraie position de la balle.
- **Debug** : console série en direct avec la carte pendant le jeu, bouton « Agrandir la console ».
- **Calibration codeurs** : sens et sensibilité en temps réel.
- **Test vitesse** (firmware `skr_speed`) : vitesse maximale par axe avec contrôle des pas perdus.
- **Test rebonds** (firmware `skr_rebond`) : la balle rebondit sur Y et Z en même temps, chaque axe freinant puis repartant à sa propre accélération.
- **Jeu final** : jeu SKR (`skr_smash`), firmware ESP32, et firmware FILM IA contre IA (`skr_film`, partie en 2 points, choix du jeu).

Les firmwares de test ne modifient pas le jeu : après les essais, recompiler le jeu depuis l'onglet « Jeu final ».

## Valeurs validées au banc (10/12/2026)

Raquettes X/E0 et balle Y/Z à 50 cm/s en 1/8 SpreadCycle, accélération de la balle 5 m/s² (rebonds arrondis sur 25 mm), courants X/Y/E0 1200 mA et Z 2000 mA (pont à deux moteurs).

Code sous licence PolyForm Noncommercial 1.0.0 (usage non commercial). © 2026 Cédric Boboch.
