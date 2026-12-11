# Carte fille EXP1 V13 — 1 couche, composants traversants (11/12/2026)

Évolution de la V12 (montée et validée le 04/12/2026). Même schéma, même taille (95,25 × 50,80 mm) et mêmes 4 trous de fixation.

## Changements par rapport à la V12
- **Encodeurs sur borniers à vis** : 2 borniers 2 points par encodeur, du même modèle que J7 (pas 5,00 mm), accolés. J5 (ENC1) et J6 (ENC2) sont **côte à côte sur le bord du haut**, entrée des fils vers l'extérieur. Ordre : J5 = A-B | GND-5V ; J6 = 5V-GND | A-B (les deux 5V et les deux GND au milieu).
- **Alimentation de l'ESP32 sur bornier** : J9, 2 points pas 5,00 mm (comme J7), sur le même bord du haut, fils vers l'extérieur (5V à gauche, GND à droite).
- **Connecteur EXP1 descendu de 3 mm** (toujours centré en largeur) pour libérer le centre ; pastilles J8 descendues d'autant.
- **C4 éloigné de EXP1** : 4,2 mm entre le corps de C4 et le corps du connecteur (avant : chevauchement). Tous les composants sont à plus de 1 mm du corps de EXP1.
- **Bouton RESET** : perçage 1,2 mm (au lieu de 0,8), pastilles Ø2,4 ; bouton déplacé à gauche de EXP1.
- **Pistes 5V et GND élargies à 1 mm** (0,6 mm entre les broches UART), signaux à 0,35 mm.
- **Remplissage de masse (GND)** sur la couche cuivre : isolation 0,45 mm avec les autres pistes, pastilles GND reliées par 4 rayons de 0,6 mm (soudure facile), aucun îlot de cuivre flottant. Dans KiCad, appuyer sur B pour recalculer la zone.
- R5 et R6 montées debout au-dessus de EXP1, C3 et C4 juste à côté.
- Rail 5V le long du bord du haut, rail GND horizontal sous les borniers.

## Contrôles faits
Script de génération avec contrôle intégré : isolation mini mesurée 0,46 mm entre pistes et pastilles (≥ 0,20 exigé), 0,45 mm pour le remplissage entre cuivres de nets différents, pistes à 0/45/90°, cuivre à plus de 0,4 mm du bord, distance aux trous de fixation, chaque net d'un seul tenant (aucune coupure, aucun court-circuit), corps de composants qui ne se chevauchent pas, aucun texte de sérigraphie sur une pastille. Les Gerber ont été relus et redessinés pour vérification.
**Pas** passé dans le DRC officiel de KiCad : à ouvrir dans KiCad (ou la visionneuse Gerber de JLCPCB) avant commande.

## À vérifier avant de commander
- Les 2 borniers d'un même encodeur doivent tenir accolés au pas de 5,00 mm (vrai pour les borniers bleus type KF301 comme J7).
- Condensateurs 2,2 nF de Ø7,1 mm (comme sur la V12) : C4 touche presque le corps de R6.

## Fichiers
| Fichier | Contenu |
|---|---|
| `CARTE_EXP1_V13_THT_GERBER.zip` | Gerber RS-274X + perçages Excellon, prêts pour JLCPCB |
| `CARTE_EXP1_V13_THT.kicad_pcb` | Fichier KiCad (généré par script ; appuyer sur B pour remplir la zone GND) |
| `01_Implantation_V13.png` | Vue d'implantation avec sérigraphie et remplissage de masse |
| `Nomenclature_V13.csv` | Liste des composants |
| `gen_v13.py`, `logo_lines.txt` | Script de génération et de contrôle (Python 3, matplotlib, numpy, scipy) |

Conçue par **Cédric Boboch**. Ce dossier ne contient ni code de jeu ni firmware.

© 2026 Cédric Boboch — plans sous licence CC BY-NC-SA 4.0 (usage non commercial uniquement).
