# Carte fille EXP1 V12 — version traversante (THT), 1 couche

Carte fille de Smash-Makers entre la **SKR Mini E3 V3** (connecteur EXP1), les deux encodeurs, l'**ESP32-S3** et l'écran SKR TFT. Conçue par **Cédric Boboch** — 28/11/2026.

> ✅ **Statut : montée et validée le 04/12/2026.** Une version V13 (borniers à vis, EXP1 descendu, remplissage de masse) est dans [`../carte-fille-exp1-v13-tht/`](../carte-fille-exp1-v13-tht/).
> Ancienne note : Les fichiers ont été vérifiés géométriquement (distances, connectivité, pistes à 0/45/90°) mais **pas** avec le DRC officiel de KiCad. À contrôler avant toute fabrication.

## Caractéristiques
- Dimensions : **95,25 × 50,80 mm**, **1 couche cuivre**, FR-4 1,6 mm, composants **traversants uniquement**.
- 4 trous de fixation Ø 3,2 mm.
- Connecteur **J1** : HE10 2×5 (EXP1), J3 / J4 : barrettes 1×3 (Waveshare / SKR TFT), JP1 / JP2 : cavaliers en parallèle de R1 / R2.
- Filtre RC sur chaque ligne d'encodeur (100 Ω + 2,2 nF), C5 100 µF / C6 100 nF sur le 5 V encodeurs, LED D1, bouton RESET SW1, bornier J7 (5 V encodeurs / GND, pas 5,00 mm).

## Fichiers
| Fichier | Contenu |
|---|---|
| `CARTE_EXP1_V12_THT_GERBER.zip` | Gerber RS-274X + perçages Excellon, prêts pour JLCPCB |
| `CARTE_EXP1_V12_THT.kicad_pcb` | Fichier KiCad (généré par script) |
| `01_Implantation.png` | Vue d'implantation avec sérigraphie |
| `02_PCB_avec_composants.png` | Illustration de la carte garnie (dessin, pas un rendu 3D) |
| `Nomenclature.csv`, `BOM_commande.csv` | Liste des composants |

## Points à vérifier au montage
- Condensateurs 2,2 nF : le modèle disque 500 V mesure Ø 7,1 mm, l'empreinte prévoit Ø 5 mm.
- C5 (100 µF) : écartement des pattes 2 mm sur certaines références, l'empreinte est à 2,5 mm.
- Détrompage de J1 (HE10) et diamètre de perçage de J7 à confirmer avec les pièces réelles.

Ce dossier ne contient ni code ni firmware.
