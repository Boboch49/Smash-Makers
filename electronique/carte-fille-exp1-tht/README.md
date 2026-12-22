# Carte fille EXP1 — 1 couche, composants traversants

Carte fille qui se branche sur le connecteur **EXP1** de la SKR Mini E3 V3. **95,25 × 71 mm**, une seule couche de cuivre (dessous), coins arrondis R2, 4 trous de fixation M3 aux 4 coins.

![Implantation de la carte fille EXP1](01_Implantation.png)

## Connexions
| Bornier | Broches | Rôle |
|---|---|---|
| ENC1 - J5 | A / B / GND / 5V | Encodeur joueur 1 |
| ENC2 - J6 | 5V / GND / A / B | Encodeur joueur 2 |
| ESP32 - J9 | 5V / GND | Alimentation de la Waveshare ESP32-S3 |
| 5V ENCOD - J7 | +5V / GND | Alimentation 5 V faible courant (encodeurs, ESP32) |
| **ENTREE LED 10A** | +5V / GND | Alimentation des rubans LED, câblée en étoile depuis l'alim 5 V 14 A |
| **LED 1** | +5V / DIN / GND | Premier bandeau : DIN = **PA9 → R8 330 Ω** |
| **LED 2, LED 3, LED 4** | +5V / GND | Injection d'alimentation (DIN chaîné d'un bandeau à l'autre) |
| J4 SKR TFT | TX2 / GND / RX2 | Liaison série vers la SKR |
| J3 WAVESHARE | 46 / GND / 45 | Liaison série vers l'ESP32-S3 |
| J8 EXTENSION | PA9 / PA10 / PB8 / RESET | Pastilles libres de l'EXP1 |

## Alimentation des LED
- **ENTREE LED 10A** → **F1** (porte-fusible auto mini, fusible 10 A) → barre de cuivre **+5V** continue de 6 mm → **C7 1000 µF 16 V** et les 4 borniers LED.
- Le **+5V LED** est séparé du **5V ENCOD** ; le **GND** est commun avec l'EXP1 (référence du signal DIN).
- Le retour GND des bandeaux passe par la bande de cuivre sous les borniers et le plan de masse. Pour 4 bandeaux à pleine puissance, limiter le courant LED dans le Studio ou commander le PCB en cuivre 2 oz.

## Fichiers
| Fichier | Contenu |
|---|---|
| `CARTE_EXP1_THT_GERBER.zip` | Gerber RS-274X (cuivre B.Cu avec plans remplis, masques, sérigraphie, contour) + perçages Excellon PTH / NPTH, prêts pour JLCPCB |
| `CARTE_EXP1_THT.kicad_pcb` | Fichier KiCad (touche B pour recalculer les plans de cuivre) |
| `Typon_1-1_B_Cu.pdf` | Typon du cuivre à l'échelle 1:1 pour gravure maison (imprimer à 100 %) |
| `02_Typon_B_Cu.png` | Aperçu du cuivre |
| `Nomenclature.csv` | Liste des composants |

Masse : **aucune piste GND tracée**, uniquement le plan de masse rempli, relié aux pastilles par des freins thermiques (0,6 mm, renforcés à 1,2 mm sur les borniers LED et C7).

Contrôles faits par script : isolation minimale 0,45 mm entre réseaux et avec les trous M3, plan de masse d'un seul tenant reliant toutes les pastilles GND, sérigraphie hors des pastilles et des cadres. À vérifier avant commande : l'empreinte de F1 avec la fiche technique du porte-fusible choisi.

Logiciel : la sortie DIN sur PA9 sera prise en charge par une prochaine mise à jour du firmware SKR (2ᵉ sortie du pilote LED, TIM1 CH2).

Conçue par **Cédric Boboch** — Arcade Makers. Plans sous licence CC BY-NC-SA 4.0 (usage non commercial uniquement).
