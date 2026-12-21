# Smash-Makers — Présentation

**Version : 18 novembre 2026 — prototype en développement.**

**Création, conception et développement : Cédric Boboch.**

Smash-Makers est un projet de table de jeu électromécanique avec trois univers :
- **Smash Makers** : jeu de raquettes, 11 points avec deux points d'écart, deux sets gagnants, un ou deux joueurs.
- **Smash Hockey** : match de trois minutes de temps de jeu actif, buts, parades, affichage du score et animations de personnages.
- **Strange Makers** : introduction audiovisuelle d'environ 53,48 secondes et événement d'horloge inversant temporairement les commandes pendant huit secondes.

## Principe mécanique

Une table de jeu électromécanique animée par des moteurs avec des raquettes mobiles. **Cédric Boboch précise avoir repris et redessiné de A à Z la mécanique de la version actuelle.** Les plans techniques correspondants ne sont pas encore remis en ligne. Les moteurs pas à pas sont des NEMA de référence **42SHD0801-25B**.

## Affichage

Deux matrices LED RGB HUB75 P2.5 de 64 × 32 pixels côte à côte forment un affichage de **128 × 32 pixels**.

## Électronique

- Carte **BTT SKR Mini E3 V3** : mouvements et logique de jeu.
- Carte **Waveshare ESP32-S3 RGB Matrix** : animations et son.
- Synchronisation série **UART**.
- Carte fille **EXP1 THT** (une couche, composants traversants) avec alimentation LED 10 A séparée, fusible et 4 sorties bandeaux.

**Logiciel partagé :** [Smash Makers Studio](../outils/Smash_Makers_Studio/), avec toutes les sources ESP32-S3 et SKR Mini E3 V3 ; [documentation ESP32-S3](../ESP32/README.md).

## État de validation

Les archives du projet contiennent des rapports de compilation et de tests logiciels positifs. Cela ne constitue pas une validation complète du fonctionnement réel de l'ensemble mécanique et électronique. Des essais physiques restent nécessaires.

## Contenu public

La documentation, les présentations et les plans doivent être partagés après contrôle des droits de diffusion. Les fichiers mécaniques détaillés restent à remettre en ligne. Le code source et les firmwares **ESP32-S3** sont diffusés ; les sources, configurations et firmwares du contrôleur **SKR** restent exclus.
