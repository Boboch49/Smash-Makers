# 💾 Carte microSD de l'ESP32-S3 — trois thèmes

La carte microSD de l'ESP32-S3 contient les médias des thèmes **Smash**, **Hockey** et **Strange**. Les fichiers sont préchargés en PSRAM au démarrage (aucun accès SD pendant le jeu) et leurs **CRC sont liés au firmware V15** : conserver les noms et l'arborescence.

| Thème | Dossier | Contenu de la microSD | Publié ici |
|---|---|---|---|
| **Smash Makers** | `SMASH/` | Aucun fichier requis : animations et sons sont intégrés au firmware. Le dossier sert de repère. | ✅ repère `LIRE_MOI.txt` |
| **Smash Hockey** | `HOCKEY/` | `theme.json`, `ANIMATIONS/` (23 animations `.smd`), `INTRO/titre.smd`, sons `AUDIO/*.pcm` | ✅ thème, animations et titre — ❌ sons |
| **Strange Makers** | `STRANGE/` | `theme.json`, horloge, animations de personnages, sons d'ambiance, introduction complète | ✅ thème et horloge — ❌ le reste |

## Ce qui n'est pas publié, et pourquoi

Les droits de diffusion ne sont pas établis pour ces fichiers, conformément aux [règles de partage](../../documentation/CONTENU_ET_EXCLUSIONS.md) du dépôt :

- **tous les sons** (`AUDIO/*.pcm` et `.wav`) : musiques et sons à vérifier un par un ;
- **l'introduction complète de Strange Makers** (image et son) et ses **animations de personnages** (protégés) ;
- l'introduction audio de Hockey.

**Sans ces fichiers, les modes Hockey et Strange fonctionnent partiellement** (certaines séquences et tous les sons manquent). Cette carte publiée est donc **incomplète** ; elle montre la structure attendue et les animations originales. Les `theme.json` listent les fichiers attendus, y compris ceux qui ne sont pas fournis ici.

© 2026 Cédric Boboch — parties originales. Médias de tiers soumis à leurs propres droits.
