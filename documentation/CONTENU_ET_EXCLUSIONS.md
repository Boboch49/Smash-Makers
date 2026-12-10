# Contenu et exclusions du dépôt

Ce dépôt public présente le projet **Smash-Makers V15 (18 novembre 2026)**, créé et développé par **Cédric Boboch**.

## Contenu du partage

- Présentation et histoire de Smash-Makers.
- Aperçus LED des trois univers de jeu, sans diffusion de l'introduction complète contenant des éléments dont les droits n'ont pas été vérifiés.
- Présentation et fichiers de fabrication de la carte électronique fille EXP1 V12 THT, sous réserve de leur vérification.
- Documentation propre au projet.
- Pièces du système magnétique (porte-aimants, raquettes, balle, coulisseau) en STEP/STL, dossier `mecanique/aimants-neodyme/` — à valider par essai.
- **Sources PlatformIO ESP32-S3**, dans `outils/Smash_Makers_Studio/ESP32/` (documentation et carte microSD dans `ESP32/`).
- **Code source PlatformIO du jeu pour la SKR** (`outils/Smash_Makers_Studio/SKR/`). Aucun firmware précompilé : le Studio compile à partir des sources.

## Contenu exclu

- Tout élément tiers pour lequel les droits de diffusion ne sont pas établis. Les nouveaux plans mécaniques détaillés de Smash-Makers ne sont pas encore remis en ligne.
- Les **firmwares compilés** (ESP32 et SKR) : à générer avec le Studio.
- Tout autre code ou firmware non spécifiquement identifié comme appartenant à l'ESP32-S3 ou au projet SKR du jeu publié.
- Clés privées, secrets, identifiants et configurations sensibles.
- Archives ZIP de développement renfermant des fichiers non listés ci-dessus. **L'archive ESP32-S3 est expressément autorisée.**

Les créations originales de Cédric Boboch sont présentées sous son nom. Les licences et mentions obligatoires d'éventuels éléments tiers ne doivent pas être effacées si ces éléments sont redistribués.

**Important :** la suppression d'un fichier de la branche courante n'efface pas automatiquement ses anciennes versions de l'historique Git.
