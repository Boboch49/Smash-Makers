# Table Smash Makers 842 mm : fiche de fabrication

Version simplifiée du 17/12/2026. Table finie : **1320 × 842 × 480 mm**, pour une mécanique de 760 × 860 mm hors tout. Cotes en millimètres. Les fiches et les plans des versions précédentes ne sont plus valables.

**Le principe** : une caisse intérieure tient debout toute seule. Les deux grands côtés se boulonnent dessus, avec 8 vis M6 chacun. La matrice LED est logée dans un grand côté et se relève à 45° pour jouer. Pour accéder à tout l'intérieur, on retire un grand côté.

![](montage.png)

## Vue éclatée

![](vue_eclatee.png)

## Débit

**Côté A et côté B** : les deux bouts où se placent les joueurs. **Gauche et droite** : en regardant depuis le côté A. L'encoche de la matrice est dessinée à droite, mais les grands côtés peuvent s'inverser en retournant aussi E, F, G et I.

### MDF 18 : 2 plaques de 2440 × 1220

| Repère | Pièce | Qté | Longueur | Largeur |
| --- | --- | --- | --- | --- |
| A1 | Grand côté plein | 1 | 1320 | 480 |
| A2 | Grand côté avec encoche | 1 | 1320 | 480 |
| B | Petit côté | 2 | 806 | 374 |
| C | Fond, porte la mécanique | 1 | 1284 | 806 |
| D | Cloison de pied, porte le fond | 2 | 806 | 281 |
| E | Plateau du bloc vitré | 1 | 916 | 804 |
| V | Montant, porte le bloc vitré | 2 | 806 | 157 |
| Q1 | Volet avant du cache | 2 | 804 | 96 |
| Q2 | Volet de dessus du cache | 2 | 804 | 182 |
| S | Fond de caisson, petit morceau | 2 | 206 | 204 |
| S | Fond de caisson, grand morceau | 2 | 600 | 204 |
| J | Bloc de fixation | 4 | 100 | 40 |

Les deux S de 600 et les quatre J se prennent dans les chutes des arches des grands côtés (840 × 254). Ne les fais pas débiter à part. Le plan de coupe est dans `cnc/APERCU_PIECES.png`.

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
| R | Fond d'encoche | PVC ou alu noir 2 | 1 | 446 × 96 |
| U | Appui de platine | Pin 18 × 18 | 2 | 806 |
| W | Appui de cache | Pin 18 × 18 | 2 | 806 |
| O | Bloc de coin | Pin 27 × 27 | 4 | 75 |
| M | Bloc de pied | Pin 27 × 27 | 4 | 180 |

À acheter : 3 barres de 18 × 18 et 1 barre de 27 × 27, en 2,40 m.

## Usinage

### A1 et A2 : grands côtés

- **Arche** : 840 × 254 en bas, de 240 à 1080.
- **8 trous Ø6,5 traversants** :

| Trou | Depuis un bout | Hauteur depuis le sol |
| --- | --- | --- |
| Coins hauts | 31,5 et 1288,5 | 350 |
| Milieu | 458 et 862 | 319 |
| Pieds | 68, 172, 1148 et 1252 | 51,5 |

- **Encoche de la matrice, sur A2 seulement** : 410 de long, 105 de haut, en haut du panneau, de 455 à 865. Découpe bien droit : le boîtier s'y loge avec environ 1 mm de jeu.
- **Prise pour les doigts, sur A2** : sous l'encoche, au milieu, 80 de long et 12 de haut, de 620 à 700. Arrondis bien ses bords.
- **Dans les deux bouts de l'encoche** (chant du MDF) : pour les rosaces, 2 avant-trous Ø2,5 à 36 et 61 du haut. Au bout B, perce aussi un trou Ø10 de 5 de profondeur à 11 du haut, pour l'écrou. Mets ces trous à 11 de la face extérieure.

### B : petit côté (2 pièces identiques)

- 4 trous Ø4,5 fraisés à l'extérieur : à 80 et 726 d'un bout, hauteurs 29 et 290.

### C : fond

- **Passe-câbles** : deux ouvertures de 60 × 120, de 70 à 130 de chaque bout. Elles vont de 343 à 463 du grand côté gauche.
- **Trous Ø4,5 fraisés dessus** (vers D) : à 213 de chaque bout ; à 100, 300, 506 et 706 du côté gauche.
- **Trous Ø4,5 fraisés dessous** :
  - vers V : à 193 de chaque bout ; à 60, 250, 556 et 746 du côté gauche ;
  - vers J : à 415 et 465 de chaque bout ; à 9 des deux grands côtés ;
  - vers O : à 13,5 des deux bords, dans chaque coin.

### D : cloison de pied (2 pièces identiques)

- Dégagement en bas de 726 × 15, de 40 à 766 : c'est l'entrée d'air.
- 4 trous Ø4,5 fraisés côté arche : à 120, 480, 650 et 750, hauteur 29.

### V : montant (2 pièces identiques)

- Passage de câbles en bas : 200 × 40, de 303 à 503.
- Petite encoche en haut pour le câble du néon : 14 × 10, de 732 à 746. Fais la même dans W, sur 14 de haut.
- 10 trous Ø4,5 fraisés côté mécanique : à 60, 230, 403, 576 et 700 ; à 66 du bas (vers U) et à 150 du bas (vers W).

### S : grand morceau

- 39 trous Ø10 de ventilation : 13 colonnes de 253 à 553, au pas de 25 ; 3 rangées à 62, 102 et 142.

### J, O et M : blocs à inserts

Avant-trou **Ø8,5, profondeur 13**, puis insert M6. Vérifie ce diamètre avec la notice de tes inserts.

| Bloc | Position du trou |
| --- | --- |
| J | Au centre de la face de 100 × 40 |
| O | À 51 du bas, au milieu de la largeur |
| M | À 38 et 142 du bout côté joueur, au milieu de la largeur |

### E : plateau du bloc vitré (face dessus)

- **Fenêtre de jeu** 760 × 628, centrée : à 78 des bords A et B, à 88 des grands côtés.
- **Rainure du néon T1616** autour de la fenêtre : 17 de large, 16 de profondeur. Il ne reste que 2 mm au fond : fais-la avant de découper la fenêtre, par passes de 5 mm.
- **Trou Ø8** pour le câble du néon : dans le coin de la rainure, à 69,5 du bord A et 79,5 du côté droit.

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
| Vis MDF 4 × 50 | 44 | C sur D (8), V (8), J (8) et O (4) ; B sur C (4) et S (4) ; D sur S (8) |
| Vis MDF 4 × 40 | 16 | O sur B (8) ; M sur S (8) |
| Vis MDF 4 × 30 | 33 | K (9), U (10), W (10), Y (4) |
| Vis MDF 4 × 25 | 12 | Platines P |
| Vis 3,5 × 16 | 32 | Lattes I sous E (16) ; plaque G sous les lattes (16) |
| Charnière piano, largeur ouverte 32, noire | 4 × 800 | Caches |
| Vis 3 × 16 tête fraisée | 56 | Charnières, 7 par aile |
| Profil néon T1616 | 2,91 m | 2 × 660 + 2 × 792, coupés à 45° |
| Ruban WS2812B 9 mm, 5 V | 3 m | Dans le profil |
| Fil 3 conducteurs et gaine thermo | 1 m | Raccords d'angle |
| Colle vinylique D3, mastic MS | 1 + 1 | Assemblages, néon |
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

## Montage

1. **Prépare les sous-ensembles à plat.** Inserts dans J, O et M. U et W vissés et collés sur V : U de 57 à 75 du bas, W de 141 à 159 du bas (il dépasse de 2 en haut). K vissé sur la face intérieure des grands côtés, de 425 à 443 de haut : d'un seul morceau sur A1, de 238 à 1082 d'un bout ; en deux morceaux sur A2, de 238 à 437 et de 883 à 1082. Sur A2, visse aussi les Y à la verticale de chaque côté de l'encoche, de 345 à 441 de haut, puis le fond R dessus.
2. **Pose C sur un grand chant**, pour accéder aux deux faces. Visse et colle les V, les J et les O sur le dessus, par le dessous. U et W regardent les bouts de la table, les inserts regardent les grands côtés.
3. **Visse les D** sous C, depuis le dessus.
4. **Visse et colle les B** au bout de C et sur les O. Glisse ensuite les S entre B et D : leur dessous est à 20 du sol. Visse les M dessus, au ras des grands côtés, à 12 de B.
5. **Remets la caisse sur ses pieds.** Pose la mécanique par le dessus, à 23 du côté gauche. Repère puis perce ses trous de fixation.
6. **Câble l'électronique**, puis boulonne les grands côtés. Ne serre à fond qu'une fois les 8 vis engagées.
7. **Visse les platines P** sur B et U, puis monte les caches : une charnière entre B et Q1, sur les faces avant ; une autre entre Q1 et Q2, sur le dessus.
8. **Prépare le bloc vitré** : F collé sur E, lattes I dessous, néon en place, puis G vissée sous les lattes. Pose-le sur les V et les K, branche-le, puis pose le verre.

Les caches s'ouvrent vers le joueur et pendent devant le petit côté, à 100 mm du sol environ. Il n'y a rien à retirer.

**Avant de coller**, monte tout à blanc, matrice comprise, et vérifie que la mécanique fait bien sa course sans toucher les V, les K ni le fond R de l'encoche. C'est là que c'est le plus serré : environ 3 mm.
