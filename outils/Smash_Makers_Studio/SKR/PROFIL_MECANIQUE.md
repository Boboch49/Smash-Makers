# SMASH MAKERS V9 — profil mecanique integre

Le firmware complet du jeu reprend le profil valide sur le banc X / ZAM+ZBM / E0.

| Reglage | Valeur |
|---|---:|
| Vitesse maximale X / Z double / E0 | 20000 impulsions/s (250 mm/s) |
| Acceleration par defaut | 16000 impulsions/s2 |
| Vitesse maximale Y supplementaire, provisoire | 6000 impulsions/s |
| Origine | MIN physique = 0 |
| Degagement apres detection | 800 impulsions = 10 mm |
| Centre | 22000 impulsions = 275 mm depuis MIN |
| Limite haute fixe | 44000 impulsions = 550 mm depuis MIN |
| Detection X / Y / Z / E0 | 50 / 50 / 100 / 50 mA demandes par driver |
| Courant normal X / Y / Z / E0 | 400 / 400 / 400 / 400 mA demandes par driver |
| Inversions X / Y / Z / E0 | 1 / 0 / 1 / 0 |
| SGTHRS X / Y / Z / E0 | 25 / 25 / 25 / 25 |

Les conversions supposent des NEMA a 1,8 degre, GT2 20 dents et 16 micro-pas. ZAM/ZBM partagent un driver et la consigne de courant. Ce montage complet compte quatre axes commandes et cinq moteurs physiques.

## Origine et mouvements

Le jeu ne cherche plus le MAX et ne mesure plus les courses. Les anciennes valeurs en Flash sont ignorees. La course de 550 mm est une configuration du programme ; aucune position physique n'est consideree comme connue apres une coupure.

HOME et CALIBRATE effectuent la meme sequence : MIN de X, degagement, centre de X, puis Y, Z double et E0. Les moteurs restent alimentes pour conserver la reference. Les cibles de jeu restent entre 10 et 550 mm depuis MIN ; le milieu logique de la balle correspond a 275 mm. La vitesse de recherche MIN et celle du degagement restent reduites. L'origine est invalidee si les moteurs sont desactives.

La preparation StealthChop a courant normal avant recherche a faible courant, la premiere lecture SG basse apres demarrage, les inversions et le degagement de 10 mm reprennent le banc valide. Les defauts UART/driver et les courts-circuits arretent le mouvement ; le premier registre de defaut est conserve pour le diagnostic. Le generateur STEP reste a 40 kHz avec plafond 20 kHz et surveillance d'une absence de commande pendant 20 ms. Les rampes de suivi du jeu conservent leur limitation du jerk : la sensation n'est donc pas strictement celle du test trapezoidal du banc.

## Y supplementaire

Y n'a pas ete teste sur le banc. Sa vitesse reste provisoirement limitee a 6000 dans `src/mechanical_profile.h`, sans ralentir X, Z ou E0. Sa course fixe de 550 mm, son sens 0 et sa detection 50 mA sont des valeurs a verifier sur son montage GT2 20 dents. Ne lancer le referencement complet qu'avec ce moteur installe et sa course compatible. Ce plafond Y pourra etre releve apres son essai mecanique.

L'essai des vitesses propres aux raquettes reste a faire. Le plafond valide 20000 est integre ; aucun essai supplementaire sur la mecanique n'a ete realise pendant cette integration. La geometrie des raquettes et les points de collision du jeu complet restent a verifier apres montage.

## Installation et utilisation

Le fichier `firmware.bin` du paquet est le jeu complet (`skr_smash`), pas le banc USB SPEED. Carte hors tension, copier ce fichier a la racine de la microSD SKR, inserer la carte puis remettre sous tension. Le bootloader doit normalement renommer le fichier `FIRMWARE.CUR`.

Conserver le firmware ESP32 Waveshare V9 existant : le protocole de synchronisation, les animations et l'audio ne changent pas. La synchronisation ESP32 reste obligatoire avant le referencement et l'armement du jeu. Sans ESP32 synchronise, le jeu reste arrete.

Le jeu peut effectuer le HOME au demarrage apres synchronisation. Le moniteur USB est a 115200 bauds. Commandes du jeu :

```text
PAUSE
STATUS
HOME
ARM
```

Pour modifier la vitesse ou l'acceleration, jeu en pause :

```text
SET VEL 20000
SET ACC 16000
```

Les noms sont `VEL` et `ACC` dans le jeu, et non `SPEEDMAX`/`SPEED` du banc. `SET VEL` accepte 100..20000, `SET ACC` 500..20000. Le plafond specifique Y reste applique. Les ajustements USB sont en RAM ; le profil par defaut reste inscrit dans les sources. `SET SGX`, `SGY`, `SGZ`, `SGE` demandent un nouveau HOME avant reprise. ZERO manuel est retire : utiliser HOME pour retrouver MIN.

`STOP` verrouille l'arret et desactive les moteurs. Controler la mecanique, redemarrer puis refaire les origines. `STATUS` indique les plafonds par axe et les registres de defaut memorises. Le passage a 20000 sur le banc n'est pas une verification de l'absence de perte de pas en jeu complet.

## Compilation et verification

Projet PlatformIO, cible principale `skr_smash`. Les cibles `skr_homing` et `skr_quick` ont aussi ete compilees. Les sources du projet complet sont dans le paquet. Bootloader 8 Kio, demarrage a 0x08002000.

Simulations : origine MIN et centre sur quatre axes sans aucun trajet MAX, STOP et defauts UART/S2VS, 20000 impulsions/s simultanees avec un tick bas entre STEP, limites 800..44000, watchdog, rampes de suivi, commandes des deux joueurs et logique de match.
