# 🪑 Smash-Makers — meuble table basse

Une table basse en MDF qui accueille la mécanique Smash-Makers RD17, sur le principe des tables de jeu de salon. Comme sur la table de jeu UNIS d'origine, le verre est à fleur du dessus et les pupitres sont en creux aux deux bouts. Quand on ne joue pas, des caches ferment les pupitres à fleur et la table redevient une simple table basse plate.

**Conception : Cédric Boboch** · *Prototype en préparation : ces plans n'ont pas encore été fabriqués ni validés physiquement.*

![Vue éclatée des pièces en bois](images/vue_eclatee_bois.png)

## 📏 Dimensions principales

| | |
|---|---|
| Encombrement | **1320 × 1040 × 480 mm**, dessus plat : verre et caches à fleur |
| Intérieur de la caisse | 1284 × 1004 mm |
| Mécanique RD17 | 780 × 860 × 168,6 mm, centrée avec 112 mm de chaque côté |
| Fenêtre de jeu | 700 × 760 mm, sous un verre trempé de 940 × 800 × 6 mm |
| Écran | 2 matrices LED P2.5 160 × 80 collées (320 × 80 mm, 128 × 32 px), sous le verre le long du grand côté droit, posées dans une poche du plateau MDF (un seul bloc, face à 1 mm sous le verre) et tenues par leurs 4 vis centrales. La mécanique est centrée, le côté gauche est plein |
| Ruban LED du terrain | WS2812B 10 mm, dans une feuillure de 6 × 14 mm fraisée dans le plateau E tout autour de la fenêtre ; câble par le coin et le flanc droit jusqu'au caisson électronique |
| Terrain du firmware SKR | balle 663,7 × 550 mm, raquettes 550 mm (80 pas/mm) : il tient dans la fenêtre de jeu |
| Pupitres | sur toute la largeur aux deux bouts, 100 mm sous le dessus : molette, 2 boutons orange, 1P et 2P |
| Caches | couvercles de 100 mm à fleur, sur 2 charnières dégondables côté extérieur : on les bascule puis on les retire pour jouer |

## 🧩 Vues éclatées

| Caisse et tasseaux | Bloc vitré, écran, pupitres et caches |
|---|---|
| ![Vue éclatée de la caisse](images/vue_eclatee_caisse.png) | ![Vue éclatée du bloc vitré](images/vue_eclatee_bloc_vitre.png) |

Les joues sont pleines jusqu'au sol ; l'entrée d'air des caissons passe par le bas des cloisons, côté arche.

## 📂 Contenu du dossier

- [`plan/Table_Smash_Makers_plan.html`](plan/Table_Smash_Makers_plan.html) : plan coté complet. Il contient les vues, les niveaux, le contrôle de collisions, la liste de débit, la quincaillerie et l'ordre de montage. À ouvrir dans un navigateur.
- [`freecad/Table_Smash_Makers.FCMacro`](freecad/Table_Smash_Makers.FCMacro) : macro FreeCAD qui construit le meuble dans le repère du STEP de la mécanique. Elle importe le STEP s'il se trouve dans le même dossier, contrôle les collisions, puis enregistre `Table_Smash_Makers.FCStd` et le STEP exact du meuble seul (`Table_Smash_Makers_meuble.step`, avec tous les perçages). Pour l'utiliser : **Fichier > Ouvrir**, puis **Ctrl+F6**.
- [`fabrication/Fiche_debit_usinage.md`](fabrication/Fiche_debit_usinage.md) ([PDF](fabrication/Fiche_debit_usinage.pdf)) : fiche de débit et d'usinage pour la défonceuse : dimensions de toutes les pièces, cotes de chaque usinage, gabarits.
- [`fabrication/Liste_quincaillerie.md`](fabrication/Liste_quincaillerie.md) ([PDF](fabrication/Liste_quincaillerie.pdf)) : liste de quincaillerie avec le détail des vis par pièce.
- [`notice/Notice_montage_Table_Smash_Makers.pdf`](notice/Notice_montage_Table_Smash_Makers.pdf) : notice de montage façon IKEA (19 pages A4 paysage) : pièces, quincaillerie à l'échelle 1, plans de vissage des flancs cotés et 13 étapes illustrées.
- [`step/Table_Smash_Makers_meuble.step`](step/Table_Smash_Makers_meuble.step) : STEP du meuble seul, **sans la mécanique**. C'est un assemblage de 70 pièces nommées et colorées, chacune d'un seul solide, dans le même repère que le STEP de la mécanique, pour pouvoir les superposer. Les perçages ronds (boutons, vis, trous de câbles) n'y sont pas : ils sont dans les DXF, et la macro FreeCAD exporte un STEP qui les contient.
- [`cnc/`](cnc/) : un DXF R12 par panneau, avec un calque par opération (contours, ouvertures, gravure de position des tasseaux, avant-trous, poches de charnières). Le dossier contient aussi deux DXF d'imbrication et le fichier [`LISEZMOI.txt`](cnc/LISEZMOI.txt).

## 🪚 Imbrication

![Imbrication sur 2 plaques](images/imbrication.png)

- `PLAQUE_1_MDF18_2800x2070.dxf` : les 12 pièces en MDF 18. Le cadre des caches est en pin raboté 18 × 94, hors plaque.
- `PLAQUE_2_MDF6_2440x1220.dxf` : le plateau supérieur du bloc vitré, les dessus de cache et les platines de pupitre.
- Un écart de 10 mm sépare les pièces. Des traits de scie sont prévus pour débiter la plaque si le plateau de la CNC est plus petit.

## ⚠️ À vérifier avant fabrication

- **Charnières dégondables** (2 par cache, sur la face extérieure) : les poches sont prévues pour 50 × 18 × 1,5 mm. À recaler sur les charnières réellement utilisées.
- **Diamètres** : boutons de Ø28 et Ø24, axe de molette de Ø10.
- **Découpes** du ventilateur et de l'embase secteur.
- **Matrices P2.5** : 15 mm d'épaisseur mesurés sans ESP32 ni câbles (face à 1 mm sous le verre, dans la poche du plateau). Entraxe des 4 vis centrales à confirmer.
- **Limites logicielles de la SKR** : le meuble est dimensionné sur la course mécanique maximale ; la fenêtre peut être recalée sur les courses réglées dans le firmware.
- **Plaque de jeu** de 4 mm, absente du STEP : il reste 0,55 à 0,7 mm sous elle.

Le STEP de la mécanique **n'est pas inclus** dans ce dossier.
