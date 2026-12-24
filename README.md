# Les Royaumes du Seuil · Constantinople

Essai de rendu pour Unreal Engine 5.9 sous Windows. Le fort côtier, le quartier ottoman et les troupes proviennent de la branche M8 du jeu Godot. Ce dépôt indépendant contient une scène statique. La simulation, les animations, la sélection et les combats restent dans le jeu Godot.

## Lancement sous Windows

Installer Unreal Engine 5.9 avec Epic Games Launcher. Dans PowerShell, ouvrir le dossier du projet puis exécuter `./Ouvrir.ps1`. Une première session de l'éditeur importe les fichiers, compile les shaders et enregistre les quatre cartes sous `Content/Seuil`. La préparation peut prendre plusieurs minutes. Les fichiers générés sont locaux et exclus de Git. Le rapport d'import est dans `Saved/Seuil/import.json`.

- `./Ouvrir.ps1 -Vue Garde` permet d'observer les soldats. Les autres vues sont `Constantinople`, `Marche` et `Porte`.
- `./Ouvrir.ps1 -Editeur` ouvre la carte dans l'éditeur.
- `./Ouvrir.ps1 -Preparer` prépare les cartes sans lancer la visite.
- Si nécessaire, indiquer le dossier du moteur avec `-Moteur "D:\Epic Games\UE_5.9"`.

Lancer le script avant d'ouvrir le fichier de projet seul. Le script prépare le quartier sur une carte vierge. Une fois la préparation terminée, ouvrir `RoyaumesDuSeuil.uproject` charge directement Constantinople. Fermer l'éditeur avant de préparer les cartes. En cas d'échec, consulter `Saved/Logs/RoyaumesDuSeuil.log`.

## Coordination du projet

Le titre commun est **Les Royaumes du Seuil**. La branche de référence Godot 4.8 est `m6/constantinople-imperiale` au commit `0c327d7`. Elle contient le portail turquoise et or, la rose des vents, la typographie Cinzel, cinq civilisations et sept cartes. La branche artistique `m8/matieres-et-silhouettes` au commit `1663b4b` fournit les visuels de cet essai. Les deux historiques restent séparés. Les quatre vues Unreal observent le même quartier ottoman.

## Sources

- `SourceArt/scene.json` place les modèles en mètres et les caméras en coordonnées glTF. Chaque rangée d'acteur indique le modèle, X, Z et la rotation en degrés.
- `SourceArt/manifest.json` précise les dimensions des huit modèles. Chaque GLB contient ses matériaux et ses textures.
- `SourceArt/terrain.py` recrée la côte et ses textures avec Python 3. L’exécution réécrit `Coast.glb` dans le même dossier.
- `python Tools/validate.py` vérifie les maillages, les indices et les ressources sans lancer Unreal.
- `Tools/prepare.py` s'exécute dans l'éditeur avec son module Python. Il importe les modèles et prépare les vues Constantinople, Porte, Garde et Marche.

Les origines et licences sont indiquées dans [CREDITS.md](CREDITS.md).
