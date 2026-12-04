# Correctif : moteur d'un encodeur qui bouge sans toucher la molette

## Cause
L'ancien code comptait une impulsion à CHAQUE front montant de A et lisait B à cet instant pour le sens, sans aucun filtre.
Un parasite sur A ou B (câble long ou non blindé, masse mal reliée, bruit des moteurs) était donc compté comme un vrai cran, dans un sens
au hasard : le moteur bougeait dans les deux sens. Le gain de 16 micro-pas par cran et la limite d'avance de 32000 (égale à toute la plage,
donc sans effet) amplifiaient le mouvement.

## Modifications
1. `src/quadrature_decoder.h` (nouveau) : décodeur en quadrature par table de transitions de Gray. Un cran n'est produit que sur 4 transitions
   valides dans le même sens ; un parasite sur une ligne (aller puis retour) s'annule ; une transition impossible est ignorée.
   Résolution inchangée : 1 cran par période A/B (600 par tour pour un LPD3806 600 P/R).
2. `src/main.cpp` :
   - `handleEncoderJ1` / `handleEncoderJ2` utilisent ce décodeur ; les interruptions sont attachées sur A **et** B (CHANGE) ;
   - `encoderTestInput` reçoit le sens du décodeur ;
   - `ENC_TEST_BACKLOG` passe de 32000 à 4000 micro-pas (avance maximale de la consigne sur le moteur).

## Résultats de simulation (sur ordinateur)
- Rotation propre : même comptage qu'avant (10 périodes -> 10, retour -> 0).
- 100 000 parasites sur la ligne A seule : 0 cran (avant : 100 000).
- Bruit aléatoire sur A et B : dérive environ 2 fois plus faible qu'avant.
Un bruit fort sur les deux lignes n'est donc que réduit : il faut aussi traiter le câblage (résistances de rappel externes de 4,7 kΩ vers
le 3,3 V sur A et B, câble blindé éloigné des câbles moteurs, GND commun, condensateur de 2,2 à 10 nF entre chaque signal et GND).

## Vérifier avant / après (USB)
Molette immobile : envoie `STATUS`, attends 10 s, renvoie `STATUS`. `ENC1=` ne doit plus changer.
