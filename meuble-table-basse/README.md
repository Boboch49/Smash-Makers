# 🪑 Smash-Makers — meuble table basse

Une table basse en MDF noir qui accueille la mécanique Smash-Makers, sur le principe des tables de jeu de salon. Une caisse intérieure tient debout toute seule et les deux grands côtés se boulonnent dessus avec 8 vis chacun. L'écran LED est logé à fleur dans un grand côté et se relève à 45° pour jouer.

**Conception : Cédric Boboch** · *Prototype en préparation : ces plans n'ont pas encore été fabriqués ni validés physiquement.*

![La table dans un salon, écran relevé pour jouer](images/table_dans_le_salon.jpg)

![Table avec l'écran rangé, puis relevé à 45°](images/table_matrice_rangee_et_relevee.jpg)

*Images de synthèse générées avec l'aide de l'IA à partir des plans : la table n'est pas encore fabriquée.*

## 📏 Dimensions principales

| | |
|---|---|
| Encombrement | **1320 × 842 × 480 mm** |
| Intérieur de la caisse | 1284 × 806 mm |
| Mécanique | 760 × 860 mm hors tout, centrée |
| Fenêtre de jeu | 760 × 628 mm, sous un verre trempé de 800 × 742 × 6 mm |
| Néon du terrain | profil silicone T1616 avec ruban WS2812B de 9 mm, dans une rainure de 17 × 16 mm autour de la fenêtre |
| Écran | 2 matrices LED P2.5 (320 × 80 mm) dans un boîtier imprimé de 365 × 100 × 35 mm |
| Commandes | molette, 2 boutons orange, 1P et 2P à chaque bout, sous un cache en deux volets articulés |
| Plaques | 2 de MDF 18 et 1 de MDF 6, en 2440 × 1220 mm |

## 🧩 Vue éclatée

![Vue éclatée du meuble](fabrication/vue_eclatee.png)

## 📺 Écran relevable

![Vue éclatée du boîtier de la matrice](fabrication/boitier_matrice.png)

L'écran pivote sur deux rosaces. Celle du bout A a des crans en dents de scie : elle monte cran par cran et ne peut pas redescendre seule. Celle du bout B porte le ressort. Pour ranger l'écran, on le pousse d'environ 1 mm vers le bout B et on l'accompagne vers le bas.

## 📂 Contenu du dossier

- [`fabrication/Fiche_fabrication.md`](fabrication/Fiche_fabrication.md) ([PDF](fabrication/Fiche_fabrication.pdf)) : débit, usinage, visserie et montage du meuble et du boîtier.
- [`cnc/`](cnc/) : un DXF R12 par pièce, un DXF par plaque et le fichier [`LISEZMOI.txt`](cnc/LISEZMOI.txt) qui décrit les calques.
- [`impression_3D/`](impression_3D/) : les STL du boîtier de l'écran et des rosaces, déjà orientés. Plateau d'au moins 210 mm.
- [`freecad/Table_Smash_Makers.FCMacro`](freecad/Table_Smash_Makers.FCMacro) : macro FreeCAD qui construit le meuble. `MATRICE_ANGLE` passe de 0 (écran rangé) à 135 (en jeu).
- [`step/Table_Smash_Makers_meuble.step`](step/Table_Smash_Makers_meuble.step) : STEP du meuble, sans la mécanique.

## 🪚 Plan de coupe

![Plan de coupe sur 3 plaques](cnc/APERCU_PIECES.png)

## ⚠️ À vérifier avant fabrication

- **Mécanique** : il ne reste qu'environ 3 mm derrière l'encoche de l'écran. Le contrôle de collision a été fait avec un bloc de 760 × 860 mm, pas avec le STEP de la mécanique.
- **Rosaces** : imprimer et tester les crans avant de couper le bois.
- **Câbles de l'écran** : ils doivent tenir dans 30 mm d'épaisseur, matrices comprises.
- **Plaque de jeu** : les plans prévoient 4 mm. Avec une plaque de 3 mm, ajouter une cale de 1 mm.
- **Fixations du châssis** : à repérer et percer en place, mécanique posée.
