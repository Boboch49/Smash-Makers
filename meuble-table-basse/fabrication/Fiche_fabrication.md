# Table Smash Makers 1320 × 842 × 540 : fiche de fabrication

Version simplifiée du 18/12/2026. Toutes les cotes de perçage, tasseaux compris, sont dans `Plans_de_percage_842.pdf`. **Hauteur 540 mm**, comme la table UNIS d'origine, pieds compris. Le fond C laisse 164 mm sous la plaque de jeu : la mécanique se cale à la bonne hauteur. Table finie : **1320 × 842 × 540 mm**, pour une mécanique de 760 × 860 mm hors tout. Cotes en millimètres. Les fiches et les plans des versions précédentes ne sont plus valables.

**Le principe** : une caisse intérieure tient debout toute seule. Les deux grands côtés se boulonnent dessus, avec 8 vis M6 chacun. La matrice LED est logée dans un grand côté et se relève à 45° pour jouer. Pour accéder à tout l'intérieur, on retire un grand côté.

![](montage.png)

## Vue éclatée

![](vue_eclatee.png)

## Débit

**Côté A et côté B** : les deux bouts où se placent les joueurs. **Gauche et droite** : en regardant depuis le côté A. L'encoche de la matrice est dessinée à droite, mais les grands côtés peuvent s'inverser en retournant aussi E, F, G et I.

### MDF 18 : 2 plaques de 2440 × 1220

| Repère | Pièce | Qté | Longueur | Largeur |
| --- | --- | --- | --- | --- |
| A1 | Grand côté plein | 1 | 1320 | 540 |
| A2 | Grand côté avec encoche | 1 | 1320 | 540 |
| B | Petit côté | 2 | 806 | 434 |
| C | Fond, porte la mécanique | 1 | 1284 | 806 |
| D | Cloison de pied A, porte le fond | 1 | 806 | 321 |
| D | Cloison de pied B, avec ventilateur et prise | 1 | 806 | 321 |
| E | Plateau du bloc vitré | 1 | 916 | 804 |
| V | Montant, porte le bloc vitré | 2 | 806 | 177 |
| Q2 | Volet de dessus du cache | 2 | 804 | 182 |
| S | Fond de caisson | 2 | 806 | 204 |
| J | Bloc de fixation | 4 | 100 | 40 |

Une cloison D et un fond S se prennent dans les arches des grands côtés (840 × 314) : ne les fais pas débiter à part, coupe-les après avoir découpé les arches. Le plan de coupe est dans `cnc/APERCU_PIECES.png`.

### Autres matériaux

| Repère | Pièce | Matériau | Qté | Dimensions |
| --- | --- | --- | --- | --- |
| F | Cadre du verre | MDF 6 | 1 | 916 × 804 |
| P | Platines, identiques | MDF 6 | 2 | 804 × 201 |
| G | Plaque de jeu | Dibond noir mat 4 | 1 | 880 × 804 |
| H | Verre | Trempé 6, chants polis | 1 | 800 × 742 |
| I | Latte gauche | Contreplaqué 9 | 1 | 880 × 40 |
| I | Latte droite, avec dégagement | Contreplaqué 9 | 1 | 880 × 60 |
| I | Lattes de bout | Contreplaqué 9 | 2 | 691 × 38 |
| K | Appui du bloc vitré, à gauche | Pin 18 × 18 | 1 | 844 |
| K | Appui du bloc vitré, à droite | Pin 18 × 18 | 2 | 199 |
| Y | Tasseau d'encoche | Pin 18 × 18 | 2 | 96 |
| Q1 | Volet avant du cache | Pin raboté 18 × 94 (planche de 2 m) | 2 | 804 |
| R | Fond d'encoche | PVC ou alu noir 2 | 1 | 446 × 96 |
| U | Appui de platine | Pin 18 × 18 | 2 | 806 |
| W | Appui de cache | Pin 18 × 18 | 2 | 806 |
| O | Bloc de coin | Pin 27 × 27 | 4 | 95 |
| M | Bloc de pied | Pin 27 × 27 | 4 | 180 |

À acheter : 3 barres de 18 × 18 et 1 barre de 27 × 27, en 2,40 m.

## Usinage

### A1 et A2 : grands côtés

- **Arche** : 840 × 314 en bas, de 240 à 1080.
- **8 trous Ø6,5 traversants** :

| Trou | Depuis un bout | Hauteur depuis le sol |
| --- | --- | --- |
| Coins hauts | 31,5 et 1288,5 | 410 |
| Milieu | 458 et 862 | 359 |
| Pieds | 68, 172, 1148 et 1252 | 51,5 |

- **Encoche de la matrice, sur A2 seulement** : 410 de long, 105 de haut, en haut du panneau, de 455 à 865. Découpe bien droit : le boîtier s'y loge avec environ 1 mm de jeu.
- **Prise pour les doigts, sur A2** : sous l'encoche, au milieu, 80 de long et 12 de haut, de 620 à 700. Arrondis bien ses bords.
- **Dans les deux bouts de l'encoche** (chant du MDF) : pour les rosaces, 2 avant-trous Ø2,5 à 36 et 61 du haut. Au bout B, perce aussi un trou Ø10 de 5 de profondeur à 11 du haut, pour l'écrou. Mets ces trous à 11 de la face extérieure.

### B : petit côté (2 pièces identiques)

- 4 trous Ø4,5 fraisés à l'extérieur : à 80 et 726 d'un bout, hauteurs 29 et 330.

### C : fond

- **Passe-câbles** : deux ouvertures de 60 × 120, de 70 à 130 de chaque bout. Elles vont de 343 à 463 du grand côté gauche.
- **Trous Ø4,5 fraisés dessus** (vers D) : à 213 de chaque bout ; à 100, 300, 506 et 706 du côté gauche.
- **Trous Ø4,5 fraisés dessous** :
  - vers V : à 193 de chaque bout ; à 60, 250, 556 et 746 du côté gauche ;
  - vers J : à 415 et 465 de chaque bout ; à 9 des deux grands côtés ;
  - vers O : à 13,5 des deux bords, dans chaque coin.

### D : cloisons de pied A et B

- Dégagement en bas de 726 × 15, de 40 à 766 : c'est l'entrée d'air.
- 5 trous Ø4,5 fraisés côté arche, hauteur 29 : à 60, 230, 403, 576 et 746 (vis dans le chant du fond S).
- Dans le chant du haut : 4 avant-trous Ø3 à 100, 300, 506 et 706, pour les vis qui viennent du fond C.
- **Cloison B seulement**, vue côté arche, cotes depuis la gauche et le bas :
  - **ventilateur 80** : trou Ø76 centré à 120 et 131, et 4 trous Ø4,5 à 84,2 et 155,8, hauteurs 95,2 et 166,8 ;
  - **embase secteur IEC avec interrupteur** : découpe 48 × 28, de 520 à 568 et de 127 à 155. Vérifie la cote sur ton embase avant de couper.

### V : montant (2 pièces identiques)

- Passage de câbles en bas : 200 × 40, de 303 à 503.
- Petite encoche en haut pour le câble des LED : 14 × 10, de 732 à 746. Fais la même dans W, sur 14 de haut.
- 10 trous Ø4,5 fraisés côté mécanique : à 60, 230, 403, 576 et 700 ; à 86 du bas (vers U) et à 170 du bas (vers W).

### S : fonds de caisson (2 pièces identiques)

- 39 trous Ø10 de ventilation, en 13 colonnes de 253 à 553 au pas de 25, sur 3 rangées à 62, 102 et 142.
- **Vis des blocs de pied M**: 4 trous Ø4,5 fraisés dessous, à 13,5 de chaque bout, à 24 et 180 du bord côté joueur.

### J, O et M : blocs à inserts

Avant-trou **Ø8,5, profondeur 13**, puis insert M6. Vérifie ce diamètre avec la notice de tes inserts.

| Bloc | Position du trou |
| --- | --- |
| J | Au centre de la face de 100 × 40 |
| O | À 71 du bas, au milieu de la largeur |
| M | À 38 et 142 du bout côté joueur, au milieu de la largeur |

### E : plateau du bloc vitré (face dessus)

- **Fenêtre de jeu** 760 × 628, centrée : à 78 des bords A et B, à 88 des grands côtés.
- **Gorge LED** autour de la fenêtre : 15 de large depuis le bord de la fenêtre, 14 de profondeur. Il reste 4 mm au fond. Fais-la avant de découper la fenêtre, par passes de 5 mm.
- **Trait du diffuseur**, dans le fond de la gorge : 1,5 de large, 3 de plus en profondeur (17 depuis le dessus), à 1 mm du bord de la fenêtre. Une fraise de 1,5 ou un trait de scie de 1,5 à 2 convient.
- **Trou Ø8** pour le câble des LED : dans le coin de la gorge, à 68 du bord A et 78 du côté droit.

### E, F, G et I : dégagement de la matrice

Au milieu du côté droit, les quatre pièces ont une encoche de **430 de long sur 20 de profondeur** :

| Pièce | Depuis le bord A |
| --- | --- |
| E et F | de 243 à 673 |
| G et latte I droite | de 225 à 655 |

### F : cadre du verre

- Ouverture 804 × 746 : à 56 des bords A et B, à 29 des grands côtés. Derrière la matrice, il ne reste qu'une bande de 9 mm : colle F sur E avant de la manipuler.

### G : plaque de jeu

- Aucune autre découpe : la plaque reste entière sous le terrain.
- 16 trous Ø3,8 fraisés pour les vis 3,5 × 16 dans les lattes I : 4 par latte (voir `Plans_de_percage_842.pdf`).

### H : verre trempé 800 × 742 × 6, masquage noir

Peins une bande noire mate sur la **face inférieure** du verre, côté terrain :

| Bord | Largeur de la bande |
| --- | --- |
| Petits côtés (côtés joueurs, longueur 742) | **18 mm** |
| Grands côtés (longueur 800) | **55 mm** |

La **zone claire** au centre fait **764 × 632 mm**. Elle déborde de 2 mm la fenêtre de jeu (760 × 628) : le haut du diffuseur reste visible et dessine le trait lumineux, alors que la gorge, le ruban et le plateau E sont cachés. Masque la zone claire au ruban, puis passe 2 à 3 couches fines de peinture noire mate pour verre ; un vinyle noir opaque découpé aux mêmes cotes convient aussi. Voir `plans/08_verre_masquage_noir.png`.

### P : platines (2 pièces identiques, vues du joueur, dessus)

| Élément | Trou | Depuis la gauche | Depuis le bord joueur |
| --- | --- | --- | --- |
| Molette | Ø10 | 402 | 140 |
| Orange gauche | Ø28 | 237 | 140 |
| Orange droit | Ø28 | 567 | 140 |
| Blanc 1P | Ø24 | 690 | 168 |
| Blanc 2P | Ø24 | 690 | 108 |
| 6 vis | Ø4,5 fraisé | 20, 402 et 784 | 9 et 193 |

### Q2 : volet de dessus

- Trou de doigt Ø25 : au milieu de la longueur (402), à 40 du bord côté verre.

## Visserie

| Article | Qté | Usage |
| --- | --- | --- |
| Vis M6 × 30 tête bombée noire + rondelle | 16 | Grands côtés, 8 chacun |
| Inserts à visser M6 × 13 maxi | 16 | Blocs O, M et J |
| Vis MDF 4 × 50 | 46 | C sur D (8), V (8), J (8) et O (4) ; B sur C (4) et S (4) ; D sur S (10) |
| Vis MDF 4 × 40 | 16 | O sur B (8) ; M sur S (8) |
| Vis MDF 4 × 30 | 33 | K (9), U (10), W (10), Y (4) |
| Vis MDF 4 × 25 | 12 | Platines P |
| Vis 3,5 × 16 | 32 | Lattes I sous E (16) ; plaque G sous les lattes (16) |
| Charnière piano, largeur ouverte 32, noire | 4 × 800 | Caches |
| Vis 3 × 16 tête fraisée | 56 | Charnières, 7 par aile |
| Ruban WS2812B 60 LED/m, 5 V | 2,9 m | 2 × 790 + 2 × 658, collé debout contre la paroi extérieure de la gorge |
| Diffuseur dépoli opale 0,8 mm (polypropylène ou polycarbonate) | 4 bandes de 16,5 de haut | 2 × 762 + 2 × 630, coupées à 45° aux angles |
| Fil 3 conducteurs et gaine thermo | 1 m | Raccords d'angle |
| Colle vinylique D3, mastic MS | 1 + 1 | Assemblages, ruban |
| Vis M4 × 16 à tête cylindrique + écrou frein | 1 + 1 | Rosace A, côté crans |
| Vis M4 × 20 à tête cylindrique + écrou frein | 1 + 1 | Rosace B, côté ressort |
| Ressort, Ø extérieur 8, longueur 12 environ | 1 | Rosace B |
| Vis MDF 3,5 × 40 | 4 | Rosaces fixes dans l'encoche |
| Feutre ou mousse adhésive | 2 | Bas de l'encoche, amortisseurs |
| Vis M4 × 10 + écrou | 4 | Ventilateur de 80 |
| Patins en feutre | 8 | Sous les pieds |

Dans le chant du MDF, perce toujours un avant-trou Ø3, sinon il éclate.

## Matrice relevable

Elle se range à fleur dans l'encoche et se relève de 135°, soit 45° au-dessus de l'horizontale, écran vers le terrain.

![](boitier_matrice.png)

### Pièces à imprimer (dossier `impression_3D`)

| Fichier | Qté | Dimensions | Pose sur le plateau |
| --- | --- | --- | --- |
| C1 contour avant, bout A | 1 | 208 × 100 × 33 | Façade vers le bas |
| C2 contour avant, bout B | 1 | 158 × 100 × 33 | Façade vers le bas |
| D1 et D2 cache arrière | 1 + 1 | 176 et 189 × 100 × 7 | Texte vers le bas |
| E patte de matrice | 8 | 11 × 10 × 2,5 | À plat |
| A1 et A2 rosace à crans | 1 + 1 | 73 et 89 × 22 | Crans vers le haut |
| B1 et B2 rosace à ressort | 1 + 1 | 73 et 89 × 22 | Creux vers le haut |

PETG noir, 4 parois. Couches de 0,2, et de 0,12 à 0,16 pour les rosaces. Les fichiers sont déjà orientés. Il faut un plateau d'au moins 210 mm.

### Visserie et fournitures du boîtier

| Article | Qté | Usage |
| --- | --- | --- |
| Plexi fumé 325 × 83 × 2 | 1 | Devant les matrices |
| Vis M3 × 8 tête fraisée | 11 | Cache arrière |
| Vis M3 × 8 + rondelle | 8 | Pattes E |
| Vis M3 × 16 tête fraisée + écrou | 4 + 4 | Rosaces A2 et B2 sur le boîtier |
| Filament 1,75, morceaux de 17 | 3 | Pions de centrage du contour |
| Colle pour PETG ou cyanoacrylate | 1 | Assemblage de C1 et C2 |

### Montage du boîtier

1. Mets les écrous M3 dans leurs logements, aux deux bouts. Visse les rosaces A2 et B2 **avec leur vis M4 déjà en place** : la tête n'est plus accessible ensuite.
2. Glisse le plexi dans la rainure de C1, puis emboîte C2 avec les pions et colle.
3. Pose les matrices face contre le plexi. Engage d'abord leur bord bas sous les petits ergots.
4. Serre-les avec les 8 pattes E, sans forcer : 4 aux bouts et 4 en haut.
5. Branche l'ESP32 et sors le câble par la fente du bout B, côté axe. Laisse environ 10 cm de mou et un serre-câble à l'intérieur.
6. Accroche le cache arrière par ses ergots du bas, puis visse-le.

### Pose sur le meuble et utilisation

- **Bout A, rosace à crans** : l'écran monte cran par cran et ne peut pas redescendre seul. Laisse **1,3 mm de jeu** à l'écrou M4, sinon les crans ne se dégagent plus.
- **Bout B, rosace à ressort** : le ressort pousse le boîtier contre les crans.
- **Pour le relever** : passe les doigts dans la prise, sous l'écran, et soulève.
- **Pour le ranger** : tiens-le par les deux bouts, pousse d'environ 1 mm vers le bout B, accompagne-le vers le bas, puis relâche.

## Éclairage du terrain

Le ruban est collé debout contre la paroi extérieure de la gorge, LED tournées vers le terrain. Le diffuseur dépoli tient debout à environ 10 mm devant elles : son pied dans le trait de 1,5 mm, sa tête sous le verre. On obtient un trait de lumière continu, sans points visibles. Le câble descend par le trou Ø8 du coin, puis par la plaque G. Injecte le 5 V aux deux bouts du ruban.

![](detail_gorge_LED.png)

## Montage

![](Schema_assemblage_842.png)

![](Mecanique_dans_le_meuble.png)


1. **Prépare les sous-ensembles à plat.** Inserts dans J, O et M. U et W vissés et collés sur V : U de 77 à 95 du bas, W de 161 à 179 du bas (il dépasse de 2 en haut). K vissé sur la face intérieure des grands côtés, de 485 à 503 de haut : d'un seul morceau sur A1, de 238 à 1082 d'un bout ; en deux morceaux sur A2, de 238 à 437 et de 883 à 1082. Sur A2, visse aussi les Y à la verticale de chaque côté de l'encoche, de 405 à 501 de haut, puis le fond R dessus.
2. **Pose C sur un grand chant**, pour accéder aux deux faces. Visse et colle les V, les J et les O sur le dessus, par le dessous. U et W regardent les bouts de la table, les inserts regardent les grands côtés.
3. **Visse les D** sous C, depuis le dessus.
4. **Visse et colle les B** au bout de C et sur les O. Glisse ensuite les S entre B et D : leur dessous est à 20 du sol. Visse les M dessus par le dessous, au ras des grands côtés, à 12 de B.
5. **Remets la caisse sur ses pieds.** Pose la mécanique par le dessus, à 23 de chaque grand côté. Le fond est 20 mm plus bas que nécessaire : cale-la pour que ses aimants arrivent juste sous la plaque G, à 503 du sol, puis repère et perce ses fixations.
6. **Câble l'électronique**, puis boulonne les grands côtés. Ne serre à fond qu'une fois les 8 vis engagées.
7. **Visse les platines P** sur B et U, puis monte les caches : une charnière entre B et Q1, sur les faces avant ; une autre entre Q1 et Q2, sur le dessus.
8. **Prépare le bloc vitré** : F collé sur E, ruban LED collé dans la gorge, diffuseur glissé dans son trait, lattes I dessous, puis G vissée sous les lattes. Pose-le sur les V et les K, branche-le, puis pose le verre.

Les caches s'ouvrent vers le joueur et pendent devant le petit côté, à 100 mm du sol environ. Il n'y a rien à retirer.

**Avant de coller**, monte tout à blanc, matrice comprise, et vérifie que la mécanique fait bien sa course sans toucher les V, les K ni le fond R de l'encoche. C'est là que c'est le plus serré : environ 3 mm.
