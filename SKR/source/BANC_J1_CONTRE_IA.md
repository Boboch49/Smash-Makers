# Banc CODEUR J1 contre IA J2 (SKR seule)

Environnement PlatformIO : `skr_j1_bench` (dérivé du banc IA contre IA `skr_ai_bench`, avec `-DSMASH_J1_BENCH=1`).

## Compiler et installer
Attention : l'environnement compilé par défaut est maintenant `skr_smash` (jeu complet avec ESP32). Pour ce banc sans ESP32, choisis explicitement `skr_j1_bench`.
1. `pio run -e skr_j1_bench`
2. Vérifier que le bon firmware est compilé : `strings firmware.bin | grep "CODEUR J1"` doit trouver la ligne de démarrage.
3. Copier `.pio/build/skr_j1_bench/firmware.bin` à la racine de la carte SD de la SKR, puis redémarrer la carte.

## Déroulement
1. Mise sous tension : **aucun mouvement**. Le moniteur USB (115200) affiche `SMASH MAKERS TEST CODEUR J1 VS IA J2 ... RUN USB POUR HOME`.
2. Placer l'interrupteur d'alimentation à portée de main, puis envoyer `RUN` par USB : homing complet (les axes vont vers leurs butées), puis la partie démarre.
3. **Codeur J1** : pilote la raquette gauche (X). **IA** : pilote la raquette droite (E0). **Bouton 1P** : service (lance la balle).
4. `STOP` par USB (ou le bouton de service/arrêt) arrête tout ; `PAUSE` / `RESUME` pour mettre en pause ; `STATUS` affiche les positions et les compteurs `ENC1=`.
5. Fin de partie : une nouvelle partie démarre automatiquement.

## Ce qui est désactivé dans ce banc
Pas d'ESP32, pas de matrice, pas de LED, pas de son. Le bouton de sélection de mode est ignoré (pas de menu).

## Fichiers modifiés par rapport à SKR_JEU
- `platformio.ini` : nouvel environnement `skr_j1_bench`.
- `src/game_modes.h` : J1 humain, J2 IA quand `SMASH_J1_BENCH` est défini.
- `src/main.cpp` : boutons actifs (sans menu), service manuel au bouton 1P, messages de démarrage.
- (cf. `CORRECTIF_ENCODEUR.md`) décodage en quadrature des encodeurs.

## Attention
Non compilé ni testé sur la carte : modifications écrites sans accès à la chaîne PlatformIO. Si la compilation affiche une erreur, copie-la telle quelle.
