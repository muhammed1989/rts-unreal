# Les Marches d’Ambre · Constantinople

Essai de rendu pour Unreal Engine 5.9 sous Windows. Le fort côtier, le quartier ottoman et les troupes proviennent de la branche M8 du jeu Godot. Ce dépôt indépendant contient une scène statique. La simulation, les animations, la sélection et les combats restent dans le jeu Godot.

## Sources

- `SourceArt/scene.json` place les modèles en mètres et les caméras en coordonnées glTF. Chaque rangée d'acteur indique le modèle, X, Z et la rotation en degrés.
- `SourceArt/manifest.json` précise les dimensions des huit modèles. Chaque GLB contient ses matériaux et ses textures.
- `SourceArt/terrain.py` recrée la côte et ses textures avec Python 3. L’exécution réécrit `Coast.glb` dans le même dossier.
- `python Tools/validate.py` vérifie les maillages, les indices et les ressources sans lancer Unreal.
- `Tools/prepare.py` s'exécute dans l'éditeur avec son module Python. Il importe les modèles et prépare les vues Constantinople, Porte, Garde et Marche.

Les origines et licences sont indiquées dans [CREDITS.md](CREDITS.md).
