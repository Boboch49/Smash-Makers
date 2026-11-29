# 🪑 Smash-Makers — meuble table basse

<<<<<<< Updated upstream
Une table basse en MDF qui accueille la mécanique Smash-Makers RD17, sur le principe des tables de jeu de salon. Quand on ne joue pas, des caches ferment les deux pupitres et la table redevient une simple table basse.
=======
Une table basse en MDF qui accueille la mécanique Smash-Makers RD17, sur le principe des tables de jeu de salon. Comme sur la table de jeu UNIS, le verre est à fleur du dessus et les pupitres sont en creux aux deux bouts. Quand on ne joue pas, des caches ferment les pupitres à fleur et la table redevient une simple table basse plate.
>>>>>>> Stashed changes

**Conception : Cédric Boboch** · *Prototype en préparation : ces plans n'ont pas encore été fabriqués ni validés physiquement.*

![Vue éclatée des pièces en bois](images/vue_eclatee_bois.png)

## 📏 Dimensions principales

| | |
|---|---|
| Encombrement | **1320 × 840 × 480 mm**, dessus plat : verre et caches à fleur |
| Intérieur de la caisse | 1284 × 804 mm |
| Mécanique RD17 | 780 × 860 × 168,6 mm, centrée avec 12 mm de jeu de chaque côté |
| Fenêtre de jeu | 700 × 760 mm, sous un verre trempé de 6 mm |
| Pupitres | sur toute la largeur aux deux bouts, 100 mm sous le dessus : molette, 2 boutons orange, 1P et 2P |
| Caches | couvercles de 100 mm à fleur, sur 2 charnières dégondables côté joueur : on les bascule puis on les retire pour jouer |

## 📂 Contenu du dossier

- [`plan/Table_Smash_Makers_plan.html`](plan/Table_Smash_Makers_plan.html) : plan coté complet. Il contient les vues, les niveaux, le contrôle de collisions, la liste de débit, la quincaillerie et l'ordre de montage. À ouvrir dans un navigateur.
- [`freecad/Table_Smash_Makers.FCMacro`](freecad/Table_Smash_Makers.FCMacro) : macro FreeCAD qui construit le meuble dans le repère du STEP de la mécanique. Elle importe le STEP s'il se trouve dans le même dossier, contrôle les collisions, puis enregistre `Table_Smash_Makers.FCStd`. Pour l'utiliser : **Fichier > Ouvrir**, puis **Ctrl+F6**.
- [`cnc/`](cnc/) : un DXF R12 par panneau, avec un calque par opération (contours, ouvertures, gravure de position des tasseaux, avant-trous, poches de charnières). Le dossier contient aussi deux DXF d'imbrication et le fichier [`LISEZMOI.txt`](cnc/LISEZMOI.txt).

## 🪚 Imbrication

![Imbrication sur 2 plaques](images/imbrication.png)

- `PLAQUE_1_MDF18_2800x2070.dxf` : les 10 pièces en MDF 18. Les fonds de caisson sont logés dans les arches des flancs.
- `PLAQUE_2_MDF6_2440x1220.dxf` : le plateau supérieur, les dessus de cache et les platines de pupitre.
- Un écart de 10 mm sépare les pièces. Des traits de scie sont prévus pour débiter la plaque si le plateau de la CNC est plus petit.

## ⚠️ À vérifier avant fabrication

- **Charnières dégondables** (2 par platine) : les poches sont prévues pour 50 × 18 × 1,5 mm. À recaler sur les charnières réellement utilisées.
- **Diamètres** : boutons de Ø28 et Ø24, axe de molette de Ø10.
- **Découpes** du ventilateur et de l'embase secteur.
- **Plaque de jeu** de 4 mm, absente du STEP : il reste 0,55 à 0,7 mm sous elle.

Le STEP de la mécanique **n'est pas inclus** dans ce dossier.
