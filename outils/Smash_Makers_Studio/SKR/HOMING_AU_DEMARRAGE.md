# Homing dès la mise sous tension (jeu complet, `skr_smash`)

## Avant
Le jeu attendait jusqu'à 90 s que l'ESP32 soit synchronisé AVANT de faire le homing. Sans ESP32 (ou avec un ESP32 qui ne répond pas),
la carte affichait `SYNC / HOME` et ne bougeait jamais.

## Maintenant (`-DHOME_WITHOUT_SYNC=1`, activé dans l'environnement `skr_smash`)
1. Mise sous tension : les drivers sont testés, puis le **homing démarre tout de suite**, sans attendre l'ESP32 (message `HOME`).
2. Une fois le homing fait, la carte attend jusqu'à 90 s que l'ESP32 se synchronise (message `SYNCHRO`). Aucun axe ne bouge pendant cette attente.
3. ESP32 synchronisé : la partie démarre automatiquement, comme avant.
4. Pas de synchronisation au bout de 90 s : `SYNC / ARM`, moteurs relâchés ; il faudra la commande USB `ARM` (qui exige la synchronisation).

Pour retrouver l'ancien comportement : retirer `-DHOME_WITHOUT_SYNC=1` de `[env:skr_smash]` dans `platformio.ini`.

## Attention
- Le homing envoie les axes vers leurs butées dès l'alimentation : garde la mécanique libre et l'interrupteur d'alimentation à portée de main.
- Non compilé ni testé sur la carte (aucune chaîne de compilation ici). Si la compilation affiche une erreur, la copier telle quelle.
- Le projet compile de nouveau `skr_smash` par défaut. Le banc sans ESP32 se compile avec `pio run -e skr_j1_bench`.
