# 🧲 Aimants néodyme — raquettes et balle

Version du **29/11/2026**. Les aimants sont placés **sous la plaque d'aluminium composite de 3 mm** (remplace le verre de 4 mm ; porte-aimants fixés au chariot) et **dans les pièces de jeu** posées sur la plaque : ils s'attirent à travers elle.

> ⚠️ **Statut : à valider.** Les pièces sont modélisées et mesurées sur les fichiers, mais **pas encore imprimées ni essayées**. Les forces ci-dessous viennent d'un modèle simplifié, à confirmer par un test de traction.

## Montage retenu

| Côté | Pièces | Aimants | Poche |
|---|---|---|---|
| Raquettes (par côté de table) | AM18 ou AM20 (porte-aimant, sous la table) + AM19 ou AM21 (raquette, sur la table) | **2 × bloc 15×8×5 mm** par pièce, côte à côte dans le sens long, **pôles alternés** (un N dessus, un S dessus) → 4 par côté, **8 au total** | 30,4 × 8,3 mm |
| Balle | AM24 (coulisseau crémaillère, sous la table) + AM22 (balle, sur la table) | **4 × bloc 8×8×4 mm** en damier 2×2, pôles alternés → 8 au total | cavité unique 16,4 × 16,4 × 4,2 mm |

AM23 (capot) et AM07 (bride amovible) sont inchangés. Les deux côtés d'une paire doivent recevoir les mêmes aimants, **face à face avec les pôles opposés** : deux aimants face à face doivent s'attirer. Marquer les pôles avant collage.

Compléments prévus au montage : feutre adhésif de 1 mm côté plaque (ou ruban PTFE de 0,13 mm).

## Aimants à commander

| Usage | Aimant | Quantité | Où acheter | Prix indicatif |
|---|---|---|---|---|
| Raquettes | Bloc néodyme **15×8×5 mm**, 4,1 kg annoncés (réf. 123-magnet « bloc15x8x5 ») | 8 mini, 10-12 conseillés | [123-magnet.com](https://www.123-magnet.com/produit/aimant-neodyme-bloc-15x8x5mm-puissance-4-1kg/) | 0,85 € HT / pièce (de 5 à 29) |
| Balle | Bloc néodyme **8×8×4 mm**, N45, 1,5 kg annoncés (réf. 123-magnet « bloc8x8x4 ») | 4 mini, 10 conseillés | [123-magnet.com](https://www.123-magnet.com/produit/aimant-neodyme-bloc-8x8x4mm-puissance-1-5kg/) | 0,49 € HT / pièce (de 10 à 39) |

Prix relevés le 29/11/2026, susceptibles de changer.

**À vérifier avant de commander ou de coller** : grade (la page du 15×8×5 ne le précise pas), sens d'aimantation dans l'épaisseur, tolérance. Pour le reste : feutre de laine adhésif de 1 mm et/ou ruban PTFE sur fibre de verre 25 mm × 10 m, 0,13 mm.

## Résultats du calcul (entrefer ≈ 8 mm raquettes, 7,6 mm balle)

| Pièce | Attraction normale | Tenue latérale |
|---|---|---|
| Raquette, 2 × 15×8×5 | ≈ 7,4 N | ≈ 4,5 N (sens long), ≈ 3,3 N (sens court) |
| Balle, 4 × 8×8×4 en damier | ≈ 3,8 N | ≈ 2,2 N |

Modèle de charges magnétiques en surface, approximatif. Critère de validation : force de traction ≥ 3 × (masse × accélération) en comptant le frottement. **Test de traction à l'entrefer réel** (alu composite 3 mm + feutre ou PTFE) avant de coller.

## Fichiers

STEP et STL de chaque pièce :
- `AM18_Porte_aimant_2x15x8x5_inserts_M3`, `AM20_Porte_aimant_2x15x8x5_inserts_M3` — porte-aimants raquettes
- `AM19_raquette_jeu_A_2x15x8x5`, `AM21_raquette_jeu_B_2x15x8x5` — raquettes
- `AM22_balle_jeu_4_aimants` — balle
- `AM24_coulisseau_cremaillere_4_aimants` — coulisseau de la balle
- `images/` — vues et coupes

![Poches raquettes](images/raquettes_poches_2x15x8x5.png)
![Cavités balle 4 × 8×8×4](images/balle_cavites_4x8x8x4.png)
![Balle AM22 coupe](images/AM22_balle_coupe.png)
![Coulisseau AM24 coupe](images/AM24_coulisseau_coupe.png)

© 2026 Cédric Boboch — plans et documentation sous licence CC BY-NC-SA 4.0 (usage non commercial uniquement). Voir [LICENSE.md](../../LICENSE.md) et [droits et précautions](../../documentation/DROITS_ET_PRECAUTIONS.md).

### Variante conseillée par Márk Polák

Márk Polák (qui a aidé pour le code de trajectoire) utilise sur sa table un principe différent : **un gros aimant dessous, un aimant fin dessus**.

| Emplacement | Aimant | Grade |
|---|---|---|
| Sous la surface de jeu (chariot) | **10 × 10 × 10 mm** | N38 |
| Sur la surface de jeu (balle) | **10 × 10 × 2 mm** | N38 |

Ses explications : les éléments du dessus doivent rester **légers** ; il utilise du N38 parce que le N52 n'était pas disponible dans ces dimensions.

Dimensions de ses pièces : **balle de 21 mm** et **raquettes de 61 mm** (au lieu de 20 et 60 mm sur Smash Makers). Il a dû les agrandir un peu pour loger les aimants : selon lui, le plus difficile a été de trouver la bonne position des aimants.

Intérêt : la force d'attraction vient surtout du gros aimant du dessous, ce qui permet un aimant fin et léger dans la balle (moins d'inertie dans les rebonds et les accélérations, moins de frottement). Non encore essayé sur Smash Makers : test de traction à l'entrefer réel avant de coller.
